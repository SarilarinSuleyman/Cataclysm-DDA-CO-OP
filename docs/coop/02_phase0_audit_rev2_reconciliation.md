# Phase 0 Architecture Audit, Revision 2: reconciliation addendum

- **Status:** **APPROVED 2026-11-28.** Q1–Q6 are answered (see §G). Sections C, D and F are updated to match; the superseded wording is kept and marked.
- **Baseline:** `00_phase0_audit_v1_BASELINE.md`, an unchanged copy of the original audit (SHA-256 `a10d8a91…43d6ad`, identical to the uploaded file).
- **Rule for this document:** baseline findings, measurements and UNCONFIRMED markers stay valid unless a row below explicitly marks them **SUPERSEDED** or **AMENDED**, with the reason. Nothing in the baseline was edited.
- **New evidence:** `01_coop_reference_audit.md` (busterbogheart/Cataclysm-DDA-multi @ `3db5100`), plus the decisions you approved on 2026-11-28.
- **Repositories:**
  - Development fork: `SarilarinSuleyman/Cataclysm-DDA-CO-OP` at `5ade8a3`, the same commit the baseline audited.
  - Upstream remote: `CleverRaven/Cataclysm-DDA`, push URL set to `DISABLED`.

---

## A. Decisions now recorded (closes baseline §9 "Decisions needed")

| Baseline item | Decision |
|---|---|
| (a) Time-skip model, §4.3 | **Option (b) with stricter rules.** 1 real second = 1 game second. Moves/AP economy preserved. Shared fast-forward only on **explicit consent from all connected players**. Any danger to **any** player stops it immediately. One player's long activity never forces others to wait or fast-forward. |
| (b) v1 bubble leash | **Accepted for prototypes only.** It is **not** an accepted permanent limitation. Long-term requirement: independent player locations (different buildings, areas and towns). |
| (c) Co-op project URL | `busterbogheart/Cataclysm-DDA-multi`, now audited. |
| (d) Fork location | `SarilarinSuleyman/Cataclysm-DDA-CO-OP`. Never push upstream. |
| Additional | Standalone game, with no Steam or Epic Games Store requirement. EOS stays the preferred online infrastructure, used independently of the store. Do not remove vanilla content or mods to simplify multiplayer. |

## B. Section-by-section reconciliation

| Baseline § | Baseline statement | Rev 2 status | Reason / new text |
|---|---|---|---|
| §0 bullet 1 | "Existing CDDA Co-op implementation: not found" | **SUPERSEDED** | Found and audited (see `01_…`). The baseline's search simply missed it. The Miigon/Cataclysmulti note remains historically accurate. |
| §0 bullet 3 | No measurements yet | **Unchanged** | The co-op project's figures are CLAIMED, not ours: ~58 ms per state serialise; ~1.16 MB uncompressed per broadcast; ~317 ms client tile redraw blocking the loop; 1.58× AP drift under ack lag. Phase 1 must still measure everything itself. |
| §1 | Coupling table and structural facts | **Unchanged, corroborated** | The co-op project needed 616 hook lines in 57 upstream files to reach 2 players under lockstep. That is independent evidence for the "spine of the program" finding. |
| §1 "three inseparable systems" | Bubble, blocking UI in logic, time skips | **Unchanged, corroborated** | All three are exactly where the co-op project spends its complexity: leash at 68 tiles; `mp_ui_item_ref_guard` / `peer_modal_hold` / deferred item applies; lockstep fast-forward with lead window. |
| §2 | Convertible systems | **AMENDED (note)** | Add: running these systems on both host and client causes divergence (CLAIMED instance: corpse revival 33× versus ~3×). They must run **only on the host**. Clients render replicated results. |
| §3 Avatar singleton | Classify the 1,317 call sites | **Unchanged, strengthened** | The co-op project fixed the same problem one bug at a time (attitude, NPC push, melee view, messages, lighting, helpers). Their fixes become seed cases for the classification. |
| §3 Reality bubble | "v1: one shared bubble with a leash" | **AMENDED** | Prototypes only. Architecture must not hard-code "one map" in *new* code. See §D. |
| §4.1 | Keep AP economy, drive it with a clock | **Unchanged; reinforced** | Their AP debt rule (expensive actions go into debt afterwards, no pre-accumulation) and positive-balance clamp are directly relevant to per-tick move accrual. Adopt both as scheduler invariants and test them. |
| §4.3 | Time-skip options; recommended (b) | **RESOLVED → see §C** | |
| §4.4 | Headless authoritative simulation; host plays as loopback client | **Unchanged; strengthened** | The co-op project keeps the authoritative loop in the host's UI process. It needed io-thread heartbeats, re-entrant network pumping inside modals, item-reference guards (after two SIGSEGVs) and modal-hold packets. That cost is what §4.4 predicted. The memory cost of two game-data copies is still unmeasured. **Fallback added:** if two processes prove too heavy, use an in-process simulation thread with a strict message boundary. This is riskier because of `g->` globals and must be justified by measurement. |
| §5 Host authority | Host-authoritative, intents only, no lockstep | **Unchanged; boundary clarified** | Explicitly reject the co-op project's split authority (client-run world copy, client-reported hits, client-owned body/inventory). Clients may *predict* their own movement but never *decide* outcomes. |
| §5 Bubble v1 | "True independent bubbles not realistic for v1" | **AMENDED** | Still true for **v1**. Reworded: independent areas are a committed long-term requirement. Phase 1 adds a feasibility spike (P1-8) and an architectural guardrail list (§D). |
| §5 Leash ~60 tiles | | **Corroborated** | The co-op project uses 68 tiles with warnings at 50 and 57, centred on the **host**. Ours should centre on the **group**, so no single player owns the bubble. |
| §5 Content match | Hash build and mods at join | **Unchanged; strengthened** | The co-op project hit a host crash (CLAIMED) from a mod-only item id. Also enforce match for character *templates* brought into a world. |
| §6 EOS | Docs findings, UNCONFIRMED items | **Unchanged** | The co-op project has no EOS, NAT or relay work, so it gives no evidence either way. All UNCONFIRMED items stay open and move into P1-7 validation. |
| §7 8 players | Not claimed until tested | **SUPERSEDED by §I** | Target is now **4 players total**. Principle unchanged: no player count is claimed until tested. The co-op project is capped at 2 and has no load tests, so there is no evidence about 4 either. |
| §8 Risks | 1–10 | **AMENDED** | Risk 10 (missing reference) closed. New risks R11–R14 below. |
| §8 #9 Save | Not transactional | **Unchanged; added detail** | Key player characters by stable player id, not by name (the co-op project uses name). |
| §9 Order | Phase 1 list | **SUPERSEDED by `03_phase1_plan_rev2.md`** | Reordered after the co-op audit. See that file's rationale section. |

## C. Approved time model: implications

1. **Scheduler.** Wall-clock fixed timestep. Every creature accrues `speed / ticks_per_turn` moves per tick, and per-turn systems run once per game second (baseline §4.1).
2. **Fast-forward (FF) state machine on the host:**
   - Any player may *propose* FF. Every connected player must *explicitly accept*; there is no implicit "everyone is passive" rule like the co-op project's.
   - FF is cancelled by any player's input, a new player joining, a disconnect, or the danger predicate becoming true for **any** player.
   - The danger predicate is evaluated host-side, per player, using single-player's existing distraction and interruption rules plus a proximity check. The co-op project showed that each side evaluating its own distractions does not reach parity.
3. **Solo long activities run at 1:1.**
   - A solo player crafting for 2 game-hours takes 2 real hours unless all players agree to FF.
   - ~~This follows from the approved rules, but it is a gameplay consequence you have not explicitly ruled on. See unresolved question Q1.~~ **Confirmed by decision Q1 (§G):** this applies to sleep as well. Players may interrupt or leave a long activity wherever CDDA's activity mechanics allow. No personal activity speed multipliers.
3a. **Single connected player:** may fast-forward freely, without a consent step (decision Q2). The danger stop still applies.
3b. **Disconnect (decision Q3):**
   - Shared FF stops immediately, and all consent is reset.
   - Resuming FF needs unanimous approval from the players connected at that moment.
   - The disconnected character stays in the world and keeps being simulated by the host. It is not teleported to safety.
   - A configurable reconnection grace period applies.
4. **AP invariants to test:**
   - no move gain beyond speed per turn from latency
   - debt carries over
   - an action costing more than one turn of moves still completes at its single-player duration

## D. Architectural guardrails for future multiple active areas

These cost little now and keep independent locations possible later.

1. New multiplayer code never calls `get_map()` / `get_avatar()` directly. It goes through an explicit **area/context handle** (initially a single global area).
2. Each player record stores an **absolute position plus an area id**. Bubble-relative (`_bub_`) coordinates never cross the network or go into save files.
3. Per-player observer state is per player, never global: vision, map memory, messages, sounds heard, scent observed.
4. Simulation scheduling is expressed as "tick area A". v1 has exactly one area, but nothing assumes the area is centred on a specific player.
5. The danger and FF predicates are per player, then reduced across players. That stays correct when players are in different areas.
6. The save format tolerates players located far apart (absolute coordinates only).
7. Every Phase 1 prototype records whether it violated a guardrail and why.

## E. New and changed risks

- **R11 (new): divergent simulation.** Any system run on both host and client will drift. Mitigation: host-only simulation; clients are mirrors; state hashes (baseline §5) from Phase 1 onward.
- **R12 (new): solo long-activity pacing.** At 1:1, solo crafting, reading and sleeping can take real hours. This may hurt playability. It is a design question (Q1), not an engineering one.
- **R13 (new): multiple areas.** The long-term requirement conflicts with ~1,597 `get_map()` call sites. Mitigation: guardrails (§D) plus feasibility spike P1-8. Real cost is unknown until measured.
- **R14 (new): host-in-process modal coupling.** If the two-process plan fails on memory (§4.4 fallback), we inherit the co-op project's class of re-entrancy crashes.
- **R10 (baseline): missing reference project.** CLOSED.

## F. Questions raised for decision (all answered on 2026-11-28; see §G)

The original wording is kept below as the record of what was asked.

- **Q1. Solo long activities at 1:1.** Is it acceptable that a solo 2-hour craft or 8-hour sleep takes real hours unless everyone agrees to FF? Alternatives, each a design change I will not assume:
  - (i) accept 1:1
  - (ii) per-activity progress multipliers for the acting character only, with world time still 1:1
  - (iii) an "away/AFK" mode where a player's character is safe-parked
- **Q2. FF consent when only 1 player is connected.** Should a solo connected player be able to FF freely, as in single-player?
- **Q3. Disconnected players during FF.** Do their characters stay in the world (vulnerable), get removed, or block FF?
- **Q4. Bubble centre for prototypes.** Group centroid, as I recommend, or host-centred like the co-op project?
- **Q5. Reuse of co-op project code.** Are you comfortable adapting CC-BY-SA code from busterbogheart's fork with attribution, or should we reuse only ideas? Contacting its author is your call.
- **Q6. EOS account.** Who will create the Epic Developer Portal organisation, product and sandbox needed for P1-7, and on which account? I cannot do this.

## G. Decisions on Q1–Q6 (made by the project owner, 2026-11-28)

| Q | Decision | Effect on the plan |
|---|---|---|
| Q1: solo long activities *(partly superseded in combat mode by Q11/Q12; see §K and `06` §10)* | **Accept 1:1.** While other players are actively playing, a 2-hour craft takes 2 real hours and an 8-hour sleep takes 8, unless everyone agrees to fast-forward. One player's long activity never forces the rest of the world to wait or fast-forward. Players can interrupt or leave long activities and do other things, wherever CDDA's activity mechanics allow. **No personal activity speed multipliers for now.** | §C.3; P1-6 tests interrupting and resuming; R12 is accepted as a design property |
| Q2: single connected player | **Free FF without consent** when only one player is connected. | §C.3a; P1-6 state machine has a solo path |
| Q3: disconnect | The character **stays in the world and keeps being simulated** by the host. **No automatic teleport to safety.** **Configurable reconnection grace period.** Shared FF **stops immediately**. Consent **resets**, and resuming needs unanimous approval from the players connected at that moment. | §C.3b; P1-6 and P1-4 (session lifecycle) |
| Q4: bubble centre | **Group-centred** prototype bubble. Temporary; must not become a permanent architectural limit. *(Q11/Q12: separate areas allowed, but one shared timeline, with no per-area time streams; `06` §10.)* | P1-2; guardrails §D |
| Q5: co-op code reuse | Adapting useful code is **permitted**, provided its licence, attribution and copyright obligations are respected. Required notices are preserved and every reuse is documented. Licence compatibility is verified before any distribution. **The existing project is not the foundation of our game.** | New ground rule 8 in Phase 1: every reused fragment is logged in `docs/coop/THIRD_PARTY_REUSE.md` |
| Q6: EOS portal | The **owner creates** the Epic Developer Portal organisation and product. When P1-7 is ready, Claude guides the owner through it step by step. **No other prototype is blocked on this.** | P1-7 deferred; the others proceed |

**Approved execution rules (2026-11-28):**
- One prototype at a time, starting with P1-0. Stop and report after each one; explicit approval is needed before the next.
- P1-7 is deferred until the portal exists.
- P1-8 may be researched independently but must not silently expand implementation scope.
- Every prototype is isolated, feature-flagged off by default, and must not remove or regress CDDA content.
- Never push to CleverRaven.

## H. Configurable world-time scale (owner requirement, 2026-11-28)

The owner added a requirement when authorising P1-1. Full text and design are in `04_world_time_scale_and_p1-1_design.md`.

- **What it adds:**
  - One complete in-game day becomes configurable as **1–5 real hours**, so the world-time scale is S = 4.8–24 game seconds per real second. *(Superseded by §J, 2026-11-29: primary target 5 h, optional 24 h; 1–5 h range and 1 h/day withdrawn.)*
  - It applies consistently to every time-dependent system.
  - The host is authoritative, and one scale is shared by all players.
  - Input and network stay independent of S.
  - Shared fast-forward stays a separate layer on top.
- **What it amends:**
  - §A and §C: "1 real second = 1 game second" is now the **compatibility baseline** (S = 1), not the fixed rule.
  - **No default is chosen yet.** The default stays the baseline until the owner decides.
- **Open question for the owner (Q7):**
  - Scaling "creature actions" with S makes movement and combat S times faster in real time. At 1 h/day, a speed-100 character takes about 24 actions per real second.
  - Confirm this is intended, or say whether only the day/night and world clocks should scale. The second option needs a separate design. See `04` §1.3.
- **New risk R15** *(restated in §J)*: CPU budget per game turn is 1/S real seconds, which is 41.7 ms at 1 h/day. P1-0 single-player fixtures already exceed this occasionally (combined p99 about 30 ms, max 55 ms; npcs_20 max 72 ms). Multiplayer adds more per-player work. P1-1 and P1-2 measure overruns.

### H.1 Answer to Q7 (owner, 2026-11-28)

- The day length controls **world time** only. Player movement, combat and action pacing stay playable in real time.
- Long activities and passive time-dependent systems follow world time.
- Input, rendering and network are independent of the world-time scale. Shared fast-forward stays a separate layer.
- Recorded as an architectural requirement in `04` §4, together with how the scheduler accommodates it: two clock rates, the action-point model kept. Not implemented in P1-1.
- **Risk R15 is reduced:** the world-time scale no longer multiplies action-paced CPU load (AI, combat). The cost of advancing world-paced systems faster remains and must be measured.

## I. Player-count target changed to 4 (owner, 2026-11-28)

- **Maximum supported players: 4 in total, including the host.** This replaces the original 8-player target.
- **Performance testing targets 1, 2 and 4 players.** No 8-player configuration is planned or benchmarked.
- **Effect on the baseline audit** (`00`, kept unchanged as the historical record):
  - Its 8-player statements are superseded: the title, §0 "host CPU cost … with 8 characters", §7 "Supporting 8 players", risk 5 "Host performance at 8 players", and §9 step 6 "Profile with 8 characters".
  - Read them as "4 players total".
- **Effect on later documents:** `01`, `03`, `04` and the P1-1 report are updated to 4 players and to the 1/2/4 test matrix.
- **Effect on risks:**
  - R5 (host performance) and R15 (CPU budget at 1 h/day) shrink with half the players.
  - They still need measuring. P1-1 measured about 3 ms per game turn for one walking player in single-player; for 4 players this must be measured in P1-2, not extrapolated.
- **Effect on EOS (P1-7):** the lobby test uses 4 members.
- **Effect on multiple areas (P1-8):** with at most 4 players there are at most 4 independent player areas, so the area tests use 1, 2 and 4 areas.

## J. Time model refined: 5-hour day is the primary target (owner, 2026-11-29)

Full record and classification: `04_world_time_scale_and_p1-1_design.md` §6 (decision Q8).

- **Primary target:** one 24-hour in-game day = **5 real hours** (`S_w = 4.8`).
- **Optional:** 24 real hours (1:1) stays as a slower setting and benchmark baseline.
- **Withdrawn:** the 1–5 h range is no longer required, and 1 h/day is not a target. The 1 h/day measurements in P1-1 and P1-2 stay as historical experiments; those reports are unchanged.
- **Clocks stay separate (Q7):**
  - At 5 h/day, player movement, combat, attacks, weapon handling, reloading, input responsiveness and ordinary creature combat reactions do **not** run 4.8× faster.
  - World-paced systems (hunger, thirst, fatigue, item rot, weather, day/night, long-term injuries, diseases, crafting, construction) may.
- **Classification needed:** per-turn systems are not assumed to be world-paced. `04` §6.3 lists the systems that need a separate decision, in particular:
  - monster and NPC AI
  - combat effects
  - bleeding
  - stun
  - vehicle movement
  - timed events
- **Shared fast-forward:** unchanged (Q2 unanimous consent with the solo exception, Q3 disconnect rules). It stays a separate multiplier.
- **Risk R15 restated:**
  - The budget is no longer "one game turn per 1/S seconds".
  - Per real second, the host must run one action turn plus 4.8 world seconds of world-paced work, with 1, 2 and 4 players.
  - The P1-2 data at 5 h/day (no slips, worst turn about 203 ms of 1,000 ms) was measured with a provisional world-paced set. It must be re-measured after the classification.
- **Preserved:** every earlier decision (§A–§I, Q1–Q7): 4 players maximum, all content and mods kept, host-authoritative, independent player locations long term, code-reuse rules, EOS in P1-7.
- **Follow-up decision Q9 (owner, 2026-11-29; `04` §6.6):**
  - 5 h is the **default**; 24 h is the only alternative; no free 1–24 h range.
  - Crafting, construction, reading, butchery, disassembly, farming, mining and sleep get world-time progress (about 4.8× at 5 h/day).
  - Fast-forward speeds up world time and long-activity progress, **never** action pacing.
  - Classification principles are given. The full per-system table (`04` §6.3 B) is **proposed, awaiting review**.
  - The clock separation is scheduled after P1-3 and before networking.
- **Decision Q10 (owner, 2026-11-29; `04` §6.7):** classification decisions approved:
  - monster wandering and NPC travel, fire and scent: action time inside active map areas; world time off-bubble and for catch-up
  - first aid by procedure type
  - bleeding, stun, grabs, combat effects, stamina, recoil, aim and combat pain: action time
  - diseases and long-term healing: world time
  - body temperature, wetness, radiation, addiction and mutation: world time
  - player-controlled vehicles: action time; passive vehicle processes: world time
  - fuses and tactical countdowns: action time
  - combat spells, bionics and cooldowns: action time; power regeneration: world time
  - hordes: world time
  - fast-forward: world-time-only, with sleep still dangerous

  The item-level audit is `05_clock_classification_audit.md` (+ `05a`, `05b`). Everything not covered stays proposed.
- **New risk R16 (clock audit, `05` §2):**
  - Several action-paced mechanisms (grenade fuses, timed events, EOC delays, gas and smoke decay, effect ticks) use the **calendar** today, so they would silently speed up 4.8× without an action-clock time base.
  - `once_every()` and the effect tick checks break when world time advances in jumps.
  - Mitigation: the clock-separation step adds an action clock and the interval-based cadence check (`05` §3), with the 24 h/day setting as an exact regression baseline.

## K. Combat mode: real-time exploration and shared turn-based combat (owner, 2026-11-29, decision Q11)

Full record, review and open points: `06_combat_mode_design.md`.

- **Decision:**
  - The game runs in real time by default.
  - A Safe Mode threat (automatic) or any player (manual) switches **the whole session** into **one shared turn-based mode**.
  - That mode is host-authoritative, has no per-player timelines, and does **not** pause the world.
  - All players return to real time together.
  - Up to 4 players.
- **Kept:**
  - host authority with intents only
  - 4 players
  - all content and mods
  - Q7–Q10 action/world-time separation
  - fast-forward rules (not available in combat mode)
- **Amends:**
  - **Phase 0 §5 "no lockstep" and the `01` verdict that lockstep is incompatible with real time** now apply to **exploration mode only**. Combat mode adds a host-side **turn barrier** (all players submit, then the round resolves). Exploration stays real-time.
- **Conflicts flagged for confirmation** (`06` §4):
  - **Q1 "nobody else is forced to wait"** and the long-term **independent player locations** guarantee (Q4 guardrail, P1-8). Under Q11, a fight anywhere puts every player, however far away, on turn pacing.
  - **Q3 disconnect handling:** a disconnected character needs an automatic action each round so the barrier never blocks.
- **New risk R17:** combat triggering depends on per-player threat detection, but Safe Mode, monster info, scent and sound markers are avatar-only today (P1-2 report §8). The threat check must be made per player on the host before combat mode can be global.
- **Effect on R5/R15 (host CPU):** while combat mode is active there are no real-time deadlines, so heavy fights cost round-resolution latency instead of tick overruns. The real-time budget still applies in exploration mode.
- **Decision Q12 (owner, 2026-11-29; `06` §8):** answers to the combat-mode questions:
  - **Time:** 1 resolved round = 1 action second = 4.8 world seconds at 5 h/day.
  - **Scope:** combat is always global, for every connected player regardless of distance.
  - **Detection:** each player's own Safe Mode settings, evaluated by the host for every player character.
  - **Entry:** manual by any player, no cooldown.
  - **Exit:** automatic when no player is threatened and the reactivation conditions are met; manual requests are decided by the host and never override another player's danger.
  - **Inactive and disconnected players:** a timeout and a safe automatic action for inactive players; no waiting for disconnected players; remote long activities continue automatically.
  - **Shared danger evaluation** for combat entry and the fast-forward stop, with **bleeding kept as a separate survival interruption**.
  - **Turn model:** option A (CDDA moves, 1 game second per round).
  - **Vehicles:** drivers take part in the same combat state.
  - **Placement:** after the clock separation, before networking.
  - **Combat performance:** measured separately from exploration.
- **Superseded or extended by Q11/Q12** (full table: `06` §10):
  - **Q1:** partly superseded. During combat every player moves at the shared round pace; remote activities continue automatically with world-time credit per round.
  - **Q3:** extended, with auto-resolved rounds for disconnected players.
  - **Q4 / independent locations:** kept for space, superseded for time. There are no per-area time streams.
  - **Q7:** kept in exploration; in combat, action pacing follows resolved rounds.
  - **Q10 #13:** refined. Bleeding is no longer part of the danger predicate.
  - **Kept:** Q2, Q8, Q9.
- **Decision Q13 (owner, 2026-11-29; `06` §11, `07`):**
  - Timeouts and automatic actions are approved: 30 s (5–300), inactive after 2 timeouts, then 5 s; hold position, no automatic attacks; activities continue.
  - Exit rules distinguish automatic combat (50-round grace after the last threat, a separate session rule not tied to `AUTOSAFEMODE`) from manual combat (no automatic exit; a request is refused while anyone is threatened; the host decides).
  - Individual Safe Mode settings are confirmed, and `SAFEMODEVEH` stays off by default.
  - The driver timeout is pending the audit (`07` §1).
  - The fast-forward interruption classification and the remaining world-time audits are delivered in `07`/`07a`/`07b` for review.
- **New finding (`07` §1.1):** vanilla cruise control works only for the avatar (`player_is_driving_this_veh` checks `get_player_character()`). Vehicles driven by players 2–4 coast to a stop. This is a co-op correctness issue, added to the combat-mode prototype's open items.
- **Decision Q14 (owner, 2026-11-29; `06` §12, `04` §6.10, `07` §5–§8):**
  - **Driver timeout:** controlled braking in principle; cruise control for players 2–4 is required. The 4 mph step was measured as **insufficient**; full braking with a low-traction exception awaits approval.
  - **Fast-forward:** emergencies ignore personal settings; all consents reset; rules on a vanilla basis (no blanket HP threshold).
  - **Fire catch-up:** burn-out only by world time (a documented departure from vanilla).
  - **Clouds:** action, with unloaded decay by action time.
  - **Effects:** initial classification for venom, drugs, painkillers and healing; dual-use effects inspected (per-application clock recommended).
  - **NPC social timers:** world.
  - **Mods and EOCs:** reviewed individually by purpose; unreviewed entries are provisionally action and clearly marked.
  - **Short tactical devices:** action.
  - **Manual combat:** stays manual and never auto-exits; the grace period is configurable.
  - **Rounds:** resolve immediately, with no minimum duration.
- **Findings (`07` §5–§6):**
  - Braking on thick ice starts skids (vanilla `thrust()`).
  - Vanilla bleeding never wakes or interrupts (it drains blood volume, not HP), so the bleed stop is a co-op addition.
  - Vanilla distraction toggles are global UI settings, and the pain distraction is avatar-only.
- **Decision Q15 (owner, 2026-11-29; `06` §13, `04` §6.11):**
  - Full braking for automatically resolved driver rounds, with a coast exception on thick ice or while skidding, **conditionally approved** pending prototype tests.
  - Fast-forward stops at the first vanilla blood-loss stage and at the vanilla sleeper pain-spike threshold.
  - The per-application effect clock is approved, to be documented and tested.
  - Monster injuries and internal helpers stay unresolved.
  - The manual mod-effect and EOC audits are authorised (read-only).
- **Q15 audit results (`07` §9, `07c`, `07d`):**
  - 967 mod effect types (Magiclysm, MindOverMatter, Xedra Evolved) and all EOCs were reviewed by hand by purpose.
  - New owner decisions are needed (`07c`, `07d` flags):
    - the upkeep clock rule for maintained powers
    - Xedra time-manipulation powers
    - Sky Island expedition timers
    - long light sources
    - asymmetric player and monster debuffs
    - encounter pacing
    - regeneration traits that stop bleeding
- **Remaining-items review (`07e`):**
  - Clock audit: every effect, field, EOC and countdown row is now reviewed by hand (totals in `07` §10).
  - New owner flags (`07e` §8): encounter pacing in the portal-storm dungeon, time-manipulation fields, long monster injuries, long tactical buffs, day-scale rewards, teleglow, lingering weapon residue.
  - Multiplayer compatibility risks with evidence (`07e` §6): global expedition state (Sky Island), avatar-only code paths (core teleglow, fake cold and flu, amigara; `avatar_moves` EOCs in several mods), per-player dimensions, weather fields placed around one player.
- **Multiplayer compatibility audit (`08`):** extends Phase 0 risk 9 (identity) and the avatar call-site classification with concrete evidence:
  - `game::travel_to_dimension()` switches the whole game's dimension and refuses non-avatars;
  - PREVENT_DEATH and AVATAR_DEATH run only for the avatar;
  - content messages and queries for players 2–4 are dropped or defaulted;
  - missions and NPC opinion are single-player.
  Per-mod ratings and first-release priorities await owner review.
