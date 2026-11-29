// Co-op transport self-test: exercises the TCP backend of coop_net (Winsock
// on Windows, POSIX sockets elsewhere) without the game. Links only
// src/coop_net.cpp.
//
// Build (Linux):   g++ -std=c++17 -O2 -Isrc tools/coop_client/coop_net_selftest.cpp src/coop_net.cpp -o coop_net_selftest
// Build (Windows, MinGW): g++ -std=c++17 -O2 -Isrc tools/coop_client/coop_net_selftest.cpp src/coop_net.cpp -lws2_32 -o coop_net_selftest.exe
// Build (Windows, MSVC):  cl /std:c++17 /EHsc /O2 /Isrc tools\coop_client\coop_net_selftest.cpp src\coop_net.cpp
//
// Usage:
//   coop_net_selftest                     all local checks (127.0.0.1)
//   coop_net_selftest host <bind> <port>  LAN: wait for one client, echo
//   coop_net_selftest client <ip> <port>  LAN: connect, exchange, report
// Exit code 0 = all checks passed.

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <thread>
#include <vector>

#include "coop_net.h"

using namespace coop_net;
using clock_type = std::chrono::steady_clock;

namespace
{

int failures = 0;

void check( bool ok, const char *what )
{
    std::printf( "%s  %s\n", ok ? "PASS" : "FAIL", what );
    std::fflush( stdout );
    if( !ok ) {
        ++failures;
    }
}

bytes make_frame( size_t n, uint8_t seed )
{
    bytes b( n );
    for( size_t i = 0; i < n; ++i ) {
        b[i] = static_cast<uint8_t>( seed + i * 7 );
    }
    return b;
}

// Polls both ends until `done` or the time limit.
bool pump_until( transport &a, transport *b, std::vector<transport_event> &a_events,
                 std::vector<transport_event> &b_events, const std::function<bool()> &done,
                 int timeout_ms = 5000 )
{
    const auto end = clock_type::now() + std::chrono::milliseconds( timeout_ms );
    while( clock_type::now() < end ) {
        for( transport_event &e : a.poll() ) {
            a_events.push_back( std::move( e ) );
        }
        if( b != nullptr ) {
            for( transport_event &e : b->poll() ) {
                b_events.push_back( std::move( e ) );
            }
        }
        if( done() ) {
            return true;
        }
        std::this_thread::sleep_for( std::chrono::milliseconds( 1 ) );
    }
    return done();
}

size_t count_kind( const std::vector<transport_event> &ev, transport_event_kind k )
{
    size_t n = 0;
    for( const transport_event &e : ev ) {
        n += e.kind == k ? 1 : 0;
    }
    return n;
}

int run_local()
{
    tcp_host_transport host( 0, "127.0.0.1" );
    check( host.listening(), "host listens on 127.0.0.1 (any free port)" );
    check( host.port() != 0, "host reports its port" );
    if( !host.listening() ) {
        return 1;
    }
    const uint16_t port = host.port();

    // A second listener on the same port must fail (exclusive use).
    {
        tcp_host_transport clash( port, "127.0.0.1" );
        check( !clash.listening(), "a second listener on the same port is refused" );
    }

    tcp_client_transport client( "127.0.0.1", port );
    check( client.connected(), "client connects to 127.0.0.1" );
    std::vector<transport_event> h;
    std::vector<transport_event> c;
    check( pump_until( host, &client, h, c, [&]() {
        return count_kind( h, transport_event_kind::connected ) == 1 &&
               count_kind( c, transport_event_kind::connected ) == 1;
    } ), "both ends report the connection" );
    const peer_id peer = h.empty() ? 0 : h.front().peer;

    // Small frames both ways, in order.
    for( int i = 0; i < 200; ++i ) {
        client.send( 0, make_frame( 16, static_cast<uint8_t>( i ) ) );
        host.send( peer, make_frame( 24, static_cast<uint8_t>( i ) ) );
    }
    h.clear();
    c.clear();
    check( pump_until( host, &client, h, c, [&]() {
        return count_kind( h, transport_event_kind::message ) == 200 &&
               count_kind( c, transport_event_kind::message ) == 200;
    } ), "200 small frames arrive at each end" );
    bool ordered = true;
    for( size_t i = 0; i < h.size(); ++i ) {
        ordered = ordered && h[i].data == make_frame( 16, static_cast<uint8_t>( i ) );
    }
    for( size_t i = 0; i < c.size(); ++i ) {
        ordered = ordered && c[i].data == make_frame( 24, static_cast<uint8_t>( i ) );
    }
    check( ordered, "frames arrive complete and in order" );

    // Large frames: partial non-blocking writes and reads.
    const bytes big = make_frame( max_frame_size, 3 );
    for( int i = 0; i < 20; ++i ) {
        host.send( peer, big );
    }
    c.clear();
    h.clear();
    check( pump_until( host, &client, h, c, [&]() {
        return count_kind( c, transport_event_kind::message ) == 20;
    }, 15000 ), "20 frames of 64 KiB arrive (1.3 MB, partial writes)" );
    bool intact = true;
    for( const transport_event &e : c ) {
        intact = intact && e.data == big;
    }
    check( intact, "large frames arrive intact" );
    check( !host.send( peer, make_frame( max_frame_size + 1, 0 ) ), "an oversized frame is refused" );

    // Host name resolution.
    {
        tcp_client_transport by_name( "localhost", port );
        check( by_name.connected(), "client connects to \"localhost\"" );
        h.clear();
        c.clear();
        pump_until( host, nullptr, h, c, [&]() {
            return count_kind( h, transport_event_kind::connected ) == 1;
        } );
        check( count_kind( h, transport_event_kind::connected ) == 1, "host accepts the second client" );
    }
    // The by-name client was destroyed: the host sees it leave.
    h.clear();
    check( pump_until( host, nullptr, h, c, [&]() {
        return count_kind( h, transport_event_kind::disconnected ) == 1;
    } ), "host notices a client that closed" );

    // The host closes the first client: the client notices.
    host.disconnect( peer );
    c.clear();
    check( pump_until( client, nullptr, c, h, [&]() {
        return count_kind( c, transport_event_kind::disconnected ) == 1;
    } ), "client notices that the host closed the connection" );
    check( !client.send( 0, make_frame( 8, 0 ) ) || !client.is_open( 0 ),
           "sending after the host closed does not crash" );

    // Nobody listening: a quick, clean failure.
    {
        tcp_host_transport probe( 0, "127.0.0.1" );
        const uint16_t free_port = probe.port();
        // probe goes away here, so free_port has no listener.
        ( void )free_port;
    }
    const auto t0 = clock_type::now();
    tcp_client_transport nobody( "127.0.0.1", 1 );
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>( clock_type::now() -
                    t0 ).count();
    check( !nobody.connected(), "connecting to a port with no listener fails" );
    check( ms < 6000, "and fails within the 5 s connect limit" );
    tcp_client_transport bad_name( "no-such-host.invalid", port );
    check( !bad_name.connected(), "an unresolvable host name fails cleanly" );

    std::printf( "%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures,
                 failures == 1 ? "" : "s" );
    return failures == 0 ? 0 : 1;
}

int run_host( const std::string &bind, int port )
{
    tcp_host_transport host( static_cast<uint16_t>( port ), bind );
    check( host.listening(), ( "listening on " + bind + ":" + std::to_string( port ) ).c_str() );
    if( !host.listening() ) {
        return 1;
    }
    std::printf( "waiting up to 120 s for a client...\n" );
    std::fflush( stdout );
    std::vector<transport_event> h;
    std::vector<transport_event> none;
    const bool got = pump_until( host, nullptr, h, none, [&]() {
        return count_kind( h, transport_event_kind::message ) >= 50;
    }, 120000 );
    check( got, "received 50 frames from the client" );
    for( const transport_event &e : h ) {
        if( e.kind == transport_event_kind::message ) {
            host.send( e.peer, e.data );    // echo
        }
    }
    pump_until( host, nullptr, h, none, [&]() {
        return count_kind( h, transport_event_kind::disconnected ) >= 1;
    }, 10000 );
    return failures == 0 ? 0 : 1;
}

int run_client( const std::string &ip, int port )
{
    const auto t0 = clock_type::now();
    tcp_client_transport client( ip, static_cast<uint16_t>( port ) );
    check( client.connected(), ( "connected to " + ip + ":" + std::to_string( port ) ).c_str() );
    if( !client.connected() ) {
        return 1;
    }
    for( int i = 0; i < 50; ++i ) {
        client.send( 0, make_frame( 1000, static_cast<uint8_t>( i ) ) );
    }
    std::vector<transport_event> c;
    std::vector<transport_event> none;
    const bool echoed = pump_until( client, nullptr, c, none, [&]() {
        return count_kind( c, transport_event_kind::message ) == 50;
    }, 15000 );
    check( echoed, "50 frames echoed back by the host" );
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>( clock_type::now() -
                    t0 ).count();
    std::printf( "round trip of 50 kB took %lld ms\n", static_cast<long long>( ms ) );
    client.disconnect( 0 );
    return failures == 0 ? 0 : 1;
}

} // namespace

int main( int argc, char **argv )
{
    if( argc == 4 && std::strcmp( argv[1], "host" ) == 0 ) {
        return run_host( argv[2], std::atoi( argv[3] ) );
    }
    if( argc == 4 && std::strcmp( argv[1], "client" ) == 0 ) {
        return run_client( argv[2], std::atoi( argv[3] ) );
    }
    if( argc != 1 ) {
        std::printf( "usage: coop_net_selftest [host <bind> <port> | client <ip> <port>]\n" );
        return 2;
    }
    return run_local();
}
