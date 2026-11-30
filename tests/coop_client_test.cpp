// Co-op Phase 1, prototype P1-6: host side of the in-game client (map
// chunks, names, body parts). The client itself is a game process; it was
// tested with two real game processes (docs/coop/P1-6_ingame_client.md).

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "avatar.h"
#include "avatar_action.h"
#include "calendar.h"
#include "cata_catch.h"
#include "coop_client.h"
#include "coop_clock.h"
#include "coop_mode.h"
#include "coop_events.h"
#include "coop_net.h"
#include "coop_players.h"
#include "coop_session.h"
#include "coop_ui.h"
#include "coordinates.h"
#include "debug.h"
#include "game.h"
#include "item.h"
#include "map.h"
#include "map_helpers.h"
#include "map_helpers_tests.h"
#include "mapdata.h"
#include "npc.h"
#include "options_helpers.h"
#include "player_helpers.h"
#include "point.h"
#include "trap.h"
#include "type_id.h"

using namespace coop_net;
using coop_session::bot_client;
using coop_session::host_session;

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

struct client_fixture {
    fake_time time;
    idle_host host_input;
    override_option no_autosave{ "AUTOSAVE", "false" };
    coop_session::host_config cfg;

    client_fixture() {
        clear_avatar();
        clear_map();
        set_time_to_day();
        coop_players::clear();
        coop_ui::clear_inboxes();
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
        get_avatar().set_moves( 0 );
        cfg.make_character = []( int slot ) {
            npc &guy = spawn_npc( get_avatar().pos_bub().xy() + point_rel_ms( 3, 3 * ( slot - 2 ) ),
                                  "test_talker" );
            guy.set_attitude( NPCATT_NULL );
            // A plain character (no random traits or stats): the tests count
            // moves, and a random trait can make a step cheaper than 100.
            const tripoint_abs_ms spawned = guy.pos_abs();
            clear_character( guy );
            guy.setpos( spawned, false );
            return &guy;
        };
    }
    ~client_fixture() {
        coop_players::set_tick_hooks( nullptr, nullptr );
        coop_players::set_turn_end_hook( nullptr );
        coop_ui::set_sink( nullptr );
        coop_players::clear();
        coop_clock::set_intent_provider( nullptr );
        coop_clock::set_time_source( nullptr );
        coop_clock::set_config_override( std::nullopt );
        coop_clock::reset();
        coop_mode::reset();
        clear_map();
    }
    void turn( bot_client &c ) {
        c.pump();
        get_avatar().set_moves( 0 );
        g->do_turn();
        c.pump();
    }
};

hello_msg make_hello( uint8_t flags )
{
    hello_msg h;
    h.build = coop_session::local_build_id();
    h.content_hash = coop_session::local_content_hash();
    h.name = "map client";
    h.flags = flags;
    return h;
}

// The chunk tile for an absolute map square, if the client has it.
const chunk_tile *tile_at( const bot_client &c, const tripoint_abs_ms &p )
{
    const tripoint_abs_sm sm = project_to<coords::sm>( p );
    auto it = c.chunks.find( std::tuple<int, int, int>( sm.x(), sm.y(), sm.z() ) );
    if( it == c.chunks.end() || !it->second.known ) {
        return nullptr;
    }
    const tripoint_rel_ms off = p - project_to<coords::ms>( sm );
    return &it->second.tiles[static_cast<size_t>( off.y() ) * chunk_size + off.x()];
}

} // namespace

TEST_CASE( "coop_p16_protocol_v3_round_trip", "[coop_p16]" )
{
    map_chunk_msg c;
    c.x = -3;
    c.y = 7;
    c.z = 0;
    c.known = true;
    c.items = { "rock" };
    c.tiles.resize( chunk_size * chunk_size );
    c.tiles[5].ter = 42;
    c.tiles[5].item = 1;
    c.tiles[5].more_items = true;
    c.tiles[6].field = 3;
    c.tiles[6].field_intensity = 2;
    std::optional<map_chunk_msg> c2 = decode_map_chunk( encode( c ) );
    REQUIRE( c2 );
    CHECK( c2->x == -3 );
    CHECK( c2->tiles.size() == static_cast<size_t>( chunk_size * chunk_size ) );
    CHECK( c2->tiles[5].ter == 42 );
    CHECK( c2->tiles[5].item == 1 );
    CHECK( c2->tiles[5].more_items );
    CHECK( c2->tiles[6].field_intensity == 2 );
    CHECK( c2->items[0] == "rock" );
    // An unknown chunk carries no tiles.
    map_chunk_msg unknown;
    unknown.known = false;
    std::optional<map_chunk_msg> u2 = decode_map_chunk( encode( unknown ) );
    REQUIRE( u2 );
    CHECK_FALSE( u2->known );
    CHECK( u2->tiles.empty() );
    // An item index beyond the chunk's item table is malformed.
    c.tiles[7].item = 2;
    CHECK_FALSE( decode_map_chunk( encode( c ) ) );

    state_msg s;
    player_state ps;
    ps.slot = 2;
    ps.name = "Ana";
    s.players.push_back( ps );
    self_state me;
    me.slot = 2;
    self_state::part pt;
    pt.id = "torso";
    pt.hp = 30;
    pt.hp_max = 80;
    me.parts.push_back( pt );
    s.self = me;
    std::optional<state_msg> s2 = decode_state( encode( s ) );
    REQUIRE( s2 );
    CHECK( s2->players[0].name == "Ana" );
    REQUIRE( s2->self );
    REQUIRE( s2->self->parts.size() == 1 );
    CHECK( s2->self->parts[0].id == "torso" );
    CHECK( s2->self->parts[0].hp_max == 80 );
    CHECK( decode_hello( encode( make_hello( hello_want_map | hello_want_view ) ) ) );
}

TEST_CASE( "coop_p16_host_sends_the_map_around_a_client", "[coop_p16]" )
{
    client_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    bot_client c( hub.connect_client(), make_hello( hello_want_map ) );
    bot_client plain( hub.connect_client(), make_hello( 0 ) );
    for( int t = 0; t < 2; ++t ) {
        plain.pump();
        fx.turn( c );
        plain.pump();
    }
    REQUIRE( c.welcomed() );
    REQUIRE( plain.welcomed() );
    // The character's level and the one above, radius 4 submaps.
    const int side = 2 * fx.cfg.map_radius_sm + 1;
    CHECK( c.chunks.size() == static_cast<size_t>( side * side * 2 ) );
    // A client that did not ask gets no map.
    CHECK( plain.chunks_received == 0 );

    // The chunks match the host's map, including items and furniture.
    map &here = get_map();
    Character &me = *coop_players::find_player( c.slot );
    const tripoint_bub_ms wall = me.pos_bub() + tripoint_rel_ms( 2, 2, 0 );
    const tripoint_bub_ms chair = me.pos_bub() + tripoint_rel_ms( -2, 1, 0 );
    const tripoint_bub_ms stash = me.pos_bub() + tripoint_rel_ms( 0, 2, 0 );
    here.ter_set( wall, ter_str_id( "t_wall" ) );
    here.furn_set( chair, furn_str_id( "f_chair" ) );
    here.add_item_or_charges( stash, item( itype_id( "rock" ) ) );
    here.add_item_or_charges( stash, item( itype_id( "stick" ) ) );
    const uint64_t before = c.chunks_received;
    fx.turn( c );
    // Only the changed submaps were sent again.
    CHECK( c.chunks_received > before );
    CHECK( c.chunks_received - before <= 4 );
    int mismatches = 0;
    int checked = 0;
    for( int dy = -12; dy <= 12; ++dy ) {
        for( int dx = -12; dx <= 12; ++dx ) {
            const tripoint_bub_ms p = me.pos_bub() + tripoint_rel_ms( dx, dy, 0 );
            const chunk_tile *t = tile_at( c, here.get_abs( p ) );
            REQUIRE( t != nullptr );
            ++checked;
            mismatches += t->ter != here.ter( p ).to_i() ? 1 : 0;
            mismatches += t->furn != here.furn( p ).to_i() ? 1 : 0;
        }
    }
    CHECK( checked == 625 );
    CHECK( mismatches == 0 );
    const chunk_tile *w = tile_at( c, here.get_abs( wall ) );
    CHECK( w->ter == ter_id( ter_str_id( "t_wall" ) ).to_i() );
    const chunk_tile *r = tile_at( c, here.get_abs( stash ) );
    REQUIRE( r->item > 0 );
    CHECK( r->more_items );
    const tripoint_abs_sm sm = project_to<coords::sm>( here.get_abs( stash ) );
    CHECK( c.chunks[std::tuple<int, int, int>( sm.x(), sm.y(), sm.z() )].items[r->item - 1] ==
           here.i_at( stash ).begin()->typeId().str() );

    // An idle world sends no chunks at all.
    const uint64_t idle_before = c.chunks_received;
    for( int t = 0; t < 5; ++t ) {
        fx.turn( c );
    }
    CHECK( c.chunks_received == idle_before );

    // Names and the recipient's own body parts are in the state.
    REQUIRE( c.last_state );
    REQUIRE( c.state_of( 1 ) != nullptr );
    CHECK( c.state_of( 1 )->name == get_avatar().get_name() );
    REQUIRE( c.last_state->self );
    CHECK_FALSE( c.last_state->self->parts.empty() );
    for( const self_state::part &p : c.last_state->self->parts ) {
        const bodypart_str_id bp( p.id );
        REQUIRE( bp.is_valid() );
        CHECK( p.hp == me.get_part_hp_cur( bp.id() ) );
    }
}

TEST_CASE( "coop_p16_builtin_terrain_traps_are_not_duplicated", "[coop_p16]" )
{
    client_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    bot_client c( hub.connect_client(), make_hello( hello_want_map ) );
    fx.turn( c );
    fx.turn( c );
    REQUIRE( c.welcomed() );
    map &here = get_map();
    Character &me = *coop_players::find_player( c.slot );
    // A terrain with a built-in trap (a pit) and a trap placed on plain ground.
    const tripoint_bub_ms pit = me.pos_bub() + tripoint_rel_ms( 3, 1, 0 );
    const tripoint_bub_ms snare = me.pos_bub() + tripoint_rel_ms( 3, 3, 0 );
    here.ter_set( pit, ter_str_id( "t_pit" ) );
    here.trap_set( snare, trap_str_id( "tr_beartrap" ) );
    REQUIRE( here.tr_at( pit ).id == trap_str_id( "tr_pit" ) );
    fx.turn( c );

    // Host side: the built-in trap is not sent as a trap, the placed one is.
    const chunk_tile *pit_tile = tile_at( c, here.get_abs( pit ) );
    const chunk_tile *snare_tile = tile_at( c, here.get_abs( snare ) );
    REQUIRE( pit_tile != nullptr );
    REQUIRE( snare_tile != nullptr );
    CHECK( pit_tile->ter == ter_id( ter_str_id( "t_pit" ) ).to_i() );
    CHECK( pit_tile->trap == 0 );
    CHECK( snare_tile->trap == trap_str_id( "tr_beartrap" ).id().to_i() );

    // Client side: writing the chunks (as the client does, also again after
    // a change) reports nothing and keeps both traps right. A chunk from an
    // older host that names the built-in trap explicitly is also safe.
    const tripoint_abs_sm sm = project_to<coords::sm>( here.get_abs( pit ) );
    map_chunk_msg chunk = c.chunks[std::tuple<int, int, int>( sm.x(), sm.y(), sm.z() )];
    const tripoint_rel_ms off = here.get_abs( pit ) - project_to<coords::ms>( sm );
    map_chunk_msg old_host = chunk;
    old_host.tiles[static_cast<size_t>( off.y() ) * chunk_size + off.x()].trap =
        static_cast<uint16_t>( trap_str_id( "tr_pit" ).id().to_i() );
    for( const map_chunk_msg *msg : {
             &chunk, &chunk, &old_host
         } ) {
        bool written = false;
        const std::string errors = capture_debugmsg_during( [&]() {
            written = coop_client::write_map_chunk( *msg );
        } );
        CHECK( written );
        CHECK( errors.empty() );
    }
    CHECK( here.tr_at( pit ).id == trap_str_id( "tr_pit" ) );
    CHECK( here.tr_at( snare ).id == trap_str_id( "tr_beartrap" ) );
}

TEST_CASE( "coop_p16_walking_into_a_remote_player_is_a_blocked_step", "[coop_p16]" )
{
    client_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    bot_client c( hub.connect_client(), make_hello( 0 ) );
    fx.turn( c );
    fx.turn( c );
    REQUIRE( c.welcomed() );
    map &here = get_map();
    avatar &u = get_avatar();
    npc &remote = dynamic_cast<npc &>( *coop_players::find_player( c.slot ) );
    // Put the remote player right next to the host.
    remote.setpos( here, u.pos_bub() + tripoint_rel_ms( 1, 0, 0 ) );
    const tripoint_abs_ms host_before = u.pos_abs();
    const tripoint_abs_ms remote_before = remote.pos_abs();
    const int hp_before = remote.get_hp();
    u.set_moves( 100 );
    // Without the fix this opens the NPC interaction menu (talk / swap /
    // attack), which blocks the host; with it, nothing but a message happens.
    CHECK_FALSE( avatar_action::move( u, here, tripoint_rel_ms( 1, 0, 0 ) ) );
    CHECK( u.pos_abs() == host_before );
    CHECK( remote.pos_abs() == remote_before );
    CHECK( remote.get_hp() == hp_before );
    CHECK( remote.get_attitude() == NPCATT_NULL );
    CHECK( u.get_moves() == 100 );  // a blocked step costs no time
}

TEST_CASE( "coop_p16_client_input_is_handled_between_ticks", "[coop_p16]" )
{
    client_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    bot_client c( hub.connect_client(), make_hello( 0 ) );
    fx.turn( c );
    fx.turn( c );
    REQUIRE( c.welcomed() );
    npc &me = dynamic_cast<npc &>( *coop_players::find_player( c.slot ) );
    me.set_moves( 100 );
    const tripoint_abs_ms before = me.pos_abs();
    const uint64_t ticks_before = host.get_stats().ticks;
    c.send_move( 1, 0 );
    // One poll between ticks: no tick ran, yet the step is done and answered.
    coop_players::poll_between_ticks();
    c.pump();
    CHECK( host.get_stats().ticks == ticks_before );
    REQUIRE( c.results.size() == 1 );
    CHECK( c.results[0].status == input_status::applied );
    CHECK( me.pos_abs() == before + tripoint_rel_ms( 1, 0, 0 ) );
    // Action Time still rules: without moves the next step waits.
    CHECK( me.get_moves() <= 0 );
    c.send_move( -1, 0 );
    coop_players::poll_between_ticks();
    c.pump();
    CHECK( c.results.size() == 1 );
    CHECK( host.pending_inputs( c.slot ) == 1 );

    // Polling between ticks does not refill the rate limit (once per tick).
    for( int i = 0; i < 30; ++i ) {
        c.send_move( i % 2 == 0 ? 1 : -1, 0 );
    }
    for( int i = 0; i < 20; ++i ) {
        coop_players::poll_between_ticks();
    }
    c.pump();
    // The bucket held 16 after the last tick; the two moves above used 2, so
    // 14 of the 30 pass and 16 are refused. A refill on every poll would let
    // nearly all of them through.
    CHECK( c.count( input_status::rate_limited ) == 30 - 14 );
}

TEST_CASE( "coop_p16_scheduler_polls_between_ticks_only_while_hosting", "[coop_p16]" )
{
    client_fixture fx;
    int polls = 0;
    get_avatar().set_moves( 0 );
    g->do_turn();
    CHECK( polls == 0 );
    coop_players::set_between_ticks_hook( [&polls]() {
        ++polls;
    } );
    get_avatar().set_moves( 0 );
    g->do_turn();
    coop_players::set_between_ticks_hook( nullptr );
    // 10 ticks of 100 ms, polled about every 16 ms in between.
    CHECK( polls >= 40 );
    CHECK( polls <= 70 );
}

TEST_CASE( "coop_p16_held_key_repeats_do_not_pile_up", "[coop_p16]" )
{
    using std::chrono::milliseconds;
    input_repeat_filter f;
    const input_repeat_filter::clock::time_point t0{};
    input_msg east;
    east.action = input_action::move;
    east.dx = 1;
    input_msg south = east;
    south.dx = 0;
    south.dy = 1;
    // The first press is always sent.
    CHECK( f.should_send( east, t0, 0 ) );
    // Auto-repeat 30 ms later while it is unanswered: dropped.
    CHECK_FALSE( f.should_send( east, t0 + milliseconds( 30 ), 1 ) );
    // Auto-repeat once the host answered: sent (walking continues).
    CHECK( f.should_send( east, t0 + milliseconds( 60 ), 0 ) );
    // A different direction is always sent, even right away.
    CHECK( f.should_send( south, t0 + milliseconds( 70 ), 1 ) );
    // The same key pressed again after a pause is deliberate: sent.
    CHECK( f.should_send( south, t0 + milliseconds( 300 ), 2 ) );
    // Quick deliberate taps of different keys are all kept.
    CHECK( f.should_send( east, t0 + milliseconds( 320 ), 3 ) );
    CHECK( f.should_send( south, t0 + milliseconds( 340 ), 4 ) );
    CHECK( f.dropped() == 1 );

    // Holding a key for 3 s (a repeat every 33 ms) while the host answers one
    // step per second: at most one input waits at any time, so the character
    // stops right after the key is released.
    input_repeat_filter held;
    size_t unanswered = 0;
    int sent = 0;
    for( int ms = 0; ms <= 3000; ms += 33 ) {
        if( ms % 1000 < 33 && unanswered > 0 ) {
            --unanswered;   // the host executed one step
        }
        if( held.should_send( east, t0 + milliseconds( ms ), unanswered ) ) {
            ++sent;
            ++unanswered;
        }
        CHECK( unanswered <= 1 );
    }
    CHECK( sent <= 4 );
}
