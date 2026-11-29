# P1-2: multiple player characters in one simulation

Branch `proto/p1-2-multiplayer-simulation`, based on `336baa6` (P1-1 plus the 4-player documentation correction). Local commits only; not pushed.

**Scope.**
- Up to 4 player characters (the host avatar plus up to 3 more) in **one** simulation and **one** reality bubble.
- **No** networking, EOS, client/server split, prediction, synchronisation or multiple bubbles.
- Everything is behind options that are off by default.
- **Measured** and **estimated** results are labelled separately throughout.

## 1. Summary

| Question | Answer (with evidence level) |
|---|---|
| Can 2–4 player characters be simulated in one CDDA world without NPC AI? | **Yes, measured.** Players 2–4 are `npc` objects registered with `coop_players`. `monmove()` skips their AI and they get Character upkeep plus scripted intents. Test: `coop_players_are_driven_by_intents_not_npc_ai`. |
| Direct CPU cost per extra player | **Measured: 0.07–0.52 ms per game turn** (`coop_player_intents` + `coop_player_upkeep` timers) in all 10 scenes, 2 AI models and 3 world speeds. Highest in G_dense_zombies (combat among 200 zombies). |
| Does 4 players fit the real-time budget at 1, 5 and 24 h/day? | **Measured for these scripted scenes: yes, with margin on CPU.** No slips in any of 180 matrix cells and 40 long-run cells. Worst turn 267 ms (per-turn model) and 444 ms (per-tick model), against a 1,000 ms budget per action turn. The tight spot is tick lateness in the NPC-heavy scene: worst 166 ms (per-turn) against the 250 ms catch-up window, so less than 2× headroom. **This is not a 4-player feasibility claim for real play.** The scripts are simple, there is one shared bubble, and there are no network, UI or save costs (§9). |
| Per-tick monster/NPC experiment | **Measured: do not adopt as is.** It costs 2.2× (monsters) to 4.9× (NPCs) more CPU, because waiting creatures re-plan on every tick, and it changes outcomes (§5). The per-turn model stays the default. The option stays off. |
| Action/world-time separation (Q7) | **P1-1's clock supports it structurally. P1-2 implemented it only in the benchmark** (action pace 1:1 plus S−1 "world-only turns" per action turn). Game code is unchanged for it. Main blocker: `calendar::once_every()` (§6). |
| Independent player areas | **Not implemented (assessment only).** Blockers are ranked in §8. The group-centred bubble (Q4) is also not implemented. |
| Upstream regressions | **Measured: none.** Final full suite: 4 of 2,279 test cases fail, the same order-dependent set that fails on stock upstream and on P1-1. One failure caused by this branch (test hygiene in the new test) was found by the gate and fixed (§7). |

## 2. Design

### 2.1 Player characters 2–4

- **Representation:** stock `npc` objects (`spawn_npc`, template `test_talker` in tests), registered with `coop_players::add_player( npc &, intent_source * )`. The host stays the `avatar`.
- **What changes for a registered character** (only while it is registered):
  - `monmove()`'s NPC loop skips `process_npc_turn()`, so **no NPC AI, planning, dialogue or follower logic runs**. It calls `coop_players::turn_upkeep()` instead.
  - `turn_upkeep()` does the per-turn Character work the avatar gets:
    - `creature_in_field`
    - `Character::process_turn()` (effects, needs, regeneration; the speed-based move gain is captured instead of applied)
    - `update_body()`, `update_bodytemp()`, `update_body_wetness()`
  - `coop_players::tick( k, T )` runs on every scheduler tick, right after the avatar's tick work:
    - grants the character `move_share()` of its captured moves (the same exact-integer split the avatar uses in P1-1)
    - caps the positive balance at one turn of speed, the same rule as the avatar
    - asks its `intent_source` for intents while it has moves (at most 8 per tick)
  - Asleep or incapacitated characters don't act.
- **`intent_source`** is the seam where P1-3+ will plug in remote input. In P1-2 the intents are scripted (benchmark: idle / walk / combat; tests: counting stubs).
- **Not changed:** monsters see and attack registered characters through the normal NPC path. Their attitude and faction stay whatever the NPC had: in the benchmark `NPCATT_NULL`, faction `your_followers`.

### 2.2 Per-tick creature experiment (off by default)

- Option `COOP_PER_TICK_CREATURES` (debug page, default `false`; only meaningful with `COOP_CLOCK_SCHEDULER` on).
- When on, the world phase calls `coop_monmove_upkeep()` (once per turn) instead of `monmove()`. The upkeep does everything `monmove()` does except the action loops:
  - relocation
  - `process_turn()` with the move gain captured
  - daily checks
  - motion alarm
  - despawn
  - NPC upkeep
- The scheduler then calls `coop_monmove_tick( k, T )` on every tick. It grants each monster and NPC its `move_share()` and runs the **same action loops as vanilla `monmove()`**, including the NPC faint guard. A creature without a captured value (spawned mid-turn, first turn) falls back to its speed.

### 2.3 Changed files (against `336baa6`)

| File | Change | Effect with every co-op option off |
|---|---|---|
| `src/coop_players.h/.cpp` (new) | registry, upkeep, per-tick intents | none (the registry is empty) |
| `src/do_turn.cpp` | `monmove()` NPC loop skips registered players; per-tick experiment functions; world-phase and scheduler hooks | one empty-registry lookup per NPC per turn |
| `src/coop_clock.h/.cpp` | `per_tick_creatures` config; `run_player_phase()` calls player and world tick hooks every tick; per-tick work timing | none (scheduler off) |
| `src/options.cpp` | `COOP_PER_TICK_CREATURES` (bool, false) | none |
| `tests/coop_players_test.cpp` (new) | 2 tests in the normal suite | — |
| `tests/coop_bench_test.cpp` | scenes A–J, scripted intents, world-only turn, `[coop_bench_mp]` and `[coop_determinism]` (hidden) | — |
| `tools/coop/mp_summary.py` (new) | log → Markdown table | — |

Total: 9 files, +1,351 / −43 lines.

## 3. Method

- **Environment:** the same container as P1-0/P1-1 (4 vCPU shared VM, `-O2 -g1`, curses, `--rng-seed 20261128`). Every run was sequential, with nothing else heavy running.
- **Matrix:** players {1, 2, 4} × world speed {24, 5, 1 h/day} × AI model {per-turn, per-tick} × 10 scenes = 180 cells. Each cell ran 20 real seconds, so about 21 action turns and 210 ticks (T = 10).
- **Clock settings:**
  - action pace 1:1 (`real_hours_per_day = 24` for the scheduler)
  - world speed S = 24 / (h/day), applied as S − 1 world-only turns after each action turn (§6)
  - budget = 1,000 ms of compute per action turn (one real second)
  - tick budget = 100 ms
- **Scenes:**

| Scene | Content | Player scripts (player 1 = host avatar) |
|---|---|---|
| A_idle | empty field | all idle |
| B_walk | empty field | all walk (east/west) |
| C_combat | 40 zombies | all combat (melee adjacent, else step toward the nearest monster) |
| D_mixed_actions | 40 zombies | cycle combat / walk / idle / combat |
| E_grouped | 100 zombies, players within 2 tiles | mixed |
| F_separated | 100 zombies, players about 35 tiles apart | mixed |
| G_dense_zombies | 200 zombies | mixed |
| H_npc_heavy | 20 NPCs (10 thugs, 10 talkers) | mixed |
| I_mixed_scene | 100 zombies, 10 NPCs, 100 fires, 10 cars | mixed |
| J_town | nearest generated city (real mapgen) | mixed |

- **Player setup:** players 2–4 have `DEBUG_NODMG` and the host is healed every turn, so runs stay comparable. Safe mode is off. Cars are placed first, on a clear site (§9.3).
- **Two limits on the data.** Both are why the per-player cost comes from the phase timers and the long runs check the tails.
  1. 21 turns per cell is enough for tick statistics but thin for turn p99, which at n = 21 is the maximum.
  2. Cells diverge in world state. Monster counts change as the bubble shifts with a moving host. J_town generated two different towns: for 1 player at 24 and 5 h/day the RNG state left by the earlier scenes gave a 36-monster/30-vehicle town; every other cell got a 141-monster/11-vehicle town. So turn means are not a clean function of player count.

## 4. Results

### 4.1 Per-turn model (default): turn compute mean in ms, 1 → 2 → 4 players (max in brackets)

Includes the world-only turns. Budget 1,000 ms.

| scene | 24 h/day | 5 h/day | 1 h/day |
|---|---|---|---|
| A_idle | 1.5 → 1.8 → 2.6 (max 9.6 / 6.5 / 10.7) | 1.6 → 2.7 → 3.5 (max 8.5 / 12.7 / 9.8) | 2.2 → 4.4 → 7.9 (max 6.8 / 8.7 / 12.2) |
| B_walk | 4.8 → 5.4 → 6.3 (max 7.8 / 7.7 / 11.0) | 5.5 → 6.2 → 7.1 (max 7.8 / 8.8 / 10.8) | 5.9 → 8.1 → 11.9 (max 8.8 / 11.6 / 20.4) |
| C_combat | 6.0 → 9.7 → 6.8 (max 34.7 / 74.5 / 40.0) | 5.3 → 9.9 → 8.4 (max 30.8 / 77.6 / 37.0) | 5.7 → 11.2 → 12.5 (max 30.9 / 74.8 / 42.1) |
| D_mixed_actions | 5.3 → 7.0 → 6.8 (max 30.4 / 68.5 / 44.7) | 5.2 → 7.9 → 7.7 (max 30.9 / 73.8 / 36.7) | 6.4 → 9.4 → 11.4 (max 30.4 / 66.0 / 37.3) |
| E_grouped | 11.0 → 9.1 → 7.9 (max 82.0 / 70.3 / 31.8) | 10.5 → 9.9 → 8.8 (max 77.7 / 56.9 / 24.8) | 11.2 → 10.8 → 13.5 (max 72.3 / 60.6 / 30.0) |
| F_separated | 7.5 → 10.1 → 8.1 (max 49.4 / 75.8 / 29.4) | 8.3 → 9.5 → 8.4 (max 61.7 / 74.3 / 29.4) | 9.0 → 11.1 → 14.1 (max 49.9 / 72.7 / 33.3) |
| G_dense_zombies | 14.9 → 12.6 → 12.6 (max 116.6 / 69.5 / 37.6) | 12.0 → 13.6 → 13.1 (max 86.0 / 65.2 / 47.2) | 10.9 → 13.4 → 18.5 (max 49.0 / 53.9 / 39.5) |
| H_npc_heavy | 28.3 → 36.1 → 34.9 (max 153.5 / 197.0 / 225.6) | 28.6 → 32.9 → 33.2 (max 155.3 / 156.5 / 197.4) | 30.8 → 36.4 → 39.7 (max 174.0 / 159.3 / 217.5) |
| I_mixed_scene | 36.4 → 36.1 → 32.1 (max 204.7 / 91.3 / 132.2) | 40.1 → 33.3 → 34.5 (max 202.8 / 74.0 / 97.2) | 33.8 → 34.9 → 39.5 (max 160.0 / 100.7 / 113.8) |
| J_town | 6.8 → 16.2 → 17.7 (max 33.6 / 54.7 / 60.8) | 12.4 → 17.0 → 18.3 (max 60.9 / 45.3 / 52.9) | 17.5 → 18.6 → 24.8 (max 46.9 / 54.7 / 55.7) |

(J_town at 1 player for 24 and 5 h/day is a different, smaller town; see §3.)

### 4.2 Per-player cost (measured with the phase timers; per-turn model)

`player ms/turn` covers all extra players (intents plus upkeep). `per extra player` is that divided by players − 1.

| scene | 2 players: per extra player (24 / 5 / 1 h) | 4 players: per extra player (24 / 5 / 1 h) |
|---|---|---|
| A_idle | 0.14 / 0.13 / 0.12 | 0.07 / 0.07 / 0.07 |
| B_walk | 0.25 / 0.24 / 0.23 | 0.16 / 0.15 / 0.17 |
| C_combat | 0.33 / 0.27 / 0.38 | 0.16 / 0.29 / 0.21 |
| D_mixed_actions | 0.26 / 0.35 / 0.23 | 0.17 / 0.17 / 0.17 |
| E_grouped | 0.32 / 0.30 / 0.25 | 0.17 / 0.18 / 0.16 |
| F_separated | 0.34 / 0.32 / 0.32 | 0.20 / 0.19 / 0.18 |
| G_dense_zombies | 0.46 / 0.52 / 0.47 | 0.40 / 0.33 / 0.37 |
| H_npc_heavy | 0.28 / 0.29 / 0.23 | 0.12 / 0.12 / 0.13 |
| I_mixed_scene | 0.30 / 0.30 / 0.26 | 0.18 / 0.16 / 0.16 |
| J_town | 0.38 / 0.27 / 0.29 | 0.28 / 0.24 / 0.30 |

- The per-player figure drops at 4 players: the 2-player column has one player, which in mixed scenes is always a combat script; the 4-player average includes walk and idle scripts.
- **Indirect costs are not in these timers:** monsters targeting and pathing to more characters, more sounds, more scent sources (scent is avatar-only today, §8). With one bubble they show up in `monmove`. The cell means in §4.1 don't isolate them because of world divergence.
- **World-only cost per player (measured, A_idle):**
  - at 1 h/day the world-only work per action turn rises 1.0 → 2.7 → 5.5 ms for 1 → 2 → 4 players
  - that is about 1.5 ms per extra player: 23 world-only turns of body and temperature upkeep
  - it is the main source of the A/B growth at 1 h/day

### 4.3 Scheduling: catch-up, lateness and slips (all 180 cells)

| Model | Cells | Catch-up ticks | Ticks late > 10 ms | Worst lateness | Slips | Ticks over 100 ms | Worst turn |
|---|---|---|---|---|---|---|---|
| per-turn | 90 | 96 | 23 | 124.0 ms | **0** | 0 | 225.6 ms (H, 4 players, 24 h) |
| per-tick | 90 | 93 | 23 | 77.2 ms | **0** | 14 | 296.4 ms (H, 4 players, 1 h) |

- **Per-turn model:**
  - the whole world phase (`monmove` etc.) runs in one tick slot, and its cost shows up as lateness of the next ticks
  - tick work itself (players only) stays below 2 ms at p99 for every scene
  - worst lateness was 124 ms, inside the 250 ms catch-up window, so no slip
- **Per-tick model:**
  - spreads creature work across ticks, so lateness is lower
  - but the work itself is larger, and 14 ticks exceeded the 100 ms tick budget, one tick per cell:
    - H_npc_heavy in all 9 cells
    - I_mixed_scene with 1 player at every speed
    - G_dense_zombies with 1 player at 24 and 5 h/day
- **Comparison with P1-1** (same machine, 1 player; P1-1 ran the *whole* calendar at S):
  - P1-1's npcs_20 at 1 h/day had 1,269 of 7,200 ticks late by more than 10 ms, and 1.1% of turns over budget in `combined`
  - P1-2 keeps action pace 1:1 and runs only the world-paced set S−1 times
  - its H_npc_heavy and I_mixed_scene at 1 h/day have no turns over budget and at most a few late ticks per cell
  - this is the measured benefit of the Q7 separation, **with the provisional world-paced set of §6**

### 4.4 Memory and world counts

- **RSS:** 1,120–1,160 MB in every scene except J_town (1,220–1,375 MB, real mapgen). That is the whole test process with all game data loaded.
- **Players do not change RSS measurably:** differences between 1, 2 and 4 players are within ±25 MB and not monotonic.
- **Counts:**
  - monsters before → after are in the full table (`P1-2_matrix.md`)
  - with 1 player in E_grouped, monsters grew from 100 to 131–134 (map shift spawns while the host moves)
  - C_combat with 2 players grew 40 → 77/78
  - vehicles: 8–10 of 10 placed in I_mixed_scene (the clear-site check skips blocked sites), 30 or 11 in J_town

### 4.5 Long runs (60 s per scene)

61 action turns per cell (60 real s), so 61 × 23 = 1,403 world-only turns at 1 h/day. Same seed and method as §3; all four logs show J_town as the same 141-monster/11-vehicle town. Cell format: **mean / p99 / max** (with n = 61, p99 is the maximum) turn compute in ms · late ticks > 10 ms · slips.

| scene | 1 p, 1 h, per-turn | 4 p, 1 h, per-turn | 4 p, 24 h, per-turn | 4 p, 1 h, per-tick |
|---|---|---|---|---|
| A_idle | 2.2 / 7.0 / 7.0 · 0 · 0 | 9.1 / 20.5 / 20.5 · 0 · 0 | 2.5 / 14.4 / 14.4 · 0 · 0 | 9.6 / 20.9 / 20.9 · 1 · 0 |
| B_walk | 5.8 / 17.0 / 17.0 · 0 · 0 | 12.4 / 20.5 / 20.5 · 0 · 0 | 5.8 / 10.9 / 10.9 · 0 · 0 | 14.4 / 39.7 / 39.7 · 0 · 0 |
| C_combat | 5.6 / 35.3 / 35.3 · 0 · 0 | 12.0 / 39.6 / 39.6 · 0 · 0 | 5.4 / 34.1 / 34.1 · 0 · 0 | 18.9 / 58.3 / 58.3 · 0 · 0 |
| D_mixed_actions | 5.0 / 44.5 / 44.5 · 0 · 0 | 12.2 / 39.7 / 39.7 · 0 · 0 | 5.8 / 34.2 / 34.2 · 0 · 0 | 18.0 / 52.4 / 52.4 · 0 · 0 |
| E_grouped | 9.2 / 72.8 / 72.8 · 0 · 0 | 13.4 / 27.1 / 27.1 · 0 · 0 | 7.7 / 36.3 / 36.3 · 0 · 0 | 22.3 / 134.7 / 134.7 · 1 · 0 |
| F_separated | 7.6 / 60.1 / 60.1 · 0 · 0 | 13.8 / 43.3 / 43.3 · 0 · 0 | 7.1 / 30.1 / 30.1 · 0 · 0 | 20.0 / 50.3 / 50.3 · 0 · 0 |
| G_dense_zombies | 13.3 / 191.7 / 191.7 · 2 · 0 | 18.4 / 38.0 / 38.0 · 1 · 0 | 11.6 / 40.7 / 40.7 · 0 · 0 | 31.2 / 69.8 / 69.8 · 0 · 0 |
| H_npc_heavy | 31.5 / 166.4 / 166.4 · 1 · 0 | 42.6 / 267.3 / 267.3 · 2 · 0 | 30.6 / 248.0 / 248.0 · 2 · 0 | 172.6 / 444.4 / 444.4 · 2 · 0 |
| I_mixed_scene | 40.9 / 222.9 / 222.9 · 1 · 0 | 38.0 / 109.9 / 109.9 · 1 · 0 | 32.5 / 99.4 / 99.4 · 0 · 0 | 63.6 / 139.2 / 139.2 · 0 · 0 |
| J_town | 16.1 / 52.5 / 52.5 · 0 · 0 | 26.2 / 73.3 / 73.3 · 0 · 0 | 20.0 / 57.2 / 57.2 · 0 · 0 | 33.3 / 83.1 / 83.1 · 0 · 0 |

- **Slips: 0 in all 40 long cells.**
- **Worst turns:**
  - per-turn model: 267 ms (H_npc_heavy, 4 players, 1 h/day)
  - per-tick model: 444 ms (H_npc_heavy, 4 players, 1 h/day)
  - both inside the 1,000 ms budget per action turn
- **Worst tick lateness:** 166.5 ms (per-turn) and 173.8 ms (per-tick), both in H_npc_heavy, both inside the 250 ms catch-up window. That is less than 2× headroom: an NPC-heavy scene with roughly 1.5× the cost would start slipping.
- **4 players against 1 player at 1 h/day (per-turn):**
  - +3.5–7 ms mean in monster-free and monster scenes; H_npc_heavy +11 ms, J_town +10 ms
  - most of it is world-only body upkeep for the extra players (§4.2)
  - the means for E/F/G/I with 4 players are close to or below the 1-player means, because the host's world diverges (monster spawns on map shifts, e.g. E 100→117 with 1 player)
- **4 players at 24 h/day against 1 h/day (per-turn):**
  - the difference is the world-only work: about 5–7 ms per action turn at 1 h/day
  - the action-paced work is the same
- **Per-tick against per-turn (4 players, 1 h/day):**
  - higher mean in every scene with creatures: 1.4–1.7× for monster scenes, 4× for H_npc_heavy
  - consistent with §5

### 4.6 Flag-off comparison with P1-0/P1-1

P1-0 harness on this branch with every co-op option off, one run of 600 turns:

| Fixture | P1-0 mean of 3 runs (ms/turn) | P1-1 interleaved (ms/turn) | P1-2 flag off, one run (ms/turn) |
|---|---|---|---|
| empty_field | 0.21 | 0.31 | 0.24 |
| cars_20 | 0.29 | 0.38 | 0.29 |
| town_generated | 3.54 | 3.70 | 3.67 |
| fires_300 | 4.10 | 4.48 | 4.96 |
| zombies_200 | 6.17 | 6.66 | 7.04 |
| combined | 8.92 | 10.07 | 7.64 |
| npcs_20 | 11.91 | 13.14 | 13.61 |

- Mixed signs, and every difference is within the range already seen on this VM between sessions.
- P1-1 recorded the same fixture between 6.7 and 8.4 ms with identical code.
- fires_300 is +11% against P1-1, but its cost is `build_map_cache`/`process_fields`, which P1-2 doesn't touch.
- The only flag-off code on a hot path is one lookup in an empty `unordered_map` per NPC per turn.
- **Not proven by an interleaved A/B in P1-2. Estimated: no measurable overhead.**

## 5. Per-tick monster/NPC experiment

### 5.1 CPU (measured, 4 players, 1 h/day)

| Scene | Per-turn model: creature work per turn | Per-tick model: creature work per turn | Factor |
|---|---|---|---|
| G_dense_zombies (200 zombies) | `monmove` 7.9 ms | `coop_creature_tick` 17.5 + upkeep 1.2 ms | 2.4× |
| H_npc_heavy (20 NPCs) | `monmove` 27.2 ms | `coop_creature_tick` 132.8 + upkeep 2.3 ms | 5.0× |

- Across the matrix, the turn mean is 1.5–2× higher for monster scenes and about 4.5× higher for H_npc_heavy.
- **Cause (verified in code):**
  - waiting creatures don't spend a fixed cost: `Character::pause()` does `set_moves( 0 )`, and many `monster::move()` early exits do `moves = 0`
  - per turn, a waiting creature therefore plans once and discards the turn's moves
  - per tick, it gets 1/T of its moves on each tick, plans again, and discards again, so it plans up to T = 10 times per turn
  - NPC planning is expensive, hence the larger factor

### 5.2 Overruns and spikes (measured)

- **Per-tick model:**
  - 14 ticks over the 100 ms tick budget (none in the per-turn model)
  - worst turn 296 ms against 226 ms
  - lower lateness (worst 77 ms against 124 ms) because work is spread
- **Neither model slipped.**

### 5.3 Ordering, behaviour and determinism (measured)

- **Ordering:**
  - Per-turn: all players act during the player phase, then all creatures act in `monmove()`.
  - Per-tick: players and creatures interleave every tick (players first in each tick).
  - Creatures can therefore react within the same turn.
- **Speed:** `coop_per_tick_creatures_keep_monster_speed` checks that 20 zombies close in at the same rate in both models (within 1 tile over 5 turns). Moves per game turn are preserved.
- **Determinism** (`[coop_determinism]`: fake time, 4 players, 100 zombies, 10 NPCs, 300 turns, state digest every 50 turns, two runs per model):

| Model | Run 1 = run 2? | Digest t300 | Monsters alive / killed | Monster HP total | Mean distance to nearest player | Scenery NPCs alive (of 10) |
|---|---|---|---|---|---|---|
| per-turn | **identical at all 6 digests** | `f043e00fc1bb83e6` | 64 / 36 | 2,476 | 39.2 | 4 |
| per-tick | **identical at all 6 digests** | `42a72308bd57bcff` | 57 / 43 | 1,368 | 31.7 | 6 |

- Each model is deterministic for a fixed seed.
- The models diverge from the first digest (t50) and lead to measurably different outcomes:
  - 19% more kills
  - 45% less remaining monster HP
  - monsters closer to the players
  - two more NPCs survive
- This is a **gameplay change**, not just a performance change: creatures act and react with tick granularity.

### 5.4 Recommendation

- **Keep the original per-turn model** (as the task specifies when behaviour changes are not acceptable). The experiment stays in the code behind `COOP_PER_TICK_CREATURES = false`, so it can be measured again.
- If per-tick creatures are wanted later (for smoother remote rendering), two changes would be needed first, each a separate, approved step:
  - make "wait" cost the per-tick share instead of zeroing moves, or skip planning until a creature has enough moves for its cheapest action; that removes the T× re-planning
  - decide whether within-turn reaction is acceptable gameplay

## 6. Action time and world time (Q7 analysis)

**Does P1-1 support the separation?**
- **Structurally, yes.**
  - P1-1's `world_clock` maps game ticks to real due times at one scale.
  - Separation needs two rates: action ticks at 1:1 real, and world time at S.
- **Mechanically,** the scheduler is untouched: it is configured with `real_hours_per_day = 24`, so action pace stays 1:1. After each action turn, S − 1 extra world-only turns advance the calendar and the world-paced systems.

**What P1-2 did:**
- It used this split **in the benchmark only** (`world_only_turn()` in `tests/coop_bench_test.cpp`). Game code is unchanged for it.
- The world-paced set used, which is **provisional and not reviewed**:
  - the calendar
  - timed events
  - item wakeups
  - weather
  - body and temperature upkeep for the avatar and players (NPC body upkeep for NPCs)
  - item processing
  - horde movement
  - daily mongroup processing
- Action-paced (runs once per action turn): monster and NPC actions, player actions, fields, vehicles, scent, vision caches, sounds.

**What is open:**
1. **The classification.**
   - Fires burning, plants and crops, rotting food, healing, hunger, thirst and fatigue tick with world time in this set. Body upkeep is world-paced, so hunger and fatigue accrue S× per real second.
   - Fields such as fire spread and smoke are action-paced.
   - Each system needs a deliberate decision: game balance, not engineering.
   - The measured world-only cost (≤ 12 ms per action turn at 1 h/day, 4 players) is only valid for this set. Adding monster or field processing would multiply it.
2. **`calendar::once_every()`.** It is modulo-based. Code that advances the calendar by more than one turn per call would skip checks. P1-2 advances one turn at a time (S − 1 calls), which keeps it correct but costs one call per world turn. Batching world-only turns would need `once_every` replaced by "did a boundary pass between `from` and `to`". `update_body( from, to )` already works that way.
3. **Mixed-pace interactions.** A monster that is action-paced and a fire that is world-paced, for example, need rules once real classification exists.
4. **Integration.** Moving `world_only_turn()` into the game, behind the scheduler, is a separate, approved change.

## 7. Tests and regression

**Targeted tests (normal suite):**
- all 9 co-op test cases pass (1,296 assertions):
  - `[coop_clock]` × 7 (P1-1)
  - `coop_players_are_driven_by_intents_not_npc_ai`
  - `coop_per_tick_creatures_keep_monster_speed`
- hidden benchmarks: `[coop_bench]`, `[coop_bench_clock]`, `[coop_bench_mp]`, `[coop_determinism]`

**Full upstream suite (final gate, sequential, all co-op options off):**

| Run | Test cases | Failed | Failing tests |
|---|---|---|---|
| Stock upstream (P1-0 gate) | — | 6 | `crafting_skill_gain`, `proficiency_gain_short_crafts`, `memorials`, `available_reloadables`, `monster_speed_description`, `achievements_tracker` |
| P1-1 gate | — | 4 | `memorials`, `available_reloadables`, `monster_speed_description`, `achievements_tracker` |
| P1-2, first run (`942fd09`) | 2,279 | 5 | the 4 above **plus `character_should_lose_moves_when_opening_or_closing_doors_or_windows`** |
| **P1-2, final run (`a4dabd3`)** | **2,279** | **4** | `memorials`, `available_reloadables`, `monster_speed_description`, `achievements_tracker` (2,275 passed; 34,168,141 of 34,168,148 assertions) |

- **The extra failure in the first run was caused by this branch, and it is fixed.**
  - The new `coop_per_tick_creatures_keep_monster_speed` test left 20 zombies, `SAFE_MODE_STOP` and a cached visible-monster list behind.
  - The later gates test's `avatar_action::move()` then refused to move ("Spotted 20 zombies … safe mode is on").
  - Reproduced by running `[coop_players]` before the gates test; the gates test passes alone.
  - Fix: the test fixture now clears creatures, restores safe mode and refreshes monster info.
- The 4 remaining failures fail on stock upstream too, depend on test order and the random seed, and pass alone. The two crafting tests from the stock list did not fail in these runs (each full run uses a different random seed). None of them is hidden or suppressed.
- Duration: 23 min 42 s. The suite ran alone.

## 8. Separating players, and blockers for multiple active map areas

### 8.1 What P1-2 measured (within the one shared bubble)

- Scene **F_separated** puts players 2–4 about 35 tiles from the avatar, towards the bubble corners. Scene **E_grouped** keeps them within 2 tiles. The scenes are otherwise identical: 100 zombies, mixed actions.
- The cost comparison is in §4.2.
- **The bubble is not moved or leashed in P1-2.** It stays centred on the avatar, exactly as in vanilla. Scripted players stay inside it by construction (35 tiles from a 132-tile bubble centre).
- **No host-centred leash was introduced.** The group-centred prototype bubble (decision Q4) is **not** implemented in P1-2. It needs a change to `game::update_map()` and is listed as a next step (§9.4).

### 8.2 Systems that still assume one central avatar or one bubble

These are verified in code at upstream `5ade8a3` plus this branch. The counts are grep counts, so they show size, not a per-site classification.

| Assumption | Where | Effect on multiple players or areas |
|---|---|---|
| One bubble, positioned by the avatar | `game::update_map( Character &p )` (`game.cpp:10264`), called with `u` from `do_turn()`/`walk_move` | The bubble follows player 1 only. Other players are simulated only while inside it. If a player-2 character leaves it, the character is unloaded with the submap (the normal NPC unload path), so it stops existing in the simulation. |
| Global `map` / `reality_bubble()` | 1,601 `get_map()` uses in 160 files; 74 `reality_bubble()` uses in 23 files | Every system reads "the" map. Independent areas need either several `map` instances with a selector passed explicitly, or one map that can hold several disjoint loaded regions. Both touch most of these call sites. |
| Single avatar | 1,335 `get_avatar()`/`get_player_character()` uses in 166 files; 397 `is_avatar()`/`is_player()` in 78 files | Unchanged from Phase 0. Each call site needs classifying (acting character / viewer / "the player" in AI). |
| Monster targeting | `monster::plan()` (`monmove.cpp:566–625`): the avatar is checked first as a special case (lock-on, "see the player"), then NPCs by monster-faction attitude | npc-backed player characters are targeted through the generic NPC path. It works, but the avatar gets special treatment the others don't: lock-on and the friendliness rules noted in the co-op audit. |
| Vision and lighting cache | `m.build_map_cache( levz )` with `levz` = the bubble's z-level (`do_turn.cpp:1031–1036`) | Built for one z-level. Players on other floors or underground (other z) get no fresh cache from this call. |
| Scent | `scent.set( u.pos … )`, `scent.update( u.pos … )` (`do_turn.cpp:993–999`) | Only the avatar leaves scent. Monsters cannot track other players by smell. |
| Sound markers, safe-mode and monster info | `sounds::process_sound_markers( &u )`, `mon_info_update()` (avatar-based) | Per-viewer state exists only for the avatar. |
| Weather effects, morale and body temperature in `do_turn()` | `handle_weather_effects`, `u.update_bodytemp()` etc. | Called for the avatar. P1-2 calls the body and temperature upkeep for registered player characters itself (`coop_players::turn_upkeep`). Weather effects such as getting wet from rain are still avatar-only. |
| Monster despawn | `game::despawn_nonlocal_monsters()` (`game.cpp:10431`) | "Non-local" means outside the one bubble. |
| Overmap NPC movement | `overmap_npc_move()` uses `get_npcs_near_player( 600 )` around the avatar | Distant activity is simulated relative to one position. |
| `calendar::once_every()` | `( turn − turn_zero ) % frequency == 0` (`calendar.cpp:756`) | Not an area problem, but it blocks the world-time split (§6): any calendar advance of more than one turn per call skips or mis-times `once_every` checks. |
| Saves | Player 1 is `avatar`, saved separately. Others are NPCs in the world's NPC files (the reference co-op project did the same with a sidecar keyed by name). | Player characters need stable per-player identity in saves (Phase 0 risk 9). Not addressed in P1-2. |

### 8.3 What independent active areas would need (assessment, not implemented)

1. **An area abstraction:** several loaded regions, each with its own submaps, creature list, caches and processing loop. Each player is assigned to one area. Areas merge when players come close and split when they separate.
2. **An explicit map or area argument** instead of `get_map()` in the simulation systems: monster AI, fields, items, vehicles, sounds, scent, vision. This is the large mechanical refactor; about 1,600 call sites, many in UI that only needs the viewer's area.
3. **Per-player observer state:** vision cache, map memory, messages, sound markers, safe mode.
4. **Cross-area rules:** sound and hordes travelling between areas, vehicles and NPCs crossing boundaries, a player walking from one area into another, and saving and unloading several areas.
5. **Cost:**
   - P1-2's numbers give the per-player marginal cost inside one area (§4).
   - The per-area cost (a second loaded bubble with its own monsters) is **not measured yet**. That is P1-8's spike, which instantiates a second `map` headless and measures RSS and tick cost.
   - With at most 4 players, at most 4 areas would be active.

### 8.4 Blockers, ranked

1. The global single `map` and `update_map()` centred on one character. This is fundamental, and the multiple-area design depends on it.
2. Avatar-special logic in monster targeting, vision, scent and sounds. This is a correctness issue for every additional player, even inside one bubble.
3. Saves and identity for non-avatar player characters.
4. `once_every()` semantics, if the world-time split advances the calendar in jumps (§6).

## 9. Limits, findings and next steps

### 9.1 What these numbers do not show

- **Network, serialisation, snapshot and delta costs:** P1-3+.
- **Real remote input:** latency, jitter, input bursts.
- **UI:** P1-2 is headless. Rendering and per-player views are not measured.
- **Saving and loading** multiple player characters (§8.2).
- **Real player behaviour:** crafting, long activities, vehicles, z-level changes, players leaving the bubble.
- **Multiple areas:** with independent areas, cost would grow per area, not per player. Not measured (P1-8 spike).

### 9.2 Semantic gaps of the npc-backed representation (verified in code, not fixed)

- Monster targeting special-cases the avatar (`monster::plan()`, lock-on), so players 2–4 are targeted through the generic NPC path.
- Avatar-only systems: scent, sound markers, safe mode, monster info, weather effects (getting wet), vision cache z-level.
- Attitude and faction come from the NPC: other NPCs and factions treat players 2–4 as NPCs of `your_followers`.
- Saves: players 2–4 are saved as world NPCs, with no stable per-player identity.

### 9.3 Finding: a 30-second stall from upstream error logging

- An early version of the benchmark placed cars on top of zombies.
- A `debugmsg` (D_ERROR) inside `monmove` triggered upstream backtrace symbolisation via `addr2line`, which stalled the game for about 30 s.
- The benchmark now places cars first on clear sites (`car_site_clear`).
- For a real-time host, any `debugmsg` on a hot path can freeze the world for everyone. Worth tracking: an option to defer or skip symbolisation in co-op sessions (not changed in P1-2).

### 9.4 Next steps (each needs approval; not started)

- Group-centred prototype bubble (Q4): change `game::update_map()` to centre on the group. Not done in P1-2.
- Classify world-paced and action-paced systems (Q7) and move the world-only turn into the game.
- P1-3 (not started, as instructed).
