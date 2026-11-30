#include "coop_players.h"

#include <algorithm>
#include <map>

#include "avatar.h"
#include "character.h"
#include "coop_clock.h"
#include "coop_events.h"
#include "game.h"
#include "map.h"
#include "npc.h"
#include "perf.h"
#include "type_id.h"
#include "weather.h"

static const efftype_id effect_sleep( "sleep" );

namespace coop_players
{

namespace
{

struct registry_entry {
    intent_source *source = nullptr;
    int slot = 0;
    life_state state = life_state::alive;
    // Moves Character::process_turn() granted for the next turn, spread over
    // its ticks. Empty until the first upkeep: the first turn uses speed.
    bool has_pending = false;
    int pending = 0;
    long long actions = 0;      // intents executed (P1-6c: who acted)
};

std::map<character_id, registry_entry> &registry()
{
    static std::map<character_id, registry_entry> r;
    return r;
}

stats &mutable_stats()
{
    static stats s;
    return s;
}

} // namespace

int add_player( npc &who, intent_source *source, int slot )
{
    std::map<character_id, registry_entry> &r = registry();
    auto existing = r.find( who.getID() );
    if( existing != r.end() ) {
        existing->second.source = source;
        return existing->second.slot;
    }
    bool used[max_players + 1] = {};
    for( const auto &entry : r ) {
        used[entry.second.slot] = true;
    }
    if( slot == 0 ) {
        for( int s = host_slot + 1; s <= max_players; ++s ) {
            if( !used[s] ) {
                slot = s;
                break;
            }
        }
    }
    if( slot <= host_slot || slot > max_players || used[slot] ) {
        return 0;
    }
    registry_entry e;
    e.source = source;
    e.slot = slot;
    r[who.getID()] = e;
    return slot;
}

void remove_player( character_id id )
{
    registry().erase( id );
}

void clear()
{
    registry().clear();
}

bool any()
{
    return !registry().empty();
}

bool multiplayer_active()
{
    return !registry().empty();
}

bool is_player_controlled( character_id id )
{
    const std::map<character_id, registry_entry> &r = registry();
    return !r.empty() && r.count( id ) > 0;
}

std::vector<character_id> players()
{
    std::vector<std::pair<int, character_id>> by_slot;
    for( const auto &entry : registry() ) {
        by_slot.emplace_back( entry.second.slot, entry.first );
    }
    std::sort( by_slot.begin(), by_slot.end() );
    std::vector<character_id> ids;
    ids.reserve( by_slot.size() );
    for( const auto &entry : by_slot ) {
        ids.push_back( entry.second );
    }
    return ids;
}

bool is_player_character( const Character &c )
{
    return c.is_avatar() || is_player_controlled( c.getID() );
}

int slot_of( character_id id )
{
    if( !id.is_valid() ) {
        return 0;
    }
    const std::map<character_id, registry_entry> &r = registry();
    auto it = r.find( id );
    if( it != r.end() ) {
        return it->second.slot;
    }
    return id == get_avatar().getID() ? host_slot : 0;
}

Character *find_player( int slot )
{
    if( slot == host_slot ) {
        return &get_avatar();
    }
    for( const auto &entry : registry() ) {
        if( entry.second.slot == slot ) {
            return g->find_npc( entry.first );
        }
    }
    return nullptr;
}

Character *find_player( character_id id )
{
    const int slot = slot_of( id );
    return slot == 0 ? nullptr : find_player( slot );
}

player_info info( int slot )
{
    player_info pi;
    if( slot == host_slot ) {
        const avatar &u = get_avatar();
        pi.slot = host_slot;
        pi.id = u.getID();
        pi.is_host = true;
        pi.state = u.is_dead_state() ? life_state::dead : life_state::alive;
        return pi;
    }
    for( const auto &entry : registry() ) {
        if( entry.second.slot == slot ) {
            pi.slot = slot;
            pi.id = entry.first;
            pi.state = entry.second.state;
            return pi;
        }
    }
    return pi;
}

std::vector<player_info> active_players()
{
    std::vector<player_info> out;
    out.push_back( info( host_slot ) );
    for( const character_id &id : players() ) {
        out.push_back( info( slot_of( id ) ) );
    }
    return out;
}

life_state get_life_state( int slot )
{
    return info( slot ).state;
}

void mark_dead( character_id id )
{
    auto it = registry().find( id );
    if( it != registry().end() ) {
        it->second.state = life_state::dead;
    }
}

void mark_alive( character_id id )
{
    auto it = registry().find( id );
    if( it != registry().end() ) {
        it->second.state = life_state::alive;
    }
}

void turn_upkeep( map &m, npc &who )
{
    cata_timer upkeep_timer( "coop_player_upkeep" );
    auto it = registry().find( who.getID() );
    if( it == registry().end() ) {
        return;
    }
    m.creature_in_field( who );
    // Generic Character upkeep only: effects, items, bionics, suffering, speed.
    // npc::process_turn() would add NPC-only behaviour (stamina reset, trust
    // towards the avatar), which a player character must not have.
    const int before = who.get_moves();
    who.Character::process_turn();
    it->second.pending = who.get_moves() - before;
    it->second.has_pending = true;
    who.set_moves( before );
    // Same per-turn body upkeep the avatar gets in do_turn().
    who.update_body();
    who.update_bodytemp();
    who.update_body_wetness( *get_weather().weather_precise );
}

static std::function<void()> &before_hook()
{
    static std::function<void()> h;
    return h;
}

static std::function<void()> &after_hook()
{
    static std::function<void()> h;
    return h;
}

void set_tick_hooks( std::function<void()> before, std::function<void()> after )
{
    before_hook() = std::move( before );
    after_hook() = std::move( after );
}

static std::function<void()> &turn_end_hook()
{
    static std::function<void()> h;
    return h;
}

void set_turn_end_hook( std::function<void()> hook )
{
    turn_end_hook() = std::move( hook );
}

void notify_turn_end()
{
    if( turn_end_hook() ) {
        turn_end_hook()();
    }
}

static std::function<void()> &between_ticks_hook()
{
    static std::function<void()> h;
    return h;
}

void set_between_ticks_hook( std::function<void()> hook )
{
    between_ticks_hook() = std::move( hook );
}

bool has_between_ticks_hook()
{
    return static_cast<bool>( between_ticks_hook() );
}

void poll_between_ticks()
{
    if( between_ticks_hook() ) {
        between_ticks_hook()();
    }
}

static void tick_players( int tick_in_turn, int ticks_per_turn );

// Executes intents for one player while it has moves (bounded per call).
static void act_on_intents( registry_entry &entry, npc &who )
{
    if( who.has_effect( effect_sleep ) || entry.source == nullptr ) {
        return;
    }
    stats &st = mutable_stats();
    const tripoint_abs_ms before_pos = who.pos_abs();
    // A bounded number of intents per call, so a misbehaving source that
    // reports "acted" without spending moves cannot spin forever.
    for( int i = 0; i < 8 && who.get_moves() > 0; ++i ) {
        if( entry.source->act( who ) == intent_result::idle ) {
            break;
        }
        ++st.actions;
        ++entry.actions;
    }
    // P1-3: the avatar's movement events (avatar_moves, avatar_enters_omt)
    // are only sent for the avatar; send the player-targeted equivalent.
    if( who.pos_abs() != before_pos ) {
        coop_events::notify_player_moved( who, before_pos );
    }
}

void act_now()
{
    for( auto &[id, entry] : registry() ) {
        npc *who = g->find_npc( id );
        if( who == nullptr || who->is_dead() ) {
            continue;
        }
        act_on_intents( entry, *who );
    }
}

void tick( int tick_in_turn, int ticks_per_turn )
{
    if( before_hook() ) {
        before_hook()();
    }
    tick_players( tick_in_turn, ticks_per_turn );
    if( after_hook() ) {
        after_hook()();
    }
}

static void tick_players( int tick_in_turn, int ticks_per_turn )
{
    if( registry().empty() ) {
        return;
    }
    cata_timer intents_timer( "coop_player_intents" );
    stats &st = mutable_stats();
    for( auto &[id, entry] : registry() ) {
        npc *who = g->find_npc( id );
        if( who == nullptr || who->is_dead() ) {
            continue;
        }
        const int turn_moves = entry.has_pending ? entry.pending : who->get_speed();
        const int share = coop_clock::move_share( turn_moves, ticks_per_turn, tick_in_turn );
        who->mod_moves( share );
        st.moves_granted += share;
        const int cap = std::max( who->get_speed(), 1 );
        if( who->get_moves() > cap ) {
            st.moves_capped += who->get_moves() - cap;
            who->set_moves( cap );
        }
        act_on_intents( entry, *who );
    }
}

void run_tick_hooks_before()
{
    if( before_hook() ) {
        before_hook()();
    }
}

void run_tick_hooks_after()
{
    if( after_hook() ) {
        after_hook()();
    }
}

void grant_remaining( int first_tick, int ticks_per_turn )
{
    stats &st = mutable_stats();
    for( auto &[id, entry] : registry() ) {
        npc *who = g->find_npc( id );
        if( who == nullptr || who->is_dead() ) {
            continue;
        }
        const int turn_moves = entry.has_pending ? entry.pending : who->get_speed();
        int share = 0;
        for( int k = std::max( 0, first_tick ); k < ticks_per_turn; ++k ) {
            share += coop_clock::move_share( turn_moves, ticks_per_turn, k );
        }
        who->mod_moves( share );
        st.moves_granted += share;
        const int cap = std::max( who->get_speed(), 1 );
        if( who->get_moves() > cap ) {
            st.moves_capped += who->get_moves() - cap;
            who->set_moves( cap );
        }
    }
}

bool can_act_in_round( int slot )
{
    Character *who = find_player( slot );
    if( who == nullptr || who->is_dead_state() || get_life_state( slot ) != life_state::alive ) {
        return false;
    }
    if( who->has_effect( effect_sleep ) || who->get_moves() <= 0 || who->activity ) {
        return false;
    }
    if( slot != host_slot ) {
        for( const auto &[id, entry] : registry() ) {
            if( entry.slot == slot ) {
                return entry.source != nullptr && entry.source->connected();
            }
        }
        return false;
    }
    return true;
}

void hold_position( int slot )
{
    Character *who = find_player( slot );
    if( who != nullptr && !who->is_dead_state() && who->get_moves() > 0 ) {
        who->pause();
    }
}

long long actions_of( int slot )
{
    for( const auto &[id, entry] : registry() ) {
        if( entry.slot == slot ) {
            return entry.actions;
        }
    }
    return 0;
}

const stats &get_stats()
{
    return mutable_stats();
}

void reset_stats()
{
    mutable_stats() = stats();
}

} // namespace coop_players
