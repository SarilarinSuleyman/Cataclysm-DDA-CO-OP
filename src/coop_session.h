#pragma once
#ifndef CATA_SRC_COOP_SESSION_H
#define CATA_SRC_COOP_SESSION_H

// Co-op Phase 1, prototype P1-4: host session and bot client.
//
// host_session runs inside the authoritative simulation (the headless game
// process). It owns no game logic of its own; it connects the transport to the
// existing seams:
//   - identity: players are registered in coop_players (P1-3 slots 2..4);
//   - input: each remote slot has an intent_source (P1-2) that executes the
//     inputs the client sent, only when the character has moves, so remote
//     input is paced by the host's Action Time like any other character;
//   - setup: coop_events::on_player_joined() (P1-3) runs once per new slot;
//   - UI: a coop_ui::ui_sink (P1-3) turns UI requests for a remote slot into
//     ui_request messages for that slot's connection.
// The session is pumped from coop_players' tick hooks: receive before the
// players act, send results and state after.
//
// P1-5 (docs/coop/P1-5_playable_gameplay.md) adds gameplay on the same seams:
//   - actions: move (opens closed doors like vanilla), wait, melee attack,
//     pickup, open/close door. Each is validated by the host and executed
//     with the existing CDDA code (Character::move_to, melee_attack, map
//     door functions, Character::i_add), never re-implemented;
//   - input policy: a small per-slot buffer (newest input wins when full),
//     expiry of inputs that waited too long, a per-connection rate limit and
//     a flood cut-off (section "Input policy" in the P1-5 report);
//   - state: per-recipient snapshots with all players (public fields), the
//     monsters that recipient's character can see, private self state for the
//     recipient only, and optionally a small glyph view. A snapshot is rebuilt
//     only when something can have changed and sent only when it differs.
//
// bot_client is a thin client with no game access (safe on another thread or
// in another process). It handshakes, sends scripted inputs and mirrors what
// the host sends back.
//
// See docs/coop/P1-4_networking_prototype.md.

#include <chrono>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <tuple>
#include <vector>

#include "coop_net.h"

class monster;
class npc;

namespace coop_session
{

// Build and content identification for the handshake.
std::string local_build_id();
std::string local_content_hash();

struct host_config {
    // Creates (or finds) the character for a newly assigned slot. The default
    // spawns a fresh NPC-backed character next to the host.
    std::function<npc *( int slot )> make_character;
    // ---- input policy (P1-5) ----
    // Inputs waiting per slot. A new input while the buffer is full replaces
    // the oldest waiting one (answered `superseded`): the newest intent wins.
    size_t max_queued_inputs = 4;
    // An input that waited longer than this many ticks for its character is
    // dropped unexecuted (answered `stale`). 30 ticks = 3 turns at T = 10.
    int stale_after_ticks = 30;
    // Per-connection rate limit (token bucket): sustained inputs per tick and
    // burst size. Inputs above it are answered `rate_limited`.
    double inputs_per_tick = 1.0;
    double input_burst = 16.0;
    // More frames than this from one connection in one tick is a flood: the
    // connection is closed (the slot stays reserved, as for any disconnect).
    int max_frames_per_tick = 64;
    // ---- state (P1-5) ----
    // A recipient's snapshot is rebuilt when something may have changed (an
    // input was processed, a turn passed, a player joined or left) and sent
    // only when it differs from the last one sent, plus at least every this
    // many ticks as a heartbeat.
    int state_every_ticks = 10;
    // Monsters within this distance that the recipient's character sees.
    int monster_radius = 30;
    size_t max_monsters = 64;
    // Local glyph view radius for clients that ask for it (hello_want_view).
    int view_radius = 10;
    // ---- map sync (P1-6, in-game client) ----
    // Submaps around a map-syncing client's character sent as map chunks
    // (radius in submaps: 4 = 9 x 9 submaps = 108 x 108 tiles).
    int map_radius_sm = 4;
    // Required handshake values; empty means "use the local value".
    std::string build;
    std::string content_hash;
};

class host_session
{
    public:
        explicit host_session( coop_net::transport &t, host_config cfg = host_config() );
        ~host_session();
        host_session( const host_session & ) = delete;
        host_session &operator=( const host_session & ) = delete;

        // Installs the tick hooks and the UI sink. stop() removes them and
        // unregisters the slots this session created.
        void start();
        void stop();

        // Also called by the tick hooks while started.
        void pump_in();
        void pump_out();
        // Called by the turn-end hook: sends results and changed states after
        // monsters and the world have acted.
        void flush_turn();
        // Called by the between-ticks hook (about every 16 ms while hosting):
        // receives client input, lets remote players with moves act, and
        // sends results and changed states. Per-tick limits are untouched.
        void poll_between_ticks();
        // P1-6c: called while the host's game waits in any screen (menu,
        // query). After the scheduler's pause threshold without returning to
        // the game, the session pauses the world for everyone and keeps the
        // network running: inputs are answered "paused", other messages wait
        // until the game continues.
        void background_poll();

        int connected_clients() const;
        bool slot_reserved( int slot ) const;
        bool slot_connected( int slot ) const;
        // Players-only snapshot (public fields), as in P1-4.
        coop_net::state_msg snapshot() const;
        // The full snapshot the session would send to `slot` now.
        coop_net::state_msg state_for( int slot ) const;
        // Session id of a monster as clients see it (assigns one if new).
        uint32_t monster_id( const monster &m ) const;
        // Inputs waiting for a slot's character.
        size_t pending_inputs( int slot ) const;

        struct stats {
            uint64_t ticks = 0;
            uint64_t handshakes = 0;
            uint64_t rejected = 0;
            uint64_t malformed = 0;
            uint64_t reconnects = 0;
            uint64_t disconnects = 0;
            uint64_t inputs_received = 0;
            uint64_t inputs_applied = 0;
            uint64_t inputs_blocked = 0;
            uint64_t inputs_invalid = 0;
            uint64_t inputs_superseded = 0;
            uint64_t inputs_stale = 0;
            uint64_t inputs_rate_limited = 0;
            uint64_t floods = 0;
            uint64_t attacks = 0;
            uint64_t pickups = 0;
            uint64_t doors = 0;
            uint64_t states_built = 0;
            uint64_t states_unchanged = 0;
            uint64_t state_bytes = 0;
            uint64_t state_build_us = 0;
            uint64_t execute_us = 0;
            uint64_t chunks_sent = 0;
            uint64_t chunk_bytes = 0;
            uint64_t map_sync_us = 0;
            uint64_t between_tick_polls = 0;
            uint64_t between_tick_us = 0;
            uint64_t results_sent = 0;
            uint64_t states_sent = 0;
            uint64_t ui_requests_sent = 0;
            uint64_t ui_answers = 0;
            uint64_t pump_in_us = 0;
            uint64_t pump_out_us = 0;
            // P1-6c
            uint64_t inputs_paused = 0;     // answered "paused" (never executed)
            uint64_t inputs_old_epoch = 0;  // refused: sent before a transition
            uint64_t pauses = 0;
            uint64_t pause_polls = 0;
            uint64_t mode_requests = 0;
            uint64_t settings_received = 0;
        };
        const stats &get_stats() const;

        // Used by the per-slot intent source and the UI sink.
        class impl;
    private:
        std::unique_ptr<impl> p;
};

class bot_client
{
    public:
        // `hello` carries build, content hash, name and an optional token.
        bot_client( coop_net::transport &t, coop_net::hello_msg hello );

        // Receives and handles everything pending; sends the hello once the
        // transport reports the connection.
        void pump();
        bool send_move( int dx, int dy );
        bool send_wait();
        bool send_attack( int dx, int dy );
        bool send_pickup( int dx, int dy, const std::string &item = std::string() );
        bool send_open( int dx, int dy );
        bool send_close( int dx, int dy );
        // P1-6c
        bool send_settings( const coop_net::settings_msg &s );
        bool send_action( coop_net::input_action a, int dx, int dy,
                          const std::string &item = std::string() );
        // Inputs sent whose result has not arrived yet.
        size_t in_flight() const {
            return sent_at.size();
        }
        int count( coop_net::input_status s ) const;
        bool send_raw( const coop_net::bytes &frame );
        bool answer_ui( uint32_t request_id, int value );
        void leave();               // bye + disconnect

        bool welcomed() const {
            return slot != 0;
        }
        const coop_net::player_state *state_of( int slot ) const;
        const coop_net::monster_state *monster_by_id( uint32_t id ) const;

        int slot = 0;
        int32_t character_id = 0;
        std::string token;
        // The host epoch from the last welcome or state; stamped on inputs
        // unless `epoch_override` is set (tests of stale inputs).
        uint32_t epoch = 0;
        std::optional<uint32_t> epoch_override;
        bool rejected = false;
        bool disconnected = false;
        std::string reject_reason;
        uint32_t next_seq = 1;
        std::vector<coop_net::input_result_msg> results;
        std::optional<coop_net::state_msg> last_state;
        uint64_t states_received = 0;
        uint64_t malformed = 0;
        std::vector<coop_net::ui_request_msg> ui_requests;
        // Map chunks received (hello_want_map), latest per submap.
        std::map<std::tuple<int, int, int>, coop_net::map_chunk_msg> chunks;
        uint64_t chunks_received = 0;
        // P1-6c follow-up
        std::map<int, coop_net::appearance_msg> looks;
        std::optional<coop_net::overmap_msg> last_overmap;
        std::vector<coop_net::log_msg> logs;
        // Send-to-result latency per answered input, microseconds.
        std::vector<int64_t> latency_us;

    private:
        coop_net::transport &t;
        coop_net::hello_msg hello;
        bool hello_sent = false;
        std::map<uint32_t, std::chrono::steady_clock::time_point> sent_at;
        bool send_input( const coop_net::input_msg &m );
};

// P1-5 manual testing with a real game: when the environment variable
// CATA_COOP_HOST=<port> is set and the COOP_CLOCK_SCHEDULER option is on, the
// running game starts hosting on that port (called once per turn from
// game::do_turn(); does nothing otherwise). CATA_COOP_BIND sets the listen
// address (default 127.0.0.1; 0.0.0.0 for LAN tests). CATA_COOP_INFO=<file>
// writes the port, build id and content hash a client needs for the handshake.
void env_host_poll();
// P1-6c: the game ended (quit, death): stop hosting, so nothing runs while no
// game is loaded. Loading a game hosts again.
void env_host_end();
// The session started by env_host_poll(), or nullptr.
host_session *env_host();

} // namespace coop_session

#endif // CATA_SRC_COOP_SESSION_H
