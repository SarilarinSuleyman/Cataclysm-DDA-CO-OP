# Fields, timed events, recurring EOCs and countdown items: clock audit

Part of `05_clock_classification_audit.md`. Source: upstream `5ade8a3`.

## 1. Field types (247)

- **Update after Q14 and Q15 (`07e`):**
  - Q14 #4 approved **action for tactical clouds and combat fields** (`07` §8). The 31 core rows grouped "tactical or combat field" below predate that decision and still read "proposed"; the decision governs.
  - The **75 mod field rows** were reviewed by hand (`07e` §2); each row now shows the manual result.

- **Mechanism, verified** (`field.cpp:111–125`, `map_field.cpp`):
  - Fire ages by `age += 1_turns` per `process_fields()` call, so it is per call.
  - Other fields with a `half_life` decay against a calendar `decay_time`, so they decay with world time automatically.
  - Spreading and intensity changes happen per call for all of them.
- **Consequence:** without changes, at 5 h/day a tear-gas or smoke cloud would **dissipate 4.8× faster** in real time but spread at action pace.

| src | id | name | half-life | phase | applies effects | group | clock | status | basis |
|---|---|---|---|---|---|---|---|---|---|
| core | `fd_LIXA_decompression` | decompressed space | 5 seconds | plasma | LIXA_decompressed | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_acid` | acid splatter | 2 minutes | liquid |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_acid_vent` | acid vent |  | liquid |  | permanent emitter | PROPOSED: action (emits per call) | proposed | not covered |
| core | `fd_air_conditioner_radiosphere` | warm air |  | gas |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_ammo_loot_zone` | ammo loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_armor_loot_zone` | armor loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_artifacts_loot_zone` | artifacts loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_auto_drink_zone` | auto drink zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_auto_eat_zone` | auto eat zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_basecamp_food_zone` | basecamp food zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_basecamp_storage_zone` | basecamp storage zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_bee_swarm` | a few bees | 10 minute | gas |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_bile` | bile splatter | 1 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_bile_adv` | thick bile splatter | 1 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_biolum` | glimmer | 6 turns | plasma |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_bionics_loot_zone` | bionics loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_black_incense` | dense caustic gas | 5 minutes | solid | black_incense_effect | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_blood` | blood splatter | 2 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_blood_footprint_e` |  |  |  |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_blood_footprint_n` | bloody footprint | 1 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_blood_footprint_s` |  |  |  |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_blood_footprint_w` |  |  |  |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_blood_insect` | bug blood splatter | 2 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_blood_invertebrate` | hemolymph splatter | 2 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_blood_veggy` | plant sap splatter | 2 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_blue_incense` | swirl of blue incense | 35 minutes | gas | invisibility | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_books_loot_zone` | books loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_chemical_loot_zone` | chemical loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_chop_trees_zone` | chop trees zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_churned_earth` | churned earth | 1 minute | solid |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_cigsmoke` | swirl of tobacco smoke | 35 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_clairvoyant` | clairvoyance | 1 seconds | solid |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_clothing_loot_zone` | clothing loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_cold_air1` | cold air 1 | 50 minutes | gas |  | heater or cooler air | PROPOSED: world for its temperature effect, action for spread | proposed | not covered |
| core | `fd_cold_air2` | cold air 2 | 50 minutes | gas |  | heater or cooler air | PROPOSED: world for its temperature effect, action for spread | proposed | not covered |
| core | `fd_cold_air3` | cold air 3 | 50 minutes | gas |  | heater or cooler air | PROPOSED: world for its temperature effect, action for spread | proposed | not covered |
| core | `fd_cold_air4` | cold air 4 | 50 minutes | gas |  | heater or cooler air | PROPOSED: world for its temperature effect, action for spread | proposed | not covered |
| core | `fd_congealed_light` | smear of congealed light | 10 seconds | liquid | LIXA_illuminated | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_construction_blueprint_zone` | construction blueprint z |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_construction_site` | Construction site |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_containers_loot_zone` | containers loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_corpses_loot_zone` | corpses loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_cracksmoke` | swirl of crack smoke | 225 turns | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_currency_loot_zone` | currency loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_custom_loot_zone` | custom loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_darkness` | darkness | 10 seconds |  |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_dazzling` | dazzling | 1 turns | plasma | blind | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_default_loot_zone` | default loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_direction` | Detected something | 1 seconds | gas |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_dirty_water` | dirty water splatter | 2 hours | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_disassembly_work_zone` | disassembly work zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_dissection_work_zone` | dissection work zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_drink_loot_zone` | drink loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_drugs_loot_zone` | drugs loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_dust` | dust |  | gas |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_electricity` | sparks | 4 turns | plasma |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_electricity_unlit` | sparks | 4 turns | plasma |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_extinguisher` | extinguisher mist | 10 seconds | gas | badpoison,poison | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_farm_plot_zone` | farm plot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_fatigue` | odd ripple |  |  |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_filthy_armor_loot_zone` | filthy armor loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_filthy_clothing_loot_zone` | filthy clothing loot zon |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_fire` | small fire | 30 minutes | plasma |  | fire | action in active areas; world catch-up in unloaded areas | approved | Q10 #2 fire |
| core | `fd_fire_FAKE` | glittering embers | 1 seconds | plasma |  | fire | action in active areas; world catch-up in unloaded areas | approved | Q10 #2 fire |
| core | `fd_fire_vent` | fire vent |  | gas |  | permanent emitter | PROPOSED: action (emits per call) | proposed | not covered |
| core | `fd_firewood_source_zone` | firewood source zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_fishing_spot_zone` | fishing spot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_flame_burst` | fire |  | gas |  | fire | action in active areas; world catch-up in unloaded areas | approved | Q10 #2 fire |
| core | `fd_fog` | mist | 7 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_food_loot_zone` | food loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_fuel_loot_zone` | fuel loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_fungal_haze` | hazy cloud | 4 minutes | gas |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_fungal_splinters` | fungal debris | 6 hours | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_fungicidal_gas` | fungicidal mist | 30 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_gas_vent` | gas vent |  | gas |  | permanent emitter | PROPOSED: action (emits per call) | proposed | not covered |
| core | `fd_gibs_flesh` | scraps of flesh | 2 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_gibs_insect` | shards of chitin | 2 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_gibs_invertebrate` | gooey scraps | 2 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_gibs_veggy` | shredded leaves and twig | 2 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_green_incense` | swirl of green incense | 35 minutes | gas | green_incense_effect | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_guns_loot_zone` | guns loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_hallucinogenic_spores` | hallucinogenic cloud | 15 minutes | gas | hallucinogenic_acid_heavy,hallucinogenic | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_hot_air1` | hot air 1 | 50 minutes | gas |  | heater or cooler air | PROPOSED: world for its temperature effect, action for spread | proposed | not covered |
| core | `fd_hot_air2` | hot air 2 | 50 minutes | gas |  | heater or cooler air | PROPOSED: world for its temperature effect, action for spread | proposed | not covered |
| core | `fd_hot_air3` | hot air 3 | 50 minutes | gas |  | heater or cooler air | PROPOSED: world for its temperature effect, action for spread | proposed | not covered |
| core | `fd_hot_air4` | hot air 4 | 50 minutes | gas |  | heater or cooler air | PROPOSED: world for its temperature effect, action for spread | proposed | not covered |
| core | `fd_hot_air_sauna` | hot air sauna | 5 minutes | gas |  | heater or cooler air | PROPOSED: world for its temperature effect, action for spread | proposed | not covered |
| core | `fd_ignore_favorites_loot_zone` | ignore favorites loot zo |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_ignore_loot_zone` | ignore loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_incendiary` | smoke | 50 minutes | gas |  | fire | action in active areas; world catch-up in unloaded areas | approved | Q10 #2 fire |
| core | `fd_incense` | swirl of incense | 35 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_insecticidal_gas` | insecticidal mist | 30 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_item_group_loot_zone` | item group loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_keys_loot_zone` | keys loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_labyrinth_fog` | swirling mist | 5 seconds | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_labyrinth_fog_perm` | swirling mist |  |  |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_laser` | faint glimmer | 1 turns | plasma |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_last_known` | last known position |  |  |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_magazines_loot_zone` | magazines loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_manuals_loot_zone` | manuals loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_maps_loot_zone` | maps loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_martial_arts_manuals_loot_zone` | martial arts manuals loo |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_meadow_portal` | swirling portal |  |  |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_mechanical_fluid` | mechanical fluid splatte | 10 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_methsmoke` | swirl of meth smoke | 275 turns | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_migo_atmosphere` | foul-smelling air | 10 minutes | gas | migo_atmosphere | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_mine_terrain_zone` | mine terrain zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_mods_loot_zone` | mods loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_mop_tile_zone` | mop tile zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_mutagens_loot_zone` | mutagens loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_nauseating_smell` | nauseating stench | 30 seconds | gas | nauseating_smell | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_nm_monster_gas_1` | glowing gas spores | 15 minutes | gas | glowing_gas_cover | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_nm_monster_gas_2` | glowing gas | 15 minutes | gas | glowing_gas | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_no_auto_pickup_zone` | no auto pickup zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_no_npc_pickup_zone` | no NPC pickup zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_npc_ignore_sounds_zone` | npc_ignore_sounds zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_npc_investigation_area_zone` | NPC investigation area z |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_npc_no_go_zone` | NPC no-go zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_npc_retreat_zone` | NPC retreat zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_nuke_gas` | hazy cloud | 100 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_other_loot_zone` | other loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_perishable_drink_loot_zone` | perishable drink loot zo |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_perishable_food_loot_zone` | perishable food loot zon |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_plasma` | faint plasma | 2 turns | plasma |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_pollen_triffid` | hazy cloud | 10 minutes | gas | tpollen | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_portal_cracked_mirror` | cracked mirror |  |  |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_purple_incense` | swirl of purple incense | 35 minutes | gas | purple_incense_effect | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_push_items` | push items |  |  |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_red_incense` | swirl of red incense | 35 minutes | gas | red_incense_effect | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_relax_gas` | hazy cloud | 50 minutes | gas | relax_gas | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_rubble` | legacy rubble | 1 turns | solid |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_sap` | sap splatter | 2 minutes | liquid | sap | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_scarlet_atmosphere` | scarlet atmosphere |  | gas | effect_scarlet_atmopshere | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_scarlet_fog` | scarlet fog | 10 minutes | gas | scarlet_storm_lungs | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_scarlet_sea_gas` | scarlet haze | 1 minutes | gas | effect_scarlet_atmopshere | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_scarlet_sea_wave` | breaking ripple | 1 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_scarlet_storm_lightning` | scarlet twinkle | 1 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_seeds_loot_zone` | seeds loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_shadow` | shadow | 10 seconds |  |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_shock_vent` | shock vent |  | plasma |  | permanent emitter | PROPOSED: action (emits per call) | proposed | not covered |
| core | `fd_slime` | slime trail | 1 days | liquid |  | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_sludge` | thin sludge trail | 30 minutes | liquid | sludged | gore and liquid residue | PROPOSED: world (cleanup over days) | proposed | not covered; decay is already calendar-based |
| core | `fd_smoke` | thin smoke | 2 minutes | gas | smoke_eyes,smoke_lungs | fire by-product | PROPOSED: action (follows fire) | proposed | smoke is not named in Q10 #2 |
| core | `fd_smoke_vent` | smoke vent |  | gas |  | permanent emitter | PROPOSED: action (emits per call) | proposed | not covered |
| core | `fd_spare_parts_loot_zone` | spare parts loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_splinters` | wood debris |  | gas |  | no half-life | PROPOSED: neutral; verify behaviour | proposed | not covered |
| core | `fd_spores` | spore dust | 6 hours | gas | spores | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_spotlight` | spotlight | 1 turns |  |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_start_point_zone` | start point zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_strip_corpses_loot_zone` | strip_corpses loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_swamp_gas` | swamp gas | 15 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_tear_gas` | hazy cloud | 5 minutes | gas | teargas | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_tindalos_gas` | swirl of fog | 35 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_tindalos_rift` | angular ripple | 10 seconds | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_tool_magazines_loot_zone` | tool_magazines loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_tools_loot_zone` | tools loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_toxic_gas` | hazy cloud | 10 minutes | gas | badpoison,poison | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_traps_loot_zone` | traps loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_twisting_mass_dust` | magenta sparkles | 10 seconds | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_unload_everything_loot_zone` | unload everything loot z |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_unsorted_loot_zone` | unsorted loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_vehicle_deconstruct_zone` | vehicle deconstruct zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_vehicle_parts_loot_zone` | vehicle parts loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_vehicle_patrol_zone` | vehicle patrol zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_vehicle_repair_zone` | vehicle repair zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_void_web` | starlit webs |  | solid | webbed | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_weapons_loot_zone` | weapons loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_web` | cobwebs |  | solid | webbed | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_web_nostick` | thin cobwebs |  | solid |  | tactical or combat field | PROPOSED: action | proposed | not covered (not fire); applies combat effects or is a weapon or ability effect |
| core | `fd_weedsmoke` | swirl of pot smoke | 325 turns | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| core | `fd_wood_loot_zone` | wood loot zone |  |  |  | zone marker | neutral (no half-life, no processing over time) | verified | data: no `half_life` |
| core | `fd_yellow_incense` | swirl of yellow incense | 35 minutes | gas |  | ambient, story or mod field | PROPOSED: review | proposed | not covered |
| Isolation-Protocol | `fd_crawling_darkness` | darkness | 5 minutes |  |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_alkahest` | alkahest splatter | 8 h | liquid | alkahest | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_cold_energy` | Ice haze | 3 seconds | gas | ice_energy | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_dazzling_thaumic` | dazzling | 1 turns | plasma | blind | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_eshaper_dust` | dust | 20 seconds | gas |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_fog_permanent` |  | 999999999 minutes |  |  | mod field | neutral (permanent) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Magiclysm | `fd_fright` | dreadful presence | 2 minutes | gas | eff_frightful_presence | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_kelvinist_cold` | chill air | 30 minutes | gas |  | mod field | as above | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Magiclysm | `fd_kelvinist_warmth` | heated air | 30 minutes | gas |  | mod field | action for spread and decay; world for the temperature effect | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Magiclysm | `fd_mana_overload` | shimmering air | 10 seconds | gas | effect_mana_overload | mod field | action for the field | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_nullifying_field` | emptiness | 10 seconds | gas | effect_disjunction | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_obscuring_fog` | thick fog | 7 minutes | gas |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_rad_mage_aura` | hazy cloud | 100 minutes | gas |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Magiclysm | `fd_safe_shoppers` | hair on your neck | 30 minutes | gas | safe_shoppers | mod field | action | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Magiclysm | `fd_vault_atmosphere` | crisp air | 10 minutes | gas | vault_atmosphere | mod field | action (in active areas) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_cold_air_nether_chill` | chill air | 50 minutes | gas |  | mod field | as above | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_cold_air_nether_deep` | chill air | 50 minutes | gas |  | mod field | action for spread and decay; world for the temperature effect | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_darkness` | darkness | 5 minutes |  |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| MindOverMatter | `fd_neutralizing_field` | droning hum | 1 minutes | gas | effect_psi_null,effect_psi_turn_off_powe | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| MindOverMatter | `fd_nullifying_field` | droning hum | 1 minutes | gas | effect_psi_null | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| MindOverMatter | `fd_photokin_light_1` | glimmer | 5 minutes | plasma |  | mod field | action (light in use; proposed) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_photokin_light_2` | glimmer | 15 minutes | plasma |  | mod field | action (proposed) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_photokin_light_3` | glimmer | 30 minutes | plasma |  | mod field | action (proposed) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_pyrokinetic_aura` | burning air | 1 seconds | gas | effect_pyrokinetic_aura_damage | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| MindOverMatter | `fd_pyrokinetic_heat` | overheated air | 20 minutes | gas |  | mod field | as above | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_pyrokinetic_summon_heat_1` | heated air | 20 minutes | gas |  | mod field | action for spread and decay; world for the temperature effect | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_pyrokinetic_summon_heat_2` | heated air | 20 minutes | gas |  | mod field | as above | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_pyrokinetic_summon_heat_3` | heated air | 20 minutes | gas |  | mod field | as above | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_pyrokinetic_summon_heat_4` | heated air | 20 minutes | gas |  | mod field | as above | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_pyrokinetic_warmth` | heated air | 1 minutes | gas |  | mod field | as above | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| MindOverMatter | `fd_radiation_aura` | glow | 2 seconds |  |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| MindOverMatter | `fd_tear_in_reality_temporary` | lingering distortion | 10 minutes |  |  | mod field | action | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| My_Sweet_Cataclysm | `fd_gum_web` | flimsy gum webs |  | solid | gummed | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| TEST_DATA | `fd_bash_bothfield` |  |  |  |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `fd_bash_destroyfield` |  |  |  |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `fd_bash_hitfield` |  |  |  |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `fd_bash_nofield` | 1 |  |  |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `fd_marker1` | 1 |  |  |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `fd_marker2` | 1 |  |  |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `fd_short_halflife` | sparks | 1 turns | plasma |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `fd_test` | rashification | 2 minutes | gas | test_rash | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `fd_test_green_glow` | green glow | 30 minutes | plasma |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `test_fd_migration_new_id` | migrated |  |  |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| TEST_DATA | `test_field` | test field |  |  |  | mod field | n/a (test fixture) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §2 |
| Xedra_Evolved | `fd_acidic_mist` | greenish mist | 7 minutes | gas | acidic_mist | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Xedra_Evolved | `fd_autumn_lost_fog` | obscuring fog | 12 minutes |  | blind,deaf | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Xedra_Evolved | `fd_blood_karma` | karma splatter | 2 days | liquid |  | mod field | world (cleanup over days) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Xedra_Evolved | `fd_dream_wound_shadow` | oily sheen |  |  |  | mod field | neutral (no half-life) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Xedra_Evolved | `fd_emerald_poppy_pollen` | pollen cloud | 30 minutes | gas | ozmas_peace | mod field | action (in active areas) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Xedra_Evolved | `fd_frozen_time` | frozen time | 1 seconds |  |  | mod field | UNRESOLVED | REVIEWED BY HAND (07e §2): UNRESOLVED | see `07e` §2 |
| Xedra_Evolved | `fd_frozen_time_permanent` | stable frozen time |  |  |  | mod field | UNRESOLVED (permanent field) | REVIEWED BY HAND (07e §2): UNRESOLVED | see `07e` §2 |
| Xedra_Evolved | `fd_kreck_death_debris` | starry fragments |  | gas |  | mod field | neutral (no half-life) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Xedra_Evolved | `fd_mirrored` | rainbow glimmer |  |  |  | mod field | neutral (no half-life) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Xedra_Evolved | `fd_obscuring_fog` | thick fog | 7 minutes |  |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Xedra_Evolved | `fd_pollen_arvore_weaken` | pollen cloud | 10 minutes | gas | effect_pollen_arvore_weaken | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Xedra_Evolved | `fd_powder_of_revelation` | floating powder | 30 seconds | gas | effect_xe_reveal_invisibility | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Xedra_Evolved | `fd_salamander_heat` | heated air | 20 minutes | gas |  | mod field | action for spread and decay; world for the temperature effect | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Xedra_Evolved | `fd_shoggoth_dissolution` | spilled protoplasm | 1 days | liquid |  | mod field | world (cleanup over days) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Xedra_Evolved | `fd_sylph_solid_fog` | solid fog | 999999999999 | gas |  | mod field | neutral (permanent) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| Xedra_Evolved | `fd_winter_magic_ice` | thin ice | 15 minutes |  | downed | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| Xedra_Evolved | `fd_xedra_dreamer_accelerated_time` | accelerated time | 2 seconds |  | effect_xedra_dreamer_accelerated_time | mod field | UNRESOLVED | REVIEWED BY HAND (07e §2): UNRESOLVED | see `07e` §2 |
| aftershock_exoplanet | `afs_heat_drain_field` | cold air | 15 seconds | gas |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| aftershock_exoplanet | `fd_clairvoyant` | clairvoyance | 1 seconds | solid |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| aftershock_exoplanet | `fd_deco_mist` | mist | 5 seconds | gas |  | mod field | action (ambient, in active areas) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| aftershock_exoplanet | `fd_deco_mist_e` | mist | 5 seconds | gas |  | mod field | action (ambient) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| aftershock_exoplanet | `fd_elect_anomaly` | electrical anomaly | 20 turns | plasma |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| aftershock_exoplanet | `fd_foamcrete` | foamcrete |  | solid |  | mod field | neutral (no half-life) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| aftershock_exoplanet | `fd_hot_airAC` | air conditioner |  | gas |  | mod field | neutral (no half-life); temperature effect world | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| aftershock_exoplanet | `fd_hot_airAC_temporary` | air conditioner | 120 seconds | gas |  | mod field | action for spread and decay; world for the temperature effect | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |
| aftershock_exoplanet | `fd_migo_atmosphere` | foul-smelling air | 10 minutes | gas | migo_atmosphere | mod field | action (decay and spread); emitter per call | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| aftershock_exoplanet | `fd_rad_glimmer` | radiative glimmer | 1 turns | plasma |  | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| aftershock_exoplanet | `fd_toxic_dust` | toxic dust | 5 seconds | solid | poison | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| aftershock_exoplanet | `fd_toxic_foam` | toxic foam | 1 hours | solid | afs_badpoison,poison | mod field | action | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| desert_region | `fd_dust_storm` | gust of dust | 20 seconds | gas | dust_storm_blind,dust_storm_dust | mod field | action for the field; storm presence follows the weather EOC | REVIEWED BY HAND (07e §2): APPROVED category (Q14 #4 tactical fields), mapping reviewed by hand | see `07e` §2 |
| other | `fd_null` | nothing |  |  |  | mod field | neutral (sentinel) | REVIEWED BY HAND (07e §2): MANUALLY REVIEWED PROPOSAL | see `07e` §2 |

## 2. Timed events (`timed_event_manager`, 20 types)

- **Mechanism, verified** (`timed_event.cpp:399–407`): an event fires when `when <= calendar::turn`, and `per_turn()` runs once per call.
- **Every timed event is calendar-based**, so it speeds up with world time unless moved.
- `when` is set as `calendar::turn + delay` at the scheduling site.

| Event | Scheduled from (verified) | Delay | Kind | Clock | Note |
|---|---|---|---|---|---|
| `NONE` | — | — | n/a | n/a | placeholder |
| `HELP` | spell effect `help` (`magic_spell_effect.cpp:1316`) | spell duration | tactical | PROPOSED: action | spell-triggered; not a combat spell by name |
| `WANTED` | alarm or police response (savegame load path; scheduled by alarm handling) | short | tactical | PROPOSED: action | response to a player action |
| `ROBOT_ATTACK` | `monattack.cpp`: +15–30 turns after a monster attack | 15–30 s | tactical | **action (approved, Q10 #10)** | tactical combat countdown |
| `SPAWN_WYRMS` | `iexamine.cpp` (pedestal) | short | tactical | PROPOSED: action | location event |
| `AMIGARA` | `computer_session.cpp`: +10 s / +30 s | 10–30 s | tactical | PROPOSED: action | location or story; short delay |
| `AMIGARA_WHISPERS` | `computer_session.cpp`: +5 min | 5 min | story | PROPOSED: world? (5 game minutes) | borderline |
| `ROOTS_DIE` | spell effect `roots_die` | spell duration | tactical | PROPOSED: action | spell-triggered |
| `TEMPLE_OPEN` | `iexamine.cpp`: +10 s | 10 s | tactical | PROPOSED: action | location event |
| `TEMPLE_FLOOD` | `trapfunc.cpp` +3 turns; re-queued +2–3 turns (`timed_event.cpp:283`) | 2–3 s | tactical | PROPOSED: action | a trap: tactical |
| `TEMPLE_SPAWN` | `iexamine.cpp`: +3 turns | 3 s | tactical | PROPOSED: action | location event |
| `DIM` | spell effect `dim`; dims the sky for 50 turns (`game.cpp:3648`) | 50 s | tactical | PROPOSED: action | changes light; short |
| `ARTIFACT_LIGHT` | spell effect `artifact_light` | spell duration | tactical | PROPOSED: action | artifact |
| `DSA_ALRP_SUMMON` | spell table / savegame | short | tactical | PROPOSED: action | summon |
| `CUSTOM_LIGHT_LEVEL` | dialogue/EOC (`npctalk.cpp`), delay from content | content-defined | depends on delay | PROPOSED: by delay (≤ 1 game min action, else world) | per-use review |
| `TRANSFORM_RADIUS` | dialogue/EOC (`npctalk.cpp`) | content-defined | depends | PROPOSED: by delay | per-use review |
| `UPDATE_MAPGEN` | dialogue/EOC (`npctalk.cpp`) | content-defined, often hours or days | story | PROPOSED: world | used for camp or story map changes |
| `REVERT_SUBMAP` | dialogue/EOC (`npctalk.cpp`) | content-defined | story | PROPOSED: world | per-use review |
| `OVERRIDE_PLACE` | dialogue/EOC (`npctalk.cpp`) | content-defined | story | PROPOSED: world | per-use review |
| `EXPLOSION` | `iexamine_actors.cpp:401` (timed explosive furniture) | short | tactical | **action (approved, Q10 #10)** | tactical countdown |

## 3. Effect-on-condition (EOC) scheduling

- **Recurring EOCs:** 484 in total, 136 in core. Recurrence is calendar-scheduled, so they follow world time automatically.
- **Delayed EOCs** (`queue_eocs` / `run_eocs` with `time_in_future`): 1,024 uses, 178 in core. They are calendar-scheduled too, and **many are tactical** (follow-up hits, spell after-effects, short delays). Each needs a per-use review; that is not done here.
- The rows below are grouped by the **shortest recurrence period** (a heuristic). **Every row is proposed.**

| Scope | Recurrence group | Count |
|---|---|---|
| core | 1–60 min | 41 |
| core | computed | 11 |
| core | ≤ 1 min (polling or tactical) | 39 |
| core | ≥ 1 h (long-term) | 45 |
| mods | 1–60 min | 49 |
| mods | computed | 149 |
| mods | ≤ 1 min (polling or tactical) | 75 |
| mods | ≥ 1 h (long-term) | 75 |

| src | id | recurrence | group | clock | file |
|---|---|---|---|---|---|
| core | `EOC_BANDIT_ASSASSIN` | ["60 days", "100 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/npc_eocs/generic_npc_eocs.json |
| core | `EOC_BANDIT_ASSASSIN_2` | ["60 days", "100 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/npc_eocs/generic_npc_eocs.json |
| core | `EOC_BANDIT_ASSASSIN_3` | ["60 days", "100 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/npc_eocs/generic_npc_eocs.json |
| core | `EOC_BARRY_CHECK_IF_HOME` | 100 | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/npc_eocs/isherwood_barry_rescue_eo |
| core | `EOC_DAILY_BALTHAZAR_POWER` | 1d | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/npc_eocs/balthazar_fac_eocs.json |
| core | `EOC_DERMATIK_BIRTH_INIT` | ["3 minutes", "10 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/effects_eocs.json |
| core | `EOC_EXODII_FM_UPDATES_RECURRANCE` | 24 hours | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/npc_eocs/ref_center_exodii_updater |
| core | `EOC_FACTION_SUCCESSION_CHECK` | ["5 minutes", "20 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/npcs/missiondef.json |
| core | `EOC_FUNGUS_EFFECT_HAPPY` | [{"math": ["3600 + u_effect_intensity('f | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/effects_eocs.json |
| core | `EOC_FUNGUS_EFFECT_SAD` | [{"math": ["7200 - u_effect_intensity('f | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/effects_eocs.json |
| core | `EOC_FUNGUS_MAX_EFFECTS` | [{"math": ["7200 - u_effect_intensity('f | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/effects_eocs.json |
| core | `EOC_FUNGUS_MEDIUM_EFFECTS` | [{"math": ["7200 - u_effect_intensity('f | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/effects_eocs.json |
| core | `EOC_FUNGUS_MINOR_EFFECTS` | [{"math": ["3600 - u_effect_intensity('f | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/effects_eocs.json |
| core | `EOC_FUNGUS_STRONG_EFFECTS` | [{"math": ["7200 - u_effect_intensity('f | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/effects_eocs.json |
| core | `EOC_FUNGUS_WORSEN` | ["8 hours", "12 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/effects_eocs.json |
| core | `EOC_LIEUTENANT_ACTIVATE_SHADOW` | 1 second | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/monsters/singularities.json |
| core | `EOC_LIEUTENANT_SHADOW_CHECK_POS` | 1 second | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/monsters/singularities.json |
| core | `EOC_LIEUTENANT_SHADOW_WITHDRAWS_FOR_NOW` | 1 second | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/monsters/singularities.json |
| core | `EOC_LIEUTENANT_SPAWN_SHADOW` | ["15 minutes", "9 hours"] | 1–60 min | PROPOSED: world unless tactical | json/monsters/singularities.json |
| core | `EOC_MEDICAL_MUTATIONS_CLEANING_WOUNDS` | ["30 seconds", "3 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/mutation_eocs/wound_cleansing_eocs |
| core | `EOC_MOVE_PORTAL_STORM` | ["45 seconds", "90 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `EOC_OLD_GUARD_ASSASSIN` | ["60 days", "100 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/npc_eocs/generic_npc_eocs.json |
| core | `EOC_PORTAL_DEPENDENT_EFFECTS_ACCEPTANCE` | ["5 minutes", "15 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/nether_eocs/portal_dependent_effec |
| core | `EOC_PORTAL_DEPENDENT_EFFECTS_REJECTION` | ["15 minutes", "100 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/nether_eocs/portal_dependent_effec |
| core | `EOC_PORTAL_EARLY_MESSAGES` | ["1 minutes", "30 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `EOC_PORTAL_EFFECTS_ACTIVE` | ["20 seconds", "50 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `EOC_PORTAL_EFFECTS_CENTER` | ["45 seconds", "1 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `EOC_PORTAL_EFFECTS_IRE` | ["5 seconds", "20 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `EOC_PORTAL_EFFECTS_PASSIVE` | ["20 seconds", "55 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `EOC_PORTAL_STORM_CHECK` | ["1 seconds", "5 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `EOC_PORTAL_STORM_WARN_OR_CAUSE_RECURRING` | [{"global_val": "ps_min_woc", "default": | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `EOC_PS_REWARD_GOOD_EFFECTS_IN_STORMS_GIVE_EFFECT` | ["5 minutes", "15 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/nether_eocs/portal_dependent_effec |
| core | `EOC_RANDOM_HALLUCINATIONS` | ["1 hours", "3 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/misc_effect_on_condition.json |
| core | `EOC_RECLAIMER_WITHDRAWS_FOR_NOW` | 1 second | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/monsters/singularities.json |
| core | `EOC_REFUGEE_CENTER_NPC_MOVEMENT` | 1 hours | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/npc_eocs/generic_npc_eocs.json |
| core | `EOC_REGEN_MUTATIONS_CLEANING_WOUNDS` | ["15 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/wound_cleansing_eocs |
| core | `EOC_REGEN_MUTATIONS_STOP_BLEEDING` | ["5 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/wound_cleansing_eocs |
| core | `EOC_ROBOFAC_HQ_UPDATE_RECURRENCE` | 12 hours | ≥ 1 h (long-term) | PROPOSED: world | json/mapgen/robofaq_locs/EOC_robofac_hq_updater.json |
| core | `EOC_ROBOFAC_SCIENTIST_GARAGE_ADVANCE_EXODII_CBM_KNOWLEDGE` | 48 hours | ≥ 1 h (long-term) | PROPOSED: world | json/npcs/robofac/robofac_ancilla_npcs/NC_ROBOFAC_SCIENTIST_ |
| core | `EOC_RandEnc_RC_JohnBailey_add` | 3200 | 1–60 min | PROPOSED: world unless tactical | json/encounters/randenc_refugee_center.json |
| core | `EOC_RandEnc_RC_JohnBailey_remove` | 200 | 1–60 min | PROPOSED: world unless tactical | json/encounters/randenc_refugee_center.json |
| core | `EOC_RandEnc_RC_Shoppers_add` | 3000 | 1–60 min | PROPOSED: world unless tactical | json/encounters/randenc_refugee_center.json |
| core | `EOC_RandEnc_RC_Shoppers_remove` | 200 | 1–60 min | PROPOSED: world unless tactical | json/encounters/randenc_refugee_center.json |
| core | `EOC_RandEnc_Roadstop_add` | 1800 | 1–60 min | PROPOSED: world unless tactical | json/encounters/randenc_caravans.json |
| core | `EOC_RandEnc_Roadstop_camper_add` | 1800 | 1–60 min | PROPOSED: world unless tactical | json/encounters/randec_independent_travelers.json |
| core | `EOC_RandEnc_Roadstop_refugee_add` | 1800 | 1–60 min | PROPOSED: world unless tactical | json/encounters/randenc_caravans.json |
| core | `EOC_RandEnc_remove` | 200 | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/generalized_eocs.json |
| core | `EOC_SCARLET_STORM` | 8 hours | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/nether_eocs/scarlet_storm_effect_o |
| core | `EOC_SCARLET_STORM_FOG_GENERARATOR` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/scarlet_storm_effect_o |
| core | `EOC_SCARLET_STORM_FOG_GENERARATOR_2` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/scarlet_storm_effect_o |
| core | `EOC_SCARLET_STORM_WARNING` | 60 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/scarlet_storm_effect_o |
| core | `EOC_SINGULARITY_RECLAIMER_LOWER_KILL_AMOUNT` | ["50 seconds", "70 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/monsters/singularities.json |
| core | `EOC_SINGULARITY_RECLAIMER_RESET_SPAWN` | ["20 hours", "28 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/monsters/singularities.json |
| core | `EOC_SPORE_TO_FUNGUS_EFFECT` | ["10 minutes", "20 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/effects_eocs.json |
| core | `EOC_asocial1_bonus` | ["10 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `EOC_asocial2_bonus` | ["10 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `EOC_asocial2_penalty` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `EOC_beard_growth_tracking` | {"math": ["time('14 d')"]} | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/npc_eocs/appearance_eocs.json |
| core | `EOC_discover_zomborg` | 8 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/misc_effect_on_condition.json |
| core | `EOC_godco_hate_u_mutant` | [20, 40] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/npc_eocs/godco_npc_eocs.json |
| core | `EOC_hair_growth_tracking` | {"math": ["time('20 d')"]} | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/npc_eocs/appearance_eocs.json |
| core | `EOC_ink_gland_recharge_timer` | ["18 minutes", "22 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `EOC_nether_glass_event` | 10 seconds | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/nether_glass_effect_on |
| core | `EOC_reroll_bar_mercs` | 12 hours | ≥ 1 h (long-term) | PROPOSED: world | json/mapgen/robofaq_locs/ancillia_bar_updater.json |
| core | `EOC_scenario_eldritch_ire` | ["6 hours", "12 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/scenario_specific_eocs.json |
| core | `EOC_social1_bonus` | ["10 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `EOC_social2_bonus` | ["10 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `EOC_social2_penalty` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `EOC_social_reset_drugs` | ["1 seconds", "1 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `EOC_social_reset_sleep` | ["30 minutes", "45 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `MAKAYLA_MUTATOR_portal_storm` | 15 minutes | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `PAINREC1_EOC` | 1 m | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/mutations/mutations.json |
| core | `PAINREC2_EOC` | 1 m | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/mutations/mutations.json |
| core | `PAINREC3_EOC` | 1 m | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/mutations/mutations.json |
| core | `ambient_lab_subway` | ["1 hours", "2 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/misc_effect_on_condition.json |
| core | `ambient_sewer` | ["1 hours", "2 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/misc_effect_on_condition.json |
| core | `ambient_subway` | ["1 hours", "2 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/misc_effect_on_condition.json |
| core | `bad_food_mood_debuff` | ["1 hours", "2 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/effects_eocs.json |
| core | `bio_drain` | ["30 minutes", "1 hours 30 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/bionic_eocs.json |
| core | `bio_glowy` | ["25 minutes", "1 hours 15 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/bionic_eocs.json |
| core | `bio_itchy` | ["25 minutes", "1 hours 15 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/bionic_eocs.json |
| core | `bio_leaky` | ["3 minutes", "9 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/bionic_eocs.json |
| core | `bio_noise` | ["30 minutes", "1 hours 30 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/bionic_eocs.json |
| core | `bio_shakes` | ["1 hours", "3 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/bionic_eocs.json |
| core | `bio_sleepy` | ["25 minutes", "1 hours 15 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/bionic_eocs.json |
| core | `bio_spasm` | ["2 hours 30 minutes", "7 hours 30 minut | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/bionic_eocs.json |
| core | `bio_trip` | ["25 minutes", "1 hours 15 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/bionic_eocs.json |
| core | `changing_initiate_check` | ["30 m", "45 m"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/mutation_eocs/changing_eocs.json |
| core | `changing_mutate` | ["1 h", "6 h"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/changing_eocs.json |
| core | `chitin2_molt_timer1` | ["24 days", "42 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `chitin2_molt_timer2` | ["1 days", "2 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `chitin2_molt_timer4` | ["8 hours", "12 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `chitin2_molt_timer_3` | ["1 hours", "3 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `chitin3_molt_timer1` | ["24 days", "42 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `chitin3_molt_timer2` | ["1 days", "2 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `chitin3_molt_timer3` | ["1 hours", "3 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `chitin3_molt_timer4` | ["8 hours", "12 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `chitin_carapace_molt_timer3` | ["1 hours", "3 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `chitin_carapace_molt_timer4` | ["8 hours", "12 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `eoc_asocial_dissatisfied` | ["1 minutes", "5 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/effects_eocs.json |
| core | `eoc_asocial_satisfied` | ["1 minutes", "5 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/effects_eocs.json |
| core | `eoc_conjunctivitis_sting` | ["45 minutes", "120 minutes"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/effects_eocs.json |
| core | `eoc_social_dissatisfied` | ["1 minutes", "5 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/effects_eocs.json |
| core | `eoc_social_satisfied` | ["1 minutes", "5 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/effects_eocs.json |
| core | `godco_change_trader` | 100 | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/npc_eocs/godco_npc_eocs.json |
| core | `godco_place_trader` | 100 | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/npc_eocs/godco_npc_eocs.json |
| core | `hallucinate_effect` | ["2 hours", "6 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/npc_eocs/hallucination_eocs.json |
| core | `hay_fever_spring_fall` | ["6 hours", "4 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `hay_fever_summer` | ["8 hours", "8 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `isherwood_mission_large_damage_retreat` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/npc_eocs/isherwood_barry_rescue_eo |
| core | `lightning` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/weather_eocs.json |
| core | `mut_eyestalk` | ["2 hours 15 minutes", "10 hours 15 minu | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `rashy_skin` | ["2 hour", "24 hours"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `record_portal_storm_data` | 5 minutes | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/nether_eocs/portal_storm_effect_on |
| core | `regrow_timer_lupine` | ["5 days", "15 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `regrow_timer_ursine` | ["5 days", "15 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `robofac_surveillance` | ["1 days", "7 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/misc_effect_on_condition.json |
| core | `scarlet_gust_1` | 6 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/scarlet_storm_effect_o |
| core | `scarlet_gust_2` | 12 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/scarlet_storm_effect_o |
| core | `scarlet_gust_3` | 18 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/scarlet_storm_effect_o |
| core | `scarlet_lightning` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/scarlet_storm_effect_o |
| core | `scarlet_thunder` | 60 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/scarlet_storm_effect_o |
| core | `scenario_trapped_in_labyrinth_recurring` | 12 hours | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/scenario_specific_eocs.json |
| core | `seasonal_affective_fall` | ["5 days", "20 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `seasonal_affective_winter` | ["3 days", "12 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `sewer_morale_debuff` | ["20 minutes", "1 hour"] | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/misc_effect_on_condition.json |
| core | `shed_summer_timer_lupine` | ["1 days", "7 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `shed_summer_timer_ursine` | ["1 days", "7 days"] | ≥ 1 h (long-term) | PROPOSED: world | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `sneeze` | ["45 seconds", "30 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/mutation_eocs/mutation_effect_eocs |
| core | `snow` | 6 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/weather_eocs.json |
| core | `snowstorm` | 6 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/weather_eocs.json |
| core | `sunrise_morale_buff` | {"math": ["time_until('sunrise')"]} | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/misc_effect_on_condition.json |
| core | `sunset_morale_buff` | {"math": ["time_until('sunset')"]} | computed | PROPOSED: review (computed recurrence) | json/effects_on_condition/misc_effect_on_condition.json |
| core | `theresa_remove` | 100 | 1–60 min | PROPOSED: world unless tactical | json/effects_on_condition/npc_eocs/godco_npc_eocs.json |
| core | `thunder` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/weather_eocs.json |
| core | `vitrified_bleed_check` | 10 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | json/effects_on_condition/nether_eocs/vitrification_effect_o |
| Backrooms | `EOC_PORTAL_STORM_WARN_OR_CAUSE_RECURRING` | ["10 days", "11 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Backrooms/portal_storm_effect_on_condition.json |
| BombasticPerks | `EOC_PERK_MOONSTRUCK` | ["1 hours", "1 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/BombasticPerks/perkmoonstruck.json |
| BombasticPerks | `EOC_PERK_PORTAL_STORM_BIRD_MUTATOR` | ["5 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/BombasticPerks/perkstormwrought.json |
| BombasticPerks | `EOC_PERK_PORTAL_STORM_FELINE_MUTATOR` | ["5 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/BombasticPerks/perkstormwrought.json |
| BombasticPerks | `EOC_PERK_PORTAL_STORM_INSECT_MUTATOR` | ["5 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/BombasticPerks/perkstormwrought.json |
| BombasticPerks | `EOC_PERK_PORTAL_STORM_LUPINE_MUTATOR` | ["5 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/BombasticPerks/perkstormwrought.json |
| BombasticPerks | `EOC_PERK_PORTAL_STORM_PLANT_MUTATOR` | ["5 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/BombasticPerks/perkstormwrought.json |
| BombasticPerks | `EOC_PERK_PORTAL_STORM_SPIDER_MUTATOR` | ["5 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/BombasticPerks/perkstormwrought.json |
| Defense_Mode | `DEFENSE_MODE_FORTRESS_TRAP` | 100 | 1–60 min | PROPOSED: world unless tactical | mods/Defense_Mode/effects_on_condition/backend_eocs.json |
| Defense_Mode | `DEFENSE_MODE_RANDOM_EVENT` | ["2 days", "4 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Defense_Mode/effects_on_condition/random_event_eocs.jso |
| Defense_Mode | `DEFENSE_MODE_WAVE_CONTROL` | ["12 hours", "1 day"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Defense_Mode/effects_on_condition/wave_eocs.json |
| Defense_Mode | `defense_mode_caravan_spawn` | ["2 days", "4 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Defense_Mode/effects_on_condition/backend_eocs.json |
| Isolation-Protocol | `EOC_ISO_LAST_SCION_STORE_SPELL_LEVELS_RECURRING` | 60 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Isolation-Protocol/EOC/sorcery_eoc.json |
| Isolation-Protocol | `EOC_ISO_RECORD_MANA_FOR_LAST_SCION` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Isolation-Protocol/EOC/sorcery_eoc.json |
| Isolation-Protocol | `ISO_DANGER_CLOCK` | 3 minutes | 1–60 min | PROPOSED: world unless tactical | mods/Isolation-Protocol/EOC/danger_clock_eoc.json |
| Isolation-Protocol | `ISO_DANGER_LEVEL_SPAWNER` | 5 minutes | 1–60 min | PROPOSED: world unless tactical | mods/Isolation-Protocol/EOC/danger_clock_eoc.json |
| Isolation-Protocol | `ISO_REGEN_CLOCK` | 15 seconds | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Isolation-Protocol/EOC/balance_eoc.json |
| Isolation-Protocol | `iso_robolove` | 20 seconds | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Isolation-Protocol/Player/Perks/perk_eoc.json |
| Limb_WIP | `EOC_PROSTHETIC_LEFT_ARM_REMOVE` | 5 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Limb_WIP/mutation_eocs/prosthetics_eocs.json |
| Limb_WIP | `EOC_PROSTHETIC_LEFT_REMOVE` | 5 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Limb_WIP/mutation_eocs/prosthetics_eocs.json |
| Limb_WIP | `EOC_PROSTHETIC_RIGHT_ARM_REMOVE` | 5 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Limb_WIP/mutation_eocs/prosthetics_eocs.json |
| Limb_WIP | `EOC_PROSTHETIC_RIGHT_REMOVE` | 5 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Limb_WIP/mutation_eocs/prosthetics_eocs.json |
| Magiclysm | `EOC_ATTUNEMENT_ARTIFICER_BATTERY_RECHARGING` | 1 minutes | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/attunements.json |
| Magiclysm | `EOC_FANTASY_SPECIES_REMOVE_THRESHOLD_RECURRENCE` | ["1 days", "1 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Magiclysm/effect_on_conditions/mutation_eocs.json |
| Magiclysm | `EOC_FANTASY_SPECIES_TRANSFORM_PURIFIER` | ["10 seconds", "10 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/mutation_eocs.json |
| Magiclysm | `EOC_GIVE_CLAIRVOYANCE_OFF` | ["60 s", "60 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/attunements.json |
| Magiclysm | `EOC_GIVE_FREEZING_AURA_OFF` | ["60 s", "60 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/attunements.json |
| Magiclysm | `EOC_GIVE_FROZEN_PRESSURE_OFF` | ["60 s", "60 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/attunements.json |
| Magiclysm | `EOC_GIVE_MIND_READ` | ["60 s", "60 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/attunements.json |
| Magiclysm | `EOC_GIVE_SOUL_PRESSURE_OFF` | ["60 s", "60 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/attunements.json |
| Magiclysm | `EOC_GIVE_TOXIC_AURA_OFF` | ["60 s", "60 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/attunements.json |
| Magiclysm | `EOC_MAGICLYSM_GAME_ONGOING_GRANT_DRUIDIC_CRAFTING_PROFICIENCY` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/game_start.json |
| Magiclysm | `EOC_MAGICLYSM_GAME_START_HUMANS_ARE_HUMAN` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/effect_on_conditions/game_start.json |
| Magiclysm | `EOC_MANA_LEECH_PLAYER_NOT_WORN` | ["1 hour", "1 hour"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Magiclysm/effect_on_conditions/miscellaneous.json |
| Magiclysm | `EOC_MANA_LUM_EXTERNAL_RANDOM_TRIGGER` | ["1 hours", "12 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Magiclysm/effect_on_conditions/mutation_eocs.json |
| Magiclysm | `EOC_PERK_PORTAL_STORM_MANA_MUTATOR` | ["5 minutes", "30 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Magiclysm/mod_interactions/bombastic_perks/perkstormwro |
| Magiclysm | `EOC_PLAYER_IN_FORGE` | 30 minutes | 1–60 min | PROPOSED: world unless tactical | mods/Magiclysm/effect_on_conditions/forge_of_wonders.json |
| Magiclysm | `EOC_XE_MAGICLYSM_GAME_START_CHRONOMANCERS_ARE_HUMAN` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Magiclysm/mod_interactions/xedra_evolved/condition_eocs |
| Magiclysm | `SUN_MAGE_BUFF` | ["5 m", "10 m"] | 1–60 min | PROPOSED: world unless tactical | mods/Magiclysm/effect_on_conditions/attunements.json |
| MindOverMatter | `DEFENSE_MODE_WAVE_CONTROL` | 1 day | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/mod_interactions/defense_mode/premonitio |
| MindOverMatter | `EOC_BANDIT_ASSASSIN` | ["60 days", "100 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/effectoncondition/eoc_premonition_instan |
| MindOverMatter | `EOC_BANDIT_ASSASSIN_2` | ["60 days", "100 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/effectoncondition/eoc_premonition_instan |
| MindOverMatter | `EOC_BANDIT_ASSASSIN_3` | ["60 days", "100 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/effectoncondition/eoc_premonition_instan |
| MindOverMatter | `EOC_BIOKIN_LEARNING_ADRENALINE` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_ARMOR_SKIN` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_CLIMATE_CONTROL` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_COMBAT_DANCE` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_DASH` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_ENHANCE_MOBILITY` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_FLEXIBILITY` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_HAMMERHAND` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_HURRICANE_BLOWS` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_METABOLISM_ENHANCE` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_OXYGEN_ABSORPTION` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_PERFECTED_MOTION` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_REFLEX_ENHANCE` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_SEALED_SYSTEM` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_BIOKIN_LEARNING_VITAMINOSIS` | [{"math": ["jmath_biokinesis_learning_eo | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/biokinesis.json |
| MindOverMatter | `EOC_CHECK_NEAR_NETHER_CRYSTAL_RECURRING` | ["2 hours", "16 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/effectoncondition/eoc_observed.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_ASTRAL_PROJECTION` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_AURA_SIGHT` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_CLEAR_SIGHT` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_CRAFT_BONUS` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_DODGE_POWER` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_EXAMINE_ITEM` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_GROUP_TACTICS` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_NIGHT_VISION` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_OMNISCIENCE` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_PERFECT_SHOT` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_PREMONITION` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_RANGED_ENHANCE` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_SEE_MAP` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_SENSE_HOSTILE_CREATURES` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_SPOT_WEAKNESS` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_LEARNING_VOYANCE` | [{"math": ["jmath_clairsentience_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/clairsentience.json |
| MindOverMatter | `EOC_CLAIR_RAD_SENSE_OUTSIDE_RECURRING` | 10 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/powers/clairsentience_eoc.json |
| MindOverMatter | `EOC_CONCENTRATION_LIMIT_INSTANT_UPDATER` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_on_power_use_event |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_HACKING_INTERFACE` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_KILL_ROBOT` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_LIGHTNING_AURA` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_LIGHTNING_BLAST` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_LIGHTNING_BOLT` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_MELEE_ATTACKS` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_PAIN_IMMUNE` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_PARALYSIS` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_PERSONAL_BATTERY` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_RECHARGE_VEHICLE` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_REDUCE_PAIN` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_REVIVE` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_ROBOT_INTERFACE` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_SPEED_BOOST` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_ELECTROKIN_LEARNING_ZAP_ENEMIES` | [{"math": ["jmath_electrokinesis_learnin | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/electrokinesis.json |
| MindOverMatter | `EOC_GAMESTART_RANDOMIZE_AWAKENING_ODDS` | ["1 minutes", "1 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_game_initializatio |
| MindOverMatter | `EOC_MOM_GAME_ONGOING_GRANT_BIOKINETIC_CRAFTING_PROFICIENCY` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_crafting.json |
| MindOverMatter | `EOC_MOM_GAME_ONGOING_GRANT_CRAFTING_PROFICIENICES` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_crafting.json |
| MindOverMatter | `EOC_MOM_GAME_ONGOING_GRANT_PYROKINETIC_CRAFTING_PROFICIENCY` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_crafting.json |
| MindOverMatter | `EOC_MOM_GAME_ONGOING_GRANT_TELEPORTATION_CRAFTING_PROFICIENCY` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_crafting.json |
| MindOverMatter | `EOC_MOM_GAME_ONGOING_GRANT_VITAKINETIC_CRAFTING_PROFICIENCY` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_crafting.json |
| MindOverMatter | `EOC_MOM_GRANT_GROUNDING_MEDITATION_TO_PSIONS` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_crafting.json |
| MindOverMatter | `EOC_MOM_SCEN_HEART_OF_FIRE_RECURRING` | [{"math": ["1800 + rand(5400)"]}, {"math | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/effectoncondition/eoc_scenario.json |
| MindOverMatter | `EOC_MOM_XE_NOETIC_RANGE_BOOSTER_ACTIVE_HEADACHES_AND_FEVER` | ["1 minutes", "30 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/mod_interactions/xedra_evolved/eocs.json |
| MindOverMatter | `EOC_MOM_XE_NOETIC_RANGE_BOOSTER_POSSESSION_HEADACHES_AND_FEVER` | ["2 hours", "72 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/mod_interactions/xedra_evolved/eocs.json |
| MindOverMatter | `EOC_NETHER_CONDUIT_VALUE_DECREASER` | ["3 seconds", "15 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_nether_attunement_ |
| MindOverMatter | `EOC_OLD_GUARD_ASSASSIN` | ["60 days", "100 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/effectoncondition/eoc_premonition_instan |
| MindOverMatter | `EOC_PERK_BURNING_BRIGHT_ATTUNEMENT_MAINTAINED` | ["5 seconds", "15 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/mod_interactions/bombastic_perks/perkbur |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_FLASH_BANG` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_HIDE_UGLY` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_INVISIBILITY` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_LIGHT_ARMS` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_LIGHT_ARMY` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_LIGHT_BLINDING_GLARE` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_LIGHT_DISINTEGRATE` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_LIGHT_FLASH` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_LIGHT_IMAGE` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_LIGHT_UP_ENEMY` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_RADIO` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_SNUFF_LIGHT` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_STERILIZE_FOOD` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTOKIN_LEARNING_STUN_ROBOTS` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTO_LEARNING_CAMOUFLAGE` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTO_LEARNING_LIGHT_BEAM` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTO_LEARNING_LIGHT_DODGE` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PHOTO_LEARNING_RAD_IMMUNITY` | [{"math": ["jmath_photokinesis_learning_ | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/photokinesis.json |
| MindOverMatter | `EOC_PORTAL_EFFECTS_ACTIVE` | ["20 seconds", "50 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_portal_storm_effec |
| MindOverMatter | `EOC_PORTAL_STORM_PSION_AWAKENING_CLOSE` | ["2 minutes", "5 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/MindOverMatter/effectoncondition/eoc_awakening.json |
| MindOverMatter | `EOC_PORTAL_STORM_PSION_AWAKENING_DISTANT` | ["5 minutes", "10 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/MindOverMatter/effectoncondition/eoc_awakening.json |
| MindOverMatter | `EOC_PORTAL_STORM_PSION_AWAKENING_MEDIUM` | ["1 minutes", "2 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_awakening.json |
| MindOverMatter | `EOC_PSI_LEARNING_VITAMIN_COUNTER` | [{"math": ["jmath_psi_learning_counter_t | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/effectoncondition/eoc_learn_recipes.json |
| MindOverMatter | `EOC_PSI_NETHER_ATTUNEMENT_PERIODIC_ADJUSTMENT` | ["30 seconds", "30 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/effectoncondition/eoc_power_recurring.js |
| MindOverMatter | `EOC_PSYSHIELD_PARTIAL_EFFECT_GRANTER` | ["2 minutes", "8 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/MindOverMatter/effectoncondition/eoc_items.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_AOE_BLAST` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_AURA` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_BLAST` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_CALL_FLAMES` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_CAUTERIZE` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_CLOAK` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_ERUPTION` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_FLAMETHROWER` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_FLAME_IMMUNITY` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_INCINERATION` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_LANCE` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_QUELL_FLAMES` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_PYROKIN_LEARNING_THERMOGENESIS` | [{"math": ["jmath_pyrokinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/pyrokinesis.json |
| MindOverMatter | `EOC_RESET_TELEPATHIC_STEALING_TIMER` | ["20 hours", "28 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/effectoncondition/eoc_misc.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_AEGIS` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_EARTHSHAKER` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_EXPLOSION` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_HAMMER` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_LEVITATION` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_LIFTING_FIELD` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_MEGAKINESIS` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_MOMENTUM` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_NOISEMAKER` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_SHIELD` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_SLAM_DOWN` | ["12 hours", "24 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_SLOWFALL` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_STRENGTH` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_VEHICLE_LIFT` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_WATER_WALKING` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELEKIN_LEARNING_WAVE` | [{"math": ["jmath_telekinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telekinesis.json |
| MindOverMatter | `EOC_TELELIXIR_CAST` | ["2 seconds", "5 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/MindOverMatter/mutations/temporary.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_AOE_BLAST` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_BEASTMASTER` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_BEAST_TAMING` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_BLAST` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_CONFUSION` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_FEAR` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_INVISIBILITY` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_MESMERIZE` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_MIND_CONTROL` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_MORALE` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_NETWORK` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPATH_LEARNING_SHIELD` | [{"math": ["jmath_telepathy_learning_eoc | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/telepathy.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_BANISH` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_BREACH` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_COLLAPSE` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_DISPLACEMENT` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_EPHEMERAL_WALK` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_FARSTEP` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_GATEWAY` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_ITEM_APPORT` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_LOCI_ESTABLISHMENT` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_PHASE` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_REACTIVE_DISPLACEMENT` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_REALITY_TEAR` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_RELOCATION` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_STRIDE` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_TRANSPOSE` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_WARPED_STRIKES` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_LEARNING_dilated_gateway` | [{"math": ["jmath_teleportation_learning | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/teleportation.json |
| MindOverMatter | `EOC_TELEPORT_POTION_COMEDOWN_TELEPORT` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/MindOverMatter/effectoncondition/eoc_potions.json |
| MindOverMatter | `EOC_VITAKIN_HEALTH_POWER_VS_DISEASE_CHECK` | ["4 hours", "8 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/MindOverMatter/effectoncondition/eoc_power_recurring.js |
| MindOverMatter | `EOC_VITAKIN_LEARNING_ATTACK_TOUCH` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_BANISH_ILLNESS` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_BLOOD_PURGE` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_CONCENTRATED_HEALING` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_CURE_DISEASE` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_DEGENERATING_TOUCH` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_HEALING_TOUCH` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_HEALING_TRANCE` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_HURT_TOUCH` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_INCREASED_HP` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_NO_NEED_FOR_SLEEP` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_REMOVE_POISON` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_RETURN_FROM_DEATH` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_SLEEPING_TRANCE` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_STOP_BLEEDING` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_STOP_INFECTION` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| MindOverMatter | `EOC_VITAKIN_LEARNING_SUPER_HEAL` | [{"math": ["jmath_vitakinesis_learning_e | computed | PROPOSED: review (computed recurrence) | mods/MindOverMatter/powers/learning_eocs/vitakinesis.json |
| No_Hope | `EOC_LIEUTENANT_SPAWN_SHADOW` | ["5 minutes", "1 hours"] | 1–60 min | PROPOSED: world unless tactical | mods/No_Hope/eocs/eocs.json |
| Perk_melee | `EOC_PERK_CLEAR_INSIGHT` | 20 seconds | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Perk_melee/EOC/Insight_eocs.json |
| Perk_melee | `EOC_PERK_POISE_REGEN` | 10 seconds | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Perk_melee/EOC/poise_eocs.json |
| Perk_melee | `EOC_PERK_insight` | 1 seconds | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Perk_melee/EOC/Insight_eocs.json |
| Sky_Island | `EOC_PORTAL_STORM_WARN_OR_CAUSE_RECURRING` | [{"global_val": "ps_min_woc", "default": | computed | PROPOSED: review (computed recurrence) | mods/Sky_Island/effectoncondition/portal_storms.json |
| Sky_Island | `EOC_SKY_ISLAND_CLIMATE_CONTROL` | ["3 seconds", "3 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Sky_Island/mutations.json |
| Sky_Island | `EOC_constantticking` | {"global_val": "currentpulselength", "de | computed | PROPOSED: review (computed recurrence) | mods/Sky_Island/effectoncondition/sickness_checks.json |
| Sky_Island | `EOC_raid_challenge_mode_horde_chase_recurrence` | ["1 minutes", "5 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Sky_Island/effectoncondition/challenge_mode.json |
| TEST_DATA | `EOC_math_duration` | {"math": ["math_test_result"]} | computed | PROPOSED: review (computed recurrence) | mods/TEST_DATA/EOC.json |
| XedraWood | `EOC_SWAMP_TRAVEL_GHOST_LIGHT_SPAWN` | ["15 minutes", "3 hours"] | 1–60 min | PROPOSED: world unless tactical | mods/XedraWood/effect_on_condition/eoc_monster_spawning.json |
| XedraWood | `EOC_XEDRAWOOD_HOLLOW_ONES_RESET_RELATIONS` | ["1 days", "2 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/XedraWood/effect_on_condition/eoc_hollow_ones.json |
| XedraWood | `EOC_XEDRAWOOD_LIZARDFOLK_HAVE_NO_HAIR_GLOBAL_NPCS` | 1 minute | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/XedraWood/effect_on_condition/eoc_game_start.json |
| XedraWood | `EOC_XEDRAWOOD_LIZARDFOLK_HUNTING_PARTY_SWAMP_RANDENC` | 21600 | ≥ 1 h (long-term) | PROPOSED: world | mods/XedraWood/encounters/lizardfolk_hunting_party.json |
| XedraWood | `EOC_XedraWood_RandEnc_remove` | 200 | 1–60 min | PROPOSED: world unless tactical | mods/XedraWood/encounters/base_eoc.json |
| Xedra_Evolved | `CHARGE_STORMWROUGHT_BLOOD` | 5 minutes | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/eocs/misc_eoc.json |
| Xedra_Evolved | `DECREASE_BERSERKER` | 25 s | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/enchantments/armor.json |
| Xedra_Evolved | `DREAMSMITH_CASINGS_LARGE_CALIBER_RECIPE` | ["140 hours", "192 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/dreamsmith.json |
| Xedra_Evolved | `DREAMSMITH_CASINGS_LOW_CALIBER_RECIPE` | ["140 hours", "192 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/dreamsmith.json |
| Xedra_Evolved | `EOC_ACTIVATE_ANATHEMA` | 1 day | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/monsters/anathema.json |
| Xedra_Evolved | `EOC_ANATHEMA_WEAKNESS_NEED_VAMPIRE_BLOOD` | ["1 day", "1 day"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_ANATHEMA_WEAKNESS_NEED_VAMPIRE_BLOOD_DRAIN` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_ANATHEMA_WITHDRAWS_FOR_NOW` | 1 second | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/monsters/anathema.json |
| Xedra_Evolved | `EOC_ARVORE_SPELL_EXPERIENCE_INCREASER` | ["6 h", "36 h"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/paraclesians/arvore_spell_learn |
| Xedra_Evolved | `EOC_ARVORE_SUN_FOODS_ON_KCAL` | ["1 minutes", "1 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/paraclesians/arvore_eocs.json |
| Xedra_Evolved | `EOC_ARVORE_TREE_REDUCE_THIRST` | ["3 minutes", "3 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/paraclesians/arvore_eocs.json |
| Xedra_Evolved | `EOC_ARVORE_TREE_SINGING_LEARN_RECIPES` | ["6 h", "36 h"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/paraclesians/arvore_eocs.json |
| Xedra_Evolved | `EOC_BLOOD_CRAVING_START` | ["10 hours", "16 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_BLOOD_OF_SAINTS_AGAINST_VAMPIRISM` | ["16 hours", "16 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/items/comestibles/med.json |
| Xedra_Evolved | `EOC_BROWNIE_HOMEBODY_RAISING_EOC` | ["1 hours", "1 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/playable_changeling_eocs.json |
| Xedra_Evolved | `EOC_CHANGELING_CHECK_INVENTORY_FOR_EXTRA_DREAMSPARKS` | 300 | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/playable_changeling_seasonal_ma |
| Xedra_Evolved | `EOC_CHANGELING_GLOBAL_SET_SEASON_FOR_JMATH` | {"math": ["time_since('midnight') >= 1"] | computed | PROPOSED: review (computed recurrence) | mods/Xedra_Evolved/mutations/playable_changeling_eocs.json |
| Xedra_Evolved | `EOC_DHAMPIR_CHECK_FOR_POWER_UPGRADES` | 3600 | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/dhampir_eocs.json |
| Xedra_Evolved | `EOC_DHAMPIR_UPDATE_BLOOD_SPENT_AMOUNTS` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/dhampir_eocs.json |
| Xedra_Evolved | `EOC_DHAMPIR_WEAKNESS_BLOODLUST_CHECKS` | [900, 129600] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/dhampir_eocs.json |
| Xedra_Evolved | `EOC_DREAMSMITHS_SCORE_TIMER` | ["20 hours", "28 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/dreamsmith.json |
| Xedra_Evolved | `EOC_EATER_CHECK` | ["12 hours", "72 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/effects/effect_on_condition.json |
| Xedra_Evolved | `EOC_FEEDING_THE_BLACK_HORSE` | ["6 days", "8 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/dhampir_eocs.json |
| Xedra_Evolved | `EOC_GRACKEN_CONVERT_RADS_TO_CALORIES` | ["75 seconds", "175 seconds"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/gracken_trait_eocs.json |
| Xedra_Evolved | `EOC_HEDGE_ACTIVITY_LEVEL_BREAKS_INCREASE_HEALING_RATE` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/spells/hedge_magic_eocs.json |
| Xedra_Evolved | `EOC_HOMULLUS_CUT_OFF_FURTHER_HOMULLUS_MUTATIONS_2` | 10 m | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/paraclesians/homullus_eocs.json |
| Xedra_Evolved | `EOC_HOMULLUS_DOLL_FORM_MOVEMENT_COUNTER_ZERO_CHECKER` | 1 s | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/paraclesians/homullus_eocs.json |
| Xedra_Evolved | `EOC_HOMULLUS_GAIN_BIONIC_POWER_IN_CITIES` | 30 seconds | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/paraclesians/homullus_eocs.json |
| Xedra_Evolved | `EOC_HOMULLUS_SPELL_EXPERIENCE_INCREASER` | ["6 h", "36 h"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/paraclesians/homullus_spell_lea |
| Xedra_Evolved | `EOC_IERDE_SPELL_EXPERIENCE_INCREASER` | ["6 h", "36 h"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/paraclesians/ierde_spell_learni |
| Xedra_Evolved | `EOC_INVENTOR_CBM_DEGRADATION` | ["1 d", "2 d"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/inventor.json |
| Xedra_Evolved | `EOC_INVENTOR_CRAFTED_DEGRADATION` | ["1 d", "2 d"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/inventor.json |
| Xedra_Evolved | `EOC_INVENTOR_CRAFTED_GEAR` | ["5 minutes", "5 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/eocs/inventor.json |
| Xedra_Evolved | `EOC_INVENTOR_RECIPE_GAIN` | ["20 hours", "28 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/initialization.json |
| Xedra_Evolved | `EOC_LIEUTENANT_SHADOW_WITHDRAWS_FOR_NOW` | 1 second | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/eocs/vanilla_overwrites.json |
| Xedra_Evolved | `EOC_LILIN_DRAIN_RUACH_INCREASE_DISTANCE_FALLBACK` | ["6 minutes", "6 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/xe_lilin_eocs.json |
| Xedra_Evolved | `EOC_LILIN_GAIN_POWERS_AT_NIGHT_SETUP` | {"math": ["time_until('sunset')"]} | computed | PROPOSED: review (computed recurrence) | mods/Xedra_Evolved/mutations/xe_lilin_eocs.json |
| Xedra_Evolved | `EOC_LILIN_INCREMENTAL_SPEED_BOOST` | ["24 hours", "24 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/xe_lilin_eocs.json |
| Xedra_Evolved | `EOC_LILIN_PLAGUE_DEMON_PROXIMITY_PLAGUE_DISEASE_ENHANCEMENT_DAMAGE` | ["6 hours", "168 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/xe_lilin_eocs.json |
| Xedra_Evolved | `EOC_LILIN_PLAGUE_DEMON_PROXIMITY_PLAGUE_DISEASE_MELEE_STRIKES` | ["6 hours", "168 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/xe_lilin_eocs.json |
| Xedra_Evolved | `EOC_LILIN_PLAGUE_DEMON_PROXIMITY_PLAGUE_STEALTH_MODIFIER_IN_DARKNESS` | ["6 hours", "168 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/xe_lilin_eocs.json |
| Xedra_Evolved | `EOC_LILIN_RUACH_DRAIN_SELF` | ["6 minutes", "6 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/xe_lilin_eocs.json |
| Xedra_Evolved | `EOC_LILIN_RUACH_UI_UPDATER` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/xe_lilin_eocs.json |
| Xedra_Evolved | `EOC_NEED_LIVING_BLOOD_GIVE_EFFECT` | ["2 days", "3 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_NO_FUN_CHECK` | ["2 s", "4 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_PARACLESIANS_CANNOT_USE_PURIFIER` | 10 m | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/paraclesians/paraclesian_mutati |
| Xedra_Evolved | `EOC_PARACLESIAN_ARVORE_GAIN_TRAIT_FROM_PASSIVE_POWER_CHECKER` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/paraclesians/paraclesian_passiv |
| Xedra_Evolved | `EOC_PARACLESIAN_HOMULLUS_GAIN_TRAIT_FROM_PASSIVE_POWER_CHECKER` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/paraclesians/paraclesian_passiv |
| Xedra_Evolved | `EOC_PARACLESIAN_IERDE_GAIN_TRAIT_FROM_PASSIVE_POWER_CHECKER` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/paraclesians/paraclesian_passiv |
| Xedra_Evolved | `EOC_PARACLESIAN_SALAMANDER_GAIN_TRAIT_FROM_PASSIVE_POWER_CHECKER` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/paraclesians/paraclesian_passiv |
| Xedra_Evolved | `EOC_PARACLESIAN_SYLPH_GAIN_TRAIT_FROM_PASSIVE_POWER_CHECKER` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/paraclesians/paraclesian_passiv |
| Xedra_Evolved | `EOC_PARACLESIAN_UNDINE_GAIN_TRAIT_FROM_PASSIVE_POWER_CHECKER` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/paraclesians/paraclesian_passiv |
| Xedra_Evolved | `EOC_PLAYABLE_CHANGELING_ADVANCEMENT_NOBLE_YOU_HAVES_SEVEN_FOLLOWERS` | ["1 hours", "1 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/playable_changeling_advancement_eocs |
| Xedra_Evolved | `EOC_PLAYABLE_CHANGELING_ADVANCEMENT_NOBLE_YOU_HAVE_ONE_FOLLOWER` | ["1 hours", "1 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/playable_changeling_advancement_eocs |
| Xedra_Evolved | `EOC_PLAYABLE_CHANGELING_ADVANCEMENT_SELKIE_STAND_OUT_IN_RAIN` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/eocs/playable_changeling_advancement_eocs |
| Xedra_Evolved | `EOC_RandEnc_March_Lord_Hunting_Party` | 27600 | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/encounters/march_lord_hunt_encounters.jso |
| Xedra_Evolved | `EOC_RandEnc_Roadstop_Jotunn` | 43400 | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/encounters/jotunn_encounters.json |
| Xedra_Evolved | `EOC_RandEnc_XE_Wraiths_On_Dark_Nights` | 69480 | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/encounters/wraiths_encounters.json |
| Xedra_Evolved | `EOC_SALAMANDER_NEAR_FIRE_CHECK_RECURRING` | ["1 minutes", "1 minutes"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/paraclesians/salamander_eocs.js |
| Xedra_Evolved | `EOC_SALAMANDER_SPELL_EXPERIENCE_INCREASER` | ["6 h", "36 h"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/paraclesians/salamander_spell_l |
| Xedra_Evolved | `EOC_SCENARIO_REVENANT_PERIODIC_FIX_NEEDS` | ["1 hours", "1 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/scenario_specific.json |
| Xedra_Evolved | `EOC_SPAWN_ANATHEMA` | ["15 minutes", "9 hours"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/monsters/anathema.json |
| Xedra_Evolved | `EOC_SYLPH_SPELL_EXPERIENCE_INCREASER` | ["6 h", "36 h"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/paraclesians/sylph_spell_learni |
| Xedra_Evolved | `EOC_TROW_WHILE_MINING` | 5 minutes | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/playable_changeling_eocs.json |
| Xedra_Evolved | `EOC_UNDINE_SPELL_EXPERIENCE_INCREASER` | ["6 h", "36 h"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/paraclesians/undine_spell_learn |
| Xedra_Evolved | `EOC_VAMPIRES` | [{"global_val": "ps_min_woc", "default": | computed | PROPOSED: review (computed recurrence) | mods/Xedra_Evolved/effects/vampvirus.json |
| Xedra_Evolved | `EOC_VAMPIRE_ANATHEMA_GAIN_POWERS` | ["3 hours", "4 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/effects/vampvirus.json |
| Xedra_Evolved | `EOC_VAMPIRE_BLOOD_NUMBER_UI` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_VAMPIRE_GAIN_BLOOD_GIFTS` | ["7 days", "7 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_VAMPIRE_HEAL_IN_DARK` | 60 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_VAMPIRE_SHADOW_FORM_BLOOD_COST` | ["1 s", "1 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_VAMPIRE_SUN_CANCELS_MIST` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_XE_ALLOW_MAGIC_SEQUENCE` | ["1 d", "3 d"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/give_a_class_eoc.json |
| Xedra_Evolved | `EOC_XE_BROWNIE_IN_YOUR_FACTION_BASE` | ["5 days", "12 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/eoc_strange_events.json |
| Xedra_Evolved | `EOC_XE_MAGIC_BAD_DREAMS` | ["30 m", "2 h"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/eocs/give_a_class_eoc.json |
| Xedra_Evolved | `EOC_XE_MAGIC_POTENTIAL_CONDUCTS` | ["8 h", "16 h"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/eocs/magic_potential_eoc.json |
| Xedra_Evolved | `EOC_XE_NETHER_SORCERY_REQUIRES_UNLOCK_SETUP` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/eocs/nether_sorcery_eocs.json |
| Xedra_Evolved | `EOC_XE_OMINOUS_FOG_WEATHER` | ["14 days", "28 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/weather_eocs.json |
| Xedra_Evolved | `EOC_XE_VAMPIRE_ANATHEMA_BURN_IN_SUNLIGHT_AT_SUNRISE` | {"math": ["time_until('sunrise')"]} | computed | PROPOSED: review (computed recurrence) | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `EOC_Xedra_Evolved_RandEnc_remove` | 200 | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/encounters/base_eoc.json |
| Xedra_Evolved | `EOC_bio_inventor_book_burn_boost_vitamin_drain` | [{"math": ["660 - (u_effect_intensity('e | computed | PROPOSED: review (computed recurrence) | mods/Xedra_Evolved/eocs/inventor_cbm_eocs.json |
| Xedra_Evolved | `EOC_calorie_storage` | ["50 s", "70 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/eocs/inventor_cbm_eocs.json |
| Xedra_Evolved | `EOC_discover_jotunn` | 8 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/effects/effect_on_condition.json |
| Xedra_Evolved | `EOC_vampire_virus_blood_needs` | ["8 hours", "14 hours 15 minutes"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/effects/vampvirus.json |
| Xedra_Evolved | `EOC_vampire_virus_escalation` | ["48 hours", "72 hours 15 minutes"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/effects/vampvirus.json |
| Xedra_Evolved | `HYDRATING_GOUT_SYMPTOMS` | ["45 s", "75 s"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/eocs/misc_eoc.json |
| Xedra_Evolved | `blood_spiders_itch` | ["25 minutes", "1 hours 15 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/effects/effect_on_condition.json |
| Xedra_Evolved | `eoc_eggsac_host` | ["5 h", "120 h"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/mutation_eocs.json |
| Xedra_Evolved | `eoc_vampire_blood_to_kcal` | ["50 m", "70 m"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/mutations/vampire_trait_eocs.json |
| Xedra_Evolved | `faeblood_hallu_hard` | ["29 minutes", "29 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/effects/effect_on_condition.json |
| Xedra_Evolved | `faeblood_hallu_light` | ["29 minutes", "29 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/effects/effect_on_condition.json |
| Xedra_Evolved | `magic_weather_lightning` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/weather_eocs.json |
| Xedra_Evolved | `magic_weather_thunder` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/weather_eocs.json |
| Xedra_Evolved | `manifest_destiny_goblin` | ["3 days", "5 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/mutation_eocs.json |
| Xedra_Evolved | `manifest_destiny_spider` | ["3 days", "5 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/mutation_eocs.json |
| Xedra_Evolved | `manifested_destiny_goblin` | ["3 days", "5 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/mutation_eocs.json |
| Xedra_Evolved | `manifested_destiny_spider` | ["3 days", "5 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/mutations/mutation_eocs.json |
| Xedra_Evolved | `xe_book_lies_carried` | ["20 minutes", "40 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/Xedra_Evolved/effects/effect_on_condition.json |
| Xedra_Evolved | `xe_book_lies_carried_no_tick_down` | 60 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/Xedra_Evolved/effects/effect_on_condition.json |
| Xedra_Evolved | `xe_day_messages` | ["8 hours", "72 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/effects/effect_on_condition.json |
| Xedra_Evolved | `xe_night_messages` | ["8 hours", "72 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/effects/effect_on_condition.json |
| Xedra_Evolved | `xe_scraggy-boo_messages` | ["2 hours", "12 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/Xedra_Evolved/effects/effect_on_condition.json |
| aftershock_exoplanet | `EOC_AFS_ESPER_CONSEQUENCES_VALUE_DECREASER` | ["3 seconds", "30 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/aftershock_exoplanet/EOC/esper_eoc.json |
| aftershock_exoplanet | `EOC_AFS_FAST_BLOOD_PRODUCTION` | 5 minutes | 1–60 min | PROPOSED: world unless tactical | mods/aftershock_exoplanet/mutations/combat_brute.json |
| aftershock_exoplanet | `EOC_AFS_REPEATED_CHANNELING_VALUE_DECREASER` | ["3 seconds", "15 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/aftershock_exoplanet/EOC/esper_eoc.json |
| aftershock_exoplanet | `EOC_HEADSET_SPOT_FAR` | 5 seconds | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/aftershock_exoplanet/EOC/headset_eocs.json |
| aftershock_exoplanet | `EOC_HEADSET_SPOT_NEAR` | 5 seconds | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/aftershock_exoplanet/EOC/headset_eocs.json |
| aftershock_exoplanet | `EOC_LIEUTENANT_SPAWN_SHADOW` | ["15 minutes", "9 hours"] | 1–60 min | PROPOSED: world unless tactical | mods/aftershock_exoplanet/game_balance.json |
| aftershock_exoplanet | `EOC_PORTAL_STORM_WARN_OR_CAUSE_RECURRING` | ["10 days", "11 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/aftershock_exoplanet/game_balance.json |
| aftershock_exoplanet | `afs_night_messages` | ["8 hours", "72 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/aftershock_exoplanet/effects_on_condition.json |
| aftershock_exoplanet | `afs_spot_spaceport` | ["8 hours", "48 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/aftershock_exoplanet/EOC/world_eocs.json |
| classic_zombies | `EOC_PORTAL_STORM_WARN_OR_CAUSE_RECURRING` | ["10 days", "11 days"] | ≥ 1 h (long-term) | PROPOSED: world | mods/classic_zombies/exclusions.json |
| desert_region | `EOC_DUST_EARLY_MESSAGES` | ["2 minutes", "5 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/desert_region/weather/weather_eoc.json |
| desert_region | `EOC_DUST_SMOKE` | ["10 seconds", "30 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/desert_region/weather/weather_eoc.json |
| desert_region | `EOC_DUST_STORM_WARN_OR_CAUSE_RECURRING` | [{"global_val": "ds_min_woc", "default": | computed | PROPOSED: review (computed recurrence) | mods/desert_region/weather/weather_eoc.json |
| desert_region | `EOC_DUST_WIND` | ["10 seconds", "30 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/desert_region/weather/weather_eoc.json |
| desert_region | `EOC_DUST_WIND_STRONG` | ["10 seconds", "30 seconds"] | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/desert_region/weather/weather_eoc.json |
| extra_mut_scen | `EOC_MUTAGEN_GLAND_SETUP_PRE_START` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/extra_mut_scen/EoCs.json |
| hunvre | `eoc_announcements` | ["30 minutes", "90 minutes"] | 1–60 min | PROPOSED: world unless tactical | mods/hunvre/json/effects_on_condition/ship.json |
| hunvre | `eoc_hunvre_blackout` | ["12 hours", "48 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/hunvre/json/effects_on_condition/ship.json |
| hunvre | `eoc_hunvre_weather` | ["12 hours", "48 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/hunvre/json/effects_on_condition/ship.json |
| hunvre | `eoc_oneirosis` | ["1 hours", "2 hours"] | ≥ 1 h (long-term) | PROPOSED: world | mods/hunvre/json/effects_on_condition/oneirosis.json |
| hunvre | `eoc_oneirosis_auditory_hallucinations` | ["5 minutes", "1 hours"] | 1–60 min | PROPOSED: world unless tactical | mods/hunvre/json/effects_on_condition/oneirosis.json |
| innawood | `EOC_LIEUTENANT_ACTIVATE_SHADOW` | 1 second | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/innawood/monsters/singularities.json |
| innawood | `innawood_milder_portal_storms` | 1 | ≤ 1 min (polling or tactical) | PROPOSED: review individually; many are per-second condition polls | mods/innawood/portal_storm_effect_on_condition.json |

## 4. Countdown items (`countdown_interval` / `countdown_action`, 82)

- **Update (`07e`):** the **21 mod countdown items** were reviewed by hand (`07e` §3): 17 armed explosives map to the approved fuse rule (Q10 #10), 4 are proposals. The 27 core long processes were re-checked (`07e` §5) and stay proposals (world).

- **Mechanism, verified:** `countdown_point = calendar::turn + countdown_interval` (`item.cpp:183`, `iuse.cpp:3253`, `iuse_actor.cpp:384`). The item fires when `calendar::turn >= countdown_point` (`item.cpp:4832`).
- **All countdowns are calendar-based.** At 5 h/day a 5 s grenade fuse would burn in about 1 real second unless it is moved to the action clock.

| src | id | name | interval | action | group | clock | status | basis |
|---|---|---|---|---|---|---|---|---|
| core | `EMPbomb_act` |  | 50 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `abstract_gas_bomb_active` |  | 60 seconds |  | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `abstract_gas_bomb_primed` |  | 5 seconds |  | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `adobe_pallet_full_active` | pallet of wet adobe bricks | 7 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `aquarium_large_drying_active` | 100 gallon aquarium (drying) | 7 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `aquarium_medium_drying_active` | 50 gallon aquarium (drying) | 7 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `aquarium_small_drying_active` | 30 gallon aquarium (drying) | 7 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `brew_sake_koji_active` |  | 4 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `c4armed` |  | 6 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `crater_bomb` | active alien bomb | 1 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `crystallizing_sugar_active` | crystallizing sugar | 14 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `curing_roe_active` |  | 30 minutes |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `dynamite_act` |  | 20 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `dynamite_bomb_act` |  | 20 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `eggs_ferment_active` | fermenting eggs jar | 56 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `fake_dynamite_50lbs` | fake 50lbs dynamite car bomb | 1 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `fermentable_fish_mixture_active` |  | 50 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `fermenting_yogurt_active` |  | 8 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `firecracker_act` |  | 2 seconds | sound | short device (gas, smoke, flare, firecracker) | PROPOSED: action | proposed | tactical device, but not a fuse by name |
| core | `flashbang_act` |  | 2 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `flask_yeast_active` |  | 12 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `full_barrel_bomb_act` |  | 100 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `gasbomb_makeshift_act` | makeshift toxic gas grenade | 30 seconds |  | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `grenade_act` |  | 5 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `grenade_emp_act` |  | 3 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `grenade_inc_act` |  | 5 seconds | GRENADE_INC_ACT | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `half_barrel_bomb_act` |  | 100 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `homemade_bomb_act` |  | 20 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `homemade_demolition_charge_act` |  | 20 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `homemade_grenade_act` |  | 5 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `malting_grain_active` |  | 4 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `migo_plate` | iridescent carapace plate | 24 hours | message | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `migo_plate_naked` | plate of scarred flesh | 24 hours | message | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `migo_plate_undergrown` | undergrown iridescent carapace | 24 hours | message | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `military_explosive_bomb_act` |  | 20 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `military_explosive_full_barrel_bomb_act` |  | 100 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `military_explosive_grenade_act` |  | 5 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `military_explosive_half_barrel_bomb_act` |  | 100 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `military_explosive_pipebomb_act` |  | 5 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `military_explosive_small_grenade_act` |  | 5 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `milk_cream_rising_active` | rising cream jar | 6 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `mininuke_act` |  | 60 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `pickles_ferment_active` | fermenting pickle jar | 56 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `pipebomb_act` |  | 6 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `raw_curing_fatty_meat_active` | slab of raw curing porkbelly | 8 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `sauerkraut_ferment_active` | fermenting sauerkraut jar | 56 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `scrambler_act` |  | 3 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `sigflare_lit` | active flare | 60 seconds |  | short device (gas, smoke, flare, firecracker) | PROPOSED: action | proposed | tactical device, but not a fuse by name |
| core | `small_homemade_grenade_act` |  | 5 seconds | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `smokebomb_act` | smoke grenade | 100 seconds |  | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `soaking_dandelion_active` |  | 2 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `soft_adobe_brick_active` | soft adobe brick | 7 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `sourdough_split_uncovered_active` |  | 1 day |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `sourdough_young_uncovered_active` |  | 6 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `soy_wheat_dough_active` |  | 4 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `tanning_hide_active` | tanning leather hide | 8 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `tanning_pelt_active` | tanning fur pelt | 8 hours |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| core | `tear_gas_payload_act` | active tear gas payload |  | explosion | explosive fuse | action | approved | Q10 #10 grenade fuses and tactical combat countdowns |
| core | `tool_rocket_candy_act` |  | 30 seconds |  | short device (gas, smoke, flare, firecracker) | PROPOSED: action | proposed | tactical device, but not a fuse by name |
| core | `tool_rocket_candy_primed` |  | 5 seconds |  | short device (gas, smoke, flare, firecracker) | PROPOSED: action | proposed | tactical device, but not a fuse by name |
| core | `young_koji_active` |  | 4 days |  | long process (fermenting, curing, drying, growing) | PROPOSED: world | proposed | not covered; like item rot or crafting |
| CrazyCataclysm | `granade_act` | active Granade |  | GRANADE_ACT | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| MMA | `ki_strike_scroll_act` | dragon hand scroll | 1 second | cast_spell | mod item | action | REVIEWED BY HAND (07e §3): MANUALLY REVIEWED PROPOSAL | see `07e` §3 |
| Magiclysm | `alchemist_bomb_act` | mana bomb (lit) |  | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| Magiclysm | `fading_embers_active` |  | 20 minutes |  | mod item | action (in active areas) | REVIEWED BY HAND (07e §3): MANUALLY REVIEWED PROPOSAL | see `07e` §3 |
| MindOverMatter | `grenade_anti_psi_act` | active null grenade | 5 seconds | cast_spell | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| MindOverMatter | `grenade_inferno_act` | active inferno grenade | 5 seconds | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| MindOverMatter | `grenade_inferno_makeshift_act` | active makeshift inferno grena | 5 seconds | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| MindOverMatter | `pyrokinetic_matrix_crystal_bomb_act` | destabilized pyrokinetic matri | 5 seconds | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| TEST_DATA | `test_transform_timed_baton` | test timed baton | 1 seconds | transform | mod item | n/a (test fixture) | REVIEWED BY HAND (07e §3): MANUALLY REVIEWED PROPOSAL (test fixture) | see `07e` §3 |
| Xedra_Evolved | `anathema_blood_catalyst_unready` |  | 4 days | message | mod item | world | REVIEWED BY HAND (07e §3): MANUALLY REVIEWED PROPOSAL | see `07e` §3 |
| Xedra_Evolved | `inventor_grenade_noise_emp_act` | inventor's noise EMP grenade | 70 seconds | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| Xedra_Evolved | `inventor_grenade_noise_expl_act` | inventor's noise grenade |  | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| Xedra_Evolved | `inventor_grenade_noise_fire_act` | inventor's noise fire grenade |  | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| Xedra_Evolved | `inventor_warp_grenade_act` | active netherium warp grenade | 5 seconds | cast_spell | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| Xedra_Evolved | `portable_dark_age_apct` | active EMP bomb |  | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| aftershock_exoplanet | `afs_HE_grenade_act` | active HE grenade |  | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| aftershock_exoplanet | `afs_demo_charge_act` | active demolition charge |  | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| aftershock_exoplanet | `afs_kaburaya_bomb_act` | armed Kabura-ya antipersonnel |  | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| aftershock_exoplanet | `afs_reactor_unstable` | unstable fusion reactor | 3 seconds | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| aftershock_exoplanet | `afs_toxic_grenade_act` | active neurotoxin grenade |  | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
| aftershock_exoplanet | `grenade_cryo_act` | active cryo grenade |  | explosion | mod item | action | REVIEWED BY HAND (07e §3): APPROVED category (Q10 #10 fuses), mapping reviewed by hand | see `07e` §3 |
