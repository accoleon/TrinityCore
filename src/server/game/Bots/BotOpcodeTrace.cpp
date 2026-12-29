/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/// Per-session opcode trace: one line per client-session packet on the
/// logger `network.opcode.trace`, parsed by `tools/observe/observe <target> opcodes`
/// (`_OPCODE_LINE_RE`) and switched by `./stack.sh opcode-trace <slice> on|off`.
///
/// Line contract (the appender writes no prefix, so the timestamp is part of the message):
///   <UTC timestamp> C->S [CMSG_CHAT_ADDON_MESSAGE 0x2D0025 (2949157)] size=57 account=3 char=Testone
///
/// Off by default: with no `Logger.network.opcode.trace` line the logger falls through to
/// root (Error), so ShouldLog(TRACE) is false and each hook returns at its first statement.
///
/// Cost: registering any ServerScript makes ScriptMgr::OnPacketSend/OnPacketReceive copy
/// the WorldPacket once per packet (ScriptMgr.cpp), whether or not the trace is on. That
/// copy is paid only for human sessions: bot sessions return in WorldSession::SendPacket
/// (`_isBotSession`) before sScriptMgr->OnPacketSend, and the bot framework never calls
/// WorldSession::QueuePacket, so no bot packet reaches OnPacketReceive either.
///
/// Known gap: OnPacketReceive fires only for packets dispatched in WorldSession::Update.
/// Opcodes consumed at socket level in WorldSocket::ReadDataHandler (AUTH_SESSION,
/// AUTH_CONTINUED_SESSION, KEEP_ALIVE, PING, ENABLE_NAGLE, ...) are not traced.
///
/// Client login state: independently of the trace, each packet by which a client session
/// reports its login state writes one INFO line on the logger `server.client`, which follows
/// the client's progress from the server's log. `showing` is 1 when the loading screen opens
/// and 0 when it closes, `map` is the MapID the client sends with it:
///   CLIENT account=1 char=- at=<UTC timestamp> character-list
///   CLIENT account=1 char=- at=<UTC timestamp> player-login
///   CLIENT account=1 char=Testone at=<UTC timestamp> loading-screen showing=0 map=0

#include "ScriptMgr.h"
#include "CharacterPackets.h"
#include "Log.h"
#include "Opcodes.h"
#include "Player.h"
#include "StringFormat.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <chrono>
#include <ctime>

namespace
{
    constexpr char const* OpcodeTraceLogger = "network.opcode.trace";
    constexpr char const* ClientStateLogger = "server.client";

    std::string OpcodeTraceTimestamp()
    {
        using namespace std::chrono;
        system_clock::time_point const now = system_clock::now();
        std::time_t const secs = system_clock::to_time_t(now);
        long long const ms = duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000;
        std::tm tm{};
        gmtime_r(&secs, &tm);
        return Trinity::StringFormat("{:04}-{:02}-{:02}T{:02}:{:02}:{:02}.{:03}Z",
            tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec, ms);
    }

    std::string OpcodeTraceCharName(WorldSession const* session)
    {
        if (Player const* player = session->GetPlayer())
            return player->GetName();
        return "-";
    }
}

class bots_opcode_trace : public ServerScript
{
public:
    bots_opcode_trace() : ServerScript("bots_opcode_trace") { }

    void OnPacketSend(WorldSession* session, WorldPacket& packet) override
    {
        if (!sLog->ShouldLog(OpcodeTraceLogger, LOG_LEVEL_TRACE))
            return;

        if (!session)
            return;

        TC_LOG_TRACE("network.opcode.trace", "{} S->C {} size={} account={} char={}",
            OpcodeTraceTimestamp(), GetOpcodeNameForLogging(static_cast<OpcodeServer>(packet.GetOpcode())),
            packet.size(), session->GetAccountId(), OpcodeTraceCharName(session));
    }

    void OnPacketReceive(WorldSession* session, WorldPacket& packet) override
    {
        // ScriptMgr.h: the session may be null for auth packets.
        if (!session)
            return;

        switch (packet.GetOpcode())
        {
            case CMSG_ENUM_CHARACTERS:
                TC_LOG_INFO(ClientStateLogger, "CLIENT account={} char={} at={} character-list",
                    session->GetAccountId(), OpcodeTraceCharName(session), OpcodeTraceTimestamp());
                break;
            case CMSG_PLAYER_LOGIN:
                TC_LOG_INFO(ClientStateLogger, "CLIENT account={} char={} at={} player-login",
                    session->GetAccountId(), OpcodeTraceCharName(session), OpcodeTraceTimestamp());
                break;
            case CMSG_LOADING_SCREEN_NOTIFY:
            {
                // Read a copy: the handler reads this packet after the hook.
                WorldPackets::Character::LoadingScreenNotify notify{ WorldPacket(packet) };
                notify.Read();
                TC_LOG_INFO(ClientStateLogger, "CLIENT account={} char={} at={} loading-screen showing={} map={}",
                    session->GetAccountId(), OpcodeTraceCharName(session), OpcodeTraceTimestamp(),
                    notify.Showing ? 1 : 0, notify.MapID);
                break;
            }
            default:
                break;
        }

        if (!sLog->ShouldLog(OpcodeTraceLogger, LOG_LEVEL_TRACE))
            return;

        TC_LOG_TRACE("network.opcode.trace", "{} C->S {} size={} account={} char={}",
            OpcodeTraceTimestamp(), GetOpcodeNameForLogging(static_cast<OpcodeClient>(packet.GetOpcode())),
            packet.size(), session->GetAccountId(), OpcodeTraceCharName(session));
    }
};

void AddSC_bots_opcode_trace()
{
    new bots_opcode_trace();
}
