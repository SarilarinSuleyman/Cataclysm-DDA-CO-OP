# P1-1: Clock-driven scheduler (single-player)

- **Status:** implemented on local branch `proto/p1-1-clock-scheduler`, cut from the approved `proto/p1-0-measurement-harness`. **Not pushed** (pending the owner's permission) and **not merged**. Awaiting the owner's review.
- **Design:** `04_world_time_scale_and_p1-1_design.md` §2. This document reports what was built and measured.

## 1. What was built

### Scheduler (`src/coop_clock.{h,cpp}`)

- `world_clock` maps real time to game ticks:
  - S = 86,400 / (real seconds per in-game day).
  - It has a separate unbounded fast-forward layer.
  - Due times are computed from an anchor, so no rounding drift accumulates.
  - It is the only code that knows S.
- `run_player_phase()` replaces the vanilla "wait for keypress" loop when the option is on. It runs the turn's T ticks in real time. Each tick it:
  - grants the player character its share of the turn's moves, with integer shares that sum exactly to the turn's speed
  - caps any positive balance at one turn of moves
  - lets debt carry over
  - runs the player's actions or activity while moves are positive
- **Catch-up and slip:**
  - Late ticks run back-to-back.
  - Beyond 250 ms of lateness the clock re-anchors, which is counted as a slip.
  - A blocking call longer than 250 ms (a menu) re-anchors without catch-up. This is the single-player rule that menus pause the world.
- **Solo fast-forward** (decision Q2): sleep and activities run unbounded when `COOP_SOLO_FAST_FORWARD` is on, matching vanilla single-player.
- **Statistics:** ticks, late ticks over 1 ms and over 10 ms, worst lateness, slips and slip time, pauses, moves granted and capped.
- **Injectable for tests:** an injectable time source, so tests never wait, and an intent provider, so tests and benchmarks can drive the player without a keyboard.

### Hooks in upstream files (all inactive while `COOP_CLOCK_SCHEDULER` is off)

| File | Change |
|---|---|
| `src/do_turn.cpp` (+60/−1) | The `if( !u.has_effect( effect_sleep ) … )` input block becomes `else if`, after a new clock branch. The clock branch's keyboard action mirrors one iteration of the vanilla loop (falling, cleanup, sounds, redraw, `handle_action()`), followed by the same per-turn activity distraction checks. After `u.process_turn()`, clock mode hands the added moves to the scheduler to spread over the next turn. Monsters, NPCs, fields, weather, items, vehicles, body and timed events are untouched. |
| `src/handle_action.cpp` (+36/−2) | `get_player_input()` waits for a key at most until the scheduler's deadline, then returns `TIMEOUT`. In clock mode `ACTION_TIMEOUT` costs no moves; vanilla treats it as "pause". |
| `src/options.cpp` (+25) | Four debug-page options: `COOP_CLOCK_SCHEDULER` (default **off**), `COOP_REAL_HOURS_PER_DAY` (default **24** = 1:1 baseline, range 1–24), `COOP_TICKS_PER_TURN` (default 10, range 1–20), `COOP_SOLO_FAST_FORWARD` (default on). |

New files:
- `src/coop_clock.h`, `src/coop_clock.cpp`
- `tests/coop_clock_test.cpp` (7 test cases, tag `[coop_clock]`, part of the normal suite, fake time, runs in about 1 s)
- additions to `tests/coop_bench_test.cpp` (hidden `[coop_bench_clock]` real-time benchmark)
- `tools/coop/clock_summary.py`
- docs `04_…` and this file

No JSON, data or mod content was changed.

## 2. How the clock, ticks, action points and systems interact

1. **Real time** goes into the `world_clock`, using S and the fast-forward layer F. Tick n is due at anchor + n / (S·T).
2. **Each tick** (1/T game second): the player character gets a share of `speed` moves, and acts if its moves are above 0. It can go into debt; positive moves are capped at one turn.
3. **Every T ticks** (1 game second = 1 turn): the rest of `do_turn()` runs unchanged. That covers monsters, NPCs, fields, items, weather, body/needs, vehicles and timed events, and `calendar::turn += 1`.

S changes only how much real time a game turn takes. Every system still advances per game turn or game duration, so they all scale together, and no per-system change is needed for configurable day length.

## 3. Tests

### Targeted tests during development (`[coop_clock]`, fake time)

| Test | Checks |
|---|---|
| `coop_clock_move_shares_sum_exactly` | Shares sum exactly to the total for T ∈ {1, 3, 5, 10, 20}, including negative totals. |
| `coop_clock_scale_from_day_length` | 24 h/day gives S = 1, 5 h gives S = 4.8, 1 h gives S = 24. A full in-game day takes exactly 5 real hours at S = 4.8. Fast-forward makes every tick due at once. |
| `coop_clock_paces_turns_by_day_length` | For 24, 5 and 1 h/day: 60 turns take 60/S real seconds; one 100-move action per turn; no late ticks and no slips. |
| `coop_clock_action_point_economy` | An idle player cannot bank beyond one turn. A 250-move action recurs every 2.5 s at 1:1 (debt carries over). Moves granted per turn equal speed exactly. |
| `coop_clock_overruns_and_pauses` | A 150 ms overrun is caught up with no slip. A 2 s overrun causes 1 slip. A 5 s blocking "menu" causes a pause with no catch-up and no lateness. |
| `coop_clock_solo_fast_forward_while_asleep` | Solo rule on: 30 asleep turns take no real time. Rule off: they take 29.9 s at 1:1. |
| `coop_clock_do_turn_walk_matches_game_time` | Full `game::do_turn()` in clock mode with a scripted walker. 40 steps took 45 game turns, against 46.4 expected from their measured action-point cost (4,640 moves at speed 100; each step on this map costs 116 moves). Game time and real time advance together. |

All 7 pass (1,081 assertions).

### Full upstream suite (regression gate, run sequentially, flag off)

- Run on commit `017fc59`, which has identical game code apart from the later one-option `enabled()` trim: **2,277 test cases; 2,273 passed, 4 failed**, in 23 min 16 s.
- The 4 failures are `memorials`, `available_reloadables`, `monster_speed_description` and `achievements_tracker`. **All 4 fail on the stock upstream binary as well** (P1-0 regression gate). They depend on test order and pass on their own. All 7 new tests pass.
- **No regressions.**
- After the final `enabled()` trim, only the 7 `[coop_clock]` tests and a clock benchmark smoke run were repeated, not the full suite.
- **Cost of the full suite:** about 23–25 minutes on this 4-vCPU container, single process. Peak memory can exceed 8 GB (P1-0 F4), so it must not run alongside another full suite. Feasible as a per-prototype acceptance gate; too slow to run after every edit.
- **Problems found and fixed during the gate:**
  1. My first version of the walk test left the avatar 40 tiles from its start. A later upstream test (`Ranged_coverage_vs_bullet`) then shot the avatar and segfaulted. Fixed: the walker alternates direction and ends where it started.
  2. The benchmark walker bumped into an NPC, which opens a blocking talk/swap menu, an assertion failure in test mode. Fixed by not stepping into NPCs. The underlying menu is a P1-3 finding (§6).

## 4. Benchmarks

Environment: same container as P1-0 (4 vCPU, `-O2 -g1`, curses), `--rng-seed 20261128`, all runs sequential.

### 4.1 Flag off: does P1-1 slow vanilla down?

The P1-0 and P1-1 code for the three changed game files was compiled with identical flags and linked into otherwise identical test binaries. The two were run alternately, three times each, 600 turns per fixture:

| Fixture | P1-0 mean (ms/turn) | P1-1 mean (ms/turn) | Difference |
|---|---|---|---|
| empty_field | 0.24 | 0.31 | +0.07 ms (run-to-run CV 10–26%) |
| cars_20 | 0.34 | 0.38 | +0.04 ms (CV 10–18%) |
| town_generated | 3.48 | 3.70 | +6% (CV 7–8%) |
| fires_300 | 4.33 | 4.48 | +3.5% |
| zombies_200 | 6.75 | 6.66 | −1.3% |
| combined | 9.31 | 10.07 | +8% (about 1.3 σ) |
| npcs_20 | 13.36 | 13.14 | −1.6% |

- Mixed signs, with every difference within run-to-run noise. **No consistent overhead.**
- With the flag off, the only added work per turn is two option lookups (`enabled()`).
- An earlier, non-interleaved flag-off run measured zombies at 8.4 ms with the same code. That shows how much this shared VM varies over time, and why interleaved A/B runs are needed for comparisons.

### 4.2 Flag on: clock matrix (30 real seconds per fixture; 600 s for the drift run)

- **Profiles:**
  - `walk`: the player steps east/west whenever it has moves.
  - `idle`: the player never acts.
- **Budget** = one game turn in real time = 1/S (1,000 ms at S = 1, 208 ms at S = 4.8, 41.7 ms at S = 24).
- **Column meanings:**
  - *over budget*: game turns whose compute (excluding waiting) exceeded the budget.
  - *late*: ticks that started more than 1 ms / 10 ms after their due time.
  - *slips*: times the scheduler gave up catching up (lateness over 250 ms).

| h/day | S | T | profile | fixture | turns | achieved S | drift % | compute p50 ms | p99 ms | max ms | budget ms | over budget | ticks | late >1 ms | late >10 ms | worst late ms | slips | slip ms |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 24 | 1 | 10 | walk | empty_field | 31 | 0.971 | -2.93 | 5.01 | 12.83 | 12.8 | 1000.0 | 0 (0.0%) | 310 | 3 | 0 | 2.2 | 0 | 0 |
| 24 | 1 | 10 | walk | zombies_200 | 31 | 1.003 | +0.28 | 9.88 | 83.09 | 83.1 | 1000.0 | 0 (0.0%) | 310 | 6 | 0 | 2.8 | 0 | 0 |
| 24 | 1 | 10 | walk | npcs_20 | 31 | 1.003 | +0.27 | 22.48 | 203.58 | 203.6 | 1000.0 | 0 (0.0%) | 310 | 4 | 2 | 102.7 | 0 | 0 |
| 24 | 1 | 10 | walk | fires_300 | 31 | 1.003 | +0.30 | 7.24 | 11.49 | 11.5 | 1000.0 | 0 (0.0%) | 310 | 5 | 0 | 6.7 | 0 | 0 |
| 24 | 1 | 10 | walk | cars_20 | 31 | 1.003 | +0.30 | 7.13 | 12.14 | 12.1 | 1000.0 | 0 (0.0%) | 310 | 8 | 0 | 7.6 | 0 | 0 |
| 24 | 1 | 10 | walk | combined | 31 | 1.002 | +0.25 | 29.60 | 77.37 | 77.4 | 1000.0 | 0 (0.0%) | 310 | 2 | 0 | 2.1 | 0 | 0 |
| 24 | 1 | 10 | walk | town_generated | 31 | 1.003 | +0.29 | 9.44 | 42.34 | 42.3 | 1000.0 | 0 (0.0%) | 310 | 3 | 0 | 9.2 | 0 | 0 |
| 5 | 4.8 | 10 | walk | empty_field | 145 | 4.770 | -0.62 | 4.15 | 14.82 | 16.8 | 208.3 | 0 (0.0%) | 1450 | 16 | 0 | 5.9 | 0 | 0 |
| 5 | 4.8 | 10 | walk | zombies_200 | 145 | 4.802 | +0.05 | 8.07 | 28.67 | 69.2 | 208.3 | 0 (0.0%) | 1450 | 13 | 2 | 29.0 | 0 | 0 |
| 5 | 4.8 | 10 | walk | npcs_20 | 144 | 4.800 | -0.01 | 21.18 | 40.29 | 190.0 | 208.3 | 0 (0.0%) | 1440 | 78 | 20 | 167.5 | 0 | 0 |
| 5 | 4.8 | 10 | walk | fires_300 | 145 | 4.802 | +0.05 | 6.20 | 14.71 | 23.0 | 208.3 | 0 (0.0%) | 1450 | 10 | 0 | 9.4 | 0 | 0 |
| 5 | 4.8 | 10 | walk | cars_20 | 145 | 4.803 | +0.06 | 6.95 | 14.06 | 17.8 | 208.3 | 0 (0.0%) | 1450 | 6 | 0 | 9.0 | 0 | 0 |
| 5 | 4.8 | 10 | walk | combined | 144 | 4.798 | -0.03 | 28.74 | 97.59 | 208.7 | 208.3 | 1 (0.7%) | 1440 | 173 | 84 | 90.6 | 0 | 0 |
| 5 | 4.8 | 10 | walk | town_generated | 145 | 4.803 | +0.06 | 9.62 | 78.86 | 79.2 | 208.3 | 0 (0.0%) | 1450 | 33 | 16 | 58.1 | 0 | 0 |
| 1 | 24 | 10 | walk | empty_field | 720 | 23.965 | -0.15 | 4.11 | 9.17 | 12.9 | 41.7 | 0 (0.0%) | 7200 | 252 | 2 | 14.8 | 0 | 0 |
| 1 | 24 | 10 | walk | zombies_200 | 720 | 23.998 | -0.01 | 6.58 | 14.92 | 64.3 | 41.7 | 2 (0.3%) | 7200 | 666 | 29 | 43.3 | 0 | 0 |
| 1 | 24 | 10 | walk | npcs_20 | 720 | 23.982 | -0.08 | 17.98 | 36.78 | 183.8 | 41.7 | 1 (0.1%) | 7200 | 2774 | 1269 | 177.8 | 0 | 0 |
| 1 | 24 | 10 | walk | fires_300 | 720 | 23.996 | -0.02 | 6.26 | 10.95 | 20.1 | 41.7 | 0 (0.0%) | 7200 | 748 | 5 | 16.1 | 0 | 0 |
| 1 | 24 | 10 | walk | cars_20 | 720 | 23.997 | -0.01 | 6.35 | 13.08 | 22.8 | 41.7 | 0 (0.0%) | 7200 | 746 | 6 | 18.5 | 0 | 0 |
| 1 | 24 | 10 | walk | combined | 720 | 23.994 | -0.03 | 10.11 | 42.17 | 85.5 | 41.7 | 8 (1.1%) | 7200 | 1642 | 455 | 71.8 | 0 | 0 |
| 1 | 24 | 10 | walk | town_generated | 721 | 24.000 | +0.00 | 4.43 | 37.57 | 70.8 | 41.7 | 7 (1.0%) | 7210 | 628 | 211 | 105.1 | 0 | 0 |
| 1 | 24 | 1 | walk | empty_field | 721 | 23.997 | -0.01 | 3.66 | 7.42 | 20.2 | 41.7 | 0 (0.0%) | 721 | 7 | 0 | 6.3 | 0 | 0 |
| 1 | 24 | 1 | walk | zombies_200 | 721 | 24.029 | +0.12 | 5.36 | 13.62 | 70.0 | 41.7 | 1 (0.1%) | 721 | 3 | 1 | 28.6 | 0 | 0 |
| 1 | 24 | 1 | walk | npcs_20 | 721 | 24.023 | +0.09 | 14.79 | 32.77 | 181.5 | 41.7 | 2 (0.3%) | 721 | 9 | 8 | 135.9 | 0 | 0 |
| 1 | 24 | 1 | walk | fires_300 | 721 | 24.025 | +0.10 | 6.18 | 10.34 | 26.0 | 41.7 | 0 (0.0%) | 721 | 4 | 0 | 5.0 | 0 | 0 |
| 1 | 24 | 1 | walk | cars_20 | 721 | 24.025 | +0.10 | 6.50 | 12.04 | 20.9 | 41.7 | 0 (0.0%) | 721 | 9 | 0 | 4.8 | 0 | 0 |
| 1 | 24 | 1 | walk | combined | 721 | 24.026 | +0.11 | 8.98 | 47.88 | 98.2 | 41.7 | 9 (1.2%) | 721 | 16 | 12 | 64.2 | 0 | 0 |
| 1 | 24 | 1 | walk | town_generated | 721 | 24.028 | +0.12 | 5.08 | 23.63 | 121.1 | 41.7 | 2 (0.3%) | 721 | 4 | 3 | 79.8 | 0 | 0 |
| 1 | 24 | 5 | walk | empty_field | 721 | 23.970 | -0.13 | 4.17 | 8.88 | 16.2 | 41.7 | 0 (0.0%) | 3605 | 16 | 0 | 7.8 | 0 | 0 |
| 1 | 24 | 5 | walk | zombies_200 | 721 | 24.001 | +0.00 | 8.64 | 18.29 | 31.9 | 41.7 | 0 (0.0%) | 3605 | 337 | 9 | 23.4 | 0 | 0 |
| 1 | 24 | 5 | walk | npcs_20 | 720 | 23.994 | -0.03 | 18.36 | 36.28 | 175.2 | 41.7 | 2 (0.3%) | 3600 | 1251 | 504 | 166.6 | 0 | 0 |
| 1 | 24 | 5 | walk | fires_300 | 721 | 24.002 | +0.01 | 7.08 | 13.00 | 24.8 | 41.7 | 0 (0.0%) | 3605 | 147 | 4 | 16.6 | 0 | 0 |
| 1 | 24 | 5 | walk | cars_20 | 721 | 23.999 | -0.01 | 6.62 | 12.41 | 14.5 | 41.7 | 0 (0.0%) | 3605 | 172 | 2 | 11.8 | 0 | 0 |
| 1 | 24 | 5 | walk | combined | 721 | 24.000 | +0.00 | 9.36 | 41.51 | 89.2 | 41.7 | 6 (0.8%) | 3605 | 585 | 198 | 81.9 | 0 | 0 |
| 1 | 24 | 5 | walk | town_generated | 721 | 24.002 | +0.01 | 5.20 | 35.22 | 62.7 | 41.7 | 4 (0.6%) | 3605 | 243 | 65 | 56.3 | 0 | 0 |
| 1 | 24 | 20 | walk | empty_field | 720 | 23.964 | -0.15 | 4.32 | 9.71 | 64.6 | 41.7 | 1 (0.1%) | 14400 | 1047 | 52 | 60.6 | 0 | 0 |
| 1 | 24 | 20 | walk | zombies_200 | 720 | 23.997 | -0.01 | 8.91 | 20.41 | 108.1 | 41.7 | 3 (0.4%) | 14400 | 2709 | 372 | 104.4 | 0 | 0 |
| 1 | 24 | 20 | walk | npcs_20 | 720 | 23.988 | -0.05 | 16.74 | 39.40 | 161.8 | 41.7 | 4 (0.6%) | 14400 | 5540 | 2505 | 156.2 | 0 | 0 |
| 1 | 24 | 20 | walk | fires_300 | 720 | 23.998 | -0.01 | 5.99 | 11.75 | 18.2 | 41.7 | 0 (0.0%) | 14400 | 1699 | 9 | 15.8 | 0 | 0 |
| 1 | 24 | 20 | walk | cars_20 | 720 | 23.996 | -0.02 | 6.44 | 13.29 | 18.0 | 41.7 | 0 (0.0%) | 14400 | 1706 | 22 | 15.8 | 0 | 0 |
| 1 | 24 | 20 | walk | combined | 720 | 23.995 | -0.02 | 10.75 | 39.91 | 89.7 | 41.7 | 6 (0.8%) | 14400 | 4018 | 1483 | 77.3 | 0 | 0 |
| 1 | 24 | 20 | walk | town_generated | 720 | 23.998 | -0.01 | 5.33 | 21.96 | 132.5 | 41.7 | 1 (0.1%) | 14400 | 1793 | 278 | 116.0 | 0 | 0 |
| 1 | 24 | 10 | idle | empty_field | 721 | 23.969 | -0.13 | 0.86 | 1.45 | 8.9 | 41.7 | 0 (0.0%) | 7210 | 65 | 4 | 13.7 | 0 | 0 |
| 1 | 24 | 10 | idle | zombies_200 | 720 | 23.998 | -0.01 | 7.43 | 14.59 | 28.3 | 41.7 | 0 (0.0%) | 7200 | 999 | 23 | 24.1 | 0 | 0 |
| 1 | 24 | 10 | idle | npcs_20 | 720 | 23.992 | -0.03 | 15.19 | 33.08 | 146.0 | 41.7 | 2 (0.3%) | 7200 | 2428 | 973 | 141.6 | 0 | 0 |
| 1 | 24 | 10 | idle | fires_300 | 720 | 23.996 | -0.02 | 6.92 | 11.44 | 14.9 | 41.7 | 0 (0.0%) | 7200 | 744 | 1 | 10.9 | 0 | 0 |
| 1 | 24 | 10 | idle | cars_20 | 721 | 24.002 | +0.01 | 1.33 | 8.45 | 15.5 | 41.7 | 0 (0.0%) | 7210 | 81 | 15 | 46.9 | 0 | 0 |
| 1 | 24 | 10 | idle | combined | 720 | 24.000 | -0.00 | 10.52 | 49.34 | 65.9 | 41.7 | 11 (1.5%) | 7200 | 1670 | 658 | 83.6 | 0 | 0 |
| 1 | 24 | 10 | idle | town_generated | 720 | 24.000 | -0.00 | 4.52 | 23.83 | 61.2 | 41.7 | 2 (0.3%) | 7200 | 418 | 68 | 57.3 | 0 | 0 |
| 24 | 1 | 10 | walk | town_generated | 601 | 0.998 | -0.15 | 8.52 | 28.31 | 70.9 | 1000.0 | 0 (0.0%) | 6010 | 49 | 2 | 15.8 | 0 | 0 |

**Key results:**
- **Pacing accuracy.** Achieved S is within ±0.15% of the target in every run of 30 s or longer at S = 4.8 and S = 24. The 10-minute drift run at the 1:1 baseline gave S = 0.998 (−0.15%), within the 0.5% acceptance criterion. Short 30 s runs at S = 1 cover only 31 game turns, so whole-turn rounding (up to −2.9%) dominates them.
- **No slips in any run.** The 250 ms catch-up window always sufficed, so the world never fell behind the configured S.
- **1 h/day (S = 24) is at the edge for single-player:**
  - The heaviest fixtures exceed the 41.7 ms budget in 0.1–1.5% of turns (combined 0.8–1.5%, town 0.1–1.0%, npcs_20 0.1–0.6%).
  - The worst single turns reach 64–184 ms, 1.5–4.4× the budget.
  - Those spikes make later ticks late (worst 178 ms) until they are caught up. The world clock is unaffected, but the player sees a stutter.
- **5 h/day (S = 4.8):** one turn over budget in all runs (combined, 208.7 ms against 208.3 ms).
- **24 h/day (S = 1):** no turn over budget.
- **Why many ticks are "late" at S = 24 even when turns are within budget.** The per-turn world phase (monsters, NPCs, fields, …) runs in one block between the last tick of a turn and the first tick of the next. At S = 24, T = 10 a tick lasts 4.2 ms. A world phase costing 15–20 ms (npcs_20) therefore delays the next few ticks by a similar amount; for npcs_20, 1,269 of 7,200 ticks were over 10 ms late.
  - The lateness is absorbed within the turn, but it does put the player's actions slightly off-rhythm.
  - Spreading creature processing across ticks (Phase 0 §4.1, deferred in P1-1) is the structural fix, and it fits into the existing tick loop.
- **Ticks per turn (T) at S = 24:**
  - Compute per turn barely changes: empty_field p50 is 3.7 ms at T = 1, 4.2 at T = 5, 4.1 at T = 10 and 4.3 at T = 20. Roughly 0.03–0.04 ms per extra tick.
  - Higher T means more ticks fall behind the world phase (T = 20: 5,540 of 14,400 ticks late for npcs_20).
  - **T = 5–10 is a reasonable range.** T = 1 is smoothest by this metric, but it limits the player to acting at turn boundaries.
- **Player cost.** A walking player adds about 3 ms of compute per game turn on the empty field (walk p50 about 4.1 ms against idle 0.86 ms at S = 24). Each step involves movement, map and visibility updates.
  - This is the first per-player cost figure. At S = 24 it is about 72 ms per real second per walking player, before any multiplayer overhead.
  - P1-2 must measure it at 2 and 4 players (4 = maximum, reconciliation §I). It matters as much as monster and NPC AI.
- **Clock-mode overhead with an idle player:** empty_field 0.86 ms per turn (clock, S = 24, T = 10) against 0.24 ms (unpaced vanilla). That is about 0.6 ms per turn for 10 ticks of bookkeeping and wait/wake cycles. Small in absolute terms, but at S = 24 it amounts to about 15 ms per real second.

## 5. Not verified

- **The interactive keyboard path was not exercised by a human or an automated terminal.** This container has no display. Headless tests and benchmarks drive the player through the intent-provider interface, which replaces the keyboard; the deadline-aware input code in `get_player_input()` and `handle_action()` is compiled and reviewed but untested at runtime. **The owner should try it in-game:** turn on `COOP_CLOCK_SCHEDULER` in Options → Debug, and walk, fight, open menus and sleep at 24 h/day and at 1–5 h/day.
- **Rendering at high S** (no interpolation) and real-time input feel are unmeasured.
- **Windows and macOS** were not built or tested; all of the above is Linux only.

## 6. Findings and outstanding issues

1. **More blocking UI inside simulation actions** (adds to P1-0 F1; all for P1-3):
   - **Safe mode:** moving with a hostile in view opens a blocking "move anyway?" prompt inside `avatar_action::move()`.
   - **Bumping an NPC** opens a blocking talk/swap menu inside the move.
   - In single-player clock mode these pause the world, as menus do. In multiplayer they must not.
2. **Per-tick world entities** (monsters and NPCs accruing moves per tick) are designed for but not implemented. This is the structural fix for tick lateness at high S (§4.2), but it changes AI interleaving in `monmove()`. **It needs a separate, measured step, and the owner's approval of the behaviour change.**
3. **Owner question Q7 (from `04` §1.3), still open:** at 1–5 h/day, creature actions run 4.8–24× faster in real time (about 24 player actions per second at speed 100 and 1 h/day). Confirm this is intended.
4. **CPU budget at 1 h/day.** Single-player already overruns occasionally (§4.2). Combined with about 3 ms per turn per walking player, **4 players at S = 24 is a risk** for P1-2 to quantify.
5. Upstream's `TURN_DURATION` option is ignored in clock mode. It remains available when the scheduler is off.
6. The upstream "monster can't move to its location" consistency errors (P1-0 F3) appeared once, in the first T = 1 run (town fixture), and did not reproduce in the rerun. Still not root-caused, and not attributable to the scheduler: they also occur with the scheduler off.
