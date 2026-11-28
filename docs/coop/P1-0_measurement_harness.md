# P1-0: Measurement harness

- **Status:** implemented and validated on branch `proto/p1-0-measurement-harness` (pushed to the fork; not merged). Awaiting the owner's review before P1-1.
- **Plan reference:** `03_phase1_plan_rev2.md`, section P1-0.

## What it does

A hidden Catch2 test case, `coop_bench_do_turn` with tag `[.][coop_bench]`, drives the real `game::do_turn()` headlessly on a set of fixtures. For every game turn it records:

- **wall time** of `do_turn()` (`std::chrono::steady_clock`)
- **compute time**: the cumulative `"Game Turn"` timer delta minus input-wait time
- **per-phase cost**: the delta of every direct child of the `"Game Turn"` timer (for example `monmove`, `process_fields`, `vehmove`, `build_map_cache`, `npc_turn`, `avatar_update_body`)
- RSS and peak RSS (`/proc/self/status`; Linux only)
- world counts (monsters, NPCs, vehicles) before and after

Phase timing reuses upstream's existing `cata_timer` instrumentation (`src/perf.h`), which `do_turn()` already maintains for every phase. The harness only reads that tree between turns, so it adds **no timers and no code to the game loop**.

## Design decisions

- **Test case instead of a `--bench` game flag.** The plan allowed either. A hidden test runs headless with no terminal, reuses the test world and helpers, and adds nothing to the game binary.
- **Location:** `tests/coop_bench_test.cpp`, not `src/coop/`. This deviates from the plan's suggested path. The Makefile's source globs cover `src/*.cpp` and `tests/*.cpp` only, so `src/coop/` would need build-system changes, and P1-0 needs no game-side code. A later prototype that needs in-game sampling, such as P1-1, can move the sampler and make that build change then.
- **Avatar behaviour:** before every turn the avatar's moves are set to 0 and HP is restored, so it behaves like a player who waits every turn. It also gets the existing debug trait `DEBUG_NODMG`, which makes it immune to damage.
  - Effect: `do_turn()` never blocks on input, and a crowded fixture cannot reach a death screen. Restoring HP alone was not enough; 200 zombies killed the avatar within a single turn.
  - Monsters still choose to attack and roll attacks, so their AI cost is measured. Damage application to the avatar is skipped, so that small cost is not.
  - The cost of the avatar's own actions is **not** measured. P1-1 introduces scripted intents.
- **NPC attitude:** benchmark NPCs are set to `NPCATT_KILL` (thugs) or `NPCATT_NULL` (talkers). See finding F1.
- **Autosave** is disabled during the benchmark (`AUTOSAVE=false`) so disk I/O does not add noise. The autosave cost is not covered.
- **Determinism:**
  - Each fixture reseeds the RNG (`rng_set_engine_seed(20261128)`) before setup.
  - **Always pass `--rng-seed 20261128`** to `cata_test`. The test overmap, and so the `town_generated` city, is generated at start-up from that seed, before any fixture runs. Without it, every run gets a different town.

## Fixtures

The plan's "saved-world fixtures" are replaced by **fixtures built in code**. Test-world saves are not portable between commits, and generated fixtures need no stored data.

| Fixture | Content | Purpose |
|---|---|---|
| `empty_field` | cleared map, avatar alone | lower bound |
| `zombies_200` | 200 `mon_zombie` | monster AI and pathing load |
| `npcs_20` | 10 `thug` + 10 `test_talker` | NPC AI load |
| `fires_300` | 300 `fd_fire` on grass | field processing |
| `cars_20` | 20 parked cars | vehicle bookkeeping (parked only; no driving) |
| `combined` | 100 zombies, 10 NPCs, 100 fires, 10 cars | mixed load |
| `town_generated` | avatar at the nearest generated city (real mapgen and spawns) | the "populated city" fixture |

The plan's **mod-world** case is covered by running the same benchmark with mods, for example `--mods=magiclysm`.

## Upstream files touched

| File | Change | Effect on normal play |
|---|---|---|
| `src/perf.h` | public read-only accessor `cata_timer::top_level_timers()` | none (an inline function that the game never calls) |
| `src/do_turn.cpp` | `if( gamemode )` null guard around `gamemode->per_turn()` | one pointer check per turn; `gamemode` is always set in normal play. It is null only when `do_turn()` is driven from a test. |

New files:
- `tests/coop_bench_test.cpp`
- `tools/coop/bench_summary.py`
- this document

No JSON, data or mod content is touched.

## How to run

Run from the repository root after building the tests (`make … TESTS=1`).

1. Create the output directory:

   ```bash
   mkdir -p /tmp/coop_bench
   ```

2. Run the benchmark:

   ```bash
   COOP_BENCH_TURNS=300 COOP_BENCH_OUT=/tmp/coop_bench COOP_BENCH_RUN=r1 ./tests/cata_test --rng-seed 20261128 "[coop_bench]"
   ```

3. Run one fixture only:

   ```bash
   COOP_BENCH_OUT=/tmp/coop_bench ./tests/cata_test --rng-seed 20261128 "[coop_bench]" -c zombies_200
   ```

4. Run with mods:

   ```bash
   COOP_BENCH_OUT=/tmp/coop_bench COOP_BENCH_RUN=magic ./tests/cata_test --rng-seed 20261128 --mods=magiclysm "[coop_bench]"
   ```

5. Summarise one or more runs:

   ```bash
   python3 tools/coop/bench_summary.py /tmp/coop_bench
   ```

Environment variables:
- `COOP_BENCH_TURNS`: measured turns (default 300)
- `COOP_BENCH_WARMUP`: unmeasured warm-up turns (default 20)
- `COOP_BENCH_OUT`: CSV directory (no CSV is written if unset)
- `COOP_BENCH_RUN`: run label

## Results (2026-11-28)

**Environment:**
- Machine: cloud container, 4 vCPU, 15 GB RAM, Linux, g++ 13.3.
- Build: `make RELEASE=1` (`-O2 -g1`), curses (no tiles), `LOCALIZE=0`.
- Fork base: upstream `5ade8a3` plus this branch.
- Commands: `COOP_BENCH_TURNS=600 COOP_BENCH_WARMUP=20 ./tests/cata_test --rng-seed 20261128 "[coop_bench]"`, run 3 times with labels r1–r3, plus one run with `--mods=magiclysm`.
- Each run is one process, executed sequentially on an otherwise idle machine.

All numbers below are **single-player, one avatar who waits every turn**. They are the baseline for P1-1 and P1-2, not a multiplayer measurement.

### Turn cost, vanilla (600 measured turns per run; ms per game turn)

| Fixture | Mean of 3 runs | p50 (r1–r3) | p95 (r1–r3) | p99 (r1–r3) | Worst max | Run-to-run CV |
|---|---|---|---|---|---|---|
| empty_field | 0.21 | 0.18–0.22 | 0.26–0.30 | 0.30–0.38 | 0.94 | 7.0% |
| cars_20 | 0.29 | 0.24–0.28 | 0.38–0.52 | 0.49–0.69 | 5.96 | 9.7% |
| town_generated | 3.54 | 2.30–2.35 | 7.17–9.21 | 12.41–16.65 | 28.11 | 7.4% |
| fires_300 | 4.10 | 3.60–4.12 | 5.01–7.15 | 6.43–9.55 | 10.15 | 2.9% |
| zombies_200 | 6.17 | 6.02–6.10 | 7.04–9.42 | 9.47–14.12 | 17.64 | 1.6% |
| combined | 8.92 | 6.22–6.39 | 21.24–23.97 | 26.76–33.59 | 54.76 | 4.5% |
| npcs_20 | 11.91 | 9.65–11.68 | 18.18–20.15 | 21.67–29.55 | 71.99 | 3.8% |

- Compute time (wall time minus input wait) equals wall time to within 0.01 ms in every run, as expected, since the avatar never waits on input.
- `town_generated` (seed 20261128): 78 monsters and 15 vehicles at start.

### Where the time goes (mean ms per turn, pooled over r1–r3)

| Fixture | Top phases |
|---|---|
| empty_field | scent.update 0.13, update_bodytemp 0.03, process_turn 0.02 |
| cars_20 | process_items 0.08, build_map_cache 0.07, vehmove 0.06 |
| town_generated | monmove 1.65, build_map_cache 0.99, process_items 0.20, process_fields 0.19, mon_info_update 0.15, vehmove 0.14 |
| fires_300 | build_map_cache 2.86, process_fields 1.04 |
| zombies_200 | monmove 4.41, mon_info_update 1.08, process_sounds 0.42 |
| combined | monmove 4.60, build_map_cache 2.48, process_fields 0.58, mon_info_update 0.46 |
| npcs_20 | monmove 11.53 |

Observations (measured; the interpretation is mine):
- **NPC AI is by far the most expensive entity type:** about 0.58 ms per NPC per turn (20 NPCs → 11.5 ms of `monmove`), against about 0.022 ms per zombie (200 → 4.4 ms). Roughly 25× per entity. This matters for P1-2: remote players must not run NPC AI, and the co-op project's proxy-NPC approach skips it explicitly.
- **Light sources drive `build_map_cache`:** 300 fires → 2.9 ms per turn.
- The worst single-turn spikes (up to 72 ms for npcs_20 and 55 ms for combined) are rare. They show in max but not in p99. Their cause is not identified yet. P1-1 must report the share of ticks over budget, not only percentiles.

### Mod world: Magiclysm (1 run, same seed; ms per game turn)

| Fixture | Mean | p50 | p95 | p99 | Max |
|---|---|---|---|---|---|
| empty_field | 0.21 | 0.20 | 0.25 | 0.28 | 0.59 |
| cars_20 | 0.34 | 0.30 | 0.50 | 0.70 | 4.97 |
| fires_300 | 4.25 | 4.00 | 6.29 | 6.70 | 7.39 |
| zombies_200 | 6.05 | 5.77 | 9.41 | 10.30 | 11.59 |
| combined | 10.07 | 8.44 | 23.07 | 31.47 | 59.53 |
| npcs_20 | 19.03 | 17.22 | 35.21 | 41.15 | 49.03 |
| town_generated | 9.58 | 5.79 | 33.82 | 47.66 | 114.17 |

- The Magiclysm town is a **different town**: 126 monsters and 52 vehicles, because the mod changes generation. It is not comparable with the vanilla town.
- The NPC fixture is about 1.6× vanilla. Magiclysm NPCs may carry spells, but the cause was not investigated.
- This run logged 3 upstream errors. See finding F3.

### Memory

- Test-process RSS is about 1.15 GB after loading vanilla data and the cleared test map. It rises to about 1.43 GB once the generated town is loaded.
- This is the `cata_test` process (test data and harness included), not the game binary, and must not be read as the game's memory footprint.
- Per-fixture growth during 600 turns was under 3 MB.

### Success criteria from the plan

| Criterion (proposed in plan) | Result |
|---|---|
| Run-to-run variance of mean turn time < 10% | **Met.** CV is 1.6–9.7% across all 7 fixtures. The highest values are on sub-millisecond fixtures (cars_20 9.7%, empty_field 7.0%), where absolute differences are hundredths of a millisecond. |
| Harness-off build: no measurable overhead (< 2%) | **Met by construction; not measured by timing.** The harness adds no code to the game loop. Compiling `src/do_turn.cpp` with and without the change, using identical flags, gives `game::do_turn()` 1,940 vs 1,943 instructions. The only semantic difference is the null check: `test` plus `je`, executed once per turn. The rest is alignment and register allocation. The `perf.h` accessor is inline and never called by the game, so it generates no code there. A timing comparison is impossible because a stock build cannot run the benchmark: `do_turn()` crashes on the null `gamemode` in tests, the very thing the guard fixes. |
| Output: baseline table per fixture with phase breakdown at p50/p95/p99 | **Met** (tables above; per-turn CSVs from the harness). |

### Regression gate

The full upstream suite (`./tests/cata_test`, default settings, every non-hidden test) was run on the prototype build and on a **stock binary**. The stock binary was linked from the same objects with only `do_turn.o` replaced by one compiled from the unmodified upstream source. `do_turn.o` is the only game object whose code this branch changes.

| Build | Test cases | Passed | Failed | Wall time |
|---|---|---|---|---|
| Prototype (run alone) | 2270 | 2265 | 5 | 23 m 24 s |
| Stock | 2270 | 2264 | 6 | 25 m 07 s |

- **The same 5 test cases fail on both builds**, at the same assertion locations and counts: `crafting_skill_gain`, `proficiency_gain_short_crafts`, `memorials`, `available_reloadables` and `monster_speed_description`. The stock build has one more: `achievements_tracker`.
- Run on their own, all 5 **pass on both builds** (12,217 assertions). They fail only inside a full-suite run, which points to order or random-seed dependence in upstream tests.
- **Conclusion: P1-0 introduces no test regressions.** The failures exist in upstream at `5ade8a3` in this environment. Not investigated further.
- A second prototype full-suite run, started **in parallel** with the stock run, was killed by the container's memory limit (cgroup OOM, about 8.3 GB RSS for that `cata_test` process). That is an artefact of running two suites at once on a 15 GB container, not a defect of this branch. Run full suites one at a time here.

## Findings

- **F1. NPC dialogue opens UI from inside the simulation.**
  - An NPC with attitude `NPCATT_TALK` walks to the player and calls `avatar::talk_to` from `npc::execute_action`, inside `monmove()` (`src/npcmove.cpp:2477`, then `src/dialogue.cpp:261`, then `dialogue_imgui`).
  - Headless, this segfaulted. In real play it blocks the whole world while the dialogue is open.
  - This is a concrete instance of the Phase 0 "blocking UI inside simulation code paths" problem, and it is triggered by the **AI**, not by the player. Add it to the P1-3 decide/execute work list: NPC-initiated conversation must become a request to the target player, not a modal.
- **F2. Upstream content error with random seeds.** One generated town logged `plant furniture has no seed item. furniture: f_planter_seedling … overmap terrain: s_library_2_west` (`src/map_contextual.cpp:1564`), which the test harness treats as a failure. It is not caused by this branch, and it did not occur with seed 20261128. Not investigated further. It could be reported upstream.
- **F3. Magiclysm run logged 3 upstream consistency errors:** `game:monmove: zombie can't move to its location! (53:100:0), grass` and `futile fighter can't move to its location! (46:74:2), floor` (`src/do_turn.cpp:348`). They did not occur in the vanilla runs. The cause is not determined; it could be the fixture's placement or a mod issue. Open item.
- **F4. The upstream suite has 5–6 failing test cases in a full run at `5ade8a3`.** They pass on their own and fail identically with and without this branch; see the regression gate. A full `cata_test` run can also exceed 8 GB RSS.
- **F5. Determinism needs a fixed `--rng-seed`** (see Design decisions).
