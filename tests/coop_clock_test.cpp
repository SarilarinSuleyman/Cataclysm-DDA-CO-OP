// Co-op Phase 1, prototype P1-1: tests for the clock-driven scheduler.
// All tests use a fake time source, so they never wait in real time.

#include <chrono>
#include <cstdint>
#include <optional>
#include <vector>

#include "avatar.h"
#include "avatar_action.h"
#include "calendar.h"
#include "cata_catch.h"
#include "character.h"
#include "coop_clock.h"
#include "coop_mode.h"
#include "game.h"
#include "map.h"
#include "map_helpers.h"
#include "options_helpers.h"
#include "player_helpers.h"
#include "point.h"
#include "type_id.h"

static const efftype_id effect_sleep( "sleep" );

namespace
{

class fake_time : public coop_clock::time_source
{
    public:
        coop_clock::time_point t = coop_clock::time_point( std::chrono::seconds( 1000 ) );
        coop_clock::time_point now() override {
            return t;
        }
        void sleep_until( coop_clock::time_point until ) override {
            if( until > t ) {
                t = until;
            }
        }
        void advance( std::chrono::milliseconds d ) {
            t += d;
        }
};

// Spends `cost` moves per action whenever the avatar has moves.
class spender : public coop_clock::intent_provider
{
    public:
        explicit spender( int cost ) : cost( cost ) {}
        int cost;
        int actions = 0;
        std::vector<coop_clock::time_point> when;
        fake_time *clock = nullptr;
        coop_clock::action_result act( avatar &u ) override {
            if( cost <= 0 ) {
                return coop_clock::action_result::idle;
            }
            u.mod_moves( -cost );
            ++actions;
            if( clock != nullptr ) {
                when.push_back( clock->now() );
            }
            return coop_clock::action_result::acted;
        }
};

// Simulates a modal menu: the first action blocks for `block` of real time.
class blocker : public coop_clock::intent_provider
{
    public:
        fake_time *clock = nullptr;
        bool done = false;
        coop_clock::action_result act( avatar &u ) override {
            if( !done ) {
                done = true;
                clock->advance( std::chrono::seconds( 5 ) );
            }
            u.mod_moves( -100 );
            return coop_clock::action_result::acted;
        }
};

struct scheduler_fixture {
    fake_time time;
    explicit scheduler_fixture( double hours_per_day, int ticks, bool solo_ff = true ) {
        coop_clock::config cfg;
        cfg.enabled = true;
        cfg.real_hours_per_day = hours_per_day;
        cfg.ticks_per_turn = ticks;
        cfg.solo_fast_forward = solo_ff;
        coop_clock::set_config_override( cfg );
        coop_clock::set_time_source( &time );
        coop_clock::reset();
        coop_mode::reset();
        coop_clock::reset_stats();
    }
    ~scheduler_fixture() {
        coop_clock::set_intent_provider( nullptr );
        coop_clock::set_time_source( nullptr );
        coop_clock::set_config_override( std::nullopt );
        coop_clock::reset();
        coop_mode::reset();
    }
};

// One scheduler turn, with the avatar's per-turn move grant handed over the
// same way do_turn() does in clock mode.
void scheduler_turn( avatar &u )
{
    const auto no_keyboard = []( coop_clock::time_point ) {
        return coop_clock::action_result::idle;
    };
    REQUIRE_FALSE( coop_clock::run_player_phase( u, no_keyboard ) );
    const int before = u.get_moves();
    u.mod_moves( u.get_speed() );
    coop_clock::on_avatar_process_turn( u, before );
}

double seconds_between( coop_clock::time_point a, coop_clock::time_point b )
{
    return std::chrono::duration<double>( b - a ).count();
}

} // namespace

TEST_CASE( "coop_clock_move_shares_sum_exactly", "[coop_clock]" )
{
    for( const int total : {
             0, 1, 7, 83, 100, 137, 250, -35
         } ) {
        for( const int ticks : {
                 1, 3, 5, 10, 20
             } ) {
            CAPTURE( total, ticks );
            int sum = 0;
            for( int k = 0; k < ticks; ++k ) {
                const int share = coop_clock::move_share( total, ticks, k );
                // Every share is the floor or ceiling of total / ticks.
                CHECK( share * ticks >= total - ticks );
                CHECK( share * ticks <= total + ticks );
                sum += share;
            }
            CHECK( sum == total );
        }
    }
}

TEST_CASE( "coop_clock_scale_from_day_length", "[coop_clock]" )
{
    coop_clock::world_clock clock;
    const coop_clock::time_point t0 = coop_clock::time_point( std::chrono::seconds( 10 ) );

    SECTION( "24 real hours per day is the 1:1 baseline" ) {
        clock.configure( 24 * 3600.0, 10 );
        CHECK( clock.scale() == Approx( 1.0 ) );
        clock.anchor( t0, 0 );
        CHECK( seconds_between( t0, clock.due( 10 ) ) == Approx( 1.0 ) );
        CHECK( seconds_between( t0, clock.due( 36000 ) ) == Approx( 3600.0 ) );
    }
    SECTION( "5 real hours per day" ) {
        clock.configure( 5 * 3600.0, 10 );
        CHECK( clock.scale() == Approx( 4.8 ) );
        clock.anchor( t0, 0 );
        // One in-game day = 86400 turns = 864000 ticks takes 5 real hours.
        CHECK( seconds_between( t0, clock.due( 864000 ) ) == Approx( 5 * 3600.0 ) );
    }
    SECTION( "1 real hour per day" ) {
        clock.configure( 1 * 3600.0, 20 );
        CHECK( clock.scale() == Approx( 24.0 ) );
        clock.anchor( t0, 100 );
        CHECK( seconds_between( t0, clock.due( 100 + 20 * 24 ) ) == Approx( 1.0 ) );
    }
    SECTION( "unbounded fast-forward makes every tick due at once" ) {
        clock.configure( 24 * 3600.0, 10 );
        clock.anchor( t0, 0 );
        clock.set_unbounded_fast_forward( true );
        CHECK( clock.due( 1000000 ) == t0 );
    }
}

TEST_CASE( "coop_clock_paces_turns_by_day_length", "[coop_clock]" )
{
    clear_avatar();
    avatar &u = get_avatar();
    u.set_moves( 0 );
    const int speed = u.get_speed();
    REQUIRE( speed > 0 );

    for( const double hours : {
             24.0, 5.0, 1.0
         } ) {
        CAPTURE( hours );
        scheduler_fixture fx( hours, 10 );
        spender walk( 100 );
        coop_clock::set_intent_provider( &walk );
        const coop_clock::time_point start = fx.time.now();
        const int turns = 60;
        for( int i = 0; i < turns; ++i ) {
            scheduler_turn( u );
        }
        const double game_seconds = turns;
        const double real_seconds = seconds_between( start, fx.time.now() );
        const double expected_real = game_seconds * hours / 24.0;
        // The last turn's final tick is due 1/T turn before its end.
        CHECK( real_seconds == Approx( expected_real - expected_real / turns / 10 ).epsilon( 0.001 ) );
        // Speed-100-ish character, 100-move actions: one action per turn.
        CHECK( walk.actions == Approx( turns * speed / 100.0 ).margin( 2 ) );
        const coop_clock::stats &st = coop_clock::get_stats();
        CHECK( st.ticks == turns * 10 );
        CHECK( st.late_ticks == 0 );
        CHECK( st.slips == 0 );
        u.set_moves( 0 );
    }
}

TEST_CASE( "coop_clock_action_point_economy", "[coop_clock]" )
{
    clear_avatar();
    avatar &u = get_avatar();
    const int speed = u.get_speed();

    SECTION( "idle player cannot bank more than one turn of moves" ) {
        scheduler_fixture fx( 24.0, 10 );
        spender idle( 0 );
        coop_clock::set_intent_provider( &idle );
        u.set_moves( 0 );
        for( int i = 0; i < 20; ++i ) {
            scheduler_turn( u );
        }
        // Balance after the hand-over is capped at one turn's speed before
        // the next turn's moves are spread again.
        CHECK( u.get_moves() <= speed );
        CHECK( coop_clock::get_stats().moves_capped > 0 );
    }
    SECTION( "debt carries over: a 250-move action costs 2.5 turns" ) {
        scheduler_fixture fx( 24.0, 10 );
        spender heavy( 250 );
        heavy.clock = &fx.time;
        coop_clock::set_intent_provider( &heavy );
        u.set_moves( 0 );
        const int turns = 100;
        for( int i = 0; i < turns; ++i ) {
            scheduler_turn( u );
        }
        CHECK( heavy.actions == Approx( turns * speed / 250.0 ).margin( 2 ) );
        REQUIRE( heavy.when.size() >= 3 );
        // Actions are spaced by about 2.5 real seconds at the 1:1 baseline.
        const double gap = seconds_between( heavy.when[1], heavy.when[2] );
        CHECK( gap == Approx( 250.0 / speed ).margin( 0.11 ) );
    }
    SECTION( "moves granted over a turn equal the turn's speed" ) {
        scheduler_fixture fx( 24.0, 7 );
        spender idle( 0 );
        coop_clock::set_intent_provider( &idle );
        u.set_moves( -10000 ); // deep debt, so the cap never applies
        scheduler_turn( u );
        coop_clock::reset_stats();
        scheduler_turn( u );
        CHECK( coop_clock::get_stats().moves_granted == speed );
    }
}

TEST_CASE( "coop_clock_overruns_and_pauses", "[coop_clock]" )
{
    clear_avatar();
    avatar &u = get_avatar();
    u.set_moves( 0 );

    SECTION( "a late tick within the catch-up window is caught up, not slipped" ) {
        scheduler_fixture fx( 24.0, 10 );
        spender walk( 100 );
        coop_clock::set_intent_provider( &walk );
        scheduler_turn( u );
        fx.time.advance( std::chrono::milliseconds( 150 ) );
        scheduler_turn( u );
        const coop_clock::stats &st = coop_clock::get_stats();
        CHECK( st.late_ticks >= 1 );
        CHECK( st.slips == 0 );
        CHECK( st.worst_lateness_us >= 50000 );
    }
    SECTION( "falling more than the catch-up window behind slips the clock" ) {
        scheduler_fixture fx( 24.0, 10 );
        spender walk( 100 );
        coop_clock::set_intent_provider( &walk );
        scheduler_turn( u );
        fx.time.advance( std::chrono::seconds( 2 ) );
        scheduler_turn( u );
        scheduler_turn( u );
        const coop_clock::stats &st = coop_clock::get_stats();
        CHECK( st.slips == 1 );
        CHECK( st.slip_us >= 1000000 );
    }
    SECTION( "a blocking menu pauses the world instead of causing catch-up" ) {
        scheduler_fixture fx( 24.0, 10 );
        blocker menu;
        menu.clock = &fx.time;
        coop_clock::set_intent_provider( &menu );
        scheduler_turn( u );
        scheduler_turn( u );
        const coop_clock::stats &st = coop_clock::get_stats();
        CHECK( st.pauses == 1 );
        CHECK( st.slips == 0 );
        CHECK( st.late_ticks == 0 );
    }
}

TEST_CASE( "coop_clock_solo_fast_forward_while_asleep", "[coop_clock]" )
{
    clear_avatar();
    avatar &u = get_avatar();
    u.set_moves( 0 );
    u.add_effect( effect_sleep, 1_hours );
    REQUIRE( u.has_effect( effect_sleep ) );

    SECTION( "solo rule on: no real time passes" ) {
        scheduler_fixture fx( 24.0, 10, true );
        const coop_clock::time_point start = fx.time.now();
        for( int i = 0; i < 30; ++i ) {
            scheduler_turn( u );
        }
        CHECK( fx.time.now() == start );
        CHECK( coop_clock::get_stats().ff_ticks == 300 );
    }
    SECTION( "solo rule off: sleep runs at the clock's pace" ) {
        scheduler_fixture fx( 24.0, 10, false );
        const coop_clock::time_point start = fx.time.now();
        for( int i = 0; i < 30; ++i ) {
            scheduler_turn( u );
        }
        CHECK( seconds_between( start, fx.time.now() ) == Approx( 29.9 ).margin( 0.01 ) );
        CHECK( coop_clock::get_stats().ff_ticks == 0 );
    }
    u.remove_effect( effect_sleep );
}

TEST_CASE( "coop_clock_do_turn_walk_matches_game_time", "[coop_clock]" )
{
    // Full game::do_turn() in clock mode with a scripted walker: 40 steps on
    // flat ground take their action-point cost in game turns, and game time
    // follows the clock. The walker alternates east/west so the avatar ends
    // where it started: later tests depend on the avatar's position.
    clear_avatar();
    clear_map();
    avatar &u = get_avatar();
    map &here = get_map();
    u.set_moves( 0 );

    class walker : public coop_clock::intent_provider
    {
        public:
            int steps = 0;
            int dir = 1;
            int64_t step_cost = 0;
            coop_clock::action_result act( avatar &you ) override {
                if( steps >= 40 ) {
                    return coop_clock::action_result::idle;
                }
                const tripoint_bub_ms before = you.pos_bub();
                const int moves_before = you.get_moves();
                avatar_action::move( you, get_map(), tripoint_rel_ms( dir, 0, 0 ) );
                if( you.pos_bub() != before ) {
                    ++steps;
                    dir = -dir;
                    step_cost += moves_before - you.get_moves();
                }
                return coop_clock::action_result::acted;
            }
    };
    override_option no_autosave( "AUTOSAVE", "false" );
    walker w;
    scheduler_fixture fx( 24.0, 10 );
    coop_clock::set_intent_provider( &w );
    const time_point game_start = calendar::turn;
    const coop_clock::time_point real_start = fx.time.now();
    const tripoint_abs_ms start_pos = u.pos_abs();
    int turns = 0;
    while( w.steps < 40 && turns < 200 ) {
        g->do_turn();
        ++turns;
    }
    CHECK( w.steps == 40 );
    CHECK( u.pos_abs() == start_pos );
    const int game_turns = to_turns<int>( calendar::turn - game_start );
    // Expected game time is what the same steps cost in the action-point
    // economy: total move cost of the steps divided by the avatar's speed.
    CAPTURE( w.step_cost, u.get_speed() );
    const double expected = static_cast<double>( w.step_cost ) / u.get_speed();
    CHECK( game_turns == Approx( expected ).margin( 2 ) );
    // Game time and (fake) real time advance together at the 1:1 baseline.
    CHECK( seconds_between( real_start, fx.time.now() ) == Approx( game_turns ).margin( 1.0 ) );
    static_cast<void>( here );
}
