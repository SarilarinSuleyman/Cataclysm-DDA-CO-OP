# P1-3: per-player engine foundation

- **Branch:** `proto/p1-3-player-foundation`, cut from `proto/p1-2-multiplayer-simulation` at `07d6c143` (one branch per prototype, plan rule 0.1). Local only; not pushed or merged.
- **Scope change:** the plan described P1-3 as a "decide/execute UI split spike" (`03` §P1-3). The owner redefined P1-3 on 2026-11-29 as the minimum per-player engine foundation needed before P1-4. That spike (menus on snapshots, atomic intents for pickup, examine, craft) is **not** done here; its content-UI part (requests addressed to a player) is covered by §4.
- **Inputs:**
  - `P1-2_multiplayer_simulation.md`: players 2–4 are registered `npc` objects; the host is the `avatar`.
  - `08_multiplayer_compatibility_audit.md` §3.3–§3.6: host-only session and movement events, host-only death hooks, host-only content UI.
- **Not changed:** the clock model (World Time, Action Time, fast-forward, Combat Mode timing), saves, networking, dimensions, mod content and game data.
- **Feature gating:** everything below is inert until at least one remote player is registered (`coop_players::multiplayer_active()`). No option or JSON changes; single-player behaviour is unchanged (§7, test F).

---

## 1. Summary

| Requirement | Result |
|---|---|
| Four distinct player identities | Done. Slots 1–4: host = slot 1 (the avatar), remote players = slots 2–4 (registered `npc` objects). A fifth player is refused. |
| Lookup never falls back to the host | Done. Lookup by slot or `character_id` returns `nullptr` / slot 0 for anything that is not a player. |
| Player-targeted events | Done for session setup, movement and delayed/recurring EOCs. Death hooks: PREVENT_DEATH only (§5). |
| Player-targeted UI | Done for content messages, yes/no queries and EOC menus, through a sink interface for the future network layer. |
| Remote death ≠ session death | Done. A remote player's death is recorded per player; the world continues. Host death still ends the session (vanilla). |
| Single-player intact | Done. Tested; full upstream suite: only the 4 known upstream failures (§8). |
| P1-2 regressions pass | Done: all 9 P1-1/P1-2 test cases and 1,296 assertions unchanged. |
| New tests pass | 6 test cases, 201 assertions, two seeds. |
| Performance | Turn-time means within noise; per-player phase cost +~45 µs per remote movement event; data load time unchanged (§9). |

---

## 2. Player identity and lookup (`src/coop_players.{h,cpp}`)

- **Identity:**
  - `slot` 1 = host, 2–4 = remote players: the stable player number later networking uses.
  - `character_id` remains the in-world identity.
  - `player_info { slot, id, is_host, state }`.
- **Registration:**
  - `add_player( npc &, intent_source *, int slot = 0 )` takes the lowest free slot (2–4) or a requested one and returns the slot, or 0 when full or taken.
  - Re-registering a known id keeps its slot. `remove_player` frees the slot.
- **Lookup:**

  | Function | Returns |
  |---|---|
  | `slot_of( id )` | 1 for the avatar's id, 2–4 for a remote player, otherwise 0 |
  | `find_player( slot )`, `find_player( id )` | the character, or `nullptr` (never the host by fallback) |
  | `active_players()` | host plus remote players, ordered by slot; dead players included |
  | `is_player_character( c )` | true for the avatar and registered players only |
  | `multiplayer_active()` | true while any remote player is registered |

- **Cost:** a `std::map` of at most 3 entries. Lookup of a remote player's object uses `g->find_npc()`, the same call P1-2's tick already makes. There are no per-frame scans of entities.
- **Life state:** `life_state { alive, dead }` per slot. The host's state is derived from the avatar; remote players' state is recorded in the registry (§5).

---

## 3. Player-targeted events (`src/coop_events.{h,cpp}`)

### 3.1 Problem (from `08` §3.3)

Session events (`game_start`, `game_begin`, `game_load`, `game_avatar_new`) and movement events (`avatar_moves`, `avatar_enters_omt`) carry no character, so their EOCs always run with the host as `u`. Mods use them to set up each character (Magiclysm's casting trait, BombasticPerks and Perk_melee menus, the Sorcerer class, …), so players 2–4 were never set up.

### 3.2 Mechanism

- `dispatch_for_player( event, who )` runs the EVENT EOCs for that event with `who` as `u` and the event's data as context.
  - It does **not** go through the global event bus, so achievements, statistics and the host's own EOCs are not triggered a second time.
- `on_player_joined( who, new_character | loaded_character )` sends the per-character setup a host would get:
  - new character: `game_start`, `game_avatar_new` (with the player's id and name), `game_begin`;
  - loaded character: `game_load`, `game_begin`.
  - Only remote players are accepted; the host keeps the vanilla path.
- `notify_player_moved( who, old_pos )` sends the `avatar_moves` equivalent for the player who moved.
  - When the overmap tile changes, it also sends `avatar_enters_omt` and runs the terrain's exit and entry EOCs.
  - It is called from `coop_players::tick()` when an intent changed the player's position (one position comparison per player per tick).
- **Delayed and recurring EOCs:** no change was needed.
  - Per-character queues already belong to their character (`queue_effect_on_condition`) and run in `Character::process_turn()`, which P1-2 calls for remote players.
  - A test confirms a delayed EOC fires for its owner only.
  - Global recurring EOCs still run once, for the host (world-scoped by definition).

### 3.3 Safety policy: only player-scoped EOCs run for a single player

Re-sending session events blindly would repeat world-level work for every joining player. For example, hunvre resets its station state on `game_begin`, Aftershock relocates its spaceport, and core re-sets map-generation weights.

- **Rule:** an EOC is run for a single player only when it is **player-scoped**.
- **Classification:** made from the JSON when the EOC is loaded (`note_eoc_definition`, one-line hook in `effect_on_condition::load`).
  - It walks a *copy* of the JSON object, so the original's unknown-field checks are unaffected.
  - An EOC is **world-scoped** when it contains any of:
    - an effect that changes shared state: `global_val`, `mapgen_update`, `place_override`, `revert_location`, spawns (`u_/npc_spawn_monster`, `u_/npc_spawn_npc`), fields (`u_/npc_set_field`), `u_travel_to_dimension`, `custom_light_level`, `transform_radius`, missions (`assign_mission`, `finish_mission`), `take_control(_menu)`, `set_queue_effect_on_condition`, `u_/npc_set_special`;
    - a `math` assignment to a world global. This uses the same scoping rule as `math_exp_impl::new_var()`: `u_`, `n_`, `v_` and a leading `_` are not globals.
  - References to other EOCs by id are followed transitively; one world-scoped callee makes the caller world-scoped. Unknown ids count as world-scoped.
- **Performance:** a per-event-type cache of the player-scoped EOC ids is rebuilt only when a definition changes, so a dispatch does not scan all EOCs.
- **Result on real content** (hidden `[coop_p13_report]` test with Magiclysm, MindOverMatter, Xedra Evolved, BombasticPerks, Perk_melee, Sorcerer and classic_zombies loaded): **130 player-scoped, 38 world-scoped** session, movement and PREVENT_DEATH EOCs.

| EOC | Classification | Why |
|---|---|---|
| `EOC_MAGICLYSM_GAME_BEGIN_ADD_DEFAULT_CASTING_MODIFIERS_TRAIT` | player | adds a trait to `u` |
| `EOC_bombastic_perks_initialize`, `EOC_perk_ma_initialize`, `EOC_give_sorcerer_class`, `EOC_DDotD_initialize` | player | per-character setup |
| `EOC_CHECK_GAMESTART_BIOKIN` (MoM), `EOC_perk_duck_and_weave`, `EOC_EARTHSHAPER_DANGERSENSE_CHECKER` | player | `u` variables, effects |
| `EOC_DUST_REBORN`, `EOC_VITAKINESIS_RETURN_FROM_DEATH`, `EOC_LILIN_PREVENT_DEATH_INITIATE`, `EOC_PERK_SECOND_CHANCE_PREVENTION` | player | revival of `u` |
| `EOC_VANILLA_*_WEIGHT`, `EOC_START_BALTHAZAR_COUNTERS`, `EOC_MOM_GAMESTART_POWER_LEARNING_VARIABLES` | world | write world globals |
| `lab_security_check` (`avatar_enters_omt`) | world | `mapgen_update` |
| `EOC_last_breath_mist` (Xedra vampire revival) | world | stores a position in a global variable |

- **Known limits of the heuristic** (§10):
  - It is conservative: `EOC_last_breath_mist` is excluded although its main purpose is per-character.
  - Effects with indirect world impact that are not on the token list would be misclassified as player-scoped.
  - EOCs guarded by `u_is_avatar` are player-scoped but their condition fails for remote players (Xedra `EOC_XE_RandEnc_Set_Initial_RandEnc_Time`).

---

## 4. Player-targeted UI (`src/coop_ui.{h,cpp}`)

- **Problem (from `08` §3.5):**
  - content messages for a non-avatar were dropped (`npctalk.cpp` `f_message`);
  - `u_query` answered its default without asking (`condition.cpp` `f_query`);
  - `run_eoc_selector` opened its menu on the host's screen.
- **Mechanism:** a `ui_request { kind (message, query_yn, menu), slot, text, msg_type, popup, default_answer, allow_cancel, options }` addressed to the target player's slot, delivered to a `ui_sink`.
  - The sink is the seam for P1-4+: a networked sink sends the request to the player's client.
  - The **default sink** keeps a per-slot inbox and answers queries and menus with the content's default: the same answer vanilla gives today when `u` is not the avatar. So the world never blocks on a remote player.
  - Tests install a recording sink.
- **Engine hooks** (each returns to the vanilla path for the host and in single-player):

  | Hook | Change |
  |---|---|
  | `npctalk.cpp` `f_message` | A registered remote player is a valid target. The message, including popups and interrupt popups, goes to `route_message` instead of the host's log or popup. The two `store_in_lore` sites now check `as_avatar()`, because they would have dereferenced `nullptr` for an NPC-backed target. |
  | `condition.cpp` `f_query` | For a remote player the question goes to `route_query_yn`; the sink's answer is used. |
  | `npctalk.cpp` `run_eoc_selector` | For a remote player the built `uilist` goes to `route_menu` instead of `uilist::query()`; the chosen entry is executed as before. |

- **Menu routing has a UI-neutral core** (options in, choice out) that the tests call, and a `uilist` adapter used by the selector. `uilist` cannot be constructed in test mode, and the selector has its own test-mode branch.
- **Not routed** (§10):
  - C++ `add_msg` / `query_yn` / `uilist` calls outside content effects;
  - `open_dialogue` and NPC conversation;
  - `global: true` messages (world messages still go to the host);
  - the distraction or activity cancel of interrupt popups.

---

## 5. Death handling foundation

- **Separation:**
  - A remote player's death is recorded per player in the registry (`life_state::dead`). The slot and identity are kept.
  - The session's game-over decision (`game::is_game_over()`, returned by `game::do_turn()`) still looks only at the host avatar, as in vanilla. A remote death never ends the session.
- **Hook:** at the start of `npc::die()`, `coop_events::on_player_character_dying( *this, killer )` runs for registered remote players:
  1. It runs the **player-scoped PREVENT_DEATH** EOCs with the dying player as `u` (vanilla runs them only for the avatar).
  2. If one revives the player, `npc::die()` returns, as for the avatar.
  3. Otherwise the player is marked dead, and vanilla NPC death continues: `NPC_DEATH` EOCs, the `character_dies` event, corpse and items.
- **Not done** (design decisions pending, `08` §3.4):
  - AVATAR_DEATH EOCs are not run for remote players. Examples include Aftershock's `take_control_menu` and the portal-dungeon death, which travels dimensions.
  - No respawn, revival or spectator mode. The dead player's NPC object is removed by the normal cleanup; the registry remembers the slot as dead.
  - Host death still ends the session; host migration or spectating are not designed.

---

## 6. Files changed

| File | Kind | Lines |
|---|---|---|
| `src/coop_players.h`, `src/coop_players.cpp` | co-op (P1-2 file) | +197 / −5 |
| `src/coop_events.h`, `src/coop_events.cpp` | new | 555 |
| `src/coop_ui.h`, `src/coop_ui.cpp` | new | 279 |
| `tests/coop_player_foundation_test.cpp` | new | 467 |
| `src/effect_on_condition.cpp` | upstream hook | +2 |
| `src/npc.cpp` | upstream hook | +5 |
| `src/condition.cpp` | upstream hook | +9 / −2 |
| `src/npctalk.cpp` | upstream hooks (message, lore null-check, selector) | +15 / −4 |
| `docs/coop/P1-3_player_foundation.md` | this report | — |

Upstream files: 31 lines added and 6 removed, in 4 files. Each hook carries a `co-op P1-3` comment; the two `store_in_lore` null-checks belong to the message hook.

---

## 7. Tests

`tests/coop_player_foundation_test.cpp`, tag `[coop_p13]`:

| Test | Requirement | What it checks |
|---|---|---|
| `coop_p13_two_players_have_distinct_identities` | A | host + player 2: distinct ids and positions, slots 1 and 2, independent retrieval, `active_players()` |
| `coop_p13_four_players_lookup_never_falls_back_to_host` | B | 4 players: slots 2–4, distinct ids, no lookup returns the host; a fifth player is refused; unknown ids, empty slots and slot 0/5 return nothing; slot reuse after removal |
| `coop_p13_player_specific_events_target_that_player` | C | setup event runs for player 2 only (not the host or player 3); a global-writing setup EOC is skipped; transitive classification; delayed EOC fires for its owner; movement event targets the mover |
| `coop_p13_player_targeted_ui_requests` | D | `u_message` and `u_query` raised for player 2 arrive at slot 2 (default inbox and recording sink); menu answered by player 2's channel; invalid and disabled choices cancel; the host's UI is never routed |
| `coop_p13_remote_death_does_not_end_the_session` | E | player 2 dies: dead state, slot kept, host and players 3 and 4 alive, `do_turn()` keeps returning "not over"; player 2's own PREVENT_DEATH revives player 2 only |
| `coop_p13_single_player_is_unchanged` | F | no registry: host-only lookups, content UI for an ordinary NPC still dropped or defaulted, an ordinary NPC dies as before and is not tracked, the avatar's game-over flow untouched |
| `coop_p13_classification_report` (hidden) | — | prints the classification of the loaded content (§3.3) |

---

## 8. Test results

| Run | Command | Result |
|---|---|---|
| New tests | `./tests/cata_test --rng-seed 20261129 "[coop_p13]"` (also seed 7) | **All passed: 201 assertions in 6 test cases** (both seeds) |
| P1-2 regression (G) | `"[coop_players]"` | All passed: 215 assertions in 2 test cases (unchanged) |
| P1-1 regression (G) | `"[coop_clock]"` | All passed: 1,081 assertions in 7 test cases (unchanged) |
| Ordering | `"[coop_p13],[coop_players],[coop_clock]"`; `"[coop_p13],[gates],[coop_players]"` | All passed (1,497 and 485 assertions) |
| Full upstream suite, all co-op options off | `./tests/cata_test --rng-seed 20261129` | **2,285 test cases: 2,281 passed, 4 failed** (34,172,476 of 34,172,483 assertions; 28 min 25 s). The 4 failures are the known order- and seed-dependent upstream ones: `memorials`, `available_reloadables`, `monster_speed_description`, `achievements_tracker` (same list as the P1-1 and P1-2 gates). **No new failure.** |

---

## 9. Performance

Same container and build as P1-0 to P1-2 (`make RELEASE=1 LOCALIZE=0 TILES=0`, `-O2 -g1`, 4 vCPU). Baseline is the P1-2 test binary, saved before the rebuild. Each run was sequential.

| Measurement | P1-2 | P1-3 |
|---|---|---|
| Data load, core data (3 runs) | 27.87 / 24.80 / 24.88 s (mean 25.85) | 27.56 / 24.21 / 25.89 s (mean 25.89) |
| Data load with Magiclysm + MindOverMatter + Xedra Evolved (2 runs) | 32.71 / 30.97 s | 32.16 / 31.63 s |
| `[coop_bench_mp]` B_walk, 4 players, 5 h/day, 20 s: turn compute mean / p99 (2 runs) | 8.7 / 13.4 ms; 9.6 / 20.5 ms | 8.7 / 22.0 ms; 8.0 / 23.1 ms |
| B_walk player phases per turn (3 remote walkers, 70 moves) | 509 / 427 µs | 648 / 580 µs |
| `[coop_bench_mp]` D_mixed_actions, 4 players, 5 h/day: turn compute mean (2 runs) | 7.9 / 8.4 ms | 7.7 / 8.2 ms |
| D_mixed player phases per turn | 451 / 630 µs | 575 / 591 µs |
| Late ticks over 10 ms, over-budget turns (all runs) | 0, 0 | 0, 0 |

Command: `COOP_BENCH_PLAYERS=4 COOP_BENCH_HOURS=5 COOP_BENCH_SECONDS=20 ./tests/cata_test --rng-seed 20261128 "[coop_bench_mp]" -c <scene>`.

- **Data load:** no measurable change from the load-time classification.
- **Turn time:** means are within run-to-run noise. The p99 values are single maxima of ~21 turns (P1-2 §3) and vary as much between P1-2 runs.
- **Movement events:** the player phase cost rises by about 0.15 ms per turn in the walk scene. That is roughly 45 µs per remote movement event: one cached lookup plus activating the player-scoped `avatar_moves` EOCs, whose conditions are evaluated. Against a 1,000 ms turn budget it is negligible; with mods that add many movement EOCs it grows linearly with their number.
- **No new per-frame scans:** lookups touch the ≤3-entry registry; dispatch uses the per-event cache.

---

## 10. Known limitations

1. **Identity is not persisted.** The slot registry lives in memory. Remote players are still saved as ordinary NPCs (P1-2 §8.2), with no saved slot mapping. P1-4 or the save work must store slot ↔ `character_id`.
2. **Join setup is explicit.** `on_player_joined()` must be called by the future join flow (new or loaded character). `add_player()` does not call it, so that reconnects do not re-run setup.
3. **World-scoped EOCs keyed on avatar events are not run for remote players.** This is by design, but some are content that should react to any player. Example: `lab_security_check` on `avatar_enters_omt`. Classifying them as "for each player" or "once per world" is a content decision (`08` §5.3).
4. **Movement events come only from intent-driven moves** in `coop_players::tick()`. Teleports, vehicle movement and being shoved do not emit them; vanilla also sends `avatar_moves` only from some paths.
5. **Death:** no AVATAR_DEATH for remote players, no revival, respawn or spectator mode, and host death still ends the session.
6. **UI:** only content effects are routed (§4). C++ messages, prompts and menus, NPC dialogue and `open_dialogue` remain host-only. Queries are answered synchronously (default sink: default answer); asynchronous network answers need an intent round-trip later.
7. **Classification is a heuristic** (§3.3): conservative, with one known false world classification. Because of the token list it cannot catch every indirect world effect.
8. **The single bubble still applies.** A remote player outside the host's bubble is unloaded; `find_player()` then returns `nullptr` for that slot.
9. **Other avatar-only systems from `08` §3.6–§3.7 are unchanged:** missions, NPC opinion, map memory, weather effects, scent, monster special-casing.

---

## 11. Guardrails and reuse

- **Multi-area guardrails** (reconciliation §D): no new host-centred or bubble-centred assumption. Lookups are by identity. The only bubble dependency is `g->find_npc()` (an unloaded remote player resolves to `nullptr`), which is inherited from P1-2.
- **Third-party code:** none reused.

---

## 12. Blockers before or during P1-4

| # | Blocker | Needed for |
|---|---|---|
| 1 | Persist the player identity (slot ↔ `character_id`) and the remote player characters across save and load | reconnect, session restore |
| 2 | A join flow that calls `on_player_joined()` once per new or loaded character | per-character mod setup |
| 3 | A transport for intents and `ui_request`/answers (P1-4 scope); asynchronous answers through intents | remote input and UI |
| 4 | C++ modal UI (pickup, examine, craft, …) still runs on the host: the original P1-3 UI-split spike | most interactive actions of players 2–4 |
| 5 | Single bubble | independent exploration (P1-8) |

**P1-4 readiness:** P1-4's scope (transport abstraction, headless simulation process, bot clients) can start on this foundation. It provides:
- stable slots and lookups for addressing players;
- the `intent_source` seam (P1-2) for input;
- the `ui_sink` seam for output.

Blockers 1 and 2 are small and can be part of P1-4's session handling. Blockers 4 and 5 do not block a single-area bot-client prototype but block real play. Starting P1-4 needs the owner's approval (plan rule 0a.2).
