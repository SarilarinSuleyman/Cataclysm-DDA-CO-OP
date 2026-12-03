#include "coop_fragment.h"

#include <algorithm>
#include <limits>

namespace coop_fragment
{

namespace
{

// Recently delivered message ids remembered per reassembler.
constexpr size_t delivered_memory = 64;

void put_u16( bytes &b, uint16_t v )
{
    b.push_back( static_cast<uint8_t>( v ) );
    b.push_back( static_cast<uint8_t>( v >> 8 ) );
}

void put_u32( bytes &b, uint32_t v )
{
    put_u16( b, static_cast<uint16_t>( v ) );
    put_u16( b, static_cast<uint16_t>( v >> 16 ) );
}

uint16_t get_u16( const bytes &b, size_t at )
{
    return static_cast<uint16_t>( b[at] | ( b[at + 1] << 8 ) );
}

uint32_t get_u32( const bytes &b, size_t at )
{
    return static_cast<uint32_t>( get_u16( b, at ) ) |
           ( static_cast<uint32_t>( get_u16( b, at + 2 ) ) << 16 );
}

} // namespace

size_t chunk_size( const limits &l )
{
    return l.max_packet_size > header_size ? l.max_packet_size - header_size : 0;
}

size_t fragments_for( size_t frame_size, const limits &l )
{
    const size_t chunk = chunk_size( l );
    if( chunk == 0 ) {
        return 0;
    }
    if( frame_size == 0 ) {
        return 1;
    }
    return ( frame_size - 1 ) / chunk + 1;
}

size_t fragment_limit( const limits &l )
{
    return l.max_fragments != 0 ? l.max_fragments : fragments_for( l.max_frame_size, l );
}

bool limits_valid( const limits &l )
{
    const size_t limit = fragment_limit( l );
    return chunk_size( l ) > 0 &&
           l.max_frame_size <= std::numeric_limits<uint32_t>::max() &&
           limit >= 1 && limit <= std::numeric_limits<uint16_t>::max() &&
           l.max_pending_frames >= 1;
}

fragmenter::fragmenter( const limits &l ) : lim( l ) {}

std::optional<std::vector<bytes>> fragmenter::split( const bytes &frame )
{
    if( !limits_valid( lim ) || frame.size() > lim.max_frame_size ) {
        return std::nullopt;
    }
    const size_t count = fragments_for( frame.size(), lim );
    if( count > fragment_limit( lim ) ) {
        return std::nullopt;
    }
    const size_t chunk = chunk_size( lim );
    const uint32_t id = next_id++;
    std::vector<bytes> out;
    out.reserve( count );
    for( size_t i = 0; i < count; ++i ) {
        const size_t from = i * chunk;
        const size_t n = std::min( chunk, frame.size() - from );
        bytes p;
        p.reserve( header_size + n );
        p.push_back( format_version );
        put_u32( p, id );
        put_u16( p, static_cast<uint16_t>( i ) );
        put_u16( p, static_cast<uint16_t>( count ) );
        put_u32( p, static_cast<uint32_t>( frame.size() ) );
        p.insert( p.end(), frame.begin() + from, frame.begin() + from + n );
        out.push_back( std::move( p ) );
    }
    return out;
}

const char *status_name( status s )
{
    switch( s ) {
        case status::incomplete:
            return "incomplete";
        case status::complete:
            return "complete";
        case status::duplicate:
            return "duplicate";
        case status::truncated:
            return "truncated";
        case status::bad_version:
            return "bad_version";
        case status::bad_count:
            return "bad_count";
        case status::bad_index:
            return "bad_index";
        case status::frame_too_large:
            return "frame_too_large";
        case status::count_mismatch:
            return "count_mismatch";
        case status::bad_length:
            return "bad_length";
        case status::inconsistent:
            return "inconsistent";
        case status::too_many_pending:
            return "too_many_pending";
        case status::bad_limits:
            return "bad_limits";
    }
    return "unknown";
}

reassembler::reassembler( const limits &l ) : lim( l ) {}

bool reassembler::was_delivered( uint32_t id ) const
{
    return std::find( delivered.begin(), delivered.end(), id ) != delivered.end();
}

void reassembler::remember_delivered( uint32_t id )
{
    if( delivered.size() < delivered_memory ) {
        delivered.push_back( id );
    } else {
        delivered[delivered_next] = id;
        delivered_next = ( delivered_next + 1 ) % delivered_memory;
    }
}

void reassembler::discard( uint32_t message_id )
{
    auto it = pending.find( message_id );
    if( it != pending.end() ) {
        held_bytes -= it->second.data.size();
        pending.erase( it );
    }
}

void reassembler::reset()
{
    pending.clear();
    held_bytes = 0;
    delivered.clear();
    delivered_next = 0;
}

result reassembler::feed( const bytes &packet )
{
    result r;
    if( !limits_valid( lim ) ) {
        r.st = status::bad_limits;
        return r;
    }
    // Everything below is checked before anything is allocated.
    if( packet.size() < header_size ) {
        r.st = status::truncated;
        return r;
    }
    if( packet[0] != format_version ) {
        r.st = status::bad_version;
        return r;
    }
    const uint32_t id = get_u32( packet, 1 );
    const uint16_t index = get_u16( packet, 5 );
    const uint16_t count = get_u16( packet, 7 );
    const uint32_t total = get_u32( packet, 9 );
    r.message_id = id;
    if( count == 0 || count > fragment_limit( lim ) ) {
        r.st = status::bad_count;
        return r;
    }
    if( index >= count ) {
        r.st = status::bad_index;
        return r;
    }
    if( total > lim.max_frame_size ) {
        r.st = status::frame_too_large;
        return r;
    }
    if( fragments_for( total, lim ) != count ) {
        r.st = status::count_mismatch;
        return r;
    }
    const size_t chunk = chunk_size( lim );
    const size_t offset = static_cast<size_t>( index ) * chunk;
    const size_t expected = index + 1 < count ? chunk : total - offset;
    const size_t length = packet.size() - header_size;
    if( length != expected ) {
        r.st = status::bad_length;
        return r;
    }
    if( was_delivered( id ) ) {
        r.st = status::duplicate;
        return r;
    }
    const auto data_begin = packet.begin() + header_size;
    if( count == 1 ) {
        // The whole frame in one packet: nothing to hold.
        r.frame.assign( data_begin, packet.end() );
        r.st = status::complete;
        remember_delivered( id );
        return r;
    }
    auto it = pending.find( id );
    if( it == pending.end() ) {
        if( pending.size() >= lim.max_pending_frames ||
            held_bytes + total > lim.max_pending_bytes ) {
            r.st = status::too_many_pending;
            return r;
        }
        partial p;
        p.count = count;
        p.total = total;
        p.have.assign( count, false );
        p.data.assign( total, 0 );
        held_bytes += total;
        it = pending.emplace( id, std::move( p ) ).first;
    }
    partial &p = it->second;
    if( p.count != count || p.total != total ) {
        discard( id );
        r.st = status::inconsistent;
        return r;
    }
    if( p.have[index] ) {
        if( !std::equal( data_begin, packet.end(), p.data.begin() + offset ) ) {
            discard( id );
            r.st = status::inconsistent;
            return r;
        }
        r.st = status::duplicate;
        return r;
    }
    std::copy( data_begin, packet.end(), p.data.begin() + offset );
    p.have[index] = true;
    ++p.received;
    if( p.received < p.count ) {
        r.st = status::incomplete;
        return r;
    }
    r.frame = std::move( p.data );
    r.st = status::complete;
    held_bytes -= total;
    pending.erase( it );
    remember_delivered( id );
    return r;
}

} // namespace coop_fragment
