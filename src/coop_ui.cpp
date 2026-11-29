#include "coop_ui.h"

#include <array>

#include "character.h"
#include "coop_players.h"
#include "uilist.h"

namespace coop_ui
{

namespace
{

std::array < std::vector<ui_request>, coop_players::max_players + 1 > &inboxes()
{
    static std::array < std::vector<ui_request>, coop_players::max_players + 1 > b;
    return b;
}

// Stores every request and answers with the content's default, which is what
// vanilla answers when u is not the avatar. A menu without cancel picks its
// first enabled option (the same rule the selector uses in test mode).
class inbox_sink : public ui_sink
{
    public:
        void message( const ui_request &req ) override {
            inboxes()[req.slot].push_back( req );
        }
        bool query_yn( const ui_request &req ) override {
            inboxes()[req.slot].push_back( req );
            return req.default_answer;
        }
        int menu( const ui_request &req ) override {
            inboxes()[req.slot].push_back( req );
            if( req.allow_cancel ) {
                return -1;
            }
            for( const menu_option &o : req.options ) {
                if( o.enabled ) {
                    return o.value;
                }
            }
            return -1;
        }
};

inbox_sink &default_sink()
{
    static inbox_sink s;
    return s;
}

ui_sink *&active_sink()
{
    static ui_sink *s = nullptr;
    return s;
}

ui_sink &sink()
{
    ui_sink *s = active_sink();
    return s != nullptr ? *s : default_sink();
}

int routed_slot( const Character &target )
{
    if( !coop_players::multiplayer_active() || target.is_avatar() ) {
        return 0;
    }
    const int slot = coop_players::slot_of( target.getID() );
    return slot > coop_players::host_slot ? slot : 0;
}

} // namespace

void set_sink( ui_sink *s )
{
    active_sink() = s;
}

const std::vector<ui_request> &inbox( int slot )
{
    static const std::vector<ui_request> empty;
    if( slot < 0 || slot > coop_players::max_players ) {
        return empty;
    }
    return inboxes()[slot];
}

void clear_inboxes()
{
    for( std::vector<ui_request> &b : inboxes() ) {
        b.clear();
    }
}

bool is_routed( const Character &target )
{
    return routed_slot( target ) != 0;
}

bool route_message( const Character &target, const std::string &text, game_message_type type,
                    bool popup )
{
    const int slot = routed_slot( target );
    if( slot == 0 ) {
        return false;
    }
    ui_request req;
    req.kind = request_kind::message;
    req.slot = slot;
    req.text = text;
    req.msg_type = type;
    req.popup = popup;
    sink().message( req );
    return true;
}

bool route_query_yn( const Character &target, const std::string &question, bool default_answer,
                     bool &answer )
{
    const int slot = routed_slot( target );
    if( slot == 0 ) {
        return false;
    }
    ui_request req;
    req.kind = request_kind::query_yn;
    req.slot = slot;
    req.text = question;
    req.default_answer = default_answer;
    answer = sink().query_yn( req );
    return true;
}

bool route_menu( const Character &target, const std::string &title, bool allow_cancel,
                 const std::vector<menu_option> &options, int &choice )
{
    const int slot = routed_slot( target );
    if( slot == 0 ) {
        return false;
    }
    ui_request req;
    req.kind = request_kind::menu;
    req.slot = slot;
    req.text = title;
    req.allow_cancel = allow_cancel;
    req.options = options;
    const int picked = sink().menu( req );
    choice = -1;
    for( const menu_option &o : options ) {
        if( o.value == picked && o.enabled ) {
            choice = picked;
            break;
        }
    }
    return true;
}

bool route_menu( const Character &target, uilist &menu )
{
    if( !is_routed( target ) ) {
        return false;
    }
    std::vector<menu_option> options;
    options.reserve( menu.entries.size() );
    for( const uilist_entry &e : menu.entries ) {
        menu_option o;
        o.value = e.retval;
        o.enabled = e.enabled;
        o.text = e.txt;
        options.push_back( o );
    }
    int choice = -1;
    route_menu( target, menu.text, menu.allow_cancel, options, choice );
    menu.ret = choice < 0 ? UILIST_CANCEL : choice;
    return true;
}

} // namespace coop_ui
