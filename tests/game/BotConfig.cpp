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
#include "Config.h"
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace
{
    /// The map as a one-section worldserver config file; its path.
    std::string WriteBotConfig(std::map<std::string, std::string> const& map)
    {
        std::filesystem::path const path = std::filesystem::temp_directory_path() / "botconfig-test.conf";
        std::ofstream out(path);
        out << "[worldserver]\n";
        for (auto const& [key, value] : map)
            out << key << " = " << value << "\n";
        return path.string();
    }
}

TEST_CASE("BotConfig reads typed values, keeps defaults and parses lists once", "[BotConfig]")
{
    std::map<std::string, std::string> config;
    config["Bot.Questing.Enabled"] = "0";
    config["Bot.AutoLogin.Max"] = "250";
    config["Bot.AutoLogin.Races"] = "\"1 1, 4 0 x 300\"";
    config["Bot.AutoLogin.Classes"] = "\"1 2,3 6 0 256\"";
    config["Bot.Assist.Leash"] = "55.5";
    config["Bot.Assist.Marks.Melee"] = "8 7, 3x6";
    config["Bot.Dungeon.DungeonId"] = "\"2362 2361,2362 0 1193\"";
    config["Bot.Assist.OpenWorld"] = "1";

    std::string err;
    REQUIRE(sConfigMgr->LoadInitial(WriteBotConfig(config), std::vector<std::string>(), err));
    BotConfig::Load();
    BotConfig const* first = sBotConfig;
    REQUIRE(first);

    CHECK(first->Questing.Enabled == false);
    CHECK(first->AutoLogin.Max == 250);
    CHECK(first->AutoLogin.RaceIds == std::vector<uint8>{ 1, 1, 4 });
    CHECK(first->AutoLogin.ClassIds == std::vector<uint8>{ 1, 2, 3, 6 });
    CHECK(first->Assist.Leash == Catch::Approx(55.5f));
    CHECK(first->Assist.OpenWorld.Enabled == true);
    CHECK(first->Assist.OpenWorld.Questing == false);

    // Keys the file lacks take the call sites' defaults.
    CHECK(first->Dungeon.PullRange == Catch::Approx(60.0f));
    CHECK(first->Questing.MaxTargetLevelDelta == 3);
    CHECK(first->Raid.DungeonId == "3316");
    CHECK(first->Raid.DungeonIds == std::vector<uint32>{ 3316 });
    CHECK(first->Assist.Marks.TankIcons == std::vector<uint8>{ 7 });

    // Every digit 0-7 in order; the distinct non-zero ids of a comma/space list.
    CHECK(first->Assist.Marks.MeleeIcons == std::vector<uint8>{ 7, 3, 6 });
    CHECK(first->Dungeon.DungeonIds == std::vector<uint32>{ 2362, 2361, 1193 });

    SECTION("a reload publishes a new snapshot and leaves the old one readable")
    {
        config["Bot.Questing.Enabled"] = "1";
        REQUIRE(sConfigMgr->LoadInitial(WriteBotConfig(config), std::vector<std::string>(), err));
        BotConfig::Load();
        CHECK(sBotConfig != first);
        CHECK(sBotConfig->Questing.Enabled == true);
        CHECK(first->Questing.Enabled == false);
    }
}
