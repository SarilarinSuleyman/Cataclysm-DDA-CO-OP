// Co-op Phase 1, prototype P1-2: tests for additional player characters and
// the per-tick creature experiment. Fake time: no real waiting.

#include <chrono>
#include <optional>

#include "avatar.h"
#include "calendar.h"
#include "cata_catch.h"
#include "character.h"
#include "coop_clock.h"
#include "coop_mode.h"
#include "coop_players.h"
#include "coordinates.h"
#include "creature_tracker.h"
#include "game.h"
#include "map.h"
#include "map_helpers.h"
#include "map_helpers_tests.h"
#include "monster.h"
#include "npc.h"
#include "options_helpers.h"
#include "player_helpers.h"
#include "point.h"
#include "rng.h"
#include "type_id.h"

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
};

class idle_host : public coop_clock::intent_provider
{
    public:
        coop_clock::action_result act( avatar & ) override {
            return coop_clock::action_result::idle;
        }
};

// Spends 100 moves per intent and counts intents; never moves the character.
class counting_source : public coop_players::intent_source
{
    public:
        int intents = 0;
        bool spend = true;
        coop_players::intent_result act( npc &who ) override {
            if( !spend ) {
                return coop_players::intent_result::idle;
            }
            who.mod_moves( -100 );
            ++intents;
            return coop_players::intent_result::acted;
        }
};

struct clock_fixture {
    fake_time time;
    idle_host host;
    override_option no_autosave{ "AUTOSAVE", "false" };
    safe_mode_type old_safe_mode = g->safe_mode;
    explicit clock_fixture( bool per_tick ) {
        coop_clock::config cfg;
        cfg.enabled = true;
        cfg.real_hours_per_day = 24.0;
        cfg.ticks_per_turn = 10;
        cfg.solo_fast_forward = false;
        cfg.per_tick_creatures = per_tick;
        coop_clock::set_config_override( cfg );
        coop_clock::set_time_source( &time );
        coop_clock::set_intent_provider( &host );
        coop_clock::reset();
        coop_mode::reset();
        coop_clock::reset_stats();
        coop_players::reset_stats();
    }
    ~clock_fixture() {
        coop_players::clear();
        coop_clock::set_intent_provider( nullptr );
        coop_clock::set_time_source( nullptr );
        coop_clock::set_config_override( std::nullopt );
        coop_clock::reset();
        coop_mode::reset();
        // Leave no monsters, NPCs or "monster spotted" state behind: do_turn()
        // set safe mode to STOP and cached the visible monsters, which made
        // later tests' avatar_action::move() refuse to move.
        clear_map();
        g->safe_mode = old_safe_mode;
        g->mon_info_update();
    }
};

} // namespace

TEST_CASE( "coop_players_are_driven_by_intents_not_npc_ai", "[coop_players]" )
{
    clear_avatar();
    clear_map();
    clock_fixture fx( false );
    avatar &u = get_avatar();
    u.set_moves( 0 );

    npc &p2 = spawn_npc( u.pos_bub().xy() + point_rel_ms( 3, 0 ), "test_talker" );
    npc &p3 = spawn_npc( u.pos_bub().xy() + point_rel_ms( -3, 0 ), "test_talker" );
    p2.set_attitude( NPCATT_NULL );
    p3.set_attitude( NPCATT_NULL );
    counting_source busy;
    counting_source idle;
    idle.spend = false;
    coop_players::add_player( p2, &busy );
    coop_players::add_player( p3, &idle );
    REQUIRE( coop_players::is_player_controlled( p2.getID() ) );
    REQUIRE_FALSE( coop_players::is_player_controlled( u.getID() ) );

    const tripoint_abs_ms p3_start = p3.pos_abs();
    const int speed2 = p2.get_speed();
    const int turns = 50;
    for( int i = 0; i < turns; ++i ) {
        g->do_turn();
    }
    // One 100-move intent per 100 moves of speed: the action-point economy.
    CHECK( busy.intents == Approx( turns * speed2 / 100.0 ).margin( 2 ) );
    // An idle player character stays exactly where it is: no NPC decisions run.
    CHECK( p3.pos_abs() == p3_start );
    CHECK( idle.intents == 0 );
    // Banked moves never exceed one turn.
    CHECK( p3.get_moves() <= p3.get_speed() );
    CHECK( coop_players::get_stats().moves_capped > 0 );

    coop_players::clear();
    REQUIRE_FALSE( coop_players::is_player_controlled( p2.getID() ) );
}

TEST_CASE( "coop_per_tick_creatures_keep_monster_speed", "[coop_players]" )
{
    // 20 zombies around a stationary avatar close in at about the same rate in
    // both models: per-tick processing must not change how many moves a monster
    // gets per game turn. Averaged over 20 zombies because one zombie's path
    // choice is too random to compare.
    double mean_closed[2] = { 0.0, 0.0 };
    for( int model = 0; model < 2; ++model ) {
        clear_avatar();
        clear_map();
        set_time_to_day();
        clock_fixture fx( model == 1 );
        rng_set_engine_seed( 4242 );
        avatar &u = get_avatar();
        u.set_moves( 0 );
        if( !u.has_trait( trait_id( "DEBUG_NODMG" ) ) ) {
            u.toggle_trait( trait_id( "DEBUG_NODMG" ) );
        }
        std::vector<monster *> zombies;
        for( int i = 0; i < 20; ++i ) {
            const int dx = i < 10 ? 9 : -9;
            const int dy = ( i % 10 ) * 2 - 9;
            zombies.push_back( &spawn_test_monster( "mon_zombie", u.pos_bub() + tripoint_rel_ms( dx, dy,
                                                    0 ) ) );
        }
        std::vector<int> start;
        for( monster *z : zombies ) {
            start.push_back( rl_dist( u.pos_abs(), z->pos_abs() ) );
        }
        for( int i = 0; i < 5; ++i ) {
            u.set_all_parts_hp_to_max();
            g->do_turn();
        }
        double closed = 0;
        for( size_t i = 0; i < zombies.size(); ++i ) {
            closed += start[i] - rl_dist( u.pos_abs(), zombies[i]->pos_abs() );
        }
        mean_closed[model] = closed / zombies.size();
        CAPTURE( model, mean_closed[model] );
        CHECK( mean_closed[model] > 1.0 );
        u.toggle_trait( trait_id( "DEBUG_NODMG" ) );
    }
    CHECK( mean_closed[1] == Approx( mean_closed[0] ).margin( 1.0 ) );
}
