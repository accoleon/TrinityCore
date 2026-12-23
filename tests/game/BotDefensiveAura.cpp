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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "tc_catch2.h"

#include "BotDefensiveAura.h"
#include <filesystem>
#include <fstream>
#include <string>

TEST_CASE("The aura a defensive leaves is another spell where a script applies it", "[BotDefensiveAura]")
{
    CHECK(BotDefensiveAura::Of(115203) == 120954);
    CHECK(BotDefensiveAura::Of(61336) == 50322);
    CHECK(BotDefensiveAura::Of(97462) == 97463);
    CHECK(BotDefensiveAura::Of(871) == 871);
}

TEST_CASE("No rotation row reads the aura of a spell that has none", "[BotDefensiveAura]")
{
    uint32 files = 0;
    for (auto const& entry : std::filesystem::recursive_directory_iterator(BOT_ROTATIONS_DIR))
    {
        if (entry.path().extension() != ".dsl")
            continue;
        ++files;
        std::ifstream in(entry.path());
        std::string line;
        while (std::getline(in, line))
        {
            if (line.starts_with("#"))
                continue;
            INFO(entry.path().string() << ": " << line);
            for (char const* spell : { "has_aura(115203)", "has_aura(97462)", "defend_deadly.dsl 115203",
                "defend_periodic.dsl 115203" })
                CHECK(line.find(spell) == std::string::npos);
        }
    }
    CHECK(files > 50);
}

TEST_CASE("What an ordered cooldown lands is its own aura or heal, or the aura its script applies", "[BotDefensiveAura]")
{
    // Rallying Cry's aura and Lay on Hands' heal; another spell of the same bot is no outcome of the order.
    CHECK(BotDefensiveAura::Answers(97462, 97463));
    CHECK(BotDefensiveAura::Answers(97462, 97462));
    CHECK(BotDefensiveAura::Answers(633, 633));
    CHECK_FALSE(BotDefensiveAura::Answers(633, 25771));
    CHECK_FALSE(BotDefensiveAura::Answers(0, 0));
}
