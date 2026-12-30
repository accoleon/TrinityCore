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
// BotQuestMgr: the trip to a step - the target's spawn, the route plan, phases, budgets and arrival, and the goal layer's trips.
//
// BotRouter plans the whole trip and BotTravelMgr runs it hop by hop (StartTrip / UpdateTrip on State::Trip). A failed
// edge is banned (deterministic) or backed off (bot state) and the trip replans once from where the bot stands; a second
// failure or a replan that finds nothing stops the bot (`bot_stopped` 'route', StopForRoute).

#include "BotDb.h"
#include "BotGuideCondition.h"
#include "BotConfig.h"
#include "BotIds.h"
#include "GitRevision.h"
#include "GridNotifiersImpl.h"
#include "BotQuestMgr.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "Creature.h"
#include "CellImpl.h"
#include "CriteriaHandler.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include "LootMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PathGenerator.h"
#include "MoveSplineInit.h"
#include "PhasingHandler.h"
#include "PreyHuntMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "TerrainMgr.h"
#include "Transport.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <map>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"

using namespace BotQuestDetail;

namespace BotQuestDetail
{
    /// An arrival step - an `objective` row with no objective index on its `|q` and no creature,
    /// gameobject or item to act on - whose `|goto` names Zygor's `< N` (`arrive_radius`) is reached within N yd
    /// in 2D, the way Zygor measures it ("Launch Yourself Onto the Deck of the Forsaken Ship |goto ... < 30" lands
    /// the bot on the deck, 29 yd and a deck above the guide's point).
    /// And on the ground, on the point's floor (BotTravelMgr::OnTargetFloor: not in the air, within 3 yd of
    /// the resolved floor) - a bot flying over Mortwake's Tower's door was inside the 10 yd radius at z 44.5.
    bool WithinStepArriveRadius(Player const* bot, BotGuideStep const& step, float x, float y, float z)
    {
        return step.Action == BotGuideAction::Objective && step.ArriveRadius > 0.0f && !step.InstanceMap
            && step.ObjectiveIndex < 0 && !step.NpcId && !step.GameObjectId && !step.ItemId
            && bot->GetExactDist2d(x, y) <= step.ArriveRadius && BotTravelMgr::OnTargetFloor(bot, x, y, z);
    }

    /// The guide point's z is a floor resolved there (the ground, or the floor near the bot's own height), which need
    /// not be the object's: the Neferset Frond 206579 stands on a terrace at z 35.5 over a walled pocket at z 10.8 that
    /// the guide point resolves to from the ground, and the Sunlight Flower 378348 on a cliff top 173 yd over the ground
    /// its guide point resolves to. A walk (or a flight) to that floor never reaches the object. The nearest spawn of
    /// the step's entry within CLICK_SPAWN_AT_POINT_YD (2D) of the point; none, or no gameobject on the step: the guide
    /// point as before.
    bool SnapClickPointToSpawn(Player const* bot, BotGuideStep const& step, float& x, float& y, float& z)
    {
        constexpr float CLICK_SPAWN_AT_POINT_YD = 10.0f;
        if (step.Action != BotGuideAction::Click || !step.GameObjectId)
            return false;
        float bestD = CLICK_SPAWN_AT_POINT_YD;
        BotWorldIndex::SpawnPos const* best = nullptr;
        for (BotWorldIndex::SpawnPos const& spawn : BotWorldIndex::GameObjectSpawns(step.GameObjectId))
        {
            if (spawn.Map != bot->GetMapId())
                continue;
            float const d = std::hypot(spawn.X - x, spawn.Y - y);
            if (d <= bestD)
            {
                bestD = d;
                best = &spawn;
            }
        }
        if (!best)
            return false;
        x = best->X;
        y = best->Y;
        z = best->Z;
        return true;
    }

    /// The same for a helper that has no State in hand: the bot's open attempt and trip come from the manager.
    BotEvent GuideEvBot(char const* feature, char const* type, Player const* bot)
    {
        BotEvent ev("Guide", feature, type);
        uint64 attempt = 0, trip = 0;
        int64 step = -1;
        sBotQuestMgr->EventSpanOf(bot->GetGUID(), attempt, trip, step);
        ev.Bot(bot).Span(attempt, trip).Int("step", step);
        return ev;
    }
}

namespace
{
    /// Tries a COMPLETE turn-in gets before the cause is diagnosed, ledgered and the quest given up.
    constexpr uint32 MAX_TURNIN_TRIES = 3;
}

namespace BotQuestDetail
{
    /// An `objective` row that is only a `|goto` coordinate - no objective index, no creature, gameobject or
    /// item, no instance map, no vehicle leg, not bound (a bound objective has its own rule).
    bool IsCoordinateOnlyObjective(BotGuideStep const& step)
    {
        return step.Action == BotGuideAction::Objective && !step.Bound && !step.InVehicle && step.ObjectiveIndex < 0
            && !step.NpcId && !step.GameObjectId && !step.ItemId && !step.InstanceMap && step.HasCoordinate();
    }

    /// Zygor's completable goto (Goal:IsCompleteable - a goal with `|q` is completable, `|n` never; every
    /// compiled leveling row of this shape carries `|q` and none `|n`). With `|q <quest>` and no objective number it is
    /// done when the quest is turned in or by the goto's distance test (GOALTYPES['q'].iscomplete: a quest in the log
    /// with a non-empty action is "FALLTHROUGH"), never by the quest being complete in the log.
    bool IsCompletableArrivalRow(BotGuideStep const& step)
    {
        return step.QuestId && IsCoordinateOnlyObjective(step);
    }

    /// Is a spawn at (sx, sy) on \a map at the step's own point?
    static bool IsSpawnNearStepPoint(BotGuideStep const& step, uint32 map, float sx, float sy)
    {
        constexpr float QUEST_SOURCE_NEAR_POINT_YD = 100.0f;
        return (!step.HasMapId || map == step.MapId)
            && std::hypot(sx - step.WorldX, sy - step.WorldY) <= QUEST_SOURCE_NEAR_POINT_YD;
    }

    /// The spawn of gameobject \a object on the bot's map nearest the bot, kept in \a nearest and \a entry when it is nearer
    /// than the one they hold. False when a spawn of it stands at the step's point.
    static bool TakeNearerObjectSpawn(Player const* bot, BotGuideStep const& step, uint32 object,
        BotWorldIndex::SpawnPos const*& nearest, uint32& entry)
    {
        for (BotWorldIndex::SpawnPos const& spawn : BotWorldIndex::GameObjectSpawns(object))
        {
            if (IsSpawnNearStepPoint(step, spawn.Map, spawn.X, spawn.Y))
                return false;
            if (spawn.Map != bot->GetMapId())
                continue;
            if (!nearest || bot->GetExactDist2d(spawn.X, spawn.Y) < bot->GetExactDist2d(nearest->X, nearest->Y))
            {
                nearest = &spawn;
                entry = object;
            }
        }
        return true;
    }

    bool AcceptObjectSpawnAwayFromPoint(Player* bot, BotGuideStep const& step, float& x, float& y, float& z)
    {
        if (!bot || step.Action != BotGuideAction::Accept || !step.QuestId || !step.HasCoordinate())
            return false;
        if (step.HasMapId && step.MapId != bot->GetMapId())
            return false;
        if (bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE || !sBotGuideMgr->GetQuestStarters(step.QuestId).empty())
            return false;
        BotWorldIndex::SpawnPos const* nearest = nullptr;
        uint32 entry = 0;
        for (uint32 object : sBotGuideMgr->GetQuestStarterGameObjects(step.QuestId))
            if (!TakeNearerObjectSpawn(bot, step, object, nearest, entry))
                return false;
        if (!nearest)
            return false;
        x = nearest->X;
        y = nearest->Y;
        z = nearest->Z;
        return true;
    }

    /// A kill row whose open credit entry a spell click gives (SpellClickIsTheCredit) goes to the nearest spawn of the
    /// creature clicked for it, unless one spawns at the row's point: the row may name a point on the way there, and the
    /// trip is what crosses harmful liquid by air. A creature that is itself the objective may be one to fight: its row
    /// keeps the guide's point.
    bool SpellClickSpawnAwayFromPoint(Player* bot, BotGuideStep const& step, float& x, float& y, float& z)
    {
        if (!bot || (step.Action != BotGuideAction::Kill && step.Action != BotGuideAction::Mob) || !step.QuestId
            || step.ObjectiveIndex < 1 || !step.HasCoordinate() || (step.HasMapId && step.MapId != bot->GetMapId())
            || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
            return false;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* const own = GetGuideQuestObjective(quest, step.ObjectiveIndex);
        if (!own || own->Type != QUEST_OBJECTIVE_MONSTER || own->ObjectID <= 0 || bot->GetQuestObjectiveData(*own) >= own->Amount
            || !SpellClickIsTheCredit(uint32(own->ObjectID)))
            return false;
        // The object at the row's point gives the same credit: it is the one the row means.
        if (SpellCreditObjectAtRowPoint(bot, step, uint32(own->ObjectID)))
            return false;
        BotCreatureSpawnPoint const* nearest = nullptr;
        float best = 0.0f;
        for (auto const& [clickEntry, clickSpell] : GetSpellClickCreditIndex().at(uint32(own->ObjectID)))
        {
            if (clickEntry == uint32(own->ObjectID))
                return false;
            // A creature that is also an objective of its own, already counted, is not clicked again.
            if (std::ranges::any_of(quest->Objectives, [&](QuestObjective const& objective)
                {
                    return objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID == int32(clickEntry)
                        && bot->GetQuestObjectiveData(objective) >= objective.Amount;
                }))
                continue;
            // Nor one whose click the bot's quest progress closes.
            if (!sConditionMgr->IsObjectMeetingSpellClickConditions(clickEntry, clickSpell, bot, bot))
                continue;
            for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(clickEntry))
            {
                if (IsSpawnNearStepPoint(step, spawn.Map, spawn.X, spawn.Y))
                    return false;
                if (spawn.Map != bot->GetMapId())
                    continue;
                float const d = bot->GetExactDist2d(spawn.X, spawn.Y);
                if (!nearest || d < best)
                {
                    nearest = &spawn;
                    best = d;
                }
            }
        }
        if (!nearest)
            return false;
        x = nearest->X;
        y = nearest->Y;
        z = nearest->Z;
        return true;
    }

    bool TurnInEnderSpawnAwayFromPoint(Player* bot, BotGuideStep const& step, float& x, float& y, float& z, uint32& entry,
        bool& gameObject)
    {
        if (!bot || step.Action != BotGuideAction::TurnIn || !step.QuestId || !step.HasCoordinate())
            return false;
        if (step.HasMapId && step.MapId != bot->GetMapId())
            return false;
        // The out-parameters are written only on success: a caller keeps the point it passed in when an ender spawns
        // at the step's point, whatever spawn the scan met before that one.
        BotCreatureSpawnPoint const* nearest = nullptr;
        uint32 nearestEntry = 0;
        float best = 0.0f;
        bool atPoint = false;
        for (auto const& [quest, ender] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(step.QuestId))
            for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(ender))
            {
                if (IsSpawnNearStepPoint(step, spawn.Map, spawn.X, spawn.Y))
                {
                    atPoint = true;
                    continue;
                }
                if (spawn.Map != bot->GetMapId())
                    continue;
                float const d = bot->GetExactDist2d(spawn.X, spawn.Y);
                if (!nearest || d < best)
                {
                    nearest = &spawn;
                    nearestEntry = ender;
                    best = d;
                }
            }
        // An ender beside the bot, on its floor, takes the quest before the one at the step's point: he stands where the
        // quest's last objective ends.
        constexpr float ENDER_BESIDE_YD = 40.0f;
        constexpr float ENDER_BESIDE_FLOOR_YD = 10.0f;
        if (atPoint && (!nearest || best > ENDER_BESIDE_YD || std::fabs(nearest->Z - bot->GetPositionZ()) > ENDER_BESIDE_FLOOR_YD))
            return false;
        BotWorldIndex::SpawnPos const* nearestObject = nullptr;
        uint32 nearestObjectEntry = 0;
        for (auto const& [quest, ender] : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(step.QuestId))
            if (!TakeNearerObjectSpawn(bot, step, ender, nearestObject, nearestObjectEntry))
                return false;
        // A creature ender with a spawn on the map is preferred to any gameobject ender.
        if (nearest)
        {
            x = nearest->X;
            y = nearest->Y;
            z = nearest->Z;
            entry = nearestEntry;
            gameObject = false;
            return true;
        }
        if (!nearestObject)
            return false;
        x = nearestObject->X;
        y = nearestObject->Y;
        z = nearestObject->Z;
        entry = nearestObjectEntry;
        gameObject = true;
        return true;
    }

    /// The goto distance test of a completable arrival row: within its `< N` radius (Zygor's default goto
    /// distance, 3 yd, when the guide names none) in 2D, on the point's floor, on the step's map.
    bool AtArrivalRowPoint(Player* bot, BotGuideStep const& step)
    {
        if (step.HasMapId && step.MapId != bot->GetMapId())
            return false;
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return false;
        float const radius = step.ArriveRadius > 0.0f ? step.ArriveRadius : BOT_ARRIVE_RANGE;
        return bot->GetExactDist2d(x, y) <= radius && BotTravelMgr::OnTargetFloor(bot, x, y, z);
    }

    /// Is the bot already on the destination side of a taxi-click row (a quest-less, gossip-less `talk` row whose
    /// order accepts or turns in nothing, at a creature whose npc_spellclick spell sends a taxi: Scourge Gryphon 29501's
    /// 54575, TaxiPath 1054 up to Acherus)? True when the bot is on the path's destination node's map and nearer in 3D to
    /// the node than to the row's own point. \a toNode and \a toClick receive both distances.
    bool TaxiClickDestinationSide(Player* bot, BotGuideRoute const& route, uint32 index, float& toNode, float& toClick)
    {
        if (!bot || index >= route.Steps.size())
            return false;
        BotGuideStep const& step = route.Steps[index];
        if (step.Action != BotGuideAction::Talk || !step.NpcId || step.QuestId || step.GossipOptionId || !step.GossipOptionText.empty())
            return false;
        for (uint32 i = index; i > 0 && route.Steps[i - 1].Order == step.Order; --i)
            if (route.Steps[i - 1].Action == BotGuideAction::Accept || route.Steps[i - 1].Action == BotGuideAction::TurnIn)
                return false;
        for (uint32 i = index + 1; i < route.Steps.size() && route.Steps[i].Order == step.Order; ++i)
            if (route.Steps[i].Action == BotGuideAction::Accept || route.Steps[i].Action == BotGuideAction::TurnIn)
                return false;
        TaxiNodesEntry const* node = nullptr;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId))
        {
            SpellInfo const* spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE);
            if (!spell)
                continue;
            for (SpellEffectInfo const& effect : spell->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_SEND_TAXI))
                    if (TaxiPathEntry const* path = sTaxiPathStore.LookupEntry(uint32(effect.MiscValue)))
                        node = sTaxiNodesStore.LookupEntry(path->ToTaxiNode);
            if (node)
                break;
        }
        if (!node || node->ContinentID != bot->GetMapId())
            return false;
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return false;
        toNode = bot->GetExactDist(node->Pos.X, node->Pos.Y, node->Pos.Z);
        toClick = bot->GetExactDist(x, y, z);
        return toNode < toClick;
    }

    /// The quest-less coordinate row of the same guide step that walks to completable arrival row \a index
    /// (the `|n` teleport pad before the `|noway` landing), else null.
    BotGuideStep const* WalkRowBefore(BotGuideRoute const& route, uint32 index)
    {
        if (index >= route.Steps.size())
            return nullptr;
        for (uint32 i = index; i-- > 0 && route.Steps[i].Order == route.Steps[index].Order;)
            if (!route.Steps[i].QuestId && IsCoordinateOnlyObjective(route.Steps[i]))
                return &route.Steps[i];
        return nullptr;
    }

    // Is a guide step located on \a mapId one the bot is already on? A bot riding a
    // transport is also on the transport's own map, the map its passengers spawn on:
    // the Horde NPE ship's steps are located in that transport-local frame.
    bool OnStepMap(Player const* bot, uint32 mapId)
    {
        if (mapId == bot->GetMapId())
            return true;
        TransportBase const* const transport = bot->GetTransport();
        return transport && transport->GetMapIdForSpawning() >= 0 && mapId == uint32(transport->GetMapIdForSpawning());
    }

    bool QuestNpcBesideBot(Player* bot, BotGuideStep const& step)
    {
        constexpr float QUEST_NPC_BESIDE_YD = 30.0f;
        if (!step.QuestId || !step.HasCoordinate() || !step.HasMapId || (OnStepMap(bot, step.MapId)
            && bot->GetExactDist2d(step.WorldX, step.WorldY) <= BOT_NPC_SEARCH_RANGE))
            return false;
        auto const npcBeside = [bot](uint32 entry) -> Creature*
        {
            Creature* const npc = bot->FindNearestCreature(entry, QUEST_NPC_BESIDE_YD);
            return npc && bot->CanSeeOrDetect(npc) ? npc : nullptr;
        };
        auto const beside = [&npcBeside](uint32 entry)
        {
            Creature const* const npc = npcBeside(entry);
            return npc && npc->IsQuestGiver();
        };
        switch (step.Action)
        {
            case BotGuideAction::Accept:
            {
                Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
                return quest && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_NONE && bot->CanTakeQuest(quest, false)
                    && std::ranges::any_of(sBotGuideMgr->GetQuestStarters(step.QuestId), beside);
            }
            case BotGuideAction::TurnIn:
                if (bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_COMPLETE)
                    for (auto const& [quest, ender] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(step.QuestId))
                        if (beside(ender))
                            return true;
                return false;
            case BotGuideAction::Talk:
            {
                if (!step.NpcId || !step.GossipOptionId || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
                    return false;
                Creature* const npc = npcBeside(step.NpcId);
                if (!npc || !npc->IsGossip())
                    return false;
                for (auto const& [_, item] : sObjectMgr->GetGossipMenuItemsMapBounds(bot->GetGossipMenuForSource(npc)))
                    if (uint32(item.GossipOptionID) == uint32(step.GossipOptionId) && item.Conditions.Meets(bot, npc))
                        return true;
                return false;
            }
            default:
                return false;
        }
    }

    bool ArrivingOnMap(Player const* bot, uint32 mapId)
    {
        return bot->IsBeingTeleportedFar() && const_cast<Player*>(bot)->GetTeleportDest().Location.GetMapId() == mapId;
    }
}

namespace
{
    // How often a `goto` step asks the router whether it needs a trip: a plan is not
    // recomputed on every 250 ms retry of the step.
    constexpr uint32 TRAVEL_CHECK_INTERVAL_MS = 5000;
    constexpr uint32 TRANSPORT_TARGET_WAIT_MS = 60000;

    /// How often a route travel that cannot be made says why.
    constexpr uint32 TRAVEL_PLAN_LOG_INTERVAL_MS = 60000;

    /// How many trips to a cross-map guide may end without landing the bot before
    /// the guide is abandoned for one on the bot's own map. One retry covers the
    /// ordinary cases (a transport on its other map, a portal in a phase); more
    /// would just restart a trip that cannot be made.
    constexpr uint32 MAX_ROUTE_TRAVEL_ATTEMPTS = 2;
    /// How long a step with no route off its map waits for a script's teleport (longer than a script's own fallback).
    constexpr uint32 PENDING_MOVE_HOLD_MS = 75000;
}

namespace BotQuestDetail
{
    /// The per-STEP map gate. The map a step must be run on is its own map_id, and
    /// only a located step (compiled world coordinate) has one; a stand / unresolved / NULL step acts
    /// where the bot stands and never starts a trip. MAP_UNKNOWN = "no constraint".
    uint32 StepTargetMap(BotGuideRoute const* route, uint32 step)
    {
        if (!route || step >= route->Steps.size())
            return BotGuideRoute::MAP_UNKNOWN;
        BotGuideStep const& s = route->Steps[step];
        return (s.HasCoordinate() && s.HasMapId) ? s.MapId : BotGuideRoute::MAP_UNKNOWN;
    }
    /// A step budget from the config, in seconds (tunables, `.reload config`): a non-positive value is 0.
    uint32 ConfigSecondsToMs(int32 seconds)
    {
        return uint32(seconds > 0 ? seconds : 0) * 1000u;
    }
    bool AvoidThreatenedStarter(Player* bot, uint32 questId, uint32 npcId, BotStarterChoice& choice, std::string& skipped)
    {
        std::vector<uint32> const& entries = sBotGuideMgr->GetQuestStarters(questId);
        if (entries.size() < 2
            || sBotConfig->Questing.MaxTargetLevelDelta < 0)
            return false;
        // The starter spawns the bot can see: on its map, in its phase.
        struct Candidate
        {
            uint32 Entry;
            BotCreatureSpawnPoint const* Spawn;
            float Yd;
        };
        std::vector<Candidate> candidates;
        for (uint32 entry : entries)
            for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
            {
                if (spawn.Map != bot->GetMapId())
                    continue;
                CreatureData const* data = sObjectMgr->GetCreatureData(spawn.SpawnId);
                if (data && !PhasingHandler::InDbPhaseShift(bot, data->phaseUseFlags, data->phaseId, data->phaseGroup))
                    continue;
                candidates.push_back({ entry, &spawn, bot->GetExactDist2d(spawn.X, spawn.Y) });
            }
        if (candidates.size() < 2)
            return false;
        std::ranges::sort(candidates, [](Candidate const& a, Candidate const& b) { return a.Yd < b.Yd; });
        bool const npcStarts = std::ranges::find(entries, npcId) != entries.end();
        auto const used = std::ranges::find_if(candidates, [&](Candidate const& c) { return !npcStarts || c.Entry == npcId; });
        if (used == candidates.end())
            return false;
        // The aggro radius is at most 45 yd (Creature::GetAttackDistance), plus both combat reaches.
        constexpr float THREAT_SEARCH_YD = 80.0f;
        auto const covering = [&](Candidate const& c, float& reach, float& yd) -> Creature*
        {
            std::vector<Creature*> const threats = sBotTravelMgr->AboveLevelThreats(bot, c.Spawn->X, c.Spawn->Y, THREAT_SEARCH_YD);
            return BotTravelMgr::ThreatCovering(threats, bot, c.Spawn->X, c.Spawn->Y, c.Spawn->Z, &reach, &yd);
        };
        float reach = 0.0f, yd = 0.0f;
        Creature const* threat = covering(*used, reach, yd);
        if (!threat)
            return false;
        for (Candidate const& c : candidates)
        {
            if (&c == &*used)
                continue;
            float otherReach = 0.0f, otherYd = 0.0f;
            if (covering(c, otherReach, otherYd))
                continue;
            choice.Entry = c.Entry;
            choice.Spawn = *c.Spawn;
            skipped = fmt::format("starter {} spawn {} at ({:.1f}, {:.1f}, {:.1f}) stands inside the reach of {}; using starter {} spawn {} "
                "at ({:.1f}, {:.1f}, {:.1f}), {:.0f} yd away", used->Entry, used->Spawn->SpawnId, used->Spawn->X, used->Spawn->Y,
                used->Spawn->Z, BotTravelMgr::DescribeThreat(threat, bot, reach, yd), c.Entry, c.Spawn->SpawnId, c.Spawn->X, c.Spawn->Y,
                c.Spawn->Z, c.Yd);
            return true;
        }
        return false;
    }

    /// The nearest live creature of \a entries within \a range (\a attackableOnly: one the bot
    /// may attack). The target layer picks every fight; this is only what a step walks
    /// toward, or credits by interaction, when the layer has nothing to engage.
    // One grid visit for every entry. Each slot keeps its own shrinking reach and takes the last creature within it, as
    // FindNearestCreature's NearestCreatureEntryWithLiveStateInObjectRangeCheck under a CreatureLastSearcher does: the
    // same cells (VisitAllObjects at the same radius), the same visit order, the same tests.
    std::vector<Creature*> NearestOfEachEntry(WorldObject const* from, std::vector<uint32> const& entries, float range, bool alive)
    {
        BotPerf::Scope const perfScope(BotPerf::Id::QuestEntriesSearch);
        std::vector<Creature*> nearest(entries.size(), nullptr);
        if (entries.size() == 1)
            nearest[0] = from->FindNearestCreature(entries[0], range, alive);
        if (entries.size() <= 1)
            return nearest;

        std::vector<float> reach(entries.size(), range);
        auto visit = [&](Creature* u)
        {
            if (u->getDeathState() == DEAD || u->IsAlive() != alive || u->GetGUID() == from->GetGUID())
                return;
            for (std::size_t i = 0; i < entries.size(); ++i)
                if (u->GetEntry() == entries[i] && from->IsWithinDist(u, reach[i]) && u->CheckPrivateObjectOwnerVisibility(from))
                {
                    reach[i] = from->GetDistance(u);
                    nearest[i] = u;
                }
        };
        Trinity::CreatureWorker<decltype(visit)> worker(from, visit);
        Cell::VisitAllObjects(from, worker, range);
        return nearest;
    }

    // One grid visit for every entry, bucketed per entry so the result keeps the per-entry order of
    // GetCreatureListWithEntryInGrid (AllCreaturesOfEntryInRange: the entry, a 2D reach) called once per entry.
    std::vector<Creature*> CreaturesOfEntries(WorldObject const* from, std::vector<uint32> const& entries, float range)
    {
        BotPerf::Scope const perfScope(BotPerf::Id::QuestEntriesSearch);
        std::vector<Creature*> found;
        if (entries.size() <= 1 || range <= 0.0f || std::ranges::find(entries, 0u) != entries.end())
        {
            for (uint32 entry : entries)
            {
                std::list<Creature*> creatures;
                from->GetCreatureListWithEntryInGrid(creatures, entry, range);
                found.insert(found.end(), creatures.begin(), creatures.end());
            }
            return found;
        }

        std::vector<std::vector<Creature*>> perEntry(entries.size());
        auto visit = [&](Creature* u)
        {
            bool inReach = false, tested = false;
            for (std::size_t i = 0; i < entries.size(); ++i)
                if (u->GetEntry() == entries[i])
                {
                    if (!tested)
                    {
                        inReach = from->IsWithinDist(u, range, false);
                        tested = true;
                    }
                    if (inReach)
                        perEntry[i].push_back(u);
                }
        };
        Trinity::CreatureWorker<decltype(visit)> worker(from, visit);
        Cell::VisitGridObjects(from, worker, range);
        for (std::vector<Creature*> const& list : perEntry)
            found.insert(found.end(), list.begin(), list.end());
        return found;
    }

    Creature* FindNearestOfEntries(Player* bot, std::vector<uint32> const& entries, float range, bool attackableOnly)
    {
        Creature* best = nullptr;
        float bestDistance = 0.0f;
        for (Creature* const creature : NearestOfEachEntry(bot, entries, range, true))
        {
            if (!creature || (attackableOnly && !bot->IsValidAttackTarget(creature)))
                continue;
            float const distance = bot->GetDistance(creature);
            if (!best || distance < bestDistance)
            {
                best = creature;
                bestDistance = distance;
            }
        }
        return best;
    }

    // --- Ground-effect avoidance -----------------------------
    // The detector itself is shared with the in-instance combat layer since
    // and lives in `BotHazardMgr`; only the quest layer's
    // walking of the bot out of an effect is here.

    char const* ActionName(BotGuideAction action)
    {
        switch (action)
        {
            case BotGuideAction::Goto:      return "goto";
            case BotGuideAction::Accept:    return "accept";
            case BotGuideAction::TurnIn:    return "turnin";
            case BotGuideAction::Kill:      return "kill";
            case BotGuideAction::Mob:       return "mob";
            case BotGuideAction::Collect:   return "collect";
            case BotGuideAction::Complete:  return "complete";
            case BotGuideAction::Objective: return "objective";
            case BotGuideAction::Target:    return "target";
            case BotGuideAction::Talk:      return "talk";
            case BotGuideAction::Use:       return "use";
            case BotGuideAction::Home:      return "home";
            case BotGuideAction::Buy:       return "buy";
            case BotGuideAction::Click:     return "click";
            case BotGuideAction::Cast:      return "cast";
            case BotGuideAction::Zone:      return "zone";
            case BotGuideAction::Ding:      return "ding";
            default:                        return "other";
        }
    }
}

namespace
{
    /// The progress a no-credit / unreachable detail names: "objective total N" for a quest with
    /// objectives; for one without any (its credit is its own completion event, e.g. a scene item's
    /// vehicle script ending in a QUEST_COMPLETE spell) a total is always 0 and says nothing, so the
    /// detail names that and the quest's status instead.
    std::string DescribeQuestProgress(Player* bot, uint32 questId)
    {
        Quest const* quest = bot && questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest || !quest->GetObjectives().empty())
            return "objective total " + std::to_string(GetQuestObjectiveTotal(bot, questId));

        char const* status = "none";
        switch (bot->GetQuestStatus(questId))
        {
            case QUEST_STATUS_INCOMPLETE: status = "incomplete"; break;
            case QUEST_STATUS_COMPLETE:   status = "complete"; break;
            case QUEST_STATUS_FAILED:     status = "failed"; break;
            case QUEST_STATUS_REWARDED:   status = "rewarded"; break;
            default: break;
        }
        return std::string("quest has no objectives (credit is its completion event), status ") + status;
    }
}

namespace BotQuestDetail
{
    /// Where a step with a missing NPC would travel to. Used by the step
    /// diagnostics so "giver not in range" also says whether there is anything
    /// to walk to, and where.
    std::string DescribeTravelTarget(Player* bot, BotGuideStep const& step)
    {
        if (!step.HasCoordinate())
            return "the step has no coordinate, so there is nothing to walk to";

        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return "the step's coordinate cannot be resolved";

        return "guide point (" + std::to_string(int32(x)) + ", " + std::to_string(int32(y))
            + ") is " + std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away";
    }

    /// The name of \a status, for the step diagnostics.
    char const* QuestStatusName(QuestStatus status)
    {
        switch (status)
        {
            case QUEST_STATUS_NONE:         return "none";
            case QUEST_STATUS_COMPLETE:     return "complete";
            case QUEST_STATUS_INCOMPLETE:   return "incomplete";
            case QUEST_STATUS_FAILED:       return "failed";
            case QUEST_STATUS_REWARDED:     return "rewarded";
            default:                        return "unknown";
        }
    }
}

namespace
{
    // A COMPLETE turn-in that failed MAX_TURNIN_TRIES times, by cause (checked in this order):
    char const* const PROBLEM_TURNIN_NOT_SPAWNED = "turnin_ender_not_spawned"; // no spawn of any ender entry and none found within 150 yd
    char const* const PROBLEM_TURNIN_PHASE = "turnin_ender_phase";       // spawn near the bot, invisible to it (phasing)
    char const* const PROBLEM_TURNIN_DEAD = "turnin_ender_dead";         // ender found but dead
    char const* const PROBLEM_TURNIN_AWAY = "turnin_ender_away";         // alive, visible, out of interact range (patrol / wrong coords)
    char const* const PROBLEM_TURNIN_REJECTED = "turnin_rejected";       // present, alive, in range; the turn-in still failed

    /// Why a COMPLETE turn-in never succeeded. \a detail gets the ender entry, spawn and phases.
    char const* DiagnoseTurnInFailure(Player* bot, uint32 questId, std::string& detail)
    {
        std::vector<uint32> creatures, objects;
        for (auto const& e : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
            creatures.push_back(e.second);
        for (auto const& e : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(questId))
            objects.push_back(e.second);

        auto const list = [](std::vector<uint32> const& v) {
            std::string r;
            for (uint32 id : v) r += (r.empty() ? "" : ",") + std::to_string(id);
            return r.empty() ? std::string("none") : r;
        };
        detail = "creature enders " + list(creatures) + ", gameobject enders " + list(objects)
            + "; bot phases " + std::to_string(bot->GetPhaseShift().GetPhases().size()) + " map " + std::to_string(bot->GetMapId());

        // Spawn data: nearest spawn of any ender entry, on the bot's map or elsewhere.
        float nearest = -1.f;
        uint64 nearestSpawn = 0;
        uint32 nearestEntry = 0, nearestPhaseId = 0;
        uint32 spawns = 0;
        bool nearestIsGo = false;
        // Full spawn-store scans: acceptable, this runs once per quest at its give-up.
        auto const consider = [&](SpawnData const& d, bool isGo) {
            ++spawns;
            if (d.mapId != bot->GetMapId())
                return;
            float const dist = bot->GetExactDist(d.spawnPoint);
            if (nearest < 0.f || dist < nearest)
            {
                nearest = dist; nearestSpawn = d.spawnId; nearestEntry = d.id; nearestPhaseId = d.phaseId; nearestIsGo = isGo;
            }
        };
        for (auto const& [guid, d] : sObjectMgr->GetAllCreatureData())
            if (std::find(creatures.begin(), creatures.end(), d.id) != creatures.end())
                consider(d, false);
        for (auto const& [guid, d] : sObjectMgr->GetAllGameObjectData())
            if (std::find(objects.begin(), objects.end(), d.id) != objects.end())
                consider(d, true);

        if (spawns)
        {
            detail += "; " + std::to_string(spawns) + " spawn(s)";
            if (nearest >= 0.f)
                detail += ", nearest entry " + std::to_string(nearestEntry) + " spawn " + std::to_string(nearestSpawn)
                    + " " + std::to_string(uint32(nearest)) + " yd, spawn phaseId " + std::to_string(nearestPhaseId);
        }

        for (uint32 entry : creatures)
        {
            // The live ender first, its corpse after: the `alive` argument matches one state only.
            Creature* c = bot->FindNearestCreature(entry, 150.f, true);
            if (!c)
                c = bot->FindNearestCreature(entry, 150.f, false);
            if (!c)
                continue;
            detail += "; found creature " + std::to_string(entry) + " " + c->GetGUID().ToString() + " at "
                + std::to_string(uint32(bot->GetExactDist(c))) + " yd";
            if (!c->IsAlive())
                return PROBLEM_TURNIN_DEAD;
            if (bot->GetExactDist(c) > 10.f)
                return PROBLEM_TURNIN_AWAY;
            return PROBLEM_TURNIN_REJECTED;
        }

        for (uint32 entry : objects)
        {
            GameObject* const go = bot->FindNearestGameObject(entry, 150.f);
            if (!go)
                continue;
            detail += "; found gameobject " + std::to_string(entry) + " " + go->GetGUID().ToString() + " at "
                + std::to_string(uint32(bot->GetExactDist(go))) + " yd";
            return bot->GetExactDist(go) > 10.f ? PROBLEM_TURNIN_AWAY : PROBLEM_TURNIN_REJECTED;
        }

        // A summon-only ender has no spawn row: only a live find above counts for it.
        if (!spawns)
            return PROBLEM_TURNIN_NOT_SPAWNED;

        // A killed ender that has despawned has a pending respawn timer: dead, not phased out.
        if (nearest >= 0.f && nearest <= 150.f && nearestSpawn)
        {
            time_t const respawn = nearestIsGo ? bot->GetMap()->GetGORespawnTime(nearestSpawn)
                : bot->GetMap()->GetCreatureRespawnTime(nearestSpawn);
            if (respawn > GameTime::GetGameTime())
            {
                detail += "; nearest spawn respawns in " + std::to_string(int64(respawn - GameTime::GetGameTime())) + " s";
                return PROBLEM_TURNIN_DEAD;
            }
        }

        // Spawn data within reach but no creature in the bot's view: phased out.
        if (nearest >= 0.f && nearest <= 150.f)
            return PROBLEM_TURNIN_PHASE;

        detail += nearest < 0.f ? "; no spawn on the bot's map" : "; spawn farther than 150 yd";
        return PROBLEM_TURNIN_AWAY;
    }
    /// A step's *target* could not be walked to within the travel budget
    /// (`Bot.Questing.TravelTimeout`). The step spent the
    /// travel clock of its own two budgets, so the interaction it never reached
    /// says nothing about whether the objective can be credited - which is why
    /// this is a key of its own rather than the `objective_no_credit` row a
    /// reachable-but-uncreditable objective earns. The `detail` names the target
    /// or the guide point it was walking to and the distance left.
    char const* const PROBLEM_OBJECTIVE_UNREACHABLE = "objective_unreachable";
    /// A hop the guide marks `|noway` (a flight, a portal or a boat covers it)
    /// for which the framework has no actionable mode: the work list for the
    /// travel modes still missing (portals, boats, scripted rides).
    char const* const PROBLEM_NO_TRAVEL_MODE = "no_travel_mode";
    /// The accept step spent its whole *travel* budget walking to its giver and never
    /// came into range of it, so the quest never entered the log (Twilight Highlands'
    /// 28597: the bot's route resumed at the step while the bot stood 7 680 yd away,
    /// and the giver's own spawn is the walk target). The `detail` names the giver,
    /// where it is, how far away it was and the phases its spawns live in. Distinct
    /// from `accept_refused`, which is the in-range refusal: this one never reached
    /// the handler at all.
    char const* const PROBLEM_ACCEPT_UNREACHED = "accept_unreached";
    char const* const STOP_GOTO_UNRESOLVED = "goto_unresolved";
    char const* const STOP_NO_COORDINATE = "no_coordinate";
    char const* const STOP_STEP_TIMEOUT = "step_timeout";
    char const* const STOP_TRAVEL_TIMEOUT = "travel_timeout";

    /// Each open MONSTER objective that has credit, as "objective 267253 (creature 35582) 14/30", and the
    /// time since the last credit the progress watchdog saw for \a questId (\a lastCreditMs, 0 = none).
    std::string DescribeCreditProgress(Player* bot, uint32 questId, uint32 lastCreditMs)
    {
        Quest const* quest = bot && questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest)
            return "";

        std::string result;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
                continue;
            int32 const data = bot->GetQuestObjectiveData(objective);
            if (data <= 0 || data >= objective.Amount)
                continue;
            if (!result.empty())
                result += "; ";
            result += "objective " + std::to_string(objective.ID) + " (creature " + std::to_string(objective.ObjectID) + ") "
                + std::to_string(data) + "/" + std::to_string(objective.Amount);
        }
        if (!result.empty() && lastCreditMs)
            result += ", last credit " + std::to_string(getMSTimeDiff(lastCreditMs, getMSTime()) / IN_MILLISECONDS) + " s ago";
        return result;
    }
}

bool BotQuestMgr::StepSplitsTravelBudget(BotGuideStep const& step) const
{
    switch (step.Action)
    {
        // The steps whose action walks to a target and then interacts with it: a
        // creature/gameobject objective, a Zygor `click`, a
        // quest item used on its objective, and the `talk`/`target` leg that
        // credits a TALKTO objective.
        case BotGuideAction::Kill:
        case BotGuideAction::Mob:
        case BotGuideAction::Objective:
        case BotGuideAction::Complete:
        case BotGuideAction::Click:
        case BotGuideAction::Use:
        case BotGuideAction::Cast:
        case BotGuideAction::Talk:
        case BotGuideAction::Target:
        case BotGuideAction::Home:
        case BotGuideAction::Buy:
            return true;
        // Collect keeps its existing single budget: drop-source hunts chase
        // moving creatures and may repeatedly retarget between spawns. A kill
        // step's initial trip to its spawn is travel; only the engagement uses
        // KillTimeout. An objective's item hunt likewise keeps its original
        // clock because a moving dropper is not a fixed travel destination.
        //   * `goto`: its walk *is* the step, so splitting it would mean a step
        //     with no interaction at all;
        //   * `accept`/`turnin`: their walk is already the travel budget (a distant
        //     giver), and the interaction itself is one packet.
        default:
            return false;
    }
}

uint32 BotQuestMgr::StepInteractionTimeout(Player* bot, BotGuideStep const& step) const
{
    uint32 const normal = step.KillRowBeside
        ? std::max(StepActionTimeout(bot, step), ConfigSecondsToMs(sBotConfig->Questing.KillTimeout)) : StepActionTimeout(bot, step);
    // A goober no use consumes is never gone, so its respawn time is no wait.
    GameObjectTemplate const* const object = step.Action == BotGuideAction::Click && step.GameObjectId
        ? sObjectMgr->GetGameObjectTemplate(step.GameObjectId) : nullptr;
    bool const stays = object && object->type == GAMEOBJECT_TYPE_GOOBER && !object->IsDespawnAtAction();
    // A bound row waits for its target's respawn - at least 1.5x the respawn time.
    if (step.Bound && step.RespawnS && !stays)
        return std::max<uint32>(normal, step.RespawnS * 1500u);
    // A lone creature somebody else just killed is back within its respawn time.
    if (step.LoneRespawnS)
        return std::max<uint32>(normal, step.LoneRespawnS * 1500u);
    // A bound use row whose MONSTER objective a creature's gossip hello credits waits for those creatures' respawn:
    // each hello despawns the creature it greets.
    if (step.Bound && step.Action == BotGuideAction::Use && step.QuestId && step.ObjectiveIndex > 0)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            if (QuestObjective const* objective = GetGuideQuestObjective(quest, step.ObjectiveIndex);
                objective && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0)
            {
                if (uint32 const respawnS = GossipHelloCreditRespawnS(uint32(objective->ObjectID)))
                    return std::max<uint32>(normal, respawnS * 1500u);
                // ... or a spell of the row's item hitting a creature credits it: the wait covers that creature's respawn.
                if (uint32 const respawnS = ItemSpellHitCreditSources(step.ItemId, uint32(objective->ObjectID)).RespawnS)
                    return std::max<uint32>(normal, respawnS * 1500u);
            }
    // An objective row greeting its objective's own creatures waits for their respawn the same way.
    if (QuestObjective const* const objective = OpenGossipCreatureObjective(bot, step))
        return std::max<uint32>(normal, GossipHelloCreditRespawnS(uint32(objective->ObjectID)) * 1500u);
    return normal;
}

uint32 BotQuestMgr::StepActionTimeout(Player* bot, BotGuideStep const& step) const
{
    if (step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob
        || step.Action == BotGuideAction::Collect)
        return ConfigSecondsToMs(sBotConfig->Questing.KillTimeout);

    // An accept is a "walk to an NPC" step exactly like a turn-in: the giver can
    // be hundreds of yards away (Bot.NPC search range + the guide point), which
    // the short StepTimeout cannot cover. An accept skipped mid-run would leave
    // the quest untaken and every later step of it a no-op.
    if (step.Action == BotGuideAction::Accept)
        return ConfigSecondsToMs(sBotConfig->Questing.TurnInTimeout);

    if (step.Action == BotGuideAction::TurnIn)
    {
        // A turn-in whose objectives are still pending is retried almost
        // immediately; only a genuinely ready turn-in gets the long travel budget.
        bool const pending = step.QuestId && bot && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE;
        return pending
            ? ConfigSecondsToMs(sBotConfig->Questing.TurnInRetry)
            : ConfigSecondsToMs(sBotConfig->Questing.TurnInTimeout);
    }

    // A multi-target objective (e.g. extinguishing 8 vineyard fires) and the
    // click/talk/use legs that reach one target: their budget is the
    // *interaction* one now - the walk between the targets is the travel clock's.
    if (step.Action == BotGuideAction::Objective || step.Action == BotGuideAction::Complete
        || step.Action == BotGuideAction::Click)
        return ConfigSecondsToMs(sBotConfig->Questing.ObjectiveTimeout);

    return ConfigSecondsToMs(sBotConfig->Questing.StepTimeout);
}

void BotQuestMgr::BeginTravelPhase(State& state, uint32 now)
{
    if (state.Phase == State::BudgetPhase::Travel)
        return;

    state.InteractChargedMs += state.PhaseElapsedMs(now);

    state.Phase = State::BudgetPhase::Travel;
    state.BudgetStartedMs = now;
    // A new approach: the next arrival is worth a line of its own.
    state.TravelHandoverLogged = false;
}

void BotQuestMgr::BeginInteractPhase(State& state, uint32 now)
{
    if (state.Phase == State::BudgetPhase::Interact)
        return;

    state.TravelChargedMs += state.PhaseElapsedMs(now);

    state.Phase = State::BudgetPhase::Interact;
    state.BudgetStartedMs = now;
}

void BotQuestMgr::LogTravelHandover(Player* bot, State& state) const
{
    // Called with the phase still on the interaction side *after* the tick's
    // action ran - the one place that knows the walk ended, because a walking
    // tick ends with the action having moved the phase back to Travel (so the
    // dispatch's own flip is per tick and says nothing about arrival).
    if (state.TravelHandoverLogged || !state.TravelChargedMs || !bot || !state.Route
        || state.Step >= state.Route->Steps.size())
        return;

    if (!sBotConfig->Questing.Debug)
        return;

    BotGuideStep const& step = state.Route->Steps[state.Step];
    GuideEv("step", "travel_budget", bot, state).Str("kind", "arrived").Str("action", ActionName(step.Action)).UInt("quest", step.QuestId)
        .UInt("travel_charged_ms", state.TravelChargedMs).UInt("travel_timeout_ms", ConfigSecondsToMs(sBotConfig->Questing.TravelTimeout))
        .UInt("interact_budget_ms", StepInteractionTimeout(bot, step)).UInt("interact_charged_ms", state.InteractChargedMs)
        .Str("target", step.HasCoordinate() ? DescribeTravelTarget(bot, step) : std::string()).Emit();
    state.TravelHandoverLogged = true;
}

void BotQuestMgr::RefreshStepBudget(State& state, uint32 now)
{
    state.Phase = State::BudgetPhase::Interact;
    state.BudgetStartedMs = now;
    state.TravelChargedMs = 0;
    state.InteractChargedMs = 0;
    state.TravelHandoverLogged = false;
}

void BotQuestMgr::NoteLayerHold(Player* bot, State& state, uint32 now, bool held)
{
    bool const sameStep = state.LayerHoldStep == state.Step && state.LayerHoldKey == state.EvStepOpenMs;
    if (held)
    {
        if (state.LayerHoldMs && sameStep)
            return;
        if (!sameStep)
        {
            state.LayerHoldStep = state.Step;
            state.LayerHoldKey = state.EvStepOpenMs;
            state.LayerUnchargedMs = 0;
        }
        state.LayerHoldMs = now ? now : 1;
        return;
    }
    if (!state.LayerHoldMs)
        return;
    uint32 const uncharged = state.OpenLayerHoldMs(now, LAYER_HOLD_UNCHARGED_MAX_MS);
    uint32 const heldMs = now - state.LayerHoldMs;
    state.LayerHoldMs = 0;
    if (!sameStep)
        return;
    if (uncharged)
    {
        state.BudgetStartedMs += uncharged;
        state.LayerUnchargedMs += uncharged;
    }
    GuideEv("step", "hold", bot, state).Str("kind", "target_layer").UInt("held_ms", heldMs).UInt("uncharged_ms", uncharged)
        .UInt("step_uncharged_ms", state.LayerUnchargedMs).UInt("interact_charged_ms", state.ChargedMs(State::BudgetPhase::Interact, now))
        .Emit();
}

void BotQuestMgr::AbandonSpentStep(Player* bot, State& state, BotGuideStep const& step, uint32 timeout, bool travel)
{
    // A spent budget stops the bot - the relog retry first, then `bot_stopped` -
    // instead of moving past the step. The ledger row each branch writes stays the
    // aggregate; the stop names the same reason, with the detail of this bot's attempt.
    //
    // Say which of the two clocks expired first: the stop line names a reason key
    // (`objective_no_credit` / `objective_unreachable`), and the walk's line names the guide
    // point and the distance left, which is what tells "could not get there" from "got there
    // and nothing credited".
    if (travel)
        GuideEv("step", "travel_budget", bot, state).Str("kind", "spent").Str("action", ActionName(step.Action)).UInt("quest", step.QuestId)
            .UInt("budget_ms", timeout).Str("target", step.HasCoordinate() ? DescribeTravelTarget(bot, step) : std::string()).Emit();

    // A turn-in must not be dropped. If the objectives are still pending, rewind to the
    // objective step and retry; if they are done, keep walking to the giver (bounded).
    //
    // The travel clock never ends a turn-in: its walk *is* the TurnInTimeout budget
    //, so a spent travel clock on one of those steps falls through.
    if (!travel && step.Action == BotGuideAction::TurnIn && step.QuestId)
    {
        QuestStatus const status = bot->GetQuestStatus(step.QuestId);
        if (status == QUEST_STATUS_INCOMPLETE && RewindToQuestObjectives(bot, state, step.QuestId))
            return;
        if (state.Halted)
            return;     // the rewind's own give-up stopped the bot

        if (status == QUEST_STATUS_COMPLETE)
        {
            if (state.RetryQuestId != step.QuestId)
            {
                state.RetryQuestId = step.QuestId;
                state.RetryCount = 0;
            }

            if (state.RetryCount < MAX_TURNIN_TRIES)
            {
                ++state.RetryCount;
                RefreshStepBudget(state, getMSTime());
                GuideEv("cursor", "rewound", bot, state).Str("result", "retry").Str("reason", "turn_in").UInt("quest", step.QuestId).UInt("attempt", state.RetryCount).Emit();
                return;
            }

            // Retries spent and the ender still never took the quest: find out why and ledger it.
            std::string detail;
            char const* const reason = DiagnoseTurnInFailure(bot, step.QuestId, detail);
            RecordProblem(bot, state, step.QuestId, reason, detail);
            FailStep(bot, state, step.QuestId, reason,
                "turn-in not accepted after " + std::to_string(MAX_TURNIN_TRIES) + " tries: " + detail);
            return;
        }
    }

    // No credit came while the quest has an earlier leg to do first: the bot goes back to it.
    if (!travel && RewindUncreditedStep(bot, state, step.QuestId ? step.QuestId : ResolveStepQuest(state, step), STOP_STEP_TIMEOUT))
        return;

    // An objective step that burned its whole budget *in place* without crediting its quest
    // (its objective type has no handler, or credit never arrived for one that does). Only
    // the interaction clock reaches this: a walk that never delivered the bot says nothing
    // about whether the objective can be credited.
    if (!travel && step.QuestId
        && (step.Action == BotGuideAction::Objective || step.Action == BotGuideAction::Complete
            || step.Action == BotGuideAction::Collect || step.Action == BotGuideAction::Click
            || step.Bound)     // A bound row is its step's objective
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
    {
        char const* const recorded = RecordObjectiveDefect(bot, state, step.QuestId,
            " after " + std::to_string(timeout) + " ms");
        std::string const progress = DescribeCreditProgress(bot, step.QuestId,
            state.ProgressQuestId == step.QuestId ? state.LastObjectiveCreditMs : 0);
        FailStep(bot, state, step.QuestId, recorded ? recorded : PROBLEM_OBJECTIVE_NO_CREDIT,
            DescribeQuestProgress(bot, step.QuestId) + " after "
            + std::to_string(timeout) + " ms in place"
            + (progress.empty() ? std::string() : " (" + progress + ")")
            + (state.NoCoordinateStep == state.Step ? " (the step has no usable coordinate: it waited for the credit)" : ""));
        return;
    }

    // The walk's budget expired on a quest step: its target could not be reached in this
    // data/path - `objective_unreachable`, not `objective_no_credit`.
    if (travel && step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
    {
        std::string detail = DescribeQuestProgress(bot, step.QuestId)
            + " after " + std::to_string(timeout) + " ms of travel: the bot never came into range of what the step walks to";
        if (step.HasCoordinate())
            detail += "; " + DescribeTravelTarget(bot, step);

        RecordProblem(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNREACHABLE, detail);
        FailStep(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNREACHABLE, detail);
        return;
    }

    // The same walk budget expired on an *accept* step: the quest never entered the log
    //. The row names the giver the step walks to and how far it still was.
    if (travel && step.QuestId && step.Action == BotGuideAction::Accept
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_NONE)
    {
        uint32 const giver = sBotGuideMgr->GetQuestStarter(step.QuestId);
        std::string detail = "the accept never happened after " + std::to_string(timeout)
            + " ms of travel: the quest never entered the log";
        if (giver)
        {
            CreatureTemplate const* const giverInfo = sObjectMgr->GetCreatureTemplate(giver);
            detail += "; giver " + std::to_string(giver) + " '"
                + ((giverInfo && !giverInfo->Name.empty()) ? giverInfo->Name : "?") + "'";
            float gx = 0.0f;
            float gy = 0.0f;
            float gz = 0.0f;
            if (FindCreatureSpawn(bot, giver, gx, gy, gz))
                detail += " has a spawn at (" + std::to_string(int32(gx)) + ", " + std::to_string(int32(gy))
                    + ") on map " + std::to_string(uint32(bot->GetMapId())) + ", "
                    + std::to_string(uint32(bot->GetDistance(gx, gy, gz))) + " yd from the bot"
                    + (GetPhasedSpawnInfo("creature", giver).Unphased ? "" : " (no spawn in the default phase)");
        }
        if (step.HasCoordinate())
            detail += "; " + DescribeTravelTarget(bot, step);

        RecordProblem(bot, state, step.QuestId, PROBLEM_ACCEPT_UNREACHED, detail);
        FailStep(bot, state, step.QuestId, PROBLEM_ACCEPT_UNREACHED, detail);
        return;
    }

    // Any other spent budget. The reason is the ledger key this step entry already recorded
    // (an `accept_refused` giver, a `no_ender` turn-in, ...), else the clock's own.
    char const* reason = travel ? STOP_TRAVEL_TIMEOUT : STOP_STEP_TIMEOUT;
    std::string recordedKey;
    if (state.ProblemStep == state.Step && !state.ProblemKeys.empty())
        recordedKey = *state.ProblemKeys.begin();
    if (!recordedKey.empty())
        reason = recordedKey.c_str();
    else if (state.NoCoordinateStep == state.Step)
        reason = STOP_NO_COORDINATE;

    std::string detail = std::string(travel ? "travel" : "interaction") + " budget of " + std::to_string(timeout)
        + " ms spent at step " + std::to_string(state.Step) + " (" + ActionName(step.Action) + ")";
    if (state.NoCoordinateStep == state.Step)
        detail += "; the step has no usable coordinate and its credit never came";
    if (!state.DiagReason.empty())
        detail += "; last: " + state.DiagReason;
    if (step.HasCoordinate())
        detail += "; " + DescribeTravelTarget(bot, step);
    FailStep(bot, state, 0, reason, detail);
}

void BotQuestMgr::MoveToResolved(Player* bot, State& state, BotGuideStep const& step, uint32 npcId)
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        DryStandPoint(bot, state, x, y, z);
        WalkToTarget(bot, state, x, y, z);
        return;
    }

    // No coordinate on this step at all. Zygor puts the coordinate on a sibling row
    // (the `talk`/`kill` leg of the same group), and the compiled route keeps that
    // shape: 1 455 of the imported `accept` steps and 1 449 `turnin` steps carry no
    // coordinate. The giver/ender the caller resolved is still an NPC with a spawn in
    // the world, so that spawn is the target the step means - walking to it is what
    // lets the quest be taken, or a COMPLETE quest be handed in. Skipping instead left
    // the quest NONE behind an `accept` (its successors are the ledger's
    // `prereq_missing` cascade) or COMPLETE forever in front of the next `accept`
    // (the same cascade one link later: quests 187/195/196 in Northern Stranglethorn).
    if (npcId && FindCreatureSpawn(bot, npcId, x, y, z))
    {
        // Deliberately silent: the caller already logged *why* this step is walking
        // ("giver ... not in range", "no creature ... within 120 yd") with a stable
        // reason, and DiagStep's throttle is keyed by (step, reason) - a second,
        // different reason on the same step would alternate with the caller's and
        // log both lines every tick the walk takes.
        DryStandPoint(bot, state, x, y, z);
        WalkToTarget(bot, state, x, y, z);
        return;
    }

    // Nothing to walk to. Most such lines wait for a credit the world gives
    // where the bot already is (`Watch the dialogue |q 86850/2`, `Travel to Quel'Danas
    // |q 88719/2`): the step is satisfied - and the cursor seeks past it - once that credit
    // lands. Until then it waits within the step's interaction budget, then the relog
    // retry, then the stop. It is never advanced uncredited.
    state.NoCoordinateStep = state.Step;
    uint32 const questId = step.QuestId ? step.QuestId : ResolveStepQuest(state, step);
    if (questId && IsStepSatisfied(bot, step, questId))
    {
        BOT_QUEST_DIAG(bot, state, "no usable coordinate, but the step's credit landed; advancing");
        Advance(bot, state);
        return;
    }
    BOT_QUEST_DIAG(bot, state, "no usable coordinate to travel to; waiting for the step's credit");
}

bool BotQuestMgr::FindCreatureSpawn(Player* bot, uint32 entry, float& x, float& y, float& z)
{
    return FindCreatureSpawnNear(bot->GetMapId(), entry, bot->GetPositionX(), bot->GetPositionY(), x, y, z);
}

bool BotQuestMgr::FindCreatureSpawnNear(uint32 mapId, uint32 entry, float fromX, float fromY,
    float& x, float& y, float& z, State const* skipEmptied)
{
    bool found = false;
    float nearest = 0.0f;
    for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
    {
        if (spawn.Map != mapId)
            continue;

        // A spawn this step's item hunt has already emptied is
        // not a destination any more - the hunt wants the entry's *next* spawn.
        if (skipEmptied && IsEmptiedHuntSpawn(*skipEmptied, spawn.X, spawn.Y, spawn.Z))
            continue;

        float const dx = spawn.X - fromX;
        float const dy = spawn.Y - fromY;
        float const distance = dx * dx + dy * dy;
        if (found && distance >= nearest)
            continue;

        // The spawn point's own Z is the spawn's: a creature can stand on a ledge the
        // guide point's terrain sample does not know about.
        x = spawn.X;
        y = spawn.Y;
        z = spawn.Z;
        nearest = distance;
        found = true;
    }

    return found;
}

bool BotQuestMgr::IsEmptiedHuntSpawn(State const& state, float x, float y, float z)
{
    // The points stored are the `creature` row's own coordinates, so the same
    // spawn always resolves to the same numbers; the tolerance is float slack
    // (and covers a corpse mapped back to its spawn from a few yards away).
    for (State::HuntSpawnPoint const& spawn : state.HuntEmptiedSpawns)
        if (std::fabs(spawn.X - x) < 1.0f && std::fabs(spawn.Y - y) < 1.0f && std::fabs(spawn.Z - z) < 2.0f)
            return true;

    return false;
}

void BotQuestMgr::RememberEmptiedHuntSpawnPoint(State& state, float x, float y, float z)
{
    if (IsEmptiedHuntSpawn(state, x, y, z))
        return;

    state.HuntEmptiedSpawns.push_back({ x, y, z, getMSTime() });
}

void BotQuestMgr::RememberEmptiedHuntSpawn(Player* bot, State& state, uint32 entry, float x, float y, float z)
{
    // Map the corpse back to the spawn it came from: the hunt's next pass must
    // skip the *spawn*, wherever the creature happened to stand when it died.
    float spawnX = 0.0f;
    float spawnY = 0.0f;
    float spawnZ = 0.0f;
    if (FindCreatureSpawnNear(bot->GetMapId(), entry, x, y, spawnX, spawnY, spawnZ))
        RememberEmptiedHuntSpawnPoint(state, spawnX, spawnY, spawnZ);
    else
        RememberEmptiedHuntSpawnPoint(state, x, y, z);   // no spawn row (a summon): the spot itself
}

bool BotQuestMgr::HuntSpawnUnreached(Player* bot, State& state, float x, float y, float z)
{
    constexpr uint32 NO_PROGRESS_MS = 30000;    // a detour leads away for a while; the walk's own stall handling comes later
    constexpr float PROGRESS_YD = 1.0f;
    uint32 const now = getMSTime();
    float const distance = bot->GetExactDist(x, y, z);
    State::HuntSpawnPoint& goal = state.HuntGoal;
    if (std::fabs(goal.X - x) >= 1.0f || std::fabs(goal.Y - y) >= 1.0f || std::fabs(goal.Z - z) >= 2.0f || !state.HuntGoalBestMs
        || distance < state.HuntGoalBest - PROGRESS_YD || bot->IsInCombat() || bot->HasUnitState(UNIT_STATE_CASTING))
    {
        goal = { x, y, z, 0 };
        state.HuntGoalBest = distance;
        state.HuntGoalBestMs = now ? now : 1;
        return false;
    }
    if (getMSTimeDiff(state.HuntGoalBestMs, now) < NO_PROGRESS_MS)
        return false;
    state.HuntGoalBestMs = 0;
    return true;
}

bool BotQuestMgr::NextObjectSourceSpawn(Player* bot, State& state, std::vector<uint32> const& entries, float& x, float& y, float& z)
{
    // The objects this near are loaded and were searched already: a spawn point here stands empty.
    constexpr float SEARCHED_RANGE = 100.0f;
    // One found empty this long ago has likely respawned.
    constexpr uint32 RESPAWN_MS = 5 * MINUTE * IN_MILLISECONDS;
    std::erase_if(state.HuntEmptiedSpawns, [now = getMSTime()](State::HuntSpawnPoint const& spawn) { return getMSTimeDiff(spawn.Ms, now) >= RESPAWN_MS; });
    bool found = false;
    float nearest = 0.0f;
    for (uint32 const entry : entries)
        for (BotWorldIndex::SpawnPos const& spawn : BotWorldIndex::GameObjectSpawns(entry))
        {
            if (spawn.Map != bot->GetMapId() || IsEmptiedHuntSpawn(state, spawn.X, spawn.Y, spawn.Z))
                continue;
            float const distance = bot->GetExactDist(spawn.X, spawn.Y, spawn.Z);
            if (distance <= SEARCHED_RANGE)
            {
                RememberEmptiedHuntSpawnPoint(state, spawn.X, spawn.Y, spawn.Z);
                continue;
            }
            if (found && distance >= nearest)
                continue;
            x = spawn.X;
            y = spawn.Y;
            z = spawn.Z;
            nearest = distance;
            found = true;
        }
    if (!found)
        state.HuntEmptiedSpawns.clear();    // every one was visited: the first of them are restocked, the round starts over
    return found;
}

bool BotQuestMgr::FindGameObjectSpawn(Player* bot, uint32 entry, float& x, float& y, float& z)
{
    // The gameobject twin of FindCreatureSpawn, and for the same reason: a `click`
    // step may carry no coordinate of its own - the compiler copies the guide
    // block's point onto it, but a block whose lines have no `|goto` leaves none -
    // and the object's own spawn is the only destination left. The spawns come
    // from the startup index (BotWorldIndex).
    bool found = false;
    float nearest = 0.0f;
    for (BotWorldIndex::SpawnPos const& spawn : BotWorldIndex::GameObjectSpawns(entry))
    {
        if (spawn.Map != bot->GetMapId())
            continue;

        float const dx = spawn.X - bot->GetPositionX();
        float const dy = spawn.Y - bot->GetPositionY();
        float const distance = dx * dx + dy * dy;
        if (found && distance >= nearest)
            continue;

        x = spawn.X;
        y = spawn.Y;
        z = spawn.Z;
        nearest = distance;
        found = true;
    }

    return found;
}

bool BotQuestMgr::RecordProblem(Player* bot, State& state, uint32 questId, char const* reason,
    std::string const& detail)
{
    if (!bot || !reason || !*reason)
        return false;

    // The controller retries the current step every ACTION_INTERVAL_MS, so a
    // defect that is re-detected on every tick must count once per step entry,
    // not four times a second. Keyed by reason, because one step can hit several
    // distinct defects (an item objective with no drop source that then also
    // earns no credit within its budget).
    if (state.ProblemStep != state.Step)
    {
        state.ProblemStep = state.Step;
        state.ProblemKeys.clear();
    }

    uint8 const race = uint8(bot->GetRace());
    uint8 const botClass = uint8(bot->GetClass());

    if (!state.ProblemKeys.insert(reason).second)
        // Already handed to the ledger while the cursor has been on this step - and
        // which row that produced is the ledger's answer, not this call's, because
        // the send can have been refused (an auto-pushed quest, `Bot.Questing.
        // LogProblems = 0`). The give-up paths act on it.
        return sBotMgr->HasQuestProblem(questId, reason, race, botClass);

    bool firstSighting = false;
    bool const recorded = sBotMgr->RecordQuestProblem(questId, reason, detail, race, botClass,
        state.Route ? state.Route->Key : std::string(), state.Step, "quest", &firstSighting);
    GuideEv("quest", "problem", bot, state).UInt("quest", questId).Str("reason", reason).Str("problem_type", "quest")
        .Str("detail", detail).Bool("recorded", recorded).Bool("first_sighting", firstSighting).Emit();
    return recorded;
}

char const* BotQuestMgr::RecordObjectiveDefect(Player* bot, State& state, uint32 questId, std::string const& outcome)
{
    std::string const unhandled = DescribeUnhandledObjectives(bot, questId);
    if (!unhandled.empty())
        return RecordProblem(bot, state, questId, PROBLEM_OBJECTIVE_UNHANDLED, unhandled)
            ? PROBLEM_OBJECTIVE_UNHANDLED : nullptr;

    // "objective total 0 at the give-up after 3 rewind(s)" does not say which objective
    // or why the bot could not credit it. When the objective is one no client could
    // deliver (unspawned, nothing credits it - 26674's 315, 26720's 43860, 26777's
    // 43930), that *is* the defect, and the row has to carry it: it is the only row a
    // quest whose item-use step has no target ever produces.
    std::string detail = DescribeQuestProgress(bot, questId) + outcome;
    // An objective that is gaining credit reports its progress, not a missing source.
    if (std::string const progress = DescribeCreditProgress(bot, questId,
            state.ProgressQuestId == questId ? state.LastObjectiveCreditMs : 0); !progress.empty())
        detail += "; credit arrives but too slowly: " + progress;
    if (std::string const credit = DescribeObjectiveCredit(bot, questId); !credit.empty())
        detail += "; " + credit;

    return RecordProblem(bot, state, questId, PROBLEM_OBJECTIVE_NO_CREDIT, detail)
        ? PROBLEM_OBJECTIVE_NO_CREDIT : nullptr;
}

void BotQuestMgr::DoGoto(Player* bot, State& state, BotGuideStep const& step)
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
    {
        BOT_QUEST_DIAG(bot, state, "goto coordinate could not be resolved");
        FailStep(bot, state, 0, STOP_GOTO_UNRESOLVED, "the goto step's coordinate could not be resolved on map "
            + std::to_string(bot->GetMapId()) + (step.GuideText.empty() ? std::string() : ": `" + step.GuideText + "`"));
        return;
    }

    // One arrival test, the mover's (BotTravelMgr::InReach: within BOT_ARRIVE_RANGE in 2D and on the floor, never
    // in the air), on the floor the walk reaches. Zygor measures a goto on the client's map, in 2D; a point whose
    // resolved floor is not the one a player stands on there is reached on the floor a walk there ends on - the navmesh
    // floor at (x, y) nearest the resolved z (BotTravelMgr::WalkFloorZ). The Stormwind flight master's tower (the `fpath`
    // step after Dungar Longdrink 352) can resolve to the terrain at z 98.3 under the tower top at z 109.6, which carries no
    // navmesh polygon: the top is that floor. A cave under the point or a deck over it is a floor farther from the resolved
    // z than the point's own, so it never counts. The floor is read near the point only (it costs a few height probes).
    // It is read once per step and coordinate (State::GotoFloorCache), not every tick.
    constexpr float GOTO_FLOOR_READ_YD = 40.0f;
    float floorZ = z;
    State::GotoFloor& cache = state.GotoFloorCache;
    if (cache.Step != state.Step || cache.X != x || cache.Y != y || cache.Z != z)
        cache.Step = UINT32_MAX;
    if (cache.Step != UINT32_MAX)
        floorZ = cache.FloorZ;
    else if (bot->GetExactDist2d(x, y) <= GOTO_FLOOR_READ_YD)
    {
        floorZ = BotTravelMgr::WalkFloorZ(bot, x, y, z);
        cache = State::GotoFloor{ state.Step, x, y, z, floorZ };
    }
    if (BotTravelMgr::InReach(bot, x, y, floorZ, BOT_ARRIVE_RANGE))
    {
        BOT_QUEST_DIAG(bot, state, "arrived at the guide point");
        if (std::fabs(floorZ - z) > BotTravelMgr::FLOOR_YD)
            state.EvDoneWhy = "arrived_on_walk_floor";
        Advance(bot, state);
        return;
    }

    // The walk arrives by the same test (MoveToArriving's Horizontal metric), so no band is left where this step walks and
    // the mover holds.
    MoveToArriving(bot, state, x, y, floorZ, BOT_ARRIVE_RANGE, /*allowFly*/ true, "quest", nullptr, BotArriveMetric::Horizontal);
}

bool BotQuestMgr::ResolveTravelTarget(Player* bot, State& state, BotGuideStep const& step, float& x, float& y, float& z) const
{
    // An accept row sent on to its creature starter's spawn ends its trip there, not at the row's point.
    if (step.Action == BotGuideAction::Accept && AcceptStarterSpawnHolds(bot, state)
        && &step == &state.Route->Steps[state.Step])
    {
        x = state.AcceptStarterSpawnX;
        y = state.AcceptStarterSpawnY;
        z = state.AcceptStarterSpawnZ;
        return true;
    }

    // A `|noway` hop: the arrival is the coordinate of the next step that has
    // one, not the hop's own guide point (which is the flight master or vehicle
    // it starts from). Bounded to a few steps so a guide full of travel notes
    // cannot walk the whole route looking for a coordinate.
    if (step.NoWalk && state.Route)
    {
        uint32 const limit = std::min<uint32>(state.Step + 8, uint32(state.Route->Steps.size()));
        for (uint32 i = state.Step + 1; i < limit; ++i)
        {
            BotGuideStep const& next = state.Route->Steps[i];
            if (!next.HasCoordinate())
                continue;

            if (sBotGuideMgr->ResolveCoordinate(bot, next, x, y, z))
                return true;
            break;
        }
    }

    if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        return false;

    // An `accept` the guide names no giver or place for (`accept The War Within##78713`, Zygor's "you will
    // automatically accept this quest") was located on the quest's POI - where the quest sends the player (Silithus),
    // not where it is taken. Its giver's nearest spawn on the bot's map (Thrall 221949 in Orgrimmar) is the trip's end.
    if (step.Action == BotGuideAction::Accept && step.LocSource == BotGuideLocSource::Poi && step.QuestId && !step.NpcId)
    {
        BotCreatureSpawnPoint const* best = nullptr;
        float bestD = 0.0f;
        for (uint32 entry : sBotGuideMgr->GetQuestStarters(step.QuestId))
            for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
            {
                if (spawn.Map != bot->GetMapId())
                    continue;
                float const d = bot->GetExactDist2d(spawn.X, spawn.Y);
                if (!best || d < bestD)
                {
                    best = &spawn;
                    bestD = d;
                }
            }
        if (best)
        {
            x = best->X;
            y = best->Y;
            z = best->Z;
            return true;
        }
    }

    // An accept whose starter spawn stands inside the reach of a creature far above the bot goes to the other starter
    // spawn DoAccept takes instead (AvoidThreatenedStarter). So does the quest-less `talk` row greeting that accept's
    // starter in the same guide step (`talk Wrathion` before `accept 66044`): its trip is the walk to the giver.
    uint32 acceptQuest = step.Action == BotGuideAction::Accept ? step.QuestId : 0;
    if (step.Action == BotGuideAction::Talk && step.NpcId && !step.QuestId && state.Route)
        for (uint32 i = state.Step + 1; i < state.Route->Steps.size() && state.Route->Steps[i].Order == step.Order; ++i)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            std::vector<uint32> const& starters = sBotGuideMgr->GetQuestStarters(row.QuestId);
            if (row.Action == BotGuideAction::Accept && row.QuestId && std::ranges::find(starters, step.NpcId) != starters.end())
            {
                acceptQuest = row.QuestId;
                break;
            }
        }
    if (acceptQuest && bot->GetQuestStatus(acceptQuest) == QUEST_STATUS_NONE)
    {
        BotStarterChoice choice;
        std::string skipped;
        // The giver DoAccept drives: the row's npc, else the last interaction (the greeting `talk` row's npc).
        uint32 const giver = step.NpcId ? step.NpcId : step.Action == BotGuideAction::Accept ? state.LastInteractNpcId : 0;
        if (AvoidThreatenedStarter(bot, acceptQuest, giver, choice, skipped))
        {
            if (state.StarterSkippedStep != state.Step)
            {
                state.StarterSkippedStep = state.Step;
                GuideEv("quest", "starter_skipped", bot, state).UInt("quest", acceptQuest).Str("action", ActionName(step.Action))
                    .UInt("entry", choice.Entry).UInt("spawn", uint32(choice.Spawn.SpawnId)).Str("detail", skipped).Emit();
            }
            x = choice.Spawn.X;
            y = choice.Spawn.Y;
            z = choice.Spawn.Z;
            return true;
        }
    }

    // A turn-in whose point no ender spawns at goes to the ender's nearest spawn (TurnInEnderSpawnAwayFromPoint).
    uint32 ender = 0;
    bool gameObjectEnder = false;
    if (TurnInEnderSpawnAwayFromPoint(bot, step, x, y, z, ender, gameObjectEnder))
        return true;

    // An accept only gameobjects start, none of them at the point, goes to the nearest one's spawn.
    if (AcceptObjectSpawnAwayFromPoint(bot, step, x, y, z))
        return true;

    // A kill row credited by a spell click goes to the clicked creature's spawn (SpellClickSpawnAwayFromPoint).
    if (SpellClickSpawnAwayFromPoint(bot, step, x, y, z))
        return true;

    // A click step's trip goes to the object's own spawn when one stands at the guide point (SnapClickPointToSpawn).
    SnapClickPointToSpawn(bot, step, x, y, z);
    return true;
}

void BotQuestMgr::CloseTripEvent(Player* bot, State& state, char const* outcome, std::string_view detail)
{
    TravelHost host(*this, bot, state);
    sBotTravelMgr->CloseTrip(bot, state.Trip, host, outcome, detail);
}

void BotQuestMgr::ClearTravelPlan(State& state)
{
    // Any trip still open ends here (a goal change, a halt, a step that moved on): the paths that know why close it first.
    TravelHost host(*this, nullptr, state);
    sBotTravelMgr->ClearTrip(state.Trip, host);
}

bool BotQuestMgr::UpdateTravelPlan(Player* bot, State& state)
{
    TravelHost host(*this, bot, state);
    return sBotTravelMgr->UpdateTrip(bot, state.Trip, host);
}

// A route whose content is on another map: get the bot to that map before any of
// the route's steps run. The trip is a routed trip to the current step's world
// point, and the controller returns to this function every tick until the bot
// stands on the step's map.
bool BotQuestMgr::UpdateRouteTravel(Player* bot, State& state, uint32 now)
{
    BotPerf::Scope const perfScope(BotPerf::Id::QuestRouteTravel);
    // The trip's target is the CURRENT step's map and point (per-step gate), not the route's majority map.
    uint32 const tgtMap = StepTargetMap(state.Route, state.Step);
    if (!state.Route || tgtMap == BotGuideRoute::MAP_UNKNOWN || OnStepMap(bot, tgtMap)
        || QuestNpcBesideBot(bot, state.Route->Steps[state.Step]))
    {
        state.RouteTravelActive = false;
        return false;
    }

    // A seated bot plans no trip (StartStepTravel's rule): 79620 credits 26320 over Ironclad Cove, three
    // seconds before the Vision of the Past sets its passenger down at the entrance, and the next row's cross-map trip
    // was planned from the cove, seated. The ride's end is where the trip starts.
    if (bot->GetVehicle())
    {
        RefreshStepBudget(state, now);
        return true;
    }

    // A step on another map whose way in is the guide's `|walk` chain before it is walked in from the chain's
    // first row (RewindToWalkInChain), not routed to the portal edge's source. Before a trip is planned only.
    if (!state.Trip.Mode && state.Step < state.Route->Steps.size()
        && RewindToWalkInChain(bot, state, state.Route->Steps[state.Step]))
        return false;

    // Give up on this guide and follow one on the bot's own map instead (the
    // pre-cross-map-travel rule): a bot must not walk after coordinates it can
    // never reach. `why` is what the ledger records, so the missing mode is
    // visible as work rather than as a silent stall.
    auto abandon = [&](std::string const& why)
    {
        if (!state.RouteTravelLogMs || now - state.RouteTravelLogMs > TRAVEL_PLAN_LOG_INTERVAL_MS)
        {
            state.RouteTravelLogMs = now;
            BotEvent("Travel", "plan", "no_travel_mode").Bot(bot).UInt("map", tgtMap)
                .Str("guide", state.Route->Key).Str("why", why).Emit();
            RecordProblem(bot, state, 0, PROBLEM_NO_TRAVEL_MODE, why);
        }

        state.RouteTravelActive = false;
        state.RouteTravelFailures = 0;
        state.TravelCheckStep = UINT32_MAX;

        // The refused guide is excluded for the session, and a
        // reselection that lands on the same key parks instead of looping.
        if (std::find(state.RefusedRoutes.begin(), state.RefusedRoutes.end(), state.Route->Key) == state.RefusedRoutes.end())
            state.RefusedRoutes.push_back(state.Route->Key);
        sBotGuideMgr->NoteTravelRefused(bot->GetGUID(), tgtMap);   // The whole map, not just this guide

        BotGuideRoute const* onMap = SelectRouteFor(bot, state, state.RefusedRoutes);
        if (onMap && onMap->Key == state.Route->Key)
            onMap = nullptr;
        if (onMap)
        {
            TouchRouteHist(bot, state, now);
            WriteRouteExit(bot->GetGUID(), state, "travel_reselect", onMap->Key);
            state.Route = onMap;
            state.Step = 0;
            state.StepAttempts = 0;   // A new route pass has no failed step
            state.FailStepIndex = UINT32_MAX;
            RefreshStepBudget(state, now);
            state.CurrentQuest = 0;
            state.CursorDirty = true;
            state.GivenUpQuests.clear();
            state.PrereqRewound.clear();

            // SelectRoute may hand back another OFF-map guide (Westfall
            // for a bot on Pandaria). Its step must not run here - the step's
            // travel would price map 0's point on map 870 and fly off the
            // continent into fatigue - so hold this tick: the off-map check in
            // UpdateBot starts the new route's own trip on the next one.
            uint32 const newMap = StepTargetMap(state.Route, state.Step);
            if (newMap != BotGuideRoute::MAP_UNKNOWN && !OnStepMap(bot, newMap))
                return true;
        }

        else
        {
            // Nothing on the bot's own map either: park rather than run the
            // off-map route's coordinates on this map.
            state.Finished = true;
            GuideEv("cursor", "finished", bot, state).Str("result", "parking").Str("why", "no_route_reachable").UInt("map", bot->GetMapId())
                .UInt("level", bot->GetLevel()).Emit();
            return true;
        }

        return false;
    };

    // A trip already under way owns the movement. A plan for the route's map ends
    // a *trip*, not a step (`CancelTravelPlan` does not advance the cursor), so
    // the arrival check below decides what happens once it is gone.
    if (state.Trip.Mode)
    {
        state.ShortTeleport = false;
        if (UpdateTravelPlan(bot, state))
            return true;

        // The plan is gone and the bot is not on the route's map: it landed
        // nowhere (a trip that could not be started, or one that was held too
        // long). One retry is reasonable - a pier whose transport is on its other
        // map, a portal in a phase - but a trip that cannot be made must not
        // restart forever.
        // A trip the bot's own Blink ended is no such trip: it is planned again from the landing.
        if (bot->GetMapId() != tgtMap && !state.ShortTeleport && ++state.RouteTravelFailures >= MAX_ROUTE_TRAVEL_ATTEMPTS)
            return abandon("the trip to map " + std::to_string(tgtMap) + " failed "
                + std::to_string(state.RouteTravelFailures) + " time(s); no travel mode completes it");
    }

    if (bot->GetMapId() == tgtMap)
    {
        // The trip can still be in the air: a flight the plan started may have
        // more hops left on the map it just crossed onto (and a plan that was
        // dropped when its flight master fell off the bot's map leaves that
        // flight running). A flight generator owns the *active* movement slot, so
        // a step that starts issuing its own moves now would replace it and drop
        // the bot out of the sky - hold the route until it lands.
        if (!bot->m_taxi.empty() || bot->IsBeingTeleported())
        {
            RefreshStepBudget(state, now);
            return true;
        }

        state.RouteTravelActive = false;
        state.RouteTravelFailures = 0;
        RefreshStepBudget(state, now);
        state.TravelCheckStep = UINT32_MAX;      // check the route's first step from here
        BotEvent("Travel", "executor", "map_arrived").Bot(bot).Str("via", "guide").UInt("map", tgtMap)
            .Str("guide", state.Route->Key).Emit();
        return false;
    }

    // A Hearthstone taken for a missing route holds the trip until it lands: no replan and no movement while it is cast
    // or the teleport is in flight.
    if (bot->FindCurrentSpellBySpellId(BotIds::HEARTHSTONE_SPELL) || bot->IsBeingTeleported())
    {
        RefreshStepBudget(state, now);
        return true;
    }

    // The router plans the whole trip to the step's world point (`bot_stopped` 'route' when it finds none).
    BotGuideStep const& step = state.Route->Steps[state.Step];
    WorldLocation const dest(tgtMap, step.WorldX, step.WorldY, 0.0f);
    BotRouterResult const r = PlanRoute(bot, state, dest);
    if (!r.Found || r.Hops.empty())
    {
        // The teleport that took the bot off the row's map also credited the row (a portal's click): it is done, and
        // no way back to it is needed.
        if (step.Bound && IsBoundStepDone(bot, step))
        {
            state.RouteTravelActive = false;
            state.RouteTravelFailures = 0;
            state.TravelCheckStep = UINT32_MAX;
            Advance(bot, state);
            return true;
        }
        // A quest row in a dungeon or raid the bot is not running, with no way in: the quest is given up for this pass
        // and the route goes on with the rows after it.
        if (step.QuestId && InstanceOutOfReach(bot, tgtMap))
        {
            GiveUpInstanceContent(bot, state, step.QuestId, tgtMap, "no_route");
            state.RouteTravelActive = false;
            state.RouteTravelFailures = 0;
            state.TravelCheckStep = UINT32_MAX;
            AdvancePastQuest(bot, state, step.QuestId, "given_up");
            return true;
        }
        // A script can still move the bot off its map: the credit that opened this step may have started a scene whose
        // end teleports the player, or queued a delayed teleport. The router has no edge for it, so the step waits a
        // bounded time for the move and the stop below applies once the window ends.
        if (bot->GetSceneMgr().GetActiveSceneCount() > 0 || (state.EvStepOpenMs && int32(now - state.EvStepOpenMs) >= 0 && now - state.EvStepOpenMs < PENDING_MOVE_HOLD_MS))
        {
            if (state.MoveHoldEventKey != state.EvStepOpenMs)
            {
                state.MoveHoldEventKey = state.EvStepOpenMs;
                BotEvent("Travel", "plan", "held").Bot(bot).Str("why", "pending_teleport").UInt("map", bot->GetMapId())
                    .UInt("to_map", tgtMap).UInt("window_ms", PENDING_MOVE_HOLD_MS).UInt("scenes", bot->GetSceneMgr().GetActiveSceneCount()).Emit();
            }
            RefreshStepBudget(state, now);
            return true;
        }
        if (HearthForNoRoute(bot, state, dest))
        {
            RefreshStepBudget(state, now);
            return true;
        }
        if (LeaveRouteForPrerequisite(bot, state))
            return true;
        StopForRoute(bot, state, "no_route", Trinity::StringFormat("from map {} ({:.0f}, {:.0f}) to map {} ({:.0f}, {:.0f}) for guide '{}' step {}: the router finds no route",
            bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), tgtMap, step.WorldX, step.WorldY, state.Route->Key, state.Step));
        return true;
    }
    TravelHost host(*this, bot, state);
    sBotTravelMgr->StartTrip(bot, state.Trip, host, "cross", dest, step.LocUiMap, step.TravelCfg, step.NoTravel, r, /*forRoute*/ true);
    return true;
}

namespace
{
    /// A plan of one walk hop shorter than this needs no trip: it is the step's own walk.
    constexpr float ROUTED_TRIP_MIN_YD = 30.0f;
}

void BotQuestMgr::CollectRouterParityTargets(std::vector<BotRouter::ParityTarget>& out) const
{
    std::lock_guard<std::shared_mutex> lock(_statesMutex);
    for (auto const& [guid, state] : _states)
    {
        Player* bot = ObjectAccessor::FindPlayer(guid);
        if (!bot || !bot->IsInWorld())
            continue;
        BotRouter::ParityTarget t;
        t.Bot = bot;
        if (state.Trip.Mode == uint8(BotTravelMode::Routed))
        {
            t.Map = state.Trip.Dest.GetMapId(); t.X = state.Trip.Dest.GetPositionX(); t.Y = state.Trip.Dest.GetPositionY();
            t.Z = state.Trip.Dest.GetPositionZ(); t.UiMap = state.Trip.DestUiMap;
            t.TravelCfg = state.Trip.TravelCfg; t.HasTravelCfg = true; t.NoTravel = state.Trip.NoTravel;
            t.Source = "trip";
        }
        else if (state.Route && state.Step < state.Route->Steps.size()
            && StepTargetMap(state.Route, state.Step) != BotGuideRoute::MAP_UNKNOWN)
        {
            BotGuideStep const& step = state.Route->Steps[state.Step];
            t.Map = StepTargetMap(state.Route, state.Step); t.X = step.WorldX; t.Y = step.WorldY; t.Z = 0.0f; t.UiMap = step.LocUiMap;
            t.TravelCfg = step.TravelCfg; t.HasTravelCfg = true; t.NoTravel = step.NoTravel;
            t.Source = "step";
        }
        else
            continue;
        out.push_back(std::move(t));
    }
}

bool BotQuestMgr::HearthForNoRoute(Player* bot, State& state, WorldLocation const& dest)
{
    constexpr float HOME_MIN_YD = 100.0f;           // a homebind beside the bot leaves it where it is
    if (!bot || !state.Route || (state.NoRouteHearthStep == state.Step && state.NoRouteHearthRoute == state.Route))
        return false;
    if (!bot->IsAlive() || bot->IsInCombat() || bot->GetVehicle() || bot->GetTransport() || bot->IsBeingTeleported())
        return false;
    WorldLocation const& home = bot->m_homebind;
    if (home.GetMapId() == bot->GetMapId() && bot->GetExactDist2d(home) < HOME_MIN_YD)
        return false;
    Item* stone = bot->GetItemByEntry(BotIds::HEARTHSTONE_ITEM);
    SpellInfo const* hearth = sSpellMgr->GetSpellInfo(BotIds::HEARTHSTONE_SPELL, DIFFICULTY_NONE);
    char const* skip = "";
    if (!stone || !hearth)
        skip = "no_item";
    else if (!bot->GetSpellHistory()->IsReady(hearth, stone->GetEntry()))
        skip = "cooldown";
    BotRouterResult homeRoute;
    if (!*skip)
    {
        BotGuideStep const* gstep = state.Step < state.Route->Steps.size() ? &state.Route->Steps[state.Step] : nullptr;
        BotRouterConfig cfg;
        cfg.CanFly = BotTravelMgr::CanFlyByTravel(bot);
        if (gstep)
            cfg.ApplyTravelCfg(gstep->TravelCfg, gstep->NoTravel);
        BotRouterPos const from{ home.GetMapId(), home.GetPositionX(), home.GetPositionY(), home.GetPositionZ(), 0 };
        BotRouterPos const to{ dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), gstep ? gstep->LocUiMap : 0u };
        homeRoute = sBotRouter->Plan(bot, from, to, cfg);
        if (!homeRoute.Found)
            skip = "no_route_from_home";
    }
    state.NoRouteHearthStep = state.Step;
    state.NoRouteHearthRoute = state.Route;
    SpellCastResult result = SPELL_FAILED_UNKNOWN;
    if (!*skip)
    {
        if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
            bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
        bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
        bot->StopMoving();
        result = bot->CastSpell(bot, BotIds::HEARTHSTONE_SPELL, CastSpellExtraArgs(TRIGGERED_NONE).SetCastItem(stone));
        if (result != SPELL_CAST_OK)
            skip = "cast_failed";
    }
    GuideEv("step", "no_route_hearth", bot, state).Str("result", *skip ? skip : "cast").UInt("cast_result", uint32(result))
        .UInt("home_map", home.GetMapId()).Real("home_x", home.GetPositionX()).Real("home_y", home.GetPositionY())
        .UInt("to_map", dest.GetMapId()).Real("to_x", dest.GetPositionX()).Real("to_y", dest.GetPositionY())
        .Bool("home_found", homeRoute.Found).UInt("home_hops", homeRoute.Hops.size()).Emit();
    return !*skip;
}

BotRouterResult BotQuestMgr::PlanRoute(Player* bot, State const& state, WorldLocation const& dest) const
{
    BotGuideStep const* gstep = state.Route && state.Step < state.Route->Steps.size() ? &state.Route->Steps[state.Step] : nullptr;
    bool const noTravel = gstep && RowNoTravelTo(bot, state, *gstep, dest);
    BotRouterResult r = sBotRouter->Reach(bot, dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(),
        gstep ? gstep->LocUiMap : 0u, gstep ? &gstep->TravelCfg : nullptr, noTravel);
    // The way back from a starter's spawn whose place the travel data has no exit from for this bot: one leg across the
    // map, which a bot that can fly flies, as it came.
    if (!r.Found && gstep && gstep->NoTravel && !noTravel && dest.GetMapId() == bot->GetMapId() && BotTravelMgr::CanFlyByTravel(bot))
    {
        BotRouterHop hop;
        hop.Kind = "walk";
        hop.Title = "walk";
        hop.Src = { bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() };
        hop.Dst = { dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ() };
        r.Found = true;
        r.Hops.assign(1, std::move(hop));
    }
    return r;
}

bool BotQuestMgr::RowNoTravelTo(Player const* bot, State const& state, BotGuideStep const& step, WorldLocation const& dest)
{
    constexpr float ROW_TARGET_YD = 250.0f;
    if (step.HasCoordinate() && step.HasMapId && step.MapId == dest.GetMapId()
        && dest.GetExactDist2d(step.WorldX, step.WorldY) > ROW_TARGET_YD)
        return false;
    return RowNoTravel(bot, state, step);
}

bool BotQuestMgr::RowForceWalk(Player const* bot, BotGuideStep const& step)
{
    return step.ForceWalk && (!step.HasMapId || step.MapId == bot->GetMapId());
}

bool BotQuestMgr::RowNoTravel(Player const* bot, State const& state, BotGuideStep const& step)
{
    if (!step.NoTravel)
        return false;
    if (state.Trip.Mode)
        return state.Trip.WalksOn(bot->GetMapId());
    // On another map the way is planned and flown as any other.
    if (step.HasMapId && step.MapId != bot->GetMapId())
        return false;
    if (state.Route && state.NoTravelLiftedRoute == state.Route)
    {
        if (!step.HasCoordinate() || !step.HasMapId || step.MapId != bot->GetMapId()
            || bot->GetExactDist2d(step.WorldX, step.WorldY) > BOT_NPC_SEARCH_RANGE)
            return false;
        state.NoTravelLiftedRoute = nullptr;
    }
    if (!state.Route || !step.HasCoordinate() || !step.HasMapId
        || bot->GetExactDist2d(step.WorldX, step.WorldY) <= BOT_NPC_SEARCH_RANGE)
        return true;
    for (uint32 i = std::min<uint32>(state.Step, uint32(state.Route->Steps.size())); i > 0; --i)
    {
        BotGuideStep const& row = state.Route->Steps[i - 1];
        if (row.Action != BotGuideAction::Accept || !row.QuestId || bot->GetQuestStatus(row.QuestId) == QUEST_STATUS_NONE)
            continue;
        if (!row.HasCoordinate() || !row.HasMapId || row.MapId != bot->GetMapId()
            || bot->GetExactDist2d(row.WorldX, row.WorldY) <= BOT_NPC_SEARCH_RANGE)
            return true;
        for (uint32 entry : sBotGuideMgr->GetQuestStarters(row.QuestId))
            for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(entry))
                if (spawn.Map == bot->GetMapId() && bot->GetExactDist2d(spawn.X, spawn.Y) <= BOT_NPC_SEARCH_RANGE)
                    return false;
        return true;
    }
    return true;
}

bool BotQuestMgr::RouterReachesRouteMap(Player* bot, BotGuideRoute const* route, uint32 fromStep, uint32 map) const
{
    if (!bot || !route)
        return false;
    // The route's first located step on that map (UpdateRouteTravel's target), from the cursor on.
    for (uint32 i = fromStep; i < route->Steps.size(); ++i)
    {
        BotGuideStep const& s = route->Steps[i];
        if (s.HasCoordinate() && s.HasMapId && s.MapId == map)
            return sBotRouter->Reach(bot, map, s.WorldX, s.WorldY, 0.0f, s.LocUiMap, &s.TravelCfg, s.NoTravel).Found;
    }
    return false;
}

void BotQuestMgr::StopForRoute(Player* bot, State& state, char const* reason, std::string const& detail)
{
    if (!bot || state.Halted)
        return;

    if (state.GoalTravelling)
    {
        ClearTravelPlan(state);
        state.GoalTravelFailure = Trinity::StringFormat("{}: {}", reason, detail);
        return;
    }

    ClearTravelPlan(state);
    if (RetryFromOutside(bot, state, 0, reason, detail))
        return;
    if (GiveUpCaughtUpQuest(bot, state, state.Route && state.Step < state.Route->Steps.size()
            ? ResolveStepQuest(state, state.Route->Steps[state.Step]) : 0, reason, detail))
        return;
    CloseAttemptEvent(state, "route_stop", reason);
    StopCombat(bot, state);
    state.Halted = true;
    state.RouteTravelActive = false;
    state.GrindStep = UINT32_MAX;

    bool const onStep = state.Route && state.Step < state.Route->Steps.size();
    uint32 const stepIndex = onStep ? state.Step : 0;
    uint32 const questId = onStep ? state.Route->Steps[stepIndex].QuestId : 0;
    // A released stop has its retry again (EnsureStarted reads 2 as a cleared stop).
    if (onStep && state.FailStepIndex == stepIndex && state.StepAttempts)
        state.StepAttempts = 2;
    if (state.Route)
        SaveRouteCursor(bot, state);

    std::string g = state.Route ? state.Route->Key : std::string(), r = reason, d = detail, b = GitRevision::GetHash();
    CharacterDatabase.EscapeString(g);
    CharacterDatabase.EscapeString(r);
    CharacterDatabase.EscapeString(d);
    CharacterDatabase.EscapeString(b);
    // The stop holds from `_stopped` on; the row is for the next boot.
    BotDb::Execute(Trinity::StringFormat(
        "REPLACE INTO bot_stopped (guid, kind, guide_key, step, quest_id, reason, detail, attempts, build, stopped_at) "
        "VALUES ({}, 'route', '{}', {}, {}, '{}', '{}', 1, '{}', NOW())",
        bot->GetGUID().GetCounter(), g, stepIndex, questId, r, d, b));
    {
        std::lock_guard<std::mutex> lock(_stopMutex);
        _stopped[bot->GetGUID()] = { state.Route ? state.Route->Key : std::string(), stepIndex, reason };
    }
    BotEvent("Pool", "park", "parked").Bot(bot).By("framework").Str("kind", "stop").Str("stop_kind", "route")
        .Str("guide", state.Route ? state.Route->Key : std::string()).UInt("step", stepIndex).Str("reason", reason)
        .Str("detail", detail).UInt("quest_id", questId).UInt("attempts", 1).Emit();
    BotEvent("Guide", "step", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("guide", state.Route ? state.Route->Key : std::string())
        .UInt("step", stepIndex).UInt("quest_id", questId).Str("reason", reason).Str("detail", detail).Str("then", "stop").Emit();

    std::lock_guard<std::mutex> lock(_stopMutex);
    _pendingLogouts.emplace_back(bot->GetGUID(), "route_stopped");
}

namespace
{
    /// The step's target when it rides the bot's own transport, in search range and visible
    /// to the bot (nullptr when the bot is on no transport): a creature or gameobject of the
    /// step's entry, or for an accept / turnin step a starter / ender of its quest. The grid
    /// search covers a transport's static passengers (its spawned crew), which are not in
    /// Transport::GetPassengers().
    WorldObject const* StepTargetOnTransport(Player const* bot, BotGuideStep const& step)
    {
        TransportBase const* const transport = bot->GetTransport();
        if (!transport)
            return nullptr;

        bool const accept = step.QuestId && step.Action == BotGuideAction::Accept;
        bool const turnIn = step.QuestId && step.Action == BotGuideAction::TurnIn;

        if (step.NpcId || accept || turnIn)
        {
            std::list<Creature*> creatures;
            bot->GetCreatureListWithEntryInGrid(creatures, step.NpcId, BOT_NPC_SEARCH_RANGE);
            for (Creature const* const c : creatures)
                if (c->GetTransport() == transport && bot->CanSeeOrDetect(c)
                    && (step.NpcId ? c->GetEntry() == step.NpcId : (accept ? c->hasQuest(step.QuestId) : c->hasInvolvedQuest(step.QuestId))))
                    return c;
        }
        if (step.GameObjectId || accept || turnIn)
        {
            std::list<GameObject*> objects;
            bot->GetGameObjectListWithEntryInGrid(objects, step.GameObjectId, BOT_NPC_SEARCH_RANGE);
            for (GameObject const* const go : objects)
                if (go->GetTransport() == transport && bot->CanSeeOrDetect(go)
                    && (step.GameObjectId ? go->GetEntry() == step.GameObjectId : (accept ? go->hasQuest(step.QuestId) : go->hasInvolvedQuest(step.QuestId))))
                    return go;
        }
        return nullptr;
    }
}

bool BotQuestMgr::WaitsForStepGround(Player* bot, State const& state, BotGuideStep const& step) const
{
    // The point is resolved when the step's travel is checked; a trip under way has it.
    if (!step.HasCoordinate() || !step.HasMapId || step.MapId != bot->GetMapId() || state.Trip.Mode || bot->GetVehicle()
        || bot->GetTransport() || bot->IsInCombat() || (step.Action == BotGuideAction::Accept && AcceptStarterSpawnHolds(bot, state)))
        return false;
    return !bot->GetMap()->GetTerrain()->ReadAhead(bot->GetMapId(), step.WorldX, step.WorldY, 0.0f, true);
}

void BotQuestMgr::StartStepTravel(Player* bot, State& state, BotGuideStep const& step)
{
    if (!sBotTravelMgr->TravelEnabled())
        return;

    // A row the bot has already done (its quest rewarded: the Horde `accept 78713` row, located in Silithus,
    // for a bot standing on the Isle of Dorn) plans no trip; the satisfied-step seek passes it on the next tick. A trip
    // the router cannot plan would stop the bot first.
    if (step.QuestId && bot->IsQuestRewarded(step.QuestId) && IsStepSatisfied(bot, step, step.QuestId))
        return;

    if (QuestNpcBesideBot(bot, step))
        return;

    // A bound group that hunts at another point than the row's own, or whose own objective is full while the step's other
    // one is open, plans no trip back to the row's point.
    if (HuntsAwayFromPoint(bot, state) || BoundOtherObjectiveOpen(bot, step) || HuntsUnusedGooberSpawns(bot, state, step))
        return;

    // The hunt goes to its creatures itself, from anywhere in the area.
    if (state.Hunt.Active && state.Hunt.Row == state.Step)
        return;

    // An objective row whose own objective nothing in the world data credits plans no trip: its action credits it at
    // the point, walking there itself, or sets the bot down there when no walk path reaches it (MechanicSkipGlideToRow).
    if (step.Action == BotGuideAction::Objective && step.QuestId && step.ObjectiveIndex >= 1)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex))
            if (std::vector<QuestObjective const*> const open = UncreditableObjectives(bot, step.QuestId);
                std::ranges::find(open, own) != open.end() && !QuestScriptMayCredit(*own))
                return;

    // An objective row hunting its quest's kill objective plans no trip to its point: the hunt walks to the creature.
    if (step.Action == BotGuideAction::Objective && state.ObjectiveKillStep == state.Step && state.ObjectiveKillRoute == state.Route)
        return;

    // A seated bot plans no trip - the vehicle carries it. The Incense Burner's vision (42693) flies the
    // passenger 440 yd from the use step's point; the step's travel check opened a walk to the point from the seat, its
    // watchdog judged the held walk stuck and the island recovery ported the bot to the graveyard, out of the vision.
    if (bot->GetVehicle())
        return;

    // A step whose quest vehicle the bot is walking back to board (ReboardQuestVehicle) plans no trip to its point: the
    // trip would walk the bot away from the vehicle's NPC.
    if (state.ReboardStep == state.Step && state.ReboardClickMs)
        return;

    // A bot already on a taxi-click row's destination side (on Acherus, the gryphon below at Death's Breach)
    // plans no trip down to the creature; the row's action advances it.
    if (state.Route)
    {
        float toNode = 0.0f, toClick = 0.0f;
        if (TaxiClickDestinationSide(bot, *state.Route, state.Step, toNode, toClick))
        {
            if (state.TravelCheckStep != state.Step)
            {
                state.TravelCheckStep = state.Step;
                state.TravelCheckMs = getMSTime();
                BOT_QUEST_DIAG(bot, state, "taxi click row: bot on the destination side, no trip",
                    Trinity::StringFormat("to_node {:.1f} to_click {:.1f}", toNode, toClick));
            }
            return;
        }
    }

    // A use row whose item teleports the bot to the row's point and credits the row's objective plans no trip: the point
    // is the landing, not a place to use the item, and the row's action uses it where the bot stands.
    uint32 useSpell = 0;
    WorldLocation useLanding;
    if (UseItemTeleportsToRowPoint(bot, step, useSpell, useLanding))
    {
        if (state.TravelCheckStep != state.Step)
        {
            state.TravelCheckStep = state.Step;
            state.TravelCheckMs = getMSTime();
            GuideEv("step", "use_in_place", bot, state).Str("phase", "no_trip").UInt("item", step.ItemId)
                .UInt("spell", useSpell).Real("x", useLanding.GetPositionX()).Real("y", useLanding.GetPositionY())
                .Real("z", useLanding.GetPositionZ()).Emit();
        }
        return;
    }

    // A `|noway` completable arrival row that its step's walk row reaches (the Heart of Acherus pad's landing)
    // plans no trip: the hop's destination (ResolveTravelTarget: the next step's point) is not where the pad lands it.
    if (step.NoWalk && IsCompletableArrivalRow(step) && state.Route && WalkRowBefore(*state.Route, state.Step)
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_COMPLETE && !bot->IsQuestRewarded(step.QuestId))
        return;

    // A quest-less `talk` row at the door point of a `|walk` row leading out of a building (WalkOutPointRow:
    // Westfall order 55's talk to Agent Kearnen 7024, its location inherited from `Leave the tower |walk`): no trip back to
    // the door. Its action records the NPC only; the turn-in after it travels to him.
    if (int32 const walkOutRow = WalkOutPointRow(bot, state, step); walkOutRow >= 0)
    {
        if (state.TravelCheckStep != state.Step)
        {
            state.TravelCheckStep = state.Step;
            state.TravelCheckMs = getMSTime();
            GuideEv("step", "walk_out", bot, state).Str("phase", "no_trip").UInt("row", uint32(walkOutRow))
                .Str("action", ActionName(step.Action)).UInt("npc_id", step.NpcId)
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
        }
        return;
    }
    // A bot riding a transport plans no trip when the step's target rides the same
    // transport, whatever the step's coordinate says: the guide point is a copy of the
    // target elsewhere (the NPE ship's Jaina is located at her beach spawn) or a
    // transport-local point, neither reachable from the deck, while the step's own
    // action finds the passenger by entry in search range.
    if (WorldObject const* passenger = StepTargetOnTransport(bot, step))
    {
        BOT_QUEST_DIAG(bot, state, "target rides the bot's transport: no trip, the step's own action runs",
            Trinity::StringFormat("{} entry {}", passenger->GetName(), passenger->GetEntry()));
        return;
    }
    // The transport's crew (its static passengers) is spawned by the transport's own update
    // once the bot's grid is active, which can be after the bot's first step tick: a bot on a
    // transport waits up to TRANSPORT_TARGET_WAIT_MS for the target to show aboard before the
    // router is asked (a plan from a moving deck finds nothing).
    if (bot->GetTransport() && !state.Trip.Mode)
    {
        uint32 const nowMs = getMSTime();
        if (state.TransportWaitStep != state.Step)
        {
            state.TransportWaitStep = state.Step;
            state.TransportWaitMs = nowMs;
        }
        if (getMSTimeDiff(state.TransportWaitMs, nowMs) < TRANSPORT_TARGET_WAIT_MS)
        {
            std::list<Creature*> creatures;
            if (step.NpcId)
                bot->GetCreatureListWithEntryInGrid(creatures, step.NpcId, BOT_NPC_SEARCH_RANGE);
            BOT_QUEST_DIAG(bot, state, "on a transport, waiting for the step's target to show aboard",
                Trinity::StringFormat("entry {}: {} in range", step.NpcId, creatures.size()));
            return;
        }
    }

    // The controller retries the step every ACTION_INTERVAL_MS, so a step is
    // checked at most once per TRAVEL_CHECK_INTERVAL_MS: the check resolves the
    // step's coordinate and asks the router for a plan.
    uint32 const now = getMSTime();
    if (state.TravelCheckStep == state.Step && now - state.TravelCheckMs < TRAVEL_CHECK_INTERVAL_MS)
        return;

    // An accept row held to its giver ends its trip at the giver. A trip the row had to its point is over.
    if (!state.Trip.Mode && HoldWalkableAcceptStarter(bot, state, step))
        state.TravelStartedStep = UINT32_MAX;

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    if (!ResolveTravelTarget(bot, state, step, x, y, z))
        return;                                             // no travel target
    // A point in harmful liquid (a creature spawned in a lava pool) is not where the trip ends: the bot would stand, wait
    // and rest in the liquid, and the hazard step-out and the walk back in would take turns. The trip ends on the nearest
    // dry spot round it; the step's own action reaches the target from there.
    DryStandPoint(bot, state, x, y, z);

    state.TravelCheckStep = state.Step;
    state.TravelCheckMs = now;

    if (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE)
        return;                                             // already there: no travel
    if (WithinStepArriveRadius(bot, step, x, y, z))
        return;                                             // Inside the guide's arrive radius

    // The router owns every leg - one plan per step, started as a routed trip (an all-walk plan too).
    if (state.TravelStartedStep == state.Step || state.Trip.Mode)
        return;
    state.TravelStartedStep = state.Step;
    WorldLocation const dest(bot->GetMapId(), x, y, z);
    BotRouterResult const r = PlanRoute(bot, state, dest);
    if (!r.Found || r.Hops.empty())
    {
        // A point on this map the travel data has no node for (the Vault of Memory, UiMap 2367) that the
        // navmesh walks to from here: the step's own walk, no trip.
        if (dest.GetMapId() == bot->GetMapId())
        {
            PathGenerator path(bot);
            path.CalculatePath(x, y, z, false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() == PATHFIND_NORMAL && !pts.empty() && (pts.back() - G3D::Vector3(x, y, z)).length() <= 3.0f)
            {
                BOT_QUEST_DIAG(bot, state, "the router has no route to the step point and the navmesh walks it: the step's own walk",
                    Trinity::StringFormat("({:.0f}, {:.0f}, {:.0f})", x, y, z));
                return;
            }
        }
        // No route out of an enclosed place the travel data does not cover (the Vault of Memory under
        // Dornogal): the teleport object a player takes out of it, once per step, when the router goes on from its landing.
        GameObject* exit = nullptr;
        WorldLocation landing;
        if (state.ExitObjectStep != state.Step && FindTeleportObjectExit(bot, dest, exit, landing))
        {
            state.ExitObjectStep = state.Step;
            state.ExitObject = exit->GetGUID();
            state.ExitObjectUsedMs = 0;
            state.ExitObjectChosenMs = getMSTime();
            state.TravelStartedStep = UINT32_MAX;
            BotEvent("Travel", "plan", "exit_object").Bot(bot).Str("why", "no_route").UInt("from_map", bot->GetMapId())
                .Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
                .Real("to_x", x).Real("to_y", y).Real("to_z", z).UInt("step", state.Step).Str("object", exit->GetName())
                .UInt("entry", exit->GetEntry()).Real("object_x", exit->GetPositionX()).Real("object_y", exit->GetPositionY())
                .Real("object_z", exit->GetPositionZ()).UInt("landing_map", landing.GetMapId()).Real("landing_x", landing.GetPositionX())
                .Real("landing_y", landing.GetPositionY()).Real("landing_z", landing.GetPositionZ()).Emit();
            return;
        }
        if (HearthForNoRoute(bot, state, dest))
        {
            state.TravelStartedStep = UINT32_MAX;
            return;
        }
        StopForRoute(bot, state, "no_route", Trinity::StringFormat("from map {} ({:.0f}, {:.0f}, {:.0f}) to ({:.0f}, {:.0f}, {:.0f}) for guide '{}' step {}: the router finds no route",
            bot->GetMapId(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), x, y, z, state.Route ? state.Route->Key : std::string(), state.Step));
        return;
    }
    // One short walk hop is the step's own walk: no trip. Short in 3D: a point on a cliff top straight above the bot
    // is a long walk up, not a step in place.
    if (r.Hops.size() == 1 && r.Hops[0].Kind == "walk" && bot->GetExactDist(x, y, z) < ROUTED_TRIP_MIN_YD)
        return;
    // A trip that starts by walking or flying across this map from an enclosed place the travel data does not
    // know (the Vault of Memory under Dornogal reads as Isle of Dorn to the router, so it plans a straight leg through the
    // rock): the same-map teleport object a player takes out, when the navmesh cannot walk the bot to its landing.
    // Not for a plan the router's navmesh island rule shaped - its own same-map portal hop leaves the island.
    if (state.ExitObjectStep != state.Step && !r.IslandShaped && (r.Hops[0].Kind == "walk" || r.Hops[0].Kind == "fly"))
    {
        GameObject* exit = nullptr;
        WorldLocation landing;
        if (FindTeleportObjectExit(bot, dest, exit, landing))
        {
            state.ExitObjectStep = state.Step;
            state.ExitObject = exit->GetGUID();
            state.ExitObjectUsedMs = 0;
            state.ExitObjectChosenMs = getMSTime();
            state.TravelStartedStep = UINT32_MAX;
            BotEvent("Travel", "plan", "exit_object").Bot(bot).Str("why", "cannot_walk_out").UInt("from_map", bot->GetMapId())
                .Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
                .Real("to_x", x).Real("to_y", y).Real("to_z", z).UInt("step", state.Step).Str("object", exit->GetName())
                .UInt("entry", exit->GetEntry()).Real("object_x", exit->GetPositionX()).Real("object_y", exit->GetPositionY())
                .Real("object_z", exit->GetPositionZ()).UInt("landing_map", landing.GetMapId()).Real("landing_x", landing.GetPositionX())
                .Real("landing_y", landing.GetPositionY()).Real("landing_z", landing.GetPositionZ()).Emit();
            return;
        }
    }
    TravelHost host(*this, bot, state);
    sBotTravelMgr->StartTrip(bot, state.Trip, host, "same", dest, step.LocUiMap, step.TravelCfg, RowNoTravelTo(bot, state, step, dest), r, /*forRoute*/ false);
}

float BotQuestMgr::GoalDirectSeconds(Player const* bot, Position const& from, Position const& to)
{
    constexpr float DIRECT_FLY_YD_PER_S = 20.0f;
    constexpr float DIRECT_WALK_YD_PER_S = 10.0f;
    return from.GetExactDist2d(to) / (BotTravelMgr::CanFlyByTravel(bot) ? DIRECT_FLY_YD_PER_S : DIRECT_WALK_YD_PER_S);
}

BotRouterResult BotQuestMgr::GoalRoute(Player* bot, WorldLocation const& dest) const
{
    BotRouterResult r = sBotRouter->Reach(bot, dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ());
    if (bot->GetMapId() != dest.GetMapId() || bot->GetMap()->Instanceable())
        return r;

    float const directS = GoalDirectSeconds(bot, bot->GetPosition(), dest);
    if (r.Found && !r.Hops.empty() && (!BotTravelMgr::CanFlyByTravel(bot) || r.TotalS <= directS))
        return r;

    BotRouterHop hop;
    hop.Kind = "walk";      // the walk hop's executor flies it when the bot can
    hop.Title = "direct";
    hop.Src.Map = bot->GetMapId();
    hop.Src.X = bot->GetPositionX();
    hop.Src.Y = bot->GetPositionY();
    hop.Src.Z = bot->GetPositionZ();
    hop.Dst.Map = dest.GetMapId();
    hop.Dst.X = dest.GetPositionX();
    hop.Dst.Y = dest.GetPositionY();
    hop.Dst.Z = dest.GetPositionZ();
    hop.CostS = directS;
    r.Found = true;
    r.TotalS = hop.CostS;
    r.Hops.assign(1, hop);
    return r;
}

BotQuestMgr::CrossMapTravel BotQuestMgr::GoalTravel(Player* bot, WorldLocation const& dest, float arrivalYd, std::string& failure)
{
    State& state = StateFor(bot->GetGUID());
    state.GoalTravelling = true;
    state.GoalTravelFailure.clear();
    CrossMapTravel const result = [&]
    {
        if (state.Trip.Mode && (state.Trip.Dest.GetMapId() != dest.GetMapId() || state.Trip.Dest.GetExactDist2d(dest) > 1.0f))
            StopGoalTravel(bot, "new_destination");

        if (state.Trip.Mode && UpdateTravelPlan(bot, state) && state.GoalTravelFailure.empty())
            return CrossMapTravel::Travelling;
        if (!state.GoalTravelFailure.empty())
            return CrossMapTravel::Failed;
        if (bot->IsBeingTeleported() || !bot->m_taxi.empty() || bot->GetTransport())
            return CrossMapTravel::Travelling;

        if (bot->GetMapId() == dest.GetMapId() && bot->GetExactDist(dest) < ROUTED_TRIP_MIN_YD)
            return MoveToArriving(bot, state, dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), arrivalYd, /*allowFly*/ false,
                "goal", nullptr, BotArriveMetric::Horizontal) == BotMoveOutcome::Arrived ? CrossMapTravel::Arrived : CrossMapTravel::Travelling;
        if (bot->GetMapId() == dest.GetMapId() && BotTravelMgr::InReach(bot, dest, arrivalYd))
            return CrossMapTravel::Arrived;

        BotRouterResult const r = GoalRoute(bot, dest);
        if (!r.Found || r.Hops.empty())
        {
            state.GoalTravelFailure = Trinity::StringFormat("no_route: from map {} {} to map {} {}", bot->GetMapId(), bot->GetPosition().ToString(),
                dest.GetMapId(), dest.GetPosition().ToString());
            return CrossMapTravel::Failed;
        }
        // the once-per-step ways off a navmesh island are open again for each trip
        state.IslandRecoverStep = UINT32_MAX;
        TravelHost host(*this, bot, state);
        sBotTravelMgr->StartTrip(bot, state.Trip, host, "goal", dest, 0, std::string(), false, r, /*forRoute*/ false);
        return CrossMapTravel::Travelling;
    }();
    state.GoalTravelling = false;
    failure = state.GoalTravelFailure;
    return result;
}

void BotQuestMgr::StopGoalTravel(Player* bot, char const* why)
{
    State& state = StateFor(bot->GetGUID());
    if (state.Trip.EvTripOpen || state.Trip.Mode)
    {
        CloseTripEvent(bot, state, "goal_ended", why);
        ClearTravelPlan(state);
    }
    state.HasMoveTarget = false;
}

bool BotQuestMgr::GoalWalk(Player* bot, Position const& pos, float arrivalYd)
{
    return MoveToArriving(bot, StateFor(bot->GetGUID()), pos.GetPositionX(), pos.GetPositionY(), pos.GetPositionZ(), arrivalYd, /*allowFly*/ false,
        "goal", nullptr, BotArriveMetric::Horizontal) == BotMoveOutcome::Arrived;
}

Creature* BotQuestMgr::GoalGrindEnemy(Player* bot, Position const& center, float radius)
{
    return BotTargetMgr::NearestGrindEnemy(bot, StateFor(bot->GetGUID()).Layer, center, radius);
}

uint32 BotQuestMgr::LogOccupancy(Player* bot) const
{
    uint32 used = 0;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        if (bot->GetQuestSlotQuestId(slot))
            ++used;

    return used;
}
