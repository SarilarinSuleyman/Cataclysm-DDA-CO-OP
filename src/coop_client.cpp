#include "coop_client.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "action.h"
#include "avatar.h"
#include "bodypart.h"
#include "calendar.h"
#include "character.h"
#include "coop_mode.h"
#include "coop_net.h"
#include "coop_session.h"
#include "coordinates.h"
#include "creature_tracker.h"
#include "debug.h"
#include "faction.h"
#include "field.h"
#include "game.h"
#include "input_context.h"
#include "item.h"
#include "map.h"
#include "mapdata.h"
#include "memory_fast.h"
#include "messages.h"
#include "monster.h"
#include "mtype.h"
#include "npc.h"
#include "output.h"
#include "overmapbuffer.h"
#include "point.h"
#include "trap.h"
#include "type_id.h"
#include "ui_manager.h"

static const faction_id faction_your_followers( "your_followers" );
static const ter_str_id ter_t_open_air( "t_open_air" );

namespace coop_client
{

using namespace coop_net;

namespace
{

using sm_key = std::tuple<int, int, int>;

struct client_state {
    bool tried = false;
    bool running = false;
    std::unique_ptr<tcp_client_transport> transport;
    std::string address;
    bool hello_sent = false;
    int slot = 0;
    std::string token;
    uint32_t next_seq = 1;
    // Inputs sent and not yet answered, and the held-key repeat filter.
    std::set<uint32_t> unanswered;
    input_repeat_filter repeats;
    // P1-6c: the host epoch to stamp inputs with, and the shared mode.
    uint32_t epoch = 0;
    bool paused = false;
    bool settings_sent = false;
    std::optional<state_msg> state;
    bool state_dirty = false;
    // Latest chunk per submap, and the chunk version (or blank) written into
    // the local map for each submap.
    std::map<sm_key, map_chunk_msg> chunks;
    std::set<sm_key> pending_chunks;
    std::set<sm_key> written;
    bool placed = false;
    bool dead_noted = false;
    std::map<uint32_t, weak_ptr_fast<monster>> monsters;
    std::map<int, character_id> players;    // slot -> local mirror npc
    bool redraw = true;
};

client_state &cs()
{
    static client_state s;
    return s;
}

// Reconnect token from the last session in this process: loading a game
// again rejoins the same slot and character.
std::string &saved_token()
{
    static std::string t;
    return t;
}

tripoint_abs_sm sm_of( const sm_key &k )
{
    return tripoint_abs_sm( std::get<0>( k ), std::get<1>( k ), std::get<2>( k ) );
}

// Writes one chunk (or a blank for unknown data) into the local map. Returns
// false when the submap is not in the local map now.
bool write_chunk( const sm_key &k, const map_chunk_msg *c )
{
    map &here = get_map();
    const tripoint_bub_ms origin = here.get_bub( project_to<coords::ms>( sm_of( k ) ) );
    if( !here.inbounds( origin ) ||
        !here.inbounds( origin + tripoint_rel_ms( chunk_size - 1, chunk_size - 1, 0 ) ) ) {
        return false;
    }
    const bool known = c != nullptr && c->known &&
                       c->tiles.size() == static_cast<size_t>( chunk_size * chunk_size );
    for( int y = 0; y < chunk_size; ++y ) {
        for( int x = 0; x < chunk_size; ++x ) {
            const tripoint_bub_ms p = origin + tripoint_rel_ms( x, y, 0 );
            here.i_clear( p );
            here.clear_fields( p );
            if( here.tr_at( p ).loadid ) {
                here.remove_trap( p );
            }
            if( !known ) {
                // Unknown: nothing at the character's level, open sky above
                // it (a solid "nothing" overhead would darken everything).
                here.furn_set( p, furn_str_id::NULL_ID() );
                here.ter_set( p, std::get<2>( k ) > get_avatar().posz() ? ter_t_open_air :
                              ter_str_id::NULL_ID() );
                continue;
            }
            const chunk_tile &t = c->tiles[static_cast<size_t>( y ) * chunk_size + x];
            // Ids beyond what this process loaded are ignored (the content
            // hash in the handshake should make them identical anyway).
            const ter_id ter( t.ter < ter_t::count() ? static_cast<int>( t.ter ) : 0 );
            const furn_id furn( t.furn < furn_t::count() ? static_cast<int>( t.furn ) : 0 );
            here.ter_set( p, ter );
            here.furn_set( p, furn );
            // A terrain with a built-in trap already brings it; a placed trap
            // can only exist on terrain without one (map::trap_set refuses).
            if( t.trap != 0 && t.trap < trap::count() && ter->trap == tr_null ) {
                here.trap_set( p, trap_id( static_cast<int>( t.trap ) ) );
            }
            const field_type_id fd( static_cast<int>( t.field ) );
            if( t.field != 0 && t.field < field_type::count() ) {
                here.add_field( p, fd, std::max<int>( 1, t.field_intensity ), 0_turns, false );
            }
            if( t.item > 0 && t.item <= c->items.size() ) {
                const itype_id type( c->items[t.item - 1] );
                if( type.is_valid() ) {
                    here.add_item( p, item( type, calendar::turn ) );
                    if( t.more_items ) {
                        here.add_item( p, item( type, calendar::turn ) );
                    }
                }
            }
        }
    }
    return true;
}

} // namespace

bool write_map_chunk( const map_chunk_msg &chunk )
{
    return write_chunk( sm_key( chunk.x, chunk.y, chunk.z ), &chunk );
}

namespace
{

// Brings the local map up to date: new chunks, chunks for submaps that came
// into the local map with a shift, and blanks where the host has no data.
void apply_map()
{
    client_state &s = cs();
    map &here = get_map();
    const int z = get_avatar().posz();
    for( auto it = s.pending_chunks.begin(); it != s.pending_chunks.end(); ) {
        auto found = s.chunks.find( *it );
        if( found != s.chunks.end() && write_chunk( *it, &found->second ) ) {
            s.written.insert( *it );
            it = s.pending_chunks.erase( it );
            s.redraw = true;
        } else {
            ++it;
        }
    }
    // Every submap of the local map at the avatar's level and the one above
    // (roofs: lighting) shows host data or nothing, never local mapgen.
    const tripoint_abs_sm corner = here.get_abs_sub();
    for( int zz = z; zz <= std::min( z + 1, OVERMAP_HEIGHT ); ++zz ) {
        for( int y = 0; y < MAPSIZE; ++y ) {
            for( int x = 0; x < MAPSIZE; ++x ) {
                const sm_key k( corner.x() + x, corner.y() + y, zz );
                if( s.written.count( k ) ) {
                    continue;
                }
                auto found = s.chunks.find( k );
                if( write_chunk( k, found != s.chunks.end() ? &found->second : nullptr ) ) {
                    if( found != s.chunks.end() ) {
                        s.pending_chunks.erase( k );
                    }
                    s.written.insert( k );
                    s.redraw = true;
                }
            }
        }
    }
}

void forget_mirrors()
{
    client_state &s = cs();
    s.monsters.clear();
    s.players.clear();
}

void remove_mirror_npc( const character_id &id )
{
    g->remove_npc( id );
    overmap_buffer.remove_npc( id );
}

npc *mirror_npc( const player_state &ps )
{
    client_state &s = cs();
    auto it = s.players.find( ps.slot );
    if( it != s.players.end() ) {
        if( npc *guy = g->find_npc( it->second ) ) {
            return guy;
        }
        remove_mirror_npc( it->second );
        s.players.erase( it );
    }
    shared_ptr_fast<npc> tmp = make_shared_fast<npc>();
    tmp->normalize();
    tmp->randomize();
    tmp->name = ps.name.empty() ? "Player " + std::to_string( ps.slot ) : ps.name;
    tmp->spawn_at_precise( tripoint_abs_ms( ps.x, ps.y, ps.z ) );
    tmp->set_fac( faction_your_followers );
    tmp->set_attitude( NPCATT_NULL );
    overmap_buffer.insert_npc( tmp );
    g->load_npcs();
    npc *guy = g->find_npc( tmp->getID() );
    if( guy != nullptr ) {
        s.players[ps.slot] = guy->getID();
    }
    return guy;
}

void apply_players( const state_msg &st )
{
    client_state &s = cs();
    avatar &u = get_avatar();
    map &here = get_map();
    std::set<character_id> keep;
    for( const player_state &ps : st.players ) {
        const tripoint_abs_ms pos( ps.x, ps.y, ps.z );
        if( ps.slot == s.slot ) {
            if( !ps.alive ) {
                if( !s.dead_noted ) {
                    s.dead_noted = true;
                    add_msg( m_bad, "You died.  You can watch, or leave the session." );
                }
                continue;
            }
            // (Not named "far": <windows.h> defines far and near as macros.)
            const bool jump = !s.placed || u.posz() != pos.z() || rl_dist( u.pos_abs(), pos ) > 40;
            if( jump ) {
                // First placement or a jump: load the area around the host's
                // position, then stand there. Creatures are unloaded.
                g->place_player_overmap( project_to<coords::omt>( pos ), false );
                forget_mirrors();
                s.placed = true;
            }
            if( u.pos_abs() != pos ) {
                u.setpos( pos, false );
                g->update_map( u );
            }
            continue;
        }
        if( !ps.alive ) {
            auto it = s.players.find( ps.slot );
            if( it != s.players.end() ) {
                remove_mirror_npc( it->second );
                s.players.erase( it );
            }
            continue;
        }
        if( !here.inbounds( here.get_bub( pos ) ) ) {
            continue;
        }
        if( npc *guy = mirror_npc( ps ) ) {
            if( guy->pos_abs() != pos ) {
                guy->setpos( pos, false );
            }
            keep.insert( guy->getID() );
        }
    }
    // Local NPCs that are not mirrors (scratch world spawns) are removed.
    std::vector<character_id> stray;
    for( npc &guy : g->all_npcs() ) {
        if( !keep.count( guy.getID() ) ) {
            stray.push_back( guy.getID() );
        }
    }
    for( const character_id &id : stray ) {
        remove_mirror_npc( id );
        for( auto it = s.players.begin(); it != s.players.end(); ) {
            it = it->second == id ? s.players.erase( it ) : std::next( it );
        }
    }
    // Own body: HP per part (a dead player is kept at 1 so the local game
    // does not run its own death handling).
    if( st.self ) {
        for( const self_state::part &pt : st.self->parts ) {
            const bodypart_str_id bp( pt.id );
            if( !bp.is_valid() || !u.has_part( bp.id() ) ) {
                continue;
            }
            u.set_part_hp_max( bp.id(), std::max( 1, pt.hp_max ) );
            u.set_part_hp_cur( bp.id(), std::max( 1, pt.hp ) );
        }
    }
}

void apply_monsters( const state_msg &st )
{
    client_state &s = cs();
    map &here = get_map();
    creature_tracker &creatures = get_creature_tracker();
    std::set<uint32_t> wanted;
    for( const monster_state &m : st.monsters ) {
        if( !m.dead ) {
            wanted.insert( m.id );
        }
    }
    // Mirrors that are gone, and local monsters that are not mirrors.
    std::set<const monster *> mirrors;
    for( auto it = s.monsters.begin(); it != s.monsters.end(); ) {
        shared_ptr_fast<monster> mon = it->second.lock();
        if( !mon || mon->is_dead() ) {
            it = s.monsters.erase( it );
            continue;
        }
        if( !wanted.count( it->first ) ) {
            g->remove_zombie( *mon );
            it = s.monsters.erase( it );
            continue;
        }
        mirrors.insert( mon.get() );
        ++it;
    }
    std::vector<monster *> stray;
    for( monster &mon : g->all_monsters() ) {
        if( !mirrors.count( &mon ) ) {
            stray.push_back( &mon );
        }
    }
    for( monster *mon : stray ) {
        g->remove_zombie( *mon );
    }
    // Two passes: a monster can move into a tile another one just left.
    for( int pass = 0; pass < 2; ++pass ) {
        for( const monster_state &m : st.monsters ) {
            if( m.dead ) {
                continue;
            }
            const tripoint_abs_ms pos( m.x, m.y, m.z );
            const tripoint_bub_ms bub = here.get_bub( pos );
            if( !here.inbounds( bub ) ) {
                continue;
            }
            auto it = s.monsters.find( m.id );
            shared_ptr_fast<monster> mon = it != s.monsters.end() ? it->second.lock() : nullptr;
            if( mon ) {
                if( mon->pos_abs() != pos && creatures.creature_at( bub ) == nullptr ) {
                    mon->setpos( here, bub, false );
                }
                mon->set_hp( std::max( 1, m.hp ) );
                continue;
            }
            const mtype_id type( m.type );
            if( !type.is_valid() || creatures.creature_at( bub ) != nullptr ) {
                continue;
            }
            if( monster *placed = g->place_critter_at( type, bub ) ) {
                placed->set_hp( std::max( 1, m.hp ) );
                s.monsters[m.id] = creatures.find( placed->pos_abs() );
            }
        }
    }
}

void apply_state()
{
    client_state &s = cs();
    if( !s.state ) {
        return;
    }
    const state_msg &st = *s.state;
    calendar::turn = calendar::turn_zero + time_duration::from_turns( st.turn );
    // P1-6c: the session's pace and pause state, as the host decided it.
    coop_mode::view v;
    v.mode = st.mode == 1 ? coop_mode::pace::combat : coop_mode::pace::realtime;
    v.origin = static_cast<coop_mode::combat_origin>( st.origin );
    v.paused = st.paused;
    v.epoch = st.epoch;
    v.round = st.round;
    v.safe_rounds = st.safe_rounds;
    v.exit_rounds = st.exit_rounds;
    v.waiting = st.waiting;
    const coop_mode::view old = coop_mode::current_view();
    if( v.mode != old.mode ) {
        if( v.mode == coop_mode::pace::combat ) {
            add_msg( m_warning, "Combat mode!  Everyone acts in turns now." );
        } else {
            add_msg( m_info, "Back to real time." );
        }
    }
    coop_mode::set_client_view( v );
    s.epoch = st.epoch;
    s.paused = st.paused;
    apply_players( st );
    apply_map();
    if( s.placed ) {
        apply_monsters( st );
    }
    s.redraw = true;
}

void send_input( input_action a, const point_rel_ms &d, const std::string &item_id = std::string() )
{
    client_state &s = cs();
    if( s.paused ) {
        // The host decides when the game continues; nothing is queued.
        add_msg( m_info, "The game is paused." );
        return;
    }
    input_msg m;
    m.seq = s.next_seq;
    m.epoch = s.epoch;
    m.action = a;
    m.dx = static_cast<int8_t>( std::clamp( d.x(), -1, 1 ) );
    m.dy = static_cast<int8_t>( std::clamp( d.y(), -1, 1 ) );
    m.item = item_id;
    if( !s.repeats.should_send( m, input_repeat_filter::clock::now(), s.unanswered.size() ) ) {
        return;     // an automatic key repeat while the previous input is pending
    }
    ++s.next_seq;
    s.unanswered.insert( m.seq );
    s.transport->send( 0, encode( m ) );
}

std::optional<point_rel_ms> ask_direction( const std::string &prompt, bool allow_here )
{
    const std::optional<tripoint_bub_ms> p = choose_adjacent( prompt );
    if( !p ) {
        return std::nullopt;
    }
    const tripoint_rel_ms d = *p - get_avatar().pos_bub();
    if( d.z() != 0 || ( !allow_here && d.xy() == point_rel_ms::zero ) ) {
        return std::nullopt;
    }
    return d.xy();
}

void note_result( const input_result_msg &r )
{
    switch( r.reason ) {
        case result_reason::hit:
            add_msg( m_good, "You hit the %s for %d damage.", r.text, r.detail );
            return;
        case result_reason::missed:
            add_msg( m_neutral, "You miss the %s.", r.text );
            return;
        case result_reason::target_killed:
            add_msg( m_good, "You kill the %s!", r.text );
            return;
        case result_reason::picked_up:
            add_msg( m_good, "You pick up %s.", r.text );
            return;
        case result_reason::opened_door:
            add_msg( m_info, "You open the door." );
            return;
        case result_reason::world_paused:
            add_msg( m_info, "The game is paused." );
            return;
        case result_reason::combat_already:
            add_msg( m_info, "Already in combat mode." );
            return;
        case result_reason::combat_threatened:
            add_msg( m_warning, "Combat mode can't end while someone is in danger." );
            return;
        case result_reason::not_in_combat:
            add_msg( m_info, "Not in combat mode." );
            return;
        case result_reason::threats_ignored:
            if( r.detail > 0 ) {
                add_msg( m_info, r.detail == 1 ? "Ignoring enemy!" : "Ignoring enemies!" );
            }
            return;
        default:
            break;
    }
    switch( r.status ) {
        case input_status::applied:
            return;
        case input_status::blocked:
        case input_status::invalid: {
            static const std::map<result_reason, std::string> why = {
                { result_reason::impassable, "You can't move there." },
                { result_reason::occupied, "Something is in the way." },
                { result_reason::no_target, "There is nothing there to attack." },
                { result_reason::player_target, "You won't attack another player." },
                { result_reason::not_hostile, "You won't attack that." },
                { result_reason::not_visible, "You can't see that." },
                { result_reason::no_item, "There is nothing there to pick up." },
                { result_reason::cannot_carry, "You can't carry that." },
                { result_reason::not_a_door, "There is no door there." },
                { result_reason::door_blocked, "Something is in the doorway." },
                { result_reason::dead, "You are dead." },
            };
            auto it = why.find( r.reason );
            if( it != why.end() ) {
                add_msg( m_bad, it->second );
            }
            return;
        }
        case input_status::superseded:
        case input_status::stale:
        case input_status::rate_limited:
        case input_status::paused:
            return;
    }
}

void send_settings()
{
    client_state &s = cs();
    if( !s.transport ) {
        return;
    }
    const coop_mode::safe_settings mine = coop_mode::local_settings();
    settings_msg m;
    m.safe_mode = mine.enabled;
    m.proximity = mine.proximity;
    m.when_driving = mine.when_driving;
    m.ignore_turns = mine.ignore_turns;
    m.rules_json = mine.rules_json;
    s.transport->send( 0, encode( m ) );
    s.settings_sent = true;
}

// Returns true when the player asked to leave.
bool handle_key()
{
    input_context ctxt = get_default_mode_input_context();
    ctxt.set_timeout( 30 );
    const std::string action = ctxt.handle_input();
    if( action == "TIMEOUT" || action.empty() ) {
        return false;
    }
    const action_id act = look_up_action( action );
    const point_rel_ms delta = get_delta_from_movement_action( act, iso_rotate::yes );
    cs().redraw = true;
    if( delta != point_rel_ms::zero ) {
        send_input( input_action::move, delta );
        return false;
    }
    switch( act ) {
        case ACTION_NULL:
            return false;
        case ACTION_PAUSE:
            send_input( input_action::wait, point_rel_ms::zero );
            return false;
        case ACTION_OPEN:
            if( const std::optional<point_rel_ms> d = ask_direction( "Open where?", false ) ) {
                send_input( input_action::open_door, *d );
            }
            return false;
        case ACTION_CLOSE:
            if( const std::optional<point_rel_ms> d = ask_direction( "Close where?", false ) ) {
                send_input( input_action::close_door, *d );
            }
            return false;
        case ACTION_PICKUP:
        case ACTION_PICKUP_ALL:
            if( const std::optional<point_rel_ms> d = ask_direction( "Pick up from where?", true ) ) {
                send_input( input_action::pickup, *d );
            }
            return false;
        case ACTION_LOOK:
            g->look_around();
            return false;
        case ACTION_COOP_COMBAT:
            send_input( coop_mode::current_view().mode == coop_mode::pace::combat ?
                        input_action::combat_exit : input_action::combat_enter, point_rel_ms::zero );
            return false;
        case ACTION_IGNORE_ENEMY:
            send_input( input_action::ignore_threats, point_rel_ms::zero );
            return false;
        case ACTION_TOGGLE_SAFEMODE:
            // The player's own Safe Mode decides whether their threats start
            // combat mode; the host evaluates it with these settings.
            g->safe_mode = g->safe_mode == SAFE_MODE_OFF ? SAFE_MODE_ON : SAFE_MODE_OFF;
            add_msg( m_info, g->safe_mode == SAFE_MODE_OFF ? "Safe mode OFF!" : "Safe mode ON!" );
            send_settings();
            return false;
        case ACTION_MESSAGES:
            Messages::display_messages();
            return false;
        case ACTION_SUICIDE:
        case ACTION_SAVE:
        case ACTION_QUICKSAVE:
            return query_yn( "Leave the co-op session?  (Nothing is saved on this computer.)" );
        default:
            add_msg( m_info, "\"%s\" is not available in the co-op client yet.", action_ident( act ) );
            return false;
    }
}

void handle_message( const bytes &data, bool &quit )
{
    client_state &s = cs();
    const std::optional<msg_type> type = peek_type( data );
    if( !type ) {
        return;
    }
    switch( *type ) {
        case msg_type::welcome:
            if( std::optional<welcome_msg> w = decode_welcome( data ) ) {
                s.slot = w->slot;
                s.token = w->token;
                s.epoch = w->epoch;
                send_settings();
                add_msg( m_good, "Connected to the co-op host as player %d.", s.slot );
            }
            return;
        case msg_type::reject:
            if( std::optional<reject_msg> r = decode_reject( data ) ) {
                if( r->reason == "unknown reconnect token" ) {
                    saved_token().clear();  // the host restarted: join as new
                }
                popup( "The co-op host refused the connection: %s", r->reason );
                quit = true;
            }
            return;
        case msg_type::state:
            if( std::optional<state_msg> st = decode_state( data ) ) {
                s.state = std::move( *st );
                s.state_dirty = true;
            }
            return;
        case msg_type::map_chunk:
            if( std::optional<map_chunk_msg> c = decode_map_chunk( data ) ) {
                const sm_key k( c->x, c->y, c->z );
                s.chunks[k] = std::move( *c );
                s.pending_chunks.insert( k );
                s.written.erase( k );
            }
            return;
        case msg_type::input_result:
            if( std::optional<input_result_msg> r = decode_input_result( data ) ) {
                s.unanswered.erase( r->seq );
                note_result( *r );
            }
            return;
        case msg_type::ui_request:
            if( std::optional<ui_request_msg> u = decode_ui_request( data ) ) {
                add_msg( m_info, "%s", u->text );
            }
            return;
        default:
            return;
    }
}

void stop()
{
    client_state &s = cs();
    if( s.transport ) {
        s.transport->send( 0, encode_bye() );
        s.transport->poll();
    }
    if( !s.token.empty() ) {
        saved_token() = s.token;
    }
    // The next game loaded in this process connects again.
    s = client_state();
    coop_mode::set_client_view( coop_mode::view() );
    coop_mode::set_client_process( false );
}

} // namespace

bool active()
{
    return cs().running;
}

bool run_frame( bool &quit )
{
    client_state &s = cs();
    quit = false;
    if( !s.tried ) {
        s.tried = true;
        const char *env = std::getenv( "CATA_COOP_CONNECT" );
        if( env == nullptr ) {
            return false;
        }
        const std::string address = env;
        const size_t colon = address.rfind( ':' );
        const int port = colon == std::string::npos ? 0 : std::atoi( address.c_str() + colon + 1 );
        const std::string host = colon == std::string::npos ? address : address.substr( 0, colon );
        s.running = true;
        s.address = address;
        coop_mode::set_client_process( true );
        if( port <= 0 || port > 65535 ) {
            popup( "CATA_COOP_CONNECT must be <ip>:<port>, not \"%s\".", address );
            quit = true;
            stop();
            return true;
        }
        s.transport = std::make_unique<tcp_client_transport>( host, static_cast<uint16_t>( port ) );
        if( !s.transport->connected() ) {
            popup( "Could not connect to the co-op host at %s.", address );
            quit = true;
            stop();
            return true;
        }
        add_msg( m_info, "Connecting to the co-op host at %s…", address );
        DebugLog( D_INFO, D_MAIN ) << "co-op client connecting to " << address;
    }
    if( !s.running ) {
        return false;
    }
    for( transport_event &ev : s.transport->poll() ) {
        switch( ev.kind ) {
            case transport_event_kind::connected:
                if( !s.hello_sent ) {
                    hello_msg h;
                    h.build = coop_session::local_build_id();
                    h.content_hash = coop_session::local_content_hash();
                    h.name = get_avatar().get_name();
                    h.flags = hello_want_map;
                    h.token = saved_token();
                    s.transport->send( 0, encode( h ) );
                    s.hello_sent = true;
                }
                break;
            case transport_event_kind::disconnected:
                popup( "The connection to the co-op host was lost." );
                quit = true;
                break;
            case transport_event_kind::message:
                handle_message( ev.data, quit );
                break;
        }
        if( quit ) {
            stop();
            return true;
        }
    }
    if( s.state_dirty ) {
        s.state_dirty = false;
        apply_state();
    } else if( !s.pending_chunks.empty() ) {
        apply_map();
    }
    if( s.redraw ) {
        s.redraw = false;
        map &here = get_map();
        here.build_map_cache( get_avatar().posz() );
        g->mon_info_update();
        g->invalidate_main_ui_adaptor();
        ui_manager::redraw();
    }
    if( s.slot != 0 && handle_key() ) {
        quit = true;
        stop();
        return true;
    }
    if( s.slot == 0 ) {
        // Waiting for the welcome: keep the screen responsive.
        input_context ctxt( "COOP_CLIENT_WAIT" );
        ctxt.register_action( "QUIT" );
        ctxt.set_timeout( 30 );
        if( ctxt.handle_input() == "QUIT" &&
            query_yn( "Stop connecting to the co-op host?" ) ) {
            quit = true;
            stop();
        }
    }
    return true;
}

} // namespace coop_client
