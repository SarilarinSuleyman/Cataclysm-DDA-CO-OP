# P1-8 M0: EOS prerequisites and verification

**Status**
- Verification and preparation only. No code, SDK, build script or workflow has changed.
- Nothing committed or pushed.

**Repository state checked on 2026-12-01**
- Branch `proto/p1-7-input-and-world-sync`; local HEAD `861dd2e4` (P1-7 docs, not pushed).
- GitHub branch head `e95d4149` (P1-7 implementation, Windows CI passed).
- Working tree: only the untracked planning documents and `docs/coop/P1-6_stability_audit.md` (untouched).

**Sources**
- Read in full from Epic's official sites. `dev.epicgames.com` and `onlineservices.epicgames.com` were allowed in this environment for this task, with the owner's approval.
- Each fact below names its page in §8.
- Where the docs are silent, the item is marked **[verify]**: it must be checked in the SDK headers once downloaded, in the Developer Portal, or by a test.

---

## 1. Verified technical facts, and what they mean for the P1-8 plan

| # | Topic | Verified fact (official source) | Plan correct? | Correction / remaining uncertainty |
|---|---|---|---|---|
| 1 | **SDK version** | Latest: **1.20.0.3-CL60063259, 2026-nov-17**. Its P2P section fixes three things: (a) "the first peer-to-peer connection could fail with the default relay setting, `EOS_RCT_AllowRelays`, when peers could not connect directly"; (b) dropped remote ICE candidates; (c) reconnect notifications that "always reported the connection type as `EOS_NCT_DirectConnection`". Windows (64-bit) and Windows on ARM64 are supported. [R1] | Yes (≥ 1.20.0.3) | — |
| 2 | **Device ID on Windows** | "This feature is relevant for Mobile personal devices and PC Desktop only. Device ID cannot be used with the Anti-Cheat Interfaces, which require an external account." Login uses `EOS_ECT_DEVICEID_ACCESS_TOKEN`; `CreateDeviceId` needs a `DeviceModel` ("for example 'PC Windows'", max 64 characters); login needs a `DisplayName`. [C1, C2] | Yes | — |
| 3 | **Device ID persistence** | "The EOS SDK stores the Device ID credential locally in the keychain of the currently logged-in player of the local device. If the local player's profile is reset or otherwise lost, the Device ID is lost and cannot be recovered." Epic "strongly recommend[s]" linking an external account later. [C1] | Partly | **Correction:** the identity is per **Windows user profile on one PC**, not per PC, and survives game restarts. A different Windows user or PC is a different player. Whether a reinstall keeps it on Windows is **[verify]**: the page only says uninstalling deletes it on Android/iOS. |
| 4 | **Connect requirement** | Lobbies and P2P "Before you start": a client policy and client in the portal, and "Use the Connect Interface… to get the local player's Product User ID". [L1, P1] | Yes | — |
| 5 | **Lobby creation and ownership** | "The local player who creates the lobby automatically joins it and becomes the owner." `EOS_Lobby_DestroyLobby` "removes all remaining members… and sends each of them a member status update with state `EOS_LMS_Closed`." [L2] | Yes | — |
| 6 | **Lobby options** | `EOS_Lobby_CreateLobbyOptions`: `MaxLobbyMembers` ("maximum number of users… at a time"), `BucketId`, `PermissionLevel`, `bPresenceEnabled`, `bAllowInvites`, `bDisableHostMigration` ("Is host migration allowed (will the lobby stay open if the original host leaves?)"), `bEnableJoinById`, `bRejoinAfterKickRequiresInvite`, and an optional **lobby ID override**: "Set to a globally unique value to override the backend assignment… size [`EOS_LOBBY_MIN_LOBBYIDOVERRIDE_LENGTH`, `EOS_LOBBY_MAX_LOBBYIDOVERRIDE_LENGTH`]". [L3] | Incomplete | **Correction (join code):** use the **lobby ID override** as the join code, with `bEnableJoinById`, and join with `EOS_Lobby_JoinLobbyById`. No search and no public listing. The override length limits and collision behaviour are **[verify]** (header and test). |
| 7 | **Lobby member limit** | The docs pages read do not state the number. The earlier search snippet said 64; the constant is `EOS_LOBBY_MAX_LOBBY_MEMBERS`. [L3] | Yes for our need (4) | Exact maximum **[verify]** in the header. Irrelevant to us as long as it is ≥ 4. |
| 8 | **Joining and search** | Search by lobby ID, by target user, or by attributes ("mutually exclusive"); `EOS_LobbySearch_SetParameter` with `EOS_CO_EQUAL`. Join with `EOS_Lobby_JoinLobby` (from search or invite) or `EOS_Lobby_JoinLobbyById` (if enabled). [L4, L3] | Yes | Search becomes the fallback only (item 6). |
| 9 | **Invitations** | `EOS_Lobby_SendInvite` sends to another player; "If a lobby's permission level is set to `EOS_LPL_INVITEONLY`, players can only join that lobby through invite." [L5] | Yes | It needs the target's Product User ID, which players do not have without a friends system (Epic accounts). The join code stays the invitation. |
| 10 | **Lobby events** | Member status: `EOS_LMS_JOINED`, `LEFT`, `DISCONNECTED` ("unexpectedly disconnected"), `KICKED`, `PROMOTED`, `CLOSED`. [L6] | Yes | When the host *crashes* with migration disabled, how quickly members get `CLOSED` is **[verify]** by test. |
| 11 | **Lobbies portal permission** | "To enable the lobby service… you must enable the lobbies feature for your client policy." Lobbies actions: `connect`, `readLobby`, `findLobbies`, `findLobbiesByUserId`, `findInvitesByUserId`. "If you remove the `lobbies:connect` permission… the EOS lobby service closes the lobby a few minutes later." [L1, D2] | Incomplete | **Correction:** predefined policies "cannot be modified". If the predefined **Peer2Peer** policy lacks Lobbies, a **custom** policy is needed. Whether Peer2Peer includes Lobbies is **[verify]** in the portal. |
| 12 | **P2P connection setup** | Incoming requests through `EOS_P2P_AddNotifyPeerConnectionRequest`, accepted with `EOS_P2P_AcceptConnection`. `EOS_P2P_SendPacket` auto-starts a connection unless `bDisableAutoAcceptConnection`; with `bAllowDelayedDelivery` false, data is dropped before a connection exists. [P2, P3] | Yes | — |
| 13 | **NAT traversal and relay** | The SDK "uses ICE… STUN" and tries, in order: direct local, direct public, **relayed through TURN** ("hosted in AWS data centers by Amazon"). Relay modes: **Allow Relays** (default; relay only if direct fails), **No Relays**, **Force Relays** ("hides your players' IP Addresses from each other"). "Your player's firewalls must be configured to allow UDP packets in order to use the relay connection." [P1] | Mostly | **Correction:** the relay also needs **UDP**. A firewall that blocks UDP cannot connect even through the relay, and there is no TCP fallback in EOS P2P. Keep LAN TCP as an option; add a "UDP blocked" scenario. |
| 14 | **Connection type** | `EOS_P2P_OnPeerConnectionEstablishedInfo.NetworkType`: `EOS_NCT_DirectConnection` / `EOS_NCT_RelayedConnection` (reported correctly since 1.20.0.3). [P4, R1] | Yes | — |
| 15 | **Socket IDs** | Epic: "Only accept connections with a known socket name or from a known player"; "Make the socket name a secret key that is only known to the players… use… a private match's session ID"; "Do not set the socket name to a static keyword." [P1] | **No** | **Correction:** do not use a static `CDDACOOP` socket. Use an ephemeral secret per game, e.g. a random value stored as a lobby attribute (members only), plus a lobby-membership check. Maximum socket name length **[verify]** in the header. |
| 16 | **Maximum packet size** | Not stated on any current English page read. `EOS_P2P_SendPacket` returns `EOS_LimitExceeded` "If amount of data being sent is too large, or the outgoing packet queue was full". The official receive sample uses a 4096-byte buffer. The 1170-byte figure came only from an older Japanese page via search. [P3, P5] | Unverified | **[verify]** `EOS_P2P_MAX_PACKET_SIZE` in `eos_p2p_types.h`. The fragmentation layer must take the limit as a parameter, not hard-code 1170. |
| 17 | **Reliability** | `EOS_PR_UnreliableUnordered` ("sent once and may be received out of order"), `EOS_PR_ReliableUnordered`, `EOS_PR_ReliableOrdered` ("will be received in order"). "Ordered packets will only be ordered relative to other ordered packets." They can share a socket and channel. [P6] | Yes | Use **ReliableOrdered** on one channel for game frames. |
| 18 | **Queues** | `EOS_P2P_SetPacketQueueSize` (incoming and outgoing max bytes); "This setting determines how many packets your game can send while establishing a connection"; the guide's sample uses 65535. [P2] | Yes | Defaults **[verify]** in the header. Size for the join-time map burst (M3/M4 measurement). |
| 19 | **Ports** | "By default, EOS P2P uses port 7777 and, if that connection fails, will try up to 99 additional ports." `EOS_P2P_SetPortRange`; port 0 lets the OS choose (then `MaxAdditionalPortsToTry` must be 0). [P2] | Yes | **Conflict confirmed** with our TCP default 7777. Plan: P2P port 0 (OS choice), or move the TCP default; decide in M4. |
| 20 | **Interruption and timeouts** | The interrupted callback fires when a connection is interrupted. "If the connection is reestablished, the connection established notification callback will be called. If the connection cannot be reestablished, the connection closed notification callback will be called." Close reasons include `EOS_CCR_TimedOut`, `ClosedByPeer`, `ClosedByLocalUser`, `NegotiationFailed`, `ConnectionFailed`, `ConnectionIgnored`, `TooManyConnections`, `InvalidMessage`, `InvalidData`, `UnexpectedError`, `Unknown`, `ConnectionClosed` ("peer silently went away"). The Epic KB says to leave pending timeouts to the SDK. [P3, P7] | Yes | Numeric timeouts are not documented: **[verify]** by test. |
| 21 | **Ticking** | "You must regularly call `EOS_Platform_Tick`… We recommend… every frame, or at least often enough to target 30-60 FPS… one call to Tick every 16 milliseconds"; "EOS SDK callbacks can only run when you call Tick"; there is a mandatory shutdown order; calls from the main thread in the example. `TickBudgetInMilliseconds` exists. Receive packets "with every platform tick". [G1, P3] | Yes | Our 16 ms host poll and 8 ms client key-wait cadence fit. The client screens without a pump still need a tick hook (plan §6). |
| 22 | **System clock** | "Players must have their system clock set to an accurate Coordinated Universal Time (UTC) for peer-to-peer connections to succeed… out of sync… by several hours or more… the peer-to-peer handshake fails." [P1] | **Missing** | **Addition:** detect a large UTC skew (for example, HTTP `Date` from `api.epicgames.dev`) and tell the player before hosting or joining. |
| 23 | **Platform options** | `EOS_Platform_Options` carries `ProductId`, `SandboxId`, `DeploymentId`, `ClientCredentials` (`ClientId`, `ClientSecret`), `EncryptionKey`, `ProductName`, `ProductVersion`, `bIsServer`, `TickBudgetInMilliseconds`. [G2, D1] | Yes | Whether `EncryptionKey` is needed without Player/Title Storage is **[verify]**. |
| 24 | **Windows requirements** | Development: Windows 10 and higher. Game client: Windows 10 and higher plus "The latest Microsoft Visual C++ Redistributable" (`MSVCP140.dll`). SDK layout in the official CMake example: `SDK/Include`, `SDK/Lib/EOSSDK-Win64-Shipping.lib`, `SDK/Bin/EOSSDK-Win64-Shipping.dll` (copied next to the executable). [G3, G4] | Incomplete | **Addition:** our build uses the static MSVC runtime, but the EOS DLL needs `MSVCP140.dll`. The package must ship or require the VC++ redistributable **[verify]** (dependency check on the DLL). |
| 25 | **Hosts and firewall** | The SDK talks to `api.epicgames.dev` (HTTPS 443); the overlay host is only needed for the social overlay. [G5] | Yes | CI tests against real EOS would need `api.epicgames.dev` allowed. |
| 26 | **Overlay and bootstrapper** | Required for Epic-account login, purchases and the social overlay; not for Connect-only use. [O1, O2] | Yes | — |
| 27 | **Cost** | "Use any of its services today, without royalty or hosting fees"; for "Video games and related applications"; "Commercial, non-commercial, educational, and personal use". [D3] | Yes | Relay quotas or rate limits are not stated: **[verify]** by test or with Epic support if needed. |
| 28 | **Sandbox access** | "you can have private sandboxes ('Dev', 'Stage'). By default, only members of your organization or individuals added to a Player Group can access the Dev and Stage sandboxes." Deployments are created in Product Settings → **Sandboxes**. [D1] | **Missing** | **Addition:** testers outside the organization may be unable to use a Dev deployment. Whether this applies to **anonymous Device ID** logins is **[verify]**. Otherwise test in the public (Live) sandbox's deployment. |

## 2. Corrections to `P1-8_eos_integration_plan.md` (applied there in §16)

1. **Join code** = lobby ID override with `bEnableJoinById` and `EOS_Lobby_JoinLobbyById`. The lobby permission is `JOINVIAPRESENCE` (not searchable; "any user that knows the lobby ID can join"). Attribute search becomes a fallback.
2. **Socket name** = a random per-game secret, not the static `CDDACOOP`.
3. **Maximum packet size** is not yet verified. Fragmentation uses the header constant.
4. **The relay needs UDP;** there is no TCP fallback. Keep LAN TCP; add a "UDP blocked" scenario.
5. **System clock (UTC) check** before hosting or joining.
6. **Identity is per Windows user profile** (Device ID keychain).
7. **Client policy:** probably a **custom** policy (User required; Lobbies: `connect`, `readLobby`, plus `findLobbies` only if search is used). P2P has no listed policy feature.
8. **The VC++ redistributable** is needed by the EOS DLL.
9. **Dev/Stage sandbox access** may exclude outside testers.
10. **Interruption semantics are now verified:** re-established → `established` again, otherwise `closed`.

## 3. Developer Portal setup guide (owner)

**Menu names are quoted from Epic's guides** [S1, D1, D2, L1]. Where a step is not documented, it is marked [verify].

### 3.1 You configure manually

1. **Account and organization**
   - Go to `dev.epicgames.com/portal` → **Sign in**; or **Create an account** if you have none.
   - On first sign-in the portal prompts you to **create an organization**; you become its **Owner**.
   - Organization → **Agreements** tab: read and accept the EOS agreements. Read the Developer Agreement first (§5).
2. **Product**
   - Left navigation, under **Your products**: **Create Product**, then follow the onscreen instructions.
   - Owner or Admin role required.
3. **Sandbox and deployment**
   - Product → **Product Settings** → **Sandboxes** tab.
   - The product has a public sandbox plus private **Dev** and **Stage** sandboxes.
   - Create a deployment, for example `Dev1`, in the sandbox you will test in. A deployment gets its ID automatically.
   - Given §1 item 28, decide with me whether early cross-household tests use the public (Live) sandbox's deployment **[verify]**.
4. **Client policy**
   - Product Settings → **Clients** tab → **Client policies** → **Add new client policy**.
   - Name it, for example "CDDA coop client".
   - **Client policy type:** either select the predefined **Peer2Peer** (if it includes Lobbies **[verify]**: open it and check its features), or select **Create custom policy** and, under **Features**, enable **Lobbies** with `connect` and `readLobby` (`findLobbies` only if we use search).
   - Tick **User required** (it is not a trusted server).
   - Click **Add new client policy**.
5. **Client**
   - Same tab → **Clients** → **Add new client**.
   - Name it, for example "CDDA coop game client".
   - **Client policy:** the one from step 4.
   - Leave **Trusted Server's IP allow list** and **Epic Account Service Redirect URL** empty.
   - Click **Add new client**.
6. **Check:** Product Settings → **SDK Download & Credentials** shows the IDs and credentials. **Do not** use "Use credentials in header file" output in the repository.

### 3.2 Values you copy from the portal

| Value | Where | Secret? | Goes to |
|---|---|---|---|
| Product ID | Product Settings → SDK Download & Credentials | Not secret; keep it out of the public repo anyway (§5, credentials clause) | local config / CI secret |
| Sandbox ID | same | same | local config / CI secret |
| Deployment ID | same / Sandboxes | same | local config / CI secret |
| Client ID | Clients tab / SDK Download & Credentials | **Credential** (Agreement 3.3.2): never commit or publish | CI secret, local untracked config |
| Client Secret | same | **Credential:** never commit or publish | CI secret, local untracked config |
| Encryption key (if needed **[verify]**) | per Epic docs | **Secret** | CI secret, local untracked config |

**Never commit:**
- the client ID and secret, any encryption key, or generated credential headers;
- your account password, two-factor codes, or portal session tokens. Never share these with anyone, including me.
- **Never** create a **TrustedServer** policy client for the game ("Never use a client ID and client secret tied to a trusted server policy with a public game build").

### 3.3 Can wait until later milestones

- Epic Account Services (brand review, overlay, bootstrapper): not planned.
- Player Groups: only if Dev-sandbox testing with outsiders is needed (M9).
- Additional deployments (Stage/Live): before any public build.
- Kids Web Services, Ecom, Anti-Cheat, Voice: not used.

## 4. EOS SDK download and local setup (documentation only; nothing downloaded)

- **Version:** **1.20.0.3-CL60063259** (2026-nov-17) or newer [R1].
- **Download:** Developer Portal → **Dashboard** → under **Your products**, **Downloads & Release notes** → **EOS SDK** tab → **SDK Type: C** → **SDK Version:** the one marked **(Latest)** → **Download EOS SDK**. Requires your account [S1].
- **Windows files** (official CMake example) [G4]:
  - headers in `SDK/Include`;
  - import library `SDK/Lib/EOSSDK-Win64-Shipping.lib`;
  - runtime DLL `SDK/Bin/EOSSDK-Win64-Shipping.dll`, placed next to `cataclysm-tiles.exe`.
  - Other files to check in the zip: the **ThirdPartyNotices** folder (Agreement 6.5) and whatever the zip calls "Distributable Code" (Agreement definition) **[verify]**.
- **Toolchain:**
  - The SDK is a C API with a CMake example for Visual Studio; Windows 10+ is required.
  - Our MSVC Release x64 + vcpkg build should link it like any import library **[verify]** with a local test build in M3.
  - The DLL needs the VC++ redistributable at run time (§1 item 24).
- **CI:**
  - CI needs its own copy of the SDK, since it is not in Git, so it must be fetched from **private** storage at build time. The SDK can only be downloaded with your account, which may not be shared (3.3.1), and the Agreement restricts redistribution (3.1(c), §5).
  - Options **[decide in M8]**: a private storage bucket or private repository readable by a CI token, or an encrypted archive in a private location with the key in a GitHub secret. GitHub secrets alone are too small for the SDK.
- **Local storage without committing:**
  - Unzip outside the repository, e.g. `C:\dev\eos-sdk\1.20.0.3\`, and point the build to it with a variable (`EOS_SDK_PATH`).
  - If it must live inside the checkout, use a git-ignored folder; adding that ignore rule is a later, explicit change.

## 5. Licensing investigation (important; not legal advice)

### 5.1 What the texts say

**EOS Developer Agreement** (last updated 15 February 2024) [D4]:
- **3.1:** a "non-sublicensable, terminable, non-exclusive, royalty-free license only to":
  - "(b) use the Epic Materials to integrate the Services in applications related to your Video Games, including by incorporating Distributable Code in your Video Games; and"
  - "(c) distribute the Distributable Code, incorporated in object code format only **as an inseparable part of your Video Games**, to end users who are subject to an **end user license agreement which explicitly disclaims any representations, warranties, conditions, and liabilities related to the Epic Materials**."
- **3.3.2:** Credentials may only be shared "with Licensed EOS Developers… You agree not to share your Credentials with any third party except as permitted above."
- **4.1(c):** you will not "combine, distribute, or otherwise use the SDK with any code or other content which is covered by a license that would directly or indirectly require that all or part of the SDK be governed under any terms other than those of this Agreement".
- **6.5:** third-party components' terms are "in the ThirdPartyNotices folder of the SDK".
- **Definitions:**
  - "Distributable Code" means SDK components "intended for integration into and distribution with your Video Game and that Epic provides in the subdirectory called 'Distributable Code'".
  - "Video Game" means "interactive video game software… developed by you or on your behalf".

**CC BY-SA 3.0 Unported** (the project's licence, `LICENSE.txt`) [CC1]:
- **4(a):** "You may not offer or impose any terms on the Work that restrict the terms of this License or the ability of the recipient of the Work to exercise the rights granted…"; 4(b) applies the same to Adaptations.
- **1(a) and 1(b):** a "Collection" (the Work unchanged alongside independent works, assembled into a whole) "will not be considered an Adaptation"; the licence does not require "the Collection apart from the Work itself to be made subject to the terms of this License".

### 5.2 The issues the texts raise

1. **4.1(c) versus ShareAlike.**
   - If a game binary containing CDDA code linked with the EOS SDK counted as an **Adaptation** of a CC BY-SA work, ShareAlike would require the Adaptation, possibly including the SDK, to be under BY-SA. That is what 4.1(c) forbids.
   - If it is only a **Collection** or aggregate, ShareAlike would not reach the SDK.
   - Which applies to compiled software linking is not settled by either text. CC licences are not designed for software.
2. **3.1(c) needs an EULA** disclaiming warranties and liabilities about Epic Materials.
   - CDDA has no EULA.
   - Adding terms for end users of a CC BY-SA work may conflict with BY-SA 4(a) ("may not… impose any terms… that restrict"). Whether a disclaimer-only EULA covering **only the Epic parts** restricts the CC rights is a legal question.
3. **"Inseparable part"** of the game.
   - Distributing the SDK DLL as an optional, separable add-on (approaches C/D) may fall outside the 3.1(c) grant. Separate distribution is not one of the listed permissions.
4. **"Your Video Games… developed by you or on your behalf":** whether a fork of a community project counts as the owner's Video Game for this licence.
5. **Credentials (3.3.2) and open source.**
   - Builds from public source cannot contain the owner's credentials, and forks cannot use them.
   - Anyone else building the EOS feature needs their own Epic product and credentials.
   - Shipping a game client with a Peer2Peer client's ID and secret to end users is how Epic's own guides configure clients, but whether that conflicts with 3.3.2's wording is **[verify]** with Epic. Epic's client policy docs describe Peer2Peer clients as "untrusted".

### 5.3 Approaches

| Approach | Technical implications | What the wording appears to require | Unresolved questions |
|---|---|---|---|
| **A. Static linking** | The SDK ships as a DLL plus import library; a true static library is not shown in the Windows example **[verify]** whether one exists. Static linking would merge Epic object code into the game binary. | Most clearly "incorporated… as an inseparable part" (3.1(c)), but the strongest "combine" under 4.1(c) and the most likely to be argued an Adaptation. | 4.1(c) vs BY-SA; EULA vs BY-SA 4(a); probably not available technically. |
| **B. Dynamic linking (import library) or run-time loading of the DLL** | Standard EOS setup: `EOSSDK-Win64-Shipping.dll` beside the exe. Run-time loading (`LoadLibrary`/`GetProcAddress`) lets the game start and play LAN without the DLL. | Still "combine, distribute, or otherwise use the SDK with" CC BY-SA code when shipped together. **Dynamic loading does not by itself remove 4.1(c) or the 3.1(c) EULA requirement.** | Whether a BY-SA licence "would require" the separately loaded DLL to be under BY-SA (Collection vs Adaptation); EULA question unchanged. |
| **C. EOS optional; TCP/LAN always available** | Two build or package flavours: without EOS (pure CC BY-SA, current terms), and with EOS (DLL, credentials, EULA). The game must run without EOS. | Removes Epic terms from the non-EOS flavour entirely. The EOS flavour has the same questions as B. | Who distributes the EOS flavour, under which EULA; whether the EOS integration code (our own, CC BY-SA) can be published while the SDK is not. |
| **D. No SDK in the distribution; users obtain the DLL themselves** | The game ships without Epic files; the user places the DLL. Fragile UX (versions, VC++ runtime), contrary to the "easy for ordinary players" goal. | The SDK is only obtainable with an Epic developer account under the same Agreement. End users are not licensees, and 3.1(c) only permits distribution "as an inseparable part" of the game. This likely **does not** give end users a lawful way to obtain it, and Epic credentials would still be needed. | Whether any lawful route exists for end users; it defeats the UX goal. |

**Assessment, not a legal conclusion:**
- The safe facts are that the SDK and credentials must stay out of the public repository, and that the non-EOS game must keep working without Epic files (approach C's base).
- A public EOS-enabled release needs a decision by the owner on the questions in §5.2, ideally with legal advice or a written answer from Epic support.
- **Private development and testing** (owner and invited testers with their own copies) is within 3.1(a)/(b) "use… internally to evaluate" and integration. Distribution to testers is still "distribution", so **[verify]** whether the EULA requirement applies to private test builds.

### 5.4 Questions to put to Epic (owner)

1. May the Distributable Code ship with a game whose own code is CC BY-SA 3.0, when the EOS DLL is separate, unmodified and under Epic's terms?
2. Does a disclaimer-only EULA covering Epic Materials satisfy 3.1(c) for a free, open-source game?
3. Is shipping a Peer2Peer client's ID and secret inside the game client permitted under 3.3.2?
4. Do test builds given privately to testers require the EULA?

## 6. Owner checklist (before M3; M1/M2 need none of this)

**Developer Portal**
- [ ] Create or verify an Epic Games account; sign in at `dev.epicgames.com/portal`.
- [ ] Create the organization and read the Developer Agreement (§5) before accepting it.
- [ ] Create the product.
- [ ] Create a deployment (Dev sandbox, plus decide where outside testers will play: §1 item 28).
- [ ] Create the client policy (custom with Lobbies `connect` + `readLobby`, User required; or Peer2Peer if it includes Lobbies) and note which.
- [ ] Create the client with that policy.

**SDK and identifiers**
- [ ] Download EOS SDK **C**, version **1.20.0.3 or newer**; unzip it **outside** the repository.
- [ ] Tell me (no secrets):
  - (a) the SDK version and the zip's top-level folder names, including any "Distributable Code" and "ThirdPartyNotices";
  - (b) which client policy type you chose and the features it shows;
  - (c) whether the Dev sandbox access note applies to your setup;
  - (d) the exact values of `EOS_P2P_MAX_PACKET_SIZE`, `EOS_LOBBY_MAX_LOBBY_MEMBERS`, `EOS_LOBBY_MIN/MAX_LOBBYIDOVERRIDE_LENGTH` and the P2P socket name size constant from `SDK/Include` (`eos_p2p_types.h`, `eos_lobby_types.h`). I can give you a one-line search command for these.
- [ ] Keep Product, Sandbox and Deployment IDs, Client ID and Client Secret private. Later you put them into GitHub Actions secrets (M8) and a local untracked config (M3). Never paste them into chat, issues, commits or logs.

**Licence and distribution**
- [ ] Decide the licensing path (§5): private testing only for now, and/or ask Epic the §5.4 questions or seek legal advice before any public EOS build.

## 7. Prerequisites for starting each milestone

| Milestone | Needs |
|---|---|
| **M1** (fragmentation codec) | Nothing from Epic. Pure code with a configurable maximum packet size; tests use several sizes including 1170 and the header value later. **Ready to start on your approval.** |
| **M2** (EOS transport over a fake EOS API) | Nothing from Epic: interfaces are modelled on the verified API shapes (§1). **Ready after M1.** |
| **M3** (real SDK, Device ID login) | Checklist §6 done: SDK on the dev machine, portal product, deployment, client, local untracked config, constants reported; licence path decided at least for private testing. |
| **M4 and later** | M3 plus two Windows PCs; for M8 the CI storage decision and GitHub secrets. |

## 8. Sources read (official)

**Release notes, setup, platform**
- [R1] EOS SDK Release Notes: https://dev.epicgames.com/docs/epic-online-services/release-notes
- [S1] Get Started, Set up account and download SDK: https://dev.epicgames.com/docs/epic-online-services/eos-get-started/get-started-guide/set-up-account-and-download-eos-sdk
- [G1] Get Started, Next steps (ticking, shutdown): https://dev.epicgames.com/docs/epic-online-services/eos-get-started/get-started-guide/next-steps
- [G2] Get Started, Integrate the EOS SDK: https://dev.epicgames.com/docs/epic-online-services/eos-get-started/get-started-guide/integrate-eos-sdk
- [G3] System Requirements: https://dev.epicgames.com/docs/epic-online-services/system-requirements
- [G4] Get Started, Set up Visual Studio (CMake example, DLL and LIB paths): https://dev.epicgames.com/docs/epic-online-services/eos-get-started/get-started-guide/set-up-visual-studio
- [G5] Firewall Considerations: https://dev.epicgames.com/docs/epic-online-services/firewall-considerations

**Connect**
- [C1] Connect Interface reference (Device ID): https://dev.epicgames.com/docs/game-services/connect/connect-reference
- [C2] EOS_Connect_CreateDeviceIdOptions: https://dev.epicgames.com/docs/en-US/api-ref/structs/eos-connect-create-device-id-options

**Lobbies**
- [L1] Lobbies guide, Set Up Lobbies: https://dev.epicgames.com/docs/epic-online-services/multiplayer/lobbies-and-sessions/lobby-interface/lobbies-guide/setup-lobbies; Lobbies introduction: https://dev.epicgames.com/docs/epic-online-services/multiplayer/lobbies-and-sessions/lobby-interface/lobbies-intro
- [L2] Create and Destroy Lobbies: https://dev.epicgames.com/docs/epic-online-services/multiplayer/lobbies-and-sessions/lobby-interface/lobbies-guide/create-and-destroy-lobbies
- [L3] EOS_Lobby_CreateLobbyOptions: https://dev.epicgames.com/docs/api-ref/structs/eos-lobby-create-lobby-options?lang=en-US; EOS_Lobby_JoinLobbyByIdOptions: https://dev.epicgames.com/docs/api-ref/structs/eos-lobby-join-lobby-by-id-options?lang=en-US
- [L4] Search for Lobbies: https://dev.epicgames.com/docs/epic-online-services/multiplayer/lobbies-and-sessions/lobby-interface/lobbies-guide/search-for-lobbies
- [L5] Invite Players: https://dev.epicgames.com/docs/epic-online-services/multiplayer/lobbies-and-sessions/lobby-interface/lobbies-guide/invite-players
- [L6] Get Notified About Lobby Events: https://dev.epicgames.com/docs/epic-online-services/multiplayer/lobbies-and-sessions/lobby-interface/lobbies-guide/get-notified-about-lobby-events

**P2P**
- [P1] P2P Interface Reference: https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-reference
- [P2] P2P guide, Customize settings: https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-guide/customize-settings; Establish connections: https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-guide/establish-connections
- [P3] P2P guide, Send data and Notify players: https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-guide/send-data, https://dev.epicgames.com/docs/epic-online-services/multiplayer/nat-p2p-interface/p2p-guide/notify-players; EOS_P2P_SendPacketOptions: https://dev.epicgames.com/docs/api-ref/structs/eos-p-2-p-send-packet-options?lang=en-US
- [P4] EOS_P2P_OnPeerConnectionEstablishedInfo / EOS_ENetworkConnectionType: https://dev.epicgames.com/docs/api-ref/structs/eos-p-2-p-on-peer-connection-established-info?lang=en-US
- [P5] EOS_P2P_SendPacket: https://dev.epicgames.com/docs/api-ref/functions/eos-p-2-p-send-packet?lang=en-US
- [P6] EOS_EPacketReliability: https://dev.epicgames.com/docs/api-ref/enums/eos-e-packet-reliability?lang=en-US
- [P7] EOS_EConnectionClosedReason: https://dev.epicgames.com/docs/api-ref/enums/eos-e-connection-closed-reason?lang=en-US; KB on pending timeouts: https://dev.epicgames.com/community/learning/knowledge-base/PW7EL/epic-online-services-what-is-the-recommend-timeout-setting-for-p2p-pending-connections

**Overlay and bootstrapper**
- [O1] Redistributable Installer: https://dev.epicgames.com/docs/epic-online-services/accounts-and-social/crossplay/redistributable-installer
- [O2] EOS Overlay Overview: https://dev.epicgames.com/docs/epic-online-services/eos-get-started/working-with-the-eos-sdk/eos-overlay-overview

**Portal, policies, cost, licence**
- [D1] Product Settings, Sandbox, and Deployment: https://dev.epicgames.com/docs/dev-portal/product-management
- [D2] Client and Client Policy Reference: https://dev.epicgames.com/docs/en-US/epic-online-services/client-policy/client-policy-reference; Client policy guide: https://dev.epicgames.com/docs/epic-online-services/eos-fundamentals/client-and-client-policy/client-policy-guide
- [D3] Licensing: https://onlineservices.epicgames.com/licensing
- [D4] EOS Developer Agreement (last updated 15 Feb 2024): https://onlineservices.epicgames.com/services/terms/agreements
- [CC1] CC BY-SA 3.0 Unported legal code: https://creativecommons.org/licenses/by-sa/3.0/legalcode.en (clauses via search results)
