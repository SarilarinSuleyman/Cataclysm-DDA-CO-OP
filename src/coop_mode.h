#pragma once
#ifndef CATA_SRC_COOP_MODE_H
#define CATA_SRC_COOP_MODE_H

// Co-op P1-6c: the session's shared pause and the shared combat mode.
// See docs/coop/P1-6c_pause_and_combat.md and docs/coop/06_combat_mode_design.md
// (decisions Q11-Q15).
//
// Two separate systems, both owned by the host:
//
//   SHARED PAUSE   The world is stopped for everyone. It happens when the
//                  host's game is inside a blocking screen (a menu, a query)
//                  for longer than the scheduler's pause threshold. Nothing
//                  is simulated, world time does not advance, and every input
//                  that arrives is answered "paused" and discarded.
//
//   COMBAT MODE    The world keeps running, but in shared turn-based rounds
//                  instead of real time. One round = one game turn. Entered
//                  automatically when any player's Safe Mode settings detect
//                  a threat, or manually by any player. Automatic combat ends
//                  after a number of consecutive rounds (default 50) in which
//                  no player was threatened; manual combat ends only when a
//                  player asks and nobody is threatened.
//
// Safe Mode in co-op is a threat detector only: it never refuses the host's
// moves, never opens the look-around view and never opens a blocking prompt.
//
// Every change of pace or pause state increments the EPOCH. Clients stamp
// their inputs with the epoch they saw; the host refuses inputs from an older
// epoch, so nothing sent before a transition is ever executed after it.
//
// The module is inactive (everything returns the vanilla answer) unless the
// co-op clock scheduler is on (host) or the process is a co-op client.

#include <cstdint>
#include <functional>
#include <optional>
#include <string>

#include "coop_clock.h"

class Character;

namespace coop_mode
{

enum class pace : uint8_t {
    realtime = 0,
    combat = 1,
};

enum class combat_origin : uint8_t {
    none = 0,
    automatic = 1,
    manual = 2,
};

struct config {
    // Automatic combat ends after this many consecutive rounds in which no
    // player is threatened (Q13 #2, Q14 #3; range 10-600).
    int exit_rounds = 50;
    // A player who must act in a round has this long (Q13 #1; 5-300 s).
    int round_timeout_ms = 30000;
    // After `inactive_after` consecutive timeouts the window shrinks to this.
    int inactive_timeout_ms = 5000;
    int inactive_after = 2;
};

config current_config();
void set_config_override( const std::optional<config> &cfg );

// True when co-op rules apply in this process: the host's clock scheduler is
// on, or this process is a co-op client.
bool active();
void set_client_process( bool is_client );
bool client_process();

// ---- per-player Safe Mode settings (Q12 #3, Q13 #3) ----
struct safe_settings {
    bool enabled = true;            // Safe Mode on (vanilla default)
    int proximity = 0;              // 0 = view distance (SAFEMODEPROXIMITY)
    bool when_driving = false;      // SAFEMODEVEH (vanilla default: off)
    int ignore_turns = 200;         // SAFEMODEIGNORETURNS
    std::string rules_json;         // the player's Safe Mode rules (may be empty)
};
// The host's own settings come from its options and Safe Mode state; remote
// players' settings are what their client sent (defaults until then).
safe_settings settings_of( int slot );
void set_remote_settings( int slot, const safe_settings &s );
safe_settings local_settings();     // this process's own settings
void forget_player( int slot );

// ---- threat detection ----
struct threat_report {
    bool threatened = false;    // in danger by this player's own rules
    bool triggers = false;      // ...and Safe Mode may start combat for them
    int threats = 0;
};
threat_report evaluate_player( int slot );
// Evaluates every player. Starts automatic combat when a player whose Safe
// Mode is on detects a threat (only in real time and not while paused).
// Returns true when the pace changed.
bool evaluate_all();
bool threatened( int slot );
bool anyone_threatened();
// "Ignore enemy": the creatures currently threatening this player are ignored
// by this player only (vanilla distance and memory rules).
int ignore_current_threats( int slot );

// ---- combat mode ----
pace current_pace();
bool in_combat();
combat_origin origin();
uint32_t round();
int safe_rounds();
uint32_t epoch();

enum class request_result {
    started,
    already_in_combat,
    ended,
    refused_threatened,
    not_in_combat,
    refused_paused,
};
request_result request_manual_combat( int slot );
request_result request_exit( int slot );
// Scheduler: a combat round starts / ended (after monsters and the world
// acted). round_end counts threat-free rounds and ends automatic combat.
void begin_round();
void round_end();
// Who still has to act in the current round (bit n = slot n), for display.
void set_waiting( uint8_t mask );
uint8_t waiting();

// ---- shared pause ----
bool paused();
void enter_pause();
void leave_pause();
// Scheduler: the game is running (a tick is starting). Ends a pause through
// the resume hook (the session resumes and handles held messages).
void game_running();
void set_resume_hook( std::function<void()> hook );
// Scheduler: true once after a pause ended (re-anchor the real-time clock).
bool take_pause_ended();
coop_clock::duration last_pause_length();

// Called after every change of pace or pause state with epoch_changed =
// true (sessions drop queued inputs and send a fresh state), and with false
// when only displayed details changed (who is still to act).
void set_change_hook( std::function<void( bool epoch_changed )> hook );

// ---- what a client shows ----
struct view {
    pace mode = pace::realtime;
    combat_origin origin = combat_origin::none;
    bool paused = false;
    uint32_t epoch = 0;
    uint32_t round = 0;
    int safe_rounds = 0;
    int exit_rounds = 50;
    uint8_t waiting = 0;
};
// Host: built from the authoritative state. Client: what the host sent.
view current_view();
void set_client_view( const view &v );
std::string indicator_text( const view &v );
std::string indicator_text();

// Back to real time, no pause, epoch 0, no settings (new game, tests).
void reset();

} // namespace coop_mode

#endif // CATA_SRC_COOP_MODE_H
