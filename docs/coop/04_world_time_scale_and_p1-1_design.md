# World-time scale requirement and P1-1 scheduler design

- **Status:** requirement recorded 2026-11-28 from the owner's P1-1 authorisation. The design below is what P1-1 implements. The default day length is **not chosen** (see §1.3).
- **Amended 2026-11-29 (decision Q10, §6.7):** classification decisions approved and applied in §6.3 B. The item-level audit is in `05_clock_classification_audit.md` (plus `05a`, `05b`). Items not covered stay **proposed**.
- **Amended 2026-11-29 (decisions Q8 and Q9, §6):** 5 h is the default and 24 h the only alternative (Q9). Fast-forward never speeds up action pacing (Q9). Classification principles are in §6.6; the full table in §6.3 B is **proposed, awaiting review**.
- **Earlier on 2026-11-29 (decision Q8, §6):** the **primary target is a 5-hour real day** (S_w = 4.8). A 24-hour real day (1:1) stays as an optional slower setting and benchmark baseline. **The 1–5 h range and the 1 h/day target are withdrawn.** Player action pacing stays independent of world time (Q7, §4). Where §1–§5 differ from §6, **§6 wins**. §1–§5 are kept as the record of what was planned and measured in P1-1 and P1-2.
- **Related:** `02_phase0_audit_rev2_reconciliation.md` §C and §G; `03_phase1_plan_rev2.md` P1-1 and P1-6.

---

## 1. Requirement: configurable world-time scale

### 1.1 Owner's requirement (as given)

- Host/world settings must eventually let the duration of one complete 24-hour in-game day be configured in **real-world hours**.
- The intended selectable range is **1–5 real hours per in-game day**. *(Superseded 2026-11-29 by §6: primary target 5 h, optional 24 h; the 1–5 h range is no longer required.)*
- The **entire simulation scales consistently**, not only sleep or crafting. *(Superseded by Q7, §4, and Q8, §6: world-paced systems scale, player action pacing does not.)* This covers creature actions, NPCs, hunger, thirst, diseases, injuries, crafting, construction, weather, temperature, item rot, vehicles, the day/night cycle and timed events.
- **Multiplayer:** one authoritative world-time scale, controlled by the host and shared by every connected player.
- **Network communication and real-world input responsiveness stay independent of simulation speed.**
- **Shared fast-forward** (unanimous consent; solo-free for one player; stops on danger or disconnect) stays a **separate mechanism layered on top** of the configured normal speed.
- **No default is assumed yet.** The current **1 real second = 1 game second** (24 real hours per in-game day) stays the compatibility baseline until a default is chosen explicitly.

### 1.2 Definitions

- `D`: real seconds per in-game day (the setting). Baseline: D = 86,400 s (24 h). ~~Selectable target range: 3,600–18,000 s (1–5 h).~~ **Since Q8 (§6): primary target D = 18,000 s (5 h); optional D = 86,400 s (24 h).**
- `S`: **world-time scale**, in game seconds per real second: `S = 86400 / D`. Baseline S = 1. ~~Target range: S = 4.8 (5 h/day) to S = 24 (1 h/day).~~ **Since Q8: primary target S = 4.8; S = 1 optional and baseline.** Since Q7, S scales world time only (written `S_w` in §4 and §6).
- `F`: **fast-forward multiplier**, applied on top of S: effective rate = `S × F`. `F = 1` is normal speed. "Unbounded" F means as fast as the CPU allows. Fast-forward never changes `S`.

The table below is the original single-clock view, kept for reference. Since Q7 and Q8, only the **world-time** columns apply: one *action* turn always lasts 1 real second. Rows other than 24 h and 5 h are no longer targets.

| Real hours per in-game day | S (game s per real s) | One game turn (1 game s) lasts | 1 game hour lasts |
|---|---|---|---|
| 24 (baseline) | 1 | 1,000 ms | 60 min |
| 5 | 4.8 | 208 ms | 12.5 min |
| 4 | 6 | 167 ms | 10 min |
| 3 | 8 | 125 ms | 7.5 min |
| 2 | 12 | 83 ms | 5 min |
| 1 | 24 | 41.7 ms | 2.5 min |

### 1.3 Consequences that need the owner's attention (historical; answered by Q7 in §4 and refined by Q8 in §6)

1. **"Creature actions scale too" means combat and movement run S times faster in real time.**
   - At 1 h/day (S = 24), a speed-100 character walking on flat ground covers about 24 tiles per real second, and a zombie attacks about 24 times per real second.
   - At 5 h/day (S = 4.8), it is about 4.8 tiles or attacks per real second.
   - This follows directly from the stated requirement, because CDDA defines action cost in moves per game second. The P1-1 design implements exactly this.
   - If the intent was a shorter **day** but **unscaled action speed**, that is a different model: two clocks, which breaks "scale consistently". It would need its own design. **Question for the owner** (does not block P1-1, because the scheduler supports either answer at the clock boundary; see §2.6).
2. **CPU budget shrinks with S.** The host must simulate S game turns per real second. Using P1-0's single-player numbers (one avatar):
   - At S = 24 the per-turn budget is 41.7 ms. The P1-0 `combined` fixture already has p99 ≈ 27–34 ms and max 55 ms; `npcs_20` max is 72 ms. So overruns **will** occur at S = 24 even in single-player.
   - At S = 4.8 the budget is 208 ms, and every P1-0 fixture fits.
   - P1-1 measures this directly (§3).
3. **Real-time feel at baseline S = 1** is unchanged from the Phase 0 plan: 1 game second per real second.

---

## 2. P1-1 scheduler architecture (designed for configurable S from the start)

### 2.1 Layers

The design has four layers. From the top down:

1. **Real time** (`std::chrono::steady_clock`). Input polling, rendering, and later the network, run on real-time cadences that **do not depend on S**.
2. **WorldClock.** It converts real time to game time: game time = `S × F × real time`, measured from an anchor point.
   - The anchor is reset whenever S or F changes, on pause or resume, and when the simulation slips (see 2.5).
   - It is the **only** place where S and F are used.
3. **Fixed simulation tick**, defined in **game time**:
   - 1 tick = 1/T game second, where T is ticks per turn (configurable: 1, 5, 10 or 20).
   - Tick n is due at: anchor real time + n / (S × F × T).
4. **Game systems**, which see only ticks and turns and never real time:
   - **Per tick:** player-character move accrual and action execution.
   - **Per turn** (every T ticks = 1 game second): everything `do_turn()` already does (monsters, NPCs, fields, items, weather, body, vehicles, timed events, …), **unchanged**.

### 2.2 Why every system scales consistently

Every time-dependent CDDA system already advances in **game turns or game durations**: `calendar::turn`, `once_every()`, `time_duration` and moves per turn. The scheduler changes only **how many real seconds one game turn takes**; it never changes what happens inside a game turn.

So hunger, thirst, disease, wound healing, crafting progress, construction, weather, temperature, rot, vehicle physics, day/night and timed events all scale together **with no per-system changes and no JSON changes**.

Changing S cannot desynchronise systems, because S never reaches them.

### 2.3 Action points (moves)

- The CDDA economy is unchanged. Each creature gets `speed` moves per game turn, actions cost their existing JSON/C++ move costs, and a creature may act while `moves > 0` and may go into debt.
- **Player character (P1-1):** the turn's `speed` is spread across the T ticks of the next turn, in integer shares that sum exactly to `speed`. For speed 100 and T = 10 that is 10 per tick; remainders are distributed so the per-turn total is exact.
  - **Positive balance cap:** an idle player cannot bank more than one turn of moves (`speed`). This is a co-op-audit lesson: banked moves let a player take several actions in a burst.
  - **Debt carries over:** an action that costs more than the moves available drives the balance negative, and later ticks pay it off. A 200-move action therefore still takes 2 game seconds, as in single-player.
  - Implemented without touching `character.cpp`: in clock mode, `do_turn()` records the moves that `Character::process_turn()` adds and spreads them across the next turn's ticks.
- **Monsters and NPCs (P1-1):** keep CDDA's per-turn processing (`monmove()` / `process_npc_turn()` once per turn, unchanged).
  - Moving monsters and NPCs to per-tick accrual (Phase 0 §4.1) is a separate, more invasive step. It changes AI interleaving inside `monmove()`, an upstream hot spot, and is not needed for scaling.
  - It is listed as an outstanding item to measure after P1-1. Per-tick world entities are a scheduler extension, not a rewrite: the tick loop already exists.

### 2.4 Input (independent of S)

- In clock mode, the player phase of a turn runs the T ticks in real time.
- While the player has `moves > 0`, the game reads input **only until the next tick deadline**. `get_player_input()` returns `TIMEOUT` at the deadline instead of blocking, and `TIMEOUT` costs no moves in clock mode.
- While the player is in debt, input is not consumed. Keys stay in the input buffer and execute as soon as moves are positive again; the window is still redrawn and events are pumped.
- The input poll interval is capped at a real-time value, which is S-independent.
- At high S several ticks can fall inside one input poll. Those ticks are executed in a batch, so input latency is bounded by real time, not by S.
- **Single-player menus pause the world** (P1-1 scope, as in the plan). A call that blocks for longer than a threshold (a menu or dialog) re-anchors the clock afterwards, so the world does not "catch up" after a menu closes. Non-pausing menus are P1-3's job.

### 2.5 Overruns, catch-up and slip

- A tick is **late** when it starts after its due time. **Lateness**, the real ms past due, is recorded for every tick.
- When behind, the scheduler runs due ticks back-to-back (catch-up) up to a cap: the maximum catch-up lag, configurable, initially 250 ms real.
- Beyond the cap, it **re-anchors**: the world runs slower than S for that moment, which is a "slip". Slips are counted and their total lost real time is recorded.
- This gives the overrun metrics required by the owner: overrun count, worst lateness, slip count and slip time, alongside mean, percentiles and max.

### 2.6 Fast-forward layer (separate from S)

- `F` multiplies the rate on top of `S`.
- In P1-1 (single-player), the **solo rule from decision Q2** applies: while the player is asleep or in a long activity, F = unbounded. That matches vanilla single-player, where activities run without waiting.
- An option turns the solo rule off, to emulate multiplayer pacing where activities run at `S` (P1-6 adds unanimous consent and danger stops).
- Input is still polled at the real-time cadence during fast-forward, so the player can interrupt it.
- Ending fast-forward re-anchors the clock at the current game time.
- If the owner later wants **day length scaled but action speed not scaled** (§1.3 question 1), the change point is the clock boundary, not the scheduler.

### 2.7 Multiplayer forward-compatibility

- `WorldClock` holds S, F and the anchor as **host state**. A later prototype replicates `{S, F, game tick at anchor}` to clients, which only render and predict. Clients never own S.
- The tick loop is the place where per-player intents will be consumed (P1-4 and P1-5).
- Network send and receive run on real-time cadences outside the tick loop, so they are S-independent by construction.

### 2.8 Configuration in P1-1 (all off or baseline by default)

| Option (debug page, labelled "[co-op prototype]") | Default | Meaning |
|---|---|---|
| `COOP_CLOCK_SCHEDULER` | `false` | Enables the clock-driven scheduler. Off means exactly vanilla behaviour. |
| `COOP_REAL_HOURS_PER_DAY` | `24.0` | D in hours; range 1–24 for testing. 24 is the compatibility baseline S = 1. **Not a chosen default.** *(Q8: 5 is the primary target value; this prototype option and its range are unchanged in code.)* |
| `COOP_TICKS_PER_TURN` | `10` | T. The option accepts 1–20; P1-1 measured 1, 5, 10 and 20. |
| `COOP_SOLO_FAST_FORWARD` | `true` | Q2 solo rule: unbounded fast-forward during sleep or long activities. |

Upstream's existing `TURN_DURATION` option ("Realtime turn progression") is a different mechanism: an input timeout that pauses the player. It is ignored while `COOP_CLOCK_SCHEDULER` is on.

## 3. P1-1 measurement plan (P1-0 harness)

- **Fixtures:** the same as P1-0. The avatar is driven by a scripted intent source: an idle profile, and a walk profile that steps back and forth. A real keyboard cannot be used headless.
- **Matrix:**
  - S ∈ {1, 4.8, 24} at T = 10
  - T ∈ {1, 5, 10, 20} at S = 24, the stress case
  - one solo fast-forward check
- **Per run:**
  - tick and turn cost (mean, p50, p95, p99, max)
  - **share of turns over budget (1/S), overrun count, worst lateness, slips and slip time**
  - achieved S (game seconds elapsed ÷ real seconds) and drift
- **Unit tests:** clock maths with an injected fake time source (no real waiting), accrual shares, cap and debt, re-anchoring, fast-forward and slip rules.
- **Acceptance:**
  - With the flag off, behaviour is vanilla and the full upstream suite shows no new failures, run sequentially.
  - With the flag on: drift under 0.5% over a long real-time run at S = 1; walk timing equals game time within 1 turn; per-turn AP totals are exact.

---

## 4. Decision Q7 (owner, 2026-11-28): world time is separate from action pace

### 4.1 Requirement (recorded; not implemented in P1-1)

The configurable day length controls the passage of **world time**. It does **not** speed up real-time player control and combat.

| Concept | Follows |
|---|---|
| World-time scale (host setting; ~~eventually 1–5 real hours per 24 game hours~~ since Q8: 5 real hours primary, 24 optional) | Host setting; one authoritative value for all players |
| Input, rendering, network responsiveness | Real time; independent of the world-time scale |
| Player movement, combat and action pacing | **Real time at a playable pace**, not scaled to 24× at 1 h/day |
| Long-duration activities (crafting, construction, reading, sleep) | **World time** (scaled) |
| Passive and time-dependent systems (hunger, thirst, disease, injuries, weather, temperature, item rot, day/night, timed events) | **World time** (scaled) |
| Shared fast-forward | A separate layer on top of normal speed |

This **supersedes §1.1's "the entire simulation scales consistently"** wherever the two conflict, and it answers the §1.3 question. **The current P1-1 implementation is unchanged.** At the 1:1 baseline both clocks coincide, so P1-1's behaviour is already correct there.

### 4.2 How the P1-1 scheduler and the CDDA action-point model accommodate it

The change is to give the clock **two rates instead of one**. The tick loop and the action-point (moves) economy stay as they are.

1. **Action time** drives the tick loop. Creatures gain `speed` moves per **action second**, and one action second lasts one real second at every world-time setting.
   - Player and monster movement, attacks and every JSON move cost keep their current meaning and their current real-time pace.
   - Concretely: `world_clock` keeps ticking at the baseline rate; today's S = 1 path becomes the permanent action rate.
2. **World time** advances by `S_w` game seconds per action second (`S_w = 86400 / real seconds per day`).
   - The scheduler accumulates fractional world time and advances `calendar::turn` by the whole world seconds that are due, so it may advance several world seconds per action second.
   - At `S_w = 1` this collapses to exactly the current P1-1 behaviour.
3. **Systems sort themselves by how they measure time.**
   - **Already driven by calendar timestamps, so they follow world time automatically once the calendar advances by `S_w`:**
     - item rot (computed lazily from `calendar::turn` differences)
     - timed events
     - day/night and sun position
     - weather (`nextweather` time points)
     - temperature
     - body upkeep that already accepts an interval: `Character::update_body( from, to )` catches up over several turns, which the co-op reference project also relied on
     - sleep and fatigue recovery, which run through `update_body`
   - **Driven by "one call per turn", so they stay on action time unless deliberately moved:** monster and NPC AI turns, vehicle movement, field spread and decay, effect durations decremented in `process_effects()`, and per-turn `once_every()` checks.
     - Each needs an **explicit classification**: action-paced (combat-relevant: stun, bleed tick, fire spread while you fight it) or world-paced (disease progression, slow healing).
     - This classification is the main design work. It mirrors the avatar call-site classification already planned in Phase 0 §3.
   - **Long activities** progress by moves spent (crafting, construction, reading). To follow world time, they receive world-time credit: each action second spent in such an activity counts as `S_w` seconds of activity progress.
     - This is a **single global factor tied to the world-time scale**, the same for every player and every activity of the class. It is **not** a per-player activity speed multiplier, so it is consistent with decision Q1.
     - Which activities count as "long-duration" needs a classification. Possibly a flag on `player_activities.json` entries, which would add data **without removing or editing existing content**.
4. **Shared fast-forward** stays a separate multiplier `F` on top of both rates. During fast-forward, action time and world time both speed up, as today.
5. **What does not change:** move costs, speed, the debt and cap rules, the tick loop, per-tick move accrual, the intent and keyboard path, and the overrun, catch-up and slip handling.

### 4.3 Open points to settle when this is scheduled

- The per-system classification list (action-paced vs world-paced) for every per-turn system and effect, and the owner's approval of it.
- **Edge cases:**
  - Combat while world time runs fast: a 30-second fight lasts 12 world minutes at 1 h/day, so hunger and fatigue during combat follow world time. *(Q8 primary target: 2.4 world minutes at 5 h/day.)*
  - Activity interruption mid-way.
  - Activities that are partly interactive.
- Whether NPC and monster **world-level** behaviour, such as overmap travel, hordes and mongroup migration, follows world time. Probably yes, because it is calendar- or `once_every`-driven at overmap scale.
- **This should be its own measured step.** It touches calendar advancement, the core of `do_turn()`, and must not be folded silently into another prototype.

## 5. Approved follow-up experiment: per-tick monster and NPC processing

The owner approved this as a **separate, measured experiment**. It is **not part of P1-1** and has not been started.

- **Compare:**
  - (1) current: monsters and NPCs processed once per game turn
  - (2) experimental: moves accrued and actions executed per tick, spreading the world phase across ticks
- **Measure** at 1:1, 5 h/day and especially 1 h/day, with 1, 2 and 4 simulated players (4 is the maximum; reconciliation §I). *(Done in P1-2, including 1 h/day; those 1 h/day results are kept as historical experiments. Future phases use 5 h/day as primary and 24 h/day as baseline; §6.4.)*
  - CPU time
  - tick-budget overruns
  - worst-case spikes
  - tick lateness
  - **behavioural, ordering and determinism differences**: same seed, compare monster positions, attacks, kills and player damage over N turns between the two models
- (2) runs behind its own off-by-default option, so (1) stays the default and SP behaviour is unchanged.

---

## 6. Decision Q8 (owner, 2026-11-29): 5-hour day is the primary target

### 6.1 Decision (as given)

- **Primary target:** one complete 24-hour in-game day lasts **5 real hours**, so `S_w = 86400 / 18000 = 4.8`.
- **Optional:** a **24-hour real day** (1:1 world time, `S_w = 1`) may stay as a slower setting and as the benchmark baseline.
- **Withdrawn:** supporting every duration from 1 to 5 hours is no longer required, and **a 1-hour day is not a target requirement**.
- **History is kept:** P1-1 and P1-2 benchmark results, including all 1 h/day measurements, stay unchanged as historical experiments.
- **Separate clocks (restating Q7 at the target setting):** player action pacing stays independent of world-time acceleration. At 5 h/day:
  - **Must NOT become 4.8× faster:** player movement, combat, attacks, weapon handling, reloading, input responsiveness, and ordinary creature combat reactions.
  - **May advance 4.8× faster (world-paced):** hunger, thirst, fatigue, item rot, weather, day/night progression, long-term injuries, diseases, crafting and construction.
- **Shared fast-forward** stays a separate multiplier `F` on top. The approved rules are unchanged:
  - unanimous consent (Q2)
  - a solo player may fast-forward freely (Q2)
  - danger and input stops (P1-6)
  - disconnect stops fast-forward and resets consent (Q3)
- **Preserved decisions** (unchanged):
  - 4 players maximum including the host; test 1, 2 and 4
  - all CDDA content, mods and systems preserved
  - host-authoritative
  - long-term independent player locations (group-centred bubble acceptable only for prototypes)
  - no per-player activity speed multipliers (Q1)
  - code-reuse rules (Q5)
  - EOS deferred to P1-7 (Q6)

### 6.2 What this means for the two clocks (design, no code changed)

- **Action clock:** 1 action second = 1 real second, at both settings. Creatures gain `speed` moves per action second, and every move cost keeps its meaning. This is today's P1-1 `S = 1` path.
- **World clock:** `calendar::turn` advances `S_w` world seconds per action second (4.8 at the primary target, 1 at the optional setting).
  - At `S_w = 1` both clocks coincide, which is exactly current CDDA and P1-1 behaviour.
  - At 4.8, the scheduler advances 4 or 5 whole world seconds per action second, alternating to average 4.8.
- **Long activities** (crafting, construction and the like) receive world-time credit of `S_w` activity seconds per action second (§4.2 item 3). This is one global factor tied to the setting, the same for every player, so it is not a per-player multiplier (Q1).
- **Fast-forward:** ~~`F` multiplies both clocks, as in §4.2 item 4.~~ Since Q9 (§6.6): `F` multiplies **world time and long-activity credit only**; action time stays 1:1. It does not change `S_w`.

### 6.3 Classification: per-turn systems are NOT assumed to be world-paced

Most CDDA systems run either from a **calendar timestamp** or as **one call per `do_turn()`**. That mechanism decides which clock a system follows **by default**, and the default is often wrong:
- Calendar-driven systems speed up **automatically** once the calendar advances 4.8× per real second, including some that are combat-relevant.
- Per-call systems stay on the action clock unless deliberately moved, including some that the decision lists as world-paced.

**So every system below needs an explicit decision.** The "proposed" column is a starting point for discussion, not a decision. Mechanisms marked "to verify" are from reading the code at upstream `5ade8a3` and must be checked per call site.

**A. Decided by the owner (Q7/Q8)**

| System | Clock | Mechanism today | Work needed |
|---|---|---|---|
| Player movement, attacks, weapon handling, reloading | **action** | moves per turn | none; the action clock keeps it at 1:1 |
| Input responsiveness | **real time** | scheduler and input poll | none (P1-1) |
| Ordinary creature combat reactions (monster/NPC attack, move, flee) | **action** | `monmove()` once per turn | none for the tactical turn; non-tactical parts are in B |
| Hunger, thirst, fatigue | **world** | `Character::update_body( from, to )` (interval-based) | call over the world interval |
| Item rot | **world** | lazy, from calendar differences | automatic |
| Weather, day/night, sun and light | **world** | calendar time points | automatic |
| Long-term injuries (healing, mending broken limbs) | **world** | `update_body` (`regen`, `mend` per 5-minute step) | as hunger |
| Diseases | **world** | mostly **effects** (see B: effect durations), some via `update_body` | needs per-effect split |
| Crafting, construction | **world** | progress from moves spent in the activity | world-time credit (§6.2) |

**B. Complete classification (revised 2026-11-29 after decision Q10)**

- **Status per row:**
  - **approved** = covered by an explicit owner decision (Q8, Q9 or Q10 #n)
  - **proposed** = not covered, awaiting review
- **"Active map area"** = the loaded reality bubble today, or each active player area later (P1-8).
- **Item-level lists** (effects, fields, timed events, EOCs, countdown items) and the code findings are in `05_clock_classification_audit.md` with appendices `05a` and `05b`.
- **⚠** = a remaining conflict or a gameplay change.

| # | System | Clock | Status | Code today (verified) | Note / remaining conflict |
|---|---|---|---|---|---|
| 1 | Player movement, attacks, weapon handling, reloading | action | approved (Q8) | moves per turn | none |
| 2 | Monster and NPC combat (attack, chase, flee, special attacks) | action | approved (Q8; Q10 #5) | `monmove()` once per turn | none |
| 3 | Monster wandering and non-combat movement | **action inside active map areas; world off-bubble** | **approved (Q10 #1)** | same `monster::move()` as combat; unloaded monsters are frozen and caught up on load (`monster::on_load()`) | No visible creature moves 4.8× faster. Off-bubble, only hordes move (row 27); individual monsters are frozen and caught up on load (`05` §4). |
| 4 | Monster reproduction, growth, upgrade | world | proposed | calendar-based; also run on load (`try_upgrade`, `try_reproduce`) | automatic. Q9 principle "non-combat behaviour: world", not approved per item. |
| 5 | Monster special-attack cooldowns | action | **approved (Q10 #11 cooldowns)** | per call | none |
| 5a | Monster regeneration, morale and anger recovery | world | proposed | per call while loaded; catch-up over world time on load | Not covered by Q10 #1, which covers movement only. |
| 6 | NPC combat behaviour | action | approved (Q8; Q10 #5) | `npc::move()` per turn | none |
| 7 | NPC needs | world | approved (Q9 principle; Q8 hunger, thirst, fatigue) | `npc_update_body()` | none |
| 8 | NPC routine jobs (zone work, camp missions) | world credit | proposed | activities per call; camp missions calendar-based | Q9 principle only. Visible NPCs do not move faster; only work progress is credited. |
| 9 | NPC travel | **action inside active map areas; world off-bubble** | **approved (Q10 #1)** | `overmap_npc_move()` via `once_every`, only near the avatar; on-load catch-up capped at 2 days | ⚠ The 2-day cap equals 9.6 real hours at 5 h/day (`05` §5 item 12). Travel is processed around the avatar only (multi-area blocker). |
| 10 | Bleeding | action | **approved (Q10 #5)** | effect: duration per call, ticks by calendar modulo | ⚠ Tick triggers are calendar-based (`effect.cpp:1407`), so they need the action clock. Fast-forward danger rule: row 36. |
| 11 | Stun, downed, grabs and other combat effects | action | **approved (Q10 #5)** | effects | per-effect list in `05a` (63 core effects approved as combat) |
| 12 | Diseases and long-term healing | world | **approved (Q10 #6)** | diseases are effects; healing and mending in `update_body` | per-effect list in `05a` (39 core approved) |
| 13 | Other effects: drugs and medication, venom and poison, dual-use, monster part injuries, social, story, technical | per effect | proposed | effects | 316 core effects plus all 1,158 mod effects are proposed (`05a`, `05` §5 items 4–8). |
| 14 | Sleep (duration, recovery) | world; waking on noise or danger stays action | approved (Q9 #2) for sleep; the waking split is proposed | `effect_sleep` duration per call; recovery in `update_body` | the sleep effect's duration must move to world time |
| 15 | Long activities: crafting, construction, reading, butchery, disassembly, farming, mining, sleep | world credit (×`S_w`) | approved (Q9 #2) | progress from moves per call, per activity actor | credit has to be added per activity family (`05` §2 finding 5) |
| 16 | Farming: plant growth | world | proposed | calendar-based; `grow_plant` on load | automatic |
| 17 | First aid | short procedure (≤ 1 game minute): **action**; longer medical procedure: **world credit**; **classified by procedure type, not skill** | **approved (Q10 #4)** | `firstaid_activity_actor`; duration from item and skill | The list of procedure types and their class is to be produced in the clock step (per item or `heal_actor` entry). |
| 18 | Stamina, recoil, aim, combat-related pain effects | action | **approved (Q10 #7)** | per call | none |
| 18a | Long-term pain and focus recovery | world | **approved (Q10 #7)** | per call (`process_turn`), focus approximated on NPC load | needs the interval form |
| 19 | Body temperature, wetness, radiation, addiction, mutation progression | world | **approved (Q10 #8)** | `update_body`, `update_bodytemp()` per call, effects | `update_bodytemp()` needs the interval form |
| 20 | Player-controlled vehicle movement, including autodrive and coasting | action | **approved (Q10 #9)** | `vehmove` per call | none |
| 21 | Passive parked-vehicle processes (solar, charging, fridges, idling, alternators) | world | **approved (Q10 #9)** | `vehicle::update_time()` (calendar catch-up) and `vehicle::idle()` (per call) | `idle()` needs the interval form |
| 22 | Weather, temperature, day/night | world | approved (Q8) | calendar | automatic |
| 23 | Weather effects on characters (getting wet, rain decay) | world | proposed | `handle_weather_effects()` per call, `once_every( 6_seconds )`; rain also decays scent | ⚠ Rain-driven scent decay must not shorten active scent trails 4.8× (row 26). |
| 24 | Fire progression | **action inside active map areas; world catch-up in unloaded areas** | **approved (Q10 #2)** | fire ages and spreads per `process_fields()` call; **unloaded fire is frozen and not caught up on load** (`map::actualize()`) | ⚠ Catch-up is **new behaviour**; a rule is needed (`05` §5 item 2). CPU stays at 1:1 inside the bubble. |
| 25 | Other fields: gas, smoke, acid, electricity, webs; gore and liquids; heated and cooled air | tactical fields: action; gore: world; heated air: mixed | proposed | calendar `decay_time` for most; spread per call | ⚠ Tactical clouds would clear 4.8× faster unless moved (`05` §5 item 3). Per-field list in `05b`. |
| 26 | Scent (placement and decay) | **action inside active map areas** | **approved (Q10 #3)** | `scent_map::decay()` per call; rain decay via weather | Active trails are not shortened. Off-bubble scent does not exist (the scent map is bubble-only). |
| 27 | Sound and sound memory (`wandf`) | action inside active map areas | proposed (follows rows 3 and 26) | sounds cleared every turn; `wandf` decremented per plan | no stored sound exists to decay |
| 28 | Hordes and long-term regional events | world | **approved (Q10 #12)** | `move_hordes()` per call; `process_mongroups()` daily via `once_every` | needs the interval form or 4.8 calls per action second (`05` §4) |
| 29 | Grenade fuses and tactical combat countdowns | action | **approved (Q10 #10)** | **calendar-based** `countdown_point` | ⚠ Needs an action-clock time base. 30 core explosive fuses approved; 4 short devices (smoke bomb, flare, gas grenade, firecracker) proposed; 27 long processes proposed world (`05b` §4). |
| 30 | Timed events | per event | 2 approved (`ROBOT_ATTACK`, `EXPLOSION`, Q10 #10); 17 proposed | calendar-based | per-event list in `05b` §2 |
| 31 | Recurring and delayed EOCs | per EOC | proposed | calendar-scheduled | 484 recurring and 1,024 delayed uses; per-use review needed (`05b` §3) |
| 32 | Combat spells, bionics, cooldowns | action | **approved (Q10 #11)** | moves, per-call cooldowns, effects | none |
| 32a | Bionic and spell power regeneration | world | **approved (Q10 #11)** | per call | needs the interval form |
| 33 | `calendar::once_every()` and calendar-modulo checks | — | fix **required (Q10)**; design in `05` §3 | 151 `once_every` calls, 20 `effect::activated` callers, 5 direct modulo checks | implemented in the clock step, not now |
| 34 | Item rot, charging | world | approved (Q8 item rot); charging proposed | lazy calendar | automatic |
| 34a | Active items in use (torches, lamps, tools) | action | proposed | per call in `process_items()` | — |
| 35 | Off-bubble monster and NPC simulation, and transitions when an area becomes active | world catch-up via `on_load` | approved in principle (Q10 #1); details proposed | `monster::on_load()`, `npc::on_load()`, `map::actualize()` | `05` §4 |
| 36 | Fast-forward | **world time and long-activity progress only** | **approved (Q9 #3, Q10 #13)** | P1-1 solo fast-forward runs whole turns (superseded; code unchanged) | ⚠ Sleeping must not become completely safe. The existing danger stop is kept; the proposed addition (an active bleed or action-paced harmful effect blocks or stops fast-forward) awaits review (`05` §5 item 11). |

**C. Design issues the classification raises**

- **Mixed-clock interactions:**
  - A bleed (action) while hunger and fatigue are world-paced: 4.8× during a fight. A 30 s fight lasts 2.4 world minutes, which is acceptable by design but should be confirmed.
  - A world-paced disease and an action-paced treatment.
  - A fire that is fought (action) but burns down a building (world?).
- **NPC and monster parity:** the same rule must apply to players 2–4, the host and NPCs (host-authoritative, no per-player multipliers).
- **Saves:** the world clock and per-system "last processed" times must be saved consistently. Not designed yet.
- **Content stays unchanged:** any per-effect or per-activity marker is added as data or a code-side table. No existing JSON values are edited or removed.

### 6.4 Performance targets (replaces the 1–5 h targets for future phases)

| Setting | Role in future phases |
|---|---|
| **5 h/day (`S_w = 4.8`)** | **Primary performance target**, measured with 1, 2 and 4 players |
| 24 h/day (`S_w = 1`) | Baseline where useful (regression comparison, 1:1 behaviour) |
| 1 h/day and other values | **Not required.** Not a target unless the owner explicitly reconsiders. Historical P1-1/P1-2 data stays as is. |

- **Budget model:** one real second must hold
  - one action turn (AI, combat, fields, vehicles; not scaled)
  - plus 4.8 world seconds of world-paced work
  - plus catch-up headroom, with tick lateness under the 250 ms catch-up window.
- The per-turn budget of 208 ms in §1.2 belongs to the superseded single-clock model and is **not** the target.
- **Historical data at 5 h/day** (P1-2, benchmark-only world-only turns with a provisional world-paced set):
  - no slips with 1, 2 and 4 players
  - per-turn model, worst matrix turn: 203 ms overall (I_mixed_scene, 1 player) and 197 ms with 4 players (H_npc_heavy)
  - the per-tick experiment reached 293 ms (H_npc_heavy, 4 players)
  - each cell ran 20 s; there were no long runs at 5 h/day
  - These figures are valid only for that provisional set. They must be re-measured once §6.3 is classified, because moving more systems to world time multiplies their cost by 4.8.

### 6.5 Unresolved decisions (owner)

*(Items 1, 2, 4, 5, 6 and 7 are answered by Q9, §6.6. Item 3 is open: §6.3 B awaits review.)*


1. **Default setting:** is 5 h/day the **default** in host settings, or only the primary target, with the default still 24 h? (Until now, no default had been chosen; §1.1.)
2. **Which settings are offered:** only 5 h and 24 h, or also values in between (for example 6–23 h, untested)? The prototype option still accepts 1–24 h; narrowing it would be a code change, not made.
3. **Approval of every row in §6.3 B**, in particular: combat effects vs diseases inside the effect system, bleeding, stun, first aid and short activities, vehicle movement vs idle vehicle processes, timed events, fuses, fields, and NPC needs vs NPC combat.
4. **"Long activity" list** for the world-time credit (crafting and construction decided; reading, butchery, disassembly, farming, mining, sleep?).
5. **Q1 wording:** P1-6 says solo long activities run "at 1:1 when fast-forward is not agreed". Under Q8 this reads as "at the normal world-time rate", so 4.8× world credit for crafting and construction at the primary target, without fast-forward. Please confirm.
6. **Fast-forward with two clocks:** `F` multiplies both clocks (§4.2 item 4). Confirm, and whether P1-6 reports the fast-forward rate at 5 h/day only or at both settings.
7. **When the clock split is implemented**: it is a separate, measured step (§4.3) that must be scheduled with the owner. The order relative to P1-3 and later prototypes is not decided.

### 6.6 Decision Q9 (owner, 2026-11-29): answers to §6.5 and classification principles

1. **Day length:** 5 h is the **default**. 24 h is the **only** alternative for now. No freely configurable 1–24 h range. *(The prototype option `COOP_REAL_HOURS_PER_DAY` still accepts 1–24 in code; narrowing it is a later code change, not made.)*
2. **Long activities with world-time progress (about 4.8× at 5 h/day):**
   - crafting, construction, reading, butchery, disassembly, farming, mining and sleep
   - players must not be locked into them unnecessarily: existing interruption and cancel behaviour stays
3. **Fast-forward** accelerates world time and long-activity progress, **never** player action pacing. Combat, movement and input are never sped up by the world-time scale or by fast-forward. The unanimous-consent (Q2), solo, danger-stop and disconnect (Q3) rules are unchanged. *(Supersedes §4.2 item 4 and §6.2 "F multiplies both clocks".)*
4. **Classification principles:**
   - combat, attacks, weapon handling and combat reactions: action time
   - monster wandering and non-combat behaviour: world time
   - NPC needs, routine jobs and travel: world time; NPC combat behaviour: action time
   - bleeding and stun: action time
   - diseases and long-term injuries: world time
   - first aid: by whether it is a short action or a long activity
   - player-controlled vehicle movement: action time; passive vehicle processes: world time
   - weather, fire progression, scent decay, sound decay and long-term hordes: world time
   - grenade fuses and other combat countdowns: action time

   These are **design principles, not permission to change code.** They are applied in §6.3 B. **The remaining classifications are not approved** until the owner reviews that table.
5. **Scheduling:** the clock-separation implementation comes **after P1-3 and before networking work** (P1-4). Not started.

### 6.7 Decision Q10 (owner, 2026-11-29): approved classifications and audit requirements

**Approved** (applied in §6.3 B):
1. Monster wandering and NPC travel: action time inside active map areas; world time for off-bubble travel and simulation. Visible or nearby creatures never move 4.8× faster just because they are not aware of a player.
2. Fire: action time inside active map areas; world-time catch-up in unloaded areas.
3. Scent: action time inside active map areas. Active scent trails are not shortened 4.8×.
4. First aid: short procedures (up to one in-game minute) use action time; longer medical procedures get world-time progress. Classified **by procedure type**, not dynamically by player skill.
5. Bleeding, stun, grabs and combat effects: action time.
6. Diseases and long-term healing: world time.
7. Stamina, recoil, aim and combat-related pain effects: action time. Long-term pain and focus recovery: world time.
8. Body temperature, wetness, radiation, addiction and mutation progression: world time.
9. Player-controlled vehicle movement, including autodrive and coasting: action time. Passive parked-vehicle processes: world time.
10. Grenade fuses and tactical combat countdowns: action time.
11. Combat spells, bionics and cooldowns: action time. Power regeneration: world time.
12. Hordes and long-term regional events: world time.
13. Fast-forward stays world-time-only. Action-paced systems must not silently speed up during sleep or fast-forward. Sleeping must not become completely safe: the existing danger detection must interrupt fast-forward, and bleeding and nearby threats keep meaningful consequences.

**Required before the classification is final** (status in `05`):
- every effect type classified (`05a`): core done by category; **mod effects not individually reviewed yet**
- field types individually (`05b` §1)
- timed events, EOCs and countdown items individually, tactical separated from long-term or story (`05b` §2–4); EOCs grouped only, so a per-use review is needed
- off-bubble monster and NPC simulation and area-activation transitions verified (`05` §4)
- a `calendar::once_every()` fix so world-time jumps cannot skip intervals: designed (`05` §3), implemented in the clock step
- gameplay and technical conflicts identified before implementation (`05` §2 and §5)

**Anything not covered by Q8–Q10 stays proposed.** No source code is changed by this decision.

### 6.8 Superseded table

The first proposed table (2026-11-29, before Q10) is replaced by §6.3 B above. Its rows on monster wandering, NPC travel, fire, scent and first aid were proposals that Q10 has now decided. They are kept in git history (commit `2efac5a`).

### 6.9 Combat mode and the two clocks (Q11; see `06`)

- In **exploration mode**, everything in §6.3 B applies unchanged.
- In **shared turn-based combat mode**, action time advances **one action second per resolved round**, not per real second.
  - World time keeps advancing with the resolved rounds: **`S_w` world seconds per resolved round, approved by Q12 #1** (4.8 at 5 h/day, 1 at 24 h/day). *(Was open at Q11.)*
  - World-paced systems do not freeze during combat.
  - Fast-forward is unavailable.
- **Scheduler:** in combat mode, the P1-1 clock releases ticks at the **turn barrier** instead of by real time. Leaving combat re-anchors the clock (as after a pause).
- The action-clock counters required by `05` §2 count **resolved action turns** in both modes, so fuses, bleeding and cooldowns keep their per-action-turn meaning in combat mode.
- **Q7 in combat mode (Q12, `06` §10):** Q7's "player movement and combat in real time at a playable pace" applies to **exploration mode**. In combat mode, action pacing follows resolved rounds. The action/world separation itself is unchanged.
- **Fast-forward stop (Q12 #7):** the shared danger evaluation (threats) and the separate survival interruptions (bleeding etc.) both stop fast-forward. This refines Q10 #13 and replaces the bleed-in-danger-predicate proposal of `05` §5 item 11.
- **Q13 (2026-11-29):** the remaining world-time audits (fire, clouds, venom, monster injuries, drugs, dual-use effects, NPC social timers, mod effects, EOCs, long countdown items) are in `07` §3 with per-item tables in `07a`/`07b`. **All proposed, awaiting review; nothing in them is approved yet.** The fast-forward interruption classification is in `07` §2.

### 6.10 Decision Q14 (owner, 2026-11-29): clock items

- **Fire catch-up: burn-out only** for the initial implementation.
  - Unloaded fires do not spread during catch-up. On reload, elapsed **world** time is accounted for and fires age and burn out accordingly.
  - Uncontrolled propagation and expensive catch-up simulation are avoided.
  - This is an **intentional departure from vanilla's unloaded-area freeze**; it is documented and tested separately. Limited spread may follow later.
- **Gas, smoke, acid:**
  - Tactical clouds use **action time**; their decay never becomes 4.8× faster because of world time.
  - In unloaded areas their decay uses **elapsed action time**, not world time.
  - Gore and persistent residue may use world time where appropriate.
- **Initial classification** (Q14 #5):
  - acute venom and combat poisoning: action
  - long-term poison and prolonged weakening: world
  - short combat drugs: action
  - long-acting medication **and painkillers**: world
  - long-term recovery and healing: world
  - short combat effects: action
  - Dual-purpose effects are inspected before any split; no unnecessary duplicate effect types. Inspected: `07` §7. A per-application clock is recommended instead of splits.
- **NPC social timers:** world (approved).
- **Mod effects:**
  - Review Magiclysm, MindOverMatter and Xedra Evolved first, then the others by impact and usage.
  - Unreviewed mod effects default to **action**, **provisional**.
  - Manually reviewed and automatically pre-classified entries are kept clearly apart. The audit is **not complete** until the entries are reviewed.
- **EOCs:**
  - Review the 167 recurring and 565 delayed EOCs flagged, and in fact all of them, **by purpose, not interval**.
  - Unreviewed EOCs default to **action**, **provisional**.
- **Short tactical devices** (smoke bombs, flares, gas grenades, firecrackers): action (approved).
- **Fast-forward:**
  - Emergencies are never suppressed by personal ignore settings.
  - All consents reset after an emergency interruption.
  - The rules are based on vanilla critical-injury, health and wake-up rules (`07` §6); **no blanket HP threshold**.
- **Audit status levels** (used in `07a`/`07b`):
  - verified vanilla behaviour
  - manually reviewed proposal
  - automatically pre-classified provisional entry
  - unresolved
  - Automatically generated classifications are never treated as reviewed decisions.

### 6.11 Decision Q15 (owner, 2026-11-29)

- Fast-forward emergencies:
  - **first vanilla blood-loss stage** (`hypovolemia` stage 1); a minor bleed below it does not interrupt
  - the **sleeper wake-up pain-spike threshold** (a pain increase of 2 alone does not)
  - per-player evaluation; UI preferences never suppress emergencies
- **Per-application clock override:** approved, to be documented and tested before implementation (`07` §7.2).
- **Monster injuries and internal helpers:** unresolved pending a caller review.
- The read-only manual audits of mod effects (Magiclysm → MindOverMatter → Xedra Evolved) and EOCs (by purpose) are authorised. Results: `07c_mod_effect_review.md`, `07d_eoc_review.md`.
- **Q15 audit progress (`07` §9):** the manual mod-effect review (Magiclysm, MindOverMatter, Xedra Evolved: 967 effect types) and the manual EOC review (484 recurring and 1,024 delayed uses) are done, in `07c` and `07d`. 185 effect types in other mods, 75 mod fields and 21 mod countdown items remain provisional. Proposals and flags await owner review; **nothing in them is approved by the review itself**.
- **Remaining-items review (`07e`, `07` §10):** the 185 effect types of the other 18 mods, 75 mod fields, 21 mod countdown items and the 54 unresolved core effects are reviewed by hand, and the 27 long countdown processes were re-checked against `item.cpp:4832`. No clock item is AUTOMATICALLY PRE-CLASSIFIED any more. 89 rows stay UNRESOLVED; all proposals still await owner review. `07e` §6 adds a multiplayer compatibility assessment kept separate from the clock question.
- **Multiplayer compatibility audit (`08`, read-only):** engine blockers (one active dimension, one bubble, host-only global EOCs, session events and death hooks, host-only content UI, avatar-only progression data), cross-mod defect classes, per-mod ratings and first-release priorities. The clock follow-up (`08a`) leaves 6 UNRESOLVED rows, all encounter-pacing decisions.
