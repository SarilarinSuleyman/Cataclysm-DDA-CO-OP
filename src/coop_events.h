#pragma once
#ifndef CATA_SRC_COOP_EVENTS_H
#define CATA_SRC_COOP_EVENTS_H

// Co-op Phase 1, prototype P1-3: player-targeted EOC events.
//
// Vanilla runs several EOC event kinds with the host avatar as `u` only:
//   - session events (game_start, game_begin, game_load, game_avatar_new),
//     which mods use to set up each character;
//   - movement events (avatar_moves, avatar_enters_omt), sent only when the
//     avatar moves;
//   - death hooks (PREVENT_DEATH), run only for the avatar.
// This module sends the equivalent events for one remote player, with that
// player as `u`, WITHOUT going through the global event bus (so statistics,
// achievements and the host's own EOCs are not triggered again).
//
// Safety policy: an EOC is only run for a single player when it is
// "player-scoped": its definition (including EOCs it references by id) does
// not change world state (global variables, map updates, spawns, fields,
// dimension travel, missions). World-scoped EOCs keep running once, for the
// host, exactly as in vanilla. The classification is made from the JSON at
// load time; see docs/coop/P1-3_player_foundation.md section 3.
//
// Nothing here runs unless a remote player is registered (coop_players).

#include <string>

#include "coords_fwd.h"
#include "type_id.h"

class Character;
class Creature;
class JsonObject;
class npc;
namespace cata
{
class event;
} // namespace cata

namespace coop_events
{

// Called from effect_on_condition::load() for every EOC definition.
void note_eoc_definition( const effect_on_condition_id &id, const JsonObject &jo );

// True when the EOC (and every EOC it references) changes only the state of
// the characters it is run for. Unknown ids are treated as world-scoped.
bool is_player_scoped( const effect_on_condition_id &id );
// Why an EOC was classified world-scoped (empty for player-scoped ones).
std::string world_scope_reason( const effect_on_condition_id &id );

// Runs the player-scoped EVENT EOCs for `e` with `who` as u. Returns how many
// EOCs were activated. World-scoped EOCs for that event are skipped.
int dispatch_for_player( const cata::event &e, Character &who, Creature *beta = nullptr );

enum class join_kind {
    new_character,     // a character created for this world
    loaded_character,  // an existing character rejoining after a load
};
// Per-character setup for a remote player: the session events the host gets
// (new: game_start, game_avatar_new, game_begin; loaded: game_load,
// game_begin), dispatched with `who` as u under the player-scoped policy.
// No-op for anyone who is not a registered remote player.
int on_player_joined( Character &who, join_kind kind );

// The avatar_moves / avatar_enters_omt equivalent for a remote player who
// moved from `old_pos`, plus the overmap terrain exit and entry EOCs.
void notify_player_moved( Character &who, const tripoint_abs_ms &old_pos );

// Called at the start of npc::die(). For a registered remote player: runs the
// player-scoped PREVENT_DEATH EOCs with the player as u. Returns true when the
// player survived (npc::die must then return); otherwise records the player
// as dead in the registry and returns false (vanilla death continues). Always
// false for characters that are not remote players.
bool on_player_character_dying( npc &who, Creature *killer );

struct stats {
    long long dispatched = 0;       // EOC activations for a single player
    long long skipped_world = 0;    // world-scoped EOCs not run for a player
    long long move_events = 0;
    long long deaths = 0;
    long long deaths_prevented = 0;
};
const stats &get_stats();
void reset_stats();

} // namespace coop_events

#endif // CATA_SRC_COOP_EVENTS_H
