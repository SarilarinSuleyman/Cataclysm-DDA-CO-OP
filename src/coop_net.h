#pragma once
#ifndef CATA_SRC_COOP_NET_H
#define CATA_SRC_COOP_NET_H

// Co-op Phase 1, prototype P1-4: transport abstraction and wire protocol.
//
// Layers (each replaceable; see docs/coop/P1-4_networking_prototype.md):
//   - transport: moves opaque frames between peers. Backends here:
//       * loopback_hub: in-memory, single-threaded, deterministic (tests);
//       * tcp_host_transport / tcp_client_transport: real sockets on
//         localhost (POSIX only), proving a real connection.
//     The production backend (EOS relay, P1-7) implements the same interface.
//   - protocol: a compact, versioned binary encoding of a few message types
//     with strict validation. A malformed frame never reaches game code.
// Nothing here touches game state; coop_session drives the game side.

#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace coop_net
{

using peer_id = uint32_t;
using bytes = std::vector<uint8_t>;

// ---------------------------------------------------------------------------
// Transport
// ---------------------------------------------------------------------------

enum class transport_event_kind {
    connected,
    disconnected,
    message,
};

struct transport_event {
    transport_event_kind kind = transport_event_kind::message;
    peer_id peer = 0;
    bytes data;
};

// One endpoint. A host endpoint has many peers; a client endpoint has one
// (the host, peer 0). Delivery is reliable and ordered per peer. poll()
// returns everything that arrived since the last call, in arrival order.
class transport
{
    public:
        virtual ~transport() = default;
        virtual bool send( peer_id peer, const bytes &frame ) = 0;
        virtual std::vector<transport_event> poll() = 0;
        virtual void disconnect( peer_id peer ) = 0;
        virtual bool is_open( peer_id peer ) const = 0;

        struct counters {
            uint64_t frames_sent = 0;
            uint64_t frames_received = 0;
            uint64_t bytes_sent = 0;
            uint64_t bytes_received = 0;
        };
        const counters &get_counters() const {
            return counts;
        }
    protected:
        counters counts;
};

// In-memory backend: a hub owns one host endpoint and any number of client
// endpoints. Frames are queued and delivered on the receiver's next poll().
class loopback_hub
{
    public:
        loopback_hub();
        ~loopback_hub();
        transport &host();
        // Creates a client endpoint and queues "connected" on both sides.
        transport &connect_client();
        // Number of client endpoints ever created (closed ones included).
        size_t client_count() const;
        transport &client( size_t index );
    private:
        class impl;
        std::unique_ptr<impl> p;
};

// TCP backend (POSIX). Frames are length-prefixed on the stream. Sockets are
// non-blocking; poll() accepts, reads and flushes without waiting.
class tcp_host_transport : public transport
{
    public:
        // Listens on 127.0.0.1:port (0 = any free port).
        explicit tcp_host_transport( uint16_t port = 0 );
        ~tcp_host_transport() override;
        bool listening() const;
        uint16_t port() const;
        bool send( peer_id peer, const bytes &frame ) override;
        std::vector<transport_event> poll() override;
        void disconnect( peer_id peer ) override;
        bool is_open( peer_id peer ) const override;
    private:
        class impl;
        std::unique_ptr<impl> p;
};

class tcp_client_transport : public transport
{
    public:
        tcp_client_transport( const std::string &host, uint16_t port );
        ~tcp_client_transport() override;
        bool connected() const;
        bool send( peer_id peer, const bytes &frame ) override;
        std::vector<transport_event> poll() override;
        void disconnect( peer_id peer ) override;
        bool is_open( peer_id peer ) const override;
    private:
        class impl;
        std::unique_ptr<impl> p;
};

// ---------------------------------------------------------------------------
// Protocol
// ---------------------------------------------------------------------------

constexpr uint16_t protocol_version = 1;
// Upper bound for one frame; larger frames are malformed.
constexpr size_t max_frame_size = 64 * 1024;

enum class msg_type : uint8_t {
    // client -> host
    hello = 1,
    input = 2,
    ui_answer = 3,
    bye = 4,
    // host -> client
    welcome = 20,
    reject = 21,
    input_result = 22,
    state = 23,
    ui_request = 24,
};

enum class input_action : uint8_t {
    wait = 0,
    move = 1,       // dx, dy in -1..1, not both 0
};

enum class input_status : uint8_t {
    applied = 0,
    blocked = 1,    // valid but the world refused (wall, creature, no moves)
    invalid = 2,    // failed validation; never executed
};

struct hello_msg {
    uint16_t version = protocol_version;
    std::string build;          // build identifier (getVersionString())
    std::string content_hash;   // active mods
    std::string name;
    std::string token;          // reconnect token; empty for a new player
};

struct welcome_msg {
    uint8_t slot = 0;
    int32_t character_id = 0;
    std::string token;          // keep to reconnect into the same slot
    int64_t turn = 0;
};

struct reject_msg {
    std::string reason;
};

struct input_msg {
    uint32_t seq = 0;           // strictly increasing per connection
    input_action action = input_action::wait;
    int8_t dx = 0;
    int8_t dy = 0;
};

struct input_result_msg {
    uint32_t seq = 0;
    input_status status = input_status::applied;
    int32_t x = 0;              // authoritative absolute position after it
    int32_t y = 0;
    int32_t z = 0;
    int64_t turn = 0;
};

struct player_state {
    uint8_t slot = 0;
    int32_t character_id = 0;
    bool connected = false;     // the host (slot 1) is always connected
    bool alive = true;
    int32_t x = 0;
    int32_t y = 0;
    int32_t z = 0;
    int32_t hp = 0;             // sum of current HP over main body parts
    int32_t moves = 0;
};

struct state_msg {
    int64_t turn = 0;
    uint32_t tick = 0;          // host tick counter
    std::vector<player_state> players;
};

struct ui_request_msg {
    uint32_t request_id = 0;
    uint8_t kind = 0;           // coop_ui::request_kind
    uint8_t slot = 0;           // recipient
    bool popup = false;
    bool allow_cancel = false;
    bool default_answer = false;
    std::string text;
    std::vector<std::string> options;
};

struct ui_answer_msg {
    uint32_t request_id = 0;
    int32_t value = 0;          // query: 0/1; menu: option value or -1
};

bytes encode( const hello_msg &m );
bytes encode( const welcome_msg &m );
bytes encode( const reject_msg &m );
bytes encode( const input_msg &m );
bytes encode( const input_result_msg &m );
bytes encode( const state_msg &m );
bytes encode( const ui_request_msg &m );
bytes encode( const ui_answer_msg &m );
bytes encode_bye();

// Type of a frame, or nullopt when the frame is empty or of unknown type.
std::optional<msg_type> peek_type( const bytes &frame );
// Decoders fail (nullopt) on wrong type, truncation, trailing bytes, out of
// range values or oversized strings.
std::optional<hello_msg> decode_hello( const bytes &frame );
std::optional<welcome_msg> decode_welcome( const bytes &frame );
std::optional<reject_msg> decode_reject( const bytes &frame );
std::optional<input_msg> decode_input( const bytes &frame );
std::optional<input_result_msg> decode_input_result( const bytes &frame );
std::optional<state_msg> decode_state( const bytes &frame );
std::optional<ui_request_msg> decode_ui_request( const bytes &frame );
std::optional<ui_answer_msg> decode_ui_answer( const bytes &frame );

} // namespace coop_net

#endif // CATA_SRC_COOP_NET_H
