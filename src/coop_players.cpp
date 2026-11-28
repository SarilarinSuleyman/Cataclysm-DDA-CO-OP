#include "coop_players.h"

#include <algorithm>
#include <map>

#include "character.h"
#include "coop_clock.h"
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
    // Moves Character::process_turn() granted for the next turn, spread over
    // its ticks. Empty until the first upkeep: the first turn uses speed.
    bool has_pending = false;
    int pending = 0;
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

void add_player( npc &who, intent_source *source )
{
    registry_entry e;
    e.source = source;
    registry()[who.getID()] = e;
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

bool is_player_controlled( character_id id )
{
    const std::map<character_id, registry_entry> &r = registry();
    return !r.empty() && r.count( id ) > 0;
}

std::vector<character_id> players()
{
    std::vector<character_id> ids;
    for( const auto &entry : registry() ) {
        ids.push_back( entry.first );
    }
    return ids;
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

void tick( int tick_in_turn, int ticks_per_turn )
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
        if( who->has_effect( effect_sleep ) || entry.source == nullptr ) {
            continue;
        }
        // A bounded number of intents per tick, so a misbehaving source that
        // reports "acted" without spending moves cannot spin forever.
        for( int i = 0; i < 8 && who->get_moves() > 0; ++i ) {
            if( entry.source->act( *who ) == intent_result::idle ) {
                break;
            }
            ++st.actions;
        }
    }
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
