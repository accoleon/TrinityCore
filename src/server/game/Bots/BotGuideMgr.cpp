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

#include "BotGuideMgr.h"
#include "CharacterDatabase.h"
#include "DB2Stores.h"
#include "GridDefines.h"
#include "Log.h"
#include "Map.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Util.h"
#include <cmath>
#include <cstdlib>

namespace
{
BotGuideAction ParseAction(std::string const& action)
{
    if (action == "goto")      return BotGuideAction::Goto;
    if (action == "accept")    return BotGuideAction::Accept;
    if (action == "turnin")    return BotGuideAction::TurnIn;
    if (action == "kill")      return BotGuideAction::Kill;
    if (action == "mob")       return BotGuideAction::Mob;
    if (action == "collect")   return BotGuideAction::Collect;
    if (action == "complete")  return BotGuideAction::Complete;
    if (action == "objective") return BotGuideAction::Objective;
    if (action == "target")    return BotGuideAction::Target;
    if (action == "talk")      return BotGuideAction::Talk;
    if (action == "use")       return BotGuideAction::Use;
    if (action == "cast")      return BotGuideAction::Cast;
    if (action == "zone")      return BotGuideAction::Zone;
    return BotGuideAction::Other;
}
}

BotGuideMgr* BotGuideMgr::instance()
{
    static BotGuideMgr instance;
    return &instance;
}

namespace
{
    // How far the `next` chain is followed when looking for a guide on the bot's
    // map. The chains are a handful of guides long; the bound only exists so a
    // cyclic chain (a bad import) cannot spin.
    constexpr uint32 MAX_CHAIN_WALK = 32;

    {
            return false;
            return false;
            return false;
            return false;
        return true;
    }
}

void BotGuideMgr::Load()
{
    if (_loaded)
        return;
    _loaded = true;

    // creature_queststarter is loaded into ObjectMgr as entry -> quest. Build
    // the reverse (quest -> entry) once so accept steps without an explicit NPC
    // id can find their giver.
    if (QuestRelations* relations = sObjectMgr->GetCreatureQuestRelationMapHACK())
        for (auto const& pair : *relations)
            _questStarters.emplace(pair.second, pair.first);

    // The same reverse for gameobject_queststarter. ObjectMgr keeps only the
    // entry -> quest direction for that table (the ender table has a reverse
    // bounds accessor, the starter one does not), so it is built here like the
    // creature map above.
    if (QuestRelations* relations = sObjectMgr->GetGOQuestRelationMapHACK())
        for (auto const& pair : *relations)
            _questGoStarters.emplace(pair.second, pair.first);

    // Zygor's guide chain (`next` in the RegisterGuide metadata). Loaded so a
    // finished route can advance to the next guide instead of idling.
    CharacterDatabasePreparedStatement* nextStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_NEXT);
    if (PreparedQueryResult nextResult = CharacterDatabase.Query(nextStmt))
    {
        do
        {
            Field* f = nextResult->Fetch();
            std::string const guide = f[1].GetString();
            std::string const next = f[2].GetString();
            if (!guide.empty() && !next.empty())
                _nextGuide[guide] = next;
        } while (nextResult->NextRow());
    }

    // The map of every guide, in one aggregate query over `bot_guide_step`. The
    // per-guide step load below also derives it (from the actual steps), but the
    // chain successors of a candidate are not loaded at selection time - and
    // knowing their map is exactly what lets a bot stay on its own continent
    // instead of chaining into a guide it cannot walk to.
    CharacterDatabasePreparedStatement* mapsStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_MAPS);
    if (PreparedQueryResult mapsResult = CharacterDatabase.Query(mapsStmt))
    {
        std::map<std::string, uint32> zoneMaps;                            // zone name -> map id
        std::map<std::string, std::map<uint32, uint32>> guides;            // guide -> map -> step count
        do
        {
            Field* f = mapsResult->Fetch();
            std::string const guide = f[0].GetString();
            std::string const zone = f[1].GetString();

            if (guide.empty() || zone.empty())
                continue;

            auto zoneItr = zoneMaps.find(zone);
            if (zoneItr == zoneMaps.end())
                zoneItr = zoneMaps.emplace(zone, FindZoneMapId(zone)).first;
                guides[guide][zoneItr->second] += uint32(f[2].GetUInt64());
        } while (mapsResult->NextRow());

        // Majority map per guide: a canonical guide carries a few capital-city
        // legs among hundreds of zone steps.
        for (auto const& [guide, mapCounts] : guides)
        {
            uint32 best = 0;
            uint32 bestCount = 0;
            for (auto const& [mapId, count] : mapCounts)
                if (count > bestCount)
                {
                    bestCount = count;
                    best = mapId;
                }

                _guideMaps[guide] = best;
        }

        TC_LOG_INFO("bots", "Bot guide maps: {} guide(s) resolved from {} zone(s)", _guideMaps.size(), zoneMaps.size());
    }

}

{
    CharacterDatabasePreparedStatement* stepStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_STEPS);
    stepStmt->setString(0, route.Source);
    stepStmt->setString(1, route.Key);

    if (PreparedQueryResult stepResult = CharacterDatabase.Query(stepStmt))
    {
        do
        {
            Field* f = stepResult->Fetch();

            BotGuideStep step;
            step.Order          = f[0].GetUInt32();
            step.Action         = ParseAction(f[1].GetString());
            step.QuestId        = f[2].IsNull() ? 0u : f[2].GetUInt32();
            step.ObjectiveIndex = f[3].IsNull() ? -1 : f[3].GetInt32();
            step.NpcId          = f[4].IsNull() ? 0u : f[4].GetUInt32();
            step.NpcName        = f[5].IsNull() ? std::string() : f[5].GetString();
            std::string frame   = f[6].IsNull() ? std::string() : f[6].GetString();
            std::string coord   = f[7].IsNull() ? std::string() : f[7].GetString();
            step.X              = f[8].IsNull() ? 0.0f : f[8].GetFloat();
            step.Y              = f[9].IsNull() ? 0.0f : f[9].GetFloat();
            step.ItemId         = f[10].IsNull() ? 0u : f[10].GetUInt32();
            step.NoWalk         = !f[11].IsNull() && f[11].GetUInt8() != 0;

            if (StringEqualI(frame, "zone"))
            {
                step.CoordFrame = BotGuideCoordFrame::Zone;
                step.ZoneName = coord;
            }
            else if (StringEqualI(frame, "uimap"))
            {
                step.CoordFrame = BotGuideCoordFrame::UiMap;
                step.UiMapId = uint32(strtoul(coord.c_str(), nullptr, 10));
            }

            route.Steps.push_back(std::move(step));
        } while (stepResult->NextRow());

        // The guide's map: the most frequent map among the steps' zone
        // coordinates. A canonical guide carries a few capital-city legs
        // (Stormwind / Orgrimmar) among hundreds of zone steps, so the majority
        // is what identifies the continent. The zone -> map lookup is cached per
        // distinct zone name, since a guide uses one or two.
        std::map<std::string, uint32> zoneMaps;
        std::map<uint32, uint32> mapCounts;
        for (BotGuideStep const& step : route.Steps)
        {
            if (step.CoordFrame != BotGuideCoordFrame::Zone || step.ZoneName.empty())
                continue;

            auto itr = zoneMaps.find(step.ZoneName);
            if (itr == zoneMaps.end())
                itr = zoneMaps.emplace(step.ZoneName, FindZoneMapId(step.ZoneName)).first;
                ++mapCounts[itr->second];
        }

        uint32 bestCount = 0;
        for (auto const& [mapId, count] : mapCounts)
            if (count > bestCount)
            {
                bestCount = count;
                route.MapId = mapId;
            }
    }
    else
    {
        TC_LOG_WARN("bots", "Bot guide '{}' ({}) has no steps in bot_guide_step",
            route.Key, route.Source);
    }
}

{
    if (key.empty())
        return nullptr;

    if (itr != _routeIndex.end())
        return &_routes[itr->second];

    BotGuideRoute route;
    route.Source = source;
    route.Key = key;

    if (route.Steps.empty())
        return nullptr;

    std::size_t const index = _routes.size();
    _routes.push_back(std::move(route));

    return &_routes[index];
}

{
    auto itr = _nextGuide.find(currentKey);
    if (itr == _nextGuide.end() || itr->second.empty())
        return nullptr;

    if (!next || !bot)
        return next;

    // Zygor's `next` may point at a guide on another continent (a starter zone
    // chains into the expansion it belongs to). Until travelling between maps
    // exists (roadmap item 5) that guide cannot be walked to, so stay on the
    // bot's own map and follow a route there instead of stranding it. Only when
    // the bot's map has no other matching guide is the off-map successor used.
    {
        if (BotGuideRoute const* onMap = SelectRoute(bot))
        {
            if (onMap->MapId == bot->GetMapId() && onMap->Key != currentKey)
            {
                TC_LOG_INFO("bots", "Bot '{}' next guide '{}' is on map {} but the bot is on map {}; following '{}' instead",
                    bot->GetName(), next->Key, next->MapId, bot->GetMapId(), onMap->Key);
                return onMap;
            }
        }

        TC_LOG_INFO("bots", "Bot '{}' next guide '{}' is on map {} but the bot is on map {} and no route matches that map",
            bot->GetName(), next->Key, next->MapId, bot->GetMapId());
        return nullptr;
    }

    return next;
}

{
}

BotGuideRoute const* BotGuideMgr::SelectRoute(Player* bot)
{
    if (!bot)
        return nullptr;

    uint8 const race = bot->GetRace();
    uint8 const botClass = bot->GetClass();
    uint16 const level = bot->GetLevel();
    uint32 const mapId = bot->GetMapId();

    {


    }

    {
            continue;

            return onMap;
    }

}

{
    std::string current = key;
    for (uint32 hop = 0; hop < MAX_CHAIN_WALK; ++hop)
    {
        auto itr = _nextGuide.find(current);
        if (itr == _nextGuide.end() || itr->second.empty() || itr->second == key)
            return nullptr;

        current = itr->second;

        auto mapItr = _guideMaps.find(current);
        if (mapItr == _guideMaps.end())
            return nullptr;      // the chain leaves the imported guides

    }

    return nullptr;
}

uint32 BotGuideMgr::FindAreaIdByName(std::string const& zone) const
{
    if (zone.empty())
        return 0;

    for (AreaTableEntry const* area : sAreaTableStore)
    {
        if (!area)
            continue;
        if (area->ZoneName && *area->ZoneName && StringEqualI(area->ZoneName, zone))
            return area->ID;
        char const* name = area->AreaName[LOCALE_enUS];
        if (name && *name && StringEqualI(name, zone))
            return area->ID;
    }
    return 0;
}

uint32 BotGuideMgr::FindZoneMapId(std::string const& zone) const
{
    uint32 const areaId = FindAreaIdByName(zone);
    if (!areaId)

    {
    }

}

bool BotGuideMgr::ResolveCoordinate(Player* bot, BotGuideStep const& step, float& x, float& y, float& z) const
{
    if (!bot || !bot->GetMap() || !step.HasCoordinate())
        return false;

    {
        return false;
    }

    float ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, MAX_HEIGHT);
    if (!std::isfinite(ground) || ground < -10000.0f)
        ground = bot->GetPositionZ();
    z = ground;
    return true;
}

uint32 BotGuideMgr::GetQuestStarter(uint32 questId) const
{
    auto itr = _questStarters.find(questId);
    return itr == _questStarters.end() ? 0 : itr->second;
}

uint32 BotGuideMgr::GetQuestEnder(uint32 questId) const
{
    for (auto const& entry : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
        return entry.second;
    return 0;
}

uint32 BotGuideMgr::GetQuestStarterGameObject(uint32 questId) const
{
    auto itr = _questGoStarters.find(questId);
    return itr == _questGoStarters.end() ? 0 : itr->second;
}

uint32 BotGuideMgr::GetQuestEnderGameObject(uint32 questId) const
{
    for (auto const& entry : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId))
        return entry.second;
    return 0;
}
