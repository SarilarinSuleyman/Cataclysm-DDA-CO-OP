#pragma once
#ifndef CATA_SRC_COOP_FRAGMENT_H
#define CATA_SRC_COOP_FRAGMENT_H

// Co-op P1-8 M1: fragmentation and reassembly of protocol frames
// (docs/coop/P1-8_eos_integration_plan.md, docs/coop/P1-8_M0_verification.md).
//
// Some transports carry only small packets (EOS P2P: a fixed maximum packet
// size, read from the SDK header in M3, never assumed here). The co-op
// protocol sends frames of up to coop_net::max_frame_size (64 KiB). This
// component sits at the transport boundary:
//
//   protocol frame -> fragmenter -> packets -> (transport) -> reassembler
//                                                          -> protocol frame
//
// The session and every gameplay message stay unchanged: they only ever see
// whole frames. Nothing here knows about message types or game state.
//
// Guarantees:
//   - fragmenter / reassembler: exact bytes (byte order kept), a frame is
//     delivered only when every fragment of it arrived with consistent
//     metadata; fragments may arrive in any order and repeated identical
//     fragments are harmless; malformed or inconsistent input is refused
//     without unbounded memory; frames that are never completed are
//     dropped when the limits are reached or by discard().
//   - not here (the transport's job): retransmission of lost packets,
//     ordering BETWEEN frames, connection state, peer identity. Over a
//     reliable ordered transport (TCP; EOS P2P with reliable-ordered packets)
//     frames complete in send order; over an unreliable one, a lost fragment
//     means a lost frame.
//   - not here (the protocol's job): message validation, sequence numbers,
//     replay protection, host authority (coop_net decoders, coop_session).
//
// Packet format (little-endian, like the co-op protocol), header then data:
//   u8  version      = 1
//   u32 message_id   per sender, increasing (wraps)
//   u16 index        0 .. count - 1
//   u16 count        number of fragments of this frame, >= 1
//   u32 total_size   size of the whole frame in bytes
//   ... data         bytes [index * chunk, index * chunk + n) of the frame
// chunk = max_packet_size - header_size. Every fragment but the last
// carries exactly chunk bytes; the last carries the rest. An empty frame is
// one fragment (count 1) with no data. Both ends must use the same
// max_packet_size (same build and settings; the handshake checks builds).

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace coop_fragment
{

using bytes = std::vector<uint8_t>;

constexpr uint8_t format_version = 1;
constexpr size_t header_size = 13;

struct limits {
    // Largest packet the transport accepts, header included.
    size_t max_packet_size = 1024;
    // Largest logical frame (default: the co-op protocol's own limit).
    size_t max_frame_size = 64 * 1024;
    // Fragments per frame; 0 = derived (enough for max_frame_size).
    size_t max_fragments = 0;
    // Frames being reassembled at once (per reassembler, i.e. per peer).
    size_t max_pending_frames = 8;
    // Bytes held for frames being reassembled (per reassembler).
    size_t max_pending_bytes = 256 * 1024;
};

// Bytes of frame data per packet; 0 when max_packet_size is too small.
size_t chunk_size( const limits &l );
// Fragments needed for a frame of `frame_size` bytes (at least 1).
size_t fragments_for( size_t frame_size, const limits &l );
// The effective fragment limit (max_fragments, or derived when 0).
size_t fragment_limit( const limits &l );
// True when the limits can be used (a chunk of at least 1 byte, fragment
// counts that fit the header, a frame size that fits the header).
bool limits_valid( const limits &l );

class fragmenter
{
    public:
        explicit fragmenter( const limits &l = limits() );
        // Splits one frame into packets. Fails (nullopt, nothing consumed)
        // when the frame exceeds max_frame_size or needs more fragments than
        // allowed, or when the limits are invalid.
        std::optional<std::vector<bytes>> split( const bytes &frame );
        uint32_t next_message_id() const {
            return next_id;
        }
    private:
        limits lim;
        uint32_t next_id = 1;
};

enum class status : uint8_t {
    incomplete,         // accepted; the frame needs more fragments
    complete,           // `frame` holds the whole frame
    duplicate,          // a repeat of an accepted or delivered fragment; ignored
    // Refused (nothing delivered). For the errors marked (*) the partial
    // frame with that message id is dropped as well.
    truncated,          // shorter than the header
    bad_version,
    bad_count,          // count 0 or above the fragment limit
    bad_index,          // index >= count
    frame_too_large,    // total_size above max_frame_size
    count_mismatch,     // count does not match total_size and the chunk size
    bad_length,         // data length wrong for this index
    inconsistent,       // (*) metadata or data differ from earlier fragments
    too_many_pending,   // max_pending_frames or max_pending_bytes reached
    bad_limits,         // the reassembler's own limits are invalid
};

// Short name of a status, for logs and tests.
const char *status_name( status s );

struct result {
    status st = status::incomplete;
    uint32_t message_id = 0;
    bytes frame;        // only for status::complete
};

// One per sending peer: message ids are per sender.
class reassembler
{
    public:
        explicit reassembler( const limits &l = limits() );
        result feed( const bytes &packet );
        // Drops one partial frame, or all of them (after an error, a
        // disconnect or a timeout decided by the transport).
        void discard( uint32_t message_id );
        void reset();
        size_t pending_frames() const {
            return pending.size();
        }
        size_t pending_bytes() const {
            return held_bytes;
        }
    private:
        struct partial {
            uint16_t count = 0;
            uint32_t total = 0;
            size_t received = 0;
            std::vector<bool> have;
            bytes data;
        };
        limits lim;
        std::map<uint32_t, partial> pending;
        size_t held_bytes = 0;
        // Recently delivered message ids, so a late repeat of one of their
        // fragments is reported as a duplicate instead of opening a new
        // partial frame that would never complete.
        std::vector<uint32_t> delivered;
        size_t delivered_next = 0;
        bool was_delivered( uint32_t id ) const;
        void remember_delivered( uint32_t id );
};

} // namespace coop_fragment

#endif // CATA_SRC_COOP_FRAGMENT_H
