// Co-op P1-7: movement input responsiveness and host-authoritative world
// side effects (docs/coop/P1-7_input_and_world_sync_plan.md).
//
// - One pending movement input per player: a newer movement replaces one
//   that has not run yet (answered "superseded"); other actions keep their
//   order.
// - A client's creature copies never make footprints or bloody feet; the
//   host does, and its map reaches the client.
//
// Host plus remote players over the in-memory transport, with the real host
// session and scheduler. Time is simulated (fake_time).

#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "avatar.h"
#include "calendar.h"
#include "cata_catch.h"
#include "character.h"
#include "coop_clock.h"
#include "coop_client.h"
#include "coop_events.h"
#include "coop_mode.h"
#include "coop_net.h"
#include "coop_players.h"
#include "coop_session.h"
#include "coop_ui.h"
#include "coordinates.h"
#include "field.h"
#include "field_type.h"
#include "game.h"
#include "item.h"
#include "map.h"
#include "map_helpers.h"
#include "map_helpers_tests.h"
#include "monster.h"
#include "npc.h"
#include "options_helpers.h"
#include "player_helpers.h"
#include "point.h"
#include "type_id.h"

using namespace coop_net;
using coop_session::bot_client;
using coop_session::host_session;

static const efftype_id effect_bloody_feet( "bloody_feet" );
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
};

// The host's own character never acts by itself.
class idle_host : public coop_clock::intent_provider
{
    public:
        coop_clock::action_result act( avatar & ) override {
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

struct input_fixture {
    fake_time time;
    idle_host host_input;
    override_option no_autosave{ "AUTOSAVE", "false" };
    coop_session::host_config cfg;
    loopback_hub hub;
    std::unique_ptr<host_session> host;
    std::unique_ptr<bot_client> bot;

    input_fixture() {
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
        coop_mode::reset();
        get_avatar().toggle_trait( trait_DEBUG_NODMG );
        get_avatar().set_moves( 0 );
        cfg.make_character = []( int ) {
            npc &guy = spawn_npc( get_avatar().pos_bub().xy() + point_rel_ms( 6, 0 ), "test_talker" );
            guy.set_attitude( NPCATT_NULL );
            const tripoint_abs_ms spawned = guy.pos_abs();
            clear_character( guy );
            guy.setpos( spawned, false );
            guy.set_speed_base( 100 );
            guy.toggle_trait( trait_DEBUG_NODMG );
            return &guy;
        };
    }
    ~input_fixture() {
        bot.reset();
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
        coop_mode::reset();
        coop_mode::set_client_process( false );
        if( get_avatar().has_trait( trait_DEBUG_NODMG ) ) {
            get_avatar().toggle_trait( trait_DEBUG_NODMG );
        }
        clear_map();
    }

    void start() {
        host = std::make_unique<host_session>( hub.host(), cfg );
        host->start();
        bot = std::make_unique<bot_client>( hub.connect_client(), make_hello( "p2" ) );
        for( int t = 0; t < 4; ++t ) {
            turn();
        }
        REQUIRE( bot->welcomed() );
    }
    void turn() {
        bot->pump();
        g->do_turn();
        bot->pump();
    }
    // The host receives what the client sent, and the client its answers.
    void host_poll() {
        bot->pump();
        host->poll_between_ticks();
        bot->pump();
    }
    Character &me() {
        Character *c = coop_players::find_player( bot->slot );
        REQUIRE( c != nullptr );
        return *c;
    }
    const input_result_msg *result_of( uint32_t seq ) const {
        for( const input_result_msg &r : bot->results ) {
            if( r.seq == seq ) {
                return &r;
            }
        }
        return nullptr;
    }
    // Moves of the character's own steps, in order (applied moves only).
    std::vector<uint32_t> applied_seqs() const {
        std::vector<uint32_t> out;
        for( const input_result_msg &r : bot->results ) {
            if( r.status == input_status::applied ) {
                out.push_back( r.seq );
            }
        }
        return out;
    }
};

} // namespace

// ---- one pending movement per player ----

TEST_CASE( "coop_p17_rapid_moves_only_the_latest_pending_one_runs", "[coop_p17][coop_p16c]" )
{
    input_fixture fx;
    fx.start();
    Character &me = fx.me();
    const tripoint_abs_ms from = me.pos_abs();
    // The character is paying off an action: nothing can run yet.
    me.set_moves( -150 );
    bot_client &b = *fx.bot;
    b.results.clear();
    const uint32_t first = b.next_seq;
    b.send_move( 1, 0 );
    b.send_move( -1, 0 );
    b.send_move( 1, 0 );
    b.send_move( 0, 1 );        // the player's latest intent
    fx.host_poll();
    // Every replaced input gets an explicit answer; one move waits.
    for( uint32_t seq = first; seq < first + 3; ++seq ) {
        CAPTURE( seq );
        const input_result_msg *r = fx.result_of( seq );
        REQUIRE( r != nullptr );
        CHECK( r->status == input_status::superseded );
        CHECK( r->reason == result_reason::newer_move );
    }
    CHECK( fx.host->pending_inputs( b.slot ) == 1 );
    CHECK( fx.result_of( first + 3 ) == nullptr );
    // Once the character has moves again, exactly that move runs, once.
    for( int t = 0; t < 4; ++t ) {
        fx.turn();
    }
    REQUIRE( fx.result_of( first + 3 ) != nullptr );
    CHECK( fx.result_of( first + 3 )->status == input_status::applied );
    CHECK( fx.applied_seqs() == std::vector<uint32_t> { first + 3 } );
    CHECK( me.pos_abs() == from + tripoint_rel_ms( 0, 1, 0 ) );
    CHECK( fx.host->pending_inputs( b.slot ) == 0 );
    CHECK( fx.host->get_stats().inputs_superseded == 3 );
}

TEST_CASE( "coop_p17_other_actions_keep_their_place_and_order", "[coop_p17][coop_p16c]" )
{
    input_fixture fx;
    fx.start();
    Character &me = fx.me();
    map &here = get_map();
    const tripoint_bub_ms door = me.pos_bub() + tripoint_rel_ms( 0, -1, 0 );
    here.ter_set( door, ter_str_id( "t_door_c" ) );
    const tripoint_abs_ms from = me.pos_abs();
    // No moves yet (nothing runs on arrival); all of it fits within the
    // stale limit (3 s) at one action per second.
    me.set_moves( 0 );
    bot_client &b = *fx.bot;
    b.results.clear();
    const uint32_t move_a = b.next_seq;
    b.send_move( 1, 0 );
    const uint32_t wait = b.next_seq;
    b.send_wait();
    const uint32_t open = b.next_seq;
    b.send_open( 0, -1 );
    const uint32_t move_b = b.next_seq;
    b.send_move( -1, 0 );
    fx.host_poll();
    // Only the earlier movement is replaced; the wait and the door stay.
    REQUIRE( fx.result_of( move_a ) != nullptr );
    CHECK( fx.result_of( move_a )->status == input_status::superseded );
    CHECK( fx.host->pending_inputs( b.slot ) == 3 );
    for( int t = 0; t < 8; ++t ) {
        fx.turn();
    }
    // They run in the order the player gave them.
    CHECK( fx.applied_seqs() == std::vector<uint32_t> { wait, open, move_b } );
    CHECK( here.ter( door ) == ter_str_id( "t_door_o" ) );
    CHECK( me.pos_abs() == from + tripoint_rel_ms( -1, 0, 0 ) );
    // A non-movement action never replaces a pending movement.
    me.set_moves( 0 );
    b.results.clear();
    const uint32_t move_c = b.next_seq;
    b.send_move( 1, 0 );
    const uint32_t wait2 = b.next_seq;
    b.send_wait();
    fx.host_poll();
    CHECK( fx.host->pending_inputs( b.slot ) == 2 );
    for( int t = 0; t < 6; ++t ) {
        fx.turn();
    }
    CHECK( fx.applied_seqs() == std::vector<uint32_t> { move_c, wait2 } );
}

TEST_CASE( "coop_p17_held_key_stops_within_one_step_of_release", "[coop_p17][coop_p16c]" )
{
    input_fixture fx;
    fx.start();
    Character &me = fx.me();
    bot_client &b = *fx.bot;
    // A held key: the same move sent again and again while the character
    // walks (more often than it can act), for four game turns.
    for( int t = 0; t < 4; ++t ) {
        for( int i = 0; i < 4; ++i ) {
            b.send_move( 1, 0 );
            fx.host_poll();
            fx.time.t += std::chrono::milliseconds( 100 );
        }
        fx.turn();
    }
    const tripoint_abs_ms at_release = me.pos_abs();
    const size_t applied_at_release = fx.applied_seqs().size();
    CHECK( applied_at_release >= 2 );
    // Released: at most the one pending step still runs.
    for( int t = 0; t < 5; ++t ) {
        fx.turn();
    }
    CHECK( fx.applied_seqs().size() - applied_at_release <= 1 );
    CHECK( rl_dist( me.pos_abs(), at_release ) <= 1 );
    CHECK( fx.host->pending_inputs( b.slot ) == 0 );
}

TEST_CASE( "coop_p17_moves_delivered_together_after_a_stall_make_one_step",
           "[coop_p17][coop_p16c]" )
{
    input_fixture fx;
    fx.start();
    Character &me = fx.me();
    bot_client &b = *fx.bot;
    for( const int banked : {
             100, -150
         } ) {
        CAPTURE( banked );
        me.set_moves( banked );
        const tripoint_abs_ms from = me.pos_abs();
        b.results.clear();
        const uint32_t first = b.next_seq;
        // Three moves sent during a network stall arrive in one go.
        b.send_move( 1, 0 );
        b.send_move( 1, 0 );
        b.send_move( 0, 1 );
        fx.host_poll();
        for( int t = 0; t < 4; ++t ) {
            fx.turn();
        }
        // One step, in the latest direction: no burst after the stall.
        CHECK( fx.applied_seqs() == std::vector<uint32_t> { first + 2 } );
        CHECK( fx.result_of( first )->status == input_status::superseded );
        CHECK( fx.result_of( first + 1 )->status == input_status::superseded );
        CHECK( me.pos_abs() == from + tripoint_rel_ms( 0, 1, 0 ) );
    }
}

TEST_CASE( "coop_p17_pause_and_aiming_are_unaffected_by_pending_moves", "[coop_p17][coop_p16c]" )
{
    input_fixture fx;
    fx.start();
    Character &me = fx.me();
    bot_client &b = *fx.bot;
    // A pending move, then a pause: the pending move never runs after it.
    me.set_moves( -150 );
    b.results.clear();
    const uint32_t pending = b.next_seq;
    b.send_move( 1, 0 );
    fx.host_poll();
    REQUIRE( fx.host->pending_inputs( b.slot ) == 1 );
    const tripoint_abs_ms from = me.pos_abs();
    fx.time.t += std::chrono::milliseconds( 500 );
    fx.host->background_poll();
    REQUIRE( coop_mode::paused() );
    CHECK( fx.host->pending_inputs( b.slot ) == 0 );
    b.pump();
    REQUIRE( fx.result_of( pending ) != nullptr );
    CHECK( fx.result_of( pending )->status == input_status::stale );
    // During the pause, moves are answered "paused" and replace nothing.
    const uint32_t during = b.next_seq;
    b.send_move( 1, 0 );
    for( int i = 0; i < 5; ++i ) {
        fx.time.t += std::chrono::milliseconds( 16 );
        fx.host->background_poll();
    }
    b.pump();
    REQUIRE( fx.result_of( during ) != nullptr );
    CHECK( fx.result_of( during )->status == input_status::paused );
    fx.turn();
    CHECK_FALSE( coop_mode::paused() );
    for( int t = 0; t < 4; ++t ) {
        fx.turn();
    }
    CHECK( me.pos_abs() == from );
    // An aiming pause: the aiming player's move is answered "paused" and
    // does not end or disturb the aim.
    arm_shooter( me, itype_id( "glock_19" ) );
    fx.turn();
    b.send_action( input_action::aim_begin, 0, 0 );
    fx.host_poll();
    REQUIRE( coop_mode::reason() == coop_mode::pause_reason::aiming );
    const uint32_t aim_move = b.next_seq;
    b.send_move( 0, 1 );
    fx.host_poll();
    REQUIRE( fx.result_of( aim_move ) != nullptr );
    CHECK( fx.result_of( aim_move )->status == input_status::paused );
    CHECK( coop_mode::paused() );
    b.send_action( input_action::aim_end, 0, 0 );
    fx.host_poll();
    CHECK_FALSE( coop_mode::paused() );
    CHECK( me.pos_abs() == from );
}

// ---- footprints: the host's, never the client's own ----

namespace
{

// Walks `who` from `start` through three tiles of thick blood and two clean
// tiles, east, the way each process moves it (host: move_to; client copy:
// setpos, as coop_client does).
std::vector<tripoint_bub_ms> walk_through_blood( monster &who, const tripoint_bub_ms &start,
        bool as_client_copy )
{
    map &here = get_map();
    std::vector<tripoint_bub_ms> path;
    for( int x = 1; x <= 6; ++x ) {
        path.push_back( start + tripoint_rel_ms( x, 0, 0 ) );
    }
    for( int x = 0; x < 3; ++x ) {
        here.add_field( path[x], fd_blood, 3 );
    }
    for( const tripoint_bub_ms &p : path ) {
        if( as_client_copy ) {
            who.setpos( here, p, false );
        } else {
            REQUIRE( who.move_to( p, true, false, 1.0f ) );
        }
    }
    return path;
}

int footprints_on( const std::vector<tripoint_bub_ms> &tiles )
{
    map &here = get_map();
    int n = 0;
    for( const tripoint_bub_ms &p : tiles ) {
        const field_type_id f = here.field_at( p ).displayed_field_type();
        if( f && f.id().str().rfind( "fd_blood_footprint", 0 ) == 0 ) {
            ++n;
        }
    }
    return n;
}

} // namespace

TEST_CASE( "coop_p17_client_creature_copies_make_no_footprints", "[coop_p17][coop_p16c]" )
{
    clear_map();
    const tripoint_bub_ms start = get_avatar().pos_bub() + tripoint_rel_ms( 2, 4, 0 );
    // On the host: a zombie leaving thick blood gets bloody feet and leaves
    // footprints on the clean tiles after it.
    {
        monster &z = spawn_test_monster( "mon_zombie", start );
        const std::vector<tripoint_bub_ms> path = walk_through_blood( z, start, false );
        CHECK( z.has_effect( effect_bloody_feet ) );
        CHECK( footprints_on( { path[3], path[4] } ) >= 1 );
    }
    clear_map();
    // On a client: the copy of a zombie, moved to where the host says, gets
    // no bloody feet and makes no footprint (the host's arrive with its map).
    coop_mode::set_client_process( true );
    {
        monster &z = spawn_test_monster( "mon_zombie", start );
        const std::vector<tripoint_bub_ms> path = walk_through_blood( z, start, true );
        CHECK_FALSE( z.has_effect( effect_bloody_feet ) );
        CHECK( footprints_on( { path[3], path[4], path[5] } ) == 0 );
        // Even a copy that the host's state says has bloody feet.
        z.add_effect( effect_bloody_feet, 5_turns );
        z.setpos( get_map(), path[5] + tripoint_rel_ms( 1, 0, 0 ), false );
        CHECK( footprints_on( { path[5] } ) == 0 );
    }
    coop_mode::set_client_process( false );
    clear_map();
}

TEST_CASE( "coop_p17_host_footprints_reach_the_client_map", "[coop_p17][coop_p16c]" )
{
    input_fixture fx;
    fx.bot.reset();
    fx.host = std::make_unique<host_session>( fx.hub.host(), fx.cfg );
    fx.host->start();
    fx.bot = std::make_unique<bot_client>( fx.hub.connect_client(),
                                           make_hello( "p2", hello_want_map ) );
    for( int t = 0; t < 4; ++t ) {
        fx.turn();
    }
    REQUIRE( fx.bot->welcomed() );
    map &here = get_map();
    const tripoint_bub_ms start = fx.me().pos_bub() + tripoint_rel_ms( -4, 3, 0 );
    monster &z = spawn_test_monster( "mon_zombie", start );
    z.set_moves( -100000 );     // stays where it is put
    const std::vector<tripoint_bub_ms> path = walk_through_blood( z, start, false );
    REQUIRE( footprints_on( { path[3], path[4] } ) >= 1 );
    fx.turn();
    // The client writes the host's chunk: the same footprints, made by the
    // host, appear in the client's map (here: the same map, cleared first).
    int written = 0;
    for( const tripoint_bub_ms &p : {
             path[3], path[4]
         } ) {
        const field_type_id host_field = here.field_at( p ).displayed_field_type();
        if( !host_field ) {
            continue;
        }
        const tripoint_abs_sm sm = project_to<coords::sm>( here.get_abs( p ) );
        const auto it = fx.bot->chunks.find( std::make_tuple( sm.x(), sm.y(), sm.z() ) );
        REQUIRE( it != fx.bot->chunks.end() );
        const tripoint_rel_ms d = here.get_abs( p ) - project_to<coords::ms>( sm );
        CHECK( it->second.tiles[d.y() * chunk_size + d.x()].field == host_field.to_i() );
        coop_mode::set_client_process( true );
        here.clear_fields( p );
        REQUIRE( coop_client::write_map_chunk( it->second ) );
        coop_mode::set_client_process( false );
        CHECK( here.field_at( p ).displayed_field_type() == host_field );
        ++written;
    }
    CHECK( written >= 1 );
}
