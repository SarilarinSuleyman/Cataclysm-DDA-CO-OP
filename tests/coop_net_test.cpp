// Co-op Phase 1, prototype P1-4: transport, host session and bot clients.
// See docs/coop/P1-4_networking_prototype.md.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#if !defined(_WIN32)
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "avatar.h"
#include "calendar.h"
#include "cata_catch.h"
#include "condition.h"
#include "coop_clock.h"
#include "coop_mode.h"
#include "coop_events.h"
#include "coop_net.h"
#include "coop_players.h"
#include "coop_session.h"
#include "coop_ui.h"
#include "coordinates.h"
#include "dialogue.h"
#include "effect_on_condition.h"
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

hello_msg make_hello( const std::string &name, const std::string &token = std::string() )
{
    hello_msg h;
    h.build = coop_session::local_build_id();
    h.content_hash = coop_session::local_content_hash();
    h.name = name;
    h.token = token;
    return h;
}

// Host world for one test: scheduler on (fake time, idle host), an empty
// field, and players 2..4 created next to the host at fixed offsets.
struct net_fixture {
    fake_time time;
    idle_host host_input;
    override_option no_autosave{ "AUTOSAVE", "false" };
    safe_mode_type old_safe_mode = g->safe_mode;
    coop_session::host_config cfg;

    net_fixture() {
        clear_avatar();
        clear_map();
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
        // P1-6c: these tests cover real-time play. With Safe Mode off no
        // player's threat starts the shared combat mode (coop_combat_test
        // covers that).
        g->safe_mode = SAFE_MODE_OFF;
        coop_mode::safe_settings off;
        off.enabled = false;
        for( int slot = 2; slot <= coop_players::max_players; ++slot ) {
            coop_mode::set_remote_settings( slot, off );
        }
        get_avatar().set_moves( 0 );
        cfg.make_character = []( int slot ) {
            const avatar &u = get_avatar();
            npc &guy = spawn_npc( u.pos_bub().xy() + point_rel_ms( 0, 4 * ( slot - 1 ) ), "test_talker" );
            guy.set_attitude( NPCATT_NULL );
            return &guy;
        };
    }
    ~net_fixture() {
        coop_players::set_tick_hooks( nullptr, nullptr );
        coop_ui::set_sink( nullptr );
        coop_players::clear();
        coop_clock::set_intent_provider( nullptr );
        coop_clock::set_time_source( nullptr );
        coop_clock::set_config_override( std::nullopt );
        coop_clock::reset();
        coop_mode::reset();
        clear_map();
        g->safe_mode = old_safe_mode;
        g->mon_info_update();
    }

    // One game turn; clients are pumped before and after.
    void turn( std::vector<bot_client *> clients ) {
        for( bot_client *c : clients ) {
            c->pump();
        }
        get_avatar().set_moves( 0 );
        g->do_turn();
        for( bot_client *c : clients ) {
            c->pump();
        }
    }
};

tripoint_abs_ms result_pos( const input_result_msg &r )
{
    return tripoint_abs_ms( r.x, r.y, r.z );
}

tripoint_abs_ms state_pos( const player_state &s )
{
    return tripoint_abs_ms( s.x, s.y, s.z );
}

// Every client's view of every player matches the host's truth.
void check_states_match_host( const std::vector<bot_client *> &clients )
{
    for( bot_client *c : clients ) {
        REQUIRE( c->last_state.has_value() );
        for( const player_state &ps : c->last_state->players ) {
            CAPTURE( c->slot, ps.slot );
            const Character *truth = coop_players::find_player( ps.slot );
            REQUIRE( truth != nullptr );
            CHECK( ps.character_id == truth->getID().get_value() );
            CHECK( state_pos( ps ) == truth->pos_abs() );
        }
    }
}

} // namespace

TEST_CASE( "coop_p14_protocol_round_trip_and_validation", "[coop_p14]" )
{
    hello_msg h = make_hello( "bot", "tok" );
    std::optional<hello_msg> h2 = decode_hello( encode( h ) );
    REQUIRE( h2 );
    CHECK( h2->name == "bot" );
    CHECK( h2->token == "tok" );

    state_msg s;
    s.turn = 42;
    player_state ps;
    ps.slot = 3;
    ps.x = -5;
    ps.y = 7;
    ps.z = 1;
    s.players.push_back( ps );
    std::optional<state_msg> s2 = decode_state( encode( s ) );
    REQUIRE( s2 );
    REQUIRE( s2->players.size() == 1 );
    CHECK( s2->players[0].x == -5 );
    CHECK( s2->players[0].slot == 3 );

    // Wrong type, truncation, trailing bytes and out-of-range values fail.
    bytes in = encode( input_msg() );
    CHECK_FALSE( decode_hello( in ) );
    bytes truncated( in.begin(), in.end() - 1 );
    CHECK_FALSE( decode_input( truncated ) );
    bytes trailing = in;
    trailing.push_back( 0 );
    CHECK_FALSE( decode_input( trailing ) );
    bytes bad_action = in;
    bad_action[9] = max_input_action + 1;   // type, seq (4), epoch (4), action
    CHECK_FALSE( decode_input( bad_action ) );
    ps.slot = 9;
    s.players[0] = ps;
    CHECK_FALSE( decode_state( encode( s ) ) );
    CHECK_FALSE( peek_type( bytes{ 0x7f } ) );
    CHECK_FALSE( peek_type( bytes() ) );
}

TEST_CASE( "coop_p14_one_player_host_runs", "[coop_p14]" )
{
    net_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    const time_point start = calendar::turn;
    for( int i = 0; i < 10; ++i ) {
        fx.turn( {} );
    }
    // The scheduler runs 10 ticks per do_turn(); the calendar advances once
    // per turn (the first call's turn boundary falls inside the next call).
    CHECK( calendar::turn - start >= 9_turns );
    CHECK( host.get_stats().ticks == 100 );
    CHECK( host.connected_clients() == 0 );
    CHECK( coop_players::active_players().size() == 1 );
    const state_msg snap = host.snapshot();
    REQUIRE( snap.players.size() == 1 );
    CHECK( snap.players[0].slot == 1 );
    CHECK( snap.players[0].connected );
}

TEST_CASE( "coop_p14_two_players_input_is_host_authoritative", "[coop_p14]" )
{
    net_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    bot_client c2( hub.connect_client(), make_hello( "p2" ) );
    fx.turn( { &c2 } );
    REQUIRE( c2.welcomed() );
    CHECK( c2.slot == 2 );
    Character *p2 = coop_players::find_player( 2 );
    REQUIRE( p2 != nullptr );
    CHECK( c2.character_id == p2->getID().get_value() );
    CHECK( p2 != &get_avatar() );

    const tripoint_abs_ms start = p2->pos_abs();
    for( int i = 0; i < 3; ++i ) {
        c2.send_move( 1, 0 );
    }
    for( int i = 0; i < 5; ++i ) {
        fx.turn( { &c2 } );
    }
    // The host executed the three steps and told the client where it is.
    REQUIRE( c2.results.size() == 3 );
    for( size_t i = 0; i < 3; ++i ) {
        CHECK( c2.results[i].seq == i + 1 );
        CHECK( c2.results[i].status == input_status::applied );
        CHECK( result_pos( c2.results[i] ) == start + tripoint_rel_ms( static_cast<int>( i ) + 1, 0, 0 ) );
    }
    CHECK( p2->pos_abs() == start + tripoint_rel_ms( 3, 0, 0 ) );
    // Both players are represented correctly in the client's view.
    REQUIRE( c2.last_state );
    REQUIRE( c2.last_state->players.size() == 2 );
    CHECK( c2.state_of( 1 )->character_id == get_avatar().getID().get_value() );
    CHECK( state_pos( *c2.state_of( 1 ) ) == get_avatar().pos_abs() );
    CHECK( state_pos( *c2.state_of( 2 ) ) == p2->pos_abs() );
    CHECK( c2.state_of( 2 )->connected );

    // A step into a wall is refused by the host, not by the client.
    const tripoint_bub_ms blocker = p2->pos_bub() + tripoint_rel_ms( 1, 0, 0 );
    get_map().ter_set( blocker, ter_str_id( "t_wall" ) );
    c2.send_move( 1, 0 );
    fx.turn( { &c2 } );
    fx.turn( { &c2 } );
    REQUIRE( c2.results.size() == 4 );
    CHECK( c2.results[3].status == input_status::blocked );
    CHECK( p2->pos_abs() == start + tripoint_rel_ms( 3, 0, 0 ) );
}

TEST_CASE( "coop_p14_four_players_each_get_their_own_state", "[coop_p14]" )
{
    net_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    std::vector<std::unique_ptr<bot_client>> owned;
    std::vector<bot_client *> clients;
    for( int i = 0; i < 3; ++i ) {
        owned.push_back( std::make_unique<bot_client>( hub.connect_client(),
                         make_hello( "p" + std::to_string( i + 2 ) ) ) );
        clients.push_back( owned.back().get() );
    }
    fx.turn( clients );
    std::set<int> slots;
    std::set<int> ids;
    for( bot_client *c : clients ) {
        REQUIRE( c->welcomed() );
        slots.insert( c->slot );
        ids.insert( c->character_id );
    }
    CHECK( slots == std::set<int> { 2, 3, 4 } );
    CHECK( ids.size() == 3 );
    CHECK( ids.count( get_avatar().getID().get_value() ) == 0 );

    // Each player walks its own direction.
    const int dirs[3][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 } };
    std::vector<tripoint_abs_ms> starts;
    for( size_t i = 0; i < 3; ++i ) {
        starts.push_back( coop_players::find_player( clients[i]->slot )->pos_abs() );
        for( int k = 0; k < 2; ++k ) {
            clients[i]->send_move( dirs[i][0], dirs[i][1] );
        }
    }
    for( int i = 0; i < 4; ++i ) {
        fx.turn( clients );
    }
    CHECK( host.get_stats().inputs_applied == 6 );
    for( size_t i = 0; i < 3; ++i ) {
        bot_client &c = *clients[i];
        const Character *me = coop_players::find_player( c.slot );
        REQUIRE( c.results.size() == 2 );
        const tripoint_abs_ms expected = starts[i] + tripoint_rel_ms( 2 * dirs[i][0], 2 * dirs[i][1], 0 );
        CHECK( me->pos_abs() == expected );
        // Its own results describe its own character, nobody else's.
        CHECK( result_pos( c.results.back() ) == expected );
        REQUIRE( c.last_state );
        CHECK( c.last_state->players.size() == 4 );
    }
    check_states_match_host( clients );
}

TEST_CASE( "coop_p14_disconnect_keeps_the_session_running", "[coop_p14]" )
{
    net_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    bot_client c2( hub.connect_client(), make_hello( "p2" ) );
    bot_client c3( hub.connect_client(), make_hello( "p3" ) );
    bot_client c4( hub.connect_client(), make_hello( "p4" ) );
    std::vector<bot_client *> all = { &c2, &c3, &c4 };
    fx.turn( all );
    REQUIRE( host.connected_clients() == 3 );
    const std::string token3 = c3.token;
    const int slot3 = c3.slot;
    const character_id id3 = coop_players::find_player( slot3 )->getID();

    c3.leave();
    fx.turn( { &c2, &c4 } );
    CHECK( host.connected_clients() == 2 );
    CHECK( host.slot_reserved( slot3 ) );
    CHECK_FALSE( host.slot_connected( slot3 ) );
    // The character stays in the world and stays registered (Q3).
    CHECK( coop_players::find_player( slot3 ) != nullptr );
    CHECK( coop_players::slot_of( id3 ) == slot3 );

    // The others keep playing.
    const tripoint_abs_ms p2_start = coop_players::find_player( c2.slot )->pos_abs();
    c2.send_move( 1, 0 );
    c4.send_move( 0, 1 );
    fx.turn( { &c2, &c4 } );
    fx.turn( { &c2, &c4 } );
    CHECK( c2.results.size() == 1 );
    CHECK( c4.results.size() == 1 );
    CHECK( coop_players::find_player( c2.slot )->pos_abs() == p2_start + tripoint_rel_ms( 1, 0, 0 ) );
    REQUIRE( c2.state_of( slot3 ) != nullptr );
    CHECK_FALSE( c2.state_of( slot3 )->connected );

    // The reserved slot is unavailable to a newcomer...
    bot_client newcomer( hub.connect_client(), make_hello( "late" ) );
    fx.turn( { &newcomer } );
    CHECK( newcomer.rejected );
    CHECK( newcomer.reject_reason == "session full" );
    // ...but its owner can reconnect into it with the token.
    bot_client back( hub.connect_client(), make_hello( "p3", token3 ) );
    fx.turn( { &back } );
    REQUIRE( back.welcomed() );
    CHECK( back.slot == slot3 );
    CHECK( back.character_id == id3.get_value() );
    CHECK( host.get_stats().reconnects == 1 );
    CHECK( coop_players::active_players().size() == 4 );
}

TEST_CASE( "coop_p14_invalid_connections_cannot_create_slots", "[coop_p14]" )
{
    net_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    std::vector<std::unique_ptr<bot_client>> players;
    for( int i = 0; i < 2; ++i ) {
        players.push_back( std::make_unique<bot_client>( hub.connect_client(), make_hello( "p" ) ) );
    }
    std::vector<bot_client *> ptrs;
    for( auto &p : players ) {
        ptrs.push_back( p.get() );
    }
    fx.turn( ptrs );
    REQUIRE( host.connected_clients() == 2 );

    SECTION( "a fifth player is rejected" ) {
        bot_client fourth( hub.connect_client(), make_hello( "fourth" ) );
        fx.turn( { &fourth } );
        REQUIRE( fourth.slot == 4 );
        bot_client fifth( hub.connect_client(), make_hello( "fifth" ) );
        fx.turn( { &fifth } );
        CHECK( fifth.rejected );
        CHECK( fifth.reject_reason == "session full" );
        CHECK_FALSE( fifth.welcomed() );
        CHECK( coop_players::active_players().size() == 4 );
    }

    SECTION( "malformed and invalid messages create nothing" ) {
        // Slot 4 is free: none of these may take it.
        bot_client garbage( hub.connect_client(), make_hello( "x" ) );
        garbage.send_raw( bytes{ 0x7f, 1, 2, 3 } );      // unknown type, before hello
        bot_client early( hub.connect_client(), make_hello( "x" ) );
        input_msg m;
        m.seq = 1;
        early.send_raw( encode( m ) );                   // input before hello
        hello_msg old = make_hello( "x" );
        old.version = 99;
        bot_client versioned( hub.connect_client(), old );
        hello_msg alien = make_hello( "x" );
        alien.content_hash = "different mods";
        bot_client modded( hub.connect_client(), alien );
        bot_client spoof( hub.connect_client(), make_hello( "x", "forged-token" ) );
        fx.turn( { &garbage, &early, &versioned, &modded, &spoof } );
        CHECK( garbage.disconnected );
        CHECK( early.disconnected );
        CHECK( versioned.rejected );
        CHECK( versioned.reject_reason == "protocol version mismatch" );
        CHECK( modded.rejected );
        CHECK( modded.reject_reason == "content mismatch" );
        CHECK( spoof.rejected );
        CHECK( spoof.reject_reason == "unknown reconnect token" );
        CHECK( host.get_stats().malformed >= 2 );
        CHECK( coop_players::players().size() == 2 );
        CHECK_FALSE( host.slot_reserved( 4 ) );
        CHECK( coop_players::find_player( 4 ) == nullptr );

        // A connected player's invalid inputs are answered and never executed.
        bot_client &c2 = *players[0];
        const tripoint_abs_ms before = coop_players::find_player( c2.slot )->pos_abs();
        input_msg out_of_range;
        out_of_range.seq = 50;
        out_of_range.action = input_action::move;
        out_of_range.dx = 5;
        c2.send_raw( encode( out_of_range ) );
        input_msg replay = out_of_range;
        replay.dx = 1;                                    // same seq: replay
        c2.send_raw( encode( replay ) );
        fx.turn( { &c2 } );
        fx.turn( { &c2 } );
        REQUIRE( c2.results.size() == 2 );
        CHECK( c2.results[0].status == input_status::invalid );
        CHECK( c2.results[1].status == input_status::invalid );
        CHECK( coop_players::find_player( c2.slot )->pos_abs() == before );
        CHECK( c2.welcomed() );
    }
}

TEST_CASE( "coop_p14_ui_request_reaches_only_its_player", "[coop_p14]" )
{
    net_fixture fx;
    loopback_hub hub;
    host_session host( hub.host(), fx.cfg );
    host.start();
    bot_client c2( hub.connect_client(), make_hello( "p2" ) );
    bot_client c3( hub.connect_client(), make_hello( "p3" ) );
    fx.turn( { &c2, &c3 } );
    REQUIRE( c2.slot == 2 );
    REQUIRE( c3.slot == 3 );

    JsonValue jv = json_loader::from_string( R"({ "id": "coop_p14_ui",
        "condition": { "u_query": "coop_p14 ready?", "default": true },
        "effect": [ { "u_message": "coop_p14 hello player" } ] })" );
    const effect_on_condition_id ui = effect_on_conditions::load_inline_eoc( jv, "coop_net_test" );
    finalize_conditions();
    dialogue d( get_talker_for( *coop_players::find_player( 2 ) ), nullptr );
    ui->activate( d );
    fx.turn( { &c2, &c3 } );

    REQUIRE( c2.ui_requests.size() == 2 );
    CHECK( c2.ui_requests[0].slot == 2 );
    CHECK( c2.ui_requests[0].kind == static_cast<uint8_t>( coop_ui::request_kind::query_yn ) );
    CHECK( c2.ui_requests[0].text == "coop_p14 ready?" );
    CHECK( c2.ui_requests[1].text == "coop_p14 hello player" );
    CHECK( c3.ui_requests.empty() );
    CHECK( coop_ui::inbox( 2 ).empty() ); // went to the network sink, not the local inbox
    // The client's answer is accepted for its own request.
    c2.answer_ui( c2.ui_requests[0].request_id, 1 );
    fx.turn( { &c2 } );
    CHECK( host.get_stats().ui_answers == 1 );
}

namespace
{

// A bot over real TCP on its own thread: no game access.
struct tcp_bot_run {
    int slot = 0;
    int results = 0;
    int applied = 0;
    bool got_state = false;
    bool rejected = false;
    std::vector<int64_t> latency_us;
};

void tcp_bot( uint16_t port, hello_msg hello, int dx, int steps, tcp_bot_run *out,
              std::atomic<bool> *stop )
{
    tcp_client_transport tr( "127.0.0.1", port );
    bot_client c( tr, std::move( hello ) );
    int sent = 0;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds( 60 );
    while( !stop->load() && std::chrono::steady_clock::now() < deadline ) {
        c.pump();
        if( c.rejected || c.disconnected ) {
            break;
        }
        // One input in flight at a time: send the next after its result.
        if( c.welcomed() && sent < steps && static_cast<int>( c.results.size() ) == sent ) {
            c.send_move( dx, 0 );
            ++sent;
        }
        if( static_cast<int>( c.results.size() ) >= steps && c.last_state ) {
            break;
        }
        std::this_thread::sleep_for( std::chrono::microseconds( 200 ) );
    }
    out->slot = c.slot;
    out->rejected = c.rejected;
    out->results = static_cast<int>( c.results.size() );
    out->got_state = c.last_state.has_value();
    for( const input_result_msg &r : c.results ) {
        out->applied += r.status == input_status::applied ? 1 : 0;
    }
    out->latency_us = c.latency_us;
    c.leave();
}

} // namespace

TEST_CASE( "coop_p14_real_tcp_connection_four_players", "[coop_p14]" )
{
    net_fixture fx;
    tcp_host_transport tr( 0 );
    REQUIRE( tr.listening() );
    host_session host( tr, fx.cfg );
    host.start();
    std::atomic<bool> stop( false );
    std::vector<tcp_bot_run> runs( 3 );
    std::vector<std::thread> threads;
    const int dxs[3] = { 1, -1, 1 };
    for( int i = 0; i < 3; ++i ) {
        threads.emplace_back( tcp_bot, tr.port(), make_hello( "tcp" + std::to_string( i ) ), dxs[i], 5,
                              &runs[i], &stop );
    }
    // The host simulation runs until every bot is done (bounded).
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds( 90 );
    int finished_turns = 0;
    while( std::chrono::steady_clock::now() < deadline ) {
        fx.turn( {} );
        if( host.get_stats().inputs_applied >= 15 && ++finished_turns > 5 ) {
            break;
        }
        std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
    }
    // Keep pumping while the bots read their last results and leave.
    for( int i = 0; i < 20; ++i ) {
        fx.turn( {} );
        std::this_thread::sleep_for( std::chrono::milliseconds( 2 ) );
    }
    stop = true;
    for( std::thread &t : threads ) {
        t.join();
    }
    std::set<int> slots;
    for( const tcp_bot_run &r : runs ) {
        CAPTURE( r.slot, r.results, r.applied );
        CHECK_FALSE( r.rejected );
        CHECK( r.results == 5 );
        CHECK( r.applied == 5 );
        CHECK( r.got_state );
        slots.insert( r.slot );
    }
    CHECK( slots == std::set<int> { 2, 3, 4 } );
    CHECK( host.get_stats().handshakes == 3 );
    CHECK( host.get_stats().inputs_applied == 15 );
    for( int s = 2; s <= 4; ++s ) {
        CHECK( host.slot_reserved( s ) );
    }
}

// fork() is POSIX only; on Windows the thread test above covers TCP, and
// separate game processes were tested by hand.
#if !defined(_WIN32)
TEST_CASE( "coop_p14_client_in_a_separate_process", "[coop_p14]" )
{
    net_fixture fx;
    tcp_host_transport tr( 0 );
    REQUIRE( tr.listening() );
    host_session host( tr, fx.cfg );
    host.start();
    const hello_msg hello = make_hello( "forked" );
    const uint16_t port = tr.port();
    const pid_t pid = fork();
    REQUIRE( pid >= 0 );
    if( pid == 0 ) {
        // Child process: a bot client only. Exit code 0 = it was welcomed into
        // slot 2, got 3 applied results and a state snapshot.
        tcp_client_transport ct( "127.0.0.1", port );
        bot_client c( ct, hello );
        int sent = 0;
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds( 30 );
        while( std::chrono::steady_clock::now() < deadline ) {
            c.pump();
            if( c.rejected || c.disconnected ) {
                break;
            }
            if( c.welcomed() && sent < 3 && static_cast<int>( c.results.size() ) == sent ) {
                c.send_move( 1, 0 );
                ++sent;
            }
            if( c.results.size() >= 3 && c.last_state ) {
                break;
            }
            usleep( 500 );
        }
        int applied = 0;
        for( const input_result_msg &r : c.results ) {
            applied += r.status == input_status::applied ? 1 : 0;
        }
        const bool ok = c.slot == 2 && applied == 3 && c.last_state.has_value();
        c.leave();
        _exit( ok ? 0 : 1 );
    }
    int status = -1;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds( 60 );
    while( std::chrono::steady_clock::now() < deadline ) {
        fx.turn( {} );
        if( waitpid( pid, &status, WNOHANG ) == pid ) {
            break;
        }
        usleep( 1000 );
    }
    if( !WIFEXITED( status ) ) {
        kill( pid, SIGKILL );
        waitpid( pid, &status, 0 );
    }
    CHECK( WIFEXITED( status ) );
    CHECK( WEXITSTATUS( status ) == 0 );
    CHECK( host.get_stats().inputs_applied == 3 );
    CHECK( host.get_stats().handshakes == 1 );
}

#endif // !_WIN32

// Hidden benchmark: host cost, message overhead and input latency at 1, 2 and
// 4 players over loopback and real TCP (clients pumped on the test thread, so
// the run is repeatable). Each client sends one step per turn (east, then
// west). Output lines start with "[coop_bench_net]".
//   COOP_NET_TURNS (default 200)
TEST_CASE( "coop_p14_bench_net", "[.][coop_bench_net]" )
{
    const char *env = std::getenv( "COOP_NET_TURNS" );
    const int turns = std::max( 10, env ? std::atoi( env ) : 200 );
    for( const std::string backend : {
             "loopback", "tcp"
         } ) {
        for( const int players : {
                 1, 2, 4
             } ) {
            net_fixture fx;
            loopback_hub hub;
            std::unique_ptr<tcp_host_transport> tcp_host;
            transport *host_tr = &hub.host();
            if( backend == "tcp" ) {
                tcp_host = std::make_unique<tcp_host_transport>( 0 );
                REQUIRE( tcp_host->listening() );
                host_tr = tcp_host.get();
            }
            host_session host( *host_tr, fx.cfg );
            host.start();
            std::vector<std::unique_ptr<transport>> client_tr;
            std::vector<std::unique_ptr<bot_client>> owned;
            std::vector<bot_client *> clients;
            for( int i = 1; i < players; ++i ) {
                transport *t = nullptr;
                if( backend == "tcp" ) {
                    client_tr.push_back( std::make_unique<tcp_client_transport>( "127.0.0.1", tcp_host->port() ) );
                    t = client_tr.back().get();
                } else {
                    t = &hub.connect_client();
                }
                owned.push_back( std::make_unique<bot_client>( *t, make_hello( "bench" ) ) );
                clients.push_back( owned.back().get() );
            }
            for( int i = 0; i < 3; ++i ) {
                fx.turn( clients );
            }
            for( bot_client *c : clients ) {
                REQUIRE( c->welcomed() );
            }
            const host_session::stats before = host.get_stats();
            const transport::counters net_before = host_tr->get_counters();
            std::vector<int64_t> turn_us;
            // One input in flight per client: the next step is sent once the
            // previous one has a result. The host paces execution by the
            // character's speed (Action Time), so a client that sends blindly
            // every turn builds a backlog when its character is slower than
            // one step per turn.
            for( int t = 0; t < turns; ++t ) {
                for( bot_client *c : clients ) {
                    if( c->results.size() + 1 == c->next_seq ) {
                        c->send_move( ( c->next_seq % 2 == 0 ) ? -1 : 1, 0 );
                    }
                }
                const auto start = std::chrono::steady_clock::now();
                fx.turn( clients );
                turn_us.push_back( std::chrono::duration_cast<std::chrono::microseconds>(
                                       std::chrono::steady_clock::now() - start ).count() );
            }
            for( int i = 0; i < 3; ++i ) {
                fx.turn( clients );
            }
            const host_session::stats &after = host.get_stats();
            const transport::counters &net = host_tr->get_counters();
            std::sort( turn_us.begin(), turn_us.end() );
            int64_t sum = 0;
            for( int64_t v : turn_us ) {
                sum += v;
            }
            std::vector<int64_t> lat;
            int64_t results = 0;
            for( bot_client *c : clients ) {
                lat.insert( lat.end(), c->latency_us.begin(), c->latency_us.end() );
                results += static_cast<int64_t>( c->results.size() );
            }
            std::sort( lat.begin(), lat.end() );
            auto pct = []( const std::vector<int64_t> &v, double q ) -> int64_t {
                return v.empty() ? 0 : v[std::min( v.size() - 1, static_cast<size_t>( q * v.size() ) )];
            };
            const double per_turn = 1.0 / turns;
            const uint64_t ticks = after.ticks - before.ticks;
            std::cout << "[coop_bench_net] backend=" << backend << " players=" << players
                      << " turns=" << turns
                      << " turn_us_mean=" << sum / static_cast<int64_t>( turn_us.size() )
                      << " turn_us_p99=" << pct( turn_us, 0.99 )
                      << " host_net_us_per_turn=" << ( after.pump_in_us + after.pump_out_us - before.pump_in_us -
                              before.pump_out_us ) * per_turn
                      << " host_net_us_per_tick=" << ( ticks ? static_cast<double>( after.pump_in_us +
                              after.pump_out_us - before.pump_in_us - before.pump_out_us ) / ticks : 0.0 )
                      << " down_bytes_per_turn=" << ( net.bytes_sent - net_before.bytes_sent ) * per_turn
                      << " up_bytes_per_turn=" << ( net.bytes_received - net_before.bytes_received ) * per_turn
                      << " down_frames_per_turn=" << ( net.frames_sent - net_before.frames_sent ) * per_turn
                      << " inputs_applied=" << after.inputs_applied - before.inputs_applied
                      << " inputs_applied_per_turn_per_client=" << ( players > 1 ? static_cast<double>
                              ( after.inputs_applied - before.inputs_applied ) / turns / ( players - 1 ) : 0.0 )
                      << " results=" << results
                      << " latency_us_p50=" << pct( lat, 0.5 ) << " latency_us_p99=" << pct( lat, 0.99 )
                      << " latency_us_max=" << ( lat.empty() ? 0 : lat.back() ) << "\n";
            uint64_t sent = 0;
            for( bot_client *c : clients ) {
                sent += c->next_seq - 1;
                CHECK( c->results.size() + 1 == c->next_seq );     // every input answered
            }
            CHECK( after.inputs_applied - before.inputs_applied == sent );
            CHECK( after.inputs_invalid == before.inputs_invalid );
            host.stop();
        }
    }
}
