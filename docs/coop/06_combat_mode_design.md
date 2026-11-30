# Combat mode: real-time exploration and shared turn-based combat

> **Superseded (2026-11-30, P1-6d).** The shared turn-based combat mode described here was implemented in P1-6c and then **removed** at the owner's request: it is not the final design. Play is real time everywhere (vanilla Safe Mode, melee, movement); only ranged aiming and shooting pauses the world for everyone, through the existing shared pause. See `P1-6d_ranged_pause.md`. This document is kept as a record of the earlier design.

- **Status:**
  - Design direction recorded 2026-11-29 (decision **Q11**).
  - The open questions of §5 were answered on 2026-11-29 (decision **Q12**, §8).
  - The implementation step is **scheduled but not started** (§8 item 10, `03`).
  - No source code changed.
  - §1–§7 are kept as written at Q11. Where they differ from §8–§10, **§8–§10 win**.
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

*Answered by Q12 (§8), items 1–11. Kept as the record of the questions.*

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

## 8. Decision Q12 (owner, 2026-11-29): answers to §5

1. **World time during combat:**
   - Each resolved round is **one action second**. At the default 5 h/day, **world time advances 4.8 s per resolved round** (1 s at 24 h/day).
   - Physical actions are never sped up; long-term systems get their world-time progression.
2. **Scope:**
   - Combat mode **always** includes **every** connected player, regardless of distance.
   - One shared combat state and one synchronised turn sequence.
   - **No** local combat timelines and no independently advancing player bubbles.
3. **Detection:**
   - **Each player's own Safe Mode settings** are used: detection distance, rules and ignore list.
   - The host evaluates the threat conditions **separately for every connected player**, authoritatively, for all player characters, not only its own avatar.
   - If any player's conditions trigger, the whole session enters combat.
   - One player's ignore list never prevents another player from detecting the same creature.
4. **Manual entry:**
   - Any player, any time, **no cooldown**.
   - Repeated transitions are prevented **by the shared state itself**: entering while already in combat changes nothing.
   - No world freeze; everything keeps processing through the shared turns.
5. **Exit:**
   - Automatic when **no player** has an active threat under the shared danger evaluation **and** the relevant Safe Mode reactivation conditions are satisfied.
   - Any player may request a manual exit, but one player's request never ends combat while another player is in danger.
   - **The host decides.**
6. **Inactive and disconnected players:**
   - No player can block the session indefinitely.
   - Connected but inactive players: a configurable submission timeout, then a safe automatic action.
   - Disconnected players: the host resolves their turn **without waiting**.
   - Players in long activities far from combat are **not** asked to submit every round; their activity continues automatically.
   - If locally threatened, the automatic behaviour prioritises safety (defend or hold position).
   - Timeout defaults and edge cases are proposed in §9.
7. **Shared danger evaluation:**
   - **One** underlying danger evaluation drives both automatic combat entry (Safe Mode) and the fast-forward stop on threats.
   - **Bleeding and other independent survival interruptions stay separate conditions**, not dependent on hostile detection.
8. **Turn model: option A approved** (§6).
   - The CDDA move-point and action system is kept.
   - One round is one game second: players get their normal moves and act until they are spent or they end their turn.
   - Monsters and NPCs keep per-turn processing.
   - No Fallout-style initiative or AP system, unless a future technical review shows that CDDA's system cannot meet the requirements.
9. **Vehicles:**
   - Drivers take part in the same shared combat mode.
   - Vehicle movement, collisions and crashes stay action time.
   - No separate vehicle timeline.
10. **Placement: approved.**
    - The clock separation comes first.
    - Then a shared combat-mode prototype with scripted players, before networking depends on the turn protocol.
    - It is a separate, reversible step with tests (`03`).
11. **Combat performance**, measured separately from the real-time exploration benchmarks, which stay as they are:
    - turn resolution time
    - total round processing cost
    - worst-case round resolution
    - time spent waiting for submissions
    - 1, 2 and 4 players
    - NPC-heavy and monster-heavy encounters
    - geographically separated players
    - memory overhead
12. **Remote players and long activities** (additional requirement):
    - Safe ongoing activities continue automatically while the shared turns progress.
    - If a threat appears near that player, the character responds through the normal shared turn system.

## 9. Submission timeouts, automatic actions and edge cases

*Status: §9.1–§9.3 approved by Q13 #1. The exit rules in §9.4 items 4–5 are replaced by Q13 #2 (§11). §9.4 items 6–7 are confirmed by Q13 #3–#4. The driving default in §9.2 is pending the audit in `07` §1. See §11.*

### 9.1 Who must submit in a round

| Player state at the start of a round | Must submit? | Wait | If nothing arrives |
|---|---|---|---|
| Has moves, no activity, not asleep | yes | the submission timeout | safe automatic action (§9.2) |
| In moves debt (an earlier action still running) | no | 0 | the round proceeds, as in vanilla |
| In a long activity and **not** locally threatened | no | 0 | **the activity continues** (Q9 world-time credit per round) |
| In a long activity and locally threatened | the activity is interrupted (CDDA distraction rules, made non-blocking), so yes | the submission timeout | safe automatic action |
| Asleep or unconscious | no | 0 | sleeps on; CDDA's existing wake-up rules apply; once awake, row 1 |
| Disconnected | no | **0** (Q12 #6) | safe automatic action, every round, until reconnect; Q3 grace period and rules otherwise unchanged |
| A menu is open | yes | the submission timeout | safe automatic action; the menu stays open and its choice is revalidated later (P1-3) |
| Ended their turn ("end round") | no | 0 | remaining moves are spent waiting (`pause()`) |

### 9.2 Safe automatic action (proposed)

- **Locally threatened** (that player's own danger evaluation is true): **hold position**.
  - Spend the round's moves waiting: no movement, no attack.
  - CDDA's passive defences (dodge, block) work as usual.
  - Bleeding and effects continue (action time).
  - The default is deliberately not "attack": an automatic attack could hit a neutral creature or an NPC and change faction relations without the player's consent.
- **Not threatened, activity running:** continue the activity.
- **Not threatened, idle:** wait (end the round).
- **Driving:** keep the current controls: same speed and steering, as vanilla does when the driver waits. ⚠ For decision: alternatively brake or stop.

### 9.3 Timeout defaults (proposed)

| Setting | Default | Range | Reason |
|---|---|---|---|
| Round submission timeout (active player) | **30 real seconds** | 5–300 s | time to think in a tactical fight; most rounds resolve as soon as the last player submits |
| After **2 consecutive** timeouts the player is marked **inactive**: timeout shortened to | **5 s** | 0–30 s | keeps an away-from-keyboard player from costing 30 s every round; any submission clears the mark |
| Disconnected | **0 s** | fixed | Q12 #6 |
| Host's own avatar | same as any player | — | the host is a player (Q12 #3: no avatar special case) |

### 9.4 Edge cases (proposed handling)

1. **Manual entry while already in combat:** no-op (Q12 #4).
2. **Manual exit request while any player is threatened:** rejected. The requester is told who is still in danger, without revealing information that player could not see.
3. **Threat flickers in and out:** the exit needs the reactivation condition (item 4), so combat does not end and restart every few rounds.
4. ⚠ **Reactivation condition vs defaults** (verified, `options.cpp`):
   - `AUTOSAFEMODE` is **off** by default; `AUTOSAFEMODETURNS` defaults to 50 (range 1–600).
   - Q12 #5 needs "the relevant Safe Mode reactivation conditions" for exit, but by default a player has **no** auto-reactivation, so the exit condition would never be met.
   - **Proposed:** for combat exit, use each player's `AUTOSAFEMODETURNS` (default 50 rounds) regardless of the `AUTOSAFEMODE` toggle. Exit when **every** player has had no active threat for their own number of rounds. The count is in **action** turns, not world time (`05` §2).
5. ⚠ **Manually entered combat without any hostile:**
   - The exit rule (no threat for N rounds) would end it automatically after 50 rounds, even while players are still stalking the neutral animal of the owner's example.
   - **Proposed:** a manually entered combat also stays active while any player has attacked or been attacked within the last N rounds, or until a manual exit request is granted.
6. ⚠ **A player with Safe Mode switched off** (`SAFE_MODE_OFF`):
   - Per Q12 #3 their own settings apply, so their threats **do not trigger** combat (others' still do).
   - They are still pulled in when someone else triggers it.
   - **Confirm** that this per-player opt-out is intended.
7. ⚠ **Driving:**
   - `SAFEMODEVEH` defaults to **false**, so a driving player's threats do not trigger combat by default (vanilla setting, applied per player under Q12 #3).
   - The driver still takes part when someone else triggers it (Q12 #9).
   - **Confirm** the default.
8. **Combat triggers during shared fast-forward:** fast-forward stops (the shared danger evaluation), consents reset (P1-6), and combat starts at the next turn boundary.
9. **Combat triggers mid-action** (a reload in moves debt): the transition happens at a turn boundary; debt and the banked-move cap carry over (P1-1 rules).
10. **A player joins during combat:** enters the combat state and gets moves from the next round.
11. **Disconnect mid-round:** that player's round is auto-resolved immediately. **Reconnect:** they resume in combat at the next round.
12. **Everyone inactive:**
    - Rounds advance at the inactive-timeout pace, so world time advances 4.8 s per round regardless of the real time spent.
    - The world never freezes, and the session never blocks.
13. **The player who entered manually disconnects:** combat continues until the exit conditions are met.
14. **A sleeping player near a threat:** CDDA's wake-up rules (noise, damage) decide. Asleep, the character is not asked for input.
15. **Host avatar:** subject to the same per-player evaluation, timeout and automatic action as everyone else.

### 9.5 Bleeding and survival interruptions (Q12 #7)

- The danger evaluation (hostile threats) and the **survival interruptions** (bleeding, other harmful action-paced effects, hunger or thirst crises, etc.) are **separate checks**.
- **Both** stop or refuse shared fast-forward.
- **Only the danger evaluation** starts combat mode.
- This replaces the earlier proposal in `05` §5 item 11, which put bleeding inside the danger predicate.
- The list of survival interruptions is still proposed (for example: active bleed, the existing CDDA activity-interruption causes).

## 10. Review against earlier decisions: what is kept, extended or superseded

| Earlier decision | What it guaranteed | Status under Q11/Q12 | Exact change |
|---|---|---|---|
| **Q1** (`02` §G): solo long activities at 1:1 world pace; "nobody else is forced to wait"; no personal activity multipliers | others' long activities never block or slow a player | **Partly superseded** | During combat mode, **every** player's pacing becomes the shared round pace, including players far away. Their activities **continue automatically** (Q12 #12), so nobody waits *on them*, but they no longer progress in real time: one resolved round credits 4.8 world seconds (Q12 #1), however long the round took. **Kept:** no personal multipliers; nobody is forced to wait for another player's activity in exploration mode. |
| **Q2:** unanimous consent for shared fast-forward; a solo player may fast-forward freely | — | **Kept**; fast-forward unavailable in combat mode | Shared fast-forward stops when combat starts (shared danger evaluation, Q12 #7). |
| **Q3:** a disconnect stops fast-forward and resets consent; the character stays simulated; configurable grace period; no teleport | — | **Kept; extended** | In combat mode the host auto-resolves the disconnected player's rounds with the safe automatic action, without waiting (Q12 #6). |
| **Q4** guardrail and P1-8: long-term independent player locations; the group-centred bubble only for prototypes | players can be far apart in separate active areas | **Kept for space; superseded for time** | Players may still be in separate areas, but **all areas advance on one timeline**, and combat anywhere puts every area into the shared round pace. There are no per-area or per-bubble time streams (Q11 principle 5, Q12 #2). P1-8 must assume this. |
| **Q7:** world time separate from action pace; player movement and combat "real time at a playable pace" | action pacing follows real time | **Kept in exploration mode; superseded in combat mode** | In combat mode, action pacing follows **resolved rounds**, not real time (Q12 #1/#8). The separation of action time and world time is unchanged: 1 round = 1 action second = `S_w` world seconds. |
| **Q8:** 5 h/day primary target, 24 h optional | — | **Kept** | `S_w` per round = 4.8 or 1. |
| **Q9:** 5 h default; long activities and sleep get world-time progress; fast-forward never speeds up action pacing; principles | — | **Kept; extended** | Activities continue through combat rounds with world-time credit per round (Q12 #12). |
| **Q10:** classification; #13 fast-forward world-only with sleep still dangerous | — | **Kept; refined** | The danger evaluation is shared by combat entry and the fast-forward stop. **Bleeding is a separate survival interruption** (Q12 #7), replacing the proposal in `05` §5 item 11. |
| Phase 0 §5 and `01`: no lockstep; lockstep incompatible with real time | no turn barrier | **Superseded in combat mode only** (recorded at Q11, `02` §K) | A host-side turn barrier with timeouts. Exploration stays real-time. |
| P1-6: one danger predicate for fast-forward | — | **Extended** | The same evaluation, now per player, also triggers combat. |
| P1-2: per-tick creature experiment (off) | — | **Kept off** | Option A needs per-turn creature processing (the P1-2 recommendation). |
| Safe Mode as a single-player, avatar-only prompt | — | **Superseded for co-op** | Per-player, host-evaluated conditions (Q12 #3). Blocking prompts become non-blocking notices (P1-3). |

## 11. Decision Q13 (owner, 2026-11-29)

1. **Timeouts and automatic actions: approved as proposed (§9.1–§9.3).**
   - Timeouts:
     - 30 s round submission timeout, configurable 5–300 s
     - **inactive** after 2 consecutive timeouts, then a 5 s window per round
     - any valid submission clears the inactive status at once
   - Automatic actions:
     - threatened players **hold position and wait**; CDDA dodge and block stay active
     - **no automatic attacks**
     - safe long activities continue automatically
     - disconnected players never block a round
   - **Requirement:** inactive-player handling must not create an infinite wait (§11.1).
2. **Exit rules: automatic and manual combat are distinguished.**
   - **Automatically started combat:**
     - every player must be free of relevant hostile threats
     - after the last threat disappears, wait **50 shared combat rounds**, then return to real time automatically
   - **Manually started combat:**
     - **never ends automatically** after 50 rounds; it stays until players request an exit
     - an exit request never ends combat while any player is threatened
     - the host decides
   - **The 50-round grace period is a separate session rule.** It does **not** depend on `AUTOSAFEMODE` or `AUTOSAFEMODETURNS`; the original Safe Mode settings keep their original purposes. *(Replaces the proposals in §9.4 items 4–5.)*
   - **Open (proposed):**
     - If a hostile threat appears **during** a manually started combat, the session stays manual: no automatic exit, even after that threat is gone, until players request an exit.
     - The 50-round grace period is configurable per session (proposed range 10–600 rounds, default 50).
3. **Individual Safe Mode settings: approved.**
   - The host evaluates each player's distance, rules and ignore list separately.
   - A player with Safe Mode disabled does not trigger combat themselves, but joins when another player triggers it.
   - One player's ignore list never suppresses another player's detection.
4. **Driving:** vanilla default kept. Safe Mode detection while driving (`SAFEMODEVEH`) stays **off by default**. The driver still joins combat triggered by others. No separate vehicle timeline.
5. **Driver timeout behaviour: not decided.** Audit and recommendation in `07` §1, for approval.
6. **Fast-forward interruptions:** a complete classification was requested. It is in `07` §2: emergencies vs notices vs ordinary long-term processes; not every negative effect.
7. **Remaining world-time audits:** done per item in `07` §3, `07a` and `07b`, for review before implementation. No broad global multiplier.

### 11.1 Why inactive handling cannot wait forever (design argument; to be tested in the prototype)

- **Bounded wait per round.** The host's round timer runs **on the host**, independent of client messages.
  - Each round waits at most the longest remaining window among the players who must submit: ≤ 300 s by the configured maximum, 5 s for inactive players, **0 s** for disconnected players and for players who do not need to submit (§9.1).
  - A menu, a dropped connection or silence cannot extend the window.
- **Termination.** Every round therefore resolves in bounded real time, and resolution always advances action time by exactly one action second. No state waits on a player without a timer.
- **The host's own avatar** follows the same rules. A host stepping away from the keyboard cannot block the session either.
- **Residual effect, not a block:**
  - A connected player who submits a valid action just before each timeout keeps the round at up to 30 s, indefinitely.
  - That is bounded per round, but can slow a session. No mitigation was requested; recorded as a known behaviour.
- **Related open point:** when **no** player needs to submit (everyone is in debt, asleep or in an activity), rounds resolve as fast as the host computes them, which is vanilla turn-based behaviour (e.g. a sleeping player).
  - Proposed: keep vanilla behaviour, so there is **no** real-time floor per round.
  - Alternative: a minimum round time, for example so remote clients render a consistent pace.

## 12. Decision Q14 (owner, 2026-11-29): combat-related items

1. **Driver timeout (approved in principle):**
   - Explicitly waiting drivers keep vanilla behaviour.
   - Drivers who time out in combat get a **controlled braking action**.
   - Disconnected drivers never leave vehicles moving uncontrollably.
   - **Cruise control must be fixed for players 2–4.**
   - **The 4 mph step is not final.** Measured in `07` §5: 4 mph per round is **insufficient**, slower than coasting. **Recommended for approval:** full controlled braking (cruise target 0) with a **low-traction exception** (thick ice or skidding: coast, do not brake, because braking there starts skids).
2. **Fast-forward** (shared with `04`):
   - A player's personal "ignore this distraction" setting never suppresses an emergency.
   - **After any emergency interruption, every player's consent resets**; everyone must consent again.
   - No blanket HP threshold. The interruption rules are rebuilt on vanilla critical-injury, health and wake-up rules (`07` §6).
3. **Manual combat (approved):**
   - A threat appearing during manually started combat leaves it **manual**.
   - Manual combat never ends automatically.
   - The 50-round grace period applies **only** to automatically started combat and is **configurable**. *(Resolves §11 item 2's open points.)*
4. **Round pacing (approved):**
   - A round resolves **immediately** once all required submissions and simulation processing are complete.
   - There is **no artificial minimum round duration**. The submission timeout is only a fallback for players who have not submitted; it never slows a round where everyone has finished. *(Resolves §11.1's open point: vanilla behaviour kept.)*

## 13. Decision Q15 (owner, 2026-11-29)

1. **Driver timeout: full braking, conditionally approved.**
   - When a driver's combat round is resolved automatically: full braking (cruise target 0).
   - On thick ice or while already skidding: **coast** instead of braking.
   - An explicit "wait" keeps vanilla behaviour.
   - **Not final vehicle behaviour.** The combat-mode prototype must test curves, obstacles, trailers, boats, damaged brakes, other slippery surfaces and several random seeds.
   - If testing shows unsafe behaviour, the automatic response is revised; full braking is not applied blindly.
   - Cruise control for players 2–4 remains **required**.
2. **Bleeding:** shared fast-forward stops when any player reaches the **first vanilla blood-loss stage** (`hypovolemia` stage 1: `blood` vitamin ≤ −5,000). A minor active bleed before that threshold does **not** interrupt. Bleeding is a fast-forward emergency only, never a combat-mode threat.
3. **Pain:** the vanilla **sleeper wake-up pain-spike threshold** is used (increase ≥ 3–5 with sleep traits, `character_health.cpp:290–305`), not the activity threshold. An increase of 2 alone does **not** stop shared fast-forward. The evaluation is per player; one player's vanilla UI interruption preferences never suppress a shared emergency.
4. **Mixed effects:** **approved.** Effects have a default clock, with a per-application override when the application has different timing semantics. No duplicate effect types just for clocks. The override mechanism is to be **documented and tested before implementation**.
5. **Monster injuries (12) and internal helpers (8):** stay **unresolved**. Their callers and actual gameplay behaviour are to be reviewed before clocks are assigned, not inferred from duration or name.
6. **Audit work authorised (read-only):**
   - first, manual review of the Magiclysm, MindOverMatter and Xedra Evolved mod effects, in that order
   - then EOCs, by purpose and behaviour
   - Status levels are preserved, unreviewed entries keep the provisional action default, and evidence and reasoning are recorded per entry. No code, data or mod changes; no implementation.
