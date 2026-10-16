#ifndef TRINITYCORE_BOT_WTH_H
#define TRINITYCORE_BOT_WTH_H

#include "Define.h"
#include <string>
#include <string_view>

class Player;
class WorldSession;

// GM-console -> client addon-message RPC bridge (roadmap item 560). `.wth get|eval` whispers
// a WTHQ addon message to the target's own client; the WowTestHarness addon answers with
// chunked WTHR addon messages that are reassembled here and logged as one `WTH reply` line.
namespace BotWth
{
    constexpr char const* REQUEST_PREFIX = "WTHQ";
    constexpr char const* SECURE_PREFIX = "WTHS";
    constexpr char const* REPLY_PREFIX = "WTHR";

    // Sends the request; returns the id, or 0 and fills `error`.
    uint32 SendRequest(Player* target, std::string_view verb, std::string_view payload, std::string& error, char const* prefix = REQUEST_PREFIX);

    // Called from WorldSession::HandleChatAddonMessage. `text` is `<id>\t<seq>/<total>\t<chunk>`.
    void HandleReply(WorldSession* session, std::string_view text);

    // A client sent a WTHQ message itself: forged, dropped.
    void HandleForgedRequest(WorldSession* session, std::string_view prefix, std::string_view text);
}

#endif
