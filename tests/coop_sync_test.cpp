// Co-op P1-6c follow-up: synchronization of the client's view with the host
// (monster mirrors, game clock, appearance, place, weather, combat messages).
// See docs/coop/P1-6c_sync_and_latency.md.

#include <chrono>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "avatar.h"
#include "calendar.h"
#include "cata_catch.h"
#include "character.h"
#include "coop_client.h"
#include "coop_clock.h"
#include "coop_events.h"
#include "coop_mode.h"
#include "coop_net.h"
#include "coop_players.h"
#include "coop_session.h"
#include "coop_ui.h"
#include "creature_tracker.h"
#include "game.h"
#include "map.h"
#include "map_helpers.h"
#include "monster.h"
#include "player_helpers.h"
#include "point.h"

using namespace coop_net;

namespace
{

monster_state mon( uint32_t id, const tripoint_abs_ms &p )
{
    monster_state m;
    m.id = id;
    m.type = "mon_zombie";
    m.x = p.x();
    m.y = p.y();
    m.z = p.z();
    m.hp = 80;
    m.hp_max = 80;
    return m;
}

const monster *monster_at( const tripoint_abs_ms &p )
{
    const Creature *c = get_creature_tracker().creature_at( get_map().get_bub( p ) );
    return c != nullptr ? c->as_monster() : nullptr;
}

} // namespace

TEST_CASE( "coop_p16c_client_monster_mirrors_follow_lines_and_swaps", "[coop_p16c]" )
{
    clear_map();
    clear_avatar();
    coop_client::reset_for_tests();
    const tripoint_abs_ms o = get_avatar().pos_abs();
    // Four zombies in a row, then all of them one step further east (the
    // nearest one first in the list, as the host sends them), and two
    // zombies swapping places.
    state_msg a;
    for( int i = 0; i < 4; ++i ) {
        a.monsters.push_back( mon( 10 + i, o + tripoint_rel_ms( 5 + i, 0, 0 ) ) );
    }
    a.monsters.push_back( mon( 20, o + tripoint_rel_ms( 0, 5, 0 ) ) );
    a.monsters.push_back( mon( 21, o + tripoint_rel_ms( 0, 6, 0 ) ) );
    coop_client::apply_monsters_for_tests( a );
    REQUIRE( coop_client::monster_mirror_count() == 6 );

    state_msg b;
    for( int i = 0; i < 4; ++i ) {
        b.monsters.push_back( mon( 10 + i, o + tripoint_rel_ms( 6 + i, 0, 0 ) ) );
    }
    b.monsters.push_back( mon( 20, o + tripoint_rel_ms( 0, 6, 0 ) ) );
    b.monsters.push_back( mon( 21, o + tripoint_rel_ms( 0, 5, 0 ) ) );
    coop_client::apply_monsters_for_tests( b );
    // Every mirror is exactly where the host says, after one state.
    CHECK( coop_client::monster_mirror_count() == 6 );
    CHECK( monster_at( o + tripoint_rel_ms( 5, 0, 0 ) ) == nullptr );
    for( int i = 0; i < 4; ++i ) {
        CHECK( monster_at( o + tripoint_rel_ms( 6 + i, 0, 0 ) ) != nullptr );
    }
    CHECK( monster_at( o + tripoint_rel_ms( 0, 5, 0 ) ) != nullptr );
    CHECK( monster_at( o + tripoint_rel_ms( 0, 6, 0 ) ) != nullptr );
    coop_client::reset_for_tests();
    clear_map();
}
