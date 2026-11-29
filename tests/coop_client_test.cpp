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
#include "calendar.h"
#include "cata_catch.h"
#include "coop_clock.h"
#include "coop_events.h"
#include "coop_net.h"
#include "coop_players.h"
#include "coop_session.h"
#include "coop_ui.h"
#include "coordinates.h"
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
        get_avatar().set_moves( 0 );
        cfg.make_character = []( int slot ) {
            npc &guy = spawn_npc( get_avatar().pos_bub().xy() + point_rel_ms( 3, 3 * ( slot - 2 ) ),
                                  "test_talker" );
            guy.set_attitude( NPCATT_NULL );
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
