# P1-8: Epic Online Services (EOS) integration — plan (planning only)

**Status**
- Plan only. No code, build script, workflow or dependency has changed for P1-8.
- Not committed; nothing pushed.
- **M0 verification done (2026-12-01):** facts re-checked against full official pages. Corrections are in **§16**; details in `P1-8_M0_verification.md`. Where they differ from the text below, §16 wins.

**Baseline**
- Branch `proto/p1-7-input-and-world-sync`, local head `861dd2e4`.
- P1-7 range `727dc1c0..861dd2e4`; `e95d4149` is pushed and passed Windows CI.

**Numbering**
- P1-6: pause, ranged aiming, multiplayer stability.
- P1-7: input responsiveness and world synchronization.
- **P1-8: EOS validation** (this document). In `03_phase1_plan_rev2.md`, EOS validation was numbered P1-7.

**Goal (player experience)**
- One player hosts; up to 3 others join with an invitation or a short join code. 4 players at most.
- No port forwarding, no IP addresses, no dedicated server.
- Host-authoritative.
- Direct peer-to-peer where possible, Epic relay otherwise.
- No Steam requirement.

**How EOS facts were checked**
- The documentation host (`dev.epicgames.com`) could not be fetched from this environment: its address did not resolve.
- Every EOS fact below comes from **official Epic pages, read through web-search results** (listed in §15).
- Items marked **[verify]** must be confirmed in the SDK headers or by a page read once the SDK and portal are available (milestone M0).

---

## 1. Current architecture (inspected code)

### 1.1 Transport (`src/coop_net.h/.cpp`)

**The interface** `coop_net::transport`:
- calls: `send( peer_id, frame )`, `poll()` (returns `connected` / `disconnected` / `message` events in arrival order), `disconnect( peer_id )`, `is_open( peer_id )`;
- frames: opaque byte vectors, delivered **reliable and ordered per peer**;
- a host has many peers; a client has one (the host, peer 0).

**Backends:**
- `loopback_hub`: in memory, deterministic, used by every co-op test.
- `tcp_host_transport` / `tcp_client_transport`: non-blocking sockets, frames length-prefixed on the stream, `TCP_NODELAY`; Windows (Winsock) and POSIX.
- `max_frame_size = 64 KiB`; larger frames are refused.

The header already names the production backend as an EOS transport implementing the same interface. **The architecture was designed for this.**

### 1.2 Protocol and handshake

**Versioned binary messages** (`protocol_version = 6`):
- `hello` / `welcome` / `reject`, `input` / `input_result`, `state`, `map_chunk`, `appearance`, `overmap`, `log`, `ui_request` / `ui_answer`, `bye`;
- strict decoders: a malformed frame never reaches game code;
- **typical frame sizes:** a map chunk is roughly 1–2 KB; a state is a few hundred bytes to a few KB; a hello is under 200 bytes.

**Handshake** (`host_session::impl::handle_hello`):
- compares protocol version, build id (`local_build_id()`) and content hash (`local_content_hash()`), and rejects mismatches with a reason;
- a `token` in the hello reclaims a reserved slot.

### 1.3 Sessions, identity, slots

- **Host:** `coop_session::env_host_poll()` starts hosting when `CATA_COOP_HOST=<port>` is set. `CATA_COOP_BIND` sets the listen address (127.0.0.1, or 0.0.0.0 for LAN); `CATA_COOP_INFO` writes port, build and content hash.
- **Client:** `coop_client::run_frame()` connects when `CATA_COOP_CONNECT=<ip:port>` is set. The Windows package starts both through `.bat` launchers (`tools/coop_client/windows/`).
- **Slots:** slot 1 is the host; remote players get slots 2–4 (`coop_players::max_players = 4`); a fifth is rejected with "session full".
- **Identity:** a random **token** per slot (not a credential; P1-4 notes identity and authentication belong to the EOS step).
- **Disconnect** (P1-7 §9.2):
  - the character stays in the world and keeps being simulated;
  - the slot stays reserved for a token reconnect;
  - the client keeps its token only in memory, so a reopened client joins as a new player;
  - slots are never freed while hosting.

### 1.4 Host authority and P1-6 / P1-7 systems (all stay as they are)

- **Authority:**
  - inputs are validated by the host (rate limit, flood cut-off, replay, pause epoch, action arguments) and executed with CDDA's code;
  - clients only mirror state;
  - one pending movement per player (P1-7).
- **Shared pause:**
  - a host screen open for more than 250 ms pauses everyone;
  - a remote player aiming holds the pause (`aim_begin` / `fire` / `aim_end`);
  - holder disconnect, host Esc, or session stop ends it;
  - the pause epoch makes inputs sent before a pause invalid after it.
- **Polling:** the session is pumped between scheduler ticks (every 16 ms) and by the input background hook while the host is in a screen. The client pumps the network every 8 ms during its key wait.

### 1.5 Build, packaging, tests

**Windows CI** (`.github/workflows/coop-windows-package.yml`, manual or on the package branch):
- MSVC Release x64 with vcpkg;
- Winsock self-test (`tools/coop_client/coop_net_selftest.cpp`);
- two-process TCP tests (127.0.0.1 and the LAN address);
- the co-op Catch suite (`[coop_*]` tags, 68 tests);
- the package (`package.ps1`), a packaged-start check, and the ZIP upload.

**Tests:** all game-level co-op tests use `loopback_hub`; transport tests cover TCP.

### 1.6 What EOS can and cannot reuse

- **The protocol, session, slots, pause, aiming, sync, tests and client application need no change** if EOS provides a `transport` with the same guarantees: ordered and reliable per peer, frames up to 64 KiB.
- **EOS P2P does not provide that directly** (§5): its packets have a small fixed maximum (1170 bytes reported; **[verify]** in the header, M0). So EOS needs an **adapter transport** that adds fragmentation and maps EOS users to peer ids, not a change to the game protocol.
- **TCP stays:** for LAN and offline play, and as the reference backend in CI.

## 2. Recommended EOS architecture

```
          game (unchanged)                     EOS layer (new, optional)
 ┌──────────────────────────────┐   ┌───────────────────────────────────────┐
 │ coop_session / coop_client   │   │ coop_eos_platform: init, Connect login │
 │ (protocol v6+, slots, pause, │   │   (Device ID), Platform_Tick, shutdown │
 │  aiming, sync)               │   │ coop_eos_lobby: create/find/join/leave │
 │            │                 │   │   lobby, join code, member events      │
 │   coop_net::transport  ◄─────┼───┤ coop_eos_transport : transport         │
 │   (loopback | TCP | EOS)     │   │   P2P sockets, fragmentation,          │
 └──────────────────────────────┘   │   ProductUserId <-> peer_id            │
                                    └───────────────────────────────────────┘
```

- **Identity:** EOS Connect with **Device ID**. No Epic account is needed; one anonymous, persistent ProductUserId (PUID) per PC. Officially supported on Windows, macOS and Linux desktop (§15 [C1]).
- **Matchmaking:** **EOS Lobbies**. The host creates a lobby with at most 4 members; clients find it by join code and join it. The lobby carries only metadata (build, protocol, content hash, host PUID) and membership, no game data.
- **Data:** **EOS P2P** between each client and the host (a star; no client-to-client connections), with the default relay control "allow relays": direct first, Epic relay if direct fails (§15 [P1]).
- **Game protocol:** unchanged, carried by `coop_eos_transport` as reliable-ordered fragmented frames.
- **Optional at runtime:** the EOS layer is used only when chosen ("Host online" / "Join with code"); LAN/TCP keeps working without EOS.

**Why:**
- It reuses the transport seam the prototype was built around, so gameplay sync is untouched.
- Device ID avoids Epic accounts, brand review and the overlay/bootstrapper (needed only for Epic account login and social features, §15 [O1]).
- Lobbies give join codes, member limits and host-leaves handling; P2P gives NAT traversal and relay.

## 3. Lobby creation and joining

**Host: "Host online game"**
1. Initialize EOS; log in with Device ID (create the device id on first run).
2. Create a lobby with these settings:
   - `MaxLobbyMembers = 4`;
   - `bDisableHostMigration = true` (game state lives on the host; no migration);
   - permission `JOINVIAPRESENCE` (not searchable) with `bEnableJoinById = true`, and the join code as the **lobby ID override** (M0 correction, §16);
   - a bucket id of the form `cdda-coop:v<protocol>`.
3. Set lobby attributes, all public:
   - `SOCKET`: a random per-game socket name (M0 correction: Epic advises a secret, ephemeral socket name);
   - `PROTO`: protocol version;
   - `BUILD`: build id;
   - `CONTENT`: content hash;
   - `HOSTPUID`: the host's PUID.
4. Show the join code (and a copy button) in game.
5. Listen for P2P connection requests on that socket name. **Accept only requests from current lobby members.**

**Client: "Join with code"**
1. Initialize EOS; log in with Device ID.
2. Join by ID: `EOS_Lobby_JoinLobbyById( code )`. "Not found" means a wrong or stale code. (Attribute search is only a fallback.)
3. Compare `PROTO` / `BUILD` / `CONTENT` with the local values. On a mismatch, show a clear message and do not join; the host's handshake check stays as a second line of defence.
4. Join the lobby. A full lobby (4 members) refuses; that is the fifth-player rejection at the lobby level, and the host's "session full" stays as a backstop.
5. Open the P2P connection to `HOSTPUID` on the lobby's `SOCKET` name.
6. Send the existing `hello` and receive `welcome` / `reject`, exactly as today.

**Leaving:** a client leaves the lobby and closes P2P. When the host leaves, the lobby is closed (no migration) and every client gets a "host ended the game" message.

**Facts relied on** (§15 [L1–L4]):
- Lobby requires a Connect PUID.
- Members limited through `MaxLobbyMembers`. The service maximum (64 per search snippet) is **[verify]** in the header; we need only 4.
- Permission levels: `PUBLICADVERTISED` (findable), `JOINVIAPRESENCE` (not searchable; anyone with the lobby id may join), `INVITEONLY` (join only by invitation from a member).
- `bDisableHostMigration` is set at creation.
- `bEnableJoinById` allows `EOS_Lobby_JoinLobbyById`.
- Searches use parameters (implicit AND), a lobby id, or a target user, and these are mutually exclusive.
- **[verify]:** attribute size/count limits, rate limits, the `SetMaxResults` cap, and how an `INVITEONLY` lobby behaves with `JoinLobbyById`.

## 4. Invitation and join-code flows

**Join code (primary, works with Device ID only)**
- **Format:** 6–8 characters from an unambiguous alphabet (no 0/O/1/I), random per lobby.
- **Lookup (M0 correction):** the code **is the lobby ID**, set through the lobby ID override, and the client joins with `EOS_Lobby_JoinLobbyById`. The override length range and collision handling are **[verify]** (header and test; on a collision the host retries with a new code).
- **Sharing:** the host shares it by any chat. The game offers "copy to clipboard"; a "join on start" option on the client takes `--coop-join <CODE>` (and a launcher `.bat`).

**Invitation (later, optional)**
- EOS lobby invitations (`EOS_Lobby_SendInvite`) target a known PUID.
- With Device ID, players have no friends list to pick a PUID from. Real social invitations (an invite button that reaches a friend) need **Epic Account Services**: Auth login, Friends/Presence, overlay, bootstrapper and brand review on the portal.
- They are therefore **out of the first EOS milestones**. The "invitation" is the join code, or a `cddacoop://join/<CODE>` link added later if wanted. Decide after M6 whether Epic accounts are worth adding.

**Alternative (fallback):** a searchable `JOINCODE` attribute on a `PUBLICADVERTISED` lobby. M0 prefers the lobby ID override, which needs no search and gives no public listing.

**Security of codes:** codes are guessable at low rates, and a lobby holds at most 4 members. The host can lock the lobby (switch it to `INVITEONLY`) once full or on request, and can kick a lobby member, which also closes their P2P connection. **[verify]** search rate limits.

## 5. P2P connections and relay fallback

**Facts** (§15 [P1–P7]):
- P2P requires Connect-authenticated users (PUIDs).
- **Connection setup:**
  - a connection is requested with `EOS_P2P_AcceptConnection` (or the first send);
  - the remote side receives `EOS_P2P_AddNotifyPeerConnectionRequest` for its socket id and must accept the same socket id;
  - "Both users must accept a given SocketId before a connection is established".
- **NAT traversal:**
  - default `EOS_RC_AllowRelays`: a direct (STUN-assisted) connection is tried first, and relays are used only if that fails;
  - `EOS_RC_NoRelays` forbids relays;
  - `EOS_RC_ForceRelays` always relays ("will add latency to all connections, but will hide IP Addresses from peers");
  - peers with incompatible relay settings cannot connect;
  - changes apply to new connections or reconnects after an outage.
- **Path reporting:** the established notification carries `NetworkType`, either `EOS_NCT_DirectConnection` or `EOS_NCT_RelayedConnection`. SDK 1.20.0.3 (release notes, 2026-11-17) fixed misreported connection types and a first-connection failure under `AllowRelays`. **Use ≥ 1.20.0.3.**
- **Packet size:** **[verify]** `EOS_P2P_MAX_PACKET_SIZE` in the SDK header. 1170 bytes came from an older Japanese page; no current English page states it (M0). `EOS_P2P_SendPacket` returns `EOS_LimitExceeded` if data is too large or the outgoing queue is full. Fragmentation takes the limit as a parameter.
- **Queues:** packet queue sizes are configurable (`EOS_P2P_SetPacketQueueSize`; the guide's sample uses 65535 bytes).
- **Ports:** EOS P2P uses **port 7777** by default and tries up to 99 more. **That collides with our TCP default 7777;** set an explicit P2P port range or move the TCP default.
- **Timeouts:** Epic advises leaving pending-connection timeouts to the SDK.
- **Callbacks** (§6): they need `EOS_Platform_Tick` called regularly.

**Design**
- **Star topology:** each client connects only to the host's PUID; the host accepts only lobby members.
- **Relay control:** `AllowRelays` by default. Add a host and client setting "Hide my IP address (always relay)", which sets `ForceRelays` on **all** peers; incompatible settings cannot connect, so the host's choice is published as a lobby attribute and clients adopt it.
- **Showing the path:** log and show "direct" or "relayed" per peer from `NetworkType`.
- **Interruption:**
  - on `PeerConnectionInterrupted`, keep the session slot and show "reconnecting…";
  - EOS re-establishes by itself where possible. Verified in M0: if re-established, the *established* notification fires again, otherwise *closed* fires (close reasons include `EOS_CCR_TimedOut`). Numeric timeouts are **[verify]** by test;
  - on `PeerConnectionClosed`, report a transport `disconnected` (as TCP does today).

## 6. Integration with the host-authoritative protocol

- **No change** to message types, the session, validation, slots, pause, aiming or sync. The handshake still checks protocol, build and content.
- **Peer identity:**
  - `coop_eos_transport` assigns `peer_id`s to connected PUIDs;
  - the session sees peers exactly as with TCP;
  - additionally, the transport exposes a peer's PUID so the session can use it for reconnect (§11) and for lobby-membership checks.
- **The lobby is advisory, the host session is authoritative:**
  - a P2P peer that is not in the lobby is refused;
  - a lobby member that never says hello times out (existing behaviour).
- **Ticking EOS:** `Platform_Tick` must run in every place the network is pumped today:
  - the host's between-ticks poll (16 ms);
  - the host's input background hook (screens, pause pump);
  - the client's key-wait hook (8 ms);
  - plus the client's own screens, which currently have no network pump; a small tick-only background hook is needed there (§13 risk).

## 7. Transport changes

**New `coop_eos_transport`** (host and client variants, one class):

1. **Send:**
   - split each frame into ≤ 1170-byte packets with a small header: frame sequence (u32), fragment index and count (u16/u16);
   - send on channel 0 with **reliable-ordered** reliability;
   - **[verify]** the enum name, e.g. `EOS_PR_ReliableOrdered`.
2. **Receive:**
   - drain received packets each poll;
   - reassemble per peer and deliver complete frames in order;
   - drop and disconnect a peer that sends a fragment out of sequence, too many fragments, or a frame over 64 KiB (the same strictness as TCP).
3. **Events:**
   - `PeerConnectionEstablished` → `connected`;
   - `Closed` → `disconnected`;
   - `Interrupted` → no event: the session waits and the counters record it.
4. **Backpressure:**
   - when `SendPacket` returns `EOS_LimitExceeded`, queue the remaining fragments locally and retry each poll;
   - raise packet queue sizes, since a newly joined client receives about 160 map chunks, roughly 200–300 KB;
   - keep the existing counters.
5. **Interface:** unchanged (`send`, `poll`, `disconnect`, `is_open`), so `host_session`, `bot_client` and `coop_client` work as with TCP. `coop_client` currently holds a `tcp_client_transport` concretely; it becomes a `transport` pointer.
6. **Testing seam:** a thin `eos_p2p_api` interface wraps the EOS C calls, with an in-memory fake (configurable loss of connection, packet limits and queue-full) so the transport can be tested without EOS or a network.

**Stay as they are:** `loopback_hub`, TCP backends, protocol, decoders, and the 64 KiB frame limit.

## 8. Windows build and packaging

**SDK**
- Downloaded from the Developer Portal by the owner; it requires an account.
- **Not committed to this repository:** proprietary licence (§10, §13).
- **CI** gets it from a private location (an encrypted secret or private storage) at build time.

**Build**
- A CMake/MSVC option `COOP_EOS` (default **off**).
- When on:
  - add the SDK include path;
  - link `EOSSDK-Win64-Shipping.lib`;
  - copy `EOSSDK-Win64-Shipping.dll` next to `cataclysm-tiles.exe` **[verify]** names in the SDK package.
- Alternative to evaluate in M0: **load the DLL at run time** (`LoadLibrary`) so builds without the SDK still compile and the game runs without the DLL. This also keeps the SDK a separate component (§13 licence question).

**Credentials**
- `ProductId`, `SandboxId`, `DeploymentId`, `ClientId`, `ClientSecret` go in a small config file inside the package (`data/coop_eos.json` or similar).
- It is generated by CI from secrets and **never committed**.
- The Peer2Peer client policy is meant for untrusted clients, and Epic's own guides put its ClientId/Secret in game config (§15 [D2]).

**Package**
- Add the DLL, the config file, "Host online" / "Join with code" launchers (until in-game menus exist), and notices: the EOS SDK ThirdPartyNotices and Epic's terms.

**Overlay and bootstrapper:** **not needed** for Device ID with Lobbies and P2P. Epic ties them to Epic-account login, purchases and the social overlay (§15 [O1]).

**Linux CI:** keeps building without EOS. All game-level tests keep using loopback.

## 9. Developer Portal configuration (owner; Claude guides step by step)

1. **Organization:**
   - create the organization;
   - accept the EOS agreements;
   - read the Developer Agreement licence terms (§13).
2. **Product:** create a product, e.g. "CDDA Co-op (prototype)", which gives the Product ID.
3. **Sandboxes and deployments:** the default sandboxes (Dev / Stage / Live) give a Sandbox ID; create a Deployment in the Dev sandbox, which gives a Deployment ID.
4. **Client:**
   - create a Client with a **Peer2Peer** client policy (for untrusted game clients that host P2P matches), which gives a Client ID and Client Secret;
   - **[verify]** the policy permissions Lobbies, P2P and Connect need (the policy reference lists per-feature permissions).
5. **Identity providers:** **[verify]** whether Device ID needs any setting (it is a Connect-only credential).
6. **Epic Account Services:** not needed for the first milestones; adding them later requires brand review.
7. **Credentials into CI:** put them in CI secrets and generate the config file in the Windows workflow.

## 10. Security and identity

- **Identity is the EOS PUID.**
  - It is authenticated by EOS: P2P and Lobbies only work for logged-in users.
  - The host may trust a peer's PUID as "the same device as before". It is not a person's identity: Device ID is per PC and anonymous.
- **Admission:** host session rules plus the lobby.
  - Only lobby members may open P2P to the host.
  - The fifth member is refused by the lobby cap and by "session full".
  - Builds must match (attributes plus handshake).
  - Tokens remain for reconnect within a session.
- **Integrity:** the host stays authoritative.
  - Clients send intents only, validated as today (rate, flood, arguments, pause epoch, aim ownership).
  - Tampered clients cannot change world state beyond their own character's legal actions. Epic notes Peer2Peer clients may be tampered with.
- **Privacy:** direct P2P reveals IP addresses between peers. The "always relay" option hides them at the cost of latency (§5).
- **Secrets:** the shipped Client ID/Secret are for a game-client policy. The Deployment and Client must never get trusted-server permissions. No secrets go in the repository.
- **Code abuse:** short codes are rate-limited by search **[verify]**. The host can lock (`INVITEONLY`) or kick.
- **Anti-cheat:** out of scope. Device ID cannot be used with EOS Anti-Cheat, which needs external accounts (§15 [C1]).

## 11. Disconnect, reconnect, host disconnect

- **Client drops briefly (P2P interrupted):** the slot stays connected-pending; EOS re-establishes; the session continues. **[verify]** the interruption timeout before `Closed`.
- **Client drops (closed):** the transport reports `disconnected`, and the existing behaviour applies:
  - the character stays, the slot is reserved;
  - aim pauses held by it end;
  - others see "disconnected".
- **Client reconnects (same PC):**
  - the same Device ID gives the same PUID;
  - **new, small improvement:** the host maps PUID → reserved slot and reattaches it even without the in-memory token. This fixes the P1-7 "reopen = new player" limitation for EOS sessions.
  - TCP behaviour is unchanged.
- **Host disconnects or quits:**
  - the lobby is destroyed (no migration);
  - clients get `Closed` (P2P) and a lobby-closed member status, and show "the host ended the game" once;
  - they return to the menu (as TCP host loss today).
- **Stale sessions:**
  - a client whose lobby search finds nothing gets "code not found or game ended";
  - a lobby whose host crashed is cleaned up by EOS **[verify]** the timing.
  - The host destroys its lobby on clean shutdown, and on start-up it never reuses an old one.
- **Network interruption on the host:** every peer is interrupted; the session keeps everyone's slots; after recovery play continues. If EOS gives up, clients see "host lost".
- **Slot limit:** with PUID reattachment, the same player reopening does not consume new slots. Different players still fill the 3 remote slots for the session's lifetime (unchanged P1 design).

## 12. Testing strategy and acceptance criteria

### 12.1 Automated (Linux and Windows CI; no EOS service needed)

| # | Test | Passes when |
|---|---|---|
| A1 | Fragmentation codec | Frames of 0 B, 1 B, 1170 B, 64 KiB and random sizes split and reassemble exactly. Out-of-order, duplicate or oversized fragments are rejected. |
| A2 | `coop_eos_transport` over the fake P2P API | Established / closed / interrupted map to `connected` / `disconnected` / none. Peer ids are stable per PUID. Many frames keep their order. Queue-full backpressure delivers everything. |
| A3 | Existing co-op suite over the EOS transport with the fake API | All 76 co-op tests also pass with `eos_transport`+fake in place of `loopback_hub`: gameplay sync, shared pause and ranged aiming unchanged. |
| A4 | Lobby logic over a fake lobby API | Create: 4 members max; a fifth member is refused. A wrong code → "not found". A build or protocol mismatch → clear message, no join. Host leaves → clients told. |
| A5 | PUID reattach | Disconnect, then reconnect with the same PUID → same slot and character. A different PUID → a new slot. A fifth → refused. |
| A6 | Protocol/build mismatch | Existing handshake tests still pass, plus mismatch rejection via lobby attributes. |
| A7 | Existing TCP and self-tests | Unchanged and passing. |

### 12.2 Real EOS, one machine (owner or CI with credentials)

| # | Scenario | Passes when |
|---|---|---|
| B1 | Host creates a lobby | Join code shown; lobby visible to a search by code. |
| B2 | One client joins (two processes, one PC) | Welcome received; player 2 plays; connection type logged. |
| B3 | Four players (host + 3 processes) | All play; a fifth process is refused. |
| B4 | Build mismatch (two builds) | Clear refusal before joining. |
| B5 | `ForceRelays` | Connection reports relayed; gameplay works. |

### 12.3 Real machines and networks (owner, manual)

| # | Scenario | Passes when |
|---|---|---|
| C1 | Host creates a lobby, one client joins with the code | Joined in under 10 s; no IP or port entered. |
| C2 | Four players on 2–4 machines | All play; the fifth player is rejected. |
| C3 | Join by code | Works for players in different households. |
| C4 | Two players on the same LAN | Connected; type direct. |
| C5 | Players on different networks | Connected; type reported. |
| C6 | Direct P2P succeeds | `EOS_NCT_DirectConnection` shown. |
| C7 | Direct fails, relay succeeds (block UDP between peers or use a strict NAT, e.g. a phone hotspot) | `EOS_NCT_RelayedConnection`; play works. |
| C8 | Client disconnects unexpectedly (kill the process) | Host and others continue; the character stays. |
| C9 | Client reconnects | Same slot and character (PUID reattach). |
| C10 | Host disconnects or quits | Clients get "host ended the game" once and return to the menu. |
| C11 | Lobby closes; stale code | Old code → "not found". |
| C12 | Network interruption (Wi-Fi off 5–10 s) and recovery | Session continues; no duplicated or lost inputs beyond the pause rules. |
| C13 | Protocol or build mismatch | Refused with a clear reason. |
| C14 | P1-6/P1-7 gameplay over EOS: movement, combat, shared pause, ranged aiming, weather, corpses, footprints, map loading | Same behaviour as over LAN TCP. Latency recorded with `CATA_COOP_TRACE` (relayed vs direct). |

### 12.4 Additional tests (from the owner's plan review)

**Device ID persistence** (never assumed: a lost identity must lead to "new player", never to an error or a wrong character):

| # | Scenario | Passes when |
|---|---|---|
| C15 | Local EOS credentials deleted (`EOS_Connect_DeleteDeviceId`, or the stored data removed) | A new PUID; joins as a new player; the old character stays as a disconnected player |
| C16 | Same PC, different Windows user profile | Same as C15 (separate identity) |
| C17 | Game reinstalled, or the package folder replaced | Behaviour recorded: same PUID kept (Epic's desktop statement) or a new one; both handled without errors |
| C18 | Same PUID used from two processes at once | The second is refused or handled explicitly; never two sessions in one slot |

**Fragmentation under stress** (fake API, automated):

| # | Scenario | Passes when |
|---|---|---|
| A8 | Join-time burst of 200–300 KB (about 160 map chunks) with queue-full backpressure | Delivered completely and in order; join completes within a measured bound |
| A9 | The fake layer injects delays, duplicates, reordering and drops (for a reliability layer that does not hold its guarantees) | The transport detects the violation and disconnects the peer cleanly; it never delivers a corrupt or misordered frame to the session |
| A10 | Latency added (50–300 ms) to the join burst and to per-tick states | Join time and state latency measured and recorded (and repeated over real relays in C14) |

**EOS ticking in every waiting screen:**

| # | Scenario | Passes when |
|---|---|---|
| A11 | Automated: every place that waits for input (host screens, the client key wait, client screens, the aiming screen, the pause pump) ticks EOS | A tick counter keeps rising in each, via a test hook |
| C19 | Real EOS: 60+ s each in a host menu, client look-around, client aiming, shared pause, the client's own menus | No disconnect or interruption; play continues afterwards |

**Overall acceptance:** all A tests are green in CI, and B1–B5 and C1–C19 pass on Windows.

## 13. Risks, unknowns, dependencies

1. **Licence compatibility (blocks public distribution only; needs legal review).** Owner decision (plan review): EOS development and private tests may go ahead; **no public Windows package with the EOS SDK until a legal review has settled CC BY-SA 3.0 against the EOS terms.**
   - Cataclysm: DDA is CC BY-SA 3.0 (`LICENSE.txt`).
   - The EOS SDK is proprietary. The EOS Developer Agreement (§15 [D3]) bars combining or distributing the SDK with code under a licence that would require any part of the SDK to be governed by other terms (s. 4.1(c)).
   - **Consequences:**
     - The SDK cannot be committed here.
     - Whether shipping a CC BY-SA game binary linked with the EOS SDK is acceptable is a legal question.
     - Keeping EOS a separately loaded, optional component (run-time DLL loading, §8) reduces entanglement but is not legal advice.
   - **This must be resolved before any public distribution;** development and private testing can proceed.
2. **Docs not directly readable here.** Facts were taken from official pages via search results. The [verify] items must be checked with the SDK headers and portal (M0).
3. **Fragmentation and throughput.**
   - The 1170-byte packets and queue limits must carry the join-time map sync (about 200–300 KB) and per-tick states.
   - Risk: slow joins or queue-full stalls. Mitigation: backpressure, a larger queue, and measurement in M3/M5.
4. **Ticking.**
   - EOS needs `Platform_Tick` regularly.
   - The client's own screens (look-around, menus, the aim screen) currently do not pump the network.
   - A tick-only hook is needed so long screens do not stall EOS keep-alives **[verify]** keep-alive and timeout values.
5. **Port 7777 conflict** between EOS P2P's default and our TCP default: configure one of them.
6. **Device ID limits:**
   - per-PC identity;
   - not usable with Anti-Cheat;
   - no friends, so no social invites without Epic accounts;
   - a reinstalled or other PC is a new identity (desktop keeps the id across reinstalls unless deleted).
7. **SDK version:** need ≥ 1.20.0.3 (P2P relay and connection-type fixes). 64-bit Windows only for newer SDKs.
8. **Dependencies:**
   - the owner creates the portal organization, product and client (Q6);
   - CI secrets for the SDK and credentials;
   - the licence decision;
   - test machines on different networks.
9. **No cost** for EOS services: free, no royalties or hosting fees, for games (§15 [D3]). **[verify]** relay quotas.

## 14. Roadmap (small, independently testable steps)

Every step keeps gameplay, the protocol, the shared pause, ranged aiming and the TCP path unchanged unless stated.

| Step | What changes | Likely files | Must stay unchanged | Test | Passes when |
|---|---|---|---|---|---|
| **M0** Portal + SDK + licence | Owner creates org/product/sandbox/deployment/Peer2Peer client; downloads SDK ≥ 1.20.0.3; starts the legal review (public distribution waits for it); verify all [verify] items from headers/portal; record in this doc | docs only | all code | checklist | IDs exist; SDK version and DLL names known; [verify] items resolved; legal review started |
| **M1** Fragmentation codec | Pure functions: split/reassemble frames into packets of a configurable maximum size (no EOS value assumed) with strict validation. **Done, see §17** | new `src/coop_fragment.h/.cpp`, tests | everything else | A1 | All A1 cases pass on Linux and Windows CI |
| **M2** Transport over a fake P2P API | `coop_eos_transport` + `eos_p2p_api` interface + in-memory fake; `coop_client` holds a `transport` pointer instead of a TCP one | new `src/coop_eos_transport.*`, `src/coop_client.cpp` (type only), tests | protocol, session, TCP | A2, A3 | Full co-op suite passes over the fake EOS transport |
| **M3** Real EOS platform + Connect | `coop_eos_platform`: init, Device ID login, tick from existing pump points + client tick hook, shutdown; `COOP_EOS` build option (off by default); config file loading | new `src/coop_eos_platform.*`, CMake/MSVC project, `src/coop_session.cpp` / `coop_client.cpp` (tick calls) | gameplay; non-EOS builds | Windows build with/without `COOP_EOS`; manual login | Both builds pass CI; a Windows run logs a PUID |
| **M4** Real P2P (no lobby yet) | Real `eos_p2p_api` implementation; host listens on socket; client connects to a host PUID given on the command line; connection type logged | `src/coop_eos_transport.*`, launchers | protocol, session | B2, B5, C4–C7 by PUID | Two PCs play over EOS by PUID; direct and relayed both observed |
| **M5** Lobby + join code | `coop_eos_lobby`: create/search/join/leave, attributes, code, cap 4, mismatch message, host-leaves | new `src/coop_eos_lobby.*`, fake lobby API, tests | P2P, session | A4, B1, B3, B4, C1–C3, C11, C13 | Code join works; 5th refused; mismatch refused before joining |
| **M6** Lifecycle | PUID → reserved-slot reattach; interruption UI ("reconnecting…"); host-ended message; stale lobby handling | `src/coop_session.cpp` (reattach by peer PUID), `src/coop_client.cpp` (messages), tests | slot limit, pause/aim rules | A5, C8–C12 | Reconnect keeps slot/character; host quit handled once; interruption recovers |
| **M7** UI | Main-menu/in-game "Host online" (shows code, copy) and "Join with code" (text input); keep launchers | `src/main_menu.cpp` or co-op UI module, launchers | gameplay | manual | A new player hosts and joins without editing files |
| **M8** Windows CI + package | CI fetches SDK and secrets, builds `COOP_EOS=on`, packages DLL + config + notices for **private test packages only** (public release waits for the legal review); EOS self-test (init + login) where credentials exist | workflow, `package.ps1`, launchers | existing CI steps | CI | Package contains EOS parts; all existing CI tests still pass |
| **M9** Validation | Full B and C scenarios on real machines; latency direct vs relayed with traces | docs | — | B1–B5, C1–C14 | All pass; results recorded |

## 15. Sources (official Epic pages, read through search results)

**P2P**
- [P1] EOS_ERelayControl: https://dev.epicgames.com/docs/api-ref/enums/eos-e-relay-control; P2P Interface Reference: https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-reference; EOS_P2P_SetRelayControlOptions: https://dev.epicgames.com/docs/services/en-US/API/Members/Structs/P2P/EOS_P2P_SetRelayControlOptions/index.html
- [P2] EOS_P2P_OnPeerConnectionEstablishedInfo: https://dev.epicgames.com/docs/api-ref/structs/eos-p-2-p-on-peer-connection-established-info?lang=en-US; EOS_ENetworkConnectionType: https://dev.epicgames.com/docs/api-ref/enums/eos-e-network-connection-type?lang=en-US
- [P3] Max packet size 1170: NAT P2P interface (ja): https://dev.epicgames.com/docs/services/ja/Interfaces/P2P/index.html; EOS_P2P_SendPacket: https://dev.epicgames.com/docs/api-ref/functions/eos-p-2-p-send-packet?lang=en-US
- [P4] Customize settings (queues, ports 7777+99): https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-guide/customize-settings; EOS_P2P_SetPacketQueueSize: https://dev.epicgames.com/docs/api-ref/functions/eos-p-2-p-set-packet-queue-size?lang=en-US
- [P5] Establish connections: https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-guide/establish-connections; EOS_P2P_AddNotifyPeerConnectionRequest: https://dev.epicgames.com/docs/api-ref/functions/eos-p-2-p-add-notify-peer-connection-request?lang=en-US
- [P6] Pending connection timeout (KB): https://dev.epicgames.com/community/learning/knowledge-base/PW7EL/epic-online-services-what-is-the-recommend-timeout-setting-for-p2p-pending-connections; P2P connection limit (KB): https://dev.epicgames.com/community/learning/knowledge-base/19DjL/epic-online-services-what-is-the-p2p-connection-limit
- [P7] SDK release notes (1.20.0.3 P2P fixes): https://dev.epicgames.com/docs/epic-online-services/release-notes

**Lobbies**
- [L1] EOS_Lobby_CreateLobbyOptions: https://dev.epicgames.com/docs/api-ref/structs/eos-lobby-create-lobby-options?lang=en-US
- [L2] Lobbies introduction: https://dev.epicgames.com/docs/epic-online-services/multiplayer/lobbies-and-sessions/lobby-interface/lobbies-intro?lang=en-US; Guide: Add Lobbies: https://dev.epicgames.com/docs/services/en-US/Interfaces/Lobby/index.html
- [L3] Lobby API reference: https://dev.epicgames.com/docs/en-US/api-ref/interfaces/lobby; EOS_LobbySearch_SetParameter: https://dev.epicgames.com/docs/services/en-US/API/Members/Functions/Lobby/EOS_LobbySearch_SetParameter/index.html
- [L4] Host migration (KB): https://dev.epicgames.com/community/learning/knowledge-base/DYVYx/epic-online-services-how-do-you-set-the-host-migration-policy-on-a-lobby; Modify a lobby: https://dev.epicgames.com/docs/epic-online-services/multiplayer/lobbies-and-sessions/lobby-interface/modify-a-lobby

**Connect and identity**
- [C1] Connect interface reference: https://dev.epicgames.com/docs/game-services/connect/connect-reference; EOS_Connect_CreateDeviceId: https://dev.epicgames.com/docs/api-ref/functions/eos-connect-create-device-id

**Overlay and bootstrapper**
- [O1] Redistributable installer: https://dev.epicgames.com/docs/epic-online-services/accounts-and-social/crossplay/redistributable-installer; EOS Overlay overview: https://dev.epicgames.com/docs/epic-online-services/eos-get-started/working-with-the-eos-sdk/eos-overlay-overview; KB, Epic account not required unless features need it: https://dev.epicgames.com/community/learning/knowledge-base/LeGm7/epic-online-services-is-there-any-obligation-to-allow-players-to-log-in-using-an-epic-games-account-when-launching-from-the-epic-games-launcher

**Developer, client policies, cost, licence**
- [D1] Platform interface: https://dev.epicgames.com/docs/game-services/eos-platform-interface; Product settings, sandbox, deployment: https://dev.epicgames.com/docs/dev-portal/product-management
- [D2] Client policy reference: https://dev.epicgames.com/docs/en-US/epic-online-services/client-policy/client-policy-reference; Manage clients: https://dev.epicgames.com/docs/services/en-US/DevPortal/ClientCredentials/index.html
- [D3] Licensing (free, no royalties or hosting fees, for games): https://onlineservices.epicgames.com/licensing; Agreements: https://onlineservices.epicgames.com/services/terms/agreements; Cost (KB): https://dev.epicgames.com/community/learning/knowledge-base/19DeB/epic-online-services-how-much-does-eos-cost

---

## 16. M0 verification (2026-12-01): summary

The full details, quotes and sources are in `docs/coop/P1-8_M0_verification.md`.

### 16.1 Verified against full official pages

- **SDK:** latest **1.20.0.3-CL60063259** (2026-nov-17), with the P2P relay, ICE and connection-type fixes.
- **Device ID:**
  - for "Mobile personal devices and PC Desktop"; not with Anti-Cheat;
  - the credential is stored in the current OS user's keychain, persists across restarts, and is lost if the profile is reset.
- **Connect, Lobbies and P2P** all require a Connect Product User ID and a portal client with a client policy.
- **Lobbies:**
  - the creator becomes owner;
  - `DestroyLobby` sends `EOS_LMS_CLOSED` to every member;
  - member statuses are JOINED, LEFT, DISCONNECTED, KICKED, PROMOTED, CLOSED;
  - options include `MaxLobbyMembers`, `bDisableHostMigration`, `bEnableJoinById`, permission levels, and a **lobby ID override**.
- **P2P:**
  - ICE/STUN direct first, then TURN relay (AWS-hosted);
  - relay modes Allow (default), No, Force (Force hides IPs);
  - `NetworkType` direct or relayed;
  - reliability UnreliableUnordered, ReliableUnordered, ReliableOrdered;
  - queue sizes settable;
  - port 7777 plus up to 99 by default, settable (0 = OS choice);
  - interrupted then re-established gives *established*, otherwise *closed* (reasons include TimedOut).
- **Ticking:** "regularly call `EOS_Platform_Tick`… every 16 milliseconds"; callbacks run only in Tick; there is a shutdown order.
- **Windows:**
  - Windows 10+;
  - `SDK/Include`, `SDK/Lib/EOSSDK-Win64-Shipping.lib`, `SDK/Bin/EOSSDK-Win64-Shipping.dll`;
  - the client needs the VC++ redistributable (`MSVCP140.dll`);
  - the SDK reaches `api.epicgames.dev:443`.
- **Cost:** free, no royalties or hosting fees, for video games.

### 16.2 Corrections to this plan

1. **Join code:** the lobby ID override with `JOINVIAPRESENCE` and `bEnableJoinById`, joined by `JoinLobbyById` (§3, §4 updated).
2. **Socket name:** a random per-game secret, not the static `CDDACOOP`.
3. **Maximum packet size:** unverified (no current English page); read it from the header; parameterised fragmentation.
4. **The relay also needs UDP;** EOS P2P has no TCP fallback. Keep LAN TCP; add a "UDP blocked" scenario (C7b).
5. **System clock check:** P2P fails when the UTC clock is hours off.
6. **Identity** is per Windows user profile (keychain), not per PC.
7. **Client policy:** predefined policies cannot be edited. Lobbies needs the `lobbies:connect` feature, so likely a **custom** policy. P2P has no policy feature.
8. **VC++ redistributable** in the package (§8).
9. **Dev/Stage sandboxes** are by default limited to organization members or Player Groups; this matters for outside testers.

### 16.3 Still [verify]

**From the SDK headers:**
- `EOS_P2P_MAX_PACKET_SIZE`, `EOS_LOBBY_MAX_LOBBY_MEMBERS`;
- the lobby ID override length range;
- the socket name size;
- default queue sizes;
- whether a static library exists.

**From the Developer Portal:**
- whether predefined Peer2Peer includes Lobbies;
- whether anonymous Device ID users can use a Dev sandbox;
- whether `EncryptionKey` is needed.

**By test:**
- P2P interruption and close timeouts;
- lobby-closed timing after a host crash;
- lobby ID collision behaviour;
- relay quotas (if any);
- Device ID survival across reinstall on Windows.

**From the SDK zip:** the "Distributable Code" and "ThirdPartyNotices" contents.

### 16.4 Licensing (blocking for public distribution, not for M1/M2)

Agreement 3.1(c), 3.3.2 and 4.1(c), set against CC BY-SA 3.0 4(a) and Adaptation vs Collection, leave open questions:
- ShareAlike reaching the SDK;
- the required disclaimer EULA;
- "inseparable part";
- "your Video Game" for a fork;
- shipping client credentials.

Approaches A–D are analysed in the M0 document §5. Dynamic loading alone does **not** settle them. The base the plan relies on regardless:
- the SDK and credentials are never committed;
- the game works without EOS (TCP/LAN).

A public EOS build needs your decision, ideally with legal advice or Epic's written answer (questions in M0 §5.4).

### 16.5 Owner checklist and milestone prerequisites

- **Owner checklist:** M0 document §6 (portal account, organization, product, deployment, client policy and client, SDK download, report non-secret constants, licence path).
- **M1 (fragmentation codec) and M2 (transport over a fake API)** need nothing from Epic: **ready to start on approval.**
- **M3 and later** need the checklist completed.

---

## 17. M1 status: fragmentation and reassembly (implemented, uncommitted)

**Files**
- `src/coop_fragment.h/.cpp` (namespace `coop_fragment`).
- `tests/coop_fragment_test.cpp`: 16 cases, tags `[coop_p18][coop_p16c]` (so the existing Windows CI tag list runs them).

No other file changed. There is no EOS code, no build or workflow change, and no protocol change.

**Where it sits.** At the transport boundary, below the session:

```
session frame -> fragmenter -> packets -> transport -> reassembler (one per peer) -> session frame
```

- The co-op protocol, decoders, session, pause, aiming, slots and gameplay messages are unchanged.
- TCP and loopback do not use it: TCP has no packet limit, so its behaviour is unchanged.
- The M2 EOS transport will use it inside `send()` and `poll()`. The end-to-end test does exactly that over loopback, with 200-byte packets.

**Packet format** (little-endian, 13-byte header):

| Field | Type | Notes |
|---|---|---|
| version | u8 | `1` |
| message_id | u32 | per sender, increasing |
| index | u16 | |
| count | u16 | |
| total_size | u32 | |
| data | bytes | `[index * chunk, …)` |

- `chunk = max_packet_size - 13`.
- Every fragment except the last is exactly `chunk` bytes.
- An empty frame is 1 fragment with no data.
- Both ends must use the same `max_packet_size`.

**Limits** (`coop_fragment::limits`; all configurable):

| Limit | Default | Notes |
|---|---|---|
| `max_packet_size` | 1024 | The real EOS value is set by the M2/M3 transport from the SDK header (M0 [verify]); 1170 is not assumed. |
| `max_frame_size` | 64 KiB | Same as `coop_net::max_frame_size`. |
| `max_fragments` | derived | Enough for `max_frame_size`; must fit u16. |
| `max_pending_frames` | 8 per peer | |
| `max_pending_bytes` | 256 KiB per peer | |

**Validation order, before any allocation:**
1. header length;
2. version;
3. count (1 … limit);
4. index < count;
5. total ≤ max frame;
6. count matches total and chunk size;
7. exact data length for that index.

**Allocation:** only for a new multi-fragment frame, of `total_size` bytes, and only when the pending-frame and pending-byte limits allow it. Otherwise the result is `too_many_pending`.

**Guarantees and their owners:**
- **Fragment layer:**
  - exact bytes;
  - any arrival order;
  - identical repeats are ignored (`duplicate`), including late repeats of the last 64 delivered frames;
  - repeats with different data or changed metadata are rejected (`inconsistent`) and drop that partial frame;
  - incomplete frames are never delivered, and `discard()` / `reset()` free them.
- **Transport:** retransmission, frame-to-frame ordering, connection state, peer identity, timeouts. EOS P2P will use reliable-ordered packets (M0 item 17).
- **Game protocol:** message validation, sequence and replay checks, the pause epoch, host authority. All unchanged.

**Results:**
- The 16 fragment tests pass.
- The full co-op suite (76 existing tests + 16 new) passes on seeds 1, 2 and 9 and in alphabetical order.
- The Windows CI tag list passes.
- MinGW `-Werror` syntax check of `coop_fragment.cpp` passes.
