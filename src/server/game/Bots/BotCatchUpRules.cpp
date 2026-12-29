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

#include "BotCatchUpRules.h"
#include "Optional.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"

namespace BotCatchUpRules
{
    std::string Write(Kept const& kept)
    {
        if (kept.ReturnOrder == Kept::NO_RETURN && kept.Tried.empty())
            return "";
        auto const list = [](std::set<uint32> const& quests)
        {
            std::string out;
            for (uint32 quest : quests)
                out += (out.empty() ? "" : ",") + std::to_string(quest);
            return out;
        };
        return Trinity::StringFormat("{};{};{};{}", kept.Build,
            kept.ReturnOrder == Kept::NO_RETURN ? std::string("-") : std::to_string(kept.ReturnOrder), list(kept.Working), list(kept.Tried));
    }

    Kept Read(std::string_view text, std::string_view build)
    {
        Kept kept;
        kept.Build = build;
        std::vector<std::string_view> const parts = Trinity::Tokenize(text, ';', true);
        if (parts.size() != 4)
            return kept;
        kept.ReturnOrder = Trinity::StringTo<uint32>(parts[1]).value_or(Kept::NO_RETURN);
        if (parts[0] != build)
            return kept;
        auto const read = [](std::string_view list, std::set<uint32>& quests)
        {
            for (std::string_view item : Trinity::Tokenize(list, ',', false))
                if (Optional<uint32> quest = Trinity::StringTo<uint32>(item))
                    quests.insert(*quest);
        };
        read(parts[2], kept.Working);
        read(parts[3], kept.Tried);
        return kept;
    }

    std::string BuildName(std::string_view revision, std::string_view applied)
    {
        uint64 hash = 14695981039346656037ull;      // FNV-1a
        for (std::string_view part : { revision, std::string_view("|"), applied })
            for (char c : part)
                hash = (hash ^ uint8(c)) * 1099511628211ull;
        return Trinity::StringFormat("{:016x}", hash);
    }
}
