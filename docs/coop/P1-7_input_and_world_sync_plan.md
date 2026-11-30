# P1-7: multiplayer input responsiveness and world/environment synchronization (scope and plan)

- **Status:** plan only. No code has changed for P1-7.
- **Baseline:** P1-6 as pushed, `proto/p1-6c-pause-combat` at `727dc1c0`. Windows CI run 46504007452 passed on it, with 61 co-op tests on Windows. P1-6 receives no further changes.
- **Branch:** `proto/p1-7-input-and-world-sync`, local only, created from `727dc1c0`.
- **Origin:** two issues found during P1-6 Windows multiplayer validation:
  1. variable client input lag, and queued movement inputs;
  2. zombie blood footprints that do not appear on the client.
- **Numbering:** `03_phase1_plan_rev2.md` names the EOS standalone validation "P1-7". It is deferred (Q6). This document uses P1-7 for the new work, as the owner asked. **Open decision for the owner:** renumber EOS (for example P1-8), or give this work another number.

---

## 1. Scope

### In scope

**A. Multiplayer input responsiveness.** Investigate, then fix:
- variable input latency;
- movement input queuing, and stale movement commands accumulating;
- bursts of movement after a network delay;
- how the client loop and the host's ticks interact;
- host processing delays and network message timing;
- client-side input and display latency.

**Goal:** movement that responds at once and stops when the player stops, without discarding legitimate inputs. Old movement commands must never pile up into unintended bursts.

**Not assumed:** client-side prediction, or simply dropping inputs. Either is used only if the investigation shows it is the right tool.

**B. World/environment synchronization.**
- Start with zombie blood footprints.
- Settle the general model for monster and environment side effects on the map (fields, splatter, terrain and furniture changes, items moved by monsters).
- Avoid a footprint-only special case.

### Preserved (must not regress)

**Architecture and gameplay**
- host-authoritative multiplayer;
- normal CDDA real-time gameplay, with no Combat Mode and no automatic turn-based combat;
- the action-cost model and the world-time scale.

**Synchronization that already works**
- players and their positions;
- character appearance and type;
- weather;
- combat and death log messages;
- submap loading (the P1-6d fix);
- corpses (the P1-6d fix).

**Shared pause and ranged aiming**
- the shared pause and its `GAME PAUSED` indicator;
- the ranged aiming pause;
- host-authoritative ranged firing.

### Out of scope

- EOS and NAT traversal.
- Vehicles, NPC (non-player) synchronization.
- Client wield, reload and fire-mode actions. These are noted as test blockers only.

---

## 2. Current architecture (as of `727dc1c0`)

### 2.1 Movement path, key to screen

| Stage | Where | Behaviour |
|---|---|---|
| 1. Key read | `coop_client::run_frame` → `handle_key` | The client loop runs network → apply state → redraw → read one key. The key wait has a **30 ms timeout**, so a frame is at most about 30 ms plus drawing. |
| 2. Send filter | `coop_net::input_repeat_filter` (100 ms window) | An input identical to the previous one within 100 ms is treated as a held-key auto-repeat. It is sent only when no earlier input is still unanswered. Every other input is always sent: another direction, or the same key after a pause of more than 100 ms. |
| 3. Transport | `tcp_*_transport` | TCP with `TCP_NODELAY`. One frame per input. |
| 4. Host receive | `host_session::poll_between_ticks` (every **16 ms** while the host waits for its own input), `pump_in` (each tick) | Checks: replay, epoch, rate limit (1 per tick, burst 16), arguments. The input then goes into a **per-player queue of up to 4**. When the queue is full the oldest input is dropped (`superseded`). An input that waited **30 ticks (3 s)** is dropped (`stale`). |
| 5. Execute | `coop_players::act_on_intents` → `net_intent_source::act` → `execute` | Runs only while the character's **moves > 0**, with up to 8 intents per call. A step costs the character's move cost: about 100 at speed 100. |
| 6. Move refill | `coop_players::tick_players` | Each tick (100 ms at T = 10) grants a share of the turn's moves (`move_share`), **capped at speed**. At 24 h/day, 1 turn = 1 real second, so a walking character makes about **1 step per second**. |
| 7. Answer and state | `send_updates` (after each poll and tick) | The result is sent at once. The state is sent when something changed. Map chunks are synced before the state when `changed` (an input ran, the turn changed, the world acted). |
| 8. Client display | `pump_network` → `apply_state` → redraw | The client draws its own character where the **host's state** says. There is no local prediction. |

### 2.2 Map and environment sync

**Host side, `sync_map`:**
- **When:** for each map-syncing client, whenever `changed` (input processed, new turn, world acted) or `dirty`.
- **Area:** a snapshot of the **9 × 9 submaps** around that client's character (radius `map_radius_sm = 4`), at its z-level and the one above.
- **Per tile:** terrain, furniture, placed trap, the **displayed field** (one per tile, with intensity), and the **top item** (type, or `corpse|monster`), plus a "more items" flag.
- **Resend rule:** each chunk is hashed and sent only when it differs from the last one sent.

**Client side, `write_chunk`:** clears the submap's fields, items and traps, then writes the chunk. The client never simulates the world: `do_turn` returns before world processing.

**What the snapshot cannot carry:**
- more than one field per tile (only the displayed one);
- items below the top one, and item details (charges, damage, contents);
- vehicles;
- scent and graffiti;
- anything outside the 9 × 9 radius;
- changes between snapshots (it sends states, not events).

---

## 3. Likely root causes

### A. Input responsiveness

These are hypotheses from reading the code. They must be confirmed by measurement (§4, step 1).

**A1. Waiting for moves causes the variable latency.**
- An input runs only when the character has moves > 0.
- At 1 step per second, a key pressed just after a step waits up to about 1 s. A key pressed while moves are banked runs within about 16 ms.
- So latency varies between about 0 and 1000 ms with the phase of the move refill. That is the action-cost model working as designed; the question is how the *client experience* around it should behave.

**A2. Up to 4 discrete inputs can wait in the host queue.**
- Distinct presses are always sent (deliberately, so quick taps are not lost).
- Each waits its turn at 1 step per second. Four quick taps keep the character walking for about 4 s after the player stops.
- Inputs expire only after 3 s.

**A3. The repeat filter's window is shorter than the OS key-repeat delay.**
- The 100 ms window is shorter than the operating system's first auto-repeat delay (about 250–500 ms on Windows).
- So the first auto-repeat counts as a deliberate press and is always sent. A held key usually has 2 inputs outstanding, which means 1–2 extra steps after release.

**A4. Banked moves plus the "moves > 0" rule produce double steps after idling.**
- An idle character banks 100 moves. The first step runs at once and leaves 0.
- The next tick grants 10 moves (> 0), so a second step runs about 100 ms later. That looks like a burst, then a long pause.
- Vanilla uses the same rule, but in real time it shows as uneven pacing.

**A5. Network delay or a busy host makes inputs arrive together.**
- After a stall, several inputs arrive in one poll and fill the queue.
- They then run back to back as moves allow: a burst after the delay.

**A6. Smaller contributions:**
- the client's 30 ms key timeout and redraw cost;
- the host's 16 ms poll;
- the host being inside a heavy turn (monster processing) before it polls;
- the state sent only after execution;
- no local echo of the step.

Earlier P1-6c measurement put key → screen at about 41 ms when the character had moves. So A1–A5, not the transport, are the expected main causes.

### B. Blood footprints

**What the code shows:**
- Footprints are ordinary map fields (`fd_blood_footprint_n/e/s/w`). The host places them through `Creature::on_move` → `leave_bloody_footprint` when a creature with the `bloody_feet` effect leaves a tile. The effect comes from leaving a tile with blood of intensity ≥ 2.

**Investigation probe (temporary; not committed):**
- **Setup:** a host session and a map-syncing bot client. A zombie walks through intensity-3 blood.
- **Result:**
  - the host has `fd_blood_footprint_e` on the tile;
  - after a **turn-end sync** (`flush_turn`) the chunk carries field `fd_blood_footprint_e`, intensity 1;
  - `write_map_chunk` puts that field on the client's map.
- **Conclusion: the generic snapshot path does carry footprints.**

**So the live failure must come from something the probe did not cover.** Candidates, to be confirmed live:

- **B1. When a sync happens.**
  - A between-ticks poll with no input processed and no turn change does **not** resync the map.
  - Monsters that move per tick (`per_tick_creatures`) or within a turn change the map without setting `changed` until the turn ends, so footprints and blood can lag by up to a turn.
  - A map change that is not followed by a `changed` condition is never sent until the next one.
- **B2. Radius.** Footprints just outside the 9 × 9 submap radius around the *client's* character are never sent. Visibility can reach about 60 tiles; the radius covers about 54 tiles each way.
- **B3. One field per tile.** If another field on the tile has a higher display priority, the footprint is not the displayed field and is never sent. Examples: gibs, or smoke from fire.
- **B4. Client-side mirrors.** The client moves its local monster mirrors. If a mirror's own `on_move` runs vanilla footprint logic on the client's map, it may race with chunk rewrites. This needs checking; it is a consistency issue rather than the "missing" symptom.
- **B5. Drawing.** Tile visibility or lighting on the client (the client's own caches) may hide fields. The same check applies to any field.

**General model (proposal).** Keep the host-authoritative **state snapshot** model for the map, and fix its triggers and coverage, instead of adding per-effect events such as footprints. A snapshot is self-healing, can't double-apply, and matches how P1-6 already syncs terrain, items and corpses. Events would only be worth it for high-frequency effects, if measurement shows snapshots are too slow or too large.

---

## 4. Implementation plan

### Step 1: measure first (no behaviour change)

**Instrumentation:**
- Extend the existing `coop_trace` events, so that each input reports both how long it **waited for moves** and how long it **waited in the queue**:
  - client: `c_key`, `c_send`, `c_result`, `c_state`, `c_drawn`;
  - host: `h_recv`, `h_exec`, `h_result`, `h_state`.
- Add `h_mapdirty` / `h_chunk` with field counts.

**Live two-process runs on Linux**, and the owner's Windows runs with `CATA_COOP_TRACE`:
- single taps at random phases;
- rapid taps;
- a held key;
- a held key, then release;
- a 300 ms network stall, simulated in the loopback test transport;
- a busy host (40 zombies).

**Footprint live repro:** a zombie walks through blood near the client while both traces run. Record whether the host's map, the chunk and the client's map have the field, for each of B1–B5.

**Deliverable:** a short measurement section with latency distributions, queue depths, and the cause of each symptom. No fixes before this is agreed.

### Step 2: design the input model, based on step 1

The direction expected from the hypotheses:

- **Movement intent, not a movement queue.**
  - Each player has one pending *movement intent* on the host.
  - A new movement input **replaces** the pending one. It is answered `superseded`, which is a deliberate replacement, not a silent drop.
  - Non-movement actions keep their order: pickup, doors, attack, aim and fire.
  - This removes A2 and A5 bursts without losing the latest command.
- **Held key vs taps.**
  - Increase the repeat window to cover the OS initial repeat delay (fixes A3). Or mark auto-repeats explicitly on the client: a key event that repeats the previous one within the OS repeat cadence.
  - The host treats a repeated move as "continue", valid for only one step. When repeats stop, movement stops after at most one step.
- **Expiry tied to action time, not a fixed 3 s.**
  - A movement intent older than about one action time of real time (the time the character needs to earn one step) is dropped as stale. It was meant for a moment that has passed.
  - Discrete actions keep the longer expiry.
- **Pacing after idle (A4):**
  - Keep the action-cost model unchanged.
  - Evaluate whether remote characters should be capped at one step's moves instead of `speed`, matching what the host avatar experiences, so pacing after idle is even.
  - Change this only if measurement shows a real difference between host and client pacing.
- **Client feedback:**
  - Optional: show the queued or "waiting for moves" state, for example a small indicator, so latency from action cost reads as expected rather than as lag.
  - **Client prediction is out unless step 1 shows transport and display latency matter.** The current figure, about 41 ms, suggests it does not.
- **Protocol.** At most a flag on `input_msg` (repeat / continue) and new result reasons. It stays version 6 compatible, or becomes version 7 with the handshake build check as before.

### Step 3: world sync fixes, based on step 1

The direction, depending on which of B1–B5 is confirmed:

- **B1, triggers:** mark the map dirty whenever a map change happens on the host within a client's radius, and resync on the next poll, not only on input or turn change. Candidate sources:
  - existing map change hooks (field add/remove, terrain/furniture set, item add/remove);
  - or a cheap per-tick snapshot of the hashes of only the submaps that changed.

  Bound the cost by rate-limiting chunk resends, for example at most once per tick per submap.
- **B2, radius:** match the sync radius to the client's view distance, or sync on demand for submaps the client can see.
- **B3, fields:** send every field on a tile (type and intensity list), not just the displayed one. The client then shows exactly what the host shows, and footprints under smoke stay.
- **B4, mirrors:** make sure the client's monster mirrors never create map side effects. Move them without `on_move` side effects, or suppress footprint and splatter logic in the client process.
- Apply the same model to other monster and environment side effects: blood and bile splatter, acid, fire and smoke, bashed doors and furniture, items dropped by monsters, zombies' revived corpses. No per-effect code.

### Step 4: validation

Run the tests in §5, then a live Windows host + client session (owner).

---

## 5. Tests needed

### Input

| Test | Covers |
|---|---|
| Tap at a random move phase is executed once, within one action time | A1 bound, no loss |
| Four quick taps of *different* directions: only the latest movement intent runs once moves allow; earlier ones answered `superseded` | A2 |
| Held key (simulated repeats at 30 Hz with an initial 500 ms delay), then release: at most one step after release | A3 |
| Stalled network (loopback transport delays 300 ms of input), then delivery: no burst, at most one step for the stale group | A5 |
| Idle character: first two steps are paced like the host avatar's (whichever rule is decided) | A4 |
| Non-movement actions (door, pickup, attack) still run in order, and are never dropped by a movement intent | no regressions |
| Pause and aiming: inputs during a pause still answered `paused`; nothing runs after resume | P1-6 preserved |
| Latency report test (trace-based, like the P1-6c follow-up): key → host exec and host exec → client draw, within bounds | measurement |

### World sync

| Test | Covers |
|---|---|
| A zombie with bloody feet walks within a turn with no player input: the footprint reaches the client before the next turn end | B1 |
| A footprint under a higher-priority field (smoke): the client has both fields | B3 |
| A footprint at the edge of the client's view: sent | B2 |
| Client mirror monster movement creates no fields on the client | B4 |
| Generic: field add/remove, terrain change (bashed door), monster-dropped item: each reaches the client, and removal clears it | general model |
| Chunk traffic bound: a busy fight does not resend the same submap more than once per tick | cost |

### Regression

- The full co-op suite, which is also the Windows CI tag list.
- The P1-6 ranged pause tests.
- Submap and corpse tests.

---

## 6. Risks

- **Changing input semantics can feel worse if the rules are wrong.** That is why step 1 measures first, and why the new behaviour is checked against the host avatar's own pacing.
- **More frequent or more complete map syncs cost bandwidth and host CPU.** Changes are rate-limited and measured with the existing bench tests.
- **Protocol changes need matching host and client builds.** The handshake already enforces this.
