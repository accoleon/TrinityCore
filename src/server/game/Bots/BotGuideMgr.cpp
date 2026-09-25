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
}

{
}

{
    if (!bot)
        return nullptr;

    uint8 const race = bot->GetRace();
    uint8 const botClass = bot->GetClass();
    uint16 const level = bot->GetLevel();

    {
            continue;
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
