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

// The generated rows of `bot_boss_event_cast` against the boss scripts they are read from. A raid cooldown and the members' own
// defensives are planned for a boss's cast only through its row.

#include "tc_catch2.h"
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>

namespace
{
    namespace fs = std::filesystem;

    fs::path const Root = fs::path(BOT_ROTATIONS_DIR) / ".." / ".." / "..";

    std::string Slurp(fs::path const& path)
    {
        std::ifstream in(path);
        std::stringstream ss;
        ss << in.rdbuf();
        return ss.str();
    }
}

TEST_CASE("Boss event casts: The Hoardmonger's bellows and Frozen Tempest have their rows", "[botbossevents]")
{
    std::string const rows = Slurp(Root / "sql/updates/characters/master/2026_11_14_02_characters_bot_boss_event_cast.sql");
    REQUIRE(!rows.empty());
    CHECK(rows.find("('boss_the_hoardmonger',2,1234681,") != std::string::npos);
    CHECK(rows.find("('boss_the_hoardmonger',2,1235125,") != std::string::npos);
    CHECK(rows.find("('boss_sentinel_of_winter',4,1235656,") != std::string::npos);
}

TEST_CASE("Boss event casts: no script reads its event id in a form the generator skips", "[botbossevents]")
{
    std::regex const skipped(R"((while|if)\s*\(\s*(uint32\s+const|const\s+uint32|auto)\s+\w+\s*=\s*events\s*\.\s*ExecuteEvent)");
    std::string found;
    for (fs::directory_entry const& entry : fs::recursive_directory_iterator(Root / "src/server/scripts"))
        if (entry.path().extension() == ".cpp")
        {
            std::ifstream in(entry.path());
            for (std::string line; std::getline(in, line);)
                if (line.find("ExecuteEvent") != std::string::npos && std::regex_search(line, skipped))
                    found += entry.path().filename().string() + "\n";
        }
    CHECK(found == "");
}
