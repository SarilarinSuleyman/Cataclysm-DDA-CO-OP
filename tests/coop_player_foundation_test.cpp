// Co-op Phase 1, prototype P1-3: player identity, player-targeted events, UI
// requests and death handling. See docs/coop/P1-3_player_foundation.md.

#include <iostream>
#include <set>
#include <string>
#include <vector>

#include "avatar.h"
#include "calendar.h"
#include "cata_catch.h"
#include "character.h"
#include "condition.h"
#include "coop_events.h"
#include "coop_players.h"
#include "coop_ui.h"
#include "coordinates.h"
#include "dialogue.h"
#include "effect_on_condition.h"
#include "enum_conversions.h"
#include "event.h"
#include "flexbuffer_json.h"
#include "game.h"
#include "json_loader.h"
#include "map.h"
#include "map_helpers.h"
#include "npc.h"
#include "options_helpers.h"
#include "player_helpers.h"
#include "point.h"
#include "talker.h"
#include "type_id.h"

namespace
{

// Loads a test EOC from JSON (it stays registered for the rest of the run, so
// every id and variable below is prefixed "coop_p13").
effect_on_condition_id test_eoc( const std::string &json )
{
    JsonValue jv = json_loader::from_string( json );
    const effect_on_condition_id id =
        effect_on_conditions::load_inline_eoc( jv, "coop_player_foundation_test" );
    // Math expressions are compiled in a deferred pass after loading.
    finalize_conditions();
    return id;
}

double u_var( const Character &c, const std::string &name )
{
    const_dialogue d( get_const_talker_for( c ), nullptr );
    // Math stores "u_name" on the character as "name". Unset reads as 0.
    const diag_value *v = d.const_actor( false )->maybe_get_value( name );
    return v == nullptr ? 0.0 : v->dbl( d );
}

// Moves its player one tile east per intent.
class step_east : public coop_players::intent_source
{
    public:
        int steps = 0;
        int max_steps = 1;
        coop_players::intent_result act( npc &who ) override {
            if( steps >= max_steps ) {
                return coop_players::intent_result::idle;
            }
            map &here = get_map();
            who.setpos( here, who.pos_bub( here ) + tripoint_rel_ms( 1, 0, 0 ) );
            who.mod_moves( -100 );
            ++steps;
            return coop_players::intent_result::acted;
        }
};

struct players_fixture {
    std::vector<npc *> remote;
    override_option no_autosave{ "AUTOSAVE", "false" };
    safe_mode_type old_safe_mode = g->safe_mode;
    explicit players_fixture( int remote_count ) {
        clear_avatar();
        clear_map();
        coop_players::clear();
        coop_ui::set_sink( nullptr );
        coop_ui::clear_inboxes();
        coop_events::reset_stats();
        const avatar &u = get_avatar();
        for( int i = 0; i < remote_count; ++i ) {
            npc &guy = spawn_npc( u.pos_bub().xy() + point_rel_ms( 3 + 3 * i, 2 ), "test_talker" );
            guy.set_attitude( NPCATT_NULL );
            remote.push_back( &guy );
        }
    }
    ~players_fixture() {
        coop_players::clear();
        coop_ui::set_sink( nullptr );
        coop_ui::clear_inboxes();
        clear_map();
        g->safe_mode = old_safe_mode;
        g->mon_info_update();
    }
};

} // namespace

TEST_CASE( "coop_p13_two_players_have_distinct_identities", "[coop_p13]" )
{
    players_fixture fx( 1 );
    avatar &u = get_avatar();
    npc &p2 = *fx.remote[0];
    REQUIRE( coop_players::add_player( p2, nullptr ) == 2 );

    CHECK( coop_players::multiplayer_active() );
    CHECK( coop_players::slot_of( u.getID() ) == coop_players::host_slot );
    CHECK( coop_players::slot_of( p2.getID() ) == 2 );
    CHECK( u.getID() != p2.getID() );
    CHECK( u.pos_abs() != p2.pos_abs() );
    CHECK( coop_players::find_player( 1 ) == &u );
    CHECK( coop_players::find_player( 2 ) == &p2 );
    CHECK( coop_players::find_player( p2.getID() ) == &p2 );
    CHECK( coop_players::find_player( u.getID() ) == &u );
    CHECK( coop_players::is_player_character( u ) );
    CHECK( coop_players::is_player_character( p2 ) );
    CHECK_FALSE( coop_players::is_player_controlled( u.getID() ) );

    const std::vector<coop_players::player_info> all = coop_players::active_players();
    REQUIRE( all.size() == 2 );
    CHECK( all[0].is_host );
    CHECK( all[0].id == u.getID() );
    CHECK_FALSE( all[1].is_host );
    CHECK( all[1].id == p2.getID() );
    CHECK( all[1].state == coop_players::life_state::alive );
}

TEST_CASE( "coop_p13_four_players_lookup_never_falls_back_to_host", "[coop_p13]" )
{
    players_fixture fx( 4 );
    avatar &u = get_avatar();
    for( int i = 0; i < 3; ++i ) {
        REQUIRE( coop_players::add_player( *fx.remote[i], nullptr ) == i + 2 );
    }
    // A fifth player does not fit: 4 players including the host.
    CHECK( coop_players::add_player( *fx.remote[3], nullptr ) == 0 );
    CHECK_FALSE( coop_players::is_player_controlled( fx.remote[3]->getID() ) );
    // Re-registering keeps the slot.
    CHECK( coop_players::add_player( *fx.remote[1], nullptr ) == 3 );

    std::set<int> ids = { u.getID().get_value() };
    for( int slot = 2; slot <= 4; ++slot ) {
        Character *c = coop_players::find_player( slot );
        REQUIRE( c != nullptr );
        CHECK( c == fx.remote[slot - 2] );
        CHECK( c != &u );
        CHECK( coop_players::slot_of( c->getID() ) == slot );
        ids.insert( c->getID().get_value() );
    }
    CHECK( ids.size() == 4 );

    // Unknown characters and empty slots resolve to nothing, never the host.
    CHECK( coop_players::slot_of( fx.remote[3]->getID() ) == 0 );
    CHECK( coop_players::find_player( fx.remote[3]->getID() ) == nullptr );
    CHECK( coop_players::find_player( character_id() ) == nullptr );
    CHECK( coop_players::find_player( 0 ) == nullptr );
    CHECK( coop_players::find_player( 5 ) == nullptr );
    CHECK_FALSE( coop_players::is_player_character( *fx.remote[3] ) );

    // Removing a player frees its slot for the next one.
    coop_players::remove_player( fx.remote[0]->getID() );
    CHECK( coop_players::find_player( 2 ) == nullptr );
    CHECK( coop_players::add_player( *fx.remote[3], nullptr ) == 2 );
}

TEST_CASE( "coop_p13_player_specific_events_target_that_player", "[coop_p13]" )
{
    players_fixture fx( 2 );
    avatar &u = get_avatar();
    npc &p2 = *fx.remote[0];
    npc &p3 = *fx.remote[1];
    REQUIRE( coop_players::add_player( p2, nullptr ) == 2 );
    REQUIRE( coop_players::add_player( p3, nullptr ) == 3 );

    SECTION( "setup events run for the joining player only" ) {
        const effect_on_condition_id setup = test_eoc( R"({ "id": "coop_p13_setup",
            "eoc_type": "EVENT", "required_event": "game_begin",
            "effect": [ { "math": [ "u_coop_p13_setup += 1" ] } ] })" );
        const effect_on_condition_id world = test_eoc( R"({ "id": "coop_p13_world_setup",
            "eoc_type": "EVENT", "required_event": "game_begin",
            "effect": [ { "math": [ "coop_p13_world_counter += 1" ] } ] })" );
        CHECK( coop_events::is_player_scoped( setup ) );
        CHECK_FALSE( coop_events::is_player_scoped( world ) );
        CHECK( coop_events::world_scope_reason( world ).find( "coop_p13_world_counter" ) !=
               std::string::npos );

        CHECK( coop_events::on_player_joined( p2, coop_events::join_kind::new_character ) > 0 );
        CHECK( u_var( p2, "coop_p13_setup" ) == 1 );
        CHECK( u_var( u, "coop_p13_setup" ) == 0 );
        CHECK( u_var( p3, "coop_p13_setup" ) == 0 );
        CHECK( coop_events::get_stats().skipped_world > 0 );
        // The host never gets the remote setup path.
        CHECK( coop_events::on_player_joined( u, coop_events::join_kind::new_character ) == 0 );
    }

    SECTION( "a reference to a world-scoped EOC makes the caller world-scoped" ) {
        test_eoc( R"({ "id": "coop_p13_spawner",
            "effect": [ { "u_spawn_monster": "mon_zombie", "real_count": 1 } ] })" );
        const effect_on_condition_id caller = test_eoc( R"({ "id": "coop_p13_caller",
            "effect": [ { "run_eocs": "coop_p13_spawner" } ] })" );
        CHECK_FALSE( coop_events::is_player_scoped( caller ) );
        CHECK( coop_events::world_scope_reason( caller ).find( "coop_p13_spawner" ) != std::string::npos );
    }

    SECTION( "a delayed EOC fires for its owner" ) {
        const effect_on_condition_id delayed = test_eoc( R"({ "id": "coop_p13_delayed",
            "effect": [ { "math": [ "u_coop_p13_delayed = 1" ] } ] })" );
        effect_on_conditions::queue_effect_on_condition( 0_turns, delayed, p2, {} );
        effect_on_conditions::process_effect_on_conditions( p2 );
        effect_on_conditions::process_effect_on_conditions( u );
        CHECK( u_var( p2, "coop_p13_delayed" ) == 1 );
        CHECK( u_var( u, "coop_p13_delayed" ) == 0 );
    }

    SECTION( "movement events target the player who moved" ) {
        test_eoc( R"({ "id": "coop_p13_moved",
            "eoc_type": "EVENT", "required_event": "avatar_moves",
            "effect": [ { "math": [ "u_coop_p13_moved += 1" ] } ] })" );
        step_east walker;
        coop_players::add_player( p2, &walker );
        p2.set_moves( 100 );
        const tripoint_abs_ms start = p2.pos_abs();
        coop_players::tick( 0, 1 );
        REQUIRE( p2.pos_abs() != start );
        CHECK( u_var( p2, "coop_p13_moved" ) == 1 );
        CHECK( u_var( u, "coop_p13_moved" ) == 0 );
        CHECK( u_var( p3, "coop_p13_moved" ) == 0 );
        CHECK( coop_events::get_stats().move_events == 1 );
    }
}

namespace
{

class recording_sink : public coop_ui::ui_sink
{
    public:
        std::vector<coop_ui::ui_request> got;
        bool answer = true;
        int choice = 7;
        void message( const coop_ui::ui_request &req ) override {
            got.push_back( req );
        }
        bool query_yn( const coop_ui::ui_request &req ) override {
            got.push_back( req );
            return answer;
        }
        int menu( const coop_ui::ui_request &req ) override {
            got.push_back( req );
            return choice;
        }
};

} // namespace

TEST_CASE( "coop_p13_player_targeted_ui_requests", "[coop_p13]" )
{
    players_fixture fx( 2 );
    avatar &u = get_avatar();
    npc &p2 = *fx.remote[0];
    REQUIRE( coop_players::add_player( p2, nullptr ) == 2 );

    SECTION( "content messages and queries for player 2 reach player 2's channel" ) {
        const effect_on_condition_id ui = test_eoc( R"({ "id": "coop_p13_ui",
            "condition": { "u_query": "coop_p13 question?", "default": false },
            "effect": [ { "u_message": "coop_p13 hello" },
                        { "u_message": "coop_p13 popup", "popup": true } ],
            "false_effect": [ { "u_message": "coop_p13 declined" } ] })" );
        dialogue d( get_talker_for( p2 ), nullptr );
        ui->activate( d );

        // Default sink: the query is answered with its default (false), as in
        // vanilla for a non-avatar, but now it is recorded for player 2.
        const std::vector<coop_ui::ui_request> &box = coop_ui::inbox( 2 );
        REQUIRE( box.size() == 2 );
        CHECK( box[0].kind == coop_ui::request_kind::query_yn );
        CHECK( box[0].slot == 2 );
        CHECK( box[0].text == "coop_p13 question?" );
        CHECK( box[1].kind == coop_ui::request_kind::message );
        CHECK( box[1].text == "coop_p13 declined" );
        CHECK( coop_ui::inbox( 1 ).empty() );

        recording_sink rec;
        coop_ui::set_sink( &rec );
        ui->activate( d );
        REQUIRE( rec.got.size() == 3 );
        CHECK( rec.got[1].text == "coop_p13 hello" );
        CHECK( rec.got[2].popup );
        for( const coop_ui::ui_request &r : rec.got ) {
            CHECK( r.slot == 2 );
        }
    }

    SECTION( "menus for player 2 are answered by player 2's channel" ) {
        recording_sink rec;
        coop_ui::set_sink( &rec );
        // uilist cannot be built in test mode; this is the UI-neutral core
        // that the uilist adapter used by run_eoc_selector calls.
        std::vector<coop_ui::menu_option> options( 2 );
        options[0].value = 3;
        options[0].text = "three";
        options[1].value = 7;
        options[1].text = "seven";
        int choice = 0;
        REQUIRE( coop_ui::route_menu( p2, "coop_p13 pick", false, options, choice ) );
        CHECK( choice == 7 );
        REQUIRE( rec.got.size() == 1 );
        CHECK( rec.got[0].kind == coop_ui::request_kind::menu );
        CHECK( rec.got[0].slot == 2 );
        CHECK( rec.got[0].text == "coop_p13 pick" );
        CHECK( rec.got[0].options.size() == 2 );
        // A choice that is not an enabled option becomes a cancel.
        rec.choice = 99;
        REQUIRE( coop_ui::route_menu( p2, "coop_p13 pick", false, options, choice ) );
        CHECK( choice == -1 );
        options[1].enabled = false;
        rec.choice = 7;
        REQUIRE( coop_ui::route_menu( p2, "coop_p13 pick", false, options, choice ) );
        CHECK( choice == -1 );
        // The default sink cancels when allowed, else takes the first enabled option.
        coop_ui::set_sink( nullptr );
        REQUIRE( coop_ui::route_menu( p2, "coop_p13 pick", true, options, choice ) );
        CHECK( choice == -1 );
        REQUIRE( coop_ui::route_menu( p2, "coop_p13 pick", false, options, choice ) );
        CHECK( choice == 3 );
    }

    SECTION( "the host's UI is never routed" ) {
        bool answer = false;
        int choice = 0;
        CHECK_FALSE( coop_ui::route_message( u, "x", m_neutral, false ) );
        CHECK_FALSE( coop_ui::route_query_yn( u, "x", true, answer ) );
        CHECK_FALSE( coop_ui::route_menu( u, "x", true, {}, choice ) );
        CHECK_FALSE( coop_ui::is_routed( *fx.remote[1] ) );
    }
}

TEST_CASE( "coop_p13_remote_death_does_not_end_the_session", "[coop_p13]" )
{
    players_fixture fx( 3 );
    avatar &u = get_avatar();
    map &here = get_map();
    for( npc *p : fx.remote ) {
        REQUIRE( coop_players::add_player( *p, nullptr ) > 0 );
    }
    npc &p2 = *fx.remote[0];

    SECTION( "player 2 dies; the host and players 3 and 4 continue" ) {
        p2.set_all_parts_hp_cur( 0 );
        p2.check_dead_state( &here );
        CHECK( p2.is_dead() );
        CHECK( coop_players::get_life_state( 2 ) == coop_players::life_state::dead );
        CHECK( coop_players::get_life_state( 1 ) == coop_players::life_state::alive );
        CHECK( coop_players::get_life_state( 3 ) == coop_players::life_state::alive );
        CHECK( coop_players::get_life_state( 4 ) == coop_players::life_state::alive );
        // The dead player keeps its identity and slot.
        CHECK( coop_players::slot_of( p2.getID() ) == 2 );
        CHECK( coop_events::get_stats().deaths == 1 );
        CHECK_FALSE( u.is_dead_state() );
        CHECK( g->uquit == QUIT_NO );
        // The world keeps running: do_turn() returns game::is_game_over().
        // The host has no moves, so do_turn() does not wait for host input.
        u.set_moves( 0 );
        CHECK_FALSE( g->do_turn() );
        u.set_moves( 0 );
        CHECK_FALSE( g->do_turn() );
        CHECK( g->uquit == QUIT_NO );
        CHECK( coop_players::get_life_state( 3 ) == coop_players::life_state::alive );
    }

    SECTION( "player 2's own death prevention runs for player 2" ) {
        test_eoc( R"({ "id": "coop_p13_revive", "eoc_type": "PREVENT_DEATH",
            "condition": { "math": [ "u_coop_p13_revive == 1" ] },
            "effect": [ "u_prevent_death", { "math": [ "u_coop_p13_revive = 0" ] } ] })" );
        dialogue d( get_talker_for( p2 ), nullptr );
        d.actor( false )->set_value( "coop_p13_revive", diag_value( 1.0 ) );
        p2.set_all_parts_hp_cur( 0 );
        p2.check_dead_state( &here );
        CHECK_FALSE( p2.is_dead() );
        CHECK_FALSE( p2.is_dead_state() );
        CHECK( coop_players::get_life_state( 2 ) == coop_players::life_state::alive );
        CHECK( coop_events::get_stats().deaths_prevented == 1 );
        // The host's variable was never involved.
        CHECK( u_var( u, "coop_p13_revive" ) == 0 );
    }
}

TEST_CASE( "coop_p13_single_player_is_unchanged", "[coop_p13]" )
{
    players_fixture fx( 1 );
    avatar &u = get_avatar();
    map &here = get_map();
    npc &guy = *fx.remote[0];   // an ordinary NPC: nobody is registered

    CHECK_FALSE( coop_players::multiplayer_active() );
    CHECK( coop_players::active_players().size() == 1 );
    CHECK( coop_players::find_player( 1 ) == &u );
    CHECK( coop_players::slot_of( guy.getID() ) == 0 );
    CHECK_FALSE( coop_ui::is_routed( guy ) );
    CHECK_FALSE( coop_ui::route_message( u, "x", m_neutral, false ) );

    // Content UI for an NPC is still dropped or defaulted as in vanilla.
    const effect_on_condition_id ui = test_eoc( R"({ "id": "coop_p13_npc_ui",
        "condition": { "u_query": "coop_p13 npc question?", "default": true },
        "effect": [ { "math": [ "u_coop_p13_npc_ui = 1" ] }, { "u_message": "coop_p13 npc" } ] })" );
    dialogue d( get_talker_for( guy ), nullptr );
    ui->activate( d );
    CHECK( u_var( guy, "coop_p13_npc_ui" ) == 1 );
    for( int slot = 0; slot <= coop_players::max_players; ++slot ) {
        CHECK( coop_ui::inbox( slot ).empty() );
    }

    // Player-targeted dispatch does nothing for non-players.
    CHECK( coop_events::on_player_joined( guy, coop_events::join_kind::new_character ) == 0 );

    // An ordinary NPC dies exactly as before and is not tracked as a player.
    guy.set_all_parts_hp_cur( 0 );
    guy.check_dead_state( &here );
    CHECK( guy.is_dead() );
    CHECK( coop_events::get_stats().deaths == 0 );
    CHECK( coop_events::get_stats().dispatched == 0 );
    // The avatar's death flow is untouched: game::is_game_over() (returned by
    // do_turn()) still decides on the avatar alone.
    u.set_moves( 0 );
    CHECK_FALSE( g->do_turn() );
    CHECK( g->uquit == QUIT_NO );
}

// Hidden report: how the loaded content's session, movement and death EOCs
// are classified. Run with the mods of interest, e.g.
//   ./tests/cata_test --mods=magiclysm,mindovermatter,xedra_evolved "[coop_p13_report]"
TEST_CASE( "coop_p13_classification_report", "[.][coop_p13_report]" )
{
    const std::vector<event_type> kinds = { event_type::game_start, event_type::game_begin,
                                            event_type::game_load, event_type::game_avatar_new,
                                            event_type::avatar_moves, event_type::avatar_enters_omt
                                          };
    int player_total = 0;
    int world_total = 0;
    for( const effect_on_condition &eoc : effect_on_conditions::get_all() ) {
        bool relevant = eoc.type == eoc_type::PREVENT_DEATH;
        if( eoc.type == eoc_type::EVENT ) {
            for( event_type k : kinds ) {
                relevant = relevant || eoc.required_event == k;
            }
        }
        if( !relevant ) {
            continue;
        }
        const bool scoped = coop_events::is_player_scoped( eoc.id );
        ( scoped ? player_total : world_total )++;
        const std::string kind = eoc.type == eoc_type::PREVENT_DEATH ? "PREVENT_DEATH" :
                                 io::enum_to_string( eoc.required_event );
        const std::string src = eoc.src.empty() ? "?" : eoc.src.back().second.str();
        std::cout << "[coop_p13_report] " << src << " " << kind << " " << eoc.id.str() << " "
                  << ( scoped ? "PLAYER" : "WORLD" ) << " " << coop_events::world_scope_reason( eoc.id )
                  << "\n";
    }
    std::cout << "[coop_p13_report] total player=" << player_total << " world=" << world_total << "\n";
    CHECK( player_total + world_total > 0 );
}
