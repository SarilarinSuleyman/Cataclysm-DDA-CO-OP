#pragma once
#ifndef CATA_SRC_COOP_UI_H
#define CATA_SRC_COOP_UI_H

// Co-op Phase 1, prototype P1-3: player-targeted UI requests.
//
// Content (EOCs, dialogue effects) raises UI for "u". Vanilla shows it on the
// host's screen, drops it, or answers it with a default when u is not the
// avatar. With remote players registered (coop_players), a request whose
// target is a remote player is turned into a ui_request addressed to that
// player's slot and handed to the active sink instead. The host's own UI is
// never used for a remote player's request.
//
// The sink is the seam for the future networking layer (P1-4+): it will send
// the request to the player's client and return the answer. Until then the
// default sink stores requests in a per-slot inbox and answers queries and
// menus with the content's default (the same answer vanilla gives today when
// u is not the avatar), so the world never blocks on a remote player.
//
// Requests for the host, and every request while no remote player is
// registered, are not routed: the caller runs the vanilla code path.

#include <string>
#include <vector>

#include "enums.h"

class Character;
class uilist;

namespace coop_ui
{

enum class request_kind {
    message,
    query_yn,
    menu,
};

struct menu_option {
    int value = 0;          // uilist entry return value
    bool enabled = true;
    std::string text;
};

struct ui_request {
    request_kind kind = request_kind::message;
    int slot = 0;                      // target player's slot (2..4)
    std::string text;                  // message, question or menu title
    game_message_type msg_type = m_neutral;
    bool popup = false;                // message wanted as a popup
    bool default_answer = false;       // query_yn: answer used when unanswered
    bool allow_cancel = false;         // menu
    std::vector<menu_option> options;  // menu
};

// Receives requests for remote players. Answers are returned synchronously;
// a networked sink may answer later by returning the default now and applying
// the real answer through an intent (not part of P1-3).
class ui_sink
{
    public:
        virtual ~ui_sink() = default;
        virtual void message( const ui_request &req ) = 0;
        virtual bool query_yn( const ui_request &req ) = 0;
        // Returns the chosen option's value, or -1 for cancel.
        virtual int menu( const ui_request &req ) = 0;
};

// Replaces the active sink (nullptr restores the default inbox sink). The
// caller keeps ownership.
void set_sink( ui_sink *sink );

// Default sink: requests received per slot, oldest first.
const std::vector<ui_request> &inbox( int slot );
void clear_inboxes();

// True when `target` is a registered remote player, i.e. when the routing
// functions below take over from the vanilla UI.
bool is_routed( const Character &target );

// Routing entry points used by the engine hooks. Each returns true when the
// request was routed (the caller must then skip its vanilla UI), false for
// the host or in single-player.
bool route_message( const Character &target, const std::string &text,
                    game_message_type type, bool popup );
bool route_query_yn( const Character &target, const std::string &question, bool default_answer,
                     bool &answer );
// Routes a menu. On success `choice` is the chosen option's value, or -1 for
// cancel; a value that is not an enabled option counts as cancel.
bool route_menu( const Character &target, const std::string &title, bool allow_cancel,
                 const std::vector<menu_option> &options, int &choice );
// uilist adapter (uilist cannot be built in test mode): on success sets
// `menu.ret` as uilist::query() would (the entry's value, or UILIST_CANCEL).
bool route_menu( const Character &target, uilist &menu );

} // namespace coop_ui

#endif // CATA_SRC_COOP_UI_H
