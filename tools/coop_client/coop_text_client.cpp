// Co-op Phase 1, prototype P1-5: minimal human client for manual tests.
//
// A plain terminal client (no game data, no rendering of its own world): it
// connects to a host started with CATA_COOP_HOST, shows the glyph view, the
// players and the monsters the host sends, and turns keys into input
// messages. Everything is decided by the host. See
// docs/coop/P1-5_playable_gameplay.md, "Human-client testing".
//
// Build (POSIX):
//   g++ -std=c++17 -O2 -Isrc tools/coop_client/coop_text_client.cpp src/coop_net.cpp -o coop_text_client
// Run:
//   ./coop_text_client --info /tmp/coop_host.txt            (file from CATA_COOP_INFO)
//   ./coop_text_client --port 7777 --build B --content C [--host 127.0.0.1]
// Keys: h j k l y u b n or arrow keys = move, . = wait, a + direction =
// attack, o / c + direction = open / close door, g = pick up here,
// G + direction = pick up next to you, q = quit.
// --script KEYS plays keys (one every --delay ms) instead of the keyboard,
// --snapshot FILE writes the last screen there and exits after the script.

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fstream>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#include "coop_net.h"

using namespace coop_net;

namespace
{

struct options {
    std::string host = "127.0.0.1";
    int port = 0;
    std::string build;
    std::string content;
    std::string name = "human";
    std::string token;
    std::string script;
    int delay_ms = 300;
    std::string snapshot;
};

const char *status_name( input_status s )
{
    switch( s ) {
        case input_status::applied:
            return "ok";
        case input_status::blocked:
            return "blocked";
        case input_status::invalid:
            return "invalid";
        case input_status::superseded:
            return "superseded";
        case input_status::stale:
            return "stale";
        case input_status::rate_limited:
            return "rate limited";
    }
    return "?";
}

const char *reason_name( result_reason r )
{
    static const char *names[] = {
        "", "bad arguments", "replayed", "you are dead", "asleep", "out of bounds",
        "impassable", "occupied", "nothing there", "not hostile", "that is a player",
        "not visible", "no such item", "cannot carry", "not a door", "doorway blocked",
        "buffer full", "expired", "too fast", "opened a door", "killed it", "missed", "hit",
        "picked up"
    };
    const size_t i = static_cast<size_t>( r );
    return i < sizeof( names ) / sizeof( names[0] ) ? names[i] : "?";
}

bool direction_of( char k, int &dx, int &dy )
{
    switch( k ) {
        case 'h':
            dx = -1;
            dy = 0;
            return true;
        case 'l':
            dx = 1;
            dy = 0;
            return true;
        case 'k':
            dx = 0;
            dy = -1;
            return true;
        case 'j':
            dx = 0;
            dy = 1;
            return true;
        case 'y':
            dx = -1;
            dy = -1;
            return true;
        case 'u':
            dx = 1;
            dy = -1;
            return true;
        case 'b':
            dx = -1;
            dy = 1;
            return true;
        case 'n':
            dx = 1;
            dy = 1;
            return true;
        default:
            return false;
    }
}

class raw_terminal
{
    public:
        raw_terminal() {
            active = isatty( STDIN_FILENO ) && tcgetattr( STDIN_FILENO, &saved ) == 0;
            if( active ) {
                termios raw = saved;
                raw.c_lflag &= ~static_cast<tcflag_t>( ICANON | ECHO );
                raw.c_cc[VMIN] = 0;
                raw.c_cc[VTIME] = 0;
                tcsetattr( STDIN_FILENO, TCSANOW, &raw );
            }
        }
        ~raw_terminal() {
            if( active ) {
                tcsetattr( STDIN_FILENO, TCSANOW, &saved );
            }
        }
        bool active = false;
    private:
        termios saved{};
};

struct client_state {
    int slot = 0;
    std::string token;
    std::string status = "connecting...";
    std::optional<state_msg> state;
    std::deque<std::string> log;
    uint32_t next_seq = 1;
    bool done = false;

    void note( const std::string &s ) {
        log.push_back( s );
        while( log.size() > 6 ) {
            log.pop_front();
        }
    }
};

std::string render( const client_state &c )
{
    std::ostringstream o;
    o << "CDDA co-op text client (prototype)  slot " << c.slot << "  " << c.status << "\n";
    if( c.state ) {
        const state_msg &s = *c.state;
        const player_state *me = nullptr;
        for( const player_state &p : s.players ) {
            if( p.slot == c.slot ) {
                me = &p;
            }
        }
        o << "turn " << s.turn;
        if( me != nullptr ) {
            o << "  HP " << me->hp << "/" << me->hp_max << "  moves " << me->moves <<
              ( me->alive ? "" : "  ** DEAD **" );
        }
        if( s.self && !s.self->wielded.empty() ) {
            o << "  wielding " << s.self->wielded;
        }
        o << "\n";
        for( int y = 0; y < s.view_h; ++y ) {
            o << "  " << s.view.substr( static_cast<size_t>( y ) * s.view_w, s.view_w ) << "\n";
        }
        o << "players:";
        for( const player_state &p : s.players ) {
            o << "  [" << int( p.slot ) << "] " << ( p.alive ? "" : "dead " ) <<
              ( p.connected ? "" : "offline " ) << "hp " << p.hp;
            if( me != nullptr ) {
                o << " at " << p.x - me->x << "," << p.y - me->y;
            }
        }
        o << "\nmonsters:";
        int shown = 0;
        for( const monster_state &m : s.monsters ) {
            if( shown++ >= 6 ) {
                o << " ...";
                break;
            }
            o << "  " << m.type << " hp " << m.hp << "/" << m.hp_max;
            if( me != nullptr ) {
                o << " at " << m.x - me->x << "," << m.y - me->y;
            }
            if( m.target_slot != 0 ) {
                o << " ->[" << int( m.target_slot ) << "]";
            }
        }
        if( s.self ) {
            o << "\ncarrying " << s.self->items.size() << " items";
        }
        o << "\n";
    }
    for( const std::string &l : c.log ) {
        o << "> " << l << "\n";
    }
    o << "keys: hjklyubn move  . wait  a+dir attack  o/c+dir door  g pickup  G+dir pickup  q quit\n";
    return o.str();
}

bool read_info( const std::string &path, options &opt )
{
    std::ifstream f( path );
    if( !f ) {
        return false;
    }
    std::string line;
    while( std::getline( f, line ) ) {
        const size_t eq = line.find( '=' );
        if( eq == std::string::npos ) {
            continue;
        }
        const std::string k = line.substr( 0, eq );
        const std::string v = line.substr( eq + 1 );
        if( k == "port" ) {
            opt.port = std::atoi( v.c_str() );
        } else if( k == "build" ) {
            opt.build = v;
        } else if( k == "content" ) {
            opt.content = v;
        }
    }
    return opt.port > 0;
}

} // namespace

int main( int argc, char **argv )
{
    options opt;
    for( int i = 1; i < argc; ++i ) {
        const std::string a = argv[i];
        const auto next = [&]() -> std::string {
            return i + 1 < argc ? argv[++i] : std::string();
        };
        if( a == "--host" ) {
            opt.host = next();
        } else if( a == "--port" ) {
            opt.port = std::atoi( next().c_str() );
        } else if( a == "--build" ) {
            opt.build = next();
        } else if( a == "--content" ) {
            opt.content = next();
        } else if( a == "--info" ) {
            if( !read_info( next(), opt ) ) {
                std::cerr << "cannot read info file\n";
                return 2;
            }
        } else if( a == "--name" ) {
            opt.name = next();
        } else if( a == "--token" ) {
            opt.token = next();
        } else if( a == "--script" ) {
            opt.script = next();
        } else if( a == "--delay" ) {
            opt.delay_ms = std::atoi( next().c_str() );
        } else if( a == "--snapshot" ) {
            opt.snapshot = next();
        } else {
            std::cerr << "unknown argument " << a << "\n";
            return 2;
        }
    }
    if( opt.port <= 0 ) {
        std::cerr << "usage: coop_text_client (--info FILE | --port N --build B --content C)"
                  " [--host H] [--name N] [--token T] [--script KEYS --delay MS --snapshot FILE]\n";
        return 2;
    }
    tcp_client_transport t( opt.host, static_cast<uint16_t>( opt.port ) );
    client_state c;
    raw_terminal term;
    const bool scripted = !opt.script.empty();
    size_t script_pos = 0;
    auto next_key_at = std::chrono::steady_clock::now();
    char pending_verb = 0;
    bool redraw = true;
    std::string last_screen;

    const auto send = [&]( input_action a, int dx, int dy, const std::string & item ) {
        input_msg m;
        m.seq = c.next_seq++;
        m.action = a;
        m.dx = static_cast<int8_t>( dx );
        m.dy = static_cast<int8_t>( dy );
        m.item = item;
        t.send( 0, encode( m ) );
    };
    const auto key = [&]( char k ) {
        int dx = 0;
        int dy = 0;
        if( pending_verb != 0 ) {
            const char verb = pending_verb;
            pending_verb = 0;
            if( !direction_of( k, dx, dy ) ) {
                c.note( "cancelled" );
                return;
            }
            if( verb == 'a' ) {
                send( input_action::attack, dx, dy, "" );
            } else if( verb == 'o' ) {
                send( input_action::open_door, dx, dy, "" );
            } else if( verb == 'c' ) {
                send( input_action::close_door, dx, dy, "" );
            } else if( verb == 'G' ) {
                send( input_action::pickup, dx, dy, "" );
            }
            return;
        }
        if( direction_of( k, dx, dy ) ) {
            send( input_action::move, dx, dy, "" );
        } else if( k == '.' ) {
            send( input_action::wait, 0, 0, "" );
        } else if( k == 'g' ) {
            send( input_action::pickup, 0, 0, "" );
        } else if( k == 'a' || k == 'o' || k == 'c' || k == 'G' ) {
            pending_verb = k;
            c.note( std::string( "direction? (" ) + k + ")" );
            redraw = true;
        } else if( k == 'q' ) {
            c.done = true;
        }
    };

    while( !c.done ) {
        for( transport_event &ev : t.poll() ) {
            if( ev.kind == transport_event_kind::connected ) {
                hello_msg h;
                h.build = opt.build;
                h.content_hash = opt.content;
                h.name = opt.name;
                h.token = opt.token;
                h.flags = hello_want_view;
                t.send( 0, encode( h ) );
                c.status = "handshake...";
            } else if( ev.kind == transport_event_kind::disconnected ) {
                c.status = "disconnected";
                c.done = !scripted || script_pos >= opt.script.size();
                if( !scripted ) {
                    c.done = true;
                }
            } else {
                const std::optional<msg_type> type = peek_type( ev.data );
                if( !type ) {
                    continue;
                }
                if( *type == msg_type::welcome ) {
                    if( std::optional<welcome_msg> w = decode_welcome( ev.data ) ) {
                        c.slot = w->slot;
                        c.token = w->token;
                        c.status = "connected (reconnect token " + w->token + ")";
                    }
                } else if( *type == msg_type::reject ) {
                    if( std::optional<reject_msg> r = decode_reject( ev.data ) ) {
                        c.status = "rejected: " + r->reason;
                        c.done = true;
                    }
                } else if( *type == msg_type::state ) {
                    if( std::optional<state_msg> s = decode_state( ev.data ) ) {
                        c.state = std::move( *s );
                    }
                } else if( *type == msg_type::input_result ) {
                    if( std::optional<input_result_msg> r = decode_input_result( ev.data ) ) {
                        std::string line = std::string( "#" ) + std::to_string( r->seq ) + " " +
                                           status_name( r->status );
                        if( r->reason != result_reason::none ) {
                            line += std::string( ": " ) + reason_name( r->reason );
                        }
                        if( !r->text.empty() ) {
                            line += " (" + r->text + ")";
                        }
                        if( r->reason == result_reason::hit ) {
                            line += " for " + std::to_string( r->detail );
                        }
                        c.note( line );
                    }
                } else if( *type == msg_type::ui_request ) {
                    if( std::optional<ui_request_msg> u = decode_ui_request( ev.data ) ) {
                        c.note( "host says: " + u->text );
                    }
                }
                redraw = true;
            }
        }
        if( scripted ) {
            if( c.slot != 0 && script_pos < opt.script.size() &&
                std::chrono::steady_clock::now() >= next_key_at ) {
                key( opt.script[script_pos++] );
                next_key_at = std::chrono::steady_clock::now() + std::chrono::milliseconds( opt.delay_ms );
            }
            if( script_pos >= opt.script.size() && std::chrono::steady_clock::now() >= next_key_at ) {
                c.done = true;
            }
        } else if( term.active ) {
            char buf[16];
            const ssize_t n = ::read( STDIN_FILENO, buf, sizeof( buf ) );
            for( ssize_t i = 0; i < n; ++i ) {
                char k = buf[i];
                // Arrow keys: ESC [ A/B/C/D
                if( k == 27 && i + 2 < n && buf[i + 1] == '[' ) {
                    const char a = buf[i + 2];
                    k = a == 'A' ? 'k' : a == 'B' ? 'j' : a == 'C' ? 'l' : a == 'D' ? 'h' : 0;
                    i += 2;
                }
                if( k != 0 ) {
                    key( k );
                }
            }
        }
        if( redraw ) {
            last_screen = render( c );
            if( !scripted ) {
                std::cout << "\x1b[2J\x1b[H" << last_screen << std::flush;
            }
            redraw = false;
        }
        std::this_thread::sleep_for( std::chrono::milliseconds( 20 ) );
    }
    t.send( 0, encode_bye() );
    t.poll();
    last_screen = render( c );
    if( !opt.snapshot.empty() ) {
        std::ofstream( opt.snapshot ) << last_screen;
    }
    if( scripted ) {
        std::cout << last_screen;
    }
    return c.slot != 0 ? 0 : 1;
}
