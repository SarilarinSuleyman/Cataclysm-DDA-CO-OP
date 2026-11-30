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
//
// P1-3 adds player identity on top of the registry
// (docs/coop/P1-3_player_foundation.md):
//   - every player has a stable slot: 1 = host (the avatar), 2..4 = remote
//     players (registered npc objects). The slot is the identity later
//     networking uses; the character_id is the in-world identity.
//   - lookups by slot or by character_id never fall back to the host: an
//     unknown id or an empty slot returns nullptr / slot 0.
//   - each player has a life state (alive / dead) that is tracked separately
//     from the session: a remote player's death does not end the game.
// "Multiplayer active" means at least one remote player is registered; with
// none registered every query below behaves like vanilla single-player.

#include <functional>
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
        // P1-6c: false while the player behind this source is disconnected
        // (combat rounds never wait for a disconnected player).
        virtual bool connected() const {
            return true;
        }
};

// Player slots: 1 = host, 2..max_players = remote players.
constexpr int host_slot = 1;
constexpr int max_players = 4;

enum class life_state {
    alive,
    dead,
};

struct player_info {
    int slot = 0;                 // 0 = not a player
    character_id id;
    bool is_host = false;
    life_state state = life_state::alive;
};

// Registers a remote player in the lowest free slot (2..4), or in `slot` when
// given. Returns the slot, or 0 when no slot is free or the requested slot is
// taken (nothing is registered then). Re-registering a known id keeps its slot.
int add_player( npc &who, intent_source *source, int slot = 0 );
void remove_player( character_id id );
void clear();
bool any();
// True when at least one remote player is registered.
bool multiplayer_active();
// True for a registered remote player (alive or dead). Never true for the host.
bool is_player_controlled( character_id id );
// Remote player ids, ordered by slot.
std::vector<character_id> players();

// ---- identity and lookup (P1-3) ----
// True for the host avatar and for registered remote players.
bool is_player_character( const Character &c );
// Slot of a player character id: host_slot for the avatar's id, 2..4 for a
// registered remote player, 0 otherwise.
int slot_of( character_id id );
// The character in a slot, or nullptr when the slot is empty or the remote
// player's npc object is not currently loaded. Slot 1 is the avatar.
Character *find_player( int slot );
// The player character with this id, or nullptr: never the host unless `id`
// is the host's id.
Character *find_player( character_id id );
// Host plus remote players, ordered by slot. Dead players are included.
std::vector<player_info> active_players();
player_info info( int slot );

// ---- life state (P1-3) ----
life_state get_life_state( int slot );
// Records a remote player's death; the registry entry and slot are kept.
void mark_dead( character_id id );
// Returns a dead remote player to alive (revival rules come later).
void mark_alive( character_id id );

// do_turn() NPC loop: per-turn upkeep instead of process_npc_turn().
void turn_upkeep( map &m, npc &who );

// coop_clock tick loop: grant this tick's move share and execute intents.
void tick( int tick_in_turn, int ticks_per_turn );

// P1-4: called at the start and the end of every tick(), also while no
// remote player is registered (a host session pumps its network here:
// receive before the players act, send results and state after).
void set_tick_hooks( std::function<void()> before, std::function<void()> after );
// P1-5: called once per game turn after monsters and the world have acted
// (from coop_clock::on_avatar_process_turn), so a session can send the
// turn's results without waiting for the next tick.
void set_turn_end_hook( std::function<void()> hook );
void notify_turn_end();

// P1-6 follow-up (responsiveness): while a session is hosting, the clock
// scheduler calls poll_between_ticks() about every 16 ms between ticks (while
// it waits for the next tick and in slices of the host's keyboard wait). The
// hook lets a session receive client input and act on it at once instead of
// at the next tick. Without a hook nothing changes.
void set_between_ticks_hook( std::function<void()> hook );
bool has_between_ticks_hook();
void poll_between_ticks();

// Lets every registered player that has moves left act on its intents now.
// Grants no moves: Action Time pacing is unchanged. Used between ticks.
void act_now();

// ---- P1-6c: shared combat rounds ----
// Runs the tick hooks (session receive / send) once, outside the tick loop.
void run_tick_hooks_before();
void run_tick_hooks_after();
// Grants every remote player the rest of this turn's moves at once (the
// shares of ticks first_tick..ticks_per_turn-1), with the usual cap. No
// intents are executed.
void grant_remaining( int first_tick, int ticks_per_turn );
// A player who can act in this round: alive, loaded, awake, connected, not
// busy with an activity, with moves left. Slot 1 is the host avatar.
bool can_act_in_round( int slot );
// The player holds position for the rest of the round: the remaining moves
// are spent waiting (Character::pause()). Used for timeouts, disconnected
// players and players who did not need to act.
void hold_position( int slot );
// Intents a remote player has executed so far (to tell who acted in a round).
long long actions_of( int slot );

struct stats {
    long long actions = 0;
    long long moves_granted = 0;
    long long moves_capped = 0;
};
const stats &get_stats();
void reset_stats();

} // namespace coop_players

#endif // CATA_SRC_COOP_PLAYERS_H
