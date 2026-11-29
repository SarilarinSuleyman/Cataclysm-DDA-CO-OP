# Phase 1 Plan, Revision 2: isolated prototypes

- **Status:** **APPROVED 2026-11-28**, with the execution rules in §0a and the Q1–Q6 decisions (reconciliation §G). Implementation starts with P1-0 only.
- **Inputs:**
  - `00_phase0_audit_v1_BASELINE.md`
  - `01_coop_reference_audit.md`
  - `02_phase0_audit_rev2_reconciliation.md`
- **Purpose of Phase 1:** answer feasibility questions with measurements, using throwaway or quarantined prototypes. It does **not** produce shippable multiplayer.

> **Player-count target (owner, 2026-11-28): maximum 4 players total, including the host. Performance tests use 1, 2 and 4 players. No 8-player configuration is planned or benchmarked.** See reconciliation §I.

## 0a. Approved execution rules (2026-11-28)

1. The planning documents are committed to `docs/coop/` on the development branch. The baseline audit is kept byte-identical.
2. **One prototype at a time.** After each one, stop and report the implementation, test results, measurements, changed files and issues. **Explicit approval is needed before the next.** P1-0 first.
3. **P1-7 (EOS) is deferred** until the owner has created the Developer Portal organisation and product. Claude then guides the owner step by step. No other prototype waits on this.
4. **P1-8** may be researched independently (analysis only). It must not silently expand implementation scope. Any implementation it suggests goes back for approval.
5. Every prototype is isolated, feature-flagged off by default, and does not remove or regress CDDA content.
6. Never push to CleverRaven/Cataclysm-DDA. Its push URL is set to `DISABLED` in this checkout.

## 0. Ground rules for every prototype

1. **Isolation:**
   - One branch per prototype in our fork: `proto/p1-N-<name>`, cut from a pinned upstream commit (initially `5ade8a3`).
   - Nothing merges to `master` during Phase 1.
   - Never push to CleverRaven.
2. **Single-player stays intact:**
   - Prototype code lives in new files (`src/coop/…`). Upstream files get only one-line callouts (the "rule 4" pattern, proven in the co-op project).
   - All behaviour is behind a runtime flag that defaults to off.
3. **Regression gate:**
   - The upstream unit-test suite (`tests/cata_test`) must pass unchanged on every prototype branch, with the flag off.
   - Any JSON or mod load error is a failure.
4. **No content removal:** vanilla data and the in-repo mods load on every prototype.
5. **Measurement discipline:**
   - Every number reported comes from P1-0's harness, with the command line used.
   - No estimates are presented as measurements.
   - Targets marked **(proposed)** need your approval; they are not facts.
6. **Guardrail log:** each prototype's report states whether it violated any multi-area guardrail (reconciliation §D) and why.
7. **Fixtures:** a small set of saved-world fixtures (open field, populated city, vehicle-heavy, magic mod world). Regenerated per pinned commit and stored outside `data/`.
8. **Third-party reuse (decision Q5):**
   - Code adapted from busterbogheart/Cataclysm-DDA-multi or anywhere else keeps its required notices.
   - Each reuse gets an entry in `docs/coop/THIRD_PARTY_REUSE.md`: source repo, commit, file and lines, our destination, licence, and what was changed.
   - Licence compatibility is checked before any distribution.
   - The co-op project is never used as the foundation.
9. **Branches:**
   - Prototype work happens on a local branch `proto/p1-N-<name>`.
   - Pushing a prototype branch to our fork requires the owner's explicit permission, because this working session may push only to its assigned development branch.

## 1. Changes from the baseline order, and why

| Baseline §9 order | Revised | Reason |
|---|---|---|
| — | **P1-0 measurement harness** (new) | Every later decision compares numbers. The co-op project's diagnosis was log-driven and slow, so we build measurement first. |
| 1. Clock-driven `do_turn`, single-player | **P1-1** (kept first) | Still the core unknown. The co-op project gives no evidence; it is lockstep. |
| 6. Profile with 8 characters (target now 4; see reconciliation §I) | **Moved up to P1-2**, run without networking | The co-op project has no data beyond 2 players. If 4 characters cannot fit the tick budget, the networking work is moot, so learn it early and cheaply. |
| — | **P1-3 decide/execute UI split** (new) | The co-op project's crashes came from network changes landing while a menu was open (`mp_ui_item_ref_guard`). Validate our alternative on three real menus before committing to it. |
| 2. Headless host + loopback; 4. UDP + 2 clients | **Merged into P1-4** | One transport abstraction with loopback and UDP backends, a headless simulation process and bot clients. The co-op project's single-TCP-stream JSON is not reused. |
| 3. Second `Character` driven by network intents | **Becomes P1-5** (replication mirror plus state hashes) | Driving a `Character` from intents is already covered in P1-2 (scripted) and P1-4 (networked). The open risk is **host-only simulation with client mirrors**, which avoids the co-op project's divergence bugs. |
| — | **P1-6 fast-forward consent and danger** (new) | Required by the approved time model. The co-op project's implicit fast-forward does not satisfy it. |
| 5. EOS standalone | **P1-7** (unchanged scope, expanded checklist) | Independent of the game, so it can run in parallel at any time once you have a portal account (Q6). |
| — | **P1-8 multi-area feasibility spike** (new) | Long-term requirement. Measure the cost before any architecture is fixed. |

**Dependencies:**
- P1-0 → P1-1 → P1-2 → (P1-3 ∥ P1-4) → P1-5 → P1-6
- *Amended 2026-11-29 (Q9): P1-0 → P1-1 → P1-2 → P1-3 → **clock separation** → P1-4 → P1-5 → P1-6. P1-3 and P1-4 are no longer parallel, because the clock separation sits between them.*
- *Amended 2026-11-29 (Q11, combat mode, `06`):* ~~combat mode is a recorded design direction and **not scheduled**. Proposed placement, awaiting the owner (`06` §5 item 10)~~ …
- *Amended 2026-11-29 (Q12, `06` §8 item 10): placement approved.* Order: P1-0 → P1-1 → P1-2 → P1-3 → **clock separation** → **combat-mode prototype** → P1-4 → P1-5 → P1-6. Neither new step has started.
- P1-7 can run in parallel at any time.
- P1-8 starts after P1-2, using its harness, and can run in parallel with P1-4 and later.

---

## P1-0: Measurement harness and baseline

- **Goal:** a repeatable, headless way to run N game turns on a fixture and record timings. Single-player behaviour stays unchanged.
- **Implementation goals:**
  - Benchmark entry point (a test tag or a `--bench` flag) that loads a fixture world and advances K turns with a scripted "wait" input.
  - Per-phase timers around `do_turn` sections: body, fields/items, vehmove, monmove, map cache, `update_map`, autosave. Emitted as CSV.
  - RSS sampling and an optional build with `-fno-omit-frame-pointer` for `perf`.
- **Likely files:**
  - new `src/coop/bench.{h,cpp}`
  - callouts in `src/do_turn.cpp` and `src/main.cpp`
  - `tests/` for a bench tag
  - `tools/coop/` for analysis scripts
- **Tests:**
  - Run each fixture 3× and report variance.
  - Compare the harness-off build against a stock upstream build.
- **Success criteria:**
  - Run-to-run variance of mean turn time under 10% (proposed).
  - Harness-off build has no measurable overhead: under 2% difference (proposed).
- **Output:** a baseline table with single-player turn cost per fixture and phase breakdown at p50, p95 and p99.
- **Risk / fallback:** if a headless bench is impractical, drive the curses build from a test harness through `cata_test` utilities.

## P1-1: Clock-driven scheduler (single-player only)

> **Amended 2026-11-29 (Q8):** the primary target is a **5-hour real day** (S_w = 4.8). 24 h (1:1) is optional and the baseline. The 1–5 h range and the 1 h/day target are withdrawn; see `04` §6. P1-1's historical results, including 1 h/day, are unchanged.
>
> **Amended 2026-11-28:** P1-1 must support a configurable world-time scale S (1–5 real hours per in-game day, baseline S = 1 kept as default) without a later scheduler rewrite. The authoritative design is `04_world_time_scale_and_p1-1_design.md` §2. Where it differs from the text below, `04` wins:
> - The scheduler ticks in **game time**, and only the WorldClock knows S and F.
> - Player-character moves accrue per tick. Monsters and NPCs keep per-turn processing in P1-1; per-tick world entities are an outstanding item.
> - The S/T measurement matrix and the overrun, lateness and slip metrics are in `04` §3.
> - Branch: `proto/p1-1-clock-scheduler`, cut from the approved `proto/p1-0-measurement-harness`, because P1-1 needs the P1-0 harness.

- **Goal:** `do_turn` advances on wall-clock time at 1 real second = 1 game second, with sub-turn ticks. The avatar acts from a **queued intent**, not a blocking `handle_action()`. AP economy unchanged.
- **Implementation goals:**
  1. A scheduler with configurable ticks per turn (try 5, 10 and 20).
  2. Move accrual per tick (`speed / ticks_per_turn`). Per-turn systems run once per elapsed second.
  3. Keyboard input goes into an intent queue. A held direction repeats when moves allow.
  4. Blocking menus: in P1-1, opening any menu **pauses the single-player world** (as today). Non-pausing menus are P1-3's job.
  5. AP invariants from the co-op audit:
     - no positive accumulation beyond one turn of speed
     - debt carries over
     - an action costing more than 100 moves completes at its single-player duration
- **Likely files:**
  - `src/do_turn.cpp`, `src/game.{h,cpp}` (`do_turn`, `handle_action` entry), `src/main.cpp` loop
  - `src/input_context.*` (non-blocking poll)
  - `src/character.cpp` (move accrual hook), `src/calendar.*` (read-only use)
  - new `src/coop/scheduler.{h,cpp}`
- **Tests:**
  - Unit tests for move accrual, debt and clamp across tick rates.
  - Scripted scenarios:
    - walk 50 tiles; elapsed game time matches single-player within 1 turn
    - fight a zombie with fixed RNG seed; same number of attacks per game minute as single-player ±1
    - 10-minute craft at 1:1 takes 600 ± 2 real seconds
  - Real-time drift test: run 1 hour; game time versus wall time drift under 0.5% (proposed).
- **Performance:** tick time p50/p95/p99 and the share of ticks over budget at each tick rate on every fixture.
- **Success criteria (proposed):**
  - At 10 ticks/s, p99 tick under 50 ms on the populated city fixture.
  - Zero single-player test regressions with the flag off.
  - Every timed JSON value keeps its single-player game-time meaning (verified by the craft, read and walk scenarios).
- **Risks / fallback:**
  - `update_map` shifts or monster bursts spike past the budget. Fallback: allow a tick to overrun and catch up, capped. Then profile the specific system.
  - Input layer not pollable on some backends. Fallback: an input thread that only produces intents.

## P1-1 follow-ups (approved as separate steps, not started)

- **P1-1a: per-tick monster and NPC processing experiment.** Approved by the owner on 2026-11-28 as a separate measured experiment; see `04` §5.
- **World time vs action pace (decisions Q7 and Q8).** A recorded architectural requirement; see `04` §4 and §6.
  - It needs its own scheduled, measured step, to be planned with the owner before implementation.
  - Prerequisite: the owner-approved system classification (`04` §6.3), covering monster and NPC AI, combat effects, bleeding, stun, vehicle movement and timed events.
  - Measured at 5 h/day as the primary target, 24 h/day as the baseline, with 1, 2 and 4 players.
  - **Scheduled (Q9, 2026-11-29): after P1-3 and before networking work (P1-4).** Not started. Order: P1-3 → clock separation → P1-4.
  - Fast-forward under this step accelerates world time and long-activity progress only, never action pacing (`04` §6.6).
  - **Inputs (Q10):** the approved classification in `04` §6.3 B and the audit in `05_clock_classification_audit.md` (+ `05a`, `05b`). Rows still marked *proposed* must be decided before they are implemented.
  - **Work items identified by the audit** (`05` §2–4):
    1. an action clock (saved action-turn counter) beside the world calendar
    2. per-timer clock selection: countdown items, timed events, EOC scheduling, field decay, effect durations and ticks
    3. a per-effect-type clock attribute (the form is an owner decision)
    4. the interval-based `once_every()` / `effect::activated()` fix
    5. rescaling or looping per-call random chances in world-paced systems
    6. world-time credit per activity family, and first-aid classification by procedure type
    7. interval forms of `update_bodytemp()`, `vehicle::idle()`, `move_hordes()` and power regeneration
    8. world-time catch-up for unloaded fire (new behaviour; rule to be decided)
    9. the fast-forward danger rule (`05` §5 item 11)
  - **Acceptance (proposed):**
    - At 24 h/day without fast-forward, results are identical to today, and the full upstream suite runs unchanged.
    - At 5 h/day: fuse, bleed, stun and combat timings are equal in real time to the 24 h setting; hunger, rot, disease and crafting advance 4.8× per real second; no visible creature moves faster.
    - Performance measured at 5 h/day with 1, 2 and 4 players.

## P1-2: N characters in one process, scripted (1 / 2 / 4)

- **Goal:** measure host simulation cost with 1, 2 and 4 player-equivalent `Character`s in one shared bubble, without networking. **Maximum supported: 4 players total, including the host** (reconciliation §I).
- **Implementation goals:**
  - Spawn N−1 extra characters as player-class actors driven by scripted intents: wander, fight, craft, read and sleep mixes.
  - Representation spike, comparing:
    - (A) `npc`-derived proxies flagged as players, as in the co-op project
    - (B) a minimal per-player `Character` subclass that is not `npc`

    Pick one for later prototypes. Record which `get_avatar()` sites each option trips.
  - Seed the classification of avatar call sites (baseline §3) with the co-op project's special cases: attitude, NPC push, melee view, lighting, helpers, first aid range.
  - **Group-centred** bubble with a leash (decision Q4; prototype only, never a permanent limit). Log how often a leash event fires in scripted play.
- **Likely files:**
  - `src/npc.*` or a new `src/coop/player_actor.*`
  - `src/monmove.cpp`, `src/npcmove.cpp`, `src/monster.cpp` (attitude)
  - `src/game.cpp` (`update_map` centre), `src/lightmap.cpp`, `src/messages.cpp`
- **Tests:**
  - Each scripted mix runs 30 game-minutes on each fixture at N = 1, 2, 4, with fixed seeds.
  - Correctness checks:
    - monsters target the nearest or most attractive player, not only player 0
    - each player's needs and effects advance
    - no crashes or debug messages
- **Performance (the main deliverable):** tick time p50/p95/p99, per-phase breakdown, RSS, and the per-player marginal cost, at N = 1, 2 and 4.
- **Success criteria (proposed):** 4 players on the populated city fixture at 10 ticks/s with p99 under 100 ms.
  - If missed, the report names the top 3 costs and a mitigation for each. A miss does not automatically fail Phase 1.
- **Risks / fallback:**
  - Per-character vision and lighting caches dominate. Fallback: share caches per area and compute per-player visibility lazily.
  - If option (B) touches too many sites, fall back to (A) with the co-op project's special-case list.

## P1-3: Decide/execute UI split spike

> **Note (Q11, `06` §2):** in combat mode, an open menu delays only that player's round submission (bounded by the round timeout), never the world. The snapshot and revalidation design is still required, because the other players resolve in the same round. P1-3's scope is unchanged.

- **Goal:** prove that a menu can collect all of a choice's parameters on the client and the host can execute them as one atomic intent, **without the world pausing and without stale item references**.
- **Scope (three representative flows):**
  1. pickup from a tile with several items
  2. examine furniture with a menu (for example a fridge or a workbench), which uses `iexamine`
  3. start a craft with component and tool selection
- **Implementation goals:**
  - Menus operate on a snapshot. Choices refer to items by stable id, not `item_location`.
  - The executor revalidates on the host and rejects with a reason when the world changed, for example when another player took the item.
- **Likely files:**
  - `src/handle_action.cpp`, `src/iexamine.cpp` (one function), `src/crafting.cpp`, `src/crafting_gui.cpp`
  - `src/game_inventory.cpp`, `src/item_location.*` (read-only use)
  - new `src/coop/intent.{h,cpp}`
- **Tests:**
  - Race test: a scripted second character removes the target item while the menu is open. Expect a clean rejection and no crash. The co-op project hit SIGSEGV in this exact case.
  - The single-player flow behaves identically with the flag off.
- **Success criteria:**
  - 0 crashes in 1,000 randomised race iterations per flow.
  - World ticks continue while the menu is open.
  - Lines changed in upstream files are recorded, to give a per-flow conversion cost.
- **Output:** a cost estimate to convert all ~1,304 modal call sites, extrapolated from the three flows and clearly labelled as an estimate.
- **Risk / fallback:** some flows (for example multi-step crafting) are too entangled to split. Fallback: keep a short per-player "busy" state, so the character is vulnerable while in the menu but the world does not pause. That is a design decision for you.

## Combat-mode prototype (scheduled by Q12; after the clock separation, before P1-4; not started)

- **Goal:** a shared, host-authoritative, turn-based combat mode for 1, 2 and 4 scripted players in one process. Option A turn model (`06` §6, §8). A separate, reversible step behind an off-by-default option, with tests.
- **Implementation goals (from `06` §8–§9):**
  - per-player, host-side threat evaluation from each player's Safe Mode settings (distance, rules, ignore list)
  - one shared danger evaluation used by combat entry and the fast-forward stop; survival interruptions such as bleeding kept separate
  - global entry (automatic and manual) and synchronised exit at turn boundaries
  - the round barrier on the P1-1 tick loop: CDDA moves per round, per-turn `monmove()`
  - submission timeout, the inactive state and the safe automatic action; disconnected players auto-resolved
  - remote long activities continue automatically with world-time credit per round
  - world time advances `S_w` per resolved round (4.8 at 5 h/day)
  - drivers take part; vehicle physics stays action time
- **Tests (proposed):**
  - entry triggered by each player individually
  - one player's ignore list vs another's detection
  - exit only when every player is safe
  - manual exit refused while another player is threatened
  - timeout, inactive and disconnect paths never block
  - a remote crafter progresses without submissions
  - world time is 4.8 s per round at 5 h/day; fuse and bleed timings are equal per round in both settings
  - a solo player in combat mode behaves like vanilla turn-based play
  - with the flag off: the full upstream suite unchanged
- **Performance (Q12 #11; separate from the exploration benchmarks):**
  - turn resolution time
  - total and worst-case round processing cost
  - time waiting for submissions
  - 1, 2 and 4 players
  - NPC-heavy and monster-heavy encounters
  - geographically separated players
  - memory overhead
- ~~**Open before coding:** `06` §9 proposals (timeouts, automatic action, driving default, exit rules for manual combat, Safe Mode defaults).~~
- **Q13 (`06` §11):** timeouts, automatic actions, exit rules (automatic: a 50-round grace period; manual: no automatic exit), individual Safe Mode settings and the driving default are **decided**. **Still open before coding:**
  - driver timeout behaviour (`07` §1.3)
  - cruise control for npc-backed drivers (`07` §1.1)
  - manual-combat edge cases (`06` §11 item 2)
  - the round-pace floor (`06` §11.1)
- ~~**Fast-forward interruptions** (P1-6 and this step): classification in `07` §2, awaiting approval.~~
- **Q14 (`06` §12, `07` §5–§8):**
  - Round pacing (immediate, no minimum) and manual-combat rules (never auto-exit; configurable grace for automatic combat) are decided.
  - The driver timeout is approved in principle; the braking strength is measured (4 mph insufficient).
  - **Q15:** full braking with a coast exception on thick ice or while skidding is **conditionally approved**. This prototype **must** test curves, obstacles, trailers, boats, damaged brakes, other slippery surfaces and several seeds, and revise the response if anything is unsafe.
  - **Q15:** the per-application effect clock override must be documented and tested here or in the clock step before use.
  - **Cruise control for players 2–4 is a required fix** in this step.
  - The fast-forward emergency rules are rebuilt on a vanilla basis (`07` §6); the bleed and pain thresholds are open.
- **Clock-separation step inputs added by Q14:**
  - fire burn-out catch-up (tested separately)
  - action-time decay for tactical clouds, including unloaded areas
  - per-application effect clock (if approved, `07` §7.2)
  - provisional action default for unreviewed mod effects and EOCs, with the reviews continuing in parallel

## P1-4: Transport abstraction, headless simulation process, bot clients

- **Goal:** the simulation runs headless in its own process. Players, including the host, connect as clients over a channelled transport.
- **Implementation goals:**
  - `ITransport` (peers; reliable-ordered and unreliable channels), `ISessionDirectory` and `IIdentity`, as in baseline §6.
  - Backends: in-memory loopback for unit tests, and plain UDP with a minimal reliability layer (or a vetted library; to be decided in the prototype).
  - Binary message encoding. FlatBuffers is already vendored in upstream `src/third-party`; evaluate it against compact JSON plus zstd.
  - Handshake: protocol version, build hash, **mod and content hash** (lesson from the co-op project's crash), and a stable player id.
  - Headless bot client that sends scripted intents.
- **Likely files:**
  - new `src/coop/net/*`, `src/coop/server_main.cpp`
  - `src/main.cpp` (flags)
  - build files (`CMakeLists.txt`, `Makefile`)
- **Tests:**
  - Loopback unit tests.
  - UDP with injected loss, latency and jitter (`tc netem` on Linux): 0/1/5% loss and 0/50/150 ms RTT.
  - Bot load at 1, 2 and 4 clients (4 = host plus 3 remote players).
- **Performance:**
  - Bandwidth per client, up and down, at steady state and during combat.
  - Intent-to-ack latency.
  - RSS of the simulation process plus one full client (the host's "two copies" cost from baseline §4.4).
- **Success criteria (proposed):**
  - 4 bots for 30 minutes with no disconnects at 1% loss and 150 ms RTT.
  - Downstream under 64 KB/s per client steady state.
  - Host machine RSS (simulation plus client) under 2× single-player RSS.

  These targets are untested guesses for you to confirm or replace.
- **Risks / fallback:** if two processes cost too much memory, use an in-process simulation thread with a message boundary (reconciliation §B, §4.4 fallback). Risk R14 applies.

## P1-5: Replication mirror and desync detection

- **Goal:** clients hold a **mirror only**: submaps around the player, visible creatures and their own inventory. The host alone runs monsters, fields, items, vehicles and world events.
- **Implementation goals:**
  - Initial submap transfer with the existing JSON submap serialisers, compressed.
  - Per-entity deltas.
  - Own-movement prediction with reconciliation. No combat prediction (baseline §5).
  - Periodic per-submap and per-character state hashes; on mismatch, resync that submap.
- **Likely files:**
  - `src/submap.*` and `src/savegame_json.cpp` (serialisers, read-only use)
  - `src/map.*` (apply received submaps)
  - `src/cata_tiles.cpp` (render from mirror)
  - new `src/coop/replication/*`
- **Tests:**
  - Divergence soak: 2 hours, 4 bots, a corpse-revival-heavy area. Target 0 hash mismatches not caused by injected faults.
  - Fault injection: drop a delta and confirm the hash detects it and resync repairs it.
  - Regression cases from the co-op catalogue: duplicated corpse revival, duplicated death spells, item-reference staleness, id collisions.
- **Performance:** bytes per delta class, resync size and time, and client CPU for applying deltas at 4 players.
- **Success criteria:**
  - Every co-op-catalogue regression case passes.
  - Resync completes in under 2 s (proposed).
- **Risk / fallback:** hashing every submap each turn is too costly. Fallback: rotate hashes over submaps, with a full sweep every N seconds.

## P1-6: Fast-forward consent and danger stop

> **Note (Q11/Q12, `06` §8):** fast-forward is unavailable while combat mode is active. **Approved (Q12 #7):** the danger evaluation that stops fast-forward is the same one that starts combat mode. Bleeding and other survival interruptions are **separate** conditions that also stop fast-forward.
>
> *(Q11 wording, kept:)* fast-forward is unavailable while combat mode is active. The danger predicate here and the combat-mode trigger are proposed to be **one host-side, per-player threat predicate** (`06` §5 item 7).

- **Goal:** the approved time-skip model, on top of P1-1/P1-2 (and P1-4 when networked).
- **Implementation goals:**
  - Host state machine: Idle → Proposed → (all players accept) → FastForward → Stopped(reason).
  - Fast-forward rate: run turns back-to-back, bounded by CPU.
  - Stop triggers:
    - any player's danger predicate (single-player distraction rules evaluated host-side for each player, plus a hostile-proximity check)
    - any player's input
    - join or leave
    - a modal opening
    - any player declining
  - **Solo path (decision Q2):** when exactly one player is connected, Proposed goes straight to FastForward with no consent step. The danger stop still applies.
  - Per-player long activities run at 1:1 when fast-forward is not agreed, sleep included (decision Q1). *(Under Q8, "1:1" means the normal world-time rate of the chosen setting, without fast-forward; to be confirmed, `04` §6.5 item 5.)* Nobody else is forced to wait. **No personal activity speed multipliers.**
  - Players can interrupt or leave a long activity and do other things wherever CDDA's activity mechanics allow. The prototype uses the existing activity cancel and resume behaviour; it adds no new resume rules.
  - **Disconnect (decision Q3):**
    - Shared fast-forward stops immediately.
    - All consents reset. Resuming needs unanimous approval from the players connected at that moment.
    - The disconnected character stays in the world, simulated by the host, and is not teleported to safety.
    - A reconnection grace period (configurable option) runs before any further handling, which is still to be specified.
- **Likely files:**
  - `src/do_turn.cpp` (activity loop), `src/activity_actor.cpp`, `src/player_activity.cpp`
  - `src/game.cpp` (`cancel_activity_or_ignore_query`, distraction checks)
  - new `src/coop/fast_forward.*`
- **Tests:**
  - Scripted: 4 players agree to sleep, and a monster approaches player 3 only. Fast-forward must stop within 1 game turn of the danger predicate becoming true.
  - One player declines: no fast-forward.
  - One player crafts solo while 3 others move: none of the 3 are blocked or fast-forwarded.
  - Disconnect during fast-forward:
    - fast-forward stops in ≤ 1 tick
    - consent is reset
    - the character is still present and simulated
    - no teleport occurs
    - resuming requires fresh unanimous consent from the remaining players
  - Solo player connected: fast-forward starts without a consent prompt, and still stops on danger.
  - A player interrupts a long craft, walks away, and resumes it later, matching single-player behaviour.
- **Success criteria:**
  - 100% of the scripted danger cases stop fast-forward in ≤ 1 game turn.
  - The fast-forward rate is reported in game-hours per real minute at N = 1, 2 and 4, at the 5 h/day setting (primary) and at 24 h/day (baseline).
- **Design inputs:** decided (Q1–Q3, reconciliation §G). Still to specify before P1-6: what happens when the grace period expires. Q3 says the character remains, so expiry must not remove it; propose options at P1-6 time.

## P1-7: EOS validation (standalone test app, separate from the game)

- **Goal:** confirm EOS fits a standalone, store-independent game before any game integration.
- **Status: DEFERRED (decision Q6).** The owner creates the Epic Developer Portal organisation and product. When P1-7 starts, Claude provides a step-by-step guide covering the organisation, product, sandbox, deployment, client policy (Connect, Lobby and P2P only) and client credentials, verifying each step with the owner. No other prototype depends on P1-7.
- **Checklist (each item PASS / FAIL with evidence):**
  1. SDK download, licence and terms reviewed. Note any store, branding or attribution obligations (baseline UNCONFIRMED).
  2. Client policy limited to Connect, Lobby and P2P. Confirm what the docs say about embedding the client credentials in a public build (baseline UNCONFIRMED).
  3. Connect with Device ID on Windows 10+, Linux (glibc ≥ 2.17) and macOS: create, log in again after restart, token refresh past 1 hour.
  4. Device ID loss: delete the credential, confirm a new pseudo-account, and draft the "reclaim character" flow.
  5. Lobby: create with a join-code attribute; search by equality; 4 members join (confirm the lobby member cap, baseline UNCONFIRMED); owner leaves.
  6. P2P: reliable and unreliable channels; measure maximum packet size from the SDK header (baseline UNCONFIRMED), throughput and RTT, direct versus Force Relays.
  7. NAT matrix: same LAN; two home NATs; one CGNAT or mobile hotspot; one restrictive corporate-style firewall. Record which fail.
  8. Throttling: provoke `EOS_TooManyRequests` and record the behaviour. Quotas from the portal.
  9. Threading: all calls on one thread, with the transport adapter bridging to the game (the SDK is not thread-safe).
  10. Map EOS P2P onto the P1-4 `ITransport` interface without changing callers.
- **Success criteria:**
  - Items 3, 5, 6 and 10 pass on at least Windows and Linux.
  - All UNCONFIRMED items from the baseline are resolved or escalated.
- **Fallback:** if EOS fails a hard requirement, the UDP backend stays primary for LAN and direct IP, and alternative relay or NAT services are evaluated. That is a decision for you.

## P1-8: Multi-area feasibility spike (analysis plus measurement, no gameplay)

- **Goal:** estimate what independent player locations would cost, so v1 choices do not block it.
- **Scope boundary (approved rule 4):**
  - Research and measurement only.
  - The second-`map` spike stays in test or spike code, and is shown to the owner before it is written.
  - Any finding that implies implementation work becomes a proposal, not a change.
- **Work:**
  1. Classify every `get_map()` call site (~1,597 in 160 files), by script plus manual sampling, as:
     - (a) acting-entity map, resolvable through the actor's area
     - (b) viewer or UI map
     - (c) truly global
     - (d) unknown

     Report counts per category and per directory.
  2. Memory and CPU spike: instantiate a **second `map`** object headless at a distant location. Load its submaps and run `process_fields`, `process_items` and `monmove` for monsters in it, with the first map idle. Measure RSS and tick cost. Do not wire it into gameplay.
  3. List cross-area interactions to design for later: sounds, hordes, vehicles crossing between areas, NPCs travelling, a player walking from one area into another, and save/load of several areas.
  4. Review whether P1-1 to P1-6 code respected the guardrails (reconciliation §D).
- **Likely files:** read-only analysis across `src/`. The spike lives in `tests/` or `src/coop/spike/` only.
- **Testing strategy for later multi-area work:**
  - Fixtures with players in two towns more than 10 overmap tiles apart, and with players crossing between areas.
  - Invariants:
    - no entity simulated twice
    - no entity lost at an area boundary
    - an area with no players nearby is unloaded and saved
    - danger in area A stops fast-forward for everyone
  - Metrics: RSS and tick cost per active area at 1, 2 and 4 areas (at most one area per player), using the P1-0 harness.
  - CI: a headless multi-area soak with bots, comparing state hashes per area.
- **Success criteria:**
  - A written cost report with the classification counts and measured per-area RSS and tick cost.
  - A go/no-go recommendation on whether multi-area belongs in a later phase, and what must change first.

---

## 2. Performance measurement matrix (all prototypes)

**World-time settings (Q8, 2026-11-29):**
- **5 h/day is the primary performance target** for every future prototype.
- 24 h/day is the baseline where useful.
- 1 h/day is not required unless the owner explicitly reconsiders. Earlier 1 h/day results stay as historical experiments.

| Metric | 1 player | 2 players | 4 players | Prototypes |
|---|---|---|---|---|
| Tick time p50/p95/p99 (ms), per fixture | ✔ | ✔ | ✔ | P1-1, P1-2, P1-4 |
| Per-phase breakdown (`do_turn` sections) | ✔ | ✔ | ✔ | P1-0, P1-2 |
| Host RSS (simulation and client) | ✔ | ✔ | ✔ | P1-2, P1-4 |
| Bandwidth per client, up and down (steady, combat, initial join) | ✔ | ✔ | ✔ | P1-4, P1-5 |
| Intent-to-ack latency under netem profiles | ✔ | ✔ | ✔ | P1-4 |
| Resync size and time | ✔ | ✔ | ✔ | P1-5 |
| Fast-forward rate (game-hours per real minute) | ✔ | ✔ | ✔ | P1-6 |
| Per-area RSS and tick cost (1/2/4 areas) | — | — | — | P1-8 |
| **Combat mode** (Q12 #11): round resolution time, total and worst-case round cost, submission wait time, memory; NPC-heavy, monster-heavy and separated players | ✔ | ✔ | ✔ | combat-mode prototype |

**Hardware:**
- Measurements are recorded per machine, with CPU, RAM and OS.
- This cloud container is suitable for headless Linux runs.
- Windows and macOS numbers, and real-NAT EOS tests, need your machines.

## 3. Phase 1 exit criteria (proposed)

- Each prototype has a report with measurements, guardrail log, risks found and a recommendation.
- Go/no-go answers for:
  1. clock scheduler viability
  2. 4-player CPU feasibility
  3. decide/execute conversion cost
  4. transport and process model
  5. mirror replication and desync
  6. fast-forward model
  7. EOS viability
  8. multi-area cost
- An updated Phase 2 plan based on those answers.

## 4. Risks specific to Phase 1

- Build times are long: a full CDDA build is many minutes per configuration, so prototypes should share one build directory per branch.
- Fixture drift when moving the pinned upstream commit: regenerate the fixtures and re-baseline P1-0.
- Prototypes may grow into products. Mitigation: no merge to `master` in Phase 1, and Phase 2 re-implements cleanly where needed.
- ~~Prototype work depends on answers to Q1–Q6.~~ All answered (reconciliation §G). The only remaining external dependency is the EOS portal (P1-7).
- **Input for later phases from `07e` (no work started):**
  - The clock step must cover the default-plus-override mapping proposed for monster injuries (`07e` §4.1).
  - Long countdown processes already run on calendar time and are caught up on load; only the fuses need an action-clock base (`07e` §5).
  - The networking design must handle the avatar-only code paths and the shared global or dimension state listed in `07e` §6.
- **Input for later phases from `08` (no work started):**
  - P1-3 (UI split) must cover content UI routing: EOC messages, `u_query`, `run_eoc_selector`, `open_dialogue` (`08` §3.5).
  - P1-8 (multi-area spike) should include dimensions as simultaneously loaded spaces (`08` §3.2).
  - A per-player join dispatch, character-scoped movement events and per-player death hooks are small engine items that unblock many mods (`08` §11 R4–R6).
- **P1-3 redefined by the owner (2026-11-29):** P1-3 became the minimum per-player engine foundation:
  - player identity and lookup;
  - player-targeted events;
  - player-targeted content UI;
  - per-player death state.
  Report: `P1-3_player_foundation.md`, branch `proto/p1-3-player-foundation`. The original UI-split spike described in §P1-3 above is not done; it remains open (`P1-3_player_foundation.md` §12, blocker 4).
