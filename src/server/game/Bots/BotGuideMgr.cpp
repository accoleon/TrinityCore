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
