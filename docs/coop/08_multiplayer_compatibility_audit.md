# Multiplayer compatibility audit: base game and all included mods

- **Status:** read-only investigation, 2026-11-29, at commit `63f698e7` on `proto/p1-2-multiplayer-simulation`. No code, game data, mod content, save format or clock behaviour was changed. Nothing is implemented, pushed or merged.
- **Supporting files:**
  - `08a_unresolved_clock_rereview.md`: the separate re-review of the 89 unresolved clock rows.
  - `08b_mod_pattern_scan.md`: generated per-mod pattern counts and example sites.
- **Authoritative design inputs:**
  - 4 players including the host; host-authoritative.
  - Disconnected characters stay in the world and keep being simulated (Q3).
  - A group-centred bubble as a temporary prototype that must not become a permanent limit, and independent player locations long term (Q4, P1-8).
  - One shared World Time and one shared Action Time (Q7, Q11, Q12).
  - Shared turn-based Combat Mode (`06`); all content and mods kept.
- **Evidence labels:**
  - **CONFIRMED:** I read the code or content and it behaves as stated.
  - **PREDICTION:** an architectural consequence derived from confirmed behaviour, not yet observed in a running co-op build.
  - Players 2–4 are assumed to be represented as in P1-2: NPC-derived characters, while the host is the `avatar` (`P1-2_multiplayer_simulation.md` §2.1). Where a finding depends on that choice, it says so.

---

## 1. Executive summary

**Biggest blockers are in the engine, not in the mods.** Eleven engine behaviours assume one player. Seven are fundamental:

1. **One active dimension for the whole game (CONFIRMED, §3.2).**
   - `game::travel_to_dimension()` (`game.cpp:9804`) switches the global `dimension_prefix`, clears the overmap and map buffers, unloads every NPC that is not a listed traveller and despawns all monsters.
   - Only the avatar may travel; a non-avatar gets a debugmsg and nothing happens (`npctalk.cpp:7036-7040`).
   - Pocket dimensions are used by core content (portal-storm dungeon, labyrinth, string dimension, highlands, void spider lair, reverberations), by Sky Island raids, by the BombasticPerks closet and by MindOverMatter's oubliette.
   - Today, any of these would move every player's world, or would not work for players 2–4.
2. **One reality bubble centred on the host (CONFIRMED in P1-2 §8).** Characters outside it are unloaded.
3. **The EOC system's "world" talker is the host (CONFIRMED, §3.3).**
   - Global recurring EOCs run only on the avatar's turn with the host as `u`.
   - Session events (`game_start`, `game_begin`, `game_load`, `game_avatar_new`) and movement events (`avatar_moves`, `avatar_enters_omt`) fire only for the host.
   - So world events (portal storms, random encounters, assassins, weather effects) happen around the host only, and per-character mod initialisation never runs for players 2–4.
4. **Death hooks are host-only (CONFIRMED, §3.4).** `PREVENT_DEATH` and `AVATAR_DEATH` EOCs run only for the avatar (`effect_on_condition.cpp:509-542`). Every revival mechanic (Sky Island's lifeshield mote, Xedra Evolved's vampire mist and lilin rebirth, Magiclysm's dust reborn, chronomancer time loop, …) is unavailable to players 2–4.
5. **UI raised by content goes to the host or nowhere (CONFIRMED, §3.5).**
   - EOC messages and popups for a non-avatar are dropped (`npctalk.cpp:4214`).
   - `u_query` returns its default without asking (`condition.cpp:1897`).
   - `run_eoc_selector` menus open on the host's screen whoever triggered them (`npctalk.cpp:5366`).
   - `open_dialogue` and NPC conversation only work for the avatar (`npctalk.cpp:4361-4368`, `avatar::talk_to`).
6. **Player progression data that lives only on `avatar` (CONFIRMED, §3.6):** missions (`mission::assign( avatar & )`, `mission.cpp:397`), map memory, followers, diary, identified items, read snippets. NPC opinion of "the player" is one value per NPC (`npc.h:1833 op_of_u`).
7. **Monster attitude, scent, sound markers, weather effects and vision caches special-case the avatar** (P1-2 §8.2, plus §3.7 here).

**Content defects that the engine work will not fix by itself (CONFIRMED, §5):**
- **Per-character recurring EOCs that change world state** are run by every loaded character, so they run N times.
  - Sky Island's raid deadline counter `timeawayfromhome` would advance once per player per pulse.
  - hunvre's station blackout and temperature would toggle once per character.
- **Global variables with per-player meaning:** Sky Island raid state, Isolation-Protocol's current floor, Xedra Evolved's `magic_potential` and `dream_counter`, Aftershock's `party_leader_id`.
- **Death and leadership hooks that assume one protagonist:** Aftershock's `take_control_menu` on death; `u_die` used as a "you won" ending.

**Mod support outlook** (§9, §11):

| Group | Mods |
|---|---|
| Straightforward | Content-only mods: Generic_Guns, Megafauna, My_Sweet_Cataclysm, TropiCataclysm, CrazyCataclysm, MMA, railroads, alt_map_key, MA, Megacity, Only_Wildlife, No_NPC_Food, deadly_bites, extra_mut_scen, package_bionic_professions, DinoMod, Backrooms, translate-dialogue. They inherit only engine-level issues. |
| Moderate work | Magiclysm, desert_region, classic_zombies, innawood, hunvre, No_Hope, Perk_melee, Sorcerer, Tamable_Wildlife, Personal_Portal_Storms, MindOverMatterNoKnacks. Mostly generic engine fixes (per-character session events, death hooks, UI routing) plus small patches. |
| Substantial work | MindOverMatter, Xedra_Evolved, XedraWood, aftershock_exoplanet, BombasticPerks, Isolation-Protocol. |
| Conditional or exclusion candidates for the first release | **Sky_Island** (conflicts with the single-dimension engine and has a single-expedition global design); **Defense_Mode** (marked obsolete by its own modinfo; single-defender design); **dda_tutorial** (obsolete, single-player tutorial); **TEST_DATA**, **Standard_Combat_Tests** (test-only). The BombasticPerks closet perk is a sub-feature exclusion candidate. |

**Clock re-review (separate, `08a`):**
- 83 of the 89 unresolved rows are now manually reviewed proposals.
- The Xedra "time-manipulation" powers turned out to be speed buffs, a stasis disable, an immunity flag and a self-state restore; none changes any clock.
- 6 rows stay UNRESOLVED: the Sky Island raid timer (5 entries) and portal-dungeon escalation (1). Both are encounter-pacing decisions; the recommendation is Action Time.

---

## 2. Scope and methodology

### 2.1 What was inspected

| Layer | Depth | How |
|---|---|---|
| Engine (`src/`) | Targeted | Read the EOC scheduler and dispatcher (`effect_on_condition.cpp`), dimension travel (`game.cpp:9804-9930`, `npctalk.cpp:7002-7095`), death handling (`game.cpp:2895-2915`), dialogue UI effects (`npctalk.cpp`, `condition.cpp`), avatar data members (`avatar.h`), missions (`mission.cpp`), weather (`weather.cpp`), overmap specials (`overmap.cpp`), monster attitude (`monster.cpp:1767-1795`), the kill tracker and the event bus (`event.h`, emit sites). Counted avatar references per file. Reused the P1-2 bubble analysis. |
| All content (`data/json` and all 46 mod folders) | Complete pattern scan | A scanner (`08b`) parsed every JSON object and counted EOC kinds, events, death hooks, dimension travel, teleports, global variables, missions, dialogue, UI, spawns and map changes, with example sites. |
| Mods with patterns | Manual reading of the flagged sites | Sky_Island, BombasticPerks, XedraWood, Xedra_Evolved, MindOverMatter, Magiclysm, aftershock_exoplanet, Isolation-Protocol, Defense_Mode, desert_region, classic_zombies, hunvre, innawood, No_Hope, Sorcerer, Perk_melee, Limb_WIP, Personal_Portal_Storms, DinoMod, MindOverMatterNoKnacks, extra_mut_scen. |
| Mods without such patterns | Object-type composition plus scan | All others: for each I listed what object types it contains (items, monsters, mapgen, …) to confirm it adds no scripted behaviour. |

### 2.2 Checkpoint: what was NOT inspected

- **Not every site was read by hand.** The large mods have thousands of EOCs (Xedra_Evolved 1,533; MindOverMatter 1,484). I read every site in the high-risk pattern classes (death hooks, dimension travel, session and avatar events, global recurring EOCs using `u`, per-character recurring EOCs writing globals) and sampled the rest. Ratings for these mods are reliable as "at least this much work"; there may be further issues in unread dialogue chains.
- **Not inspected at all:**
  - C++ behaviour of every `get_avatar()` site: 1,335 sites, of which only the subsystems in §3 were read (classification is P1-8 work).
  - Lua or other scripting: none exists in these mods.
  - Tilesets and soundpacks.
  - Behaviour at runtime: no co-op build exists, so every multiplayer consequence is a PREDICTION built on confirmed code.
- **Not yet decided by the owner and therefore not resolved here:** shared versus per-player map knowledge, achievements, mission sharing, and the follower model.

---

## 3. Engine-level findings

Each finding covers: what happens today (CONFIRMED), why it breaks co-op (PREDICTION), who is affected, depth, and what a host-authoritative design needs.

### 3.1 One reality bubble centred on the host

- **Today:** `game::update_map( Character & )` centres the single loaded map on the avatar. Characters, monsters and items outside it are unloaded with their submaps (P1-2 §8.2; 1,601 `get_map()` uses in 160 files).
- **Co-op impact:** a player who walks away is unloaded and stops being simulated. Fires, fields and monsters near them freeze.
- **Affects:** every player not inside the host's bubble.
- **Depth:** deep architectural (P1-8).
- **Needed:** an area abstraction with one loaded region per separated player, an explicit map or area argument in simulation code, and cross-area rules.
- **Remediation:** type 5 (engine), VERY HIGH. The group-centred bubble (Q4) is a temporary mitigation, LOW–MEDIUM.

### 3.2 One active dimension for the whole game

- **Today (CONFIRMED):**
  - `travel_to_dimension()` (`game.cpp:9804-9930`) erases all non-traveller NPCs from the active list (`on_unload`), despawns every monster, saves the maps, switches the global `dimension_prefix`, clears `overmap_buffer` and `MAPBUFFER`, loads the dimension's data (weather included) and rebuilds the map around the avatar.
  - `f_travel_to_dimension` refuses any non-avatar (`npctalk.cpp:7036-7040`).
  - Travellers are NPCs within a radius that pass the content's filter (`npctalk.cpp:7045-7090`). NPC-backed players 2–4 near the host could be carried along only if they pass that filter (PREDICTION); all others are unloaded.
- **Content using it:**
  - Core: portal-storm dungeon, labyrinth, string dimension, highlands, radiosphere and cabins, the void-spider lair, Gozu "drag to hell".
  - Mods: Sky_Island (every raid), BombasticPerks (closet), MindOverMatter (oubliette).
  - Counts in `08b`: core 68, Sky_Island 3, BombasticPerks 5, MindOverMatter 6.
- **Co-op impact:**
  - A host's dimension trip pulls everyone nearby along and removes everyone else from the simulation.
  - Players 2–4 cannot trigger a trip at all; their portal attempts silently fail apart from a debugmsg, which can stall the host for ~30 s (P1-2 §9.3).
- **Affects:** all players.
- **Depth:** deep.
- **Needed:** dimensions as additional simultaneously loaded spaces (each player's area may sit in a different dimension), per-dimension overmap and weather state kept alive while any player is there, and no global prefix.
- **Remediation:** type 5, VERY HIGH. It depends on §3.1. **Interim options**, each a design decision:
  - (a) Party travel: a dimension trip moves all connected players, with consent, as a Combat-Mode-like barrier.
  - (b) Disable dimension trips in co-op sessions and gate the content.
  - (c) Allow trips only when all players are within the bubble.

### 3.3 EOC scheduling and event dispatch use the host as the world talker

- **Global recurring EOCs:** queued in `g->queued_global_effect_on_conditions` and processed only `if( you.is_avatar() )` with the avatar as `u` (`effect_on_condition.cpp:309-317`). `run_for_npcs` additionally runs them for all NPCs (`:378-387`).
- **Per-character recurring EOCs:** queued for every new character, NPCs included (`:155-177`), and processed in `Character::process_turn()` (`character.cpp:2419`). P1-2 players run `process_turn()` through `coop_players::turn_upkeep()`, so they get these.
- **EVENT EOCs** take `u` from the event's `avatar_id`/`character`/`attacker`/`killer`/`npc` field if an NPC with that id exists, otherwise the avatar (`:605-622`).
  - Events with no character field always run with the host as `u`: `avatar_moves` (sent from `avatar_action.cpp:719`, `game.cpp:7927,9801,11556`), `avatar_enters_omt` (`game.cpp:1075,11566`), `game_start` (`game.cpp:1068`), `game_begin` (`main.cpp:883`), `game_load` (`game_io.cpp:463`), `game_avatar_new` (`game.cpp:1069`, `avatar.cpp:192`), `vehicle_moves`, `u_var_changed`, `opens_portal`.
  - `opens_spellbook` is sent for the avatar by `handle_action.cpp:1880` and for NPCs only from NPC AI (`npcmove.cpp:2646`).
- **Content volume:** 91 `opens_spellbook`, 51 `avatar_enters_omt`, 49 `avatar_moves`, 45 `game_begin`, 36 `game_start`, 19 `game_load` and 8 `game_avatar_new` EVENT EOCs.
- **Co-op impact (PREDICTION):**
  - World events driven by global EOCs happen around the host only: portal-storm effects, random encounters, assassins, ambient messages, dust storms.
  - Initialisation done on session events never runs for players 2–4 (§5.2).
  - Movement-triggered mechanics never fire for players 2–4.
- **Needed:**
  - (a) Classify each global EOC as world-scoped (runs once, positions resolved per affected player or area) or per-player (runs once per player).
  - (b) A per-player join event (or re-dispatch of `game_start`/`game_begin`/`game_avatar_new` for each player character as `u`).
  - (c) Character-scoped movement events (`character_moves`, `character_enters_omt`) for every player character.
- **Remediation:** types 2 and 4. (b) and (c) are MEDIUM in C++. (a) is HIGH, because each global EOC needs a decision; the counts are in `08b`.

### 3.4 Death and revival hooks are avatar-only

- **Today (CONFIRMED):**
  - `game::is_game_over()` calls `effect_on_conditions::prevent_death()` then `avatar_death()` only for `u` (`game.cpp:2900-2910`).
  - Both functions take `get_avatar()` as the talker (`effect_on_condition.cpp:509-542`).
  - An NPC-backed player dies through the NPC path with no PREVENT_DEATH chance.
- **Content:** PREVENT_DEATH in Xedra_Evolved (7), MindOverMatter, Magiclysm, Sky_Island, aftershock, BombasticPerks, Isolation-Protocol, XedraWood, Defense_Mode (1 each). AVATAR_DEATH in core (4: portal dungeon, LIXA, vitrified, death switch), Xedra_Evolved (abyssal hunger) and aftershock (leadership switch).
- **Needed:** run PREVENT_DEATH and death EOCs for every player character as `u`; give each player a death state (spectate, respawn, revive) agreed in design.
- **Remediation:** type 2 plus design. MEDIUM engine work; the death and revival design itself is open (§7.6).

### 3.5 UI raised by content is host-only

- **Today (CONFIRMED):**
  - `f_message` returns early when the target is an NPC (`npctalk.cpp:4214`), so messages and popups for players 2–4 are dropped. `global: true` messages go to `get_player_character()`.
  - `f_query` asks only the avatar and returns `default` for anyone else (`condition.cpp:1891-1903`). An Aftershock death query and many mod confirmations therefore auto-answer for players 2–4.
  - `run_eoc_selector` builds a `uilist` without checking the actor (`npctalk.cpp:5366`). A menu triggered by player 2 (for example by a spell) opens on the host's screen and blocks the host.
  - `open_dialogue` only works with the avatar as alpha (`npctalk.cpp:4361-4368`). NPC conversation is `avatar::talk_to`.
- **Content volume:** popups: core 428, MindOverMatter 211, Sky_Island 199, Xedra_Evolved 75; EOC menus: Xedra_Evolved 54, core 36, MindOverMatter 22; talk topics: core 3,403, Xedra_Evolved 265, Sorcerer 251, aftershock 232, innawood 171.
- **Needed:** route every content UI call to the owning player's client and block only that player. This overlaps P1-3 (UI split).
- **Remediation:** type 4/5, HIGH. Without it, class menus such as Sorcerer, BombasticPerks, Perk_melee and many Xedra and MoM powers are unusable for players 2–4.

### 3.6 Player-only data structures on `avatar`

- **Today (CONFIRMED, `avatar.h`):** `active_missions`, `completed_missions`, `failed_missions`, `active_mission`, `player_map_memory`, `follower_ids`, `faction_representatives`, `starting_pets`, `points_of_interest`, `a_diary`, `calorie_diary`, `items_identified`, `snippets_read`, `save_id`.
  - `mission::assign( avatar &u )` (`mission.cpp:397`) and most mission code use `get_avatar()` (`mission.cpp:154,192,263,305,432,475,578`).
  - The kill tracker credits "the player" and followers (`kill_tracker.cpp:111,123`).
  - Each NPC holds one `op_of_u` (`npc.h:1833`): its trust, fear and value toward "you".
- **Co-op impact:** players 2–4 cannot hold missions, have no map memory or diary, no followers, and share one NPC opinion and one kill count with the host. Missions exist in Sky_Island (116), core (355), Xedra_Evolved (35), Magiclysm (39), aftershock (19) and innawood (18).
- **Needed:** a player-character type with these members (or moving them to `Character` with ownership), per-player NPC opinion (map keyed by player id), per-player kill tracking.
- **Remediation:** types 2 and 5, HIGH. This touches saves (§8).

### 3.7 Other avatar-centred subsystems

| Subsystem | Evidence (CONFIRMED) | Co-op consequence (PREDICTION) |
|---|---|---|
| Weather effects | `handle_weather_effects` targets `get_player_character()` ("Possible TODO, make npc/monsters affected", `weather.cpp:455-459`); glare likewise (`:109`); snow depth tracks the player's tile (`:1118`) | Only the host gets wet or glare; snow depth is only tracked where the host is. |
| Overmap specials and map extras | Special placement EOCs evaluated with the avatar (`overmap.cpp:2982`); same-tile map extras require the avatar's tile (`overmap.cpp:710`) | Generation conditions and visibility follow the host. |
| Monster attitude | `monster::attitude` treats the avatar as `MATT_FRIEND` for friendly monsters, NPCs only if not zombies and not `NPCATT_KILL` (`monster.cpp:1780-1793`). The Personal Portal Storms option makes portal monsters passive to **every** `is_npc()`, players 2–4 included (`monster.cpp:1770-1775`) | Pets and tamed animals behave differently for players 2–4. With Personal_Portal_Storms, players 2–4 are immune to portal-storm monsters. |
| Scent, sound markers, safe mode, monster info, vision cache z-level | P1-2 §8.2 | Monsters can only smell the host; only the host gets sound markers and safe-mode stops. |
| Overmap NPC travel and timed events | `overmap_npc_move()` near the avatar (P1-2); timed events placed at the player's position (`timed_event.cpp:415`) | Distant NPCs and timed events orbit the host. |
| Achievements and memorial | Single `stats_tracker`, `memorial_logger`; MindOverMatter gives achievements only `if u_is_avatar` (`eoc_awakening.json:22-133`) | Achievements are the host's only. A design choice, not a defect. |
| Dimension weather | Loaded per dimension on travel (`load_dimension_data`) | One weather state for the game (§3.2). |

---

## 4. EOC ownership and execution model (proposed rules)

These are the rules the content classification in §5 is measured against. They are proposals for owner review.

1. **World-scoped recurring EOC** (portal storm schedule, global difficulty timers, camp economy):
   - Runs once per world on the host simulation, independent of any player's turn.
   - Effects that target "the player" must name which players are affected: all, all in area X, or the nearest.
   - Today these run on the avatar's turn with `u` = host.
2. **Player-scoped recurring EOC** (needs, powers, per-character timers):
   - Runs once per player character. This is how non-global EOCs already work.
   - It must not write world globals. If it must, it needs an owner key (for example per-expedition) or an idempotent assignment.
3. **Delayed EOCs** belong to the character whose queue holds them (`queue_effect_on_condition`, `effect_on_condition.cpp:233-245`) or to the world queue.
   - **Disconnect:** the character keeps being simulated (Q3), so its queue keeps firing. That is consistent; no loss.
   - **Unload:** a player outside the bubble is unloaded today, so their queue freezes and fires late on reload (`load_existing_character`). With independent areas this disappears.
   - **Reconnect:** must reattach the same character object and must not call `load_new_character()` again, which re-queues every recurring EOC and would duplicate timers.
   - **Duplication risk:** any join path that re-runs `load_new_character` or re-sends `game_start` must be idempotent (most mod init EOCs check a trait first; some do not, for example Sorcerer and MoM power learning globals).
4. **Event EOCs** need a character id in the event. Avatar-only events need character-scoped equivalents (§3.3).
5. **UI calls** belong to the player in `u` (§3.5). World-scoped messages go to all players in range.
6. **Death hooks** run for the dying player character (§3.4).

---

## 5. Cross-mod content defect classes

### 5.1 Per-character recurring EOCs that change world state (run N times)

CONFIRMED list (all content, `08b` method):

| Mod | EOC | World state changed | Consequence with N characters |
|---|---|---|---|
| Sky_Island | `EOC_constantticking` (`effectoncondition/sickness_checks.json`) | global `timeawayfromhome++`, `readablepulsesleft` | The raid deadline advances once per away player per pulse: with 4 players a 9-pulse raid ends after ~2–3 pulses. |
| hunvre | `eoc_hunvre_blackout`, `eoc_hunvre_weather` (`json/effects_on_condition/ship.json`) | globals `blackout`, `current_temperature` | Station blackout and temperature change once per loaded character per interval. |
| Xedra_Evolved | `EOC_XE_MAGIC_POTENTIAL_CONDUCTS`, `xe_book_lies_carried`, `DECREASE_BERSERKER`, `EOC_DREAMSMITHS_SCORE_TIMER`, `EOC_XE_ALLOW_MAGIC_SEQUENCE` | globals `magic_potential`, `morale_book_lies`, `BERSERKER`, `DREAMSMITH_RECIPE_SCORE`, `allow_sequence` | Per-player quantities stored as world globals: players overwrite each other. |
| MindOverMatter | `EOC_RESET_TELEPATHIC_STEALING_TIMER` | global `telepathically_stole_recently` | One player's cooldown resets everyone's. |
| innawood | `innawood_milder_portal_storms` | `ps_*` globals | Idempotent assignment of the same values: harmless. |
| core | `godco_place_trader`, `godco_change_trader`, `isherwood_mission_large_damage_retreat`, `EOC_BARRY_CHECK_IF_HOME`, `EOC_nether_glass_event`, `EOC_RANDOM_HALLUCINATIONS` | map updates, story globals, spawns | Story map changes may repeat per character; hallucination spawns are per character (correct). |

Note: in vanilla these EOCs already run for every loaded NPC too. The mods rely on having few NPCs or on conditions. Co-op makes the multiplication certain.
- **Remediation:** type 6 (mod patch: key the variable per expedition or player, or move it to a world-scoped EOC), LOW each.

### 5.2 Per-character initialisation on host-only session events

CONFIRMED examples. These never run for players 2–4:

| Mod | EOC | What it sets on the character |
|---|---|---|
| Magiclysm | `EOC_MAGICLYSM_GAME_BEGIN_ADD_DEFAULT_CASTING_MODIFIERS_TRAIT` (`effect_on_conditions/spellcasting/game_begin.json`) | trait `SPELLCASTING_DEFAULT_TRAIT` (casting modifiers) |
| Magiclysm | `EOC_DRUID_SHIFTER_GIVE_FORM`, `EOC_MANA_LEECH_START`, `EOC_FANTASY_SPECIES_REMOVE_THRESHOLD_GAME_START` | profession and trait setup |
| BombasticPerks | `EOC_bombastic_perks_initialize`, `EOC_bombastic_perks_avatar_new` (`corefiles/core_eocs.json`) | perk menu trait |
| Perk_melee | `EOC_perk_ma_initialize`, `EOC_perk_ma_avatar_new` (`EOC/leveling.json`) | martial-arts perk menu trait |
| Sorcerer | `EOC_give_sorcerer_class` (`modinfo.json`) | sorcerer variables, `SORCERER` trait, opens the class menu |
| Isolation-Protocol | `EOC_ISO_ADD_TRAIT` | `iso_trait` |
| Limb_WIP | `EOC_DUMMY_LIMB_*_ADD` | `HAS_LEFT_ARM` etc. |
| aftershock | `EOC_AFS_*_RECIPE_TEACHER`, `EOC_START_SHIELD_UI` | esper recipes, shield UI variable |
| MindOverMatter | `EOC_CHECK_GAMESTART_*` (8), `EOC_MOM_WILD_TALENT_DETERMINE_TALENTS` | awakening counters, wild-talent rolls |
| Xedra_Evolved | `EOC_XE_RandEnc_Set_Initial_RandEnc_Time` (guarded `u_is_avatar`), many `game_load` migrations | encounter timer, save migrations |
| XedraWood | `EOC_XEDRAWOOD_TRADITIONAL_MINDSET`, `EOC_XEDRAWOOD_LIZARDFOLK_HAVE_NO_HAIR` | species traits |
| classic_zombies | `EOC_DDotD_initialize` | dialogue flag `flag_modded` |

- **Remediation:** type 2 at engine level: one "player character initialised" dispatch per player, with the session events re-sent with that player as `u`. MEDIUM, and it fixes all of these generically.
- **World-level init must not be repeated:** `EOC_MOM_GAMESTART_POWER_LEARNING_VARIABLES` (world globals), `EOC_VANILLA_*_WEIGHT`, No_Hope difficulty. So the dispatch needs a per-player variant, not a plain re-send.

### 5.3 Global EOCs that act on `u` (world events around the host)

CONFIRMED counts of global recurring EOCs that use `u`: core 39, Xedra_Evolved 19, MindOverMatter 11, desert_region 4, XedraWood 4, Isolation-Protocol 3, Defense_Mode 3, aftershock 2, Magiclysm 1, TEST_DATA 1. Examples:

- **Core:**
  - portal-storm effects and messages (`EOC_PORTAL_EARLY_MESSAGES`: `u_can_see`, `u_is_outside`);
  - random encounters near the Refugee Center (`EOC_RandEnc_RC_*`);
  - singularity lieutenants;
  - ambient subway and sewer messages.
  - Counter-example: `sunrise_morale_buff` sets `run_for_npcs: true` (`misc_effect_on_condition.json:311-314`), so it also reaches NPC-backed players 2–4. `run_for_npcs` is the existing engine pattern that the "for each player" iteration (R3) can build on. Of all global EOCs, 4 in core, 5 in MindOverMatter, 3 in Xedra_Evolved, 2 in aftershock and 1 in Magiclysm use it (`08b`).
- **MindOverMatter:** portal-storm awakening by distance (`EOC_PORTAL_STORM_PSION_AWAKENING_DISTANT/MEDIUM/CLOSE`): only the host can awaken from a storm; `EOC_PORTAL_EFFECTS_ACTIVE`; premonition assassins (`EOC_BANDIT_ASSASSIN*`) spawn near the host.
- **Xedra_Evolved:** random encounters (`EOC_RandEnc_*`), anathema spawning, magic weather lightning, vampire sunrise burn (`EOC_XE_VAMPIRE_ANATHEMA_BURN_IN_SUNLIGHT_AT_SUNRISE`).
- **desert_region:** dust-storm wind and field placement (`EOC_DUST_*`, `u_set_field` radius 150).
- **Isolation-Protocol:** `ISO_DANGER_CLOCK`, `ISO_DANGER_LEVEL_SPAWNER`, `ISO_REGEN_CLOCK`.
- **Defense_Mode:** `DEFENSE_MODE_WAVE_CONTROL`, caravan spawn, fortress trap.

- **Remediation:** type 3/4: each EOC is classified per §4.1; the engine offers "for each player" or "for each area" iteration (the existing `run_for_npcs` is the model). HIGH in total, LOW per EOC.

### 5.4 Global variables with per-player or per-expedition meaning

CONFIRMED (`08b` lists all names):

- **Sky_Island:**
  - Raid state is per expedition: `timeawayfromhome`, `currentpulselength`, `landing_phase`, `lengthofthisraid`, `OM_missionspot`.
  - Progression is world-shared by design: `islandrank`, `raidswon`, `bonuspulses`, `labsunlocked`.
  - Location variables `OM_HQ_origin` and `OM_temp` are a single per-world slot.
- **Isolation-Protocol:** `ISO_CURRENT_LEVEL` (one current floor for the world), `bossfight_active`, `balthazar_control`.
- **aftershock:** `party_leader_id`, `afs_leadership_act`, ship state (`your_ship_*`). The ship is shared by design; leadership is single-protagonist.
- **Xedra_Evolved:** per-player meanings stored globally (`magic_potential`, `dream_counter`, `abyssal_hunger_level`, `eater_dreamer_sequence`, `inventor_dreamsmith_sequence`, `global_you_are_seen`); world meanings (allowed-monster flags, season, weather).
- **BombasticPerks:** `closetland_last_dimension`.
- **XedraWood:** `XedraWood_RandEnc`.
- **Core:** 170 names, mostly world story state (correctly global); `dream_counter` and `global_has_seen_portal_dungeon_popup` are per-player in meaning.

- **Remediation:** type 2/3 patches: move to `u_` variables or key per party or expedition. LOW–MEDIUM per mod.

### 5.5 Teleport, dimension and location assumptions

- `u_teleport` sites (core 167, Xedra 32, MoM 17, DinoMod 12) move one character, which is correct per character. Their target searches (`u_location_variable`, `om_terrain`) are relative to the acting character, which is also correct.
- Problems come from §3.1 (the target may be outside the bubble: the player is unloaded on arrival) and §3.2 (dimensions).
- XedraWood's chirurgeon abduction teleports a player 45–250 overmap tiles away (`eoc_chirurgeons.json`).

### 5.6 `u_die` as an ending and single-protagonist hooks

- Endings implemented as `u_die` plus an end screen: core `TALK_PORTAL_STORM_WILL_IT`, Ancilla doctor; Xedra `TALK_LEAVE_THIS_WORLD`; Defense_Mode `TALK_DEFENSE_MODE_WIN`.
- Aftershock `EOC_AFS_LEADERSHIP_SWITCH` (AVATAR_DEATH) offers `take_control_menu`: switch to a follower.
- **Co-op:** a story win kills one player; the take-control mechanic conflicts with per-player identity.
- **Remediation:** type 6 plus design (what an ending means for a party). MEDIUM.

---

## 6. State ownership (where each kind of state should live)

| State | Today | Proposed owner | Notes |
|---|---|---|---|
| Sky Island raid deadline, landing, mission spot | world globals | **per expedition (party)** | A raid party is the players who travelled together. |
| Sky Island island rank, upgrades, tokens | world globals | **world (shared base)** | Shared progression is natural for a party. |
| Pocket dimensions (closet, oubliette, portal dungeon) | the whole game's active dimension | **per location**, entered by one or more players | Needs §3.2. |
| Quest and mission progress | `avatar` members | **per player**, with optional shared party missions | Design decision: who may take and complete missions. |
| Portal and dungeon state (Isolation-Protocol floor, abyssal hunger level, portal dungeon tracker) | world globals or one character | **per party or per location** | |
| Player timers and cooldowns (powers, perks, telepathic steal) | mostly `u_` vars (correct); some globals (§5.4) | **per player** | |
| Death prevention resources (lifeshield mote, time loop, lilin) | items, effects and traits on the character; hook avatar-only | **per player** | Needs §3.4. |
| Player resources and progression (mana, psionic awakening, vampire blood, perks) | per character, correct | **per player** | Initialisation needs §5.2. |
| NPC relationships | one `op_of_u` per NPC | **per NPC per player**, plus a shared faction standing | Design decision. |
| Faction standing, camps | player faction `your_followers` | **shared, with player ownership of followers** | |
| Long activities (craft, read, sleep) | per character (`Character::activity`) | **per player** | Already fine; clock rules in `04`/`06`. |
| Weather | one per dimension | **world per dimension**; effects per player | Effects need §3.7. |
| Map memory and overmap seen state | memory per avatar; overmap seen per world | **per player** memory; overmap knowledge shared or per player (design decision) | |

---

## 7. Independent locations: which systems can support several active areas

| System | Supports several areas today? | Change needed | Complexity |
|---|---|---|---|
| Map loading, active map | No: one map around the avatar | area abstraction (§3.1) | VERY HIGH |
| Monster spawning and despawn | No: despawn means outside the one bubble | per-area | HIGH |
| NPC simulation | Partly: active NPCs in the bubble, overmap travel near the avatar | per-area active lists, travel relative to every player | HIGH |
| Portal storms and regional encounters | No: global EOCs act around the host (§5.3) | world schedule plus per-player or per-area effects | HIGH |
| Weather | One state per dimension (fine); effects host-only | per-player effects | MEDIUM |
| Fires, fields, traps | Processed in the loaded map; unloaded areas frozen (fire catch-up decided Q14 #3) | per-area processing | HIGH (part of §3.1) |
| Vehicles | Processed in the loaded map; parked ones caught up | per-area; remote driver rules exist (Q13–Q15) | HIGH |
| Sound, scent, monster targeting | avatar-centred (P1-2) | per-player sources and markers | MEDIUM |
| Off-screen simulation | `on_load` catch-up per submap | unchanged per area | LOW |
| Dimensions | one active (§3.2) | several loaded at once | VERY HIGH |

Shared World Time and Action Time are unaffected. Areas share one timeline (Q11/Q12); no per-area clock is proposed.

---

## 8. Player progression and persistence

| Data | Separable today? | Risk |
|---|---|---|
| Identity | Host = `avatar` saved as `<save_id>.sav`. Players 2–4 are NPCs saved inside overmap NPC files, with no stable player identity (P1-2 §8.2) | A player's character can be unloaded with its submap, or saved as an ordinary NPC that NPC logic may later change. |
| Inventory, equipment, skills, traits, mutations, bionics, health, effects | Yes: all on `Character` | Correct per character. |
| Faction and NPC relationships | No: one `op_of_u` per NPC; one player faction | Players share one reputation. |
| Missions | No: `avatar` only | Players 2–4 cannot hold missions. |
| Achievements and kill counts | No: single trackers; kills credited to "the player or a follower" | Merged. |
| Death and revival | No: death screen and hooks for the avatar only | Players 2–4 die as NPCs. |
| Vehicle ownership and control | Ownership by faction; cruise and driving checks use the avatar (`07`) | Shared ownership; control rules decided in Q13–Q15. |
| Personal storage, pocket dimensions | Closet dimension is a per-world dimension | Two players with the closet perk would share one closet dimension id. |
| Map memory, diary | `avatar` only | Missing for players 2–4. |

- **Overwrite risks (PREDICTION):**
  - Global variables with per-player meaning (§5.4) are overwritten by whichever player acted last.
  - `save_id` and `player_map_memory` exist only for the host.
  - Aftershock's `take_control_menu` would swap the host's avatar into another character.

---

## 9. Per-mod risk assessment

Ratings follow the requested scale. "Engine-dependent" means most issues disappear with the generic engine fixes §3.3 (b, c), §3.4 and §3.5. A HIGH rating is not a removal recommendation.

| Mod | Rating | Investigation depth | Main evidence (details in §10 and `08b`) |
|---|---|---|---|
| **core (`data/json`)** | **HIGH** (engine blockers aside) | targeted reading of every pattern class | Portal-storm dungeon and other pocket dimensions (68 travel sites); 39 global EOCs on `u`; 355 missions; 4 AVATAR_DEATH; `u_die` endings. |
| Sky_Island | **CRITICAL** | manual: raid loop, death, teleports, globals | Every raid is a dimension trip (§3.2); single-expedition global state (§5.4); deadline counter multiplied (§5.1); lifeshield revival is PREVENT_DEATH (§3.4); 116 missions. |
| Xedra_Evolved | **HIGH** | manual for high-risk classes; sampled elsewhere | 7 PREVENT_DEATH (class identity: vampire, lilin, homullus, salamander, arvore, chronomancer, lucid); 23 `avatar_moves`; 19 global EOCs on `u` (encounters, anathema, sunrise burn); per-player globals; abyssal hunger dungeon (place_override + AVATAR_DEATH); 75 popups, 54 menus. |
| MindOverMatter | **HIGH** | manual for high-risk classes; sampled | Oubliette dimension travel (6); portal-storm awakening only for the host (global EOCs); 12 `game_start` init; 8 `avatar_moves`; premonition assassins around the host; 211 popups. |
| aftershock_exoplanet | **HIGH** | manual for init, death, globals | AVATAR_DEATH `take_control_menu`; `party_leader_id`; `game_begin` esper recipes; 19 missions, 232 talk topics; ship globals; jetpack `avatar_moves`. |
| BombasticPerks | **HIGH** (MODERATE without the closet perk) | manual | Closet perk = dimension travel (5 sites) and a shared closet dimension; perk init on host-only events; PREVENT_DEATH second chance; `avatar_moves` (duck and weave, percussive entry). |
| Isolation-Protocol | **HIGH** | manual for globals and clocks | Linear dungeon descent with one global floor (`ISO_CURRENT_LEVEL`); global danger and regen clocks spawning around the host; Balthazar PREVENT_DEATH; `u_die` chasm. |
| XedraWood | **HIGH** (inherits Xedra_Evolved and innawood) | manual | Chirurgeon PREVENT_DEATH abduction with long teleport and forced sleep; global random encounters around the host; species init on `game_start`. |
| Defense_Mode | **CRITICAL** for its game mode; obsolete | scan plus examples | Marked `obsolete` in its modinfo. Waves spawn relative to the host (global EOCs on `u`); single spawn point; PREVENT_DEATH; win = `u_die`; 27 world-option globals (fine as world settings). |
| Magiclysm | **MODERATE** | manual for init, death, events | Casting-modifier trait and profession setup on host-only events; 6 `avatar_moves` (earthshaper and obsolete migrations); Dust Reborn PREVENT_DEATH; no dimension travel; 16 per-character recurring EOCs (fine). Engine-dependent. |
| desert_region | **MODERATE** | manual | Dust storm fields placed around the host only (global EOC `u_set_field` radius 150); redefines core `blind`; world-level mapgen weight init (fine). |
| classic_zombies | **MODERATE** (low cost) | manual | Pile-on removal on `avatar_moves`; dialogue flag set on `game_begin` for the host only. |
| hunvre | **MODERATE** | manual | Station blackout and temperature multiplied per character (§5.1); oneirosis sleep `u_die`; ship world globals (fine). |
| innawood | **MODERATE** (engine-dependent) | scan plus sample | 18 missions, 171 talk topics (engine §3.5/§3.6); idempotent portal-storm settings. |
| No_Hope | **MODERATE** (low cost) | manual | Per-character lieutenant spawning EOC (one spawn roll per character); world difficulty init on `game_start` (fine once). |
| Perk_melee | **MODERATE** | manual | Perk-menu init on host-only events; menus through dialogue (§3.5); 3 per-character combat recurring EOCs (fine). |
| Sorcerer | **MODERATE** (engine-dependent) | manual | Class init on `game_start` (host only) opens a 251-topic menu through `open_dialogue` (avatar only). |
| Limb_WIP | **MODERATE**; obsolete | manual | Marked `obsolete`. Limb traits added on host-only `game_begin`/`game_start`. |
| MindOverMatterNoKnacks | **LOW–MODERATE** (inherits MindOverMatter) | manual | Sets world globals on `game_begin` (correct as world state); otherwise migrations and blacklists. |
| Tamable_Wildlife | **MODERATE** (engine-dependent) | type composition | 200 tamable monsters; pet attitude and commands are avatar-centred (§3.7, `monexamine.cpp` 28 avatar sites). |
| Personal_Portal_Storms | **MODERATE** (simple fix) | manual | Makes portal monsters passive to every `is_npc()`, players 2–4 included (`monster.cpp:1770-1775`). |
| DinoMod | **LOW** | manual | Sauropod multi-tile updates use per-species global re-entrancy flags set and cleared in one synchronous chain (`sauropod_special_attacks.json:466-504`): safe on one host thread; 44 delayed uses are monster-local. |
| extra_mut_scen | **LOW** | manual | Per-character mutation-gland EOCs on character events (correct). |
| deadly_bites | **LOW** | manual | Virus via character effects; 1 mission (engine §3.6). |
| Backrooms | **LOW** | type composition plus scan | Mapgen and region; one global portal-storm schedule override with an empty effect. |
| CrazyCataclysm | **LOW** | type composition | Speech, items, monsters; `GRANADE_ACT` item. |
| Generic_Guns | **LOW** | type composition | Items, recipes, migrations. |
| MA | **LOW** | type composition | Pre-generated overmap and starting-city option (world-level). |
| Megacity | **LOW** | type composition | Scenario and a default dimension layout. |
| Megafauna | **LOW** | type composition | Monsters and factions. |
| My_Sweet_Cataclysm | **LOW** | type composition | Monsters, items, gum web field. |
| MMA | **LOW** | type composition | Martial arts and techniques (per character). |
| railroads | **LOW** | type composition | Overmap and mapgen. |
| alt_map_key | **LOW** | type composition | Overmap display only. |
| TropiCataclysm | **LOW** | type composition | Monsters, terrain, mapgen. |
| Only_Wildlife | **LOW** | type composition | Monster whitelist. |
| No_NPC_Food | **LOW** | type composition | One option. Note: a co-op player who is an NPC internally must not be affected by NPC-food rules; check when players 2–4 get their own type. |
| package_bionic_professions | **LOW** | type composition | Professions, scenarios, 1 mission. |
| translate-dialogue | **LOW** (engine-dependent) | type composition | Dialogue variants; depends on §3.5. |
| Mythos-Creatures | **LOW**; obsolete | type composition | Monsters; marked `obsolete`. |
| rural_biome | **LOW**; obsolete | type composition | Region data; marked `obsolete`. |
| Rummaging | **LOW**; obsolete | type composition | Furniture; marked `obsolete`. |
| cbm_slots | **LOW**; obsolete | type composition | Only `MOD_INFO`. |
| dda | **LOW** | — | Only `MOD_INFO` (core content lives in `data/json`). |
| dda_tutorial | **NOT ENOUGH EVIDENCE** for co-op use; obsolete | type composition | A single-player tutorial scenario with 14 popup EOCs; not meaningful in co-op. |
| Standard_Combat_Tests | **NOT ENOUGH EVIDENCE** (test content) | type composition | Combat test scenarios; not player content. |
| TEST_DATA | n/a (test fixtures) | scan | Used by unit tests only. |

---

## 10. Critical and high-risk mods: evidence and remediation cost

### Sky_Island: CRITICAL; conditional support candidate

- **Evidence:**
  1. Raids use `u_travel_to_dimension` (`EOC_SKY_ISLAND_MISSION_DIMENSION_SHIFT`, `EOC_return_OM_teleport` in `effectoncondition/teleport.json`), so the whole game switches dimension (§3.2).
  2. Raid state lives in ~40 world globals (`08b`), including a single `OM_HQ_origin`.
  3. `EOC_constantticking` multiplies the deadline (§5.1).
  4. Survival on death is `EOC_youdied` (PREVENT_DEATH, `death_and_healing.json`), host-only.
  5. 116 missions (avatar-only).
- **Remediation:**
  - Party-expedition model: all players travel together.
  - The dimension engine work, or interim option (a) of §3.2.
  - Per-expedition variables (type 3).
  - Per-player death hooks (engine).
  - Missions per player or party.
- **Cost:** VERY HIGH, because it depends on §3.2. Support is realistic only after dimension support. **Exclusion candidate for the first release.** It can come back once party dimension travel exists.

### Defense_Mode: CRITICAL for its mode; obsolete

- **Evidence:** marked `obsolete` in modinfo; waves come from global EOCs relative to the host (`DEFENSE_MODE_WAVE_CONTROL`); a single `your_spawnpoint`; PREVENT_DEATH and a `u_die` win.
- **Remediation:** a mod-specific patch (type 6) to make waves target the defended base and all players. MEDIUM. **Exclusion candidate** (obsolete) unless the owner wants a co-op defense mode.

### Xedra_Evolved: HIGH

- **Evidence:** 7 PREVENT_DEATH; 23 `avatar_moves`; 19 global EOCs on `u`; per-player globals; abyssal hunger dungeon (`eocs/abyssal_hunger_eocs.json`: `place_override`, `revert_location`, AVATAR_DEATH); 54 menus and 75 popups; game-load migrations host-only.
- **Remediation:**
  - Mostly the generic engine fixes (death hooks, movement events, UI routing, per-player init).
  - Plus a mod patch for ~6 per-player globals and the encounter EOCs (classify as per-player).
  - Abyssal hunger needs per-party dungeon state.
- **Cost:** HIGH (engine-dependent), plus MEDIUM mod patch. Realistic for a later release; the core class powers work per character once the engine fixes exist.

### MindOverMatter: HIGH

- **Evidence:** oubliette `u_travel_to_dimension` (`monsters/monster_eoc_spells.json`); portal-storm awakening only for the host (`effectoncondition/eoc_awakening.json`, global); 12 `game_start` inits; 8 `avatar_moves`; premonition assassins around the host; 411 delayed uses (per character; fine under §4.3).
- **Remediation:** generic engine fixes; classify the awakening and portal-effect EOCs as per-player (type 6, LOW–MEDIUM); the oubliette needs §3.2 or a co-op fallback.
- **Cost:** HIGH overall, but mostly shared with core. Second-tier candidate.

### aftershock_exoplanet: HIGH

- **Evidence:**
  - AVATAR_DEATH `EOC_AFS_LEADERSHIP_SWITCH` with `take_control_menu` (`EOC/game_eoc.json`);
  - `party_leader_id`, `afs_leadership_act`;
  - esper recipe teaching on `game_begin`;
  - crash-start `EOC_CRASHING_SHIP_U_DIE`;
  - 19 missions, 232 talk topics.
- **Remediation:** disable leadership switch in co-op (type 6, LOW); per-player init (engine); missions and dialogue (engine).
- **Cost:** HIGH (engine-dependent). Total conversion; the shared ship fits a party.

### BombasticPerks: HIGH; MODERATE without the closet perk

- **Evidence:** closet perk dimension travel (`perkdata/closetland.json`, `closetland_paths.json`); one closet dimension per world; perk init on host-only events; PREVENT_DEATH; `avatar_moves` perks.
- **Remediation:** exclude or gate the closet perk until §3.2 (type 7 for that perk); generic init and movement fixes.
- **Cost:** MEDIUM without the closet perk.

### Isolation-Protocol: HIGH

- **Evidence:** `ISO_CURRENT_LEVEL` and other floor globals (`EOC/elevator_eoc.json`, `EOC/danger_clock_eoc.json`); global danger, regen and spawner clocks on `u`; Balthazar PREVENT_DEATH; elevator teleports.
- **Remediation:** party-scoped dungeon (all players move floors together) as a mod patch (type 3/6, MEDIUM); per-player death hooks.
- **Cost:** MEDIUM–HIGH. A good co-op fit once players share floors.

### XedraWood: HIGH (inherits)

- **Evidence:** chirurgeon abduction (`effect_on_condition/eoc_chirurgeons.json`, PREVENT_DEATH, teleport 45–250 overmap tiles, 6 h forced sleep); global random encounters on `u`.
- **Remediation:** follows Xedra_Evolved and innawood; per-player encounter scheduling.
- **Cost:** HIGH.

### Core content: HIGH

- **Evidence:** portal-storm dungeon and nether dimensions (§3.2); global EOCs on `u` (portal storms, random encounters, sunrise morale); 355 missions; endings via `u_die`.
- **Remediation:**
  - The engine program (§3).
  - For the first release: gate the dimension content, using option (b) or (c) of §3.2.
  - Classify the 39 global `u` EOCs.

---

## 11. Remediation strategy and complexity

| # | Problem | Approach (types 1–7) | Complexity | Unblocks |
|---|---|---|---|---|
| R1 | Single bubble | 5 engine (areas), interim group-centred bubble | VERY HIGH (interim LOW–MEDIUM) | independent exploration |
| R2 | Single active dimension | 5 engine; interim party travel, or gate content | VERY HIGH (interim MEDIUM) | Sky_Island, core nether, closet, oubliette |
| R3 | Global EOCs run on the host | 4 engine iteration helpers plus 3/6 per-EOC classification | HIGH total | portal storms, encounters, weather effects |
| R4 | Host-only session events | 2 engine per-player join dispatch, idempotent | MEDIUM | init for Magiclysm, BombasticPerks, Perk_melee, Sorcerer, MoM, aftershock, XedraWood, Isolation-Protocol, Limb_WIP |
| R5 | Avatar-only movement events | 2 engine character-scoped events | MEDIUM | 49 `avatar_moves` and 51 `avatar_enters_omt` EOCs |
| R6 | Avatar-only death hooks | 2 engine plus death design | MEDIUM (+ design) | 13+ revival mechanics |
| R7 | UI to the host only | 4/5 engine UI routing (with P1-3) | HIGH | class menus, dialogue, queries, popups |
| R8 | Avatar-only progression data | 2/5 player-character type and saves | HIGH | missions, map memory, NPC opinion |
| R9 | Per-character EOCs writing world state | 6 mod patches | LOW each | Sky_Island, hunvre, Xedra_Evolved, MoM |
| R10 | Per-player globals | 2/3 mod patches | LOW–MEDIUM per mod | Sky_Island, Isolation-Protocol, Xedra_Evolved, aftershock |
| R11 | Single-protagonist endings and leadership | 6 plus design | MEDIUM | core, Xedra, aftershock, Defense_Mode |
| R12 | Monster attitude, scent, sound, weather effects for players 2–4 | 1/2 engine | MEDIUM | correctness everywhere; Personal_Portal_Storms (LOW: check "not a player character" instead of `is_npc()`) |

---

## 12. Future multiplayer test scenarios (not implemented)

Each scenario is written so a host-authoritative build can check it with scripted clients (P1-4 bot clients).

| # | Scenario | Setup | Expected outcome after fixes |
|---|---|---|---|
| T1 | Two players in separate locations | P1 in town A, P2 > 10 overmap tiles away, independent areas | Both simulated; monsters near P2 act; no entity simulated twice; P2 not unloaded. |
| T2 | Two players trigger the same event | Both cross the same lab security EOC (`avatar_enters_omt` → character event) | It fires once per player if per-player; once per world if world-scoped; no duplicate map updates. |
| T3 | Disconnect during a delayed event | P2 schedules a 30 min delayed EOC, then disconnects | The character stays simulated (Q3); the EOC fires once at the scheduled time with P2 as `u`; the message is stored for P2. |
| T4 | Host disconnect or session end | Save and terminate with all 4 players | Each player character saved under a stable player identity; on reload, no duplicate recurring EOCs (`load_existing_character`, not `load_new_character`). |
| T5 | Death and revival | P2 with a lifeshield mote (Sky Island) or vampire mist (Xedra) dies | P2's PREVENT_DEATH EOCs run with P2 as `u`; the host is unaffected; without a revival item, P2 enters the agreed death state. |
| T6 | Same mechanic used simultaneously | P1 and P2 both run Sky Island-style raid pulses, or both use psionic powers | Counters per player or expedition; one player's cooldown never resets another's (`telepathically_stole_recently`). |
| T7 | Pocket dimension split | P1 enters the closet dimension, P2 stays outside | P2's world is not unloaded; P2 is not moved; P1 returns to the right place. Until R2: the trip is refused or the party travels together, as decided. |
| T8 | Multiple independent expeditions | Two parties on separate Sky Island raids or portal dungeons | Separate deadlines, separate dungeon floors and trackers; no shared `OM_HQ_origin` overwrite. |
| T9 | Reconnecting players | P3 drops and rejoins twice | Same character; no re-initialisation (perk menu not granted twice; MoM power learning globals unchanged); queued EOCs not duplicated. |
| T10 | Four players on one system | All 4 in one portal storm and one NPC dialogue | Storm effects and messages reach each affected player; dialogue UI only on the speaking player's client; NPC opinion per player as designed. |
| T11 | UI routing | P2 casts a spell that opens `run_eoc_selector` | The menu appears for P2 only; the host is not blocked. |
| T12 | Initialisation | Start a world with Magiclysm, BombasticPerks, Perk_melee, Sorcerer; P2–P4 join | Each player gets `SPELLCASTING_DEFAULT_TRAIT`, perk menus, and sorcerer setup exactly once. |
| T13 | Movement events | P2 walks with duck-and-weave or a jetpack | `avatar_moves`-based perks work for P2. |
| T14 | Personal Portal Storms | Option on; P2 in a storm | Portal monsters treat P2 as a player, not as an NPC to ignore. |

---

## 13. Recommended mod support priorities for the first playable release

Proposed, for owner decision.

1. **Tier 1 (support at first release; engine work R1 interim, R4, R5, R6, R7 partial, R12):**
   - Core content with the dimension content gated (portal-storm dungeon, labyrinth, string dimension, highlands, void lair) until R2.
   - LOW-rated content mods: Generic_Guns, Megafauna, My_Sweet_Cataclysm, TropiCataclysm, CrazyCataclysm, MMA, railroads, alt_map_key, MA, Megacity, Only_Wildlife, No_NPC_Food, deadly_bites, extra_mut_scen, package_bionic_professions, DinoMod, Backrooms.
   - Low-cost MODERATE mods with small patches: classic_zombies, desert_region, hunvre, No_Hope, Personal_Portal_Storms.
   - **Magiclysm** (moderate, engine-dependent; no dimension travel).
2. **Tier 2 (after R3, R7, R8 and the mod patches):** MindOverMatter (+ NoKnacks), Xedra_Evolved, XedraWood, innawood, BombasticPerks (closet perk gated), Perk_melee, Sorcerer, Tamable_Wildlife, aftershock_exoplanet, Isolation-Protocol, translate-dialogue.
3. **Tier 3, conditional (after R2 dimension support):** Sky_Island; the BombasticPerks closet; the MindOverMatter oubliette; core dimension content.
4. **Not targeted for co-op:** Defense_Mode, Limb_WIP, Mythos-Creatures, rural_biome, Rummaging, cbm_slots (all marked obsolete); dda_tutorial (obsolete, single-player tutorial); TEST_DATA and Standard_Combat_Tests (test content). These are exclusion candidates because of their obsolete or test status, not because of their mechanics. Defense_Mode could be revisited as a co-op mode later.

---

## 14. Remaining uncertainties

- **Representation of players 2–4.** All "NPC-backed" consequences assume the P1-2 representation. A dedicated player-character class would remove several issues (for example `is_npc()` checks) and create others (every `is_npc()` and `is_avatar()` branch needs a third case).
- **Unread sites in the largest mods** (§2.2). The ratings are lower bounds.
- **No runtime evidence.** Predicted behaviours need the T1–T14 tests.
- **Open design decisions:**
  - shared versus per-player missions, map knowledge, achievements and NPC reputation;
  - death and revival in co-op;
  - party dimension travel versus per-player dimensions;
  - what a story ending means for a party.
- **Clock interactions:** none found that contradict the approved clock decisions. Encounter pacing (Sky Island raid, portal dungeon) remains an open clock decision (`08a`).

---

## 15. Clock audit follow-up (separate)

See `08a_unresolved_clock_rereview.md`:
- 89 rows reviewed: 83 MANUALLY REVIEWED PROPOSAL, 6 UNRESOLVED (Sky Island raid timer ×5, portal-dungeon escalation ×1). No approvals.
- The Xedra time-manipulation flag from `07c` is resolved by evidence; owner confirmation is requested.

---

**Follow-up:** P1-3 (`P1-3_player_foundation.md`) implements the engine foundations for R4 (per-player join setup), R5 (movement events for remote players), R6 (PREVENT_DEATH for remote players; AVATAR_DEATH not yet) and part of R7 (content messages, queries and EOC menus routed to a per-player UI sink). It also adds the player identity and lookup layer. The findings above are unchanged as a record.
