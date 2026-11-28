#pragma once
#ifndef CATA_SRC_COOP_PLAYERS_H
#define CATA_SRC_COOP_PLAYERS_H

// Co-op Phase 1, prototype P1-2: additional player characters in one
// authoritative simulation (no networking).
//
// Representation: an extra player character is an `npc` object (so the
// creature tracker, map, monster targeting, saving and all Character systems
// work unchanged) that is REGISTERED here as player-controlled. A registered
// character never runs NPC decision-making: do_turn() skips process_npc_turn()
// for it (no npc::move(), no NPC-only stamina reset or trust upkeep). Instead:
//   - once per game turn, turn_upkeep() runs the generic Character upkeep
//     (Character::process_turn(), body, temperature) and records the moves it
//     added;
//   - on every scheduler tick, tick() grants that turn's moves in shares
//     (exactly like the avatar in P1-1) and executes intents from the
//     character's intent source while it has moves.
// The registry is empty unless a test or benchmark fills it, so normal play is
// unaffected. See docs/coop/P1-2_multiplayer_simulation.md.

#include <vector>

#include "character_id.h"

class Character;
class map;
class npc;

namespace coop_players
{

enum class intent_result {
    acted,
    idle,
};

// Source of intents for one player character (scripted in P1-2; network later).
class intent_source
{
    public:
        virtual ~intent_source() = default;
        virtual intent_result act( npc &who ) = 0;
};

void add_player( npc &who, intent_source *source );
void remove_player( character_id id );
void clear();
bool any();
bool is_player_controlled( character_id id );
std::vector<character_id> players();

// do_turn() NPC loop: per-turn upkeep instead of process_npc_turn().
void turn_upkeep( map &m, npc &who );

// coop_clock tick loop: grant this tick's move share and execute intents.
void tick( int tick_in_turn, int ticks_per_turn );

struct stats {
    long long actions = 0;
    long long moves_granted = 0;
    long long moves_capped = 0;
};
const stats &get_stats();
void reset_stats();

} // namespace coop_players

#endif // CATA_SRC_COOP_PLAYERS_H
