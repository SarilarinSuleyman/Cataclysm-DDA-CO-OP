// Co-op P1-6c: the shared pause and the shared turn-based combat mode
// (docs/coop/P1-6c_pause_and_combat.md, docs/coop/06_combat_mode_design.md).
//
// Host plus up to three remote players over the in-memory transport, with
// the real host session and scheduler. Time is simulated (fake_time), so
// timeouts of 30 real seconds take no real time.

#include <algorithm>
#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "avatar.h"
#include "avatar_action.h"
#include "calendar.h"
#include "cata_catch.h"
#include "character.h"
#include "coop_client.h"
#include "coop_clock.h"
#include "coop_events.h"
#include "coop_mode.h"
#include "coop_net.h"
#include "coop_players.h"
#include "coop_session.h"
#include "coop_ui.h"
#include "coordinates.h"
#include "creature_tracker.h"
#include "game.h"
#include "map.h"
#include "map_helpers.h"
#include "map_helpers_tests.h"
#include "monster.h"
#include "npc.h"
#include "overmapbuffer.h"
#include "weather.h"
#include "item.h"
#include "bodypart.h"
#include "event.h"
#include "event_bus.h"
#include "effect_on_condition.h"
#include "condition.h"
#include "json_loader.h"
#include "options_helpers.h"
#include "player_helpers.h"
#include "point.h"
#include "type_id.h"

using namespace coop_net;
using coop_session::bot_client;
using coop_session::host_session;

static const trait_id trait_DEBUG_NODMG( "DEBUG_NODMG" );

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

// The host's player: in combat it ends its round (waits) when asked to act,
// unless `silent` (then it never acts: timeouts apply to it like to anyone).
class scripted_host : public coop_clock::intent_provider
{
    public:
        bool silent = false;
        // Called whenever the scheduler asks the host for an action.
        std::function<void()> on_act;
        // A long action (for example a tired character's slow action): the
        // next action costs this many moves instead of ending the round.
        int long_action = 0;
        int acted = 0;
        coop_clock::action_result act( avatar &u ) override {
            if( on_act ) {
                on_act();
            }
            if( silent || !coop_mode::in_combat() ) {
                return coop_clock::action_result::idle;
            }
            if( long_action > 0 ) {
                u.mod_moves( -long_action );
                long_action = 0;
            } else {
                u.pause();
            }
            ++acted;
            return coop_clock::action_result::acted;
        }
};

hello_msg make_hello( const std::string &name, uint8_t flags = 0 )
{
    hello_msg h;
    h.flags = flags;
    h.build = coop_session::local_build_id();
    h.content_hash = coop_session::local_content_hash();
    h.name = name;
    return h;
}

using ms = std::chrono::milliseconds;

struct combat_fixture {
    fake_time time;
    scripted_host host_input;
    override_option no_autosave{ "AUTOSAVE", "false" };
    // Every player detects threats within 5 tiles (host: option; remote
    // players: their settings below), so a threat can be placed near one
    // player only.
    override_option proximity{ "SAFEMODEPROXIMITY", "5" };
    override_option no_autosafe{ "AUTOSAFEMODE", "false" };
    safe_mode_type old_safe_mode = g->safe_mode;
    coop_session::host_config cfg;
    loopback_hub hub;
    std::unique_ptr<host_session> host;
    std::vector<std::unique_ptr<bot_client>> bots;
    // Players 2-4 stand 12 tiles from the host and from each other.
    std::map<int, point_rel_ms> offsets = { { 2, { 12, 0 } }, { 3, { -12, 0 } }, { 4, { 0, 12 } } };

    combat_fixture() {
        clear_avatar();
        clear_map();
        set_time_to_day();
        coop_players::clear();
        coop_ui::clear_inboxes();
        coop_events::reset_stats();
        coop_clock::config c;
        c.enabled = true;
        c.real_hours_per_day = 24.0;
        c.ticks_per_turn = 10;
        c.solo_fast_forward = false;
        c.per_tick_creatures = false;
        coop_clock::set_config_override( c );
        coop_clock::set_time_source( &time );
        coop_clock::set_intent_provider( &host_input );
        coop_clock::reset();
        coop_clock::reset_stats();
        coop_mode::reset();
        coop_mode::config mc;
        mc.exit_rounds = 50;
        mc.round_timeout_ms = 30000;
        mc.inactive_timeout_ms = 5000;
        coop_mode::set_config_override( mc );
        g->safe_mode = SAFE_MODE_ON;
        coop_mode::safe_settings on;
        on.enabled = true;
        on.proximity = 5;
        for( int slot = 2; slot <= coop_players::max_players; ++slot ) {
            coop_mode::set_remote_settings( slot, on );
        }
        avatar &u = get_avatar();
        u.toggle_trait( trait_DEBUG_NODMG );
        u.set_moves( 0 );
        cfg.make_character = [this]( int slot ) {
            const avatar &u = get_avatar();
            npc &guy = spawn_npc( u.pos_bub().xy() + offsets[slot], "test_talker" );
            guy.set_attitude( NPCATT_NULL );
            const tripoint_abs_ms spawned = guy.pos_abs();
            clear_character( guy );
            guy.setpos( spawned, false );
            guy.set_speed_base( 100 );
            guy.toggle_trait( trait_DEBUG_NODMG );
            return &guy;
        };
    }
    ~combat_fixture() {
        bots.clear();
        if( host ) {
            host->stop();
        }
        host.reset();
        coop_players::set_tick_hooks( nullptr, nullptr );
        coop_players::set_turn_end_hook( nullptr );
        coop_players::set_between_ticks_hook( nullptr );
        coop_ui::set_sink( nullptr );
        coop_players::clear();
        coop_clock::set_intent_provider( nullptr );
        coop_clock::set_time_source( nullptr );
        coop_clock::set_config_override( std::nullopt );
        coop_clock::reset();
        coop_mode::set_config_override( std::nullopt );
        coop_mode::reset();
        if( get_avatar().has_trait( trait_DEBUG_NODMG ) ) {
            get_avatar().toggle_trait( trait_DEBUG_NODMG );
        }
        clear_map();
        g->safe_mode = old_safe_mode;
    }

    void pump() {
        for( std::unique_ptr<bot_client> &b : bots ) {
            b->pump();
        }
    }

    // Host plus (players - 1) remote players, all connected and welcomed.
    void start( int players, uint8_t flags = 0 ) {
        host = std::make_unique<host_session>( hub.host(), cfg );
        host->start();
        for( int i = 2; i <= players; ++i ) {
            bots.push_back( std::make_unique<bot_client>( hub.connect_client(),
                            make_hello( "p" + std::to_string( i ), flags ) ) );
        }
        for( int t = 0; t < 4; ++t ) {
            turn();
        }
        for( std::unique_ptr<bot_client> &b : bots ) {
            REQUIRE( b->welcomed() );
        }
    }

    // One game turn (real time or one combat round). Remote players not in
    // `silent` submit "wait" first, which ends their round in combat mode.
    void turn( const std::set<int> &silent = { -1 }, bool all_silent = false ) {
        pump();
        if( coop_mode::in_combat() && !all_silent ) {
            for( std::unique_ptr<bot_client> &b : bots ) {
                if( !silent.count( b->slot ) ) {
                    b->send_wait();
                }
            }
        }
        g->do_turn();
        pump();
    }

    bot_client &bot( int slot ) {
        for( std::unique_ptr<bot_client> &b : bots ) {
            if( b->slot == slot ) {
                return *b;
            }
        }
        FAIL( "no bot in slot " << slot );
        return *bots.front();
    }

    Character &player( int slot ) {
        Character *c = coop_players::find_player( slot );
        REQUIRE( c != nullptr );
        return *c;
    }

    monster &zombie_near( int slot, const point_rel_ms &d = point_rel_ms( 2, 0 ) ) {
        const tripoint_bub_ms at = player( slot ).pos_bub() + d;
        return spawn_test_monster( "mon_zombie", at );
    }

    // Keeps a monster where it is (it stays a threat but never reaches anyone).
    static void hold( monster &m ) {
        m.set_moves( -100000 );
    }
};

bool all_clients_in( combat_fixture &fx, uint8_t mode )
{
    for( std::unique_ptr<bot_client> &b : fx.bots ) {
        if( !b->last_state || b->last_state->mode != mode ) {
            return false;
        }
    }
    return true;
}

} // namespace

// ---- 1. one player's threat starts combat mode for everyone (1, 2, 4) ----
TEST_CASE( "coop_p16c_one_threat_starts_combat_for_everyone", "[coop_p16c]" )
{
    for( const int players : {
             1, 2, 4
         } ) {
        CAPTURE( players );
        combat_fixture fx;
        fx.start( players );
        fx.turn();
        REQUIRE_FALSE( coop_mode::in_combat() );
        // The threat is near the last player only.
        monster &z = fx.zombie_near( players );
        combat_fixture::hold( z );
        fx.turn();
        CHECK( coop_mode::in_combat() );
        CHECK( coop_mode::origin() == coop_mode::combat_origin::automatic );
        CHECK( coop_mode::threatened( players ) );
        for( int slot = 1; slot < players; ++slot ) {
            CHECK_FALSE( coop_mode::threatened( slot ) );
        }
        fx.turn();
        CHECK( all_clients_in( fx, 1 ) );
    }
}

// ---- 2. Safe Mode off: does not trigger, but joins others' combat ----
TEST_CASE( "coop_p16c_safe_mode_off_player_joins_but_does_not_trigger", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 3 );
    // Player 2 turns Safe Mode off through the protocol.
    settings_msg off;
    off.safe_mode = false;
    off.proximity = 5;
    REQUIRE( fx.bot( 2 ).send_settings( off ) );
    fx.turn();
    REQUIRE_FALSE( coop_mode::settings_of( 2 ).enabled );

    monster &z2 = fx.zombie_near( 2 );
    combat_fixture::hold( z2 );
    for( int t = 0; t < 3; ++t ) {
        fx.turn();
    }
    CHECK( coop_mode::threatened( 2 ) );          // in danger ...
    CHECK_FALSE( coop_mode::in_combat() );        // ... but it does not start combat

    monster &z3 = fx.zombie_near( 3 );
    combat_fixture::hold( z3 );
    fx.turn();
    CHECK( coop_mode::in_combat() );              // player 3's Safe Mode does
    fx.turn();
    REQUIRE( fx.bot( 2 ).last_state );
    CHECK( fx.bot( 2 ).last_state->mode == 1 );   // and player 2 is in it too
}

// ---- 3. personal detection distance and ignore list ----
TEST_CASE( "coop_p16c_personal_distance_and_ignore_list", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 3 );
    settings_msg short_range;
    short_range.safe_mode = true;
    short_range.proximity = 3;
    REQUIRE( fx.bot( 2 ).send_settings( short_range ) );
    fx.turn();
    CHECK( coop_mode::settings_of( 2 ).proximity == 3 );

    // 4 tiles: outside player 2's distance of 3.
    monster &z = fx.zombie_near( 2, point_rel_ms( 4, 0 ) );
    combat_fixture::hold( z );
    for( int t = 0; t < 3; ++t ) {
        fx.turn();
    }
    CHECK_FALSE( coop_mode::threatened( 2 ) );
    CHECK_FALSE( coop_mode::in_combat() );

    // 2 tiles: inside it.
    g->remove_zombie( z );
    monster &z_near = fx.zombie_near( 2, point_rel_ms( 2, 0 ) );
    combat_fixture::hold( z_near );
    fx.turn();
    CHECK( coop_mode::threatened( 2 ) );
    CHECK( coop_mode::in_combat() );

    // Player 3 comes close enough to see the same zombie as a threat.
    Character &p3 = fx.player( 3 );
    p3.setpos( fx.player( 2 ).pos_abs() + tripoint_rel_ms( 0, 2, 0 ), false );
    fx.turn();
    CHECK( coop_mode::threatened( 3 ) );

    // Player 2 ignores it: only player 2 stops counting it.
    const uint32_t seq = fx.bot( 2 ).next_seq;
    fx.bot( 2 ).send_action( input_action::ignore_threats, 0, 0 );
    fx.turn();
    const auto answer = std::find_if( fx.bot( 2 ).results.begin(), fx.bot( 2 ).results.end(),
    [seq]( const input_result_msg & r ) {
        return r.seq == seq;
    } );
    REQUIRE( answer != fx.bot( 2 ).results.end() );
    CHECK( answer->reason == result_reason::threats_ignored );
    CHECK( answer->detail == 1 );
    CHECK_FALSE( coop_mode::threatened( 2 ) );
    CHECK( coop_mode::threatened(
               3 ) );          // one player's ignore list never hides it from another
}

// ---- 4. manual combat does not freeze the world ----
TEST_CASE( "coop_p16c_manual_combat_does_not_freeze_the_world", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 2 );
    fx.bot( 2 ).send_action( input_action::combat_enter, 0, 0 );
    fx.turn();
    REQUIRE( coop_mode::in_combat() );
    CHECK( coop_mode::origin() == coop_mode::combat_origin::manual );
    // A zombie far from everyone keeps moving through the rounds, and world
    // time advances one turn per round.
    monster &z = spawn_test_monster( "mon_zombie", get_avatar().pos_bub() + point_rel_ms( 0, -20 ) );
    const tripoint_abs_ms z_start = z.pos_abs();
    const time_point t0 = calendar::turn;
    for( int r = 0; r < 8; ++r ) {
        fx.turn();
    }
    CHECK( calendar::turn - t0 == 8_turns );
    CHECK( z.pos_abs() != z_start );
    CHECK( coop_mode::round() >= 8 );
}

// ---- 5. automatic combat ends after 50 threat-free rounds ----
// ---- 9. and everyone returns to real time together (1, 2, 4) ----
TEST_CASE( "coop_p16c_automatic_combat_ends_after_50_clear_rounds_for_everyone", "[coop_p16c]" )
{
    for( const int players : {
             1, 2, 4
         } ) {
        CAPTURE( players );
        combat_fixture fx;
        fx.start( players );
        monster &z = fx.zombie_near( 1 );
        combat_fixture::hold( z );
        fx.turn();
        REQUIRE( coop_mode::in_combat() );
        g->remove_zombie( z );
        int rounds = 0;
        while( coop_mode::in_combat() && rounds < 200 ) {
            fx.turn();
            ++rounds;
            if( rounds < 50 ) {
                REQUIRE( coop_mode::in_combat() );
            }
        }
        CHECK( rounds == 50 );
        CHECK_FALSE( coop_mode::in_combat() );
        fx.pump();
        // Every client got the same real-time state with the same epoch.
        CHECK( all_clients_in( fx, 0 ) );
        for( std::unique_ptr<bot_client> &b : fx.bots ) {
            REQUIRE( b->last_state );
            CHECK( b->last_state->epoch == coop_mode::epoch() );
        }
    }
}

// ---- 6. a new threat resets the countdown ----
TEST_CASE( "coop_p16c_new_threat_resets_the_exit_countdown", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 2 );
    monster &z = fx.zombie_near( 2 );
    combat_fixture::hold( z );
    fx.turn();
    REQUIRE( coop_mode::in_combat() );
    g->remove_zombie( z );
    for( int r = 0; r < 30; ++r ) {
        fx.turn();
    }
    REQUIRE( coop_mode::safe_rounds() == 30 );
    monster &z2 = fx.zombie_near( 1 );
    combat_fixture::hold( z2 );
    fx.turn();
    CHECK( coop_mode::safe_rounds() == 0 );
    g->remove_zombie( z2 );
    for( int r = 0; r < 49; ++r ) {
        fx.turn();
    }
    CHECK( coop_mode::in_combat() );        // 30 + 49 clear rounds, but not 50 in a row
    fx.turn();
    CHECK_FALSE( coop_mode::in_combat() );
}

// ---- 7. manual combat never expires on its own ----
TEST_CASE( "coop_p16c_manual_combat_does_not_expire", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 2 );
    REQUIRE( coop_mode::request_manual_combat( 1 ) == coop_mode::request_result::started );
    for( int r = 0; r < 120; ++r ) {
        fx.turn();
    }
    CHECK( coop_mode::in_combat() );
    CHECK( coop_mode::origin() == coop_mode::combat_origin::manual );
    // Entering again changes nothing.
    CHECK( coop_mode::request_manual_combat( 1 ) == coop_mode::request_result::already_in_combat );
}

// ---- 8. manual combat cannot end while anyone is threatened ----
TEST_CASE( "coop_p16c_manual_exit_refused_while_threatened", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 3 );
    fx.bot( 3 ).send_action( input_action::combat_enter, 0, 0 );
    fx.turn();
    REQUIRE( coop_mode::in_combat() );
    monster &z = fx.zombie_near( 2 );
    combat_fixture::hold( z );
    fx.turn();
    // Player 3 (not threatened) asks to leave: refused, player 2 is in danger.
    const uint32_t seq = fx.bot( 3 ).next_seq;
    fx.bot( 3 ).send_action( input_action::combat_exit, 0, 0 );
    fx.turn();
    const auto refused = std::find_if( fx.bot( 3 ).results.begin(), fx.bot( 3 ).results.end(),
    [seq]( const input_result_msg & r ) {
        return r.seq == seq;
    } );
    REQUIRE( refused != fx.bot( 3 ).results.end() );
    CHECK( refused->status == input_status::blocked );
    CHECK( refused->reason == result_reason::combat_threatened );
    CHECK( coop_mode::in_combat() );
    // A threat during manual combat keeps it manual.
    CHECK( coop_mode::origin() == coop_mode::combat_origin::manual );

    g->remove_zombie( z );
    fx.turn();
    fx.bot( 3 ).send_action( input_action::combat_exit, 0, 0 );
    fx.turn();
    CHECK_FALSE( coop_mode::in_combat() );
    fx.pump();
    CHECK( all_clients_in( fx, 0 ) );
}

// ---- 10. shared pause stops the world; 11. [PAUSED] for every player;
// ---- 13. the network keeps working during the host's blocking screen ----
TEST_CASE( "coop_p16c_shared_pause_stops_the_world_for_everyone", "[coop_p16c]" )
{
    for( const int players : {
             1, 2, 4
         } ) {
        CAPTURE( players );
        combat_fixture fx;
        fx.start( players );
        monster &z = spawn_test_monster( "mon_zombie", get_avatar().pos_bub() + point_rel_ms( 0, -20 ) );
        fx.turn();
        const time_point t0 = calendar::turn;
        const tripoint_abs_ms z0 = z.pos_abs();
        std::map<int, tripoint_abs_ms> pos0;
        for( int slot = 1; slot <= players; ++slot ) {
            pos0[slot] = fx.player( slot ).pos_abs();
        }

        // The host opens a menu: the game waits in that screen, so only the
        // input hook runs. A short screen (below the threshold) is no pause.
        fx.time.advance( ms( 100 ) );
        fx.host->background_poll();
        CHECK_FALSE( coop_mode::paused() );
        fx.time.advance( ms( 400 ) );
        fx.host->background_poll();
        REQUIRE( coop_mode::paused() );
        CHECK( coop_mode::indicator_text() == "[PAUSED]" );

        // 11: every client is told, without the host's game continuing.
        fx.pump();
        for( std::unique_ptr<bot_client> &b : fx.bots ) {
            REQUIRE( b->last_state );
            CHECK( b->last_state->paused );
            coop_mode::view v;
            v.paused = b->last_state->paused;
            CHECK( coop_mode::indicator_text( v ) == "[PAUSED]" );
        }

        // 13: inputs sent during the pause are answered at once ("paused").
        for( std::unique_ptr<bot_client> &b : fx.bots ) {
            b->results.clear();
            b->send_move( 1, 0 );
        }
        for( int i = 0; i < 20; ++i ) {
            fx.time.advance( ms( 16 ) );
            fx.host->background_poll();
        }
        fx.pump();
        for( std::unique_ptr<bot_client> &b : fx.bots ) {
            REQUIRE( b->results.size() == 1 );
            CHECK( b->results[0].status == input_status::paused );
            CHECK( b->results[0].reason == result_reason::world_paused );
        }
        // 10: nothing moved, no time passed, for 10 real seconds.
        fx.time.advance( ms( 10000 ) );
        fx.host->background_poll();
        CHECK( calendar::turn == t0 );
        CHECK( z.pos_abs() == z0 );

        // The menu closes: one shared resume, no catch-up, nothing replayed.
        const int64_t slips_before = coop_clock::get_stats().slips;
        fx.turn();
        CHECK_FALSE( coop_mode::paused() );
        CHECK( calendar::turn - t0 == 1_turns );
        CHECK( coop_clock::get_stats().slips == slips_before );
        for( int t = 0; t < 3; ++t ) {
            fx.turn();
        }
        for( int slot = 1; slot <= players; ++slot ) {
            CHECK( fx.player( slot ).pos_abs() == pos0[slot] );
        }
        for( std::unique_ptr<bot_client> &b : fx.bots ) {
            REQUIRE( b->last_state );
            CHECK_FALSE( b->last_state->paused );
        }
    }
}

// ---- 12. old inputs never run after a pause or a change of pace ----
TEST_CASE( "coop_p16c_old_inputs_never_run_after_a_transition", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 2 );
    bot_client &b = fx.bot( 2 );
    Character &p2 = fx.player( 2 );
    fx.turn();

    // (a) An input stamped before a transition is refused, never executed.
    const uint32_t old_epoch = coop_mode::epoch();
    fx.time.advance( ms( 500 ) );
    fx.host->background_poll();         // pause ...
    fx.turn();                          // ... and resume: two transitions
    REQUIRE( coop_mode::epoch() > old_epoch );
    const tripoint_abs_ms before = p2.pos_abs();
    b.results.clear();
    b.epoch_override = old_epoch;
    b.send_move( 0, 1 );
    b.epoch_override.reset();
    for( int t = 0; t < 3; ++t ) {
        fx.turn();
    }
    REQUIRE_FALSE( b.results.empty() );
    CHECK( b.results[0].status == input_status::stale );
    CHECK( b.results[0].reason == result_reason::old_epoch );
    CHECK( p2.pos_abs() == before );

    // (b) Inputs queued in real time (the character is busy) are dropped
    // when combat starts, not executed in the first round.
    p2.set_moves( -400 );
    b.results.clear();
    b.send_move( 0, 1 );
    b.send_move( 0, 1 );
    fx.pump();
    fx.host->poll_between_ticks();
    REQUIRE( fx.host->pending_inputs( 2 ) == 2 );
    REQUIRE( coop_mode::request_manual_combat( 1 ) == coop_mode::request_result::started );
    CHECK( fx.host->pending_inputs( 2 ) == 0 );
    const tripoint_abs_ms queued_from = p2.pos_abs();
    for( int t = 0; t < 6; ++t ) {
        fx.turn( { 2 } );
    }
    fx.pump();
    CHECK( p2.pos_abs() == queued_from );
    CHECK( b.count( input_status::stale ) == 2 );
}

// ---- 14. Safe Mode never opens the look-around view or stops the host ----
TEST_CASE( "coop_p16c_safe_mode_never_opens_look_around", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 1 );
    avatar &u = get_avatar();
    monster &z = spawn_test_monster( "mon_zombie", u.pos_bub() + point_rel_ms( 4, 0 ) );
    combat_fixture::hold( z );
    // Vanilla would open the look-around view after this step ("to go back /
    // to move anyway"); in test mode that would throw. It must not happen.
    u.set_moves( 100 );
    g->mon_info_update();     // vanilla: this would set Safe Mode to "stopped"
    CHECK( g->safe_mode == SAFE_MODE_ON );
    const tripoint_abs_ms from = u.pos_abs();
    CHECK( avatar_action::move( u, get_map(), tripoint_rel_ms( 1, 0, 0 ) ) );
    CHECK( u.pos_abs() == from + tripoint_rel_ms( 1, 0, 0 ) );
    g->mon_info_update();
    CHECK( g->safe_mode != SAFE_MODE_STOP );        // never "stopped"
    // The threat starts combat mode instead.
    fx.turn();
    CHECK( coop_mode::in_combat() );
    u.set_moves( 100 );
    CHECK( avatar_action::move( u, get_map(), tripoint_rel_ms( -1, 0, 0 ) ) );
    CHECK( u.pos_abs() == from );
}

// ---- rounds: who is waited for, timeouts, disconnects ----
TEST_CASE( "coop_p16c_rounds_resolve_immediately_when_everyone_acted", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 4 );
    REQUIRE( coop_mode::request_manual_combat( 1 ) == coop_mode::request_result::started );
    // (The first round's inputs were stamped before the change: refused.)
    fx.turn();
    const coop_clock::time_point t0 = fx.time.now();
    const int64_t timeouts = coop_clock::get_stats().round_timeouts;
    for( int r = 0; r < 5; ++r ) {
        fx.turn();
    }
    // Everybody submitted before each round: no waiting at all.
    CHECK( fx.time.now() - t0 < ms( 100 ) );
    CHECK( coop_clock::get_stats().round_timeouts == timeouts );
}

TEST_CASE( "coop_p16c_silent_player_times_out_then_counts_as_inactive", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 2 );
    REQUIRE( coop_mode::request_manual_combat( 1 ) == coop_mode::request_result::started );
    // Make the clients see the change first, so the first round's "wait" is
    // valid and nobody starts with a timeout.
    fx.host->poll_between_ticks();
    fx.turn();
    REQUIRE( coop_clock::get_stats().round_timeouts == 0 );
    Character &p2 = fx.player( 2 );
    const tripoint_abs_ms p2_pos = p2.pos_abs();
    const auto round_time = [&]() {
        const coop_clock::time_point t0 = fx.time.now();
        fx.turn( { 2 } );
        return fx.time.now() - t0;
    };
    // 30 s window twice, then 5 s while inactive; the player holds position.
    CHECK( round_time() >= ms( 30000 ) );
    CHECK( round_time() >= ms( 30000 ) );
    const coop_clock::duration third = round_time();
    CHECK( third >= ms( 5000 ) );
    CHECK( third < ms( 6000 ) );
    CHECK( p2.pos_abs() == p2_pos );
    CHECK( coop_clock::get_stats().round_timeouts == 3 );
    // Acting again clears it: the full window is back.
    fx.turn();
    CHECK( round_time() >= ms( 30000 ) );
}

TEST_CASE( "coop_p16c_disconnected_player_never_blocks_a_round", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 3 );
    REQUIRE( coop_mode::request_manual_combat( 1 ) == coop_mode::request_result::started );
    fx.turn();
    fx.bot( 3 ).leave();
    fx.turn();
    REQUIRE_FALSE( fx.host->slot_connected( 3 ) );
    const coop_clock::time_point t0 = fx.time.now();
    for( int r = 0; r < 3; ++r ) {
        fx.turn( { 3 } );
    }
    CHECK( fx.time.now() - t0 < ms( 100 ) );
}

TEST_CASE( "coop_p16c_every_player_who_can_act_is_waited_for", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 3 );
    monster &z = fx.zombie_near( 2 );
    combat_fixture::hold( z );
    fx.turn();
    REQUIRE( coop_mode::in_combat() );
    REQUIRE_FALSE( coop_mode::threatened( 3 ) );
    // Everybody acts: no waiting.
    const coop_clock::time_point t0 = fx.time.now();
    for( int r = 0; r < 3; ++r ) {
        fx.turn();
    }
    CHECK( fx.time.now() - t0 < ms( 100 ) );
    // Player 3 is far from the threat but able to act: the round still gives
    // them their time (06 §9.1), it does not resolve without them.
    const coop_clock::time_point t1 = fx.time.now();
    fx.turn( { 3 } );
    CHECK( fx.time.now() - t1 >= ms( 30000 ) );
    // A player paying off a long action is not waited for.
    fx.player( 3 ).set_moves( -1000 );
    const coop_clock::time_point t2 = fx.time.now();
    fx.turn( { 3 } );
    CHECK( fx.time.now() - t2 < ms( 100 ) );
}

TEST_CASE( "coop_p16c_no_extra_moves_after_combat", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 2 );
    REQUIRE( coop_mode::request_manual_combat( 1 ) == coop_mode::request_result::started );
    for( int r = 0; r < 5; ++r ) {
        fx.turn( { 2 }, true );    // nobody submits: everyone times out and holds
    }
    REQUIRE( coop_mode::request_exit( 2 ) == coop_mode::request_result::ended );
    // No moves were banked by the slow rounds.
    CHECK( fx.player( 2 ).get_moves() <= fx.player( 2 ).get_speed() );
    CHECK( get_avatar().get_moves() <= get_avatar().get_speed() );
    fx.turn();
    CHECK_FALSE( coop_mode::in_combat() );
}

// ---- P1-6c follow-up: one player's long action or repeated passing must
// not lock another player out of the shared rounds ----
TEST_CASE( "coop_p16c_long_host_action_does_not_lock_out_the_client", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 2 );
    // Only the host is threatened; the client is far away.
    monster &z = fx.zombie_near( 1 );
    combat_fixture::hold( z );
    fx.turn();
    REQUIRE( coop_mode::in_combat() );
    REQUIRE( coop_mode::threatened( 1 ) );
    REQUIRE_FALSE( coop_mode::threatened( 2 ) );
    fx.turn();
    // The host starts an action costing seven rounds of moves.
    fx.host_input.long_action = 700;
    fx.turn();
    REQUIRE( get_avatar().get_moves() < -400 );
    // While the host pays that off, every round still waits for the client:
    // a client that has not acted yet is given its full time to act.
    for( int r = 0; r < 4; ++r ) {
        CAPTURE( r );
        const coop_clock::time_point t0 = fx.time.now();
        fx.turn( { 2 } );
        CHECK( fx.time.now() - t0 >= ms( 5000 ) );
    }
    // And when the client acts, it acts once in each of those rounds.
    Character &p2 = fx.player( 2 );
    for( int r = 0; r < 2; ++r ) {
        const tripoint_abs_ms before = p2.pos_abs();
        fx.pump();
        fx.bot( 2 ).send_move( 0, ( r % 2 == 0 ) ? 1 : -1 );
        g->do_turn();
        fx.pump();
        CHECK( p2.pos_abs() != before );
    }
}

TEST_CASE( "coop_p16c_repeated_host_passing_waits_for_the_client", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 2 );
    monster &z = fx.zombie_near( 1 );
    combat_fixture::hold( z );
    fx.turn();
    REQUIRE( coop_mode::in_combat() );
    fx.turn();
    // The host ends its round at once, every round; the client has not acted.
    const uint32_t round0 = coop_mode::round();
    const coop_clock::time_point t0 = fx.time.now();
    fx.turn( { 2 } );
    // One host pass is one round, and that round waited for the client.
    CHECK( coop_mode::round() == round0 + 1 );
    CHECK( fx.time.now() - t0 >= ms( 5000 ) );
}

// ---- P1-6c follow-up: the client shows the host's world ----

TEST_CASE( "coop_p16c_client_clock_shows_the_hosts_turn_during_the_turn", "[coop_p16c]" )
{
    for( const int players : {
             2, 4
         } ) {
        CAPTURE( players );
        combat_fixture fx;
        fx.start( players, hello_want_map );
        int checks = 0;
        int behind = 0;
        // While the host's turn runs (the scheduler asks the host for an
        // action), every client already has that turn.
        fx.host_input.on_act = [&]() {
            fx.pump();
            for( std::unique_ptr<bot_client> &b : fx.bots ) {
                REQUIRE( b->last_state );
                ++checks;
                if( b->last_state->turn != to_turns<int64_t>( calendar::turn - calendar::turn_zero ) ) {
                    ++behind;
                }
            }
        };
        for( int t = 0; t < 10; ++t ) {
            get_avatar().set_moves( 0 );
            fx.turn();
        }
        fx.host_input.on_act = nullptr;
        CHECK( checks > 0 );
        CHECK( behind == 0 );
    }
}

TEST_CASE( "coop_p16c_client_gets_hosts_place_weather_and_appearance", "[coop_p16c]" )
{
    for( const int players : {
             2, 4
         } ) {
        CAPTURE( players );
        combat_fixture fx;
        fx.start( players, hello_want_map );
        // Make the host's character distinctive: a hat and a wielded item.
        item hat( itype_id( "hat_ball" ) );
        get_avatar().wear_item( hat, false );
        get_avatar().set_wielded_item( item( itype_id( "knife_hunting" ) ) );
        fx.turn();
        fx.turn();
        const weather_manager &w = get_weather();
        for( std::unique_ptr<bot_client> &b : fx.bots ) {
            CAPTURE( b->slot );
            // Weather.
            REQUIRE( b->last_state );
            CHECK( b->last_state->weather == w.weather_id.str() );
            CHECK( b->last_state->temperature_mk ==
                   static_cast<int32_t>( units::to_kelvin( w.temperature ) * 1000.0f ) );
            CHECK( b->last_state->windspeed == w.windspeed );
            // Place: the overmap around this player is the host's.
            REQUIRE( b->last_overmap );
            const tripoint_abs_omt omt = fx.player( b->slot ).pos_abs_omt();
            CHECK( b->last_overmap->x == omt.x() );
            CHECK( b->last_overmap->y == omt.y() );
            const overmap_msg &om = *b->last_overmap;
            const size_t centre = om.cells.size() / 2;
            CHECK( om.ids[om.cells[centre]] == overmap_buffer.ter( omt ).id().str() );
            // Every player's appearance, and applying it gives the same
            // tileset overlays (what the screen draws) as the host's character.
            for( int slot = 1; slot <= players; ++slot ) {
                CAPTURE( slot );
                REQUIRE( b->looks.count( slot ) );
                const appearance_msg &a = b->looks.at( slot );
                const Character &truth = fx.player( slot );
                CHECK( a.male == truth.male );
                npc &copy = spawn_npc( get_avatar().pos_bub().xy() + point_rel_ms( -20, 3 * slot ),
                                       "test_talker" );
                coop_client::apply_look_for_tests( copy, a );
                CHECK( copy.male == truth.male );
                const auto overlays = []( const Character & c ) {
                    std::string out;
                    for( const auto &o : c.get_overlay_ids() ) {
                        out += o.first + ( o.second.empty() ? "" : "/" + o.second ) + " ";
                    }
                    return out;
                };
                CHECK( overlays( copy ) == overlays( truth ) );
            }
            const appearance_msg &host_look = b->looks.at( 1 );
            CHECK( std::any_of( host_look.worn.begin(), host_look.worn.end(), []( const std::string & w ) {
                return w.rfind( "hat_ball", 0 ) == 0;   // "hat_ball" or "hat_ball|variant"
            } ) );
            CHECK( host_look.wielded == "knife_hunting" );
        }
    }
}

TEST_CASE( "coop_p16c_client_is_told_about_attacks_and_death", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 3, hello_want_map );
    Character &p2 = fx.player( 2 );
    p2.toggle_trait( trait_DEBUG_NODMG );   // this player can be hurt
    monster &z = fx.zombie_near( 2 );
    combat_fixture::hold( z );
    fx.bot( 2 ).logs.clear();
    fx.bot( 3 ).logs.clear();
    // An authoritative hit by the zombie on the host.
    p2.apply_damage( &z, bodypart_id( "torso" ), 7 );
    fx.turn();
    const auto has = []( const std::vector<log_msg> &logs, const std::string & part ) {
        return std::any_of( logs.begin(), logs.end(), [&]( const log_msg & l ) {
            return l.text.find( part ) != std::string::npos;
        } );
    };
    CHECK( has( fx.bot( 2 ).logs, "hits your" ) );
    CHECK( has( fx.bot( 2 ).logs, "7 damage" ) );
    // The death, from the host, with the killer.
    p2.die( &get_map(), &z );
    fx.turn();
    CHECK( has( fx.bot( 2 ).logs, "You were killed by" ) );
    CHECK( has( fx.bot( 3 ).logs, "was killed by" ) );
    REQUIRE( fx.bot( 2 ).state_of( 2 ) );
    CHECK_FALSE( fx.bot( 2 ).state_of( 2 )->alive );
}

TEST_CASE( "coop_p16c_ground_item_pickup_stays_synchronized", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 2, hello_want_map );
    map &here = get_map();
    const tripoint_bub_ms spot = get_avatar().pos_bub() + point_rel_ms( 1, 1 );
    here.add_item( spot, item( itype_id( "rock" ) ) );
    fx.turn();
    fx.turn();
    const tripoint_abs_sm sm = project_to<coords::sm>( here.get_abs( spot ) );
    const auto item_on_client = [&]() {
        const auto it = fx.bot( 2 ).chunks.find( std::make_tuple( sm.x(), sm.y(), sm.z() ) );
        REQUIRE( it != fx.bot( 2 ).chunks.end() );
        const tripoint_abs_ms origin = project_to<coords::ms>( sm );
        const tripoint_rel_ms d = here.get_abs( spot ) - origin;
        return it->second.tiles[d.y() * chunk_size + d.x()].item != 0;
    };
    CHECK( item_on_client() );
    // The host picks it up: gone on the client after the next update.
    get_avatar().i_add( here.i_at( spot ).only_item() );
    here.i_clear( spot );
    fx.turn();
    CHECK_FALSE( item_on_client() );
}

TEST_CASE( "coop_p16c_clients_are_told_when_the_host_dies", "[coop_p16c]" )
{
    combat_fixture fx;
    fx.start( 4, hello_want_map );
    for( std::unique_ptr<bot_client> &b : fx.bots ) {
        b->logs.clear();
    }
    // The event vanilla sends when the avatar dies (game::is_game_over()).
    get_event_bus().send<event_type::character_dies>( get_avatar().getID() );
    fx.pump();
    for( std::unique_ptr<bot_client> &b : fx.bots ) {
        CAPTURE( b->slot );
        CHECK( std::any_of( b->logs.begin(), b->logs.end(), []( const log_msg & l ) {
            return l.text.find( "(the host) has died" ) != std::string::npos;
        } ) );
    }
}

// A character killed directly (npc::die() while its HP are above zero) dies
// even when PREVENT_DEATH hooks are loaded: they are offered only to a body
// in a dead state, as for the vanilla avatar. (Windows CI found this through
// test order: an earlier test leaves such a hook loaded.)
TEST_CASE( "coop_p16c_direct_kill_is_not_cancelled_by_death_prevention_hooks", "[coop_p16c]" )
{
    // A PREVENT_DEATH hook that never applies to this player.
    JsonValue jv = json_loader::from_string( R"({ "id": "coop_p16c_never_revive",
        "eoc_type": "PREVENT_DEATH",
        "condition": { "math": [ "u_coop_p16c_never_revive == 1" ] },
        "effect": [ "u_prevent_death" ] })" );
    effect_on_conditions::load_inline_eoc( jv, "coop_combat_test" );
    finalize_conditions();
    combat_fixture fx;
    fx.start( 3, hello_want_map );
    Character &p2 = fx.player( 2 );
    p2.toggle_trait( trait_DEBUG_NODMG );
    monster &z = fx.zombie_near( 2 );
    combat_fixture::hold( z );
    p2.apply_damage( &z, bodypart_id( "torso" ), 3 );
    fx.turn();
    fx.bot( 2 ).logs.clear();
    fx.bot( 3 ).logs.clear();
    REQUIRE_FALSE( p2.is_dead_state() );
    p2.die( &get_map(), &z );
    fx.turn();
    CHECK( coop_players::get_life_state( 2 ) == coop_players::life_state::dead );
    const auto has = []( const std::vector<log_msg> &logs, const std::string & part ) {
        return std::any_of( logs.begin(), logs.end(), [&]( const log_msg & l ) {
            return l.text.find( part ) != std::string::npos;
        } );
    };
    CHECK( has( fx.bot( 2 ).logs, "You were killed by" ) );
    CHECK( has( fx.bot( 3 ).logs, "was killed by" ) );
    REQUIRE( fx.bot( 2 ).state_of( 2 ) );
    CHECK_FALSE( fx.bot( 2 ).state_of( 2 )->alive );
}
