# Clock classification audit (action time vs world time)

- **Status:** audit for the owner's decision Q10 (2026-11-29). Planning only; **no source code changed**.
- **Source:** CDDA upstream `5ade8a3` (the base of this fork), code in `src/` and content in `data/json` and `data/mods`.
- **Related:**
  - `04_world_time_scale_and_p1-1_design.md` §6: the decisions and the system-level table (§6.3 B)
  - `05a_effect_classification.md`: every effect type
  - `05b_fields_events_eocs_countdowns.md`: every field type, timed event, recurring EOC and countdown item

**Status words used throughout:**
- **approved**: covered by an explicit owner decision (Q8, Q9 or Q10), quoted in each row.
- **proposed**: not covered. A proposal awaiting review; never silently treated as decided.
- **verified**: a fact read in the code or data, not a decision.

## 1. Scope and counts

| Item | Total | Core | Mods | Classified how | Approved | Proposed |
|---|---|---|---|---|---|---|
| Effect types | 1,689 | 531 | 1,158 | core: each mapped by hand to a category; mods: keyword pre-sort only, **not individually reviewed** | 202 (core) | 316 core + all 1,158 mod (13 core obsolete) |
| Field types | 247 | 172 | 75 | core: by type and data; mods: listed only | 4 (fire) | 101 core + 75 mod; plus 67 zone markers verified clock-neutral (no half-life) |
| Timed event types | 20 | 20 | — | each one by hand | 2 (`ROBOT_ATTACK`, `EXPLOSION`) | 17 (+ `NONE`) |
| Recurring EOCs | 484 | 136 | 348 | grouped by recurrence period (heuristic) | 0 | 484 |
| Delayed EOC uses (`time_in_future`) | 1,024 | 178 | 846 | counted only | 0 | all (per-use review needed) |
| Countdown items | 82 | 61 | 21 | core: by item; mods: listed | 30 explosive fuses | 27 long processes, 4 short devices, 21 mod items |

**Mod effects are not individually reviewed.** 1,158 mod effect types (Xedra Evolved 467, MindOverMatter 302, Magiclysm 204, and others) need a per-mod pass. The pre-sort in `05a` helps with that, but it is not a classification.

## 2. Cross-cutting technical findings (verified in code)

These matter more than any single row. They are why the classification cannot be applied by changing call order alone.

1. **There is only one time base.** Every timer is either calendar-based or "one step per `do_turn()` call". Several **action-paced** things use the **calendar** today, so they would speed up 4.8× without changes:
   - **countdown items, grenade fuses included**: `countdown_point = calendar::turn + countdown_interval` (`item.cpp:183`, `iuse.cpp:3253`, `iuse_actor.cpp:384`), checked against `calendar::turn` (`item.cpp:4832`)
   - **timed events**: `when <= calendar::turn` (`timed_event.cpp:403`)
   - **EOC recurrence and `time_in_future` delays**: calendar-scheduled
   - **field decay** for every field with a half-life except fire: a calendar `decay_time` (`field.cpp:101–125`)
   - **effect tick triggers**: `( when − turn_zero ) % tick` (`effect.cpp:1407`)

   **Needed:** an **action clock** (an action-turn counter that is saved with the game) and a way for each timer to say which clock it uses.
2. **The effect system mixes both clocks in one mechanism.**
   - Durations drop by 1 turn per `process_effects()` call (`effect.cpp:1073`), so they are per call.
   - Intensity decay (`effect.cpp:1055`) and every `*_tick` trigger (`effect.cpp:1407`) use a calendar modulo.
   - Bleed, stun and grab (action) and flu, infection and fungus (world) go through the same code.
   - **Needed:** a per-effect-type clock attribute. Options:
     - a code-side table keyed by effect id
     - a new optional JSON field with a default, which **adds** data and changes no existing values
   - The choice is an owner decision (§5).
3. **Calendar-modulo cadence checks break under calendar jumps.**
   - `calendar::once_every()` is `( turn − turn_zero ) % frequency == 0` (`calendar.cpp:756`). There are 151 calls in 32 files.
   - `effect::activated()` uses the same pattern (20 callers), and 5 more direct `calendar::turn %` checks exist.
   - If world time advances by more than 1 turn per call, these skip or double-fire intervals. Fix design: §3.
4. **Per-call random chances.**
   - There are 53 `one_turn_in()` calls plus many `one_in()` / `x_in_y()` per-turn rolls, for example in `player_hardcoded_effects.cpp` and the weather effects.
   - If a world-paced system is processed **once per 4.8 world seconds** instead of once per world second, every such roll must be rescaled: use the probability for the interval, or loop.
   - Processing it 4.8 times per action second avoids this but costs CPU.
   - **Implementation decision for the clock step:** loop or rescale per system.
5. **Activities have no single progress hook.**
   - Progress comes from moves spent per call: `player_activity::do_turn()` (`player_activity.cpp:248–263`), and each activity actor (crafting computes its own progress in `craft_activity_actor::do_turn()`).
   - World-time credit (Q9 #2) must be added **per activity family**.
6. **The sleep effect has a duration.** `fall_asleep( duration )` adds `effect_sleep` with a duration (`character.cpp:5524`), which is decremented per call. Waking when rested goes through `update_body`. Both must follow world time (Q9 #2).

## 3. `calendar::once_every()` fix (design; not implemented)

The owner asked for the fix. Per the instruction "update planning documents only", this is the **design**. The code change belongs to the clock-separation step (after P1-3, before networking).

- **Rule:** a cadence check asks "did a boundary of `frequency` pass in the interval this call covers?", not "is the current turn a multiple?".
- **Interface:**
  - Each clock exposes the interval covered by the current processing step: `( from, to ]`, in its own time base (action turns or world turns).
  - `once_every( freq )` becomes `boundaries_in( freq, from, to )`. It returns how many multiples of `freq` lie in `( from, to ]` (0, 1 or more).
  - Callers that do one thing per boundary loop over that count, or scale; callers that only need "at least once" test `> 0`.
  - The world clock passes its interval; action-paced callers pass the action clock's interval, which is always 1 turn wide, so their behaviour is unchanged.
- **Same treatment** for `effect::activated()` (tick triggers) and the direct `calendar::turn %` checks. Each effect evaluates ticks on its own clock's interval.
- **Equivalence guarantee:**
  - At 24 h/day without fast-forward, both clocks advance 1 turn per call, so every check gives **exactly** today's result.
  - That makes the 1:1 setting a regression baseline for the change: the full upstream suite must pass unchanged.
- **Tests to add in that step:**
  - jumps of 1, 4, 5, 4.8 on average, and 60 turns
  - every frequency used in the code, including ones that do not divide the jump size
  - boundary counts equal to a turn-by-turn reference
  - no double counting across consecutive intervals
  - save and load in the middle of an interval
- **Risk:** a caller that today relies on landing exactly on a multiple, for example to align with day boundaries. Classify each of the 151 call sites into world, action or "calendar-aligned on purpose" during the clock step.

## 4. Off-bubble simulation and transitions when an area becomes active (verified)

| Entity | While unloaded (today) | When the area loads (today) | Under Q10 | Conflict / note |
|---|---|---|---|---|
| Individual monsters | stored with the submap and the overmap (`game::despawn_monster`, `overmapbuffer::despawn_monster`); **frozen**: no movement, no effects processed | `monster::on_load()` (`monster.cpp:4314`): `try_upgrade`, `try_reproduce`, udder refill, then catch-up over `dt = calendar::turn − last_updated` for morale, anger and HP regeneration. **Effects are not advanced.** | world time off-bubble (decision 1): `dt` is world time, so the catch-up is already world-paced | A wounded monster unloaded for 10 real minutes at 5 h/day regenerates 48 world minutes' worth. This matches decision 1. Effects such as bleeding stay frozen, as today. |
| Hordes (mongroups) | `overmap::move_hordes()` per call: `moves += speed`, step toward the destination, `tracking_intensity−−` per call, guard `last_processed == calendar::turn` (`overmap.cpp:1559–1600`) | horde members become monsters when the submap spawns | world time (decision 12): must run 4.8× per action second, or move by the world interval | Per-call `moves += speed` and `tracking_intensity−−` are per call. Batching needs the interval form (finding 4). The `last_processed` guard already prevents double moves within one calendar turn. |
| NPCs | overmap travel: `overmap_npc_move()` via `once_every( time_between_npc_OM_moves )`, **only for NPCs near the avatar** (`get_npcs_near_player`, `do_turn.cpp:613–640`) | `npc::on_load()` (`npc.cpp:3567–3595`) advances effects and needs over `dt`, **capped at 2 days**; a TODO notes that sleep and healing while unloaded are incomplete | world time off-bubble (decision 1) | (a) The 2-day cap is 9.6 real hours at 5 h/day: longer absences lose catch-up. (b) Travel is processed only around the avatar, a multi-area blocker (P1-2 report §8). (c) `once_every` cadence: needs the §3 fix. |
| Fire | **frozen** while unloaded (not processed) | `map::actualize()` does **not** catch fire up. It handles funnels, plants, fruit, sap, radiation scorch and cosmetic field decay over `time_since_last_actualize` (`map.cpp:1270–1311`). | "world-time catch-up in unloaded areas" (decision 2) | ⚠ **New behaviour, even at 24 h/day:** today an unloaded fire neither spreads nor burns out. Catch-up needs a rule, owner decision (§5): burn-out only, bounded spread simulation on load, or fuel-limited spread. |
| Gore and liquids | not processed | `decay_cosmetic_fields( dt )` on load | proposed world | already world-like |
| Items | rot is lazy from the calendar; active items are not processed | rot is applied on access or load | world (Q8) | none |

**Transition rule, proposed:** the moment an area becomes active, each entity is caught up over the world interval since it was last updated, using the existing `on_load` paths. From then on, its action-paced parts run on the action clock. When an area deactivates, `last_updated` is stamped with the world time.

**Edge cases, proposed and to test:**
- An area deactivating and reactivating within the same action second.
- Two areas whose borders touch (P1-8).
- A horde converting to monsters at the border while players watch.

## 5. Conflicts and open decisions found by the audit

1. **Per-effect clock attribute:** a code-side table, or a new optional JSON field (added data, no existing values changed)? (Finding 2.)
2. *(Decided by Q14 #3: burn-out only, by elapsed world time; `04` §6.10.)* **Fire catch-up in unloaded areas:** burn-out only, bounded spread, or fuel-limited spread? Any choice changes vanilla, even at 24 h/day. (§4.)
3. **Gas, smoke and acid fields** (31 tactical field types): their decay is calendar-based today, so a tear-gas cloud would clear 4.8× faster. Proposed: action. Not covered by decision 2, which covers fire only.
4. **Dual-use effects** (15 core, e.g. `blind`, `deaf`, `nausea`, `hypovolemia`, `motor_seizure`): one effect type is applied both by attacks and by long-term causes, so it needs one clock or a split into two effect types. Splitting would add effect types and change JSON references, which is a content change and needs approval.
5. **Venom and poison** (10 core): combat effect (#5) or disease (#6)?
6. **Monster body-part injuries** (`maimed_*`, 12 core): combat (#5) or long-term injury (#6)?
7. **Medications and drugs** (80 core, including painkillers): not covered. Decision 7 covers combat-related pain *effects*; it does not say whether painkillers are combat or long-term.
8. **NPC social and quest timers** (59 core): not covered.
9. **Tactical EOCs:** many recurring (≤ 1 min) and delayed EOCs are tactical, and all are calendar-based. Each needs a per-use review.
10. **Long countdown processes** (27 core: fermenting, curing, drying): proposed world, like item rot. Not covered.
11. *(Superseded by Q12 #7, `06` §9.5: bleeding is a **separate survival interruption**, not part of the danger predicate. Both stop fast-forward. The original proposal follows for the record.)* **Fast-forward and danger (decision 13):** action-paced systems do not speed up during fast-forward, but sleeping must stay dangerous. The existing danger stop interrupts fast-forward. The remaining gap: a bleed during a fast-forwarded sleep progresses at 1:1 per real second, so very little per world hour. Proposed rule for review: **the danger predicate includes an active bleed or any action-paced harmful effect**, so fast-forward is refused or stopped while one is active. Nearby threats keep their consequences through the existing hostile-proximity stop. A world-paced wandering monster outside the bubble that arrives in the bubble switches to action pace and triggers the stop.
12. **NPC catch-up cap of 2 days** (§4): keep it, or scale it with the world-time setting?
