# P1-6: native Windows networking

- **Branch:** `proto/p1-6-windows-networking`, from `proto/p1-6-ingame-client` (`0eba5096`). Local only.
- **Goal:** the P1-6 host and in-game client run on native Windows (no WSL), on one computer or over a LAN.
- **Status:**
  - the Winsock backend is implemented and compiles for Windows with the game's warnings-as-errors flags;
  - the Windows build of the transport self-test links;
  - **nothing has run on Windows yet.** See "Verification" below.

## What changed

- **`src/coop_net.cpp`:** one TCP implementation for both platforms behind a small socket layer. The protocol, the `transport` interface (and so a future EOS backend) and the host-authoritative design are unchanged.

  | | Windows (Winsock 2) | POSIX |
  |---|---|---|
  | Startup and cleanup | `WSAStartup(2.2)` / `WSACleanup`, reference-counted: each transport holds a reference for its lifetime; thread-safe | — |
  | Socket type, errors | `SOCKET`, `INVALID_SOCKET`, `WSAGetLastError()` | `int`, `-1`, `errno` |
  | Non-blocking mode | `ioctlsocket(FIONBIO)` | `fcntl(O_NONBLOCK)` |
  | "Try again" | `WSAEWOULDBLOCK` / `WSAEINTR` | `EAGAIN` / `EWOULDBLOCK` / `EINTR` |
  | Close | `closesocket` | `close` |
  | Dead peer on send | no signal on Windows | `MSG_NOSIGNAL` (or `SO_NOSIGPIPE`) |
  | Listening port | `SO_EXCLUSIVEADDRUSE` (Windows `SO_REUSEADDR` would let another process take the port) | `SO_REUSEADDR` |

  New on both platforms:
  - **Connect time limit:** non-blocking connect with a 5 s limit (`select`), so a wrong LAN address no longer freezes the game.
  - **Host names:** resolved with `getaddrinfo`, so `CATA_COOP_CONNECT=localhost:7777` and LAN host names work.
  - **Bigger reads and writes:** `send`/`recv` sizes fit Winsock's `int` sizes; partial writes and reads are handled as before.
- **Build:** `ws2_32` is linked on Windows:
  - Makefile (MinGW/MSYS2): `-lws2_32`;
  - CMake: `ws2_32.lib` for both targets;
  - MSVC projects: `#pragma comment(lib, "Ws2_32.lib")` in `coop_net.cpp`.

  The new source files are already picked up by every build's source globbing.
- **Tests:**
  - the real-TCP tests (`coop_p14_real_tcp_connection_four_players`, `coop_p15_tcp_gameplay_round_trip`) now also run on Windows;
  - only the `fork()` test stays POSIX-only.
- **`tools/coop_client/coop_net_selftest.cpp`:** a stand-alone transport test that links only `coop_net.cpp`. It covers:
  - listening and exclusive port use;
  - connecting by IP and by name;
  - 200 small frames each way, in order;
  - 20 frames of 64 KiB (partial writes);
  - the oversized-frame refusal;
  - disconnect detection both ways;
  - fast failure with no listener or a bad name.

  It also has `host`/`client` modes for a two-computer LAN check.

## Verification (2026-11-29, Linux container)

| Check | Result |
|---|---|
| Linux build (game and tests) with the new socket layer | builds; `make astyle-check` passes |
| Co-op tests on Linux, seeds 20261129 and 7 | **41/41 pass** |
| `coop_net_selftest` on Linux | **18/18 checks pass** |
| `coop_net.cpp`, `coop_session.cpp`, `coop_client.cpp`, `coop_players.cpp`, `coop_clock.cpp` and the 4 co-op test files, compiled with MinGW-w64 GCC 13 and the game's warnings-as-errors flags | **compile cleanly** |
| `coop_net_selftest.exe` (MinGW-w64, static) | **links** (PE32+ x86-64) |
| Running Windows binaries here | **not possible:** Wine 9.0 crashes at startup in this VM before loading any program |
| Full Windows game/test binaries | **not built here:** the Windows curses/tiles build needs Windows ncurses or SDL (MSYS2/vcpkg), and those hosts are blocked by this environment's network policy. The failures were in upstream build setup (`snmalloc` needs `-mcx16`, `curses.h`), not in co-op code. |
| Two Windows game processes; LAN | **not done:** needs a Windows computer |

**So native Windows support is implemented but not yet proven.** These Linux and cross-compile results are not a substitute for running on Windows.

## Testing on Windows (next step)

1. **Build** with the usual Windows setup:
   - MSVC: open `msvc-full-features/Cataclysm-vcpkg-static.sln`, build the game and `Cataclysm-test`;
   - or MSYS2/MinGW64: `make -j8 RELEASE=1 TILES=1 SOUND=0 MSYS2=1`, then `make RELEASE=1 TILES=1 SOUND=0 MSYS2=1 tests`.
2. **Transport self-test,** quickest first check. From the repository root in an MSYS2 MinGW shell:
   ```bash
   g++ -std=c++17 -O2 -Isrc tools/coop_client/coop_net_selftest.cpp src/coop_net.cpp -lws2_32 -o coop_net_selftest.exe
   ```
   ```bash
   ./coop_net_selftest.exe
   ```
   It should print `ALL PASSED`.
3. **Co-op tests:**
   ```bash
   ./cata_test.exe "[coop_p16],[coop_p15],[coop_p14],[coop_p13],[coop_players],[coop_clock]"
   ```
4. **Two processes on one PC** (PowerShell; use separate user folders):
   ```powershell
   $env:CATA_COOP_HOST="7777"; .\cataclysm-tiles.exe --userdir coop_host\
   ```
   In the game, turn on Options → Debug → "[co-op prototype] Clock-driven scheduler", then start or load a game. Then, in a second window:
   ```powershell
   $env:CATA_COOP_CONNECT="127.0.0.1:7777"; .\cataclysm-tiles.exe --userdir coop_client\
   ```
   Start any game; the log shows "Connected to the co-op host as player 2".
5. **LAN:**
   - on the host, set `$env:CATA_COOP_BIND="0.0.0.0"` as well;
   - allow `cataclysm-tiles.exe` through Windows Defender Firewall when asked (private networks);
   - on the other PC, set `CATA_COOP_CONNECT=<host IP>:7777`.
   - To check the connection without the game:
     ```powershell
     .\coop_net_selftest.exe host 0.0.0.0 7777
     ```
     on the host, and on the other PC:
     ```powershell
     .\coop_net_selftest.exe client <host IP> 7777
     ```

## Limitations

- IPv4 only.
- The P1-5 terminal text client (`tools/coop_client/coop_text_client.cpp`) still uses POSIX terminal calls and does not build on Windows. It is not needed: the in-game client replaces it.
- The tiles (SDL) build of the in-game client has not been tried on any platform yet; P1-6 was tested with the curses build.
