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
#include <vector>

#include "coop_net.h"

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
    // Inputs queued per slot beyond this are answered as invalid.
    size_t max_queued_inputs = 32;
    // A state snapshot is sent after every tick in which an input was
    // processed, and at least every this many ticks.
    int state_every_ticks = 10;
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

        int connected_clients() const;
        bool slot_reserved( int slot ) const;
        bool slot_connected( int slot ) const;
        // Snapshot the session would send now.
        coop_net::state_msg snapshot() const;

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
            uint64_t results_sent = 0;
            uint64_t states_sent = 0;
            uint64_t ui_requests_sent = 0;
            uint64_t ui_answers = 0;
            uint64_t pump_in_us = 0;
            uint64_t pump_out_us = 0;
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
        bool send_raw( const coop_net::bytes &frame );
        bool answer_ui( uint32_t request_id, int value );
        void leave();               // bye + disconnect

        bool welcomed() const {
            return slot != 0;
        }
        const coop_net::player_state *state_of( int slot ) const;

        int slot = 0;
        int32_t character_id = 0;
        std::string token;
        bool rejected = false;
        bool disconnected = false;
        std::string reject_reason;
        uint32_t next_seq = 1;
        std::vector<coop_net::input_result_msg> results;
        std::optional<coop_net::state_msg> last_state;
        uint64_t states_received = 0;
        uint64_t malformed = 0;
        std::vector<coop_net::ui_request_msg> ui_requests;
        // Send-to-result latency per answered input, microseconds.
        std::vector<int64_t> latency_us;

    private:
        coop_net::transport &t;
        coop_net::hello_msg hello;
        bool hello_sent = false;
        std::map<uint32_t, std::chrono::steady_clock::time_point> sent_at;
        bool send_input( const coop_net::input_msg &m );
};

} // namespace coop_session

#endif // CATA_SRC_COOP_SESSION_H
