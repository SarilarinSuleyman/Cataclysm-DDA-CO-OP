# P1-6 follow-up: Windows playtest fixes, responsiveness, pacing, NPC plan, tileset

- **Branch:** `proto/p1-6-windows-package`.
- **Owner decisions (2026-11-29):**
  - fix the trap and remote-player-bump bugs;
  - scoped responsiveness work;
  - investigate pacing without changing it;
  - plan NPC sync as a P1-6 follow-up;
  - keep Combat Mode separate;
  - ship UltiCa in the Windows package.

## 1. Bugs fixed (regression tests fail without the fix)

| Bug | Cause | Fix | Test |
|---|---|---|---|
| `set trap tr_downspout_funnel … which already has a built-in trap` on connect and after some kills | The host's map sync read `map::tr_at()`, which also returns a terrain's built-in trap. The client then called `trap_set()` on that terrain. Every resend of such a chunk (a corpse or blood after a kill) repeated it. | The host sends only placed traps. The client never places a trap on terrain with a built-in one. | `coop_p16_builtin_terrain_traps_are_not_duplicated` |
| Host walking into a remote player opened the NPC menu (talk/swap/attack), blocking the host loop and freezing all clients | Remote players are `npc` objects, so `avatar_action::move()` treated them as NPCs | A blocked step: message, no time spent, no menu, no attack | `coop_p16_walking_into_a_remote_player_is_a_blocked_step` (without the fix: `uilist` assertion in test mode) |

## 2. Responsiveness

The host stays authoritative. There is no client-side prediction and no change to synchronization.

**Host: input between ticks**
- While a session is hosting, the clock scheduler waits in slices of the input-poll interval (16 ms). It slices both the wait for the next tick and the host's own keyboard wait.
- Between slices it calls a hook. The session receives client input, lets remote players that *already have moves* act, and sends results and changed states.
- No moves are granted early, so Action Time pacing is unchanged.
- The rate-limit refill and the flood counter stay once per tick.
- Without a session, nothing changes.
- Tests:
  - `coop_p16_client_input_is_handled_between_ticks`: a step is executed and answered with no tick; the next one waits for moves; polling does not refill the rate limit;
  - `coop_p16_scheduler_polls_between_ticks_only_while_hosting`: no polls without a hook; about 6 per tick with one.

**Client: held keys**
- `input_repeat_filter` drops an automatic repeat of a held key (same action and direction within 100 ms) while the previous input is still unanswered.
- Other directions, other actions and a deliberate press after a pause are always sent, and the host still keeps up to 4 of them, so quick distinct presses are not lost.
- Test: `coop_p16_held_key_repeats_do_not_pile_up`.

**Measured** (two real game processes on one Linux PC, keys sent through tmux):
- A single client step takes 74–85 ms from keypress to the client's own screen (61–124 ms before).
- Holding a key for 1.5 s gave steps at 72, 111, 708 and 1,629 ms: **one step after release**, the one already in flight. Before, up to 4 queued repeats kept walking at about one step per second.

**Unchanged:** the host's own avatar keeps vanilla keyboard buffering.

## 3. Game-time pacing (investigation only; nothing changed)

- **Current setting:** `COOP_REAL_HOURS_PER_DAY` = **24** (default; range 1–24; `options.cpp`).
  - P1-1's scheduler has **one** clock, and that option scales *everything*: movement, combat, needs, crafting, weather.
  - At 24 h a game turn lasts one real second; with T = 10 a tick lasts 100 ms.
- **Agreed target** (`02` §J, Q8/Q9; `03` "clock separation"):
  - one game day = **5 real hours** for **world time** (S_w = 4.8): needs, rot, weather, crafting and other long processes;
  - **physical actions keep real-time pace**: movement, attacks, weapon handling, reloading and creature combat reactions do **not** run 4.8× faster (Q7).
- **Why they differ:**
  - The target needs the approved **clock-separation** step (an action clock and a world clock), scheduled after P1-3 and before networking.
  - It was never started: P1-3 was redefined and the work went on to P1-4 to P1-6.
  - With the single P1-1 clock, setting 5 h/day would make movement and combat 4.8× faster, which Q7 rules out. So the default stayed at the 24 h baseline.
- **Effect on responsiveness:** none, under the agreed design.
  - At speed 100 a step costs about 100 moves, so walking is about one tile per real second and melee about one swing per second, both at 24 h and at the 5 h target.
  - The pacing setting therefore doesn't explain the sluggish feel. Latency and queued inputs did (§2). Real-time Action Time itself is the design.
  - Faster walking would be a new design decision (a separate action-pace factor), not a pacing fix.
- **Remaining work:** implement the clock separation as approved. Then switch the default to 5 h/day and offer 24 h as the alternative (Q9).

## 4. NPC synchronization: plan (P1-6 follow-up, not implemented)

**Today:** the host's state carries players and monsters only. The client removes every NPC that isn't a player.
- Result: NPCs are invisible on clients.
- The host still refuses moves into them, so the client sees "Something is in the way" with nothing shown.

**Plan**
1. **Protocol (v4):** an `npc_state` list in each recipient's state. It holds NPCs the recipient's character sees (same radius and sight rule as monsters, up to 64):
   - `character_id`, name, position, HP and HP max, dead;
   - attitude to that player (hostile / neutral / friendly / follower), from `npc::is_enemy()`, `is_player_ally()` and `get_attitude()`;
   - faction id;
   - appearance basics for the sprite (male/female, and later the top worn items for clothing overlays).

   Nothing private: no inventory, no dialogue state.
2. **Host:**
   - NPC AI keeps running only on the host;
   - snapshots are rebuilt and sent only on change, as for monsters;
   - an NPC disappears from a client's list when it goes out of sight or dies (a dead flag first, like monsters).
3. **Client:**
   - mirror each one as a real `npc` object, keyed by host character id (the existing player-mirror code, generalised);
   - set the mirror's name, attitude and faction so the UI colours and labels it correctly;
   - nothing simulated locally; strays removed as today.
4. **Movement and state:** only position, HP and attitude change per update, at the existing send-on-change cadence (no extra traffic when idle). Later candidates: wielded item and worn overlays for the sprite, and effects shown on look-around.
5. **Tests:**
   - an NPC is visible to every client that sees it, with correct position and HP after it moves or is hurt;
   - a hostile NPC is shown hostile;
   - a dead NPC is removed;
   - no duplicates after reconnect;
   - no private data;
   - a client walking into an NPC is still refused by the host;
   - performance measured.
6. **Separate later task:** talking, trading and other NPC menus from a client. They need the UI split (P1-3 blocker 4).

## 5. Combat Mode

- It stays a separate, already approved phase (`06`; plan "Combat-mode prototype").
- It is **not** vanilla Safe Mode. Safe Mode is a local guard for the host's own character that refuses moves and freezes nothing. Combat Mode is a shared, host-resolved, turn-based pacing for the whole session, triggered by every player's Safe Mode *threat conditions*.
- Safe Mode code was not changed.

## 6. Graphical tileset: UltiCa in the Windows package

**Game version:** this fork's upstream base is CleverRaven `5ade8a35` (2026-11-28 09:51 +0100).

**Tileset source:** `I-am-Erk/CDDA-Tilesets`, the repository upstream releases compose UltiCa from (`compose-tilesets.yml`, at that repository's `master` at release time).
- Pinned to **`eab55f0e2e4686345e1fbc4b1ce8f2bb1b459bed` (2026-11-25)**, the newest commit that predates the game base. It is also that repository's current head: nothing newer exists, so it is not "a later release".
- UltiCa itself last changed on 2026-10-30 (`b830f1db`).

**Composition:**
- The workflow composes it with *this* game version's `tools/gfx_tools/compose.py`, using the release flags (`--use-all --obsolete-fillers`). It adds `tileset.txt`, `fallback.png` and `layering.json` into `gfx/UltimateCataclysm`.
- `UltimateCataclysm` is the game's default `TILES` option, so both windows start with it, and it appears in Settings → Options → Graphics → "Choose tileset".
- `ASCIITileset` and `Larwick_Overmap` (overmap only) are not graphical tilesets.

**Licence:** CC BY-SA 3.0 (the tileset repository's `LICENSE.txt` and readme). The package ships:
- `gfx/UltimateCataclysm/LICENSE-CDDA-Tilesets.txt`;
- `CREDITS-UltiCa.txt` (source, commit, licence, authors, "sprites unchanged, only arranged").

**Check:** `tools/coop_client/windows/check_tileset.py` verifies:
- `tileset.txt` with NAME `UltimateCataclysm`;
- every sprite sheet present;
- every sprite index within the tileset's total;
- sprites for core content: terrain, walls, doors, furniture, items, creatures, and player and NPC characters.

It runs after composing (Linux) and on the finished package (Windows). The local composition passed: 21 sheets, 18,652 sprites, 12,190 ids with sprites, every core category present.

**Not verified automatically:** how it looks in the running game. No test renders a tileset, and the build machine can't drive the game to a map. Visual confirmation needs a Windows desktop (§7).

## 7. Verification status

See the final report for commit hashes, test runs and the CI run.

**Not verifiable here:**
- rendering of the tileset in the Windows game;
- two human players on Windows;
- a LAN between two PCs.
