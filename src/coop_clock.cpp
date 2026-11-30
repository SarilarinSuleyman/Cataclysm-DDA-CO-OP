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

// Co-op: a remote player aiming a ranged weapon holds a shared pause
// (coop_mode). The world waits here, at a tick boundary: nothing is
// simulated, the session keeps answering the network, and the host's screen
// shows the pause (the host may end it).
void wait_while_held_pause( duration poll_interval )
{
    while( coop_mode::paused() && coop_mode::reason() == coop_mode::pause_reason::aiming ) {
        if( coop_players::has_between_ticks_hook() ) {
            coop_players::poll_between_ticks();
        }
        if( !coop_mode::paused() ) {
            break;
        }
        if( paused_host_hook() ) {
            paused_host_hook()();       // draws, reads the host's keys
        } else {
            source().sleep_until( now() + poll_interval );
        }
    }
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

static std::function<void()> &paused_host_hook_storage()
{
    static std::function<void()> h;
    return h;
}

std::function<void()> &paused_host_hook()
{
    return paused_host_hook_storage();
}

void set_paused_host_hook( std::function<void()> hook )
{
    paused_host_hook_storage() = std::move( hook );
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
}

void on_avatar_process_turn( avatar &u, int moves_before )
{
    state().pending_turn_moves = u.get_moves() - moves_before;
    u.set_moves( moves_before );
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
                      u.get_moves(), coop_mode::paused() ? 1 : 0 );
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
            wait_while_held_pause( poll_interval );
            if( coop_mode::take_pause_ended() ) {
                // The world was paused for everyone: no catch-up afterwards.
                clock.anchor( now(), s.next_tick );
            }
        }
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
        const int64_t work_us = std::max<int64_t>( 0, to_us( now() - t_now ) );
        if( s.st.tick_work_us.size() < 1000000 ) { // bounded: measurement aid only
            s.st.tick_work_us.push_back( static_cast<uint32_t>( std::min<int64_t>( work_us, UINT32_MAX ) ) );
        }
    }
    return false;
}

} // namespace coop_clock
