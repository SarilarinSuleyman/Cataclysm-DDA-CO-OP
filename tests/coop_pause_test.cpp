// Co-op: the shared pause, and aiming a ranged weapon as a shared pause
// (docs/coop/P1-6d_ranged_pause.md; the pause itself: P1-6c), plus the
// client sync checks of the P1-6c follow-up (clock, place, weather, looks,
// combat log, deaths, ground items, corpses, client map loading).
//
// Host plus up to three remote players over the in-memory transport, with
// the real host session and scheduler. Time is simulated (fake_time).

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
#include "mapbuffer.h"
#include "debug.h"
#include "monster.h"
#include "mtype.h"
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

// The host's player never acts by itself (the tests drive the remote
// players); `on_act` runs whenever the scheduler asks the host for an action.
class scripted_host : public coop_clock::intent_provider
{
    public:
        std::function<void()> on_act;
        coop_clock::action_result act( avatar & ) override {
            if( on_act ) {
                on_act();
            }
            return coop_clock::action_result::idle;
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

struct pause_fixture {
    fake_time time;
    scripted_host host_input;
    override_option no_autosave{ "AUTOSAVE", "false" };
    // While a player's aiming holds the pause, the scheduler calls this
    // instead of the host's key loop (each call is 16 ms of host time).
    std::function<void()> on_paused;
    int paused_polls = 0;
    coop_session::host_config cfg;
    loopback_hub hub;
    std::unique_ptr<host_session> host;
    std::vector<std::unique_ptr<bot_client>> bots;
    // Players 2-4 stand 12 tiles from the host and from each other.
    std::map<int, point_rel_ms> offsets = { { 2, { 12, 0 } }, { 3, { -12, 0 } }, { 4, { 0, 12 } } };

    pause_fixture() {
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
        coop_clock::set_paused_host_hook( [this]() {
            time.advance( ms( 16 ) );
            pump();
            ++paused_polls;
            if( on_paused ) {
                on_paused();
            }
            if( paused_polls > 100000 ) {
                FAIL( "the held pause never ended" );
                coop_mode::leave_pause();
            }
        } );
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
    ~pause_fixture() {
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
        coop_clock::set_paused_host_hook( nullptr );
        coop_mode::reset();
        if( get_avatar().has_trait( trait_DEBUG_NODMG ) ) {
            get_avatar().toggle_trait( trait_DEBUG_NODMG );
        }
        clear_map();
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

    // One game turn.
    void turn() {
        pump();
        g->do_turn();
        pump();
    }

    // The host receives what the clients sent and answers (between ticks).
    void host_poll() {
        pump();
        host->poll_between_ticks();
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

} // namespace

// ---- the shared pause (a host screen) ----
TEST_CASE( "coop_p16c_shared_pause_stops_the_world_for_everyone", "[coop_p16c]" )
{
    for( const int players : {
             1, 2, 4
         } ) {
        CAPTURE( players );
        pause_fixture fx;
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
        CHECK( coop_mode::indicator_text() == "GAME PAUSED" );

        // 11: every client is told, without the host's game continuing.
        fx.pump();
        for( std::unique_ptr<bot_client> &b : fx.bots ) {
            REQUIRE( b->last_state );
            CHECK( b->last_state->paused );
            coop_mode::view v;
            v.paused = b->last_state->paused;
            CHECK( coop_mode::indicator_text( v ) == "GAME PAUSED" );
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

// ---- old inputs never run after a pause ----
TEST_CASE( "coop_p16c_old_inputs_never_run_after_a_transition", "[coop_p16c]" )
{
    pause_fixture fx;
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

}

// ---- no combat mode: a threat changes nothing about the pace ----
TEST_CASE( "coop_p16d_threats_never_pause_or_slow_the_world", "[coop_p16c][coop_p16d]" )
{
    pause_fixture fx;
    fx.start( 2 );
    monster &z = fx.zombie_near( 1, point_rel_ms( 4, 0 ) );
    pause_fixture::hold( z );
    monster &z2 = fx.zombie_near( 2, point_rel_ms( 3, 0 ) );
    pause_fixture::hold( z2 );
    const time_point t0 = calendar::turn;
    const coop_clock::time_point real0 = fx.time.now();
    const uint32_t epoch0 = coop_mode::epoch();
    for( int t = 0; t < 10; ++t ) {
        fx.turn();
    }
    // Real time, one turn per real second (24 h days), and no pause.
    CHECK( calendar::turn - t0 == 10_turns );
    CHECK( fx.time.now() - real0 <= ms( 10100 ) );
    CHECK_FALSE( coop_mode::paused() );
    CHECK( coop_mode::epoch() == epoch0 );
    // The threatened remote player moves at once, as in normal play.
    Character &p2 = fx.player( 2 );
    const tripoint_abs_ms before = p2.pos_abs();
    fx.bot( 2 ).send_move( 0, 1 );
    fx.turn();
    CHECK( p2.pos_abs() == before + tripoint_rel_ms( 0, 1, 0 ) );
    REQUIRE( fx.bot( 2 ).last_state );
    CHECK_FALSE( fx.bot( 2 ).last_state->paused );
}

// ---- P1-6c follow-up: the client shows the host's world ----

TEST_CASE( "coop_p16c_client_clock_shows_the_hosts_turn_during_the_turn", "[coop_p16c]" )
{
    for( const int players : {
             2, 4
         } ) {
        CAPTURE( players );
        pause_fixture fx;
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
        pause_fixture fx;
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
    pause_fixture fx;
    fx.start( 3, hello_want_map );
    Character &p2 = fx.player( 2 );
    p2.toggle_trait( trait_DEBUG_NODMG );   // this player can be hurt
    monster &z = fx.zombie_near( 2 );
    pause_fixture::hold( z );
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
    pause_fixture fx;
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
    pause_fixture fx;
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
    effect_on_conditions::load_inline_eoc( jv, "coop_pause_test" );
    finalize_conditions();
    pause_fixture fx;
    fx.start( 3, hello_want_map );
    Character &p2 = fx.player( 2 );
    p2.toggle_trait( trait_DEBUG_NODMG );
    monster &z = fx.zombie_near( 2 );
    pause_fixture::hold( z );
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

// ---- P1-6d: aiming a ranged weapon is a shared pause ----

namespace
{

const itype_id itype_glock_19( "glock_19" );

bool all_see_aiming( pause_fixture &fx, int holder )
{
    for( std::unique_ptr<bot_client> &b : fx.bots ) {
        if( !b->last_state || !b->last_state->paused ||
            b->last_state->pause_reason != static_cast<uint8_t>( coop_mode::pause_reason::aiming ) ||
            b->last_state->pause_holder != holder ) {
            return false;
        }
    }
    return true;
}

std::optional<input_result_msg> last_result( bot_client &b )
{
    if( b.results.empty() ) {
        return std::nullopt;
    }
    return b.results.back();
}

} // namespace

TEST_CASE( "coop_p16d_aiming_pauses_the_world_for_everyone", "[coop_p16c][coop_p16d]" )
{
    for( const int players : {
             2, 4
         } ) {
        CAPTURE( players );
        pause_fixture fx;
        fx.start( players );
        arm_shooter( fx.player( 2 ), itype_glock_19 );
        monster &z = spawn_test_monster( "mon_zombie", get_avatar().pos_bub() + point_rel_ms( 0, -20 ) );
        fx.turn();
        const time_point t0 = calendar::turn;
        const tripoint_abs_ms z0 = z.pos_abs();
        std::map<int, tripoint_abs_ms> pos0;
        for( int slot = 1; slot <= players; ++slot ) {
            pos0[slot] = fx.player( slot ).pos_abs();
        }

        // Player 2 starts aiming: the world pauses for everyone at once.
        bot_client &shooter = fx.bot( 2 );
        shooter.send_action( input_action::aim_begin, 0, 0 );
        fx.host_poll();
        REQUIRE( coop_mode::paused() );
        CHECK( coop_mode::reason() == coop_mode::pause_reason::aiming );
        CHECK( coop_mode::holder() == 2 );
        REQUIRE( last_result( shooter ) );
        CHECK( last_result( shooter )->reason == result_reason::aiming );
        CHECK( all_see_aiming( fx, 2 ) );
        // Every screen says so (host and clients).
        CHECK( coop_mode::indicator_text() == "GAME PAUSED - P2 is aiming" );
        coop_mode::view v;
        v.paused = shooter.last_state->paused;
        v.reason = static_cast<coop_mode::pause_reason>( shooter.last_state->pause_reason );
        v.holder = shooter.last_state->pause_holder;
        CHECK( coop_mode::indicator_text( v ) == "GAME PAUSED - P2 is aiming" );

        // The game loop holds: 10 real seconds pass, nothing moves, no world
        // time passes; everyone else's inputs are answered "paused".
        // (do_turn() starts a new turn before its first tick; the hold starts
        // at that tick, so time is measured from the first held poll.)
        int asked = 0;
        time_point held_at = calendar::turn;
        tripoint_abs_ms z_held = z0;
        fx.on_paused = [&]() {
            if( fx.paused_polls == 1 ) {
                held_at = calendar::turn;
                z_held = z.pos_abs();
            }
            if( fx.paused_polls == 5 ) {
                for( std::unique_ptr<bot_client> &b : fx.bots ) {
                    if( b->slot != 2 ) {
                        b->results.clear();
                        b->send_move( 1, 0 );
                        ++asked;
                    }
                }
            }
            if( fx.paused_polls == 625 ) {     // 10 s
                CHECK( calendar::turn == held_at );
                CHECK( held_at - t0 <= 1_turns );
                CHECK( z.pos_abs() == z_held );
                for( int slot = 1; slot <= players; ++slot ) {
                    CHECK( fx.player( slot ).pos_abs() == pos0[slot] );
                }
                for( std::unique_ptr<bot_client> &b : fx.bots ) {
                    if( b->slot != 2 ) {
                        REQUIRE( b->results.size() == 1 );
                        CHECK( b->results[0].status == input_status::paused );
                    }
                }
                shooter.send_action( input_action::aim_end, 0, 0 );
            }
        };
        const int64_t slips_before = coop_clock::get_stats().slips;
        fx.turn();
        fx.on_paused = nullptr;
        CHECK( asked == players - 2 );
        CHECK( fx.paused_polls >= 625 );
        // Cancelling ended the pause for everyone: no catch-up, nothing replayed.
        CHECK_FALSE( coop_mode::paused() );
        CHECK( calendar::turn - t0 <= 1_turns );
        CHECK( coop_clock::get_stats().slips == slips_before );
        for( int t = 0; t < 3; ++t ) {
            fx.turn();
        }
        for( int slot = 2; slot <= players; ++slot ) {
            CHECK( fx.player( slot ).pos_abs() == pos0[slot] );
        }
        for( std::unique_ptr<bot_client> &b : fx.bots ) {
            REQUIRE( b->last_state );
            CHECK_FALSE( b->last_state->paused );
        }
        CHECK( calendar::turn > t0 + 2_turns );     // time runs again
    }
}

TEST_CASE( "coop_p16d_firing_shoots_on_the_host_and_resumes", "[coop_p16c][coop_p16d]" )
{
    pause_fixture fx;
    fx.start( 3 );
    Character &p2 = fx.player( 2 );
    arm_shooter( p2, itype_glock_19 );
    monster &z = fx.zombie_near( 2, point_rel_ms( 4, 0 ) );
    pause_fixture::hold( z );
    fx.turn();
    const int ammo0 = p2.get_wielded_item()->ammo_remaining( );
    REQUIRE( ammo0 > 0 );
    bot_client &shooter = fx.bot( 2 );
    shooter.send_action( input_action::aim_begin, 0, 0 );
    fx.host_poll();
    REQUIRE( coop_mode::paused() );
    // The shot: executed by the host's simulation, then the game continues.
    shooter.send_fire( 4, 0 );
    fx.host_poll();
    REQUIRE( last_result( shooter ) );
    CHECK( last_result( shooter )->status == input_status::applied );
    CHECK( last_result( shooter )->reason == result_reason::fired );
    CHECK( last_result( shooter )->detail == 1 );
    CHECK( p2.get_wielded_item()->ammo_remaining( ) == ammo0 - 1 );
    CHECK_FALSE( coop_mode::paused() );
    fx.turn();
    for( std::unique_ptr<bot_client> &b : fx.bots ) {
        REQUIRE( b->last_state );
        CHECK_FALSE( b->last_state->paused );
    }
    // The other client still cannot fire for player 2, and a second shot
    // needs a new aim (and so a new pause).
    shooter.results.clear();
    shooter.send_fire( 4, 0 );
    fx.turn();
    CHECK( p2.get_wielded_item()->ammo_remaining( ) == ammo0 - 1 );
    REQUIRE( last_result( shooter ) );
    CHECK( last_result( shooter )->reason == result_reason::not_aiming );
}

TEST_CASE( "coop_p16d_aiming_refusals_and_disconnect", "[coop_p16c][coop_p16d]" )
{
    pause_fixture fx;
    fx.start( 3 );
    bot_client &b2 = fx.bot( 2 );
    bot_client &b3 = fx.bot( 3 );
    // No ranged weapon: refused, no pause.
    b2.send_action( input_action::aim_begin, 0, 0 );
    fx.host_poll();
    REQUIRE( last_result( b2 ) );
    CHECK( last_result( b2 )->reason == result_reason::no_gun );
    CHECK_FALSE( coop_mode::paused() );

    arm_shooter( fx.player( 2 ), itype_glock_19 );
    arm_shooter( fx.player( 3 ), itype_glock_19 );
    fx.turn();
    b2.send_action( input_action::aim_begin, 0, 0 );
    fx.host_poll();
    REQUIRE( coop_mode::paused() );
    // Another player cannot take over, cancel or fire in this pause.
    b3.send_action( input_action::aim_begin, 0, 0 );
    fx.host_poll();
    REQUIRE( last_result( b3 ) );
    CHECK( last_result( b3 )->status == input_status::paused );
    b3.send_action( input_action::aim_end, 0, 0 );
    b3.send_fire( 3, 0 );
    fx.host_poll();
    CHECK( coop_mode::paused() );
    CHECK( coop_mode::holder() == 2 );
    CHECK( b3.count( input_status::paused ) == 3 );
    // Out of range: refused, and the pause ends with the attempt.
    b2.send_fire( 50, 0 );
    fx.host_poll();
    REQUIRE( last_result( b2 ) );
    CHECK( last_result( b2 )->reason == result_reason::out_of_range );
    CHECK_FALSE( coop_mode::paused() );

    // The aiming player disconnects: the pause ends for everyone else.
    fx.turn();
    b2.send_action( input_action::aim_begin, 0, 0 );
    fx.host_poll();
    REQUIRE( coop_mode::paused() );
    b2.leave();
    fx.host_poll();
    CHECK_FALSE( coop_mode::paused() );
    fx.turn();
    REQUIRE( b3.last_state );
    CHECK_FALSE( b3.last_state->paused );

    // The host's own screen during a player's aim keeps the aiming pause
    // (the host's return does not end it), and its end resumes everyone.
    b3.send_action( input_action::aim_begin, 0, 0 );
    fx.host_poll();
    REQUIRE( coop_mode::paused() );
    fx.time.advance( ms( 500 ) );
    fx.host->background_poll();
    CHECK( coop_mode::reason() == coop_mode::pause_reason::aiming );
    fx.host_poll();          // the host's game continues
    CHECK( coop_mode::paused() );
    CHECK( coop_mode::holder() == 3 );
    b3.send_action( input_action::aim_end, 0, 0 );
    fx.host_poll();
    CHECK_FALSE( coop_mode::paused() );
}

// ---- a client's map loading: blank submaps are filed where loadn() looks ----
// The client never runs map generation (bcb70c33); the blank submaps it files
// instead were saved under the generating map's stale origin, so loadn()
// reported "failed to generate a submap" (seen at z = -10).
TEST_CASE( "coop_p16d_client_map_loading_files_submaps_at_the_right_place",
           "[coop_p16c][coop_p16d]" )
{
    clear_map();
    coop_mode::set_client_process( true );
    // (Not named "far": windows.h defines that as an empty macro.)
    const tripoint_abs_omt distant( 400, 400, 0 );
    std::string errors;
    errors = capture_debugmsg_during( [&]() {
        for( int i = 0; i < 2; ++i ) {
            tinymap tm;
            tm.load( distant + point_rel_omt( 3 * i, 0 ), false );
        }
    } );
    coop_mode::set_client_process( false );
    CHECK( errors.empty() );
    for( int z = -OVERMAP_DEPTH; z <= OVERMAP_HEIGHT; ++z ) {
        CAPTURE( z );
        const tripoint_abs_sm sm = project_to<coords::sm>( tripoint_abs_omt( distant.xy(), z ) );
        CHECK( MAPBUFFER.lookup_submap( sm ) != nullptr );
        CHECK( MAPBUFFER.lookup_submap( sm + point_rel_sm( 1, 1 ) ) != nullptr );
    }
    clear_map();
}

// ---- corpses look the same on the client as on the host ----
TEST_CASE( "coop_p16d_corpse_is_sent_with_its_monster", "[coop_p16c][coop_p16d]" )
{
    pause_fixture fx;
    fx.start( 2, hello_want_map );
    map &here = get_map();
    const tripoint_bub_ms spot = get_avatar().pos_bub() + point_rel_ms( 2, 1 );
    here.add_item( spot, item::make_corpse( mtype_id( "mon_zombie" ), calendar::turn ) );
    fx.turn();
    fx.turn();
    const tripoint_abs_sm sm = project_to<coords::sm>( here.get_abs( spot ) );
    const auto it = fx.bot( 2 ).chunks.find( std::make_tuple( sm.x(), sm.y(), sm.z() ) );
    REQUIRE( it != fx.bot( 2 ).chunks.end() );
    const map_chunk_msg chunk = it->second;
    const tripoint_rel_ms d = here.get_abs( spot ) - project_to<coords::ms>( sm );
    const chunk_tile &t = chunk.tiles[d.y() * chunk_size + d.x()];
    REQUIRE( t.item > 0 );
    CHECK( chunk.items[t.item - 1] == "corpse|mon_zombie" );
    // What the client writes into its map is that monster's corpse (drawn as
    // corpse_mon_zombie), not a generic one (drawn as a gore pile).
    here.i_clear( spot );
    REQUIRE( coop_client::write_map_chunk( chunk ) );
    const map_stack items = here.i_at( spot );
    REQUIRE( items.size() == 1 );
    const item &shown = *items.begin();
    REQUIRE( shown.is_corpse() );
    REQUIRE( shown.get_mtype() != nullptr );
    CHECK( shown.get_mtype()->id == mtype_id( "mon_zombie" ) );
}

// The aiming player's shot or cancel sent while the host is inside a screen
// is kept and applied when the host's game continues (the pause cannot be
// left on); and stopping the session ends any pause.
TEST_CASE( "coop_p16d_aim_pause_never_outlives_its_owner", "[coop_p16c][coop_p16d]" )
{
    for( const input_action last : {
             input_action::fire, input_action::aim_end
         } ) {
        CAPTURE( static_cast<int>( last ) );
        pause_fixture fx;
        fx.start( 3 );
        Character &p2 = fx.player( 2 );
        arm_shooter( p2, itype_glock_19 );
        monster &z = fx.zombie_near( 2, point_rel_ms( 4, 0 ) );
        pause_fixture::hold( z );
        fx.turn();
        const int ammo0 = p2.get_wielded_item()->ammo_remaining( );
        bot_client &shooter = fx.bot( 2 );
        shooter.send_action( input_action::aim_begin, 0, 0 );
        fx.host_poll();
        REQUIRE( coop_mode::holder() == 2 );
        // The host opens a menu during the aim ...
        fx.time.advance( ms( 500 ) );
        fx.host->background_poll();
        // ... and the shot (or cancel) arrives while it is open.
        shooter.results.clear();
        if( last == input_action::fire ) {
            shooter.send_fire( 4, 0 );
        } else {
            shooter.send_action( input_action::aim_end, 0, 0 );
        }
        fx.pump();
        for( int i = 0; i < 10; ++i ) {
            fx.time.advance( ms( 16 ) );
            fx.host->background_poll();
        }
        fx.pump();
        CHECK( coop_mode::paused() );               // nothing runs inside the screen
        CHECK( p2.get_wielded_item()->ammo_remaining( ) == ammo0 );
        CHECK( shooter.results.empty() );
        // The host's game continues: the held shot or cancel ends the pause.
        fx.host_poll();
        CHECK_FALSE( coop_mode::paused() );
        REQUIRE( last_result( shooter ) );
        if( last == input_action::fire ) {
            CHECK( last_result( shooter )->reason == result_reason::fired );
            CHECK( p2.get_wielded_item()->ammo_remaining( ) == ammo0 - 1 );
        } else {
            CHECK( last_result( shooter )->status == input_status::applied );
            CHECK( p2.get_wielded_item()->ammo_remaining( ) == ammo0 );
        }
        fx.turn();
        for( std::unique_ptr<bot_client> &b : fx.bots ) {
            REQUIRE( b->last_state );
            CHECK_FALSE( b->last_state->paused );
        }
    }
    // Stopping the session (the host's game ends) during an aim.
    pause_fixture fx;
    fx.start( 2 );
    arm_shooter( fx.player( 2 ), itype_glock_19 );
    fx.turn();
    fx.bot( 2 ).send_action( input_action::aim_begin, 0, 0 );
    fx.host_poll();
    REQUIRE( coop_mode::paused() );
    fx.host->stop();
    fx.host.reset();
    CHECK_FALSE( coop_mode::paused() );
}
