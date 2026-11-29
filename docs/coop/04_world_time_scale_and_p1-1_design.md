# World-time scale requirement and P1-1 scheduler design

- **Status:** requirement recorded 2026-11-28 from the owner's P1-1 authorisation. The design below is what P1-1 implements. The default day length is **not chosen** (see §1.3).
- **Amended 2026-11-29 (decision Q8, §6):** the **primary target is a 5-hour real day** (S_w = 4.8). A 24-hour real day (1:1) stays as an optional slower setting and benchmark baseline. **The 1–5 h range and the 1 h/day target are withdrawn.** Player action pacing stays independent of world time (Q7, §4). Where §1–§5 differ from §6, **§6 wins**. §1–§5 are kept as the record of what was planned and measured in P1-1 and P1-2.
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
- **Fast-forward:** `F` multiplies both clocks, as in §4.2 item 4. It does not change `S_w`.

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

**B. Need separate classification (not decided; owner input needed)**

| System | Mechanism today | Why it is not obvious | Proposed starting point |
|---|---|---|---|
| **Monster AI, non-tactical parts:** regeneration, morale and anger recovery, special-attack cooldowns, pet hunger, reproduction, growth and upgrade | mixed: per-turn in `monster::process_turn` / `process_effects`; reproduction, growth and upgrade are calendar-based (to verify) | Calendar-based parts speed up automatically. Cooldowns are combat-relevant. | cooldowns and morale: action; reproduction, growth, upgrade: world |
| **NPC AI:** combat decisions vs needs, long jobs (camps, crafting, farming), overmap travel, mission timers | combat: `monmove()` per turn; needs: `npc_update_body`; camp jobs: calendar-based (to verify) | One NPC mixes both clocks. Followers fight alongside players. | combat and tactical movement: action; needs, camp work, travel: world |
| **Combat effects:** stun, downed, grabbed, dazed, winded, martial-arts buffs, adrenaline, painkiller onset | **effects**: durations decremented once per turn in `process_effects()` | Effects mix combat states and diseases in one system. Speeding up all effects shortens stun 4.8× in real time; leaving all slows diseases. | combat states: action. Needs a per-effect-type marker, which is data **added**, not content changed. |
| **Bleeding** | effect with per-interval damage | Combat-relevant (bleeding out during a fight; bandaging time) but also a slow wound in the world. | action (combat feel), revisit with first aid |
| **Stun** | effect | as above | action |
| **First aid, bandaging, short activities** | activities with durations | They happen in combat, but they are activities. Crafting-style credit would make bandaging 4.8× faster. | action (short, combat-relevant); needs a list of which activities count as "long" |
| **Vehicle movement:** driving, physics, collisions, fuel use while driving | `vehmove` once per turn | Driving is real-time control. Idle processes (solar and battery charging, engine idling, part degradation) are world-like. | movement and fuel while driving: action; charging and idle: world |
| **Timed events** (`timed_event_manager`) | calendar time points | They speed up automatically. Some are tactical, with short delays after a player action (alarms, traps, robot or monster spawns, flooding, collapses). | review each event type; tactical ones: action |
| **Item countdowns and fuses** (grenades, explosives, timers) | calendar-based countdown point (to verify) | A fuse would burn 4.8× faster in real time. That is combat-critical. | action |
| **Active item processing** (torches, lamps, battery drain, charging) | per call in `process_items()` | Light sources during a fight vs long-term charging. | per item use; probably action for light and tools in use, world for charging |
| **Fields:** fire spread and burn-out, smoke, gas, acid | per call in `process_fields()` (field age per turn) | Fire is combat-relevant while fought, but burning down a building takes world time. | action, revisit |
| **Stamina, pain decay, morale, focus** | per turn (`process_turn`, `update_stamina`); morale per update | Stamina is combat-relevant. Morale and focus are slow. | stamina, pain: action; morale, focus: world |
| **Body temperature, wetness, frostbite** | `update_bodytemp()` per turn | Exposure during a long trek is world-like, but it is evaluated every turn. | world, with the interval form |
| **Radiation, addiction, mutation progression** | `update_body` and effects | slow processes | world |
| **Recurring EOCs** (effect_on_condition with recurrence) | calendar-scheduled | They speed up automatically. Content uses EOCs for both slow and tactical effects. | review recurring EOCs in content (read-only audit) |
| **Spells:** cast time, cooldowns, effect durations | moves; cooldowns per turn; durations via effects | as combat effects | action |
| **Scent and sound decay** | per call in `do_turn()` | Affects how monsters track players in combat. | action |
| **Hordes, mongroups, overmap NPCs, spawning, despawn** | per call or calendar (`move_hordes`, `process_mongroups` daily) | world-level behaviour; the speed of approaching hordes affects difficulty | world (as §4.3) |
| **Plants, crops, farming** | calendar-based (to verify) | automatic | world |
| **`calendar::once_every()` checks** | modulo of the calendar turn, called once per `do_turn()` | Advancing the calendar by more than 1 turn per call skips checks (P1-2 report §6). Every caller inherits the clock of the code that calls it. | replace with "did a boundary pass in (from, to]" for world-paced callers |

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

1. **Default setting:** is 5 h/day the **default** in host settings, or only the primary target, with the default still 24 h? (Until now, no default had been chosen; §1.1.)
2. **Which settings are offered:** only 5 h and 24 h, or also values in between (for example 6–23 h, untested)? The prototype option still accepts 1–24 h; narrowing it would be a code change, not made.
3. **Approval of every row in §6.3 B**, in particular: combat effects vs diseases inside the effect system, bleeding, stun, first aid and short activities, vehicle movement vs idle vehicle processes, timed events, fuses, fields, and NPC needs vs NPC combat.
4. **"Long activity" list** for the world-time credit (crafting and construction decided; reading, butchery, disassembly, farming, mining, sleep?).
5. **Q1 wording:** P1-6 says solo long activities run "at 1:1 when fast-forward is not agreed". Under Q8 this reads as "at the normal world-time rate", so 4.8× world credit for crafting and construction at the primary target, without fast-forward. Please confirm.
6. **Fast-forward with two clocks:** `F` multiplies both clocks (§4.2 item 4). Confirm, and whether P1-6 reports the fast-forward rate at 5 h/day only or at both settings.
7. **When the clock split is implemented**: it is a separate, measured step (§4.3) that must be scheduled with the owner. The order relative to P1-3 and later prototypes is not decided.
