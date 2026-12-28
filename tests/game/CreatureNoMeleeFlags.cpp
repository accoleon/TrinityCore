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

// The static flags the Den of Nalorakk migrations give its creatures that never swing. A creature with
// CREATURE_STATIC_FLAG_NO_MELEE_FLEE that is no summon runs from its victim (Creature::StartDefaultCombatMovement), so a pack
// that is drawn leaves it behind; a spawned one takes CREATURE_STATIC_FLAG_4_NO_MELEE_APPROACH and chases.

#include "tc_catch2.h"
#include "CreatureData.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#ifndef BOT_ROTATIONS_DIR
#error "BOT_ROTATIONS_DIR must name contrib/bots/rotations"
#endif

namespace
{
    struct Flags
    {
        uint32 One = 0, Four = 0;
    };

    struct Den
    {
        std::map<uint32, Flags> Of;     // per entry, after every file in name order
        std::set<uint32> Spawned;       // the entries the files spawn
    };

    Den ReadDen()
    {
        namespace fs = std::filesystem;
        fs::path const dir = fs::path(BOT_ROTATIONS_DIR) / "../../../sql/updates/world/bots";
        std::vector<fs::path> files;
        for (fs::directory_entry const& file : fs::directory_iterator(dir))
            if (file.path().filename().string().find("den_of_nalorakk") != std::string::npos)
                files.push_back(file.path());
        std::sort(files.begin(), files.end());

        std::regex const update(R"(UPDATE `creature_template_difficulty` SET ([^;]*StaticFlags[^;]*) WHERE `Entry` ?= ?(\d+))");
        std::regex const flag(R"(`StaticFlags([14])` ?= ?(\d+))");
        std::regex const insert(R"(INSERT INTO `(creature_template_difficulty|creature)` \(([^)]*)\) VALUES([^;]*);)");
        std::regex const row(R"(\(([^()]*)\))");
        // The words of a list of columns or values, without quotes and blanks.
        auto const words = [](std::string const& list)
        {
            std::vector<std::string> out;
            std::stringstream in(list);
            for (std::string word; std::getline(in, word, ',');)
            {
                std::erase_if(word, [](char c) { return c == ' ' || c == '`' || c == '\n'; });
                out.push_back(word);
            }
            return out;
        };
        Den den;
        for (fs::path const& file : files)
        {
            std::ifstream in(file);
            std::stringstream text;
            for (std::string line; std::getline(in, line);)
                if (!line.starts_with("--"))
                    text << line << '\n';
            std::string const sql = text.str();
            for (std::sregex_iterator it(sql.begin(), sql.end(), update), end; it != end; ++it)
            {
                std::string const sets = (*it)[1];
                Flags& flags = den.Of[uint32(std::stoul((*it)[2]))];
                for (std::sregex_iterator bit(sets.begin(), sets.end(), flag); bit != end; ++bit)
                    ((*bit)[1] == "1" ? flags.One : flags.Four) = uint32(std::stoul((*bit)[2]));
            }
            for (std::sregex_iterator it(sql.begin(), sql.end(), insert), end; it != end; ++it)
            {
                std::vector<std::string> const columns = words((*it)[2]);
                auto const at = [&](char const* name) { return std::size_t(std::find(columns.begin(), columns.end(), name) - columns.begin()); };
                bool const spawns = (*it)[1] == "creature";
                std::size_t const entry = at(spawns ? "id" : "Entry"), one = at("StaticFlags1"), four = at("StaticFlags4"), map = at("map");
                std::string const rows = (*it)[3];
                for (std::sregex_iterator r(rows.begin(), rows.end(), row); r != end; ++r)
                {
                    std::vector<std::string> const values = words((*r)[1]);
                    if (entry >= values.size())
                        continue;
                    uint32 const of = uint32(std::stoul(values[entry]));
                    if (spawns)
                    {
                        if (map < values.size() && values[map] == "2825")
                            den.Spawned.insert(of);
                        continue;
                    }
                    if (one < values.size())
                        den.Of[of].One = uint32(std::stoul(values[one]));
                    if (four < values.size())
                        den.Of[of].Four = uint32(std::stoul(values[four]));
                }
            }
        }
        return den;
    }
}

TEST_CASE("Den of Nalorakk: a spawned creature that never swings follows its victim", "[CreatureNoMeleeFlags]")
{
    constexpr uint32 BONDED_BEASTTAMER = 245145, MAGMA_TOTEM = 248666, FRACTURED_SHIVERCORE = 244759;
    Den const den = ReadDen();
    REQUIRE(den.Of.count(BONDED_BEASTTAMER));
    REQUIRE(den.Spawned.count(BONDED_BEASTTAMER));

    Flags const beasttamer = den.Of.at(BONDED_BEASTTAMER);
    CHECK((beasttamer.Four & CREATURE_STATIC_FLAG_4_NO_MELEE_APPROACH) != 0);
    CHECK((beasttamer.One & CREATURE_STATIC_FLAG_NO_MELEE_FLEE) == 0);

    // Summons chase with either flag.
    for (uint32 const summon : { MAGMA_TOTEM, FRACTURED_SHIVERCORE })
    {
        REQUIRE(den.Of.count(summon));
        Flags const flags = den.Of.at(summon);
        CHECK(((flags.One & CREATURE_STATIC_FLAG_NO_MELEE_FLEE) || (flags.Four & CREATURE_STATIC_FLAG_4_NO_MELEE_APPROACH)));
    }

    for (auto const& [entry, flags] : den.Of)
        if (den.Spawned.count(entry))
        {
            INFO("creature " << entry);
            CHECK((flags.One & CREATURE_STATIC_FLAG_NO_MELEE_FLEE) == 0);
        }
}
