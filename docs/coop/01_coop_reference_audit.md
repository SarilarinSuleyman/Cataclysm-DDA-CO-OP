# Task 1: Audit of busterbogheart/Cataclysm-DDA-multi

- **Inspected:** `https://github.com/busterbogheart/cataclysm-dda-multi`, HEAD `3db51005c14b6b86cdb68f4a894d972a4847c79c` (2026-10-25, "docs(mp): stop calling Magiclysm unsupported or experimental").
- **Method:** a read-only shallow clone (depth 1) outside our fork. I read the code, not only the README. Nothing was built or run.
- **Licence:** `LICENSE.txt` is the same CC-BY-SA 3.0 as upstream CDDA. No separate licence for the multiplayer code was found.

## Legend

- **VERIFIED:** read directly in the code at the cited file and line.
- **CLAIMED:** stated in that project's comments or docs. I did not reproduce it. Their own "measured" numbers fall here.
- **ASSUMPTION:** my inference. It is not proven.

---

## 1. Executive summary

1. **A mature 2-player co-op mod, not a real-time engine.** VERIFIED. It is a large, actively debugged project:
   - about 27.7k lines of new `src/mp_*` code
   - 616 hook lines spread across 57 upstream source files
   - It is built on a **turn-based lockstep grant/ack cycle**, with opportunistic fast-forward.
   - Real-time is listed as future "Phase 6" in their `ARCHITECTURE.md:302-304`. No real-time scheduler exists in the code.
2. **It is not purely host-authoritative.** VERIFIED. The client runs its **own local copy of the world**, generated from the host's seed, and simulates part of it. Authority is split:
   - The host owns monsters, fields, vehicles, NPC AI, z-position and the save.
   - The client owns its own body, nutrition, its combat hit reports and some spell effects.
   - Many of their documented bugs come from the two simulations diverging.
3. **Only two players are supported, structurally.** VERIFIED.
   - Every piece of partner state is a single global: one `remote_player_npc_id` and one `remote_player_connected` (`mp_gamestate.cpp:664-665`), plus about 479 file-scope `static` declarations.
   - Going to 4 players (the project target; see reconciliation §I) is a rewrite of the state model, not a constant change.
4. **Remote players are host-side NPC "proxies".** VERIFIED. This confirms that representing remote players as `Character`/`npc` works. It also shows how many special cases that needs: messages, monster attitude, NPC pushing, melee visibility, lighting and helper logic.
5. **The co-op experience is the most valuable reuse.** Directly reusing the code is limited by its tangle of 2-player and lockstep assumptions. The best reuse is:
   - a catalogue of the failure modes they found, which becomes our regression checklist
   - several small, separable techniques

---

## 2. Networking architecture and protocol

| Aspect | Finding | Status |
|---|---|---|
| Topology | Listen server inside the host's game process (`--host`), or a headless `--server`. Clients connect directly. | VERIFIED (`mp_server.h`, `mp_gamestate.h:575-589`) |
| Transport | TCP only, with `no_delay` and keep-alive (`mp_server.cpp:212-216`). No UDP or unreliable channel. | VERIFIED |
| Library | Standalone Asio, vendored under `src/third-party/asio`. Upstream and our fork do not have it. | VERIFIED |
| Threading | The Asio io thread pushes into a mutex-guarded `event_queue` that the game thread drains (`mp_queue.h`). Heartbeats run on the io thread, so they survive host modals (`mp_server.h:44-49`). | VERIFIED |
| Framing | One JSON object per line. Messages over 512 bytes are zstd-compressed (level 3) and base64-wrapped as `{"z":"…"}` (`mp_server.cpp:110-135`). zstd is already vendored upstream. | VERIFIED |
| Message style | Hand-built JSON strings (`"{\"type\":\"…\"}"`), parsed with `msg.find(...)` substring checks in many places (for example `mp_gamestate.cpp:6734`, `7983`). | VERIFIED |
| Message types | About 30 `type`s (state, map_sync, overmap_sync, vehicle_step, trade_delta, chat, heartbeat, peer_modal, intent, …) and about 40 `action`s (move, pickup, drop, eat, smash, pldrive, cruise, worn_sync, activity_start/end, …). | VERIFIED (by grep) |
| Handshake | `hello`, then `version_probe` (the build commit must match exactly), then a plaintext password, then `welcome` (world name, overmap seed, host overmap tile, mod list), then `join`. | VERIFIED (`mp_server.cpp:594-720`) |
| Security | Plaintext password over plain TCP, no encryption, and a trusted client (their own design note: "this design trusts the client"). | VERIFIED |
| NAT/discovery | None. Direct IP and port, typically over a user VPN such as Tailscale, Radmin or ZeroTier (`mp_server.h:74-81`). No relay, no lobby, no EOS or Steam. | VERIFIED |
| Player cap | `if( authed >= 2 )` rejects with "Server is full (max 2 players)" (`mp_server.cpp:674`). The count excludes the joining session and the local host. The global state supports exactly one remote partner. | VERIFIED (code). The effective runtime cap is 1 remote player. That is an ASSUMPTION from the singular globals. |

**Protocol suitability for us:**
- Line-delimited JSON over a single TCP stream is easy to debug.
- It has head-of-line blocking and no unreliable channel.
- It does not map onto EOS P2P, which is packet- and channel-based with reliability options.
- Their own comments record per-turn broadcasts measured at **~58 ms to serialise** and **1,158,697 bytes** before compression (`mp_gamestate.h:97-103`, `mp_server.cpp:306`). These are CLAIMED figures and show that full-snapshot JSON is expensive.

## 3. Time model: lockstep grants

VERIFIED in `do_turn.cpp` and `mp_gamestate.cpp:9918-10300`:

- **The host's `do_turn` still blocks on the host's own `handle_action()`**, exactly as in single-player.
- Each turn, the host calls `grant_client_turn()`, which credits the client's proxy with speed-scaled moves and broadcasts state.
  - Their 2026-08-15 fix clamps the positive balance to one turn (`mp_gamestate.cpp:9958-9990`), because ack lag let the client gain free AP (CLAIMED measurement: 1.58× the AP).
  - The negative balance (move debt) is kept, which is faithful to single-player.
- Before `monmove()`, the host calls `wait_for_client_action()`, which blocks until the client acks (`do_turn.cpp:1391-1394`).
- **The world advances only when both players have acted.** If either player stops to think, the other waits. Their "intent telegraph" feature exists to show the waiting player who is holding things up (`mp_intent.h`).
- **Fast-forward** (`should_fast_forward()`, `mp_gamestate.h:656-666`, `10256+`):
  - It enters **automatically when both sides are in a "passive" activity**: craft, read, wait, sleep, and so on.
  - There is **no explicit consent step**.
  - It exits when single-player's own distraction logic cancels either activity.
  - A lead window caps how far one side may run ahead (`MP_FF_MAX_LEAD_TURNS = 30`, `mp_gamestate.cpp:10235`).
  - A `peer_modal_hold` packet stops fast-forward while either player has a blocking dialog open (`mp_gamestate.h:854-892`).
- Their 2026-08-30 change removed a host-only sleep bypass. Sleep now goes through the same fast-forward path, which requires both sides to be passive.
- Their `ARCHITECTURE.md:105-124` design note describes the same shared, consent-based time skip we approved. Their code implements implicit consent ("both are passive") rather than an explicit prompt. ASSUMPTION: their sleep-join prompt may exist elsewhere; I did not find one.

**Against our approved model:**

| Approved requirement | Their behaviour | Fit |
|---|---|---|
| 1 real second = 1 game second, continuous | Turn advances only when both players act | ❌ Different paradigm |
| Preserve the moves/AP economy | Preserved, with careful debt and clamp handling | ✅ Lessons reusable |
| Fast-forward only with explicit consent from ALL players | Implicit: both passive | ⚠️ Adaptable |
| Danger to any player stops fast-forward | Single-player distraction logic on each side; parity not guaranteed. They log `mp_log_distraction_check` precisely because one side's cast can break while the partner's runs on (`mp_gamestate.h:1052-1063`). | ⚠️ We need a host-side, all-players danger check |
| One player's long activity never forces others to wait or fast-forward | Under lockstep the partner either waits or both fast-forward | ❌ |

## 4. Player representation

VERIFIED:
- The host's own player stays `avatar u`.
- The client is a host-side **`npc` proxy** flagged as remote. `monmove`/`do_turn` skip its AI (`do_turn.cpp:518`, `monmove.cpp:584`) and tick its activities through `mp_tick_proxy_activity`.
- On the client side the roles are mirrored: the client's own character is the local `avatar`, and the host appears as an `npc` proxy in the client's world.
- Special cases needed so the proxy behaves like a player:
  - friendly-monster attitude: zombies otherwise attack an Animist's partner (`mp_gamestate.h:210-222`)
  - NPCs must not shove the proxy (`mp_npc_treats_as_player`)
  - neutral NPCs anger on ranged hits (`mp_is_client_proxy`)
  - melee messages use the attacker's own view (`mp_remote_attacker_sees`)
  - first- versus third-person message relay (`mp_proxy_msg_scope`, with manual "You" → name substitution)
  - light injection for the partner's flashlight
  - teleport refusal beyond the separation limit
  - crafting-helper integration
- The comment at `mp_gamestate.h:504-510` records that **character ids are per-world sequential and the client runs its own world**, so the two avatars can hold the same id. This is CLAIMED as a cause of a crafting bug.

**Lesson:** a `Character`-derived representation is viable, but every `is_avatar()`/`get_avatar()` decision point needs a deliberate classification. Their project patches these one at a time as bug reports arrive. This supports Phase 0 §3 (classify the 1,317 call sites) rather than contradicting it.

## 5. Systems

| System | How it works | Status |
|---|---|---|
| Movement | The client moves locally, sends `move`, and the host moves the proxy. The host is authoritative for z-level: ramps and falls arrive by host teleport, and client gravity is suppressed (`mp_gamestate.h:718-730`). The client skips the "stuck in wall" stagger (`do_turn.cpp:827-832`). | VERIFIED |
| Combat (client) | The client resolves its own attacks against its **local copies** of host monsters and reports `client_monster_hits` and kill reports. The host applies them (`mp_gamestate.cpp:3447`, `7983-7991`). **Combat outcomes are effectively client-authoritative.** | VERIFIED |
| Combat (monsters) | Monster AI runs only on the host (`do_turn.cpp:1397-1415`). The client receives the monster list (create, update, cull) and keyframes (`mp_server_mon_force_resend`). | VERIFIED |
| Inventory | The client avatar's inventory is local truth. Worn and wielded items are mirrored to the proxy through `worn_sync`. A full item-UID protocol is only a design draft (`doc/MP_INVENTORY_SYNC_DESIGN.md`, "not implemented", 2026-05-18). Item passing uses `trade_delta`. If the client carries items the host cannot resolve, the proxy inventory is incomplete (`mp_partner_items_incomplete`). | VERIFIED; the draft status is CLAIMED by that doc |
| Crafting | Runs locally on each side's avatar. Helper bonus through `ACT_HELP_PARTNER`. Their logs show both sides consuming tools for what looked like one shared craft (`mp_gamestate.h:494-537`). | VERIFIED code; bug CLAIMED |
| Vehicles | Physics (`vehmove`) runs only on the host (`do_turn.cpp:1369-1376`). The client sends `pldrive`/`cruise`/`control_vehicle`/… and receives per-tile `vehicle_step` packets plus snapshots on request. | VERIFIED |
| NPCs | Host AI only. Client copies of host NPCs report hits and suppressed deaths (`mp_client_npc_copy_dies`). Random NPCs are a "warn" setting for co-op worlds (`mp_world_coop_block`). | VERIFIED |
| Fields, fire, gas | Processed only on the host (`do_turn.cpp:1377-1379`). The client receives tile changes. | VERIFIED |
| Items, rot, weather, scent, sounds, explosions | **Run on the client too**: `m.process_items()`, `weather.update_weather()`, `scent.update`, `process_explosions` and `process_sounds` are not gated (`do_turn.cpp:868`, `1357-1385`). Sounds made by the client are relayed for host monsters to hear. | VERIFIED. That this causes divergence is an ASSUMPTION; corpse revival is a CLAIMED instance (`mp_gamestate.h:318-325`: 33 local revivals versus about 3 on the host). |
| Magic | Separate `mp_magic.cpp` (1.3k lines). Spells are cast locally and their effects sent as ops. Death spells and EOCs are suppressed on the client. | VERIFIED |
| Map sync | `map_sync`/`overmap_sync` tile-change scans within about a 20-tile radius, widened for spells, plus `resync_request`. | VERIFIED |
| Chat, notes, templates, high-five, shout | Implemented. | VERIFIED |

## 6. Reality bubble

VERIFIED:
- There is one shared bubble around the host. The host's `avatar` still drives `game::update_map()`.
- `MP_SEPARATION_LIMIT = 68` tiles (`mp_gamestate.cpp:1489`):
  - warning tiers at ≥50 and ≥57 tiles, with hysteresis
  - at the limit, the calendar is auto-paused (`get_separation_tier`, tier 3)
  - teleports beyond 68 tiles are refused
- On join, the client generates the overmap from the host's seed in a local "scratch world", then is teleported to the host's overmap tile.

**Limitations:**
- The bubble follows the host only, not the group centre.
- The limit is a hard leash.
- Nothing in the code prepares for multiple bubbles. Their Phase 5 "split reality bubbles" is described in `ARCHITECTURE.md:299-300` with no code. VERIFIED: no such code found.

## 7. Save/load

VERIFIED:
- The host's normal single-player save is canonical.
- Extra sidecars in the world folder:
  - `mp_player_<name>.json`, holding the client proxy NPC serialised, **keyed by sanitised character name** (`mp_gamestate.cpp:4661-4682`)
  - `mp_world.json` marker
  - `mp_npc_cleanup.json`
  - `mp_kill_tally.json`
- Stale proxies are purged **by name** on spawn (`purge_npcs_by_name`).
- The client also keeps a local scratch world and character. `mp_after_quicksave` sends `save_request`, the host saves, and the host answers `save_done` "so the two stores stay in step" (`mp_gamestate.h:745-749`).
- Autosave is suppressed on the client (`do_turn.cpp:860`).
- **No transactional save.** Phase 0 risk #9 still stands.
- Keying characters by name collides as soon as two players pick the same name. That is an ASSUMPTION; I did not run it.

## 8. Engineering quality signals

- **No automated multiplayer tests.** VERIFIED: nothing under `tests/` matches mp/multi beyond unrelated single-player files. Their correctness evidence is log-driven diagnosis (`mp_log`, `~/cdda-mp-*.log`), with many `DIAGNOSTIC` and `TEMP diag` blocks still in place.
- **A "rule 4: minimise upstream merge conflicts" discipline.** VERIFIED in comments. Single-player files carry one-line `cata_mp::` callouts, and the logic lives in `mp_*.cpp`. This is a good pattern and matches Phase 0 risk mitigation #2.
- `mp_gamestate.cpp` is a single 21,831-line file. That makes extraction hard.
- `ARCHITECTURE.md` is **partly aspirational**. It says "the client only sends intent. Never state", but the code sends HP, hits, worn items and nutrition. Judge from the code, not the docs.
- Their code references a `ROADMAP.md` that **is not in the repository**.

## 9. Reuse assessment

| Item | Reuse | Notes |
|---|---|---|
| Failure-mode catalogue | **High: adopt as a regression checklist** | Item-reference staleness when the network mutates state during a modal (`mp_ui_item_ref_guard`, two SIGSEGVs); deadlocks; AP accumulation from ack lag; message person and translation in relays; friendly-monster and NPC treatment of other players; lighting from other players; distraction parity; duplicated world events (corpse revival, death spells); id collisions; mod-mismatch crash (`rune_animist`); join during host load. |
| Callout pattern ("rule 4") | High | Keep multiplayer logic in new files; single-player files get one-line hooks. |
| Version and mod handshake | High (concept) | Exact commit match plus mod-list equality. Phase 0 already proposed a content hash; their 2026-08-30 Magiclysm crash confirms it is needed. |
| zstd frame compression | Medium | The concept is reusable. Base64 inside JSON lines is not needed with a binary transport. |
| Proxy special cases (attitude, NPC push, melee view, lighting, first aid range, helpers) | Medium | Port the *logic* into our `Character` classification work. The code assumes one partner. |
| Vehicle step broadcast and host-only physics | Medium | Same authority split we want. |
| Asio TCP server | Low | We need packet/channel semantics (UDP backend and EOS P2P). |
| Lockstep grant/ack and fast-forward lead window | Low for the runtime | Incompatible with real-time. AP debt and clamp rules are useful when designing per-tick move accrual. |
| Client-side world simulation and hit reporting | **Avoid** | Conflicts with host authority. It is the source of a whole class of their divergence bugs. |
| `mp_gamestate.cpp` wholesale | Avoid | Built around one partner and lockstep. |

Licence: both projects are CC-BY-SA 3.0, so adapting code with attribution appears permissible. This is not legal advice; it belongs to the existing Phase 0 licensing review item.

**Decision Q5 (2026-11-28):** adapting useful code is permitted, provided its licence, attribution and copyright obligations are respected. Required notices are preserved, every reuse is logged in `docs/coop/THIRD_PARTY_REUSE.md` (source file, commit, our destination, licence and the changes made), and licence compatibility is verified before any distribution. The project is **not** used as the foundation of our game.

## 10. Compatibility with our host-authoritative real-time model

**Not compatible as a base. Compatible as a reference.**

Changes needed for 4-player real-time (the target was 8 when this audit was written; updated per reconciliation §I):
1. Replace lockstep with a wall-clock scheduler (Phase 0 §4.1).
2. Replace all singular partner globals with per-player session state for up to 4 players.
3. Remove client-side world simulation. Clients hold a mirror and send intents; the host resolves combat and inventory.
4. Replace the JSON-over-TCP stream with a channelled transport abstraction (UDP/loopback and EOS).
5. Make the host a client of a separate simulation, rather than the authoritative loop blocking on the host's UI. They needed `peer_modal_hold`, heartbeats on the io thread, deferred item applies and re-entrant pumping precisely because the host UI and the simulation share one loop.
6. Add explicit all-player fast-forward consent and a host-side danger check covering every player.
7. Save characters by stable player id (EOS ProductUserId or local id), not by name.
8. Add automated multi-client tests.

## 11. Open points from this audit

- I did not build or run their game, so all runtime behaviour above is from code reading. Their measurements are CLAIMED.
- Shallow clone: no history analysis of how their design evolved.
- I did not check their website (cddacoop.com) or Discord.
- Their missing `ROADMAP.md` may hold real-time or multi-bubble plans I could not see.
- Whether the effective cap is 2 or 3 sessions (`authed >= 2` excludes the joining session) is uncertain from code alone. It doesn't matter for us.
