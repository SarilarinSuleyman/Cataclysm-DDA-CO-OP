# Cataclysm: DDA Co-op: Project Handover

- **Written:** 2026-12-03, from the repository as it stood then (branch `proto/p1-7-input-and-world-sync`, HEAD `861dd2e4`, with M1 files uncommitted).
- **Purpose:** this is the main source of truth for whoever continues the project, usually a new AI coding assistant that has never seen the repository or the earlier conversations. Read it completely before changing anything.
- **Markers used:**
  - `[DECISION]`: decided by the owner. Do not change it without asking.
  - `[PLANNED]`: agreed direction, not implemented.
  - `[KNOWN LIMITATION]`: known and accepted for now.
  - `[UNVERIFIED]`: could not be confirmed from the repository. It comes from earlier reports or external sources.
- **Facts without a marker** were checked against the repository (code, git history, docs, workflows) when this was written. Code changes over time: check again before relying on a detail.

---

## Contents

1. [Project overview](#1-project-overview)
2. [Fixed gameplay and design decisions](#2-fixed-gameplay-and-design-decisions)
3. [Technical architecture](#3-technical-architecture)
4. [Development history and completed milestones](#4-development-history-and-completed-milestones)
5. [Current repository state](#5-current-repository-state)
6. [Implementation status and next steps](#6-implementation-status-and-next-steps)
7. [Known limitations and deferred issues](#7-known-limitations-and-deferred-issues)
8. [EOS licensing and distribution concern](#8-eos-licensing-and-distribution-concern)
9. [Build, test and development workflow](#9-build-test-and-development-workflow)
10. [Rules for AI-Assisted Development](#10-rules-for-ai-assisted-development)
11. [Document map](#11-document-map)
12. [Starting Instructions for the Next AI Assistant](#12-starting-instructions-for-the-next-ai-assistant)

---

## 1. Project overview

### 1.1 What Cataclysm: DDA is

Cataclysm: Dark Days Ahead (CDDA) is an open-source, turn-based survival roguelike written in C++. Data lives in JSON (`data/`) and the game is under CC BY-SA 3.0 (`LICENSE.txt`).

- In vanilla, the world advances only when the single player acts.
- Every action costs "moves". A character gains `speed` moves per game turn (1 game second) and acts while its moves are above 0.

### 1.2 What this fork aims to achieve

- **Repository:** `SarilarinSuleyman/Cataclysm-DDA-CO-OP` on GitHub, a fork of CleverRaven's CDDA. The game base is upstream commit `5ade8a35` (`origin/master`).
- **Goal:** add **real-time, cooperative multiplayer for up to 4 players, host included**, while keeping CDDA's content, mods and systems.
- **Intended experience:**
  - one player hosts their game; up to three friends join;
  - everyone plays at the same time, in real time;
  - normal exploration, movement and melee stay responsive;
  - aiming a ranged weapon pauses the world for everyone;
  - long activities (crafting, reading, sleep and so on) use an accelerated world clock (§2.2, `[PLANNED]`).

**Host authority.** The host's game process runs the only real simulation. Clients:
- send inputs;
- receive state and map data;
- draw with the normal game UI;
- simulate nothing themselves.

**Easy hosting for ordinary players** `[DECISION]`:
- no dedicated server;
- no manual port forwarding;
- no sharing of IP addresses as the normal way to play.

That is why online play is planned over **Epic Online Services (EOS)**: lobbies with a join code, and P2P with NAT traversal and relay fallback.

**LAN/TCP vs online:**
- **TCP, implemented:** direct TCP for one PC or a LAN. It stays as the development, testing and LAN path, and works without any Epic files.
- **EOS, `[PLANNED]`:** P1-8 milestones M2–M9. It is meant to be an optional online path, not a replacement for TCP.

**Long-term direction** (`docs/coop/03_phase1_plan_rev2.md`, `02_phase0_audit_rev2_reconciliation.md`):
- Phase 1 builds prototypes (P1-x) in small, separately validated steps.
- Later work includes `[PLANNED]`:
  - independent player locations (separate active map areas per player);
  - world-time and action-time clock separation;
  - shared fast-forward with consent rules;
  - online play through EOS.

### 1.3 Implemented vs planned (summary)

| Area | State |
|---|---|
| Clock-driven real-time scheduler (debug option, off by default) | Implemented (P1-1) |
| Extra player characters in one simulation (slots 2–4) | Implemented (P1-2/P1-3) |
| Transport abstraction, binary protocol v6, host session | Implemented (P1-4 to P1-6d) |
| TCP host/client, Linux and Windows (Winsock), LAN | Implemented |
| In-game graphical client (normal game UI as client) | Implemented (P1-6) |
| Shared pause, ranged aiming pause, host-authoritative firing | Implemented (P1-6c/P1-6d) |
| Input responsiveness fixes (P1-7) | Implemented, pushed |
| Windows CI build, tests and portable ZIP | Implemented (`coop-windows-package.yml`) |
| Fragmentation/reassembly codec (P1-8 M1) | Implemented, **uncommitted**, not used by game code yet |
| EOS (Connect, Lobbies, P2P, join code, UI) | `[PLANNED]` (M2–M9); no EOS code exists |
| World-time vs action-time clock separation (5 h/day) | `[PLANNED]`, not implemented (see §2.2) |
| Shared fast-forward for multiplayer, reconnect grace rules | `[PLANNED]` |
| Persisted reconnect token, freeing disconnected slots | `[PLANNED]` / possible later work |
| Client actions beyond move/attack/wait/doors/pickup/aim/fire (inventory, wield, reload, crafting...) | Not implemented on the client |
| Vehicles and non-player NPC sync on the client | Not implemented |

---

## 2. Fixed gameplay and design decisions

These were decided by the owner. **Do not change them without asking.** The full records are in `docs/coop/02_phase0_audit_rev2_reconciliation.md` (decisions Q1–Q15), `04_world_time_scale_and_p1-1_design.md` §6 and `P1-6d_ranged_pause.md`.

### 2.1 Multiplayer `[DECISION]`

- **Player count:** 4 players total, including the host.
  - Slot 1 is the host (the avatar); slots 2–4 are remote players.
  - A fifth connection is refused with "session full" (`src/coop_session.cpp`).
- **Authority:** host-authoritative simulation. Clients never simulate.
- **No host migration.** If the host leaves, the session ends.
  - Today, a client whose connection is lost ends its session and returns to the main menu without saving.
  - The EOS plan closes the lobby, with `bDisableHostMigration`, and tells clients "host ended the game" `[PLANNED]`.
- **No dedicated server requirement.**
- **Normal hosting** must not need manual port forwarding or IP sharing. TCP/IP entry is acceptable for LAN and testing only.
- **Disconnects (Q3):** a disconnected player's character stays in the world and keeps being simulated, with no teleport to safety.
  - A configurable reconnection grace period is `[PLANNED]`.

### 2.2 Time and action pacing `[DECISION]`

**World-time scale (decisions Q8, Q9):**
- **Default target:** one 24-hour in-game day lasts **5 real hours**, a world scale of 4.8.
- **Optional:** 24 real hours per in-game day (1:1).
- No free 1–24 h range is required, and 1 h/day was withdrawn.

**Two separate clocks (Q7, Q8, Q10):**
- **Action pacing:**
  - Movement, combat, attacks, firing, reloading, weapon handling, ordinary input and creature combat reactions stay at **normal real-time pacing**: 1 action second = 1 real second.
  - **Do not accelerate movement or combat to speed up world time.**
- **World time** (hunger, thirst, fatigue, rot, weather, day/night, diseases, long-term healing and the like) may run 4.8× faster.
- **Long activities** get world-time progress (about 4.8× at 5 h/day): crafting, construction, reading, butchery, disassembly, farming, mining and sleep.
- **Fast-forward** speeds up world time and long-activity progress only, **never** action pacing.
- **Classification:** which per-turn systems are action-time and which are world-time is in `04` §6.3/§6.7 and `02` §J (Q10). Bleeding, stun, grabs and combat effects are action-time.

**Current implementation:** `[KNOWN LIMITATION]` / `[PLANNED]`
- The clock separation is **not implemented**. `03_phase1_plan_rev2.md` lists it as "Not started". No commit implements it.
- Today the debug option `COOP_REAL_HOURS_PER_DAY` (`src/options.cpp`, default 24, range 1–24) scales the **whole** simulation, as its description says: "movement, combat, needs, crafting, weather and everything else".
- So the 5 h/day target cannot be used yet without speeding up combat. Keep it at 24 until the separation is built.

### 2.3 Combat and shared pause `[DECISION]`

**No turn-based combat:**
- No automatic turn-based Combat Mode.
- No Safe-Mode-triggered shared turn-based combat.
- No `COMBAT MODE` indicator.
- All of this existed briefly in P1-6c and was **removed** in P1-6d (`a6c61df3`). `docs/coop/06_combat_mode_design.md` is kept as history only.

**Normal play:** real-time exploration, movement and melee. Melee and Safe Mode behave as in vanilla CDDA.

**Ranged aiming pauses the game for everyone:**
- A remote player's aim (`aim_begin`) pauses the world.
- The pause ends when they fire, cancel or disconnect, or when the host ends it.
- The host's own aiming screen is a blocking screen and pauses too.
- Firing is host-authoritative and uses the gun's current fire mode.

**Blocking host screens pause the session.** If the host stays in a menu, query or inventory for longer than the scheduler's pause threshold (`pause_threshold_ms = 250`, `src/coop_clock.h`), everyone is paused.

**The pause indicator** reads `GAME PAUSED`, or `GAME PAUSED - P<n> is aiming` (`src/coop_mode.cpp`). Keep it and its host-authoritative behaviour.

**While paused:**
- nothing is simulated;
- world time stops;
- inputs are answered `paused` and dropped;
- every pause or resume increments the **epoch**, and inputs stamped with an older epoch are refused.

### 2.4 Compatibility `[DECISION]`

- Keep the existing CDDA gameplay systems, content and mods wherever possible.
- Reuse vanilla code paths (`Character::move_to`, `melee_attack`, door functions, `Character::i_add`, the ranged code) instead of re-implementing them.
- Avoid broad rewrites of vanilla systems. Keep co-op changes isolated, in `src/coop_*`, behind options or environment variables, and testable.
- With co-op off (scheduler option off, no `CATA_COOP_*` environment), the game must behave like vanilla.

---

## 3. Technical architecture

Everything below was read from the source at HEAD `861dd2e4`, plus the uncommitted M1 files.

### 3.1 Source files

| File | Lines | Responsibility |
|---|---|---|
| `src/coop_clock.h/.cpp` | 177 / 441 | P1-1 clock-driven scheduler: real time → fixed ticks (T per game turn, default 10); moves granted in shares per tick; pause threshold; options `COOP_*` (debug tab). Off by default. |
| `src/coop_players.h/.cpp` | 151 / 376 | P1-2/P1-3 registry of player-controlled characters (`npc` objects, slots 2–4); per-turn upkeep, per-tick moves, intent sources; life state; tick hooks the session uses. |
| `src/coop_events.h/.cpp` | — / 477 | P1-3 per-player EOC events (game start, movement, death hooks) for remote players, only for "player-scoped" EOCs. |
| `src/coop_ui.h/.cpp` | — / 180 | P1-3 routing of UI requests aimed at a remote player to a sink (the session sends them as `ui_request`). |
| `src/coop_net.h/.cpp` | 494 / 1419 | Transport interface; `loopback_hub` (tests); TCP host/client (POSIX and Winsock); protocol v6 encoders/decoders with strict validation. |
| `src/coop_session.h/.cpp` | 273 / 2337 | `host_session` (handshake, slots, tokens, input policy, per-recipient state, map chunks, pause/aim, disconnects); `bot_client` (test client); `env_host_poll()` (hosting from environment variables). |
| `src/coop_client.h/.cpp` | — / 1190 | In-game client mode: `CATA_COOP_CONNECT`; replaces `do_turn()` with client frames; writes the host's map into the local map; mirrors players and monsters; sends key actions as inputs. |
| `src/coop_mode.h/.cpp` | — / 194 | Shared pause state (reason, holder, epoch) and the pause text. |
| `src/coop_trace.h/.cpp` | — | Diagnostics trace, only when `CATA_COOP_TRACE=<file>` is set; `tools/coop_client/trace_report.py` summarises it. |
| `src/coop_fragment.h/.cpp` | 164 / 271 | **P1-8 M1, uncommitted.** Fragmentation/reassembly codec. Not used by any game code yet (only by tests). |

**Vanilla hook points** (small, guarded changes):
- `src/do_turn.cpp`: scheduler, host polling, client frame.
- `src/game.cpp`: pause indicator.
- `src/creature.cpp`: no footprints on client copies (P1-7).
- `src/options.cpp`: `COOP_*` options.
- A few others; search for `coop_` in `src/`.

**Tools** (`tools/coop_client/`):
- `coop_net_selftest.cpp`: transport self-test, also used by Windows CI;
- `coop_text_client.cpp`: minimal terminal client (P1-5);
- `trace_report.py`;
- `windows/`: launchers `.bat`, `package.ps1`, `README-COOP.txt`, `check_tileset.py`.

### 3.2 Host/client architecture

```
 client process (normal game binary)          host process (normal game binary)
 ------------------------------------          ---------------------------------
 keys -> coop_client -> input msg  --TCP-->   host_session.pump_in / poll_between_ticks
                                              -> per-slot queue -> intent_source
                                              -> vanilla code executes when the
                                                 character has moves (Action Time)
 local map/mirrors <- state, map_chunk,  <--  host_session.pump_out / flush_turn
 normal UI draws      appearance, log, ...    (per-recipient snapshots)
```

**Host:**
- It is the normal game with the option `COOP_CLOCK_SCHEDULER` on and `CATA_COOP_HOST=<port>` set.
- `coop_session::env_host_poll()`, called from `do_turn()`, starts a `host_session` on a `tcp_host_transport`.
- `CATA_COOP_BIND`: `127.0.0.1` by default, or `0.0.0.0` for LAN.
- `CATA_COOP_INFO=<file>`: writes the port, build id and content hash.
- `env_host_end()` stops hosting when the game ends.

**Client:**
- It is the normal game with `CATA_COOP_CONNECT=<ip>:<port>` and any loaded local world with the same mods.
- That world is used as a scratch map and never saved.
- `coop_client::run_frame()` takes over `do_turn()`.

### 3.3 Transport abstraction (`src/coop_net.h`)

**Interface:**

```cpp
class transport {
    virtual bool send( peer_id peer, const bytes &frame ) = 0;
    virtual std::vector<transport_event> poll() = 0;   // connected / disconnected / message
    virtual void disconnect( peer_id peer ) = 0;
    virtual bool is_open( peer_id peer ) const = 0;
};
```

- Delivery is reliable and ordered per peer.
- A client endpoint has one peer, the host (peer 0).
- `max_frame_size = 64 KiB`; larger frames are malformed.

**Backends:**
- `loopback_hub`: in-memory and deterministic, for tests.
- `tcp_host_transport` / `tcp_client_transport`: non-blocking sockets with length-prefixed frames. Winsock was added in `c39a62f6`.

**Stale header comments:** the comment at the top of `coop_net.h` still says "POSIX only" and "EOS relay, P1-7". Both predate later work.
- TCP now works on Windows.
- EOS is P1-8.

### 3.4 Protocol, handshake, versions

- **Protocol version:** `protocol_version = 6` (P1-6d). The header comment records versions 2–6. Integers are little-endian.
- **Messages:**
  - client → host: `hello`, `input`, `ui_answer`, `bye`;
  - host → client: `welcome`, `reject`, `input_result`, `state`, `ui_request`, `map_chunk`, `appearance`, `overmap`, `log`.
- **Handshake (`hello`):** carries the protocol version, the build id (`local_build_id()`, from the game version string), the content hash (active mods), a name, a reconnect token and flags.
  - `hello_want_view`: a glyph view;
  - `hello_want_map`: map chunks, for the in-game client.
  - A mismatch is answered `reject` with a reason.
- **Input actions:** `wait`, `move` (a bump into a hostile monster becomes an attack; a closed door opens), `attack`, `pickup`, `open_door`, `close_door`, `aim_begin`, `aim_end`, `fire`.
- **Results:**
  - statuses: `applied`, `blocked`, `invalid`, `superseded`, `stale`, `rate_limited`, `paused`;
  - reasons 0–33 (33 = `newer_move`, P1-7).
- **Validation:** decoders validate strictly, so a malformed frame never reaches game code.

### 3.5 Identity, slots and session lifecycle

**Slots:**
- 1 = host avatar; 2–4 = remote players. Each remote player is an `npc` object registered in `coop_players`, so it never runs NPC AI.
- A new player gets the next free slot and a fresh character spawned next to the host (`host_config::make_character`).
- `coop_events::on_player_joined()` runs once per new slot.

**Tokens:**
- `welcome` gives the client a slot and a **reconnect token**.
- A `hello` carrying a valid token reclaims that reserved slot and its character.
- The client keeps the token **in memory only** (`saved_token()` in `coop_client.cpp`).

**Disconnect (`host_session::impl::drop_peer`):**
- the character stays and keeps being simulated;
- the slot stays reserved;
- queued inputs are cleared;
- an aim pause it held ends;
- other players see it as disconnected.
- **Reserved slots are never freed** while hosting runs.

**Other session events:**
- **Flood:** more than `max_frames_per_tick` (64) frames from one connection in one tick closes that connection.
- **Host ends** (quit, death, unload): `env_host_end()` stops the session. Clients see the connection lost and return to the menu.

### 3.6 Input handling

**Host input policy** (`host_config`, `coop_session.cpp`):
- a per-slot queue of `max_queued_inputs = 4`;
- **one pending movement** per player (P1-7): a newer `move` replaces a waiting one, answered `superseded`/`newer_move`. Other actions keep their order.
- stale after 30 ticks;
- a token-bucket rate limit (1 input per tick, burst 16);
- the epoch check.

**Execution:**
- Remote inputs execute only when the character has moves, so remote players follow the same action cost (Action Time) as everyone else.
- `poll_between_ticks()` (about every 16 ms while hosting) receives input and lets remote players act between scheduler ticks.

**Client** (`coop_client.cpp`):
- uses the normal keybindings;
- supported: move/bump-attack, wait, open/close door, pickup, look around, aim and fire;
- other actions show "not available in the co-op client yet";
- since P1-7, the client reads the host's messages during its own key wait, in 8 ms slices of the input layer's background hook.

**Host's own avatar:** the scheduler reads its keys only while it has moves (`coop_clock::run_player_phase`), as vanilla does (see §7).

### 3.7 Shared pause and ranged aiming

**Shared pause** (`coop_mode`):
- Reasons: `host_screen` and `aiming`, with a holder slot and an epoch.
- `host_session::background_poll()` runs while the host's game waits in any screen. After the threshold it pauses the world and keeps the network alive.

**Ranged aiming:**
1. The client sends `aim_begin`.
2. The host pauses and answers with reason `aiming`, or `pause_busy` if someone else holds the pause.
3. The client's aim UI sends `fire (tx, ty)` or `aim_end`.
4. The host fires with vanilla ranged code in the gun's mode and ends the pause.

**Safeguards (P1-6d review):**
- No aim pause can be left on: disconnect, timeouts and host intervention all end it.
- The client cancels aiming if the host does not answer: "The co-op host did not answer; aiming cancelled."

### 3.8 Map and player synchronization

**State:**
- Each client gets its own snapshot: all players (public fields), the monsters its character sees (radius 30, at most 64), private self state, pause/epoch/reason, and weather.
- Snapshots are rebuilt only when something can have changed, sent only when they differ, with a heartbeat every 10 ticks.

**Map chunks** (`hello_want_map`):
- submaps within `map_radius_sm = 4` (9×9 submaps) around the client's character;
- they carry terrain, furniture, traps, fields and top items;
- the client writes them into its own `map` (`write_map_chunk`).

**Other sync messages:**
- **Appearance:** how characters look.
- **Overmap:** the host's place.
- **Log:** the host's combat and death messages.

**Client mirrors:**
- Players and visible monsters are mirrored as real `npc`/`monster` objects at the host's positions. A mirror is created only if it is alive and inside the client's loaded map.
- **Client copies never make footprints** (P1-7). The host makes them and they arrive with the chunks.

### 3.9 Error handling

- **Malformed frames** are counted (`stats.malformed`) and dropped.
- **Handshake mismatches** get `reject` and a reason. The client shows "The co-op host refused the connection: …".
- **Connect failure:** "Could not connect to the co-op host at …".
- **Bad `CATA_COOP_CONNECT`:** a popup explains the expected `<ip>:<port>` format.
- **Connection lost:** the client session ends via `run_frame()` and returns to the menu without saving.
- **Debug error popups on the host:** they are blocking screens, so they pause the session until closed.

### 3.10 Build and test infrastructure

- **Build systems:**
  - Linux uses the standard CDDA `Makefile`. It compiles every `src/*.cpp`, so new files are picked up automatically.
  - Windows CI uses `msvc-full-features/*.vcxproj`, which use wildcards (`..\src\*.cpp`, `..\tests\*.cpp`).
- **Tests:** Catch2 in `tests/`, linked into `tests/cata_test`. See §9 for tags and counts.

---

## 4. Development history and completed milestones

All co-op commits sit on top of upstream `5ade8a35`.

**Earlier milestones** (details in their reports in `docs/coop/`):

| Milestone | Main commits | Report |
|---|---|---|
| Planning: Phase 0 audits, Phase 1 plan, decisions Q1–Q15 | `82208282` … `07d6c143` (docs) | `00`–`08b` documents |
| P1-0 measurement harness | `15fe5d2c`…`b8d42fae` | `P1-0_measurement_harness.md` |
| P1-1 clock-driven scheduler (single-player) | `44eb173e`…`85f4cb93` | `P1-1_clock_scheduler.md` |
| P1-2 multi-character simulation | `7e183ff0`…`82cefbee` | `P1-2_multiplayer_simulation.md`, `P1-2_matrix.md` |
| P1-3 player foundation (identity, events, UI, death) | `8c0382b3` | `P1-3_player_foundation.md` |
| P1-4 networking prototype | `39c3def5` | `P1-4_networking_prototype.md` |
| P1-5 playable gameplay, text client | `4d03338b`, `61170477` | `P1-5_playable_gameplay.md` |
| P1-6 in-game client; Windows TCP, CI, package | `6b4db27f`, `c39a62f6`, `b56a8de6`, `3c01200f`, `7e110cd6`, `32bd5490` | `P1-6_ingame_client.md`, `P1-6_windows_networking.md`, `P1-6_followup.md` |

### 4.1 P1-6c / P1-6d: shared pause, ranged aiming, Combat Mode removed

**Commits (oldest first):**
- `02ec3537`: P1-6c shared pause, Safe Mode as threat detection, shared combat mode.
- `bcb70c33`: follow-up sync and turn-scheduling fixes from the Windows test.
- `5e500dc4`: a remote player killed directly is not saved by death-prevention hooks.
- `a6c61df3`: P1-6d.
  - Combat Mode **removed**.
  - Ranged aiming became a shared pause.
  - Client submap generation fix: the error "failed to generate a submap at (262,196,-10)".
  - Corpse sync fix: corpses looked gibbed on the client.
- `bf34cb7d`: P1-6d review.
  - No aiming pause can be left on.
  - Fire in the gun's mode (ranged firing mode correctness).
- `727dc1c0`: test variable renamed from `far`, which is an empty macro in `windows.h` and broke MSVC.

**Status:**
- **Final P1-6 baseline:** `727dc1c0` on branch `proto/p1-6c-pause-combat`, **pushed**.
- **Windows CI** run 46504007452 passed on it, with 61 co-op tests on Windows. Source: the `P1-7_input_and_world_sync_plan.md` header.
- **Reports:** `P1-6c_pause_and_combat.md` (historical; the combat parts are superseded), `P1-6c_sync_and_latency.md`, `P1-6d_ranged_pause.md`.

### 4.2 P1-7: input responsiveness and world sync

- **Branch:** `proto/p1-7-input-and-world-sync`, created from `727dc1c0`. Plan and report: `docs/coop/P1-7_input_and_world_sync_plan.md`.

**Commits:**

| Commit | Content | Pushed? |
|---|---|---|
| `ae7383a3` | Plan: scope, analysis, tests | **Yes** |
| `e95d4149` | Implementation (details below) | **Yes**: `origin/proto/p1-7-input-and-world-sync` points here |
| `861dd2e4` | Docs only: Windows follow-up findings (§9 of the plan: host keyboard type-ahead in combat; disconnect/reconnect lifecycle) | **No, local only** (the branch is "ahead 1") |

**What `e95d4149` changed:**
1. **Client polling.** The client reads and applies host messages during its key wait, in 8 ms slices. A tap's key-to-screen time fell from about 39 ms to about 18 ms (median, Linux live measurement).
2. **One pending movement per player.** A newer move supersedes a waiting one (`newer_move` = 33). This ends delayed walking after the player stops and bursts after network stalls.
3. **Host-only bloody footprints.** Client creature copies no longer make footprints or get bloody feet (`src/creature.cpp`). The host's footprints arrive in map chunks.
4. **Trace events:** `h_queue`, `h_moves`, `h_sync`, `h_has`, `h_field`, `c_field`, `foot`.
5. **Tests:**
   - 7 new tests in `tests/coop_input_sync_test.cpp`, tagged `[coop_p17][coop_p16c]`;
   - 4 older tests changed to send moves one at a time, with their assertions unchanged.

**Validation:**
- **Windows CI** run 46553886654 passed on `e95d4149`, with 68 co-op tests `[UNVERIFIED]` (taken from the earlier session report; this repository does not record CI run results).
- **The owner's Windows multiplayer validation** was mostly good. It raised two findings, recorded in plan §9 (`861dd2e4`) and in §7 here:
  - the host's keyboard type-ahead in combat;
  - the disconnect/reconnect lifecycle.

**Closure** `[DECISION]`:
- **P1-7 is closed** with the known limitations in §7.
- The owner explicitly decided **not** to implement options (a), (b) or (c) for host type-ahead (plan §9.1). No further code changes for P1-7.

### 4.3 P1-8 M0: EOS research and verification (docs only, uncommitted)

**Numbering:** the owner renumbered the earlier "EOS validation P1-7" to **P1-8**.

**Documents** (both **untracked**, not committed; see §5):
- `docs/coop/P1-8_eos_integration_plan.md`: sections 1–17, covering architecture, lobby, P2P, transport adapter, Windows build, portal, security, lifecycle, tests, risks, roadmap M0–M9, sources, M0 summary and M1 status.
- `docs/coop/P1-8_M0_verification.md`: 28 verified facts with sources, corrections, the portal guide, SDK setup, the licensing analysis, the owner checklist and milestone prerequisites.

**Verified from official Epic pages** (summary; details and sources are in the M0 document):

**SDK and platform:**
- **SDK:** latest **1.20.0.3-CL60063259** (2026-11-17), with P2P relay, ICE and connection-type fixes. The plan needs ≥ 1.20.0.3.
- **Device ID login (EOS Connect):** supported on PC desktop, not with Anti-Cheat. The credential lives in the current OS user's keychain, so identity is per Windows user profile.
- **Connect Product User ID:** Connect, Lobbies and P2P all require one, plus a portal client with a client policy.
- **Ticking:** `EOS_Platform_Tick` about every 16 ms. Callbacks run only inside Tick.
- **Clock:** P2P fails if the UTC system clock is hours off.

**Lobbies:**
- creator = owner; `MaxLobbyMembers`;
- `bDisableHostMigration`; `DestroyLobby` sends `EOS_LMS_CLOSED`;
- the join-code design is the **lobby ID override**, with `bEnableJoinById` and `JOINVIAPRESENCE`, joined by `EOS_Lobby_JoinLobbyById`.

**P2P:**
- ICE/STUN direct first, then TURN relay; relay modes Allow (default), No, Force;
- `NetworkType` reports Direct or Relayed;
- reliability `UnreliableUnordered`, `ReliableUnordered`, `ReliableOrdered`;
- **the relay also needs UDP** (no TCP fallback), which is why LAN TCP stays;
- an interrupted connection fires "established" again or ends "closed" (`EOS_CCR_*` reasons);
- the default port is 7777 plus up to 99 more, which conflicts with our TCP default 7777, so one must be configured;
- the socket name should be a random per-game secret.

**Portal and Windows:**
- **Portal:** predefined client policies cannot be edited. Lobbies needs the `lobbies:connect` feature, so a custom policy is likely needed. Dev/Stage sandboxes are by default limited to organization members or player groups.
- **Windows:** `EOSSDK-Win64-Shipping.dll`/`.lib`, `SDK/Include`; the VC++ redistributable (`MSVCP140.dll`) is needed; Windows 10+.
- **Cost:** free for games.

**Still `[UNVERIFIED]`** (needs the SDK headers, the portal or tests):
- `EOS_P2P_MAX_PACKET_SIZE`: 1170 is often quoted, but it **must not be hard-coded**; read it from the header;
- `EOS_LOBBY_MAX_LOBBY_MEMBERS`;
- the lobby ID override length range;
- the socket name size;
- default queue sizes;
- whether a static library exists;
- whether the predefined Peer2Peer policy includes Lobbies;
- whether anonymous Device ID users can use a Dev sandbox;
- whether an `EncryptionKey` is needed;
- timeouts, relay quotas, Device ID survival across a reinstall;
- the "Distributable Code" and "ThirdPartyNotices" contents.

**Licensing:** a potential conflict was found. See §8.

**Owner checklist** (M0 document §6; not done as far as this repository shows):
- portal account, organization, product, deployment, client policy and client;
- SDK download (outside the repository);
- report non-secret constants;
- choose the licence path.

**M1 and M2 need none of this; M3 and later do.**

### 4.4 P1-8 M1: fragmentation and reassembly (implemented, uncommitted)

**Files (all untracked):**
- `src/coop_fragment.h`
- `src/coop_fragment.cpp`
- `tests/coop_fragment_test.cpp` (692 lines, 16 test cases)

**Why it exists:**
- EOS P2P carries only small packets; the exact maximum is `[UNVERIFIED]`.
- The co-op protocol sends frames of up to 64 KiB.

**Where it sits.** At the transport boundary, below the session:

```
session frame -> fragmenter -> packets -> transport -> reassembler (one per peer) -> session frame
```

- The session, protocol and gameplay messages are unchanged.
- TCP and loopback do **not** use it.
- **No game code uses it yet:** only tests include it. The M2 EOS transport is meant to use it inside `send()`/`poll()`.

**Packet header** (13 bytes, little-endian):
- `u8 version = 1`
- `u32 message_id`
- `u16 index`
- `u16 count`
- `u32 total_size`

`chunk = max_packet_size - 13`. Every fragment except the last carries exactly `chunk` bytes. An empty frame is one fragment with no data.

**Limits** (`coop_fragment::limits`, all configurable):

| Limit | Default |
|---|---|
| `max_packet_size` | 1024 (placeholder; the real EOS value comes from the SDK header in M3; 1170 not assumed) |
| `max_frame_size` | 64 KiB |
| `max_fragments` | derived (must fit u16) |
| `max_pending_frames` | 8 per peer |
| `max_pending_bytes` | 256 KiB per peer |

**Validation, before any allocation, in this order:**
1. `bad_limits`
2. `truncated`
3. `bad_version`
4. `bad_count`
5. `bad_index`
6. `frame_too_large`
7. `count_mismatch`
8. `bad_length`
9. `duplicate` (one of the last 64 delivered ids)

**Statuses after validation:**
- **New partial frame:** allocated only within the limits, otherwise `too_many_pending`.
- **Metadata or data that differ** from earlier fragments: `inconsistent`, and the partial frame is dropped.
- **Identical repeats:** `duplicate`.

**Who is responsible for what:**
- **Fragment layer:** exact bytes, any arrival order, no unbounded memory.
- **Transport:** retransmission, ordering between frames, connection state, peer identity, timeouts, eviction of stale partial frames via `discard()`/`reset()`.
- **Protocol:** validation, replay checks, epoch, host authority.

**Tests:** the 16 `TEST_CASE`s are tagged `[coop_p18][coop_p16c]`, so the existing Windows CI tag list runs them. They cover:
- sizes and limits;
- 1-fragment and many-fragment frames;
- packet sizes 64, 512, 1170 and 4096, and 64 KiB frames;
- boundary sizes;
- any arrival order;
- duplicates;
- missing fragments;
- malformed and oversized claims;
- memory bounds;
- interleaving;
- per-peer independence;
- empty frames;
- message-id wrap;
- **an end-to-end test:** a real `host_session` and `bot_client` running over a test-local fragmenting transport with **200-byte packets**. It checks the welcome, the map chunks, that every packet is ≤ 200 bytes, that nothing is malformed or refused, and that a move is applied.

**Results reported at the end of M1** (this session):
- **92 co-op tests passed:** the 76 existing tests plus 16 new, i.e. every test whose name matches `coop_*`, including 7 hidden benchmark/report cases. They passed on seeds 1, 2 and 9 and in lexical order.
- **The CI tag list** matches 85 tests, and they passed.
- **MinGW** `-Werror` syntax check of `coop_fragment.cpp`: passed.
- **Mutation check:** disabling two checks made 4 tests fail; the source was restored.
- **Verified for this document:** the test binary currently lists 92 tests for `coop_*`, 85 for the CI tag list and 16 for `[coop_p18]`. Pass/fail was **not** re-run for this handover.

**Not done:**
- M1 is **not committed** and **not on Windows CI** (CI only builds pushed branches).
- The owner has not yet approved M1 or M2.

---

## 5. Current repository state

As inspected on 2026-12-03. **Re-check with `git status` before acting.**

| Item | Value |
|---|---|
| Current branch | `proto/p1-7-input-and-world-sync` |
| HEAD | `861dd2e4` (P1-7 docs: Windows follow-up findings) |
| Upstream tracking | `origin/proto/p1-7-input-and-world-sync` at `e95d4149` |
| Local-only commits | `861dd2e4` (1 commit ahead; docs only) |
| Last pushed commit on this branch | `e95d4149` |
| Staged changes | none |
| Modified tracked files | none |

**Untracked files** (`git status --short`), with the new `PROJECT_HANDOVER.md` excluded:

| Path | Kind | Notes |
|---|---|---|
| `docs/coop/P1-6_stability_audit.md` | owner's audit document | **Never modify, stage, commit or delete.** Intentionally untracked. |
| `docs/coop/P1-8_eos_integration_plan.md` | planning (P1-8) | Stays uncommitted unless the owner explicitly approves. |
| `docs/coop/P1-8_M0_verification.md` | planning (P1-8 M0) | Same. |
| `src/coop_fragment.h` | implementation (M1) | Uncommitted, awaiting the owner's approval. |
| `src/coop_fragment.cpp` | implementation (M1) | Same. |
| `tests/coop_fragment_test.cpp` | tests (M1) | Same. |
| `docs/coop/PROJECT_HANDOVER.md` | this document | Uncommitted. |

**Generated build outputs** (`cataclysm`, `tests/cata_test`, `obj/`, `*.a`) are ignored by git. A fresh clone will not contain the untracked files above: they exist only in the working copy where they were created.

> **Important for a new environment:** the M1 files and the P1-8 documents are **not in GitHub**. A fresh clone of any branch will not contain them. To keep them, the owner must either approve a commit and push, or move the files over themselves.

**Branches:**

| Branch | Local | Remote | Head | Meaning |
|---|---|---|---|---|
| `master` | yes | yes | `5ade8a35` | upstream game base |
| `proto/p1-0-measurement-harness`, `proto/p1-1-clock-scheduler` | yes | yes | — | early prototypes |
| `proto/p1-2-*`, `p1-3-*`, `p1-4-*`, `p1-5-*`, `p1-6-ingame-client` | yes | no | — | local history branches |
| `proto/p1-6-windows-networking` | yes | yes | — | Windows TCP |
| `proto/p1-6-windows-package` | yes | yes | `32bd5490` | branch whose pushes trigger the Windows package workflow |
| `proto/p1-6c-pause-combat` | yes | yes | `727dc1c0` | **P1-6 final baseline** |
| `proto/p1-7-input-and-world-sync` | yes | yes | local `861dd2e4`, remote `e95d4149` | **current work branch** (P1-7 + uncommitted P1-8) |
| `claude/gracious-ptolemy-34a4jr` | yes | yes | `82208282` | branch assigned to the AI session environment; holds only the first planning docs commit; not used for P1 work |

The `proto/*` lineage is linear: each later branch contains the earlier ones. `proto/p1-7-input-and-world-sync` contains every co-op commit.

---

## 6. Implementation status and next steps

| Milestone | Status | Description | Remaining work |
|---|---|---|---|
| P1-6 (incl. 6c/6d) | **Complete**, pushed (`727dc1c0`), Windows CI passed | In-game client, Windows TCP and package, shared pause, ranged aiming pause, Combat Mode removed, submap and corpse fixes | None. Do not reopen. |
| P1-7 | **Complete and closed**, `e95d4149` pushed and CI passed; doc commit `861dd2e4` local | Client polling in key wait, one pending move, host-only footprints, tests | Only pushing `861dd2e4` if the owner wants it. Limitations in §7 accepted. |
| P1-8 M0 | **Complete** (docs, uncommitted) | EOS facts, portal guide, SDK setup, licensing analysis, owner checklist | Owner: portal setup, SDK download, licence path (before M3). Some facts still `[UNVERIFIED]`. |
| P1-8 M1 | **Implemented, uncommitted, awaiting the owner's approval** | `coop_fragment` codec + 16 tests incl. 200-byte end-to-end | Owner review; decide commit/push; run on Windows CI once pushed. |
| P1-8 M2–M9 | **Not started** `[PLANNED]` | See below | Everything |

**Next steps** `[PLANNED]` (from `P1-8_eos_integration_plan.md` §14). Each step must keep gameplay, the protocol, the shared pause, ranged aiming and the TCP path unchanged unless the plan says otherwise.

| Step | Content | Needs from Epic? |
|---|---|---|
| **M2** Fake EOS transport | `coop_eos_transport` implementing `coop_net::transport` over an `eos_p2p_api` interface with an in-memory fake; uses `coop_fragment`; `coop_client` holds a generic `transport` pointer instead of the TCP type. Pass when the full co-op suite passes over the fake EOS transport. | **No** (no SDK, no portal) |
| **M3** SDK init + Device ID | `coop_eos_platform`: init, Device ID login (EOS Connect), Tick from existing pump points plus a client tick hook, shutdown; `COOP_EOS` build option, off by default; local untracked config file. Read `EOS_P2P_MAX_PACKET_SIZE` from the header. | **Yes**: SDK on the dev machine, portal product, deployment, client, licence path decided at least for private testing |
| **M4** Real EOS P2P | Real `eos_p2p_api`; client connects to a host Product User ID from the command line; log Direct/Relayed | Yes, plus two Windows PCs |
| **M5** Lobby + join code | `coop_eos_lobby`: create/search/join/leave, attributes, lobby-ID-override code, cap 4, version/mod mismatch message, host-leaves | Yes |
| **M6** Reconnection and lifecycle | Product User ID → reserved-slot reattach, "reconnecting…" UI, host-ended message, stale lobbies | Yes |
| **M7** UI | "Host online" (shows/copies code) and "Join with code" in the game; launchers kept | Yes (for real use) |
| **M8** Windows CI + package | CI fetches SDK and secrets, builds `COOP_EOS=on`, **private test packages only** until the licence question is settled | Yes, plus GitHub secrets and a decision on SDK storage for CI |
| **M9** Real-world validation | Different networks, relay vs direct, latency traces | Yes, plus real machines |

**Dependencies:**
- M2 needs M1.
- M3 needs M2 and the owner checklist.
- M4 needs M3.
- M5 needs M4.
- M6 needs M5.
- M7 needs M5/M6.
- M8 needs M3 (in practice after M7).
- M9 needs everything.
- **Public distribution of any EOS build is blocked by the licensing question (§8)**, independently of the code.

---

## 7. Known limitations and deferred issues

These are accepted. **Do not reopen them unless new evidence justifies it** (for example, a new bug report with different symptoms), and ask the owner first.

| Issue | What happens | Classification |
|---|---|---|
| **Idle double step** | After standing idle, the first key press can produce two quick steps. CDDA banks moves: a character acts while moves > 0, so moves saved while idle allow a quick double action. | Vanilla behaviour, visible in real time. `[KNOWN LIMITATION]`, intentionally deferred (P1-7 left banking and the action-cost model unchanged). |
| **Host keyboard type-ahead in combat** | The scheduler reads the host's keys only while the host character has moves. Keys pressed while an action is paid off (e.g. repeated attacks) stay buffered and replay one action per turn; after a kill the host may walk 6–7 tiles. Remote players are **not** affected (one pending move). | Vanilla input behaviour made visible by real time. `[KNOWN LIMITATION]`, **intentionally deferred** `[DECISION]`: options (a)/(b)/(c) in P1-7 plan §9.1 were **rejected for now**. Do not implement them. |
| **Mouse auto-travel (host)** | A vanilla left click on a map tile sets an auto-travel destination and can walk several tiles. On clients, mouse `SELECT` does nothing. | Vanilla behaviour. `[KNOWN LIMITATION]`. |
| **Disconnected characters stay in the world** | Still simulated and vulnerable; visible to other players (if alive, loaded and lit). | Design decision Q3. `[DECISION]`; grace period `[PLANNED]`. |
| **Reopened client joins as a new player** | The reconnect token is kept only in the client process's memory. Leaving and rejoining in the same process reclaims the slot; closing the game loses the token, so the next join takes a new slot and new character, and the old character stays. | Co-op limitation of the TCP prototype. `[KNOWN LIMITATION]`; persisted token per host `[PLANNED]` (possible later work; EOS M6 plans Product User ID-based reattach). |
| **Slots stay reserved until hosting restarts** | Reserved slots are never freed while hosting runs. After three "reopen as new player" events, joins are refused ("session full") until the host stops and starts hosting again. | Co-op limitation. `[KNOWN LIMITATION]`; a host option to free a slot is possible later work. |
| **Footprint sync latency** | Host footprints reach clients only with map chunks (the map-sync cadence), not as instant events. Measured live: present at the next sync about 2.5 ms after being made, written on the client about 10 ms later. Missing zombie footprints on the client were **not reproduced** in P1-7. | Co-op design (map chunks carry fields). `[KNOWN LIMITATION]`; revisit only with new evidence. |
| **5 h/day not usable yet** | The world/action clock separation is not implemented; `COOP_REAL_HOURS_PER_DAY` scales everything. | `[PLANNED]` (§2.2). |
| **Limited client actions** | Clients support move/bump-attack, wait, doors, pickup, look, aim/fire. Inventory, wield, reload, crafting etc. show the local scratch character or "not available". | `[KNOWN LIMITATION]` of the prototype; `[PLANNED]` later. |
| **No vehicles / non-player NPCs on the client** | Not synchronized. | `[KNOWN LIMITATION]` (out of scope so far). |
| **Saves** | Saving on the host stores remote players as ordinary NPCs. Do not rely on saves while testing. | `[KNOWN LIMITATION]` (`README-COOP.txt`). |
| **Network loss ends the client session** | No automatic reconnect; the client returns to the menu. | `[KNOWN LIMITATION]`; EOS M6 `[PLANNED]`. |
| **Upstream test failures** | A full `cata_test` run has 4–6 known, order- and seed-dependent upstream failures (`memorials`, `available_reloadables`, `monster_speed_description`, `achievements_tracker`), the same with and without co-op changes. | Upstream. Not co-op bugs. |

---

## 8. EOS licensing and distribution concern

**This is unresolved. Do not assume public EOS distribution is legally cleared.** This is not legal advice; the full analysis, quotes and sources are in `docs/coop/P1-8_M0_verification.md` §5.

### 8.1 The texts

**CDDA, the project's licence:** Creative Commons **Attribution-ShareAlike 3.0 Unported** (`LICENSE.txt`).
- **4(a):** you may not impose terms that restrict the licence or the recipient's rights. 4(b) applies the same to Adaptations.
- An **Adaptation** must carry the same licence.
- A **Collection** (independent works assembled together) does not extend the licence to the other works.

**EOS Developer Agreement**, last updated 15 February 2024, as read in M0:
- **3.1(c):** you may distribute the "Distributable Code" only "in object code format only as an **inseparable part of your Video Games**". End users must be bound by an **end user licence agreement that explicitly disclaims** any representations, warranties and liabilities related to the Epic Materials.
- **3.3.2:** credentials may be shared only with licensed EOS developers.
- **4.1(c):** you will not "combine, distribute, or otherwise use the SDK with any code or other content which is covered by a license that would directly or indirectly require that all or part of the SDK be governed under any terms other than those of this Agreement".

### 8.2 Why it is a potential conflict

1. **ShareAlike against 4.1(c).**
   - If a CDDA binary linked with the EOS SDK counted as an Adaptation, ShareAlike could be argued to reach the SDK. That is exactly what 4.1(c) forbids.
   - If it is only a Collection, it would not.
   - Neither text settles how this applies to compiled, linked software. CC licences are not designed for software.
2. **The required EULA against BY-SA 4(a).**
   - CDDA has no EULA.
   - Imposing end-user terms on a BY-SA work may count as "restricting" terms. Whether a disclaimer-only EULA covering only the Epic parts is acceptable is a legal question.
3. **"Inseparable part".** Shipping the DLL as an optional, separable add-on may fall **outside** the 3.1(c) grant.
4. **"Your Video Game".** It is unclear whether a fork of a community project counts.
5. **Credentials.**
   - Builds from public source cannot contain the owner's credentials, and forks cannot use them.
   - Whether shipping a Peer2Peer client ID and secret in a game client is acceptable under 3.3.2's wording is `[UNVERIFIED]`, even though Epic's own guides configure clients this way.

### 8.3 Why dynamic loading alone does not solve it

Loading `EOSSDK-Win64-Shipping.dll` at run time (`LoadLibrary`) lets the game start and play LAN without the DLL. But:
- shipping the DLL together with the CC BY-SA game is still "combine, distribute, or otherwise use the SDK with" that code (4.1(c));
- the 3.1(c) EULA requirement is unchanged;
- shipping the DLL separately conflicts with "inseparable part".

Dynamic loading reduces technical entanglement only. It does not answer the legal questions.

### 8.4 Approaches considered (M0 §5.3)

| | Approach | Summary |
|---|---|---|
| A | Static linking | Most clearly "inseparable", but the strongest "combine" and the most Adaptation-like. Probably not technically available: the SDK ships a DLL plus an import library. `[UNVERIFIED]` |
| B | Dynamic linking or run-time loading | The standard setup. The same 4.1(c) and EULA questions as A. |
| C | EOS optional; TCP/LAN always available | Two flavours. The non-EOS flavour has no Epic terms at all. The EOS flavour has B's questions. **This is the base the plan relies on regardless.** |
| D | Users fetch the DLL themselves | Bad UX. End users are not licensees and probably have no lawful way to obtain the DLL. Rejected as a practical path. |

### 8.5 What is safe now, and what needs a decision

**Safe facts, followed by the plan:**
- **Never commit** the EOS SDK, Client ID, Client Secret or encryption key to the repository.
- The game **must keep working without EOS** (TCP/LAN).

**Allowed by the owner's decision** (plan §13): EOS development and private tests may go ahead.

**Blocked:**
- A **public Windows package containing the EOS SDK** waits for a legal review, or for written clarification from Epic. The questions are in M0 §5.4.
- Whether private test builds handed to testers also need the EULA is `[UNVERIFIED]`.

---

## 9. Build, test and development workflow

### 9.1 Linux build (used throughout this project)

These are the commands recorded in the P1 reports (`P1-0`/`P1-1`/`P1-3` documents):

```bash
make -j4 RELEASE=1 LOCALIZE=0 TILES=0
```

```bash
make -j4 RELEASE=1 LOCALIZE=0 TILES=0 tests
```

- **Output:** `./cataclysm` (curses build) and `./tests/cata_test`.
- **`-j`:** pick a level that fits your CPU and memory.
- **Header changes:** dependency files did not always trigger rebuilds of code that includes changed co-op headers. After a header change, touch the dependents or do a clean rebuild.

### 9.2 Co-op tests

**Run from the repository root:**

```bash
./tests/cata_test --rng-seed 1 "coop_*"
```

- This runs every co-op test by name: **92** cases at the time of writing.
- It includes 7 hidden benchmark/report cases. With no `COOP_BENCH_*` environment variables they run short defaults.

**The Windows CI tag list** (85 cases; it includes `[coop_p17]` and `[coop_p18]`, which also carry `[coop_p16c]`):

```bash
./tests/cata_test --rng-seed 1 --order lex "[coop_p16c],[coop_p16],[coop_p15],[coop_p14],[coop_p13],[coop_players],[coop_clock]"
```

**Only the M1 fragmentation tests** (16):

```bash
./tests/cata_test "[coop_p18]"
```

**Tags:**

| Tag | Covers |
|---|---|
| `coop_clock` | P1-1 scheduler |
| `coop_players` | P1-2 registry |
| `coop_p13` | P1-3 player foundation |
| `coop_p14` | P1-4 networking |
| `coop_p15` | P1-5 gameplay |
| `coop_p16` | P1-6 in-game client |
| `coop_p16c` | P1-6c pause (and P1-7/P1-8 tests, via the extra tag) |
| `coop_p16d` | ranged pause |
| `coop_p17` | P1-7 input sync |
| `coop_p18` | P1-8 fragmentation |
| `[.]` | hidden benchmarks (`coop_bench*`, `coop_determinism`) |

**Practice used so far:**
- run with several seeds (for example 1, 2, 9) and with `--order lex`;
- for benchmarks, use `--rng-seed 20261128` (see `P1-0_measurement_harness.md`);
- run a full upstream suite (`./tests/cata_test --rng-seed <n>`) one at a time: it takes about 30 minutes and more than 8 GB RSS.

**Style:** the project uses astyle. Commit `2e02449b` formatted the co-op files, and `.github/workflows/astyle.yml` exists.

**Transport self-test without the game** (the same command Windows CI uses with `cl`):

```bash
g++ -std=c++17 -O2 -Isrc tools/coop_client/coop_net_selftest.cpp src/coop_net.cpp -o coop_net_selftest
```

### 9.3 Windows CI and package

**Workflow:** `.github/workflows/coop-windows-package.yml` ("Co-op Windows test package").
- **Triggers:** a push to `proto/p1-6-windows-package`, or a **manual `workflow_dispatch`** on any branch. P1-6 and P1-7 validation runs were started by hand on their branches.
- **Jobs:**
  - SDL3 shaders;
  - UltiCa tileset composition (pinned `I-am-Erk/CDDA-Tilesets` commit, CC BY-SA 3.0);
  - Windows MSVC Release x64 build (vcpkg static) of `cataclysm-tiles.exe` and the test binary.
- **Test steps:**
  1. `coop_net_selftest` (Winsock checks);
  2. host and client as two processes, over 127.0.0.1 and over the machine's LAN address;
  3. the co-op test suite with `COOP_TEST_TAGS`;
  4. after packaging: the packaged game starts, the tileset is complete, and no generated caches are shipped.
- **Packaging:** `tools/coop_client/windows/package.ps1`.
- **Output:** the ZIP artifact `cdda-coop-p1-6-windows-x64` (30 days). It is uploaded only if every step passed. Failure logs go to `coop-windows-failure-logs`.

**Rules from the owner** `[DECISION]`:
- Pushing and starting CI need explicit approval.
- Do not modify the workflow or the package for EOS work until M8 is approved.
- In M1, workflows and packaging were explicitly off limits.

### 9.4 Manual host/client validation

**Windows** (from the package; see `tools/coop_client/windows/README-COOP.txt`):
1. `Run-Network-Selftest.bat` (optional).
2. `Start-Host.bat`.
   - It presets `COOP_CLOCK_SCHEDULER=true` in `userdata\host` and sets `CATA_COOP_HOST=7777`.
   - In the game, choose New Game → Play Now!. The log shows "Co-op host listening on 127.0.0.1:7777".
3. `Start-Client.bat`, or `Start-Client.bat <address:port> [n]` for more clients.
   - Choose New Game → Play Now! (a scratch game). The log shows "Connected to the co-op host as player 2".
4. **LAN:** `Start-Host-LAN.bat` (binds 0.0.0.0, lists the IPv4 addresses) on the host; `Start-Client.bat 192.168.x.y:7777` on the other PC. Allow private networks in the Windows Firewall prompt.

**Linux** (as in the P1-6/P1-7 reports): two curses processes, for example in tmux.
- **Host:**
  - the option "[co-op prototype] Clock-driven scheduler" on (debug options);
  - `CATA_COOP_HOST=7777 ./cataclysm --userdir <host dir>`;
  - start a game.
- **Client:** `CATA_COOP_CONNECT=127.0.0.1:7777 ./cataclysm --userdir <client dir>`, then start any game with the same mods.
- **Traces:** `CATA_COOP_TRACE=<file>` on each process, then `tools/coop_client/trace_report.py` to compare.

**What to check:**
- both see each other move;
- melee is in real time;
- aiming pauses everyone, `GAME PAUSED - P<n> is aiming`;
- a host menu longer than about 0.25 s pauses everyone;
- a client leaves with `S`;
- the limitations in §7 are expected, not bugs.

---

## 10. Rules for AI-Assisted Development

These rules come from the owner's instructions during the project. Follow all of them.

1. **Inspect before modifying.** Read the relevant code, tests and documents first.
2. **Do not assume old reports match current code.** Verify against the repository and `git log`. This handover may also be out of date.
3. **Do not change gameplay decisions without asking** (§2). That covers player count, host authority, no host migration, time pacing, no Combat Mode, and shared pause and aiming behaviour.
4. **Do not expand scope without approval.** Do exactly the requested milestone or step.
5. **Do not commit or push unless explicitly requested.** Approval for one push does not extend to the next.
6. **Do not amend, rebase, reset, cherry-pick or otherwise rewrite existing commits** without permission.
7. **Do not clean up unrelated untracked files.** No `git clean`, no `git stash` of them, no deleting.
8. **Never modify, stage, commit or delete `docs/coop/P1-6_stability_audit.md`.**
9. **Prefer small, independently testable milestones**, each with automated tests.
10. **Preserve vanilla behaviour wherever possible.** Keep co-op code isolated, in `src/coop_*` and small guarded hooks.
11. **Do not reopen the intentionally deferred P1-7 issues** (§7) without new evidence and the owner's agreement.
12. **Do not start a later milestone before explicit approval.** M1 is done; **M2 has not started and needs approval.**
13. **Give concise, evidence-based reports** with exact test results: commands, counts, pass/fail.
14. **Distinguish verified facts, assumptions and unknowns** in every report.
15. **Never expose EOS secrets.** Client ID, Client Secret, encryption key, Product/Sandbox/Deployment IDs: never in commits, logs, chat, issues or files in the repository. Never ask the owner to paste passwords, private keys or secrets into chat. Secrets belong in a local untracked config file (M3) and GitHub Actions secrets (M8).

**More constraints the owner has used:**
- Keep the P1-8 planning documents uncommitted until the owner approves.
- Do not add EOS headers, libraries or DLLs, credentials or `COOP_EOS`, and do not download the SDK, before the milestone that calls for it is approved (M3/M8).
- Do not change the action-cost model, the repeat window, shared pause, ranged aiming, host authority, player slots or gameplay message definitions unless the milestone explicitly calls for it.
- Do not commit or push in reaction to automated hooks or reminders that ask you to. Only the owner's explicit instruction counts.
- Keep the owner's personal data (email and the like) private.

**Owner's working preferences:**
- Ready-to-use **English prompts** for coding agents, and clear implementation stages.
- Minimal unnecessary audits: move development forward, and don't keep revisiting accepted limitations.
- No premature commits or pushes.
- **Windows-ready** builds and packages where practical. The owner tests on Windows with two or more game windows or PCs.
- At the end of each task, a short report:
  - files changed;
  - tests run, with exact results;
  - working-tree state;
  - what remains;
  - then stop and wait for approval.

---

## 11. Document map

All paths are under `docs/coop/`:

| Document | Use |
|---|---|
| `00`–`02` | Phase 0 audits and **decision record Q1–Q15** (`02_phase0_audit_rev2_reconciliation.md`) |
| `03_phase1_plan_rev2.md` | Phase 1 plan and order of prototypes (partly historical; EOS was "P1-7" there, now P1-8) |
| `04_world_time_scale_and_p1-1_design.md` | Time model; §6 = 5 h/day decision and clock classification |
| `05*`, `07*`, `08*` | Clock, effect, EOC and mod audits for the time model |
| `06_combat_mode_design.md` | **Historical**: the removed Combat Mode |
| `P1-0` … `P1-6*` reports | What each prototype built and how it was tested |
| `P1-6_stability_audit.md` | Owner's untracked document: **do not touch** |
| `P1-7_input_and_world_sync_plan.md` | P1-7 plan, measurements, changes, Windows follow-up (§9) |
| `P1-8_eos_integration_plan.md` | EOS architecture and roadmap M0–M9 (untracked) |
| `P1-8_M0_verification.md` | Verified EOS facts, portal guide, licensing, owner checklist (untracked) |
| `PROJECT_HANDOVER.md` | This document (untracked) |

---

## 12. Starting Instructions for the Next AI Assistant

Do these in order. **Change nothing during steps 1–5.**

1. **Read this document completely**, then skim `P1-8_eos_integration_plan.md` §14 and §17 and `P1-7_input_and_world_sync_plan.md` §9.
2. **Inspect the Git state:**

   ```bash
   git status --short --branch
   ```

   ```bash
   git log --oneline -8
   ```

   ```bash
   git branch -a
   ```

   Compare the result with §5. In particular, check:
   - whether `861dd2e4` is pushed;
   - whether the M1 files and P1-8 documents exist (they are not in GitHub unless the owner committed or moved them).
3. **Verify the actual code and working tree.**
   - Confirm `src/coop_fragment.*` and `tests/coop_fragment_test.cpp` exist.
   - Confirm that no EOS code exists: search for `eos` in `src/`.
   - Build, and run the co-op tests (§9.2) if the environment allows.
4. **Identify the exact current milestone.** As of this document: P1-8 M1 is done and awaiting the owner's approval. **M2 has NOT started.** Do not assume it has, even if you find partial notes.
5. **Do not modify anything during this review.** No edits, no staging, no commits, no pushes, no cleanup, and never touch `docs/coop/P1-6_stability_audit.md`.
6. **Report to the owner:**
   - your understanding of the project and its current state;
   - any differences from this document;
   - the exact test results, if you ran them;
   - the proposed next step. Normally that is: the owner approves M1 and decides whether to commit it, then approves M2, the fake EOS transport, which needs no Epic portal or SDK.
7. **Wait for the owner's explicit approval** before implementing anything.
