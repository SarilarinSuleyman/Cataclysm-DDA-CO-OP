# P1-6c: shared pause, Safe Mode as threat detection, shared combat mode

> **Status (2026-11-30, P1-6d): the combat-mode part of this step was removed.** The shared pause (§ on the pause, epoch, "paused" answers) is kept and is now also used for ranged aiming. Safe Mode is vanilla again (no threat detection for the session, no settings message), and there are no combat rounds, round timeouts or manual combat key. See `P1-6d_ranged_pause.md` for the current design. This report is kept as a record.

- **Branch:** `proto/p1-6c-pause-combat`, from `proto/p1-6-windows-package` (`32bd5490`). Earlier P1-6 branches are unchanged.
- **Scope:** the owner's request of 2026-11-30 (shared pause; Safe Mode redesign; shared turn-based combat; automatic and manual entry and exit; input and network handling; UI; tests with 1, 2 and 4 players).
- **Design basis:** `06_combat_mode_design.md`, decisions Q11–Q15. This step **implements** that design. Where the new request refines it, the refinement is listed in §9 and nothing else changed silently.
- **Not part of this step:** P1-7 and the clock separation (5 h/day world time, `04`).

---

## 1. Architecture inspection: where each requirement fits

| Requirement | Existing element (before this step) | What changed |
|---|---|---|
| Shared pause | P1-1 scheduler re-anchors after a long blocking call (`coop_clock.cpp`, "single-player menus pause the world"). The host process is single-threaded, so a host menu already stops the world, but **nothing read the network** and **clients were never told** (audit S1/S2). | A hook in `input_context::handle_input` keeps the host's network running while any screen waits for input. After the scheduler's pause threshold (250 ms) the session declares a **shared pause** and tells every client. Inputs are answered "paused" and discarded; other messages are held and handled after the resume. |
| Pause state host-authoritative | none | `coop_mode` holds `paused`; the state message carries it; clients only display it. |
| Safe Mode as a threat detector | `game::mon_info_update()`: avatar-only; sets `SAFE_MODE_STOP` (refuses the host's moves), opens the auto-peek look-around (`avatar_action::move`) and blocking prompts (`cancel_activity_or_ignore_query`, "Cancel auto move?"). | In co-op, none of these happen. `coop_mode::evaluate_player()` applies the **vanilla conditions** (attitude, sight, proximity or the player's own rules, ignore memory) to **every player**. Any player whose Safe Mode is on starts combat. A threat interrupts the host's activity or auto-move without a prompt. |
| Per-player settings | Safe Mode settings were local to the host. | Clients send theirs (`settings` message): on/off, proximity, "when driving", ignore memory, rules (vanilla Safe Mode rule format). |
| Shared turn-based combat | Vanilla `do_turn()` is already turn-based (moves economy). P1-1 ticks are released by real time. P1-2 remote players act through intent sources with moves per tick. | **Option A (Q12 #8):** in combat, one game turn is one **round**. The scheduler grants the rest of the turn's moves at once and waits for the players who must act (with timeouts). The turn then continues in `do_turn()` exactly as in vanilla: monsters, NPCs, vehicles, fields and world time act once per round. No second simulation. |
| Inputs never replayed | P1-5 queue (4 inputs, stale after 30 ticks, measured in host ticks; did not advance during a pause) | Every pause or change of pace increments an **epoch**. Clients stamp inputs with the epoch they saw. The host refuses older inputs and drops queued ones at every transition. |
| Network responsive during waits | between-ticks polling (16 ms) while the scheduler runs | It also runs inside combat rounds and, through the input hook, inside host menus. |

The existing architecture supports all requirements without replacing anything. The two missing pieces were a session-level state (pause and pace) and a network path that does not depend on the game loop. One piece of the agreed design was not done here (§10): host menus stay **blocking** (P1-3's decide/execute split is not implemented), so a host menu is a shared pause, not a per-player delay.

---

## 2. Shared pause

**When:**
- The host's game waits for input inside any screen (menu, inventory, query, look-around chosen by the player, main menu) for longer than the scheduler's pause threshold (250 ms). A quick confirmation below the threshold is not a pause.
- Detection runs in `input_context::handle_input` (all input contexts, curses, tiles and Windows console). The waiting is cut into 16 ms slices and a hook runs between them. With no hook (no co-op session) input handling is unchanged.

**While paused:**
- The world is stopped for everyone: the host process is inside the screen, so no tick, monster, NPC, vehicle, field or world-time step runs.
- The host keeps reading the network:
  - every input is answered `paused` (`world_paused`) at once and never queued;
  - joins, leaves, settings and other messages are **held** and handled in arrival order after the resume.
- Every client receives a state with `paused = true` and shows **`[PAUSED]`**. Clients do not send moves while paused; a key press shows "The game is paused.".

**Resume:**
- As soon as the scheduler runs again (`coop_mode::game_running()` at each tick start, or any session pump):
  - one shared resume;
  - the real-time clock is re-anchored, so there are **no catch-up ticks**;
  - the epoch increments;
  - held messages are handled.
- A client can never resume on its own: it only displays the host's state.

**Indicator:**
- `[PAUSED]` (white on red) is drawn at the top centre of the map view on every player's screen.
- On the host it is drawn at once when the pause starts, because the host's own menu does not redraw the map underneath.

### 2.1 How existing blocking screens interact

| Screen | Effect |
|---|---|
| Host menus, inventory, queries, `query_yn`, look-around opened by the player, main menu (Esc) | Shared pause after 250 ms |
| Host's normal action prompt (waiting for the next action) | Not a pause (the scheduler keeps running) |
| Vanilla Safe Mode auto-peek, "Monsters spotted! Stop?", "Cancel auto move?" | **Not used in co-op** (§3); they never open |
| Other vanilla activity distraction prompts (hunger, pain, noise, …) during a host activity | Still blocking, so a shared pause (P1-3 would make them non-blocking; not in scope) |
| Client screens (look around, messages) | Local to the client process; the world continues; that player's own round timer applies in combat |
| Waits outside `input_context` (`wait_for_any_key`, animation delays, debug key reads) | Not covered: the network waits until they return (short in practice) |
| Long computations without an input wait (saving, map loading) | Not a pause; messages wait in the socket until the next poll |

---

## 3. Safe Mode in co-op: a threat detector

- **Inactive outside co-op** (the clock scheduler off and not a client): vanilla behaviour is unchanged.
- **The host evaluates every player** (host and remote) with that player's own settings:
  - **monsters:** with no rules, a monster counts if its attitude to *that* player is attack (or it follows that player), the player sees it, and it is within the player's proximity (`SAFEMODEPROXIMITY`, 0 = view distance). With rules, the player's own Safe Mode rules decide (vanilla `safemode::check_monster`).
  - **NPCs:** hostile (`NPCATT_KILL`) within proximity, or blacklisted by rules. Other players are never threats.
  - **ignore list:** per player. "Ignore enemy" (`'`) ignores the current threats for that player only, with the vanilla memory (`SAFEMODEIGNORETURNS`) and distance rule. One player's ignore list never hides a creature from another player (tested).
- **Trigger vs danger:**
  - A threat **starts** combat only if that player's Safe Mode is on and they are not driving (unless their "Safe mode when driving" is on; default off, Q13 #4).
  - For **ending** combat, every player's threats count, whatever their Safe Mode or driving state: danger is danger.
- **Removed in co-op:**
  - `SAFE_MODE_STOP` (the host's moves are never refused);
  - the auto-peek look-around after a step;
  - the "hostile spotted" activity query and the "Cancel auto move?" query.
- **Instead:** a threat interrupts the host's activity (unless that distraction is set to ignore) or auto-move with a message, and the session enters combat mode.
- **Unchanged:** `AUTOSAFEMODE` (re-enables Safe Mode after quiet turns) and the laser-targeting stop.

---

## 4. Shared combat mode

**Entering:**
- **Automatic:** any player's valid threat.
  - Detection runs after each tick in which a player moved, and after monsters act at the end of every turn.
  - If it fires mid-turn, the **rest of that turn becomes the first round**. Monsters, which act at the end of the turn, have not moved yet, so they do not take extra steps before the players can react (audit S4).
- **Manual:** any player at any time, with the `` ` `` key, or `combat_enter` from a client.
  - Does not freeze anything.
  - Entering while already in combat changes nothing (Q12 #4).
  - A threat during manual combat keeps it manual (Q14 #3).

**A round (option A):**
1. Every player gets the rest of the turn's moves at once (the same total as in real time, with the usual cap).
2. The host waits for **every player who can act** (`06` §9.1, Q13 #1), threatened or not, near the fight or far away.
   - Not waited for: players paying off a long action (moves debt), asleep, in an activity (it continues automatically), disconnected or dead.
   - *(Changed in the follow-up: P1-6c first waited only for threatened players while anyone was threatened. That let one player's long action or quick passing run several rounds without the others; see `P1-6c_sync_and_latency.md` §2.1.)*
3. A player's round ends when their moves are spent, or when they wait (`.`), which spends the rest.
4. **Timeouts** (Q13 #1): 30 s (option, 5–300 s). After 2 consecutive timeouts, 5 s (option, 0–30 s). Any submission restores the full window. A disconnected player is never waited for. On timeout, or for players who were not required, the player **holds position** (`Character::pause()`; dodge and block stay active).
5. Moves left unused at the end of a round are spent waiting. **Nothing is banked**, so a slow round never gives anyone extra actions.
6. `do_turn()` continues: monsters, NPCs, vehicles, fields, weather, needs and world time advance **one turn per round**.

**Exiting:**
- **Automatic combat** ends after **50 consecutive rounds** in which no player is threatened (option `COOP_COMBAT_EXIT_ROUNDS`, 10–600). A new threat resets the count (tested).
- **Manual combat** never ends on its own. A player asks (`` ` `` again, or `combat_exit`), and the host refuses while any player is threatened ("can't end while someone is in danger").
- An exit request during automatic combat is also granted if nobody is threatened.
- Everyone returns to real time in the same state message, with a new epoch, at a turn boundary. The clock is re-anchored. No input from before is replayed.

**Indicator:** `[COMBAT MODE] round N`, with "(manual)", "clear n/50" during the countdown, and "waiting: P1 P3" while a round waits.

---

## 5. Input and network (protocol v4)

- `state`: `mode`, `origin`, `paused`, `epoch`, `round`, `safe_rounds`, `exit_rounds`, `waiting` (appended after the view).
- `input`: `epoch`.
- New input actions: `combat_enter`, `combat_exit`, `ignore_threats`. They are answered at once (not queued) and allowed while the character has no moves.
- New status: `paused`. New reasons: `world_paused`, `old_epoch`, `combat_started`, `combat_already`, `combat_ended`, `combat_threatened`, `not_in_combat`, `threats_ignored`.
- New message `settings` (client → host).
- `welcome` carries the epoch.
- Host checks, in order: replay → paused → epoch → rate limit → arguments → mode requests → character state → queue.
- A player's `wait` in combat ends their round (all remaining moves).
- The rate limit and flood counter are unchanged.
- No arbitrary delays anywhere: rounds resolve as soon as the last required player has acted (Q14 #4); the only waits are for submissions, bounded by the timeouts.

---

## 6. Keys

| Key (default) | Action |
|---|---|
| `` ` `` (new: `coop_combat`, "Co-op: start or end combat mode") | Start manual combat, or ask to end combat |
| `'` (`ignore_enemy`) | Ignore the creatures currently threatening you (yourself only) |
| `!` (`safemode`) | Your Safe Mode on/off; clients send it to the host |
| `.` (`pause`) | Real time: wait. Combat: end your round. |

---

## 7. Files

| File | Change |
|---|---|
| `src/coop_mode.h/.cpp` (new) | Pause and pace state, epoch, per-player settings and ignore lists, threat evaluation, combat rounds bookkeeping, indicator text |
| `src/coop_clock.h/.cpp` | Combat round in `run_player_phase`; re-anchor after a pause; threat evaluation after ticks with movement and at turn end; round statistics |
| `src/coop_players.h/.cpp` | `grant_remaining`, `can_act_in_round`, `hold_position`, `actions_of`, tick hooks outside the tick loop, `intent_source::connected()` |
| `src/coop_net.h/.cpp` | Protocol v4 |
| `src/coop_session.h/.cpp` | Epoch checks, pause pump (`background_poll`), held messages, mode requests, settings, mode in states, wait = end of round in combat |
| `src/coop_client.cpp` | Applies the mode, `[PAUSED]`/`[COMBAT MODE]`, epoch stamping, no inputs while paused, settings, combat, ignore and Safe Mode keys, messages |
| `src/input_context.h/.cpp` | Background hook with 16 ms slices (no effect without a hook) |
| `src/game.h/.cpp` | Indicator drawing; `mon_info_update` never sets STOP or opens prompts in co-op; action registered |
| `src/avatar_action.cpp` | No auto-peek look-around in co-op |
| `src/do_turn.cpp` | Hosting ends with the game (`coop_session::env_host_end()`): no session code runs while no game is loaded (the input hook would otherwise reach it in the main menu). Loading a game hosts again. |
| `src/handle_action.cpp` | `` ` `` combat key; per-player ignore in co-op |
| `src/action.h/.cpp`, `data/raw/keybindings.json` | New action `coop_combat` |
| `src/safemode_ui.h/.cpp` | Rules export and import (to evaluate a remote player's rules on the host) |
| `src/options.cpp` | `COOP_COMBAT_EXIT_ROUNDS` (50), `COOP_COMBAT_ROUND_TIMEOUT` (30 s), `COOP_COMBAT_INACTIVE_TIMEOUT` (5 s) |
| `tests/coop_combat_test.cpp` (new) | 16 test cases (§8) |
| `tests/coop_*_test.cpp` | Fixtures reset the new state; the real-time P1-5/P1-4 fixtures switch Safe Mode off (their hostile zombies would otherwise start combat); two byte-offset checks follow the v4 layout |
| `.github/workflows/coop-windows-package.yml` | `[coop_p16c]` added to the Windows test tags |

---

## 8. Tests

**Tag `[coop_p16c]`.** Host plus remote players over the in-memory transport, the real session and scheduler, simulated time.

| # | Requirement | Test | Players |
|---|---|---|---|
| 1 | One player's threat starts combat for everyone | `coop_p16c_one_threat_starts_combat_for_everyone` | 1, 2, 4 |
| 2 | Safe Mode off joins another's combat, does not trigger | `coop_p16c_safe_mode_off_player_joins_but_does_not_trigger` | 3 |
| 3 | Personal distance and ignore list | `coop_p16c_personal_distance_and_ignore_list` | 3 |
| 4 | Manual combat does not freeze the world | `coop_p16c_manual_combat_does_not_freeze_the_world` | 2 |
| 5 | Automatic exit after 50 clear rounds | `coop_p16c_automatic_combat_ends_after_50_clear_rounds_for_everyone` | 1, 2, 4 |
| 6 | New threat resets the counter | `coop_p16c_new_threat_resets_the_exit_countdown` | 2 |
| 7 | Manual combat does not expire | `coop_p16c_manual_combat_does_not_expire` | 2 |
| 8 | Manual exit refused while threatened | `coop_p16c_manual_exit_refused_while_threatened` | 3 |
| 9 | Everyone returns to real time together | in test 5 (same state, same epoch on every client) | 1, 2, 4 |
| 10 | Shared pause stops the world | `coop_p16c_shared_pause_stops_the_world_for_everyone` | 1, 2, 4 |
| 11 | `[PAUSED]` on every player's screen | same test (state on every client, indicator text); live check §8.1 | 1, 2, 4 |
| 12 | Old inputs never run after a pause or transition | `coop_p16c_old_inputs_never_run_after_a_transition` | 2 |
| 13 | Network continues during the host's blocking screen | in test 10 (inputs answered during the pause, without the game running) | 1, 2, 4 |
| 14 | No look-around on detection | `coop_p16c_safe_mode_never_opens_look_around` (in test mode a look-around would throw) | 1 |

**Also covered:**
- rounds resolve immediately when everyone acted (4 players);
- a silent player times out (30 s, 30 s, then 5 s) and is active again after acting;
- a disconnected player never blocks a round;
- only threatened players are waited for while someone is threatened;
- no extra moves after combat.

### 8.1 Live check (two real game processes, Linux terminal build)

- Host opens the inventory: after a moment, **both** screens show `[PAUSED]` at the top. The client's key press gives "The game is paused." and does not move.
- Host closes the inventory: the indicator disappears on both screens.
- Host presses `` ` ``:
  - both screens show `[COMBAT MODE] round 1 (manual)  waiting: P1 P2`;
  - the client steps, and the round shows `waiting: P1`;
  - the host waits (`.`), and round 2 starts;
  - the client presses `` ` ``: "Back to real time." on both screens.
- Automatic entry was tested in the unit tests, not live: the test start has no hostile monster in view.

---

## 9. Decisions and interpretations that need the owner's confirmation

1. **Who a round waits for:** withdrawn in the follow-up.
   - P1-6c waited only for threatened players while anyone was threatened. In the Windows test this let the host take several rounds (a long action, or repeated passing) while the client could not act.
   - Rounds now wait for every player who can act, as agreed in `06` §9.1 (`P1-6c_sync_and_latency.md` §2.1).
2. **Only the host's blocking screens pause the session.** A client's screens are local; that player's round timer applies.
   - An explicit "pause" key for any player was not requested and is not added.
3. **Pause threshold:** the scheduler's existing 250 ms. Shorter screens do not pause.
4. **Inputs sent just before a transition are refused** (old epoch), so a key pressed in the same instant as the transition must be pressed again. This is what guarantees "never executed after the transition".
5. **Danger for exiting** ignores each player's Safe Mode switch and the driving gate. Ignored creatures do not count.
6. **Drivers:** a driver's timeout is "hold position" (vanilla wait, keeps the vehicle's controls).
   - The approved **controlled braking** (Q14/Q15) needs the vehicle tests Q15 asks for. It is **not implemented** in this step.
   - Remote players cannot drive yet (P1-5 actions).

---

## 10. Not done, and limits

- **Clock separation** (5 h/day world time) is still pending (`04`, P1-6 follow-up §3). One round is one game turn of world time at the 24 h/day baseline.
- **P1-3 decide/execute split:** host menus remain blocking, hence a shared pause. Vanilla activity-distraction prompts other than "hostile spotted" still block, which also means a pause.
- **Remote players** have no activities, no sleep command and no driving yet (P1-5 action set). The activity rules apply to the host's character today.
- **NPC visibility** on clients (P1-6 follow-up §4) is not part of this step.
- **Windows:** the tiles build was not run here. The indicator uses an ordinary curses window, which the tiles renderer draws over the map. The new code compiles against MinGW with `<windows.h>` macros active, but the Windows CI build has not run on this branch (not pushed).
- **Not covered by the input hook:** waits outside `input_context` (§2.1).

---

## 11. Performance

- **Real time:**
  - Threat evaluation runs only after ticks in which a player moved, and once per turn after monsters act. Per evaluation it costs one `get_visible_creatures` per player (the vanilla avatar does the same every action).
  - The input hook costs one function call per input poll; while not paused, it only compares a time stamp.
- **Combat:**
  - A round costs one vanilla turn plus the waiting; no extra simulation.
  - Round resolution time, timeouts and the worst round are recorded in `coop_clock::stats` (`combat_rounds`, `round_timeouts`, `total_round_us`, `worst_round_us`) for the Q12 #11 measurements.
- **Measured** (scratch harness, not in the repository): generated towns with 204 and 209 monsters loaded, host plus 3 remote players, Linux `-O2` build:

  | | Town 1 | Town 2 |
  |---|---|---|
  | Threat evaluation, all 4 players, one call | 1.6 ms | 2.8 ms |
  | Real-time turn (compute only) | 76 ms | 51 ms |
  | Combat round, everyone already submitted (compute only) | 79 ms | 74 ms |

  - With these numbers, evaluating after every tick in which a player moved costs up to about 28 ms per second in the worst case (about 3 % of one core) while players walk among about 200 monsters.
  - Possible reductions if needed: evaluate only for the players who moved; limit the creature scan to each player's proximity before the sight check.
  - A combat round costs about one vanilla turn: the turn's own simulation dominates, not the round logic.
- **Unchanged:** the host's 60 Hz redraw while waiting for a key (stability audit P1) is still present in real time and in combat. It is not part of this step.

---

## 12. Implementation order and complexity (as done; estimates for what remains)

| Step | Size | Status |
|---|---|---|
| `coop_mode`: state, epoch, threats, settings | M | done |
| Scheduler combat round, re-anchor after pause | M | done |
| Protocol v4, session epoch, pause pump, requests, settings | M | done |
| Vanilla guards, key, input hook, indicator, client | M | done |
| Tests (16 cases, 1/2/4 players) | M | done |
| Driver controlled braking with Q15's vehicle tests | M | not started |
| P1-3 non-blocking menus (host menus as per-player delay instead of pause) | L | not started |
| Clock separation (5 h/day) | L | not started |
