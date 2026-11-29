#include "coop_session.h"

#include <algorithm>
#include <utility>

#include "avatar.h"
#include "calendar.h"
#include "character.h"
#include "coop_events.h"
#include "coop_players.h"
#include "coop_ui.h"
#include "coordinates.h"
#include "creature.h"
#include "creature_tracker.h"
#include "faction.h"
#include "game.h"
#include "get_version.h"
#include "map.h"
#include "npc.h"
#include "overmapbuffer.h"
#include "point.h"
#include "rng.h"
#include "type_id.h"
#include "worldfactory.h"

static const faction_id faction_your_followers( "your_followers" );

namespace coop_session
{

using namespace coop_net;
using steady = std::chrono::steady_clock;

static int64_t elapsed_us( steady::time_point since )
{
    return std::chrono::duration_cast<std::chrono::microseconds>( steady::now() - since ).count();
}

std::string local_build_id()
{
    return getVersionString();
}

std::string local_content_hash()
{
    // FNV-1a over the active mod order: stable for one binary and mod list.
    uint64_t h = 1469598103934665603ULL;
    auto mix = [&h]( const std::string & s ) {
        for( const char c : s ) {
            h ^= static_cast<uint8_t>( c );
            h *= 1099511628211ULL;
        }
        h ^= 0xff;
        h *= 1099511628211ULL;
    };
    if( world_generator && world_generator->active_world ) {
        for( const mod_id &m : world_generator->active_world->active_mod_order ) {
            mix( m.str() );
        }
    }
    char buf[17];
    static const char *hex = "0123456789abcdef";
    for( int i = 0; i < 16; ++i ) {
        buf[i] = hex[( h >> ( 60 - 4 * i ) ) & 0xf];
    }
    buf[16] = '\0';
    return buf;
}

// Default character for a new slot: a fresh NPC-backed character on a free
// tile next to the host (the single active map area, P1-2 §8).
static npc *spawn_player_character( int slot )
{
    map &here = get_map();
    const avatar &u = get_avatar();
    creature_tracker &creatures = get_creature_tracker();
    std::optional<tripoint_bub_ms> spot;
    for( int radius = 2; radius <= 8 && !spot; ++radius ) {
        for( const tripoint_bub_ms &q : here.points_in_radius( u.pos_bub(), radius ) ) {
            if( here.passable( q ) && creatures.creature_at( q ) == nullptr ) {
                spot = q;
                break;
            }
        }
    }
    if( !spot ) {
        return nullptr;
    }
    shared_ptr_fast<npc> temp = make_shared_fast<npc>();
    temp->normalize();
    temp->randomize();
    temp->spawn_at_precise( here.get_abs( *spot ) );
    temp->set_fac( faction_your_followers );
    temp->set_attitude( NPCATT_NULL );
    temp->custom_profession = "co-op player " + std::to_string( slot );
    overmap_buffer.insert_npc( temp );
    g->load_npcs();
    return g->find_npc( temp->getID() );
}

namespace
{

class net_intent_source;
class net_ui_sink;

struct slot_entry {
    int slot = 0;
    character_id id;
    std::string token;
    bool connected = false;
    peer_id peer = 0;
    uint32_t last_seq = 0;
    std::deque<input_msg> queue;
    std::vector<input_result_msg> results;
    std::unique_ptr<net_intent_source> source;
    std::vector<uint32_t> ui_sent;
};

} // namespace

class host_session::impl
{
    public:
        impl( transport &tr, host_config c ) : t( tr ), cfg( std::move( c ) ) {}
        transport &t;
        host_config cfg;
        stats st;
        bool started = false;
        std::map<int, slot_entry> slots;            // remote slots 2..4
        std::map<peer_id, int> peer_slot;           // 0 = connected, no hello yet
        std::unique_ptr<net_ui_sink> sink;
        uint32_t next_ui_request = 1;
        bool processed_this_tick = false;
        uint64_t ticks_since_state = 0;

        void handle( peer_id peer, const bytes &frame );
        void handle_hello( peer_id peer, const hello_msg &h );
        void handle_input( peer_id peer, const input_msg &m );
        void reject( peer_id peer, const std::string &reason );
        void drop_peer( peer_id peer );
        void malformed( peer_id peer );
        slot_entry *slot_of_peer( peer_id peer );
        std::string new_token( int slot ) const;
        void execute( slot_entry &e, npc &who, const input_msg &m );
        void send_ui( int slot, const coop_ui::ui_request &req );
};

namespace
{

class net_intent_source : public coop_players::intent_source
{
    public:
        net_intent_source( host_session::impl &s, int sl ) : session( s ), slot( sl ) {}
        coop_players::intent_result act( npc &who ) override {
            auto it = session.slots.find( slot );
            if( it == session.slots.end() || it->second.queue.empty() ) {
                return coop_players::intent_result::idle;
            }
            const input_msg m = it->second.queue.front();
            it->second.queue.pop_front();
            session.execute( it->second, who, m );
            return coop_players::intent_result::acted;
        }
    private:
        host_session::impl &session;
        int slot;
};

// P1-3 UI requests for a remote slot become ui_request messages for that
// slot's connection. Answers are the content default (asynchronous answers
// from the client are recorded, not applied, in P1-4).
class net_ui_sink : public coop_ui::ui_sink
{
    public:
        explicit net_ui_sink( host_session::impl &s ) : session( s ) {}
        void message( const coop_ui::ui_request &req ) override {
            session.send_ui( req.slot, req );
        }
        bool query_yn( const coop_ui::ui_request &req ) override {
            session.send_ui( req.slot, req );
            return req.default_answer;
        }
        int menu( const coop_ui::ui_request &req ) override {
            session.send_ui( req.slot, req );
            if( req.allow_cancel ) {
                return -1;
            }
            for( const coop_ui::menu_option &o : req.options ) {
                if( o.enabled ) {
                    return o.value;
                }
            }
            return -1;
        }
    private:
        host_session::impl &session;
};

} // namespace

slot_entry *host_session::impl::slot_of_peer( peer_id peer )
{
    auto ps = peer_slot.find( peer );
    if( ps == peer_slot.end() || ps->second == 0 ) {
        return nullptr;
    }
    auto it = slots.find( ps->second );
    return it == slots.end() ? nullptr : &it->second;
}

std::string host_session::impl::new_token( int slot ) const
{
    // Prototype only: not a security token (P1-7 provides identity).
    return "s" + std::to_string( slot ) + "-" + std::to_string( rng( 100000, 999999 ) );
}

void host_session::impl::reject( peer_id peer, const std::string &reason )
{
    reject_msg r;
    r.reason = reason;
    t.send( peer, encode( r ) );
    st.rejected++;
    t.disconnect( peer );
    peer_slot.erase( peer );
}

void host_session::impl::drop_peer( peer_id peer )
{
    if( slot_entry *e = slot_of_peer( peer ) ) {
        // The character stays in the world and keeps being simulated (Q3);
        // the slot stays reserved for a reconnect with its token.
        e->connected = false;
        e->peer = 0;
        e->queue.clear();
        e->results.clear();
        st.disconnects++;
    }
    peer_slot.erase( peer );
}

void host_session::impl::malformed( peer_id peer )
{
    st.malformed++;
    t.disconnect( peer );
    drop_peer( peer );
}

void host_session::impl::handle( peer_id peer, const bytes &frame )
{
    const std::optional<msg_type> type = peek_type( frame );
    if( !type ) {
        malformed( peer );
        return;
    }
    switch( *type ) {
        case msg_type::hello: {
            std::optional<hello_msg> h = decode_hello( frame );
            if( !h ) {
                malformed( peer );
                return;
            }
            handle_hello( peer, *h );
            return;
        }
        case msg_type::input: {
            std::optional<input_msg> m = decode_input( frame );
            if( !m ) {
                malformed( peer );
                return;
            }
            handle_input( peer, *m );
            return;
        }
        case msg_type::ui_answer: {
            std::optional<ui_answer_msg> a = decode_ui_answer( frame );
            slot_entry *e = slot_of_peer( peer );
            if( !a || e == nullptr ) {
                malformed( peer );
                return;
            }
            if( std::find( e->ui_sent.begin(), e->ui_sent.end(), a->request_id ) != e->ui_sent.end() ) {
                st.ui_answers++;
            }
            return;
        }
        case msg_type::bye:
            t.disconnect( peer );
            drop_peer( peer );
            return;
        default:
            // Host-to-client message types are never valid from a client.
            malformed( peer );
            return;
    }
}

void host_session::impl::handle_hello( peer_id peer, const hello_msg &h )
{
    if( peer_slot.count( peer ) == 0 || peer_slot[peer] != 0 ) {
        malformed( peer ); // unknown peer or a second hello
        return;
    }
    const std::string build = cfg.build.empty() ? local_build_id() : cfg.build;
    const std::string content = cfg.content_hash.empty() ? local_content_hash() : cfg.content_hash;
    if( h.version != protocol_version ) {
        reject( peer, "protocol version mismatch" );
        return;
    }
    if( h.build != build ) {
        reject( peer, "build mismatch" );
        return;
    }
    if( h.content_hash != content ) {
        reject( peer, "content mismatch" );
        return;
    }
    slot_entry *target = nullptr;
    bool reconnect = false;
    if( !h.token.empty() ) {
        for( auto &[s, e] : slots ) {
            if( e.token == h.token ) {
                target = &e;
            }
        }
        if( target == nullptr ) {
            reject( peer, "unknown reconnect token" );
            return;
        }
        if( target->connected ) {
            reject( peer, "slot already connected" );
            return;
        }
        reconnect = true;
    } else {
        int free_slot = 0;
        for( int s = coop_players::host_slot + 1; s <= coop_players::max_players; ++s ) {
            if( slots.count( s ) == 0 && coop_players::find_player( s ) == nullptr &&
                coop_players::info( s ).slot == 0 ) {
                free_slot = s;
                break;
            }
        }
        if( free_slot == 0 ) {
            reject( peer, "session full" );
            return;
        }
        npc *who = cfg.make_character ? cfg.make_character( free_slot ) :
                   spawn_player_character( free_slot );
        if( who == nullptr ) {
            reject( peer, "no character available" );
            return;
        }
        slot_entry e;
        e.slot = free_slot;
        e.id = who->getID();
        e.token = new_token( free_slot );
        e.source = std::make_unique<net_intent_source>( *this, free_slot );
        if( coop_players::add_player( *who, e.source.get(), free_slot ) != free_slot ) {
            reject( peer, "slot registration failed" );
            return;
        }
        slots[free_slot] = std::move( e );
        target = &slots[free_slot];
        coop_events::on_player_joined( *who, coop_events::join_kind::new_character );
    }
    target->connected = true;
    target->peer = peer;
    target->last_seq = 0;
    peer_slot[peer] = target->slot;
    welcome_msg w;
    w.slot = static_cast<uint8_t>( target->slot );
    w.character_id = target->id.get_value();
    w.token = target->token;
    w.turn = to_turns<int64_t>( calendar::turn - calendar::turn_zero );
    t.send( peer, encode( w ) );
    st.handshakes++;
    if( reconnect ) {
        st.reconnects++;
    }
    processed_this_tick = true; // send a snapshot right away
}

void host_session::impl::handle_input( peer_id peer, const input_msg &m )
{
    slot_entry *e = slot_of_peer( peer );
    if( e == nullptr ) {
        malformed( peer ); // input before a successful hello
        return;
    }
    st.inputs_received++;
    bool valid = m.seq > e->last_seq && e->queue.size() < cfg.max_queued_inputs;
    if( m.action == input_action::move ) {
        valid = valid && m.dx >= -1 && m.dx <= 1 && m.dy >= -1 && m.dy <= 1 && ( m.dx != 0 || m.dy != 0 );
    } else if( m.action == input_action::wait ) {
        valid = valid && m.dx == 0 && m.dy == 0;
    }
    if( m.seq > e->last_seq ) {
        e->last_seq = m.seq;
    }
    if( !valid ) {
        input_result_msg r;
        r.seq = m.seq;
        r.status = input_status::invalid;
        if( const Character *who = coop_players::find_player( e->slot ) ) {
            const tripoint_abs_ms pos = who->pos_abs();
            r.x = pos.x();
            r.y = pos.y();
            r.z = pos.z();
        }
        r.turn = to_turns<int64_t>( calendar::turn - calendar::turn_zero );
        e->results.push_back( r );
        st.inputs_invalid++;
        return;
    }
    e->queue.push_back( m );
}

void host_session::impl::execute( slot_entry &e, npc &who, const input_msg &m )
{
    map &here = get_map();
    input_result_msg r;
    r.seq = m.seq;
    r.status = input_status::applied;
    if( m.action == input_action::wait ) {
        who.mod_moves( -100 );
    } else {
        const tripoint_bub_ms from = who.pos_bub( here );
        const tripoint_bub_ms dest = from + tripoint_rel_ms( static_cast<int>( m.dx ), static_cast<int>( m.dy ), 0 );
        const bool free_tile = here.inbounds( dest ) && here.passable( dest ) &&
                               get_creature_tracker().creature_at( dest ) == nullptr;
        if( free_tile ) {
            who.move_to( dest, true );
        }
        if( who.pos_bub( here ) == from ) {
            r.status = input_status::blocked;
            // A refused step costs nothing; it must not loop on the same tick.
        }
    }
    const tripoint_abs_ms pos = who.pos_abs();
    r.x = pos.x();
    r.y = pos.y();
    r.z = pos.z();
    r.turn = to_turns<int64_t>( calendar::turn - calendar::turn_zero );
    e.results.push_back( r );
    if( r.status == input_status::applied ) {
        st.inputs_applied++;
    } else {
        st.inputs_blocked++;
    }
    processed_this_tick = true;
}

void host_session::impl::send_ui( int slot, const coop_ui::ui_request &req )
{
    auto it = slots.find( slot );
    if( it == slots.end() || !it->second.connected ) {
        return;
    }
    ui_request_msg m;
    m.request_id = next_ui_request++;
    m.kind = static_cast<uint8_t>( req.kind );
    m.slot = static_cast<uint8_t>( slot );
    m.popup = req.popup;
    m.allow_cancel = req.allow_cancel;
    m.default_answer = req.default_answer;
    m.text = req.text;
    for( const coop_ui::menu_option &o : req.options ) {
        m.options.push_back( o.text );
    }
    it->second.ui_sent.push_back( m.request_id );
    t.send( it->second.peer, encode( m ) );
    st.ui_requests_sent++;
}

host_session::host_session( transport &t, host_config cfg )
    : p( std::make_unique<impl>( t, std::move( cfg ) ) )
{
    p->sink = std::make_unique<net_ui_sink>( *p );
}

host_session::~host_session()
{
    stop();
}

void host_session::start()
{
    if( p->started ) {
        return;
    }
    p->started = true;
    coop_players::set_tick_hooks( [this]() {
        pump_in();
    }, [this]() {
        pump_out();
    } );
    coop_ui::set_sink( p->sink.get() );
}

void host_session::stop()
{
    if( !p->started ) {
        return;
    }
    p->started = false;
    coop_players::set_tick_hooks( nullptr, nullptr );
    coop_ui::set_sink( nullptr );
    for( auto &[s, e] : p->slots ) {
        coop_players::remove_player( e.id );
        if( e.connected ) {
            p->t.disconnect( e.peer );
        }
    }
    p->slots.clear();
    p->peer_slot.clear();
}

void host_session::pump_in()
{
    const steady::time_point start = steady::now();
    for( transport_event &ev : p->t.poll() ) {
        switch( ev.kind ) {
            case transport_event_kind::connected:
                p->peer_slot[ev.peer] = 0;
                break;
            case transport_event_kind::disconnected:
                p->drop_peer( ev.peer );
                break;
            case transport_event_kind::message:
                p->handle( ev.peer, ev.data );
                break;
        }
    }
    p->st.pump_in_us += elapsed_us( start );
}

void host_session::pump_out()
{
    const steady::time_point start = steady::now();
    p->st.ticks++;
    p->ticks_since_state++;
    for( auto &[s, e] : p->slots ) {
        if( !e.connected ) {
            continue;
        }
        for( const input_result_msg &r : e.results ) {
            p->t.send( e.peer, encode( r ) );
            p->st.results_sent++;
        }
        e.results.clear();
    }
    if( p->processed_this_tick ||
        p->ticks_since_state >= static_cast<uint64_t>( std::max( 1, p->cfg.state_every_ticks ) ) ) {
        const bytes frame = encode( snapshot() );
        for( auto &[s, e] : p->slots ) {
            if( e.connected ) {
                p->t.send( e.peer, frame );
                p->st.states_sent++;
            }
        }
        p->ticks_since_state = 0;
        p->processed_this_tick = false;
    }
    p->st.pump_out_us += elapsed_us( start );
}

int host_session::connected_clients() const
{
    int n = 0;
    for( const auto &entry : p->slots ) {
        n += entry.second.connected ? 1 : 0;
    }
    return n;
}

bool host_session::slot_reserved( int slot ) const
{
    return p->slots.count( slot ) > 0;
}

bool host_session::slot_connected( int slot ) const
{
    auto it = p->slots.find( slot );
    return it != p->slots.end() && it->second.connected;
}

state_msg host_session::snapshot() const
{
    state_msg m;
    m.turn = to_turns<int64_t>( calendar::turn - calendar::turn_zero );
    m.tick = static_cast<uint32_t>( p->st.ticks );
    for( const coop_players::player_info &pi : coop_players::active_players() ) {
        player_state ps;
        ps.slot = static_cast<uint8_t>( pi.slot );
        ps.character_id = pi.id.get_value();
        ps.alive = pi.state == coop_players::life_state::alive;
        ps.connected = pi.is_host;
        auto it = p->slots.find( pi.slot );
        if( it != p->slots.end() ) {
            ps.connected = it->second.connected;
        }
        if( const Character *c = coop_players::find_player( pi.slot ) ) {
            const tripoint_abs_ms pos = c->pos_abs();
            ps.x = pos.x();
            ps.y = pos.y();
            ps.z = pos.z();
            ps.hp = c->get_hp();
            ps.moves = c->get_moves();
        }
        m.players.push_back( ps );
    }
    return m;
}

const host_session::stats &host_session::get_stats() const
{
    return p->st;
}

// ---------------------------------------------------------------------------
// bot_client
// ---------------------------------------------------------------------------

bot_client::bot_client( transport &tr, hello_msg h ) : t( tr ), hello( std::move( h ) ) {}

void bot_client::pump()
{
    for( transport_event &ev : t.poll() ) {
        if( ev.kind == transport_event_kind::connected ) {
            if( !hello_sent ) {
                t.send( 0, encode( hello ) );
                hello_sent = true;
            }
            continue;
        }
        if( ev.kind == transport_event_kind::disconnected ) {
            disconnected = true;
            continue;
        }
        const std::optional<msg_type> type = peek_type( ev.data );
        if( !type ) {
            malformed++;
            continue;
        }
        switch( *type ) {
            case msg_type::welcome:
                if( std::optional<welcome_msg> w = decode_welcome( ev.data ) ) {
                    slot = w->slot;
                    character_id = w->character_id;
                    token = w->token;
                } else {
                    malformed++;
                }
                break;
            case msg_type::reject:
                if( std::optional<reject_msg> r = decode_reject( ev.data ) ) {
                    rejected = true;
                    reject_reason = r->reason;
                } else {
                    malformed++;
                }
                break;
            case msg_type::input_result:
                if( std::optional<input_result_msg> r = decode_input_result( ev.data ) ) {
                    auto it = sent_at.find( r->seq );
                    if( it != sent_at.end() ) {
                        latency_us.push_back( elapsed_us( it->second ) );
                        sent_at.erase( it );
                    }
                    results.push_back( *r );
                } else {
                    malformed++;
                }
                break;
            case msg_type::state:
                if( std::optional<state_msg> s = decode_state( ev.data ) ) {
                    last_state = std::move( *s );
                    states_received++;
                } else {
                    malformed++;
                }
                break;
            case msg_type::ui_request:
                if( std::optional<ui_request_msg> u = decode_ui_request( ev.data ) ) {
                    ui_requests.push_back( std::move( *u ) );
                } else {
                    malformed++;
                }
                break;
            default:
                malformed++;
                break;
        }
    }
}

bool bot_client::send_input( const input_msg &m )
{
    sent_at[m.seq] = steady::now();
    return t.send( 0, encode( m ) );
}

bool bot_client::send_move( int dx, int dy )
{
    input_msg m;
    m.seq = next_seq++;
    m.action = input_action::move;
    m.dx = static_cast<int8_t>( dx );
    m.dy = static_cast<int8_t>( dy );
    return send_input( m );
}

bool bot_client::send_wait()
{
    input_msg m;
    m.seq = next_seq++;
    m.action = input_action::wait;
    return send_input( m );
}

bool bot_client::send_raw( const bytes &frame )
{
    return t.send( 0, frame );
}

bool bot_client::answer_ui( uint32_t request_id, int value )
{
    ui_answer_msg a;
    a.request_id = request_id;
    a.value = value;
    return t.send( 0, encode( a ) );
}

void bot_client::leave()
{
    t.send( 0, encode_bye() );
    t.disconnect( 0 );
}

const player_state *bot_client::state_of( int s ) const
{
    if( !last_state ) {
        return nullptr;
    }
    for( const player_state &ps : last_state->players ) {
        if( ps.slot == s ) {
            return &ps;
        }
    }
    return nullptr;
}

} // namespace coop_session
