# P1-6d: Combat Mode removed; ranged aiming as a shared pause; two client fixes

- **Branch:** `proto/p1-6c-pause-combat`, on top of `5e500dc4`. Not pushed.
- **Scope:** the owner's request of 2026-11-30:
  1. remove the shared turn-based Combat Mode;
  2. make ranged aiming and shooting use the existing shared pause;
  3. fix the client error "failed to generate a submap at (262,196,-10)";
  4. fix corpses that look gibbed on the client while the host shows a normal corpse.
- **Kept unchanged:**
  - character appearance sync;
  - player positions;
  - weather;
  - cross-player combat log and deaths;
  - ground items;
  - the P1-6 shared pause, epoch and "paused" answers;
  - the action-cost model;
  - the world-time scale (5 h/day design, `04`).
- **Not started:** P1-7.

---

## 1. What was removed

The shared turn-based Combat Mode of P1-6c (`06_combat_mode_design.md`, `P1-6c_pause_and_combat.md`) is gone, and there is no persistent "combat" state anywhere.

| Removed | Where it was |
|---|---|
| Combat pace, rounds, round timeouts (30 s / 5 s), "waiting for" lists, the 50-round exit countdown, manual combat requests | `coop_mode`, `coop_clock` (`combat_round`), `coop_players` (round helpers) |
| Session threat detection from Safe Mode (per-player proximity and ignore lists) and the `settings` message | `coop_mode`, `coop_session`, `coop_client`, `coop_net` |
| The `coop_combat` key (`` ` ``) and `ACTION_COOP_COMBAT` | `action.h/.cpp`, `data/raw/keybindings.json`, `game.cpp`, `handle_action.cpp` |
| `COOP_COMBAT_*` options | `options.cpp` |
| Co-op guards that suppressed vanilla Safe Mode (the "stopped" state, the auto-peek look-around, the ignore branch) | `game.cpp` (`mon_info_update`), `avatar_action.cpp`, `handle_action.cpp` |
| Safe Mode rule export and import for the settings message | `safemode_ui.h/.cpp` |
| The `COMBAT MODE` / round indicator | `game.cpp` |

All of the files in the table except `coop_mode`, `coop_clock`, `coop_session`, `coop_client`, `coop_net` and `game.cpp` are back to exactly their `32bd5490` content.

Normal play is vanilla CDDA in real time: movement, exploration, melee, Safe Mode, and world simulation.

---

## 2. Ranged aiming pauses the world for everyone

### 2.1 Host player

When the host aims (the vanilla `f` targeting screen, or any other screen), the game waits inside that screen. This is the P1-6 shared pause, unchanged:

- after 250 ms without returning to the game, the session pauses the world;
- every client is told;
- inputs that arrive are answered "paused" and discarded;
- when the host fires or cancels, the game continues and everyone resumes.

### 2.2 Remote player

A remote player's character lives on the host, so the client asks the host to pause.

1. The client presses `f` (`ACTION_FIRE`) and sends `aim_begin`.
2. The host checks that the character is alive, that nobody else already holds a pause, and that a gun is wielded. It then enters the shared pause with **reason `aiming`** and **holder** = that player's slot, and answers `aiming`.
3. The client waits for that answer (up to 5 s, still receiving the host's messages), then opens the normal look-around cursor to pick a target.
4. The client sends one of:
   - `fire` with the target offset (`tx`, `ty`). The host validates the gun, ammo, range and visibility, then runs the vanilla `Character::fire_gun` with the gun's current mode. It answers `fired` (detail = shots), or the reason it refused (`no_gun`, `no_ammo`, `out_of_range`, `not_visible`). The pause ends either way.
   - `aim_end` if the player cancelled. The pause ends.

While the aiming pause holds:

- **The scheduler holds** at the start of each tick (`coop_clock::wait_while_held_pause`). No world time passes, nothing moves, and the clock is re-anchored on resume, so there is no catch-up.
- **The host's own screen** shows `GAME PAUSED - P2 is aiming` and keeps the network running. The host may press **Esc** and confirm to end the pause for everyone (in case a client stalls).
- **Every other player's input** is answered "paused" and never executed.
- **The aiming player's own `fire` / `aim_end`** are the only inputs accepted.
- **Others cannot take over:** a second `aim_begin` is answered "paused" (or `pause_busy` if it raced the first).
- **A `fire` / `aim_end` outside a held aim** is refused (`not_aiming`). Every shot needs its own aim, and so its own pause.
- **The aiming player disconnecting** ends the pause.
- **The host opening a screen during the aim** keeps the aiming pause, and messages are held until the host's game continues. Returning from the screen does not end the aim.

### 2.3 Indicator

`game::draw_coop_indicator()` draws white on red at the **top left of the map view** while the world is paused:

- `GAME PAUSED` for a host screen;
- `GAME PAUSED - P<n> is aiming` while player n aims.

Clients draw the same text from the state they receive. The old `COMBAT MODE` text is gone.

### 2.4 Protocol (version 6)

- `state`: the combat fields are removed. It now carries:
  - `paused`, `pause_reason` (0 none, 1 host screen, 2 aiming), `pause_holder` (slot) and `epoch`;
  - the weather fields, as before.
- `input`: new actions `aim_begin` (6), `aim_end` (7) and `fire` (8). The target offset (`tx`, `ty`, int16) follows the action byte.
- New result reasons:

  | Value | Reason |
  |---|---|
  | 24 | `world_paused` |
  | 25 | `old_epoch` |
  | 26 | `aiming` |
  | 27 | `fired` |
  | 28 | `no_gun` |
  | 29 | `no_ammo` |
  | 30 | `out_of_range` |
  | 31 | `pause_busy` |
  | 32 | `not_aiming` |

- The `settings` message is removed.

Clients and hosts must be the same build: the handshake already checks this.

### 2.5 Known limits (need real multiplayer testing)

- **Simplified client targeting.** The client's cursor is the look-around view, not the full vanilla targeting UI:
  - no aim levels or fire-mode switch;
  - one shot (or one burst of the current mode) per aim;
  - the hit chance is the host's.
- **The host's vanilla Safe Mode can pause everyone.** The host's Safe Mode is now vanilla, so its blocking prompts ("Monster spotted — really move?", the auto-peek look-around) are host screens, and like any host screen they pause everyone after 250 ms. That is the existing shared-pause rule. If it proves disruptive, the host can turn Safe Mode off; a co-op guard could be added back on request.
- **A slow network slows the shot.** The client's 5 s wait for `aiming` is a plain timeout; on a very slow link the client may give up while the host has already paused. The host then still holds the pause, which the client ends with its next `f`/Esc, a disconnect, or the host's Esc.

---

## 3. Client error "failed to generate a submap at (262,196,-10)"

**Root cause.** Since `bcb70c33` the client never runs map generation. `map::generate` returns early on a client and files blank submaps instead.

- The early return called `saven()` **before** `set_abs_sub( p_sm_base )`.
- `saven()` files each submap under the map's *current* origin, so the blank submaps were stored under the temporary map's stale origin.
- `loadn()` then still found nothing at the position it had asked for, and reported the error. It showed at z = −10 because that is the first level it looks up.

**Origin.** It was introduced by `bcb70c33` (client mapgen skip) and is present in `5e500dc`. `5e500dc` itself did not touch it, and it is unrelated to the pause or network code.

**Fix.** `src/mapgen.cpp`: the client path sets the origin first, exactly as the vanilla path does before saving. The vanilla path is unchanged.

**Test.** `coop_p16d_client_map_loading_files_submaps_at_the_right_place`:

- loads far-away maps as a client;
- requires no debug message;
- requires a submap at every z-level where `loadn` looks.

The test fails without the fix.

---

## 4. Corpse shown gibbed on the client

**Root cause.** Map chunks sent only the item **type** of the top item on each tile.

- The client rebuilt a corpse as a plain `corpse` item with no monster type.
- Tilesets draw `corpse_<monster>` (UltiCa: `corpse_mon_zombie`) and fall back to the generic `corpse` sprite, which is a gore pile. That looks like a gibbed body.
- The host's real corpse had its monster type, so it drew normally.

It was **not** a second death roll on the client: the client never processes deaths, and a mirrored monster is removed when the host's state no longer lists it.

**Fix.** The host stays authoritative and nothing about how monsters die changed:

- The host sends a corpse as `corpse|<monster id>` (`src/coop_session.cpp`, `sync_map`).
- The client rebuilds it with `item::make_corpse( <monster> )` (`src/coop_client.cpp`, `write_chunk`).

Real gibbing (no corpse, gibs or a pulped corpse on the host) is sent as whatever items the host has.

**Test.** `coop_p16d_corpse_is_sent_with_its_monster`: the chunk carries `corpse|mon_zombie`, and the client's written item is a corpse whose monster is `mon_zombie`.

---

## 5. Tests

`tests/coop_combat_test.cpp` was renamed to `tests/coop_pause_test.cpp`.

**Removed:** the Combat Mode tests (threat start, Safe Mode settings, distances and ignore lists, rounds, timeouts, exit countdown, manual combat, round lockout). They test a feature that no longer exists.

**Kept:** all other tests, with assertions unchanged:

- the shared pause (1, 2, 4 players);
- old-epoch inputs;
- client clock;
- place, weather and appearance;
- attack and death messages;
- ground-item pickup;
- host death;
- direct kill with death-prevention hooks.

The pause indicator text is now `GAME PAUSED`. The Combat Mode half of the old-inputs test was removed with the mode.

**New**, all tagged `[coop_p16c][coop_p16d]` so the Windows CI tag list still runs them:

| Test | Covers |
|---|---|
| `coop_p16d_threats_never_pause_or_slow_the_world` | Zombies near players change nothing: real-time turns, no pause, moves execute at once. |
| `coop_p16d_aiming_pauses_the_world_for_everyone` (2 and 4 players) | `aim_begin` pauses everyone with reason and holder; indicator on host and client; 10 s held with no world time, no movement; others' inputs answered "paused"; cancel resumes everyone with no catch-up. |
| `coop_p16d_firing_shoots_on_the_host_and_resumes` | The shot is executed by the host (ammo used, `fired`); the pause ends; a shot without a new aim is refused. |
| `coop_p16d_aiming_refusals_and_disconnect` | No gun; another player cannot take over, cancel or fire; out of range; the holder disconnecting resumes; a host screen during an aim keeps the aim pause. |
| `coop_p16d_client_map_loading_files_submaps_at_the_right_place` | §3 |
| `coop_p16d_corpse_is_sent_with_its_monster` | §4 |

**Updated fixtures:** the gameplay and net fixtures no longer set Safe Mode settings. The state byte-offset test accounts for the 7-byte pause fields.
