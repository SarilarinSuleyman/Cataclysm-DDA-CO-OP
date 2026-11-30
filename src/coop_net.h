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

#include <chrono>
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
        // Listens on bind_address:port (0 = any free port). The default only
        // accepts connections from this machine; "0.0.0.0" accepts LAN peers.
        explicit tcp_host_transport( uint16_t port = 0,
                                     const std::string &bind_address = "127.0.0.1" );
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

// Version 2 (P1-5): more input actions, result reasons, monsters, private
// self state and an optional local view in the state message.
// Version 3 (P1-6): player names, per-body-part HP in the self state and
// map chunks for the in-game client.
// Version 4 (P1-6c): shared pause and combat mode. The state carries the pace
// (real time / combat), the pause flag and the epoch; inputs carry the epoch
// the client saw; combat requests and "ignore enemy" are inputs; a settings
// message carries the player's Safe Mode settings.
// Version 5 (P1-6c follow-up): weather in the state; appearance, overmap and
// log messages (the client shows the host's characters, place and weather
// and the host's combat and death messages instead of its own).
constexpr uint16_t protocol_version = 5;
// Upper bound for one frame; larger frames are malformed.
constexpr size_t max_frame_size = 64 * 1024;

enum class msg_type : uint8_t {
    // client -> host
    hello = 1,
    input = 2,
    ui_answer = 3,
    bye = 4,
    settings = 5,
    // host -> client
    welcome = 20,
    reject = 21,
    input_result = 22,
    state = 23,
    ui_request = 24,
    map_chunk = 25,
    appearance = 26,
    overmap = 27,
    log = 28,
};

// Every action that targets a tile names it as a direction (dx, dy in -1..1)
// from the acting character, like vanilla's direction prompts.
enum class input_action : uint8_t {
    wait = 0,
    move = 1,       // dx, dy not both 0; moving into a closed door opens it
    attack = 2,     // melee the monster in direction dx, dy (not both 0)
    pickup = 3,     // pick up an item at dx, dy (0, 0 = own tile); `item` =
    // item type id, empty = the first item there
    open_door = 4,  // dx, dy not both 0
    close_door = 5, // dx, dy not both 0
    // P1-6c: requests about the shared mode (not character actions: answered
    // at once, also while the character has no moves).
    combat_enter = 6,   // start manual combat mode
    combat_exit = 7,    // ask to return to real time
    ignore_threats = 8, // "ignore enemy": the current threats, for this player
};
constexpr uint8_t max_input_action = 8;

enum class input_status : uint8_t {
    applied = 0,
    blocked = 1,      // valid but the world refused (wall, creature, no item)
    invalid = 2,      // failed validation; never executed
    superseded = 3,   // dropped unexecuted: a newer input replaced it (buffer full)
    stale = 4,        // dropped unexecuted: waited too long for the character
    rate_limited = 5, // dropped unexecuted: the client sent too fast
    paused = 6,       // dropped unexecuted: the world is paused (P1-6c)
};
constexpr uint8_t max_input_status = 6;

// Why an input got its status (or what happened, for applied ones).
enum class result_reason : uint8_t {
    none = 0,
    bad_args = 1,       // values out of range for the action
    replayed = 2,       // sequence number not increasing
    dead = 3,           // the character is dead
    asleep = 4,
    out_of_bounds = 5,
    impassable = 6,
    occupied = 7,       // a creature is in the way
    no_target = 8,      // attack: nothing there
    not_hostile = 9,    // attack: target is not a hostile monster
    player_target = 10, // attack: target is a player character (no PvP)
    not_visible = 11,
    no_item = 12,       // pickup: no such item (another player may have taken it)
    cannot_carry = 13,  // pickup: too heavy or no space
    not_a_door = 14,
    door_blocked = 15,  // close: something is in the doorway
    buffer_full = 16,   // superseded
    expired = 17,       // stale
    too_fast = 18,      // rate limited
    opened_door = 19,   // move: the step opened a door instead
    target_killed = 20, // attack: the target died
    missed = 21,        // attack: no damage dealt
    hit = 22,           // attack: damage dealt (detail = damage)
    picked_up = 23,     // pickup: text = item name
    // P1-6c
    world_paused = 24,      // paused: the host's game is in a menu
    old_epoch = 25,         // stale: sent before the last pause or mode change
    combat_started = 26,
    combat_already = 27,    // already in combat mode: nothing changes
    combat_ended = 28,
    combat_threatened = 29, // exit refused: a player is still threatened
    not_in_combat = 30,
    threats_ignored = 31,   // detail = number of creatures ignored
};
constexpr uint8_t max_result_reason = 31;

// hello flags
constexpr uint8_t hello_want_view = 1;     // send a local glyph view in state
constexpr uint8_t hello_want_map = 2;      // send map chunks (in-game client)
constexpr uint8_t hello_flags_mask = hello_want_view | hello_want_map;

struct hello_msg {
    uint16_t version = protocol_version;
    std::string build;          // build identifier (getVersionString())
    std::string content_hash;   // active mods
    std::string name;
    std::string token;          // reconnect token; empty for a new player
    uint8_t flags = 0;          // hello_* bits
};

struct welcome_msg {
    uint8_t slot = 0;
    int32_t character_id = 0;
    std::string token;          // keep to reconnect into the same slot
    int64_t turn = 0;
    uint32_t epoch = 0;         // P1-6c: stamp inputs with this until a state
};

struct reject_msg {
    std::string reason;
};

struct input_msg {
    uint32_t seq = 0;           // strictly increasing per connection
    uint32_t epoch = 0;         // the host epoch the client saw (P1-6c)
    input_action action = input_action::wait;
    int8_t dx = 0;
    int8_t dy = 0;
    std::string item;           // pickup: item type id (empty = first item)
};

struct input_result_msg {
    uint32_t seq = 0;
    input_status status = input_status::applied;
    result_reason reason = result_reason::none;
    int32_t x = 0;              // authoritative absolute position after it
    int32_t y = 0;
    int32_t z = 0;
    int64_t turn = 0;
    int32_t detail = 0;         // attack: damage dealt; pickup: item count
    std::string text;           // short human-readable outcome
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
    int32_t moves = 0;          // recipient's own entry only; 0 for others
    int32_t hp_max = 0;
    std::string name;
};

// A monster the recipient's character can see.
struct monster_state {
    uint32_t id = 0;            // session-local, stable while the monster lives
    std::string type;           // mtype id
    int32_t x = 0;
    int32_t y = 0;
    int32_t z = 0;
    int32_t hp = 0;
    int32_t hp_max = 0;
    bool dead = false;
    uint8_t target_slot = 0;    // player slot the monster is attacking, 0 = none
};

// Private state: only ever sent to the player it belongs to.
struct self_state {
    uint8_t slot = 0;
    std::string wielded;        // item name, empty = nothing
    std::vector<std::string> items;     // carried item type ids (up to 64)
    struct part {
        std::string id;                 // bodypart id
        int32_t hp = 0;
        int32_t hp_max = 0;
    };
    std::vector<part> parts;
};

struct state_msg {
    int64_t turn = 0;
    uint32_t tick = 0;          // host tick counter
    std::vector<player_state> players;
    std::vector<monster_state> monsters;
    std::optional<self_state> self;
    // Optional local view centred on the recipient (hello_want_view):
    // view_w * view_h glyphs, row-major, ASCII.
    uint8_t view_w = 0;
    uint8_t view_h = 0;
    std::string view;
    // P1-6c: the session's pace and pause state (coop_mode).
    uint8_t mode = 0;           // 0 = real time, 1 = combat
    uint8_t origin = 0;         // combat: 1 = automatic, 2 = manual
    bool paused = false;
    uint32_t epoch = 0;
    uint32_t round = 0;
    uint16_t safe_rounds = 0;
    uint16_t exit_rounds = 50;
    uint8_t waiting = 0;        // bit n = slot n still has to act this round
    // P1-6c follow-up: the host's weather (the client never computes its own).
    std::string weather;        // weather_type id
    int32_t temperature_mk = 0; // outdoor air temperature, millikelvin
    int32_t windspeed = 0;
    int32_t winddirection = 0;
    int32_t humidity = 0;
    int32_t pressure = 0;
};

// How a player character looks (host -> every client): what the tileset
// draws a character from.
struct appearance_msg {
    uint8_t slot = 0;
    std::string name;
    bool male = false;
    std::vector<std::string> traits;    // "trait" or "trait|variant"
    std::vector<std::string> worn;      // "item type" or "item type|variant"
    std::string wielded;                // item type, empty = nothing
    // What the tileset draws over the character, in drawing order, exactly
    // as the host computes it (Character::get_overlay_ids()): effects,
    // mutations, bionics, worn and wielded items. "id" or "id|variant".
    std::vector<std::string> overlays;
};
constexpr size_t max_overlays = 256;

// Overmap terrain around the recipient (the sidebar's place and minimap).
struct overmap_msg {
    int32_t x = 0;              // centre, absolute overmap terrain coordinates
    int32_t y = 0;
    int32_t z = 0;
    uint8_t radius = 0;         // (2 * radius + 1)^2 cells, row-major
    std::vector<std::string> ids;   // distinct oter ids used by the cells
    std::vector<uint8_t> cells;     // index into ids
    std::vector<uint8_t> seen;      // om_vision_level per cell
};
constexpr uint8_t max_overmap_radius = 3;

// A message for the recipient's message log (host -> client).
struct log_msg {
    uint8_t kind = 0;           // 0 info, 1 good, 2 bad, 3 warning
    std::string text;
};

// P1-6c: a player's Safe Mode settings (client -> host). The host evaluates
// threats for every player with that player's own settings.
struct settings_msg {
    bool safe_mode = true;
    int32_t proximity = 0;      // 0 = view distance
    bool when_driving = false;
    int32_t ignore_turns = 200;
    std::string rules_json;     // up to max_long_string bytes
};
constexpr size_t max_long_string = 48 * 1024;
// Bytes of an encoded state frame before the per-tick header ends (type,
// turn, tick): frames equal from here on carry the same content.
constexpr size_t state_header_size = 1 + 8 + 4;
constexpr uint8_t max_view_size = 41;

// One submap (12 x 12 tiles) of the host's map, for the in-game client.
// Ids are the host's int ids (ter, furn, trap, field); the handshake's
// content hash makes them match the client's. `known` = false means the
// host has no data there (outside its loaded area): the client blanks it.
constexpr int chunk_size = 12;
struct chunk_tile {
    uint16_t ter = 0;
    uint16_t furn = 0;
    uint16_t trap = 0;
    uint16_t field = 0;
    uint8_t field_intensity = 0;
    uint8_t item = 0;           // 1-based index into map_chunk_msg::items, 0 = none
    bool more_items = false;
};
struct map_chunk_msg {
    int32_t x = 0;              // submap coordinates (absolute)
    int32_t y = 0;
    int32_t z = 0;
    bool known = false;
    std::vector<std::string> items;     // item type ids used in this chunk
    std::vector<chunk_tile> tiles;      // chunk_size^2 when known, else empty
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

// Client-side pacing of held keys (P1-6 follow-up, responsiveness). A held
// key repeats far faster than any character acts (about 30 per second against
// about one step per second at speed 100); queued on the host, those repeats
// keep the character moving for seconds after the key is released. An input
// that repeats the previous input (same action, direction and item) within
// `window` is an automatic key repeat and is sent only when no earlier input
// is still waiting for the host's answer. Every other input - another
// direction or action, or the same key pressed again after a pause - is
// always sent, so quick distinct presses are never dropped.
class input_repeat_filter
{
    public:
        using clock = std::chrono::steady_clock;
        explicit input_repeat_filter( std::chrono::milliseconds window = std::chrono::milliseconds( 100 ) )
            : window_( window ) {}
        // `unanswered`: inputs sent whose result has not arrived yet.
        bool should_send( const input_msg &m, clock::time_point now, size_t unanswered );
        uint64_t dropped() const {
            return dropped_;
        }
    private:
        std::chrono::milliseconds window_;
        bool has_last_ = false;
        input_action last_action_ = input_action::wait;
        int8_t last_dx_ = 0;
        int8_t last_dy_ = 0;
        std::string last_item_;
        clock::time_point last_time_{};
        uint64_t dropped_ = 0;
};

bytes encode( const hello_msg &m );
bytes encode( const welcome_msg &m );
bytes encode( const reject_msg &m );
bytes encode( const input_msg &m );
bytes encode( const input_result_msg &m );
bytes encode( const state_msg &m );
bytes encode( const ui_request_msg &m );
bytes encode( const ui_answer_msg &m );
bytes encode( const map_chunk_msg &m );
bytes encode( const settings_msg &m );
bytes encode( const appearance_msg &m );
bytes encode( const overmap_msg &m );
bytes encode( const log_msg &m );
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
std::optional<map_chunk_msg> decode_map_chunk( const bytes &frame );
std::optional<settings_msg> decode_settings( const bytes &frame );
std::optional<appearance_msg> decode_appearance( const bytes &frame );
std::optional<overmap_msg> decode_overmap( const bytes &frame );
std::optional<log_msg> decode_log( const bytes &frame );

} // namespace coop_net

#endif // CATA_SRC_COOP_NET_H
