// Co-op Phase 1, prototype P1-5: first playable gameplay loop (bot clients).
// See docs/coop/P1-5_playable_gameplay.md.

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "avatar.h"
#include "calendar.h"
#include "cata_catch.h"
#include "coop_clock.h"
#include "coop_mode.h"
#include "coop_events.h"
#include "coop_net.h"
#include "coop_players.h"
#include "coop_session.h"
#include "coop_ui.h"
#include "coordinates.h"
#include "creature_tracker.h"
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

hello_msg make_hello( const std::string &name, uint8_t flags = 0,
                      const std::string &token = std::string() )
{
    hello_msg h;
    h.build = coop_session::local_build_id();
    h.content_hash = coop_session::local_content_hash();
    h.name = name;
    h.token = token;
    h.flags = flags;
    return h;
}

// Host world for one test: scheduler on (fake time, idle host), an empty
// field in daylight, players 2..4 created at offsets[slot - 2] from the host.
struct play_fixture {
    fake_time time;
    idle_host host_input;
    override_option no_autosave{ "AUTOSAVE", "false" };
    safe_mode_type old_safe_mode = g->safe_mode;
    coop_session::host_config cfg;
    std::vector<point_rel_ms> offsets = { { 0, 4 }, { 0, 8 }, { 0, 12 } };
    std::map<int, int> speeds;  // slot -> base speed for new characters

    play_fixture() {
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
        get_avatar().set_moves( 0 );
        cfg.make_character = [this]( int slot ) {
            const avatar &u = get_avatar();
            npc &guy = spawn_npc( u.pos_bub().xy() + offsets[slot - 2], "test_talker" );
            guy.set_attitude( NPCATT_NULL );
            // The template randomises traits, stats and gear, which changes
            // move costs with the RNG state left by earlier tests: start
            // from a clean, deterministic character.
            // clear_character() also moves the character (onto the avatar's
            // tile in this setup): put it back where it was spawned.
            const tripoint_abs_ms spawned = guy.pos_abs();
            clear_character( guy );
            guy.setpos( spawned, false );
            guy.set_speed_base( speeds.count( slot ) ? speeds[slot] : 100 );
            return &guy;
        };
    }
    ~play_fixture() {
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
        g->safe_mode = old_safe_mode;
        g->mon_info_update();
    }

    // One game turn; clients are pumped before and after.
    void turn( const std::vector<bot_client *> &clients ) {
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

tripoint_abs_ms state_pos( const player_state &s )
{
    return tripoint_abs_ms( s.x, s.y, s.z );
}

tripoint_abs_ms result_pos( const input_result_msg &r )
{
    return tripoint_abs_ms( r.x, r.y, r.z );
}

int npcs_with_id( character_id id )
{
    int n = 0;
    for( const npc &guy : g->all_npcs() ) {
        n += guy.getID() == id ? 1 : 0;
    }
    return n;
}

int npc_count()
{
    int n = 0;
    for( const npc &guy : g->all_npcs() ) {
        ( void )guy;
        ++n;
    }
    return n;
}

// Every client's view of every player matches the host's truth.
void check_players_match_host( const std::vector<bot_client *> &clients )
{
    for( bot_client *c : clients ) {
        REQUIRE( c->last_state.has_value() );
        CHECK( c->last_state->players.size() == coop_players::active_players().size() );
        for( const player_state &ps : c->last_state->players ) {
            CAPTURE( c->slot, ps.slot );
            const Character *truth = coop_players::find_player( ps.slot );
            REQUIRE( truth != nullptr );
            CHECK( ps.character_id == truth->getID().get_value() );
            CHECK( state_pos( ps ) == truth->pos_abs() );
            CHECK( ps.hp == truth->get_hp() );
            CHECK( ps.alive );
            // Moves are private: only the recipient's own entry has them.
            if( ps.slot != c->slot ) {
                CHECK( ps.moves == 0 );
            }
        }
    }
}

// Every client's monster list matches what the host would send it now.
void check_monsters_match_host( const host_session &host, const std::vector<bot_client *> &clients )
{
    for( bot_client *c : clients ) {
        REQUIRE( c->last_state.has_value() );
        const state_msg truth = host.state_for( c->slot );
        CAPTURE( c->slot );
        REQUIRE( c->last_state->monsters.size() == truth.monsters.size() );
        for( size_t i = 0; i < truth.monsters.size(); ++i ) {
            const monster_state &a = c->last_state->monsters[i];
            const monster_state &b = truth.monsters[i];
            CHECK( a.id == b.id );
            CHECK( a.type == b.type );
            CHECK( a.x == b.x );
            CHECK( a.y == b.y );
            CHECK( a.hp == b.hp );
            CHECK( a.dead == b.dead );
            CHECK( a.target_slot == b.target_slot );
        }
    }
}

struct session_setup {
    loopback_hub hub;
    std::unique_ptr<host_session> host;
    std::vector<std::unique_ptr<bot_client>> owned;
    std::vector<bot_client *> clients;

    session_setup( play_fixture &fx, int remote_players, uint8_t flags = 0 ) {
        host = std::make_unique<host_session>( hub.host(), fx.cfg );
        host->start();
        for( int i = 0; i < remote_players; ++i ) {
            owned.push_back( std::make_unique<bot_client>( hub.connect_client(),
                             make_hello( "p" + std::to_string( i + 2 ), flags ) ) );
            clients.push_back( owned.back().get() );
        }
        fx.turn( clients );
        for( bot_client *c : clients ) {
            REQUIRE( c->welcomed() );
        }
    }
};

npc &character_of( const bot_client &c )
{
    Character *who = coop_players::find_player( c.slot );
    REQUIRE( who != nullptr );
    npc *guy = dynamic_cast<npc *>( who );
    REQUIRE( guy != nullptr );
    return *guy;
}

} // namespace

TEST_CASE( "coop_p15_protocol_v2_round_trip_and_validation", "[coop_p15]" )
{
    input_msg in;
    in.seq = 7;
    in.action = input_action::pickup;
    in.dx = -1;
    in.item = "rock";
    std::optional<input_msg> in2 = decode_input( encode( in ) );
    REQUIRE( in2 );
    CHECK( in2->action == input_action::pickup );
    CHECK( in2->item == "rock" );
    CHECK( in2->dx == -1 );

    input_result_msg r;
    r.seq = 3;
    r.status = input_status::stale;
    r.reason = result_reason::expired;
    r.detail = 12;
    r.text = "zombie";
    std::optional<input_result_msg> r2 = decode_input_result( encode( r ) );
    REQUIRE( r2 );
    CHECK( r2->status == input_status::stale );
    CHECK( r2->reason == result_reason::expired );
    CHECK( r2->detail == 12 );
    CHECK( r2->text == "zombie" );

    state_msg s;
    player_state ps;
    ps.slot = 2;
    ps.hp_max = 84;
    s.players.push_back( ps );
    monster_state ms;
    ms.id = 9;
    ms.type = "mon_zombie";
    ms.hp = 40;
    ms.target_slot = 2;
    s.monsters.push_back( ms );
    self_state me;
    me.slot = 2;
    me.items = { "rock", "stick" };
    s.self = me;
    s.view_w = 3;
    s.view_h = 3;
    s.view = "...@Z....";
    s.view.resize( 9 );
    std::optional<state_msg> s2 = decode_state( encode( s ) );
    REQUIRE( s2 );
    REQUIRE( s2->monsters.size() == 1 );
    CHECK( s2->monsters[0].type == "mon_zombie" );
    CHECK( s2->monsters[0].target_slot == 2 );
    REQUIRE( s2->self );
    CHECK( s2->self->items.size() == 2 );
    CHECK( s2->view == s.view );
    CHECK( s2->players[0].hp_max == 84 );

    // Out-of-range enums, flags and sizes are malformed.
    bytes bad_status = encode( r );
    bad_status[5] = max_input_status + 1;
    CHECK_FALSE( decode_input_result( bad_status ) );
    bytes bad_reason = encode( r );
    bad_reason[6] = max_result_reason + 1;
    CHECK_FALSE( decode_input_result( bad_reason ) );
    bytes bad_action = encode( in );
    bad_action[9] = max_input_action + 1;   // type, seq (4), epoch (4), action
    CHECK_FALSE( decode_input( bad_action ) );
    hello_msg h = make_hello( "x", 0x80 );
    CHECK_FALSE( decode_hello( encode( h ) ) );
    // A view whose size does not match its dimensions is malformed.
    bytes good_state = encode( s );
    // view_h: after it come the view string (2 + 9 bytes), the shared
    // pause fields (paused, reason, holder, epoch: 7 bytes) and the weather
    // fields (empty id 2 + 5 * 4 = 22 bytes).
    good_state[good_state.size() - 22 - 7 - 2 - 9 - 1] = 4;
    CHECK_FALSE( decode_state( good_state ) );
    s.monsters[0].target_slot = 5;
    CHECK_FALSE( decode_state( encode( s ) ) );
}

TEST_CASE( "coop_p15_keyboard_timeout_is_not_an_action", "[coop_p15]" )
{
    // P1-5 fix for the P1-1 keyboard path: a key wait that ended at the tick
    // deadline is noted once and taken once; it must not look like an action,
    // or the scheduler polls the keyboard forever within one tick.
    CHECK_FALSE( coop_clock::take_input_timeout() );
    coop_clock::note_input_timeout();
    CHECK( coop_clock::take_input_timeout() );
    CHECK_FALSE( coop_clock::take_input_timeout() );
}

TEST_CASE( "coop_p15_players_move_independently", "[coop_p15]" )
{
    play_fixture fx;
    // Room to walk in all eight directions.
    fx.offsets = { { -6, 0 }, { 6, 0 }, { 0, 6 } };
    const int remote = GENERATE( 1, 3 );
    CAPTURE( remote );
    session_setup s( fx, remote );
    const int npcs_before = npc_count();
    CHECK( npcs_before == remote );

    // Each player walks a different pattern covering all eight directions.
    const std::vector<std::vector<point>> patterns = {
        { { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 } },
        { { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 } },
        { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 } },
    };
    std::vector<tripoint_abs_ms> expected;
    for( int i = 0; i < remote; ++i ) {
        expected.push_back( character_of( *s.clients[i] ).pos_abs() );
    }
    for( size_t step = 0; step < 4; ++step ) {
        for( int i = 0; i < remote; ++i ) {
            const point d = patterns[i][step];
            s.clients[i]->send_move( d.x, d.y );
            expected[i] += tripoint_rel_ms( d.x, d.y, 0 );
        }
        fx.turn( s.clients );
        fx.turn( s.clients );
    }
    for( int i = 0; i < remote; ++i ) {
        bot_client &c = *s.clients[i];
        CAPTURE( c.slot );
        for( const input_result_msg &r : c.results ) {
            CAPTURE( r.seq, static_cast<int>( r.status ), static_cast<int>( r.reason ) );
            CHECK( r.status == input_status::applied );
        }
        CHECK( c.count( input_status::applied ) == 4 );
        CHECK( character_of( c ).pos_abs() == expected[i] );
        CHECK( result_pos( c.results.back() ) == expected[i] );
        // Exactly one character object per player, however much it moved.
        CHECK( npcs_with_id( character_of( c ).getID() ) == 1 );
        // The host sees the remote player in its own world.
        CHECK( get_avatar().sees( get_map(), character_of( c ) ) );
    }
    CHECK( npc_count() == npcs_before );
    check_players_match_host( s.clients );

    // Invalid movement is rejected by the host and never executed.
    bot_client &c = *s.clients[0];
    const tripoint_abs_ms before = character_of( c ).pos_abs();
    c.send_raw( encode( [&]() {
        input_msg m;
        m.seq = c.next_seq++;
        m.action = input_action::move;
        m.dx = 2;
        return m;
    }
    () ) );
    c.send_raw( encode( [&]() {
        input_msg m;
        m.seq = c.next_seq++;
        m.action = input_action::move;      // no direction
        return m;
    }
    () ) );
    const tripoint_bub_ms wall = character_of( c ).pos_bub() + tripoint_rel_ms( 0, -1, 0 );
    get_map().ter_set( wall, ter_str_id( "t_wall" ) );
    c.send_move( 0, -1 );
    fx.turn( s.clients );
    fx.turn( s.clients );
    REQUIRE( c.results.size() == 7 );
    CHECK( c.results[4].status == input_status::invalid );
    CHECK( c.results[4].reason == result_reason::bad_args );
    CHECK( c.results[5].status == input_status::invalid );
    CHECK( c.results[6].status == input_status::blocked );
    CHECK( c.results[6].reason == result_reason::impassable );
    CHECK( character_of( c ).pos_abs() == before );
}

TEST_CASE( "coop_p15_slow_character_does_not_build_a_backlog", "[coop_p15]" )
{
    play_fixture fx;
    fx.speeds[2] = 50;          // half speed: one step every two turns
    session_setup s( fx, 1 );
    bot_client &c = *s.clients[0];
    npc &me = character_of( c );
    // The client hammers the key: ten moves before every turn.
    std::map<uint32_t, int64_t> sent_turn;
    const auto now_turn = []() {
        return to_turns<int64_t>( calendar::turn - calendar::turn_zero );
    };
    const tripoint_abs_ms start = me.pos_abs();
    const int turns = 20;
    size_t max_pending = 0;
    for( int t = 0; t < turns; ++t ) {
        for( int k = 0; k < 10; ++k ) {
            sent_turn[c.next_seq] = now_turn();
            c.send_move( t % 2 == 0 ? 1 : -1, 0 );
        }
        fx.turn( s.clients );
        max_pending = std::max( max_pending, s.host->pending_inputs( c.slot ) );
    }
    const int applied_while_sending = c.count( input_status::applied );
    // Paced by the character's speed, not by the client.
    CHECK( applied_while_sending <= turns / 2 + 2 );
    CHECK( applied_while_sending >= turns / 2 - 2 );
    // The buffer never grows past its bound.
    CHECK( max_pending <= fx.cfg.max_queued_inputs );
    // Most inputs were replaced by newer ones: nothing is silently queued.
    CHECK( c.count( input_status::superseded ) > 100 );

    // After the client stops, at most the buffered inputs run, then nothing.
    for( int t = 0; t < 10; ++t ) {
        fx.turn( s.clients );
    }
    const int applied_after = c.count( input_status::applied ) - applied_while_sending;
    CHECK( applied_after <= static_cast<int>( fx.cfg.max_queued_inputs ) );
    CHECK( s.host->pending_inputs( c.slot ) == 0 );
    // Every input got exactly one answer.
    CHECK( c.results.size() == sent_turn.size() );
    // No executed input was older than the staleness bound (3 turns + 1).
    for( const input_result_msg &r : c.results ) {
        if( r.status == input_status::applied ) {
            CHECK( r.turn - sent_turn[r.seq] <= 4 );
        }
    }
    ( void )start;
}

TEST_CASE( "coop_p15_fast_character_moves_normally", "[coop_p15]" )
{
    play_fixture fx;
    fx.speeds[2] = 200;         // two steps per turn
    session_setup s( fx, 1 );
    bot_client &c = *s.clients[0];
    const tripoint_abs_ms start = character_of( c ).pos_abs();
    int sent = 0;
    // A normal client: sends the next step as soon as the previous one was
    // answered (P1-7: one movement waits per player; a second one sent before
    // the first ran would replace it). It reacts within the turn: the
    // scheduler asks the host for an action every tick.
    struct reactive_host : coop_clock::intent_provider {
        std::function<void()> react;
        coop_clock::action_result act( avatar & ) override {
            react();
            return coop_clock::action_result::idle;
        }
    } reactive;
    reactive.react = [&]() {
        c.pump();
        while( c.in_flight() < 1 ) {
            c.send_move( 1, 0 );
            ++sent;
        }
    };
    coop_clock::set_intent_provider( &reactive );
    for( int t = 0; t < 10; ++t ) {
        fx.turn( s.clients );
    }
    coop_clock::set_intent_provider( &fx.host_input );
    for( int t = 0; t < 3; ++t ) {
        fx.turn( s.clients );
    }
    CHECK( c.count( input_status::applied ) >= 18 );
    CHECK( c.count( input_status::superseded ) == 0 );
    CHECK( c.count( input_status::stale ) == 0 );
    CHECK( c.count( input_status::rate_limited ) == 0 );
    CHECK( c.count( input_status::invalid ) == 0 );
    CHECK( character_of( c ).pos_abs().x() - start.x() == c.count( input_status::applied ) );
    CHECK( static_cast<int>( c.results.size() ) == sent );
}

TEST_CASE( "coop_p15_stale_inputs_are_not_executed", "[coop_p15]" )
{
    play_fixture fx;
    session_setup s( fx, 1 );
    bot_client &c = *s.clients[0];
    npc &me = character_of( c );
    // The character cannot act for several turns (e.g. after a heavy action).
    me.set_moves( -1000 );
    const tripoint_abs_ms before = me.pos_abs();
    c.send_move( 1, 0 );
    for( int t = 0; t < 5; ++t ) {
        fx.turn( s.clients );
    }
    REQUIRE( c.results.size() == 1 );
    CHECK( c.results[0].status == input_status::stale );
    CHECK( c.results[0].reason == result_reason::expired );
    CHECK( me.pos_abs() == before );
    // Once it can act again it does not suddenly execute old inputs.
    for( int t = 0; t < 12; ++t ) {
        fx.turn( s.clients );
    }
    CHECK( me.pos_abs() == before );
    CHECK( c.results.size() == 1 );
}

TEST_CASE( "coop_p15_one_client_cannot_flood_the_host", "[coop_p15]" )
{
    play_fixture fx;
    fx.offsets = { { -6, 0 }, { 6, 0 }, { 0, 6 } };
    session_setup s( fx, 2 );
    bot_client &honest = *s.clients[0];
    bot_client &bad = *s.clients[1];
    npc &bad_me = character_of( bad );
    const tripoint_abs_ms bad_start = bad_me.pos_abs();

    SECTION( "a burst of a thousand frames closes the connection" ) {
        for( int i = 0; i < 1000; ++i ) {
            bad.send_move( 1, 0 );
        }
        for( int t = 0; t < 6; ++t ) {
            honest.send_move( 0, 1 );
            fx.turn( s.clients );
        }
        CHECK( s.host->get_stats().floods == 1 );
        CHECK_FALSE( s.host->slot_connected( bad.slot ) );
        CHECK( s.host->slot_reserved( bad.slot ) );     // like any disconnect
        // Its character executed at most the bounded buffer.
        CHECK( rl_dist( bad_me.pos_abs(), bad_start ) <= static_cast<int>( fx.cfg.max_queued_inputs ) );
        // The honest player was unaffected.
        CHECK( honest.count( input_status::applied ) == 6 );
        CHECK( s.host->pending_inputs( bad.slot ) == 0 );
    }
    SECTION( "a sustained stream under the flood limit is rate limited" ) {
        for( int t = 0; t < 10; ++t ) {
            for( int i = 0; i < 40; ++i ) {
                bad.send_move( t % 2 == 0 ? 1 : -1, 0 );
            }
            honest.send_move( 0, 1 );
            fx.turn( s.clients );
            CHECK( s.host->pending_inputs( bad.slot ) <= fx.cfg.max_queued_inputs );
        }
        fx.turn( s.clients );
        CHECK( s.host->slot_connected( bad.slot ) );
        CHECK( bad.count( input_status::rate_limited ) >= 250 );
        // Accepted inputs are bounded by the rate: burst + 1 per tick.
        const int accepted = static_cast<int>( bad.results.size() ) - bad.count(
                                 input_status::rate_limited );
        CHECK( accepted <= 16 + 10 * 11 );
        CHECK( honest.count( input_status::applied ) == 10 );
        CHECK( honest.count( input_status::rate_limited ) == 0 );
    }
}

TEST_CASE( "coop_p15_players_see_each_other_and_reconnect_without_duplicates", "[coop_p15]" )
{
    play_fixture fx;
    fx.offsets = { { 2, 0 }, { -2, 0 }, { 0, 2 } };
    // A wall that blocks part of everyone's view.
    for( int y = -6; y <= 6; ++y ) {
        get_map().ter_set( get_avatar().pos_bub() + tripoint_rel_ms( 5, y, 0 ), ter_str_id( "t_wall" ) );
    }
    session_setup s( fx, 3, hello_want_view );
    for( int t = 0; t < 2; ++t ) {
        fx.turn( s.clients );
    }
    check_players_match_host( s.clients );
    // Each remote client's view shows the host and the other players where
    // the host has them.
    for( bot_client *c : s.clients ) {
        CAPTURE( c->slot );
        REQUIRE( c->last_state );
        const state_msg &st = *c->last_state;
        REQUIRE( st.view_w == 21 );
        const tripoint_abs_ms mine = character_of( *c ).pos_abs();
        const auto glyph_at = [&]( const tripoint_abs_ms & p ) {
            const int x = p.x() - mine.x() + st.view_w / 2;
            const int y = p.y() - mine.y() + st.view_h / 2;
            return st.view[static_cast<size_t>( y ) * st.view_w + x];
        };
        CHECK( glyph_at( mine ) == '@' );
        // The view shows exactly the tiles the character can see
        // (Character::sees), nothing more.
        map &here = get_map();
        const npc &me = character_of( *c );
        int mismatches = 0;
        for( int y = 0; y < st.view_h; ++y ) {
            for( int x = 0; x < st.view_w; ++x ) {
                const tripoint_bub_ms q = me.pos_bub() + tripoint_rel_ms( x - st.view_w / 2, y - st.view_h / 2, 0 );
                if( !here.inbounds( q ) || q == me.pos_bub() ) {
                    continue;
                }
                const bool shown = st.view[static_cast<size_t>( y ) * st.view_w + x] != ' ';
                mismatches += shown != me.sees( here, q ) ? 1 : 0;
            }
        }
        CHECK( mismatches == 0 );
        CHECK( glyph_at( get_avatar().pos_abs() ) == '1' );
        for( bot_client *other : s.clients ) {
            if( other != c ) {
                CHECK( glyph_at( character_of( *other ).pos_abs() ) == static_cast<char>( '0' + other->slot ) );
            }
        }
        // Private state is only in the recipient's own snapshot.
        REQUIRE( st.self );
        CHECK( st.self->slot == c->slot );
    }
    // Remote players see the host move.
    get_avatar().setpos( get_map(), get_avatar().pos_bub() + tripoint_rel_ms( 0, -1, 0 ) );
    fx.turn( s.clients );
    check_players_match_host( s.clients );

    // Player 3 disconnects: its character stays, others see it disconnected.
    bot_client &c3 = *s.clients[1];
    const character_id id3 = character_of( c3 ).getID();
    const tripoint_abs_ms pos3 = character_of( c3 ).pos_abs();
    const std::string token = c3.token;
    c3.leave();
    fx.turn( { s.clients[0], s.clients[2] } );
    fx.turn( { s.clients[0], s.clients[2] } );
    for( bot_client *c : {
             s.clients[0], s.clients[2]
         } ) {
        const player_state *p3 = c->state_of( 3 );
        REQUIRE( p3 != nullptr );
        CHECK_FALSE( p3->connected );
        CHECK( state_pos( *p3 ) == pos3 );
    }
    CHECK( npcs_with_id( id3 ) == 1 );

    // Reconnect: same slot, same character object, nothing duplicated.
    bot_client back( s.hub.connect_client(), make_hello( "p3 again", hello_want_view, token ) );
    std::vector<bot_client *> now = { s.clients[0], &back, s.clients[2] };
    fx.turn( now );
    fx.turn( now );
    REQUIRE( back.welcomed() );
    CHECK( back.slot == 3 );
    CHECK( back.character_id == id3.get_value() );
    CHECK( npcs_with_id( id3 ) == 1 );
    CHECK( npc_count() == 3 );
    CHECK( coop_players::players().size() == 3 );
    CHECK( s.clients[0]->state_of( 3 )->connected );
    check_players_match_host( now );
}

TEST_CASE( "coop_p15_zombies_target_host_and_remote_players", "[coop_p15]" )
{
    play_fixture fx;
    // Player 2 is 20 tiles from the host.
    fx.offsets = { { 20, 0 }, { -20, 0 }, { 0, 20 } };
    session_setup s( fx, 2 );
    bot_client &c2 = *s.clients[0];
    bot_client &c3 = *s.clients[1];
    npc &p2 = character_of( c2 );
    map &here = get_map();

    SECTION( "a zombie near the host targets the host" ) {
        monster &z = spawn_test_monster( "mon_zombie", get_avatar().pos_bub() + tripoint_rel_ms( 4, 0,
                                         0 ) );
        for( int t = 0; t < 3; ++t ) {
            fx.turn( s.clients );
        }
        CHECK( z.attack_target() == &get_avatar() );
        CHECK( rl_dist( z.pos_bub(), get_avatar().pos_bub() ) < 4 );
    }
    SECTION( "a zombie near a remote player hunts and hurts that player" ) {
        monster &z = spawn_test_monster( "mon_zombie", p2.pos_bub() + tripoint_rel_ms( 5, 0, 0 ) );
        const uint32_t zid = s.host->monster_id( z );
        const int start_dist = rl_dist( z.pos_bub(), p2.pos_bub() );
        const int hp_before = p2.get_hp();
        fx.turn( s.clients );
        fx.turn( s.clients );
        // It picked the remote player, not the host, and walks towards it.
        CHECK( z.attack_target() == &p2 );
        CHECK( rl_dist( z.pos_bub(), p2.pos_bub() ) < start_dist );
        // Clients see the zombie and whom it is after.
        REQUIRE( c2.monster_by_id( zid ) != nullptr );
        CHECK( c2.monster_by_id( zid )->target_slot == 2 );
        int turns = 0;
        while( p2.get_hp() == hp_before && turns < 60 ) {
            fx.turn( s.clients );
            ++turns;
        }
        CAPTURE( turns );
        // The zombie reached the remote player and hurt it.
        CHECK( rl_dist( z.pos_bub(), p2.pos_bub() ) <= 1 );
        CHECK( p2.get_hp() < hp_before );
        fx.turn( s.clients );
        // Host and every client agree on the result.
        check_players_match_host( s.clients );
        check_monsters_match_host( *s.host, s.clients );
        CHECK( c3.state_of( 2 )->hp == p2.get_hp() );
        CHECK( c2.state_of( 2 )->hp < hp_before );
    }
    ( void )here;
}

TEST_CASE( "coop_p15_remote_player_death_is_synchronized", "[coop_p15]" )
{
    play_fixture fx;
    fx.offsets = { { 20, 0 }, { -20, 0 }, { 0, 20 } };
    session_setup s( fx, 2 );
    bot_client &c2 = *s.clients[0];
    bot_client &c3 = *s.clients[1];
    npc &p2 = character_of( c2 );
    const character_id id2 = p2.getID();
    const tripoint_abs_ms where = p2.pos_abs();
    for( const bodypart_id &bp : p2.get_all_body_parts() ) {
        p2.set_part_hp_cur( bp, 1 );
    }
    spawn_test_monster( "mon_zombie", p2.pos_bub() + tripoint_rel_ms( 1, 0, 0 ) );
    int turns = 0;
    while( coop_players::get_life_state( 2 ) == coop_players::life_state::alive && turns < 60 ) {
        fx.turn( s.clients );
        ++turns;
    }
    CAPTURE( turns );
    REQUIRE( coop_players::get_life_state( 2 ) == coop_players::life_state::dead );
    fx.turn( s.clients );
    fx.turn( s.clients );
    // The session keeps running; both clients see player 2 dead where it fell.
    for( bot_client *c : s.clients ) {
        const player_state *p = c->state_of( 2 );
        REQUIRE( p != nullptr );
        CHECK_FALSE( p->alive );
        CHECK( p->hp == 0 );
        CHECK( state_pos( *p ) == where );
        CHECK( c->state_of( 1 )->alive );
    }
    CHECK( coop_players::slot_of( id2 ) == 2 );
    // A dead player's inputs are refused, not executed.
    c2.send_move( 1, 0 );
    fx.turn( s.clients );
    fx.turn( s.clients );
    REQUIRE_FALSE( c2.results.empty() );
    CHECK( c2.results.back().status == input_status::invalid );
    CHECK( c2.results.back().reason == result_reason::dead );
    // The other remote player can still play.
    c3.send_move( 1, 0 );
    fx.turn( s.clients );
    fx.turn( s.clients );
    REQUIRE_FALSE( c3.results.empty() );
    CHECK( c3.results.back().status == input_status::applied );
}

TEST_CASE( "coop_p15_remote_player_melee", "[coop_p15]" )
{
    play_fixture fx;
    fx.offsets = { { 10, 0 }, { 10, 2 }, { 0, 20 } };
    session_setup s( fx, 2 );
    bot_client &c2 = *s.clients[0];
    bot_client &c3 = *s.clients[1];
    npc &p2 = character_of( c2 );
    // A weak zombie right next to player 2.
    monster &z = spawn_test_monster( "mon_zombie", p2.pos_bub() + tripoint_rel_ms( 1, 0, 0 ) );
    z.set_hp( 12 );
    const uint32_t zid = s.host->monster_id( z );
    fx.turn( s.clients );

    // Invalid attacks are rejected by the host.
    c2.send_attack( 0, 0 );                 // no direction
    c2.send_attack( -1, 0 );                // nothing there
    c2.send_attack( 0, 1 );                 // empty tile below
    fx.turn( s.clients );
    fx.turn( s.clients );
    REQUIRE( c2.results.size() == 3 );
    CHECK( c2.results[0].status == input_status::invalid );
    CHECK( c2.results[0].reason == result_reason::bad_args );
    CHECK( c2.results[1].status == input_status::blocked );
    CHECK( c2.results[1].reason == result_reason::no_target );
    CHECK( c2.results[2].reason == result_reason::no_target );
    // No player-versus-player: player 3 stands two tiles below player 2.
    c3.send_attack( 0, -1 );                // empty tile between them
    fx.turn( s.clients );
    p2.setpos( get_map(), character_of( c3 ).pos_bub() + tripoint_rel_ms( 0, -1, 0 ) );
    z.setpos( get_map(), p2.pos_bub() + tripoint_rel_ms( 1, 0, 0 ) );
    c3.send_attack( 0, -1 );                // player 2 is there now
    fx.turn( s.clients );
    fx.turn( s.clients );
    REQUIRE( c3.results.size() == 2 );
    CHECK( c3.results[1].status == input_status::invalid );
    CHECK( c3.results[1].reason == result_reason::player_target );

    // Player 2 attacks the zombie until it dies; the host runs CDDA melee.
    int hits = 0;
    int attacks = 0;
    while( !z.is_dead() && attacks < 40 ) {
        // A melee swing can cost more than a turn of moves: send the next
        // one when the character can act, and wait for its own result.
        for( int t = 0; t < 10 && p2.get_moves() <= 0; ++t ) {
            fx.turn( s.clients );
        }
        const int hp_before = z.get_hp();
        const uint32_t seq = c2.next_seq;
        c2.send_attack( 1, 0 );
        const auto answered = [&]() {
            return !c2.results.empty() && c2.results.back().seq == seq;
        };
        for( int t = 0; t < 6 && !answered(); ++t ) {
            fx.turn( s.clients );
        }
        fx.turn( s.clients );   // the turn-end state after the swing
        ++attacks;
        REQUIRE( answered() );
        const input_result_msg &r = c2.results.back();
        REQUIRE( r.status == input_status::applied );
        CHECK( r.detail == hp_before - std::max( 0, z.get_hp() ) );
        hits += r.detail > 0 ? 1 : 0;
        if( !z.is_dead() ) {
            // Everyone sees the same monster health.
            check_monsters_match_host( *s.host, s.clients );
            REQUIRE( c3.monster_by_id( zid ) != nullptr );
            CHECK( c3.monster_by_id( zid )->hp == z.get_hp() );
        }
    }
    CAPTURE( attacks );
    REQUIRE( z.is_dead() );
    CHECK( hits > 0 );
    CHECK( c2.results.back().reason == result_reason::target_killed );
    CHECK( s.host->get_stats().attacks >= static_cast<uint64_t>( attacks ) );
    // The dead zombie is removed and both clients stop showing it.
    fx.turn( s.clients );
    fx.turn( s.clients );
    CHECK( c2.monster_by_id( zid ) == nullptr );
    CHECK( c3.monster_by_id( zid ) == nullptr );
    check_monsters_match_host( *s.host, s.clients );
}

TEST_CASE( "coop_p15_two_players_race_for_one_item", "[coop_p15]" )
{
    play_fixture fx;
    fx.offsets = { { 4, 4 }, { 6, 4 }, { 0, 20 } };
    session_setup s( fx, 2 );
    bot_client &c2 = *s.clients[0];
    bot_client &c3 = *s.clients[1];
    map &here = get_map();
    const tripoint_bub_ms spot = character_of( c2 ).pos_bub() + tripoint_rel_ms( 1, 0, 0 );
    here.add_item_or_charges( spot, item( itype_id( "rock" ) ) );
    REQUIRE( here.i_at( spot ).size() == 1 );

    // Both ask for the same rock in the same turn.
    c2.send_pickup( 1, 0, "rock" );
    c3.send_pickup( -1, 0, "rock" );
    fx.turn( s.clients );
    fx.turn( s.clients );
    REQUIRE( c2.results.size() == 1 );
    REQUIRE( c3.results.size() == 1 );
    const bool two_won = c2.results[0].status == input_status::applied;
    bot_client &winner = two_won ? c2 : c3;
    bot_client &loser = two_won ? c3 : c2;
    CHECK( winner.results[0].reason == result_reason::picked_up );
    CHECK( loser.results[0].status == input_status::blocked );
    CHECK( loser.results[0].reason == result_reason::no_item );
    CHECK( here.i_at( spot ).empty() );
    // Inventories: only the winner has it, in the host and in its own state.
    CHECK( character_of( winner ).has_amount( itype_id( "rock" ), 1 ) );
    CHECK_FALSE( character_of( loser ).has_amount( itype_id( "rock" ), 1 ) );
    REQUIRE( winner.last_state->self );
    REQUIRE( loser.last_state->self );
    const auto has_rock = []( const bot_client & c ) {
        const std::vector<std::string> &items = c.last_state->self->items;
        return std::find( items.begin(), items.end(), "rock" ) != items.end();
    };
    CHECK( has_rock( winner ) );
    CHECK_FALSE( has_rock( loser ) );
    // Impossible pickups are refused.
    winner.send_pickup( 0, 0, "rock" );         // nothing under it
    winner.send_pickup( 1, 1 );                 // empty tile
    fx.turn( s.clients );
    fx.turn( s.clients );
    REQUIRE( winner.results.size() == 3 );
    CHECK( winner.results[1].reason == result_reason::no_item );
    CHECK( winner.results[2].reason == result_reason::no_item );
    CHECK( s.host->get_stats().pickups == 1 );
}

TEST_CASE( "coop_p15_doors", "[coop_p15]" )
{
    play_fixture fx;
    session_setup s( fx, 1 );
    bot_client &c = *s.clients[0];
    map &here = get_map();
    npc &me = character_of( c );
    const tripoint_bub_ms east = me.pos_bub() + tripoint_rel_ms( 1, 0, 0 );
    const tripoint_bub_ms west = me.pos_bub() + tripoint_rel_ms( -1, 0, 0 );
    const ter_str_id closed( "t_door_c" );
    const ter_str_id open( "t_door_o" );
    here.ter_set( east, closed );
    here.ter_set( west, closed );
    c.send_open( 1, 0 );
    fx.turn( s.clients );
    fx.turn( s.clients );
    CHECK( here.ter( east ) == open );
    c.send_close( 1, 0 );
    fx.turn( s.clients );
    fx.turn( s.clients );
    CHECK( here.ter( east ) == closed );
    // Walking into a closed door opens it (vanilla behaviour), then walks.
    const tripoint_abs_ms before = me.pos_abs();
    // (P1-7: the second step is sent once the first ran; sent together, the
    // second would replace the first.)
    c.send_move( -1, 0 );
    fx.turn( s.clients );
    fx.turn( s.clients );
    c.send_move( -1, 0 );
    for( int t = 0; t < 3; ++t ) {
        fx.turn( s.clients );
    }
    CHECK( here.ter( west ) == open );
    REQUIRE( c.results.size() == 4 );
    CHECK( c.results[2].reason == result_reason::opened_door );
    CHECK( me.pos_abs() == before + tripoint_rel_ms( -1, 0, 0 ) );
    // Not a door.
    c.send_open( 0, 1 );
    c.send_close( 0, 1 );
    fx.turn( s.clients );
    fx.turn( s.clients );
    REQUIRE( c.results.size() == 6 );
    CHECK( c.results[4].reason == result_reason::not_a_door );
    CHECK( c.results[5].reason == result_reason::not_a_door );
}

TEST_CASE( "coop_p15_state_is_private_and_sent_only_when_changed", "[coop_p15]" )
{
    play_fixture fx;
    fx.offsets = { { 2, 0 }, { -2, 0 }, { 0, 2 } };
    session_setup s( fx, 2 );
    bot_client &c2 = *s.clients[0];
    bot_client &c3 = *s.clients[1];
    character_of( c2 ).i_add( item( itype_id( "rock" ) ) );
    fx.turn( s.clients );
    REQUIRE( c2.last_state->self );
    REQUIRE( c3.last_state->self );
    CHECK( c2.last_state->self->slot == 2 );
    CHECK( c3.last_state->self->slot == 3 );
    const std::vector<std::string> &mine = c2.last_state->self->items;
    CHECK( std::find( mine.begin(), mine.end(), "rock" ) != mine.end() );
    // Player 3 never receives player 2's inventory.
    const std::vector<std::string> &theirs = c3.last_state->self->items;
    CHECK( std::find( theirs.begin(), theirs.end(), "rock" ) == theirs.end() );

    // An idle world: at most the heartbeat (about one state per turn).
    const uint64_t sent_before = s.host->get_stats().states_sent;
    const uint64_t states_before = c2.states_received;
    for( int t = 0; t < 10; ++t ) {
        fx.turn( s.clients );
    }
    const uint64_t idle_states = c2.states_received - states_before;
    CHECK( idle_states <= 11 );
    CHECK( s.host->get_stats().states_sent - sent_before <= 22 );
    // A move is sent at once.
    c2.send_move( 1, 0 );
    fx.turn( s.clients );
    fx.turn( s.clients );
    CHECK( state_pos( *c3.state_of( 2 ) ) == character_of( c2 ).pos_abs() );
}

TEST_CASE( "coop_p15_tcp_gameplay_round_trip", "[coop_p15]" )
{
    play_fixture fx;
    fx.offsets = { { 10, 0 }, { -10, 0 }, { 0, 10 } };
    tcp_host_transport tr;
    REQUIRE( tr.listening() );
    host_session host( tr, fx.cfg );
    host.start();
    tcp_client_transport ct( "127.0.0.1", tr.port() );
    bot_client c( ct, make_hello( "tcp", hello_want_view ) );
    const auto run_until = [&]( const std::function<bool()> &done ) {
        for( int i = 0; i < 400 && !done(); ++i ) {
            c.pump();
            get_avatar().set_moves( 0 );
            g->do_turn();
            c.pump();
            std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
        }
    };
    run_until( [&]() {
        return c.welcomed();
    } );
    REQUIRE( c.welcomed() );
    npc &me = character_of( c );
    monster &z = spawn_test_monster( "mon_zombie", me.pos_bub() + tripoint_rel_ms( 1, 0, 0 ) );
    z.set_hp( 6 );
    const uint32_t zid = host.monster_id( z );
    run_until( [&]() {
        return c.monster_by_id( zid ) != nullptr;
    } );
    REQUIRE( c.monster_by_id( zid ) != nullptr );
    CHECK( c.monster_by_id( zid )->type == "mon_zombie" );
    REQUIRE( c.last_state->view_w == 21 );
    CHECK( c.last_state->view[10 * 21 + 10] == '@' );
    CHECK( c.last_state->view[10 * 21 + 11] == 'Z' );
    int attacks = 0;
    while( !z.is_dead() && attacks < 40 ) {
        const size_t n = c.results.size();
        c.send_attack( 1, 0 );
        run_until( [&]() {
            return c.results.size() > n;
        } );
        ++attacks;
    }
    CHECK( z.is_dead() );
    REQUIRE_FALSE( c.results.empty() );
    CHECK( c.results.back().reason == result_reason::target_killed );
    c.leave();
}

// ---------------------------------------------------------------------------
// Benchmark: COOP_P15_TURNS=200 ./tests/cata_test "[coop_bench_p15]"
// ---------------------------------------------------------------------------

namespace
{

long rss_kb()
{
    std::ifstream f( "/proc/self/status" );
    std::string line;
    while( std::getline( f, line ) ) {
        if( line.rfind( "VmRSS:", 0 ) == 0 ) {
            return std::atol( line.c_str() + 6 );
        }
    }
    return -1;
}

} // namespace

TEST_CASE( "coop_p15_bench_gameplay", "[.][coop_bench_p15]" )
{
    const char *env = std::getenv( "COOP_P15_TURNS" );
    const int turns = env ? std::max( 10, std::atoi( env ) ) : 100;
    for( const int zombies : {
             0, 20
         } ) {
        for( const int players : {
                 1, 2, 4
             } ) {
            play_fixture fx;
            fx.offsets = { { 8, 0 }, { -8, 0 }, { 0, 8 } };
            const long rss_before = rss_kb();
            session_setup s( fx, players - 1, hello_want_view );
            map &here = get_map();
            // Zombies in a ring 12-16 tiles out; players keep walking and
            // swing at anything adjacent. Zombies are kept alive (high HP) so
            // the load stays constant.
            for( int i = 0; i < zombies; ++i ) {
                const int dx = 12 + i % 5;
                const tripoint_bub_ms at = get_avatar().pos_bub() +
                                           tripoint_rel_ms( ( i % 2 ? dx : -dx ), ( i % 4 < 2 ? i : -i ) % 16, 0 );
                if( here.passable( at ) && get_creature_tracker().creature_at( at ) == nullptr ) {
                    monster &z = spawn_test_monster( "mon_zombie", at );
                    z.set_hp( 100000 );
                }
            }
            // Players are healed every turn so nobody dies and the load stays
            // constant (healing is outside the timed section).
            const auto heal_everyone = [&s]() {
                std::vector<Character *> all = { &get_avatar() };
                for( bot_client *c : s.clients ) {
                    all.push_back( &character_of( *c ) );
                }
                for( Character *ch : all ) {
                    ch->clear_effects();
                    ch->set_all_parts_hp_to_max();
                }
            };
            const host_session::stats before = s.host->get_stats();
            std::vector<int64_t> turn_us;
            for( int t = 0; t < turns; ++t ) {
                for( bot_client *c : s.clients ) {
                    if( c->in_flight() == 0 ) {
                        // Attack an adjacent zombie if any, else walk.
                        bool attacked = false;
                        if( c->last_state ) {
                            const player_state *me = c->state_of( c->slot );
                            for( const monster_state &m : c->last_state->monsters ) {
                                if( me && std::abs( m.x - me->x ) <= 1 && std::abs( m.y - me->y ) <= 1 && !m.dead ) {
                                    c->send_attack( m.x - me->x, m.y - me->y );
                                    attacked = true;
                                    break;
                                }
                            }
                        }
                        if( !attacked ) {
                            c->send_move( ( t / 4 ) % 2 == 0 ? 1 : -1, 0 );
                        }
                    }
                }
                heal_everyone();
                const auto t0 = std::chrono::steady_clock::now();
                fx.turn( s.clients );
                turn_us.push_back( std::chrono::duration_cast<std::chrono::microseconds>(
                                       std::chrono::steady_clock::now() - t0 ).count() );
            }
            const host_session::stats &after = s.host->get_stats();
            std::sort( turn_us.begin(), turn_us.end() );
            double mean = 0;
            for( int64_t v : turn_us ) {
                mean += static_cast<double>( v );
            }
            mean /= turn_us.size();
            const double per_turn = static_cast<double>( turns );
            const auto d = []( uint64_t a, uint64_t b ) {
                return static_cast<double>( a - b );
            };
            std::vector<int64_t> lat;
            for( bot_client *c : s.clients ) {
                lat.insert( lat.end(), c->latency_us.begin(), c->latency_us.end() );
            }
            std::sort( lat.begin(), lat.end() );
            std::cout << "P15BENCH zombies=" << zombies << " players=" << players
                      << " monsters=" << get_creature_tracker().get_monsters_list().size()
                      << " turn_mean_us=" << mean
                      << " turn_p99_us=" << turn_us[turn_us.size() * 99 / 100]
                      << " pump_in_us_per_turn=" << d( after.pump_in_us, before.pump_in_us ) / per_turn
                      << " pump_out_us_per_turn=" << d( after.pump_out_us, before.pump_out_us ) / per_turn
                      << " state_build_us_per_turn=" << d( after.state_build_us, before.state_build_us ) / per_turn
                      << " execute_us_per_turn=" << d( after.execute_us, before.execute_us ) / per_turn
                      << " states_built_per_turn=" << d( after.states_built, before.states_built ) / per_turn
                      << " states_sent_per_turn=" << d( after.states_sent, before.states_sent ) / per_turn
                      << " state_bytes_per_turn=" << d( after.state_bytes, before.state_bytes ) / per_turn
                      << " applied=" << d( after.inputs_applied, before.inputs_applied )
                      << " attacks=" << d( after.attacks, before.attacks )
                      << " lat_p50_us=" << ( lat.empty() ? 0 : lat[lat.size() / 2] )
                      << " rss_kb_delta=" << rss_kb() - rss_before
                      << " rss_kb=" << rss_kb() << "\n";
        }
    }
}
