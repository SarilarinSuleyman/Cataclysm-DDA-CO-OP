# Manual review of the remaining clock items (after Q15)

- **Status:** read-only review, 2026-11-29. No code, data or mod content changed. Nothing here is approved by the review itself.
- **Part of:** `07_remaining_clock_audits.md` (summary in §10). Earlier manual reviews: `07c` (Magiclysm, MindOverMatter, Xedra Evolved effects), `07d` (all EOCs).
- **Scope:**
  - §1: the **185 effect types in the 18 other mods** (`07a` rows that were AUTO PRE-CLASSIFIED).
  - §2: the **75 mod field types** (`05b` §1).
  - §3: the **21 mod countdown items** (`05b` §4).
  - §4: the **54 core effects that were UNRESOLVED** in `07a`, including the 12 `maimed_*` monster injuries and the 8 internal helpers.
  - §5: a check of the **27 long countdown processes** against their implementation.
  - §6: a **multiplayer compatibility assessment** of the mods, kept separate from the clock question.
- **Method:** for every entry I read its definition and **every reference** in `data/json`, `data/mods`, `src` and `tests` (a full-text search for the quoted id, not only the keys an automatic index knows), with the duration used at each site. The clock follows the gameplay purpose seen at the callers, never the nominal duration alone.
- **Evidence column:** file and line (or object id) of the definition, the applications and the readers. Paths without a prefix are inside the mod's own folder.

## Status levels and codes

Every row keeps one of the four established levels. **None of the rows below uses AUTOMATICALLY PRE-CLASSIFIED**: all were reviewed by hand.

| code | status | clock basis |
|---|---|---|
| A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | combat effects, hazards, acute poison, short combat drugs |
| A11 | APPROVED category (Q10 #11), mapping reviewed by hand | combat spells, buffs, perk procs, cooldowns that follow their ability |
| W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | diseases, healing, long-acting drugs and their comedowns |
| W8 | APPROVED category (Q10 #8), mapping reviewed by hand | radiation, addiction, mutation (incl. vitamin-excess effects of mutagens) |
| WS | APPROVED category (Q9 sleep), mapping reviewed by hand | follows sleep |
| S6 | APPROVED (Q14 #6 NPC social timers) | NPC dialogue cooldowns |
| C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | explosive fuses and tactical countdowns |
| FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | tactical or combat fields: action, unloaded decay by action time |
| N | MANUALLY REVIEWED PROPOSAL | neutral: carrier, maintained power, state flag or activity marker without own timing |
| D | MANUALLY REVIEWED PROPOSAL (never applied) | defined but never applied anywhere |
| O | MANUALLY REVIEWED PROPOSAL (obsolete) | obsolete copy kept for old saves |
| T / FX | MANUALLY REVIEWED PROPOSAL (test fixture) | test fixture: no gameplay; keep vanilla turn semantics so tests stay valid |
| PA / PW | MANUALLY REVIEWED PROPOSAL | proposed action / world |
| PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | default clock plus a per-application override (Q15 #4 approved the mechanism; the mapping is a proposal) |
| FA / FG / FH / FL / FN | MANUALLY REVIEWED PROPOSAL | field: ambient action / gore world / heated air (spread action, temperature world) / light (action, long-light flag) / no decay |
| U / FU | UNRESOLVED | missing information named in the row |

## Review principles added in this pass (proposed; for owner review)

These extend the `07c` principles (buff clock follows what it is measured against; maintained powers neutral; carriers neutral; long-acting consumables world; overuse effects by scale).

1. **Vitamin-excess and vitamin-deficiency effects are derived.** `Character::update_vitamins()` (`character_health.cpp:3088-3115`) adds them for 1 turn as permanent with an intensity from the vitamin level. Their clock is the vitamin's own process (mutagen vitamins: mutation progression, Q10 #8; toxin vitamins: disease, Q10 #6).
2. **Activity markers follow their activity.** An effect applied together with `u_assign_activity` and removed when the activity ends (Aftershock esper study, XedraWood spirit quest and tattoo meditation) has no own timing; the activity gets world credit (Q9). Trackers that must outlast the activity follow it too.
3. **Permanent applications have no clock.** A weakpoint or EOC application with `permanent: true` or `PERMANENT` never counts down (`weakpoint.cpp:310` passes the flag), whatever duration number sits next to it.
4. **Long injuries and long drugs on monsters: the fight is the same under both clocks.** A 1-day monster injury or serum lasts far longer than any fight under either clock. The clock only decides when the monster recovers, which is monster regeneration (row 5a, world proposed). So the proposal is a **default of action with a per-application override to world** for these timed long applications (Q15 #4 mechanism).
5. **Per-turn hazard rolls keep their count under action.** Teleglow rolls its random teleports once per processed turn, with odds tied to the remaining duration. Under the action clock an episode keeps the vanilla expected number of teleports; under world it would hold 4.8× fewer.
6. **Retry windows are not durations.** `tindrift` fires once on the first turn it finds a corner floor and sets its own duration to 0; its 1 s to 1 day durations are only how long it may keep trying.
7. **Where a long buff is consumed decides its clock.** Portal-dungeon punishments act on the ongoing crawl (action). Portal-dungeon rewards of 2–14 days are used afterwards in normal life over the following days (world). Both stay proposals under the existing "long combat-relevant buffs" flag.
8. **Fields:** decay and spread follow the field's role. Tactical and weapon fields are action (Q14 #4). Heated or cooled air follows the core heater proposal (spread action, temperature effect world). Gore follows the core gore proposal (world). Fields without a half-life do not decay and are neutral; their emitters run per call in active areas.

## 1. Effects in the 18 other mods (185 rows)

- **Result:** 88 APPROVED (category mapping reviewed by hand), 97 MANUALLY REVIEWED PROPOSAL, 0 UNRESOLVED, 0 AUTOMATICALLY PRE-CLASSIFIED.
- `psi_stunned` is defined by both Aftershock and XedraWood, and `zombie_virus` by both classic_zombies and deadly_bites, so 183 unique ids give 185 rows.
- Ids shared with MindOverMatter (`psi_*`, `effect_monster_heightened_reflex_enhanced`, `effect_photokinetic_illuminate_enemy`, `effect_radiation_aura`) got the same result as their `07c` row.

| mod | rows | approved | proposal | unresolved |
|---|---|---|---|---|
| aftershock_exoplanet | 64 | 29 | 35 | 0 |
| BombasticPerks | 36 | 24 | 12 | 0 |
| XedraWood | 21 | 12 | 9 | 0 |
| Sky_Island | 14 | 0 | 14 | 0 |
| TEST_DATA | 12 | 0 | 12 | 0 |
| Isolation-Protocol | 10 | 7 | 3 | 0 |
| Limb_WIP | 5 | 1 | 4 | 0 |
| DinoMod | 4 | 3 | 1 | 0 |
| Perk_melee | 4 | 2 | 2 | 0 |
| desert_region | 3 | 2 | 1 | 0 |
| classic_zombies | 3 | 2 | 1 | 0 |
| deadly_bites | 2 | 2 | 0 | 0 |
| hunvre | 2 | 0 | 2 | 0 |
| CrazyCataclysm | 1 | 1 | 0 | 0 |
| Defense_Mode | 1 | 0 | 1 | 0 |
| My_Sweet_Cataclysm | 1 | 1 | 0 | 0 |
| No_Hope | 1 | 1 | 0 | 0 |
| TropiCataclysm | 1 | 1 | 0 | 0 |

| mod | id | code | status | clock | reasoning | evidence (callers) | multiplayer note | open dependency |
|---|---|---|---|---|---|---|---|---|
| aftershock_exoplanet | `afs_ai_defensive` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | monster AI combat stance (defensive mode of the Zenit robot); set by its own special attack, cleared by its counter-attack; gates which weakpoints and attacks apply | zenit.json:51 u_add_effect 10 min (monster attack EOC eoc_zenit_def), :68 u_lose_effect; robot_weakpoints.json conditions ×5 | — | — |
| aftershock_exoplanet | `afs_android_crawling` | N | MANUALLY REVIEWED PROPOSAL | **neutral (permanent)** | monster injury from a weakpoint; every application has `permanent: true`, so the 86,400 s duration never counts down (`weakpoint.cpp:310` passes `permanent`) | robot_weakpoints.json:221,229 (permanent, 86400); checked by robots.json ×3, monster_attacks.json ×3, core netherium_weakpoints.json:84 | — | — |
| aftershock_exoplanet | `afs_badpoison` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | acute poison from a hazard field and a damage type; immediate harm during or right after exposure | field.json:161 fd_toxic_foam 10 min; damage_types.json:97 npc_add_effect 5 min; cured by afs_cureall (removes_effects) | — | — |
| aftershock_exoplanet | `afs_combat_stims` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | combat stimulant (short combat drug, Q14 #5) | combat_brute.json:106 mutation EOC 10 min; medicine.json:103 item effect 40 min (with pkill3) | — | — |
| aftershock_exoplanet | `afs_cryosuit_warning` | PA | MANUALLY REVIEWED PROPOSAL | **follows the cryosuit power drain (proposed action while the suit is worn and active)** | alert throttle: suppresses repeat low-power popups for 15 min (<5 %) or 45 min (<15 %); its pace should match the drain of the suit battery it warns about | cryosuit_eocs.json:50,63 (afs_cryosuit_ui_eoc via enchantment spell); the warning also removes `sleep` and uses `popup_w_interrupt_query` | the warning wakes the sleeper and interrupts: an emergency interruption source for fast-forward (Q13); per-player UI state | clock of worn-device battery drain (Q14 short tactical devices vs long environmental devices) is not decided for cryosuits |
| aftershock_exoplanet | `afs_cureall` | N | MANUALLY REVIEWED PROPOSAL | **neutral (instant)** | consumable marker with no duration in JSON (default 1 turn); its only job is `removes_effects: afs_badpoison` and a painkiller floor while present | comestibles.json:14 item effect without duration (with core panacea 1 min, cureall) | — | — |
| aftershock_exoplanet | `afs_generic_speed_bonus` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 1 s speed/dex buff from a hit enchantment (combat proc) | spells.json:150 spell 1 s; enchantments.json:24 hit_you_effect | — | — |
| aftershock_exoplanet | `afs_hack_done` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 3 s helper marking that a hack attempt just finished, read by the next EOC in the same hacking sequence | hacking_eoc.json:14 (3 s, with turn_cost 1 s), :119 condition | — | — |
| aftershock_exoplanet | `afs_isohypsa_overwatch` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 5 s monster self-buff (combat) | monster_spells.json:21 spell 5 s | — | — |
| aftershock_exoplanet | `afs_medigel_eff` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | medical gel: raised healing rate on one body part for 3 days; long-term healing (Q10 #6) | drug_eoc.json:26 add 3 days (after disinfect trigger), :14 removed per body part | — | — |
| aftershock_exoplanet | `afs_medigel_eff_trigger` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 2 s helper set by the medigel item so the disinfect event EOC knows to apply the 3-day effect | medicine.json:78 item effect 2 s; drug_eoc.json:22 condition | — | — |
| aftershock_exoplanet | `afs_remove_stun_biological` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | enchantment carrier from a mutation, no own timing | combat_brute.json:65 ench_effects | — | — |
| aftershock_exoplanet | `afs_rocket_flight` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 1.5 s levitation from a jetpack rocket-jump spell (movement action) | jetpack_spells.json:33 spell 150 moves | — | — |
| aftershock_exoplanet | `afs_tried_to_bribe` | S6 | APPROVED (Q14 #6 NPC social timers) | **world** | NPC dialogue cooldown after a failed bribe, 24 h | ground_quartermaster.json:111 npc_add_effect 24 h; :82,:89 conditions | NPC-held state; must be synchronised with the NPC, and is shared by all players (one player's failed bribe locks the others out) | — |
| aftershock_exoplanet | `afs_tried_to_buy_car` | S6 | APPROVED (Q14 #6 NPC social timers) | **world** | NPC dialogue cooldown after a failed purchase, 24 h | uica_vehicle_marchant_talk.json:208 npc_add_effect 24 h | as afs_tried_to_bribe | — |
| aftershock_exoplanet | `afs_weapon_disabled` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | weapon-arm disable from a weakpoint; neither entry sets `duration` or `permanent`, so the weakpoint default of 1 s applies (`weakpoint.cpp:285-286`); a re-applied tactical disable | robot_weakpoints.json:248,254 (no duration); checked by robots.json ×3 and the weakpoint at :244 | — | data note only: the 1 s default may not be what the mod intends (the effect has max_duration 100 d); not changed |
| aftershock_exoplanet | `decreased_performance` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | 6 h comedown after a performance-enhancing bionic injection; long-acting drug after-effect (Q14 #5 long-acting) | bionic_eocs.json:47 add 6 h, :33 removed | — | — |
| aftershock_exoplanet | `effect_afs_electrokin_hacking_interface` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained psionic power: applied PERMANENT by an initiate EOC, removed when maintenance lapses (07c principle 2) | electrokinesis_concentration_eocs.json:61 PERMANENT, :90 removed; upkeep via EOC_AFS_POWER_MAINTENANCE_* | upkeep EOCs per player | upkeep clock rule (07c/07d flag: maintained-power upkeep) |
| aftershock_exoplanet | `effect_afs_electrokin_personal_battery` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | as above | electrokinesis_concentration_eocs.json:173 PERMANENT, :196 removed | as above | as above |
| aftershock_exoplanet | `effect_afs_electrokin_see_electricity` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | as above | electrokinesis_concentration_eocs.json:9 PERMANENT, :28 removed | as above | as above |
| aftershock_exoplanet | `effect_afs_electrokin_zap_enemies` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | electrical aura that damages adjacent enemies; spell duration scales with level up to 20 min (combat self-buff) | electrokinesis.json:92 spell (level × 80 s + …) | — | listed under the existing flag "long combat self-buffs" (07c) |
| aftershock_exoplanet | `effect_afs_esper_headache` | PA | MANUALLY REVIEWED PROPOSAL | **action** | psionic overuse headache, 15–60 min, with pain and vomit ticks; 07c principle 5 puts minute-scale overload effects on action, hour-scale ones on world | esper_eoc.json:378 rng(900,3600) s (adverse-event EOC) | — | borderline: 60 min of sickness; if the owner treats overuse sickness as disease-like (world), this follows |
| aftershock_exoplanet | `effect_afs_esper_health_penalty` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | defined only (max 30 s); no application, check or removal anywhere in data or C++ | effects_esper.json:136 definition only | — | — |
| aftershock_exoplanet | `effect_afs_esper_studying_power` | N | MANUALLY REVIEWED PROPOSAL | **neutral (activity marker)** | marks the 24 h ACT_AFS_ESPER_STUDYING_POWER activity; removed when the activity ends; the activity gets world credit (Q9) | practice_eocs.json:33 add 24 h with u_assign_activity 24 h; :82,:103 removed | — | clock of the activity itself (Q9 long activities) |
| aftershock_exoplanet | `effect_afs_esper_tincture_geist` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | enkindling tincture: a consumable that works on the body for 2–5 h (7200 + rand(10800) s) to awaken powers; long-acting consumable (07c principle 4, Q14 #5 long-acting) | esper_enkindling_eocs.json:15-16 | — | — |
| aftershock_exoplanet | `effect_afs_esper_tincture_side_effects` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | enchantment sub-effect of the four tincture effects; follows its parent | effects_esper.json:34,44,54,64 ench_effects ALWAYS | — | — |
| aftershock_exoplanet | `effect_afs_esper_tincture_spark` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | as effect_afs_esper_tincture_geist | esper_enkindling_eocs.json:28-29 | — | — |
| aftershock_exoplanet | `effect_afs_esper_tincture_sybil` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | as effect_afs_esper_tincture_geist | esper_enkindling_eocs.json:41-42 | — | — |
| aftershock_exoplanet | `effect_afs_esper_tincture_whisper` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | as effect_afs_esper_tincture_geist | esper_enkindling_eocs.json:55 | — | — |
| aftershock_exoplanet | `effect_afs_precog_craft_bonus` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained crafting power, PERMANENT while maintained | precognition_concentration_eocs.json:162 PERMANENT, :198 removed | upkeep EOCs per player | upkeep clock rule |
| aftershock_exoplanet | `effect_afs_precog_craft_bonus_blindness` | PW | MANUALLY REVIEWED PROPOSAL | **world** | 12 h blindness side effect of the crafting trance; removed when the power ends; measured against the crafting session, and crafting gets world credit (Q9) | precognition_eocs.json:27 add 12 h, :49 and precognition_concentration_eocs.json:199 removed | — | — |
| aftershock_exoplanet | `effect_afs_precog_damage_foresee` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | combat warning buff, 5–30 min by spell level; removed when it triggers | precognition.json:51 spell; precognition_eocs.json:8 removed on use | — | long combat self-buff flag (07c) |
| aftershock_exoplanet | `effect_afs_precog_danger_sense` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained power, PERMANENT | precognition_concentration_eocs.json:9, :28 | upkeep EOCs | upkeep clock rule |
| aftershock_exoplanet | `effect_afs_precog_dodge_bonus` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained power, PERMANENT | precognition_concentration_eocs.json:116, :133 | upkeep EOCs | upkeep clock rule |
| aftershock_exoplanet | `effect_afs_precog_melee_enhance` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained power, PERMANENT | precognition_concentration_eocs.json:242, :261 | upkeep EOCs | upkeep clock rule |
| aftershock_exoplanet | `effect_afs_precog_ranged_enhance` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained power, PERMANENT | precognition_concentration_eocs.json:64, :83 | upkeep EOCs | upkeep clock rule |
| aftershock_exoplanet | `effect_afs_psi_intense_concentration` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | PERMANENT state set and cleared by the concentration-limit calculation EOC | esper_eoc.json:315 PERMANENT, :322 removed | — | — |
| aftershock_exoplanet | `effect_afs_telekinetic_momentum` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained power, PERMANENT | telekinesis_concentration_eocs.json:9, :26 | upkeep EOCs | upkeep clock rule |
| aftershock_exoplanet | `effect_afs_telepath_sense_minds` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained power, PERMANENT | telepathy_concentration_eocs.json:55, :72 | upkeep EOCs | upkeep clock rule |
| aftershock_exoplanet | `effect_afs_telepathic_psi_armor` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained power, PERMANENT | telepathy_concentration_eocs.json:9, :26 | upkeep EOCs | upkeep clock rule |
| aftershock_exoplanet | `effect_afs_telepathic_suggestion` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained power)** | maintained power, PERMANENT | telepathy_concentration_eocs.json:101, :120 | upkeep EOCs | upkeep clock rule |
| aftershock_exoplanet | `effect_robot_immobilized` | N | MANUALLY REVIEWED PROPOSAL | **neutral (permanent)** | monster disable; the weakpoint entry is `permanent: true` and the reactor-meltdown EOC applies PERMANENT | robot_weakpoints.json:54 (permanent, 86400); monster_weakpoint_eocs.json:9 PERMANENT | — | — |
| aftershock_exoplanet | `effect_telepath_sense_minds` | O | MANUALLY REVIEWED PROPOSAL (obsolete) | **n/a (obsolete)** | Aftershock's old copy, kept in `obsoletion/`; an obsoletion EOC only removes it from old saves (MindOverMatter defines the live effect, reviewed in 07c) | obsoletion/effects.json:7-11,17 | — | — |
| aftershock_exoplanet | `effect_telepathic_psi_armor` | O | MANUALLY REVIEWED PROPOSAL (obsolete) | **n/a (obsolete)** | as effect_telepath_sense_minds | obsoletion/effects.json:11,38 | — | — |
| aftershock_exoplanet | `effect_telepathic_suggestion` | O | MANUALLY REVIEWED PROPOSAL (obsolete) | **n/a (obsolete)** | as effect_telepath_sense_minds | obsoletion/effects.json:10,28 | — | — |
| aftershock_exoplanet | `foamcrete_slow` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 5 min slow from foamcrete ammo; applied by core C++ on projectile hit | src/creature.cpp:1389-1391 add_effect 5_minutes (ammo_effect FOAMCRETE) | — | — |
| aftershock_exoplanet | `migo_rad_away` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world** | mutation-activated radiation purge (rad_min −1 per 600-turn tick, dur_add_perc 35); radiation is world (Q10 #8) | mutation_eocs.json:12 add 5 min | — | — |
| aftershock_exoplanet | `migo_rad_flush` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world** | as migo_rad_away (rad_min −5) | mutation_eocs.json:26 add 15 min | — | — |
| aftershock_exoplanet | `mutagen_mastodon` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world (derived)** | vitamin-excess effect: `Character::update_vitamins()` adds it with 1 turn, permanent, intensity = severity of the mutagen vitamin (`character_health.cpp:3095-3115`); its clock is the mutagen vitamin process, i.e. mutation progression (Q10 #8) | vitamin.json:7 excess; items/mutagen.json vitamins | — | — |
| aftershock_exoplanet | `mutagen_migo` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world (derived)** | as mutagen_mastodon | vitamin.json:18 excess | — | — |
| aftershock_exoplanet | `post_healing_injection` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | 6 h comedown after a healing injection (Q14 #5 long-acting after-effect) | bionic_eocs.json:93 add 6 h, :81 removed | — | — |
| aftershock_exoplanet | `post_speed_injection` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | 6 h comedown after a speed injection | bionic_eocs.json:67 add 6 h, :61 removed | — | — |
| aftershock_exoplanet | `post_strength_injection` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | 6 h comedown after a strength injection | bionic_eocs.json:113 add 6 h, :107 removed | — | — |
| aftershock_exoplanet | `psi_stunned` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | psychic stun from damage types and spells, 1–5 s; same id and role as the MindOverMatter copy (07c: A5) | damage_types.json:232 (1 s), :254 (5 s); telepathy.json:114 spell; esper_eoc.json:459 | — | — |
| aftershock_exoplanet | `sadie_injection` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | 55.6 h (200,000 turns) quest injection: blocks and removes bite, cold and flu, alters sleep, +1 str; disease immunity and body state (Q10 #6) | sadie.json:142 talk response, :203 mission end, both 200,000 turns | — | — |
| aftershock_exoplanet | `smart_targeted` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | target painting that lowers armour, 10–30 s (combat) | spells.json:229 spell 30 s; headset_eocs.json:94 npc_add_effect 10 s; removed by several EOCs | — | — |
| aftershock_exoplanet | `synth_blood_perf` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | 8 h synthetic-blood comedown from a medicine (Q14 #5 long-acting) | medicine.json:28 item effect 28,800 s; removed by synth_blood_permanent | — | — |
| aftershock_exoplanet | `synth_blood_permanent` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | enchantment carrier from a bionic | bionics.json:84 ench_effects | — | — |
| aftershock_exoplanet | `u_met_cyrus` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | legacy definition; the dialogue now uses the variable general_meeting_u_met_cyrus | npcs/cyrus_whately.json:4 definition; :10-28 variable | — | — |
| aftershock_exoplanet | `u_met_millyficent` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | legacy definition only | milly_whately_dialogue.json:4 | — | — |
| aftershock_exoplanet | `u_met_prepnet_gardener` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | legacy definition only | prepnet_dialogue.json:4 | — | — |
| aftershock_exoplanet | `u_met_sadie` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | legacy definition only | sadie.json:4 | — | — |
| aftershock_exoplanet | `u_met_whately` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | legacy definition only | whately_generic_dialogue.json:4 | — | — |
| aftershock_exoplanet | `vahagan_fired_at` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 1 s per-shot limiter so a smart weapon fires once per turn | game_eoc.json:69,85; effects_on_condition.json:118,135 (1 s) | — | — |
| BombasticPerks | `effect_animal` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 30 s combat buff after killing an animal (empath perk) | empath.json:34 add 30 s (kill event EOC) | — | — |
| BombasticPerks | `effect_bombastic_escaped_closetland` | PW | MANUALLY REVIEWED PROPOSAL | **world** | 24 h lockout of the closet-dimension travel after being thrown out of it on falling asleep; tied to the sleep cycle | closetland.json:281 add 24 h; :35 gates EOC_BOMBASTIC_PERKS_CLOSET_STORAGE_TRAVEL_TO_CLOSETLAND | the perk teleports the player into a separate dimension (`dimension_name`): needs per-player dimension support | — |
| BombasticPerks | `effect_ewwww_de_zombie` | PA | MANUALLY REVIEWED PROPOSAL | **action** | zombie camouflage from a consumable, 3–6 h; makes zombies ignore you, cancelled per monster when you attack or bleed; it is measured against zombie encounters, so the 07c rule for combat-relevant buffs applies | ewww_de_zombie.json:46 add 10800 + rand(10800) s; enchantment conditions | the per-monster canceller is monster state that must be synchronised | new instance of the existing flag "long combat self-buffs": at 5 h/day it covers 4.8× more of the game day than in vanilla |
| BombasticPerks | `effect_ewwww_de_zombie_canceller` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 2 min per-monster cancel of the camouflage after you attack that zombie (monster combat state) | ewww_de_zombie.json:113 npc_add_effect 120 s | — | — |
| BombasticPerks | `effect_fungus` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 30 s kill-triggered combat buff | empath.json:56 | — | — |
| BombasticPerks | `effect_hive_queen_canceller` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 2 min per-monster cancel of the insect-ally perk after you attack that insect | hive_queen.json:34 npc_add_effect 120 s | — | — |
| BombasticPerks | `effect_insect` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 30 s kill-triggered combat buff | empath.json:67 | — | — |
| BombasticPerks | `effect_nether` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 30 s kill-triggered combat buff | empath.json:45 | — | — |
| BombasticPerks | `effect_perk_bellringer` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 1 turn marker on the struck target | bellringer.json:10,20 (1) | — | — |
| BombasticPerks | `effect_perk_closetland_sleepiness` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | PERMANENT while in the closet dimension; removed on leaving | closetland.json:123 PERMANENT; :229 and closetland_paths.json ×3 removed | dimension travel (see above) | — |
| BombasticPerks | `effect_perk_closetland_temp_levitation` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 0-duration levitation helper during the dimension transfer | closetland.json:121 (duration 0) | — | — |
| BombasticPerks | `effect_perk_duck_and_weave` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 1 turn dodge buff refreshed by a counter while moving in combat | duck_and_weave.json:16 (1), :40 removed | — | — |
| BombasticPerks | `effect_perk_eagle_eyes` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | perk enchantment carrier | perks.json:153 | — | — |
| BombasticPerks | `effect_perk_firstest_aid` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 2 min bleed-stop bonus after taking damage; part of the bleeding mechanic (Q10 #5) | firstest_aid.json:10 (character_takes_damage event); perks.json:897 BLEED_STOP_BONUS | — | — |
| BombasticPerks | `effect_perk_grit_your_teeth_cooldown` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | cooldown of an in-fight pain-suppression ability; length = current pain × 60 s; a cooldown follows the ability it limits (Q10 #11) | grit_your_teeth.json:17; deactivation scheduled 180 s later | — | long cooldowns possible (pain 100 → 100 min); still follows the ability |
| BombasticPerks | `effect_perk_mighty_thews` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | perk enchantment carrier | perks.json:132 | — | — |
| BombasticPerks | `effect_perk_moonstruck_full` | PW | MANUALLY REVIEWED PROPOSAL | **world** | moon-phase buff refreshed every hour by a recurring EOC (2 h); measured against the lunar cycle and night (07c principle 1) | moonstruck.json:87; EOC_PERK_MOONSTRUCK recurrence 1 h | — | EOC_PERK_MOONSTRUCK clock (07d) |
| BombasticPerks | `effect_perk_moonstruck_new` | PW | MANUALLY REVIEWED PROPOSAL | **world** | as moonstruck_full | moonstruck.json:73 | — | as above |
| BombasticPerks | `effect_perk_moonstruck_waxing` | PW | MANUALLY REVIEWED PROPOSAL | **world** | as moonstruck_full | moonstruck.json:80 | — | as above |
| BombasticPerks | `effect_perk_pantherish_grace` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | perk enchantment carrier | perks.json:142 | — | — |
| BombasticPerks | `effect_perk_percussive_entry` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 2 turn smash bonus | percussive_entry.json:8, :31 removed | — | — |
| BombasticPerks | `effect_perk_rage_against_the_unnatural_penalty` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 3–12 s hit/dodge penalty after a rage proc | rage_against_the_unnatural.json:20,30,44,54 | — | — |
| BombasticPerks | `effect_perk_safety_squint_reduced_vision` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | item enchantment carrier | safety_squint.json:42 | — | — |
| BombasticPerks | `effect_perk_second_chance` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 5 turn pain immunity when death is prevented | second_chance.json:37 | — | — |
| BombasticPerks | `effect_perk_second_wind_cooldown` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 15 min cooldown of a combat stamina ability | second_wind.json:34 | — | — |
| BombasticPerks | `effect_perk_second_wind_currently_active` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 10 s active window of the same ability | second_wind.json:35, :53 removed | — | — |
| BombasticPerks | `effect_perk_situational_uncanny_dodge` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | perk enchantment carrier, active while the remover is absent | perks.json:490 | — | — |
| BombasticPerks | `effect_perk_situational_uncanny_dodge_remover` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 3–5 min cooldown after the uncanny dodge triggers (scaled by dodge skill) | evasion.json:30 | — | — |
| BombasticPerks | `effect_perk_slippery_escape` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 1 turn grab-escape marker | slippery_escape.json:8 | — | — |
| BombasticPerks | `effect_perk_soul_for_soul_sickness_blocker` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | 10 day immunity to cold and flu (removes_effects) granted by eating soup; disease (Q10 #6) | soup_for_the_soul.json:37 | — | — |
| BombasticPerks | `effect_perk_twice_shy` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 5 s dodge buff after the first hit | twice_shy.json:19 | — | — |
| BombasticPerks | `effect_perk_undying_loyalty` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 1 min ally buff from a spell | undying_loyalty.json:31 spell 60 s | — | — |
| BombasticPerks | `effect_perk_undying_loyalty_self` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 5 min cooldown of the same perk | undying_loyalty.json:20 | — | — |
| BombasticPerks | `effect_perk_vengeful` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 2 s retaliation window after taking damage | vengeful.json:24 | — | — |
| BombasticPerks | `effect_zombie` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 30 s kill-triggered combat buff | empath.json:23 | — | — |
| BombasticPerks | `spinach_strength` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 1 min strength buff from eating spinach (short combat consumable, Q14 #5) | popeye.json:30 spell 6000 moves | — | — |
| classic_zombies | `effect_zombie_pile_on` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 10 turn pile-on from a zombie grab attack; cleared by an EOC on the `avatar_moves` event | zombies.json:71 (classic_zombies) and XedraWood zombies.json:73 (10); EoCs.json:21-22 | the clearing EOC listens to `avatar_moves`, which fires for the avatar only; a second player hit by the attack keeps the effect for its full 10 turns | — |
| classic_zombies | `zombie_virus` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | disease: core C++ applies it permanently on a DEADLY_VIRUS bite (`mattack_actors.cpp:1237`); intensity rises once per game day (`int_decay_tick` 86,400) to death | contagion/effect.json:5; Xedra Evolved interaction EOCs remove it | — | daily step uses a calendar modulo (`05` §3 fix) |
| classic_zombies | `zombie_virus_scratch` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | marked "not currently functional" in its own comment; only listed in a Xedra Evolved `removes_effects` | contagion/effect.json:37; Xedra_Evolved immunities.json:7 | — | — |
| CrazyCataclysm | `mutagen_troglobite` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world (derived)** | vitamin-excess effect of the troglobite mutagen vitamin (see mutagen_mastodon) | vitamin excess (core-style mutagen item) | — | — |
| deadly_bites | `antivirals` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | 16 h antiviral medication that resists the virus (Q14 #5 long-acting medication) | effect_on_conditions.json:24,26 add 16 h | — | — |
| deadly_bites | `zombie_virus` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | disease: PERMANENT, intensity rises on `int_decay_tick` 86,400 (one step per game day) until death; also applied by core C++ for DEADLY_VIRUS monsters (`mattack_actors.cpp:1237`, 1 turn, permanent) | effect_on_conditions.json:16-51; effects.json:14 | — | the daily intensity step uses a calendar modulo (`05` §3 fix) |
| Defense_Mode | `mysterious_stranger_cooldown` | PW | MANUALLY REVIEWED PROPOSAL | **world** | 2 day cooldown between visits of the Mysterious Stranger perk NPC; an encounter-pacing timer | mysterious_stranger.json:22 | spawns an NPC near one player; who owns the visit in co-op is undecided | encounter-pacing flag (07d) |
| desert_region | `blind` | PA | MANUALLY REVIEWED PROPOSAL | **action, with per-application override for the overdose blackout** | desert_region redefines the core `blind` effect; its callers are the core callers, so it follows the core proposal (07a: action, per-application override for the 30–60 min overdose blackout, 07 §7.2) | weather/fd_dust.json:118 redefinition; core callers (explosions, flashbangs, spells, fields) | the override drops the core limb_score_mods (vision, night vision, reaction) in every game that loads this mod; a content difference, not a clock one; not changed | core `blind` approval |
| desert_region | `dust_storm_blind` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 2–10 s blindness from standing in the dust-storm field (immediate hazard); refreshed while in the field | fd_dust.json:20,30,56,66,92 (fd_dust_storm intensity levels) | — | field clock (see the field review) |
| desert_region | `dust_storm_dust` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 2–15 s inhaled dust from the same field | fd_dust.json:12,48,84 | — | field clock |
| DinoMod | `mutagen_horns` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world (derived)** | vitamin-excess effect (see mutagen_mastodon) | vitamin.json:18 | — | — |
| DinoMod | `mutagen_stego` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world (derived)** | vitamin-excess effect | vitamin.json:7 | — | — |
| DinoMod | `mutagen_tyrant` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world (derived)** | vitamin-excess effect | vitamin.json:29 | — | — |
| DinoMod | `u_met_yoshimi` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | legacy definition; the dialogue uses the variable general_meeting_u_met_yoshimi | NC_Yoshimi.json:41 | — | — |
| hunvre | `oneirosis_effect` | PW | MANUALLY REVIEWED PROPOSAL | **world (derived)** | vitamin-excess effect of oneirosis_vitamin (rate 0; changed ±3 by EOC eoc_oneirosis run from the ship EOC); its clock is that EOC | vitamin.json excess; oneirosis.json:9-10 | — | eoc_oneirosis caller clock (07d) |
| hunvre | `suffocation` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | defined only; no application in data or C++ | effects.json:16 | — | — |
| Isolation-Protocol | `effect_iso_eldritch_cold_damage_blast` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 6–20 s chill debuff from an attack spell | sorcery.json:216 | — | — |
| Isolation-Protocol | `effect_iso_eldritch_cure_poison_disease_gas` | PA | MANUALLY REVIEWED PROPOSAL | **action** | immunity to inhaled toxins from a spell; its value is measured against gas fields and attacks, which are action (Q10 #2 fields in active areas) | sorcery.json:312 (level × 1185 s …) | — | at high level it lasts hours; long tactical buff flag |
| Isolation-Protocol | `effect_iso_eldritch_damage_shield` | N | MANUALLY REVIEWED PROPOSAL | **neutral (maintained)** | PERMANENT while its condition holds; removed by the same EOC | sorcery_effects.json:17, :19, :31 | — | — |
| Isolation-Protocol | `effect_iso_eldritch_imprisonment` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | immobilise-and-invulnerable control spell | sorcery.json:415 (level × 75 + 300 moves) | — | — |
| Isolation-Protocol | `effect_iso_eldritch_invisibile_and_intangible` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 28–84 s (+ per level) invisibility and incorporeal self-buff | sorcery.json:284-298 | — | — |
| Isolation-Protocol | `effect_iso_eldritch_mass_aoe_zombie_destruction_preventer` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | only checked (sorcery_effects.json:124), never applied | sorcery_effects.json:95,124 | — | — |
| Isolation-Protocol | `iso_eff_backup` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 2 s perk proc from a damage type | damage.json:23 | — | — |
| Isolation-Protocol | `iso_eff_geas_buff` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 10 s monster-control perk buff | perk_eoc.json:78,82 | — | — |
| Isolation-Protocol | `iso_eff_hypo_o` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 2 s perk proc | perk_eoc.json:37 | — | — |
| Isolation-Protocol | `iso_heal` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 1 turn heal proc on a body part | perk_eoc.json:28 | — | — |
| Limb_WIP | `no_power_tank_treads` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | low-power state of a bionic limb; core C++ re-adds it for 5 turns each turn while unpowered (`character.cpp:2723-2724`); same id as the core effect, which is APPROVED action (Q10 #11) in `05a`, so it follows the core row | mutation_limbs.json:1348 no_power_effect | — | — |
| Limb_WIP | `prosthetic_arm_l_fake_blocker` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | PERMANENT body-part blocker set and cleared by prosthetic setup EOCs | prosthetics_eocs.json:471-486 | — | — |
| Limb_WIP | `prosthetic_arm_r_fake_blocker` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | as above | prosthetics_eocs.json:449-464 | — | — |
| Limb_WIP | `prosthetic_leg_l_fake_blocker` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | as above | prosthetics_eocs.json:441-444 | — | — |
| Limb_WIP | `prosthetic_leg_r_fake_blocker` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | as above | prosthetics_eocs.json:433-436 | — | — |
| My_Sweet_Cataclysm | `gummed` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 2–40 s impeding effect from the gum-web field (like core webs) | sweet_field_type.json:15,30,46 | — | field clock |
| No_Hope | `flaming_eye_warming_up` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | monster attack wind-up (max 60 s) before the flaming eye fires | monster_attacks.json:4-6; enchantments.json:35-42; monsters.json:553 | — | — |
| Perk_melee | `perk_blind_check` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | set while blind and fighting unarmed (static EOC), removed when not; the 4 day duration is only an upper bound | martial_arts.json:59-60 | — | — |
| Perk_melee | `perk_dex_bonus` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 2 s momentum buff on movement | shared_eocs.json:143; eoc_clears.json ×3 removed | — | — |
| Perk_melee | `perk_hit_marker` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 2 s per-target hit stack | shared_eocs.json:46,54 | — | — |
| Perk_melee | `perk_insight` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | stacking combat resource: 4 day nominal duration, but it is spent on hit, cleared every 20 s when no monster is within 20 tiles, and cleared when the style changes | Insight_eocs.json:25-86; enchantments.json ×3 | — | the recurring EOCs that clear it are combat timers (07d) |
| Sky_Island | `challenge_mode_speed_reduction` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | PERMANENT speed penalty while in the challenge-mode raid dimension | challenge_mode.json:131, :31 removed | raid dimensions | — |
| Sky_Island | `effect_island_radblock` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | mutation enchantment carrier | mutations.json:112 | — | — |
| Sky_Island | `effect_island_steady` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | mutation enchantment carrier | mutations.json:128 | — | — |
| Sky_Island | `effect_si_lilin_no_ruach_upgrades` | PW | MANUALLY REVIEWED PROPOSAL | **world** | 3 day block on spending ruach after the Sky Island return fix refilled the lilin ruach vitamin; measured against the vitamin economy (world) | xedra_evolved/eocs_healing.json:10 (259,200 s); eocs.json:33 | — | — |
| Sky_Island | `effect_sky_island_merchant_attraction` | N | MANUALLY REVIEWED PROPOSAL | **neutral (permanent)** | item effect `permanent: true` (duration 99,999,999); removed when the merchant EOC fires | items.json:453; merchant_eocs.json:5,14 | — | merchant EOC clock (07d) |
| Sky_Island | `effect_sky_island_momentary_flight` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 1 turn levitation during the teleport | teleport.json:5 | — | — |
| Sky_Island | `effect_warped_flight` | PA | MANUALLY REVIEWED PROPOSAL | **action** | arrival protection after a warp landing; length from the global setting `invistime` (default 3 s) | teleport.json:105 | one global setting for all players | — |
| Sky_Island | `effect_warped_phasing` | PA | MANUALLY REVIEWED PROPOSAL | **action** | as effect_warped_flight | teleport.json:109 | as above | — |
| Sky_Island | `effect_warped_super_clairvoyance` | PA | MANUALLY REVIEWED PROPOSAL | **action** | arrival scouting vision, length from `scoutingclairvoyancetime` (default 3 s) | teleport.json:114 | as above | — |
| Sky_Island | `effect_warped_waterwalking` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 180 s water-walking from an item spell (movement) | items_spells.json:20 | — | — |
| Sky_Island | `effect_warped_waterwalking_hidden` | PA | MANUALLY REVIEWED PROPOSAL | **action** | arrival protection (invistime, default 3 s) | teleport.json:98 | — | — |
| Sky_Island | `warpcloak` | PA | MANUALLY REVIEWED PROPOSAL | **action** | arrival invisibility, invistime (default 60 s), "get to cover" | teleport.json:94 | — | — |
| Sky_Island | `warpdisintegration` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state; clock in the EOC)** | PERMANENT; added and removed by the expedition sickness-check EOCs, which set the stage | sickness_checks.json:116 PERMANENT; removed ×7; teleport.json:215 | per-player expedition state; Sky Island assumes one expedition | Sky Island expedition timer flag (07d) |
| Sky_Island | `warpsickness` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state; clock in the EOC)** | PERMANENT with intensity 1–6 set by the sickness-check EOCs; Magiclysm, MindOverMatter and Xedra Evolved add it at intensity 3 on their teleports | sickness_checks.json:22-115; teleport.json:138; mod_interactions ×3 | as above | as above |
| TEST_DATA | `debug_no_staggered` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | used only by `tests/enchantments_test.cpp` | tests/enchantments_test.cpp:31 | — | keep vanilla turn semantics so the tests stay valid |
| TEST_DATA | `debugged` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | used only by `tests/effect_test.cpp` (duration clamping) | tests/effect_test.cpp:35-90 | — | as above |
| TEST_DATA | `intensified` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | `tests/effect_test.cpp` | tests/effect_test.cpp:37,144,484 | — | as above |
| TEST_DATA | `max_effected` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | `tests/effect_test.cpp` | tests/effect_test.cpp:38 | — | as above |
| TEST_DATA | `minmaxed` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | defined only (no test reference found) | TEST_DATA/effects.json:28 | — | — |
| TEST_DATA | `test_fatalism` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | `tests/effect_test.cpp` | tests/effect_test.cpp:39 | — | as above |
| TEST_DATA | `test_int_remove` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | `tests/effect_test.cpp` | tests/effect_test.cpp:40 | — | as above |
| TEST_DATA | `test_no_power_leg_l` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | no_power_effect of a test bionic leg | TEST_DATA/bionics.json:98 | — | as above |
| TEST_DATA | `test_no_power_leg_r` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | as above | TEST_DATA/bionics.json:165 | — | as above |
| TEST_DATA | `test_no_radiation` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | `tests/health_test.cpp` | tests/health_test.cpp:12 | — | as above |
| TEST_DATA | `test_rash` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | applied by the fd_test field in `tests/field_test.cpp` | TEST_DATA/fields.json:71,79; tests/field_test.cpp:24 | — | as above |
| TEST_DATA | `test_vitamineff` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | `tests/effect_test.cpp` | tests/effect_test.cpp:41 | — | as above |
| TropiCataclysm | `toxic_glue` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | glue debuff (60–900 s, max 2,250 turns) with damage ticks from a monster spell | spells.json:18 | — | — |
| XedraWood | `effect_flames_tattoo_one` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | bionic (tattoo) enchantment carrier | flames_patterns.json:12 | — | — |
| XedraWood | `effect_forest_traverse_the_wilds` | PW | MANUALLY REVIEWED PROPOSAL | **world** | overland travel buff of about 14–16 h, removed when indoors; travel buffs are measured against overland distance (07c principle 1) | forest_spells.json:164 spell (51,384 s + level terms), :205,:216 removed | — | — |
| XedraWood | `effect_mon_xw_chirurgeon_sleeper` | WS | APPROVED category (Q9 sleep), mapping reviewed by hand | **world** | despite the name it is put on the player: an 8 h marker during the forced 6 h sleep after the chirurgeons prevent death; removed when that sleep ends (follows sleep, Q9) | eoc_chirurgeons.json:77 add 8 h; :118 removed on sleep loss | PREVENT_DEATH + teleport 45–250 overmap tiles away + forced sleep for one player: needs per-player handling of map areas far from the group | — |
| XedraWood | `effect_mon_xw_chirurgeon_tracker` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 6 turn marker from a chirurgeon attack; decides whether a death in that window becomes the abduction | oddities.json:68,77 (6); eoc_chirurgeons.json:55 | — | — |
| XedraWood | `effect_monster_heightened_reflex_enhanced` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | monster combat buff 4.5–25.5 min; same id and role as the MindOverMatter copy (07c: A11) | mi-go.json:34; migo.json:40 | — | — |
| XedraWood | `effect_mountain_tattoo_three` | N | MANUALLY REVIEWED PROPOSAL | **neutral (carrier)** | tattoo enchantment carrier | mountain_patterns.json:64 | — | — |
| XedraWood | `effect_pattern_tattoo_meditation` | N | MANUALLY REVIEWED PROPOSAL | **neutral (activity marker)** | BLIND marker during tattoo meditation; removed when meditation stops or the activity ends | pattern_tattoos.json:39 (24 h), :54; activities.json:17 | — | clock of the meditation activity (Q9) |
| XedraWood | `effect_photokinetic_illuminate_enemy` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | enemy illumination from a monster spell, 5–195 s; MindOverMatter copy is A11 (07c) | mi-go.json:45 | — | — |
| XedraWood | `effect_radiation_aura` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 2–8 s radiation from a monster attack; MindOverMatter copy is A5 (07c) | mi-go.json:88 | — | — |
| XedraWood | `effect_triffid_entangled` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 10–100 s entangle from a triffid spell | triffid.json:10 | — | — |
| XedraWood | `effect_triffid_speed_boost` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 5–30 s triffid self-buff | triffid.json:116 | — | — |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_quest_completed` | PW | MANUALLY REVIEWED PROPOSAL | **world** | 2–7 day lockout of hedge magic after a spirit quest; a long consequence of a long activity (07c principle 5) | activities.json:51,57 (7 days), :77 (2 days on cancel) | — | — |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_questing` | N | MANUALLY REVIEWED PROPOSAL | **neutral (activity marker)** | BLIND/DEAF marker of the 8 h ACT_XEDRAWOOD_HEDGE_MAGIC_SPIRIT_QUEST activity (9 h bound), removed when the activity ends | hedge_recipes.json:358; activities.json:52,58,78 | — | activity clock (Q9) |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_questing_hallu_tracker` | PW | MANUALLY REVIEWED PROPOSAL | **world** | 9 h marker read at the end of the 8 h quest (its intensity enters the roll); must outlast the activity, so it follows the activity (world credit, Q9) | hedge_recipes.json:348 | — | activity clock |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_questing_hunger_tracker` | PW | MANUALLY REVIEWED PROPOSAL | **world** | as hallu_tracker | hedge_recipes.json:356 | — | activity clock |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_questing_thirst_tracker` | PW | MANUALLY REVIEWED PROPOSAL | **world** | as hallu_tracker | hedge_recipes.json:352 | — | activity clock |
| XedraWood | `psi_blind` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 1–10 s telepathic blindness from monster and player spells; MindOverMatter copy A5 (07c) | mi-go.json:186; aftershock telepathy.json:147 | — | — |
| XedraWood | `psi_dazed` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | psychic daze, 1–3 s spells and 2 s damage type; MindOverMatter copy A5 | mi-go.json:124; damage_types.json:26 | — | — |
| XedraWood | `psi_dazed_zap` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 1–4 s daze from shock touches; MindOverMatter copy A5 | aftershock electrokinesis.json:50 | — | — |
| XedraWood | `psi_deaf` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 1–10 s telepathic deafness; MindOverMatter copy A5 | mi-go.json:206 | — | — |
| XedraWood | `psi_stunned` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | psychic stun, 1–5 s; MindOverMatter copy A5 | mi-go.json:145; damage_types.json:20 | — | — |

## 2. Mod field types (75)

- **Mechanism (verified, `05b` §1):** a field with a `half_life` decays against a calendar `decay_time` (so it follows world time unless changed); spread, intensity changes and emitters run per `process_fields()` call; fire ages per call.
- **Result:** 30 APPROVED (Q14 #4 tactical or weapon field, mapping reviewed by hand), 42 MANUALLY REVIEWED PROPOSAL, 3 UNRESOLVED.
- **Fields that are data only:** zone-style fields without a half-life (`fd_foamcrete`, `fd_mirrored`, `fd_dream_wound_shadow`, `fd_kreck_death_debris`), permanent mapgen fog (`fd_fog_permanent`, `fd_sylph_solid_fog`), the `fd_null` sentinel and 11 TEST_DATA fixtures have no independent timing; the table says so instead of giving them a clock.
- **Redefinitions:** Aftershock redefines the core `fd_migo_atmosphere` and `fd_clairvoyant`; MindOverMatter redefines the core `fd_darkness` (half-life 5 min instead of 10 s); Magiclysm and MindOverMatter both define `fd_nullifying_field`; Magiclysm and Xedra Evolved both define `fd_obscuring_fog`. Each follows the role of the core field where one exists.

| mod | id | code | status | clock | reasoning | evidence (placement, emitters, readers) | multiplayer note | open dependency |
|---|---|---|---|---|---|---|---|---|
| aftershock_exoplanet | `afs_heat_drain_field` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 15 s cold field from a monster attack spell (combat); temperature effect lasts seconds | half-life 15 s, accelerated_decay; monster_spells.json:53 | — | — |
| aftershock_exoplanet | `fd_clairvoyant` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | redefinition of the core 1 s clairvoyance field used by many scrying spells and an ammo effect; an in-play vision tool | half-life 1 s; spells.json:125, ammo_effects.json:48, emit.json:5; read by `character.cpp:228`, `map_cache.cpp:51`; also used by Magiclysm, MindOverMatter, Xedra Evolved | — | — |
| aftershock_exoplanet | `fd_deco_mist` | FA | MANUALLY REVIEWED PROPOSAL | **action (ambient, in active areas)** | decorative mist on spaceship maps, 5 s half-life, wandering; no effect on play; follows active-area pacing so the visual does not flicker 4.8× faster | ship.json:253,365 mapgen; field.json:79 wandering_field | — | — |
| aftershock_exoplanet | `fd_deco_mist_e` | FA | MANUALLY REVIEWED PROPOSAL | **action (ambient)** | the wandering source of fd_deco_mist | ship.json:365 | — | — |
| aftershock_exoplanet | `fd_elect_anomaly` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | electrical anomaly from ammo, wanders into fd_electricity (core tactical) | half-life 20 turns; ammo_effects.json:27 | — | — |
| aftershock_exoplanet | `fd_foamcrete` | FN | MANUALLY REVIEWED PROPOSAL | **neutral (no half-life)** | construction marker placed by core C++ while foamcrete hardens into floor and wall terrain; no decay | `projectile.cpp:130-149` add_field fd_foamcrete; no half_life | — | — |
| aftershock_exoplanet | `fd_hot_airAC` | FN | MANUALLY REVIEWED PROPOSAL | **neutral (no half-life); temperature effect world** | permanent air-conditioning field placed by mapgen and refreshed by terrain emitters; no decay; its temperature contribution feeds body temperature (Q10 #8 world) | no half_life; ship.json:53, gunship.json:34; afs_emit_AC on spaceship terrain | — | — |
| aftershock_exoplanet | `fd_hot_airAC_temporary` | FH | MANUALLY REVIEWED PROPOSAL | **action for spread and decay; world for the temperature effect** | heated air from a survival heater appliance (120 s half-life, refreshed while the heater runs); follows the core heater-air proposal | afs_emit_survival_heater on appliances.json:85 | — | core heater-air rows are proposals |
| aftershock_exoplanet | `fd_migo_atmosphere` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action (decay and spread); emitter per call** | redefinition of the core field of the same id (core: tactical, migo_atmosphere debuff 5–25 s); same role, so it follows the core row | half-life 10 min, gas; emitted by core alien furniture (emit_migo_atmosphere, qty 300); Xedra Evolved checks it | — | core row approval status (see note on `05b` §1 staleness) |
| aftershock_exoplanet | `fd_rad_glimmer` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | radiative glimmer from grenades, spells, an energy shield and reactor furniture; immediate radiation and light | half-life 1 turn; grenades.json:185; spells.json:61,203; emitters | reactor furniture is a permanent emitter (per call in active areas) | — |
| aftershock_exoplanet | `fd_toxic_dust` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 5 s toxic dust from xeno terrain (2 % chance emitter); immediate poison hazard | half-life 5 s; terrain emitters weak_toxic_dust | — | — |
| aftershock_exoplanet | `fd_toxic_foam` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | toxic foam from a grenade and ammo; applies poison 2 min and afs_badpoison 10 min (weapon field) | half-life 1 h; grenades.json:228, ammo_effects.json:53 | — | 1 h half-life: with action decay it lingers 4.8× more world time than under calendar decay |
| desert_region | `fd_dust_storm` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action for the field; storm presence follows the weather EOC** | 20 s dust gusts set over a 150-tile radius by a weather EOC during dust storms; applies dust_storm_dust and dust_storm_blind (immediate hazard). The field is a hazard (action); how long the storm lasts is weather (world), set by the EOC that keeps placing it | weather_eoc.json:169 u_set_field radius 150; half-life 20 s | `u_set_field` is placed around one player (`u_`); other players far away get no dust; per-player weather fields | weather EOC clock (07d) |
| Isolation-Protocol | `fd_crawling_darkness` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 5 min darkness from a sorcery spell (looks like fd_darkness) | sorcery.json:113 | — | — |
| Magiclysm | `fd_alkahest` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | alkahest splatter from a shapeshifter attunement spell; applies the alkahest hazard (07c: A5) | Shapeshifter.json:24; half-life 8 h, liquid | — | 8 h half-life: lingering residue; under action decay it lingers 4.8× more world time; owner may prefer the gore rule (world) |
| Magiclysm | `fd_cold_energy` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 3 s ice haze from a worn permafrost attunement emitter; applies ice_energy | Permafrost_Mage.json:43 | — | — |
| Magiclysm | `fd_dazzling_thaumic` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 1 turn dazzle emitted by thaumic zombies; applies blind 2–10 s (combat) | zombies.json:57,70,96 | — | — |
| Magiclysm | `fd_eshaper_dust` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 20 s dust (vision block) emitted by an earthshaper enchantment | enchantments/Spells.json:40; migration items.json:212 | — | — |
| Magiclysm | `fd_fog_permanent` | FN | MANUALLY REVIEWED PROPOSAL | **neutral (permanent)** | mapgen fog in the black dragon lair with a half-life of 999,999,999 min (never decays) | black_dragon_lair.json:83-421 | — | — |
| Magiclysm | `fd_fright` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 2 min dread field emitted by a dragon; applies frightful presence 2 s (combat) | dragon.json:65 | — | — |
| Magiclysm | `fd_kelvinist_cold` | FH | MANUALLY REVIEWED PROPOSAL | **as above** | chilled air from a kelvinist effect emitter | Magiclysm effects.json:1378 | — | — |
| Magiclysm | `fd_kelvinist_warmth` | FH | MANUALLY REVIEWED PROPOSAL | **action for spread and decay; world for the temperature effect** | heated air from a kelvinist effect emitter (qty 300) | Magiclysm effects.json:1360 | — | — |
| Magiclysm | `fd_mana_overload` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action for the field** | 10 s shimmer from hitting or destroying mana furniture; it applies effect_mana_overload for 15 min to 24 h, whose clock is the effect's (07c) | furniture.json:204-205 | — | effect_mana_overload clock (07c) |
| Magiclysm | `fd_nullifying_field` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | as the MindOverMatter row; Magiclysm emits it from a disjunction zombie | zombies.json:193 emit_magic_disjunction | same id in two mods | — |
| Magiclysm | `fd_obscuring_fog` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 7 min obscuring fog from stormshaper spells and an enchantment emitter (vision block); Xedra Evolved defines the same id | stormshaper.json:1029,1082; enchantments/Spells.json:15 | two mods define the id | — |
| Magiclysm | `fd_rad_mage_aura` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | radiation cloud of a radiation mage (half-life 100 min) | emit_rad_mage, emit_rad_mage_cloud | — | 100 min half-life: a lingering hazard |
| Magiclysm | `fd_safe_shoppers` | FA | MANUALLY REVIEWED PROPOSAL | **action** | anti-invisibility field emitted by a shop terrain (removes invisibility while you stand in it); a location mechanic | terrain.json:218; half-life 30 min | — | — |
| Magiclysm | `fd_vault_atmosphere` | FA | MANUALLY REVIEWED PROPOSAL | **action (in active areas)** | permanent atmosphere of a vault terrain (30 % chance emitter) that applies vault_atmosphere 250–750 s; a location hazard | terrain.json:192 emit_vault_atmosphere; half-life 10 min | — | — |
| MindOverMatter | `fd_cold_air_nether_chill` | FH | MANUALLY REVIEWED PROPOSAL | **as above** | chill air from a nether attunement spell (qty 200) | nether_attunement_spells.json:22 | — | — |
| MindOverMatter | `fd_cold_air_nether_deep` | FH | MANUALLY REVIEWED PROPOSAL | **action for spread and decay; world for the temperature effect** | chill air from deep nether water terrain (permanent emitter, 50 % chance) | terrain_alien.json:38 | — | — |
| MindOverMatter | `fd_darkness` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | redefinition of the core darkness field (half-life 5 min here); cast by photokinesis and Magiclysm spells | photokinesis.json:174; Magiclysm item_only.json:437, magus.json:8 | the MindOverMatter half-life (5 min) replaces the core 10 s in every game that loads it; not changed | — |
| MindOverMatter | `fd_neutralizing_field` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | as fd_nullifying_field plus a 1 s power shut-off | zombies.json:210 emit_anti_psi_void | — | — |
| MindOverMatter | `fd_nullifying_field` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | anti-psionic hum emitted every 1 s by psi-null zombies; applies effect_psi_null 100–350 s (combat) | zombies.json:24,67,142,281 emit_anti_psi; Magiclysm defines the same id (emit_magic_disjunction) | defined by two mods with the same id; load order decides which wins | — |
| MindOverMatter | `fd_photokin_light_1` | FL | MANUALLY REVIEWED PROPOSAL | **action (light in use; proposed)** | 5 min light from a photokinesis power; light sources are proposed action (34a), the same as the 07c long-light flag | photokinesis.json:74 | — | long light sources flag (07c) |
| MindOverMatter | `fd_photokin_light_2` | FL | MANUALLY REVIEWED PROPOSAL | **action (proposed)** | 15 min light from the same power | photokinesis.json:97 | — | long light sources flag |
| MindOverMatter | `fd_photokin_light_3` | FL | MANUALLY REVIEWED PROPOSAL | **action (proposed)** | 30 min light from the same power | photokinesis.json:120 | — | long light sources flag |
| MindOverMatter | `fd_pyrokinetic_aura` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 1 s burning aura (has_fire) emitted by the pyrokinetic aura power levels 1–12 and a feral psychic; applies aura damage 1–2 s (combat) | effects_psionic.json:1711-1942 emitters; feral_psychics.json:810 | has_fire: treated as an emitter-refreshed weapon field, not as fire progression | — |
| MindOverMatter | `fd_pyrokinetic_heat` | FH | MANUALLY REVIEWED PROPOSAL | **as above** | overheated air from the pyrokinetic fever enchantment | enchantments_baneful.json:26; enchantments_player.json:217 | — | — |
| MindOverMatter | `fd_pyrokinetic_summon_heat_1` | FH | MANUALLY REVIEWED PROPOSAL | **action for spread and decay; world for the temperature effect** | heated air emitted every 1 s by a summoned fire creature; follows the core heater-air proposal | emit_pyrokinetic_summon_heat_1 on psi_summons.json:21 | — | — |
| MindOverMatter | `fd_pyrokinetic_summon_heat_2` | FH | MANUALLY REVIEWED PROPOSAL | **as above** | as above | psi_summons.json:31 | — | — |
| MindOverMatter | `fd_pyrokinetic_summon_heat_3` | FH | MANUALLY REVIEWED PROPOSAL | **as above** | as above (also a zombie) | psi_summons.json:38; zombies.json:345 | — | — |
| MindOverMatter | `fd_pyrokinetic_summon_heat_4` | FH | MANUALLY REVIEWED PROPOSAL | **as above** | as above (also an artifact spell) | psi_summons.json:45; artifacts.json:557 | — | — |
| MindOverMatter | `fd_pyrokinetic_warmth` | FH | MANUALLY REVIEWED PROPOSAL | **as above** | warm air from the pyrokinetic cloak power (1 min half-life) | enchantments_player.json:131 | — | — |
| MindOverMatter | `fd_radiation_aura` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 2 s radiation glow from a monster spell emitter | monsters_spells.json:556 emit_radiation_aura_fields | — | — |
| MindOverMatter | `fd_tear_in_reality_temporary` | FA | MANUALLY REVIEWED PROPOSAL | **action** | 10 min lingering distortion left by teleport powers, artifacts and portal-storm events; a short in-play map feature | half-life 10 min; teleportation.json:901; artifacts.json:895; eoc_portal_storm_effects.json:94; eoc_nether_attunement_events.json:1527 | portal-storm events place it near one player | portal storm EOC clock (07d) |
| My_Sweet_Cataclysm | `fd_gum_web` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | gum webs from a monster emitter (every 30 min); no half-life, so the web stays until cleared, like core webs (tactical); applies gummed 2–40 s | sweet_monsters.json:457; no half_life | — | — |
| other | `fd_null` | FN | MANUALLY REVIEWED PROPOSAL | **neutral (sentinel)** | the null field id used by transforms to remove fields; not a real field | core sentinels.json:56; `string_id_null_ids.cpp:85` | — | — |
| TEST_DATA | `fd_bash_bothfield` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | bash test field | TEST_DATA/fields.json | — | — |
| TEST_DATA | `fd_bash_destroyfield` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | bash test field | TEST_DATA/fields.json | — | — |
| TEST_DATA | `fd_bash_hitfield` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | bash test field | TEST_DATA/fields.json | — | — |
| TEST_DATA | `fd_bash_nofield` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | bash test field | TEST_DATA/fields.json | — | — |
| TEST_DATA | `fd_marker1` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | bash test marker | TEST_DATA furniture.json, terrain.json | — | — |
| TEST_DATA | `fd_marker2` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | bash test marker | TEST_DATA furniture.json, terrain.json | — | — |
| TEST_DATA | `fd_short_halflife` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | test field; keep vanilla turn semantics so the tests stay valid | TEST_DATA/fields.json | — | — |
| TEST_DATA | `fd_test` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | applies test_rash; `tests/field_test.cpp` | TEST_DATA/fields.json | — | — |
| TEST_DATA | `fd_test_green_glow` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | light test field | TEST_DATA/fields.json | — | — |
| TEST_DATA | `test_fd_migration_new_id` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | field-migration test target | field_type_migrations.json:5 | — | — |
| TEST_DATA | `test_field` | FX | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | spell test field | TEST_DATA/magic.json:255 | — | — |
| Xedra_Evolved | `fd_acidic_mist` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 7 min acidic mist from undine mutation spells; applies acidic_mist 2–6 s | undine_mutation_spells.json:165,201 | — | — |
| Xedra_Evolved | `fd_autumn_lost_fog` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 12 min fog from autumn changeling magic; applies blind and deaf 1–3 s; makes NPCs complain | changeling_seasonal_magic_autumn.json:554 | — | — |
| Xedra_Evolved | `fd_blood_karma` | FG | MANUALLY REVIEWED PROPOSAL | **world (cleanup over days)** | karma blood splatter (2 days, accelerated_decay, splattering); gore and residue | emit_blood_karma from an effect enchantment | — | gore rule is a proposal (Q14 #4 "gore may be world") |
| Xedra_Evolved | `fd_dream_wound_shadow` | FN | MANUALLY REVIEWED PROPOSAL | **neutral (no half-life)** | oily sheen placed by map extras and consumed by a monster spell (valid_field); no decay | map_extras.json:857,873; monster_spells.json:248 | — | — |
| Xedra_Evolved | `fd_emerald_poppy_pollen` | FA | MANUALLY REVIEWED PROPOSAL | **action (in active areas)** | 30 min pollen cloud emitted by emerald poppy plants (80 % chance); applies ozmas_peace 2–3 min; a location hazard | furniture-plants.json:84 | — | — |
| Xedra_Evolved | `fd_frozen_time` | FU | UNRESOLVED | **UNRESOLVED** | 1 s "frozen time" zone from chronomancer and dreamer spells and a monster emitter; it freezes creatures in place | chronomancer.json:220; dreamer_spells.json:445; monsterattacks.json:360; zombies.json:98 | the field's purpose is to stop time locally; in co-op it touches both clocks | time-manipulation flag (07c): which clock does a time-freeze stop? |
| Xedra_Evolved | `fd_frozen_time_permanent` | FU | UNRESOLVED | **UNRESOLVED (permanent field)** | stable frozen time made from fd_frozen_time by a chronomancer spell; no half-life | chronomancer.json:414 | as above | as above |
| Xedra_Evolved | `fd_kreck_death_debris` | FN | MANUALLY REVIEWED PROPOSAL | **neutral (no half-life)** | starry fragments emitted when a kreck dies; no half-life, so it stays (like debris) | monster_death_eocs.json:11 | — | — |
| Xedra_Evolved | `fd_mirrored` | FN | MANUALLY REVIEWED PROPOSAL | **neutral (no half-life)** | rainbow glimmer emitted by changeling furniture (15 % chance); no half-life, no effect | furniture.json:32 emit_changeling_mist | — | verify that it is cleared elsewhere; nothing in data removes it |
| Xedra_Evolved | `fd_obscuring_fog` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | Xedra Evolved's definition of the same fog (Magiclysm row above); emitted by an enchantment | Xedra emit.json:45; enchantments/spell.json:7 | same id in two mods | — |
| Xedra_Evolved | `fd_pollen_arvore_weaken` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 10 min weakening pollen from an arvore effect emitter and a martial-art technique | effects.json:1753; elemental.json:191 | — | — |
| Xedra_Evolved | `fd_powder_of_revelation` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 30 s revealing powder from a thrown alchemy item; applies effect_xe_reveal_invisibility 2 min (combat utility) | alchemy.json:200 drop_action emit | — | — |
| Xedra_Evolved | `fd_salamander_heat` | FH | MANUALLY REVIEWED PROPOSAL | **action for spread and decay; world for the temperature effect** | heated air from a salamander effect emitter; also read by salamander EOCs as "near heat" | effects.json:2147; salamander_eocs.json:231 | — | — |
| Xedra_Evolved | `fd_shoggoth_dissolution` | FG | MANUALLY REVIEWED PROPOSAL | **world (cleanup over days)** | protoplasm splatter on a shoggoth's death (1 day, accelerated_decay); gore and residue | monster_death_eocs.json:19 | — | gore rule is a proposal |
| Xedra_Evolved | `fd_sylph_solid_fog` | FN | MANUALLY REVIEWED PROPOSAL | **neutral (permanent)** | solid fog with a half-life of 999,999,999,999 and no spread; no placement found in data (only its definition) | field_type.json definition; no placement | — | — |
| Xedra_Evolved | `fd_winter_magic_ice` | FT | APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | **action** | 15 min thin ice from winter changeling magic; knocks down 1–3 s | changeling_seasonal_magic_winter.json:193,571 | — | — |
| Xedra_Evolved | `fd_xedra_dreamer_accelerated_time` | FU | UNRESOLVED | **UNRESOLVED** | 2 s accelerated-time field emitted by a dreamer effect; applies effect_xedra_dreamer_accelerated_time (07c: UNRESOLVED) | effects.json:3819 emitter | as above | as above |

## 3. Mod countdown items (21)

- **Mechanism (verified):** `item.cpp:4832` fires the countdown when `calendar::turn >= countdown_point`; the point is set from `countdown_interval` (`item.cpp:183,447`) or from an arming transform's `target_timer` (`item_transformation.cpp:84,109`). Items with no interval in the table get it from the transform that arms them.
- **Result:** 17 APPROVED (Q10 #10 fuses: every armed grenade, bomb or unstable reactor), 4 MANUALLY REVIEWED PROPOSAL, 0 UNRESOLVED.

| mod | id | code | status | clock | reasoning | evidence | multiplayer note | open dependency |
|---|---|---|---|---|---|---|---|---|
| CrazyCataclysm | `granade_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | active "Granade" (a joke grenade): pin pulled, countdown runs `iuse::granade_act` (random combat effects); a thrown tactical device | crazy_items.json; `item_factory.cpp:2104` GRANADE_ACT; timer set by its arming item | — | — |
| aftershock_exoplanet | `afs_kaburaya_bomb_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed drone explosive; fuse set by the arming transform | grenades.json (target_timer 1–5 s) | — | — |
| aftershock_exoplanet | `afs_demo_charge_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed demolition charge; fuse set by the arming transform | grenades.json:126 target_timer 20 s | — | — |
| aftershock_exoplanet | `afs_HE_grenade_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed HE grenade | grenades.json target_timer | — | — |
| aftershock_exoplanet | `grenade_cryo_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed cryo grenade | grenades.json target_timer | — | — |
| aftershock_exoplanet | `afs_toxic_grenade_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed neurotoxin grenade | grenades.json target_timer | — | — |
| aftershock_exoplanet | `afs_reactor_unstable` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | 3 s to detonation of an unstable reactor item (SPAWN_ACTIVE); a combat hazard fuse | grenades.json countdown_interval 3 s, explosion power 28,000 | — | — |
| MindOverMatter | `grenade_inferno_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed inferno grenade, 5 s | weapons.json | — | — |
| MindOverMatter | `grenade_inferno_makeshift_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed makeshift inferno grenade, 5 s | weapons.json | — | — |
| MindOverMatter | `grenade_anti_psi_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed null grenade, 5 s, casts a spell | weapons.json | — | — |
| MindOverMatter | `pyrokinetic_matrix_crystal_bomb_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | destabilised crystal bomb, 5 s | weapons.json | — | — |
| Magiclysm | `alchemist_bomb_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | lit mana bomb; fuse set by the arming transform | alchemy_items.json:380 target_timer 8 s | — | — |
| Magiclysm | `fading_embers_active` | PA | MANUALLY REVIEWED PROPOSAL | **action (in active areas)** | Balrog death drop that turns to ash after 20 min unless sealed in an enchanted jar by a recipe; a post-fight loot window, and physically burning embers (like fire, Q10 #2 action in active areas) | death_drops.json:525 (balrog_drops, SPAWN_ACTIVE); recipes/alchemy.json:223 sealed_fading_embers; countdown_interval 20 min, revert_to ash | shared loot in co-op: who gets to seal it | alternative: world (item decay like rot) would leave about 4 real minutes at 5 h/day |
| Xedra_Evolved | `anathema_blood_catalyst_unready` | PW | MANUALLY REVIEWED PROPOSAL | **world** | 4 day alchemical maturing of a vampire-blood mixture; a long process like fermentation (the core long countdown processes are world proposals) | drugs.json countdown_interval 4 days, message, revert_to anathema_blood_catalyst | — | follows the core long-process proposal (`05b` §4) |
| Xedra_Evolved | `inventor_warp_grenade_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed warp grenade, 5 s, casts a detonation spell | consumables.json | — | — |
| Xedra_Evolved | `portable_dark_age_apct` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | armed EMP bomb; fuse set by the arming transform | explosive.json:21 target_timer 50 s | — | — |
| Xedra_Evolved | `inventor_grenade_noise_expl_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | timed energy grenade, 70 s | gun.json:613 target_timer 70 s | — | — |
| Xedra_Evolved | `inventor_grenade_noise_emp_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | timed EMP grenade, 70 s | gun.json:650 | — | — |
| Xedra_Evolved | `inventor_grenade_noise_fire_act` | C10 | APPROVED category (Q10 #10 fuses), mapping reviewed by hand | **action** | timed fire grenade, 70 s | gun.json:695 | — | — |
| MMA | `ki_strike_scroll_act` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 1 s trigger that casts "learn ki strike" from a martial-arts scroll; an immediate use helper | martial.json countdown_interval 1 s, cast_spell learn_ki_strike | — | — |
| TEST_DATA | `test_transform_timed_baton` | T | MANUALLY REVIEWED PROPOSAL (test fixture) | **n/a (test fixture)** | 1 s transform test item | transform_test_items.json | — | keep vanilla semantics for tests |

## 4. Core effects that were UNRESOLVED in `07a` (54)

- **Result:** 15 APPROVED (category mapping reviewed by hand), 38 MANUALLY REVIEWED PROPOSAL, 1 UNRESOLVED.

### 4.1 The 12 `maimed_*` monster injuries (reviewed through their callers, Q15 #5)

Every application site was listed with its duration and `permanent` flag. Four kinds of use exist:

| kind | where | durations | clock |
|---|---|---|---|
| permanent weakpoint injury | `permanent: true` weakpoints (e.g. 10 of the 16 `maimed_armor` entries, all `maimed_huntsman_arm`, 4 `maimed_leg`, 4 `maimed_mandible`) | none (never counts down) | neutral |
| short tactical disable | most weakpoint entries | 1–100 s | action (Q10 #5) |
| self-cooldown of a monster attack | `acid_slash` (self_effects_always, 5 turns), Magiclysm `ankheg_acid_spit_self` (2–6 h), `shock_blast` (20 s) | 5 s to 6 h | action (Q10 #11 special-attack cooldowns) |
| long timed injury | 86,400 s non-permanent weakpoints on arthropods, amalgamations, the cellar mega spider, the antlion larva and the Aftershock Zenit; the krav maga disarm technique puts `maimed_arm` on the target for 44,000 turns | 12.2 h – 1 day | world, as a per-application override (principle 4) |

- **Readers:** 110 attacks check "not maimed_arm", 50 "not maimed_leg", 37 "not maimed_mandible", and so on; `monster.cpp:2053` stops a maimed monster from using a wielded weapon. These checks are unaffected by the clock choice.
- **Why not split the effect types:** the long and short uses have the same in-fight meaning; only the recovery afterwards differs, which the override covers without new effect types.
- **Status:** MANUALLY REVIEWED PROPOSAL. The override mechanism is approved (Q15 #4); mapping the long injuries to world rests on row 5a (monster regeneration), which is itself only proposed.

### 4.2 The 8 internal helpers

- `fake_common_cold`, `fake_flu`: diseases carried by NPCs and feral monsters for 1–14 days that infect the avatar within one tile → world (Q10 #6). **Co-op issue:** infection is coded against `get_avatar()` only ("No NPCs for now"), so players 2–4 cannot catch them.
- `effect_portal_dungeon_multi_trigger_limiter`: duration 0, a one-turn guard against a double teleport → action.
- `null`: the sentinel id → n/a. The four `prosthetic_*_fake_blocker`: PERMANENT body-part states → neutral.

### 4.3 All 54 rows

| id | code | status | clock | reasoning | evidence | multiplayer note | open dependency |
|---|---|---|---|---|---|---|---|
| `maimed_acid_gland` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; per-application override: world for the timed 1-day (86,400 s) weakpoint applications; permanent applications are neutral; the monster self-cooldown uses are action (Q10 #11)** | four kinds of application: (1) weakpoint short disables 1–25 s (tactical, Q10 #5); (2) weakpoint 86,400 s non-permanent on amalgamation acid/electric glands, a long injury whose only post-fight role is recovery (row 5a monster regeneration, world proposed); (3) self-cooldowns: acid_slash puts it on the attacker for 5 turns (self_effects_always), Magiclysm ankheg_acid_spit_self for 2–6 h (720,000–2,160,000 moves) — special-attack cooldowns, approved action (Q10 #11); (4) checks: 6 attacks gate on "not maimed_acid_gland" | weakpoints (abomination_weakpoints.json wps_amalgamation_acid/electric 86,400 s; others 1–25 s); monster_attacks.json acid_slash self_effects_always 5; Magiclysm monsterspells.json ankheg_acid_spit_self | effects on monsters are monster state; while a monster is unloaded it is frozen and caught up on load (row 35), so a world-clock injury heals on load | the long ankheg self-cooldown (2–6 h) under action keeps the ankheg unable to spit for 2–6 real hours of active play; owner may want to confirm |
| `maimed_arm` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; per-application override: world for the krav maga disarm technique (44,000 turns ≈ 12.2 h on the target monster)** | core C++ gates weapon use on it (`monster.cpp:2053`); 110 monster attacks check "not maimed_arm"; the only timed application is the player technique tec_krav_maga_disarm (44,000 turns, on damage); the Magiclysm troll spell removes it (regeneration); during a fight both clocks give the same result, afterwards it is recovery (world) | techniques.json tec_krav_maga_disarm tech_effects 44000; `monster.cpp:2053`; Magiclysm mon_troll_regenerate_limb_spell (remove_effect) | monster state | — |
| `maimed_armor` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; per-application override: world for the timed 1-day (86,400 s) weakpoint applications; permanent applications are neutral** | 16 weakpoint applications: 10 permanent (no countdown), 6 timed 86,400 s (arthropod beetle, amalgamation armour, Aftershock Zenit); 12 Aftershock weakpoint conditions check it; one Aftershock EOC removes it (EOC_VOID_SPIDER_CONTROL) | arthropod_weakpoints.json wps_arthropod_beetle; abomination_weakpoints.json wps_amalgamation_armor; Aftershock afs_wps_zenit, afs_wps_android, afs_wps_robot_explode | monster state | — |
| `maimed_capacitor` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; the shock_blast self-application (20 s) is action** | applications: one weakpoint 1–10 s (tactical); the monster spell shock_blast applies it for 2,000 moves (20 s) to targets in the blast including the caster (a discharge cooldown); 4 attacks check it | monster_special_attacks/spells.json shock_blast (effect_str, 2000 moves); weakpoint 1–10 s | — | — |
| `maimed_claws` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action** | no timed application found in data; only checked (2 conditions); kept on the same default as the family | checks in monster attacks (acid_slash, mon_devourer) | — | — |
| `maimed_huntsman_arm` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **neutral (all applications permanent); default action** | 2 weakpoint applications, both `permanent: true`; 1 check | wps_nether_huntsman | — | — |
| `maimed_leg` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; per-application override: world for the timed 1-day (86,400 s) weakpoint applications; permanent applications are neutral** | weakpoints: short 5–100 s (14 entries, tactical), 4 timed 86,400 s (cellar mega spider, arthropod, spider, amalgamation base), 4 permanent; 50 attack checks; EOC_cellar_spider_leg spawns a severed leg monster on maiming | insect_spider.json mon_spider_cellar_mega; arthropod_weakpoints.json; abomination_weakpoints.json; monster_special_attacks/spells.json EOC_cellar_spider_leg | monster state | — |
| `maimed_mandible` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; per-application override: world for the timed 1-day (86,400 s) weakpoint applications; permanent applications are neutral** | weakpoints: short 1–50 s (20 entries), 6 timed 86,400 s (antlion larva, arthropod, centipede, spider, amalgamation acid and mandible), 4 permanent; 37 checks | insect_spider.json mon_antlion_larva; arthropod/abomination weakpoints | monster state | — |
| `maimed_stinger` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; per-application override: world for the timed 1-day (86,400 s) weakpoint applications; permanent applications are neutral** | 1 short (5–30 s) and 1 timed 86,400 s (hymenoptera) weakpoint; 1 check (sting) | wps_arthropod_hymenoptera | monster state | — |
| `maimed_tail` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; per-application override: world for the timed 1-day (86,400 s) weakpoint applications; permanent applications are neutral** | 3 short (5–50 s), 1 timed 86,400 s (amalgamation tail), 1 permanent; 1 check (tail_club) | wps_amalgamation_tail; wps_amphibian_salamander | monster state | — |
| `maimed_tongue` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; permanent application neutral** | 2 short (5–50 s), 1 permanent; 19 checks (giant frogs) | weakpoints of mon_foul_*frog | — | — |
| `maimed_wings` | PO | MANUALLY REVIEWED PROPOSAL (default + per-application override, Q15 #4) | **default action; per-application override: world for the timed 1-day (86,400 s) weakpoint applications; permanent applications are neutral** | 2 short (5–30 s), 2 timed 86,400 s (arthropod flying, amalgamation wing); 3 checks | wps_arthropod_flying; wps_amalgamation_wing | monster state | — |
| `LIXA_decompressed` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | applied by the fd_LIXA_decompression field for 2–6 s (by intensity); an immediate hazard | field_type.json:2432,2446,2460 (2/4/6 s) | — | — |
| `LIXA_unfolded_eff` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | PERMANENT state while "unfolded" in the LIXA location; removed by the return EOC | LIXA_EOCs_spells_traps.json:196 PERMANENT, :1644 removed; checked by labyrinth EOCs | location/dimension state per player | — |
| `VITRIFYING` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state; clock in the EOCs)** | PERMANENT with intensity copied from the variable u_vitri_vitrified; the vitrification EOCs set and clear it | vitrification_effect_on_condition.json:189,312 PERMANENT, :329 removed | — | vitrification EOC clock (07d) |
| `a_turncoat_to_the_end` | N | MANUALLY REVIEWED PROPOSAL | **neutral (marker)** | PERMANENT marker set together with death, read by the end screen | NPC_ANCILLA_DOCTOR.json:810; end_screen.json:202 | one player's death ending: end screens assume one player | — |
| `a_winner_is_u` | N | MANUALLY REVIEWED PROPOSAL | **neutral (marker)** | PERMANENT marker set with u_die on winning, read by end screens | portal_storm.json:116; Xedra Evolved boann.json:1101; end_screen.json:54 | "u_die" to end the game is a single-player assumption: in co-op one player's win kills that player | — |
| `amigara` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 2 min compulsion from the amigara computer failure: forces movement toward the faultline (`avatar_action.cpp:349`) and blocks melee (`melee.cpp:1873`); an in-play horror hazard | `computer_session.cpp:1633` add 2_minutes | `avatar_action.cpp` only checks the avatar; another player would not be compelled | — |
| `artifact_slow_aura` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 9 s "temporal distortion" from an altered-object spell: speed ×0.5, attack speed ×1.5 (a speed modifier, not a clock manipulation) | altered_object_active.json AO_SLOW 900 moves | — | — |
| `artifact_teleportitis_aura` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 40 s aura that casts a random teleport every 4 s (intermittent activation) | altered_object_active.json AO_TELEPORTITIS 4000 moves | — | — |
| `black_incense_effect` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | harm from the enduring black-incense smoke ring (field), damage and stat penalties while crossing it | fd_black_incense; highland_censer.json:85 removed | — | — |
| `effect_mon_feral_serum_user_armus` | PW | MANUALLY REVIEWED PROPOSAL | **world** | a feral monster injects a resilience serum (damage reduction) for 1 day; the fight is the same under either clock, and what remains afterwards is a long-acting drug wearing off (Q14 #5 long-acting), consistent with the 1-day maimed override | feral_humans.json:657 special attack (cooldown 1, range 100), :674 add 1 day | monster state | — |
| `effect_portal_storm_dungeon_time_tracker` | U | UNRESOLVED | **UNRESOLVED** | hidden tracker of time spent in the portal-storm dungeon: added for 2 days on entry; its intensity rises once per tick (int_decay_tick) and EOC_PORTAL_STORM_DUNGEON_CRAWLING_TRACKER spawns stronger reflections at intensity 0, 5, 10, …; this is encounter pacing | portal_storm_effect_on_condition.json:1018 add 2 days, :1045 switch on intensity; **defined twice** in core effects.json (:5240 tick 60 s, "every minute"; :5961 tick 120 s) | the dungeon is a separate dimension entered per player | missing: the owner decision on encounter pacing (07d flag): action keeps the real-time pressure inside the dungeon, world compresses it 4.8×. Also the duplicate definition (60 s vs 120 s tick) must be resolved by content owners; not changed |
| `effect_scarlet_water` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world (derived)** | vitamin-excess effect of water_clean_scarlet_toxin (counter vitamin, rate 30 min, disease_excess stages); poisoning from contaminated water that clears over hours; follows its vitamin process | vitamin.json:693 excess | — | — |
| `effect_tindalos_ignore_cancel` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 45 s per-monster cancel of the golden-incense truce after a hound of Tindalos takes damage (monster combat state) | highland_censer.json:358 npc_add_effect 45 | — | — |
| `golden_incense_effect` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 1 h truce with hounds of Tindalos from a censer spell (360,000 moves); measured against encounters, so it follows the combat-buff rule | highland_censer.json:303 spell_golden_incense; removed by yellow incense | — | long tactical buff flag |
| `green_incense_effect` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 30 s phasing and evasion from the green-incense field | fd_green_incense 30 s | — | — |
| `narrow_viewpoint` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 3 h perception penalty (ps_effect_length = 3 h) as a punishment for an unstable teleport inside the portal-storm dungeon; it affects the ongoing dungeon crawl | portal_storm_effect_on_condition.json:1683 ps_effect_length 3 h, :1700 | — | encounter-pacing flag (portal dungeon) |
| `nl_phase_goo` | A5 | APPROVED category (Q10 #5, Q14 #5), mapping reviewed by hand | **action** | 30 s phasing slow from a netherum labyrinth monster attack | netherum_labyrinth.json:39 | — | — |
| `pd_dex_bad` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world** | "portal dependent" withdrawal: a recurring EOC (15–100 min) applies 50 min stat penalties while away from portals; an addiction-like dependency (Q10 #8 addiction) | portal_dependent_effect_on_condition.json:243 recurrence, :363 add 50 min | — | recurring EOC clock (07d) |
| `pd_int_bad` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world** | as pd_dex_bad (also blocks psionics) | portal_dependent_effect_on_condition.json:385; MindOverMatter eoc_misc.json:121 | — | as above |
| `pd_per_bad` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world** | as pd_dex_bad | portal_dependent_effect_on_condition.json:374 | — | as above |
| `pd_rejection` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world** | as pd_dex_bad: pain and damage for 7–15 min from the same withdrawal EOC | portal_dependent_effect_on_condition.json:434,447 | — | as above |
| `pd_str_bad` | W8 | APPROVED category (Q10 #8), mapping reviewed by hand | **world** | as pd_dex_bad | portal_dependent_effect_on_condition.json:352 | — | as above |
| `pd_strengthened_reality` | PW | MANUALLY REVIEWED PROPOSAL | **world** | reward of 2–14 days (speed and dodge, intensity 1–4) for finishing portal-storm dungeons; it is used after the dungeon, in normal life over the following days | portal_dependent_effect_on_condition.json:616-742 | — | long combat-relevant buff flag (07c): owner to confirm |
| `purple_incense_effect` | A11 | APPROVED category (Q10 #11), mapping reviewed by hand | **action** | 2 min resonance buff from the purple-incense field | fd_purple_incense 2 min | — | — |
| `red_incense_effect` | WS | APPROVED category (Q9 sleep), mapping reviewed by hand | **world** | 24 h marker from the red-incense field that heals you on the next wake-up and is then removed (character_wakes_up event); it follows sleep (Q9) | fd_red_incense 24 h; highland_censer.json EOC_RED_INCENSE_HEAL | — | — |
| `slowed_time` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 4–6 h speed penalty from the sloth attack of portal-dungeon monsters (enchantment SPEED from a global); a speed modifier, not a clock manipulation; it affects the ongoing crawl | monster_special_attacks/spells.json:1156 EOC_sloth_attack | — | long debuff flag; encounter pacing |
| `strengthened_gravity` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 4–6 h carry-weight penalty from the guilt attack; read by `map_architectural.cpp` | spells.json:1181 EOC_guilt_attack | — | as above |
| `strengthened_inertia` | PA | MANUALLY REVIEWED PROPOSAL | **action** | 3 h dexterity penalty, dungeon punishment (see narrow_viewpoint) | portal_storm_effect_on_condition.json:1695 | — | encounter-pacing flag |
| `teleglow` | PA | MANUALLY REVIEWED PROPOSAL | **action** | teleport sickness (C++ hard-coded): 10 min to 10.5 h by source; each turn it rolls random teleports and Tindalos rifts with odds tied to the remaining duration (`player_hardcoded_effects.cpp:495-530`). Action keeps the vanilla expected number of teleports per episode, because the rolls happen per processed turn | `iexamine.cpp:2628` 10 min; `teleport.cpp:398` 30 min; `magic_spell_effect.cpp:1012-1034` 1 h, 5 h, 630 min; `explosion.cpp:919` resonance cascade; bionic EOC 5–40 min; MindOverMatter redefines it | **avatar only**: `eff_fun_teleglow` returns for non-avatars and `resonance_cascade` affects only `get_player_character()` | long hazard condition; if the owner treats it as a disease (world), episodes would hold 4.8× fewer teleports |
| `tindrift` | PA | MANUALLY REVIEWED PROPOSAL | **action** | one-shot trigger: on the first processed turn with a corner floor nearby it spawns Tindalos rift fields and sets its own duration to 0; the 1 s / 5 turns / 10 min / 1 day durations are only retry windows | `player_hardcoded_effects.cpp:526,1250-1259`; core spells.json:1329; MindOverMatter EOCs (1 day, 10 min) | — | — |
| `warped_viewpoint` | PW | MANUALLY REVIEWED PROPOSAL | **world** | portal-dungeon reward: perception +6 for (2–5 d or 4–10 d) × reward level; used after the dungeon over following days | portal_storm_effect_on_condition.json:1561-1565 | — | long combat-relevant buff flag |
| `weakened_gravity` | PW | MANUALLY REVIEWED PROPOSAL | **world** | portal-dungeon reward: carry weight ×1.25 for days (as warped_viewpoint) | portal_storm_effect_on_condition.json:1576-1580; `map_architectural.cpp:53` | — | as above |
| `weakened_inertia` | PW | MANUALLY REVIEWED PROPOSAL | **world** | portal-dungeon reward: dexterity +6 for days | portal_storm_effect_on_condition.json:1546-1550 | — | as above |
| `yellow_incense_effect` | D | MANUALLY REVIEWED PROPOSAL (never applied) | **neutral (never applied)** | defined only; EOC_YELLOW_INCENSE removes the other incense effects but never applies this one | highland_censer.json:225 | — | — |
| `effect_portal_dungeon_multi_trigger_limiter` | PA | MANUALLY REVIEWED PROPOSAL | **action (one-turn guard)** | added with duration 0 just before the teleport so the teleporter EOC does not fire twice in the same turn | portal_storm_effect_on_condition.json:1141,1161 | — | — |
| `fake_common_cold` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | a cold carried by NPCs (game.cpp:10525) and feral monsters (map_creature.cpp:700) for 1–14 days; coughs and infects the avatar within one tile (`player_hardcoded_effects.cpp:167`, `monster.cpp:3646`); disease (Q10 #6) | add rng(1_days, 14_days) | **avatar only**: infection uses `get_avatar()` ("No NPCs for now"), so players 2–4 cannot catch it | cough timing uses `calendar::once_every` (`05` §3 fix) |
| `fake_flu` | W6 | APPROVED category (Q10 #6, Q14 #5), mapping reviewed by hand | **world** | as fake_common_cold, 3–10 days | add rng(3_days, 10_days) | as fake_common_cold | as above |
| `null` | N | MANUALLY REVIEWED PROPOSAL | **n/a (sentinel)** | the null effect id; referenced as a placeholder across mapgen and item groups, never a timed effect | core sentinels; `mattack_actors.cpp` | — | — |
| `prosthetic_arm_l_fake_blocker` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | PERMANENT body-part blocker set and cleared by EOC_PROSTHETIC_EFFECT_BLOCK_SETUP (the Limb_WIP copy is the same, reviewed above) | EOC_PROSTHETIC_EFFECT_BLOCK_SETUP | — | — |
| `prosthetic_arm_r_fake_blocker` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | as above | as above | — | — |
| `prosthetic_leg_l_fake_blocker` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | as above | as above | — | — |
| `prosthetic_leg_r_fake_blocker` | N | MANUALLY REVIEWED PROPOSAL | **neutral (state)** | as above | as above | — | — |

## 5. The 27 long countdown processes: implementation check

- **Implementation (verified):**
  - The countdown compares `calendar::turn` with `countdown_point` (`item.cpp:4832`), so it already runs on **calendar (world) time**.
  - Items in an unloaded area are processed when the area loads (`map::actualize()` → `process_items_in_submap()`, `map.cpp:1274-1275`), and the calendar comparison catches up the whole elapsed time at once. Carried items are processed per turn.
  - Consequence: **world needs no new time base for these items.** The approved fuses (Q10 #10) are the ones that need an action-clock base.
- **Gameplay role (checked per item):** all 27 are food, material or biological processes that run unattended for hours or days: fermentation and culture growth, curing, drying, tanning, crystallisation, and the regrowth of living mi-go armour plates. None is used tactically. `curing_roe_active` (30 min) and `soaking_dandelion_active` (2 h) are short, but they are the same unattended food preparation.
- **Status:** all 27 stay **MANUALLY REVIEWED PROPOSAL: world**. They are close to the approved item-rot rule (Q8: "item rot … world"), but fermentation, curing and regrowth are separate mechanics, so they are not promoted.

| item | interval | process |
|---|---|---|
| `adobe_pallet_full_active` | 7 days | drying of wet adobe bricks (construction material) |
| `soft_adobe_brick_active` | 7 days | drying of a soft adobe brick |
| `aquarium_large_drying_active` | 7 days | sealant drying on a crafted aquarium |
| `aquarium_medium_drying_active` | 7 days | as above |
| `aquarium_small_drying_active` | 7 days | as above |
| `brew_sake_koji_active` | 4 days | fermentation (sake) |
| `young_koji_active` | 4 days | koji culture growth |
| `malting_grain_active` | 4 days | grain malting |
| `soy_wheat_dough_active` | 4 days | fermentation (soy sauce base) |
| `crystallizing_sugar_active` | 14 days | sugar crystallisation |
| `fermentable_fish_mixture_active` | 50 days | fish sauce fermentation |
| `eggs_ferment_active` | 56 hours | fermentation (eggs) |
| `pickles_ferment_active` | 56 hours | fermentation (pickles) |
| `sauerkraut_ferment_active` | 56 hours | fermentation (sauerkraut) |
| `sourdough_young_uncovered_active` | 6 days | sourdough starter growth |
| `sourdough_split_uncovered_active` | 1 day | sourdough starter growth |
| `fermenting_yogurt_active` | 8 hours | fermentation (yogurt) |
| `flask_yeast_active` | 12 hours | yeast culture growth |
| `milk_cream_rising_active` | 6 hours | cream separating from milk |
| `raw_curing_fatty_meat_active` | 8 hours | meat curing |
| `curing_roe_active` | 30 minutes | roe curing (short, but the same food-processing role) |
| `soaking_dandelion_active` | 2 hours | soaking (food preparation) |
| `tanning_hide_active` | 8 hours | leather tanning |
| `tanning_pelt_active` | 8 hours | fur tanning |
| `migo_plate` | 24 hours | living mi-go armour plate regrowing in stages (message, transform) |
| `migo_plate_naked` | 24 hours | as above (regrowth from bare flesh) |
| `migo_plate_undergrown` | 24 hours | as above |

## 6. Multiplayer compatibility assessment (separate from the clock question)

A mod can have a clear clock classification and still be hard to synchronise. The notes below cite concrete evidence only; **no mod is recommended for removal**, and nothing was disabled. "Test" means: include it in a dedicated co-op compatibility test once networking exists.

**Pattern counts per mod** (JSON occurrences; a rough indicator only):

| mod | recurring EOCs | delayed EOC uses | `global_val` uses | dimension use | teleports | `avatar_moves` events | `u_die` | `PREVENT_DEATH` |
|---|---|---|---|---|---|---|---|---|
| MindOverMatter | 170 | 411 | 6 | 10 | 28 | 8 | 7 | 1 |
| Xedra_Evolved | 102 | 264 | 49 | 5 | 33 | 23 | 8 | 7 |
| Magiclysm | 17 | 37 | 8 | 0 | 10 | 6 | 0 | 1 |
| Sky_Island | 4 | 12 | 212 | 16 | 7 | 0 | 1 | 1 |
| aftershock_exoplanet | 9 | 49 | 54 | 1 | 13 | 2 | 2 | 1 |
| Isolation-Protocol | 6 | 9 | 54 | 1 | 6 | 2 | 1 | 1 |
| BombasticPerks | 7 | 10 | 4 | 12 | 6 | 3 | 1 | 1 |
| DinoMod | 0 | 44 | 0 | 0 | 12 | 0 | 0 | 0 |
| Defense_Mode | 4 | 1 | 8 | 0 | 4 | 0 | 1 | 1 |
| XedraWood | 5 | 1 | 8 | 0 | 1 | 1 | 0 | 1 |
| desert_region | 5 | 2 | 4 | 0 | 0 | 0 | 0 | 0 |
| hunvre | 5 | 0 | 0 | 1 | 0 | 0 | 1 | 0 |
| classic_zombies | 1 | 0 | 0 | 0 | 0 | 1 | 0 | 0 |

The other mods reviewed here (Limb_WIP, Perk_melee, deadly_bites, CrazyCataclysm, My_Sweet_Cataclysm, No_Hope, TropiCataclysm, MMA, TEST_DATA) show only small numbers: Perk_melee has 3 recurring and 2 delayed combat EOC uses and 5 short-range teleports used by its movement techniques (`EOC/shared_eocs.json`, `EOC/tempo_eocs.json`); Limb_WIP has 4 recurring prosthetic EOCs; No_Hope has 1 recurring EOC and only region-layout data for dimensions. None of them is flagged.

### 6.1 Mods flagged for dedicated co-op testing (concrete evidence)

| mod | risk | evidence | kind |
|---|---|---|---|
| Sky_Island | one global expedition state shared by everybody | The expedition counter is a bare global (`timeawayfromhome` in `sickness_checks.json`); mission and scouting settings are globals (`totalbonus` ×23, `scoutingdistancelanding`, `sky_island_target_region_settings`, `invistime`, …: 212 `global_val` uses). Two players on separate expeditions would share one deadline. Expeditions also use separate dimensions (16 uses) and warp sickness is per player. | state synchronisation; single-player assumption |
| Xedra_Evolved | direct time manipulation; avatar-movement triggers; many scheduled events | Chronomancer and dreamer powers and `fd_frozen_time`, `fd_xedra_dreamer_accelerated_time` (UNRESOLVED in `07c` and §2); 23 EOCs on the avatar-only `avatar_moves` event (sent from `avatar_action.cpp:719`); 7 `PREVENT_DEATH` EOCs; 102 recurring and 264 delayed EOC uses. | time classification and synchronisation |
| MindOverMatter | very large number of scheduled events; portal storms and nether attunement events placed around one player | 170 recurring EOCs and 411 delayed uses (the most of any mod; about as many as all other mods together); portal-storm effects (`eoc_portal_storm_effects.json`) place fields and effects with `u_` talkers; 8 `avatar_moves` EOCs. | scheduler load and per-player event ownership |
| BombasticPerks | pocket dimension per player; avatar-movement triggers | Closetland perk moves the player into a separate dimension (`dimension_name` in `closetland.json`, 12 dimension uses); 3 `avatar_moves` EOCs. | per-player dimension support |
| XedraWood | forced long-distance teleport and forced sleep of one player | `EOC_XW_KILLED_BY_CHIRURGEONS` (PREVENT_DEATH) teleports the player 45–250 overmap tiles away and puts them to sleep for 6 h. | active-area management far from the group |
| desert_region | weather hazard placed around one player; overrides a core effect | The dust-storm weather EOC uses `u_set_field` with radius 150 (`weather_eoc.json:169`), so only the area around that player gets dust. It also redefines the core `blind` effect without its limb-score modifiers (`weather/fd_dust.json:118`). | per-player weather fields; content override |
| classic_zombies | clearing EOC listens to the avatar only | `EOC_DDOTD_REMOVE_PILE_ONE` removes `effect_zombie_pile_on` on `avatar_moves`; another player keeps the effect for its full 10 turns. | single-player assumption (small) |
| aftershock_exoplanet | global state; cryosuit alerts interrupt sleep | 54 `global_val` uses; the cryosuit low-power warning removes `sleep` and raises an interrupting popup (`cryosuit_eocs.json`), an emergency interruption that fast-forward must honour per player. | state synchronisation; fast-forward interruption |
| Isolation-Protocol | global state | 54 `global_val` uses; perk and sorcery state. | state synchronisation |
| Defense_Mode | game-mode globals and an NPC visit tied to one player | 8 `global_val` uses; the Mysterious Stranger perk NPC visit (2-day cooldown) is owned by whoever has the perk. | event ownership |

### 6.2 Core findings with the same kind of risk (found while reviewing core effects)

- `teleglow`: `eff_fun_teleglow` returns for non-avatars and `resonance_cascade()` affects only `get_player_character()` (`player_hardcoded_effects.cpp:495-530`, `explosion.cpp:905-920`).
- `fake_common_cold`, `fake_flu`: infection uses `get_avatar()` only (`player_hardcoded_effects.cpp:167-188`, `monster.cpp:3646-3665`).
- `amigara`: the compulsion is checked for the avatar only (`avatar_action.cpp:349`).
- `a_winner_is_u`, `a_turncoat_to_the_end`: winning or a story ending is implemented as `u_die` plus an end screen, which assumes one player.

## 7. Contradictions and inconsistencies found

No contradiction between owner decisions was found. These are documentation or data inconsistencies; none was changed in game data.

1. **`05b` §1 core tactical fields still say "proposed".** Q14 #4 approved "tactical clouds action" (`07` §8), but the 31 core rows in `05b` §1 predate it. The decision in `07` §8 governs; `05b` §1 now carries a note.
2. **`07c` labels mod dialogue cooldowns as proposals** (e.g. `asked_to_vitakinetic_heal`, code PW) although Q14 #6 approves NPC social timers as world, and `07a` labels the core ones APPROVED. The result (world) is the same; the `07c` label is only more conservative. This review uses APPROVED (Q14 #6) for the two Aftershock dialogue cooldowns.
3. **`07` §8 table** still shows "0 of 1,158 mod effects" and "0 of 1,508 EOC rows" reviewed. That row records the state after Q14; §9 and §10 give the current state.
4. **Duplicate core effect definitions:** `effect_portal_storm_dungeon_time_tracker` is defined twice in `data/json/effects.json` (line 5240, tick 60 s; line 5961, tick 120 s). `took_antihistamine` and `star_vampire_blood_drink` are also defined twice. 531 definitions give 528 unique ids. Content owners need to settle which definition counts; not changed.
5. **Weakpoint default duration:** Aftershock `afs_weapon_disabled` weakpoint entries set neither `duration` nor `permanent`, so the 1 s default (`weakpoint.cpp:285-286`) applies although the effect has `max_duration` 100 days. Recorded as a data observation; not changed.
6. **Mod overrides of core content:** desert_region redefines core `blind` without its limb-score modifiers; MindOverMatter redefines core `fd_darkness` (half-life 5 min instead of 10 s). These are content differences, not clock contradictions.
7. **Core `no_power_tank_treads` vs the Limb_WIP copy:** `05a` approves the core effect as action (Q10 #11); the Limb_WIP row follows it.

## 8. Owner decisions needed (new or reinforced by this pass)

1. **Encounter pacing** (already flagged in `07d`): `effect_portal_storm_dungeon_time_tracker` (UNRESOLVED) and the portal-dungeon punishments and monster debuffs (`narrow_viewpoint`, `strengthened_inertia`, `slowed_time`, `strengthened_gravity`, proposed action). Action keeps the real-time pressure in the dungeon; world compresses it 4.8×.
2. **Time-manipulation fields** (`fd_frozen_time`, `fd_frozen_time_permanent`, `fd_xedra_dreamer_accelerated_time`): UNRESOLVED with the `07c` time-power flag. Which clock does a local time-freeze stop?
3. **Long monster injuries and serums:** approve the default action + world override for 1-day applications (§4.1, `effect_mon_feral_serum_user_armus`), and confirm the 2–6 h ankheg acid self-cooldown as action under Q10 #11.
4. **Long tactical buffs** (reinforcing the `07c` flag): `effect_ewwww_de_zombie` (3–6 h zombie camouflage), `golden_incense_effect` (1 h truce), `effect_iso_eldritch_cure_poison_disease_gas` (hours at high level): proposed action.
5. **Day-scale rewards:** `pd_strengthened_reality`, `warped_viewpoint`, `weakened_gravity`, `weakened_inertia` proposed world (principle 7). Confirm or prefer action.
6. **Teleglow:** proposed action to keep the vanilla number of teleports per episode (principle 5); confirm or treat as a disease (world).
7. **Lingering weapon residue:** `fd_toxic_foam` (1 h), `fd_alkahest` (8 h), `fd_rad_mage_aura` (100 min) are approved as tactical fields, so they decay on action time and linger 4.8× more world time; the owner may prefer the gore rule (world) for long residues.
8. **Fading embers** (`fading_embers_active`, 20 min loot window after a Balrog fight): proposed action; world would leave about 4 real minutes.
9. **Avatar-only code paths** (§6.2): not a clock question, but they decide whether players 2–4 can catch fake colds, be compelled by amigara or suffer teleglow. To be handled in the networking design.

## 9. Counts from this pass

| part | rows | APPROVED | MANUALLY REVIEWED PROPOSAL | AUTOMATICALLY PRE-CLASSIFIED | UNRESOLVED |
|---|---|---|---|---|---|
| §1 mod effects (18 mods) | 185 | 88 | 97 | 0 | 0 |
| §2 mod fields | 75 | 30 | 42 | 0 | 3 |
| §3 mod countdown items | 21 | 17 | 4 | 0 | 0 |
| §4 core unresolved effects | 54 | 15 | 38 | 0 | 1 |
| §5 long countdown processes (re-checked) | 27 | 0 | 27 | 0 | 0 |
| **total reviewed in this pass** | **362** | **150** | **208** | **0** | **4** |

The audit-wide totals are in `07` §10.
