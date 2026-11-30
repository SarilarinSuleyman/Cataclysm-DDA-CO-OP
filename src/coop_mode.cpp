#include "coop_mode.h"

#include <utility>

#include "cached_options.h"
#include "game.h"
#include "output.h"
#include "string_formatter.h"

namespace coop_mode
{

namespace
{

struct mode_state {
    bool client = false;
    uint32_t epoch = 0;
    bool paused = false;
    pause_reason why = pause_reason::none;
    int holder = 0;
    bool pause_ended = false;
    coop_clock::time_point pause_start{};
    coop_clock::duration last_pause{};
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

} // namespace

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

bool paused()
{
    return st().paused;
}

pause_reason reason()
{
    return st().why;
}

int holder()
{
    return st().holder;
}

void enter_pause( pause_reason why, int holder_slot )
{
    if( st().paused ) {
        return;
    }
    st().paused = true;
    st().why = why;
    st().holder = holder_slot;
    st().pause_start = coop_clock::now();
    changed();
    // The host may be inside a screen that does not redraw the map below
    // it: put the indicator on the screen now.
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
    st().why = pause_reason::none;
    st().holder = 0;
    st().pause_ended = true;
    st().last_pause = coop_clock::now() - st().pause_start;
    changed();
}

void game_running()
{
    if( st().paused && st().why == pause_reason::host_screen && st().resume_hook ) {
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

uint32_t epoch()
{
    return st().epoch;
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
    v.paused = st().paused;
    v.reason = st().why;
    v.holder = static_cast<uint8_t>( st().holder );
    v.epoch = st().epoch;
    return v;
}

void set_client_view( const view &v )
{
    const view old = st().client_view;
    st().client_view = v;
    if( g != nullptr && ( old.paused != v.paused || old.holder != v.holder ) ) {
        g->invalidate_main_ui_adaptor();
    }
}

std::string indicator_text( const view &v )
{
    if( !v.paused ) {
        return std::string();
    }
    if( v.reason == pause_reason::aiming && v.holder > 1 ) {
        return string_format( "GAME PAUSED - P%d is aiming", static_cast<int>( v.holder ) );
    }
    return "GAME PAUSED";
}

std::string indicator_text()
{
    return active() ? indicator_text( current_view() ) : std::string();
}

void reset()
{
    mode_state &s = st();
    s.epoch = 0;
    s.paused = false;
    s.why = pause_reason::none;
    s.holder = 0;
    s.pause_ended = false;
    s.last_pause = {};
    s.client_view = view();
}

} // namespace coop_mode
