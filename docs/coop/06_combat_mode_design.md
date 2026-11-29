# Combat mode: real-time exploration and shared turn-based combat

- **Status:** design direction recorded from the owner, 2026-11-29 (decision **Q11**). **Not authorised for implementation.** No source code changed.
- **Related:**
  - `02` §K: reconciliation with earlier decisions
  - `03`: plan placement
  - `04` §6: world time and action time
  - `05`: clock audit
  - P1-2 report §8: avatar-only systems

---

## 1. The owner's design (recorded as given, condensed; wording kept where it is normative)

### 1.1 Philosophy

- The game runs in **real time** by default.
- When a hostile threat is detected, or a player chooses it, the **entire session** switches to **one shared turn-based mode**.
- The model is inspired by classic Fallout and CRPGs, combined with CDDA's Safe Mode.
- Up to 4 players total, including the host.

### 1.2 Two global modes

**A. Real-time exploration (default):**
- Players, monsters, NPCs and animals act in real time.
- Combat, weapon handling, aiming and reloading use normal real-time pacing.
- The world clock runs at the configured world-time scale.
- Hunger, thirst, disease, rot, weather and plant growth follow world time.
- Physical actions never become 4.8× faster because the world clock is faster (Q7–Q10).

**B. Shared turn-based combat:**
- **All** connected players enter the same mode and the **same synchronised turn sequence**.
- Players can move, aim, attack, reload, change equipment, take cover and use other available actions.
- Monsters, NPCs, animals and other relevant entities keep acting through the shared turns.
- The **host** resolves outcomes.
- There are **no separate turn sequences or time streams per player**.
- **Combat mode is a pacing model, not a world pause.**

### 1.3 Entering combat mode

- **Automatic:** when a hostile satisfies the **Safe Mode** threat conditions, combat mode starts **for every player**.
  - Detection must avoid transitions caused by harmless or irrelevant creatures.
  - The existing Safe Mode logic is to be audited before any new detection system is built (audit: §3).
- **Manual:** **any player, at any time** (example: preparing to attack a neutral animal).
  - Manual entry **does not freeze the world**. Monsters, neutral animals, NPCs, other players and relevant world systems keep processing through the shared turns.

### 1.4 Turn synchronisation

- **Exactly one shared turn sequence** for the whole session. The host is authoritative.
- A turn resolves only when the required player actions are submitted, or handled by agreed timeout and automatic-action rules.
- Entity and player actions are resolved consistently. No entity is simulated by more than one timeline.
- Disconnects, inactive players and delayed input must not block the session permanently.
- Turn order, action-point costs, timeouts and disconnect handling need **separate technical design**.

### 1.5 Combat and world time

- The Q8–Q10 separation stays: 5 h/day is the default, 24 h/day the alternative.
- World-time and action-time systems are as in `04` §6.3 B.
- Combat mode must not make physical actions artificially faster or slower because of the world-time rate.
- **During turn-based combat, world time keeps advancing according to the time the resolved turns represent.** Long-term systems do not freeze.
- The exact relationship between turn duration, action time and world time is to be designed and tested separately.

### 1.6 Leaving combat mode

- Combat ends when the shared situation is safe. That means considering:
  - remaining hostiles
  - creatures still actively threatening players
  - whether players are still engaged
  - whether a manual exit is appropriate
- The return to real time is **synchronised for all players**. No player returns alone.
- Exact automatic exit conditions and manual exit rules are still to be designed.

### 1.7 Architecture principles (normative)

1. one global simulation timeline
2. one shared turn-based combat state
3. host-authoritative resolution
4. no per-player combat timelines
5. no local bubble time streams
6. no global world freeze on manual entry
7. all relevant entities keep simulating through shared turns
8. real-time and turn-based modes use compatible world state
9. existing CDDA content and mechanics preserved wherever possible
10. no separate combat simulation that duplicates CDDA systems unnecessarily

## 2. Fit with the existing architecture (review)

| Existing element | Fit | Notes |
|---|---|---|
| Host authority, intents only (Phase 0 §5, `02` §5) | ✅ | Combat mode is an intent barrier on the host. Clients still send only intents. |
| CDDA turn processing (`game::do_turn()`, moves/AP economy) | ✅ **strong fit** | Vanilla CDDA is already turn-based: `do_turn()` waits for the player until their moves are spent, then runs `monmove()` and the world phase. A shared turn round is that loop with an **N-player input barrier**. No duplicate combat simulation is needed (principle 10). |
| P1-1 clock scheduler (ticks due by real time) | ✅ with a mode switch | Exploration: ticks are released by the real-time clock (P1-1). Combat: ticks are released by the **turn barrier** instead. The clock already re-anchors after pauses and slips; leaving combat re-anchors the same way. No rewrite. |
| P1-2 multi-character simulation (`coop_players`, intent sources, per-turn creature processing) | ✅ | Players 2–4 already get moves per turn and act through `intent_source`. In combat mode their intent source **blocks until a submission or timeout**. P1-2's per-turn creature model, the recommended default, is exactly what turn-based combat needs. The per-tick experiment stays off. |
| Q7–Q10 action time / world time | ✅ with one open relation | Action time advances one action second per resolved round; world time advances by the configured relation (§5 item 1). |
| P1-3 decide/execute split (non-pausing menus) | ✅ | In combat, a player's open menu only delays **their** submission (bounded by the timeout), never the world. Snapshot plus revalidation is still needed, because other players resolve in the same round. |
| P1-6 fast-forward consent and danger stop | ✅ | Fast-forward is impossible in combat mode. The P1-6 danger predicate and the combat trigger should be **one shared host-side predicate** (§5 item 7). |
| Long-term independent player locations (Q4, guardrails) and multi-area (P1-8) | ⚠ **conflict** | See §4 conflict 1. |
| Q1 "nobody else is forced to wait" (`02` §G, P1-6) | ⚠ **conflict** | See §4 conflict 1. |
| `01` reference audit: lockstep grant/ack judged "incompatible with real-time" | ⚠ partly superseded | That verdict was about lockstep **all the time**. Q11 adds a **turn barrier only in combat mode**, while exploration stays real-time. The reference project's AP debt and clamp lessons apply again. |

## 3. Safe Mode audit (verified in code, upstream `5ade8a3`)

| Aspect | Today | Problem for global combat mode |
|---|---|---|
| States | `safe_mode_type`: `OFF`, `ON` (moving allowed; new monsters → `STOP`), `STOP` (no movement) (`game.h:61–65`); **one value per game** (`g->safe_mode`) | One global state already exists, but it gates the **avatar's** movement only. It does not pace the world. |
| Detection | `game::mon_info_update()` (`game.cpp:3836`) iterates `u.get_visible_creatures()`, so **only what the host avatar sees** counts. A monster counts if its attitude to `u` is attack (or the safe-mode rules blacklist it) and it is within `SAFEMODEPROXIMITY`. NPCs count if hostile (`NPCATT_KILL`) or blacklisted. A transition fires when `newseen > mostseen`, i.e. when a **new** threat appears. | Must run **per player** (each player's vision and attitude) and combine them on the host: any player's threat starts combat for all. Today players 2–4 are invisible to it (P1-2 report §8). |
| Rules | `safemode` rules: **global rules plus per-character rules** (`safemode_ui.cpp`), stored in the player's local config | Whose rules decide a **global** transition? Host's, each player's own, or a session rule set? (§5 item 3) |
| Proximity | `SAFEMODEPROXIMITY` option (0 = view distance) | a **client** option today; must become a host/session setting |
| Ignore | "ignore monster" (`'`) remembered for `SAFEMODEIGNORETURNS` via `lastseen_turn` | per player: one player ignoring a creature must not suppress another player's trigger, and must not trigger globally either (§5 item 3) |
| Re-arm and exit | `AUTOSAFEMODE` and `AUTOSAFEMODETURNS`: safe mode re-enables after N turns with no new threat (`game.cpp:4044–4050`); `STOP` returns to `ON` when nothing new is seen (`game.cpp:4053`) | a natural basis for the **automatic exit** ("no threat seen by any player for N turns"), but the counter is per game and avatar-based |
| Vehicles | `SAFEMODEVEH`: safe mode ignored while driving unless enabled | Does a driving player trigger, or get pulled into, combat mode? (§5 item 9) |
| Side effects | `cancel_activity_or_ignore_query( hostile_spotted_far, … )`: a **blocking prompt** to the avatar | A blocking UI on the host is exactly what P1-3 removes. In co-op it must become a per-player, non-blocking notice. |
| Time base | `turnssincelastmon += calendar::turn − previous_turn` | the **calendar** (world time). Under Q8–Q10 it must count **action** turns, or the re-arm delay shrinks 4.8× (as `05` §2 finding 1). |

**Conclusion:** Safe Mode's **conditions** are a good basis: attitude, visibility, proximity, rules, ignore and re-arm. Its **implementation** is avatar-centric and UI-coupled. Reusing it means extracting the condition into a host-side, per-player predicate (`threat_for( character )`), not building a separate detection system. That matches the owner's instruction and P1-2's finding that safe mode and `mon_info_update` are per-viewer state that exists only for the avatar.

## 4. Technical and design conflicts

1. **Global combat mode vs separated players.** The design makes combat global ("all connected players", "no local bubble time streams"). The approved earlier decisions say:
   - long-term **independent player locations** (Q4 guardrail; P1-8 multi-area)
   - **"nobody else is forced to wait"** for one player's activity (Q1, P1-6)

   Under Q11, a player crafting 3 km away is pulled into turn pacing by a fight they are not part of. Their real-time play stops for the duration, and their crafting continues only at turn pace (as world time per resolved round).

   **This is consistent with Q11's principles but changes Q1's and the independent-location guarantee's practical meaning.** The owner should confirm it explicitly. One option, not proposed as default: "combat scope = players within a radius of the threat, while others stay real time". That would **violate** principles 4/5 (separate timelines), so it is listed only for completeness.
2. **Turn pace vs action time.** In combat mode a round resolves when everyone has submitted, so action time is no longer tied to real time. It can run faster (everyone waits, so rounds resolve instantly) or slower (thinking time). This is inherent to turn-based play and does not break Q7–Q10, which forbid physical actions being sped up *by the world-time rate*. But players who have nothing to do (far away, waiting) see world time advance at the pace of others' decisions.
3. **World time during combat.** The design says world time advances "according to the time represented by the resolved turns". The relation is open (§5 item 1). With 1 resolved round = 1 action second = `S_w` world seconds (4.8 at 5 h/day), Q10 stays consistent. A long, slow fight then advances world time per **round**, not per real second: hunger and rot pause while players think, and run while rounds resolve.
4. **Real-time combat still exists.** In exploration mode, combat that starts **before** detection (an ambush from out of view, a threat the rules ignore, a player with combat triggering disabled if allowed) is real-time action-paced. So both combat paths must stay correct. Q7–Q10 already cover the real-time path.
5. **Manual activation by any player, at any time.** Repeated toggling, or one player holding the session in combat, affects all players. Rules are needed: cooldown, who may exit, and limits (§5 items 4–5).
6. **Disconnects and timeouts.**
   - Q3 says a disconnected character stays in the world, is simulated, and is not teleported. In combat mode it needs an **automatic action** each round (wait or defend), or the barrier blocks.
   - The grace period (Q3) and the round timeout interact.
7. **Avatar-only systems** (P1-2 report §8): safe mode, monster info, sound markers, scent and monster lock-on are avatar-centric. Global combat triggering depends on making the threat check per player first.
8. **Speed and multiple actions per round.** CDDA characters have different speeds and action costs (an attack about 100 moves, a reload 100–several hundred). A Fallout-style "one action per player per turn" with its own AP pool would **duplicate** CDDA's move economy (principle 10) and change balance. See §6 for the recommended model, which keeps the CDDA economy.
9. **Activities during combat.** Long activities (crafting, reading, sleeping) of players **not** in the fight: do they continue automatically each round, with world-time credit per resolved round, without needing a submission? Proposed yes, which also keeps them from blocking the barrier. Danger interrupts as today.
10. **Exploration-mode scheduler and combat-mode barrier share the tick loop.** The transition must happen at a turn boundary to keep the moves economy exact: no half-granted turns, and banked-move caps honoured.

## 5. Unresolved decisions (owner)

1. **World-time relation in combat:** 1 resolved round = 1 action second = `S_w` world seconds (Q10-consistent, **proposed**), or 1:1 world time during combat?
2. **Scope:** does combat mode always include **every** connected player, even far away (as written), or should separation ever matter? (§4 item 1; the as-written global rule is recorded as the decision unless changed.)
3. **Detection rules:** host-wide session rules, each player's own Safe Mode rules evaluated for their character, or both? How do per-player "ignore" and proximity settings apply?
4. **Manual entry:** any player at any time (as written). Should there be a cooldown or rate limit?
5. **Exit:**
   - automatic after N action turns with no threat seen by any player (Safe Mode's `AUTOSAFEMODETURNS` analogue)
   - manual exit allowed only when no threat is detected, and by whom: any player, unanimous, or the host?
6. **Round timeout and auto-action** for inactive, disconnected or menu-blocked players: the length (in real seconds) and the default action (wait, defend, keep the current activity).
7. **One danger predicate** for combat entry, fast-forward stop (P1-6) and the proposed bleed/harm rule (`05` §5 item 11)?
8. **Turn model:** see §6. Approve the recommended model or choose another.
9. **Vehicles:** does a driving player trigger, or get pulled into, combat mode (`SAFEMODEVEH`)? Turn-based driving at speed?
10. **Plan placement:** where combat mode sits in the phase order (`03`). Proposal: a single-process prototype with scripted players (as in P1-2), **after the clock-separation step and before networking** (P1-4). It shapes the intent and ack protocol of P1-4/P1-5.
11. **Exploration-mode budgets:** combat mode removes real-time deadlines during fights, which reduces the CPU risks R5/R15 in combat. Should future performance targets measure combat mode as round-resolution latency instead of tick lateness?

## 6. Turn model options (for decision; none implemented)

| Option | How it works | CDDA reuse | Trade-off |
|---|---|---|---|
| **A. Shared game-second rounds on CDDA moves (recommended)** | Each round is one game turn. Every player gets `speed` moves (the existing per-turn grant). The host waits until every player has either spent their moves (by submitting actions) or explicitly ended the round, or until the timeout or auto-action applies. Then `monmove()` and the world phase run once, exactly as in vanilla `do_turn()`, and the next round starts. Actions costing more than the remaining moves create debt that later rounds pay off, so a player may sit out rounds, as in single-player. | **Maximal**: the AP economy, speed, JSON move costs, monster and NPC AI per turn, and the P1-1 cap and debt rules are all unchanged | Fast characters take more actions per round, as in vanilla. Rounds can be short (one second of game time), so long fights need many rounds; "end round" and auto-repeat (keep walking, keep aiming) matter for pace. |
| B. Initiative order, one action per player per turn | Fallout-style: players and creatures in an initiative order, each with an AP pool per turn | Low: needs a second AP system and new AI turn handling | Duplicates CDDA systems (principle 10) and changes balance. Not recommended. |
| C. Simultaneous intents per tick | All players submit for the next tick; resolve; repeat | Medium | Fine-grained but chatty; little benefit over A for turn-based play |

**Ordering inside a round (option A, open):**
- Player actions resolve in submission order, as they arrive at the host. This is the closest to real-time feel.
- An alternative is a fixed order (host, then players 2–4) or speed-based.
- Monsters and NPCs act after the players, as vanilla does after the avatar.

## 7. What must be audited or designed before any implementation (owner's list, mapped)

| Owner's item | Where it stands |
|---|---|
| Review the multiplayer architecture and current phase | §2. Current phase: P1-2 complete (awaiting approval); P1-3 not started; clock separation scheduled after P1-3 (`03`). |
| How Safe Mode can trigger a global transition | §3: extract a per-player, host-side threat predicate from `mon_info_update()`; combine with OR; decision §5 items 3 and 7 |
| Manual activation | §4 item 5 and §5 item 4: an intent like any other, handled by the host at the next turn boundary |
| Shared turn synchronisation for up to 4 players | §6 option A; timeout and auto-action §5 item 6 |
| World time during combat | §5 item 1; consistent with `04` §6 |
| Conflicts with CDDA turn processing | §4 items 8 and 10; option A reuses `do_turn()` rather than replacing it |
| Unresolved decisions | §5 |
