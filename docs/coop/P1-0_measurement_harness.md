# P1-0: Measurement harness

- **Status:** implemented on local branch `proto/p1-0-measurement-harness`. Awaiting the owner's review before P1-1.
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
- **Avatar behaviour:** before every turn the avatar's moves are set to 0 and HP is restored. This makes it a player who waits every turn and cannot die, so `do_turn()` never blocks on input or reaches a death screen. The cost of the avatar's own actions is therefore **not** measured. P1-1 introduces scripted intents.
- **Autosave** is disabled during the benchmark (`AUTOSAVE=false`) so disk I/O does not add noise. The autosave cost is not covered.
- **Determinism:** each fixture reseeds the RNG (`rng_set_engine_seed(20261128)`) before setup.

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
   COOP_BENCH_TURNS=300 COOP_BENCH_OUT=/tmp/coop_bench COOP_BENCH_RUN=r1 ./tests/cata_test "[coop_bench]"
   ```

3. Run one fixture only:

   ```bash
   COOP_BENCH_OUT=/tmp/coop_bench ./tests/cata_test "[coop_bench]" -c zombies_200
   ```

4. Run with mods:

   ```bash
   COOP_BENCH_OUT=/tmp/coop_bench COOP_BENCH_RUN=magic ./tests/cata_test "[coop_bench]" --mods=magiclysm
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

## Results

Measured results are added below once the runs complete.
