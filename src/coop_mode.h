#pragma once
#ifndef CATA_SRC_COOP_MODE_H
#define CATA_SRC_COOP_MODE_H

// Co-op: the session's SHARED PAUSE. See docs/coop/P1-6d_ranged_pause.md.
//
// The world is stopped for everyone while
//   - the host's game is inside a blocking screen (a menu, a query, the
//     host's own aiming screen) for longer than the scheduler's pause
//     threshold, or
//   - a remote player is aiming a ranged weapon (they asked the host to pause
//     the world; the pause ends when they fire, cancel or disconnect, or when
//     the host ends it).
// While paused nothing is simulated, world time does not advance, and every
// input that arrives is answered "paused" and discarded (except the aiming
// player's own shot or cancel).
//
// There is no combat mode: normal play, including melee and Safe Mode, is
// vanilla CDDA in real time. (The earlier shared turn-based combat mode of
// P1-6c was removed; docs/coop/06_combat_mode_design.md records it.)
//
// Every pause and resume increments the EPOCH. Clients stamp their inputs
// with the epoch they saw; the host refuses inputs from an older epoch, so
// nothing sent before a pause is ever executed after it.
//
// The module is inactive (everything returns the vanilla answer) unless the
// co-op clock scheduler is on (host) or the process is a co-op client.

#include <cstdint>
#include <functional>
#include <string>

#include "coop_clock.h"

namespace coop_mode
{

// True when co-op rules apply in this process: the host's clock scheduler is
// on, or this process is a co-op client.
bool active();
void set_client_process( bool is_client );
bool client_process();

enum class pause_reason : uint8_t {
    none = 0,
    host_screen = 1,    // the host's game is inside a blocking screen
    aiming = 2,         // a remote player is aiming a ranged weapon
};

// ---- shared pause ----
bool paused();
pause_reason reason();
// The player whose action holds the pause (1 = host).
int holder();
void enter_pause( pause_reason why = pause_reason::host_screen, int holder_slot = 1 );
void leave_pause();
// Scheduler: the game is running (a tick is starting). Ends a host-screen
// pause through the resume hook (the session resumes and handles held
// messages). A pause held by an aiming player is not ended here.
void game_running();
void set_resume_hook( std::function<void()> hook );
// Scheduler: true once after a pause ended (re-anchor the real-time clock).
bool take_pause_ended();
coop_clock::duration last_pause_length();

uint32_t epoch();
// Called after every pause and resume (sessions drop queued inputs and send
// a fresh state; the screen is redrawn).
void set_change_hook( std::function<void( bool epoch_changed )> hook );

// ---- what every screen shows ----
struct view {
    bool paused = false;
    pause_reason reason = pause_reason::none;
    uint8_t holder = 0;
    uint32_t epoch = 0;
};
// Host: the authoritative state. Client: what the host sent.
view current_view();
void set_client_view( const view &v );
std::string indicator_text( const view &v );
std::string indicator_text();

// No pause, epoch 0 (new game, tests).
void reset();

} // namespace coop_mode

#endif // CATA_SRC_COOP_MODE_H
