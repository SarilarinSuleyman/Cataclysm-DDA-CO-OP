#pragma once
#ifndef CATA_SRC_COOP_CLOCK_H
#define CATA_SRC_COOP_CLOCK_H

// Co-op Phase 1, prototype P1-1: clock-driven scheduler (single-player).
//
// Off by default (option COOP_CLOCK_SCHEDULER). When off, nothing here is
// called and game::do_turn() behaves exactly as upstream.
//
// Layers (see docs/coop/04_world_time_scale_and_p1-1_design.md):
//   real time -> world_clock (scale S, fast-forward F) -> fixed ticks in GAME
//   time (T ticks per game turn) -> game systems (per tick: player-character
//   moves and actions; per turn: everything do_turn() already does).
// Only world_clock knows S and F; no game system ever sees real time.

#include <chrono>
#include <cstdint>
#include <functional>
#include <optional>
#include <vector>

class avatar;

namespace coop_clock
{

using real_clock = std::chrono::steady_clock;
using time_point = real_clock::time_point;
using duration = real_clock::duration;

// Injectable time source so tests can run the scheduler without real waits.
class time_source
{
    public:
        virtual ~time_source() = default;
        virtual time_point now() = 0;
        virtual void sleep_until( time_point t ) = 0;
};

time_source &system_time_source();

// Pure clock maths: maps tick indices (game time) to real due times.
class world_clock
{
    public:
        // real_seconds_per_day: D (86400 = baseline 1 real s per game s).
        void configure( double real_seconds_per_day, int ticks_per_turn );
        double scale() const {
            return scale_;
        }
        int ticks_per_turn() const {
            return ticks_per_turn_;
        }
        // Unbounded fast-forward: every tick is due immediately.
        void set_unbounded_fast_forward( bool on ) {
            ff_unbounded_ = on;
        }
        bool unbounded_fast_forward() const {
            return ff_unbounded_;
        }
        // Tick `tick` is due at real time `at`.
        void anchor( time_point at, int64_t tick );
        bool anchored() const {
            return anchored_;
        }
        time_point due( int64_t tick ) const;
        // Real duration of one tick at the current scale (ignores fast-forward).
        duration tick_length() const;
    private:
        double scale_ = 1.0;
        int ticks_per_turn_ = 10;
        bool ff_unbounded_ = false;
        bool anchored_ = false;
        time_point anchor_time_{};
        int64_t anchor_tick_ = 0;
};

// Share of `total` moves granted on tick `tick_in_turn` (0-based) of a turn
// split into `ticks_per_turn` ticks. Shares sum exactly to `total` (also for
// negative totals).
int move_share( int total, int ticks_per_turn, int tick_in_turn );

struct config {
    bool enabled = false;
    double real_hours_per_day = 24.0;
    int ticks_per_turn = 10;
    bool solo_fast_forward = true;
    // P1-2 experiment: monsters/NPCs accrue moves and act per tick instead of
    // once per turn. Off by default; only meaningful while the scheduler is on.
    bool per_tick_creatures = false;
    int max_catchup_ms = 250;
    int pause_threshold_ms = 250;
    int input_poll_ms = 16;
};

// Reads the options, unless a test override is set.
config current_config();
void set_config_override( const std::optional<config> &cfg );
bool enabled();

struct stats {
    int64_t turns = 0;
    int64_t ticks = 0;
    int64_t late_ticks = 0;           // started more than 1 ms after due
    int64_t late_ticks_10ms = 0;      // started more than 10 ms after due
    int64_t worst_lateness_us = 0;
    int64_t total_lateness_us = 0;
    int64_t slips = 0;                // re-anchored because lateness > max_catchup
    int64_t slip_us = 0;              // real time the world fell behind S
    int64_t pauses = 0;               // re-anchored after a blocking call (menu)
    int64_t ff_ticks = 0;
    int64_t player_actions = 0;
    int64_t moves_granted = 0;
    int64_t moves_capped = 0;         // positive balance above one turn discarded
    time_point first_tick{};
    time_point last_tick{};
    // Real time spent inside each tick (player actions, other player
    // characters, per-tick creatures), in microseconds, in tick order.
    std::vector<uint32_t> tick_work_us;
};
const stats &get_stats();
void reset_stats();

enum class action_result {
    acted,      // the player did something (moves may or may not have changed)
    idle,       // no input before the deadline
    game_over,
};

// Source of player-character intents. nullptr = keyboard via the callback
// passed to run_player_phase (game::handle_action()).
class intent_provider
{
    public:
        virtual ~intent_provider() = default;
        virtual action_result act( avatar &u ) = 0;
};
void set_intent_provider( intent_provider *provider );
void set_time_source( time_source *source );   // nullptr = system

// Deadline for game::get_player_input() while it waits for a key. Active only
// while the scheduler is inside a player action.
bool input_deadline_active();
// P1-5 fix: the keyboard wait ended at the deadline without a key. The game's
// input code notes it; the keyboard action takes it (and clears it) to report
// "idle" so the tick ends instead of waiting for the keyboard again.
void note_input_timeout();
bool take_input_timeout();
time_point input_deadline();
time_point now();

// do_turn(): replaces the "avatar processes human input" block when enabled.
// keyboard_action performs one vanilla player action (handle_action plus the
// bookkeeping around it). Returns true when the game is over.
// world_tick (optional): called at the end of every tick (P1-2 per-tick
// creature experiment).
bool run_player_phase( avatar &u,
                       const std::function<action_result( time_point deadline )> &keyboard_action,
                       const std::function<void( int tick_in_turn, int ticks_per_turn )> &world_tick = {} );

// do_turn(): call right after u.process_turn() with the moves the avatar had
// before it. Takes the moves process_turn() added and spreads them over the
// next turn's ticks instead.
void on_avatar_process_turn( avatar &u, int moves_before );

// Co-op: called while a remote player's aiming holds the shared pause and
// the world waits at a tick boundary (the game draws the pause and reads the
// host's keys here). Without a hook the scheduler just sleeps in poll slices.
void set_paused_host_hook( std::function<void()> hook );
std::function<void()> &paused_host_hook();

// Forget all scheduler state (next turn re-anchors). For tests and world load.
void reset();

} // namespace coop_clock

#endif // CATA_SRC_COOP_CLOCK_H
