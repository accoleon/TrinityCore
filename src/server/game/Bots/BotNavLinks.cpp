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

#include "BotNavLinks.h"
#include "BotEventLog.h"
#include "DatabaseEnv.h"
#include <map>
#include <mutex>
#include <shared_mutex>

namespace
{
    std::shared_mutex LinksLock;
    std::map<uint32, std::shared_ptr<BotNavLinks::Links const>> LinksByMap;   // guarded by LinksLock
}

void BotNavLinks::Load(bool reload)
{
    // Built fresh and swapped in: no reader sees a half-read table.
    std::map<uint32, std::vector<Link>> fresh;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_NAV_LINKS);
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* const fields = result->Fetch();

            Link link;
            link.Id = fields[0].GetUInt32();
            link.MapId = fields[1].GetUInt32();
            link.Ax = fields[2].GetFloat();
            link.Ay = fields[3].GetFloat();
            link.Az = fields[4].GetFloat();
            link.Bx = fields[5].GetFloat();
            link.By = fields[6].GetFloat();
            link.Bz = fields[7].GetFloat();
            link.Radius = fields[8].GetFloat();
            link.Bidirectional = fields[9].GetUInt8() != 0;
            link.Kind = fields[10].IsNull() ? std::string() : fields[10].GetString();
            // Kind `use` names the object to use (gameobject | creature) and, optionally, its gossip option.
            if (!fields[11].IsNull() && !fields[12].IsNull())
            {
                std::string const useType = fields[11].GetString();
                link.UseType = useType == "gameobject" ? 1 : useType == "creature" ? 2 : 0;
                link.UseEntry = fields[12].GetUInt32();
                link.HasGossip = !fields[13].IsNull() && !fields[14].IsNull();
                link.GossipMenu = fields[13].IsNull() ? 0 : fields[13].GetUInt32();
                link.GossipOption = fields[14].IsNull() ? 0 : fields[14].GetUInt32();
            }
            if (link.Kind == "use" && !link.UseType)
                continue;       // a use link that names nothing to use cannot be crossed

            // Map 0 (Eastern Kingdoms) is a map like any other; only a mouth without a radius is skipped.
            if (link.Radius <= 0.0f)
                continue;

            fresh[link.MapId].push_back(std::move(link));
        } while (result->NextRow());
    }

    uint32 count = 0;
    for (std::pair<uint32 const, std::vector<Link>> const& map : fresh)
        count += uint32(map.second.size());

    std::map<uint32, std::shared_ptr<Links const>> table;
    for (auto& [mapId, links] : fresh)
        table.emplace(mapId, std::make_shared<Links const>(std::move(links)));
    std::size_t const maps = table.size();
    {
        std::unique_lock<std::shared_mutex> guard(LinksLock);
        LinksByMap.swap(table);
    }

    {
        BotEvent ev("Debug", "startup", "navlinks");
        ev.Str("phase", reload ? "reload" : "startup").UInt("links", count).UInt("maps", maps);
        ev.By(reload ? "gm" : "framework");
        ev.Emit();
    }
}

std::shared_ptr<BotNavLinks::Links const> BotNavLinks::Of(uint32 mapId)
{
    static std::shared_ptr<Links const> const none = std::make_shared<Links const>();
    std::shared_lock<std::shared_mutex> guard(LinksLock);
    auto const it = LinksByMap.find(mapId);
    return it == LinksByMap.end() ? none : it->second;
}

BotNavLinks::Links BotNavLinks::Copy(uint32 mapId)
{
    return *Of(mapId);
}

std::vector<uint32> BotNavLinks::Maps()
{
    std::shared_lock<std::shared_mutex> guard(LinksLock);
    std::vector<uint32> maps;
    maps.reserve(LinksByMap.size());
    for (auto const& [mapId, links] : LinksByMap)
        maps.push_back(mapId);
    return maps;
}
