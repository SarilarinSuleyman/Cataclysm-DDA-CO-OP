#include "coop_clock.h"

#include <algorithm>
#include <climits>
#include <cstdint>
#include <cmath>
#include <map>
#include <set>
#include <thread>
#include <vector>

#include "avatar.h"
#include "calendar.h"
#include "character.h"
#include "coop_mode.h"
#include "coop_players.h"
#include "coop_trace.h"
#include "options.h"
#include "perf.h"
#include "player_activity.h"
#include "type_id.h"

static const efftype_id effect_sleep( "sleep" );

namespace coop_clock
{

namespace
{

class system_source : public time_source
{
    public:
        time_point now() override {
            return real_clock::now();
        }
        void sleep_until( time_point t ) override {
            std::this_thread::sleep_until( t );
        }
};

int64_t floor_div( int64_t a, int64_t b )
{
    int64_t q = a / b;
    if( ( a % b != 0 ) && ( ( a < 0 ) != ( b < 0 ) ) ) {
        --q;
    }
    return q;
}

int64_t to_us( duration d )
{
    return std::chrono::duration_cast<std::chrono::microseconds>( d ).count();
}

struct scheduler_state {
    world_clock clock;
    bool initialized = false;
    config last_cfg;
    int64_t next_tick = 0;
    std::optional<int> pending_turn_moves;
    stats st;
    intent_provider *provider = nullptr;
    time_source *source = nullptr;
    std::optional<config> cfg_override;
    bool deadline_active = false;
    time_point deadline{};
    time_point last_keyboard_poll{};
    // P1-6c: consecutive combat rounds in which a player timed out.
    std::map<int, int> round_timeouts;
};

scheduler_state &state()
{
    static scheduler_state s;
    return s;
}

time_source &source()
{
    scheduler_state &s = state();
    return s.source != nullptr ? *s.source : system_time_source();
}

bool same_clock_config( const config &a, const config &b )
{
    return a.real_hours_per_day == b.real_hours_per_day && a.ticks_per_turn == b.ticks_per_turn;
}

std::vector<tripoint_abs_ms> player_positions()
{
    std::vector<tripoint_abs_ms> out;
    for( const coop_players::player_info &pi : coop_players::active_players() ) {
        if( const Character *c = coop_players::find_player( pi.slot ) ) {
            out.push_back( c->pos_abs() );
        }
    }
    return out;
}

using keyboard_fn = std::function<action_result( time_point deadline )>;
using world_tick_fn = std::function<void( int tick_in_turn, int ticks_per_turn )>;

// P1-6c: one shared combat round (docs/coop/P1-6c_pause_and_combat.md).
// The rest of this game turn (ticks first_tick..ticks-1) becomes one round:
// every player gets the rest of the turn's moves at once, the players who
// must act are waited for (with a timeout), and the turn then continues in
// do_turn() exactly as in vanilla: monsters, NPCs and the world act once.
// Returns true when the game is over.
bool combat_round( scheduler_state &s, avatar &u, int turn_moves, int first_tick, int ticks,
                   const keyboard_fn &keyboard_action, const world_tick_fn &world_tick,
                   duration poll_interval )
{
    const coop_mode::config mc = coop_mode::current_config();
    const time_point round_start = now();
    coop_mode::begin_round();
    ++s.st.combat_rounds;
    coop_trace::mark( "r_start", coop_mode::round(), first_tick, u.get_moves(),
                      coop_mode::anyone_threatened() ? 1 : 0 );

    int share = 0;
    for( int k = first_tick; k < ticks; ++k ) {
        share += move_share( turn_moves, ticks, k );
    }
    u.mod_moves( share );
    s.st.moves_granted += share;
    const int cap = std::max( u.get_speed(), 1 );
    if( u.get_moves() > cap ) {
        s.st.moves_capped += u.get_moves() - cap;
        u.set_moves( cap );
    }
    coop_players::grant_remaining( first_tick, ticks );
    s.st.ticks += ticks - first_tick;
    s.next_tick += ticks - first_tick;
    coop_players::run_tick_hooks_before();

    const auto window = [&]( int slot ) {
        const bool inactive = s.round_timeouts[slot] >= std::max( 1, mc.inactive_after );
        return std::chrono::duration_cast<duration>( std::chrono::milliseconds(
                    inactive ? mc.inactive_timeout_ms : mc.round_timeout_ms ) );
    };
    std::map<int, time_point> deadline;     // players this round waited for
    std::set<int> timed_out;
    std::map<int, long long> actions_before;
    for( const coop_players::player_info &pi : coop_players::active_players() ) {
        actions_before[pi.slot] = coop_players::actions_of( pi.slot );
    }
    bool host_acted = false;
    const bool polling = coop_players::has_between_ticks_hook();
    while( true ) {
        if( coop_mode::take_pause_ended() ) {
            // The world was paused (the host was in a menu): nobody's time
            // to act ran during the pause.
            for( auto &d : deadline ) {
                d.second += coop_mode::last_pause_length();
            }
        }
        if( polling ) {
            coop_players::poll_between_ticks();
        } else {
            coop_players::act_now();
        }
        // An activity continues on its own; it never needs a submission.
        while( u.get_moves() > 0 && u.activity && !u.has_effect( effect_sleep ) ) {
            u.process_activity();
        }
        if( !coop_mode::in_combat() ) {
            break;      // a granted exit request: the rest of the turn is real time again
        }
        // The round waits for every player who can act (06 §9.1, Q13 #1):
        // threatened or not, near the fight or far away. Players paying off a
        // long action, asleep, busy with an activity, disconnected or dead
        // are not waited for. So one player's long action or quick passing
        // never takes rounds away from another player, and the world never
        // advances on its own.
        uint8_t mask = 0;
        const time_point t = now();
        for( const coop_players::player_info &pi : coop_players::active_players() ) {
            if( !coop_players::can_act_in_round( pi.slot ) ) {
                continue;
            }
            auto d = deadline.find( pi.slot );
            if( d == deadline.end() ) {
                d = deadline.emplace( pi.slot, t + window( pi.slot ) ).first;
            }
            if( t >= d->second ) {
                coop_players::hold_position( pi.slot );
                timed_out.insert( pi.slot );
                ++s.st.round_timeouts;
                continue;
            }
            mask |= static_cast<uint8_t>( 1u << pi.slot );
        }
        if( coop_trace::enabled() ) {
            for( const coop_players::player_info &pi : coop_players::active_players() ) {
                const Character *c = coop_players::find_player( pi.slot );
                coop_trace::mark( "r_player", coop_mode::round(), pi.slot, c ? c->get_moves() : 0,
                                  ( coop_players::can_act_in_round( pi.slot ) ? 1 : 0 ) +
                                  ( mask & ( 1u << pi.slot ) ? 2 : 0 ) +
                                  ( coop_mode::threatened( pi.slot ) ? 4 : 0 ) +
                                  ( timed_out.count( pi.slot ) ? 8 : 0 ) );
            }
        }
        coop_mode::set_waiting( mask );
        if( mask == 0 ) {
            break;
        }
        if( mask & ( 1u << coop_players::host_slot ) ) {
            const time_point t0 = now();
            action_result r;
            if( s.provider != nullptr ) {
                r = s.provider->act( u );
            } else {
                s.deadline = std::min( deadline[coop_players::host_slot], t0 + poll_interval );
                s.last_keyboard_poll = t0;
                s.deadline_active = true;
                r = keyboard_action( s.deadline );
                s.deadline_active = false;
            }
            if( r == action_result::game_over ) {
                return true;
            }
            if( r == action_result::acted ) {
                ++s.st.player_actions;
                host_acted = true;
                coop_trace::mark( "r_host_act", coop_mode::round(), u.get_moves() );
                while( u.get_moves() > 0 && u.activity ) {
                    u.process_activity();
                }
                continue;
            }
            if( s.provider != nullptr ) {
                source().sleep_until( now() + poll_interval );
            }
        } else {
            // Waiting for remote players only: their inputs arrive through
            // the network poll at the top of the loop.
            source().sleep_until( now() + poll_interval );
        }
    }
    coop_mode::set_waiting( 0 );
    // Players who did not use their moves hold position: nothing is banked,
    // so nobody gets extra actions from a slow round.
    for( const coop_players::player_info &pi : coop_players::active_players() ) {
        if( coop_players::can_act_in_round( pi.slot ) ) {
            coop_players::hold_position( pi.slot );
        }
        const bool acted = pi.slot == coop_players::host_slot ? host_acted :
                           coop_players::actions_of( pi.slot ) != actions_before[pi.slot];
        if( timed_out.count( pi.slot ) ) {
            ++s.round_timeouts[pi.slot];
        } else if( acted ) {
            s.round_timeouts[pi.slot] = 0;      // any submission: active again
        }
    }
    if( world_tick ) {
        for( int k = first_tick; k < ticks; ++k ) {
            world_tick( k, ticks );
        }
    }
    coop_players::run_tick_hooks_after();
    s.clock.anchor( now(), s.next_tick );
    const int64_t us = to_us( now() - round_start );
    coop_trace::mark( "r_end", coop_mode::round(), us, static_cast<int64_t>( timed_out.size() ),
                      coop_mode::in_combat() ? 0 : 1 );
    s.st.total_round_us += us;
    s.st.worst_round_us = std::max( s.st.worst_round_us, us );
    return false;
}

} // namespace

time_source &system_time_source()
{
    static system_source src;
    return src;
}

void world_clock::configure( double real_seconds_per_day, int ticks_per_turn )
{
    real_seconds_per_day = std::max( real_seconds_per_day, 1.0 );
    scale_ = 86400.0 / real_seconds_per_day;
    ticks_per_turn_ = std::max( ticks_per_turn, 1 );
    anchored_ = false;
}

void world_clock::anchor( time_point at, int64_t tick )
{
    anchor_time_ = at;
    anchor_tick_ = tick;
    anchored_ = true;
}

time_point world_clock::due( int64_t tick ) const
{
    if( ff_unbounded_ ) {
        return anchor_time_;
    }
    const double seconds = static_cast<double>( tick - anchor_tick_ ) /
                           ( scale_ * static_cast<double>( ticks_per_turn_ ) );
    return anchor_time_ + std::chrono::duration_cast<duration>(
               std::chrono::duration<double>( seconds ) );
}

duration world_clock::tick_length() const
{
    return std::chrono::duration_cast<duration>( std::chrono::duration<double>(
                1.0 / ( scale_ * static_cast<double>( ticks_per_turn_ ) ) ) );
}

int move_share( int total, int ticks_per_turn, int tick_in_turn )
{
    const int64_t t = std::max( ticks_per_turn, 1 );
    const int64_t k = std::clamp<int64_t>( tick_in_turn, 0, t - 1 );
    return static_cast<int>( floor_div( static_cast<int64_t>( total ) * ( k + 1 ), t ) -
                             floor_div( static_cast<int64_t>( total ) * k, t ) );
}

config current_config()
{
    const scheduler_state &s = state();
    if( s.cfg_override ) {
        return *s.cfg_override;
    }
    config c;
    c.enabled = get_option<bool>( "COOP_CLOCK_SCHEDULER" );
    c.real_hours_per_day = get_option<float>( "COOP_REAL_HOURS_PER_DAY" );
    c.ticks_per_turn = get_option<int>( "COOP_TICKS_PER_TURN" );
    c.solo_fast_forward = get_option<bool>( "COOP_SOLO_FAST_FORWARD" );
    c.per_tick_creatures = get_option<bool>( "COOP_PER_TICK_CREATURES" );
    return c;
}

void set_config_override( const std::optional<config> &cfg )
{
    state().cfg_override = cfg;
    state().initialized = false;
}

bool enabled()
{
    // Called twice per turn even when off: read only the one option needed.
    const scheduler_state &s = state();
    if( s.cfg_override ) {
        return s.cfg_override->enabled;
    }
    return get_option<bool>( "COOP_CLOCK_SCHEDULER" );
}

const stats &get_stats()
{
    return state().st;
}

void reset_stats()
{
    state().st = stats();
}

void set_intent_provider( intent_provider *provider )
{
    state().provider = provider;
}

void set_time_source( time_source *src )
{
    state().source = src;
    state().initialized = false;
}

bool input_deadline_active()
{
    return state().deadline_active;
}

static bool &input_timed_out()
{
    static bool b = false;
    return b;
}

void note_input_timeout()
{
    input_timed_out() = true;
}

bool take_input_timeout()
{
    const bool was = input_timed_out();
    input_timed_out() = false;
    return was;
}

time_point input_deadline()
{
    return state().deadline;
}

time_point now()
{
    return source().now();
}

void reset()
{
    scheduler_state &s = state();
    s.initialized = false;
    s.next_tick = 0;
    s.pending_turn_moves.reset();
    s.deadline_active = false;
    s.round_timeouts.clear();
}

void on_avatar_process_turn( avatar &u, int moves_before )
{
    state().pending_turn_moves = u.get_moves() - moves_before;
    u.set_moves( moves_before );
    // P1-6c: monsters and the world have acted. In combat mode this ends the
    // round (threat-free rounds are counted); in real time a threat that
    // came into view starts combat before the next turn.
    if( coop_mode::active() ) {
        if( coop_mode::in_combat() ) {
            coop_mode::round_end();
        } else {
            coop_mode::evaluate_all();
        }
    }
    // P1-5: monsters and the world have acted for this turn; a host session
    // sends the results now instead of on the next tick.
    coop_players::notify_turn_end();
}

bool run_player_phase( avatar &u,
                       const std::function<action_result( time_point deadline )> &keyboard_action,
                       const std::function<void( int tick_in_turn, int ticks_per_turn )> &world_tick )
{
    scheduler_state &s = state();
    const config cfg = current_config();
    world_clock &clock = s.clock;
    if( !s.initialized || !same_clock_config( cfg, s.last_cfg ) ) {
        clock.configure( cfg.real_hours_per_day * 3600.0, cfg.ticks_per_turn );
        clock.anchor( now(), s.next_tick );
        s.initialized = true;
        s.last_cfg = cfg;
    }
    const int ticks = clock.ticks_per_turn();
    const int turn_moves = s.pending_turn_moves ? *s.pending_turn_moves : u.get_speed();
    coop_trace::mark( "h_turn", to_turns<int64_t>( calendar::turn - calendar::turn_zero ),
                      u.get_moves(), coop_mode::in_combat() ? 1 : 0 );
    s.pending_turn_moves.reset();

    // Solo fast-forward rule (decision Q2): asleep or in a long activity.
    const bool ff = cfg.solo_fast_forward && ( u.activity || u.has_effect( effect_sleep ) );
    if( ff != clock.unbounded_fast_forward() ) {
        clock.set_unbounded_fast_forward( ff );
        clock.anchor( now(), s.next_tick );
    }
    ++s.st.turns;

    const int64_t max_catchup_us = static_cast<int64_t>( cfg.max_catchup_ms ) * 1000;
    const duration pause_threshold = std::chrono::milliseconds( cfg.pause_threshold_ms );
    const duration poll_interval = std::chrono::milliseconds( std::max( cfg.input_poll_ms, 1 ) );

    const bool coop_rules = coop_mode::active();
    for( int k = 0; k < ticks; ++k ) {
        if( coop_rules ) {
            coop_mode::game_running();
            if( coop_mode::take_pause_ended() ) {
                // The world was paused for everyone: no catch-up afterwards.
                clock.anchor( now(), s.next_tick );
            }
            if( coop_mode::in_combat() ) {
                return combat_round( s, u, turn_moves, k, ticks, keyboard_action, world_tick,
                                     std::chrono::milliseconds( std::max( cfg.input_poll_ms, 1 ) ) );
            }
        }
        const std::vector<tripoint_abs_ms> positions_before = coop_rules ? player_positions() :
                std::vector<tripoint_abs_ms>();
        const int64_t tick = s.next_tick;
        time_point t_now = now();
        if( ff ) {
            ++s.st.ff_ticks;
        } else {
            const time_point due = clock.due( tick );
            if( t_now < due ) {
                cata_timer wait_timer( "coop_clock_wait", true );
                if( coop_players::has_between_ticks_hook() ) {
                    // P1-6 follow-up: while hosting, wait in slices of the
                    // input poll interval and let the session handle client
                    // input in between, instead of only once per tick.
                    while( now() < due ) {
                        source().sleep_until( std::min( due, now() + poll_interval ) );
                        if( now() < due ) {
                            coop_players::poll_between_ticks();
                        }
                    }
                } else {
                    source().sleep_until( due );
                }
                t_now = now();
            }
            const int64_t late_us = std::max<int64_t>( 0, to_us( t_now - due ) );
            if( late_us > 1000 ) {
                ++s.st.late_ticks;
            }
            if( late_us > 10000 ) {
                ++s.st.late_ticks_10ms;
            }
            s.st.worst_lateness_us = std::max( s.st.worst_lateness_us, late_us );
            s.st.total_lateness_us += late_us;
            if( late_us > max_catchup_us ) {
                // Too far behind to catch up: the world runs slower than S here.
                ++s.st.slips;
                s.st.slip_us += late_us;
                clock.anchor( t_now, tick );
            }
        }
        if( s.st.ticks == 0 ) {
            s.st.first_tick = t_now;
        }
        ++s.st.ticks;
        s.st.last_tick = t_now;

        // Grant this tick's share of the turn's moves; never bank more than one turn.
        const int share = move_share( turn_moves, ticks, k );
        u.mod_moves( share );
        s.st.moves_granted += share;
        const int cap = std::max( u.get_speed(), 1 );
        if( u.get_moves() > cap ) {
            s.st.moves_capped += u.get_moves() - cap;
            u.set_moves( cap );
        }
        ++s.next_tick;

        if( u.has_effect( effect_sleep ) ) {
            // Asleep: no actions this tick.
        } else if( u.activity ) {
            while( u.get_moves() > 0 && u.activity ) {
                u.process_activity();
            }
        } else {
            const time_point tick_deadline = ff ? now() : clock.due( s.next_tick );
            const bool polling = coop_players::has_between_ticks_hook();
            while( u.get_moves() > 0 ) {
                const time_point t0 = now();
                action_result r;
                if( s.provider != nullptr ) {
                    r = s.provider->act( u );
                } else {
                    // Input is read on a real-time cadence that does not depend on S.
                    s.deadline = std::max( tick_deadline, s.last_keyboard_poll + poll_interval );
                    if( polling ) {
                        // While hosting: wait for a key in poll-interval slices.
                        s.deadline = std::min( s.deadline, t0 + poll_interval );
                    }
                    s.last_keyboard_poll = t0;
                    s.deadline_active = true;
                    r = keyboard_action( s.deadline );
                    s.deadline_active = false;
                }
                if( r == action_result::game_over ) {
                    return true;
                }
                const time_point t1 = now();
                const time_point expected_end = s.provider != nullptr ? t0 : std::max( t0, s.deadline );
                if( t1 > expected_end + pause_threshold ) {
                    // A blocking menu or dialog: single-player menus pause the world.
                    ++s.st.pauses;
                    clock.anchor( t1, s.next_tick );
                }
                if( r == action_result::idle ) {
                    if( polling && s.provider == nullptr && now() < tick_deadline ) {
                        // No key in this slice: handle client input, then
                        // wait for a key again until the tick ends.
                        coop_players::poll_between_ticks();
                        continue;
                    }
                    break;
                }
                ++s.st.player_actions;
                while( u.get_moves() > 0 && u.activity ) {
                    u.process_activity();
                }
                if( u.activity ) {
                    break;
                }
            }
        }

        // P1-2: other player characters, then (experiment) per-tick creatures.
        coop_players::tick( k, ticks );
        if( world_tick ) {
            world_tick( k, ticks );
        }
        if( coop_rules && player_positions() != positions_before ) {
            // A player moved: a threat may have come into view. Combat then
            // starts with the next tick (the rest of this turn is a round).
            coop_mode::evaluate_all();
        }
        const int64_t work_us = std::max<int64_t>( 0, to_us( now() - t_now ) );
        if( s.st.tick_work_us.size() < 1000000 ) { // bounded: measurement aid only
            s.st.tick_work_us.push_back( static_cast<uint32_t>( std::min<int64_t>( work_us, UINT32_MAX ) ) );
        }
    }
    return false;
}

} // namespace coop_clock
