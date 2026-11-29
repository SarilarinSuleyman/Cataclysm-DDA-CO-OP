# P1-6: in-game multiplayer client

- **Branch:** `proto/p1-6-ingame-client`, from `proto/p1-5-astyle-fix` (`48b9937b`, which includes `2e02449b`). Local only.
- **Result:** two separate real CDDA game processes play together. The client runs the normal game UI and normal keybindings; the host stays authoritative.

## How to run

1. **Host:**
   - start the game with `CATA_COOP_HOST=7777`;
   - turn on Options → Debug → "[co-op prototype] Clock-driven scheduler";
   - load or start a game. The message log says "Co-op host listening on 127.0.0.1:7777". Use `CATA_COOP_BIND=0.0.0.0` for LAN.
2. **Client:**
   - start a second game process with `CATA_COOP_CONNECT=127.0.0.1:7777` (its own `--userdir` is easiest);
   - start any game with the same mods, for example "Play Now! (Default Scenario)";
   - on the first turn it connects ("Connected to the co-op host as player 2"), and its view jumps to the host's world.

## How it works

- **Host** (`coop_session`):
  - **Map:** clients that set `hello_want_map` get *map chunks*: 12×12 submaps around their character, radius 4 submaps, at the character's level and the one above (roofs drive indoor light).
  - **Chunk contents:** terrain, furniture, trap, strongest field and top item per tile, as int ids (matching on both sides because of the handshake's content hash).
  - **Change detection:** only chunks whose content changed are re-sent.
  - **State:** it now also carries player names and the recipient's per-body-part HP.
  - **Protocol:** version 3.
- **Client** (`src/coop_client.cpp`, run from `game::do_turn()` instead of the simulation):
  - **World:** writes chunks into the client's own `map`. Submaps with no host data are blanked (nothing at the character's level, open air above), so local mapgen never shows.
  - **Own avatar:** stands at the authoritative position, using `place_player_overmap()` for the first jump and `update_map()` for the following moves. It gets its HP per body part.
  - **Others:** other players are mirrored as real `npc` objects and visible monsters as real `monster` objects. Local strays are removed, and nothing is simulated: no monster AI, no needs, no time passing locally. The calendar follows the host.
  - **Drawing:** the vanilla UI: map, sidebar, monster list, messages, look-around (`x`), message log.
  - **Input:** vanilla keybindings (`get_default_mode_input_context()`).
    - Movement keys send `move`; walking into a monster attacks it and into a door opens it, both on the host.
    - `.` waits; `o`/`c` open/close a door; `g` picks up, all using vanilla direction prompts.
    - `S`/`Q` ask to leave.
    - Other actions say they are not available yet.
  - **Results** become normal game messages ("You hit the zombie for 5 damage.").
  - **Leaving and errors:** leaving, a refused connection or a lost host return to the main menu with a popup. Nothing is saved on the client. Loading a game again reconnects with the reconnect token: same slot, same character.

## Tests

- **Automated:** `tests/coop_client_test.cpp`, tag `[coop_p16]`:
  - protocol v3 round trip and validation;
  - the host sends the right number of chunks only to clients that ask;
  - tiles match the host map (625 tiles checked), including a wall, furniture and stacked items;
  - only changed chunks are re-sent, and none in an idle world;
  - names and body parts are sent.
- **All co-op tests:** 41 test cases pass on seeds 20261129, 7 and 99.
- **Full suite** (`--rng-seed 20261202`):
  - **First run:** three P1-5 tests failed as well as the 4 known upstream failures (`coop_p15_slow_character…`, `…fast_character…`, `…cannot_flood…`).
  - **Cause:** the P1-5 test characters came from a randomised NPC template, so their move costs depended on the RNG state left by earlier tests.
  - **Fix (`30c70830`):** the characters are reset to a deterministic state.
  - **Rerun:** only the 4 known upstream failures (`memorials`, `available_reloadables`, `monster_speed_description`, `achievements_tracker`). **No new failure.**
- **Real two-process test** (curses build, two `cataclysm` processes in tmux, same machine):
  1. The client connects as player 2, and its screen shows the host's world. Comparing the screens aligned by terrain, every compared tile matched (1,493–2,474 tiles per comparison, vehicles excluded); one capture matched 99.9%.
  2. The host's character appears on the client at exactly the position the host shows.
  3. Client movement with the normal keys (`j`, `b`, `h`, `l`, `k`, `.`): after each sequence both screens show both players at identical positions.
  4. Host movement: the client follows it.
  5. Monsters near the client are mirrored and listed in its sidebar (ducks and coots).
  6. Leave (`S`, then `Y`): back to the main menu, and the host keeps running. Loading a new game rejoins as player 2 at the same position.
  7. Killing the host: the client shows "The connection to the co-op host was lost." and returns to the menu. Starting a game with no host: "Could not connect …", then the menu. No crash.

## Remaining limitations

1. **Vehicles are not synced:** the host's helicopter wreck shows as plain terrain on the client. Also not synced: z-levels other than the character's and the one above, light sources beyond time of day, fields other than the strongest per tile, items other than the top one per tile, and non-player NPCs.
2. **Actions** are only those of P1-5: move or bump-attack, wait, doors, pickup. Not yet available:
   - stairs;
   - ranged attacks;
   - the inventory (`i` shows the client's scratch character, not the real one);
   - wield, wear, eat, crafting;
   - the overmap view (which shows the client's scratch world).
3. **The client's own character data** (inventory, skills, sidebar stats other than HP) is its local scratch character's, not the host-side character's. Only position and HP come from the host.
4. **Remote players are saved as ordinary NPCs when the host saves** (also on autosave). After a reload they run NPC AI and a rejoining client gets a new character (P1-4/P1-5 limitation).
5. **Setup:** environment variables and a scratch game on the client. There is no menu entry yet.
6. **Upstream debug popups on the host** (helicopter-crash mapgen, a duplicate basecamp on load) block its game loop until dismissed, which also stalls clients. They are not co-op errors.
7. **Not tested:** a person playing interactively (keys were sent by tmux), two machines on a LAN, the tiles (SDL) build, combat between a client and a monster in the real two-process setup (covered by the P1-5 automated tests).
