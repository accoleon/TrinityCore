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

#include "tc_catch2.h"
#include "BotConfig.h"
#include "ClientlessReceiver.h"
#include "Config.h"
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace
{
    bool LoadWith(std::string const& value)
    {
        std::filesystem::path const path = std::filesystem::temp_directory_path() / "clientless-receiver-test.conf";
        {
            std::ofstream out(path);
            out << "[worldserver]\n";
            out << "Bot.Enabled = 1\n"; // a section with no key does not load
            if (!value.empty())
                out << "Bot.ClientlessReceivers = " << value << "\n";
        }
        std::string err;
        if (!sConfigMgr->LoadInitial(path.string(), std::vector<std::string>(), err))
            return false;
        BotConfig::Load();
        return true;
    }
}

TEST_CASE("A receiver is clientless only for a socket-less bot session with the key on", "[ClientlessReceiver]")
{
    // The drop condition is WorldSession::SendPacket's: a bot session with no realm socket.
    STATIC_CHECK(ClientlessReceiver::DropsPackets(true, false));
    STATIC_CHECK_FALSE(ClientlessReceiver::DropsPackets(true, true));   // a self-bot keeps its client's socket
    STATIC_CHECK_FALSE(ClientlessReceiver::DropsPackets(false, true));  // a client's session
    STATIC_CHECK_FALSE(ClientlessReceiver::DropsPackets(false, false)); // a client whose socket closed, logging out

    for (bool isBot : { false, true })
        for (bool hasSocket : { false, true })
        {
            CHECK_FALSE(ClientlessReceiver::Skips(false, isBot, hasSocket));
            CHECK(ClientlessReceiver::Skips(true, isBot, hasSocket) == (isBot && !hasSocket));
        }
}

TEST_CASE("A map broadcast is skipped only when the key is on and no player of the map has a client", "[ClientlessReceiver]")
{
    STATIC_CHECK(ClientlessReceiver::MapNeedsBroadcast(false, false));
    STATIC_CHECK(ClientlessReceiver::MapNeedsBroadcast(false, true));
    STATIC_CHECK(ClientlessReceiver::MapNeedsBroadcast(true, true));
    STATIC_CHECK_FALSE(ClientlessReceiver::MapNeedsBroadcast(true, false));
}

TEST_CASE("Bot.ClientlessReceivers defaults off and follows every config load", "[ClientlessReceiver]")
{
    REQUIRE(LoadWith(""));
    CHECK_FALSE(sBotConfig->ClientlessReceivers);
    CHECK_FALSE(ClientlessReceiver::IsEnabled());

    REQUIRE(LoadWith("1"));
    CHECK(sBotConfig->ClientlessReceivers);
    CHECK(ClientlessReceiver::IsEnabled());
    CHECK(ClientlessReceiver::Skips(ClientlessReceiver::IsEnabled(), true, false));
    CHECK_FALSE(ClientlessReceiver::MapNeedsBroadcast(ClientlessReceiver::IsEnabled(), false));

    REQUIRE(LoadWith("0"));
    CHECK_FALSE(sBotConfig->ClientlessReceivers);
    CHECK_FALSE(ClientlessReceiver::IsEnabled());
    CHECK_FALSE(ClientlessReceiver::Skips(ClientlessReceiver::IsEnabled(), true, false));
}
