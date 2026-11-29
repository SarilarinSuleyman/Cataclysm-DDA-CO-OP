#pragma once
#ifndef CATA_SRC_COOP_CLIENT_H
#define CATA_SRC_COOP_CLIENT_H

// Co-op Phase 1, prototype P1-6: in-game client mode.
//
// A normal game process becomes a client of a host when the environment
// variable CATA_COOP_CONNECT=<ip>:<port> is set and a game is loaded (any
// local world with the same mods; it is used as a scratch map and is never
// saved). From then on game::do_turn() runs client frames instead of the
// simulation:
//   - network: P1-4/P1-5 protocol (hello with hello_want_map, inputs, state,
//     map chunks, results);
//   - world: the host's terrain, furniture, traps, fields and top items are
//     written into the client's own `map`; monsters the character sees and
//     the other players are mirrored as real monster / npc objects; the
//     avatar is moved to the authoritative position and gets its HP;
//   - drawing: the normal game UI (map, sidebar, messages, look around);
//   - input: the normal keybindings; actions are sent to the host, which
//     validates and executes them. Nothing is simulated locally.
// See docs/coop/P1-6_ingame_client.md.

#include "coop_net.h"

namespace coop_client
{

// Called at the start of game::do_turn(). Returns false when this process is
// not a client (normal play continues). Returns true when it ran a client
// frame; `quit` is set when the session ended (left, rejected or lost) and
// the game should return to the main menu without saving.
bool run_frame( bool &quit );

// True while connected as a client.
bool active();

// Writes one map chunk from the host into the local map (what the client
// does for every chunk it receives). Returns false when that submap is not
// in the local map. Exposed for tests.
bool write_map_chunk( const coop_net::map_chunk_msg &chunk );

} // namespace coop_client

#endif // CATA_SRC_COOP_CLIENT_H
