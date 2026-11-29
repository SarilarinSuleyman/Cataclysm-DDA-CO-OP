# P1-4: networking prototype (transport, host session, bot clients)

- **Branch:** `proto/p1-4-networking-prototype`, cut from `proto/p1-3-player-foundation` at `1f77add8` (P1-3 complete: its full upstream suite showed only the 4 known upstream failures). Local only; not pushed or merged.
- **Owner scope (2026-11-29):** transport and session prototype only. Covered:
  - headless host session;
  - bot clients;
  - slots 1–4;
  - connect and disconnect lifecycle;
  - host-authoritative input;
  - authoritative results and state back to clients;
  - movement and visibility sync;
  - targeted UI request transport;
  - deterministic tests at 1, 2 and 4 players.
- **Out of scope** (unchanged): multi-area map, dimensions, Sky Island, pocket dimensions, complete C++ UI routing, NPC conversation, Combat Mode, save/load of remote slots, mod compatibility, production networking and security.
- **Built on, not replaced:**
  - P1-2 `intent_source` and tick;
  - P1-3 player slots and lookup (`coop_players`), join setup (`coop_events::on_player_joined`) and UI requests (`coop_ui::ui_sink`).

---

## 1. Result

- **A real host + client connection works.**
  - Over real localhost TCP sockets, 3 bot clients connect to the authoritative host, receive slots 2, 3 and 4, and send 5 moves each. The host executes all 15, and every client receives its results and state snapshots (`coop_p14_real_tcp_connection_four_players`). The clients run on their own threads.
  - A client in a **separate OS process** (fork) connects, gets slot 2, moves 3 times and exits with success (`coop_p14_client_in_a_separate_process`).
  - Both tests passed in 5 repeated runs.
- **4-player bot simulation works.** Host plus 3 bot clients:
  - unique slots;
  - all inputs executed by the host;
  - every client's view of every player matches the host's state;
  - each client's results describe only its own character.
  This is shown deterministically over loopback and in the TCP tests.
- **Tests:** 9 new test cases (220 assertions), passing with three seeds; all earlier co-op tests still pass (§7).

---

## 2. Architecture

```
  bot client (thread / process)            authoritative host (headless game process)
  ┌──────────────────────────┐             ┌───────────────────────────────────────────┐
  │ bot_client               │   frames    │ host_session                              │
  │  hello / input / answer  │ ──────────▶ │  pump_in  (tick start)                    │
  │  mirror: slot, results,  │ ◀────────── │   handshake → slot (coop_players)         │
  │  state, ui requests      │             │   input → per-slot queue                  │
  └──────────┬───────────────┘             │  coop_players::tick (P1-2)                │
             │                             │   intent_source pops queue when the       │
       transport (client)                  │   character has moves → executes          │
                                           │  pump_out (tick end)                      │
                                           │   input results, state snapshot           │
                                           │  net_ui_sink (P1-3 ui_sink) → ui_request  │
                                           └──────────────┬────────────────────────────┘
                                                    transport (host)
```

- **Headless host:**
  - The authoritative simulation is the game itself, running headless in the test binary (as in P1-0 to P1-2) with the P1-1 scheduler and the host's input provider.
  - `host_session` is pumped from `coop_players` tick hooks: receive before the players act, send after. This is one call each per scheduler tick (`coop_players::set_tick_hooks`).
  - A separate `server_main` executable (plan §P1-4) was not built: it needs build-system changes and adds nothing for this prototype (§8).
- **No lockstep:**
  - Clients send intents whenever they like.
  - The host executes them inside its own real-time ticks, only when the character has moves, so remote input is paced by Action Time like any character (P1-2).
  - Clients receive results; they never simulate.
- **No dedicated server, no port forwarding:** the host is a player's game. The TCP backend is a local stand-in; the production backend (EOS relay with NAT traversal, P1-7) plugs in behind the same `transport` interface.

---

## 3. Transport abstraction (`src/coop_net.{h,cpp}`)

- **Interface:** `transport { send( peer, frame ), poll() → events (connected, disconnected, message), disconnect( peer ), is_open( peer ), counters }`.
  - Reliable and ordered per peer.
  - Frames are opaque bytes; at most 64 KiB, larger frames are rejected.
  - Counters record frames and bytes in each direction.
- **Backends:**

  | Backend | Use | Notes |
  |---|---|---|
  | `loopback_hub` | deterministic tests | in-memory, single-threaded; delivery on the receiver's next `poll()` |
  | `tcp_host_transport` / `tcp_client_transport` | real connection | POSIX sockets, `127.0.0.1`, non-blocking, `TCP_NODELAY`, 4-byte length prefix; oversized length = disconnect. On Windows these are stubs that report "not listening". |

- **Deliberately not done:**
  - unreliable channels;
  - UDP with a reliability layer;
  - `tc netem` loss and latency tests;
  - FlatBuffers evaluation;
  - session directory and identity interfaces (plan §P1-4).
  These belong with the production backend (P1-7) and P1-5. The interface is small enough to add channels later without touching game code.

---

## 4. Protocol (version 1)

- **Encoding:** compact little-endian binary. One type byte, then fixed fields; strings are u16 length plus bytes (at most 4,096); lists are at most 64 entries.
- **Validation:** every decoder rejects a wrong type, truncation, trailing bytes, out-of-range enums or slots, and oversized strings. A malformed frame never reaches game code.

| Direction | Message | Fields |
|---|---|---|
| client → host | `hello` | protocol version, build id, content hash (FNV-1a of the active mod order), name, reconnect token |
| | `input` | seq (strictly increasing), action (`wait`, `move`), dx, dy |
| | `ui_answer` | request id, value |
| | `bye` | — |
| host → client | `welcome` | slot, character id, reconnect token, turn |
| | `reject` | reason |
| | `input_result` | seq, status (`applied` / `blocked` / `invalid`), authoritative position, turn |
| | `state` | turn, host tick, per player: slot, character id, connected, alive, position, HP, moves |
| | `ui_request` | request id, kind (message / query / menu), recipient slot, flags, text, options |

---

## 5. Session lifecycle and slot rules (`src/coop_session.{h,cpp}`)

1. **Connect:** the transport reports the peer; the host waits for `hello`.
2. **Handshake checks, in order:**
   - protocol version;
   - build id;
   - content hash (the lesson from the co-op project's mod-mismatch crash);
   - token (if any).
   A failure sends `reject` with a reason and closes the connection.
3. **Slot:**
   - A new player gets the lowest free slot of 2–4.
   - A character is created (default: a fresh NPC-backed character next to the host; tests inject one) and registered with `coop_players::add_player`.
   - The P1-3 per-character setup runs once (`on_player_joined`, new character).
   - The reply is `welcome` with slot, character id and a reconnect token.
   - With slots 2–4 taken, the reply is `reject "session full"`. The host is slot 1, so at most 4 players in total.
4. **Input:**
   - Validated: a slot is bound to the connection, seq strictly increasing, `move` with dx, dy in −1..1 and not both 0, `wait` with 0, 0, queue at most 32.
   - Invalid input is answered `invalid` and never executed.
   - Valid input is queued; the slot's `intent_source` executes it when the character has moves, checking the destination: in bounds, passable, no creature. The result is `applied`, or `blocked` when the world refused.
5. **State:** after any tick in which an input was executed or a player joined, and at least every 10 ticks, the same snapshot of all players goes to every connected client.
6. **Disconnect** (`bye`, transport close, or malformed frame):
   - The character **stays in the world and keeps being simulated**; its queue is cleared (decision Q3).
   - The slot **stays reserved**, so a newcomer is rejected ("session full" when no other slot is free).
   - The owner reconnects with the token into the same slot and character.
   - The prototype has no grace-period expiry (§8).
7. **Stop:** hooks and UI sink removed, slots unregistered.

**Prototype security only:** tokens are random numbers, not credentials. Identity and authentication are P1-7 (EOS).

---

## 6. UI request transport

- `host_session` installs a `coop_ui::ui_sink` (`net_ui_sink`).
- A P1-3 UI request for a remote slot (an EOC `u_message`, `u_query` or `run_eoc_selector` with that player as `u`) becomes a `ui_request` sent only to that slot's connection.
- The host answers with the content default immediately, as the P1-3 default sink does, so the world never waits.
- A client's `ui_answer` for its own request is accepted and counted. **Applying asynchronous answers is not implemented** (§8).

---

## 7. Tests

`tests/coop_net_test.cpp`, tag `[coop_p14]`:

| Test | Requirement | Checks |
|---|---|---|
| `coop_p14_protocol_round_trip_and_validation` | protocol | round trip; wrong type, truncation, trailing byte, bad enum, bad slot, unknown and empty type rejected |
| `coop_p14_one_player_host_runs` | 1 player | host session ticks with the scheduler (100 ticks in 10 turns), no clients, snapshot = host only |
| `coop_p14_two_players_input_is_host_authoritative` | 2 players | connect → slot 2; 3 moves executed by the host with authoritative positions; both players correct in the client's view; a step into a wall is `blocked` by the host |
| `coop_p14_four_players_each_get_their_own_state` | 4 players | slots {2,3,4} unique; ids distinct from the host; each walks its own direction; all 6 inputs executed; each client's results are its own character's; every client's view of every player equals the host's truth |
| `coop_p14_disconnect_keeps_the_session_running` | disconnect | player 3 leaves; host and players 2 and 4 keep moving; slot 3 reserved and shown disconnected; a newcomer is rejected; player 3 reconnects with its token into slot 3 and the same character |
| `coop_p14_invalid_connections_cannot_create_slots` | invalid | a fifth player is rejected ("session full"); garbage frame, input before hello, wrong protocol version, wrong content hash and forged token are all disconnected or rejected and create no slot (slot 4 stays free); out-of-range and replayed inputs are answered `invalid` and not executed |
| `coop_p14_ui_request_reaches_only_its_player` | UI | an EOC query and message for player 2 reach client 2 (slot 2, correct texts), not client 3 and not the local inbox; client 2's answer is accepted |
| `coop_p14_real_tcp_connection_four_players` | real connection, 4 players | 3 TCP bot threads: slots {2,3,4}, 5 applied results each, state received, 15 inputs executed |
| `coop_p14_client_in_a_separate_process` | real connection | forked child process bot: slot 2, 3 applied moves, state; exit code 0 |
| `coop_p14_bench_net` (hidden, `[coop_bench_net]`) | performance | §9 |

**Results:**

| Run | Result |
|---|---|
| `[coop_p14]`, seeds 20261129, 7, 99 | all passed: 220 assertions in 9 test cases (each seed) |
| TCP and process tests repeated 5 times (seeds 1–5) | all passed |
| `[coop_p14],[coop_p13],[coop_players],[coop_clock]` in one process | all passed: 1,717 assertions in 24 test cases (P1-1 7, P1-2 2, P1-3 6, P1-4 9) |
| Full upstream suite, seed 20261130 (`./tests/cata_test --rng-seed 20261130`) | **2,294 test cases: 2,290 passed, 4 failed** (34,119,266 of 34,119,273 assertions; 28 min 50 s). 2,294 = P1-3's 2,285 + the 9 new P1-4 cases. The 4 failures are the known order- and seed-dependent upstream ones: `memorials`, `available_reloadables`, `monster_speed_description`, `achievements_tracker` (same list as the P1-1 to P1-3 gates). **No new failure.** |

---

## 8. Limitations

1. **Single active map area** (P1-2 §8):
   - Remote characters exist only inside the host's bubble; a character that walks out is unloaded and `find_player()` returns `nullptr`. Its state entry then has no position.
   - The default character spawn places new players next to the host.
   - Independent exploration needs P1-8 and the multi-area work.
2. **Inputs:** only `move` and `wait`. Everything else a player does (pickup, examine, craft, attack choice, menus) needs the C++ UI split (P1-3 blocker 4) and more intent types.
3. **Pacing contract:**
   - The host executes inputs at the character's speed, which is correct and authoritative.
   - Clients must keep few inputs in flight (one in the bots). A client that sends one step every turn while its character is slower than that builds a backlog until the 32-input queue limit answers `invalid`.
   - This happened in the first benchmark run with a speed-98 character (§9). Client-side prediction, input coalescing or a host-side "latest input wins" policy are P1-5 topics.
4. **UI answers:** asynchronous answers are not applied; the content default is used. A real answer would need the EOC to suspend, or an intent round-trip.
5. **Save and reconnect across host restarts:** not implemented. Slot ↔ character and tokens live in memory, and remote characters are saved as ordinary NPCs. Within one session, reconnect works.
6. **No grace-period expiry:** a disconnected slot stays reserved until the session stops. Q3's configurable grace period still needs a rule for what happens on expiry.
7. **State is a full snapshot**, about 60 bytes per player per message, of a few fields (position, HP, moves, alive, connected). No map, item, monster or effect replication: that is P1-5 (replication mirror).
8. **Transport:**
   - TCP on localhost only; no UDP or reliability layer, no loss or latency tests, no encryption or authentication; Windows stubs.
   - The handshake build id is the version string and the content hash covers the mod list only, not the data files.
9. **No `server_main`:** the headless host runs in the test binary.
10. **Bot clients only:** there is no human client UI or rendering.

---

## 9. Performance

Same container as P1-0 to P1-3 (4 vCPU, `-O2 -g1`). Fake time, so turn time is compute only.

Command: `COOP_NET_TURNS=200 ./tests/cata_test --rng-seed 20261128 "[coop_bench_net]"`, 2 runs. Each client keeps one step in flight (east, west, …).

| Backend | Players | Turn compute mean (µs) | Host network cost per turn (µs) | Down bytes per turn (all clients) | Up bytes per turn | Steps per turn per client | Input → result latency p50 / p99 (µs) |
|---|---|---|---|---|---|---|---|
| loopback | 1 | 286 / 242 | 0.5 / 0.2 | 0 | 0 | — | — |
| loopback | 2 | 552 / 415 | 2.3 / 1.2 | 95 | 8 | 1.00 | 505 / 892; 406 / 629 |
| loopback | 4 | 837 / 724 | 5.6 / 3.7 | 698 | 24 | 0.995 | 814 / 1,340; 715 / 1,131 |
| TCP | 1 | 296 / 254 | 16.5 / 14.5 | 0 | 0 | — | — |
| TCP | 2 | 534 / 463 | 25.6 / 22.8 | 103 | 12 | 1.00 | 536 / 820; 465 / 787 |
| TCP | 4 | 752 / 1,030 | 50.6 / 69.9 | 963 | 31 | 0.87 | 757 / 1,934; 1,093 / 2,286 |

- **Host cost:**
  - The session costs 0.2–5.6 µs per turn over loopback and 15–70 µs over TCP. TCP polls `accept` and `recv` on every tick: about 1.5 µs per tick idle, about 5–7 µs per tick with 3 peers.
  - The rest of the turn growth from 1 to 4 players is the simulation of the extra characters (P1-2 measured it: ~0.15–0.2 ms per extra player per turn).
- **Message overhead:**
  - Downstream about 95 bytes per turn for one client and about 700–960 bytes per turn for 3 clients. That is one result plus about one snapshot per client per turn; a snapshot is 15 + 30 bytes per player, and TCP adds 4 bytes of framing.
  - At 1 turn per second that is under 1 KB/s in total, far below the plan's proposed 64 KB/s per client.
  - Upstream: 8 bytes per input (+4 on TCP).
- **Latency:**
  - Here an input is read at the first tick of the next turn and answered at the end of that tick, so the measured send → result time is about one turn's compute: 0.4–1.1 ms median, ≤ 2.3 ms p99.
  - With real time (P1-1 scheduler at 10 ticks per second) the host adds up to one tick interval (≤ 100 ms) before reading an input. A slow character also waits for its moves. Real network RTT comes on top.
- **Scaling:** turn compute rises 1.7–3× from 1 to 4 players in these micro-scenes (empty field, ~300 µs baseline). Network cost is a small fraction of it; the extra characters' simulation dominates.
- **Pacing note:** the TCP 4-player runs show 0.87 steps per turn per client. One of their characters was slower than speed 100, so the host executed its steps less often than once per turn (Action Time pacing, §8.3). The loopback runs had 0.995.
- **Not measured:** RSS of host plus a full client (no full client exists yet); UDP, loss or latency injection.

---

## 10. Files

| File | Kind | Lines |
|---|---|---|
| `src/coop_net.h`, `src/coop_net.cpp` | new: transport interface, loopback and TCP backends, protocol | 1,170 |
| `src/coop_session.h`, `src/coop_session.cpp` | new: host session, net intent source, net UI sink, bot client | 910 |
| `src/coop_players.h`, `src/coop_players.cpp` | P1-2/P1-3 co-op file: tick hooks | +37 |
| `tests/coop_net_test.cpp` | new: 9 tests + hidden benchmark | 775 |
| `docs/coop/P1-4_networking_prototype.md` | this report | — |

- **Upstream game files:** none changed in P1-4.
- **Third-party code:** none.
- **Guardrails:** no host-centred assumption added except the default spawn position next to the host, documented under the single-area limitation.

---

## 11. Blockers for P1-5

| # | Blocker | Why it matters for P1-5 (replication mirror and desync detection) |
|---|---|---|
| 1 | State is a minimal player snapshot | P1-5 needs a replication model for map, items, monsters and effects: what to send, deltas, interest management. |
| 2 | Single bubble | Interest management per player area depends on the multi-area design (P1-8). |
| 3 | Only move and wait inputs | A mirror is only testable for actions that exist; more intent types need the C++ UI split. |
| 4 | Reliable TCP on localhost only | Loss and latency behaviour (and the production relay) are untested; P1-7 or a UDP backend is needed for realistic numbers. |
| 5 | Asynchronous UI answers not applied | Real clients answer later than the host's default decision. |
| 6 | No persistence of slots and tokens | Reconnect after a host restart. |

P1-5 has not been started. Starting it needs the owner's approval (plan rule 0a.2).
