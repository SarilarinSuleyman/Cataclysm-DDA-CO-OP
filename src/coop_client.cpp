#include "coop_client.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

#include "action.h"
#include "avatar.h"
#include "bodypart.h"
#include "calendar.h"
#include "character.h"
#include "coop_mode.h"
#include "coop_net.h"
#include "coop_trace.h"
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
#include "overmap.h"
#include "overmapbuffer.h"
#include "mutation.h"
#include "weather.h"
#include "point.h"
#include "trap.h"
#include "type_id.h"
#include "vehicle.h"
#include "vpart_position.h"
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
    // The host epoch to stamp inputs with, and the shared pause.
    uint32_t epoch = 0;
    bool paused = false;
    // Ranged aiming: the answer to our aim_begin, once it arrived.
    uint32_t aim_seq = 0;
    std::optional<input_result_msg> aim_answer;
    // P1-6c follow-up: how each player looks, as the host says.
    std::map<int, appearance_msg> looks;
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
// Overlays to draw for a local character (own avatar, player mirrors), as
// the host computed them. Kept outside client_state so tests can use it.
std::map<character_id, std::vector<std::pair<std::string, std::string>>> &overlay_table()
{
    static std::map<character_id, std::vector<std::pair<std::string, std::string>>> t;
    return t;
}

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
    // Vehicles are not sent yet: a vehicle on this submap can only be the
    // client's own (from its scratch world before it connected). Remove it,
    // so the client never shows a vehicle the host does not have.
    std::vector<vehicle *> local_vehicles;
    for( const wrapped_vehicle &wv : here.get_vehicles( origin,
            origin + tripoint_rel_ms( chunk_size - 1,
                                      chunk_size - 1, 0 ) ) ) {
        local_vehicles.push_back( wv.v );
    }
    for( vehicle *v : local_vehicles ) {
        here.destroy_vehicle( v );
    }
    for( int y = 0; y < chunk_size; ++y ) {
        for( int x = 0; x < chunk_size; ++x ) {
            const tripoint_bub_ms p = origin + tripoint_rel_ms( x, y, 0 );
            here.i_clear( p );
            // P1-7 measurement: the field this tile had before the chunk
            // (to see fields the client made itself, or stale ones).
            const field_type_id old_field = coop_trace::enabled() ?
                                            here.field_at( p ).displayed_field_type() : field_type_id();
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
            if( coop_trace::enabled() ) {
                const field_type_id now_field = here.field_at( p ).displayed_field_type();
                // Every tile with a field before or after the write: a field
                // the client had that the host did not send was made locally.
                if( now_field || old_field ) {
                    const tripoint_abs_ms a = here.get_abs( p );
                    coop_trace::mark( "c_field", a.x() * 100000LL + a.y(), a.z(), now_field.to_i(),
                                      old_field.to_i(), get_avatar().sees( here, p ) ? 1 : 0 );
                }
            }
            if( t.item > 0 && t.item <= c->items.size() ) {
                // "type" or, for a corpse, "type|monster" (the host's corpse
                // of that monster, drawn as on the host).
                const std::string &entry = c->items[t.item - 1];
                const size_t bar = entry.find( '|' );
                const itype_id type( entry.substr( 0, bar ) );
                const mtype_id corpse_of( bar == std::string::npos ? std::string() : entry.substr( bar + 1 ) );
                if( type.is_valid() ) {
                    const item shown = bar != std::string::npos && corpse_of.is_valid() ?
                                       item::make_corpse( corpse_of, calendar::turn ) : item( type, calendar::turn );
                    here.add_item( p, shown );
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

namespace
{
void apply_monsters( const state_msg &st );
void apply_look( Character &c, const appearance_msg &a );
} // namespace

void apply_look_for_tests( Character &c, const coop_net::appearance_msg &a )
{
    apply_look( c, a );
}

void apply_monsters_for_tests( const state_msg &st )
{
    apply_monsters( st );
}

int monster_mirror_count()
{
    int n = 0;
    for( const auto &kv : cs().monsters ) {
        n += kv.second.lock() ? 1 : 0;
    }
    return n;
}

void reset_for_tests()
{
    cs().monsters.clear();
}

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

// Makes a character look like the host's character: sex, traits (hair,
// skin, eyes and mutations, with their variants), worn and wielded items.
// Nothing here is simulated; the client only draws it.
void apply_look( Character &c, const appearance_msg &a )
{
    const auto split = []( const std::string & s ) {
        const size_t bar = s.find( '|' );
        return bar == std::string::npos ? std::make_pair( s, std::string() ) :
               std::make_pair( s.substr( 0, bar ), s.substr( bar + 1 ) );
    };
    if( !a.name.empty() ) {
        c.name = a.name;
    }
    c.male = a.male;
    c.clear_mutations();
    for( const std::string &t : a.traits ) {
        const auto [id, variant] = split( t );
        const trait_id trait( id );
        if( !trait.is_valid() ) {
            continue;
        }
        c.set_mutation( trait, variant.empty() ? nullptr : trait->variant( variant ) );
    }
    c.clear_worn();
    for( const std::string &w : a.worn ) {
        const auto [id, variant] = split( w );
        const itype_id type( id );
        if( !type.is_valid() ) {
            continue;
        }
        item it( type, calendar::turn );
        if( !variant.empty() ) {
            it.set_itype_variant( variant );
        }
        c.wear_item( it, false, false, false, true );
    }
    c.calc_encumbrance();
    if( a.wielded.empty() || !itype_id( a.wielded ).is_valid() ) {
        c.remove_weapon();
    } else {
        c.set_wielded_item( item( itype_id( a.wielded ), calendar::turn ) );
    }
    // Drawing uses exactly the host's overlay list (effects, bionics and
    // mutation states included), not one rebuilt here.
    std::vector<std::pair<std::string, std::string>> &o = overlay_table()[c.getID()];
    o.clear();
    for( const std::string &s : a.overlays ) {
        const auto [id, variant] = split( s );
        o.emplace_back( id, variant );
    }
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
        auto look = s.looks.find( ps.slot );
        if( look != s.looks.end() ) {
            apply_look( *guy, look->second );
        }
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
                coop_trace::mark( "c_pos", pos.x() * 100000LL + pos.y(), st.turn );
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
    // Move or create the mirrors. A mirror can only enter a free tile, and its
    // target may still hold another mirror that moves this time too (a line
    // of monsters walking away, two monsters swapping places). So: repeat
    // until nothing changes; then mirrors still blocked by other mirrors (a
    // cycle) are created afresh at their targets (P1-6c follow-up: with only
    // two passes, such mirrors stayed one or two tiles behind until a later
    // state).
    std::vector<const monster_state *> pending;
    for( const monster_state &m : st.monsters ) {
        if( !m.dead && here.inbounds( here.get_bub( tripoint_abs_ms( m.x, m.y, m.z ) ) ) ) {
            pending.push_back( &m );
        }
    }
    bool progress = true;
    while( progress && !pending.empty() ) {
        progress = false;
        for( auto it = pending.begin(); it != pending.end(); ) {
            const monster_state &m = **it;
            const tripoint_abs_ms pos( m.x, m.y, m.z );
            const tripoint_bub_ms bub = here.get_bub( pos );
            auto found = s.monsters.find( m.id );
            shared_ptr_fast<monster> mon = found != s.monsters.end() ? found->second.lock() : nullptr;
            if( mon ) {
                mon->set_hp( std::max( 1, m.hp ) );
                if( mon->pos_abs() == pos ) {
                    it = pending.erase( it );
                    progress = true;
                    continue;
                }
                if( creatures.creature_at( bub ) == nullptr ) {
                    mon->setpos( here, bub, false );
                    it = pending.erase( it );
                    progress = true;
                    continue;
                }
                ++it;
                continue;
            }
            const mtype_id type( m.type );
            if( !type.is_valid() ) {
                it = pending.erase( it );
                continue;
            }
            if( creatures.creature_at( bub ) == nullptr ) {
                if( monster *placed = g->place_critter_at( type, bub ) ) {
                    placed->set_hp( std::max( 1, m.hp ) );
                    s.monsters[m.id] = creatures.find( placed->pos_abs() );
                }
                it = pending.erase( it );
                progress = true;
                continue;
            }
            ++it;
        }
    }
    // Left over: mirrors whose targets hold other mirrors that cannot move
    // first (cycles). Take them all off the map, then place them again.
    std::vector<const monster_state *> recreate;
    for( const monster_state *m : pending ) {
        auto found = s.monsters.find( m->id );
        if( found == s.monsters.end() ) {
            continue;
        }
        if( shared_ptr_fast<monster> mon = found->second.lock() ) {
            const Creature *blocker = creatures.creature_at( here.get_bub( tripoint_abs_ms( m->x, m->y,
                                      m->z ) ) );
            const monster *blocking_mon = blocker != nullptr ? blocker->as_monster() : nullptr;
            bool blocked_by_mirror = false;
            for( const auto &kv : s.monsters ) {
                if( blocking_mon != nullptr && kv.second.lock().get() == blocking_mon ) {
                    blocked_by_mirror = true;
                }
            }
            if( blocked_by_mirror ) {
                recreate.push_back( m );
            }
        }
    }
    for( const monster_state *m : recreate ) {
        auto found = s.monsters.find( m->id );
        if( shared_ptr_fast<monster> mon = found->second.lock() ) {
            g->remove_zombie( *mon );
        }
        s.monsters.erase( found );
    }
    for( const monster_state *m : recreate ) {
        const tripoint_bub_ms bub = here.get_bub( tripoint_abs_ms( m->x, m->y, m->z ) );
        if( creatures.creature_at( bub ) != nullptr ) {
            continue;
        }
        if( monster *placed = g->place_critter_at( mtype_id( m->type ), bub ) ) {
            placed->set_hp( std::max( 1, m->hp ) );
            s.monsters[m->id] = creatures.find( placed->pos_abs() );
        }
    }
    if( coop_trace::enabled() ) {
        // Diagnostics: mirrors that are not where the host says they are.
        for( const monster_state &m : st.monsters ) {
            const tripoint_abs_ms pos( m.x, m.y, m.z );
            if( m.dead || !here.inbounds( here.get_bub( pos ) ) ) {
                continue;
            }
            auto it = s.monsters.find( m.id );
            shared_ptr_fast<monster> mon = it != s.monsters.end() ? it->second.lock() : nullptr;
            const int64_t at = mon ? mon->pos_abs().x() * 100000LL + mon->pos_abs().y() : -1;
            if( at != pos.x() * 100000LL + pos.y() ) {
                coop_trace::mark( "c_mon_bad", st.turn, m.id, pos.x() * 100000LL + pos.y(), at );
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
    // The shared pause, as the host decided it.
    coop_mode::view v;
    v.paused = st.paused;
    v.reason = static_cast<coop_mode::pause_reason>( st.pause_reason );
    v.holder = st.pause_holder;
    v.epoch = st.epoch;
    coop_mode::set_client_view( v );
    s.epoch = st.epoch;
    s.paused = st.paused;
    // The host's weather; the client never computes its own.
    weather_manager &w = get_weather();
    const weather_type_id wid( st.weather );
    if( !st.weather.empty() && wid.is_valid() ) {
        w.weather_id = wid;
    }
    w.temperature = units::from_kelvin( static_cast<float>( st.temperature_mk ) / 1000.0f );
    w.windspeed = st.windspeed;
    w.winddirection = st.winddirection;
    w.weather_precise->temperature = w.temperature;
    w.weather_precise->humidity = st.humidity;
    w.weather_precise->pressure = st.pressure;
    w.weather_precise->windpower = st.windspeed;
    w.weather_precise->winddirection = st.winddirection;
    w.clear_temp_cache();
    apply_players( st );
    apply_map();
    if( s.placed ) {
        apply_monsters( st );
    }
    s.redraw = true;
}

// Returns the sequence number sent, or 0 when nothing was sent.
uint32_t send_input( input_action a, const point_rel_ms &d,
                     const std::string &item_id = std::string(),
                     const point_rel_ms &target = point_rel_ms::zero )
{
    client_state &s = cs();
    // The aiming player's own shot or cancel is what ends their pause.
    const bool own_aim = a == input_action::fire || a == input_action::aim_end;
    if( s.paused && !own_aim ) {
        // The host decides when the game continues; nothing is queued.
        coop_trace::mark( "c_drop", 2, static_cast<int>( a ) );
        add_msg( m_info, "The game is paused." );
        return 0;
    }
    input_msg m;
    m.seq = s.next_seq;
    m.epoch = s.epoch;
    m.action = a;
    m.dx = static_cast<int8_t>( std::clamp( d.x(), -1, 1 ) );
    m.dy = static_cast<int8_t>( std::clamp( d.y(), -1, 1 ) );
    m.item = item_id;
    m.tx = static_cast<int16_t>( target.x() );
    m.ty = static_cast<int16_t>( target.y() );
    if( !own_aim && a != input_action::aim_begin &&
        !s.repeats.should_send( m, input_repeat_filter::clock::now(), s.unanswered.size() ) ) {
        coop_trace::mark( "c_drop", 1, static_cast<int>( a ), m.dx, m.dy, s.unanswered.size() );
        return 0;   // an automatic key repeat while the previous input is pending
    }
    ++s.next_seq;
    s.unanswered.insert( m.seq );
    s.transport->send( 0, encode( m ) );
    coop_trace::mark( "c_send", m.seq, static_cast<int>( a ), m.dx, m.dy, s.unanswered.size() );
    return m.seq;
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
        case result_reason::aiming:
            add_msg( m_info, "You aim your %s.  The game is paused for everyone.", r.text );
            return;
        case result_reason::fired:
            if( r.detail > 0 ) {
                add_msg( m_info, "You fire your %s.", r.text );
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
                { result_reason::no_gun, "You are not wielding a ranged weapon." },
                { result_reason::no_ammo, "You need to reload!" },
                { result_reason::out_of_range, "That is out of range." },
                { result_reason::pause_busy, "The game is already paused." },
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

// Defined below: receive and handle what the host sent.
bool pump_network();

// Set when pump_network() ended the session (connection lost or refused)
// somewhere run_frame() did not call it itself, e.g. inside the key wait;
// run_frame() then ends the game like for its own pump.
bool &session_ended()
{
    static bool ended = false;
    return ended;
}

// Redraws the map view after the host's state or map changed.
void redraw_now()
{
    client_state &s = cs();
    s.redraw = false;
    map &here = get_map();
    here.build_map_cache( get_avatar().posz() );
    g->mon_info_update();
    g->invalidate_main_ui_adaptor();
    ui_manager::redraw();
    coop_trace::mark( "c_drawn", to_turns<int64_t>( calendar::turn - calendar::turn_zero ),
                      get_avatar().pos_abs().x() * 100000LL + get_avatar().pos_abs().y() );
}

// P1-7: while the client waits for a key, the wait is split into short
// slices and the host's messages are handled between them (the wait still
// blocks on input; nothing spins). A result or state is applied and drawn
// within one slice instead of after the whole key wait.
constexpr int key_wait_slice_ms = 8;

void key_wait_poll()
{
    client_state &s = cs();
    if( !s.running || !pump_network() ) {
        return;     // the session ended: run_frame() finishes it
    }
    if( s.redraw ) {
        redraw_now();
    }
}

// Ranged weapons: aiming pauses the game for everyone. Ask the host first;
// once it paused the world, pick the target with the normal look-around
// cursor, then fire (or cancel, which also ends the pause).
void fire_weapon()
{
    client_state &s = cs();
    const uint32_t seq = send_input( input_action::aim_begin, point_rel_ms::zero );
    if( seq == 0 ) {
        return;
    }
    s.aim_seq = seq;
    s.aim_answer.reset();
    const auto give_up = std::chrono::steady_clock::now() + std::chrono::seconds( 5 );
    while( !s.aim_answer && s.running && std::chrono::steady_clock::now() < give_up ) {
        if( !pump_network() ) {
            return;
        }
        std::this_thread::sleep_for( std::chrono::milliseconds( 5 ) );
    }
    s.aim_seq = 0;
    if( !s.aim_answer ) {
        // No answer in time: if the host did pause for us after all, end
        // that pause (otherwise the host answers "not aiming", silently).
        send_input( input_action::aim_end, point_rel_ms::zero );
        add_msg( m_info, "The co-op host did not answer; aiming cancelled." );
        return;
    }
    if( s.aim_answer->reason != result_reason::aiming ) {
        return;     // refused (the reason was shown)
    }
    // The world is stopped: the host's state with the pause arrives meanwhile.
    pump_network();
    g->invalidate_main_ui_adaptor();
    const std::optional<tripoint_bub_ms> target = g->look_around();
    if( !s.running ) {
        return;
    }
    const tripoint_rel_ms d = target ? *target - get_avatar().pos_bub() : tripoint_rel_ms::zero;
    if( target && d.z() == 0 && d.xy() != point_rel_ms::zero ) {
        send_input( input_action::fire, point_rel_ms::zero, std::string(), d.xy() );
    } else {
        send_input( input_action::aim_end, point_rel_ms::zero );
    }
}

// Returns true when the player asked to leave.
bool handle_key()
{
    input_context ctxt = get_default_mode_input_context();
    ctxt.set_timeout( 30 );
    // Only this wait polls the network: the screens a key opens (look
    // around, menus, queries) run without it.
    set_input_background_hook( key_wait_poll, key_wait_slice_ms );
    const std::string action = ctxt.handle_input();
    set_input_background_hook( nullptr );
    if( action == "TIMEOUT" || action.empty() || !cs().running ) {
        return false;
    }
    const action_id act = look_up_action( action );
    const point_rel_ms delta = get_delta_from_movement_action( act, iso_rotate::yes );
    cs().redraw = true;
    if( delta != point_rel_ms::zero ) {
        coop_trace::mark( "c_key", delta.x(), delta.y() );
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
        case ACTION_FIRE:
            fire_weapon();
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
                if( coop_trace::enabled() ) {
                    int64_t me = 0;
                    for( const player_state &ps : st->players ) {
                        if( ps.slot == s.slot ) {
                            me = ps.x * 100000LL + ps.y;
                        }
                    }
                    coop_trace::mark( "c_state", st->turn, me, st->paused ? 1 : 0, st->epoch,
                                      st->monsters.size() );
                }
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
        case msg_type::appearance:
            if( std::optional<appearance_msg> a = decode_appearance( data ) ) {
                s.looks[a->slot] = *a;
                if( a->slot == s.slot ) {
                    apply_look( get_avatar(), *a );
                } else if( s.players.count( a->slot ) ) {
                    if( npc *guy = g->find_npc( s.players[a->slot] ) ) {
                        apply_look( *guy, *a );
                    }
                }
                s.redraw = true;
            }
            return;
        case msg_type::overmap:
            if( std::optional<overmap_msg> m = decode_overmap( data ) ) {
                // The host's overmap around this player: the sidebar's place
                // and minimap show the host's world.
                const int side = 2 * m->radius + 1;
                for( int i = 0; i < side * side; ++i ) {
                    const tripoint_abs_omt p( m->x + i % side - m->radius, m->y + i / side - m->radius, m->z );
                    const oter_str_id id( m->ids[m->cells[i]] );
                    if( id.is_valid() ) {
                        overmap_buffer.ter_set( p, id.id() );
                    }
                    overmap_buffer.set_seen( p, static_cast<om_vision_level>( std::min<int>( m->seen[i],
                                             static_cast<int>( om_vision_level::full ) ) ) );
                }
                s.redraw = true;
            }
            return;
        case msg_type::log:
            if( std::optional<log_msg> l = decode_log( data ) ) {
                static const game_message_type kinds[] = { m_info, m_good, m_bad, m_warning };
                add_msg( kinds[l->kind], "%s", l->text );
                s.redraw = true;
            }
            return;
        case msg_type::input_result:
            if( std::optional<input_result_msg> r = decode_input_result( data ) ) {
                coop_trace::mark( "c_result", r->seq, static_cast<int>( r->status ),
                                  static_cast<int>( r->reason ), r->x * 100000LL + r->y );
                s.unanswered.erase( r->seq );
                if( s.aim_seq != 0 && r->seq == s.aim_seq ) {
                    s.aim_answer = *r;
                }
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
    overlay_table().clear();
    coop_mode::set_client_view( coop_mode::view() );
    coop_mode::set_client_process( false );
}

} // namespace

const std::vector<std::pair<std::string, std::string>> *overlays_for( const Character &c )
{
    const auto &t = overlay_table();
    if( t.empty() ) {
        return nullptr;
    }
    auto it = t.find( c.getID() );
    return it != t.end() ? &it->second : nullptr;
}

bool active()
{
    return cs().running;
}

bool run_frame( bool &quit )
{
    client_state &s = cs();
    quit = false;
    if( session_ended() ) {
        // The connection ended while the client waited for a key.
        session_ended() = false;
        quit = true;
        return true;
    }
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
    if( !pump_network() ) {
        session_ended() = false;
        quit = true;
        return true;
    }
    if( s.redraw ) {
        redraw_now();
    }
    if( s.slot != 0 && handle_key() ) {
        quit = true;
        stop();
        return true;
    }
    if( session_ended() ) {
        // The connection ended during the key wait or an action's screen.
        session_ended() = false;
        quit = true;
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

namespace
{

// Receives and handles everything the host sent; false when the session
// ended (connection lost or refused; stop() has run).
bool pump_network()
{
    client_state &s = cs();
    if( !s.running || !s.transport ) {
        return false;
    }
    bool quit = false;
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
            session_ended() = true;
            return false;
        }
    }
    if( s.state_dirty ) {
        s.state_dirty = false;
        apply_state();
    } else if( !s.pending_chunks.empty() ) {
        apply_map();
    }
    return true;
}

} // namespace

} // namespace coop_client
