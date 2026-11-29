Cataclysm: Dark Days Ahead - co-op multiplayer prototype (P1-6), Windows test package
====================================================================================

This is an experimental build. Use it only for testing. It is not a release.
Nothing needs to be installed: unzip the folder anywhere (e.g. C:\cdda-coop) and
use the .bat files in it.

Built and tested automatically on Windows Server 2022 (GitHub Actions). See
BUILD-INFO.txt for the commit and the tests that passed before this package
was published. Playing two game windows by hand was NOT part of the automatic
tests; that is what this package is for.


First start: the game builds its data cache (data\cache) once, so the first
load takes longer. If you used an earlier copy of this package that showed
many "Stale game data detected ... load_flexbuffer_if_not_stale" errors,
delete its data\cache folder (or use this new package): that earlier package
wrongly contained a cache made on the build machine.


Graphics: the package includes the UltiCa ("UltimateCataclysm") tileset in
gfx\UltimateCataclysm, the game's default tileset, so both windows start with
it. Other choices: Settings -> Options -> Graphics -> "Choose tileset".
UltiCa is CC BY-SA 3.0 (gfx\UltimateCataclysm\CREDITS-UltiCa.txt and
LICENSE-CDDA-Tilesets.txt).


1. Quick network check (1 minute, optional)
-------------------------------------------
Double-click Run-Network-Selftest.bat. It must end with "RESULT: all checks
passed". If not, send the text of that window.


2. Two game windows on this PC
------------------------------
a) Double-click Start-Host.bat.
   - In the game: New Game -> Play Now! (Default Scenario).
   - The message log (right side) shows:
       Co-op host listening on 127.0.0.1:7777
   (Start-Host.bat already switched on the needed debug option
    "[co-op prototype] Clock-driven scheduler" in userdata\host.)

b) Double-click Start-Client.bat.
   - In the game: New Game -> Play Now! (Default Scenario).
     This client game is only a scratch map; nothing is saved.
   - The message log shows:
       Connected to the co-op host as player 2
     and the view jumps to the host's world, next to the host's character.

c) Test:
   - Each window shows both characters.
   - Move the client with the normal keys (arrow keys / numpad / h j k l y u b n):
     the host window shows it move. Move the host: the client window shows it.
   - Client keys: '.' wait, 'o' / 'c' + direction open / close a door,
     'g' pick up, walking into a monster attacks it. 'x' look around.
   - Leave the client with 'S' (asks first). Loading a new game in the same
     client window rejoins as the same player.

Each window uses its own user folder (userdata\host, userdata\client).
Delete the userdata folder to start completely fresh.


3. Over a LAN (two PCs, optional)
---------------------------------
- Host PC: double-click Start-Host-LAN.bat. It lists this PC's IPv4 addresses.
  If Windows Firewall asks, allow access on PRIVATE networks.
- Other PC (unzip the same package there): open a command prompt in the
  folder and run
      Start-Client.bat 192.168.1.23:7777
  using the host's address.
- Network check without the game:
      host PC:   coop_net_selftest.exe host 0.0.0.0 7777
      other PC:  coop_net_selftest.exe client <host address> 7777


Known limitations of the prototype
----------------------------------
- Only these client actions: move/bump-attack, wait, doors, pick up. The client's
  inventory screen, overmap and stats show its local scratch character.
- Vehicles are not shown on the client.
- If the host shows a debug error popup, the session pauses until it is closed on
  the host (press I to ignore that error from then on).
- Saving on the host stores the remote player as an ordinary NPC; do not rely on
  saves while testing.
- The in-game client was first tested with the text-mode build on Linux; this
  graphical Windows build is its first graphical/Windows use. Please report
  anything odd (screenshots help).
