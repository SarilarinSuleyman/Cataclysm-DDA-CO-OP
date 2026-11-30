#include "coop_mode.h"

#include <algorithm>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include "avatar.h"
#include "cached_options.h"
#include "calendar.h"
#include "character.h"
#include "coop_players.h"
#include "creature.h"
#include "debug.h"
#include "game.h"
#include "line.h"
#include "map.h"
#include "memory_fast.h"
#include "messages.h"
#include "monster.h"
#include "npc.h"
#include "options.h"
#include "output.h"
#include "player_activity.h"
#include "safemode_ui.h"
#include "uistate.h"
#include "string_formatter.h"

namespace coop_mode
{

namespace
{

// What one player has chosen to ignore ("ignore enemy"), per creature.
struct ignore_record {
    weak_ptr_fast<monster> who;
    int distance = 0;               // distance when ignored (vanilla rule)
    time_point last_seen = calendar::turn_zero;
};

struct player_record {
    bool has_settings = false;
    safe_settings settings;
    std::unique_ptr<safemode> rules;    // built from settings.rules_json
    std::map<const monster *, ignore_record> ignored;
    bool threatened = false;
    // Monsters threatening this player at the last evaluation (for "ignore").
    std::vector<weak_ptr_fast<monster>> current;
};

struct mode_state {
    std::optional<config> cfg_override;
    bool client = false;
    pace mode = pace::realtime;
    combat_origin started_by = combat_origin::none;
    uint32_t epoch = 0;
    uint32_t round = 0;
    int safe_rounds = 0;
    uint8_t waiting = 0;
    bool paused = false;
    bool pause_ended = false;
    coop_clock::time_point pause_start{};
    coop_clock::duration last_pause{};
    std::map<int, player_record> players;
    std::function<void( bool )> change_hook;
    std::function<void()> resume_hook;
    view client_view;
};

mode_state &st()
{
    static mode_state s;
    return s;
}

void changed()
{
    ++st().epoch;
    if( st().change_hook ) {
        st().change_hook( true );
    }
    if( g != nullptr ) {
        g->invalidate_main_ui_adaptor();
    }
}

player_record &record( int slot )
{
    return st().players[slot];
}

// Rules for a player: the host's own rules are the game's Safe Mode rules;
// a remote player's rules are what its client sent.
safemode *rules_for( int slot )
{
    if( slot == coop_players::host_slot ) {
        return &get_safemode();
    }
    player_record &r = record( slot );
    if( !r.has_settings || r.settings.rules_json.empty() ) {
        return nullptr;
    }
    if( !r.rules ) {
        r.rules = std::make_unique<safemode>();
        r.rules->import_rules_json( r.settings.rules_json );
    }
    return r.rules.get();
}

// Vanilla's "ignored monster" rule (game::mon_info_update): an ignored
// monster stays ignored while it was seen within the memory and has not come
// closer than half the distance at which it was ignored (or is very close).
bool is_ignored( player_record &r, const monster &m, int dist, int ignore_turns )
{
    auto it = r.ignored.find( &m );
    if( it == r.ignored.end() ) {
        return false;
    }
    if( it->second.who.lock().get() != &m ) {
        r.ignored.erase( it );     // a different monster at a reused address
        return false;
    }
    const time_duration memory = time_duration::from_turns( ignore_turns );
    const bool remembered = ignore_turns <= 0 || it->second.last_seen > calendar::turn - memory;
    it->second.last_seen = calendar::turn;
    return remembered && ( dist > it->second.distance / 2 || dist < 6 );
}

} // namespace

config current_config()
{
    if( st().cfg_override ) {
        return *st().cfg_override;
    }
    config c;
    c.exit_rounds = get_option<int>( "COOP_COMBAT_EXIT_ROUNDS" );
    c.round_timeout_ms = get_option<int>( "COOP_COMBAT_ROUND_TIMEOUT" ) * 1000;
    c.inactive_timeout_ms = get_option<int>( "COOP_COMBAT_INACTIVE_TIMEOUT" ) * 1000;
    return c;
}

void set_config_override( const std::optional<config> &cfg )
{
    st().cfg_override = cfg;
}

bool active()
{
    return st().client || coop_clock::enabled();
}

void set_client_process( bool is_client )
{
    st().client = is_client;
}

bool client_process()
{
    return st().client;
}

safe_settings local_settings()
{
    safe_settings s;
    s.enabled = g == nullptr || g->safe_mode != SAFE_MODE_OFF;
    s.proximity = get_option<int>( "SAFEMODEPROXIMITY" );
    s.when_driving = get_option<bool>( "SAFEMODEVEH" );
    s.ignore_turns = get_option<int>( "SAFEMODEIGNORETURNS" );
    s.rules_json = get_safemode().empty() ? std::string() : get_safemode().export_rules_json();
    return s;
}

safe_settings settings_of( int slot )
{
    if( slot == coop_players::host_slot ) {
        safe_settings s = local_settings();
        s.rules_json.clear();       // the host's rules are used directly
        return s;
    }
    const player_record &r = record( slot );
    return r.has_settings ? r.settings : safe_settings();
}

void set_remote_settings( int slot, const safe_settings &s )
{
    player_record &r = record( slot );
    const bool rules_changed = !r.has_settings || r.settings.rules_json != s.rules_json;
    r.has_settings = true;
    r.settings = s;
    if( rules_changed ) {
        r.rules.reset();
    }
}

void forget_player( int slot )
{
    st().players.erase( slot );
}

threat_report evaluate_player( int slot )
{
    threat_report out;
    Character *c = coop_players::find_player( slot );
    if( c == nullptr || c->is_dead_state() ) {
        return out;
    }
    player_record &r = record( slot );
    r.current.clear();
    const safe_settings s = settings_of( slot );
    const int proximity = s.proximity <= 0 ? MAX_VIEW_DISTANCE : s.proximity;
    const bool driving = c->controlling_vehicle;
    safemode *rules = rules_for( slot );
    const bool use_rules = rules != nullptr && !rules->empty();
    const tripoint_abs_ms here_pos = c->pos_abs();
    for( Creature *cr : c->get_visible_creatures( MAPSIZE_X ) ) {
        const int dist = rl_dist( here_pos, cr->pos_abs() );
        bool threat = false;
        if( monster *m = cr->as_monster() ) {
            if( use_rules ) {
                threat = rules->check_monster( m->name(), m->attitude_to( *c ), dist, driving ) ==
                         rule_state::BLACKLISTED;
            } else {
                const monster_attitude matt = m->attitude( c );
                threat = dist <= proximity &&
                         ( matt == MATT_ATTACK || ( matt == MATT_FOLLOW && m->get_dest() == here_pos ) );
            }
            if( threat && is_ignored( r, *m, dist, s.ignore_turns ) ) {
                threat = false;
            }
            if( threat ) {
                r.current.push_back( g->shared_from( *m ) );
            }
        } else if( npc *p = dynamic_cast<npc *>( cr ) ) {
            if( coop_players::is_player_character( *p ) ) {
                continue;   // other players are never threats
            }
            if( use_rules ) {
                threat = rules->check_monster( rules->npc_type_name(), p->attitude_to( *c ), dist,
                                               driving ) == rule_state::BLACKLISTED;
            }
            if( !threat ) {
                threat = dist <= proximity && p->get_attitude() == NPCATT_KILL;
            }
        }
        if( threat ) {
            ++out.threats;
        }
    }
    out.threatened = out.threats > 0;
    // Safe Mode off, or driving without "Safe mode when driving": this
    // player's threats do not start combat (they still count as danger).
    out.triggers = out.threatened && s.enabled && ( !driving || s.when_driving );
    return out;
}

bool evaluate_all()
{
    if( !active() || st().client ) {
        return false;
    }
    bool trigger = false;
    for( const coop_players::player_info &pi : coop_players::active_players() ) {
        if( pi.state != coop_players::life_state::alive ) {
            record( pi.slot ).threatened = false;
            continue;
        }
        const threat_report rep = evaluate_player( pi.slot );
        player_record &r = record( pi.slot );
        const bool newly = rep.threatened && !r.threatened;
        r.threatened = rep.threatened;
        trigger = trigger || rep.triggers;
        if( newly && pi.slot == coop_players::host_slot ) {
            // The vanilla blocking prompts ("Monsters spotted! Stop?",
            // "Cancel auto move?") are not used in co-op: a threat interrupts
            // the activity or the auto-move without stopping the game.
            avatar &u = get_avatar();
            if( u.has_destination() ) {
                u.abort_automove();
                add_msg( m_warning, _( "Hostile spotted!  Auto move canceled." ) );
            } else if( u.activity && uistate.distraction_hostile_spotted &&
                       !u.activity.is_distraction_ignored( distraction_type::hostile_spotted_far ) ) {
                add_msg( m_warning, _( "Hostile spotted!  You stop %s." ), u.activity.get_verb().translated() );
                u.cancel_activity();
            }
        }
    }
    if( trigger && st().mode == pace::realtime && !st().paused ) {
        st().mode = pace::combat;
        st().started_by = combat_origin::automatic;
        st().round = 0;
        st().safe_rounds = 0;
        add_msg( m_warning, _( "Hostile spotted!  Combat mode." ) );
        changed();
        return true;
    }
    return false;
}

bool threatened( int slot )
{
    auto it = st().players.find( slot );
    return it != st().players.end() && it->second.threatened;
}

bool anyone_threatened()
{
    for( const auto &[slot, r] : st().players ) {
        if( r.threatened && coop_players::find_player( slot ) != nullptr ) {
            return true;
        }
    }
    return false;
}

int ignore_current_threats( int slot )
{
    Character *c = coop_players::find_player( slot );
    if( c == nullptr ) {
        return 0;
    }
    evaluate_player( slot );
    player_record &r = record( slot );
    int n = 0;
    for( const weak_ptr_fast<monster> &w : r.current ) {
        if( shared_ptr_fast<monster> m = w.lock() ) {
            ignore_record rec;
            rec.who = w;
            rec.distance = rl_dist( c->pos_abs(), m->pos_abs() );
            rec.last_seen = calendar::turn;
            r.ignored[m.get()] = rec;
            ++n;
        }
    }
    r.threatened = evaluate_player( slot ).threatened;
    return n;
}

pace current_pace()
{
    return st().mode;
}

bool in_combat()
{
    return st().mode == pace::combat;
}

combat_origin origin()
{
    return st().started_by;
}

uint32_t round()
{
    return st().round;
}

int safe_rounds()
{
    return st().safe_rounds;
}

uint32_t epoch()
{
    return st().epoch;
}

request_result request_manual_combat( int slot )
{
    if( st().paused ) {
        return request_result::refused_paused;
    }
    if( st().mode == pace::combat ) {
        // Entering while in combat changes nothing (Q12 #4).
        return request_result::already_in_combat;
    }
    st().mode = pace::combat;
    st().started_by = combat_origin::manual;
    st().round = 0;
    st().safe_rounds = 0;
    const Character *who = coop_players::find_player( slot );
    add_msg( m_info, _( "%s starts combat mode." ),
             who != nullptr ? who->get_name() : string_format( "Player %d", slot ) );
    changed();
    return request_result::started;
}

request_result request_exit( int slot )
{
    if( st().paused ) {
        return request_result::refused_paused;
    }
    if( st().mode != pace::combat ) {
        return request_result::not_in_combat;
    }
    // The host decides on fresh information: never while anyone is in danger.
    evaluate_all();
    if( anyone_threatened() ) {
        return request_result::refused_threatened;
    }
    st().mode = pace::realtime;
    st().started_by = combat_origin::none;
    st().safe_rounds = 0;
    st().waiting = 0;
    const Character *who = coop_players::find_player( slot );
    add_msg( m_info, _( "%s ends combat mode.  Back to real time." ),
             who != nullptr ? who->get_name() : string_format( "Player %d", slot ) );
    changed();
    return request_result::ended;
}

void begin_round()
{
    ++st().round;
}

void round_end()
{
    if( st().mode != pace::combat ) {
        return;
    }
    evaluate_all();
    if( anyone_threatened() ) {
        st().safe_rounds = 0;       // a threat resets the countdown
        return;
    }
    ++st().safe_rounds;
    if( st().started_by == combat_origin::automatic &&
        st().safe_rounds >= std::max( 1, current_config().exit_rounds ) ) {
        st().mode = pace::realtime;
        st().started_by = combat_origin::none;
        st().safe_rounds = 0;
        st().waiting = 0;
        add_msg( m_info, _( "No more threats.  Back to real time." ) );
        changed();
    }
}

void set_waiting( uint8_t mask )
{
    if( st().waiting != mask ) {
        st().waiting = mask;
        if( st().change_hook ) {
            st().change_hook( false );  // display only: the epoch stays
        }
    }
}

uint8_t waiting()
{
    return st().waiting;
}

bool paused()
{
    return st().paused;
}

void enter_pause()
{
    if( st().paused ) {
        return;
    }
    st().paused = true;
    st().pause_start = coop_clock::now();
    changed();
    // The host is inside a screen that does not redraw the map below it:
    // put the indicator on the screen now.
    if( g != nullptr && !test_mode ) {
        g->draw_coop_indicator();
        refresh_display();
    }
}

void leave_pause()
{
    if( !st().paused ) {
        return;
    }
    st().paused = false;
    st().pause_ended = true;
    st().last_pause = coop_clock::now() - st().pause_start;
    changed();
}

void game_running()
{
    if( st().paused && st().resume_hook ) {
        st().resume_hook();
    }
}

void set_resume_hook( std::function<void()> hook )
{
    st().resume_hook = std::move( hook );
}

bool take_pause_ended()
{
    const bool was = st().pause_ended;
    st().pause_ended = false;
    return was;
}

coop_clock::duration last_pause_length()
{
    return st().last_pause;
}

void set_change_hook( std::function<void( bool )> hook )
{
    st().change_hook = std::move( hook );
}

view current_view()
{
    if( st().client ) {
        return st().client_view;
    }
    view v;
    v.mode = st().mode;
    v.origin = st().started_by;
    v.paused = st().paused;
    v.epoch = st().epoch;
    v.round = st().round;
    v.safe_rounds = st().safe_rounds;
    v.exit_rounds = active() ? current_config().exit_rounds : 50;
    v.waiting = st().waiting;
    return v;
}

void set_client_view( const view &v )
{
    const view old = st().client_view;
    st().client_view = v;
    if( g != nullptr && ( old.mode != v.mode || old.paused != v.paused || old.round != v.round ||
                          old.waiting != v.waiting || old.safe_rounds != v.safe_rounds ) ) {
        g->invalidate_main_ui_adaptor();
    }
}

std::string indicator_text( const view &v )
{
    if( v.paused ) {
        return "[PAUSED]";
    }
    if( v.mode != pace::combat ) {
        return std::string();
    }
    std::string s = string_format( "[COMBAT MODE] round %d", static_cast<int>( v.round ) );
    if( v.origin == combat_origin::manual ) {
        s += " (manual)";
    } else if( v.safe_rounds > 0 ) {
        s += string_format( "  clear %d/%d", v.safe_rounds, v.exit_rounds );
    }
    if( v.waiting != 0 ) {
        std::string who;
        for( int slot = 1; slot <= coop_players::max_players; ++slot ) {
            if( v.waiting & ( 1u << slot ) ) {
                who += string_format( " P%d", slot );
            }
        }
        s += "  waiting:" + who;
    }
    return s;
}

std::string indicator_text()
{
    return active() ? indicator_text( current_view() ) : std::string();
}

void reset()
{
    mode_state &s = st();
    s.mode = pace::realtime;
    s.started_by = combat_origin::none;
    s.epoch = 0;
    s.round = 0;
    s.safe_rounds = 0;
    s.waiting = 0;
    s.paused = false;
    s.pause_ended = false;
    s.last_pause = {};
    s.players.clear();
    s.client_view = view();
}

} // namespace coop_mode
