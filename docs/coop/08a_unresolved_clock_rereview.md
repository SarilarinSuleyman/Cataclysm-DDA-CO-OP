# Re-review of the 89 unresolved clock rows (separate from the multiplayer audit)

- **Status:** read-only, 2026-11-29. Part of the multiplayer investigation task, kept separate as requested; it does not change any multiplayer finding. No row is promoted to APPROVED; new results are MANUALLY REVIEWED PROPOSALs awaiting owner review.
- **Input:** the 89 UNRESOLVED rows of `07` §10: 63 mod effects (`07c`), 22 EOC entries (`07d`: 2 recurring EOCs and 20 delayed uses in 16 groups), 3 fields and 1 core effect (`07e`).
- **Method:** full-text search of every id across `data/json`, `data/mods` and `src` (not only the keys the earlier index knew), then reading the callers. A search for partial and templated names (`<…>` tags, `set_string_var`) found no dynamically built effect ids, so "never applied" is reliable for the current data.

## Key results

1. **The "time-manipulation" flag (07c) dissolves on inspection.** None of the Xedra Evolved chronomancer or dreamer effects or fields changes a clock or the calendar:
   - `chronal_accel` and `dreamer_accelerated_time` are SPEED enchantments;
   - `stabilize_timeline` is an immunity flag;
   - `time_freeze` is a stasis disable with `FREEZE_EFFECTS`;
   - `time_loop` and `stable_timeloop` save and restore the caster's own state (position, pain, calories, HP);
   - `fd_frozen_time` is a temporary impassable tile.
   All become proposals under existing principles. The owner should still confirm, because the earlier flag asked for a decision.
2. **Most other mod rows were "unresolved" only because the earlier index missed some keys:** 17 are never applied, 13 are only checked or removed, 14 are vitamin-derived (`07e` principle 1).
3. **Five rows remain UNRESOLVED and need design decisions:** the Sky Island raid timer (`EOC_constantticking` and the 4 delayed groups that follow it), and the portal-dungeon escalation tracker. Both are **encounter pacing**; the recommendation for both is Action Time.

## Counts

| part | rows | MANUALLY REVIEWED PROPOSAL | UNRESOLVED |
|---|---|---|---|
| Mod effects (07c) | 63 | 63 | 0 |
| EOC entries (07d; recurring rows plus delayed uses) | 22 | 17 | 5 |
| Fields and core effect (07e) | 4 | 3 | 1 |
| **total** | **89** | **83** | **6** |

## Owner decisions

1. **Sky Island raid timer** (`EOC_constantticking`, delayed groups 213, 285, 528, 698): Action (recommended), World, or hybrid. Alternatives and consequences in the table below.
2. **Portal-dungeon escalation** (`effect_portal_storm_dungeon_time_tracker`): Action (recommended) or World.
3. **Confirm** that the former time-manipulation rows may be treated as ordinary speed, stasis and state-restore mechanics.

## Mod effects (63)

| mod | id | new status | clock | evidence and reasoning |
|---|---|---|---|---|
| Magiclysm | `biomancer_cl_booster_effect` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Only read: `u_effect_intensity('biomancer_cl_booster_effect')` in `effect_on_conditions/spellcasting/caster_level_boosts.json:92`. No add site in data or C++, and no dynamically built id (full-text search for partial names found none). |
| Magiclysm | `effect_biomancer_disturbing` | MANUALLY REVIEWED PROPOSAL | **action** | Applied by a `spellcasting_finish` EVENT EOC when a biomancer casts with any character within 30 tiles (`casting_side_effects.json:16`), duration `_difficulty × 8` s. A short reaction to a witnessed cast: an in-play social or combat side effect. |
| Magiclysm | `effect_demon_spider_venom` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only; no reference anywhere. |
| Magiclysm | `effect_elven_cloak_effect` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only checked by two obsolete migration EOCs (`migration_and_obsoletion/eocs.json:13,41`). |
| Magiclysm | `effect_flesh_rending` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Magiclysm | `effect_petrified` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Magiclysm | `effect_thaumic_zombie_magical_disruption` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only checked by a casting-difficulty modifier (`spellcasting/difficulty_modifiers.json:82`); never applied. |
| Magiclysm | `effect_vitamin_elven_wilderness` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **world** | Deficiency effect of `vitamin_elven_wilderness` ("The Longing", rate 0, range −336..96, `vitamin.json:29`). Added by `Character::update_vitamins()` as permanent with intensity from the vitamin (07e principle 1); the vitamin is moved by elf-in-the-wild EOCs over hours: a long-term need, world (Q10 #8 analogue). |
| Magiclysm | `effect_vitamin_elven_wilderness_bonus` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **world** | Excess effect of the same vitamin (`vitamin.json:30`); as above. |
| Magiclysm | `technomancer_cl_booster_effect` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Only read in `caster_level_boosts.json:52,66`; never applied. |
| MindOverMatter | `blind_photokin_overload` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only listed in a Sky Island healing removal list (`Sky_Island/mod_interactions/mindovermatter/eocs_healing.json:32`). |
| MindOverMatter | `eff_monster_immune_to_telepathy` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only checked: C++ `creature.cpp:636`, `monster.cpp:3902`, and 3 EOC conditions. No add site. |
| MindOverMatter | `effect_biokin_guided_evolution_backfire` | MANUALLY REVIEWED PROPOSAL | **action** | 1 s marker added by `biokinesis_eoc.json:224`, immediately consumed by a `character_gains_effect` EVENT EOC (`:232`). An instant trigger; the 1 s is irrelevant to either clock. |
| MindOverMatter | `effect_disease_psionic_drain` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **world** | Excess effect of `vitamin_psionic_drain` ("Nether-Attunement Counter", rate 5 min, `vitamins.json:7`). Nether attunement is an overuse consequence (07c principle 5, hours-scale): world. |
| MindOverMatter | `effect_electrokin_revive_debuff` | MANUALLY REVIEWED PROPOSAL | **action** | Applied by the electrokinetic revive spells for 3,600 s (`powers/electrokinesis.json:719`, `monsters/monsters_spells.json:409`); "causes the target to eventually die". The revived creature is a combat ally whose limited life is measured against fights: action (07c principle 1). |
| MindOverMatter | `effect_electrokinetic_pain_immune` | MANUALLY REVIEWED PROPOSAL | **action** | Added for 1 h by `EOC_ELECTROKIN_PAIN_IMMUNE_ON` (`electrokinesis_eoc.json:45`), removed by the off EOC (`:69`) and by power-loss effects. A toggled pain suppression used in fights: action (Q10 #7 combat pain), functionally a maintained power (neutral while toggled). |
| MindOverMatter | `effect_mom_artifact_electrical_zap_attack` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only checked and removed (`powers/artifact_side_effects.json:60-69`). |
| MindOverMatter | `effect_mom_crazy_feral_ligma` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| MindOverMatter | `effect_mom_shadow_urge_process_operation` | MANUALLY REVIEWED PROPOSAL | **world** | Added by computer dialogue for `_duration = 14400 + rand(7200)` s (4–6 h, `npcs/dialogue/shadow_urge_dialogue.json:354-493`), BLIND/DEAF: the character is occupied by a long computer "operation". A long process measured against the day, like an activity with world credit (Q9). |
| MindOverMatter | `effect_noetic_resilience_trigger` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only compared in an event condition (`effectoncondition/eoc_potions.json:257`). |
| MindOverMatter | `effect_psi_biokin3_hurricane_blows` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Checked 11× by monster spell conditions; never applied. The live power uses `effect_biokin_hurricane_blows` (`effects_psionic.json:619`), so this id is a legacy name. |
| MindOverMatter | `effect_pyrokinetic_flash` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| MindOverMatter | `effect_teleporting_lock` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only listed in a penalty list and a Sky Island removal list. |
| MindOverMatter | `effect_vitakin_slow_bleeding_01` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only removed by `EOC_VITAKIN_REMOVE_SLOW_BLEEDING` (`vitakinesis_concentration_eoc.json:28`). |
| MindOverMatter | `effect_vitakin_slow_bleeding_02` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | As _01. |
| MindOverMatter | `effect_vitakin_slow_bleeding_03` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | As _01. |
| MindOverMatter | `instability_remover` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| MindOverMatter | `nemesis_buff` | MANUALLY REVIEWED PROPOSAL | **action** | C++ adds it permanent (`monster.cpp:3803`, `add_effect( effect_nemesis_buff, 1000_turns, true )`) to the nemesis monster: no countdown. Neutral in practice; listed as action to match the core `combat_ai` row. |
| MindOverMatter | `pigeon_aura` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **action** | Excess effect of `passenger_pigeon_aura` (rate 1 min, `vitamins.json:31`), also applied by a monster spell (`monsters_spells.json:41`). A short combat aura driven by a fast vitamin: action. |
| MindOverMatter | `pigeon_aura_prep` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **action** | Deficiency effect of the same vitamin (`vitamins.json:32`); as above. |
| MindOverMatter | `psi_vitakinetic_degeneration` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only listed in a penalty list and a Sky Island removal list. |
| MindOverMatter | `tindrift` | MANUALLY REVIEWED PROPOSAL | **action** | MindOverMatter redefines the core `tindrift`; the core row was reviewed in `07e` §4: a one-shot trigger whose durations (1 s, 10 min, 1 day) are retry windows (`player_hardcoded_effects.cpp:526,1250-1259`). Same result. |
| Xedra_Evolved | `arion_blood_drank` | MANUALLY REVIEWED PROPOSAL (checked or removed only; never applied) | **neutral** | Only read as a monster `regeneration_modifiers` key (`monsters/bloodsuckers.json:1023,1071`); never applied. |
| Xedra_Evolved | `bleed_karma` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Xedra_Evolved | `blood_quenched` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **world** | Excess effect of `human_blood_vitamin` ("Stolen Blood", rate 0, `vitamin.json:20`), the vampire blood need: a long-term need (Q10 #8 analogue). |
| Xedra_Evolved | `cheval_overdose` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **world** | Excess effect of the `cheval` drug vitamin (rate 1 min, max 2,000, `vitamin.json:53`). The vitamin level decays over ~33 h: a drug process, world (Q14 #5 long-acting). |
| Xedra_Evolved | `cheval_withdrawal` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **world** | Deficiency effect of the same vitamin (`vitamin.json:54`): withdrawal, addiction (Q10 #8). |
| Xedra_Evolved | `creativity` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **neutral** | Excess effect of `creative_spark` (rate 0, `vitamin.json:91`), reset by a recipe (`recipes/nether_sorcery.json:60`). A research marker with no time behaviour. |
| Xedra_Evolved | `curesome` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Xedra_Evolved | `devil_tail_eff` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Xedra_Evolved | `drank_fae_blood_hallucination` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **world** | Excess effect of `drank_fae_blood` (rate 10 min, `vitamin.json:66`): intoxication decaying over hours (Q14 #5 long-acting). |
| Xedra_Evolved | `dreamer_eff` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **neutral** | Excess effect of `dreamer_vit` (rate 0, `vitamin.json:137`): a progression marker without decay. |
| Xedra_Evolved | `effect_anathema_mind_chaos` | MANUALLY REVIEWED PROPOSAL | **world** | Added by `vampire_trait_eocs.json:3176` for `rand(259200) + 86400` s (1–4 days), stacking intensity: a long mental affliction from drinking vampire blood, disease-like (Q10 #6 analogue). |
| Xedra_Evolved | `effect_arvore_tree_immobility` | MANUALLY REVIEWED PROPOSAL | **neutral** | Added for 86,400 s with intensity 50,000 by `EOC_ARVORE_TREE_FORM_IMMOBILE` and removed by `EOC_ARVORE_TREE_FORM_OFF` (`arvore_eocs.json:910-916`): a deliberate shape state the player ends; the duration is an upper bound. |
| Xedra_Evolved | `effect_burned_books` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **neutral** | Excess effect of `burned_books` (rate 0): a progression marker. |
| Xedra_Evolved | `effect_changeling_spring_turn_target_into_tree` | MANUALLY REVIEWED PROPOSAL | **world** | Glamour that turns a target into a tree for a duration computed from ~483,845 s plus spell and skill terms (days) (`changeling_seasonal_magic_spring_eocs.json:270-281`). A multi-day transformation measured against the calendar: world. |
| Xedra_Evolved | `effect_chronomancy_field` | MANUALLY REVIEWED PROPOSAL | **action** | Added by a `spellcasting_finish` EVENT EOC for `_difficulty × 8` s (`chronomancer_eocs.json:979`): kills during it grant insight. A short post-cast combat window. |
| Xedra_Evolved | `effect_lilin_temmporary_glorious` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only (typo duplicate). |
| Xedra_Evolved | `effect_reduced_healing` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Xedra_Evolved | `effect_salamander_is_near_a_fire` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Xedra_Evolved | `effect_sun_burn_grace_period` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Xedra_Evolved | `effect_xedra_chronomancer_chronal_accel` | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | Toggled PERMANENT by `EOC_XEDRA_CHRONOMANCER_CHRONAL_ACCEL_INITIATE` (`chronomancer_eocs.json:125-127`); the effect is a **SPEED bonus** plus a MAX_MANA cost (enchantment). Despite its name it does not manipulate any clock; extra speed means more moves per action second, which the Action Time model already handles. Maintained power (07c principle 2); lost through `EOC_XEDRA_CHRONOMANCER_UNSTABLE_POWERS`. |
| Xedra_Evolved | `effect_xedra_chronomancer_stabilize_timeline` | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | Toggled PERMANENT (`:139-141`); grants the flag `STABILIZED_TIMELINE`, which makes the wearer immune to time-freeze effects and fields. A flag carrier; no clock manipulation. |
| Xedra_Evolved | `effect_xedra_chronomancer_stable_timeloop` | MANUALLY REVIEWED PROPOSAL | **neutral (prepared marker)** | Toggled PERMANENT (`:156-158`); consumed by the PREVENT_DEATH EOC `EOC_XEDRA_CHRONOMANCER_STABLE_TIMELOOP_PREVENT_DEATH`, which sets HP to full and removes it. It restores HP; it does not rewind the world. Multiplayer note: PREVENT_DEATH runs for the avatar only (`08` §3). |
| Xedra_Evolved | `effect_xedra_dreamer_accelerated_time` | MANUALLY REVIEWED PROPOSAL | **action** | Applied for 2 s by the field `fd_xedra_dreamer_accelerated_time` (`field_type.json:411`); enchantment SPEED ×2. A combat speed buff refreshed while standing in the field. |
| Xedra_Evolved | `effect_xedra_dreamer_generate_accelerated_time` | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | Toggled PERMANENT by `spell_eocs.json:71-81`; carries the emitter that places the 2 s fields; mana upkeep in `EOC_GENERATE_ACCELERATED_TIME_CONTINUE` (see EOC group 576). |
| Xedra_Evolved | `effect_xedra_time_freeze` | MANUALLY REVIEWED PROPOSAL | **action** | Applied by spells (`chronomancer.json:24,51,188,216`, `item_spells.json:547,574`) and a monster attack (`monsterattacks.json:358`), up to ~600 s by level. Flags CANNOT_MOVE, CANNOT_ATTACK, CANNOT_TAKE_DAMAGE, FREEZE_EFFECTS, CANNOT_GAIN_EFFECTS: a **stasis disable** of one creature. Its own effects stop ticking while frozen (FREEZE_EFFECTS), which works the same under either clock. A tactical disable (Q10 #5 analogue). The "cement time" EOC can make it PERMANENT (`:617`): a per-application override to neutral. |
| Xedra_Evolved | `effect_xedra_time_loop` | MANUALLY REVIEWED PROPOSAL | **action** | Self-buff from the Time Loop spell (3,000 moves × level factor). On gain it saves the caster's position, pain, calories, thirst and similar state (`EOC_XEDRA_TIME_SAVE_VARIABLES_DYNAMIC`) and restores them every 5 s (`EOC_XEDRA_TIME_LOOP_LOOP`, `:525-530`). It rewinds the caster's own state, not the world: a combat defence, action. |
| Xedra_Evolved | `foxfire_imbibed` | MANUALLY REVIEWED PROPOSAL | **world** | Symptom of a `disease_type` (`disease.json:11`): disease (Q10 #6 analogue). |
| Xedra_Evolved | `relative_physics` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **world** | Excess effect of `underhill_essence` (rate 5 min, `vitamin.json:7`): exposure to the fae realm decaying over hours. |
| Xedra_Evolved | `spell_karma_arms_eff` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Xedra_Evolved | `stalker_eyes_eff` | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral** | Definition only. |
| Xedra_Evolved | `withering` | MANUALLY REVIEWED PROPOSAL (derived from a vitamin) | **world** | Deficiency effect of `human_blood_vitamin` (`vitamin.json:21`): starvation of the vampire blood need, a long-term need. |

## EOC entries (22: 2 recurring rows and 20 delayed uses in 16 groups)

| kind | entry | new status | clock | evidence and reasoning |
|---|---|---|---|---|
| recurring | EOC_constantticking (Sky_Island) | UNRESOLVED | **design decision** | Behaviour now fully understood: a per-character recurring EOC, interval `currentpulselength` (default 15 min), active while the character has `awayfromhome`; each run increments the **global** `timeawayfromhome` and escalates warp sickness (`sickness_checks.json`). It is the raid deadline: ~9 safe pulses (≈ 2 h 15 min of game time at default). **Alternatives:** (a) Action Time: the raid lasts the same real time as in vanilla (≈ 2 h 15 min real); world needs (hunger, thirst) accrue 4.8× more per raid than in vanilla. (b) World Time: the raid deadline is ≈ 28 real minutes at 5 h/day; the raid matches vanilla in game time but is very short to play. (c) Hybrid: count pulses in action time while any expedition member is in an active area. **Recommendation:** (a) action, because a raid is active-play encounter pacing like a dungeon. Separately, the multiplayer defect (the counter is global and incremented once per character) must be fixed whatever the clock (`08` §5.1). |
| recurring | EOC_math_duration (TEST_DATA) | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a** | Used only by tests; keep vanilla turn semantics so the tests stay valid. |
| delayed | group 213 (Magiclysm `EOC_MAGICLYSM_SI_POST_TELEPORT_FOLLOWUP`, 1 use) | UNRESOLVED | **follows the Sky Island expedition decision** | Delay `180 × bonuspulses` s after a Magiclysm teleport during a Sky Island raid; it re-applies warp sickness. Same decision as `EOC_constantticking`. |
| delayed | group 285 (MindOverMatter `EOC_MOM_SI_POST_TELEPORT_FOLLOWUP`, 1 use) | UNRESOLVED | **follows the Sky Island expedition decision** | As group 213. |
| delayed | group 528 (Sky_Island `EOC_SI_SETUP_RAID_PORTAL_STORM`, 1 use) | UNRESOLVED | **follows the Sky Island expedition decision** | Starts a portal storm on the raid after `currentpulselength`; part of raid pacing. |
| delayed | group 698 (Xedra_Evolved `EOC_XE_SI_POST_TELEPORT_FOLLOWUP`, 1 use) | UNRESOLVED | **follows the Sky Island expedition decision** | As group 213. |
| delayed | group 576 (Xedra_Evolved accelerated-time generator, 2 uses) | MANUALLY REVIEWED PROPOSAL | **action** | `EOC_GENERATE_ACCELERATED_TIME_CONTINUE` drains mana and re-queues itself while the power is on. It pays for a 2 s combat speed field emitted per turn, so the cost must follow the field rate: action. Maintained-power upkeep (07d flag) applies; for this power the purpose is combat. |
| delayed | group 681 (Xedra_Evolved reverse-entropy inventory scanner, 1 use) | MANUALLY REVIEWED PROPOSAL | **world** | While toggled, re-queues itself every ~1–60 s (by level) and adds charge to chargeable items in the inventory (`chronomancer_eocs.json`). It is passive item recharging, comparable to bionic and spell power regeneration (Q10 #11 row 32a, world). |
| delayed | groups 682, 683, 687, 688 (rewrite-causality ongoing experience, 4 uses) | MANUALLY REVIEWED PROPOSAL | **world** | Grant spell experience every `900 − level×…` s while the equipment or wound "rewrite causality" power runs. The wound variant cancels the current activity when it can no longer pay (`u_cancel_activity`), so these powers run during a long activity: world credit (Q9). |
| delayed | groups 684, 689 (rewrite-causality ongoing mana cost, 4 uses) | MANUALLY REVIEWED PROPOSAL | **world** | Mana upkeep of the same powers (20 mana every `180 + level×12` s while HP is below maximum); follows the activity: world. |
| delayed | groups 685, 686 (rewrite-equipment-causality repairs, 2 uses) | MANUALLY REVIEWED PROPOSAL | **world** | Repairs item HP and degradation in the inventory periodically while the power runs: a repair process, like a long activity (Q9). |
| delayed | group 690 (`EOC_XEDRA_CHRONOMANCER_UNSTABLE_POWERS`, 1 use) | MANUALLY REVIEWED PROPOSAL | **world** | Every 30 min–2 h: if chronomancy toggles are active, a chance to lose them all. An overuse hazard on maintained powers at hour scale (07c principle 5): world. Depends on the pending maintained-power upkeep rule. |
| delayed | group 691 (`EOC_XEDRA_TIME_LOOP_LOOP`, 2 uses) | MANUALLY REVIEWED PROPOSAL | **action** | Restores the caster's saved state every 5 s during the Time Loop self-buff; must stay at combat pace: action. |

## Fields and core effect (4)

| kind | entry | new status | clock | evidence and reasoning |
|---|---|---|---|---|
| field | fd_frozen_time (Xedra_Evolved) | MANUALLY REVIEWED PROPOSAL | **action** | Impassable, indestructible tile (`move_cost -1000`, `half_life 1 s`, `linear_half_life`) placed by the Time Bubble spell (`chronomancer.json:220`, up to ~600 s) and a monster emitter. It is a temporary barrier; nothing in its definition or in C++ touches a clock. A tactical field (Q14 #4 analogue). Proposed, not approved, because the owner flagged it. |
| field | fd_frozen_time_permanent (Xedra_Evolved) | MANUALLY REVIEWED PROPOSAL | **neutral** | No half-life; made from fd_frozen_time by the "cement time" spell (`chronomancer.json:414`): a permanent wall-like field. |
| field | fd_xedra_dreamer_accelerated_time (Xedra_Evolved) | MANUALLY REVIEWED PROPOSAL | **action** | 2 s field emitted by the dreamer generator effect; applies the 2 s SPEED buff. Tactical field. |
| core effect | effect_portal_storm_dungeon_time_tracker | UNRESOLVED | **design decision (encounter pacing)** | Behaviour understood (`07e` §4): its intensity rises once per tick while in the portal-storm dungeon; `EOC_PORTAL_STORM_DUNGEON_CRAWLING_TRACKER` spawns stronger reflections at intensity 0, 5, 10, … **Alternatives:** (a) Action Time: escalation per real minute as in vanilla; (b) World Time: escalation 4.8× faster per real minute. **Recommendation:** (a), with the same reasoning as the Sky Island raid timer. Also: the effect is defined twice (tick 60 s and 120 s), and the dungeon is a dimension, which only the host can enter today (`08` §3.2). |
