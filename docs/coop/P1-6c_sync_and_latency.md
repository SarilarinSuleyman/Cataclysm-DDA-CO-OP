# P1-6c follow-up: synchronization and perceived latency

> **Status (2026-11-30, P1-6d):** the synchronization fixes below are kept (clock, place, weather, appearance, combat log, deaths, ground items). The Combat Mode items (§2.1, row 1 of the fix table, the combat-round traces and tests) no longer apply: Combat Mode was removed. See `P1-6d_ranged_pause.md`.

- **Branch:** `proto/p1-6c-pause-combat`, on top of `02ec3537`.
- **Scope:** the eight problems reported after the latest Windows test with a host and a client.
- **Approach:** measure first (§1), find the code path of each problem (§2), then fix only what the evidence supports (§3).
- **Unchanged:** the action-cost model, the world-time scale and the 5 h/day design. P1-7 is not started.

---

## 1. Measurements

### 1.1 Method

- **Diagnostic trace** (new, off by default): `CATA_COOP_TRACE=<file>` makes a process write timestamped events. The clock is monotonic and shared by every process on one computer, so host and client traces can be merged.
  - client: key read, input sent, result received, state received, own position applied, screen drawn;
  - host: input received, executed (with the character's moves before and after), result sent, state sent (with the game turn), turn start, screen drawn, combat round start, each player's state in the round, end of round.
  - `tools/coop_client/trace_report.py HOST CLIENT` prints the stages per input, the clock difference and monster mismatches.
- **Setup:** two real game processes (Linux terminal build) on one computer, keys sent with tmux, 10 single steps 2 s apart, a held key for 1 s (30 repeats), 4 different keys 120 ms apart, 15 s idle.

### 1.2 Input pipeline (client step, ms)

| Stage | Median | Min | Max |
|---|---|---|---|
| key → sent | 0.1 | 0.0 | 0.1 |
| sent → host receive | 6–10 | 1 | 21 |
| host receive → executed | **0.0** | 0.0 | **1,215–1,816** |
| executed → result sent | 0.1–0.2 | 0.1 | 0.3 |
| result sent → client receive | 23–25 | 0.4 | 34 |
| client receive → own position applied | 0 | 0 | 0 |
| position → screen drawn | 5 | 2.6 | 8.3 |
| **key → visible (total)** | **41** | 37 | 1,851 |

- **sent → host receive:** up to one 16 ms host poll slice.
- **result sent → client receive:** up to one client frame (the client reads the keyboard with a 30 ms timeout, then the network).
- **host receive → executed:** 0 ms when the character has moves. It reaches **1.2–1.8 s** when the character is still paying for its previous step: this is the action cost, not network.

**Held key and queue** (who holds it, what happens):

| Experiment | What the trace shows |
|---|---|
| 30 presses of the same key in 1 s | The **client** sent 3 and dropped 27 key repeats (P1-6 repeat filter: same key within 100 ms while an input is unanswered). The **host** queued what arrived. Steps happened at +37 ms and +107 ms, then the third at +1.2 s, after the key had been released. |
| 4 different keys 120 ms apart | All 4 sent and all 4 executed (nothing lost): at +38 ms, +162 ms, +1.22 s and +2.22 s. Keys 3 and 4 waited **in the host's queue** (up to 4 inputs) for moves. |
| Stale inputs | None discarded in these runs: nothing waited longer than the stale limit, and there was no pause or mode change. |
| Bursts | Two quick steps after standing still: the character keeps up to one turn of moves (100 at speed 100). The first step spends them; the next step is allowed while moves are still above 0 (CDDA's debt model, as in single player). After that, one step per second. |

**Conclusion (input delay):**
- Network, host processing and client drawing together take about **40 ms**.
- The perceived delay is **CDDA's action cost**: a step costs 100 moves at speed 100, and a character gets 100 moves per real second (24 h/day).
- Presses made during a step wait in the host's queue and run as moves arrive.
- Neither the action-cost model nor the anti-repeat behaviour was changed. The measurements show both working as designed.

### 1.3 Clock

| | Before | After the fix |
|---|---|---|
| Host turn start → host screen shows it | 4.2 ms | 5.3 ms |
| Host turn start → client receives it | **1,009.5 ms** | **44.5 ms** |
| Client shows a new turn after the host | **1,010.6 ms** | **38.2 ms** |

### 1.4 Frequencies and CPU (idle, host plus one client, after the fixes)

| | Host | Client |
|---|---|---|
| CPU (one core, 30 s) | 13.2 % | 0.7 % |
| Simulation | 10 ticks/s, 1 turn/s | — (no simulation) |
| States | 1 sent/s | 1 received/s |
| Screen redraws | **123/s** | 1/s (only when something changed) |

The host's redraw rate is the known cost of the 16 ms input polling while hosting (stability audit P1). It is not a source of input latency and was not changed (§5).

---

## 2. Root causes (code paths)

### 2.1 Combat Mode: the host could take several rounds while the client could not act

- **Reproduced** with a test and a round trace: the host is threatened, the client is not, and the host starts an action costing 700 moves.
  - In rounds 3–6, the host (moves −600 … −200) cannot act.
  - The client has 100 moves and can act, but is **not required**: its trace flags are "can act" without "waited for".
  - Each round ended within microseconds, without the client.
- **Code:** `coop_clock.cpp`, `combat_round()`: `if( danger && !coop_mode::threatened( pi.slot ) ) continue;`. While anyone was threatened, only threatened players were waited for.
  - When the only threatened player was paying off a long action, or passed (`.`) repeatedly, nobody was required and rounds ran back to back.
  - The client's input arrived after several rounds had already resolved.
- **Category: C** (a player who could act was treated as not needing to act).
  - It came from my own P1-6c refinement ("only threatened players are waited for"), which departed from the agreed rule `06` §9.1 / Q13 #1.
  - Not A: there is no coupling to the host's action cost; each player has their own moves.
  - Not B or E: timeouts were never reached.
  - Not D: costs were correct.

### 2.2 Game clock about 1 s behind

- **Code:** `coop_session.cpp`, `send_updates()`. A state that equals the last one sent is not sent again, and the comparison skips the frame header, which is where the game turn is.
- At the start of a new turn the host built a state whose only change was the turn, judged it unchanged and did not send it.
- The client received the turn only with the end-of-turn state, sent just before the host moved on.
- So the client showed turn N during the host's whole turn N+1.
- **Not** a separate client clock: the client never advances time. Not dropped messages, not different simulation ticks.

### 2.3 Place, weather, wind and lighting

- **Place:** the sidebar shows `overmap_buffer.ter( position )->get_name()`, the **client's own overmap** from its throwaway "Play Now" world. The host's overmap was never sent.
- **Weather:** the client never runs `update_weather()` (its turn loop returns before it). It showed the weather of its own world's seed, computed once at load. The state carried no weather.
- **Wind and lighting:** wind uses the weather above, plus whether the tile is sheltered.
- **Underlying cause** (found in the live test): the client still **generated its own world**.
  - Whenever its map loaded an area, vanilla map generation ran for the client's own overmap: buildings, items, vehicles, creatures.
  - Host data then overwrote only the player's level and the one above.
  - Writing the host's overmap into the client made this visible: the client's generator ran the host's terrain without the host's special parameters and stopped with an error popup ("No such parameter shelter_palette").

### 2.4 Character appearance

- The host created each remote character with `npc::randomize()`, and the client created its mirrors with `npc::randomize()` again. The client's own character was its local random one.
- Nothing about appearance was in the protocol.
- What a tileset draws for a character is its sex (base sprite; UltiCa uses the same sprites for `player_*` and `npc_*`) plus `Character::get_overlay_ids()`: effects, traits (with variant and active state), bionics, worn and wielded items.

### 2.5 Zombies 1–2 tiles apart, then converging

- **Code:** `coop_client.cpp`, `apply_monsters()`. A mirror moves only into a **free** tile, and the client tried **two passes**.
- When several monsters move in one state, a mirror whose target still holds another mirror that has not moved yet stays where it was.
  - In a line walking away from the client (the host lists the nearest first), each pass frees one more tile, so the third and later monsters stayed behind.
  - Two monsters swapping places never succeeded.
  - A blocked mirror caught up only with a later state: 1–2 tiles apart, then converging.
- **Checked and ruled out (code):**
  - client prediction or simulation of monsters (none);
  - message ordering (one TCP stream, in order);
  - an older state overwriting a newer one (each state replaces the last);
  - missing updates (monster moves at the end of each turn go out immediately at the turn end).
- **Not reproduced live with the old code.** The trace check was added with the fix. After the fix: **0** mirrors out of place in 178 applied states with up to 26 zombie dogs around two players, plus a deterministic test (line and swap).

### 2.6 No attack or death messages on the client

- **Authoritative path:** a zombie attack → `Character::apply_damage()` → `character_takes_damage` event (with the attacker as talker) → HP. A death → `npc::die()` → `coop_events::on_player_character_dying()` (marked dead) → `character_dies` event.
- **What reached the client:** only per-body-part HP in the state and, at death, `alive = false`, which gives a bare "You died.".
- Vanilla messages about an NPC being hit are written only to the **host's** log, and only if the host can see it.
- The host's own death was never announced to clients.

---

## 3. Fixes

| # | Fix | Files |
|---|---|---|
| 1 | **Combat rounds wait for every player who can act** (the agreed `06` §9.1 rule; my P1-6c refinement is withdrawn). Not waited for: players paying off an action (moves debt), asleep, in an activity, disconnected, dead. The 30 s / 5 s timeouts and hold position stay. | `src/coop_clock.cpp` |
| 2 | **A new game turn always sends a state** (the turn counts in the "unchanged" check). The heartbeat no longer repeats identical content within the same turn, so an idle world sends one state per turn. | `src/coop_session.cpp` |
| 3 | **The client never runs map generation.** On a co-op client, `map::generate()` leaves new submaps blank (only uniform terrain such as open air) until host data arrives. Vehicles the client still has from its scratch world are removed from every submap the host's data covers (vehicles are not sent yet). | `src/mapgen.cpp`, `src/coop_client.cpp` |
| 4 | **Place:** the host sends the overmap terrain and "seen" level around each player (7×7 overmap tiles, when the player enters another one). The client writes them into its overmap: sidebar place and minimap. | `src/coop_net.*`, `src/coop_session.cpp`, `src/coop_client.cpp` |
| 5 | **Weather:** the state carries the weather type, outdoor temperature, wind speed and direction, humidity and pressure. The client applies them and never computes its own. | same |
| 6 | **Appearance:** for every player, the host sends name, sex, traits (with variants), worn items (with variants), the wielded item and the exact tileset overlay list (`Character::get_overlay_ids()`). The client applies them to its mirrors and to its own character. A small hook makes `get_overlay_ids()` return the host's list for those characters, so they are drawn exactly as on the host; the hook is inactive in host and single-player processes. | `src/coop_net.*`, `src/coop_session.cpp`, `src/coop_client.*`, `src/character.cpp` |
| 7 | **Monster mirrors:** passes repeat until nothing changes; mirrors still blocked by other mirrors (cycles) are taken off the map and placed again. | `src/coop_client.cpp` |
| 8 | **Combat and death messages:** the host subscribes to the vanilla event bus and turns them into `log` messages for the players concerned: "The zombie dog hits your right leg for 5 damage."; "You were killed by the zombie dog."; to everyone else "<name> (player 2) was killed by the zombie dog."; "<host> (the host) has died.". No result is computed on the client. | `src/coop_session.cpp`, `src/coop_client.cpp` |
| 9 | **Diagnostics:** the trace (§1.1) and its report script. | `src/coop_trace.*`, `tools/coop_client/trace_report.py` |

- **Protocol:** version 5. New `appearance`, `overmap` and `log` messages; weather fields in the state.
- **Preserved:** ground-item synchronization (tested), the P1-6 anti-repeat filter, the 16 ms input polling, pause and Combat Mode rules, the action-cost model.

**A bug found and fixed while testing:** the first version of the event listener read the source talker of every event. Wear and wield events carry an item talker that may already be gone, and a test crashed there. This would also have crashed a host when a player put something on. Only damage events read their source now.

---

## 4. Tests

**New (all tag `[coop_p16c]`):**

| Requirement | Test | Players |
|---|---|---|
| Appearance matches (same overlays as the host's character, sex, worn and wielded) | `coop_p16c_client_gets_hosts_place_weather_and_appearance` | 2, 4 |
| Place matches (overmap patch centred on the player, the host's terrain) | same | 2, 4 |
| Weather matches | same | 2, 4 |
| Game clock: the client has the host's turn during the whole turn | `coop_p16c_client_clock_shows_the_hosts_turn_during_the_turn` | 2, 4 |
| Ground-item pickup stays synchronized | `coop_p16c_ground_item_pickup_stays_synchronized` | 2 |
| Zombie mirrors follow lines and swaps exactly | `coop_p16c_client_monster_mirrors_follow_lines_and_swaps` | client |
| The client gets attack, damage and death messages; dead flag | `coop_p16c_client_is_told_about_attacks_and_death` | 3 |
| Clients are told when the host dies | `coop_p16c_clients_are_told_when_the_host_dies` | 4 |
| The client can act during the host's long action | `coop_p16c_long_host_action_does_not_lock_out_the_client` | 2 |
| Repeated host passing does not lock out the client | `coop_p16c_repeated_host_passing_waits_for_the_client` | 2 |
| Every player who can act is waited for; players in debt are not | `coop_p16c_every_player_who_can_act_is_waited_for` (replaces `..._only_threatened_players_are_waited_for`) | 3 |

**Kept:** the earlier P1-6c tests cover:
- no stale inputs after transitions (2 players);
- manual combat not freezing the world (2);
- automatic combat and its exit (1, 2, 4);
- the shared pause stopping the world (1, 2, 4).

**Results:** see the final report of this step (co-op suite on several seeds, full upstream suite, MinGW check, live run).

---

## 4a. Windows CI finding: a direct kill could be cancelled (fixed)

- **Symptom.** Windows CI (run 46428248778, `--order lex`, random seed) failed `coop_p16c_client_is_told_about_attacks_and_death`: no death messages, and `alive` still true.
  - The two "dies!" lines in that log come from the fixture's map cleanup after the test, not from the test itself.
- **Not Windows-specific.** It reproduced on Linux with the same seed and order. Bisecting the run order: it fails whenever `coop_p13_remote_death_does_not_end_the_session` ran before it, with any seed.
- **Root cause** (co-op code from P1-3, `coop_events::on_player_character_dying()`, called at the start of `npc::die()`):
  1. It ran every loaded `PREVENT_DEATH` hook and then treated "the character is not in a dead state" as "saved".
  2. A character killed directly (`npc::die()` while its HP are above zero) was never in a dead state, so any loaded hook, even one whose condition is false, cancelled the death: no death event, no dead state, no messages.
  3. The earlier P1-3 test loads such a hook, and it stays loaded for the rest of the run.
  4. Deaths through zero HP (ordinary combat) were not affected.
- **Fix:** as for the vanilla avatar (`game::is_game_over()`), death prevention is offered only to a body in a dead state. A direct kill marks the player dead and continues.
- **Regression test:** `coop_p16c_direct_kill_is_not_cancelled_by_death_prevention_hooks` loads a non-matching `PREVENT_DEATH` hook itself. It fails without the fix and passes with it. The original test's assertions are unchanged.

## 5. Remaining limitations

- **Vehicles are still not sent.** Local vehicles are removed and nothing is shown in their place. Vehicle sync (stability audit V1) remains a separate task.
- **Host redraw rate:** 123 redraws per second while hosting (stability audit P1), measured, not changed here.
- **Other z-levels:** beyond the player's level and the one above, the client shows blank terrain, except uniform terrain from the overmap (no longer its own generated world).
- **Overmap:** the client's overmap screen beyond 3 overmap tiles around the player is still the client's own.
- **Items:** the top item per tile only (unchanged).
- **NPCs:** still not shown on clients (planned separately).
- **Windows:** not run here; the new code compiles against MinGW with `<windows.h>` macros active. Windows CI runs only if the branch is pushed.
