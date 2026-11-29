# Effect-type clock classification (audit for decision Q10)

Generated from the JSON in `data/` at upstream `5ade8a3`, plus C++ references (`efftype_id` definitions in `src/`). Part of `05_clock_classification_audit.md`.

**Status meanings:**
- **approved**: covered by an explicit owner decision (Q8, Q9 or Q10), quoted in the basis column.
- **proposed**: not covered; a proposal awaiting review.
- **n/a**: obsolete, kept only for loading old saves.

**Other columns:**
- `C`: referenced from C++ code (hard-coded behaviour). Changing the clock needs a code review of that call site.
- `max dur`: `max_duration` from the JSON, if any. Most durations are set where the effect is applied, not in the effect type.

## Core (`data/json`): 531 effect types, each mapped by hand

| Status | Clock | Count |
|---|---|---|
| approved | action | 86 |
| approved | world | 116 |
| n/a | n/a | 13 |
| proposed | PROPOSED | 166 |
| proposed | PROPOSED: action | 26 |
| proposed | PROPOSED: world | 80 |
| proposed | neutral (proposed) | 44 |

| id | name | category | clock | status | basis | max dur | C |
|---|---|---|---|---|---|---|---|
| `bio_creeyncaggii_bonus_cyberframe` | Memento Mortuorum | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  |  |
| `bio_creeyncaggii_bonus_human` | Deja Vu | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  |  |
| `bio_hydraulics_eff` |  | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  |  |
| `effect_bio_hydraulics_active` |  | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  |  |
| `effect_monster_no_double_cast` |  | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  |  |
| `effect_true_seeing` |  | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  |  |
| `glowy_led` |  | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  | C |
| `heating_bionic` | Heated | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  | C |
| `magic_channeling` | Channeling | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns | 1 m | C |
| `mech_recon_vision` |  | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  | C |
| `no_power_arm` | Low Power | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns | 10 s |  |
| `no_power_eyes` | Low Power | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns | 10 s |  |
| `no_power_leg` | Low Power | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns | 30 s |  |
| `no_power_tank_treads` | Low Power (Bionic Treads) | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns | 30 s |  |
| `subaquatic_sonar` | Subaquatic SONAR | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  | C |
| `supercharged` | Supercharged | bionic_spell | action | approved | Q10 #11 combat spells, bionics, cooldowns |  | C |
| `blisters` | Blisters | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `chafing` | Uncomfortable | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `cold` | Chilly | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `cramped_space` | Cramped Space | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `frostbite` | Frostnip | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `frostbite_recovery` | Defrosting | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `hot` | Warm | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `hot_speed` | Slowdown | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `irradiated` | Weakness | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `molting` | Molting | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `molting_imminent` | Imminent Molting | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen` | Changing | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_alpha` | Alpha Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_batrachian` | Frog Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_beast` | Beast Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_bird` | Bird Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_cattle` | Cattle Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_cephalopod` | Cephalopod Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_chelator` | Mutagen Chelator | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_chimera` | Chimera Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_chiropteran` | Chiropteran Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_crustacean` | Crustacean Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_elfa` | Elf-A Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_feline` | Feline Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_fish` | Fish Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_gastropod` | Snail Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_human` | Human Purification | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_insect` | Insect Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_interstice` | Interstitial Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_lizard` | Lizard Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_lupine` | Lupine Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_medical` | Medical Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_mouse` | Mouse Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_plant` | Plant Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_rabbit` | Rabbit Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_raptor` | Raptor Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_rat` | Rat Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_slime` | Slime Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_spider` | Spider Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_troglobite` | Troglobite Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagen_ursine` | Ursine Mutation | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `mutagenic_slurry` | Mutagenic Slurry | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  |  |
| `natural_stance` | Natural Stance | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `quadruped_full` |  | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `quadruped_half` |  | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `shakes` | Shakes | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation | 7200 | C |
| `sunscreen` | Sunscreen | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `wet` | Damp | body | world | approved | Q10 #8 body temperature, wetness, radiation, addiction, mutation |  | C |
| `Shadow_Reveal` | Revealed | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 60 s |  |
| `bleed` | Minor Bleeding | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 2400 | C |
| `boomered` | Boomered | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 30 s | C |
| `corroding` | Corroding | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 30 s | C |
| `crushed` |  | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `dazed` | Dazed | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 10 m | C |
| `disabled` | Disabled | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 2 s | C |
| `disarmed` | Disarmed | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `downed` | Downed | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `effect_robot_anchored` | Anchored | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  |  |
| `electrocuted` | Electrocuted | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  |  |
| `emp` | Discharge | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 30 s | C |
| `fearparalyze` | Feared | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `grabbed` | Grabbed | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `grabbing` | Grabbing | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `grabbing_2` | Grabbing | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  |  |
| `grabbing_3` | Grabbing | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  |  |
| `grabbing_4` | Grabbing | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  |  |
| `grabbing_5` | Grabbing | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  |  |
| `immobilization` | Immobilized | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `laserlocked` | Laser-targeted | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `onfire` | On Fire | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 50 s | C |
| `pushed` | Pushed | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `sensor_stun` | Sensor scrambling | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `shattered` | Shattered Armor | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  |  |
| `staggered` | Staggered | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 5 s |  |
| `staggered_character` | Staggered | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  |  |
| `stumbled_into_invisible` | Stumbled Into Invisible Player | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `stunned` | Stunned | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `teargas` | Tear Gas | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 30 m | C |
| `was_laserlocked` |  | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `webbed` | Webbed | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) |  | C |
| `zapped` | Zapped | combat | action | approved | Q10 #5 combat effect (bleed, stun, grabs, attack-inflicted states) | 2 s | C |
| `absorbed_acidic` |  | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `absorbed_electric` |  | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `absorbed_pupating` |  | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `acid_charged` | Charged Acid Glands | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  |  |
| `aimed_60mm` |  | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) | 3 m |  |
| `berserk` | RAGE | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `dragging` | Dragging | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `effect_polyp_out_of_phase` | Out of Phase | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  |  |
| `effect_shocker_zombie_charge_up` | Crackling | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  |  |
| `effect_shocker_zombie_charge_up_removal` |  | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  |  |
| `effect_skeleton_hulk_charge_removal` |  | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  |  |
| `effect_skeleton_hulk_charge_up` | Winded up | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  |  |
| `effect_zombie_summoner_increase_power` |  | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  |  |
| `elec_charged` | Charged Capacitor | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  |  |
| `frenzy` | Frenzied | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) | 15 m |  |
| `grown_of_fuse` | Grown of Fusion | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `hit_by_player` | Hit By Player | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `monster_locked_on` |  | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) | 2 minutes | C |
| `nemesis_buff` | SWOLE | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) | 1000 s | C |
| `npc_fire_bad` | Avoiding a Fire | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `npc_flee_player` | Running Away | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `npc_run_away` | Running Away | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `run` | Hit-and-run Running | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `shrieking` | Shrieking | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `spooked` | Cornered Fighter Spooked | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `spooked_recent` | Cornered Fighter Recently Spoo | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `targeted` | Turret Is Targeted | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  | C |
| `venom_player1` | Weak Player Venom | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) | 120 | C |
| `venom_player2` | Strong Player Venom | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) | 120 | C |
| `yrax_overcharged` | ▙▜▛▜ | combat_ai | action | approved | Q10 #5 combat effect / Q8 combat reactions (monster or NPC combat state) |  |  |
| `alienfoodpoison` | Food Poisoning | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `anemia` | Early Iron Deficiency | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `asthma` | Asthma | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `bandaged` | Bandaged | disease | world | approved | Q10 #6 disease or long-term healing | 4 d | C |
| `bite` | Bite | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `bloodworms` | Unidentified Illness | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `brainworms` | Unidentified Illness | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `common_cold` | Common Cold | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `common_cold_immunity` | Common Cold Antibodies | disease | world | approved | Q10 #6 disease or long-term healing | 14515200 |  |
| `conjunctivitis` | Conjunctivitis | disease | world | approved | Q10 #6 disease or long-term healing | 7 days | C |
| `dermatik` |  | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `dermatik_visible` | Wriggling Skin | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `disinfected` | Disinfected | disease | world | approved | Q10 #6 disease or long-term healing | 4 d | C |
| `flu` | Influenza | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `flushot` | Vaccinated | disease | world | approved | Q10 #6 disease or long-term healing | 14515200 | C |
| `foodpoison` | Food Poisoning | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `formication` | Itchy | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `fungus` | Bumpy skin | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `genetics_damaged` | Spent Phenotype | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `hay_fever` | Hay Fever | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `hypervitaminosis` | Hypervitaminosis | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `infected` | Infected | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `infection` | Infection | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `mending` | Started Recovery | disease | world | approved | Q10 #6 disease or long-term healing | 10 d | C |
| `mutation_internal_damage` | Botched Mutation | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `paincysts` | Unidentified Illness | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `pre_common_cold` | Getting Sick | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `pre_flu` | Getting Sick | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `rat_bite_fever` | Puckered Scratches | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `recover` | Recovering from Infection | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `redcells_anemia` | Early Anemia | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `scurvy` | Early Scurvy | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `sneezing` | Sneezing | disease | world | approved | Q10 #6 disease or long-term healing | 1 s |  |
| `spores` | Spore Dusted | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `tapeworm` | Unidentified Illness | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `tetanus` | Muscle Cramps | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `toxin_buildup` |  | disease | world | approved | Q10 #6 disease or long-term healing |  | C |
| `triffid_fiber_indigestion` | Uneasy stomach | disease | world | approved | Q10 #6 disease or long-term healing |  |  |
| `venom_weaken` | Weakening Poison | disease | world | approved | Q10 #6 disease or long-term healing | 18000 | C |
| `hunger_blank` |  | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `hunger_engorged` | Engorged | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `hunger_famished` |  | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `hunger_full` | Full | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `hunger_hungry` |  | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `hunger_near_starving` |  | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `hunger_satisfied` |  | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `hunger_starving` |  | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `hunger_very_hungry` |  | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `lack_sleep` | Lacking Sleep | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `sleep_deprived` | Sleep Deprived | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `weary_0` |  | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `weary_1` | Lightly Weary | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `weary_2` | Moderately Weary | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `weary_3` | Weary | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `weary_4` | Very Weary | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `weary_5` | Extremely Weary | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `weary_6` | Extremely Weary | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `weary_7` | Extremely Weary | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `weary_8` | Extremely Weary | needs | world | approved | Q8 hunger, thirst, fatigue (derived need state) |  | C |
| `alarm_clock` |  | sleep | world | approved | Q9 #2 sleep receives world-time progress |  | C |
| `allow_sleep` | Allow to Sleep | sleep | world | approved | Q9 #2 sleep receives world-time progress |  |  |
| `disrupted_sleep` |  | sleep | world | approved | Q9 #2 sleep receives world-time progress |  | C |
| `lying_down` |  | sleep | world | approved | Q9 #2 sleep receives world-time progress | 50 m | C |
| `melatonin` | Melatonin Supplements | sleep | world | approved | Q9 #2 sleep receives world-time progress | 14 h | C |
| `narcosis` |  | sleep | world | approved | Q9 #2 sleep receives world-time progress |  | C |
| `nightmares` |  | sleep | world | approved | Q9 #2 sleep receives world-time progress | 72 hours |  |
| `sleep` |  | sleep | world | approved | Q9 #2 sleep receives world-time progress |  | C |
| `slept_through_alarm` |  | sleep | world | approved | Q9 #2 sleep receives world-time progress |  | C |
| `overburdened` | Overburdened | stamina_aim | action | approved | Q10 #7 stamina, recoil, aim, combat-related pain |  | C |
| `winded` | Winded | stamina_aim | action | approved | Q10 #7 stamina, recoil, aim, combat-related pain | 30 s | C |
| `winded_arm` | Winded | stamina_aim | action | approved | Q10 #7 stamina, recoil, aim, combat-related pain | 30 s |  |
| `winded_crab_leg` | Winded | stamina_aim | action | approved | Q10 #7 stamina, recoil, aim, combat-related pain | 30 s |  |
| `winded_leg` | Winded | stamina_aim | action | approved | Q10 #7 stamina, recoil, aim, combat-related pain | 30 s |  |
| `winded_tentacle` | Winded | stamina_aim | action | approved | Q10 #7 stamina, recoil, aim, combat-related pain | 30 s |  |
| `countdown` | Counting Down | tactical_cd | action | approved | Q10 #10 tactical combat countdown |  | C |
| `bile` | Bile Splashed | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only | 30 s |  |
| `conjunctivitis_bacterial` | Conjunctivitis | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only |  |  |
| `conjunctivitis_viral` | Conjunctivitis | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only |  |  |
| `lumbermill_waiting_for_log` |  | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only |  |  |
| `lumbermill_waiting_for_wood_beam` |  | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only |  |  |
| `lumbermill_waiting_for_wood_panel` |  | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only |  |  |
| `lumbermill_waiting_for_wood_sheet` |  | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only |  |  |
| `pre_conjunctivitis_bacterial` |  | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only | 71 h |  |
| `pre_conjunctivitis_viral` |  | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only | 71 h |  |
| `slippery_terrain` | Slick Surface | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only | 1 s |  |
| `star_vampire_blood_drink` | Exsanguination | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only |  |  |
| `star_vampire_blood_drink` | Hemorrhage | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only |  |  |
| `took_antihistamine` | Took Antihistamine Drugs | obsolete | n/a | n/a | obsolete_effect.json: kept for save compatibility only |  |  |
| `adrenaline` | Adrenaline Comedown | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `adrenaline_mycus` | Mycus Respite | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `antibiotic` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 43200 | C |
| `antibiotic_visible` | Took Antibiotic | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 54000 | C |
| `anticoagulant` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `anticoagulant_draculin` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 20 m |  |
| `antifungal` | Antifungals | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 28800 | C |
| `betablock` | Beta blocker | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `cig` | Nicotine Buzz | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `cough_suppress` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `cureall` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `datura` | Experiencing Datura | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `depressants` | Depressants | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `drunk` | Tipsy | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `hallu` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 6 h | C |
| `hallucinogenic_acid_heavy` | Really Bad High | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 40 m |  |
| `hallucinogenic_acid_light` | Bad High | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 40 m |  |
| `high` | High | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `iodine` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `jetinjector` | RX12 Healing Comedown | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `learning_serum_crash` | Injected Serum Crash | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `learning_serum_light_pain` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `learning_serum_main` | Injected 76x-"Lore" | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `meth` | Meth comedown | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `night_ops_serum_crash` | Injected Serum Crash | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `night_ops_serum_crash_nyctophobia` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `night_ops_serum_main` | Injected 09x-"Anaximander" | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `nsaid_eff` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `opiate_eff` | Mild Opiate Euphoria | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `panacea` | Panacea | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 10 s | C |
| `pblue` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 10800 | C |
| `pkill` | Painkillers | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `pkill1_acetaminophen` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 4 m | C |
| `pkill1_generic` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 4 m | C |
| `pkill1_nsaid` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 4 m | C |
| `pkill2` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `pkill3` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `pkill_l` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `pkill_wintergreen` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `pkill_wintergreen_oil` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `prophylactic_antivenom` | Antivenom Resistance | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `regen_serum_crash_cardio` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `regen_serum_crash_fatigue` | Injected Serum Crash | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `regen_serum_main` | Injected 48x-"Locutus" | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `regen_serum_slow_time` | Slowed Time | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `relax_gas` | Relaxation Gas | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `resilience_serum_crash` | Injected Serum Crash | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `resilience_serum_main` | Injected 16x-"Armus" | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `resilience_serum_side_effect_badmood` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `resilience_serum_side_effect_downed` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `resilience_serum_side_effect_hallucinations` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `resilience_serum_side_effect_jittery` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `speed_serum_crash` | Injected Serum Crash | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `speed_serum_main` | Injected 51x-"Landru" | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `steroid_eye` | Used Steroid Eye Drops | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 10800 |  |
| `stim` | Stimulants | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `stim_overdose` | Stimulant Overdose | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `stimpack` | RX11 Stimulant Comedown | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `strong_antibiotic` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 43200 | C |
| `strong_antibiotic_visible` | Took Strong Antibiotic | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 54000 | C |
| `super_soldier_serum_crash` | Injected Serum Crash | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `super_soldier_serum_main` | Injected 29x-"Noonien" | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `took_antiasthmatic` | Took Antiasthmatic Drugs | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 86400 | C |
| `took_anticonvulsant_visible` | Took Anticonvulsant Drugs | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 64800 | C |
| `took_antihistamine` | Took Antihistamine Drugs | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  |  |
| `took_flumed` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 57600 | C |
| `took_prozac` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 64800 | C |
| `took_prozac_bad` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `took_prozac_visible` | Took Antidepressant | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 72000 | C |
| `took_thorazine` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 64800 | C |
| `took_thorazine_bad` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `took_thorazine_visible` | Took Antipsychotic | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 72000 | C |
| `took_xanax` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 14400 | C |
| `took_xanax_visible` | Took Fast-acting Sedative | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 18000 | C |
| `tummy_tablet` | Soothed Stomach | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 14400 |  |
| `valium` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 64800 | C |
| `visuals` | Hallucinating | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `weak_antibiotic` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 43200 | C |
| `weak_antibiotic_visible` | Took Weak Antibiotic | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action | 54000 | C |
| `weed_high` |  | drug | PROPOSED | proposed | medication or drug: not covered. Proposal: long-acting medication world; fast combat stimulants action |  | C |
| `blind` | Blind | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  | C |
| `blind_no_msg` | Blind | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  |  |
| `darkness` |  | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  | C |
| `deaf` | Impaired Hearing | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  | C |
| `effect_temporary_levitation` |  | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  |  |
| `gliding` | Gliding | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  | C |
| `hypovolemia` | Mild Hypovolemic Shock | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  | C |
| `ignore_fall_damage` |  | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  | C |
| `incorporeal` | Incorporeal | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  | C |
| `invisibility` | Invisible | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  |  |
| `lung_collapse` | Lung Collapse | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  |  |
| `motor_seizure` | Seizure | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed |  | C |
| `nausea` | Slightly Nauseous | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed | 15 m | C |
| `photophobia` | Photophobia | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed | 5 s | C |
| `slow_descent` | Slow Descent | dual | PROPOSED | proposed | dual-use: applied both by attacks or short hazards and by long-term causes; one effect type, one clock needed | 1 s | C |
| `beartrap` | Stuck in a Beartrap | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `bile_irritant` | Bile Irritant | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 15 m | C |
| `bile_stink` | Bile Stink | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 60 m |  |
| `bloody_feet` | Bloody Feet | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `bouldering` | Unstable Footing | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `fetid_goop` | Covered in Fetid Goop | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  |  |
| `glare` | Glare | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 1 m | C |
| `glowing` | Glowing | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 6 m | C |
| `glowing_gas` | Glowing Gas | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 10 m |  |
| `glowing_gas_cover` | Glowing | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  |  |
| `haslight` | Lit Up | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 1 s | C |
| `in_pit` | Stuck in a Pit | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `lightsnare` | Snared | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `masked_scent` | Masked Scent | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `migo_atmosphere` | Stinking Air | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 30 s |  |
| `nauseating_smell` | Nauseating Stench | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 120 |  |
| `no_sight` | Poor Sight | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `sap` | Sap-coated | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `skunk_spray` | Skunk Spray | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 5 hours |  |
| `skunk_spray_neutralizer` | Skunk Spray Neutralized | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 2 minutes |  |
| `slimed` | Slimed | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `sludged` | Sludged | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  |  |
| `smoke_eyes` | Little Eye Irritation | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 3 m |  |
| `smoke_lungs` | Inhaled Some Smoke | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action | 3 m | C |
| `snow_glare` | Snow Glare | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `tpollen` | Short of Breath | hazard | PROPOSED: action | proposed | environmental or trap hazard, not inflicted by an attack: not covered. Proposal: action |  | C |
| `maimed_acid_gland` | Maimed Acid Glands | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_arm` | Broken Arm | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  | C |
| `maimed_armor` | Cracked Shell | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_capacitor` | Maimed Capacitor | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_claws` | Maimed Claws | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_huntsman_arm` | Broken Appendage | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_leg` | Maimed Legs | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_mandible` | Maimed Mandibles | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_stinger` | Maimed Stinger | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_tail` | Maimed Tail | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_tongue` | Injured Tongue | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `maimed_wings` | Maimed Wings | mon_injury | PROPOSED | proposed | monster body-part injury: combat-inflicted but long-lasting; action (#5) vs long-term injury (#6) undecided |  |  |
| `critter_underfed` | Underfed | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved |  |  |
| `critter_well_fed` | Well Fed | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved |  |  |
| `dripping_mechanical_fluid` | Mechanical Fluid Dripping | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved |  | C |
| `eyebot_assisted` |  | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved | 6 hours | C |
| `eyebot_depleted` |  | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved |  | C |
| `fragile_frog` | Fragile Frog | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved | 5 m |  |
| `ink_gland_ink` | Depleted ink | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved |  |  |
| `milked` | Milked | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved | 1 d |  |
| `revived_marker` | Revived | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved |  | C |
| `sheared` | Sheared | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved | 90d | C |
| `star_vampire_blood_drank` | Drank blood | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved |  |  |
| `star_vampire_blood_drink_feral` | Exsanguination | mon_noncombat | PROPOSED: world | proposed | monster non-combat timer: Q9 principle world, not individually approved |  |  |
| `asocial_dissatisfied` | Irritable | morale | PROPOSED: world | proposed | morale or social-need state: not covered |  | C |
| `asocial_satisfied` | Alone | morale | PROPOSED: world | proposed | morale or social-need state: not covered | 6 h |  |
| `bad_food_ennui` | Gross Food | morale | PROPOSED: world | proposed | morale or social-need state: not covered |  |  |
| `happy` | Happy | morale | PROPOSED: world | proposed | morale or social-need state: not covered |  | C |
| `music` |  | morale | PROPOSED: world | proposed | morale or social-need state: not covered |  | C |
| `playing_instrument` | Playing an Instrument | morale | PROPOSED: world | proposed | morale or social-need state: not covered | 2 s | C |
| `sad` | Unhappy | morale | PROPOSED: world | proposed | morale or social-need state: not covered |  | C |
| `social_dissatisfied` | Lonely | morale | PROPOSED: world | proposed | morale or social-need state: not covered |  | C |
| `social_satisfied` | Good Company | morale | PROPOSED: world | proposed | morale or social-need state: not covered | 6 h | C |
| `Alonso_pants_restored` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `Arturo_visions_timer` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `BGSS_Cop_3_earlymeeting` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `BGSS_EVACUEE_1_earlymeeting` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `BGSS_EVACUEE_3_earlymeeting` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `BGSS_Merc_haswhisky` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `al_relaxed` | Relaxed with Alonso | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `asked_for_item` | Asked for Item | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `asked_personal_info` | Asked Info | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `asked_to_follow` | Asked to Follow | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `asked_to_hint` | Asked to Hint | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `asked_to_lead` | Asked to Lead | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `asked_to_socialize` | Asked to Socialize | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `asked_to_train` | Recently trained | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `beggar_has_eaten` | Full | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `catch_up` | Catch Up | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `chemist_waiting_for_antibiotics` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `chemist_waiting_for_antifungal` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `chemist_waiting_for_chem_black_powder` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `chemist_waiting_for_disinfectant` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `chemist_waiting_for_fungicide` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `chemist_waiting_for_gas_fungicidal` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `chemist_waiting_for_napalm` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `currently_busy` | Currently Busy | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `dana_baking_sold` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `dana_barter_fail` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `dana_barter_success` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `dana_sourdough_revival` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `failed_persuade` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `gave_quest_item` | Already Gave Quest Item | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `godco_confessed` | Had a Confessional | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `godco_darryl_bartered` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `godco_darryl_mission1` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `godco_kostas_tea` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `got_checked` | Got a Check-up | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `hunt_godco_russell` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `insulted_amaides` | Insulted Daughter | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `insulted_luo` | Insulted | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `npc_player_still_looking` | Waiting till You Find Somethin | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `npc_said` | Said Something Recently | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `npc_value_interaction_timer_short` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `paid` | Paid | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `player_BGSS_SAIDNO` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `player_BGSS_SAIDYES` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `player_rude_BGSS_RELIGIOUS_1_FAITH1` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `socialized_recently` | Socialized Recently | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  | C |
| `sold_pet` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `trade_godco_russell` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `u_Elvira_onetime_greeting` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `u_Gavin_onetime_greeting` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `u_exodii_interaction_timer_long` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `u_exodii_interaction_timer_short` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `u_given_berry` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `u_got_meal` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `u_met_Jenny_Forcette` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `u_offered_marloss_meal` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `u_sold_to_Draco` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `vanessa_haircut_in_progress` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `vanessa_shave_in_progress` |  | social | PROPOSED: world | proposed | NPC social, dialogue or quest timer: not covered (only NPC needs/jobs/travel decided) |  |  |
| `HACK_camp_vision_for_npc` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `assisted` | Assisted | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `attention` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `controlled` | Controlled Monster | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `docile` | Docile Monster | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `eff_mind_seeing_bonus_10` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `eff_mind_seeing_bonus_20` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `eff_mind_seeing_bonus_30` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `eff_mind_seeing_bonus_5` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `effect_claw_manipulation_penalty` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `effect_claw_st_manipulation_penalty` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `effect_dextrous_paws_no_practice_manipulation_penalty` | Clumsy Fingers | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `effect_insect_wings_muscle_veh_boost` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `effect_shorter_fingers_manipulation_penalty` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `effect_slit_nostrils_breathing_penalty` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `effect_zero_manip` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `evil` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `harnessed` | Harnessed | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `has_bag` | Has Bag | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `has_og_comm_freq` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `has_prospectus` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `leashed` | Has Leash | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `led_by_leash` | Being Led by Leash | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `monster_armor` | Has Armor | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `monster_saddled` | Has Saddle | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `mute` | Mute | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  |  |
| `no_ammo` | No Ammo | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `npc_suspend` | Suspended NPC | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `on_roof` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `operating` | Operating | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `pacified` | Pacified | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `pet` | Pet | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `raising` |  | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `rat` | Ratting | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `ridden` | Ridden | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `riding` | Riding | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `tied` | Tied Up | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `under_operation` | Under Operation | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `worked_on` | Worked On | state | neutral (proposed) | proposed | state marker, normally permanent or removed by code: clock-neutral if no duration; verify per use |  | C |
| `LIXA_decompressed` | In Decompressed Space | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `LIXA_illuminated` | illuminated | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use | 6 seconds |  |
| `LIXA_unfolded_eff` | Unfolded | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `VITRIFYING` | Among Glass | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `a_turncoat_to_the_end` | Turncoat or fool? | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `a_winner_is_u` | Winning! | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `amigara` |  | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  | C |
| `artifact_slow_aura` | Temporal Distortion | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `artifact_teleportitis_aura` | Strange Pressure | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `black_incense_effect` | Supernatural burning | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `effect_mon_feral_serum_user_armus` |  | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `effect_portal_storm_dungeon_time_tracker` |  | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `effect_portal_storm_dungeon_time_tracker` |  | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `effect_scarlet_atmopshere` | Scarlet Atmosphere | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use | 18000 |  |
| `effect_scarlet_water` | Drank Acrid Water | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `effect_tindalos_ignore_cancel` |  | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `golden_incense_effect` | Golden Incense | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `green_incense_effect` | Spatial Dissociation | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `hallucination_attacks` |  | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use | 10 days |  |
| `narrow_viewpoint` | Narrowed Viewpoint | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `nl_phase_goo` | Out of phase | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `pd_dex_bad` | Weak Grasp | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `pd_int_bad` | Wandering Mind | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `pd_per_bad` | Distorted Vision | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `pd_rejection` | World Rejection | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `pd_str_bad` | Muscle Vanishment | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `pd_strengthened_reality` | World's Acceptance | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `purple_incense_effect` | Resonant | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `red_incense_effect` | Ennervated | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `robofac_surveillance` |  | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use | 14 days |  |
| `scarlet_storm_lungs` | Strange Lung Irritation | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use | 18000 |  |
| `slowed_time` | Slowed Time | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `strengthened_gravity` | Strengthened Gravity | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  | C |
| `strengthened_inertia` | Weakened Inertia | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `taint` | Touched Mind | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use | 2 h |  |
| `teleglow` |  | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  | C |
| `tindrift` |  | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  | C |
| `warped_viewpoint` | Warped Viewpoint | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `weakened_gravity` | Weakened Gravity | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  | C |
| `weakened_inertia` | Weakened Inertia | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `yellow_incense_effect` | Calm | story | PROPOSED | proposed | location, story, artifact or special-event effect: review per use |  |  |
| `effect_portal_dungeon_multi_trigger_limiter` |  | technical | PROPOSED | proposed | internal helper or limiter: clock depends on the caller; review per use |  |  |
| `fake_common_cold` |  | technical | PROPOSED | proposed | internal helper or limiter: clock depends on the caller; review per use |  | C |
| `fake_flu` |  | technical | PROPOSED | proposed | internal helper or limiter: clock depends on the caller; review per use |  | C |
| `null` |  | technical | PROPOSED | proposed | internal helper or limiter: clock depends on the caller; review per use |  | C |
| `prosthetic_arm_l_fake_blocker` |  | technical | PROPOSED | proposed | internal helper or limiter: clock depends on the caller; review per use | 1 s |  |
| `prosthetic_arm_r_fake_blocker` |  | technical | PROPOSED | proposed | internal helper or limiter: clock depends on the caller; review per use | 1 s |  |
| `prosthetic_leg_l_fake_blocker` |  | technical | PROPOSED | proposed | internal helper or limiter: clock depends on the caller; review per use | 1 s |  |
| `prosthetic_leg_r_fake_blocker` |  | technical | PROPOSED | proposed | internal helper or limiter: clock depends on the caller; review per use | 1 s |  |
| `badpoison` | Badly Poisoned | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided |  | C |
| `effect_hound_of_tindalos_slobber` | Hound Ichor | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided |  |  |
| `effect_hunting_horror_poison` | Poisoned | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided |  |  |
| `effect_hunting_horror_poison_light_sensitive` | Uncomfortable | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided |  |  |
| `effect_nether_shadow_unnatural_chill` | Unnatural Chill | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided |  |  |
| `paralyzepoison` | Slowed | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided |  | C |
| `poison` | Poisoned | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided |  | C |
| `venom_blind` | Distracted | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided |  |  |
| `venom_dmg` | Poisoned Wound | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided | 2250 | C |
| `venom_pain` | Distracting Wound | venom | PROPOSED | proposed | poison or venom from attacks: combat effect (#5) or disease (#6) undecided |  |  |
| `contacts` | Contact Lenses | vision_gear | neutral (proposed) | proposed | equipment state (lenses, goggles, earphones): clock-neutral; verify |  | C |
| `earphones` | Wearing Earphones | vision_gear | neutral (proposed) | proposed | equipment state (lenses, goggles, earphones): clock-neutral; verify |  | C |
| `nvg_green` | Night Vision Goggles (Green) | vision_gear | neutral (proposed) | proposed | equipment state (lenses, goggles, earphones): clock-neutral; verify |  |  |
| `transition_contacts` | Transition Contact Lenses | vision_gear | neutral (proposed) | proposed | equipment state (lenses, goggles, earphones): clock-neutral; verify |  | C |
| `transition_contacts_plano` | Transition Contact Lenses (Pla | vision_gear | neutral (proposed) | proposed | equipment state (lenses, goggles, earphones): clock-neutral; verify |  |  |

## Mods (`data/mods`): 1158 effect types: heuristic pre-sort only, NOT individually reviewed

Every row below is **proposed**. The category is a keyword pre-sort on id and name, to make the per-mod review easier. It is **not** a classification.

| Mod | Effect types |
|---|---|
| Xedra_Evolved | 467 |
| MindOverMatter | 302 |
| Magiclysm | 204 |
| aftershock_exoplanet | 64 |
| BombasticPerks | 36 |
| XedraWood | 21 |
| Sky_Island | 14 |
| TEST_DATA | 12 |
| Isolation-Protocol | 10 |
| Limb_WIP | 5 |
| Perk_melee | 4 |
| DinoMod | 4 |
| classic_zombies | 3 |
| desert_region | 3 |
| deadly_bites | 2 |
| hunvre | 2 |
| CrazyCataclysm | 1 |
| My_Sweet_Cataclysm | 1 |
| TropiCataclysm | 1 |
| Defense_Mode | 1 |
| No_Hope | 1 |

| mod | id | name | pre-sort (heuristic) | max dur | status |
|---|---|---|---|---|---|
| BombasticPerks | `effect_animal` | Animal Empathy | unsorted |  | proposed |
| BombasticPerks | `effect_bombastic_escaped_closetland` |  | unsorted |  | proposed |
| BombasticPerks | `effect_ewwww_de_zombie` | Ewwww de Zombie | unsorted |  | proposed |
| BombasticPerks | `effect_ewwww_de_zombie_canceller` |  | unsorted |  | proposed |
| BombasticPerks | `effect_fungus` | Fungal Empathy | unsorted |  | proposed |
| BombasticPerks | `effect_hive_queen_canceller` |  | unsorted |  | proposed |
| BombasticPerks | `effect_insect` | Bug Empathy | unsorted |  | proposed |
| BombasticPerks | `effect_nether` | Nether Empathy | unsorted |  | proposed |
| BombasticPerks | `effect_perk_bellringer` | Bell-ringing | unsorted | 1 s | proposed |
| BombasticPerks | `effect_perk_closetland_sleepiness` | Soporific Atmosphere | unsorted |  | proposed |
| BombasticPerks | `effect_perk_closetland_temp_levitation` |  | spell/power buff (heuristic) |  | proposed |
| BombasticPerks | `effect_perk_duck_and_weave` | Running without Rhythm | unsorted |  | proposed |
| BombasticPerks | `effect_perk_eagle_eyes` |  | unsorted |  | proposed |
| BombasticPerks | `effect_perk_firstest_aid` |  | unsorted | 2 m | proposed |
| BombasticPerks | `effect_perk_grit_your_teeth_cooldown` |  | cooldown/timer (heuristic) |  | proposed |
| BombasticPerks | `effect_perk_mighty_thews` |  | unsorted |  | proposed |
| BombasticPerks | `effect_perk_moonstruck_full` | Moonstruck: Full Moon | unsorted | 1 days | proposed |
| BombasticPerks | `effect_perk_moonstruck_new` | Moonstruck: New Moon | unsorted | 1 days | proposed |
| BombasticPerks | `effect_perk_moonstruck_waxing` | Moonstruck: Waxing Moon | unsorted | 1 days | proposed |
| BombasticPerks | `effect_perk_pantherish_grace` |  | unsorted |  | proposed |
| BombasticPerks | `effect_perk_percussive_entry` |  | unsorted |  | proposed |
| BombasticPerks | `effect_perk_rage_against_the_unnatural_penalty` | Red Rage | combat (heuristic) | 1 m | proposed |
| BombasticPerks | `effect_perk_safety_squint_reduced_vision` |  | unsorted |  | proposed |
| BombasticPerks | `effect_perk_second_chance` | Surge of Energy | unsorted | 5 s | proposed |
| BombasticPerks | `effect_perk_second_wind_cooldown` |  | cooldown/timer (heuristic) |  | proposed |
| BombasticPerks | `effect_perk_second_wind_currently_active` |  | unsorted |  | proposed |
| BombasticPerks | `effect_perk_situational_uncanny_dodge` |  | combat (heuristic) |  | proposed |
| BombasticPerks | `effect_perk_situational_uncanny_dodge_remover` |  | combat (heuristic) |  | proposed |
| BombasticPerks | `effect_perk_slippery_escape` |  | unsorted |  | proposed |
| BombasticPerks | `effect_perk_soul_for_soul_sickness_blocker` |  | combat (heuristic) |  | proposed |
| BombasticPerks | `effect_perk_twice_shy` | Twice Shy | unsorted | 5 s | proposed |
| BombasticPerks | `effect_perk_undying_loyalty` | Undying Loyalty | unsorted | 1 minutes | proposed |
| BombasticPerks | `effect_perk_undying_loyalty_self` |  | unsorted |  | proposed |
| BombasticPerks | `effect_perk_vengeful` |  | unsorted | 2 s | proposed |
| BombasticPerks | `effect_zombie` | Zombie Empathy | unsorted |  | proposed |
| BombasticPerks | `spinach_strength` | Strength of Spinach | unsorted |  | proposed |
| CrazyCataclysm | `mutagen_troglobite` | Gamer Juice | unsorted |  | proposed |
| Defense_Mode | `mysterious_stranger_cooldown` | Mysterious Stranger's Break | cooldown/timer (heuristic) |  | proposed |
| DinoMod | `mutagen_horns` | Horns Mutation | unsorted |  | proposed |
| DinoMod | `mutagen_stego` | Stego Mutation | unsorted |  | proposed |
| DinoMod | `mutagen_tyrant` | Tyrant Mutation | unsorted |  | proposed |
| DinoMod | `u_met_yoshimi` |  | dialogue/quest (heuristic) |  | proposed |
| Isolation-Protocol | `effect_iso_eldritch_cold_damage_blast` | Void-chilled | unsorted |  | proposed |
| Isolation-Protocol | `effect_iso_eldritch_cure_poison_disease_gas` | To Walk Amidst the Fens | disease/healing (heuristic) |  | proposed |
| Isolation-Protocol | `effect_iso_eldritch_damage_shield` | Coruscating Scales | spell/power buff (heuristic) |  | proposed |
| Isolation-Protocol | `effect_iso_eldritch_imprisonment` | The Adamantine Gaol of Emthys | unsorted |  | proposed |
| Isolation-Protocol | `effect_iso_eldritch_invisibile_and_intangible` | The Umbral Transfiguration | spell/power buff (heuristic) |  | proposed |
| Isolation-Protocol | `effect_iso_eldritch_mass_aoe_zombie_destruction_preventer` |  | unsorted |  | proposed |
| Isolation-Protocol | `iso_eff_backup` |  | unsorted | 1 s | proposed |
| Isolation-Protocol | `iso_eff_geas_buff` |  | spell/power buff (heuristic) | 6 s | proposed |
| Isolation-Protocol | `iso_eff_hypo_o` |  | unsorted | 6 s | proposed |
| Isolation-Protocol | `iso_heal` | Rapid Healing | disease/healing (heuristic) | 6 s | proposed |
| Limb_WIP | `no_power_tank_treads` | Low Power (Tank Treads) | spell/power buff (heuristic) | 30 s | proposed |
| Limb_WIP | `prosthetic_arm_l_fake_blocker` |  | combat (heuristic) |  | proposed |
| Limb_WIP | `prosthetic_arm_r_fake_blocker` |  | combat (heuristic) |  | proposed |
| Limb_WIP | `prosthetic_leg_l_fake_blocker` |  | combat (heuristic) |  | proposed |
| Limb_WIP | `prosthetic_leg_r_fake_blocker` |  | combat (heuristic) |  | proposed |
| Magiclysm | `alkahest` | Stepped on alkahest | unsorted |  | proposed |
| Magiclysm | `archerybracers` |  | unsorted |  | proposed |
| Magiclysm | `bio_acidburn` | Acidic burn | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `bio_boost` | Grotesque Enhancement | spell/power buff (heuristic) | 2400 | proposed |
| Magiclysm | `bio_weave` | Coagulant Weave | spell/power buff (heuristic) | 3600 | proposed |
| Magiclysm | `biomancer_cl_booster_effect` | Biomancer boost | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `biomancer_dart_venom` | Biomantic Venom | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `biomancer_visceral_side_effects` | Visceral Overexertion | spell/power buff (heuristic) | 1 m | proposed |
| Magiclysm | `biomechanic` | Biomechanism | spell/power buff (heuristic) | 1320 | proposed |
| Magiclysm | `bless` | Blessed | unsorted | 1200 | proposed |
| Magiclysm | `boreal_mage_slow_chilled` | Chilled | unsorted |  | proposed |
| Magiclysm | `burn_scar` |  | unsorted | 10 second | proposed |
| Magiclysm | `cats_grace` | Steadiness of Hand | drug/consumable (heuristic) | 14400 | proposed |
| Magiclysm | `cold_heart_effect` | Cold Heart | unsorted |  | proposed |
| Magiclysm | `dark_sight` | Dark Sight | unsorted | 40000 | proposed |
| Magiclysm | `debug_full_protection` | Debug Full Protection | disease/healing (heuristic) |  | proposed |
| Magiclysm | `dragon_acidburn` | Dragon Acid burn | unsorted |  | proposed |
| Magiclysm | `dragon_boost` | Dragon Boost | unsorted |  | proposed |
| Magiclysm | `dragon_terror_debuff` | Dragon Terror | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `eagles_sight` | Keenness of Sight | unsorted | 14400 | proposed |
| Magiclysm | `earthshaper_fortitude_of_stone` | Stones' Fortitude | unsorted | 86400 | proposed |
| Magiclysm | `eff_frightful_presence` | Scared | unsorted |  | proposed |
| Magiclysm | `eff_storm_elemental_electric_melee` | Galvanic | unsorted |  | proposed |
| Magiclysm | `effect_acid_res_aura` | Acid Resist Aura | spell/power buff (heuristic) | 14400 | proposed |
| Magiclysm | `effect_acid_res_aura_greater` | Greater Acid Resist Aura | spell/power buff (heuristic) | 7200 | proposed |
| Magiclysm | `effect_animist_add_evasion` | Guardian Spirit | unsorted | 19200 | proposed |
| Magiclysm | `effect_animist_detect_wizards` | Witchsight | unsorted | 27600 | proposed |
| Magiclysm | `effect_animist_see_invisibility` | Seeing the Unseen | spell/power buff (heuristic) | 19200 | proposed |
| Magiclysm | `effect_animist_vocalize` | The Inner Voice | unsorted | 12000 | proposed |
| Magiclysm | `effect_bio_mana_to_bionic_power` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_biomancer_aura_caustic` | Caustic Aura | spell/power buff (heuristic) | 86400 | proposed |
| Magiclysm | `effect_biomancer_carrion_feast` | Carrion Feast | spell/power buff (heuristic) | 1440 | proposed |
| Magiclysm | `effect_biomancer_caustic_blood` | Caustic Blood | spell/power buff (heuristic) | 55200 | proposed |
| Magiclysm | `effect_biomancer_control_mutations` | Morphogenic Mastery | spell/power buff (heuristic) | 122400 | proposed |
| Magiclysm | `effect_biomancer_cure_disease_minor` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_biomancer_disturbing` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_biomancer_eat_tons_of_food` | Gluttonous Consumption | spell/power buff (heuristic) | 48960 | proposed |
| Magiclysm | `effect_biomancer_hyper_regeneration` | Corporeal Reconstitution | spell/power buff (heuristic) | 520 | proposed |
| Magiclysm | `effect_biomancer_lashing_tentacles` | Lashing Tentacles | spell/power buff (heuristic) | 1200 | proposed |
| Magiclysm | `effect_biomancer_npc_wretch_polymorph` | Fleshwarped Wretch NPC penalti | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_biomancer_remove_instability` | Increased Stability | spell/power buff (heuristic) | 1800000 | proposed |
| Magiclysm | `effect_biomancer_slow_bleeding_01` | Halt Bleeding | combat (heuristic) | 25200 | proposed |
| Magiclysm | `effect_biomancer_slow_bleeding_02` | Halt Bleeding | combat (heuristic) | 25200 | proposed |
| Magiclysm | `effect_biomancer_slow_bleeding_03` | Halt Bleeding | combat (heuristic) | 25200 | proposed |
| Magiclysm | `effect_biomancer_swim_speed` | Frog Limbs | spell/power buff (heuristic) | 14400 | proposed |
| Magiclysm | `effect_bracers_of_the_blinding_strike` | Blinding Strikes | combat (heuristic) |  | proposed |
| Magiclysm | `effect_burning_trail` | Burning Trail | unsorted |  | proposed |
| Magiclysm | `effect_catoblepas_gaze` | Rotting Gaze | disease/healing (heuristic) |  | proposed |
| Magiclysm | `effect_catoblepas_gaze_monster` | Rotting Gaze | disease/healing (heuristic) |  | proposed |
| Magiclysm | `effect_classless_easy_sleep` | Peaceful Rest | unsorted | 3600 | proposed |
| Magiclysm | `effect_classless_magic_light` | Orb of Light | unsorted | 40000 | proposed |
| Magiclysm | `effect_classless_watch` | Know the Day and the Hour | unsorted | 345600 | proposed |
| Magiclysm | `effect_clay_golem_unhealing` | Clay-Covered Wounds | disease/healing (heuristic) | 48 hours | proposed |
| Magiclysm | `effect_cloak_of_fog` | Cloak of Fog | unsorted | 1200 | proposed |
| Magiclysm | `effect_demon_spider_speed` | Flaming Speed | unsorted | 30 seconds | proposed |
| Magiclysm | `effect_demon_spider_venom` | Burning Venom | unsorted | 12 hours | proposed |
| Magiclysm | `effect_disjunction` | Disjunction | unsorted | 2 seconds | proposed |
| Magiclysm | `effect_dispel_magic` | Dispel Magic | unsorted | 2 seconds | proposed |
| Magiclysm | `effect_dragon_deep_breath` | Deep Breath | unsorted |  | proposed |
| Magiclysm | `effect_druid_anti_heat` | Water's Cooling Touch | unsorted | 36000 | proposed |
| Magiclysm | `effect_druid_shifter_fish_form_cant_move` |  | unsorted |  | proposed |
| Magiclysm | `effect_druid_shifter_raven_form_levitation` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_druid_traverse_the_wilds` | Traverse the Wilds | unsorted | 57600 | proposed |
| Magiclysm | `effect_druid_water_walking` | Water Strider's Walk | unsorted | 19200 | proposed |
| Magiclysm | `effect_dust_reborn` | Divided | unsorted |  | proposed |
| Magiclysm | `effect_earthshaper_petrifying_touch` | Petrified | unsorted | 480 | proposed |
| Magiclysm | `effect_elven_cloak_effect` |  | unsorted |  | proposed |
| Magiclysm | `effect_elven_wilderness_bonus_gain_vitamin` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_elven_wilderness_bonus_lose_vitamin` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_elven_wilderness_bonus_steady_state` |  | drug/consumable (heuristic) |  | proposed |
| Magiclysm | `effect_ethereal_grasp` | Ethereal Hold | unsorted | 200 | proposed |
| Magiclysm | `effect_ethereal_grasp_monster` | Ethereal Hold | unsorted |  | proposed |
| Magiclysm | `effect_feral_animist_guardian_spirit` | Guardian Spirit | unsorted | 12 hours | proposed |
| Magiclysm | `effect_feral_animist_inner_voice` | Inner Voice | unsorted | 12 hours | proposed |
| Magiclysm | `effect_feral_druid_thornskin` | Thornskin | unsorted |  | proposed |
| Magiclysm | `effect_feral_high_technomancer_mage_armor` | Mage Armor | unsorted |  | proposed |
| Magiclysm | `effect_feral_stormshaper_stormhammer` | Wielding Stormhammer | unsorted |  | proposed |
| Magiclysm | `effect_feral_stormshaper_stormhammer_cooldown` |  | cooldown/timer (heuristic) |  | proposed |
| Magiclysm | `effect_feral_technomancer_bless` | Bless | unsorted |  | proposed |
| Magiclysm | `effect_feral_technomancer_mage_armor` | Mage Armor | unsorted |  | proposed |
| Magiclysm | `effect_feral_technomancer_mage_armor_cooldown` |  | cooldown/timer (heuristic) |  | proposed |
| Magiclysm | `effect_feral_technomancer_mage_blade` | Wielding Mage Blade | unsorted |  | proposed |
| Magiclysm | `effect_feral_technomancer_mage_blade_cooldown` |  | cooldown/timer (heuristic) |  | proposed |
| Magiclysm | `effect_flame_immunity` | Flame Immunity | unsorted |  | proposed |
| Magiclysm | `effect_flesh_rending` | Rending | unsorted | 10 s | proposed |
| Magiclysm | `effect_heart_of_hurricane` | Heart of the Hurricane | unsorted | 3600 | proposed |
| Magiclysm | `effect_iron_allergy_wearing_iron` | Touching Iron | unsorted |  | proposed |
| Magiclysm | `effect_iron_allergy_wearing_steel` | Touching Steel | unsorted |  | proposed |
| Magiclysm | `effect_item_protection_water` |  | disease/healing (heuristic) |  | proposed |
| Magiclysm | `effect_kelvinist_anti_cold` | Cloak of Warmth | unsorted | 86400 | proposed |
| Magiclysm | `effect_kelvinist_anti_heat` | Cloak of Chill | unsorted | 86400 | proposed |
| Magiclysm | `effect_kelvinist_flames_of_passion` | Flames of Passion | unsorted | 39600 | proposed |
| Magiclysm | `effect_kelvinist_frozen_heart` | The Rime-Covered Heart | unsorted | 38400 | proposed |
| Magiclysm | `effect_magiclysm_bruise_immune` |  | unsorted |  | proposed |
| Magiclysm | `effect_magiclysm_craft_in_darkness` |  | unsorted |  | proposed |
| Magiclysm | `effect_magiclysm_spellcasting_aid_item_wielded` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_magus_cannot_move_attack_or_damage_target` | Adamantine Gaol | combat (heuristic) | 100 | proposed |
| Magiclysm | `effect_magus_faerie_fire` | Faerie Fire | unsorted | 1200 | proposed |
| Magiclysm | `effect_magus_impact_sling_buff` |  | spell/power buff (heuristic) | 86400 | proposed |
| Magiclysm | `effect_magus_mageshield` | Mageshield | spell/power buff (heuristic) | 55200 | proposed |
| Magiclysm | `effect_magus_ranged_increase` | Arrowflight | unsorted | 23040 | proposed |
| Magiclysm | `effect_magus_silence` | Silence | unsorted | 408 | proposed |
| Magiclysm | `effect_magus_slowfall` | Slowfall | unsorted | 1200 | proposed |
| Magiclysm | `effect_magus_spiderclimb` | Spider Climb | unsorted | 4800 | proposed |
| Magiclysm | `effect_mana_overload` | Mana Overload | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_manatouched_external_mana_luminance` | Eldritch Glow | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_manatouched_mana_flash_active` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_migo_enhance_flesh_monster` | Enhance Flesh | unsorted | 12 hours | proposed |
| Magiclysm | `effect_migo_fleshwarper_block_healing` | Writhing Flesh | combat (heuristic) | 7 days | proposed |
| Magiclysm | `effect_migo_nether_shield_monster` | Nether Shell | spell/power buff (heuristic) | 12 hours | proposed |
| Magiclysm | `effect_mring_fire_protection` |  | disease/healing (heuristic) |  | proposed |
| Magiclysm | `effect_mring_sustenance` |  | unsorted |  | proposed |
| Magiclysm | `effect_obfuscating_aura` | Obfuscating Aura | spell/power buff (heuristic) | 14400 | proposed |
| Magiclysm | `effect_periapt_health` |  | disease/healing (heuristic) |  | proposed |
| Magiclysm | `effect_periapt_proof_against_poison` |  | unsorted |  | proposed |
| Magiclysm | `effect_petrified` | Petrified | unsorted |  | proposed |
| Magiclysm | `effect_pfruit_attack_speed` | Quick Blows | combat (heuristic) |  | proposed |
| Magiclysm | `effect_pfruit_cure` | Ward off Miasma | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_pfruit_dodge` | Flexible | combat (heuristic) |  | proposed |
| Magiclysm | `effect_pfruit_eat_poison` | Poison-Eater | unsorted |  | proposed |
| Magiclysm | `effect_pfruit_heal` | Restore Flesh and Bone | disease/healing (heuristic) |  | proposed |
| Magiclysm | `effect_pfruit_keep_warm` | Summer's Heat | unsorted |  | proposed |
| Magiclysm | `effect_pfruit_nightvision` | Wintergreen Vision | unsorted |  | proposed |
| Magiclysm | `effect_pfruit_no_drunk` | Remove intoxicants | drug/consumable (heuristic) |  | proposed |
| Magiclysm | `effect_pfruit_nobleed` | Stopped Bleeding | combat (heuristic) |  | proposed |
| Magiclysm | `effect_pfruit_purge` | Ward off Toxins | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_pfruit_thorns` | Blackberry Thorns | unsorted |  | proposed |
| Magiclysm | `effect_pfruit_vision` | Good Vision | unsorted |  | proposed |
| Magiclysm | `effect_plus_two_to_hit` |  | combat (heuristic) |  | proposed |
| Magiclysm | `effect_ring_of_flight` | Flying | unsorted |  | proposed |
| Magiclysm | `effect_sense_outsiders` | Sense Outsider | unsorted | 36000 | proposed |
| Magiclysm | `effect_shape_of_dust` | Shape of Dust | unsorted | 2400 | proposed |
| Magiclysm | `effect_spirit_walking` | Spirit Walking | unsorted | 360 | proposed |
| Magiclysm | `effect_stormshaper_loud_voice` | Thundering Voice | unsorted | 35280 | proposed |
| Magiclysm | `effect_technomancer_arete` | Arete | unsorted | 72000 | proposed |
| Magiclysm | `effect_technomancer_gain_electronics_computer` | Machine Mind | spell/power buff (heuristic) | 57600 | proposed |
| Magiclysm | `effect_technomancer_invisibility` | Invisible | spell/power buff (heuristic) | 240 | proposed |
| Magiclysm | `effect_technomancer_pain_ignore` | The Body Mechanical | unsorted | 100 | proposed |
| Magiclysm | `effect_teleport_anchor` | Teleport Anchor | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_terra_armor` | Terra Armor | unsorted |  | proposed |
| Magiclysm | `effect_thaumic_zombie_magical_disruption` | Mana Blockage | combat (heuristic) | 1 m | proposed |
| Magiclysm | `effect_thorns_electric` | Aura of Repelling Arc | spell/power buff (heuristic) | 14400 | proposed |
| Magiclysm | `effect_tremorsense` | Tremorsense | unsorted | 12000 | proposed |
| Magiclysm | `effect_vitamin_elven_wilderness` | The Longing | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_vitamin_elven_wilderness_bonus` | Under the Boughs | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `effect_vulcanist_no_smoke_or_blisters` |  | unsorted |  | proposed |
| Magiclysm | `effect_will_o_wisp_draining_monsters` |  | unsorted |  | proposed |
| Magiclysm | `electric_arts` | Electric Arts | unsorted | 230400 | proposed |
| Magiclysm | `electric_eye` | Electric Eye | unsorted | 57600 | proposed |
| Magiclysm | `electric_waves` | Electric Waves | unsorted | 14400 | proposed |
| Magiclysm | `enchant_windrun` | Windrunning | spell/power buff (heuristic) | 1200 | proposed |
| Magiclysm | `enchant_windrun_monster` | Windrunning | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `entangled` | Vegetative Grasp | unsorted | 400 | proposed |
| Magiclysm | `entangled_monster` | Vegetative Grasp | unsorted | 400 | proposed |
| Magiclysm | `eshaper_crystal_wrap` | Crystal Wrapping | unsorted | 14400 | proposed |
| Magiclysm | `eshaper_melee_damage` | Heft | unsorted | 14400 | proposed |
| Magiclysm | `feather_fall` | Pluma | unsorted |  | proposed |
| Magiclysm | `flask_excitement` | Motus | unsorted |  | proposed |
| Magiclysm | `flask_healing_eff` | Sanatio | disease/healing (heuristic) |  | proposed |
| Magiclysm | `flask_illumination` | Illuminatio | unsorted |  | proposed |
| Magiclysm | `flask_mana_regen` | Recuperatio | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `flask_max_mana` | Augere | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `flask_regeneration` | Regeneration | disease/healing (heuristic) |  | proposed |
| Magiclysm | `flask_resistance` | Resistentia | unsorted |  | proposed |
| Magiclysm | `flask_speed_eff` | Velocitas | unsorted |  | proposed |
| Magiclysm | `flask_stamina_eff` | Constantia | unsorted |  | proposed |
| Magiclysm | `flower_fern_eff` | Positivity | unsorted |  | proposed |
| Magiclysm | `foxs_cunning` | Clarity of Thought | unsorted | 14400 | proposed |
| Magiclysm | `freeze_aura` | Freeze burn | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `glowing_mushroom_eff` | Lightness | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `golemancer_block` | Golemancer's block | combat (heuristic) |  | proposed |
| Magiclysm | `gravity_mage_melee` | Gravity Control | unsorted |  | proposed |
| Magiclysm | `haste` | Hasted | spell/power buff (heuristic) | 480 | proposed |
| Magiclysm | `ice_age_eff` | Glaciation | unsorted |  | proposed |
| Magiclysm | `ice_energy` | Ice erosion | unsorted |  | proposed |
| Magiclysm | `invisibility` | Invisibility | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `lesser_dragon_acidburn` | Lesser Dragon Acid burn | unsorted |  | proposed |
| Magiclysm | `magic_slowed` | Slowed | unsorted | 480 | proposed |
| Magiclysm | `mana_fatigue` | Mana Fatigue | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `mind_reading` |  | spell/power buff (heuristic) | 6 s | proposed |
| Magiclysm | `mutagen_black_dragon` | Black Dragon Mutation | unsorted |  | proposed |
| Magiclysm | `mutagen_manatouched` | Mana Mutation | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `mutagen_species_dwarf` | Dwarven Purification | unsorted |  | proposed |
| Magiclysm | `mutagen_species_elf` | Elven Purification | unsorted |  | proposed |
| Magiclysm | `mutagen_species_goblin` | Goblin Purification | unsorted |  | proposed |
| Magiclysm | `mutagen_species_lizardfolk` | Lizardfolk Purification | unsorted |  | proposed |
| Magiclysm | `mutagen_species_ravenfolk` | Ravenfolk Purification | unsorted |  | proposed |
| Magiclysm | `natures_commune` | Nature's Commune | unsorted | 14400 | proposed |
| Magiclysm | `neuro_boost` | Mental Boost | unsorted | 40 s | proposed |
| Magiclysm | `ogres_strength` | Strength of Arm | unsorted | 14400 | proposed |
| Magiclysm | `overclocker_drive_effect` | Overdrive | unsorted | 6000 | proposed |
| Magiclysm | `root_impale` | Root Impale | unsorted | 400 | proposed |
| Magiclysm | `safe_shoppers` | Safe Shopping Experience | unsorted | 60 m | proposed |
| Magiclysm | `slow_freeze_effect` | Slow Freeze | unsorted |  | proposed |
| Magiclysm | `soul_burn` | Soul Burn | unsorted |  | proposed |
| Magiclysm | `sun_mage_buff` | Sol | spell/power buff (heuristic) | 10 m | proposed |
| Magiclysm | `synaptic_stim` | Synaptic Stimulation | drug/consumable (heuristic) | 7200 | proposed |
| Magiclysm | `technomancer_cl_booster_effect` | Technomancer boost | unsorted |  | proposed |
| Magiclysm | `telepathic_ignorance` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `telepathic_ignorance_self` |  | spell/power buff (heuristic) |  | proposed |
| Magiclysm | `tornskin_pain` | Sharp Thorns | unsorted | 12 s | proposed |
| Magiclysm | `vault_atmosphere` | Vault Air | unsorted | 2 d | proposed |
| Magiclysm | `void_mage_night_vision` |  | unsorted |  | proposed |
| Magiclysm | `withering_eff` | Withering | unsorted |  | proposed |
| MindOverMatter | `LIXA_illuminated` | illuminated | unsorted | 6 seconds | proposed |
| MindOverMatter | `asked_to_vitakinetic_heal` | Asked to heal | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `attention` |  | unsorted |  | proposed |
| MindOverMatter | `blind_clair_overload` | Blind | combat (heuristic) |  | proposed |
| MindOverMatter | `blind_photokin_overload` | Blind | combat (heuristic) |  | proposed |
| MindOverMatter | `deaf_clair_overload` | Deaf | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `eff_monster_immune_to_telepathy` | Telepathic Shield | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_amalgamation_telekinetic_shielder_counter` |  | combat (heuristic) |  | proposed |
| MindOverMatter | `effect_asthma_disease_absorbed` | Difficulty Breathing | disease/healing (heuristic) |  | proposed |
| MindOverMatter | `effect_biokin_armor_skin` | Hardened Skin | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_breathe_skin` | Oxygen Absorption | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_climate_control` | Climate Controlled | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_combat_dance` | Combat Dance | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_combat_dance_no_stun_or_daze` |  | combat (heuristic) |  | proposed |
| MindOverMatter | `effect_biokin_enhance_mobility` | Enhanced Mobility | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_flexibility` | Flexibility | spell/power buff (heuristic) | 1 minutes | proposed |
| MindOverMatter | `effect_biokin_guided_evolution` | Guided Evolution | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_guided_evolution_backfire` | Evolving Backfire | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_hammerhand` | Hammerhand | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_hurricane_blows` | Hurricane Blows | spell/power buff (heuristic) | 1 seconds | proposed |
| MindOverMatter | `effect_biokin_hurricane_blows_2` |  | spell/power buff (heuristic) | 2 seconds | proposed |
| MindOverMatter | `effect_biokin_metabolism_enhance` | Hyperenhanced Metabolism | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_overcome_pain` |  | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_overload` | Weakened | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_biokin_perfected_motion` | Perfected Motion | spell/power buff (heuristic) | 1 minutes | proposed |
| MindOverMatter | `effect_biokin_physical` | Enhanced Prowess | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_pkill_1` | Overcoming Minor Pain | spell/power buff (heuristic) | 15 minutes | proposed |
| MindOverMatter | `effect_biokin_pkill_2` | Overcoming Pain | spell/power buff (heuristic) | 20 minutes | proposed |
| MindOverMatter | `effect_biokin_pkill_3` | Overcoming Pain | spell/power buff (heuristic) | 25 minutes | proposed |
| MindOverMatter | `effect_biokin_pkill_4` | Overcoming Major Pain | spell/power buff (heuristic) | 30 minutes | proposed |
| MindOverMatter | `effect_biokin_pkill_5` | Overcoming Major Pain | spell/power buff (heuristic) | 40 minutes | proposed |
| MindOverMatter | `effect_biokin_pkill_6` | Overcoming Extreme Pain | spell/power buff (heuristic) | 45 minutes | proposed |
| MindOverMatter | `effect_biokin_potion` | Pink Elixir | spell/power buff (heuristic) | 30 hours | proposed |
| MindOverMatter | `effect_biokin_potion_comedown` | Pink Elixir Aftereffects | spell/power buff (heuristic) | 55 hours | proposed |
| MindOverMatter | `effect_biokin_reflex` | Heightened Reflexes | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_biokin_sealed` | Sealed System | spell/power buff (heuristic) | 8 minutes | proposed |
| MindOverMatter | `effect_biokin_vitaminosis` | Vitaminosis | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_black_nether_water_disease` | Unearthly Cold | disease/healing (heuristic) |  | proposed |
| MindOverMatter | `effect_black_nether_water_nightmares` |  | unsorted |  | proposed |
| MindOverMatter | `effect_clair_astral_projection` | Astrally Projecting | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_clair_better_senses` | Heightened Senses | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_better_senses_eye_membrane` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_clair_better_senses_pain` | Sensory Pain | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_clair_better_senses_safecracking` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_clair_better_senses_see_sleep` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_clair_clear_sight` | Truesight | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_craft_bonus` | Intuitive Artistry | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_craft_bonus_blindness` |  | combat (heuristic) |  | proposed |
| MindOverMatter | `effect_clair_craft_in_darkness` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_clair_dodge` | Anticipating Attack | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_group_tactics_other` | Prescient Tactics | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_group_tactics_self` | Prescient Tactics | spell/power buff (heuristic) | 30 minutes | proposed |
| MindOverMatter | `effect_clair_night_eyes` | Night Eyes | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_omniscence` | Omniscience | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_clair_passive_sense_protection` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_clair_perfect_shot` | One Perfect Shot | spell/power buff (heuristic) | 10 seconds | proposed |
| MindOverMatter | `effect_clair_potion` | Gray Elixir | spell/power buff (heuristic) | 30 hours | proposed |
| MindOverMatter | `effect_clair_potion_comedown` | Gray Elixir Aftereffects | spell/power buff (heuristic) | 55 hours | proposed |
| MindOverMatter | `effect_clair_premonition` | Premonition | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_ranged_enhance` | Dead Aim | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_see_auras` | Aura Sight | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_sense_hostile_creatures` | Sense Hostility | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_sense_rads_self` | Sensing Radiation | spell/power buff (heuristic) | 6 hours | proposed |
| MindOverMatter | `effect_clair_speed_reader` | Speed Reader | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_clair_weak_point` | Weaknesses Discerned | spell/power buff (heuristic) | 1 minutes | proposed |
| MindOverMatter | `effect_disease_psionic_drain` | Nether-Attunement | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_electrokin_hacking_interface` | Hacking Interface | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_electrokin_melee_attacks` | Voltaic Strikes | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_electrokin_overload` | Jerky | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_electrokin_paralysis` | Neural Spasms | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_electrokin_personal_battery` | Electron Overflow | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_electrokin_potion` | Cyan Elixir | spell/power buff (heuristic) | 30 hours | proposed |
| MindOverMatter | `effect_electrokin_potion_comedown` | Cyan Elixir Aftereffects | spell/power buff (heuristic) | 55 hours | proposed |
| MindOverMatter | `effect_electrokin_reduce_pain` | Pain Suppression | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_electrokin_revive_debuff` | Revivified | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_electrokin_see_electricity` | Spark Sight | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_electrokin_zap_enemies` | Electrical Discharge | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_electrokinetic_lightning_aura` | Galvanic Aura | spell/power buff (heuristic) | 10 minutes | proposed |
| MindOverMatter | `effect_electrokinetic_lightning_aura_aftershock` | Galvanic Aftershock | spell/power buff (heuristic) | 5 seconds | proposed |
| MindOverMatter | `effect_electrokinetic_pain_immune` | Analgesic Block | combat (heuristic) | 30 minutes | proposed |
| MindOverMatter | `effect_electrokinetic_speed_boost` | Neuro-Accelerated | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_electrokinetic_speed_boost_npc` | Neuro-Accelerated | spell/power buff (heuristic) | 10 minutes | proposed |
| MindOverMatter | `effect_ench_bio_psi_range_increaser` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_feral_combat_sense_2` | Combat Sense | combat (heuristic) |  | proposed |
| MindOverMatter | `effect_feral_combat_sense_3` | Combat Sense | combat (heuristic) |  | proposed |
| MindOverMatter | `effect_feral_heightened_senses` | Heightened Senses | unsorted |  | proposed |
| MindOverMatter | `effect_feral_heightened_senses_2` | Heightened Senses | unsorted |  | proposed |
| MindOverMatter | `effect_feral_heightened_senses_3` | Heightened Senses | unsorted |  | proposed |
| MindOverMatter | `effect_feral_regeneration` | Feral Regeneration | disease/healing (heuristic) |  | proposed |
| MindOverMatter | `effect_hound_extended_speed_bonus` | Moving Oddly | unsorted |  | proposed |
| MindOverMatter | `effect_in_the_nether_warning_timer` |  | cooldown/timer (heuristic) |  | proposed |
| MindOverMatter | `effect_item_mind_protection` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_matrix_potion_headblind` | Drank Matrix Elixir | combat (heuristic) | 15 hours | proposed |
| MindOverMatter | `effect_matrix_potion_nether_boost` |  | drug/consumable (heuristic) |  | proposed |
| MindOverMatter | `effect_mom_artifact_burning_cloak` | Burning Air | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_electrical_zap_attack` | Horripilation | combat (heuristic) |  | proposed |
| MindOverMatter | `effect_mom_artifact_hardened_skin` | Hardened Skin | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_illumination_on_self` |  | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_increase_pain` | Sensitive | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_lambent_illumination` | Illuminated | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_levitation` | Levitation | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_mom_artifact_lightning_immune` |  | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_mind_sight` | Mind Sight | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_mom_artifact_mind_sight_container` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_mom_artifact_movement_exertion` | Fatigue | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_perception_boost` | Enhanced Perception | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_physical_boost` | Enhanced Prowess | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_regeneration` | Tingling Skin | disease/healing (heuristic) |  | proposed |
| MindOverMatter | `effect_mom_artifact_slow` | Stutterstepping | unsorted | 18000 | proposed |
| MindOverMatter | `effect_mom_artifact_speed_boost` | Preternatural Speed | unsorted |  | proposed |
| MindOverMatter | `effect_mom_artifact_telepathic_shield` | Telepathic Shield Sight | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_mom_artifact_telepathic_shield_container` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_mom_cascade_stone` | Energy Locus | unsorted |  | proposed |
| MindOverMatter | `effect_mom_crazy_feral_ligma` | Ligma | unsorted |  | proposed |
| MindOverMatter | `effect_mom_dimensionally_anchored_eventually_cancel_concentration` |  | unsorted |  | proposed |
| MindOverMatter | `effect_mom_fall_one_story` |  | unsorted |  | proposed |
| MindOverMatter | `effect_mom_incense_nether_attunement_major` |  | unsorted |  | proposed |
| MindOverMatter | `effect_mom_incense_nether_attunement_minor` |  | unsorted |  | proposed |
| MindOverMatter | `effect_mom_shadow_urge_process_operation` |  | unsorted |  | proposed |
| MindOverMatter | `effect_mom_tindalos_hounds_corrupted_stride` |  | disease/healing (heuristic) |  | proposed |
| MindOverMatter | `effect_mom_tindalos_hounds_corrupted_stride_warning` | Corrupted Stride | disease/healing (heuristic) |  | proposed |
| MindOverMatter | `effect_monster_aegis_limiter` |  | cooldown/timer (heuristic) |  | proposed |
| MindOverMatter | `effect_monster_hardened_skin` | Hardened Skin | unsorted |  | proposed |
| MindOverMatter | `effect_monster_heightened_reflex` | Heightened Reflexes | unsorted |  | proposed |
| MindOverMatter | `effect_monster_heightened_reflex_enhanced` | Heightened Reflexes | unsorted |  | proposed |
| MindOverMatter | `effect_monster_inertial_barrier` | Inertial Barrier | unsorted |  | proposed |
| MindOverMatter | `effect_monster_inertial_barrier_improved` | Inertial Barrier | unsorted |  | proposed |
| MindOverMatter | `effect_monster_momentum_alteration` | Momentum Alteration | unsorted |  | proposed |
| MindOverMatter | `effect_monster_neuro_acceleration` | Neuro-Acceleration | unsorted |  | proposed |
| MindOverMatter | `effect_monster_neuro_acceleration_enhanced` | Neuro-Acceleration | unsorted |  | proposed |
| MindOverMatter | `effect_monster_physical_enhancement` | Physical Enhancement | unsorted |  | proposed |
| MindOverMatter | `effect_monster_physical_enhancement_improved` | Physical Enhancement | unsorted |  | proposed |
| MindOverMatter | `effect_monster_pyrokinetic_fire_immunity` | Flame Immunity | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_monster_telekinetic_aegis` | Aegis | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_monster_warped_strikes` | Warped Strikes | combat (heuristic) |  | proposed |
| MindOverMatter | `effect_nether_attunement_attenuation` | Nether Attenuation | unsorted |  | proposed |
| MindOverMatter | `effect_nether_attunement_biokinetic_inversion` | Metabolic Inversion | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_nether_attunement_clair_blurred_sight` | Blurred Sight | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_nether_attunement_electrokinetic_power_drain` | Power Void | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_nether_attunement_extra_kcal` | Gnawing Hunger | unsorted |  | proposed |
| MindOverMatter | `effect_nether_attunement_feedback` | Feedback | unsorted |  | proposed |
| MindOverMatter | `effect_nether_attunement_power_surge` | Power Surge | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_nether_attunement_pyrokinetic_fever` | Feverish | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_nether_attunement_pyrokinetic_fog` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_nether_attunement_raiser` | Nether Conduit | unsorted |  | proposed |
| MindOverMatter | `effect_nether_silent_one_resistances` |  | unsorted |  | proposed |
| MindOverMatter | `effect_no_nether_attunement_from_channel` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_noetic_resilience` | Noetic Resilience | unsorted | 30 hours | proposed |
| MindOverMatter | `effect_noetic_resilience_comedown` | Noetically Fragile | unsorted | 55 hours | proposed |
| MindOverMatter | `effect_noetic_resilience_trigger` |  | unsorted |  | proposed |
| MindOverMatter | `effect_observed_rate_limiter` |  | cooldown/timer (heuristic) |  | proposed |
| MindOverMatter | `effect_pattern_screamer_rock_thrower` | One Perfect Rock | unsorted |  | proposed |
| MindOverMatter | `effect_perk_in_the_zone` | In the Zone | unsorted | 5 s | proposed |
| MindOverMatter | `effect_perk_in_the_zone_rate_limiter` |  | cooldown/timer (heuristic) |  | proposed |
| MindOverMatter | `effect_photokin_arms` | refraction of arms | spell/power buff (heuristic) | 45 m | proposed |
| MindOverMatter | `effect_photokin_blind` | Blind | combat (heuristic) | 3 d | proposed |
| MindOverMatter | `effect_photokin_blinding_glare` | Blinding Radiance | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_photokin_camouflage` | Chameleoflage | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_photokin_dodge` | Trick of the Light | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_photokin_enemy_light` | Illuminated | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_photokin_hide_ugly` | Mirror-Mask | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_photokin_invisibility` | Invisibility | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_photokin_light_army` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_photokin_light_barrier` | Lucent Barrier | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_photokin_light_local` | Candle's Light | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_photokin_lumination_overload` | Illuminated | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_photokin_myopia_overload` | Blurred Sight | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_photokin_potion` | Golden Elixir | spell/power buff (heuristic) | 30 hours | proposed |
| MindOverMatter | `effect_photokin_potion_comedown` | Golden Elixir Aftereffects | spell/power buff (heuristic) | 55 hours | proposed |
| MindOverMatter | `effect_photokin_sterilization` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_photokinetic_illuminate_enemy` | Illuminated | spell/power buff (heuristic) | 5 m | proposed |
| MindOverMatter | `effect_photokinetic_illumination` | Illuminated | spell/power buff (heuristic) | 5 m | proposed |
| MindOverMatter | `effect_photokinetic_radio` | Radio Transception | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_portal_storm_teleport` | Dimensionally Unstable | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_premonition_quiet_farm_limiter` |  | cooldown/timer (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_biokin3_hurricane_blows` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_blocking_huge_attacks` |  | combat (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_dimensionally_anchored` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_intense_concentration` | Intense Concentration | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_learning_new_power` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_neutralized` | Neutralized | spell/power buff (heuristic) | 24 hours | proposed |
| MindOverMatter | `effect_psi_null` | Nullified | spell/power buff (heuristic) | 1 minutes | proposed |
| MindOverMatter | `effect_psi_null_unbound` | Nullified | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_post_cauterize` | Cauterized | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_reduced_breathing` | Short of Breath | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_studying_power` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_teleport_lock` | Teleport Lock | spell/power buff (heuristic) | 24 hours | proposed |
| MindOverMatter | `effect_psi_too_much_pain_cant_channel` | Can't Concentrate | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psi_turn_off_powers` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_psyshield_protection` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_pyrokin_fever_burning` | Burning | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_pyrokin_overload` | Feverish | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_pyrokin_potion` | Red Elixir | spell/power buff (heuristic) | 30 hours | proposed |
| MindOverMatter | `effect_pyrokin_potion_comedown` | Red Elixir Aftereffects | spell/power buff (heuristic) | 55 hours | proposed |
| MindOverMatter | `effect_pyrokinetic_aura` | Blazing Aura | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_pyrokinetic_aura_damage` | Burning Air | spell/power buff (heuristic) | 2 seconds | proposed |
| MindOverMatter | `effect_pyrokinetic_cloak` | Cloak of Warmth | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_pyrokinetic_fire_tool` | Banked Flames | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_pyrokinetic_flame_immunity` | Flame Immunity | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_pyrokinetic_flash` | Blind | combat (heuristic) | 15 minutes | proposed |
| MindOverMatter | `effect_pyrokinetic_torch_weld` | Incandescent Lance | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_radiation_aura` | Eerie Glow | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_riftwalker_teleport` | Dimensionally Unstable | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_scenario_heart_of_fire_asleep_attunement_gain` | Heart of Cinders | unsorted |  | proposed |
| MindOverMatter | `effect_scenario_heart_of_fire_awake_attunement_gain` | Heart of Fire | unsorted |  | proposed |
| MindOverMatter | `effect_scenario_heart_of_fire_channeled_power_protector` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_scenario_heart_of_fire_damage` | Inner Blaze | unsorted |  | proposed |
| MindOverMatter | `effect_scenario_heart_of_fire_need_to_channel` | Let the Fire Burn | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_shield_belt_telekin_protection` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_silent_one_monster_drain` |  | unsorted |  | proposed |
| MindOverMatter | `effect_suppression_belt_fire_protection` |  | disease/healing (heuristic) |  | proposed |
| MindOverMatter | `effect_telekin_overload` | Oppressive Weight | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_telekin_potion` | Yellow Elixir | spell/power buff (heuristic) | 30 hours | proposed |
| MindOverMatter | `effect_telekin_potion_comedown` | Yellow Elixir Aftereffects | spell/power buff (heuristic) | 55 hours | proposed |
| MindOverMatter | `effect_telekinetic_aegis` | Aegis | spell/power buff (heuristic) | 20 seconds | proposed |
| MindOverMatter | `effect_telekinetic_armor` | Inertial Barrier | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_telekinetic_levitation` | Levitation | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_telekinetic_lifting_field` | Lifting Field | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_telekinetic_momentum` | Altered Momentum | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_telekinetic_slowfall` | Slowfall | spell/power buff (heuristic) | 60 seconds | proposed |
| MindOverMatter | `effect_telekinetic_strength` | Telekinetic Strength | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_telekinetic_vehicle_lift` |  | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_telekinetic_water_walking` | Water-Walking | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_telepath_mesmerize_tracker` | Mesmerized | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_telepath_mood_stabilization_attitude_modified` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_telepath_network_effect` | Telepathic Network | spell/power buff (heuristic) | 10 minutes | proposed |
| MindOverMatter | `effect_telepath_network_monster_effect` | Telepathic Network Monster | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_telepath_potion` | White Elixir | spell/power buff (heuristic) | 30 hours | proposed |
| MindOverMatter | `effect_telepath_potion_comedown` | White Elixir Aftereffects | spell/power buff (heuristic) | 55 hours | proposed |
| MindOverMatter | `effect_telepath_primal_terror_attitude_modified` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_telepath_sense_minds` | Sensing Minds | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_telepathic_learning_bonus` | Trance State | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_telepathic_morale` | Stabilized Mood | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_telepathic_primal_terror` | Terrorized | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_telepathic_psi_armor` | Telepathic Shield | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_teleport_ephemeral_walk` | Ephemeral Walk | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_teleport_loci_establishment` | Loci Establishment | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_teleport_mishap_tindrift_warning` | Hunted | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_teleport_potion` | Blue Elixir | spell/power buff (heuristic) | 30 hours | proposed |
| MindOverMatter | `effect_teleport_potion_comedown` | Blue Elixir Aftereffects | spell/power buff (heuristic) | 55 hours | proposed |
| MindOverMatter | `effect_teleport_reactive_displacement` | Reactive Displacement | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_teleport_reactive_displacement_monster` | Reactive Displacement | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_teleport_slow` | Stutterstepping | spell/power buff (heuristic) | 3000 | proposed |
| MindOverMatter | `effect_teleport_stride` | Extended Stride | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_teleport_warped_strikes` | Warped Strikes | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_teleport_warper_combat` | Flickerflash Stance | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_teleporter_attuning_to_area` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_teleporter_overload` | Warped Space | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_teleporting_lock` | Caught in the Angles | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vita_concentrated_healing` |  | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vita_concentrated_healing_bonus` | Leukocyte Accumulation | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vita_concentrated_healing_penalty` |  | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vita_cure_disease` | Immunostimulated | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vita_degenerating_touch` | Degenerating | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vita_health` | Healthy Glow | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vita_health_common_cold_protection` |  | spell/power buff (heuristic) | 10 days | proposed |
| MindOverMatter | `effect_vita_health_conjunctivitis_bacterial_protection` |  | spell/power buff (heuristic) | 10 days | proposed |
| MindOverMatter | `effect_vita_health_conjunctivitis_viral_protection` |  | spell/power buff (heuristic) | 10 days | proposed |
| MindOverMatter | `effect_vita_health_flu_protection` |  | spell/power buff (heuristic) | 10 days | proposed |
| MindOverMatter | `effect_vita_increase_hp` | Augmented Durability | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vita_return_from_death` | Accelerated Resuscitation | spell/power buff (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vita_super_heal` | Anabolic Rejuvenation | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vita_super_heal_pain_allayed` | Overflowing Vitality | spell/power buff (heuristic) | 300 | proposed |
| MindOverMatter | `effect_vita_super_heal_return_from_death` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vitakin_healing_trance` | Revitalizing Meditation | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vitakin_hurt` | Enervating Touch | spell/power buff (heuristic) | 300 minutes | proposed |
| MindOverMatter | `effect_vitakin_no_need_for_sleep` | Selective Autosomnia | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vitakin_overload` | Muscle Weakness | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vitakin_potion` | Green Elixir | spell/power buff (heuristic) | 30 hours | proposed |
| MindOverMatter | `effect_vitakin_potion_comedown` | Green Elixir Aftereffects | spell/power buff (heuristic) | 55 hours | proposed |
| MindOverMatter | `effect_vitakin_purge_rads` | Radiation Purge | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vitakin_purge_rads_sideeffects` | Radiation Purge Side Effects | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vitakin_slow_bleeding` | Coagulation | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vitakin_slow_bleeding_01` | Coagulation | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vitakin_slow_bleeding_02` | Coagulation | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vitakin_slow_bleeding_03` | Coagulation | combat (heuristic) | 7 days | proposed |
| MindOverMatter | `effect_vitakin_wakeful_resting` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_vitakinetic_healing_down` | Feeling Very Unwell | spell/power buff (heuristic) | 18 hours | proposed |
| MindOverMatter | `effect_vitakinetic_healing_down_super` | Feeling Extremely Unwell | spell/power buff (heuristic) | 18 hours | proposed |
| MindOverMatter | `effect_vitakinetic_health_down` | Feeling Unwell | spell/power buff (heuristic) | 12 hours | proposed |
| MindOverMatter | `effect_vitakinetic_health_down_monster` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `effect_whispering_amalgamation_whispers` | Maddening Whispers | unsorted | 5 seconds | proposed |
| MindOverMatter | `force_field_generated` | Rippling Air | unsorted | 1 minutes | proposed |
| MindOverMatter | `instability_remover` | Morphic Reinforcement | unsorted | 24 hours | proposed |
| MindOverMatter | `nemesis_buff` | SWOLE | spell/power buff (heuristic) | 1000 s | proposed |
| MindOverMatter | `pigeon_aura` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `pigeon_aura_prep` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `psi_blind` | Blind | combat (heuristic) |  | proposed |
| MindOverMatter | `psi_dazed` | Dazed | combat (heuristic) | 10 m | proposed |
| MindOverMatter | `psi_dazed_zap` | Dazed | combat (heuristic) | 10 m | proposed |
| MindOverMatter | `psi_deaf` | Deaf | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `psi_nether_attention` | Observed | spell/power buff (heuristic) | 21 days | proposed |
| MindOverMatter | `psi_stunned` | Stunned | combat (heuristic) |  | proposed |
| MindOverMatter | `psi_vitakinetic_degeneration` | Deteriorating | spell/power buff (heuristic) | 120 minutes | proposed |
| MindOverMatter | `psionic_awakened` | Awakened | spell/power buff (heuristic) | 24 hours | proposed |
| MindOverMatter | `psionic_overload` | Headache | spell/power buff (heuristic) | 24 hours | proposed |
| MindOverMatter | `severe_hay_fever` | Severe Hay Fever | disease/healing (heuristic) |  | proposed |
| MindOverMatter | `taint` | Touched Mind | spell/power buff (heuristic) | 2 h | proposed |
| MindOverMatter | `teleglow` |  | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `telepathic_ignorance` | Ignorance | spell/power buff (heuristic) |  | proposed |
| MindOverMatter | `telepathic_ignorance_self` |  | spell/power buff (heuristic) | 30 minutes | proposed |
| MindOverMatter | `tindrift` |  | unsorted |  | proposed |
| My_Sweet_Cataclysm | `gummed` | Gummed | unsorted | 30 s | proposed |
| No_Hope | `flaming_eye_warming_up` | Flaming Eye Warming Up | unsorted | 60 s | proposed |
| Perk_melee | `perk_blind_check` |  | combat (heuristic) |  | proposed |
| Perk_melee | `perk_dex_bonus` |  | unsorted | 2 seconds | proposed |
| Perk_melee | `perk_hit_marker` | Hit (1) | combat (heuristic) | 2 seconds | proposed |
| Perk_melee | `perk_insight` | Insight | unsorted |  | proposed |
| Sky_Island | `challenge_mode_speed_reduction` | Slow Dimension | unsorted |  | proposed |
| Sky_Island | `effect_island_radblock` |  | combat (heuristic) |  | proposed |
| Sky_Island | `effect_island_steady` |  | drug/consumable (heuristic) |  | proposed |
| Sky_Island | `effect_si_lilin_no_ruach_upgrades` | Fragile Spirit | unsorted |  | proposed |
| Sky_Island | `effect_sky_island_merchant_attraction` | Aura of Lucre | spell/power buff (heuristic) |  | proposed |
| Sky_Island | `effect_sky_island_momentary_flight` |  | unsorted |  | proposed |
| Sky_Island | `effect_warped_flight` |  | unsorted |  | proposed |
| Sky_Island | `effect_warped_phasing` |  | unsorted |  | proposed |
| Sky_Island | `effect_warped_super_clairvoyance` | Warped Omniscience | spell/power buff (heuristic) |  | proposed |
| Sky_Island | `effect_warped_waterwalking` | Warped Waterwalking | unsorted |  | proposed |
| Sky_Island | `effect_warped_waterwalking_hidden` |  | unsorted |  | proposed |
| Sky_Island | `warpcloak` | Warpcloaked | unsorted |  | proposed |
| Sky_Island | `warpdisintegration` | Disintegrating! | unsorted |  | proposed |
| Sky_Island | `warpsickness` | Warp Disintegration! | spell/power buff (heuristic) |  | proposed |
| TEST_DATA | `debug_no_staggered` | Debug No Staggered | combat (heuristic) | 99999999 | proposed |
| TEST_DATA | `debugged` | Debugged | unsorted | 1 h | proposed |
| TEST_DATA | `intensified` | Whoa | unsorted | 10 m | proposed |
| TEST_DATA | `max_effected` | Max-effected | unsorted | 1 h | proposed |
| TEST_DATA | `minmaxed` | Min-Maxed | unsorted | 1 h | proposed |
| TEST_DATA | `test_fatalism` | Placebo | unsorted |  | proposed |
| TEST_DATA | `test_int_remove` | Protected from removal | disease/healing (heuristic) |  | proposed |
| TEST_DATA | `test_no_power_leg_l` | Low Power (Left Leg) | spell/power buff (heuristic) | 30 s | proposed |
| TEST_DATA | `test_no_power_leg_r` | Low Power (Right Leg) | spell/power buff (heuristic) | 30 s | proposed |
| TEST_DATA | `test_no_radiation` | Test radiation immunity | unsorted |  | proposed |
| TEST_DATA | `test_rash` | Rash | unsorted |  | proposed |
| TEST_DATA | `test_vitamineff` | Vitamins! | spell/power buff (heuristic) |  | proposed |
| TropiCataclysm | `toxic_glue` | Termite Glue | unsorted | 2250 | proposed |
| XedraWood | `effect_flames_tattoo_one` |  | unsorted |  | proposed |
| XedraWood | `effect_forest_traverse_the_wilds` | Weald-Walking | unsorted | 57600 | proposed |
| XedraWood | `effect_mon_xw_chirurgeon_sleeper` |  | unsorted |  | proposed |
| XedraWood | `effect_mon_xw_chirurgeon_tracker` |  | cooldown/timer (heuristic) |  | proposed |
| XedraWood | `effect_monster_heightened_reflex_enhanced` | Heightened Reflexes | unsorted |  | proposed |
| XedraWood | `effect_mountain_tattoo_three` |  | unsorted |  | proposed |
| XedraWood | `effect_pattern_tattoo_meditation` |  | unsorted |  | proposed |
| XedraWood | `effect_photokinetic_illuminate_enemy` | Illuminated | spell/power buff (heuristic) | 5 m | proposed |
| XedraWood | `effect_radiation_aura` | Eerie Glow | spell/power buff (heuristic) |  | proposed |
| XedraWood | `effect_triffid_entangled` | Vegetative Grasp | unsorted |  | proposed |
| XedraWood | `effect_triffid_speed_boost` | Vegetal Speed | unsorted |  | proposed |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_quest_completed` | Underwent Spirit-Quest | dialogue/quest (heuristic) |  | proposed |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_questing` | Spirit-Questing | dialogue/quest (heuristic) |  | proposed |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_questing_hallu_tracker` |  | cooldown/timer (heuristic) |  | proposed |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_questing_hunger_tracker` |  | cooldown/timer (heuristic) |  | proposed |
| XedraWood | `effect_xedrawood_hedge_magic_spirit_questing_thirst_tracker` |  | cooldown/timer (heuristic) |  | proposed |
| XedraWood | `psi_blind` | Blind | combat (heuristic) |  | proposed |
| XedraWood | `psi_dazed` | Dazed | combat (heuristic) | 10 m | proposed |
| XedraWood | `psi_dazed_zap` | Dazed | combat (heuristic) | 10 m | proposed |
| XedraWood | `psi_deaf` | Deaf | spell/power buff (heuristic) |  | proposed |
| XedraWood | `psi_stunned` | Stunned | combat (heuristic) |  | proposed |
| Xedra_Evolved | `about_to_kill_best_friend` |  | unsorted | 5 s | proposed |
| Xedra_Evolved | `acidic_mist` | Acidic mist | unsorted | 30 s | proposed |
| Xedra_Evolved | `arion_blood_drank` | Drank blood | unsorted |  | proposed |
| Xedra_Evolved | `arvore_perennial_rebirth_cooldown` | Reborn | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `arvore_verdant_infusion` | Verdant Infusion | unsorted | 12 h | proposed |
| Xedra_Evolved | `bleed_karma` |  | combat (heuristic) |  | proposed |
| Xedra_Evolved | `blind_rage` | Blind Rage | combat (heuristic) |  | proposed |
| Xedra_Evolved | `blood_craving` | Blood Craving | unsorted |  | proposed |
| Xedra_Evolved | `blood_quenched` | Flush | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `blood_spiders` | Blood Spiders | unsorted |  | proposed |
| Xedra_Evolved | `blood_treatment` |  | unsorted | 8640000 | proposed |
| Xedra_Evolved | `blood_weave` | Blood Weave | unsorted | 5 m | proposed |
| Xedra_Evolved | `boann_retaliation_mark` |  | unsorted |  | proposed |
| Xedra_Evolved | `buoyant` | Buoyant | unsorted | 8 h | proposed |
| Xedra_Evolved | `called_daffodil` | Called the daffodil | unsorted |  | proposed |
| Xedra_Evolved | `cheval_overdose` | Energized | unsorted |  | proposed |
| Xedra_Evolved | `cheval_withdrawal` |  | unsorted |  | proposed |
| Xedra_Evolved | `creativity` | One Amazing Idea | unsorted |  | proposed |
| Xedra_Evolved | `curesome` |  | unsorted |  | proposed |
| Xedra_Evolved | `curevamp` |  | unsorted | 72 h | proposed |
| Xedra_Evolved | `devil_tail_eff` |  | unsorted |  | proposed |
| Xedra_Evolved | `drank_fae_blood_hallucination` | Altered vision | unsorted |  | proposed |
| Xedra_Evolved | `dreamer_eff` | Matter Twist | unsorted |  | proposed |
| Xedra_Evolved | `eater_lump_pool` | Dream Gorging | unsorted |  | proposed |
| Xedra_Evolved | `effect_anathema_battle_started` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_anathema_final_form` | Hasted by shadows | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_anathema_mind_chaos` | Blood-Muddled Mind | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_anathema_need_vampire_blood` | Apex's Thirst | unsorted |  | proposed |
| Xedra_Evolved | `effect_anathema_resilience` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_arvore_attacked_a_triffid` | Broken Green Pact | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_arvore_is_day_in_the_sun_not_winter` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_arvore_poison_pollen` | Night-Blooming Flower | unsorted |  | proposed |
| Xedra_Evolved | `effect_arvore_seedbearer_available` | Seed-Bearer | unsorted |  | proposed |
| Xedra_Evolved | `effect_arvore_seedbearer_cooldown` |  | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_arvore_sense_sun` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_arvore_sylph_undine_wearing_iron` | Touching Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_arvore_sylph_undine_wearing_steel` | Touching Steel | unsorted |  | proposed |
| Xedra_Evolved | `effect_arvore_tree_immobility` | Rooted | unsorted |  | proposed |
| Xedra_Evolved | `effect_arvore_vitamin_bonus` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_bio_inventor_calorie_storage` | Orbiting Calories | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_bloodthorn_druid_upgrade_active` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_bloodthorn_druid_upgrade_ready` | Twitching Heartvines | unsorted |  | proposed |
| Xedra_Evolved | `effect_bloodthorne_druid_gain_strength_dexterity_buff` | Verdurous Prowess | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_bloodthorne_druid_prevent_vampirism` | Sapshield | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_bloodthorne_druid_prevent_vampirism_active` | Blooming Sapshield | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_bloodthorne_druid_thorn_prison` | Henge of Iron Thorns | unsorted |  | proposed |
| Xedra_Evolved | `effect_broke_fae_ban` | Broken Ban | unsorted |  | proposed |
| Xedra_Evolved | `effect_brownie_attacked_someone` | Conspicuous | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_burned_books` | Informed by your Buddy | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_active_banquet_of_dreams` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_advancement_selkie_stand_in_rain_counter` |  | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_autumn_detect_magic_user` | Witch's Warning | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_autumn_freeze_in_place_self` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_autumn_freeze_in_place_target` | Baleful Gaze | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_autumn_protection_from_ranged` | Swirl of Autumn Leaves | disease/healing (heuristic) | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_autumn_scare_animals` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_autumn_scare_humans` | Scarecrow's Mien | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_autumn_stop_supernatural_healing` | Malediction of the Recalcitran | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_autumn_touch_of_frailty_character` | Touch of Frailty | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_autumn_touch_of_frailty_monster` | Touch of Frailty | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_autumn_wither_with_time_character` | Time Fells the Mightiest Warri | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_autumn_wither_with_time_monster` | Time Fells the Mightiest Warri | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_banquet_of_dreams_damage` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_fire_melee_damage` | Burning Solar Grasp | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_fire_melee_damage_spell` | Burning Solar Grasp | spell/power buff (heuristic) | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_gain_dreamdross_from_dreams` | Harvested Dreams | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_invisibility` | Hidden from Mortal Eyes | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_noble_broken_right_of_passage` | Broken Right of Passage | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_noble_burning_weapon` | Fires of Bealtaine | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_noble_movement_buffs` | Deeds of Lughnasadh | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_noble_movement_buffs_ally` | Deeds of Lughnasadh | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_spring_charm_control_target` | Ishtar's Folly | unsorted | 1 hours | proposed |
| Xedra_Evolved | `effect_changeling_spring_enchanted_butterfly_wings` | Wings of Gossamer | spell/power buff (heuristic) | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_spring_healing_increase_while_outside` | New Growth | disease/healing (heuristic) | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_spring_prevent_bad_conditions` | Spring Cleansing | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_spring_protective_plant_armor` | Viridian Cuirass | disease/healing (heuristic) | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_spring_reduce_scent` | Scent of Fresh Flowers | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_spring_turn_target_into_tracker` |  | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_spring_turn_target_into_tree` | Branch of Yggdrasil | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_spring_turn_target_one_more_day` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_stop_nether_conditions` | Dancer in the Endless Dark | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_summer_absorb_strength` | Hand of Lugh | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_summer_absorb_strength_self` | Hand of Lugh | unsorted | 2 hours | proposed |
| Xedra_Evolved | `effect_changeling_summer_bonus_stamina_near_enemies` | A Fire in the Blood | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_summer_combat_prowess_powerful_buff` | Ríastrad | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_summer_light` | Bonefire's Light | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_summer_light_spell` | Bonefire's Light | spell/power buff (heuristic) | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_summer_powerful_sunlight` | Helios's Wrath | spell/power buff (heuristic) | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_summer_protect_from_hot_weather` | Gift of Warm Blood | disease/healing (heuristic) | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_summer_ring_of_flames` | Summer Champion | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_summer_ring_of_flames_enemy` | Enemy Champion | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_summer_ring_of_flames_limiter` |  | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_summer_run_for_long_periods` | Outracing the Sun | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_summer_slow_and_sweat_debuff` | Sun-struck | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_summer_stay_awake_in_sunlight` | Invigorating Sunlight | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_summer_sun_glasses` | Shading Your Eyes | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_summer_sun_glasses_spell` | Shading Your Eyes | spell/power buff (heuristic) | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_temporary_psychopath` | Arbiter Mundi | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_using_glamour_removes_checker` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_wearing_iron` | Touching Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_wearing_steel` | Touching Steel | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_winter_cut_off_fey_nature` | The Soul of Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_winter_feign_death` | Stillness of the Tomb | unsorted | 6 hours | proposed |
| Xedra_Evolved | `effect_changeling_winter_feign_death_limiter` | Definitely Alive | cooldown/timer (heuristic) | 1 minutes | proposed |
| Xedra_Evolved | `effect_changeling_winter_freeze_target_in_place_during_winter` | Grip of Winter | unsorted | 20 minutes | proposed |
| Xedra_Evolved | `effect_changeling_winter_freeze_target_in_place_not_winter` | Grip of Winter | unsorted | 20 minutes | proposed |
| Xedra_Evolved | `effect_changeling_winter_frozen_breath` | Chilled | unsorted | 20 minutes | proposed |
| Xedra_Evolved | `effect_changeling_winter_neutralize_morale` | Frozen Heart | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_winter_see_craft_darkness` | By Moon or By Starlight | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_winter_see_craft_darkness_actual` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_winter_silence` | Frozen Tongue | unsorted |  | proposed |
| Xedra_Evolved | `effect_changeling_winter_stop_bleeding` | Veins of Ice | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_changeling_winter_walk_in_silence` | Footsteps in the Snow | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_winter_walk_in_silence` | Snow-Fox's Stride | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_changeling_winter_walk_on_water` | Path of Rime | unsorted | 12 hours | proposed |
| Xedra_Evolved | `effect_chronomancy_field` | Chronomancy Field | unsorted |  | proposed |
| Xedra_Evolved | `effect_consumed_bezoar` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_controlling_weather` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_controlling_weather_fog` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_controlling_weather_lightningstorm` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_controlling_weather_rains` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_controlling_weather_rainstorm` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_dhampir_bloodlust_cravings` | Blood Craving | unsorted |  | proposed |
| Xedra_Evolved | `effect_dhampir_corpselike_pallor_pale` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_dhampir_empowered_blood_indicator` | Empowered Blood | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_dhampir_enervated_blood` | Enervated Blood | unsorted |  | proposed |
| Xedra_Evolved | `effect_dhampir_fall_one_story` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_dhampir_resist_disease_poison_infection` |  | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_dhampir_slow_blood_gain` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_dhampir_slow_blood_gain_with_weakness` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_dhampir_slow_blood_loss` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_dhampir_the_blood_is_the_life` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_dhampir_water_weakness_pain` | Pain in Water | unsorted |  | proposed |
| Xedra_Evolved | `effect_dodge` | Dodge | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_drank_blood_recently` |  | cooldown/timer (heuristic) | 24 hours | proposed |
| Xedra_Evolved | `effect_dread_weight` | Existential Dread | unsorted |  | proposed |
| Xedra_Evolved | `effect_dream_drainer_armor` | Armored | unsorted | 25 s | proposed |
| Xedra_Evolved | `effect_dream_drainer_speed` | Accelerated | unsorted | 25 s | proposed |
| Xedra_Evolved | `effect_earth_sleeper_penalty` | Disrupted Rest | unsorted |  | proposed |
| Xedra_Evolved | `effect_elemental_bonus_wound_healing` | Elemental Convalescence | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_endurance` | Endurance | unsorted |  | proposed |
| Xedra_Evolved | `effect_enhanced_vision_flag` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_evil_eye` | Evil Eye | unsorted |  | proposed |
| Xedra_Evolved | `effect_extracting_dreamsparks` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_fed_the_black_horse` | Fed Arion | unsorted |  | proposed |
| Xedra_Evolved | `effect_feed_the_black_horse` | Feed Arion | unsorted |  | proposed |
| Xedra_Evolved | `effect_flame_immunity` | Flame Immunity | unsorted |  | proposed |
| Xedra_Evolved | `effect_follower_summoned_dross` | Recently created dreamdross | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_gained_lilin_power` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_glare_resist_flag` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_altitude_speed` | Gust of wind | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_amplification_instant` | Pressurized amplification | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_climb` | Sticky climb | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_cold_resist` | Shelter from the cold | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_combat_skill_boost` | Violent reflection | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_craft_skill_boost` | Imitated skill | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_craft_speed_boost` | Accelerated artistry | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_cure` | Ward off Miasma | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_cure_dreamless_cooldown` | Cloudy fruit aftertaste | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_dodge` | Flexible | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_dodge_instant` | Untouchable | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_eat_poison` | Poison-Eater | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_featherfall` | Feather Fall | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_focus_boost` | Understanding | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_heal` | Restore Flesh and Bone | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_heal_after_sleep` | Eventual restful sleep | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_immovable` | Immovable | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_keep_warm` | Summer's Heat | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_nightvision` | Darkvision | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_no_drunk` | Remove intoxicants | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_no_drunk` | Remove intoxicants | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_nobleed` | Stopped Bleeding | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_perception` | Good Vision | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_purge_blood` | Ward off Toxins | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_shadow` | Muffled | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_slowing_armor` | The stone's endurance | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_social_boost` | Silver tongue | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_speed` | Quick Blows | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_stealth` | Unnoticed | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_super_clairvoyance` | Omniscience | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_teleport` | Fractal teleportation | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_thorns` | Thorns | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_water_breathing` | Return to the Sea | unsorted |  | proposed |
| Xedra_Evolved | `effect_goblin_fruit_wild_travel_boost` | A path through the forest | unsorted |  | proposed |
| Xedra_Evolved | `effect_hedge_astral_projection` | Etheric Form | unsorted |  | proposed |
| Xedra_Evolved | `effect_hedge_breathe_water_magic_square` | Water-Breathing | unsorted | 2 h | proposed |
| Xedra_Evolved | `effect_hedge_cure_cold_or_flu` |  | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hedge_extinguish_fire_spell_self_resistance` | Mantle of the Malakhim | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hedge_increase_bandaging_rate` | Halt the Scarlet Flow | unsorted |  | proposed |
| Xedra_Evolved | `effect_hedge_increase_healing_rate` | Convalescence | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hedge_magic_kamea_of_protection` |  | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hedge_magic_luck_spell` | Step of Gad | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hedge_magic_no_evil_eye` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_hedge_nether_eye_paste` | Blood-and-Ash Paste | unsorted |  | proposed |
| Xedra_Evolved | `effect_hedge_no_nightmares` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_hedge_prevent_wild_animal_attacks` |  | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hedge_protect_the_mind` | Ordered Mind | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hedge_protect_the_mind` | Ordered Mind | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hedge_walk_on_water` | Walk Across the Flowing Waters | unsorted |  | proposed |
| Xedra_Evolved | `effect_hedge_walk_on_water_magic_square` | Water-Walking | unsorted | 30 m | proposed |
| Xedra_Evolved | `effect_hedge_ward_off_rain` | To Keep Off the Rain and the D | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hidden_flame_immunity` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_holy_place_burn` | Rebuked by holiness | unsorted |  | proposed |
| Xedra_Evolved | `effect_homullus_add_learning_focus` | Scholar's Regard | unsorted |  | proposed |
| Xedra_Evolved | `effect_homullus_prevented_death` | Transferred Essence | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_homullus_rebuilt_minds` | Rebuilt Minds | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_homullus_reduced_visibility_ally` | Average Joe | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_hungry_roots` | Hungry Thirsty Roots | unsorted |  | proposed |
| Xedra_Evolved | `effect_ierde_buff_armor_allies` | Skin of the Mountains | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_ierde_craft_in_darkness` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_ierde_earthen_shield` | Impenetrable Earthen Shield | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_ierde_limb_breaking_stopper` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_ierde_no_mind_problems` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_ierde_rooted_in_place` | The Root of the Mountain | unsorted |  | proposed |
| Xedra_Evolved | `effect_ierde_salamander_wearing_iron` | Touching Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_ierde_salamander_wearing_steel` | Touching Steel | unsorted |  | proposed |
| Xedra_Evolved | `effect_ierde_sense_nearby_monsters` | Earth-Sensing | unsorted |  | proposed |
| Xedra_Evolved | `effect_ierde_slow_enemies` | Lithic Rigidity | unsorted |  | proposed |
| Xedra_Evolved | `effect_invisibility_magic_square` | Invisibility | spell/power buff (heuristic) | 77 m | proposed |
| Xedra_Evolved | `effect_iron_allergy_wearing_iron` | Touching Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_iron_allergy_wearing_iron` | Touching Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_iron_allergy_wearing_steel` | Touching Steel | unsorted |  | proposed |
| Xedra_Evolved | `effect_iron_allergy_wearing_steel` | Touching Steel | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_allowed_ruach_drain` | Willingly drained | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_aoe_daze` | Disoriented | combat (heuristic) | 5 m | proposed |
| Xedra_Evolved | `effect_lilin_attack_warning_cooldown` |  | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_lilin_attribute_bonuses` | Might of the Nephilim | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_bonus_healing_active` |  | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_lilin_health_effects_of_draining` |  | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_lilin_incremental_speed_boost` | The Treasures of Darkness | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_limb_score_bonuses_at_night` | The Night Hunter | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_lose_incremental_speed_boost` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_mesmerize_tracker` | Mesmerized | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_lilin_no_ruach` | Ra'ab | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_owl_form_pass_through_walls` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_resist_infections` | Make Thy Plagues Wonderful | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_lilin_ruach_drain_side_effects` | Ruach-drained | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_silent_at_night` | Silent in Darkness | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_speed_boost` | Reaping the Whirlwind | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_steady_speed` | Enduring Through All Generatio | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_lilin_supernatural_disease` | Miasma | disease/healing (heuristic) | 5 h | proposed |
| Xedra_Evolved | `effect_lilin_supernatural_disease_focused` | Devouring Plague | disease/healing (heuristic) | 5 m | proposed |
| Xedra_Evolved | `effect_lilin_temmporary_glorious` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_temporary_glorious` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_lilin_vampire_immune` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_lucid_dream` | Lucid Dreaming | unsorted |  | proposed |
| Xedra_Evolved | `effect_monster_a_fire_in_the_blood` | A Fire in the Blood | unsorted |  | proposed |
| Xedra_Evolved | `effect_monster_shadow_damage_reduction` | Shadow Damage Reduction | unsorted |  | proposed |
| Xedra_Evolved | `effect_monster_swirl_of_autumn_leaves` | Swirl of Autumn Leaves | unsorted |  | proposed |
| Xedra_Evolved | `effect_monster_viridian_cuirass` | Viridian Cuirass | unsorted |  | proposed |
| Xedra_Evolved | `effect_moon_withdrawal` | Moon-starved | unsorted | 11 s | proposed |
| Xedra_Evolved | `effect_no_scent_flag` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_oxygen_jelly_long` | Long-release Oxyjelly | unsorted | 2 h | proposed |
| Xedra_Evolved | `effect_paraclesian_cannot_use_computers_flag` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_paraclesian_dodge_bonus_1` | Enhanced Dodging | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_paraclesian_dodge_bonus_2` | Enhanced Dodging | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_paraclesian_dodge_bonus_3` | Enhanced Dodging | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_paraclesian_learned_gossamer` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_paraclesian_see_fae` | Wyrd Sight | unsorted |  | proposed |
| Xedra_Evolved | `effect_player_anathema_potency_boost` | Apex Vampire's Potency | unsorted |  | proposed |
| Xedra_Evolved | `effect_pollen_arvore_weaken` | Weakening Pollen | unsorted |  | proposed |
| Xedra_Evolved | `effect_pooka_outdoors_tracker` |  | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_recent_vampire_drink` |  | cooldown/timer (heuristic) | 5 days | proposed |
| Xedra_Evolved | `effect_reduced_healing` | Painful Wounds | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_salamander_berserk_stance` | Wildfire Soul | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_salamander_burning_damage` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_cure_conditions` | Burning | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_emit_heat` | Burning Furnace | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_featherfall` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_fire_dot` | Fire in the Marrow | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_increase_speed` | Inner Spark | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_is_near_a_fire` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_levitation` | Smoke-Walking | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_salamander_phoenix_healing` | Phoenix's Rejuvenation | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_salamander_prevented_death` | Arisen | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_rain_immunity` | Steam Shell | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_salamander_remove_stun` |  | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_salamander_smoke_form` | Smoke Form | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_smoke_immunity` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_salamander_wet_rate_limiter` |  | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_selkie_fog_cloak` | Cloak of Fog | unsorted | 30 minutes | proposed |
| Xedra_Evolved | `effect_sense_vampire` | Sense the Night Hunters | unsorted |  | proposed |
| Xedra_Evolved | `effect_skinchanged_animalistic_mind` | Animalistic Mind | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_skinchanged_penalties` | Skinchanged Mind | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_slain_by_the_sun` | Slain by the Sun | unsorted |  | proposed |
| Xedra_Evolved | `effect_slain_by_the_sun_limiter` |  | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_sleep_shield` | Undisrupted sleep | spell/power buff (heuristic) | 3 days | proposed |
| Xedra_Evolved | `effect_sleep_shield_check` | Promises of undisrupted sleep | spell/power buff (heuristic) | 3 seconds | proposed |
| Xedra_Evolved | `effect_sludge_immune_flag` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_steady_flag` |  | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_subtle_spell_flag` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_sun_burn_grace_period` |  | unsorted | 24 hours | proposed |
| Xedra_Evolved | `effect_sylph_avatar_of_the_storm` | Avatar of the Storm | unsorted |  | proposed |
| Xedra_Evolved | `effect_sylph_bonus_melee_range` | Breeze-Cutting Blows | unsorted |  | proposed |
| Xedra_Evolved | `effect_sylph_cannot_be_slowed` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_sylph_climb_flying` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_sylph_cloud_body` | Body of Clouds | unsorted |  | proposed |
| Xedra_Evolved | `effect_sylph_dodge_ranged_attacks` | Heart of the Hurricane | combat (heuristic) | 6 hours | proposed |
| Xedra_Evolved | `effect_sylph_hindering_wind` | Hindering Winds | unsorted |  | proposed |
| Xedra_Evolved | `effect_sylph_increase_ally_speed` | Favonian Murmuration | unsorted |  | proposed |
| Xedra_Evolved | `effect_sylph_levitation` | Wind-Walking | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_sylph_reduce_encumbrance` | Lighter than Air | unsorted | 6 hours | proposed |
| Xedra_Evolved | `effect_sylph_underground_timer` | Underground in Dead Air | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_trow_no_eating_or_sleep` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_undine_acid_resist_ally` | Caustic Cloak | unsorted |  | proposed |
| Xedra_Evolved | `effect_undine_escape_grabs` | Flow Like Water | combat (heuristic) | 1 minutes | proposed |
| Xedra_Evolved | `effect_undine_spell_slow` | Slowed by the Current | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_albino` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_all_gift_check` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_bat_form_levitation` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_blood_drinking` |  | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_blood_drinking_target` | Vampire's Kiss | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_burn_to_death_in_sunlight` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_burn_to_death_in_sunlight_remover` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_burn_under_sunlight` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_drank_blood_power_boost` | Carmine Vitality | spell/power buff (heuristic) | 1 h | proposed |
| Xedra_Evolved | `effect_vampire_drunk_from_in_combat` |  | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_fear_gazed` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_feign_death` | Corpse's Countenance | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_feign_death_ended` | Feigned Death | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_health_bonus` |  | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_hypnotism` | Mesmerized | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_immune_to_classic_zombification` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_immune_to_classic_zombification` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_invisible_in_dark` | Shrouded by the Shadowed Path | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_lose_invisible_in_dark` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_mist_form` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_monster_agility` | Flow Like Blood | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_monster_resilience` | Sanguine Resilience | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_monster_speed` | Blood-Driven Speed | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_monster_strength` | Vigor Mortis | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_no_gorge_issues` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_no_illness` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_recently_learned_blood_gifts` | Learned blood gift | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_recently_reshuffled_weaknesses` | Reshuffled Weaknesses | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampire_reshuffling_weaknesses` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_resilience_flesh_of_marble` | Flesh of Marble | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_stamina_for_blood_cardio_bonus` |  | unsorted | 20 m | proposed |
| Xedra_Evolved | `effect_vampire_studying_blood_gifts` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_torpor` | Torpor | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampire_unholy_devastation` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampiric_dodge` | Flow Like Blood | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampiric_resilience` | Sanguine Resilience | unsorted |  | proposed |
| Xedra_Evolved | `effect_vampiric_stealth_bonus` | Cloak of Shadows | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_vampiric_strength` | Vigor Mortis | unsorted |  | proposed |
| Xedra_Evolved | `effect_vast_water_burn` | Melted by the vast waters | unsorted |  | proposed |
| Xedra_Evolved | `effect_wants_to_talk` | Seeming to want to talk to you | dialogue/quest (heuristic) |  | proposed |
| Xedra_Evolved | `effect_weakening` | Weakness | unsorted |  | proposed |
| Xedra_Evolved | `effect_weird_equipment` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_werewolf_gain_more_powers` | Gifts of the Moon | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_werewolf_lunar_renewal_monster` | Gift of Lunar Renewal | unsorted |  | proposed |
| Xedra_Evolved | `effect_werewolf_red_handed_rage_monster` | Red-Handed Rage | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_wild_hunt_illumination` | Witchfire | unsorted |  | proposed |
| Xedra_Evolved | `effect_withering_healing_down` | Withered | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_abyssal_coffee` | A W A K E | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_blocking_huge_attacks` |  | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_crimson_rain_buff` | Sanguine Empowerment | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_ddotd_zombie_virus_resistance` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_deciphering_hedge_tome` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_fae_unique_weapon_moonshadow` | Dark of the Moon | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_feral_dreamer_dream_dagger` | Dream Dagger | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_hidden_hunger` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_hidden_infection_recovery` |  | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_holy_burnt_carrying_holy` | Unworthy of the holy | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_iron_intolerance_wearing_iron_tier_1` | Touching Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_iron_intolerance_wearing_iron_tier_2` | Touching Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_iron_intolerance_wearing_iron_tier_3` | Touching Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_iron_intolerance_wearing_iron_tier_4` | Touching Iron | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_iron_intolerance_wearing_steel_tier_1` | Touching Steel | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_iron_intolerance_wearing_steel_tier_2` | Touching Steel | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_iron_intolerance_wearing_steel_tier_3` | Touching Steel | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_iron_intolerance_wearing_steel_tier_4` | Touching Steel | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_light_of_newborn_star_protections` |  | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_ma_arvore_beneath_falling_tree_weakpoints_bonus` | Falling Tree | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_nether_resonance_consequences` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_nether_sorcery_cause_withering_damage` | The Withering | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_nether_sorcery_cold_damage_over_time` | Ebon Bindings | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_nether_sorcery_wind_dodge_shell` | Shell of the Four Winds | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_nonhuman_super_soldier_serum_immune` |  | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_reveal_invisibility` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_weather_ominous_fog_monster_buff` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_werewolf_camouflage_as_wolf` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_werewolf_climb_in_wolf_form` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_werewolf_illuminate_target` | Moon's Cold Glow | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_werewolf_primal_strength_human_form` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_xe_werewolf_redhanded_rage` |  | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_werewolf_summon_shadow_pack_limiter` | Summoned the Shadow Pack | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_werewolf_super_fast_regeneration` |  | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xe_werewolf_walk_through_walls` |  | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_chronomancer_chronal_accel` | Chronal Acceleration | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_chronomancer_destabilizing_strikes` | Destabilizing Strikes | combat (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xedra_chronomancer_reverse_entropy` | Reversed Entropy | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_chronomancer_stabilize_timeline` | Stabilized Timeline | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_chronomancer_stable_timeloop` | Stable Time Loop | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_dreamer_accelerated_time` | Time Accelerated | unsorted | 2 seconds | proposed |
| Xedra_Evolved | `effect_xedra_dreamer_generate_accelerated_time` | Accelerated Time Emission | drug/consumable (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xedra_eater_erosion` | Erosion | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_eater_stabilize_reality` | Stabilized Reality | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_monster_erosion` | Eroding Time | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_rewrite_equipment_causality` | Rewriting Equipment Causality | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_rewrite_wound_causality` | Rewriting Wound Causality | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `effect_xedra_time_freeze` | Frozen in Time | unsorted |  | proposed |
| Xedra_Evolved | `effect_xedra_time_loop` | Time Looped | unsorted |  | proposed |
| Xedra_Evolved | `elf-addled` | ælfadl | unsorted | 24 hours | proposed |
| Xedra_Evolved | `eyegleam` | Eye Gleam | unsorted |  | proposed |
| Xedra_Evolved | `eyegleam_craft_in_darkness` |  | unsorted |  | proposed |
| Xedra_Evolved | `faewild` | glamoured | unsorted | 30 m | proposed |
| Xedra_Evolved | `feed_from_recently` | Gave you blood | cooldown/timer (heuristic) | 100 d | proposed |
| Xedra_Evolved | `foxfire_imbibed` | Foxfire | unsorted |  | proposed |
| Xedra_Evolved | `goblin_fruit_carry_boost` | Lightened load | unsorted |  | proposed |
| Xedra_Evolved | `hallu` |  | unsorted | 6 h | proposed |
| Xedra_Evolved | `haste` | Hasted | spell/power buff (heuristic) | 2 minutes | proposed |
| Xedra_Evolved | `haste_vampire` | Blood Haste | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `haste_vampire_water_running` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `last_breath_mist_cooldown` | Recovering from the last breat | disease/healing (heuristic) |  | proposed |
| Xedra_Evolved | `lilit_prevent_death_cooldown` |  | cooldown/timer (heuristic) |  | proposed |
| Xedra_Evolved | `lilit_prevent_death_escape` |  | unsorted |  | proposed |
| Xedra_Evolved | `march_baron` | March Baron | unsorted |  | proposed |
| Xedra_Evolved | `mental_exhaustion` | Mental Exhaustion | unsorted |  | proposed |
| Xedra_Evolved | `minoan_orchid_effect` | Minoan Joy | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_airkin` | Sylph Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_alchemical_plantkin` | Arvore Stolen Power Mutation | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `mutagen_dollkin` | Homullus Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_earthkin` | Ierde Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_fair_folk_commoner_brownie` | Fair Folk Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_fair_folk_commoner_pooka` | Fair Folk Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_fair_folk_commoner_selkie` | Fair Folk Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_fair_folk_commoner_trow` | Fair Folk Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_fair_folk_noble` | Fair Folk Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_flamekin` | Salamander Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_lilin` | Lilin Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_plantkin` | Arvore Mutation | unsorted |  | proposed |
| Xedra_Evolved | `mutagen_waterkin` | Undine Mutation | unsorted |  | proposed |
| Xedra_Evolved | `natures_commune` | Commune with Nature | unsorted | 360 m | proposed |
| Xedra_Evolved | `night_sight` | Night Sight | unsorted |  | proposed |
| Xedra_Evolved | `ozmas_peace` | A desolation called Peace | unsorted | 30 m | proposed |
| Xedra_Evolved | `poisoned_blood` | Poisoned blood | unsorted |  | proposed |
| Xedra_Evolved | `poisoned_blood2` |  | unsorted | 86400 | proposed |
| Xedra_Evolved | `relative_physics` | Angled | unsorted |  | proposed |
| Xedra_Evolved | `spell_karma_arms_eff` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `spell_melee_damage` | Physical Instrument | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `spell_speed_eff` | Rush | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `spell_stamina_eff` | Circulatory | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `spell_unbreakable_eff` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `stalker_eyes_eff` |  | dialogue/quest (heuristic) |  | proposed |
| Xedra_Evolved | `telepathic_ignorance` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `telepathic_ignorance_self` |  | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `terrible_strength` | Terrible Strength | unsorted |  | proposed |
| Xedra_Evolved | `vamp_blood_weave` |  | unsorted |  | proposed |
| Xedra_Evolved | `vampire_attacked_vampire_or_renfield` | Broken Vampire's Truce | combat (heuristic) |  | proposed |
| Xedra_Evolved | `vampire_blind_the_sun` |  | combat (heuristic) |  | proposed |
| Xedra_Evolved | `vampire_need_living_blood` | Thirst for Living Blood | unsorted |  | proposed |
| Xedra_Evolved | `vampire_virus` | Wan | unsorted |  | proposed |
| Xedra_Evolved | `vampire_virus_ascendant` | Terminal Porphyria | unsorted |  | proposed |
| Xedra_Evolved | `vampire_virus_post_mortal` | Homo sapiens homovorus | unsorted |  | proposed |
| Xedra_Evolved | `visuals` | Hallucinating | unsorted |  | proposed |
| Xedra_Evolved | `wicked_quick_hands` | Wicked Quick Hands | unsorted |  | proposed |
| Xedra_Evolved | `wild_hunt_dazed` | Dazed | combat (heuristic) | 10 m | proposed |
| Xedra_Evolved | `withering` | Sallow | unsorted |  | proposed |
| Xedra_Evolved | `xaea_electric_emit` | Shocker | unsorted |  | proposed |
| Xedra_Evolved | `xe_hydrating_gout` | Hydrating Gout | unsorted |  | proposed |
| Xedra_Evolved | `xe_hydrating_gout_incubation` | Imminent Hydrating Gout | unsorted |  | proposed |
| Xedra_Evolved | `xe_int` | The Knowledge | unsorted |  | proposed |
| Xedra_Evolved | `xe_motion_vision` | Extra Senses | unsorted |  | proposed |
| Xedra_Evolved | `xe_sight_elec` | Sparks | unsorted |  | proposed |
| Xedra_Evolved | `xe_str` | Enormous power | spell/power buff (heuristic) |  | proposed |
| Xedra_Evolved | `xtr_str_aspirin` |  | unsorted | 4 m | proposed |
| aftershock_exoplanet | `afs_ai_defensive` | Defensive Stance | unsorted |  | proposed |
| aftershock_exoplanet | `afs_android_crawling` | Crawling | unsorted | 100 d | proposed |
| aftershock_exoplanet | `afs_badpoison` | Fatally Poisoned | unsorted |  | proposed |
| aftershock_exoplanet | `afs_combat_stims` | Combat Stimulants | combat (heuristic) |  | proposed |
| aftershock_exoplanet | `afs_cryosuit_warning` |  | spell/power buff (heuristic) |  | proposed |
| aftershock_exoplanet | `afs_cureall` |  | unsorted |  | proposed |
| aftershock_exoplanet | `afs_generic_speed_bonus` | Movement Optimization (1) | unsorted |  | proposed |
| aftershock_exoplanet | `afs_hack_done` |  | unsorted |  | proposed |
| aftershock_exoplanet | `afs_isohypsa_overwatch` | Isohypsa Overwatch | unsorted |  | proposed |
| aftershock_exoplanet | `afs_medigel_eff` | MediGel | unsorted | 4 d | proposed |
| aftershock_exoplanet | `afs_medigel_eff_trigger` |  | unsorted |  | proposed |
| aftershock_exoplanet | `afs_remove_stun_biological` |  | combat (heuristic) |  | proposed |
| aftershock_exoplanet | `afs_rocket_flight` | Rocket Flight | unsorted |  | proposed |
| aftershock_exoplanet | `afs_tried_to_bribe` | Asked to Bribe | dialogue/quest (heuristic) |  | proposed |
| aftershock_exoplanet | `afs_tried_to_buy_car` | Asked to buy car | dialogue/quest (heuristic) |  | proposed |
| aftershock_exoplanet | `afs_weapon_disabled` | Disabled weaponry | unsorted | 100 d | proposed |
| aftershock_exoplanet | `decreased_performance` | Decreased Performance | unsorted | 24 h | proposed |
| aftershock_exoplanet | `effect_afs_electrokin_hacking_interface` | Hacking Interface | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_electrokin_personal_battery` | Electron Overflow | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_electrokin_see_electricity` | Spark Sight | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_electrokin_zap_enemies` | Electrical Discharge | spell/power buff (heuristic) | 20 minutes | proposed |
| aftershock_exoplanet | `effect_afs_esper_headache` | Headache | unsorted | 24 hours | proposed |
| aftershock_exoplanet | `effect_afs_esper_health_penalty` |  | disease/healing (heuristic) | 30 seconds | proposed |
| aftershock_exoplanet | `effect_afs_esper_studying_power` |  | spell/power buff (heuristic) |  | proposed |
| aftershock_exoplanet | `effect_afs_esper_tincture_geist` | Enkindling Tincture | unsorted |  | proposed |
| aftershock_exoplanet | `effect_afs_esper_tincture_side_effects` |  | unsorted |  | proposed |
| aftershock_exoplanet | `effect_afs_esper_tincture_spark` | Enkindling Tincture | unsorted |  | proposed |
| aftershock_exoplanet | `effect_afs_esper_tincture_sybil` | Enkindling Tincture | unsorted |  | proposed |
| aftershock_exoplanet | `effect_afs_esper_tincture_whisper` | Enkindling Tincture | unsorted |  | proposed |
| aftershock_exoplanet | `effect_afs_precog_craft_bonus` | Intuitive Artistry | unsorted | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_precog_craft_bonus_blindness` |  | combat (heuristic) |  | proposed |
| aftershock_exoplanet | `effect_afs_precog_damage_foresee` | Forewarning | unsorted | 30 minutes | proposed |
| aftershock_exoplanet | `effect_afs_precog_danger_sense` | Premonition | unsorted | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_precog_dodge_bonus` | Prescient Dodge | combat (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_precog_melee_enhance` | Martial Trance | unsorted | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_precog_ranged_enhance` | Dead Aim | unsorted | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_psi_intense_concentration` | Intense Concentration | spell/power buff (heuristic) |  | proposed |
| aftershock_exoplanet | `effect_afs_telekinetic_momentum` | Altered Momentum | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_telepath_sense_minds` | Sensing Minds | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_telepathic_psi_armor` | Telepathic Shield | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_afs_telepathic_suggestion` | Mind Trick | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_robot_immobilized` | Immobilized | unsorted |  | proposed |
| aftershock_exoplanet | `effect_telepath_sense_minds` | Sensing Minds | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_telepathic_psi_armor` | Telepathic Shield | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `effect_telepathic_suggestion` | Mind Trick | spell/power buff (heuristic) | 7 days | proposed |
| aftershock_exoplanet | `foamcrete_slow` | Slowed | unsorted |  | proposed |
| aftershock_exoplanet | `migo_rad_away` |  | unsorted | 10800 | proposed |
| aftershock_exoplanet | `migo_rad_flush` |  | disease/healing (heuristic) | 10800 | proposed |
| aftershock_exoplanet | `mutagen_mastodon` | Mastodon Mutation | unsorted |  | proposed |
| aftershock_exoplanet | `mutagen_migo` | Mi-go Mutation | unsorted |  | proposed |
| aftershock_exoplanet | `post_healing_injection` | Haggard and drawn | disease/healing (heuristic) | 24 h | proposed |
| aftershock_exoplanet | `post_speed_injection` | Slowed Reactions | unsorted | 24 h | proposed |
| aftershock_exoplanet | `post_strength_injection` | Weakened and worn down | unsorted | 24 h | proposed |
| aftershock_exoplanet | `psi_stunned` | Stunned | combat (heuristic) |  | proposed |
| aftershock_exoplanet | `sadie_injection` | Sadie's injection | unsorted |  | proposed |
| aftershock_exoplanet | `smart_targeted` | Smart Targeted | unsorted | 30 seconds | proposed |
| aftershock_exoplanet | `synth_blood_perf` | Synthblood Comedown | unsorted | 24 h | proposed |
| aftershock_exoplanet | `synth_blood_permanent` | Synthblood | unsorted |  | proposed |
| aftershock_exoplanet | `u_met_cyrus` |  | dialogue/quest (heuristic) |  | proposed |
| aftershock_exoplanet | `u_met_millyficent` |  | dialogue/quest (heuristic) |  | proposed |
| aftershock_exoplanet | `u_met_prepnet_gardener` |  | dialogue/quest (heuristic) |  | proposed |
| aftershock_exoplanet | `u_met_sadie` |  | dialogue/quest (heuristic) |  | proposed |
| aftershock_exoplanet | `u_met_whately` |  | dialogue/quest (heuristic) |  | proposed |
| aftershock_exoplanet | `vahagan_fired_at` |  | unsorted | 1 seconds | proposed |
| classic_zombies | `effect_zombie_pile_on` | Piled On | unsorted |  | proposed |
| classic_zombies | `zombie_virus` | Zombie bite | unsorted |  | proposed |
| classic_zombies | `zombie_virus_scratch` |  | unsorted |  | proposed |
| deadly_bites | `antivirals` |  | unsorted | 86400 | proposed |
| deadly_bites | `zombie_virus` |  | unsorted |  | proposed |
| desert_region | `blind` | Blind | combat (heuristic) |  | proposed |
| desert_region | `dust_storm_blind` | Dust | combat (heuristic) | 10 m | proposed |
| desert_region | `dust_storm_dust` | Dust | unsorted | 10 m | proposed |
| hunvre | `oneirosis_effect` | 16 Hz | unsorted |  | proposed |
| hunvre | `suffocation` | Suffocating | unsorted |  | proposed |
