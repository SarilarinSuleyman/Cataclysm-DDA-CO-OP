# Remaining audits: driver timeout, fast-forward interruptions, world-time items (decision Q13)

- **Status:** audit for the owner's decision Q13 (2026-11-29). Planning only; **no source code changed**.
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
