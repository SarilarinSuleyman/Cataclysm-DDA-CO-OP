# Remaining audits: driver timeout, fast-forward interruptions, world-time items (decision Q13)

- **Status:**
  - Audit for the owner's decision Q13 (2026-11-29), with follow-up audits for **Q14** (§5–§8).
  - Planning only; **no source code or game data changed**.
  - The braking measurement in §5 used a throwaway test built **outside the repository** (scratchpad), linked against the existing build.
- **Source:** upstream `5ade8a3`.
- **Decisions Q13 #1–#4** are recorded in `06` §11.
- **This document covers:**
  - **§1** the driver-timeout audit (Q13 #5: report before deciding)
  - **§2** the fast-forward interruption classification (Q13 #6)
  - **§3** the remaining world-time audits (Q13 #7), with per-item appendices `07a_effect_audit.md` and `07b_eoc_countdown_audit.md`
- **Every classification below is proposed** unless an earlier decision (Q8–Q13) is quoted.

---

## 1. Driver timeout behaviour (Q13 #5): vanilla audit and options

### 1.1 Vanilla vehicle control (verified)

| Aspect | Code | Behaviour |
|---|---|---|
| Driver input | `vehicle::pldrive()` (`vehicle_move.cpp:1600–1720`) | Inputs are **one-shot changes**, not held states. Steering calls `turn( delta )` (15° per step) and **costs moves**, with a fumble chance from skill and proficiency. Accelerate and brake change the **cruise target** by ±400 units (4 mph) per press: `cruise_thrust( -acceleration * 400 )`. |
| Per-turn motion | `map::vehmove()` → `vehicle::gain_moves()` (`map_vehicle.cpp:420`, `vehicle.cpp:6730–6760`), then `vehproceed()` | Every turn: drag and rolling-resistance slowdown is applied. **If the player controls the vehicle and cruise target ≠ velocity**, `thrust()` pushes toward the target. Otherwise the vehicle coasts and slows; below the slowdown it **stops** (`stop()`). |
| Who gets cruise control | `pl_control = player_is_driving_this_veh()` (`vehicle.cpp:310–321`) checks **`get_player_character()` only**; the code has "cruise control TODO: enable for NPC?" | ⚠ **Multiplayer finding:** a vehicle driven by players 2–4 (npc-backed) gets **no cruise control** today. It coasts to a stop unless that player keeps accelerating. This must be fixed for co-op driving, independently of timeouts. |
| Heading | `face` / `turn_dir` | Kept until the next steering input. Without input the vehicle goes straight; there is no lane keeping. |
| Losing control | `vehicle_move.cpp:2514–2530`: after an impact, a roll against Dex and driving skill can **swerve** the vehicle (random turn) | Skidding: `thrust()` refuses to accelerate while skidding; ice raises the chance. |
| Driver incapacitated | `controlling_vehicle = false` on sleep, unconsciousness and various exits (`character.cpp:560`, `map_vehicle.cpp:1217–1230`, `vehicle_use.cpp`) | `pl_control` becomes false, so the vehicle **coasts and slows to a stop** (no cruise). |
| A vanilla "wait" while driving | the player passes the turn (`pause`) | cruise control **keeps** the target speed; heading unchanged |

### 1.2 Options for a driver who times out (connected but inactive, or disconnected)

| Option | Implementation in vanilla terms | Safety | Compatibility | Consequences |
|---|---|---|---|---|
| **A. Continue the last input** | Re-apply the last `pldrive()` delta each round (another 15° turn or another ±4 mph) | ❌ worst: the vehicle circles or accelerates to its maximum | ❌ not a vanilla concept: inputs are one-shot | uncontrolled spirals or runaway speed; not recommended |
| **B. Keep current momentum, no new input** | Exactly a vanilla "wait": the cruise target and heading are kept | ⚠ The vehicle keeps its set speed in a straight line. At 30 s per round that is still one game second per round, but nobody steers. Collisions with whatever is ahead are likely within a few rounds at road speed. | ✅ identical to vanilla waiting | Needs cruise control for npc-backed drivers (§1.1 finding), or players 2–4 coast instead of cruise. |
| **C. Controlled braking** | Each auto-resolved round applies one brake step: `cruise_thrust( −400 )` toward 0, the same as one brake press per second. `thrust()` then decelerates with the vehicle's real brakes. | ✅ safest: bounded stopping distance, no steering | ✅ uses only existing vanilla actions (a brake press); no new physics | The vehicle may stop in a dangerous spot (in a horde). Brake effectiveness and skidding follow vanilla rules. Braking on ice can still skid (vanilla). |

### 1.3 Recommendation (for approval)

- **Auto-resolved rounds** (timeout, inactive, disconnected): **option C**, controlled braking with one vanilla brake step per round, until stopped. Steering is unchanged.
  - It is the only option that bounds the harm of an unattended moving vehicle.
  - It uses only actions a player could take.
  - It matches the approved principle "threatened players hold position" (Q13 #1): a stopped vehicle is the vehicle form of holding position.
- **An explicit "wait" or "end round" by the driver:** vanilla behaviour, option B (keep cruise and heading). The player chose it.
- **Required either way:** cruise control for npc-backed drivers (`pl_control` is avatar-only). That is a co-op correctness fix, to be scheduled with the combat-mode prototype.
- **Open:**
  - Should option C also apply in **exploration mode**, when a driver disconnects (Q3: the character stays in the world)? Today the vehicle would cruise on (avatar) or coast (others). Proposed: yes, the same controlled braking.
  - Brake strength: one 4 mph step per round, or a stronger "emergency brake" of several steps?

## 2. Conditions that interrupt shared fast-forward (Q13 #6)

**Basis (verified):** vanilla already has an interruption system for long activities.
- `distraction_type` (`player_activity.h`) has 19 causes. Each raises `cancel_activity_or_ignore_query()` or appears in `player_activity::get_distractions()` (`player_activity.cpp:505–545`).
- Players can **ignore** individual causes per activity (`is_distraction_ignored`).
- Sleep has separate wake-up paths: `Character::wake_up()` from noise (`sounds.cpp`), damage or pain (`character_health.cpp`), alarms and effects (`player_hardcoded_effects.cpp`), and suffering (`suffer.cpp`).

**Proposed rules:**
- Shared fast-forward is interrupted for **everyone** when **any** player meets an **emergency** condition, evaluated by the host for that player.
- **Notices** are shown but do **not** stop fast-forward.
- **Ordinary long-term survival processes** do neither.
- Q12 #7: hostile threats use the **shared danger evaluation**; the others are **survival interruptions**, which are separate and never depend on hostile detection.

| # | Condition | Vanilla source | Class | Proposed threshold | Group |
|---|---|---|---|---|---|
| 1 | Hostile threat detected | `hostile_spotted_far/near` from `mon_info_update()` | **Emergency** | that player's own Safe Mode conditions (Q12 #3), which also start combat mode | danger evaluation |
| 2 | Direct attack on a player (hit or damage from any source) | `attacked` (`character_health.cpp:3047–3054`) | **Emergency** | any damage from a creature, trap or projectile | danger evaluation |
| 3 | Bleeding | `bleed` effect (`05a`) | **Emergency** | any active `bleed` at an intensity that harms (proposed: every intensity, because vanilla bleeding always harms) | survival |
| 4 | Acute poisoning or dangerous health state | `poison`, `badpoison`, `venom_dmg`, `paralyzepoison`, `hypovolemia`, `lung_collapse`, `motor_seizure`, `asthma` (`asthma` distraction), `oxygen` (suffocating) | **Emergency** | the effect is active, or HP below a critical share (proposed: any body part ≤ 25%) | survival |
| 5 | Pain spike | `pain` (`character_health.cpp:289`, "Ouch, something hurts!") | **Emergency** | the vanilla trigger (a sudden increase), not the pain level | survival |
| 6 | Fire and environmental hazards at the player's position | `dangerous_field` (`player_activity.cpp:512`); `onfire`; smoke, tear gas, toxic gas, acid fields | **Emergency** | the vanilla "dangerous field" check (a field that would harm the player) | survival |
| 7 | Extreme temperature | `temperature` (overheating or freezing, `player_activity.cpp:536–539`) | **Emergency** | vanilla danger levels only (not ordinary cold or warm) | survival |
| 8 | Starvation or dehydration **risk** | `hunger` / `thirst` ("at risk of starving", "dangerously dehydrated", `player_activity.cpp:524–529`) | **Emergency** | vanilla danger thresholds only | survival |
| 9 | Vehicle crash or loss of control | `vehicle_move.cpp:2514–2530` (lose control), collisions in `vehproceed`, skidding | **Emergency** | a collision with damage, loss of control, or skidding of a vehicle a player is in | survival |
| 10 | Wake-up events | `Character::wake_up()` callers: noise (`sounds.cpp`), damage, pain, alarm, suffering | **Emergency** | any event that wakes a sleeping player by vanilla rules | survival |
| 11 | Motion alarm, alarm clock | `motion_alarm`, `noise` (alarms) | **Emergency** | vanilla | survival |
| 12 | Withdrawal attack | `withdrawal` (`suffer.cpp:440`) | Notice | — (a vanilla distraction, but a long-term process) | — |
| 13 | Mutation | `mutation` (`mutation.cpp:2091`) | Notice | — | — |
| 14 | Weather change | `weather_change` (`weather.cpp:1062`) | Notice | lightning or acid rain hitting a player falls under 6 | — |
| 15 | NPC wants to talk | `talked_to` | Notice | — | — |
| 16 | Portal storm, EOC-driven distraction | `portal_storm_popup`, `eoc` | **Emergency** (content-defined danger) | as the content requests | survival |
| 17 | Craft step complete | `craft_step_complete` | none | a per-player activity event | — |
| 18 | Ordinary hunger, thirst, fatigue, disease progression, rot, healing | `update_body` | **None** | — | — |
| 19 | Any other negative effect | effects | **None** unless listed above | Q13 #6: "do not stop fast-forward for every negative status effect" | — |

**Open:**
1. **Per-player ignore choices** (vanilla `is_distraction_ignored`): should a player's "ignore this distraction" for their own activity also suppress the **shared** fast-forward stop for that cause? Proposed:
   - yes for notices and their own activity
   - **no** for emergencies 1–4 and 9–10, which always stop shared fast-forward
2. **HP threshold** in item 4 (25% proposed).
3. Should a stop from a survival interruption (not a threat) **restart fast-forward automatically** once cleared, or require consent again? Q3/P1-6 say consent resets on a disconnect; for interruptions, proposed: consent resets as well.

## 3. Remaining world-time audits (Q13 #7)

Each item has five parts: vanilla behaviour, proposed clock, why, consequences, and open questions. Per-item rows are in the appendices.

### 3.1 Fire behaviour and catch-up in unloaded areas

- **Vanilla (verified):**
  - Active areas: `field_processor_fd_fire()` (`map_field.cpp:963`) runs once per `process_fields()` call. Fire ages by `+1 turn` per call (`field.cpp:114`); its "legacy" decay rolls intensity down when `dice( 2, age ) > half_life` (30 min).
  - It spreads to flammable neighbours, burns items, terrain and furniture, and produces smoke and hot air, all affected by wind (`windpower`) and shelter.
  - Unloaded areas: **frozen**. `map::actualize()` does not process fire. `decay_cosmetic_fields()` applies only to fields with `accelerated_decay` (30 core types: gore, liquids), **not fire**.
- **Proposed:** action time inside active areas; world-time catch-up in unloaded areas. Approved: Q10 #2.
- **Catch-up rule options** (decision needed):
  - **(a) Burn-out only:** on load, age each fire by the elapsed world time and drop intensity by the legacy rule; no spread. ✅ cheap, no surprise destruction. ❌ A fire left in a building simply goes out.
  - **(b) Bounded spread:** simulate `process_fields()` for up to N turns (e.g. 60), then burn-out. ⚠ CPU spike on load, partial realism.
  - **(c) Fuel-limited spread:** compute the connected flammable region and burn it fully. ❌ complex, and a large load spike.
  - **Proposed: (a)**, because it preserves content (nothing burns that vanilla would not have burnt while loaded) and has no load spikes.
- **Why:** fire is a combat tool and an immediate hazard (action); unloaded fires are frozen today, so any catch-up is new.
- **Consequences:**
  - CPU inside the bubble stays 1:1.
  - In combat mode, fire advances 1 action second per round (not 4.8).
  - Catch-up changes vanilla even at 24 h/day (today unloaded fires never change).
  - Multiplayer: an area unloaded and reloaded by another player's movement shows fires already burnt down.
- **Open:**
  - choose (a), (b) or (c)
  - whether smoke and hot air produced by fire follow the fire (action), which is proposed

### 3.2 Gas, smoke and acid clouds

- **Vanilla (verified):**
  - Gases spread per call via `spread_gas()` (`map_field.cpp:276`, `percent_spread`, outdoor age speed-up).
  - They **decay on a calendar `decay_time`** set from `half_life` (`field.cpp:101–125`).
  - Acid (`fd_acid`, half-life 2 min) and other liquids also decay on the calendar.
  - Unloaded clouds are frozen. On load only `accelerated_decay` fields decay (`map_contextual.cpp:1843–1858`).
  - Per-field half-lives and effects are in `05b` §1.
- **Proposed:**
  - **Tactical clouds** (31 core: tear gas, toxic gas, smoke, extinguisher, electricity, webs, acid, darkness, spores, bee swarm, …): **action** inside active areas, like fire.
  - **Gore and residue** (16): world.
  - **Heated or cooled air** (9): action for spread, world for the temperature effect.
  - **Ambient, story and mod fields** (26 core + 75 mod): per field.
- **Why:** tactical clouds are weapons or immediate hazards, like fire (Q10 #2's reasoning).
- **Consequences:**
  - ⚠ **Without a change, calendar-based decay makes a tear-gas cloud clear 4.8× faster** in real time at 5 h/day, while its spread stays at action pace. So these fields need an action-clock `decay_time`.
  - In combat mode they decay 1 s per round.
  - For unloaded areas, the proposal is the same as fire (a): age and decay on load; no spread.
- **Open:** approve action for the 31 tactical clouds, and the catch-up rule for unloaded clouds.

### 3.3 Venom, monster injuries, drugs, dual-use effects

- **Vanilla:** per item in `07a` (applied by, C++ users, durations, ticks). All are effects: duration per call, ticks on a calendar modulo.
- **Proposed** (per item in `07a`, summary):
  - **venom and poison (10):** acute attack poisons → **action**; long weakening (`venom_weaken`, 5 h) → **world**
  - **monster injuries (`maimed_*`, 12):** **action** if timed; **neutral** if permanent until healed. The application sites must be checked.
  - **drugs and medication (80):** fast combat drugs (adrenaline, stimpack, RX injectors) → **action**; long-acting medication (antibiotics, antidepressants, sedatives, melatonin, serums) → **world**; intoxication → **world**; painkillers → **world (proposed)**
  - **dual-use (15:** blindness, deafness, nausea, hypovolemia, seizure, invisibility, levitation, …): **split per cause** or one clock
- **Why:** each follows the clock of the thing it interacts with (combat or long-term body state).
- **Consequences:** world-paced medication matches disease pace (a 12 h antibiotic course is 2.5 real hours at 5 h/day). Action-paced combat drugs keep their real-time feel.
- **Open:**
  - the splitting approach for dual-use effects, which **adds** effect types (a content change)
  - painkiller onset: action or world
  - whether venoms are combat effects (#5) or diseases (#6)

### 3.4 NPC social timers (59 core)

- **Vanilla:** effects set by dialogue (`talk_topic`), NPC AI and missions (`asked_to_train`, `asked_for_item`, `socialized_recently`, quest markers, vendor timers…). Durations come from dialogue JSON (often hours); they count down per call.
- **Proposed:** **world**.
- **Why:** NPC routines, jobs and needs are world-paced (Q10). Dialogue cooldowns gate how often an NPC can be asked per world day.
- **Consequences:**
  - At 5 h/day, an "asked recently" cooldown of 6 h expires after 75 real minutes.
  - In combat mode it advances 4.8 s per round.
  - Multiplayer: per-NPC timers are shared by all players (one NPC state), as in vanilla.
- **Open:** confirm world; whether any timer is meant as a real-time anti-spam guard (none found).

### 3.5 Mod effects (1,158)

- **Vanilla:** per item in `07a` (evidence generated: references, C++ users, durations).
- **Proposed:** pre-sorted by keyword, source and duration: 464 action, 182 world, 26 cooldowns follow their ability, 486 need review. **Not hand-reviewed.**
- **Why:** mods define their own semantics; only a per-mod review can classify them reliably.
- **Consequences:** mods are preserved (decision). A mod effect left unclassified defaults to its vanilla mechanism: the calendar for ticks, per call for duration. That gives mixed results at 5 h/day.
- **Open:**
  - **review order:** propose by size and dependency (Magiclysm, MindOverMatter and Xedra Evolved first: 973 of the 1,158)
  - **default for unclassified effects:** proposed **action** for duration and ticks, so nothing silently runs 4.8× faster; then reviewed

### 3.6 EOCs and scripted events

- **Vanilla:** recurring EOCs (484) and delayed EOCs (`time_in_future`, 1,024 uses) are calendar-scheduled. Timed events (20 types, `05b` §2) likewise.
- **Proposed** (per item in `07b`):
  - recurring EOCs:
    - ≤ 1 min (polls and tactical): **action**; 114 rows, 39 of them in core
    - **world**: 203 rows, 84 in core. That covers ≥ 1 h, plus 1–60 min without hurt, spawn, cast or explode operations.
    - review: 167 rows. That covers 1–60 min with tactical operations, and computed recurrences.
  - delayed EOCs: ≤ 1 min → **action** (342 uses); > 15 min → **world** (117); the rest review (565)
- **Why:** EOCs inherit the clock of what they simulate: a 1-second poll that applies bleed damage is tactical; a 3-day mutation step is long-term.
- **Consequences:**
  - CPU: world-paced EOCs fire 4.8× more often per real second.
  - A per-second poll moved to world would fire 4.8 times per second (CPU and gameplay), hence action.
  - Content preserved: only the scheduler's clock changes.
- **Open:** the review list (`07b`: 167 recurring and 565 delayed rows marked review); the default for unreviewed EOCs (proposed: **action**, as for mod effects).

### 3.7 Long-duration countdown items

- **Vanilla:** `countdown_point = calendar::turn + countdown_interval`, firing at `calendar::turn >= countdown_point` (`item.cpp:183, 4832`). 27 core long processes: fermenting, curing, drying, sourdough, tanning, adobe and others (30 minutes to 50 days).
- **Proposed:** **world** for long processes; **action** for the 4 short tactical devices (smoke bomb, flare, gas grenade, firecracker; ≤ 5 min). Per item in `07b` §3.
- **Why:** these are like item rot or crafting (world, Q8/Q9).
- **Consequences:** they finish 4.8× sooner per real second, consistent with rot. Already automatic, because they are calendar-based. Only the short tactical devices need moving to the action clock.
- **Open:** confirm that the 4 short devices are "tactical countdowns" (Q10 #10 names fuses).

## 4. Summary of decisions still needed

1. Driver timeout: approve §1.3 (controlled braking for auto-resolved rounds; vanilla for explicit waits; cruise control for npc-backed drivers).
2. Fast-forward interruption table §2, and its three open points.
3. Fire catch-up rule (§3.1).
4. Tactical clouds as action, and their unloaded catch-up (§3.2).
5. Venom, monster injuries, drugs, dual-use (§3.3).
6. NPC social timers as world (§3.4).
7. Mod effects: review order and the default for unreviewed effects (§3.5).
8. EOCs: review list and default (§3.6).
9. Short tactical countdown devices (§3.7).

---

## 5. Braking test for timed-out drivers (Q14 #1)

**Method:**
- A throwaway test (not in the repository) was linked against the current build.
- Each vehicle is spawned undamaged with full fuel on a clear map, in vanilla control mode (`IN_CONTROL_OVERRIDE`, i.e. avatar-equivalent cruise control), at the start speed.
- Each **round is one game turn**: the strategy's input, then `map::vehmove()` and `vehicle::idle()`.
- Distance is measured in tiles, and the vehicle is moved back each turn so it stays on the map.
- Pavement and thick ice; seed `20261129`.
- **Strategies:**
  - vanilla **wait** (keep the cruise target)
  - **coast** (no control; what a player 2–4 or an incapacitated driver gets today)
  - **one brake step per round** of 4, 8 or 16 mph (`cruise_thrust( −step )`)
  - **full brake** (cruise target set to 0 once; vanilla `thrust()` then brakes with the vehicle's real brakes every turn)
- `+` = not stopped within the limit.
- The bicycle has no rider (muscle engine), so it does not move.

### 5.1 Pavement

| vehicle | start mph | vanilla wait: tiles in 30 rounds | coast (no control): rounds / tiles | **4 mph step**: rounds / tiles / skid | 8 mph step: rounds / tiles | 16 mph step: rounds / tiles | full brake (target 0): rounds / tiles / skid / max decel mph per round |
|---|---|---|---|---|---|---|---|
| bicycle | 10 | 0 | 2 / 0 | 1 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| bicycle | 14 | 0 | 2 / 0 | 1 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 14.31 |
| scooter | 10 | 74 | 2 / 0 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| scooter | 30 | 224 | 8 / 15 | 7 / 19 / - | 3 / 4 | 1 / 0 | 1 / 0 / - / 30 |
| scooter | 40 | 301 | 8 / 21 | 11 / 53 / - | 6 / 28 | 3 / 10 | 1 / 0 / - / 40.28 |
| motorcycle | 10 | 74 | 2 / 0 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| motorcycle | 30 | 224 | 10 / 21 | 7 / 19 / - | 3 / 4 | 1 / 0 | 1 / 0 / - / 30 |
| motorcycle | 60 | 449 | 13 / 67 | 15 / 103 / - | 7 / 40 | 3 / 10 | 1 / 0 / - / 60 |
| motorcycle | 72 | 539 | 9 / 52 | 19 / 169 / - | 10 / 88 | 5 / 38 | 2 / 1 / - / 63.06 |
| car | 10 | 74 | 9 / 7 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| car | 30 | 224 | 11 / 35 | 7 / 19 / - | 3 / 4 | 1 / 0 | 1 / 0 / - / 30 |
| car | 60 | 448 | 13 / 85 | 15 / 103 / - | 7 / 40 | 3 / 10 | 2 / 4 / - / 36.42 |
| car | 100 | 745 | 19 / 170 | 25 / 297 / - | 13 / 153 | 6 / 58 | 4 / 25 / - / 35.61 |
| car_sports | 10 | 74 | 8 / 5 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| car_sports | 30 | 223 | 9 / 24 | 7 / 18 / - | 3 / 3 | 1 / 0 | 1 / 0 / - / 30 |
| car_sports | 60 | 448 | 16 / 106 | 15 / 102 / - | 7 / 39 | 3 / 9 | 1 / 0 / - / 60 |
| car_sports | 100 | 747 | 22 / 206 | 25 / 297 / - | 12 / 129 | 6 / 57 | 2 / 9 / - / 55.87 |
| suv | 10 | 74 | 11 / 9 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| suv | 30 | 223 | 8 / 20 | 7 / 18 / - | 3 / 3 | 1 / 0 | 1 / 0 / - / 30 |
| suv | 60 | 448 | 14 / 89 | 15 / 102 / - | 7 / 39 | 3 / 9 | 2 / 3 / - / 38.42 |
| suv | 100 | 746 | 29 / 214 | 25 / 297 / - | 12 / 129 | 6 / 57 | 3 / 21 / - / 37.08 |
| humvee | 10 | 74 | 23 / 26 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| humvee | 30 | 223 | 16 / 59 | 7 / 18 / - | 3 / 3 | 1 / 0 | 1 / 0 / - / 30 |
| humvee | 60 | 447 | 19 / 120 | 15 / 102 / - | 7 / 39 | 3 / 9 | 3 / 6 / - / 28.61 |
| humvee | 100 | 745 | 35 / 394 | 25 / 297 / - | 12 / 129 | 6 / 57 | 4 / 32 / - / 29.01 |
| ambulance | 10 | 74 | 16 / 20 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| ambulance | 30 | 222 | 17 / 54 | 7 / 17 / - | 3 / 3 | 1 / 0 | 1 / 0 / - / 30 |
| ambulance | 60 | 447 | 18 / 104 | 15 / 101 / - | 7 / 38 | 3 / 8 | 2 / 2 / - / 37.82 |
| ambulance | 98 | 735 | 28 / 261 | 25 / 296 / - | 13 / 152 | 6 / 56 | 3 / 20 / - / 36.3 |
| flatbed_truck | 10 | 77 | 41 / 54 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| flatbed_truck | 30 | 218 | 23 / 75 | 7 / 16 / - | 3 / 5 | 2 / 0 | 2 / 0 / - / 26.39 |
| flatbed_truck | 60 | 442 | 35 / 173 | 15 / 98 / - | 7 / 35 | 3 / 6 | 3 / 4 / - / 26.01 |
| flatbed_truck | 95 | 706 | 35 / 378 | 24 / 269 / - | 12 / 125 | 6 / 53 | 5 / 29 / - / 26.73 |
| schoolbus | 10 | 75 | 19 / 20 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| schoolbus | 30 | 221 | 17 / 57 | 7 / 16 / - | 3 / 3 | 2 / 0 | 2 / 0 / - / 27.31 |
| schoolbus | 60 | 444 | 21 / 136 | 15 / 100 / - | 7 / 37 | 3 / 8 | 3 / 6 / - / 26.67 |
| schoolbus | 95 | 702 | 39 / 394 | 24 / 271 / - | 12 / 127 | 6 / 55 | 4 / 29 / - / 27.43 |
| semi_truck | 10 | 76 | 11 / 12 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| semi_truck | 30 | 220 | 15 / 54 | 7 / 16 / - | 3 / 4 | 1 / 0 | 1 / 0 / - / 30 |
| semi_truck | 60 | 444 | 22 / 146 | 15 / 99 / - | 7 / 36 | 3 / 6 | 3 / 3 / - / 29.08 |
| semi_truck | 100 | 741 | 30 / 327 | 25 / 294 / - | 12 / 126 | 6 / 54 | 4 / 29 / - / 29.49 |
| apc | 10 | 76 | 14 / 15 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| apc | 30 | 226 | 11 / 32 | 7 / 21 / - | 3 / 6 | 2 / 0 | 2 / 0 / - / 28.38 |
| apc | 60 | 449 | 20 / 139 | 15 / 105 / - | 7 / 42 | 3 / 13 | 3 / 11 / - / 27.56 |
| apc | 72 | 541 | 23 / 169 | 19 / 171 / - | 10 / 90 | 5 / 40 | 3 / 18 / - / 27.97 |
| tractor_plow | 10 | 74 | 12 / 9 | 2 / 0 / - | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| tractor_plow | 30 | 224 | 19 / 69 | 7 / 19 / - | 3 / 4 | 1 / 0 | 1 / 0 / - / 30 |
| tractor_plow | 60 | 449 | 32 / 195 | 15 / 103 / - | 7 / 40 | 3 / 10 | 2 / 2 / - / 44.66 |
| tractor_plow | 100 | 748 | 50 / 347 | 25 / 298 / - | 12 / 130 | 6 / 58 | 3 / 17 / - / 41.8 |

### 5.2 Thick ice (`t_ice_sh_thick`)

| vehicle | start mph | vanilla wait: tiles in 30 rounds | coast (no control): rounds / tiles | **4 mph step**: rounds / tiles / skid | 8 mph step: rounds / tiles | 16 mph step: rounds / tiles | full brake (target 0): rounds / tiles / skid / max decel mph per round |
|---|---|---|---|---|---|---|---|
| bicycle | 10 | 0 | 2 / 0 | 2 / 0 / - | 2 / 0 | 2 / 1 | 2 / 0 / - / 9.26 |
| bicycle | 14 | 0 | 2 / 0 | 2 / 0 / - | 2 / 1 | 2 / 0 | 2 / 0 / - / 11.99 |
| scooter | 10 | 35 | 2 / 0 | 2 / 0 / SKID | 1 / 0 | 2 / 0 | 1 / 0 / - / 10 |
| scooter | 30 | 35 | 18 / 33 | 4 / 6 / SKID | 5 / 7 | 4 / 7 | 4 / 6 / SKID / 12.65 |
| scooter | 40 | 36 | 10 / 20 | 4 / 9 / SKID | 5 / 9 | 5 / 9 | 5 / 9 / SKID / 17.73 |
| motorcycle | 10 | 39 | 2 / 0 | 2 / 0 / - | 1 / 0 | 1 / 0 | 2 / 0 / SKID / 7.55 |
| motorcycle | 30 | 40 | 10 / 28 | 4 / 7 / SKID | 4 / 7 | 4 / 7 | 4 / 7 / SKID / 10.61 |
| motorcycle | 60 | 50 | 7 / 34 | 6 / 28 / SKID | 7 / 28 | 6 / 24 | 9 / 37 / SKID / 17.68 |
| motorcycle | 72 | 60 | 14 / 65 | 8 / 35 / SKID | 6 / 32 | 7 / 33 | 32 / 76 / SKID / 21.37 |
| car | 10 | 26 | 32 / 20 | 3 / 2 / SKID | 1 / 0 | 3 / 2 | 1 / 0 / - / 10 |
| car | 30 | 22 | 9 / 24 | 6 / 17 / SKID | 7 / 17 | 6 / 17 | 7 / 17 / SKID / 5.87 |
| car | 60 | 101 | 17 / 110 | 11 / 60 / SKID | 13 / 67 | 13 / 70 | 11 / 61 / SKID / 8.07 |
| car | 96 | 245 | 18 / 170 | 19 / 180 / SKID | 17 / 147 | 17 / 154 | 19 / 167 / SKID / 11.64 |
| car_sports | 10 | 36 | 7 / 6 | 2 / 0 / - | 1 / 0 | 1 / 0 | 3 / 2 / SKID / 4.67 |
| car_sports | 30 | 65 | 9 / 29 | 7 / 20 / SKID | 7 / 18 | 7 / 17 | 6 / 17 / SKID / 5.88 |
| car_sports | 60 | 93 | 12 / 73 | 13 / 84 / SKID | 15 / 82 | 11 / 61 | 16 / 90 / SKID / 8.31 |
| car_sports | 100 | 211 | 24 / 268 | 19 / 190 / SKID | 19 / 177 | 21 / 154 | 26 / 252 / SKID / 10.87 |
| suv | 10 | 24 | 8 / 5 | 2 / 0 / - | 1 / 0 | 3 / 2 | 3 / 2 / SKID / 4.68 |
| suv | 30 | 35 | 11 / 35 | 7 / 18 / SKID | 7 / 18 | 8 / 20 | 6 / 17 / SKID / 5.89 |
| suv | 60 | 84 | 17 / 121 | 13 / 67 / SKID | 11 / 62 | 12 / 79 | 11 / 64 / SKID / 7.94 |
| suv | 100 | 278 | 16 / 144 | 20 / 208 / SKID | 16 / 151 | 24 / 266 | 17 / 171 / SKID / 11.08 |
| humvee | 10 | 33 | 23 / 28 | 3 / 0 / SKID | 2 / 0 | 4 / 3 | 4 / 3 / SKID / 2.8 |
| humvee | 30 | 38 | 28 / 83 | 11 / 31 / SKID | 13 / 36 | 11 / 32 | 15 / 39 / SKID / 3.51 |
| humvee | 60 | 198 | 37 / 257 | 19 / 119 / SKID | 21 / 138 | 24 / 170 | 22 / 138 / SKID / 4.71 |
| humvee | 100 | 269 | 41 / 403 | 48 / 399 / SKID | 36 / 333 | 25 / 254 | 36 / 369 / SKID / 6.36 |
| ambulance | 10 | 43 | 13 / 16 | 2 / 0 / - | 4 / 4 | 1 / 0 | 1 / 0 / - / 10 |
| ambulance | 30 | 39 | 16 / 55 | 12 / 38 / SKID | 11 / 31 | 11 / 32 | 18 / 43 / SKID / 3.67 |
| ambulance | 60 | 141 | 20 / 128 | 30 / 155 / SKID | 20 / 118 | 32 / 175 | 25 / 154 / SKID / 5.68 |
| ambulance | 100 | 249 | 24 / 204 | 48 / 327 / SKID | 25 / 211 | 28 / 252 | 26 / 252 / SKID / 9.06 |
| flatbed_truck | 10 | 8 | 18 / 25 | 2 / 0 / - | 4 / 7 | 2 / 0 | 4 / 7 / SKID / 2.68 |
| flatbed_truck | 30 | 33 | 23 / 84 | 11 / 33 / SKID | 11 / 33 | 13 / 35 | 12 / 35 / SKID / 3.35 |
| flatbed_truck | 60 | 150 | 20 / 128 | 37 / 197 / SKID | 40 / 190 | 20 / 122 | 26 / 182 / SKID / 4.4 |
| flatbed_truck | 95 | 272 | 37 / 368 | 33 / 317 / SKID | 35 / 355 | 31 / 295 | 37 / 387 / SKID / 5.75 |
| schoolbus | 10 | 26 | 19 / 26 | 2 / 0 / - | 2 / 0 | 2 / 0 | 2 / 0 / - / 8.25 |
| schoolbus | 30 | 37 | 22 / 82 | 14 / 37 / SKID | 11 / 32 | 11 / 33 | 11 / 32 / SKID / 3.6 |
| schoolbus | 60 | 130 | 26 / 176 | 25 / 163 / SKID | 27 / 171 | 18 / 110 | 25 / 169 / SKID / 4.77 |
| schoolbus | 95 | 286 | 34 / 313 | 34 / 355 / SKID | 28 / 279 | 32 / 257 | 31 / 295 / SKID / 6.27 |
| semi_truck | 10 | 44 | 24 / 27 | 2 / 0 / - | 2 / 0 | 4 / 6 | 2 / 0 / - / 8.83 |
| semi_truck | 30 | 33 | 16 / 58 | 10 / 31 / SKID | 10 / 30 | 10 / 30 | 10 / 29 / SKID / 3.85 |
| semi_truck | 60 | 160 | 29 / 203 | 32 / 147 / SKID | 24 / 154 | 20 / 122 | 21 / 125 / SKID / 5.17 |
| semi_truck | 100 | 306 | 32 / 367 | 34 / 281 / SKID | 32 / 259 | 43 / 393 | 33 / 255 / SKID / 7.19 |
| apc | 10 | 23 | 28 / 34 | 4 / 2 / SKID | 4 / 2 | 2 / 0 | 2 / 0 / - / 8.69 |
| apc | 30 | 35 | 34 / 118 | 19 / 39 / SKID | 10 / 28 | 10 / 27 | 10 / 27 / SKID / 3.97 |
| apc | 60 | 112 | 18 / 119 | 16 / 97 / SKID | 18 / 109 | 31 / 124 | 20 / 135 / SKID / 5.46 |
| apc | 74 | 225 | 34 / 266 | 25 / 182 / SKID | 19 / 141 | 42 / 313 | 21 / 144 / SKID / 6.3 |
| tractor_plow | 10 | 35 | 15 / 13 | 4 / 2 / SKID | 1 / 0 | 1 / 0 | 1 / 0 / - / 10 |
| tractor_plow | 30 | 62 | 31 / 86 | 12 / 34 / SKID | 23 / 49 | 16 / 35 | 11 / 31 / SKID / 3.77 |
| tractor_plow | 60 | 177 | 29 / 134 | 20 / 106 / SKID | 20 / 101 | 19 / 104 | 18 / 101 / SKID / 6.1 |
| tractor_plow | 100 | 219 | 24 / 213 | 28 / 246 / SKID | 42 / 295 | 31 / 219 | 30 / 249 / SKID / 10.62 |

### 5.3 Findings (measured)

1. **The proposed 4 mph step is not sufficient.**
   - It brakes **more slowly than coasting**. Cruise control keeps the engine pushing toward the slowly falling target, so the vehicle stays under power.
   - From 100 mph it needs **25 rounds and about 300 tiles** (24 rounds and about 270 tiles from 95 mph); coasting stops in 19–50 rounds, 170–394 tiles.
   - 300 tiles is more than two reality-bubble widths of travel with nobody steering.
2. **Larger steps help but stay slow at speed.**
   - 8 mph per round: 12–13 rounds, 125–153 tiles from 100 mph.
   - 16 mph per round: 6 rounds, 53–58 tiles.
3. **Full braking** (cruise target 0, the vehicle's own brakes every turn) stops road vehicles from 100 mph in **2–5 rounds, 9–32 tiles**, and from 60 mph in 1–3 rounds, 0–11 tiles.
   - Peak deceleration is 26–64 mph per round, the vehicle's real brake limit.
   - Vanilla has no deceleration injury, so no passenger harm results.
   - It uses only vanilla mechanics: a player can reach the same state by braking repeatedly.
4. **Unsafe behaviour found: braking on thick ice starts skids.**
   - Every braking strategy skidded above about 10 mph on thick ice (`SKID`): `thrust()` sets `skidding` on thick ice (always above 10 mph, otherwise 1 in 4; `vehicle_move.cpp:499–512`).
   - Braking does not shorten the distance there (similar to coasting), and a skid makes the direction random.
   - Coasting never calls `thrust()` without control, so it **does not** trigger this skid path.
5. **Vanilla wait** keeps full speed (about 7.4 tiles per round per 10 mph): 745 tiles in 30 rounds at 100 mph.

### 5.4 Recommendation (for approval; supersedes the 4 mph proposal in §1.3)

- **Auto-resolved driver rounds** (timeout, inactive, disconnected; exploration or combat): **full controlled braking**. Set the cruise target to 0 once, so the vehicle's brakes act every turn until it stops, with no steering change.
- **Exception, low traction:** if the vehicle is on thick ice, or already skidding, **do not brake**. Release the cruise target and coast, because braking there creates skids without shortening the stop.
- **Explicit wait:** vanilla (keep cruise and heading).
- **Required:** cruise control for npc-backed drivers (§1.1). Without it, players 2–4 can neither hold speed nor use cruise-based braking.
- **Not covered by this test** (to test in the combat-mode prototype):
  - curves and obstacles
  - trailers and towing
  - boats and aircraft
  - damaged brakes
  - other low-traction surfaces (mud, thin ice, water)
  - several seeds

## 6. Fast-forward interruption basis: vanilla critical-injury, health and wake-up rules (Q14 #2)

### 6.1 What vanilla actually uses (verified)

| Vanilla rule | Code | Condition |
|---|---|---|
| Taking damage | `Character::apply_damage()` → `on_hurt()` (`character_health.cpp:2685, 3030–3055`) | **any** damage (including effect `hurt` ticks, e.g. poison) wakes a sleeper and raises the `attacked` distraction ("You were hurt!") |
| Pain burst | `react_to_felt_pain()` (`character_health.cpp:283–305`) | a distraction when a pain increase is ≥ 2 (avatar only); **wakes a sleeper when the increase is ≥ 3–5** (heavy-sleeper traits raise it) |
| Noise | `sounds.cpp:650–665`; alarms (`player_hardcoded_effects.cpp:1510–1514`) | volume against a dice roll, adjusted by sleep traits; "not kidding about sleep-through-firefight" |
| Motion alarm, danger instinct | `do_turn.cpp:413, 519` | wakes and interrupts |
| Asthma attack | `suffer.cpp:666` | wakes |
| Skin burning or irritation | `suffer.cpp:1015` | wakes |
| Freezing | `character_body.cpp:782–786` | torso at `BODYTEMP_VERY_COLD`, or frostbite, wakes |
| Vomiting | `character_health.cpp:2534` | wakes (not when only retching) |
| Hostile very close | `game::is_hostile_very_close()` (`game.cpp:3713`, `DANGEROUS_PROXIMITY`) | activity distraction |
| Dangerous field | `game::is_in_dangerous_field()` (`game.cpp:3741`) | activity distraction |
| Starvation risk | `player_activity.cpp:522–526` | hunger ≥ 300 and starvation > 5,300, checked `once_every( 2_hours )` |
| Dehydration | `player_activity.cpp:527–530` | thirst > 520 |
| Temperature | `player_activity.cpp:531–540` | any body part above `BODYTEMP_VERY_HOT` or below `BODYTEMP_VERY_COLD` |
| Blood loss | `vitamin.json` `blood`: `hypovolemia` stages at −5,000 / −7,510 / −15,010 / −20,010, death at −50,000 | **no interruption in vanilla** |
| **Bleeding** | `eff_fun_bleed` drains the `blood` and `redcells` vitamins (`player_hardcoded_effects.cpp:219–240`); it does **not** call `apply_damage()` | ⚠ **vanilla never wakes or interrupts for bleeding** |
| HP percentage | — | ⚠ **vanilla has no generic HP-percentage interruption.** The only HP thresholds found are trait-specific (adrenaline: head < 25 or torso < 15 HP, `character_health.cpp:3036`). |

**Gating, verified:**
- Most activity distractions are gated by **global UI settings** (`uistate.distraction_*`, `uistate.h`) and the per-activity ignore list (`is_distraction_ignored`).
- The pain distraction is **avatar-only** (`is_avatar()`).

### 6.2 Proposed interruption rules (replaces the blanket threshold in §2 item 4)

- **The 25% body-part HP threshold is withdrawn.** It has no vanilla basis.
- **Emergencies** (stop shared fast-forward for everyone; reset all consents, Q14 #2):
  1. danger evaluation: a hostile threat (Safe Mode conditions, per player), a hostile very close
  2. any damage taken (vanilla `on_hurt` path), which includes poison and effect `hurt` ticks
  3. a pain burst at the **vanilla wake threshold** (increase ≥ 3–5, with sleep traits)
  4. any event that would **wake a sleeping character** by vanilla rules: noise, alarm, motion alarm, asthma, burning skin, freezing, vomiting
  5. dangerous field at the player's position
  6. vanilla danger levels of hunger, thirst and temperature (§6.1)
  7. vehicle crash, loss of control, skidding (§2 item 9)
  8. **bleeding** (Q12 #7), a **co-op rule beyond vanilla**, because vanilla bleeding never wakes or interrupts. Proposed threshold: any active `bleed` effect, or `hypovolemia` stage ≥ 1.
- **Per-player settings:** a player's `uistate.distraction_*` toggles and per-activity ignore lists apply **only to their own activity**. They never suppress an emergency for the shared fast-forward stop (Q14 #2).
- **Evaluated by the host for each player**, not only the avatar. The pain and distraction paths are avatar-only today, so they need a per-player hook.
- **Open:**
  - bleed threshold: any bleed, or only intensity ≥ N?
  - is a pain increase ≥ 2 (the distraction threshold) enough, or only the wake threshold (≥ 3–5)? Proposed: the wake threshold

## 7. Dual-purpose effects: application sites inspected (Q14 #5)

### 7.1 Results

- All 15 core dual-use effects were reviewed against every application site, in C++ and JSON (rows in `07a`).
- **14 need no split:**
  - every application of `blind_no_msg`, `deaf`, `nausea`, `invisibility`, `darkness`, `gliding`, `slow_descent`, `ignore_fall_damage`, `incorporeal`, `effect_temporary_levitation`, `motor_seizure` and `photophobia` is short (seconds to minutes), so these are **action**
  - `lung_collapse` is always permanent (monster weakpoints), so it is **neutral**
  - `hypovolemia` is a derived state of the `blood` vitamin: bleeding drains it on the action clock, regeneration is world
- **Two genuinely mixed cases:**
  1. **`blind` and `downed` from the overdose blackout** (`suffer.cpp:1374–1380`): 30–60 min, applied together, while every other application is seconds to minutes.
  2. **Monster injuries `maimed_*`** (12 types): weakpoint applications range from **1–100 s** (a tactical disable) to **1 day** (86,400 s) and **permanent**. Counted across `data/json`: for example, `maimed_leg` is short 14 times, 1 day 4 times, permanent 3 times.

### 7.2 Recommendation (for approval): a per-application clock, not duplicate effect types

- Each effect type gets a **default clock**. A caller may **override it per application** (in C++ at `add_effect()`, or with an optional JSON field at the application site, which **adds** data and changes no existing values).
- With this:
  - the blackout's 30–60 min `blind` and `downed` can be **world**
  - long `maimed_*` applications (1 day) **world**, short ones **action**
  - permanent ones are **neutral**
- **No new effect types** (Q14 #5: split only when behaviours genuinely need different clocks; here the *same* behaviour is applied with different durations).
- **Cost:** the effect needs to store its clock per instance, and saves must keep it.
- **Open:** approve the per-application override, or prefer splits for these two cases.

## 8. Status of the remaining audits after Q14

| Item | Decision | Status |
|---|---|---|
| Driver timeout | Q14 #1: controlled braking, vanilla wait, no uncontrolled vehicles, cruise control for players 2–4 | approved in principle; braking strength measured (§5); **full braking with a low-traction exception awaits approval** |
| Fast-forward interruptions | Q14 #2: emergencies ignore personal settings; all consents reset | approved; rules rebuilt on vanilla basis (§6); bleed and pain thresholds open |
| Fire catch-up | Q14 #3: burn-out only, elapsed **world** time, no spread; a documented departure from vanilla | approved; to be tested separately |
| Gas, smoke, acid | Q14 #4: tactical clouds action; unloaded decay by elapsed **action** time; gore may be world | approved |
| Venom, drugs, painkillers, healing | Q14 #5: initial classification | approved categories; item mapping in `07a` (72 core rows) |
| Dual-use effects | Q14 #5: inspect before splitting | inspected (§7); per-application clock recommended |
| NPC social timers | Q14 #6: world | approved (59 core rows) |
| Mod effects | Q14 #7: Magiclysm, MindOverMatter, Xedra Evolved first; provisional default action | **0 of 1,158 reviewed by hand**; all provisional. The audit is **not complete**. |
| EOCs | Q14 #8: by purpose, not interval; provisional default action | **0 of 1,508 rows (484 recurring, 1,024 delayed uses) reviewed by hand**; all provisional |
| Short tactical devices | Q14 #9: action | approved |
| Long countdown processes | — | manually reviewed proposal: world (27 core) |

---

## 9. Manual audits after Q15 (read-only; progress and remaining counts)

### 9.1 Mod effects: Magiclysm, MindOverMatter, Xedra Evolved (`07c_mod_effect_review.md`)

| Mod | Effect types | APPROVED category (mapping reviewed) | Manually reviewed proposal | UNRESOLVED |
|---|---|---|---|---|
| Magiclysm | 204 | see `07c` | see `07c` | see `07c` |
| MindOverMatter | 302 | see `07c` | see `07c` | see `07c` |
| Xedra Evolved | 461 unique (467 rows, 6 duplicate definitions) | see `07c` | see `07c` | see `07c` |
| **Total** | **967** | **454** | **450** | **63** |

- **Evidence per entry:** definition plus every application site with its duration.
- **Principles and owner flags** are in `07c`:
  - buff clock follows what it is measured against
  - maintained powers are neutral
  - carriers are neutral
  - time-manipulation powers are unresolved
  - long light sources
  - asymmetric monster and player debuffs
  - long combat self-buffs
- **Still provisional (default action), not reviewed:** **185 effect types in 18 other mods** (Aftershock 64, BombasticPerks 36, XedraWood 21, Sky_Island 14, TEST_DATA 12, Isolation-Protocol 10, Limb_WIP 5, Perk_melee 4, DinoMod 4, classic_zombies 3, desert_region 3, deadly_bites 2, hunvre 2, CrazyCataclysm 1, Defense_Mode 1, My_Sweet_Cataclysm 1, No_Hope 1, TropiCataclysm 1).
- **The mod-effect audit is not complete.**

### 9.2 EOCs (`07d_eoc_review.md`)

| Set | Reviewed by hand | APPROVED category (mapping reviewed) | Manually reviewed proposal | UNRESOLVED |
|---|---|---|---|---|
| Recurring EOCs | **484 of 484** | 147 | 335 (of which 70 polls) | 2 |
| Delayed uses (`time_in_future`) | **1,024 of 1,024** (737 groups) | 147 uses | 857 uses (of which 184 immediate deferrals, 65 polls) | 20 uses |

- **Unreviewed EOCs: 0.**
- **Flags for owner decision** (`07d`):
  - the maintained-power upkeep clock rule
  - Sky Island expedition timers
  - Xedra time-manipulation EOCs
  - encounter-pacing timers
  - regeneration traits that stop bleeding

### 9.3 Still open across the audit (not reviewed by hand yet)

> **Superseded by §10:** everything listed here was reviewed by hand in `07e_remaining_review.md`.

- **185 effect types** in other mods (§9.1).
- **75 mod field types** (`05b` §1) and **21 mod countdown items** (`05b` §4, `07b` §3): still AUTO PRE-CLASSIFIED, PROVISIONAL (default action).
- **Core:**
  - 54 effect types UNRESOLVED (`07a`), including the **12 monster injuries and 8 internal helpers** that must be reviewed through their callers (Q15 #5)
  - 129 core effects and 27 long countdown processes are manually reviewed proposals awaiting approval

---

## 10. Audit status after the remaining-items review (`07e`)

- **Scope of `07e`:** the 185 effect types of the other 18 mods, the 75 mod field types, the 21 mod countdown items, the 54 core effects that were UNRESOLVED (including the 12 `maimed_*` injuries and 8 helpers), and an implementation check of the 27 long countdown processes. Read-only; no code, data or mod content changed.
- **No item in the clock audit is AUTOMATICALLY PRE-CLASSIFIED any more.** Every effect, field, EOC and countdown row has been reviewed by hand (`07a`/`07c`/`07e` for effects, `05b`/`07e` for fields and countdowns, `07d` for EOCs).

### 10.1 Totals per category

| category | rows | APPROVED | MANUALLY REVIEWED PROPOSAL | AUTOMATICALLY PRE-CLASSIFIED | UNRESOLVED | other |
|---|---|---|---|---|---|---|
| Core effects, Q10-approved (`05a`) | 215 | 202 | 0 | 0 | 0 | 13 n/a (obsolete) |
| Core effects still open after Q10 (`07a`, incl. `07e` §4) | 314 | 146 | 167 | 0 | 1 | — |
| Mod effects: Magiclysm, MindOverMatter, Xedra Evolved (`07c`) | 973 | 457 | 453 | 0 | 63 | — |
| Mod effects: other 18 mods (`07e` §1) | 185 | 88 | 97 | 0 | 0 | — |
| Field types, core (`05b` §1) | 172 | 35 | 70 | 0 | 0 | 67 zone markers, verified data-only |
| Field types, mods (`07e` §2) | 75 | 30 | 42 | 0 | 3 | — |
| Recurring EOCs (`07d`) | 484 | 147 | 335 | 0 | 2 | — |
| Delayed EOC uses (`07d`) | 1,024 | 147 | 857 | 0 | 20 | — |
| Countdown items, core (`05b` §4, `07e` §5) | 61 | 34 | 27 | 0 | 0 | — |
| Countdown items, mods (`07e` §3) | 21 | 17 | 4 | 0 | 0 | — |
| Timed event types (`05b` §2; not part of `07e`) | 20 | 2 | 17 | 0 | 0 | 1 placeholder (`NONE`) |

Notes on the counts:
- Core effects: 531 definitions in `05a` (528 unique ids; `took_antihistamine`, `effect_portal_storm_dungeon_time_tracker` and `star_vampire_blood_drink` are each defined twice). `07a` lists 314 unique ids.
- Core fields: the 35 approved are 4 fire rows (Q10 #2) and the 31 tactical rows covered by Q14 #4 (§8), whose `05b` row text predates that decision.
- Core countdowns: 30 explosive fuses (Q10 #10) and 4 short tactical devices (Q14 #9) are approved; the 27 long processes stay proposals (world).
- Mod effects from `07c` are counted per row (973 rows, 967 unique ids).

### 10.2 What remains open

- **UNRESOLVED (89 rows):** 63 mod effects from `07c` (mostly Xedra Evolved time powers and powers whose meaning depends on the upkeep rule), 22 EOC entries from `07d`, 3 time-manipulation fields (`fd_frozen_time`, `fd_frozen_time_permanent`, `fd_xedra_dreamer_accelerated_time`) and 1 core effect (`effect_portal_storm_dungeon_time_tracker`, encounter pacing).
- **Proposals awaiting owner approval:** everything in the PROPOSAL column above. None was promoted by this review.
- **Owner decisions needed:** `07c` flags, `07d` flags, and `07e` §8 (encounter pacing, time-manipulation fields, long monster injuries and serums, long tactical buffs, day-scale rewards, teleglow, lingering weapon residue, the fading-embers loot window, avatar-only code paths).
- **Multiplayer compatibility (separate from clocks):** `07e` §6 flags Sky Island, Xedra Evolved, MindOverMatter, BombasticPerks, XedraWood, desert_region, classic_zombies, Aftershock, Isolation-Protocol and Defense_Mode for dedicated co-op testing, with evidence. No mod is recommended for removal.
- **Documentation inconsistencies found:** `07e` §7. No contradiction between owner decisions was found.

---

## 11. Follow-up after `07e`

- **Unresolved rows re-reviewed** in `08a_unresolved_clock_rereview.md`: of the 89 UNRESOLVED rows in §10, 83 are now MANUALLY REVIEWED PROPOSALs and 6 stay UNRESOLVED (Sky Island raid timer ×5, portal-dungeon escalation ×1; both encounter pacing). No row was approved. The §10 tables record the state before this follow-up.
- **Multiplayer compatibility audit:** `08_multiplayer_compatibility_audit.md` (separate from the clock question).
