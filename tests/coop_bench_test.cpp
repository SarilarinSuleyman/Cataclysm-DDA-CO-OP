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
        const tripoint_bub_ms p = center + point_rel_ms( rng( -max_dist, max_dist ), rng( -max_dist, max_dist ) );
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

int add_cars( int count )
{
    map &here = get_map();
    int placed = 0;
    for( int i = 0; i < count; ++i ) {
        tripoint_bub_ms p;
        if( random_free_tile( p, 10, 50 ) &&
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
        const std::string prefix = cfg.run_label + "," + fixture_name + "," + std::to_string( s.turn ) + ",";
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
