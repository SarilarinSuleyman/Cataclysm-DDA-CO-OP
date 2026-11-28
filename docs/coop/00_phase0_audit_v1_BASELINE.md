# Phase 0 — Architecture Audit: Real-Time 8-Player Co-op CDDA

Baseline audited: CleverRaven/Cataclysm-DDA master @ 5ade8a3 (2026-11-28), read-only shallow clone.
No source files were modified. The project was built (curses, RELEASE) and a test subset was run to confirm the baseline is sound.

## 0. Scope notes and gaps

- **"Existing CDDA Co-op implementation": not found.** GitHub searches ("cdda coop", "cdda co-op", "cdda multiplayer", "cataclysm coop", "Cataclysm-DDA multiplayer", "cataclysm netplay", and others) returned nothing relevant. The only hit was Miigon/Cataclysmulti, last updated 2016 with 0 stars. Upstream contains **no networking code at all**. If you have a specific repository in mind, please send its URL; that part of the audit is still open.
- **EOS docs** were read from dev.epicgames.com: overview, Connect, client policies, identity providers, Lobby, Sessions vs Lobbies, P2P, platforms, firewall, and SDK conventions/limits. Items I could not confirm are marked **UNCONFIRMED**.
- **Not measured yet:** host CPU cost per turn with 8 characters, bandwidth, and memory. These need Phase 1 prototypes. No numbers below are invented.

## 1. How deeply turn-based logic is embedded

The turn model is not one module; it is the spine of the program.

| Coupling marker (src/, 474 .cpp files, ~638k lines) | Occurrences | Files |
|---|---|---|
| `get_avatar()` / `get_player_character()` (single-player singleton) | 1,317 | 166 |
| `get_map()` (single reality bubble) | 1,597 | 160 |
| Blocking modal UI (`query_yn`, `popup`, `uilist`) | 1,304 | 137 |
| `add_msg` (one global message log) | 1,713 | 88 |
| `calendar::turn` reads | 1,051 | 155 |
| `_turns` duration literals | 656 | 101 |
| `mod_moves` / `set_moves` / `get_moves` (action-point economy) | 552 | 65 |
| `is_avatar()` / `is_player()` branches | 395 | 78 |
| `g->` global game state | 1,291 | 153 |

Key structural facts, verified in code:

1. **Time unit.** One turn equals one second of game time (`calendar.h`). Speed 100 means 100 moves per turn, and walking costs about 100 moves, so roughly 1 tile per second.
2. **The main loop blocks on the human.** In `game::do_turn()` (`src/do_turn.cpp:536`), the world advances one turn, then `while( u.get_moves() > 0 ) handle_action();` waits for keyboard input. Monsters, NPCs, fields, vehicles and items only advance after the avatar spends its moves. `main.cpp:884` is simply `while( !g->do_turn() ) {}`.
3. **One avatar.** `game` owns exactly one `pimpl<avatar> u_ptr` and one `pimpl<map> map_ptr` (`game.h:1167-1169`).
   - The class hierarchy is `Creature → Character → {avatar, npc}` and `Creature → monster`. This helps: remote players can be modelled as `Character`s.
4. **One reality bubble that follows the avatar.**
   - `MAPSIZE = 11` submaps × 12 tiles gives a 132×132-tile active area, about 60 tiles in radius (`map_scale_constants.h`).
   - `game::update_map()` (`game.cpp:10270`) shifts the whole map, monsters and NPCs whenever the single avatar leaves the central submap.
   - Anything outside the bubble is frozen or abstracted on the overmap.
5. **Game logic calls UI mid-action.**
   - `iexamine.cpp` has 132 modal-UI calls and `iuse.cpp` has 89. Examining furniture or using an item opens a menu inside the simulation code path, and the world is stopped while it waits.
6. **Player-centric subsystems.**
   - Scent is laid only from `u.pos` (`do_turn.cpp`).
   - Sound markers, morale, body temperature and weather effects are processed explicitly for `u`; NPCs get separate code paths.
   - Monster and NPC AI references the player singleton directly (`monmove.cpp` 10 times, `npcmove.cpp` 33, `monattack.cpp` 29).
7. **Time skips.**
   - Waiting, sleeping, reading and crafting loop `do_turn()` without input, so hours pass in seconds of wall-clock time.
   - There are 140 activity types in `data/json/player_activities.json`, and many last minutes to hours of game time.
8. **Saving.**
   - `game::save()` (`game_io.cpp`) writes about 10 separate files: player, factions/NPCs, maps, zones, uistate, and others.
   - Each file is written via a temp file and rename (`ofstream_wrapper`), so single files are safe.
   - The save as a whole is not transactional: a crash between files can leave the save inconsistent.
9. **Content.**
   - There are 6,770 JSON files and 46 in-repo mods. Mods are pure JSON; there is no scripting language.
   - Timing is expressed in JSON as moves and durations: `"moves"` appears 2,159 times, `"time"` 11,885, `"move_cost"` 1,881, `"attack_cost"` 287, `"cooldown"` 2,091.

**Answer to "are some systems inseparable from global turn advancement?" Yes, three are:**
- **The single reality bubble.** All local simulation is anchored to one position.
- **Blocking UI inside the simulation code paths.**
- **Time-skipping activities.** Sleep and long crafts assume one player controls the clock.

None of these can be fixed system by system. Each needs an architectural decision, covered below.

## 2. Systems convertible with limited changes

These already run as per-turn updates inside `do_turn`, independent of input, and keep working if the turn is driven by a clock instead of by input:
- weather, temperature and the calendar
- fields: fire, smoke, gas (`map::process_fields`)
- item processing and rot (`map::process_items`)
- explosions and the falling-object pass
- vehicle movement (`map::vehmove`, already per-turn)
- timed events, missions, hordes and overmap NPC movement
- effects, needs, hunger, thirst and fatigue (`update_body`, per-character)

Combat math needs only minor work, plus multi-target and multi-viewer fixes: hit and damage, armour, bleeding, weakpoints and martial arts are pure functions of the character's state.

## 3. Systems needing deep architectural change

| System | Why | Approach |
|---|---|---|
| Main loop / input | Blocks on `handle_action()` | Clock-driven scheduler; input becomes queued intents |
| Avatar singleton | 1,317 call sites | Classify each: acting character → pass `Character&`; viewer → local client; "the player" in AI → nearest or all players |
| Reality bubble | One bubble, one centre | v1: one shared bubble with a leash (see §5) |
| Modal UI in logic | 1,304 calls | Split "decide" (client UI, builds an intent with all parameters) from "execute" (host) |
| Activities and time skips | One player owns the clock | Game-design decision required (see §4.3) |
| Messages, sounds, scent, vision caches, map memory | Assume one observer | Per-player instances |
| Save/load | One active character per world | Host world plus N per-player character files; transactional save |

## 4. How to implement continuous real-time simulation

### 4.1 Recommendation: keep the action economy and drive it with a clock

Recommendation: **do not delete the moves/turn system. Turn it into the fixed-timestep simulation.** It already is one: a 1-second step in which each creature gains speed-scaled moves and spends them on actions.

- A wall-clock scheduler runs fixed sub-turn ticks, for example 10 per second (the rate must be profiled, not assumed). Each tick:
  1. Every creature gains `speed/ticks_per_turn` moves.
  2. Any creature with a queued intent and enough moves executes it.
  3. Per-turn systems (fields, weather, items, and so on) run when a full turn has elapsed.
- Action cost becomes action duration: a 100-move attack at speed 100 takes 1 second, and a 50-move swing takes 0.5 s.
- **Benefit:** every existing JSON timing value and every mod keeps its meaning without editing content. This best satisfies the "preserve content and mods" requirement.
- From the player's view this is fully real-time: nobody waits for anyone. Internally the world still advances in discrete ticks, as every real-time game does.
- **Rejected alternative:** rewriting everything in continuous seconds would touch the 552 move call sites and about 20,000 JSON timing fields, break every mod, and diverge from upstream permanently.
- Rendering decouples naturally: the renderer reads the latest simulation state at frame rate, with interpolation for smooth movement on tiles.

### 4.2 Movement

- Movement stays on CDDA's tile grid; continuous sub-tile movement would break map, vision and pathing.
- "Continuous" means holding a direction repeats the move as soon as moves allow, rendered with interpolation between tiles.
- Terrain move costs keep their meaning.

### 4.3 Time skips: the biggest game-design question

At 1 turn = 1 real second, shared:
- an 8-hour sleep takes 8 real hours
- a 2-hour craft takes 2 real hours

This needs your decision. Options:
- **(a)** Global time scale, for example 1 real second = N game seconds. This also changes how fast combat feels.
- **(b)** 1:1 for action, with **group fast-forward** when every player is sleeping, waiting or in a long activity. Fast-forward stops on danger, as CDDA's interruptions already do.
- **(c)** (b) plus per-activity speed multipliers.

My recommendation is (b), which keeps combat timing intact. It is the common approach in real-time co-op survival games. It cannot work like single-player CDDA, where one person skips hours alone.

### 4.4 The host's own UI must not block the world

Recommendation: **run the authoritative simulation as a headless server in its own process** (a listen server launched by the host's game), and make the host's player an ordinary client over loopback.

- This removes the blocking-UI problem on the host.
- The host and remote players use the same code path.
- It avoids multithreading CDDA's global state, which the code is not built for (1,291 `g->` uses, global RNG).
- The EOS SDK is not thread-safe either; its docs say "All calls to the SDK come from your game's main thread".
- **Cost:** the host runs two copies of the game data in memory. To be measured in Phase 1.

## 5. World synchronisation

- **Host-authoritative.** Clients send intents (move, attack target, use item X with parameters Y, craft recipe Z with components, …). The host validates, executes and replicates the results.
  - No lockstep and no determinism requirement, so CDDA's global RNG is acceptable.
- **Client state.** Clients need a local mirror of the submaps around them, their own inventory, and visible creatures and items. Menus such as inventory, crafting and examine run against this mirror.
- **Initial and new submaps:** reuse CDDA's existing JSON submap serialisers, compressed.
- **Steady state:** per-entity deltas (position, HP, effects, item changes) on unreliable channels for movement, reliable-ordered for everything else.
- **Prediction:** only the local player's own tile moves, with reconciliation. Attacks show a wind-up and resolve on the host; combat is not predicted.
- **Reality bubble, v1:** all players share one bubble centred on the group, and players are leashed so they cannot move more than about 60 tiles apart.
  - Increasing `MAPSIZE` is possible but cost grows roughly with area. Must be profiled.
  - **True independent bubbles (players in different towns) is not realistic for v1.** It means replacing the single `map` that 1,597 call sites assume. I'm stating this limitation plainly.
- **Desync recovery:** periodic state hashes per submap and per character, with a full resync of the affected submap on mismatch.
- **Content match:** clients must run the same build and the same mod list; verify with a hash at join.

## 6. EOS integration (from the official docs)

**Confirmed from docs:**
- **Cost and independence:**
  - "Epic Online Services (EOS) are free, games-platform-agnostic services … whatever games platform your game clients run on."
  - Multiplayer services are Game Services, which "players can connect to … with an account from any supported identity provider."
  - "Players don't need to have an Epic Games account to access EOS Game Services."
- **Authentication: Connect + Device ID**
  - "relevant for Mobile personal devices and PC Desktop only."
  - Creates a persistent pseudo-account with no login; the game must supply a `DisplayName`.
  - Limitations, quoted: the credential is stored in the OS user's keychain. "If the local player's profile is reset or otherwise lost, the Device ID is lost and cannot be recovered."
  - "Device ID cannot be used with the Anti-Cheat Interfaces."
  - Epic recommends offering to link a real identity later (Epic, Steam, Discord, Google, Apple, or your own via OpenID).
  - Connect access tokens last "one hour" and must be refreshed.
  - **Impact here:** characters live in the host's save, keyed by Product User ID. If a player loses their Device ID, the host needs a "reclaim character" option.
- **Credentials:**
  - Public game clients are untrusted ("Do not treat … Peer-to-peer clients acting as product servers" as trusted).
  - "Never use a client ID and client secret tied to a trusted server policy with a public game build."
  - Plan: ship only a game-client policy restricted to Connect, Lobby and P2P.
  - **UNCONFIRMED:** the exact wording on embedding the game-client secret. Verify in Phase 1.
- **Lobby, the right fit:**
  - "Join a lobby and connect peer-to-peer with a player to play a game that one of your players hosts." Sessions are for dedicated servers.
  - Lobbies have an owner, max members, and searchable attributes; search works by lobby ID or by attribute comparison.
  - Invites target a specific `ProductUserId`; Game Services provide no friends list.
  - **Join code:** the host sets a short random code as a public lobby attribute, and joiners search for it with an equality match (needs the `findLobbies` client permission).
  - **Shareable link:** needs a custom URL protocol (for example `game://join/CODE`) registered by your installer. That is OS work, not EOS.
  - Host migration exists but is not used, per your requirements.
- **P2P:**
  - NAT traversal via ICE/STUN, with relays (TURN) "hosted in AWS data centers" by Epic.
  - Modes: Allow Relays (default), No Relays, or Force Relays. Force Relays "hides your players' IP addresses from each other".
  - Channels and reliability options exist.
  - Relayed connections still need outbound UDP. Some very restrictive firewalls will fail even with relays, so **not every network will work**.
- **Limits:**
  - Request throttling (`EOS_TooManyRequests`) and per-deployment quotas; the page gives no numbers.
  - The SDK is not thread-safe.
- **Platforms:** Windows 10+, Linux (glibc 2.17+), macOS.
- **UNCONFIRMED:**
  - P2P maximum packet size (check the SDK header constant)
  - explicit relay cost or bandwidth caps
  - SDK licence terms and portal requirements (organisation, product, sandbox, deployment, brand review)
  - lobby member hard cap

**Abstraction:**
- `ITransport` (send/receive by peer and channel, reliable/unreliable), `ISessionDirectory` (create, find by code, join, leave) and `IIdentity`.
- Implementations: **EOS**, and a **plain UDP/loopback backend**. The second one is essential for automated tests and CI, because they cannot use EOS credentials.

## 7. Supporting 8 players

- **Bandwidth:** only intents go up from clients, and deltas within one shared bubble go down. Expected to be modest, but it must be measured.
- **Host CPU:** the main risk is that `do_turn` is single-threaded.
  - Players add per-character processing (body, vision caches, activities), and a larger bubble adds monsters and NPCs.
  - Phase 1 must profile turn time at 1, 4 and 8 characters with a populated city.
- **Testing:** **8-player support will not be claimed until tested.** Headless bot clients on the UDP backend allow automated 8-client load tests.

## 8. Risks

1. **Scale of refactor:** about 1,300 avatar call sites and about 1,300 modal-UI call sites. This is a multi-month effort, not a patch.
2. **Upstream drift:** CDDA merges daily, and touching hundreds of files means constant merge conflicts.
   - Mitigation: offer neutral refactors upstream, such as passing `Character&` instead of `get_avatar()`.
   - Keep multiplayer code in new files.
   - Rebase on a fixed cadence.
3. **The time-skip design (§4.3)** changes the game's feel. It is unavoidable.
4. **The reality-bubble leash** limits exploration freedom in v1.
5. **Host performance at 8 players** is unknown until profiled.
6. **NAT/firewall:** some networks fail even with EOS relays.
7. **Device ID loss:** players can lose identity unless they link an account.
8. **Licensing (not legal advice):**
   - CDDA is **CC-BY-SA 3.0**. Combining it with the proprietary EOS SDK, distributing under the CDDA name, and complying with EOS terms all need legal review before release.
   - Upstream's name and branding belong to the CDDA project.
9. **Save corruption:** saves span multiple files and are not transactional.
   - Fix: write the whole save to a staging directory, then swap atomically, keeping the previous save as a backup.
   - Player characters are saved inside the host's world.
10. **Missing reference project:** the co-op project you mentioned has not been examined.

## 9. Recommended order (refines your roadmap)

1. **Phase 1 prototypes (isolated, in a fork):**
   1. Clock-driven `do_turn` with intents, single-player only. Measure tick rate and turn cost.
   2. Headless host process plus a loopback client.
   3. A second `Character` driven by network intents inside the shared bubble.
   4. UDP transport and 2 clients.
   5. EOS Connect (Device ID), Lobby join code, and P2P with relay, in a standalone test app.
   6. Profile with 8 characters.
2. **Phase 2:** the scheduler, intents, avatar-singleton classification and time-skip design.
3. **Phase 3, then 4:** in the order already in the blueprint, using the decide/execute UI split as each system is converted.
4. **Phases 5 to 8:** as in the blueprint.

**Decisions needed from you before Phase 1:**
- **(a)** The time-skip model (§4.3).
- **(b)** Whether a v1 reality-bubble leash is acceptable.
- **(c)** The URL of the existing co-op project.
- **(d)** Where the development fork should live (your GitHub account).
