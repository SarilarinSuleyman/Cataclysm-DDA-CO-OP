# P1-5: first playable gameplay loop

- **Branch:** `proto/p1-5-playable-gameplay`, from `proto/p1-4-networking-prototype` at `f6332cb7`. Local only; not pushed or merged.
- **Scope (owner, 2026-11-29):** turn the P1-4 host/client simulation into a basic playable loop:
  - movement;
  - an input policy with a bounded backlog;
  - players seeing each other;
  - ordinary zombies targeting and attacking remote players;
  - remote melee;
  - basic pickup;
  - the state needed for all of these;
  - an honest answer on human play.
- **Not done** (as instructed): EOS, Steam, relays, Combat Mode, dimensions, multiple active map areas, complete C++ UI routing, save/load changes, all weapons, all inventory actions, mod fixes. P1-6 has not been started.
- **Built on, not replaced:**
  - P1-2 intent sources and tick;
  - P1-3 slots, lookups, life state, join setup and UI requests;
  - P1-4 transport, session and bot client.

---

## 1. Result

| # | Completion criterion | Status |
|---|---|---|
| 1 | Host and remote players move independently | **Done.** 2 and 4 players, all 8 directions; tests, and a real game with a terminal client (§10). |
| 2 | Players see each other | **Done:**<br>• the host's own game shows remote players as characters in its world;<br>• each client gets every player in its state and, optionally, a glyph view. Checked in tests and in the real game. |
| 3 | Ordinary zombies target and attack remote players | **Done** with vanilla monster AI: a zombie near a remote player picks it over the host, walks to it and hits it. |
| 4 | Remote players take damage | **Done.** HP and death reach all clients. |
| 5 | Remote players can melee | **Done.** The host validates the attack, runs `Character::melee_attack`, and the authoritative result and monster HP reach everyone. |
| 6 | Bounded input backlog, no stale actions | **Done.** Buffer of 4 (newest wins), 3-turn expiry, rate limit, flood cut-off; tests for slow, fast and hostile clients. |
| 7 | Host/client state consistent | **Done.** Tests compare every client's players and monsters with the host after each step. |
| 8 | P1-1 to P1-4 tests pass | **Done.** 39 co-op test cases pass on many seeds (§12). |
| 9 | No new unexplained upstream regressions | **Done.** Full suite: only the 4 known upstream failures (§12). |
| 10 | Bot simulation vs human play kept apart | See §10. **Two CDDA game windows playing together is not possible yet.** One real game plus a minimal terminal client is. |

**Bug fixed on the way (in P1-1 code):**
- In the first real-game run, the world froze whenever the host player did not press a key.
- Cause: the deadline-aware keyboard path from P1-1 reported a key wait that timed out as an action. The scheduler then polled the keyboard again, forever, inside the same tick.
- P1-1 had flagged that path as "compiled and reviewed but untested at runtime" (P1-1 §8).
- Fixed in §10.3. The clock model itself is unchanged.

---

## 2. Implemented actions

All actions name a direction (dx, dy in −1..1) from the acting character, like vanilla's direction prompts. The host validates and executes every action with existing CDDA code, so there is no separate movement or combat simulation.

| Action | Host checks | Executes with | Result reasons |
|---|---|---|---|
| `move` | direction set; tile in bounds | `Character::move_to()` (move cost, terrain and P1-3 movement events as before) | applied; `impassable`, `out_of_bounds`, `occupied` |
| | closed door in the way | `map::open_door()`, 100 moves, like vanilla | applied, `opened_door` |
| | hostile monster in the way | the `attack` path, like vanilla's bump attack | as `attack` |
| `wait` | no direction | −100 moves (as P1-4) | applied |
| `attack` | direction set; creature there; not a player character (no PvP); a monster that is not friendly; visible to the attacker | `Character::melee_attack( target, true )`: vanilla to-hit, damage, techniques, move cost | `hit` (detail = damage), `missed`, `target_killed`; `no_target`, `not_visible`; invalid: `player_target`, `not_hostile` |
| `pickup` | tile at most 1 step away (0,0 = own tile); a matching item (type id, or the first item); weight and space | `Character::i_add()` (no drop, may wield), `map::i_rem()`, `item_handling_cost()` moves | `picked_up` (text = item name); `no_item`, `cannot_carry` |
| `open_door` | the map says it can be opened from here | `map::open_door()`, 100 moves | applied; `not_a_door` |
| `close_door` | it is an open door; no creature or items in the doorway (vanilla rule) | `map::close_door()`, 100 moves | applied; `not_a_door`, `occupied`, `door_blocked` |

- Every input gets exactly one answer:
  - `applied`;
  - `blocked`: valid, but the world refused;
  - `invalid`: failed validation, never executed;
  - or one of the three dropped statuses in §3.
- A `blocked` input costs no moves. The answer always carries the authoritative position.
- **Not done:**
  - z-level movement (stairs, ladders);
  - ranged attacks;
  - examine, crafting, menus, wield, wear, drop and the rest of the inventory UI.

  These need the C++ UI split (P1-3 blocker 4).

---

## 3. Input policy (backlog fix)

P1-4 found that a client sending faster than its character can act builds an unbounded backlog. P1-5 replaces the queue with this policy (`host_config` defaults):

| Rule | Default | Answer | Why |
|---|---|---|---|
| **Small buffer, newest wins:** at most 4 inputs wait per slot. A new input while the buffer is full drops the *oldest* waiting one. | 4 | `superseded` | Holding a key keeps the player's latest intent instead of a growing list of old ones. |
| **Expiry:** an input that waited more than 30 ticks (3 turns at T = 10) for its character is dropped before it can run. Also checked at the start of every tick. | 30 ticks | `stale` | Covers characters that cannot act for a while (heavy action, asleep, stunned) and host lag. |
| **Rate limit:** a per-connection token bucket. | 1 input per tick sustained, burst 16 | `rate_limited` | 10 per second at T = 10 and 24 h/day is far above any human, and bounds what one client can make the host do. |
| **Flood cut-off:** more than 64 frames from one connection in one tick closes that connection. The slot stays reserved, as for any disconnect. | 64 frames per tick | (disconnect) | Bounds host work and outbound answers per tick. |
| **Pacing by Action Time:** queued inputs run only when the character has moves (P1-2); several per tick if it has enough. | — | — | Slow characters act slowly, fast ones fast; the client never decides. |
| **Dead players:** inputs are refused, and waiting ones are answered at death. | — | `invalid` / `dead` | |
| **Order of checks:** replay (seq not increasing), then rate, then arguments, then dead, then buffer. | — | | Cheap checks first; a replay never consumes rate. |

**A new action while one is pending:** it is queued behind it. It runs after it, in order, unless the buffer is full; then the oldest waiting input gives way. A client that wants "the latest only" keeps at most one in flight, as the test bots do.

Tests (§12): slow character (speed 50), fast character (speed 200), expiry while the character cannot act, a 1,000-frame burst, a sustained stream of 40 inputs per turn. In numbers:
- **Speed 50**, with the client sending 10 moves before every turn for 20 turns:
  - about 10 steps executed (one per two turns);
  - the buffer never above 4;
  - more than 100 `superseded`;
  - at most 4 more steps after the client stops;
  - no executed input older than 4 turns;
  - all 200 inputs answered.
- **Speed 200**, with the client keeping 2 inputs in flight: at least 18 of 20 possible steps in 10 turns, and nothing dropped.

---

## 4. Player visibility

- **Host:**
  - Remote players are the real NPC-backed `Character` objects in the host's world (P1-2), so the host's normal game view draws them. No visual-only copies exist.
  - Tests check that the avatar `sees()` each remote character, and that each character id exists exactly once, also after moving, disconnecting and reconnecting.
  - In the real game the remote player appears as an `@` and in the sidebar's list of visible creatures.
- **Clients:** every state message lists all players with slot, id, position, HP, max HP, alive and connected.
  - All players are listed whatever the line of sight: co-op teammates know where each other are. Monsters, by contrast, are filtered by sight.
  - Moves are private, so they are only in the recipient's own entry.
- **Glyph view** (optional; the client asks for it in `hello`):
  - a 21×21 ASCII grid around the recipient: `@` = me, `1`–`4` = players, monster symbols (`Z`), item symbols, furniture, terrain;
  - tiles the character cannot see are blank;
  - visibility uses the same rule as `Character::sees( tile )`. A test checks every tile against `sees()`, with a wall casting a shadow.
- **Movement:** a position change triggers a fresh snapshot in the same tick (§8). The host's own moves are detected too.
- **Dead players** are shown as `alive = false`, HP 0, at the last known position. The registry entry and slot are kept (P1-3).
- **Disconnects** follow the P1-4 rules: the character stays in the world, `connected = false` for the others, and a reconnect with the token returns the same slot and character without duplicating anything.

---

## 5. Zombies: targeting and combat

- **No co-op monster code:** vanilla `monster::plan()`, `rate_target()`, movement and `monster::attack_at()` run unchanged.
- **Why it works:** a registered player is an NPC with faction `your_followers`, whose monster faction is the player faction. So zombies treat it like the player and hunt it through the normal NPC branch of `plan()`.
- **Host-avatar assumption, still present but harmless here:**
  - `plan()` takes the avatar first ("if we can see the player, target them").
  - It then switches to an NPC that is closer and that it wants to attack.
  - So a zombie near a remote player and far from the host picks the remote player (tested). A zombie near the host picks the host (tested).
  - The avatar-only lock-on (`LOCKS_ON`) and friendly-monster rules are unchanged.
- **Tested:**
  - target choice (host and remote);
  - approach (distance falls);
  - `attack_target()` is the remote player;
  - the remote player is hit, HP falls, and every client's HP for that player equals the host's;
  - every client's monster list equals what the host would send it;
  - a remote player can die from zombie attacks: the session keeps running, both clients see the death, that player's inputs are refused and the other player keeps playing.
- **Sync of monster state:** see §8 for the monster fields sent (position, HP, max HP, dead, target slot).
- **Not handled (known, from `08`/P1-2):**
  - scent is avatar-only, so zombies cannot track remote players by smell;
  - sound markers, safe mode and monster info are avatar-based;
  - monsters outside the single loaded area are not simulated.

---

## 6. Melee

1. The client sends `attack` with a direction.
2. The host validates it (§2): target present, not a player, not friendly, visible.
3. The host runs vanilla `Character::melee_attack()`, with the normal hit roll, damage, move cost and techniques.
4. The result carries `hit`/`missed`/`target_killed`, the damage dealt and the monster name.
5. The following snapshot carries the monster's new HP to everyone who sees it. A killed monster is shown `dead` until the game removes it, then it leaves every client's list.

Tests:
- invalid direction, empty tile, attacking another player;
- repeated attacks until the zombie dies, with damage = HP lost each time and every client's monster HP equal to the host's after each swing;
- the kill result and removal;
- a melee kill over real TCP.

Not done: ranged combat, a targeting UI, martial-arts interactions beyond what `melee_attack()` does by itself.

---

## 7. Item pickup

- **The smallest safe path, not the pickup UI:**
  - one item, chosen by type id or "the first item", from the own or an adjacent tile;
  - weight and space checked;
  - `i_add()` with no drop and no popup, `i_rem()` from the map, and the handling cost charged.
- **Race:** the host executes inputs one at a time, so when two players ask for the same single item in the same turn, exactly one gets `picked_up` and the other `blocked`/`no_item`. Tested: the winner has it in the host's world and in its own private state, the loser in neither, and the ground is empty.
- **Inventory result:** the winner's private `self` state lists everything it carries, including container contents (type ids, up to 64), and what it wields.
- **Not done:**
  - stacks and counts;
  - choosing among identical items;
  - containers on the ground;
  - autopickup;
  - the multi-turn pickup activity;
  - a ground-item list for clients;
  - a test for `cannot_carry`. The check exists, but finding a vanilla item that an NPC with free hands cannot wield needs more setup.

---

## 8. Synchronization model

- **Messages:** protocol version 2 (P1-4 had version 1). Every decoder rejects out-of-range enums, sizes and flags.
  - **`input`** gains the new actions and an item id.
  - **`input_result`** gains a reason, `detail` and `text`.
  - **`state`** is built for each recipient and holds:
    - all players (public fields);
    - up to 64 monsters the recipient's character sees within 30 tiles, nearest first: session id, type, position, HP, max HP, dead, target slot;
    - the recipient's private `self` state;
    - optionally the glyph view.
- **Privacy:** inventory, wielded item and moves are only in the owner's state; a test checks this.
- **When to rebuild** (instead of every tick): a recipient's snapshot is rebuilt when one of these happened:
  - an input ran;
  - a player joined or left;
  - the world acted;
  - any player's position or HP changed;
  - the heartbeat came due (every 10 ticks).
- **When to send:** only when the encoded frame differs from the last one sent to that client, or at the heartbeat. An idle world sends about one state per client per turn (tested ≤ 11 in 10 turns).
- **Turn-end flush:**
  - Monsters act after the player ticks in `game::do_turn()`. A new turn-end hook, called from the existing `coop_clock::on_avatar_process_turn()`, sends results and changed states right after monsters and the world acted.
  - Without it, monster moves and damage would arrive one tick (100 ms) later.
- **Monster ids:** session-local, stable while the monster lives. A weak pointer guards against address reuse.

---

## 9. Session behaviour (unchanged from P1-4)

- Host-authoritative; 4 players at most including the host.
- Reconnect token and reserved slots; a disconnect does not end the world or affect other players.
- The transport stays replaceable.
- One addition: the TCP host takes a bind address (default `127.0.0.1`; `0.0.0.0` for LAN tests).
- No EOS, Steam or relay. A host departure ends the session as before: the host is the game.

---

## 10. Human-client testing

### 10.1 What exists now

1. **Hosting from a real game.** Start the normal game with environment variables and turn on Options → Debug → "[co-op prototype] Clock-driven scheduler":
   - `CATA_COOP_HOST=<port>` starts hosting;
   - `CATA_COOP_BIND` sets the listen address (default `127.0.0.1`);
   - `CATA_COOP_INFO=<file>` writes the port, build id and content hash a client needs.

   On the first turn the game hosts a session and logs "Co-op host listening on …". Remote players spawn next to the host as characters in its world. Without `CATA_COOP_HOST` nothing changes; it is a single call per turn from `do_turn()`.
2. **`tools/coop_client/coop_text_client.cpp`:** a minimal terminal client that links only `coop_net.cpp`, with no game data.
   - **Shows:** the glyph view, the player list, visible monsters with their targets, HP, moves, what you wield and the result of each action.
   - **Keys:** `hjklyubn` or arrows to move, `.` to wait, `a` + direction to attack, `o`/`c` + direction for doors, `g`/`G` to pick up, `q` to quit.
   - **Script mode:** `--script KEYS --snapshot FILE` for repeatable smoke tests.

   Build:
   ```bash
   g++ -std=c++17 -O2 -Isrc tools/coop_client/coop_text_client.cpp src/coop_net.cpp -o coop_text_client
   ```

### 10.2 What was actually run (2026-11-29, this container)

- **Host:** the curses `cataclysm` binary in a tmux terminal: new world, character, scheduler option on, `CATA_COOP_HOST=7777`.
- **Clients:** the text client, scripted, in separate processes on the same machine.
- **Observed:**
  - the host logs that it is listening;
  - client 1 gets slot 2, moves and sees the host as `1` on its view;
  - the host's screen shows the remote player as `@` next to the avatar and lists it in the sidebar;
  - after quitting, client 1 reconnects with its token into slot 2;
  - client 2 gets slot 3, and each client sees the other on its view;
  - inputs sent faster than a slow character could act were answered `stale`, as designed (§3).
- **Not run:**
  - a person actually playing interactively. The container has no person at a keyboard; all keys were scripted;
  - zombies or melee in the real game. These are covered by the automated tests only; no monster was near the test spawn;
  - two machines on a LAN.
- **Upstream errors seen at game start** (not caused by co-op code; the backtraces have no co-op frames):
  - `MapExtras::mx_helicopter` → `map::spawn_items` "submap is not loaded" for the Helicopter Crash start;
  - `overmap::add_camp` "basecamp … already present" on loading that save.

### 10.3 Bug found and fixed: the world froze while the host idled

- **Symptom:** game time stopped (8:00:00 AM for minutes) and clients got no welcome until the host pressed a key.
- **How it was diagnosed:** a gdb backtrace showed the game always inside `get_player_input()`. A temporary log showed the scheduler's deadline was active and re-armed every few milliseconds.
- **Cause:**
  - In clock mode, `ACTION_TIMEOUT` breaks out of `do_regular_action()` without spending moves.
  - `handle_action()` then returns `true`, so the keyboard action reported "acted".
  - `run_player_phase()` calls the keyboard again while the avatar has moves, so it never left the tick.
  - Tests never hit this because they drive the avatar through the intent provider.
- **Fix** (5 lines in `handle_action.cpp`/`do_turn.cpp`, plus `coop_clock::note_input_timeout()` and `take_input_timeout()`): the timeout is noted, and the keyboard action reports "idle" when no moves were spent.
- **Verified:** game time advances while the host idles (8:00:08 → 8:00:14 in 6 s), and clients connect and play without any host keypress. A unit test covers the note/take pair; the keyboard path itself has no automated test.

### 10.4 Can we open two game instances and play together?

**Not yet.** What works today:
- **One real CDDA game** (host, full UI) **plus up to three terminal clients**, each controlling a character in the host's world: walking, waiting, melee, doors and picking up, while seeing the host, each other and the monsters around them as ASCII.
- That is playable in a crude way, on one machine or, with `CATA_COOP_BIND=0.0.0.0`, on a LAN. The LAN case is untested.

**Exact work remaining before two CDDA windows can play together:**

1. **A real client mode for the game binary.** Today a second `cataclysm` process cannot be a client. It would need to start without generating its own world and render the host's world from replicated data.
   - The smallest step: send the visible map area (terrain, furniture, items, fields, light) in the existing state model and draw it with the existing curses/tiles renderer.
   - This is the main P1-6+ piece of work; the glyph view is a stand-in for it.
2. **The rest of the action set:**
   - z-levels;
   - ranged attacks;
   - examine;
   - the inventory UI (wield, wear, drop, eat, read, multi-item pickup);
   - crafting and activities.

   All of these need the decide/execute UI split (P1-3 blocker 4).
3. **Host UX:**
   - a menu entry or command-line flag instead of environment variables;
   - session info shown in game;
   - a handshake that does not require typing the build id and content hash: the info file is a stop-gap.
4. **Saving:** remote characters are saved as ordinary NPCs; after a reload they are not registered and would run NPC AI. Slot/character persistence is needed (P1-4 limitation 5).
5. **Networking beyond localhost/LAN:** EOS relay and NAT traversal (P1-7); loss and latency testing.

---

## 11. Performance

**Setup:** same container as P1-0 to P1-4 (4 vCPU, `-O2 -g1`, test binary with game data loaded); fake time, so all figures are compute only.

- **Command:** `COOP_P15_TURNS=200 ./tests/cata_test --rng-seed 20261128 "[coop_bench_p15]"`, two runs (figures are run 1 / run 2).
- **Clients:** every client asks for the glyph view (worst case for state size), keeps one input in flight, attacks an adjacent zombie if there is one and otherwise walks.
- **Zombies:** 20, spawned 12 to 16 tiles out, with very high HP. Players are healed every turn, outside the timed section, so the load stays constant.

| Zombies | Players | Turn compute mean (µs) | Host network in (µs/turn) | Host network out incl. state build (µs/turn) | of which state build | Action execution (µs/turn) | States sent per turn | Down bytes per turn (all clients) | Input → result p50 (µs) |
|---|---|---|---|---|---|---|---|---|---|
| 0 | 1 | 261 / 488 | 0.0 | 0.0 / 1.6 | — | — | 0 | 0 | — |
| 0 | 2 | 585 / 466 | 0.4 / 0.0 | 183 / 145 | 175 / 139 | 20 / 15 | 2.0 | 1,682 | 537 / 447 |
| 0 | 4 | 1,454 / 1,599 | 1.3 / 1.5 | 619 / 692 | 595 / 666 | 54 / 61 | 7.2 | 6,384 | 1,446 / 1,445 |
| 20 | 1 | 880 / 854 | 0.0 | 1.0 / 0.3 | — | — | 0 | 0 | — |
| 20 | 2 | 2,927 / 2,320 | 0.6 / 0.6 | 501 / 378 | 483 / 364 | 155 / 126 | 2.45 | 3,918 | 5,128 / 4,066 |
| 20 | 4 | 4,159 / 4,003 | 1.9 / 1.9 | 1,411 / 1,358 | 1,371 / 1,320 | 351 / 338 | 7.9 | 12,791 | 4,220 / 4,028 |

- **Input processing:** receiving and validating is negligible (≤ 2 µs per turn).
- **Executing actions** (vanilla code, timed around each action):
  - a step costs about 18–20 µs (0-zombie rows: 200 and 599 steps);
  - a melee swing costs about 250–300 µs (20-zombie rows, after subtracting the steps).
- **State synchronization** is the largest network-side cost:
  - about 70–90 µs to build one recipient's snapshot with the glyph view;
  - about 170 µs with 20 zombies, because of a sight check and `attack_target()` per monster.
- **An optimization during P1-5:** the first version took about 1.2 ms per snapshot, because `Character::sees( tile )` computes the sight range three times per call. It now computes the ranges once per snapshot, a 15× speed-up, with the same result checked tile by tile.
  - Without the glyph view, snapshots are much cheaper. Bots don't need it.
- **Zombie AI with remote players:** the turn mean with 20 zombies minus without is +0.6 ms (1 player), +1.7–2.3 ms (2) and +2.4–2.7 ms (4).
  - This includes the zombies attacking more targets, the players' melee and bigger states.
  - It is not an isolated `monmove` figure: the vanilla AI loop is unchanged; its cost grows with the targets it rates.
- **Bandwidth:**
  - At most about 12.8 KB per turn for 3 clients, which is about 4.3 KB/s per client at 24 h/day (1 turn = 1 s). That is well under the plan's 64 KB/s per client.
  - An idle world sends about one heartbeat state per client per turn.
- **Latency:**
  - In these runs an input is answered within the same `do_turn()`: p50 0.4–5 ms, which is compute only.
  - In real time, add up to one tick (100 ms at T = 10, 24 h/day) before the host reads it, Action Time pacing, and the network.
- **Memory:** the test process RSS is about 1.19 GB (all game data). Hosting 1–4 players added 0.02–0.7 MB per benchmark cell. A separate client's memory is not measured; the text client needs a few MB.
- **Lookup overhead:**
  - player lookups are the registry (at most 3 entries);
  - monster visibility scans the creature tracker's list once per snapshot, not the map;
  - no full-world scans.

---

## 12. Tests

`tests/coop_gameplay_test.cpp`, tag `[coop_p15]`, 15 test cases:

| Test | Covers |
|---|---|
| `coop_p15_protocol_v2_round_trip_and_validation` | new fields round trip; bad status, reason, action, hello flags, view size and target slot are rejected |
| `coop_p15_keyboard_timeout_is_not_an_action` | the note/take pair behind the idle-host fix |
| `coop_p15_players_move_independently` (1 and 3 remote players) | all 8 directions; host truth = every client's view; one object per character; the avatar sees each player; `dx = 2`, no direction and a wall are rejected or blocked |
| `coop_p15_slow_character_does_not_build_a_backlog` | speed 50 with 10 inputs per turn: bounded buffer, pacing, drain after stop, no input older than 4 turns, every input answered |
| `coop_p15_fast_character_moves_normally` | speed 200: about 2 steps per turn, nothing dropped |
| `coop_p15_stale_inputs_are_not_executed` | a character at −1,000 moves: its input expires and never runs later |
| `coop_p15_one_client_cannot_flood_the_host` | a 1,000-frame burst closes the connection (slot reserved, at most 4 steps run, the honest player unaffected); 40 inputs per turn are rate-limited, the honest player unaffected |
| `coop_p15_players_see_each_other_and_reconnect_without_duplicates` | the glyph view shows the host and the others at the host's positions and matches `sees()` tile by tile; the host moves; disconnect; reconnect with the same slot and object; no duplicates |
| `coop_p15_zombies_target_host_and_remote_players` | near the host → targets the host; near a remote player → targets, approaches and hurts it; every client agrees |
| `coop_p15_remote_player_death_is_synchronized` | death by zombie: all clients see it at the right position; the dead player's inputs are refused; the other plays on |
| `coop_p15_remote_player_melee` | invalid attacks; no PvP; attacks until the kill with damage = HP lost; monster HP consistent; dead monster removed everywhere |
| `coop_p15_two_players_race_for_one_item` | exactly one winner; inventories consistent; impossible pickups refused |
| `coop_p15_doors` | open, close, walking into a closed door opens it, not a door |
| `coop_p15_state_is_private_and_sent_only_when_changed` | inventory only in its owner's state; idle states bounded; a move is sent at once |
| `coop_p15_tcp_gameplay_round_trip` | over real TCP: a monster appears in the client's state and view, melee kill, kill result |
| `coop_p15_bench_gameplay` (hidden, `[coop_bench_p15]`) | §11 |

**Results:**

| Run | Result |
|---|---|
| `[coop_p15],[coop_p14],[coop_p13],[coop_players],[coop_clock]`, seeds 20261129, 7, 99 | all passed: 39 test cases (2,546–2,593 assertions) |
| `[coop_p15]`, seeds 11–15 | all passed (15 cases each) |
| Zombie, death, melee and TCP tests, seeds 1–8 | all passed |
| Full upstream suite, seed 20261201 (`./tests/cata_test --rng-seed 20261201`) | **2,309 test cases: 2,305 passed, 4 failed** (34,174,262 of 34,174,269 assertions; 29 min 29 s). 2,309 = P1-4's 2,294 + the 15 new P1-5 cases. The 4 failures are the known order- and seed-dependent upstream ones: `memorials`, `available_reloadables`, `monster_speed_description`, `achievements_tracker` (same list as the P1-1 to P1-4 gates). **No new failure.** |

**Test fix during P1-5 (not a code fix):**
- The melee test first sent a swing every two turns.
- With seed 2, a swing whose move cost exceeded a turn made the next swing wait 3 turns, so the input was dropped as stale (correct policy), and the test read the previous swing's result.
- The test now waits until the character can act and for the result with its own sequence number.

---

## 13. Known limitations

1. **The single active map area** (P1-2 §8) still holds. Remote players outside the host's bubble are not simulated. Default spawns are next to the host.
2. **Actions** are limited to §2: no z-levels, ranged, examine, inventory UI or activities.
3. **Avatar-only systems** (scent, sound markers, safe mode, monster info, lock-on) still ignore remote players (§5).
4. **Pickup** is single items only (§7). There is no ground-item list for clients, apart from the glyph view's item symbols.
5. **UI answers from clients are still not applied** (P1-4 limitation 4). Content UI for remote players uses the default answer.
6. **The glyph view is ASCII of terrain, furniture, items and creatures only:** no colours, fields, light levels, vehicles or z-levels. It is a debugging and playtest view, not a renderer.
7. **Saving with remote players registered** stores them as ordinary NPCs (§10.4 item 4).
8. **Networking:**
   - TCP only, IPv4, POSIX only; Windows stubs remain;
   - tokens are not secure;
   - the handshake needs the build id and content hash; the info file is a stop-gap.
9. **Style check:** resolved. Three co-op files from earlier phases (`src/coop_ui.cpp`, `tests/coop_bench_test.cpp`, `tests/coop_players_test.cpp`) failed the project's `astyle` check. They were reformatted (whitespace only) in `2e02449b` on `proto/p1-5-astyle-fix`. `make astyle-check` now passes and release builds succeed normally.
10. **The idle-host fix** (§10.3) is verified in the real game; its automated coverage is only the note/take unit test.

---

## 14. Files

| File | Change |
|---|---|
| `src/coop_net.h`, `src/coop_net.cpp` | protocol version 2 (actions, statuses, reasons, monsters, self state, view, hello flags); TCP bind address |
| `src/coop_session.h`, `src/coop_session.cpp` | actions, input policy, per-recipient state with change detection, turn-end flush, monster ids, environment-variable hosting; bot client helpers |
| `src/coop_players.h`, `src/coop_players.cpp` | turn-end hook |
| `src/coop_clock.h`, `src/coop_clock.cpp` | turn-end notification; `note_input_timeout()` and `take_input_timeout()` |
| `src/do_turn.cpp` | `env_host_poll()` call; a timeout is reported as idle |
| `src/handle_action.cpp` | note the timeout in clock mode |
| `tests/coop_gameplay_test.cpp` | 15 tests plus the hidden benchmark |
| `tools/coop_client/coop_text_client.cpp` | terminal client |
| `docs/coop/P1-5_playable_gameplay.md` | this report |

- **Upstream game files touched:** `do_turn.cpp` (+8), `handle_action.cpp` (+5/−1).
- **Third-party code:** none.

P1-6 has not been started. Starting it needs the owner's approval.
