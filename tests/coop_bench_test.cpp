// Co-op Phase 1, prototype P1-0: measurement harness.
//
// Drives game::do_turn() headlessly on a set of fixtures and records, per game
// turn, the wall time, the compute time and the per-phase cost reported by the
// existing cata_timer tree ("Game Turn" and its direct children).
//
// The benchmark is HIDDEN ([.] tag) and never runs as part of the normal test
// suite. Run it explicitly, for example:
//
//   COOP_BENCH_TURNS=600 COOP_BENCH_OUT=/tmp/bench ./tests/cata_test --rng-seed 20261128 "[coop_bench]"
//
// Pass a fixed --rng-seed: the test overmap (and so the town_generated fixture)
// is generated from it before any fixture runs.
//
// Environment variables (all optional):
//   COOP_BENCH_TURNS   measured turns per fixture (default 300)
//   COOP_BENCH_WARMUP  unmeasured warm-up turns per fixture (default 20)
//   COOP_BENCH_OUT     directory for CSV output; no CSV is written if unset
//   COOP_BENCH_RUN     label stored in every CSV row (default "run")
//
// See docs/coop/P1-0_measurement_harness.md and tools/coop/bench_summary.py.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <tuple>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "avatar.h"
#include "avatar_action.h"
#include "calendar.h"
#include "cata_catch.h"
#include "character.h"
#include "coop_clock.h"
#include "coop_mode.h"
#include "coordinates.h"
#include "creature.h"
#include "creature_tracker.h"
#include "game.h"
#include "map.h"
#include "map_helpers.h"
#include "map_helpers_tests.h"
#include "monster.h"
#include "npc.h"
#include "options_helpers.h"
#include "overmapbuffer.h"
#include "perf.h"
#include "player_helpers.h"
#include "point.h"
#include "rng.h"
#include "type_id.h"
#include "units.h"
#include "vehicle.h"

static const field_type_str_id field_fd_fire( "fd_fire" );

static const trait_id trait_DEBUG_NODMG( "DEBUG_NODMG" );
static const vproto_id vehicle_prototype_car( "car" );

namespace
{

struct bench_config {
    int turns = 300;
    int warmup = 20;
    std::string out_dir;
    std::string run_label = "run";
};

int env_int( const char *name, int fallback )
{
    const char *v = std::getenv( name );
    if( v == nullptr || *v == '\0' ) {
        return fallback;
    }
    return std::max( 0, std::atoi( v ) );
}

std::string env_str( const char *name, const std::string &fallback )
{
    const char *v = std::getenv( name );
    return ( v == nullptr || *v == '\0' ) ? fallback : std::string( v );
}

bench_config read_config()
{
    bench_config cfg;
    cfg.turns = std::max( 1, env_int( "COOP_BENCH_TURNS", cfg.turns ) );
    cfg.warmup = env_int( "COOP_BENCH_WARMUP", cfg.warmup );
    cfg.out_dir = env_str( "COOP_BENCH_OUT", "" );
    cfg.run_label = env_str( "COOP_BENCH_RUN", cfg.run_label );
    return cfg;
}

// Cumulative compute microseconds of "Game Turn" and of each direct child,
// excluding time spent waiting on input (cata_timer "wait" nodes).
struct timer_snapshot {
    uint64_t root = 0;
    std::map<std::string, uint64_t> phases;
};

uint64_t compute_us( const cata_timer::timer_stats &t )
{
    return t.duration >= t.wait_duration ? t.duration - t.wait_duration : 0;
}

timer_snapshot take_snapshot()
{
    timer_snapshot snap;
    const cata_timer::timers_map &top = cata_timer::top_level_timers();
    const auto root = top.find( "Game Turn" );
    if( root == top.end() ) {
        return snap;
    }
    snap.root = compute_us( root->second );
    for( const auto &[name, child] : root->second.child_timers ) {
        if( !child.wait ) {
            snap.phases[name] = compute_us( child );
        }
    }
    return snap;
}

struct turn_sample {
    int turn = 0;
    uint64_t wall_us = 0;
    uint64_t compute_us = 0;
    std::map<std::string, uint64_t> phases;
};

struct memory_kb {
    long rss = -1;
    long peak = -1;
};

// Linux only; returns -1 values elsewhere.
memory_kb read_memory()
{
    memory_kb m;
    std::ifstream status( "/proc/self/status" );
    std::string line;
    while( std::getline( status, line ) ) {
        std::istringstream ss( line );
        std::string key;
        long value = -1;
        ss >> key >> value;
        if( key == "VmRSS:" ) {
            m.rss = value;
        } else if( key == "VmHWM:" ) {
            m.peak = value;
        }
    }
    return m;
}

struct world_counts {
    int monsters = 0;
    int npcs = 0;
    int vehicles = 0;
};

world_counts count_world()
{
    world_counts c;
    for( monster &mon : g->all_monsters() ) {
        static_cast<void>( mon );
        ++c.monsters;
    }
    for( npc &guy : g->all_npcs() ) {
        static_cast<void>( guy );
        ++c.npcs;
    }
    c.vehicles = static_cast<int>( get_map().get_vehicles().size() );
    return c;
}

uint64_t percentile( std::vector<uint64_t> v, double pct )
{
    if( v.empty() ) {
        return 0;
    }
    std::sort( v.begin(), v.end() );
    // Nearest-rank method.
    size_t rank = static_cast<size_t>( pct / 100.0 * static_cast<double>( v.size() ) + 0.999999 );
    rank = std::clamp<size_t>( rank, 1, v.size() );
    return v[rank - 1];
}

// Keeps the avatar passive and alive so do_turn() never blocks on input and the
// run never ends in a death screen. The avatar is equivalent to a player who
// waits every turn. Survival itself comes from DEBUG_NODMG (see run_fixture);
// restoring HP here only keeps wound state stable between turns.
void prepare_avatar_for_turn()
{
    avatar &u = get_avatar();
    u.set_moves( 0 );
    u.set_all_parts_hp_to_max();
}

// Random passable tile in the bubble, at least min_dist from the avatar.
bool random_free_tile( tripoint_bub_ms &out, int min_dist, int max_dist )
{
    map &here = get_map();
    creature_tracker &creatures = get_creature_tracker();
    const tripoint_bub_ms center = get_avatar().pos_bub();
    for( int attempt = 0; attempt < 200; ++attempt ) {
        const tripoint_bub_ms p = center + point_rel_ms( rng( -max_dist, max_dist ), rng( -max_dist,
                                  max_dist ) );
        if( !here.inbounds( p ) || rl_dist( p, center ) < min_dist ) {
            continue;
        }
        if( here.passable( p ) && creatures.creature_at( p ) == nullptr && !here.veh_at( p ) ) {
            out = p;
            return true;
        }
    }
    return false;
}

void base_setup()
{
    clear_avatar();
    clear_map();
    set_time_to_day();
}

int add_zombies( int count )
{
    int placed = 0;
    for( int i = 0; i < count; ++i ) {
        tripoint_bub_ms p;
        if( random_free_tile( p, 6, 55 ) ) {
            spawn_test_monster( "mon_zombie", p );
            ++placed;
        }
    }
    return placed;
}

int add_npcs( int count )
{
    int placed = 0;
    for( int i = 0; i < count; ++i ) {
        tripoint_bub_ms p;
        if( random_free_tile( p, 4, 30 ) ) {
            npc &guy = spawn_npc( p.xy(), i % 2 == 0 ? "thug" : "test_talker" );
            // An NPC whose attitude is NPCATT_TALK walks up and opens the dialogue
            // UI from inside monmove() (npc::execute_action -> avatar::talk_to),
            // which crashes without a UI and would block a real player. Use
            // attitudes that never start a conversation: half hostile, half
            // indifferent. (Recorded as a P1-0 finding.)
            guy.set_attitude( i % 2 == 0 ? NPCATT_KILL : NPCATT_NULL );
            ++placed;
        }
    }
    return placed;
}

int add_fires( int count )
{
    map &here = get_map();
    int placed = 0;
    for( int i = 0; i < count; ++i ) {
        tripoint_bub_ms p;
        if( random_free_tile( p, 8, 55 ) && here.add_field( p, field_fd_fire, 2 ) ) {
            ++placed;
        }
    }
    return placed;
}

// True when nothing a car could cover is near p. A vehicle occupies several
// tiles around its anchor; placing one over a creature leaves the creature
// inside an impassable part, which upstream reports as an error ("can't move
// to its location") and handles by writing a symbolised backtrace that blocks
// the game loop for tens of seconds (P1-2 finding).
bool car_site_clear( const tripoint_bub_ms &p )
{
    map &here = get_map();
    creature_tracker &creatures = get_creature_tracker();
    for( const tripoint_bub_ms &q : here.points_in_radius( p, 5 ) ) {
        if( here.veh_at( q ) ) {
            return false;
        }
        if( rl_dist( p, q ) <= 4 && creatures.creature_at( q ) != nullptr ) {
            return false;
        }
    }
    return true;
}

int add_cars( int count )
{
    map &here = get_map();
    int placed = 0;
    for( int i = 0; i < count; ++i ) {
        tripoint_bub_ms p;
        if( random_free_tile( p, 10, 50 ) && car_site_clear( p ) &&
            here.add_vehicle( vehicle_prototype_car, p, 0_degrees, -1, veh_spawn_status::UNDAMAGED ) ) {
            ++placed;
        }
    }
    return placed;
}

struct fixture {
    std::string name;
    std::string description;
    // Returns false (with a reason) when the fixture cannot be built.
    std::function<bool( std::string & )> setup;
};

std::vector<fixture> make_fixtures()
{
    return {
        {
            "empty_field", "cleared map, avatar alone (lower bound)",
            []( std::string & )
            {
                base_setup();
                return true;
            }
        },
        {
            "zombies_200", "cleared map, 200 mon_zombie in the bubble",
            []( std::string & )
            {
                base_setup();
                add_zombies( 200 );
                return true;
            }
        },
        {
            "npcs_20", "cleared map, 20 NPCs (half thug, half test_talker)",
            []( std::string & )
            {
                base_setup();
                add_npcs( 20 );
                return true;
            }
        },
        {
            "fires_300", "cleared map, 300 fd_fire fields on grass",
            []( std::string & )
            {
                base_setup();
                add_fires( 300 );
                return true;
            }
        },
        {
            "cars_20", "cleared map, 20 parked cars",
            []( std::string & )
            {
                base_setup();
                add_cars( 20 );
                return true;
            }
        },
        {
            "combined", "cleared map, 100 zombies + 10 NPCs + 100 fires + 10 cars",
            []( std::string & )
            {
                base_setup();
                add_zombies( 100 );
                add_npcs( 10 );
                add_fires( 100 );
                add_cars( 10 );
                return true;
            }
        },
        {
            "town_generated", "real mapgen: avatar placed at the nearest generated city",
            []( std::string & reason )
            {
                clear_avatar();
                set_time_to_day();
                const city_reference city = overmap_buffer.closest_city( get_avatar().pos_abs_sm() );
                if( !city ) {
                    reason = "no city found near the test overmap origin";
                    return false;
                }
                g->place_player_overmap( project_to<coords::omt>( city.abs_sm_pos ) );
                return true;
            }
        },
    };
}

void write_csv( const bench_config &cfg, const std::string &fixture_name,
                const std::vector<turn_sample> &samples )
{
    if( cfg.out_dir.empty() ) {
        return;
    }
    const std::string path = cfg.out_dir + "/" + cfg.run_label + "__" + fixture_name + ".csv";
    std::ofstream out( path );
    if( !out ) {
        WARN( "coop_bench: cannot write " << path );
        return;
    }
    // Long format: one row per (turn, metric).
    out << "run,fixture,turn,metric,us\n";
    for( const turn_sample &s : samples ) {
        const std::string prefix = cfg.run_label + "," + fixture_name + "," + std::to_string(
                                       s.turn ) + ",";
        out << prefix << "wall," << s.wall_us << "\n";
        out << prefix << "compute," << s.compute_us << "\n";
        for( const auto &[phase, us] : s.phases ) {
            std::string clean = phase;
            std::replace( clean.begin(), clean.end(), ',', ';' );
            out << prefix << "phase:" << clean << "," << us << "\n";
        }
    }
}

void run_fixture( const bench_config &cfg, const fixture &fx )
{
    rng_set_engine_seed( 20261128 );
    override_option no_autosave( "AUTOSAVE", "false" );

    std::string reason;
    if( !fx.setup( reason ) ) {
        WARN( "coop_bench: fixture " << fx.name << " skipped: " << reason );
        return;
    }
    // Monsters still attack (their AI and attack rolls are measured), but the
    // avatar cannot take damage, so a crowded fixture cannot kill it mid-turn.
    if( !get_avatar().has_trait( trait_DEBUG_NODMG ) ) {
        get_avatar().toggle_trait( trait_DEBUG_NODMG );
    }
    const world_counts before = count_world();
    const memory_kb mem_before = read_memory();

    for( int i = 0; i < cfg.warmup; ++i ) {
        prepare_avatar_for_turn();
        g->do_turn();
    }

    std::vector<turn_sample> samples;
    samples.reserve( cfg.turns );
    for( int i = 0; i < cfg.turns; ++i ) {
        prepare_avatar_for_turn();
        const timer_snapshot pre = take_snapshot();
        const auto t0 = std::chrono::steady_clock::now();
        g->do_turn();
        const auto t1 = std::chrono::steady_clock::now();
        const timer_snapshot post = take_snapshot();

        turn_sample s;
        s.turn = i;
        s.wall_us = static_cast<uint64_t>(
                        std::chrono::duration_cast<std::chrono::microseconds>( t1 - t0 ).count() );
        s.compute_us = post.root - pre.root;
        for( const auto &[name, us] : post.phases ) {
            const auto prev = pre.phases.find( name );
            const uint64_t delta = us - ( prev == pre.phases.end() ? 0 : prev->second );
            if( delta > 0 ) {
                s.phases[name] = delta;
            }
        }
        samples.push_back( std::move( s ) );
        REQUIRE_FALSE( get_avatar().is_dead_state() );
    }

    const world_counts after = count_world();
    const memory_kb mem_after = read_memory();
    write_csv( cfg, fx.name, samples );

    std::vector<uint64_t> wall;
    std::vector<uint64_t> compute;
    std::map<std::string, uint64_t> phase_total;
    for( const turn_sample &s : samples ) {
        wall.push_back( s.wall_us );
        compute.push_back( s.compute_us );
        for( const auto &[name, us] : s.phases ) {
            phase_total[name] += us;
        }
    }
    uint64_t wall_sum = 0;
    for( uint64_t w : wall ) {
        wall_sum += w;
    }
    std::vector<std::pair<uint64_t, std::string>> top;
    for( const auto &[name, total] : phase_total ) {
        top.emplace_back( total, name );
    }
    std::sort( top.rbegin(), top.rend() );

    std::ostringstream o;
    o << "[coop_bench] run=" << cfg.run_label << " fixture=" << fx.name
      << " turns=" << samples.size() << " warmup=" << cfg.warmup << "\n"
      << "  " << fx.description << "\n"
      << "  world before: monsters=" << before.monsters << " npcs=" << before.npcs
      << " vehicles=" << before.vehicles << "  after: monsters=" << after.monsters
      << " npcs=" << after.npcs << " vehicles=" << after.vehicles << "\n"
      << "  wall us/turn: mean=" << wall_sum / samples.size()
      << " p50=" << percentile( wall, 50 ) << " p95=" << percentile( wall, 95 )
      << " p99=" << percentile( wall, 99 ) << " max=" << percentile( wall, 100 ) << "\n"
      << "  compute us/turn: p50=" << percentile( compute, 50 ) << " p95=" << percentile( compute, 95 )
      << " p99=" << percentile( compute, 99 ) << "\n"
      << "  rss kB: before=" << mem_before.rss << " after=" << mem_after.rss
      << " peak=" << mem_after.peak << "\n"
      << "  top phases (mean us/turn):";
    for( size_t i = 0; i < top.size() && i < 8; ++i ) {
        o << " " << top[i].second << "=" << top[i].first / samples.size();
    }
    o << "\n";
    std::cout << o.str() << std::flush;

    clear_avatar();
    clear_map();
}


// ---------------------------------------------------------------------------
// P1-1: the same fixtures driven by the clock-driven scheduler in real time.
//
//   COOP_BENCH_HOURS      real hours per in-game day (default 24 = 1:1 baseline)
//   COOP_BENCH_TICKS      ticks per game turn (default 10)
//   COOP_BENCH_SECONDS    real seconds per fixture (default 20)
//   COOP_BENCH_PROFILE    "walk" (default) or "idle" scripted player intents
//   COOP_BENCH_SOLO_FF    1 = solo fast-forward rule on (default 0, so pacing
//                         is measured; the bench avatar never sleeps anyway)

// Scripted player: steps east and west alternately whenever it has moves.
class bench_intents : public coop_clock::intent_provider
{
    public:
        explicit bench_intents( bool walk ) : walk( walk ) {}
        bool walk;
        int dir = 1;
        coop_clock::action_result act( avatar &u ) override {
            if( !walk ) {
                return coop_clock::action_result::idle;
            }
            const int before = u.get_moves();
            const tripoint_bub_ms dest = u.pos_bub() + tripoint_rel_ms( dir, 0, 0 );
            if( get_creature_tracker().creature_at<npc>( dest ) != nullptr ) {
                // Bumping an NPC opens a blocking talk/swap menu inside the
                // action (a P1-3 item). Wait out the turn instead.
                dir = -dir;
                u.set_moves( 0 );
                return coop_clock::action_result::acted;
            }
            avatar_action::move( u, get_map(), tripoint_rel_ms( dir, 0, 0 ) );
            dir = -dir;
            if( u.get_moves() == before ) {
                // The move failed or cost nothing: spend the moves so a stuck
                // walker cannot spin inside one tick.
                u.set_moves( 0 );
            }
            return coop_clock::action_result::acted;
        }
};

void run_fixture_clock( const bench_config &cfg, const fixture &fx )
{
    rng_set_engine_seed( 20261128 );
    override_option no_autosave( "AUTOSAVE", "false" );

    coop_clock::config ccfg;
    ccfg.enabled = true;
    ccfg.real_hours_per_day = std::max( 1.0, std::atof( env_str( "COOP_BENCH_HOURS", "24" ).c_str() ) );
    ccfg.ticks_per_turn = std::max( 1, env_int( "COOP_BENCH_TICKS", 10 ) );
    ccfg.solo_fast_forward = env_int( "COOP_BENCH_SOLO_FF", 0 ) != 0;
    const int seconds = std::max( 1, env_int( "COOP_BENCH_SECONDS", 20 ) );
    const bool walk = env_str( "COOP_BENCH_PROFILE", "walk" ) != "idle";

    std::string reason;
    if( !fx.setup( reason ) ) {
        WARN( "coop_bench_clock: fixture " << fx.name << " skipped: " << reason );
        return;
    }
    avatar &u = get_avatar();
    if( !u.has_trait( trait_DEBUG_NODMG ) ) {
        u.toggle_trait( trait_DEBUG_NODMG );
    }
    u.set_moves( 0 );

    // Safe mode would stop the walker with a blocking "move anyway?" prompt
    // whenever a hostile is in view (avatar_action::move -> look_around). That
    // prompt is itself a P1-3 item; the benchmark measures pacing, so it is off.
    const safe_mode_type old_safe_mode = g->safe_mode;
    g->safe_mode = SAFE_MODE_OFF;

    bench_intents intents( walk );
    coop_clock::set_config_override( ccfg );
    coop_clock::set_intent_provider( &intents );
    coop_clock::reset();
    coop_mode::reset();
    coop_clock::reset_stats();

    const double scale = 86400.0 / ( ccfg.real_hours_per_day * 3600.0 );
    const uint64_t budget_us = static_cast<uint64_t>( 1e6 / scale );
    const time_point game_start = calendar::turn;
    const auto real_start = std::chrono::steady_clock::now();
    const auto real_end = real_start + std::chrono::seconds( seconds );

    std::vector<turn_sample> samples;
    int turn = 0;
    while( std::chrono::steady_clock::now() < real_end ) {
        u.set_all_parts_hp_to_max();
        const timer_snapshot pre = take_snapshot();
        const auto t0 = std::chrono::steady_clock::now();
        g->do_turn();
        const auto t1 = std::chrono::steady_clock::now();
        const timer_snapshot post = take_snapshot();
        turn_sample s;
        s.turn = turn++;
        s.wall_us = static_cast<uint64_t>(
                        std::chrono::duration_cast<std::chrono::microseconds>( t1 - t0 ).count() );
        s.compute_us = post.root - pre.root;
        for( const auto &[name, us] : post.phases ) {
            const auto prev = pre.phases.find( name );
            const uint64_t delta = us - ( prev == pre.phases.end() ? 0 : prev->second );
            if( delta > 0 ) {
                s.phases[name] = delta;
            }
        }
        samples.push_back( std::move( s ) );
        REQUIRE_FALSE( u.is_dead_state() );
    }
    const double real_elapsed = std::chrono::duration<double>( std::chrono::steady_clock::now() -
                                real_start ).count();
    const double game_elapsed = to_seconds<double>( calendar::turn - game_start );
    const coop_clock::stats st = coop_clock::get_stats();
    coop_clock::set_intent_provider( nullptr );
    coop_clock::set_config_override( std::nullopt );
    coop_clock::reset();
    coop_mode::reset();
    g->safe_mode = old_safe_mode;

    bench_config csv_cfg = cfg;
    std::ostringstream label;
    label << cfg.run_label << "_h" << ccfg.real_hours_per_day << "_t" << ccfg.ticks_per_turn
          << "_" << ( walk ? "walk" : "idle" );
    csv_cfg.run_label = label.str();
    write_csv( csv_cfg, fx.name, samples );

    std::vector<uint64_t> compute;
    uint64_t over_budget = 0;
    uint64_t worst = 0;
    for( const turn_sample &s : samples ) {
        compute.push_back( s.compute_us );
        worst = std::max( worst, s.compute_us );
        if( s.compute_us > budget_us ) {
            ++over_budget;
        }
    }
    const double achieved = real_elapsed > 0 ? game_elapsed / real_elapsed : 0.0;
    std::ostringstream o;
    o << "[coop_bench_clock] run=" << csv_cfg.run_label << " fixture=" << fx.name
      << " hours_per_day=" << ccfg.real_hours_per_day << " S=" << scale
      << " T=" << ccfg.ticks_per_turn << " profile=" << ( walk ? "walk" : "idle" ) << "\n"
      << "  turns=" << samples.size() << " real_s=" << real_elapsed << " game_s=" << game_elapsed
      << " achieved_S=" << achieved << " drift_pct=" << ( achieved / scale - 1.0 ) * 100.0 << "\n"
      << "  turn compute us: p50=" << percentile( compute, 50 ) << " p95=" << percentile( compute, 95 )
      << " p99=" << percentile( compute, 99 ) << " max=" << worst
      << "  budget_us=" << budget_us << " over_budget=" << over_budget << " ("
      << ( samples.empty() ? 0.0 : 100.0 * static_cast<double>( over_budget ) / samples.size() )
      << "%)\n"
      << "  ticks=" << st.ticks << " late>1ms=" << st.late_ticks << " late>10ms=" << st.late_ticks_10ms
      << " worst_late_us=" << st.worst_lateness_us << " slips=" << st.slips
      << " slip_ms=" << st.slip_us / 1000 << " pauses=" << st.pauses
      << " ff_ticks=" << st.ff_ticks << "\n"
      << "  player_actions=" << st.player_actions << " moves_granted=" << st.moves_granted
      << " moves_capped=" << st.moves_capped << "\n";
    std::cout << o.str() << std::flush;

    clear_avatar();
    clear_map();
}

} // namespace

TEST_CASE( "coop_bench_do_turn", "[.][coop_bench]" )
{
    const bench_config cfg = read_config();
    for( const fixture &fx : make_fixtures() ) {
        DYNAMIC_SECTION( fx.name ) {
            run_fixture( cfg, fx );
        }
    }
}

TEST_CASE( "coop_bench_clock", "[.][coop_bench_clock]" )
{
    const bench_config cfg = read_config();
    for( const fixture &fx : make_fixtures() ) {
        DYNAMIC_SECTION( fx.name ) {
            run_fixture_clock( cfg, fx );
        }
    }
}

// ---------------------------------------------------------------------------
// P1-2: 1, 2 and 4 player characters in one simulation (no networking).
//
// Player 1 is the avatar (host). Players 2-4 are npc objects registered with
// coop_players as player-controlled: they never run NPC decision-making and are
// driven by scripted intents, like the avatar. All players get DEBUG_NODMG so a
// run cannot end in a death (monsters still attack; damage is not applied).
//
//   COOP_BENCH_PLAYERS   1, 2 or 4 (default 1)
//   COOP_BENCH_HOURS     world-time setting, real hours per in-game day
//                        (default 24). Action pace stays 1:1 (decision Q7):
//                        the scheduler runs at 24 h/day and the world is
//                        advanced (24 / hours - 1) extra world-only turns per
//                        action turn (provisional world-paced system set, see
//                        world_only_turn()).
//   COOP_BENCH_AI        "turn" (default, vanilla cadence) or "tick"
//                        (COOP_PER_TICK_CREATURES experiment)
//   COOP_BENCH_SECONDS   real seconds per scene (default 20)
//   COOP_BENCH_TICKS     ticks per turn (default 10)

#include "coop_players.h"
#include "item_wakeup.h"
#include "timed_event.h"
#include "weather.h"

namespace
{

enum class profile { idle, walk, combat };

std::string profile_name( profile p )
{
    switch( p ) {
        case profile::idle:
            return "idle";
        case profile::walk:
            return "walk";
        case profile::combat:
            return "combat";
    }
    return "?";
}

// Nearest live hostile monster within `range` of `who`, or nullptr.
monster *nearest_monster( const Creature &who, int range )
{
    monster *best = nullptr;
    int best_d = range + 1;
    for( monster &mon : g->all_monsters() ) {
        if( mon.is_dead() ) {
            continue;
        }
        const int d = rl_dist( who.pos_abs(), mon.pos_abs() );
        if( d < best_d ) {
            best_d = d;
            best = &mon;
        }
    }
    return best;
}

point_rel_ms step_towards( const tripoint_abs_ms &from, const tripoint_abs_ms &to )
{
    const int dx = to.x() > from.x() ? 1 : ( to.x() < from.x() ? -1 : 0 );
    const int dy = to.y() > from.y() ? 1 : ( to.y() < from.y() ? -1 : 0 );
    return point_rel_ms( dx, dy );
}

bool npc_at( const tripoint_bub_ms &p )
{
    return get_creature_tracker().creature_at<npc>( p ) != nullptr;
}

// Intents for the extra (npc-backed) player characters.
class npc_player_intents : public coop_players::intent_source
{
    public:
        explicit npc_player_intents( profile p ) : prof( p ) {}
        profile prof;
        int dir = 1;
        coop_players::intent_result act( npc &who ) override {
            if( prof == profile::idle ) {
                return coop_players::intent_result::idle;
            }
            const int before = who.get_moves();
            if( prof == profile::combat ) {
                monster *target = nearest_monster( who, 25 );
                if( target != nullptr ) {
                    if( rl_dist( who.pos_abs(), target->pos_abs() ) <= 1 ) {
                        who.melee_attack( *target, true );
                    } else {
                        const tripoint_bub_ms dest = who.pos_bub() + step_towards( who.pos_abs(),
                                                     target->pos_abs() );
                        if( !npc_at( dest ) ) {
                            who.move_to( dest );
                        }
                    }
                }
            } else {
                const tripoint_bub_ms dest = who.pos_bub() + point_rel_ms( dir, 0 );
                dir = -dir;
                if( !npc_at( dest ) ) {
                    who.move_to( dest );
                }
            }
            if( who.get_moves() == before ) {
                who.set_moves( 0 ); // nothing happened: do not spin
            }
            return coop_players::intent_result::acted;
        }
};

// Intents for the avatar (player 1, the host).
class avatar_player_intents : public coop_clock::intent_provider
{
    public:
        explicit avatar_player_intents( profile p ) : prof( p ) {}
        profile prof;
        int dir = 1;
        coop_clock::action_result act( avatar &u ) override {
            if( prof == profile::idle ) {
                return coop_clock::action_result::idle;
            }
            const int before = u.get_moves();
            point_rel_ms step( dir, 0 );
            if( prof == profile::combat ) {
                monster *target = nearest_monster( u, 25 );
                step = target != nullptr ? step_towards( u.pos_abs(), target->pos_abs() ) : point_rel_ms();
            } else {
                dir = -dir;
            }
            const tripoint_bub_ms dest = u.pos_bub() + step;
            if( step != point_rel_ms() && !npc_at( dest ) ) {
                avatar_action::move( u, get_map(), tripoint_rel_ms( step, 0 ) );
            }
            if( u.get_moves() == before ) {
                u.set_moves( 0 );
            }
            return coop_clock::action_result::acted;
        }
};

struct mp_scene {
    std::string name;
    std::string description;
    bool separated = false;
    bool mixed_profiles = false;
    profile prof = profile::idle;
    int zombies = 0;
    int npcs = 0;
    int fires = 0;
    int cars = 0;
    bool town = false;
};

std::vector<mp_scene> make_mp_scenes()
{
    std::vector<mp_scene> v;
    v.push_back( { "A_idle", "all players idle, cleared map", false, false, profile::idle } );
    v.push_back( { "B_walk", "all players walking, cleared map", false, false, profile::walk } );
    v.push_back( { "C_combat", "all players fighting 40 zombies", false, false, profile::combat, 40 } );
    v.push_back( { "D_mixed_actions", "players idle/walk/combat (by index), 40 zombies", false, true, profile::idle, 40 } );
    v.push_back( { "E_grouped", "players within 2 tiles, mixed actions, 100 zombies", false, true, profile::idle, 100 } );
    v.push_back( { "F_separated", "players 35 tiles apart (bubble corners), mixed actions, 100 zombies", true, true, profile::idle, 100 } );
    v.push_back( { "G_dense_zombies", "players fighting 200 zombies", false, false, profile::combat, 200 } );
    v.push_back( { "H_npc_heavy", "mixed actions, 20 NPCs (10 hostile, 10 indifferent)", false, true, profile::idle, 0, 20 } );
    v.push_back( { "I_mixed_scene", "mixed actions, 100 zombies, 10 NPCs, 100 fires, 10 cars", false, true, profile::idle, 100, 10, 100, 10 } );
    mp_scene town;
    town.name = "J_town";
    town.description = "real mapgen city (generated monsters, vehicles), mixed actions";
    town.mixed_profiles = true;
    town.town = true;
    v.push_back( town );
    return v;
}

profile player_profile( const mp_scene &sc, int index )
{
    if( !sc.mixed_profiles ) {
        return sc.prof;
    }
    static const profile cycle[] = { profile::combat, profile::walk, profile::idle, profile::combat };
    return cycle[index % 4];
}

std::string mp_profiles( const mp_scene &sc, int players )
{
    std::string r;
    for( int i = 0; i < players; ++i ) {
        r += ( i ? "," : "" ) + profile_name( player_profile( sc, i ) );
    }
    return r;
}

void make_invulnerable( Character &c )
{
    if( !c.has_trait( trait_DEBUG_NODMG ) ) {
        c.toggle_trait( trait_DEBUG_NODMG );
    }
}

// The world-paced part of a game turn, run on its own between action turns to
// model a faster world clock (decision Q7). PROVISIONAL classification for
// measurement only: calendar, timed events, item wake-ups, weather, body upkeep
// (needs/diseases/healing) of every character, active items, hordes and
// monster groups. Everything else (monster/NPC AI, player actions, fields,
// vehicles, per-turn effects) stays on action time.
void world_only_turn()
{
    calendar::turn += 1_turns;
    get_timed_events().process();
    get_item_wakeups().process( calendar::turn );
    get_weather().update_weather();
    avatar &u = get_avatar();
    u.update_body();
    u.update_bodytemp();
    for( npc &guy : g->all_npcs() ) {
        if( coop_players::is_player_controlled( guy.getID() ) ) {
            guy.update_body();
            guy.update_bodytemp();
        } else {
            guy.npc_update_body();
        }
    }
    get_map().process_items();
    overmap_buffer.move_hordes();
    if( calendar::once_every( 1_days ) ) {
        overmap_buffer.process_mongroups();
    }
}

struct mp_players {
    std::vector<std::unique_ptr<npc_player_intents>> sources;
    std::unique_ptr<avatar_player_intents> host;
};

// Builds the scene and registers players 2..n. Returns false if not buildable.
bool setup_mp_scene( const mp_scene &sc, int players, mp_players &out, std::string &reason )
{
    if( sc.town ) {
        clear_avatar();
        set_time_to_day();
        const city_reference city = overmap_buffer.closest_city( get_avatar().pos_abs_sm() );
        if( !city ) {
            reason = "no city found";
            return false;
        }
        g->place_player_overmap( project_to<coords::omt>( city.abs_sm_pos ) );
    } else {
        base_setup();
    }
    avatar &u = get_avatar();
    make_invulnerable( u );
    out.host = std::make_unique<avatar_player_intents>( player_profile( sc, 0 ) );

    static const point_rel_ms grouped[] = { { 2, 0 }, { 0, 2 }, { -2, 0 } };
    static const point_rel_ms separated[] = { { 35, 35 }, { -35, 35 }, { 35, -35 } };
    map &here = get_map();
    for( int i = 1; i < players; ++i ) {
        tripoint_bub_ms p = u.pos_bub() + ( sc.separated ? separated[i - 1] : grouped[i - 1] );
        // Find a free, passable spot near the intended one (towns have walls).
        bool found = false;
        for( const tripoint_bub_ms &q : here.points_in_radius( p, 6 ) ) {
            if( here.passable( q ) && get_creature_tracker().creature_at( q ) == nullptr &&
                !here.veh_at( q ) ) {
                p = q;
                found = true;
                break;
            }
        }
        if( !found ) {
            reason = "no free tile for player " + std::to_string( i + 1 );
            return false;
        }
        npc &guy = spawn_npc( p.xy(), "test_talker" );
        guy.set_attitude( NPCATT_NULL );
        guy.set_fac( faction_id( "your_followers" ) );
        make_invulnerable( guy );
        out.sources.push_back( std::make_unique<npc_player_intents>( player_profile( sc, i ) ) );
        coop_players::add_player( guy, out.sources.back().get() );
    }
    if( !sc.town ) {
        // Vehicles first, so they never cover a creature (see car_site_clear).
        add_cars( sc.cars );
        add_fires( sc.fires );
        add_npcs( sc.npcs );
        add_zombies( sc.zombies );
    }
    return true;
}

void teardown_mp_scene()
{
    for( const character_id &id : coop_players::players() ) {
        if( npc *guy = g->find_npc( id ) ) {
            guy->die( &get_map(), nullptr );
        }
    }
    coop_players::clear();
    g->cleanup_dead();
    clear_avatar();
    clear_map();
}

void run_mp_scene( const bench_config &cfg, const mp_scene &sc )
{
    rng_set_engine_seed( 20261128 );
    override_option no_autosave( "AUTOSAVE", "false" );
    const int players = std::clamp( env_int( "COOP_BENCH_PLAYERS", 1 ), 1, 4 );
    const double hours = std::clamp( std::atof( env_str( "COOP_BENCH_HOURS", "24" ).c_str() ), 1.0,
                                     24.0 );
    const bool per_tick = env_str( "COOP_BENCH_AI", "turn" ) == "tick";
    const int seconds = std::max( 1, env_int( "COOP_BENCH_SECONDS", 20 ) );
    const int ticks = std::max( 1, env_int( "COOP_BENCH_TICKS", 10 ) );
    const double world_scale = 24.0 / hours;

    const safe_mode_type old_safe_mode = g->safe_mode;
    g->safe_mode = SAFE_MODE_OFF;
    mp_players pl;
    std::string reason;
    if( !setup_mp_scene( sc, players, pl, reason ) ) {
        WARN( "coop_bench_mp: scene " << sc.name << " skipped: " << reason );
        coop_players::clear();
        g->safe_mode = old_safe_mode;
        return;
    }
    avatar &u = get_avatar();
    u.set_moves( 0 );

    coop_clock::config ccfg;
    ccfg.enabled = true;
    ccfg.real_hours_per_day = 24.0; // action pace stays 1:1 (decision Q7)
    ccfg.ticks_per_turn = ticks;
    ccfg.solo_fast_forward = false;
    ccfg.per_tick_creatures = per_tick;
    coop_clock::set_config_override( ccfg );
    coop_clock::set_intent_provider( pl.host.get() );
    coop_clock::reset();
    coop_mode::reset();
    coop_clock::reset_stats();
    coop_players::reset_stats();

    const world_counts before = count_world();
    const memory_kb mem_before = read_memory();
    const time_point game_start = calendar::turn;
    const auto real_start = std::chrono::steady_clock::now();
    const auto real_end = real_start + std::chrono::seconds( seconds );

    std::vector<uint64_t> turn_compute;     // do_turn compute + world-only turns
    std::vector<uint64_t> world_only_us;
    std::map<std::string, uint64_t> phase_total;
    double world_debt = 0.0;
    int64_t world_only_turns = 0;
    while( std::chrono::steady_clock::now() < real_end ) {
        u.set_all_parts_hp_to_max();
        const timer_snapshot pre = take_snapshot();
        g->do_turn();
        const timer_snapshot post = take_snapshot();
        for( const auto &[name, us] : post.phases ) {
            const auto prev = pre.phases.find( name );
            phase_total[name] += us - ( prev == pre.phases.end() ? 0 : prev->second );
        }
        world_debt += world_scale - 1.0;
        const auto w0 = std::chrono::steady_clock::now();
        while( world_debt >= 1.0 ) {
            world_only_turn();
            world_debt -= 1.0;
            ++world_only_turns;
        }
        const uint64_t w_us = static_cast<uint64_t>( std::chrono::duration_cast<std::chrono::microseconds>(
                                  std::chrono::steady_clock::now() - w0 ).count() );
        world_only_us.push_back( w_us );
        turn_compute.push_back( post.root - pre.root + w_us );
        REQUIRE_FALSE( u.is_dead_state() );
    }
    const double real_elapsed = std::chrono::duration<double>( std::chrono::steady_clock::now() -
                                real_start ).count();
    const double game_elapsed = to_seconds<double>( calendar::turn - game_start );
    const coop_clock::stats st = coop_clock::get_stats();
    const coop_players::stats pst = coop_players::get_stats();
    const world_counts after = count_world();
    const memory_kb mem_after = read_memory();

    coop_clock::set_intent_provider( nullptr );
    coop_clock::set_config_override( std::nullopt );
    coop_clock::reset();
    coop_mode::reset();
    g->safe_mode = old_safe_mode;

    const size_t turns = turn_compute.size();
    uint64_t sum = 0;
    uint64_t over_turn_budget = 0;
    for( uint64_t c : turn_compute ) {
        sum += c;
        if( c > 1000000 ) {
            ++over_turn_budget;
        }
    }
    std::vector<uint64_t> tick_work( st.tick_work_us.begin(), st.tick_work_us.end() );
    const uint64_t tick_budget_us = static_cast<uint64_t>( 1e6 / ticks );
    uint64_t over_tick_budget = 0;
    uint64_t tick_sum = 0;
    for( uint64_t t : tick_work ) {
        tick_sum += t;
        if( t > tick_budget_us ) {
            ++over_tick_budget;
        }
    }
    const uint64_t player_us = phase_total["coop_player_intents"] + phase_total["coop_player_upkeep"];

    std::ostringstream o;
    o << "[coop_bench_mp] scene=" << sc.name << " players=" << players << " hours_per_day=" << hours
      << " world_S=" << world_scale << " ai=" << ( per_tick ? "tick" : "turn" ) << " T=" << ticks << "\n"
      << "  " << sc.description << " profiles=" << mp_profiles( sc, players ) << "\n"
      << "  counts_before monsters=" << before.monsters << " npcs=" << before.npcs << " vehicles="
      << before.vehicles << " counts_after monsters=" << after.monsters << " npcs=" << after.npcs
      << " vehicles=" << after.vehicles << "\n"
      << "  action_turns=" << turns << " world_only_turns=" << world_only_turns << " real_s="
      << real_elapsed << " game_s=" << game_elapsed << " achieved_world_S=" <<
      ( real_elapsed > 0 ? game_elapsed / real_elapsed : 0 ) << "\n"
      << "  turn_cpu_us mean=" << ( turns ? sum / turns : 0 ) << " p50=" << percentile( turn_compute, 50 )
      << " p99=" << percentile( turn_compute, 99 ) << " max=" << percentile( turn_compute, 100 )
      << " over_turn_budget=" << over_turn_budget << "\n"
      << "  world_only_us_per_action_turn mean=" << ( turns ? std::accumulate( world_only_us.begin(),
              world_only_us.end(), uint64_t( 0 ) ) / turns : 0 ) << " max=" << percentile( world_only_us,
                      100 ) << "\n"
      << "  tick_us mean=" << ( tick_work.empty() ? 0 : tick_sum / tick_work.size() ) << " p99=" <<
      percentile( tick_work, 99 ) << " max=" << percentile( tick_work, 100 ) << " ticks=" <<
      tick_work.size() << " over_tick_budget=" << over_tick_budget << "\n"
      << "  catchup_ticks=" << st.late_ticks << " late_over_10ms=" << st.late_ticks_10ms
      << " worst_late_us=" << st.worst_lateness_us << " slips=" << st.slips << " slip_ms=" << st.slip_us /
      1000 << "\n"
      << "  player_cpu_us_per_turn total=" << ( turns ? player_us / turns : 0 ) << " per_extra_player="
      << ( turns && players > 1 ? player_us / turns / ( players - 1 ) : 0 ) << " host_actions=" <<
      st.player_actions << " other_actions=" << pst.actions << "\n"
      << "  rss_kb before=" << mem_before.rss << " after=" << mem_after.rss << " peak=" << mem_after.peak
      <<
      "\n"
      << "  top_phases_us_per_turn:";
    std::vector<std::pair<uint64_t, std::string>> top;
    for( const auto &[name, total] : phase_total ) {
        top.emplace_back( total, name );
    }
    std::sort( top.rbegin(), top.rend() );
    for( size_t i = 0; i < top.size() && i < 8; ++i ) {
        o << " " << top[i].second << "=" << ( turns ? top[i].first / turns : 0 );
    }
    o << "\n";
    std::cout << o.str() << std::flush;
    static_cast<void>( cfg );
    teardown_mp_scene();
}

// Order-independent digest of where everything is and how hurt it is.
uint64_t world_digest()
{
    std::vector<std::tuple<int, int, int, int, int>> items;
    for( monster &mon : g->all_monsters() ) {
        const tripoint_abs_ms p = mon.pos_abs();
        items.emplace_back( 0, p.x(), p.y(), p.z(), mon.get_hp() );
    }
    for( npc &guy : g->all_npcs() ) {
        const tripoint_abs_ms p = guy.pos_abs();
        items.emplace_back( 1, p.x(), p.y(), p.z(), guy.get_hp() );
    }
    const tripoint_abs_ms up = get_avatar().pos_abs();
    items.emplace_back( 2, up.x(), up.y(), up.z(), get_avatar().get_hp() );
    std::sort( items.begin(), items.end() );
    uint64_t h = 1469598103934665603ULL;
    const auto mix = [&h]( int v ) {
        h ^= static_cast<uint64_t>( static_cast<uint32_t>( v ) );
        h *= 1099511628211ULL;
    };
    for( const auto &[a, b, c, d, e] : items ) {
        mix( a );
        mix( b );
        mix( c );
        mix( d );
        mix( e );
    }
    return h;
}

class instant_time : public coop_clock::time_source
{
    public:
        coop_clock::time_point t = coop_clock::time_point( std::chrono::seconds( 1 ) );
        coop_clock::time_point now() override {
            return t;
        }
        void sleep_until( coop_clock::time_point until ) override {
            if( until > t ) {
                t = until;
            }
        }
};

} // namespace

TEST_CASE( "coop_bench_mp", "[.][coop_bench_mp]" )
{
    const bench_config cfg = read_config();
    for( const mp_scene &sc : make_mp_scenes() ) {
        DYNAMIC_SECTION( sc.name ) {
            run_mp_scene( cfg, sc );
        }
    }
}

// Behaviour and determinism of the per-turn vs per-tick creature models.
// Fake time (no real waiting), fixed seed, 4 players fighting 100 zombies with
// 10 NPCs. Prints a world digest every 50 turns plus outcome statistics. Run
// it twice per model in separate processes to check repeatability, and
// compare the two models for behavioural differences.
//   COOP_DET_AI=turn|tick   COOP_DET_TURNS (default 300)
TEST_CASE( "coop_determinism", "[.][coop_determinism]" )
{
    rng_set_engine_seed( 20261128 );
    override_option no_autosave( "AUTOSAVE", "false" );
    const bool per_tick = env_str( "COOP_DET_AI", "turn" ) == "tick";
    const int turns = std::max( 10, env_int( "COOP_DET_TURNS", 300 ) );
    const safe_mode_type old_safe_mode = g->safe_mode;
    g->safe_mode = SAFE_MODE_OFF;
    mp_scene sc;
    sc.name = "determinism";
    sc.mixed_profiles = true;
    sc.zombies = 100;
    sc.npcs = 10;
    mp_players pl;
    std::string reason;
    REQUIRE( setup_mp_scene( sc, 4, pl, reason ) );
    instant_time fake;
    coop_clock::config ccfg;
    ccfg.enabled = true;
    ccfg.real_hours_per_day = 24.0;
    ccfg.ticks_per_turn = 10;
    ccfg.solo_fast_forward = false;
    ccfg.per_tick_creatures = per_tick;
    coop_clock::set_config_override( ccfg );
    coop_clock::set_time_source( &fake );
    coop_clock::set_intent_provider( pl.host.get() );
    coop_clock::reset();
    coop_mode::reset();
    const int monsters_start = count_world().monsters;
    std::ostringstream o;
    o << "[coop_determinism] ai=" << ( per_tick ? "tick" : "turn" ) << " seed=20261128 turns=" << turns
      <<
      "\n  digests:";
    for( int i = 1; i <= turns; ++i ) {
        get_avatar().set_all_parts_hp_to_max();
        g->do_turn();
        if( i % 50 == 0 ) {
            o << " t" << i << "=" << std::hex << world_digest() << std::dec;
        }
    }
    int alive = 0;
    long long hp = 0;
    long long dist_sum = 0;
    std::vector<Creature *> players_c;
    players_c.push_back( &get_avatar() );
    for( const character_id &id : coop_players::players() ) {
        if( npc *guy = g->find_npc( id ) ) {
            players_c.push_back( guy );
        }
    }
    for( monster &mon : g->all_monsters() ) {
        ++alive;
        hp += mon.get_hp();
        int best = 1000;
        for( Creature *p : players_c ) {
            best = std::min( best, rl_dist( p->pos_abs(), mon.pos_abs() ) );
        }
        dist_sum += best;
    }
    o << "\n  monsters_start=" << monsters_start << " monsters_alive=" << alive << " killed=" <<
      monsters_start - alive << " monster_hp_total=" << hp << " mean_dist_to_nearest_player=" <<
      ( alive ? static_cast<double>( dist_sum ) / alive : 0.0 ) << " npcs_alive=" << count_world().npcs <<
      "\n";
    std::cout << o.str() << std::flush;
    coop_clock::set_intent_provider( nullptr );
    coop_clock::set_time_source( nullptr );
    coop_clock::set_config_override( std::nullopt );
    coop_clock::reset();
    coop_mode::reset();
    g->safe_mode = old_safe_mode;
    teardown_mp_scene();
}
