#include "BotWth.h"
#include "Chat.h"
#include "ChatPackets.h"
#include "Log.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "StringConvert.h"
#include "WorldSession.h"
#include <cctype>
#include <chrono>
#include <map>
#include <set>
#include <vector>

namespace BotWth
{
namespace
{
    constexpr size_t MAX_CHUNKS = 64;
    constexpr std::chrono::seconds REPLY_TTL(30);

    struct Pending
    {
        std::chrono::steady_clock::time_point Started;
        uint32 Total = 0;
        uint32 Got = 0;
        std::map<uint32, std::string> Chunks;
    };

    uint32 _nextId = 0;
    std::map<std::pair<uint64, uint32>, Pending> _pending;

    // (guid, id) -> issue time: only a reply for a request this server issued to that player is accepted
    std::map<std::pair<uint64, uint32>, std::chrono::steady_clock::time_point> _issued;
    std::set<std::pair<uint64, uint32>> _warnedUnissued;
    // (guid, id) -> completion time: the client's secure carrier is loaded in two Lua states, so each
    // reply arrives twice; a repeat of a just-completed id is dropped silently
    std::map<std::pair<uint64, uint32>, std::chrono::steady_clock::time_point> _completed;
    constexpr std::chrono::seconds COMPLETED_TTL{30};

    void Prune()
    {
        auto const now = std::chrono::steady_clock::now();
        for (auto it = _issued.begin(); it != _issued.end();)
        {
            if (now - it->second > REPLY_TTL)
                it = _issued.erase(it);
            else
                ++it;
        }
        for (auto it = _completed.begin(); it != _completed.end();)
        {
            if (now - it->second > COMPLETED_TTL)
                it = _completed.erase(it);
            else
                ++it;
        }
        for (auto it = _pending.begin(); it != _pending.end();)
        {
            if (now - it->second.Started > REPLY_TTL)
            {
                TC_LOG_WARN("server.wth", "WTH reply req={} expired with {}/{} chunks", it->first.second, it->second.Got, it->second.Total);
                it = _pending.erase(it);
            }
            else
                ++it;
        }
    }

    constexpr std::string_view BLOCKED_WORDS[] = { "runscript", "slashcmdlist", "loadstring", "devtools_dumpcommand" };

    // case-insensitive: the client drops an addon message holding any blocked word
    std::string_view FindBlockedWord(std::string_view text, size_t& pos)
    {
        std::string lower(text);
        for (char& c : lower)
            c = char(std::tolower(static_cast<unsigned char>(c)));
        size_t best = std::string::npos;
        std::string_view word;
        for (std::string_view w : BLOCKED_WORDS)
        {
            size_t const at = lower.find(w);
            if (at < best)
            {
                best = at;
                word = w;
            }
        }
        pos = best;
        return best == std::string::npos ? std::string_view() : word;
    }

    // '%' and '&' and the first letter of every blocked word become %XX
    std::string EncodePayload(std::string_view payload)
    {
        std::string lower(payload);
        for (char& c : lower)
            c = char(std::tolower(static_cast<unsigned char>(c)));
        std::vector<bool> first(payload.size(), false);
        for (std::string_view w : BLOCKED_WORDS)
            for (size_t at = lower.find(w); at != std::string::npos; at = lower.find(w, at + 1))
                first[at] = true;
        std::string out;
        for (size_t i = 0; i < payload.size(); ++i)
        {
            char const c = payload[i];
            if (c == '%' || c == '&' || first[i])
                out += Trinity::StringFormat("%{:02X}", uint32(static_cast<unsigned char>(c)));
            else
                out += c;
        }
        return out;
    }

    std::string Printable(std::string_view s)
    {
        std::string out(s.substr(0, 80));
        for (char& c : out)
            if (c == '\t' || c == '\n' || c == '\r')
                c = ' ';
        return out;
    }
}

uint32 SendRequest(Player* target, std::string_view verb, std::string_view payload, std::string& error, char const* prefix)
{
    if (!target->GetSession()->IsAddonRegistered(prefix))
    {
        error = std::string_view(prefix) == SECURE_PREFIX
            ? "secure carrier not loaded - launch --mods Interface"
            : "target's client has not registered the WTHQ addon prefix (WowTestHarness RPC module not loaded)";
        return 0;
    }

    uint32 const id = _nextId + 1;
    std::string text = std::to_string(id) + '\t' + std::string(verb) + '\t' + std::string(payload);
    size_t blockedAt = 0;
    std::string_view const blocked = FindBlockedWord(text, blockedAt);
    if (!blocked.empty())
    {
        if (std::string_view(prefix) == SECURE_PREFIX)
        {
            error = Trinity::StringFormat("the client drops a message holding '{}'; a secure request cannot be encoded", blocked);
            return 0;
        }
        std::string const encVerb = std::string(verb);
        std::string_view const verbBlocked = FindBlockedWord(encVerb, blockedAt);
        if (!verbBlocked.empty())
        {
            error = Trinity::StringFormat("the verb holds the client-blocked word '{}'", verbBlocked);
            return 0;
        }
        text = std::to_string(id) + "\t%" + encVerb + '\t' + EncodePayload(payload);
        if (text.size() > 255)
        {
            error = Trinity::StringFormat("request text is {} bytes after percent-encoding the client-blocked word '{}', the chat limit is 255", text.size(), blocked);
            return 0;
        }
    }
    else if (text.size() > 255)
    {
        error = Trinity::StringFormat("request text is {} bytes, the chat limit is 255", text.size());
        return 0;
    }
    _nextId = id;

    Prune();
    _issued[{ target->GetGUID().GetCounter(), id }] = std::chrono::steady_clock::now();

    WorldPackets::Chat::Chat packet;
    packet.Initialize(CHAT_MSG_WHISPER, LANG_ADDON, target, target, text, 0, "", DEFAULT_LOCALE, prefix);
    target->SendDirectMessage(packet.Write());
    return id;
}

void HandleReply(WorldSession* session, std::string_view text)
{
    Player* player = session->GetPlayer();
    std::string const name = player ? player->GetName() : std::string("?");
    uint64 const guid = player ? player->GetGUID().GetCounter() : 0;

    Prune();

    size_t const t1 = text.find('\t');
    size_t const t2 = t1 == std::string_view::npos ? t1 : text.find('\t', t1 + 1);
    if (t2 == std::string_view::npos)
    {
        TC_LOG_WARN("server.wth", "WTH malformed reply from {}: '{}'", name, Printable(text));
        return;
    }
    std::string_view const idStr = text.substr(0, t1);
    std::string_view const seqStr = text.substr(t1 + 1, t2 - t1 - 1);
    std::string_view const chunk = text.substr(t2 + 1);
    size_t const slash = seqStr.find('/');
    Optional<uint32> id = Trinity::StringTo<uint32>(idStr);
    Optional<uint32> seq, total;
    if (slash != std::string_view::npos)
    {
        seq = Trinity::StringTo<uint32>(seqStr.substr(0, slash));
        total = Trinity::StringTo<uint32>(seqStr.substr(slash + 1));
    }
    if (!id || !seq || !total || *seq < 1 || *seq > *total || *total > MAX_CHUNKS)
    {
        TC_LOG_WARN("server.wth", "WTH malformed reply from {}: '{}'", name, Printable(text));
        return;
    }

    auto key = std::make_pair(guid, *id);
    if (_issued.find(key) == _issued.end())
    {
        if (_completed.count(key))
        {
            TC_LOG_DEBUG("server.wth", "WTH duplicate reply req={} from {} ignored (already completed)", *id, name);
            return;
        }
        if (_warnedUnissued.size() > 256)
            _warnedUnissued.clear();
        if (_warnedUnissued.insert(key).second)
            TC_LOG_WARN("server.wth", "WTH dropped reply req={} from {}: id was not issued to this player (or expired)", *id, name);
        return;
    }
    Pending& p = _pending[key];
    if (p.Chunks.empty())
    {
        p.Started = std::chrono::steady_clock::now();
        p.Total = *total;
    }
    else if (p.Total != *total)
    {
        TC_LOG_WARN("server.wth", "WTH reply req={} chunk total changed {} -> {}, dropped", *id, p.Total, *total);
        _pending.erase(key);
        return;
    }
    if (p.Chunks.emplace(*seq, std::string(chunk)).second)
        ++p.Got;
    if (p.Got < p.Total)
        return;

    std::string body;
    for (auto const& [s, c] : p.Chunks)
        body += c;
    uint32 const chunks = p.Total;
    _pending.erase(key);
    _issued.erase(key);
    _completed[key] = std::chrono::steady_clock::now();

    // body = '0'|'1' (the addon's ok flag) followed by the compact JSON
    if (body.empty() || (body[0] != '0' && body[0] != '1'))
    {
        TC_LOG_WARN("server.wth", "WTH reply req={} has no ok flag: '{}'", *id, Printable(body));
        return;
    }
    TC_LOG_INFO("server.wth", "WTH reply req={} player={} ok={} json={}", *id, name, body[0], std::string_view(body).substr(1));
    TC_LOG_DEBUG("server.wth", "WTH reply req={} reassembled from {} chunks", *id, chunks);
}

void HandleForgedRequest(WorldSession* session, std::string_view prefix, std::string_view text)
{
    TC_LOG_WARN("server.wth", "WTH dropped client-originated {} addon message from account {}: '{}'", prefix, session->GetAccountId(), Printable(text));
}
}
