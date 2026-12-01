#include "coop_session.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <locale>
#include <set>
#include <utility>

#include "avatar.h"
#include "calendar.h"
#include "character.h"
#include "coop_clock.h"
#include "coop_events.h"
#include "coop_mode.h"
#include "coop_trace.h"
#include "coop_players.h"
#include "coop_ui.h"
#include "coordinates.h"
#include "creature.h"
#include "creature_tracker.h"
#include "faction.h"
#include "game.h"
#include "input_context.h"
#include "get_version.h"
#include "item.h"
#include "item_location.h"
#include "level_cache.h"
#include "line.h"
#include "field.h"
#include "trap.h"
#include "bodypart.h"
#include "map.h"
#include "mapdata.h"
#include "messages.h"
#include "debug.h"
#include "memory_fast.h"
#include "monster.h"
#include "mtype.h"
#include "npc.h"
#include "output.h"
#include "overmapbuffer.h"
#include "point.h"
#include "rng.h"
#include "type_id.h"
#include "visitable.h"
#include "worldfactory.h"
#include "event.h"
#include "event_bus.h"
#include "event_subscriber.h"
#include "itype.h"
#include "mutation.h"
#include "omdata.h"
#include "talker.h"
#include "weather.h"

static const efftype_id effect_no_sight( "no_sight" );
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

struct pending_input {
    input_msg m;
    uint64_t arrived = 0;       // host tick counter when it arrived
};

struct slot_entry {
    int slot = 0;
    character_id id;
    std::string token;
    bool connected = false;
    peer_id peer = 0;
    uint32_t last_seq = 0;
    std::deque<pending_input> queue;
    std::vector<input_result_msg> results;
    std::unique_ptr<net_intent_source> source;
    std::vector<uint32_t> ui_sent;
    double tokens = 0.0;        // rate limit bucket
    bool want_view = false;
    bool want_map = false;
    // Hash of the last map chunk sent per submap (map-syncing clients).
    std::map<std::tuple<int, int, int>, uint64_t> sent_chunks;
    bytes last_state;           // last state frame sent
    int64_t last_turn_sent = -1;    // game turn in that frame
    // P1-6c follow-up: what this client already has.
    std::map<int, uint64_t> appearance_sent;    // slot -> hash of the frame
    std::optional<tripoint_abs_omt> omt_sent;   // centre of the last overmap patch
    std::vector<log_msg> logs;                  // messages to send
    uint64_t ticks_since_sent = 0;
    // P1-7 measurement (trace only): last field id sent per tile.
    std::map<std::tuple<int64_t, int64_t, int>, int> trace_fields;
    bool dirty = true;          // must get a fresh state
};

struct monster_ref {
    uint32_t id = 0;
    weak_ptr_fast<monster> ref;
};

char ascii_of( int sym )
{
    return sym >= 32 && sym < 127 ? static_cast<char>( sym ) : '#';
}

char ascii_of( const std::string &s )
{
    if( !s.empty() && static_cast<unsigned char>( s[0] ) >= 32 &&
        static_cast<unsigned char>( s[0] ) < 127 ) {
        return s[0];
    }
    return '?';
}

int64_t game_turn()
{
    return to_turns<int64_t>( calendar::turn - calendar::turn_zero );
}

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
        std::map<peer_id, int> frames_this_tick;
        std::set<peer_id> kicked;                   // closed during this pump
        std::unique_ptr<net_ui_sink> sink;
        uint32_t next_ui_request = 1;
        bool processed_this_tick = false;
        time_point last_turn = calendar::turn_zero;
        std::vector<int64_t> last_digest;
        mutable std::map<int, tripoint_abs_ms> last_pos;  // last known player positions
        mutable std::map<const monster *, monster_ref> mon_ids;
        mutable uint32_t next_mon_id = 1;
        mutable uint64_t st_build_us = 0;
        // P1-6c shared pause
        bool paused_by_us = false;
        coop_clock::time_point last_contact{};
        coop_clock::time_point paused_frames_reset{};
        // P1-6c follow-up: combat and death messages for remote players.
        std::unique_ptr<event_subscriber> listener;
        std::map<int, std::string> last_attacker;   // slot -> who hit them last
        std::vector<transport_event> deferred;     // held while paused

        void handle( peer_id peer, const bytes &frame );
        void handle_hello( peer_id peer, const hello_msg &h );
        void handle_input( peer_id peer, const input_msg &m );
        void reject( peer_id peer, const std::string &reason );
        void drop_peer( peer_id peer );
        void malformed( peer_id peer );
        slot_entry *slot_of_peer( peer_id peer );
        std::string new_token( int slot ) const;
        input_result_msg make_result( const slot_entry &e, uint32_t seq, input_status status,
                                      result_reason reason ) const;
        void answer( slot_entry &e, uint32_t seq, input_status status, result_reason reason );
        void expire_stale( slot_entry &e );
        void flush_dead( slot_entry &e );
        void execute( slot_entry &e, npc &who, const input_msg &m );
        void do_move( npc &who, const tripoint_bub_ms &dest, input_result_msg &r );
        void do_attack( npc &who, const tripoint_bub_ms &dest, input_result_msg &r );
        void do_pickup( npc &who, const tripoint_bub_ms &where, const std::string &item,
                        input_result_msg &r );
        void do_door( npc &who, const tripoint_bub_ms &where, bool open, input_result_msg &r );
        void send_ui( int slot, const coop_ui::ui_request &req );
        void send_updates( bool world_acted );
        void receive();
        void process_event( transport_event &ev );
        void sync_map( slot_entry &e );
        // P1-6c
        void contact();
        void pause_pump();
        void on_mode_change( bool epoch_changed );
        void flush_results();
        // P1-6d: ranged weapons (aiming is a shared pause).
        void handle_aim( slot_entry &e, const input_msg &m );
        void do_fire( npc &who, const tripoint_bub_ms &target, input_result_msg &r );
        // P1-6c follow-up
        appearance_msg appearance_of( int slot ) const;
        void send_world_info( slot_entry &e, bool world_acted );
        void log_to( int slot, uint8_t kind, const std::string &text );
        void on_event( const cata::event &e, const std::string &source );

        uint32_t id_of( const shared_ptr_fast<monster> &m ) const;
        std::vector<player_state> player_states( int recipient ) const;
        state_msg build_state( int slot, const std::vector<shared_ptr_fast<monster>> *mons ) const;
        std::vector<int64_t> players_digest() const;
};

namespace
{

class net_intent_source : public coop_players::intent_source
{
    public:
        net_intent_source( host_session::impl &s, int sl ) : session( s ), slot( sl ) {}
        coop_players::intent_result act( npc &who ) override {
            auto it = session.slots.find( slot );
            if( it == session.slots.end() ) {
                return coop_players::intent_result::idle;
            }
            session.expire_stale( it->second );
            if( it->second.queue.empty() ) {
                return coop_players::intent_result::idle;
            }
            const input_msg m = it->second.queue.front().m;
            it->second.queue.pop_front();
            session.execute( it->second, who, m );
            return coop_players::intent_result::acted;
        }
    private:
        host_session::impl &session;
        int slot;
};

// P1-6c follow-up: the host's damage and death events become log messages
// for the players they concern (the host remains the only source of truth).
class log_listener : public event_subscriber
{
    public:
        explicit log_listener( host_session::impl &s ) : session( s ) {}
        void notify( const cata::event &e ) override;
        void notify( const cata::event &e, std::unique_ptr<talker> alpha,
                     std::unique_ptr<talker> beta ) override;
    private:
        host_session::impl &session;
};

// P1-3 UI requests for a remote slot become ui_request messages for that
// slot's connection. Answers are the content default (asynchronous answers
// from the client are recorded, not applied).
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

bool args_valid( const input_msg &m )
{
    const bool in_range = m.dx >= -1 && m.dx <= 1 && m.dy >= -1 && m.dy <= 1;
    const bool zero = m.dx == 0 && m.dy == 0;
    switch( m.action ) {
        case input_action::wait:
            return zero && m.item.empty();
        case input_action::move:
        case input_action::attack:
        case input_action::open_door:
        case input_action::close_door:
            return in_range && !zero && m.item.empty();
        case input_action::pickup:
            return in_range;
        case input_action::aim_begin:
        case input_action::aim_end:
            return zero && m.item.empty() && m.tx == 0 && m.ty == 0;
        case input_action::fire:
            return zero && m.item.empty() && ( m.tx != 0 || m.ty != 0 ) &&
                   std::abs( m.tx ) <= MAX_VIEW_DISTANCE && std::abs( m.ty ) <= MAX_VIEW_DISTANCE;
    }
    return false;
}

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
        if( coop_mode::paused() && coop_mode::reason() == coop_mode::pause_reason::aiming &&
            coop_mode::holder() == e->slot ) {
            coop_mode::leave_pause();       // the aiming player left
        }
        e->results.clear();
        e->last_state.clear();
        st.disconnects++;
        processed_this_tick = true;     // others see "disconnected"
    }
    peer_slot.erase( peer );
}

void host_session::impl::malformed( peer_id peer )
{
    st.malformed++;
    t.disconnect( peer );
    drop_peer( peer );
    kicked.insert( peer );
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
            kicked.insert( peer );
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
        if( !cfg.make_character && !h.name.empty() ) {
            who->name = h.name.substr( 0, 40 );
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
    target->tokens = cfg.input_burst;
    target->want_view = ( h.flags & hello_want_view ) != 0;
    target->want_map = ( h.flags & hello_want_map ) != 0;
    target->sent_chunks.clear();
    target->last_state.clear();
    target->last_turn_sent = -1;
    target->appearance_sent.clear();
    target->omt_sent.reset();
    target->logs.clear();
    target->dirty = true;
    peer_slot[peer] = target->slot;
    welcome_msg w;
    w.slot = static_cast<uint8_t>( target->slot );
    w.character_id = target->id.get_value();
    w.token = target->token;
    w.turn = game_turn();
    w.epoch = coop_mode::epoch();
    t.send( peer, encode( w ) );
    st.handshakes++;
    if( reconnect ) {
        st.reconnects++;
    }
    processed_this_tick = true; // everyone gets a snapshot right away
}

input_result_msg host_session::impl::make_result( const slot_entry &e, uint32_t seq,
        input_status status, result_reason reason ) const
{
    input_result_msg r;
    r.seq = seq;
    r.status = status;
    r.reason = reason;
    tripoint_abs_ms pos;
    if( const Character *who = coop_players::find_player( e.slot ) ) {
        pos = who->pos_abs();
    } else if( last_pos.count( e.slot ) ) {
        pos = last_pos.at( e.slot );
    }
    r.x = pos.x();
    r.y = pos.y();
    r.z = pos.z();
    r.turn = game_turn();
    return r;
}

void host_session::impl::answer( slot_entry &e, uint32_t seq, input_status status,
                                 result_reason reason )
{
    e.results.push_back( make_result( e, seq, status, reason ) );
    coop_trace::mark( "h_answer", e.slot, seq, static_cast<int>( status ), static_cast<int>( reason ) );
    switch( status ) {
        case input_status::invalid:
            st.inputs_invalid++;
            break;
        case input_status::superseded:
            st.inputs_superseded++;
            break;
        case input_status::stale:
            st.inputs_stale++;
            break;
        case input_status::rate_limited:
            st.inputs_rate_limited++;
            break;
        case input_status::applied:
            st.inputs_applied++;
            break;
        case input_status::blocked:
            st.inputs_blocked++;
            break;
        case input_status::paused:
            st.inputs_paused++;
            break;
    }
}

void host_session::impl::expire_stale( slot_entry &e )
{
    while( !e.queue.empty() &&
           st.ticks - e.queue.front().arrived > static_cast<uint64_t>( std::max( 0,
                   cfg.stale_after_ticks ) ) ) {
        answer( e, e.queue.front().m.seq, input_status::stale, result_reason::expired );
        e.queue.pop_front();
    }
}

void host_session::impl::flush_dead( slot_entry &e )
{
    if( coop_players::get_life_state( e.slot ) != coop_players::life_state::dead ) {
        return;
    }
    while( !e.queue.empty() ) {
        answer( e, e.queue.front().m.seq, input_status::invalid, result_reason::dead );
        e.queue.pop_front();
    }
}

void host_session::impl::handle_input( peer_id peer, const input_msg &m )
{
    slot_entry *e = slot_of_peer( peer );
    if( e == nullptr ) {
        malformed( peer ); // input before a successful hello
        return;
    }
    st.inputs_received++;
    coop_trace::mark( "h_recv", e->slot, m.seq, static_cast<int>( m.action ), m.dx, m.dy );
    // Order of checks: replay, rate, arguments, character state, buffer.
    if( m.seq <= e->last_seq ) {
        answer( *e, m.seq, input_status::invalid, result_reason::replayed );
        return;
    }
    e->last_seq = m.seq;
    // P1-6c: nothing sent while the world is paused, or before the last
    // pause or change of pace, is ever executed.
    if( coop_mode::paused() ) {
        // The aiming player's own shot or cancel ends their pause; everything
        // else is answered "paused" and discarded.
        const bool own_aim = coop_mode::reason() == coop_mode::pause_reason::aiming &&
                             coop_mode::holder() == e->slot &&
                             ( m.action == input_action::fire || m.action == input_action::aim_end );
        if( !own_aim ) {
            answer( *e, m.seq, input_status::paused, result_reason::world_paused );
            return;
        }
        if( !args_valid( m ) ) {
            answer( *e, m.seq, input_status::invalid, result_reason::bad_args );
            return;
        }
        handle_aim( *e, m );
        return;
    }
    if( m.epoch != coop_mode::epoch() ) {
        st.inputs_old_epoch++;
        answer( *e, m.seq, input_status::stale, result_reason::old_epoch );
        return;
    }
    if( e->tokens < 1.0 ) {
        answer( *e, m.seq, input_status::rate_limited, result_reason::too_fast );
        return;
    }
    e->tokens -= 1.0;
    if( !args_valid( m ) ) {
        answer( *e, m.seq, input_status::invalid, result_reason::bad_args );
        return;
    }
    if( m.action == input_action::aim_begin || m.action == input_action::aim_end ||
        m.action == input_action::fire ) {
        handle_aim( *e, m );
        return;
    }
    if( coop_players::get_life_state( e->slot ) == coop_players::life_state::dead ) {
        answer( *e, m.seq, input_status::invalid, result_reason::dead );
        return;
    }
    if( m.action == input_action::move ) {
        // P1-7: one pending movement per player. A movement input that has
        // not run yet is replaced by the newer one (answered "superseded"),
        // so movement never piles up behind the action cost and never runs
        // as a burst after a stall. Other actions keep their place and order.
        for( auto it = e->queue.begin(); it != e->queue.end(); ) {
            if( it->m.action == input_action::move ) {
                answer( *e, it->m.seq, input_status::superseded, result_reason::newer_move );
                it = e->queue.erase( it );
            } else {
                ++it;
            }
        }
    }
    if( e->queue.size() >= std::max<size_t>( 1, cfg.max_queued_inputs ) ) {
        // Newest intent wins: the oldest waiting input is dropped.
        answer( *e, e->queue.front().m.seq, input_status::superseded, result_reason::buffer_full );
        e->queue.pop_front();
    }
    pending_input pi;
    pi.m = m;
    pi.arrived = st.ticks;
    e->queue.push_back( pi );
    if( coop_trace::enabled() ) {
        const Character *who = coop_players::find_player( e->slot );
        coop_trace::mark( "h_queue", e->slot, m.seq, static_cast<int64_t>( e->queue.size() ),
                          who != nullptr ? who->get_moves() : 0 );
    }
}

void host_session::impl::execute( slot_entry &e, npc &who, const input_msg &m )
{
    const steady::time_point start = steady::now();
    coop_trace::mark( "h_exec", e.slot, m.seq, static_cast<int>( m.action ), who.get_moves(),
                      coop_mode::epoch() );
    map &here = get_map();
    input_result_msg r = make_result( e, m.seq, input_status::applied, result_reason::none );
    const tripoint_bub_ms from = who.pos_bub( here );
    const tripoint_bub_ms dest = from + tripoint_rel_ms( static_cast<int>( m.dx ),
                                 static_cast<int>( m.dy ), 0 );
    switch( m.action ) {
        case input_action::wait:
            who.mod_moves( -100 );
            break;
        case input_action::move:
            do_move( who, dest, r );
            break;
        case input_action::attack:
            do_attack( who, dest, r );
            break;
        case input_action::pickup:
            do_pickup( who, dest, m.item, r );
            break;
        case input_action::open_door:
            do_door( who, dest, true, r );
            break;
        case input_action::close_door:
            do_door( who, dest, false, r );
            break;
        case input_action::aim_begin:
        case input_action::aim_end:
        case input_action::fire:
            break;      // handled on arrival (handle_aim)
    }
    const tripoint_abs_ms pos = who.pos_abs();
    r.x = pos.x();
    r.y = pos.y();
    r.z = pos.z();
    e.results.push_back( r );
    coop_trace::mark( "h_done", e.slot, m.seq, static_cast<int>( r.status ), who.get_moves(),
                      pos.x() * 100000LL + pos.y() );
    switch( r.status ) {
        case input_status::applied:
            st.inputs_applied++;
            break;
        case input_status::blocked:
            st.inputs_blocked++;
            break;
        default:
            st.inputs_invalid++;
            break;
    }
    processed_this_tick = true;
    st.execute_us += elapsed_us( start );
}

void host_session::impl::do_move( npc &who, const tripoint_bub_ms &dest, input_result_msg &r )
{
    map &here = get_map();
    if( !here.inbounds( dest ) ) {
        r.status = input_status::blocked;
        r.reason = result_reason::out_of_bounds;
        return;
    }
    if( Creature *c = get_creature_tracker().creature_at( dest ) ) {
        // Like vanilla: walking into a hostile monster attacks it.
        monster *mon = c->as_monster();
        if( mon != nullptr && mon->friendly == 0 ) {
            do_attack( who, dest, r );
            return;
        }
        r.status = input_status::blocked;
        r.reason = result_reason::occupied;
        return;
    }
    const tripoint_bub_ms from = who.pos_bub( here );
    const bool inside = !here.is_outside( from );
    if( here.open_door( who, dest, inside, true ) ) {
        // Like vanilla: walking into a closed door opens it.
        here.open_door( who, dest, inside );
        who.mod_moves( -100 );
        r.reason = result_reason::opened_door;
        st.doors++;
        return;
    }
    if( here.passable( dest ) ) {
        who.move_to( dest, true );
    }
    if( who.pos_bub( here ) == from ) {
        // A refused step costs nothing.
        r.status = input_status::blocked;
        r.reason = result_reason::impassable;
    }
}

void host_session::impl::do_attack( npc &who, const tripoint_bub_ms &dest, input_result_msg &r )
{
    map &here = get_map();
    if( !here.inbounds( dest ) ) {
        r.status = input_status::blocked;
        r.reason = result_reason::out_of_bounds;
        return;
    }
    Creature *c = get_creature_tracker().creature_at( dest );
    if( c == nullptr || c == &who ) {
        r.status = input_status::blocked;
        r.reason = result_reason::no_target;
        return;
    }
    if( const Character *ch = c->as_character() ) {
        if( coop_players::is_player_character( *ch ) ) {
            r.status = input_status::invalid;   // no player-versus-player
            r.reason = result_reason::player_target;
            return;
        }
    }
    monster *mon = c->as_monster();
    if( mon == nullptr || mon->friendly != 0 ) {
        r.status = input_status::invalid;
        r.reason = result_reason::not_hostile;
        return;
    }
    if( !who.sees( here, *mon ) ) {
        r.status = input_status::blocked;
        r.reason = result_reason::not_visible;
        return;
    }
    const int hp_before = mon->get_hp();
    who.melee_attack( *mon, true );
    const int dealt = std::max( 0, hp_before - std::max( 0, mon->get_hp() ) );
    r.detail = dealt;
    r.text = mon->get_name();
    r.reason = mon->is_dead() ? result_reason::target_killed :
               dealt > 0 ? result_reason::hit : result_reason::missed;
    st.attacks++;
}

void host_session::impl::do_pickup( npc &who, const tripoint_bub_ms &where,
                                    const std::string &item_id, input_result_msg &r )
{
    map &here = get_map();
    if( !here.inbounds( where ) ) {
        r.status = input_status::blocked;
        r.reason = result_reason::out_of_bounds;
        return;
    }
    item *found = nullptr;
    for( item &it : here.i_at( where ) ) {
        if( item_id.empty() || it.typeId().str() == item_id ) {
            found = &it;
            break;
        }
    }
    if( found == nullptr ) {
        r.status = input_status::blocked;
        r.reason = result_reason::no_item;
        return;
    }
    if( !who.can_pickWeight( *found, false ) || !who.can_add( *found ) ) {
        r.status = input_status::blocked;
        r.reason = result_reason::cannot_carry;
        return;
    }
    const item copy = *found;
    const int cost = who.item_handling_cost( copy );
    item_location loc = who.i_add( copy, true, nullptr, nullptr, false, true );
    if( !loc ) {
        r.status = input_status::blocked;
        r.reason = result_reason::cannot_carry;
        return;
    }
    here.i_rem( where, found );
    who.mod_moves( -cost );
    r.reason = result_reason::picked_up;
    r.text = copy.tname();
    r.detail = 1;
    st.pickups++;
}

void host_session::impl::do_door( npc &who, const tripoint_bub_ms &where, bool open,
                                  input_result_msg &r )
{
    map &here = get_map();
    if( !here.inbounds( where ) ) {
        r.status = input_status::blocked;
        r.reason = result_reason::out_of_bounds;
        return;
    }
    const bool inside = !here.is_outside( who.pos_bub( here ) );
    if( open ) {
        if( !here.open_door( who, where, inside, true ) ) {
            r.status = input_status::blocked;
            r.reason = result_reason::not_a_door;
            return;
        }
        here.open_door( who, where, inside );
    } else {
        if( !here.close_door( where, inside, true ) ) {
            r.status = input_status::blocked;
            r.reason = result_reason::not_a_door;
            return;
        }
        // Like vanilla's close action: nothing may be in the doorway.
        if( get_creature_tracker().creature_at( where ) != nullptr ) {
            r.status = input_status::blocked;
            r.reason = result_reason::occupied;
            return;
        }
        if( !here.i_at( where ).empty() ) {
            r.status = input_status::blocked;
            r.reason = result_reason::door_blocked;
            return;
        }
        here.close_door( where, inside, false );
    }
    who.mod_moves( -100 );
    st.doors++;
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

uint32_t host_session::impl::id_of( const shared_ptr_fast<monster> &m ) const
{
    auto it = mon_ids.find( m.get() );
    if( it != mon_ids.end() ) {
        shared_ptr_fast<monster> alive = it->second.ref.lock();
        if( alive && alive.get() == m.get() ) {
            return it->second.id;
        }
    }
    monster_ref ref;
    ref.id = next_mon_id++;
    ref.ref = m;
    mon_ids[m.get()] = ref;
    return ref.id;
}

std::vector<player_state> host_session::impl::player_states( int recipient ) const
{
    std::vector<player_state> out;
    for( const coop_players::player_info &pi : coop_players::active_players() ) {
        player_state ps;
        ps.slot = static_cast<uint8_t>( pi.slot );
        ps.character_id = pi.id.get_value();
        ps.alive = pi.state == coop_players::life_state::alive;
        ps.connected = pi.is_host;
        auto it = slots.find( pi.slot );
        if( it != slots.end() ) {
            ps.connected = it->second.connected;
        }
        tripoint_abs_ms pos;
        const Character *c = coop_players::find_player( pi.slot );
        if( c != nullptr ) {
            ps.name = c->get_name();
        }
        if( c != nullptr && !c->is_dead_state() ) {
            pos = c->pos_abs();
            last_pos[pi.slot] = pos;
            ps.hp = c->get_hp();
            ps.hp_max = c->get_hp_max();
            if( pi.slot == recipient ) {
                ps.moves = c->get_moves();
            }
        } else {
            // Dead (or unloaded): last known position, no HP.
            ps.alive = ps.alive && c != nullptr;
            if( last_pos.count( pi.slot ) ) {
                pos = last_pos.at( pi.slot );
            }
            if( c != nullptr ) {
                ps.hp_max = c->get_hp_max();
            }
        }
        ps.x = pos.x();
        ps.y = pos.y();
        ps.z = pos.z();
        out.push_back( ps );
    }
    return out;
}

state_msg host_session::impl::build_state( int slot,
        const std::vector<shared_ptr_fast<monster>> *mons ) const
{
    const steady::time_point start = steady::now();
    state_msg m;
    m.turn = game_turn();
    m.tick = static_cast<uint32_t>( st.ticks );
    m.players = player_states( slot );
    {
        const coop_mode::view v = coop_mode::current_view();
        m.paused = v.paused;
        m.pause_reason = static_cast<uint8_t>( v.reason );
        m.pause_holder = v.holder;
        m.epoch = v.epoch;
        const weather_manager &w = get_weather();
        m.weather = w.weather_id.str();
        m.temperature_mk = static_cast<int32_t>( units::to_kelvin( w.temperature ) * 1000.0f );
        m.windspeed = w.windspeed;
        m.winddirection = w.winddirection;
        m.humidity = static_cast<int32_t>( w.weather_precise->humidity );
        m.pressure = static_cast<int32_t>( w.weather_precise->pressure );
    }
    const Character *me = coop_players::find_player( slot );
    auto entry = slots.find( slot );
    if( me != nullptr && !me->is_dead_state() ) {
        map &here = get_map();
        const tripoint_bub_ms my_pos = me->pos_bub( here );
        // Monsters this player's character can see, nearest first.
        std::vector<std::pair<int, const shared_ptr_fast<monster> *>> seen;
        const std::vector<shared_ptr_fast<monster>> &list = mons != nullptr ? *mons :
                get_creature_tracker().get_monsters_list();
        for( const shared_ptr_fast<monster> &mp : list ) {
            if( !mp ) {
                continue;
            }
            const int d = rl_dist( my_pos, mp->pos_bub( here ) );
            if( d > cfg.monster_radius || !me->sees( here, *mp ) ) {
                continue;
            }
            seen.emplace_back( d, &mp );
        }
        std::stable_sort( seen.begin(), seen.end(), []( const auto & a, const auto & b ) {
            return a.first < b.first;
        } );
        for( const auto &dm : seen ) {
            if( m.monsters.size() >= std::min( cfg.max_monsters, static_cast<size_t>( 64 ) ) ) {
                break;
            }
            monster &mon = **dm.second;
            monster_state ms;
            ms.id = id_of( *dm.second );
            ms.type = mon.type->id.str();
            const tripoint_abs_ms p = mon.pos_abs();
            ms.x = p.x();
            ms.y = p.y();
            ms.z = p.z();
            ms.hp = std::max( 0, mon.get_hp() );
            ms.hp_max = mon.get_hp_max();
            ms.dead = mon.is_dead();
            if( !ms.dead ) {
                if( const Creature *target = mon.attack_target() ) {
                    if( const Character *tc = target->as_character() ) {
                        ms.target_slot = static_cast<uint8_t>( coop_players::slot_of( tc->getID() ) );
                    }
                }
            }
            m.monsters.push_back( ms );
        }
        // Private state: only in this player's own snapshot.
        self_state self;
        self.slot = static_cast<uint8_t>( slot );
        Character &mine = *coop_players::find_player( slot );
        if( const item_location wielded = mine.get_wielded_item() ) {
            self.wielded = wielded->tname();
        }
        // Everything carried, worn or wielded, including container contents.
        mine.visit_items( [&self]( const item_location & it ) {
            if( self.items.size() >= 64 ) {
                return VisitResponse::ABORT;
            }
            self.items.push_back( it->typeId().str() );
            return VisitResponse::NEXT;
        } );
        for( const bodypart_id &bp : mine.get_all_body_parts( get_body_part_flags::only_main ) ) {
            self_state::part pt;
            pt.id = bp.id().str();
            pt.hp = mine.get_part_hp_cur( bp );
            pt.hp_max = mine.get_part_hp_max( bp );
            self.parts.push_back( pt );
        }
        m.self = self;
        if( entry != slots.end() && entry->second.want_view ) {
            const int r = std::clamp( cfg.view_radius, 0, ( max_view_size - 1 ) / 2 );
            m.view_w = static_cast<uint8_t>( 2 * r + 1 );
            m.view_h = m.view_w;
            m.view.reserve( static_cast<size_t>( m.view_w ) * m.view_h );
            creature_tracker &creatures = get_creature_tracker();
            // Same rule as Character::sees( tile ) / Creature::sees( tile ),
            // with the character's sight ranges computed once per snapshot
            // instead of three times per tile.
            const int clairvoyance = me->clairvoyance();
            const int range_day = me->sight_range( default_daylight_level() );
            const int range_night = me->sight_range( 0 );
            const int range_max = std::max( range_day, range_night );
            const bool no_sight = me->has_effect( effect_no_sight );
            std::map<float, int> range_at_light;
            const auto tile_visible = [&]( const tripoint_bub_ms & q ) {
                const int wanted = rl_dist( my_pos, q );
                if( wanted < MAX_CLAIRVOYANCE && wanted < clairvoyance ) {
                    return true;
                }
                const float light = here.ambient_light_at( q );
                auto cached = range_at_light.find( light );
                if( cached == range_at_light.end() ) {
                    cached = range_at_light.emplace( light, me->sight_range( light ) ).first;
                }
                const int range_min = std::min( cached->second, range_max );
                const bool lit = light > here.get_cache_ref( q.z() ).natural_light_level_cache;
                if( !( wanted <= range_min || ( wanted <= range_max && lit ) ) ) {
                    return false;
                }
                const int range = no_sight ? 1 : lit ? MAX_VIEW_DISTANCE : range_min;
                return here.sees( my_pos, q, range );
            };
            for( int dy = -r; dy <= r; ++dy ) {
                for( int dx = -r; dx <= r; ++dx ) {
                    const tripoint_bub_ms q = my_pos + tripoint_rel_ms( dx, dy, 0 );
                    char g = ' ';
                    if( here.inbounds( q ) && ( ( dx == 0 && dy == 0 ) || tile_visible( q ) ) ) {
                        if( const Creature *c = creatures.creature_at( q ) ) {
                            if( c == me ) {
                                g = '@';
                            } else if( const Character *ch = c->as_character() ) {
                                const int s = coop_players::slot_of( ch->getID() );
                                g = s > 0 ? static_cast<char>( '0' + s ) : 'N';
                            } else if( const monster *mon = c->as_monster() ) {
                                g = ascii_of( mon->symbol() );
                            }
                        } else if( !here.i_at( q ).empty() ) {
                            g = ascii_of( here.i_at( q ).begin()->symbol() );
                        } else if( here.has_furn( q ) ) {
                            g = ascii_of( here.furn( q ).obj().symbol() );
                        } else {
                            g = ascii_of( here.ter( q ).obj().symbol() );
                        }
                    }
                    m.view.push_back( g );
                }
            }
        }
    }
    st_build_us += elapsed_us( start );
    return m;
}

void host_session::impl::sync_map( slot_entry &e )
{
    const steady::time_point start = steady::now();
    coop_trace::mark( "h_sync", e.slot );
    const Character *who = coop_players::find_player( e.slot );
    if( who == nullptr || who->is_dead_state() ) {
        return;
    }
    map &here = get_map();
    const tripoint_abs_sm center = project_to<coords::sm>( who->pos_abs() );
    const int r = std::max( 0, cfg.map_radius_sm );
    // The character's level and the one above (roofs decide indoor light).
    for( int dz = 0; dz <= ( center.z() < OVERMAP_HEIGHT ? 1 : 0 ); ++dz ) {
        for( int dy = -r; dy <= r; ++dy ) {
            for( int dx = -r; dx <= r; ++dx ) {
                const tripoint_abs_sm sm = center + tripoint_rel_sm( dx, dy, dz );
                map_chunk_msg c;
                c.x = sm.x();
                c.y = sm.y();
                c.z = sm.z();
                const tripoint_bub_ms origin = here.get_bub( project_to<coords::ms>( sm ) );
                c.known = here.inbounds( origin ) &&
                          here.inbounds( origin + tripoint_rel_ms( chunk_size - 1, chunk_size - 1, 0 ) );
                if( c.known ) {
                    std::map<std::string, uint8_t> item_index;
                    c.tiles.reserve( chunk_size * chunk_size );
                    for( int y = 0; y < chunk_size; ++y ) {
                        for( int x = 0; x < chunk_size; ++x ) {
                            const tripoint_bub_ms p = origin + tripoint_rel_ms( x, y, 0 );
                            chunk_tile t;
                            t.ter = static_cast<uint16_t>( here.ter( p ).to_i() );
                            t.furn = static_cast<uint16_t>( here.furn( p ).to_i() );
                            // Only a trap placed on the tile. A trap built into the
                            // terrain (tr_at() returns it too) comes with the
                            // terrain on the client; sending it would make the
                            // client place it a second time.
                            const trap_id placed = here.tr_at( p ).loadid;
                            t.trap = placed == here.ter( p )->trap ? 0 :
                                     static_cast<uint16_t>( placed.to_i() );
                            const field &f = here.field_at( p );
                            const field_type_id ft = f.displayed_field_type();
                            if( ft ) {
                                t.field = static_cast<uint16_t>( ft.to_i() );
                                t.field_intensity = static_cast<uint8_t>( std::clamp( f.displayed_intensity(), 0, 255 ) );
                            }
                            const map_stack items = here.i_at( p );
                            if( !items.empty() ) {
                                // A corpse is drawn by the monster it was
                                // ("corpse_mon_zombie"): send that too, or the
                                // client shows a generic corpse (gore pile).
                                const item &top = *items.begin();
                                const mtype *corpse = top.is_corpse() ? top.get_mtype() : nullptr;
                                const std::string id = corpse != nullptr ?
                                                       top.typeId().str() + "|" + corpse->id.str() : top.typeId().str();
                                auto found = item_index.find( id );
                                if( found == item_index.end() && item_index.size() < 255 ) {
                                    c.items.push_back( id );
                                    found = item_index.emplace( id, static_cast<uint8_t>( c.items.size() ) ).first;
                                }
                                t.item = found == item_index.end() ? 0 : found->second;
                                t.more_items = items.size() > 1;
                            }
                            c.tiles.push_back( t );
                        }
                    }
                }
                if( coop_trace::enabled() && c.known ) {
                    // P1-7 measurement: every field the host has in this
                    // chunk at sync time (sent or not).
                    for( int i = 0; i < chunk_size * chunk_size; ++i ) {
                        if( c.tiles[i].field != 0 ) {
                            coop_trace::mark( "h_has", e.slot,
                                              ( static_cast<int64_t>( c.x ) * chunk_size + i % chunk_size ) * 100000 +
                                              static_cast<int64_t>( c.y ) * chunk_size + i / chunk_size, c.z,
                                              c.tiles[i].field );
                        }
                    }
                }
                const bytes frame = encode( c );
                uint64_t h = 1469598103934665603ULL;
                for( const uint8_t b : frame ) {
                    h ^= b;
                    h *= 1099511628211ULL;
                }
                const std::tuple<int, int, int> key( c.x, c.y, c.z );
                auto sent = e.sent_chunks.find( key );
                if( sent != e.sent_chunks.end() && sent->second == h ) {
                    continue;
                }
                e.sent_chunks[key] = h;
                if( coop_trace::enabled() && c.known ) {
                    // P1-7 measurement: every field change this chunk carries
                    // for this client (tile, field id, intensity; 0 = gone).
                    for( int i = 0; i < chunk_size * chunk_size; ++i ) {
                        const int64_t ax = static_cast<int64_t>( c.x ) * chunk_size + i % chunk_size;
                        const int64_t ay = static_cast<int64_t>( c.y ) * chunk_size + i / chunk_size;
                        const std::tuple<int64_t, int64_t, int> tile( ax, ay, c.z );
                        const int fid = c.tiles[i].field;
                        auto last = e.trace_fields.find( tile );
                        const int before = last == e.trace_fields.end() ? 0 : last->second;
                        if( fid != before ) {
                            coop_trace::mark( "h_field", e.slot, ax * 100000 + ay, c.z, fid,
                                              c.tiles[i].field_intensity );
                            e.trace_fields[tile] = fid;
                        }
                    }
                }
                t.send( e.peer, frame );
                st.chunks_sent++;
                st.chunk_bytes += frame.size();
            }
        }
    }
    st.map_sync_us += elapsed_us( start );
}

std::vector<int64_t> host_session::impl::players_digest() const
{
    std::vector<int64_t> d;
    for( const coop_players::player_info &pi : coop_players::active_players() ) {
        d.push_back( pi.slot );
        d.push_back( pi.state == coop_players::life_state::alive ? 1 : 0 );
        if( const Character *c = coop_players::find_player( pi.slot ) ) {
            const tripoint_abs_ms p = c->pos_abs();
            d.push_back( p.x() );
            d.push_back( p.y() );
            d.push_back( p.z() );
            d.push_back( c->get_hp() );
        }
    }
    return d;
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
    p->last_turn = calendar::turn;
    coop_players::set_tick_hooks( [this]() {
        pump_in();
    }, [this]() {
        pump_out();
    } );
    coop_players::set_turn_end_hook( [this]() {
        flush_turn();
    } );
    coop_players::set_between_ticks_hook( [this]() {
        poll_between_ticks();
    } );
    coop_ui::set_sink( p->sink.get() );
    // The shared pause.
    p->last_contact = coop_clock::now();
    coop_mode::set_change_hook( [this]( bool epoch_changed ) {
        p->on_mode_change( epoch_changed );
    } );
    coop_mode::set_resume_hook( [this]() {
        p->contact();
    } );
    set_input_background_hook( [this]() {
        background_poll();
    } );
    p->listener = std::make_unique<log_listener>( *p );
    get_event_bus().subscribe( p->listener.get() );
}

void host_session::stop()
{
    if( !p->started ) {
        return;
    }
    p->started = false;
    coop_players::set_tick_hooks( nullptr, nullptr );
    coop_players::set_turn_end_hook( nullptr );
    coop_players::set_between_ticks_hook( nullptr );
    coop_ui::set_sink( nullptr );
    set_input_background_hook( nullptr );
    coop_mode::set_change_hook( nullptr );
    coop_mode::set_resume_hook( nullptr );
    if( p->listener ) {
        get_event_bus().unsubscribe( p->listener.get() );
        p->listener.reset();
    }
    // No pause outlives the session (a host screen's or a player's aim).
    p->paused_by_us = false;
    coop_mode::leave_pause();
    p->deferred.clear();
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
    p->contact();
    // Once per tick: the flood counter and the rate limit refill. Polls
    // between ticks only receive, so they never loosen either limit.
    p->frames_this_tick.clear();
    for( auto &[s, e] : p->slots ) {
        e.tokens = std::min( p->cfg.input_burst, e.tokens + p->cfg.inputs_per_tick );
    }
    p->receive();
    p->st.pump_in_us += elapsed_us( start );
}

void host_session::poll_between_ticks()
{
    const steady::time_point start = steady::now();
    p->contact();
    if( coop_mode::paused() ) {
        // A held pause (a player aiming) has no ticks: the flood counter
        // restarts every tick length instead.
        const coop_clock::time_point now = coop_clock::now();
        if( now - p->paused_frames_reset >= std::chrono::milliseconds( 100 ) ) {
            p->paused_frames_reset = now;
            p->frames_this_tick.clear();
        }
    }
    p->receive();
    // Remote players that still have moves act now (never while paused);
    // then results and changed states go out without waiting for the tick.
    if( !coop_mode::paused() ) {
        coop_players::act_now();
    }
    p->send_updates( false );
    p->st.between_tick_polls++;
    p->st.between_tick_us += elapsed_us( start );
}

void host_session::impl::receive()
{
    kicked.clear();
    for( transport_event &ev : t.poll() ) {
        process_event( ev );
    }
    for( auto &[s, e] : slots ) {
        flush_dead( e );
        expire_stale( e );
    }
}

void host_session::impl::process_event( transport_event &ev )
{
    if( kicked.count( ev.peer ) ) {
        return;     // closed earlier in this pump: ignore the rest
    }
    {
        switch( ev.kind ) {
            case transport_event_kind::connected:
                peer_slot[ev.peer] = 0;
                break;
            case transport_event_kind::disconnected:
                drop_peer( ev.peer );
                break;
            case transport_event_kind::message:
                if( ++frames_this_tick[ev.peer] > cfg.max_frames_per_tick ) {
                    // Flood: close the connection, ignore what is left.
                    st.floods++;
                    t.disconnect( ev.peer );
                    drop_peer( ev.peer );
                    kicked.insert( ev.peer );
                    break;
                }
                handle( ev.peer, ev.data );
                break;
        }
    }
}

// ---- the shared pause and aiming ---------------------------------------------

void host_session::impl::contact()
{
    last_contact = coop_clock::now();
    if( paused_by_us ) {
        // The host's game is running again (it left its screen): one shared
        // resume. A pause held by an aiming player continues.
        paused_by_us = false;
        if( coop_mode::reason() == coop_mode::pause_reason::host_screen ) {
            coop_mode::leave_pause();
        }
    }
    if( deferred.empty() ) {
        return;
    }
    if( coop_mode::paused() ) {
        // A player's aiming pause continues after the host's screen closed:
        // only that player's shot or cancel, held while the host was in the
        // screen, is handled now (it ends the pause); everything else waits
        // until the game runs again.
        std::vector<transport_event> held = std::move( deferred );
        deferred.clear();
        kicked.clear();
        for( transport_event &ev : held ) {
            if( coop_mode::paused() && ev.kind == transport_event_kind::message &&
                peek_type( ev.data ) == msg_type::input ) {
                process_event( ev );
            } else {
                deferred.push_back( std::move( ev ) );
            }
        }
        if( coop_mode::paused() || deferred.empty() ) {
            return;
        }
    }
    // Messages that arrived while the host was inside a screen are handled
    // now, in their order.
    std::vector<transport_event> held = std::move( deferred );
    deferred.clear();
    kicked.clear();
    for( transport_event &ev : held ) {
        process_event( ev );
    }
}

void host_session::impl::on_mode_change( bool epoch_changed )
{
    for( auto &[s, e] : slots ) {
        if( epoch_changed ) {
            // Inputs queued before a pause or a change of pace never run
            // after it.
            while( !e.queue.empty() ) {
                st.inputs_old_epoch++;
                answer( e, e.queue.front().m.seq, input_status::stale, result_reason::old_epoch );
                e.queue.pop_front();
            }
        }
        e.dirty = true;
    }
    processed_this_tick = true;
}

void host_session::impl::flush_results()
{
    for( auto &[s, e] : slots ) {
        if( e.connected ) {
            for( const input_result_msg &r : e.results ) {
                t.send( e.peer, encode( r ) );
                st.results_sent++;
            }
            for( const log_msg &l : e.logs ) {
                t.send( e.peer, encode( l ) );
            }
        }
        e.results.clear();
        e.logs.clear();
    }
}

void host_session::impl::pause_pump()
{
    st.pause_polls++;
    for( transport_event &ev : t.poll() ) {
        if( ev.kind == transport_event_kind::message &&
            peek_type( ev.data ) == msg_type::input ) {
            slot_entry *e = slot_of_peer( ev.peer );
            std::optional<input_msg> m = decode_input( ev.data );
            if( e != nullptr && m && m->seq > e->last_seq &&
                coop_mode::reason() == coop_mode::pause_reason::aiming &&
                coop_mode::holder() == e->slot &&
                ( m->action == input_action::fire || m->action == input_action::aim_end ) ) {
                // The aiming player's shot or cancel while the host is in a
                // screen: kept, and handled as soon as the host's game
                // continues (it ends the aiming pause).
                deferred.push_back( std::move( ev ) );
                continue;
            }
            if( e != nullptr && m && m->seq > e->last_seq ) {
                // Answered at once, never queued: nothing typed during the
                // pause runs after it.
                e->last_seq = m->seq;
                st.inputs_received++;
                answer( *e, m->seq, input_status::paused, result_reason::world_paused );
                continue;
            }
        }
        // Everything else (joins, leaves, settings, malformed frames) is
        // handled when the game continues, in arrival order.
        deferred.push_back( std::move( ev ) );
    }
    flush_results();
}

void host_session::impl::handle_aim( slot_entry &e, const input_msg &m )
{
    input_result_msg r = make_result( e, m.seq, input_status::applied, result_reason::none );
    npc *who = dynamic_cast<npc *>( coop_players::find_player( e.slot ) );
    const bool holds = coop_mode::paused() && coop_mode::reason() == coop_mode::pause_reason::aiming &&
                       coop_mode::holder() == e.slot;
    switch( m.action ) {
        case input_action::aim_begin: {
            const item_location gun = who != nullptr ? who->get_wielded_item() : item_location();
            if( coop_players::get_life_state( e.slot ) == coop_players::life_state::dead ) {
                r.status = input_status::invalid;
                r.reason = result_reason::dead;
            } else if( coop_mode::paused() ) {
                r.status = input_status::blocked;
                r.reason = result_reason::pause_busy;
            } else if( !gun || !gun->is_gun() ) {
                r.status = input_status::invalid;
                r.reason = result_reason::no_gun;
            } else {
                // Aiming stops the world for everyone until this player fires
                // or cancels (or disconnects, or the host ends it).
                coop_mode::enter_pause( coop_mode::pause_reason::aiming, e.slot );
                st.pauses++;
                r.reason = result_reason::aiming;
                r.text = gun->tname();
            }
            break;
        }
        case input_action::aim_end:
        case input_action::fire:
            if( !holds ) {
                // A shot needs its own aim (and so its own pause).
                r.status = input_status::invalid;
                r.reason = result_reason::not_aiming;
                break;
            }
            if( m.action == input_action::aim_end ) {
                coop_mode::leave_pause();
                break;
            }
            if( who == nullptr ) {
                r.status = input_status::invalid;
                r.reason = result_reason::dead;
            } else {
                const tripoint_bub_ms target = who->pos_bub() + tripoint_rel_ms( static_cast<int>( m.tx ),
                                               static_cast<int>( m.ty ), 0 );
                do_fire( *who, target, r );
            }
            coop_mode::leave_pause();
            break;
        default:
            break;
    }
    e.results.push_back( r );
    processed_this_tick = true;
}

// The shot itself: the host's simulation, as for any character (vanilla
// Character::fire_gun with the wielded gun's current mode).
void host_session::impl::do_fire( npc &who, const tripoint_bub_ms &target, input_result_msg &r )
{
    map &here = get_map();
    const item_location gun = who.get_wielded_item();
    if( !gun || !gun->is_gun() ) {
        r.status = input_status::invalid;
        r.reason = result_reason::no_gun;
        return;
    }
    if( !gun->ammo_sufficient( &who ) ) {
        r.status = input_status::blocked;
        r.reason = result_reason::no_ammo;
        return;
    }
    if( !here.inbounds( target ) || rl_dist( who.pos_bub(), target ) > gun->gun_range( &who ) ) {
        r.status = input_status::blocked;
        r.reason = result_reason::out_of_range;
        return;
    }
    if( !who.sees( here, target ) ) {
        r.status = input_status::blocked;
        r.reason = result_reason::not_visible;
        return;
    }
    // The gun's current fire mode (single, burst, auto), as an NPC fires it.
    gun_mode mode = gun->gun_current_mode();
    r.detail = who.fire_gun( here, target, std::max( 1, mode.qty ), *mode, item_location() );
    r.reason = result_reason::fired;
    r.text = gun->tname();
}

void log_listener::notify( const cata::event &e )
{
    session.on_event( e, std::string() );
}

void log_listener::notify( const cata::event &e, std::unique_ptr<talker>,
                           std::unique_ptr<talker> beta )
{
    // Only damage events name their source here. Other events carry talkers
    // for items that may no longer exist (wearing, wielding): never touch them.
    if( e.type() != event_type::character_takes_damage ) {
        session.on_event( e, std::string() );
        return;
    }
    // "the zombie dog" (the game's display name, with its article).
    session.on_event( e, beta ? beta->disp_name() : std::string() );
}

void host_session::impl::log_to( int slot, uint8_t kind, const std::string &text )
{
    auto it = slots.find( slot );
    if( it == slots.end() ) {
        return;
    }
    log_msg m;
    m.kind = kind;
    m.text = text;
    it->second.logs.push_back( m );
    processed_this_tick = true;
}

void host_session::impl::on_event( const cata::event &e, const std::string &source )
{
    if( e.type() == event_type::character_takes_damage ) {
        const int slot = coop_players::slot_of( e.get<character_id>( "character" ) );
        const int damage = e.get<int>( "damage" );
        if( slot <= coop_players::host_slot || damage <= 0 ) {
            return;
        }
        const std::string part = body_part_name( e.get<bodypart_id>( "bodypart" ) );
        if( !source.empty() ) {
            last_attacker[slot] = source;
            log_to( slot, 2, uppercase_first_letter( string_format( "%s hits your %s for %d damage.", source,
                    part, damage ) ) );
        } else {
            log_to( slot, 2, string_format( "Your %s takes %d damage.", part, damage ) );
        }
    } else if( e.type() == event_type::character_dies ) {
        const int slot = coop_players::slot_of( e.get<character_id>( "character" ) );
        if( slot == coop_players::host_slot ) {
            // The host's character: the session ends with the host's game.
            const std::string news = string_format( "%s (the host) has died.  The session will end.",
                                                    get_avatar().get_name() );
            for( auto &[s, other] : slots ) {
                log_to( s, 2, news );
            }
            flush_results();
            return;
        }
        if( slot <= 0 ) {
            return;
        }
        const Character *who = coop_players::find_player( slot );
        const std::string name = who != nullptr ? who->get_name() : string_format( "Player %d", slot );
        auto killer = last_attacker.find( slot );
        log_to( slot, 2, killer != last_attacker.end() ?
                string_format( "You were killed by %s.", killer->second ) : std::string( "You die." ) );
        const std::string news = killer != last_attacker.end() ?
                                 string_format( "%s (player %d) was killed by %s.", name, slot, killer->second ) :
                                 string_format( "%s (player %d) has died.", name, slot );
        for( auto &[s, other] : slots ) {
            if( s != slot ) {
                log_to( s, 2, news );
            }
        }
        add_msg( m_bad, "%s", news );
    }
}

appearance_msg host_session::impl::appearance_of( int slot ) const
{
    appearance_msg a;
    a.slot = static_cast<uint8_t>( slot );
    const Character *c = coop_players::find_player( slot );
    if( c == nullptr ) {
        return a;
    }
    a.name = c->get_name();
    a.male = c->male;
    for( const trait_and_var &tv : c->get_mutations_variants() ) {
        a.traits.push_back( tv.variant.empty() ? tv.trait.str() : tv.trait.str() + "|" + tv.variant );
    }
    for( const item_location &it : c->get_visible_worn_items() ) {
        const std::string type = it->typeId().str();
        a.worn.push_back( it->has_itype_variant( false ) ? type + "|" + it->itype_variant().id : type );
    }
    if( const item_location w = c->get_wielded_item() ) {
        a.wielded = w->typeId().str();
    }
    for( const std::pair<std::string, std::string> &o : c->get_overlay_ids() ) {
        a.overlays.push_back( o.second.empty() ? o.first : o.first + "|" + o.second );
    }
    return a;
}

void host_session::impl::send_world_info( slot_entry &e, bool world_acted )
{
    // How every player looks, when it changed (checked once per turn).
    if( world_acted || e.dirty ) {
        for( const coop_players::player_info &pi : coop_players::active_players() ) {
            if( coop_players::find_player( pi.slot ) == nullptr ) {
                continue;
            }
            const bytes frame = encode( appearance_of( pi.slot ) );
            uint64_t h = 1469598103934665603ULL;
            for( const uint8_t b : frame ) {
                h ^= b;
                h *= 1099511628211ULL;
            }
            auto sent = e.appearance_sent.find( pi.slot );
            if( sent == e.appearance_sent.end() || sent->second != h ) {
                t.send( e.peer, frame );
                e.appearance_sent[pi.slot] = h;
            }
        }
    }
    // The overmap around the recipient, when it entered another overmap tile.
    const Character *who = coop_players::find_player( e.slot );
    if( who == nullptr || who->is_dead_state() ) {
        return;
    }
    const tripoint_abs_omt omt = who->pos_abs_omt();
    if( e.omt_sent && *e.omt_sent == omt && !e.dirty ) {
        return;
    }
    overmap_msg m;
    m.x = omt.x();
    m.y = omt.y();
    m.z = omt.z();
    m.radius = max_overmap_radius;
    std::map<std::string, uint8_t> index;
    for( int dy = -m.radius; dy <= m.radius; ++dy ) {
        for( int dx = -m.radius; dx <= m.radius; ++dx ) {
            const tripoint_abs_omt p = omt + tripoint_rel_omt( dx, dy, 0 );
            const std::string id = overmap_buffer.ter( p ).id().str();
            auto found = index.find( id );
            if( found == index.end() ) {
                found = index.emplace( id, static_cast<uint8_t>( m.ids.size() ) ).first;
                m.ids.push_back( id );
            }
            m.cells.push_back( found->second );
            m.seen.push_back( static_cast<uint8_t>( overmap_buffer.seen( p ) ) );
        }
    }
    t.send( e.peer, encode( m ) );
    e.omt_sent = omt;
}

void host_session::background_poll()
{
    if( !p->started ) {
        return;
    }
    if( !p->paused_by_us ) {
        const coop_clock::duration since = coop_clock::now() - p->last_contact;
        const auto threshold = std::chrono::milliseconds(
                                   coop_clock::current_config().pause_threshold_ms );
        if( since < threshold ) {
            return;
        }
        // The host's game has been inside a screen for longer than the
        // scheduler's pause threshold: the world is stopped. Tell everyone.
        // (During an aiming player's pause the world is already stopped; the
        // host's screen only holds the network until the game continues.)
        p->paused_by_us = true;
        if( !coop_mode::paused() ) {
            p->st.pauses++;
            coop_mode::enter_pause( coop_mode::pause_reason::host_screen, coop_players::host_slot );
            p->send_updates( false );
        }
    }
    p->pause_pump();
}

void host_session::pump_out()
{
    const steady::time_point start = steady::now();
    p->contact();
    p->st.ticks++;
    for( auto &[s, e] : p->slots ) {
        if( e.connected ) {
            e.ticks_since_sent++;
        }
    }
    p->send_updates( coop_clock::enabled() && coop_clock::current_config().per_tick_creatures );
    p->st.pump_out_us += elapsed_us( start );
}

void host_session::flush_turn()
{
    const steady::time_point start = steady::now();
    p->contact();
    p->send_updates( true );
    p->st.pump_out_us += elapsed_us( start );
}

void host_session::impl::send_updates( bool world_acted )
{
    for( auto &[s, e] : slots ) {
        flush_dead( e );
        if( !e.connected ) {
            e.results.clear();
            continue;
        }
        for( const input_result_msg &r : e.results ) {
            t.send( e.peer, encode( r ) );
            st.results_sent++;
            coop_trace::mark( "h_result", s, r.seq, static_cast<int>( r.status ),
                              static_cast<int>( r.reason ) );
        }
        e.results.clear();
        for( const log_msg &l : e.logs ) {
            t.send( e.peer, encode( l ) );
        }
        e.logs.clear();
    }
    // Something visible may have changed: an input ran, a player joined or
    // left, the world acted (monsters move per turn), or a player moved or
    // was hurt by other means (the host's own actions, effects).
    std::vector<int64_t> digest = players_digest();
    const bool changed = processed_this_tick || world_acted || calendar::turn != last_turn ||
                         digest != last_digest;
    last_turn = calendar::turn;
    last_digest = std::move( digest );
    processed_this_tick = false;
    const int heartbeat = std::max( 1, cfg.state_every_ticks );
    for( auto &[s, e] : slots ) {
        if( !e.connected ) {
            continue;
        }
        // Map chunks first, so a client has the terrain before the state
        // that moves it there.
        if( e.want_map && ( changed || e.dirty ) ) {
            sync_map( e );
        }
        if( e.want_map ) {
            send_world_info( e, world_acted );
        }
        const bool beat = e.ticks_since_sent >= static_cast<uint64_t>( heartbeat );
        if( !changed && !beat && !e.dirty ) {
            continue;
        }
        const state_msg built = build_state( s, nullptr );
        const bytes frame = encode( built );
        st.states_built++;
        // The header (turn, tick) is left out of the comparison, but a new
        // game turn must reach the client at once: the client's clock is the
        // turn in the last state (P1-6c follow-up: it was one turn behind).
        // A heartbeat only repeats a state when the game turn changed (which
        // now always sends one), so an idle world costs one state per turn.
        const bool same = !e.dirty && built.turn == e.last_turn_sent &&
                          frame.size() == e.last_state.size() &&
                          std::equal( frame.begin() + state_header_size, frame.end(),
                                      e.last_state.begin() + state_header_size );
        if( same ) {
            st.states_unchanged++;
            continue;
        }
        t.send( e.peer, frame );
        st.states_sent++;
        st.state_bytes += frame.size();
        if( coop_trace::enabled() ) {
            int64_t me = 0;
            for( const player_state &ps : built.players ) {
                if( ps.slot == s ) {
                    me = ps.x * 100000LL + ps.y;
                }
            }
            coop_trace::mark( "h_state", s, built.turn, me, built.paused ? 1 : 0, built.epoch );
            for( const monster_state &ms : built.monsters ) {
                coop_trace::mark( "h_mon", s, built.turn, ms.id, ms.x * 100000LL + ms.y, ms.hp );
            }
        }
        e.last_state = frame;
        e.last_turn_sent = built.turn;
        e.ticks_since_sent = 0;
        e.dirty = false;
    }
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
    m.turn = game_turn();
    m.tick = static_cast<uint32_t>( p->st.ticks );
    m.players = p->player_states( 0 );
    return m;
}

state_msg host_session::state_for( int slot ) const
{
    return p->build_state( slot, nullptr );
}

uint32_t host_session::monster_id( const monster &m ) const
{
    for( const shared_ptr_fast<monster> &mp : get_creature_tracker().get_monsters_list() ) {
        if( mp.get() == &m ) {
            return p->id_of( mp );
        }
    }
    return 0;
}

size_t host_session::pending_inputs( int slot ) const
{
    auto it = p->slots.find( slot );
    return it == p->slots.end() ? 0 : it->second.queue.size();
}

const host_session::stats &host_session::get_stats() const
{
    p->st.state_build_us = p->st_build_us;
    return p->st;
}

// ---------------------------------------------------------------------------
// env_host_poll: hosting from a real game for manual tests
// ---------------------------------------------------------------------------

namespace
{

struct env_host_state {
    bool tried = false;
    std::unique_ptr<tcp_host_transport> transport;
    std::unique_ptr<host_session> session;
};

env_host_state &env_state()
{
    static env_host_state s;
    return s;
}

} // namespace

void env_host_poll()
{
    env_host_state &s = env_state();
    if( s.tried ) {
        return;
    }
    const char *port_env = std::getenv( "CATA_COOP_HOST" );
    if( port_env == nullptr ) {
        s.tried = true;
        return;
    }
    s.tried = true;
    if( !coop_clock::enabled() ) {
        add_msg( m_bad, "Co-op host not started: turn on the debug option "
                 "\"[co-op prototype] Clock-driven scheduler\" and reload." );
        DebugLog( D_WARNING, D_MAIN ) << "co-op host: COOP_CLOCK_SCHEDULER is off";
        return;
    }
    const int port = std::atoi( port_env );
    const char *bind_env = std::getenv( "CATA_COOP_BIND" );
    const std::string bind = bind_env != nullptr ? bind_env : "127.0.0.1";
    if( port <= 0 || port > 65535 ) {
        add_msg( m_bad, "Co-op host not started: bad port \"%s\".", port_env );
        return;
    }
    s.transport = std::make_unique<tcp_host_transport>( static_cast<uint16_t>( port ), bind );
    if( !s.transport->listening() ) {
        add_msg( m_bad, "Co-op host not started: cannot listen on %s:%d.", bind, port );
        s.transport.reset();
        return;
    }
    host_config cfg;
    cfg.monster_radius = 60;    // an in-game client's screen shows more than 30 tiles
    coop_mode::reset();         // a new session starts in real time, not paused
    s.session = std::make_unique<host_session>( *s.transport, cfg );
    s.session->start();
    add_msg( m_good, "Co-op host listening on %s:%d (prototype, up to 3 remote players).",
             bind, port );
    DebugLog( D_INFO, D_MAIN ) << "co-op host listening on " << bind << ":" << port
                               << " build=" << local_build_id() << " content=" << local_content_hash();
    if( const char *info = std::getenv( "CATA_COOP_INFO" ) ) {
        std::ofstream f( info );
        f.imbue( std::locale::classic() );
        f << "port=" << port << "\n" << "build=" << local_build_id() << "\n"
          << "content=" << local_content_hash() << "\n";
    }
}

void env_host_end()
{
    env_host_state &s = env_state();
    if( s.session ) {
        s.session->stop();
    }
    s.session.reset();
    s.transport.reset();
    s.tried = false;
    coop_mode::reset();
}

host_session *env_host()
{
    return env_state().session.get();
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
                    epoch = w->epoch;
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
                    epoch = s->epoch;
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
            case msg_type::appearance:
                if( std::optional<appearance_msg> a = decode_appearance( ev.data ) ) {
                    looks[a->slot] = *a;
                } else {
                    malformed++;
                }
                break;
            case msg_type::overmap:
                if( std::optional<overmap_msg> m = decode_overmap( ev.data ) ) {
                    last_overmap = *m;
                } else {
                    malformed++;
                }
                break;
            case msg_type::log:
                if( std::optional<log_msg> l = decode_log( ev.data ) ) {
                    logs.push_back( *l );
                } else {
                    malformed++;
                }
                break;
            case msg_type::map_chunk:
                if( std::optional<map_chunk_msg> c = decode_map_chunk( ev.data ) ) {
                    chunks_received++;
                    chunks[std::tuple<int, int, int>( c->x, c->y, c->z )] = std::move( *c );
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
    input_msg stamped = m;
    stamped.epoch = epoch_override ? *epoch_override : epoch;
    sent_at[m.seq] = steady::now();
    return t.send( 0, encode( stamped ) );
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

bool bot_client::send_action( input_action a, int dx, int dy, const std::string &item )
{
    input_msg m;
    m.seq = next_seq++;
    m.action = a;
    m.dx = static_cast<int8_t>( dx );
    m.dy = static_cast<int8_t>( dy );
    m.item = item;
    return send_input( m );
}

bool bot_client::send_fire( int tx, int ty )
{
    input_msg m;
    m.seq = next_seq++;
    m.action = input_action::fire;
    m.tx = static_cast<int16_t>( tx );
    m.ty = static_cast<int16_t>( ty );
    return send_input( m );
}

bool bot_client::send_attack( int dx, int dy )
{
    return send_action( input_action::attack, dx, dy );
}

bool bot_client::send_pickup( int dx, int dy, const std::string &item )
{
    return send_action( input_action::pickup, dx, dy, item );
}

bool bot_client::send_open( int dx, int dy )
{
    return send_action( input_action::open_door, dx, dy );
}

bool bot_client::send_close( int dx, int dy )
{
    return send_action( input_action::close_door, dx, dy );
}

int bot_client::count( input_status s ) const
{
    int n = 0;
    for( const input_result_msg &r : results ) {
        n += r.status == s ? 1 : 0;
    }
    return n;
}

const monster_state *bot_client::monster_by_id( uint32_t id ) const
{
    if( !last_state ) {
        return nullptr;
    }
    for( const monster_state &m : last_state->monsters ) {
        if( m.id == id ) {
            return &m;
        }
    }
    return nullptr;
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
