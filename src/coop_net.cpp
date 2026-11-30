#include "coop_net.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <mutex>
#include <utility>

// Sockets: one implementation for both platforms behind a small layer
// (socket handle, last error, non-blocking mode, close). Windows uses
// Winsock 2 (ws2_32); everything else uses POSIX sockets.
#if defined(_WIN32)
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#if defined(_MSC_VER)
#pragma comment(lib, "Ws2_32.lib")
#endif
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace coop_net
{

// ===========================================================================
// Loopback backend
// ===========================================================================

namespace
{

class loopback_endpoint : public transport
{
    public:
        std::deque<transport_event> inbox;
        // For a client endpoint: hub and own peer id. For the host: hub only.
        loopback_hub *hub = nullptr;
        bool is_host = false;
        peer_id self = 0;
        bool closed = false;
        std::map<peer_id, bool> open_peers;   // host side
        loopback_endpoint *host_ep = nullptr; // client side
        std::map<peer_id, loopback_endpoint *> clients; // host side

        bool send( peer_id peer, const bytes &frame ) override {
            if( frame.size() > max_frame_size ) {
                return false;
            }
            loopback_endpoint *to = nullptr;
            peer_id from = 0;
            if( is_host ) {
                auto it = clients.find( peer );
                if( it == clients.end() || !open_peers[peer] ) {
                    return false;
                }
                to = it->second;
            } else {
                if( closed || host_ep == nullptr ) {
                    return false;
                }
                to = host_ep;
                from = self;
            }
            transport_event e;
            e.kind = transport_event_kind::message;
            e.peer = from;
            e.data = frame;
            to->inbox.push_back( std::move( e ) );
            counts.frames_sent++;
            counts.bytes_sent += frame.size();
            return true;
        }

        std::vector<transport_event> poll() override {
            std::vector<transport_event> out( inbox.begin(), inbox.end() );
            inbox.clear();
            for( const transport_event &e : out ) {
                if( e.kind == transport_event_kind::message ) {
                    counts.frames_received++;
                    counts.bytes_received += e.data.size();
                }
            }
            return out;
        }

        void disconnect( peer_id peer ) override {
            transport_event e;
            e.kind = transport_event_kind::disconnected;
            if( is_host ) {
                auto it = clients.find( peer );
                if( it == clients.end() || !open_peers[peer] ) {
                    return;
                }
                open_peers[peer] = false;
                it->second->closed = true;
                e.peer = 0;
                it->second->inbox.push_back( e );
            } else {
                if( closed ) {
                    return;
                }
                closed = true;
                host_ep->open_peers[self] = false;
                e.peer = self;
                host_ep->inbox.push_back( e );
            }
        }

        bool is_open( peer_id peer ) const override {
            if( is_host ) {
                auto it = open_peers.find( peer );
                return it != open_peers.end() && it->second;
            }
            return !closed;
        }
};

} // namespace

class loopback_hub::impl
{
    public:
        loopback_endpoint host_ep;
        std::vector<std::unique_ptr<loopback_endpoint>> clients;
};

loopback_hub::loopback_hub() : p( std::make_unique<impl>() )
{
    p->host_ep.is_host = true;
    p->host_ep.hub = this;
}

loopback_hub::~loopback_hub() = default;

transport &loopback_hub::host()
{
    return p->host_ep;
}

transport &loopback_hub::connect_client()
{
    auto c = std::make_unique<loopback_endpoint>();
    c->hub = this;
    c->self = static_cast<peer_id>( p->clients.size() + 1 );
    c->host_ep = &p->host_ep;
    p->host_ep.clients[c->self] = c.get();
    p->host_ep.open_peers[c->self] = true;
    transport_event e;
    e.kind = transport_event_kind::connected;
    e.peer = c->self;
    p->host_ep.inbox.push_back( e );
    e.peer = 0;
    c->inbox.push_back( e );
    p->clients.push_back( std::move( c ) );
    return *p->clients.back();
}

size_t loopback_hub::client_count() const
{
    return p->clients.size();
}

transport &loopback_hub::client( size_t index )
{
    return *p->clients.at( index );
}

// ===========================================================================
// TCP backend
// ===========================================================================


namespace
{

#if defined(_WIN32)
using socket_handle = SOCKET;
const socket_handle no_socket = INVALID_SOCKET;
using io_size = int;

int last_error()
{
    return WSAGetLastError();
}

bool would_block( int e )
{
    return e == WSAEWOULDBLOCK || e == WSAEINTR;
}

bool connect_in_progress( int e )
{
    return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS;
}

void close_socket( socket_handle fd )
{
    ::closesocket( fd );
}

void set_blocking_mode( socket_handle fd, bool nonblocking )
{
    u_long mode = nonblocking ? 1 : 0;
    ::ioctlsocket( fd, FIONBIO, &mode );
}

// Winsock must be started before any socket call and stopped after the last
// one: every transport holds a reference for its lifetime.
class socket_library
{
    public:
        socket_library() {
            std::lock_guard<std::mutex> lock( mutex() );
            if( users()++ == 0 ) {
                WSADATA data;
                ok() = WSAStartup( MAKEWORD( 2, 2 ), &data ) == 0;
            }
        }
        ~socket_library() {
            std::lock_guard<std::mutex> lock( mutex() );
            if( --users() == 0 && ok() ) {
                WSACleanup();
                ok() = false;
            }
        }
        socket_library( const socket_library & ) = delete;
        socket_library &operator=( const socket_library & ) = delete;
        bool ready() const {
            return ok();
        }
    private:
        static std::mutex &mutex() {
            static std::mutex m;
            return m;
        }
        static int &users() {
            static int n = 0;
            return n;
        }
        static bool &ok() {
            static bool b = false;
            return b;
        }
};

// Windows sends no SIGPIPE; there is no send flag for it.
constexpr int send_flags = 0;
#else
using socket_handle = int;
const socket_handle no_socket = -1;
using io_size = size_t;

int last_error()
{
    return errno;
}

bool would_block( int e )
{
#if EAGAIN != EWOULDBLOCK
    if( e == EWOULDBLOCK ) {
        return true;
    }
#endif
    return e == EAGAIN || e == EINTR;
}

bool connect_in_progress( int e )
{
    return e == EINPROGRESS || e == EINTR;
}

void close_socket( socket_handle fd )
{
    ::close( fd );
}

void set_blocking_mode( socket_handle fd, bool nonblocking )
{
    const int flags = fcntl( fd, F_GETFL, 0 );
    fcntl( fd, F_SETFL, nonblocking ? ( flags | O_NONBLOCK ) : ( flags & ~O_NONBLOCK ) );
}

class socket_library
{
    public:
        bool ready() const {
            return true;
        }
};

// A peer that closed must not kill the game with SIGPIPE.
#if defined(MSG_NOSIGNAL)
constexpr int send_flags = MSG_NOSIGNAL;
#else
constexpr int send_flags = 0;
#endif
#endif

void set_nonblocking( socket_handle fd )
{
    set_blocking_mode( fd, true );
    int one = 1;
    setsockopt( fd, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char *>( &one ), sizeof( one ) );
#if defined(SO_NOSIGPIPE)
    setsockopt( fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof( one ) );
#endif
}

struct tcp_stream {
    socket_handle fd = no_socket;
    bool open = false;
    bytes in;
    bytes out;

    // Appends a length-prefixed frame to the output buffer.
    void queue( const bytes &frame ) {
        const uint32_t n = static_cast<uint32_t>( frame.size() );
        out.push_back( static_cast<uint8_t>( n >> 24 ) );
        out.push_back( static_cast<uint8_t>( n >> 16 ) );
        out.push_back( static_cast<uint8_t>( n >> 8 ) );
        out.push_back( static_cast<uint8_t>( n ) );
        out.insert( out.end(), frame.begin(), frame.end() );
    }

    // Returns false when the connection failed.
    bool flush() {
        while( open && !out.empty() ) {
            const io_size chunk = static_cast<io_size>( std::min<size_t>( out.size(), 1 << 20 ) );
            const auto w = ::send( fd, reinterpret_cast<const char *>( out.data() ), chunk, send_flags );
            if( w > 0 ) {
                out.erase( out.begin(), out.begin() + w );
            } else if( w < 0 && would_block( last_error() ) ) {
                return true;
            } else {
                return false;
            }
        }
        return true;
    }

    // Reads what is available and extracts complete frames. Returns false
    // when the connection closed or a frame is oversized (malformed).
    bool read_frames( std::vector<bytes> &frames ) {
        uint8_t buf[4096];
        while( open ) {
            const auto r = ::recv( fd, reinterpret_cast<char *>( buf ), static_cast<io_size>( sizeof( buf ) ),
                                   0 );
            if( r > 0 ) {
                in.insert( in.end(), buf, buf + r );
            } else if( r == 0 ) {
                return false;
            } else if( would_block( last_error() ) ) {
                break;
            } else {
                return false;
            }
        }
        size_t pos = 0;
        while( in.size() - pos >= 4 ) {
            const uint32_t n = ( static_cast<uint32_t>( in[pos] ) << 24 ) |
                               ( static_cast<uint32_t>( in[pos + 1] ) << 16 ) |
                               ( static_cast<uint32_t>( in[pos + 2] ) << 8 ) |
                               static_cast<uint32_t>( in[pos + 3] );
            if( n > max_frame_size ) {
                return false;
            }
            if( in.size() - pos - 4 < n ) {
                break;
            }
            frames.emplace_back( in.begin() + pos + 4, in.begin() + pos + 4 + n );
            pos += 4 + n;
        }
        in.erase( in.begin(), in.begin() + pos );
        return true;
    }

    void close_fd() {
        if( fd != no_socket ) {
            close_socket( fd );
        }
        fd = no_socket;
        open = false;
    }
};

// IPv4 address for a dotted address or a host name ("localhost", a LAN
// name). Returns false when it cannot be resolved.
bool resolve_ipv4( const std::string &host, in_addr &out )
{
    if( inet_pton( AF_INET, host.c_str(), &out ) == 1 ) {
        return true;
    }
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo *found = nullptr;
    if( getaddrinfo( host.c_str(), nullptr, &hints, &found ) != 0 || found == nullptr ) {
        return false;
    }
    out = reinterpret_cast<const sockaddr_in *>( found->ai_addr )->sin_addr;
    freeaddrinfo( found );
    return true;
}

// Connects with a time limit, so an unreachable LAN address does not freeze
// the game for the operating system's long default.
bool connect_with_timeout( socket_handle fd, const sockaddr_in &addr, int timeout_ms )
{
    set_blocking_mode( fd, true );
    if( ::connect( fd, reinterpret_cast<const sockaddr *>( &addr ), sizeof( addr ) ) == 0 ) {
        return true;
    }
    if( !connect_in_progress( last_error() ) ) {
        return false;
    }
    fd_set writable;
    fd_set failed;
    FD_ZERO( &writable );
    FD_ZERO( &failed );
    FD_SET( fd, &writable );
    FD_SET( fd, &failed );
    timeval tv{};
    tv.tv_sec = timeout_ms / 1000;
    tv.tv_usec = ( timeout_ms % 1000 ) * 1000;
    // The first argument is ignored by Winsock.
    const int n = ::select( static_cast<int>( fd + 1 ), nullptr, &writable, &failed, &tv );
    if( n <= 0 || FD_ISSET( fd, &failed ) ) {
        return false;
    }
    int err = 0;
    socklen_t len = sizeof( err );
    if( getsockopt( fd, SOL_SOCKET, SO_ERROR, reinterpret_cast<char *>( &err ), &len ) != 0 ) {
        return false;
    }
    return err == 0;
}

} // namespace

class tcp_host_transport::impl
{
    public:
        socket_library library;
        socket_handle listen_fd = no_socket;
        uint16_t port = 0;
        peer_id next_peer = 1;
        std::map<peer_id, tcp_stream> peers;
};

tcp_host_transport::tcp_host_transport( uint16_t port, const std::string &bind_address )
    : p( std::make_unique<impl>() )
{
    in_addr bind_to{};
    if( !p->library.ready() || inet_pton( AF_INET, bind_address.c_str(), &bind_to ) != 1 ) {
        return;
    }
    p->listen_fd = ::socket( AF_INET, SOCK_STREAM, 0 );
    if( p->listen_fd == no_socket ) {
        return;
    }
    int one = 1;
#if defined(_WIN32)
    // On Windows SO_REUSEADDR would let another process take the port.
    setsockopt( p->listen_fd, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char *>( &one ),
                sizeof( one ) );
#else
    setsockopt( p->listen_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof( one ) );
#endif
    sockaddr_in addr {};
    addr.sin_family = AF_INET;
    addr.sin_addr = bind_to;
    addr.sin_port = htons( port );
    if( ::bind( p->listen_fd, reinterpret_cast<sockaddr *>( &addr ), sizeof( addr ) ) != 0 ||
        ::listen( p->listen_fd, 8 ) != 0 ) {
        close_socket( p->listen_fd );
        p->listen_fd = no_socket;
        return;
    }
    socklen_t len = sizeof( addr );
    getsockname( p->listen_fd, reinterpret_cast<sockaddr *>( &addr ), &len );
    p->port = ntohs( addr.sin_port );
    set_nonblocking( p->listen_fd );
}

tcp_host_transport::~tcp_host_transport()
{
    for( auto &entry : p->peers ) {
        entry.second.close_fd();
    }
    if( p->listen_fd != no_socket ) {
        close_socket( p->listen_fd );
    }
}

bool tcp_host_transport::listening() const
{
    return p->listen_fd != no_socket;
}

uint16_t tcp_host_transport::port() const
{
    return p->port;
}

bool tcp_host_transport::send( peer_id peer, const bytes &frame )
{
    auto it = p->peers.find( peer );
    if( it == p->peers.end() || !it->second.open || frame.size() > max_frame_size ) {
        return false;
    }
    it->second.queue( frame );
    counts.frames_sent++;
    counts.bytes_sent += frame.size() + 4;
    if( !it->second.flush() ) {
        it->second.close_fd();
    }
    return true;
}

std::vector<transport_event> tcp_host_transport::poll()
{
    std::vector<transport_event> out;
    if( p->listen_fd != no_socket ) {
        for( ;; ) {
            const socket_handle fd = ::accept( p->listen_fd, nullptr, nullptr );
            if( fd == no_socket ) {
                break;
            }
            set_nonblocking( fd );
            tcp_stream s;
            s.fd = fd;
            s.open = true;
            const peer_id id = p->next_peer++;
            p->peers[id] = std::move( s );
            transport_event e;
            e.kind = transport_event_kind::connected;
            e.peer = id;
            out.push_back( e );
        }
    }
    for( auto &[id, s] : p->peers ) {
        if( !s.open ) {
            continue;
        }
        std::vector<bytes> frames;
        const bool ok = s.read_frames( frames ) && s.flush();
        for( bytes &f : frames ) {
            transport_event e;
            e.kind = transport_event_kind::message;
            e.peer = id;
            counts.frames_received++;
            counts.bytes_received += f.size() + 4;
            e.data = std::move( f );
            out.push_back( std::move( e ) );
        }
        if( !ok ) {
            s.close_fd();
            transport_event e;
            e.kind = transport_event_kind::disconnected;
            e.peer = id;
            out.push_back( e );
        }
    }
    return out;
}

void tcp_host_transport::disconnect( peer_id peer )
{
    auto it = p->peers.find( peer );
    if( it != p->peers.end() && it->second.open ) {
        it->second.flush();
        it->second.close_fd();
    }
}

bool tcp_host_transport::is_open( peer_id peer ) const
{
    auto it = p->peers.find( peer );
    return it != p->peers.end() && it->second.open;
}

class tcp_client_transport::impl
{
    public:
        socket_library library;
        tcp_stream s;
        bool announced = false;
};

tcp_client_transport::tcp_client_transport( const std::string &host, uint16_t port )
    : p( std::make_unique<impl>() )
{
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons( port );
    if( !p->library.ready() || !resolve_ipv4( host, addr.sin_addr ) ) {
        return;
    }
    const socket_handle fd = ::socket( AF_INET, SOCK_STREAM, 0 );
    if( fd == no_socket ) {
        return;
    }
    if( !connect_with_timeout( fd, addr, 5000 ) ) {
        close_socket( fd );
        return;
    }
    set_nonblocking( fd );
    p->s.fd = fd;
    p->s.open = true;
}

tcp_client_transport::~tcp_client_transport()
{
    p->s.close_fd();
}

bool tcp_client_transport::connected() const
{
    return p->s.open;
}

bool tcp_client_transport::send( peer_id, const bytes &frame )
{
    if( !p->s.open || frame.size() > max_frame_size ) {
        return false;
    }
    p->s.queue( frame );
    counts.frames_sent++;
    counts.bytes_sent += frame.size() + 4;
    if( !p->s.flush() ) {
        p->s.close_fd();
    }
    return true;
}

std::vector<transport_event> tcp_client_transport::poll()
{
    std::vector<transport_event> out;
    if( !p->announced && p->s.open ) {
        p->announced = true;
        transport_event e;
        e.kind = transport_event_kind::connected;
        out.push_back( e );
    }
    if( !p->s.open ) {
        return out;
    }
    std::vector<bytes> frames;
    const bool ok = p->s.read_frames( frames ) && p->s.flush();
    for( bytes &f : frames ) {
        transport_event e;
        e.kind = transport_event_kind::message;
        counts.frames_received++;
        counts.bytes_received += f.size() + 4;
        e.data = std::move( f );
        out.push_back( std::move( e ) );
    }
    if( !ok ) {
        p->s.close_fd();
        transport_event e;
        e.kind = transport_event_kind::disconnected;
        out.push_back( e );
    }
    return out;
}

void tcp_client_transport::disconnect( peer_id )
{
    p->s.flush();
    p->s.close_fd();
}

bool tcp_client_transport::is_open( peer_id ) const
{
    return p->s.open;
}


// ===========================================================================
// Protocol encoding
// ===========================================================================

namespace
{

constexpr size_t max_string = 4096;
constexpr size_t max_list = 64;

class writer
{
    public:
        explicit writer( msg_type t ) {
            b.push_back( static_cast<uint8_t>( t ) );
        }
        void u8( uint8_t v ) {
            b.push_back( v );
        }
        void u16( uint16_t v ) {
            u8( static_cast<uint8_t>( v ) );
            u8( static_cast<uint8_t>( v >> 8 ) );
        }
        void u32( uint32_t v ) {
            u16( static_cast<uint16_t>( v ) );
            u16( static_cast<uint16_t>( v >> 16 ) );
        }
        void u64( uint64_t v ) {
            u32( static_cast<uint32_t>( v ) );
            u32( static_cast<uint32_t>( v >> 32 ) );
        }
        void i8( int8_t v ) {
            u8( static_cast<uint8_t>( v ) );
        }
        void i32( int32_t v ) {
            u32( static_cast<uint32_t>( v ) );
        }
        void i64( int64_t v ) {
            u64( static_cast<uint64_t>( v ) );
        }
        void boolean( bool v ) {
            u8( v ? 1 : 0 );
        }
        void str( const std::string &s ) {
            const size_t n = std::min( s.size(), max_string );
            u16( static_cast<uint16_t>( n ) );
            b.insert( b.end(), s.begin(), s.begin() + n );
        }
        void long_str( const std::string &s ) {
            const size_t n = std::min( s.size(), max_long_string );
            u32( static_cast<uint32_t>( n ) );
            b.insert( b.end(), s.begin(), s.begin() + n );
        }
        bytes b;
};

class reader
{
    public:
        reader( const bytes &f, msg_type t ) : b( f ) {
            ok = !b.empty() && b[0] == static_cast<uint8_t>( t );
            pos = 1;
        }
        uint8_t u8() {
            if( !ok || pos >= b.size() ) {
                ok = false;
                return 0;
            }
            return b[pos++];
        }
        uint16_t u16() {
            const uint16_t lo = u8();
            const uint16_t hi = u8();
            return static_cast<uint16_t>( lo | ( hi << 8 ) );
        }
        uint32_t u32() {
            const uint32_t lo = u16();
            const uint32_t hi = u16();
            return lo | ( hi << 16 );
        }
        uint64_t u64() {
            const uint64_t lo = u32();
            const uint64_t hi = u32();
            return lo | ( hi << 32 );
        }
        int8_t i8() {
            return static_cast<int8_t>( u8() );
        }
        int32_t i32() {
            return static_cast<int32_t>( u32() );
        }
        int64_t i64() {
            return static_cast<int64_t>( u64() );
        }
        bool boolean() {
            const uint8_t v = u8();
            if( v > 1 ) {
                ok = false;
            }
            return v == 1;
        }
        std::string str() {
            const size_t n = u16();
            if( !ok || n > max_string || b.size() - pos < n ) {
                ok = false;
                return std::string();
            }
            std::string s( b.begin() + pos, b.begin() + pos + n );
            pos += n;
            return s;
        }
        std::string long_str() {
            const size_t n = u32();
            if( !ok || n > max_long_string || b.size() - pos < n ) {
                ok = false;
                return std::string();
            }
            std::string s( b.begin() + pos, b.begin() + pos + n );
            pos += n;
            return s;
        }
        // Valid only if every byte was consumed exactly.
        bool done() const {
            return ok && pos == b.size();
        }
        bool ok = false;
    private:
        const bytes &b;
        size_t pos = 0;
};

} // namespace

bytes encode( const hello_msg &m )
{
    writer w( msg_type::hello );
    w.u16( m.version );
    w.str( m.build );
    w.str( m.content_hash );
    w.str( m.name );
    w.str( m.token );
    w.u8( m.flags );
    return w.b;
}

bytes encode( const welcome_msg &m )
{
    writer w( msg_type::welcome );
    w.u8( m.slot );
    w.i32( m.character_id );
    w.str( m.token );
    w.i64( m.turn );
    w.u32( m.epoch );
    return w.b;
}

bytes encode( const reject_msg &m )
{
    writer w( msg_type::reject );
    w.str( m.reason );
    return w.b;
}

bytes encode( const input_msg &m )
{
    writer w( msg_type::input );
    w.u32( m.seq );
    w.u32( m.epoch );
    w.u8( static_cast<uint8_t>( m.action ) );
    w.i8( m.dx );
    w.i8( m.dy );
    w.str( m.item );
    return w.b;
}

bytes encode( const input_result_msg &m )
{
    writer w( msg_type::input_result );
    w.u32( m.seq );
    w.u8( static_cast<uint8_t>( m.status ) );
    w.u8( static_cast<uint8_t>( m.reason ) );
    w.i32( m.x );
    w.i32( m.y );
    w.i32( m.z );
    w.i64( m.turn );
    w.i32( m.detail );
    w.str( m.text );
    return w.b;
}

bytes encode( const state_msg &m )
{
    writer w( msg_type::state );
    w.i64( m.turn );
    w.u32( m.tick );
    const size_t n = std::min( m.players.size(), max_list );
    w.u8( static_cast<uint8_t>( n ) );
    for( size_t i = 0; i < n; ++i ) {
        const player_state &p = m.players[i];
        w.u8( p.slot );
        w.i32( p.character_id );
        w.boolean( p.connected );
        w.boolean( p.alive );
        w.i32( p.x );
        w.i32( p.y );
        w.i32( p.z );
        w.i32( p.hp );
        w.i32( p.moves );
        w.i32( p.hp_max );
        w.str( p.name );
    }
    const size_t nm = std::min( m.monsters.size(), max_list );
    w.u8( static_cast<uint8_t>( nm ) );
    for( size_t i = 0; i < nm; ++i ) {
        const monster_state &o = m.monsters[i];
        w.u32( o.id );
        w.str( o.type );
        w.i32( o.x );
        w.i32( o.y );
        w.i32( o.z );
        w.i32( o.hp );
        w.i32( o.hp_max );
        w.boolean( o.dead );
        w.u8( o.target_slot );
    }
    w.boolean( m.self.has_value() );
    if( m.self ) {
        w.u8( m.self->slot );
        w.str( m.self->wielded );
        const size_t ni = std::min( m.self->items.size(), max_list );
        w.u8( static_cast<uint8_t>( ni ) );
        for( size_t i = 0; i < ni; ++i ) {
            w.str( m.self->items[i] );
        }
        const size_t np = std::min( m.self->parts.size(), max_list );
        w.u8( static_cast<uint8_t>( np ) );
        for( size_t i = 0; i < np; ++i ) {
            w.str( m.self->parts[i].id );
            w.i32( m.self->parts[i].hp );
            w.i32( m.self->parts[i].hp_max );
        }
    }
    const bool view_ok = m.view_w <= max_view_size && m.view_h <= max_view_size &&
                         m.view.size() == static_cast<size_t>( m.view_w ) * m.view_h;
    w.u8( view_ok ? m.view_w : 0 );
    w.u8( view_ok ? m.view_h : 0 );
    w.str( view_ok ? m.view : std::string() );
    w.u8( m.mode );
    w.u8( m.origin );
    w.boolean( m.paused );
    w.u32( m.epoch );
    w.u32( m.round );
    w.u16( m.safe_rounds );
    w.u16( m.exit_rounds );
    w.u8( m.waiting );
    w.str( m.weather );
    w.i32( m.temperature_mk );
    w.i32( m.windspeed );
    w.i32( m.winddirection );
    w.i32( m.humidity );
    w.i32( m.pressure );
    return w.b;
}

bytes encode( const appearance_msg &m )
{
    writer w( msg_type::appearance );
    w.u8( m.slot );
    w.str( m.name );
    w.boolean( m.male );
    for( const std::vector<std::string> *list : {
             &m.traits, &m.worn
         } ) {
        const size_t n = std::min( list->size(), max_list );
        w.u8( static_cast<uint8_t>( n ) );
        for( size_t i = 0; i < n; ++i ) {
            w.str( ( *list )[i] );
        }
    }
    w.str( m.wielded );
    const size_t no = std::min( m.overlays.size(), max_overlays );
    w.u16( static_cast<uint16_t>( no ) );
    for( size_t i = 0; i < no; ++i ) {
        w.str( m.overlays[i] );
    }
    return w.b;
}

bytes encode( const overmap_msg &m )
{
    writer w( msg_type::overmap );
    w.i32( m.x );
    w.i32( m.y );
    w.i32( m.z );
    w.u8( m.radius );
    const size_t n = std::min( m.ids.size(), max_list );
    w.u8( static_cast<uint8_t>( n ) );
    for( size_t i = 0; i < n; ++i ) {
        w.str( m.ids[i] );
    }
    const size_t cells = std::min( m.cells.size(), max_list );
    w.u8( static_cast<uint8_t>( cells ) );
    for( size_t i = 0; i < cells; ++i ) {
        w.u8( m.cells[i] );
        w.u8( i < m.seen.size() ? m.seen[i] : 0 );
    }
    return w.b;
}

bytes encode( const log_msg &m )
{
    writer w( msg_type::log );
    w.u8( m.kind );
    w.str( m.text );
    return w.b;
}

bytes encode( const settings_msg &m )
{
    writer w( msg_type::settings );
    w.boolean( m.safe_mode );
    w.i32( m.proximity );
    w.boolean( m.when_driving );
    w.i32( m.ignore_turns );
    w.long_str( m.rules_json );
    return w.b;
}

bytes encode( const ui_request_msg &m )
{
    writer w( msg_type::ui_request );
    w.u32( m.request_id );
    w.u8( m.kind );
    w.u8( m.slot );
    w.boolean( m.popup );
    w.boolean( m.allow_cancel );
    w.boolean( m.default_answer );
    w.str( m.text );
    const size_t n = std::min( m.options.size(), max_list );
    w.u8( static_cast<uint8_t>( n ) );
    for( size_t i = 0; i < n; ++i ) {
        w.str( m.options[i] );
    }
    return w.b;
}

bytes encode( const ui_answer_msg &m )
{
    writer w( msg_type::ui_answer );
    w.u32( m.request_id );
    w.i32( m.value );
    return w.b;
}

bytes encode_bye()
{
    writer w( msg_type::bye );
    return w.b;
}

std::optional<msg_type> peek_type( const bytes &frame )
{
    if( frame.empty() ) {
        return std::nullopt;
    }
    switch( static_cast<msg_type>( frame[0] ) ) {
        case msg_type::hello:
        case msg_type::input:
        case msg_type::ui_answer:
        case msg_type::bye:
        case msg_type::settings:
        case msg_type::welcome:
        case msg_type::reject:
        case msg_type::input_result:
        case msg_type::state:
        case msg_type::ui_request:
        case msg_type::map_chunk:
        case msg_type::appearance:
        case msg_type::overmap:
        case msg_type::log:
            return static_cast<msg_type>( frame[0] );
    }
    return std::nullopt;
}

std::optional<hello_msg> decode_hello( const bytes &frame )
{
    reader r( frame, msg_type::hello );
    hello_msg m;
    m.version = r.u16();
    m.build = r.str();
    m.content_hash = r.str();
    m.name = r.str();
    m.token = r.str();
    m.flags = r.u8();
    if( !r.done() || ( m.flags & ~hello_flags_mask ) != 0 ) {
        return std::nullopt;
    }
    return m;
}

std::optional<welcome_msg> decode_welcome( const bytes &frame )
{
    reader r( frame, msg_type::welcome );
    welcome_msg m;
    m.slot = r.u8();
    m.character_id = r.i32();
    m.token = r.str();
    m.turn = r.i64();
    m.epoch = r.u32();
    if( !r.done() || m.slot < 1 || m.slot > 4 ) {
        return std::nullopt;
    }
    return m;
}

std::optional<reject_msg> decode_reject( const bytes &frame )
{
    reader r( frame, msg_type::reject );
    reject_msg m;
    m.reason = r.str();
    if( !r.done() ) {
        return std::nullopt;
    }
    return m;
}

std::optional<input_msg> decode_input( const bytes &frame )
{
    reader r( frame, msg_type::input );
    input_msg m;
    m.seq = r.u32();
    m.epoch = r.u32();
    const uint8_t action = r.u8();
    m.dx = r.i8();
    m.dy = r.i8();
    m.item = r.str();
    if( !r.done() || action > max_input_action || m.item.size() > 128 ) {
        return std::nullopt;
    }
    m.action = static_cast<input_action>( action );
    return m;
}

std::optional<input_result_msg> decode_input_result( const bytes &frame )
{
    reader r( frame, msg_type::input_result );
    input_result_msg m;
    m.seq = r.u32();
    const uint8_t status = r.u8();
    const uint8_t reason = r.u8();
    m.x = r.i32();
    m.y = r.i32();
    m.z = r.i32();
    m.turn = r.i64();
    m.detail = r.i32();
    m.text = r.str();
    if( !r.done() || status > max_input_status || reason > max_result_reason ) {
        return std::nullopt;
    }
    m.status = static_cast<input_status>( status );
    m.reason = static_cast<result_reason>( reason );
    return m;
}

std::optional<state_msg> decode_state( const bytes &frame )
{
    reader r( frame, msg_type::state );
    state_msg m;
    m.turn = r.i64();
    m.tick = r.u32();
    const size_t n = r.u8();
    if( n > max_list ) {
        return std::nullopt;
    }
    for( size_t i = 0; i < n && r.ok; ++i ) {
        player_state p;
        p.slot = r.u8();
        p.character_id = r.i32();
        p.connected = r.boolean();
        p.alive = r.boolean();
        p.x = r.i32();
        p.y = r.i32();
        p.z = r.i32();
        p.hp = r.i32();
        p.moves = r.i32();
        p.hp_max = r.i32();
        p.name = r.str();
        if( p.slot < 1 || p.slot > 4 ) {
            return std::nullopt;
        }
        m.players.push_back( p );
    }
    const size_t nm = r.u8();
    if( nm > max_list ) {
        return std::nullopt;
    }
    for( size_t i = 0; i < nm && r.ok; ++i ) {
        monster_state o;
        o.id = r.u32();
        o.type = r.str();
        o.x = r.i32();
        o.y = r.i32();
        o.z = r.i32();
        o.hp = r.i32();
        o.hp_max = r.i32();
        o.dead = r.boolean();
        o.target_slot = r.u8();
        if( o.target_slot > 4 ) {
            return std::nullopt;
        }
        m.monsters.push_back( o );
    }
    if( r.boolean() ) {
        self_state me;
        me.slot = r.u8();
        me.wielded = r.str();
        const size_t ni = r.u8();
        if( ni > max_list || me.slot < 1 || me.slot > 4 ) {
            return std::nullopt;
        }
        for( size_t i = 0; i < ni && r.ok; ++i ) {
            me.items.push_back( r.str() );
        }
        const size_t np = r.u8();
        if( np > max_list ) {
            return std::nullopt;
        }
        for( size_t i = 0; i < np && r.ok; ++i ) {
            self_state::part pt;
            pt.id = r.str();
            pt.hp = r.i32();
            pt.hp_max = r.i32();
            me.parts.push_back( pt );
        }
        m.self = me;
    }
    m.view_w = r.u8();
    m.view_h = r.u8();
    m.view = r.str();
    if( m.view_w > max_view_size || m.view_h > max_view_size ||
        m.view.size() != static_cast<size_t>( m.view_w ) * m.view_h ) {
        return std::nullopt;
    }
    m.mode = r.u8();
    m.origin = r.u8();
    m.paused = r.boolean();
    m.epoch = r.u32();
    m.round = r.u32();
    m.safe_rounds = r.u16();
    m.exit_rounds = r.u16();
    m.waiting = r.u8();
    m.weather = r.str();
    m.temperature_mk = r.i32();
    m.windspeed = r.i32();
    m.winddirection = r.i32();
    m.humidity = r.i32();
    m.pressure = r.i32();
    if( !r.done() || m.mode > 1 || m.origin > 2 ) {
        return std::nullopt;
    }
    return m;
}

std::optional<appearance_msg> decode_appearance( const bytes &frame )
{
    reader r( frame, msg_type::appearance );
    appearance_msg m;
    m.slot = r.u8();
    m.name = r.str();
    m.male = r.boolean();
    for( std::vector<std::string> *list : {
             &m.traits, &m.worn
         } ) {
        const size_t n = r.u8();
        if( n > max_list ) {
            return std::nullopt;
        }
        for( size_t i = 0; i < n && r.ok; ++i ) {
            list->push_back( r.str() );
        }
    }
    m.wielded = r.str();
    const size_t no = r.u16();
    if( no > max_overlays ) {
        return std::nullopt;
    }
    for( size_t i = 0; i < no && r.ok; ++i ) {
        m.overlays.push_back( r.str() );
    }
    if( !r.done() || m.slot < 1 || m.slot > 4 ) {
        return std::nullopt;
    }
    return m;
}

std::optional<overmap_msg> decode_overmap( const bytes &frame )
{
    reader r( frame, msg_type::overmap );
    overmap_msg m;
    m.x = r.i32();
    m.y = r.i32();
    m.z = r.i32();
    m.radius = r.u8();
    const size_t n = r.u8();
    if( n > max_list || m.radius > max_overmap_radius ) {
        return std::nullopt;
    }
    for( size_t i = 0; i < n && r.ok; ++i ) {
        m.ids.push_back( r.str() );
    }
    const size_t cells = r.u8();
    const size_t side = 2 * static_cast<size_t>( m.radius ) + 1;
    if( cells != side * side ) {
        return std::nullopt;
    }
    for( size_t i = 0; i < cells && r.ok; ++i ) {
        m.cells.push_back( r.u8() );
        m.seen.push_back( r.u8() );
        if( m.cells.back() >= m.ids.size() ) {
            return std::nullopt;
        }
    }
    if( !r.done() ) {
        return std::nullopt;
    }
    return m;
}

std::optional<log_msg> decode_log( const bytes &frame )
{
    reader r( frame, msg_type::log );
    log_msg m;
    m.kind = r.u8();
    m.text = r.str();
    if( !r.done() || m.kind > 3 ) {
        return std::nullopt;
    }
    return m;
}

std::optional<settings_msg> decode_settings( const bytes &frame )
{
    reader r( frame, msg_type::settings );
    settings_msg m;
    m.safe_mode = r.boolean();
    m.proximity = r.i32();
    m.when_driving = r.boolean();
    m.ignore_turns = r.i32();
    m.rules_json = r.long_str();
    if( !r.done() || m.proximity < 0 || m.proximity > 1000 || m.ignore_turns < 0 ||
        m.ignore_turns > 100000 ) {
        return std::nullopt;
    }
    return m;
}

std::optional<ui_request_msg> decode_ui_request( const bytes &frame )
{
    reader r( frame, msg_type::ui_request );
    ui_request_msg m;
    m.request_id = r.u32();
    m.kind = r.u8();
    m.slot = r.u8();
    m.popup = r.boolean();
    m.allow_cancel = r.boolean();
    m.default_answer = r.boolean();
    m.text = r.str();
    const size_t n = r.u8();
    for( size_t i = 0; i < n && r.ok; ++i ) {
        m.options.push_back( r.str() );
    }
    if( !r.done() || m.kind > 2 || m.slot < 1 || m.slot > 4 ) {
        return std::nullopt;
    }
    return m;
}

std::optional<ui_answer_msg> decode_ui_answer( const bytes &frame )
{
    reader r( frame, msg_type::ui_answer );
    ui_answer_msg m;
    m.request_id = r.u32();
    m.value = r.i32();
    if( !r.done() ) {
        return std::nullopt;
    }
    return m;
}

bytes encode( const map_chunk_msg &m )
{
    writer w( msg_type::map_chunk );
    w.i32( m.x );
    w.i32( m.y );
    w.i32( m.z );
    const bool known = m.known && m.tiles.size() == static_cast<size_t>( chunk_size * chunk_size ) &&
                       m.items.size() <= 255;
    w.boolean( known );
    if( known ) {
        w.u8( static_cast<uint8_t>( m.items.size() ) );
        for( const std::string &it : m.items ) {
            w.str( it );
        }
        for( const chunk_tile &t : m.tiles ) {
            w.u16( t.ter );
            w.u16( t.furn );
            w.u16( t.trap );
            w.u16( t.field );
            w.u8( t.field_intensity );
            w.u8( t.item );
            w.boolean( t.more_items );
        }
    }
    return w.b;
}

std::optional<map_chunk_msg> decode_map_chunk( const bytes &frame )
{
    reader r( frame, msg_type::map_chunk );
    map_chunk_msg m;
    m.x = r.i32();
    m.y = r.i32();
    m.z = r.i32();
    m.known = r.boolean();
    if( m.known ) {
        const size_t n = r.u8();
        for( size_t i = 0; i < n && r.ok; ++i ) {
            m.items.push_back( r.str() );
        }
        for( int i = 0; i < chunk_size * chunk_size && r.ok; ++i ) {
            chunk_tile t;
            t.ter = r.u16();
            t.furn = r.u16();
            t.trap = r.u16();
            t.field = r.u16();
            t.field_intensity = r.u8();
            t.item = r.u8();
            t.more_items = r.boolean();
            if( t.item > m.items.size() ) {
                return std::nullopt;
            }
            m.tiles.push_back( t );
        }
    }
    if( !r.done() || m.z < -10 || m.z > 10 ) {
        return std::nullopt;
    }
    return m;
}

bool input_repeat_filter::should_send( const input_msg &m, clock::time_point now,
                                       size_t unanswered )
{
    const bool same = has_last_ && m.action == last_action_ && m.dx == last_dx_ &&
                      m.dy == last_dy_ && m.item == last_item_;
    const bool repeat = same && now - last_time_ < window_;
    // The repeat stream is measured from the latest key event, so a key held
    // for a long time stays a repeat; a pause makes the next press deliberate.
    has_last_ = true;
    last_action_ = m.action;
    last_dx_ = m.dx;
    last_dy_ = m.dy;
    last_item_ = m.item;
    last_time_ = now;
    if( repeat && unanswered > 0 ) {
        ++dropped_;
        return false;
    }
    return true;
}

} // namespace coop_net
