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

    bool CandidateMatchesBot(BotGuideCandidate const& candidate, uint8 race, uint8 botClass,
        uint16 level, uint8 faction)
    {
        // 0 in any column means "any"; the faction (1 = Alliance, 2 = Horde) comes
        // from the guide's own steps (`bot_guide_step.faction`), so a Horde bot is
        // never handed an Alliance guide - it would skip every step as a variant.
        if (candidate.Race && candidate.Race != race)
            return false;
        if (candidate.Class && candidate.Class != botClass)
            return false;
        if (candidate.Faction && candidate.Faction != faction)
            return false;
        if (candidate.MinLevel && level < candidate.MinLevel)
            return false;
        if (candidate.MaxLevel && level > candidate.MaxLevel)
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

    // The third source is an *item*: `Item::hasQuest` is
    // `GetTemplate()->GetStartQuest() == questId`, and item templates come from
    // the client's `ItemSparse.db2` on this branch (there is no
    // `world.item_template`), so the reverse is built from the loaded item
    // templates instead of from a SQL relation table - one pass, like the two
    // maps above. A quest may in principle be started by several items: the
    // lowest entry id wins, so the map is deterministic.
    for (auto const& pair : sObjectMgr->GetItemTemplateStore())
    {
        uint32 const startQuest = pair.second.GetStartQuest();
        if (!startQuest)
            continue;

        auto itr = _questItemStarters.find(startQuest);
        if (itr == _questItemStarters.end() || pair.first < itr->second)
            _questItemStarters[startQuest] = pair.first;
    }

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
            if (zoneItr->second != BotGuideRoute::MAP_UNKNOWN)
                guides[guide][zoneItr->second] += uint32(f[2].GetUInt64());
        } while (mapsResult->NextRow());

        // Majority map per guide: a canonical guide carries a few capital-city
        // legs among hundreds of zone steps.
        for (auto const& [guide, mapCounts] : guides)
        {
            uint32 best = 0;
            uint32 bestCount = 0;
            bool haveBest = false;
            for (auto const& [mapId, count] : mapCounts)
                if (count > bestCount)
                {
                    bestCount = count;
                    best = mapId;
                    haveBest = true;
                }

            // `haveBest`, not `best`: map 0 is the Eastern Kingdoms, so a guide
            // whose every step is in EK has `best == 0` and a truthiness test
            // silently dropped it from the map index - which then made the chain
            // walk unable to find an EK successor for a map-0 bot.
            if (haveBest)
                _guideMaps[guide] = best;
        }

        TC_LOG_INFO("bots", "Bot guide maps: {} guide(s) resolved from {} zone(s)", _guideMaps.size(), zoneMaps.size());
    }

}

void BotGuideMgr::LoadRouteSteps(BotGuideRoute& route, uint8 faction)
{
    CharacterDatabasePreparedStatement* stepStmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GUIDE_STEPS);
    stepStmt->setString(0, route.Source);
    stepStmt->setString(1, route.Key);
    std::string const factionName = (faction == 2) ? "Horde" : "Alliance";
    stepStmt->setUInt8(2, faction);
    stepStmt->setString(3, factionName);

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
            if (itr->second != BotGuideRoute::MAP_UNKNOWN)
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

BotGuideRoute const* BotGuideMgr::LoadRoute(std::string const& source, std::string const& key, uint8 faction)
{
    if (key.empty())
        return nullptr;

    // One route per (key, faction): both factions' copies of a zone can share a
    // key, and each copy carries its own step order (see `FactionOf`).
    std::string const cacheKey = Trinity::StringFormat("{}\x1f{}", key, faction);

    auto itr = _routeIndex.find(cacheKey);
    if (itr != _routeIndex.end())
        return &_routes[itr->second];

    BotGuideRoute route;
    route.Source = source;
    route.Key = key;

    LoadRouteSteps(route, faction);
    if (route.Steps.empty())
        return nullptr;

    std::size_t const index = _routes.size();
    _routeIndex.emplace(cacheKey, index);
    _routes.push_back(std::move(route));

    TC_LOG_INFO("bots", "Bot guide chain loaded '{}' ({}): {} step(s){}",
        key, source, uint32(_routes[index].Steps.size()),
        faction == 0 ? "" : Trinity::StringFormat(" (faction {} only)", faction == 1 ? "Alliance" : "Horde"));
    return &_routes[index];
}

BotGuideRoute const* BotGuideMgr::GetNextRouteRaw(std::string const& currentKey, uint8 faction)
{
    auto itr = _nextGuide.find(currentKey);
    if (itr == _nextGuide.end() || itr->second.empty())
        return nullptr;

    return LoadRoute("zygor", itr->second, faction);
}

bool BotGuideMgr::ResolveRouteCoordinate(BotGuideStep const& step, float& x, float& y) const
{
    if (step.CoordFrame != BotGuideCoordFrame::Zone)
        return false;

    uint32 areaId = FindAreaIdByName(step.ZoneName);
    if (!areaId)
        return false;

    // Zone2MapCoordinates expects 0..1 percentages and mutates its args.
    float zoneX = step.X / 100.0f;
    float zoneY = step.Y / 100.0f;
    if (!sDB2Manager.Zone2MapCoordinates(areaId, zoneX, zoneY))
    {
        // Zygor zone names can be subzones; retry against the parent zone.
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
        if (!area || !area->ParentAreaID)
            return false;

        zoneX = step.X / 100.0f;
        zoneY = step.Y / 100.0f;
        if (!sDB2Manager.Zone2MapCoordinates(area->ParentAreaID, zoneX, zoneY))
            return false;
    }

    x = zoneX;
    y = zoneY;
    return true;
}

BotGuideRoute const* BotGuideMgr::GetNextRoute(Player* bot, std::string const& currentKey)
{
    BotGuideRoute const* next = GetNextRouteRaw(currentKey, FactionOf(bot));
    if (!next || !bot)
        return next;

    // Zygor's `next` may point at a guide on another continent (a starter zone
    // chains into the expansion it belongs to). Until travelling between maps
    // exists (roadmap item 5) that guide cannot be walked to, so stay on the
    // bot's own map and follow a route there instead of stranding it. Only when
    // the bot's map has no other matching guide is the off-map successor used.
    if (next->MapId != BotGuideRoute::MAP_UNKNOWN && next->MapId != bot->GetMapId())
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

BotGuideRoute const* BotGuideMgr::GetRouteByKey(std::string const& key, uint8 faction)
{
    return LoadRoute("zygor", key, faction);
}

uint8 BotGuideMgr::FactionOf(Player const* bot)
{
    if (!bot)
        return 0;

    return bot->GetTeam() == ALLIANCE ? 1 : 2;
}

BotGuideRoute const* BotGuideMgr::SelectRoute(Player* bot)
{
    if (!bot)
        return nullptr;

    uint8 const race = bot->GetRace();
    uint8 const botClass = bot->GetClass();
    uint16 const level = bot->GetLevel();
    uint32 const mapId = bot->GetMapId();
    uint8 const faction = FactionOf(bot);

    // Prefer a candidate whose content is on the map the bot is standing on. A
    // guide from another continent is a trip (the route travel: portal/boat/taxi),
    // not a walk, so it stays a fallback here. The candidates come in the selection
    // table's order (`priority DESC`): the most advanced band the guide's own steps
    // declare first, with the hand-authored race starter guides ahead of all of
    // them - so a level-5 human gets `Human Starter` and a level-40 one gets the
    // latest zone it qualifies for, rather than the starter guide it outgrew.
    // Two passes over the band-matching candidates, because a guide whose zone
    // coordinates do not resolve to a map cannot be placed: a guide the bot is
    // standing on is the answer, and a map-less one is only a guess - it must not
    // outrank one that is *known* to be here.
    BotGuideCandidate const* fallback = nullptr;
    for (uint32 pass = 0; pass < 2; ++pass)
    {
        for (BotGuideCandidate const& candidate : _guideCandidates)
        {
            if (!CandidateMatchesBot(candidate, race, botClass, level, faction))
                continue;

            if (!fallback)
                fallback = &candidate;      // the last resort below: band-appropriate, anywhere

            auto const mapItr = _guideMaps.find(candidate.Key);
            uint32 const candidateMap = mapItr == _guideMaps.end() ? BotGuideRoute::MAP_UNKNOWN : mapItr->second;
            bool const wanted = (pass == 0) ? candidateMap == mapId
                                            : candidateMap == BotGuideRoute::MAP_UNKNOWN;
            if (!wanted)
                continue;

            // Loading the winner costs one query. A guide whose registration is
            // empty (no steps - `Shadowmoon Valley (TBC)` is one) is not a route, so
            // the next candidate gets its turn.
            if (BotGuideRoute const* route = LoadRoute(candidate.Source, candidate.Key, faction))
                return route;
        }
    }

    // Nothing in band is on this map: walk the guide chain from the band-matching
    // candidates, whose successors may be on it (this is how a bot outgrew its
    // starter guide before the band rows existed, and how a wide-band guide chains
    // into the zone that follows). The walk loads routes, so it is bounded. The
    // level band is deliberately not applied to the *successor*: its band is not
    // part of the chain data.
    constexpr uint32 MAX_CHAIN_CANDIDATES = 32;
    uint32 walked = 0;
    for (BotGuideCandidate const& candidate : _guideCandidates)
    {
        if (!CandidateMatchesBot(candidate, race, botClass, level, faction))
            continue;
        if (++walked > MAX_CHAIN_CANDIDATES)
            break;

            return onMap;
    }

    // A bot on a map no guide covers (an instance, a scenario map, a continent it
    // has outgrown) keeps the pre-existing behaviour: the first matching guide,
    if (fallback)

    return nullptr;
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
        return BotGuideRoute::MAP_UNKNOWN;

    AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId);
    if (!area)
        return BotGuideRoute::MAP_UNKNOWN;

    // `AreaTable.ContinentID` *is* the map: `DB2Manager::Zone2MapCoordinates`
    // selects the area's `UiMapAssignment` row by exactly this field (`assignment
    // .MapID != areaEntry->ContinentID` is skipped), so a zone whose coordinates
    // resolve has a real map - **including 0, the Eastern Kingdoms**. The probe is
    // the same call the coordinate path makes, with a dummy percentage: when the
    // zone's own row selects nothing (a subzone whose row carries no continent),
    // the parent's continent is the map, exactly as `ResolveRouteCoordinate`'s own
    // parent retry finds the coordinates there.
    float probeX = 0.5f;
    float probeY = 0.5f;
    if (sDB2Manager.Zone2MapCoordinates(areaId, probeX, probeY))
        return uint32(area->ContinentID);

    if (AreaTableEntry const* parent = sAreaTableStore.LookupEntry(area->ParentAreaID))
    {
        float parentX = 0.5f;
        float parentY = 0.5f;
        if (sDB2Manager.Zone2MapCoordinates(area->ParentAreaID, parentX, parentY))
            return uint32(parent->ContinentID);
    }

    // Neither the zone nor its parent has an assignment: the zone's own continent
    // is still a real answer (it is what the zone row carries).
    return uint32(area->ContinentID);
}

bool BotGuideMgr::ResolveCoordinate(Player* bot, BotGuideStep const& step, float& x, float& y, float& z) const
{
    if (!bot || !bot->GetMap() || !step.HasCoordinate())
        return false;

    if (!ResolveRouteCoordinate(step, x, y))
    {
        if (step.CoordFrame == BotGuideCoordFrame::Zone)
            TC_LOG_DEBUG("bots", "Bot guide: zone '{}' has no world coordinates", step.ZoneName);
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

uint32 BotGuideMgr::GetQuestStarterItem(uint32 questId) const
{
    auto itr = _questItemStarters.find(questId);
    return itr == _questItemStarters.end() ? 0 : itr->second;
}

uint32 BotGuideMgr::GetQuestEnderGameObject(uint32 questId) const
{
    for (auto const& entry : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId))
        return entry.second;
    return 0;
}
