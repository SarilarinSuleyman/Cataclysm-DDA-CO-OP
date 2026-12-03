// Co-op P1-8 M1: fragmentation and reassembly at the transport boundary
// (src/coop_fragment.h, docs/coop/P1-8_eos_integration_plan.md).
//
// Unit tests of the fragmenter and reassembler, and one end-to-end check:
// a real host session and client over a transport that carries only small
// packets, with the fragmenter and reassembler in between. No EOS.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "avatar.h"
#include "cata_catch.h"
#include "character.h"
#include "coop_clock.h"
#include "coop_events.h"
#include "coop_fragment.h"
#include "coop_mode.h"
#include "coop_net.h"
#include "coop_players.h"
#include "coop_session.h"
#include "coop_ui.h"
#include "game.h"
#include "map_helpers.h"
#include "map_helpers_tests.h"
#include "npc.h"
#include "options_helpers.h"
#include "player_helpers.h"
#include "point.h"

using coop_fragment::bytes;
using coop_fragment::limits;
using coop_fragment::reassembler;
using coop_fragment::fragmenter;
using coop_fragment::status;

namespace
{

// Deterministic, non-repeating data: a zero-filled buffer or wrongly joined
// fragments can never match it by accident.
bytes test_frame( size_t n, uint32_t seed = 12345 )
{
    bytes b( n );
    uint32_t x = seed;
    for( size_t i = 0; i < n; ++i ) {
        x = x * 1664525u + 1013904223u;
        b[i] = static_cast<uint8_t>( ( x >> 24 ) ^ ( i * 31 ) );
    }
    return b;
}

limits small_limits()
{
    limits l;
    l.max_packet_size = 100;    // 87 bytes of data per packet
    return l;
}

std::vector<bytes> split( fragmenter &f, const bytes &frame )
{
    std::optional<std::vector<bytes>> p = f.split( frame );
    REQUIRE( p.has_value() );
    return *p;
}

// Feeds packets in the given order; returns the completed frame, checking
// that only the last packet completes it.
bytes reassemble( reassembler &r, const std::vector<bytes> &packets )
{
    bytes out;
    for( size_t i = 0; i < packets.size(); ++i ) {
        coop_fragment::result res = r.feed( packets[i] );
        CAPTURE( i, coop_fragment::status_name( res.st ) );
        if( i + 1 < packets.size() ) {
            REQUIRE( res.st == status::incomplete );
        } else {
            REQUIRE( res.st == status::complete );
            out = std::move( res.frame );
        }
    }
    return out;
}

void set_u16( bytes &p, size_t at, uint16_t v )
{
    p[at] = static_cast<uint8_t>( v );
    p[at + 1] = static_cast<uint8_t>( v >> 8 );
}

void set_u32( bytes &p, size_t at, uint32_t v )
{
    set_u16( p, at, static_cast<uint16_t>( v ) );
    set_u16( p, at + 2, static_cast<uint16_t>( v >> 16 ) );
}

// Header field offsets (see coop_fragment.h).
constexpr size_t at_version = 0;
constexpr size_t at_id = 1;
constexpr size_t at_index = 5;
constexpr size_t at_count = 7;
constexpr size_t at_total = 9;

} // namespace

TEST_CASE( "coop_p18_fragment_limits_and_sizes", "[coop_p18][coop_p16c]" )
{
    const limits l = small_limits();
    REQUIRE( coop_fragment::limits_valid( l ) );
    CHECK( coop_fragment::chunk_size( l ) == 100 - coop_fragment::header_size );
    CHECK( coop_fragment::fragments_for( 0, l ) == 1 );
    CHECK( coop_fragment::fragments_for( 87, l ) == 1 );
    CHECK( coop_fragment::fragments_for( 88, l ) == 2 );
    // Derived fragment limit covers the largest allowed frame.
    CHECK( coop_fragment::fragment_limit( l ) == ( 64 * 1024 - 1 ) / 87 + 1 );
    limits too_small;
    too_small.max_packet_size = coop_fragment::header_size;     // no room for data
    CHECK_FALSE( coop_fragment::limits_valid( too_small ) );
    limits too_many;
    too_many.max_packet_size = coop_fragment::header_size + 1;
    too_many.max_frame_size = 1 << 20;          // over 65535 fragments
    CHECK_FALSE( coop_fragment::limits_valid( too_many ) );
    fragmenter f( too_small );
    CHECK_FALSE( f.split( test_frame( 10 ) ).has_value() );
    reassembler r( too_small );
    CHECK( r.feed( bytes( 40, 0 ) ).st == status::bad_limits );
}

// 1, 5
TEST_CASE( "coop_p18_one_fragment_reproduces_the_frame", "[coop_p18][coop_p16c]" )
{
    fragmenter f( small_limits() );
    reassembler r( small_limits() );
    const bytes frame = test_frame( 50 );
    const std::vector<bytes> p = split( f, frame );
    REQUIRE( p.size() == 1 );
    CHECK( p[0].size() == coop_fragment::header_size + 50 );
    CHECK( reassemble( r, p ) == frame );
    CHECK( r.pending_frames() == 0 );
}

// 2, 5
TEST_CASE( "coop_p18_small_frame_in_several_fragments", "[coop_p18][coop_p16c]" )
{
    fragmenter f( small_limits() );
    reassembler r( small_limits() );
    const bytes frame = test_frame( 200, 7 );
    const std::vector<bytes> p = split( f, frame );
    REQUIRE( p.size() == 3 );       // 87 + 87 + 26
    CHECK( p[0].size() == 100 );
    CHECK( p[2].size() == coop_fragment::header_size + 26 );
    CHECK( reassemble( r, p ) == frame );
}

// 3, 5, 19
TEST_CASE( "coop_p18_large_and_maximum_frames", "[coop_p18][coop_p16c]" )
{
    for( const size_t packet : {
             64, 512, 1170, 4096
         } ) {
        CAPTURE( packet );
        limits l;
        l.max_packet_size = packet;
        fragmenter f( l );
        reassembler r( l );
        // Largest supported frame: the protocol's 64 KiB.
        const bytes frame = test_frame( l.max_frame_size, static_cast<uint32_t>( packet ) );
        const std::vector<bytes> p = split( f, frame );
        CHECK( p.size() == coop_fragment::fragments_for( frame.size(), l ) );
        for( const bytes &one : p ) {
            CHECK( one.size() <= packet );
        }
        CHECK( reassemble( r, p ) == frame );
        // One byte over the maximum is refused by the sender.
        CHECK_FALSE( f.split( test_frame( l.max_frame_size + 1 ) ).has_value() );
    }
}

// 4
TEST_CASE( "coop_p18_frame_sizes_around_the_packet_size", "[coop_p18][coop_p16c]" )
{
    const limits l = small_limits();
    const size_t chunk = coop_fragment::chunk_size( l );
    fragmenter f( l );
    reassembler r( l );
    for( const size_t n : {
             chunk - 1, chunk, chunk + 1, 2 * chunk - 1, 2 * chunk, 2 * chunk + 1
         } ) {
        CAPTURE( n );
        const bytes frame = test_frame( n, static_cast<uint32_t>( n ) );
        const std::vector<bytes> p = split( f, frame );
        CHECK( p.size() == ( n + chunk - 1 ) / chunk );
        for( size_t i = 0; i + 1 < p.size(); ++i ) {
            CHECK( p[i].size() == l.max_packet_size );     // full packets
        }
        CHECK( reassemble( r, p ) == frame );
    }
}

// 6
TEST_CASE( "coop_p18_fragments_in_any_order", "[coop_p18][coop_p16c]" )
{
    fragmenter f( small_limits() );
    const bytes frame = test_frame( 1000, 99 );
    const std::vector<bytes> p = split( f, frame );
    REQUIRE( p.size() == 12 );
    // Reverse order, and a fixed shuffle.
    std::vector<bytes> reversed( p.rbegin(), p.rend() );
    reassembler r1( small_limits() );
    CHECK( reassemble( r1, reversed ) == frame );
    const std::vector<size_t> order = { 5, 0, 11, 3, 8, 1, 10, 2, 7, 4, 9, 6 };
    std::vector<bytes> shuffled;
    for( const size_t i : order ) {
        shuffled.push_back( p[i] );
    }
    reassembler r2( small_limits() );
    CHECK( reassemble( r2, shuffled ) == frame );
}

// 7
TEST_CASE( "coop_p18_duplicate_fragments", "[coop_p18][coop_p16c]" )
{
    fragmenter f( small_limits() );
    reassembler r( small_limits() );
    const bytes frame = test_frame( 300, 3 );
    const std::vector<bytes> p = split( f, frame );
    REQUIRE( p.size() == 4 );
    CHECK( r.feed( p[0] ).st == status::incomplete );
    // An identical repeat is harmless.
    CHECK( r.feed( p[0] ).st == status::duplicate );
    CHECK( r.feed( p[1] ).st == status::incomplete );
    CHECK( r.feed( p[2] ).st == status::incomplete );
    coop_fragment::result done = r.feed( p[3] );
    REQUIRE( done.st == status::complete );
    CHECK( done.frame == frame );
    // A late repeat after delivery does not open a new partial frame.
    CHECK( r.feed( p[1] ).st == status::duplicate );
    CHECK( r.pending_frames() == 0 );
    // A repeat with different data is an error and drops the partial frame.
    fragmenter f2( small_limits() );
    const std::vector<bytes> q = split( f2, test_frame( 300, 4 ) );
    reassembler r2( small_limits() );
    CHECK( r2.feed( q[0] ).st == status::incomplete );
    bytes forged = q[0];
    forged.back() ^= 0xff;
    CHECK( r2.feed( forged ).st == status::inconsistent );
    CHECK( r2.pending_frames() == 0 );
    CHECK( r2.pending_bytes() == 0 );
}

// 8, 20
TEST_CASE( "coop_p18_missing_fragment_never_delivers", "[coop_p18][coop_p16c]" )
{
    fragmenter f( small_limits() );
    reassembler r( small_limits() );
    const std::vector<bytes> p = split( f, test_frame( 400, 8 ) );
    REQUIRE( p.size() == 5 );
    for( size_t i = 0; i < p.size(); ++i ) {
        if( i != 2 ) {
            CHECK( r.feed( p[i] ).st == status::incomplete );
        }
    }
    CHECK( r.pending_frames() == 1 );
    CHECK( r.pending_bytes() == 400 );
    // The transport gives up on it (timeout, disconnect): clean discard.
    r.discard( p[0][at_id] | ( p[0][at_id + 1] << 8 ) );
    CHECK( r.pending_frames() == 0 );
    CHECK( r.pending_bytes() == 0 );
    // And the reassembler works normally afterwards.
    const bytes next = test_frame( 150, 9 );
    CHECK( reassemble( r, split( f, next ) ) == next );
}

// 9, 10, 11, 12, 13
TEST_CASE( "coop_p18_malformed_metadata_is_refused", "[coop_p18][coop_p16c]" )
{
    const limits l = small_limits();
    fragmenter f( l );
    const std::vector<bytes> p = split( f, test_frame( 300, 11 ) );
    REQUIRE( p.size() == 4 );
    reassembler r( l );
    const auto with = [&]( const std::function<void( bytes & )> &change ) {
        bytes x = p[1];
        change( x );
        return r.feed( x ).st;
    };
    // 12: truncated header and truncated data.
    CHECK( r.feed( bytes( p[1].begin(), p[1].begin() + 5 ) ).st == status::truncated );
    CHECK( r.feed( bytes() ).st == status::truncated );
    CHECK( r.feed( bytes( p[1].begin(), p[1].end() - 1 ) ).st == status::bad_length );
    // 13: unknown format version; data longer than its slot.
    CHECK( with( []( bytes & x ) {
        x[at_version] = 2;
    } ) == status::bad_version );
    CHECK( with( []( bytes & x ) {
        x.push_back( 0 );
    } ) == status::bad_length );
    // 9: index outside the fragment count.
    CHECK( with( []( bytes & x ) {
        set_u16( x, at_index, 4 );
    } ) == status::bad_index );
    CHECK( with( []( bytes & x ) {
        set_u16( x, at_index, 0xffff );
    } ) == status::bad_index );
    // 10: impossible fragment counts.
    CHECK( with( []( bytes & x ) {
        set_u16( x, at_count, 0 );
    } ) == status::bad_count );
    CHECK( with( []( bytes & x ) {
        set_u16( x, at_count, 3 );      // 300 bytes need 4 fragments
    } ) == status::count_mismatch );
    // 11: a total size that does not fit the fragment count.
    CHECK( with( []( bytes & x ) {
        set_u32( x, at_total, 100 );
    } ) == status::count_mismatch );
    // Nothing was stored for any of these.
    CHECK( r.pending_frames() == 0 );
    CHECK( r.pending_bytes() == 0 );
    // 11: a total size that changes between fragments of one frame.
    reassembler r2( l );
    CHECK( r2.feed( p[0] ).st == status::incomplete );
    bytes other = p[1];
    set_u32( other, at_total, 290 );    // still 4 fragments, different size
    CHECK( r2.feed( other ).st == status::inconsistent );
    CHECK( r2.pending_frames() == 0 );
}

// 14, 15: no allocation from untrusted size fields.
TEST_CASE( "coop_p18_oversized_claims_are_refused", "[coop_p18][coop_p16c]" )
{
    const limits l = small_limits();
    reassembler r( l );
    bytes forged( coop_fragment::header_size + coop_fragment::chunk_size( l ), 0x5a );
    forged[at_version] = coop_fragment::format_version;
    set_u32( forged, at_id, 77 );
    set_u16( forged, at_index, 0 );
    // A gigabyte frame.
    set_u16( forged, at_count, 0xffff );
    set_u32( forged, at_total, 1u << 30 );
    CHECK( r.feed( forged ).st == status::bad_count );
    // 15: more fragments than allowed, even with a plausible size.
    set_u16( forged, at_count, static_cast<uint16_t>( coop_fragment::fragment_limit( l ) + 1 ) );
    CHECK( r.feed( forged ).st == status::bad_count );
    // 14: a size above the frame limit with a count that fits it.
    limits big_chunks;
    big_chunks.max_packet_size = 60000;
    reassembler r2( big_chunks );
    bytes forged2( big_chunks.max_packet_size, 0x11 );
    forged2[at_version] = coop_fragment::format_version;
    set_u16( forged2, at_index, 0 );
    set_u16( forged2, at_count, 2 );
    set_u32( forged2, at_total, 100000 );   // over 64 KiB
    CHECK( r2.feed( forged2 ).st == status::frame_too_large );
    CHECK( r.pending_bytes() == 0 );
    CHECK( r2.pending_bytes() == 0 );
    // The sender refuses too many fragments as well.
    limits few = l;
    few.max_fragments = 3;
    fragmenter f( few );
    CHECK( f.split( test_frame( 3 * coop_fragment::chunk_size( few ) ) ).has_value() );
    CHECK_FALSE( f.split( test_frame( 3 * coop_fragment::chunk_size( few ) + 1 ) ).has_value() );
}

TEST_CASE( "coop_p18_reassembly_memory_is_bounded", "[coop_p18][coop_p16c]" )
{
    limits l = small_limits();
    l.max_pending_frames = 3;
    l.max_pending_bytes = 2000;
    fragmenter f( l );
    reassembler r( l );
    std::vector<std::vector<bytes>> frames;
    for( int i = 0; i < 4; ++i ) {
        frames.push_back( split( f, test_frame( 600, 20 + i ) ) );
    }
    // Three partial frames are held, a fourth is refused (frames limit).
    for( int i = 0; i < 3; ++i ) {
        CHECK( r.feed( frames[i][0] ).st == status::incomplete );
    }
    CHECK( r.pending_bytes() == 1800 );
    CHECK( r.feed( frames[3][0] ).st == status::too_many_pending );
    // Bytes limit: with room for frames but not bytes.
    limits l2 = l;
    l2.max_pending_frames = 10;
    reassembler r2( l2 );
    for( int i = 0; i < 3; ++i ) {
        CHECK( r2.feed( frames[i][0] ).st == status::incomplete );
    }
    CHECK( r2.feed( frames[3][0] ).st == status::too_many_pending );      // 2400 > 2000
    // Completing one frame frees its room.
    for( size_t k = 1; k < frames[0].size(); ++k ) {
        r2.feed( frames[0][k] );
    }
    CHECK( r2.pending_bytes() == 1200 );
    CHECK( r2.feed( frames[3][0] ).st == status::incomplete );
    // reset() drops everything.
    r2.reset();
    CHECK( r2.pending_frames() == 0 );
    CHECK( r2.pending_bytes() == 0 );
}

// 16
TEST_CASE( "coop_p18_interleaved_frames_do_not_interfere", "[coop_p18][coop_p16c]" )
{
    fragmenter f( small_limits() );
    reassembler r( small_limits() );
    const bytes a = test_frame( 500, 31 );
    const bytes b = test_frame( 260, 32 );
    const bytes c = test_frame( 40, 33 );
    const std::vector<bytes> pa = split( f, a );
    const std::vector<bytes> pb = split( f, b );
    const std::vector<bytes> pc = split( f, c );
    std::map<uint32_t, bytes> done;
    const auto feed = [&]( const bytes & packet ) {
        coop_fragment::result res = r.feed( packet );
        REQUIRE( res.st != status::inconsistent );
        if( res.st == status::complete ) {
            done[res.message_id] = res.frame;
        }
    };
    // Interleave: b's fragments between a's, c in the middle.
    for( size_t i = 0; i < std::max( pa.size(), pb.size() ); ++i ) {
        if( i < pb.size() ) {
            feed( pb[pb.size() - 1 - i] );
        }
        if( i == 2 ) {
            feed( pc[0] );
        }
        if( i < pa.size() ) {
            feed( pa[i] );
        }
    }
    REQUIRE( done.size() == 3 );
    CHECK( done[1] == a );
    CHECK( done[2] == b );
    CHECK( done[3] == c );
}

// 17
TEST_CASE( "coop_p18_peers_have_independent_reassembly", "[coop_p18][coop_p16c]" )
{
    // Two senders both start at message id 1: one reassembler per peer.
    fragmenter from_a( small_limits() );
    fragmenter from_b( small_limits() );
    reassembler at_a( small_limits() );
    reassembler at_b( small_limits() );
    const bytes a = test_frame( 300, 41 );
    const bytes b = test_frame( 300, 42 );
    const std::vector<bytes> pa = split( from_a, a );
    const std::vector<bytes> pb = split( from_b, b );
    REQUIRE( pa[0][at_id] == pb[0][at_id] );    // same ids
    coop_fragment::result ra;
    coop_fragment::result rb;
    for( size_t i = 0; i < pa.size(); ++i ) {
        ra = at_a.feed( pa[i] );
        rb = at_b.feed( pb[i] );
    }
    REQUIRE( ra.st == status::complete );
    REQUIRE( rb.st == status::complete );
    CHECK( ra.frame == a );
    CHECK( rb.frame == b );
    // Feeding peer B's fragment into peer A's state is caught, not merged.
    reassembler mixed( small_limits() );
    CHECK( mixed.feed( pa[0] ).st == status::incomplete );
    CHECK( mixed.feed( pb[0] ).st == status::inconsistent );
}

// 18
TEST_CASE( "coop_p18_empty_frame", "[coop_p18][coop_p16c]" )
{
    // An empty frame is one fragment with no data; it arrives as an empty
    // frame (the co-op protocol itself never sends one: peek_type refuses it).
    fragmenter f( small_limits() );
    reassembler r( small_limits() );
    const std::vector<bytes> p = split( f, bytes() );
    REQUIRE( p.size() == 1 );
    CHECK( p[0].size() == coop_fragment::header_size );
    coop_fragment::result res = r.feed( p[0] );
    CHECK( res.st == status::complete );
    CHECK( res.frame.empty() );
    // A forged empty frame claiming two fragments is refused.
    bytes forged = p[0];
    set_u16( forged, at_count, 2 );
    CHECK( r.feed( forged ).st == status::count_mismatch );
}

TEST_CASE( "coop_p18_message_ids_wrap", "[coop_p18][coop_p16c]" )
{
    // Many frames through one pair: ids increase, nothing is held, and a
    // late duplicate of a recent frame is still recognised.
    fragmenter f( small_limits() );
    reassembler r( small_limits() );
    std::vector<bytes> last;
    for( uint32_t i = 0; i < 300; ++i ) {
        const bytes frame = test_frame( 50 + i % 200, i );
        last = split( f, frame );
        CHECK( reassemble( r, last ) == frame );
    }
    CHECK( f.next_message_id() == 301 );
    CHECK( r.pending_frames() == 0 );
    CHECK( r.feed( last.front() ).st == status::duplicate );
}

// ---- end to end: the co-op session over a small-packet transport ----

namespace
{

using coop_net::peer_id;
using coop_net::transport;
using coop_net::transport_event;
using coop_net::transport_event_kind;

// A transport whose frames go through the fragmenter as packets of at most
// `packet` bytes on an inner transport, and come back whole: what the EOS
// transport will do (M2), here over the in-memory loopback.
class fragmenting_transport : public transport
{
    public:
        fragmenting_transport( transport &inner, const limits &l ) : inner( inner ), lim( l ),
            out( l ) {}
        bool send( peer_id peer, const bytes &frame ) override {
            std::optional<std::vector<bytes>> packets = out.split( frame );
            if( !packets ) {
                return false;
            }
            for( const bytes &p : *packets ) {
                largest_packet = std::max( largest_packet, p.size() );
                ++packets_sent;
                if( !inner.send( peer, p ) ) {
                    return false;
                }
            }
            return true;
        }
        std::vector<transport_event> poll() override {
            std::vector<transport_event> events;
            for( transport_event &ev : inner.poll() ) {
                if( ev.kind != transport_event_kind::message ) {
                    if( ev.kind == transport_event_kind::disconnected ) {
                        in.erase( ev.peer );
                    }
                    events.push_back( std::move( ev ) );
                    continue;
                }
                auto it = in.find( ev.peer );
                if( it == in.end() ) {
                    it = in.emplace( ev.peer, reassembler( lim ) ).first;
                }
                coop_fragment::result r = it->second.feed( ev.data );
                if( r.st == status::complete ) {
                    ev.data = std::move( r.frame );
                    events.push_back( std::move( ev ) );
                } else if( r.st != status::incomplete && r.st != status::duplicate ) {
                    ++refused;
                }
            }
            return events;
        }
        void disconnect( peer_id peer ) override {
            inner.disconnect( peer );
        }
        bool is_open( peer_id peer ) const override {
            return inner.is_open( peer );
        }
        size_t largest_packet = 0;
        size_t packets_sent = 0;
        size_t refused = 0;
    private:
        transport &inner;
        limits lim;
        fragmenter out;
        std::map<peer_id, reassembler> in;
};

class idle_host : public coop_clock::intent_provider
{
    public:
        coop_clock::action_result act( avatar & ) override {
            return coop_clock::action_result::idle;
        }
};

class fixed_time : public coop_clock::time_source
{
    public:
        coop_clock::time_point t = coop_clock::time_point( std::chrono::seconds( 1000 ) );
        coop_clock::time_point now() override {
            return t;
        }
        void sleep_until( coop_clock::time_point until ) override {
            t = std::max( t, until );
        }
};

} // namespace

TEST_CASE( "coop_p18_session_runs_unchanged_over_fragmented_packets", "[coop_p18][coop_p16c]" )
{
    fixed_time time;
    idle_host host_input;
    override_option no_autosave{ "AUTOSAVE", "false" };
    clear_avatar();
    clear_map();
    set_time_to_day();
    coop_players::clear();
    coop_ui::clear_inboxes();
    coop_events::reset_stats();
    coop_clock::config c;
    c.enabled = true;
    c.real_hours_per_day = 24.0;
    c.ticks_per_turn = 10;
    c.solo_fast_forward = false;
    c.per_tick_creatures = false;
    coop_clock::set_config_override( c );
    coop_clock::set_time_source( &time );
    coop_clock::set_intent_provider( &host_input );
    coop_clock::reset();
    coop_mode::reset();
    get_avatar().set_moves( 0 );

    limits l;
    l.max_packet_size = 200;        // far below most protocol frames
    coop_net::loopback_hub hub;
    fragmenting_transport host_t( hub.host(), l );
    fragmenting_transport client_t( hub.connect_client(), l );
    coop_session::host_config cfg;
    cfg.make_character = []( int ) {
        npc &guy = spawn_npc( get_avatar().pos_bub().xy() + point_rel_ms( 0, 4 ), "test_talker" );
        guy.set_attitude( NPCATT_NULL );
        const tripoint_abs_ms at = guy.pos_abs();
        clear_character( guy );
        guy.setpos( at, false );
        return &guy;
    };
    {
        coop_session::host_session host( host_t, cfg );
        host.start();
        coop_net::hello_msg h;
        h.build = coop_session::local_build_id();
        h.content_hash = coop_session::local_content_hash();
        h.name = "p2";
        h.flags = coop_net::hello_want_map;     // large map-chunk frames too
        coop_session::bot_client bot( client_t, h );
        const auto turn = [&]() {
            bot.pump();
            g->do_turn();
            bot.pump();
        };
        for( int t = 0; t < 4; ++t ) {
            turn();
        }
        REQUIRE( bot.welcomed() );
        CHECK( bot.slot == 2 );
        REQUIRE( bot.last_state );
        CHECK( bot.chunks_received > 0 );
        // Frames far larger than one packet arrived whole and decoded.
        CHECK( host_t.largest_packet <= l.max_packet_size );
        CHECK( host_t.packets_sent > bot.states_received );
        CHECK( bot.malformed == 0 );
        CHECK( host_t.refused == 0 );
        CHECK( client_t.refused == 0 );
        // Gameplay is unchanged: a move is executed and reported.
        Character &me = *coop_players::find_player( bot.slot );
        const tripoint_abs_ms from = me.pos_abs();
        bot.send_move( 1, 0 );
        for( int t = 0; t < 3; ++t ) {
            turn();
        }
        CHECK( me.pos_abs() == from + tripoint_rel_ms( 1, 0, 0 ) );
        REQUIRE_FALSE( bot.results.empty() );
        CHECK( bot.results.back().status == coop_net::input_status::applied );
        host.stop();
    }
    coop_players::set_tick_hooks( nullptr, nullptr );
    coop_players::set_turn_end_hook( nullptr );
    coop_players::set_between_ticks_hook( nullptr );
    coop_ui::set_sink( nullptr );
    coop_players::clear();
    coop_clock::set_intent_provider( nullptr );
    coop_clock::set_time_source( nullptr );
    coop_clock::set_config_override( std::nullopt );
    coop_clock::reset();
    coop_mode::reset();
    clear_map();
}
