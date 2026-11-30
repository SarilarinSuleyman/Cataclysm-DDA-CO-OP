#include "coop_events.h"

#include <cctype>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "calendar.h"
#include "cata_variant.h"
#include "character.h"
#include "coop_players.h"
#include "coordinates.h"
#include "creature.h"
#include "dialogue.h"
#include "effect_on_condition.h"
#include "event.h"
#include "flexbuffer_json.h"
#include "game.h"
#include "global_vars.h"
#include "map.h"
#include "monster.h"
#include "mtype.h"
#include "npc.h"
#include "omdata.h"
#include "overmapbuffer.h"
#include "talker.h"
#include "get_version.h"

namespace coop_events
{

namespace
{

// ---- classification -------------------------------------------------------

struct eoc_scope_info {
    std::string world_reason;       // empty: no world-state write of its own
    std::vector<std::string> strings; // quoted strings: possible EOC references
};

std::unordered_map<std::string, eoc_scope_info> &definitions()
{
    static std::unordered_map<std::string, eoc_scope_info> d;
    return d;
}

// Resolved results: 1 = player-scoped, 2 = world-scoped, 3 = being resolved.
std::unordered_map<std::string, int> &resolved()
{
    static std::unordered_map<std::string, int> r;
    return r;
}

std::unordered_map<std::string, std::string> &resolved_reason()
{
    static std::unordered_map<std::string, std::string> r;
    return r;
}

stats &mutable_stats()
{
    static stats s;
    return s;
}

// Bumped whenever an EOC definition is (re)loaded; invalidates the caches.
unsigned &definition_generation()
{
    static unsigned g = 0;
    return g;
}

// Per event type: the player-scoped EVENT EOCs and how many world-scoped ones
// were left out. Built on first use after a definition change, so a dispatch
// does not scan every loaded EOC (about 6,000 with the large mods).
struct event_cache_entry {
    std::vector<effect_on_condition_id> player_scoped;
    int world_scoped = 0;
};
struct event_cache {
    unsigned generation = ~0U;
    std::map<event_type, event_cache_entry> by_event;
    std::vector<effect_on_condition_id> prevent_death;
    int prevent_death_world = 0;
};
event_cache &cache()
{
    static event_cache c;
    return c;
}

// Effect keys (or bare string effects) that change state outside the
// characters an EOC runs for.
const char *const world_tokens[] = {
    "global_val", "mapgen_update", "place_override", "revert_location",
    "u_spawn_monster", "npc_spawn_monster", "u_spawn_npc", "npc_spawn_npc",
    "u_set_field", "npc_set_field", "u_travel_to_dimension", "custom_light_level",
    "transform_radius", "assign_mission", "finish_mission", "take_control",
    "take_control_menu", "set_queue_effect_on_condition", "u_set_special", "npc_set_special",
};

bool is_ident_start( char c )
{
    return std::isalpha( static_cast<unsigned char>( c ) ) || c == '_';
}

bool is_ident_char( char c )
{
    return std::isalnum( static_cast<unsigned char>( c ) ) || c == '_';
}

// Returns the first world-global variable assigned in a math expression, or
// an empty string. Unprefixed names are world globals in CDDA math; u_ and n_
// (character), _ (context) and v_ (variable reference) are not.
std::string global_assignment( const std::string &expr )
{
    const size_t n = expr.size();
    size_t i = 0;
    while( i < n ) {
        if( expr[i] == '\'' || expr[i] == '"' ) {
            const char q = expr[i++];
            while( i < n && expr[i] != q ) {
                ++i;
            }
            ++i;
            continue;
        }
        if( !is_ident_start( expr[i] ) || ( i > 0 && ( is_ident_char( expr[i - 1] ) ||
                                            expr[i - 1] == '.' ) ) ) {
            ++i;
            continue;
        }
        const size_t start = i;
        while( i < n && is_ident_char( expr[i] ) ) {
            ++i;
        }
        const std::string name = expr.substr( start, i - start );
        size_t j = i;
        while( j < n && expr[j] == ' ' ) {
            ++j;
        }
        if( j >= n || expr[j] == '(' ) {
            continue;
        }
        bool assigns = false;
        if( expr[j] == '=' ) {
            assigns = j + 1 >= n || expr[j + 1] != '=';
        } else if( j + 1 < n && ( expr[j] == '+' || expr[j] == '-' || expr[j] == '*' ||
                                  expr[j] == '/' ) ) {
            assigns = expr[j + 1] == '=' || ( expr[j] != '*' && expr[j] != '/' &&
                                              expr[j + 1] == expr[j] );
        }
        if( !assigns ) {
            continue;
        }
        // Same scoping rule as math_exp_impl::new_var(): "u_", "n_" and "v_"
        // prefixes and a leading "_" (context) are not world globals.
        const bool scoped = name.rfind( "u_", 0 ) == 0 || name.rfind( "n_", 0 ) == 0 ||
                            name.rfind( "v_", 0 ) == 0 || name[0] == '_' ||
                            name == "true" || name == "false";
        if( !scoped ) {
            return name;
        }
    }
    return std::string();
}

struct walk_result {
    std::set<std::string> tokens;        // member names and bare string values
    std::vector<std::string> strings;    // string values without spaces
    std::vector<std::string> math;       // joined "math" arrays
};

void walk_value( const JsonValue &v, walk_result &out );

void walk_object( const JsonObject &o, walk_result &out )
{
    // Walking marks members visited only on this copy; never report them.
    o.allow_omitted_members();
    for( const JsonMember m : o ) {
        const std::string name = m.name();
        out.tokens.insert( name );
        if( name == "math" && m.test_array() ) {
            std::string expr;
            for( const JsonValue e : m.get_array() ) {
                if( e.test_string() ) {
                    expr += e.get_string();
                    expr += ' ';
                }
            }
            out.math.push_back( expr );
            continue;
        }
        walk_value( m, out );
    }
}

void walk_value( const JsonValue &v, walk_result &out )
{
    if( v.test_string() ) {
        std::string s = v.get_string();
        if( !s.empty() && s.find( ' ' ) == std::string::npos ) {
            out.tokens.insert( s );
            out.strings.push_back( std::move( s ) );
        }
    } else if( v.test_object() ) {
        walk_object( v.get_object(), out );
    } else if( v.test_array() ) {
        for( const JsonValue e : v.get_array() ) {
            walk_value( e, out );
        }
    }
}

int resolve( const std::string &id, std::string &reason )
{
    auto r = resolved().find( id );
    if( r != resolved().end() ) {
        if( r->second == 2 ) {
            reason = resolved_reason()[id];
        }
        // Being resolved (a reference cycle): assume player-scoped for the
        // cycle; any world write inside it is still found on its own entry.
        return r->second == 2 ? 2 : 1;
    }
    auto d = definitions().find( id );
    if( d == definitions().end() ) {
        reason = "unknown EOC " + id;
        return 2;
    }
    resolved()[id] = 3;
    int result = 1;
    if( !d->second.world_reason.empty() ) {
        result = 2;
        reason = d->second.world_reason;
    } else {
        for( const std::string &s : d->second.strings ) {
            if( s == id || definitions().count( s ) == 0 ) {
                continue;
            }
            std::string sub;
            if( resolve( s, sub ) == 2 ) {
                result = 2;
                reason = "references " + s + " (" + sub + ")";
                break;
            }
        }
    }
    resolved()[id] = result;
    if( result == 2 ) {
        resolved_reason()[id] = reason;
    }
    return result;
}

const event_cache &current_cache()
{
    event_cache &c = cache();
    if( c.generation == definition_generation() ) {
        return c;
    }
    c.by_event.clear();
    c.prevent_death.clear();
    c.prevent_death_world = 0;
    for( const effect_on_condition &eoc : effect_on_conditions::get_all() ) {
        std::string reason;
        const bool scoped = resolve( eoc.id.str(), reason ) == 1;
        if( eoc.type == eoc_type::EVENT ) {
            event_cache_entry &e = c.by_event[eoc.required_event];
            if( scoped ) {
                e.player_scoped.push_back( eoc.id );
            } else {
                ++e.world_scoped;
            }
        } else if( eoc.type == eoc_type::PREVENT_DEATH ) {
            if( scoped ) {
                c.prevent_death.push_back( eoc.id );
            } else {
                ++c.prevent_death_world;
            }
        }
    }
    c.generation = definition_generation();
    return c;
}

void activate_for( const effect_on_condition &eoc, const cata::event &e, Character &who,
                   Creature *beta )
{
    global_variables::impl_t context;
    for( const auto &val : e.data() ) {
        context[val.first] = diag_value{ val.second };
    }
    dialogue d( get_talker_for( who ), beta ? get_talker_for( beta ) : nullptr, {}, context );
    eoc.activate( d );
}

bool is_remote_player( const Character &who )
{
    return coop_players::multiplayer_active() && coop_players::is_player_controlled( who.getID() );
}

} // namespace

void note_eoc_definition( const effect_on_condition_id &id, const JsonObject &jo )
{
    // A copy has its own visited-member set, so the original's checks for
    // unknown or misspelt fields are unaffected.
    const JsonObject copy = jo;
    walk_result w;
    walk_object( copy, w );
    eoc_scope_info info;
    for( const char *token : world_tokens ) {
        if( w.tokens.count( token ) ) {
            info.world_reason = std::string( "uses " ) + token;
            break;
        }
    }
    if( info.world_reason.empty() ) {
        for( const std::string &expr : w.math ) {
            const std::string g = global_assignment( expr );
            if( !g.empty() ) {
                info.world_reason = "writes global variable " + g;
                break;
            }
        }
    }
    if( info.world_reason.empty() ) {
        info.strings = std::move( w.strings );
    }
    definitions()[id.str()] = std::move( info );
    resolved().clear();
    resolved_reason().clear();
    ++definition_generation();
}

bool is_player_scoped( const effect_on_condition_id &id )
{
    std::string reason;
    return resolve( id.str(), reason ) == 1;
}

std::string world_scope_reason( const effect_on_condition_id &id )
{
    std::string reason;
    return resolve( id.str(), reason ) == 1 ? std::string() : reason;
}

int dispatch_for_player( const cata::event &e, Character &who, Creature *beta )
{
    stats &st = mutable_stats();
    const event_cache &c = current_cache();
    const auto found = c.by_event.find( e.type() );
    if( found == c.by_event.end() ) {
        return 0;
    }
    st.skipped_world += found->second.world_scoped;
    // Copy: an activated EOC may load or change definitions.
    const std::vector<effect_on_condition_id> ids = found->second.player_scoped;
    for( const effect_on_condition_id &id : ids ) {
        activate_for( id.obj(), e, who, beta );
        ++st.dispatched;
    }
    return static_cast<int>( ids.size() );
}

int on_player_joined( Character &who, join_kind kind )
{
    if( !is_remote_player( who ) ) {
        return 0;
    }
    int count = 0;
    const std::string version = getVersionString();
    if( kind == join_kind::new_character ) {
        count += dispatch_for_player( cata::event::make<event_type::game_start>( version ), who );
        count += dispatch_for_player( cata::event::make<event_type::game_avatar_new>( true, false,
                                      who.getID(), who.get_name(), std::string() ), who );
    } else {
        count += dispatch_for_player( cata::event::make<event_type::game_load>( version ), who );
    }
    count += dispatch_for_player( cata::event::make<event_type::game_begin>( version ), who );
    return count;
}

void notify_player_moved( Character &who, const tripoint_abs_ms &old_pos )
{
    if( !is_remote_player( who ) ) {
        return;
    }
    map &here = get_map();
    const tripoint_bub_ms new_pos = who.pos_bub( here );
    mtype_id mount_type;
    if( who.is_mounted() ) {
        mount_type = who.mounted_creature->type->id;
    }
    ++mutable_stats().move_events;
    dispatch_for_player( cata::event::make<event_type::avatar_moves>( mount_type,
                         here.ter( new_pos ).id(), who.current_movement_mode(), who.is_underwater(),
                         new_pos.z() ), who );

    const tripoint_abs_omt old_omt = coords::project_to<coords::omt>( old_pos );
    const tripoint_abs_omt new_omt = who.pos_abs_omt();
    if( old_omt == new_omt ) {
        return;
    }
    const oter_id &cur_ter = overmap_buffer.ter( new_omt );
    const oter_id &past_ter = overmap_buffer.ter( old_omt );
    dispatch_for_player( cata::event::make<event_type::avatar_enters_omt>( new_omt.raw(), cur_ter ),
                         who );
    for( const effect_on_condition_id &eoc : {
             past_ter->get_exit_EOC(), cur_ter->get_entry_EOC()
         } ) {
        if( eoc.is_null() ) {
            continue;
        }
        if( !is_player_scoped( eoc ) ) {
            ++mutable_stats().skipped_world;
            continue;
        }
        dialogue d( get_talker_for( who ), nullptr );
        eoc->activate_activation_only( d, "OMT movement" );
        ++mutable_stats().dispatched;
    }
}

bool on_player_character_dying( npc &who, Creature *killer )
{
    if( !is_remote_player( who ) ||
        coop_players::get_life_state( coop_players::slot_of( who.getID() ) ) ==
        coop_players::life_state::dead ) {
        return false;
    }
    stats &st = mutable_stats();
    // As for the avatar in vanilla (game::is_game_over()), death prevention
    // is offered only to a character whose body is in a dead state. A
    // character killed directly (npc::die() while its HP are above zero)
    // dies: "still alive after the hooks" means nothing for it, and must not
    // be read as "saved" (P1-6c follow-up: any loaded PREVENT_DEATH hook used
    // to cancel such a death, without a death event or a dead state).
    if( !who.is_dead_state() ) {
        coop_players::mark_dead( who.getID() );
        ++st.deaths;
        return false;
    }
    const event_cache &c = current_cache();
    st.skipped_world += c.prevent_death_world;
    const std::vector<effect_on_condition_id> ids = c.prevent_death;
    for( const effect_on_condition_id &id : ids ) {
        dialogue d( get_talker_for( who ), killer ? get_talker_for( killer ) : nullptr );
        id->activate( d );
        ++st.dispatched;
        if( !who.is_dead_state() ) {
            ++st.deaths_prevented;
            return true;
        }
    }
    coop_players::mark_dead( who.getID() );
    ++st.deaths;
    return false;
}

const stats &get_stats()
{
    return mutable_stats();
}

void reset_stats()
{
    mutable_stats() = stats();
}

} // namespace coop_events
