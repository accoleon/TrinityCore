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

// BotQuestMgr: movement and travel - MoveTo, walk-in/walk-out, travel phases and budgets, spawn lookup, DoGoto, travel
// plans, the router, transports, StartStepTravel, the quest-log sweep; and the shared helpers of BotQuestMgrInternal.h.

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
} // namespace BotQuestDetail


namespace
{
    BotEvent InteractEvBot(char const* type, Player const* bot, uint32 entry, ObjectGuid guid, uint32 questId, char const* result)
    {
        BotEvent ev = GuideEvBot("interact", type, bot);
        ev.UInt("entry", entry).Str("guid", guid.ToString()).UInt("quest", questId).Str("result", result);
        return ev;
    }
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
        for (auto const& [quest, ender] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(step.QuestId))
            for (BotCreatureSpawnPoint const& spawn : GetCreatureSpawnPoints(ender))
            {
                if (IsSpawnNearStepPoint(step, spawn.Map, spawn.X, spawn.Y))
                    return false;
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
} // namespace BotQuestDetail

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
} // namespace BotQuestDetail

namespace
{

}

namespace BotQuestDetail
{
    /// A step budget from the config, in seconds (tunables, `.reload config`): a non-positive value is 0.
    uint32 ConfigSecondsToMs(int32 seconds)
    {
        return uint32(seconds > 0 ? seconds : 0) * 1000u;
    }
} // namespace BotQuestDetail

namespace
{

    /// The `creature` spawn table of \a entry, grouped by entry once from the
    /// ObjectMgr's in-memory spawn store (no per-entry `WorldDatabase.Query` under a mutex). The whole index is built on
    /// the first call (function-static init, thread-safe) with each entry's spawns
    /// in spawn-id order, and is immutable afterwards, so a reader outside any lock
    /// holds a stable reference. `BotQuestMgr::FindCreatureSpawn` and the engagement
    /// gate share it.
    std::unordered_map<uint32, std::vector<BotCreatureSpawnPoint>> const& GetCreatureSpawnIndex()
    {
        static std::unordered_map<uint32, std::vector<BotCreatureSpawnPoint>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::vector<CreatureData const*> all;
            all.reserve(sObjectMgr->GetAllCreatureData().size());
            for (auto const& pair : sObjectMgr->GetAllCreatureData())
                all.push_back(&pair.second);
            std::sort(all.begin(), all.end(), [](CreatureData const* a, CreatureData const* b) { return a->spawnId < b->spawnId; });

            std::unordered_map<uint32, std::vector<BotCreatureSpawnPoint>> built;
            for (CreatureData const* data : all)
                built[data->id].push_back({ data->mapId, data->spawnPoint.GetPositionX(),
                    data->spawnPoint.GetPositionY(), data->spawnPoint.GetPositionZ(), data->spawnId });
            for (auto& [entry, spawns] : built)
                spawns.shrink_to_fit();

            BotEvent("Debug", "startup", "creature_spawn_index").By("framework").UInt("spawns", all.size()).UInt("entries", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }
}

namespace BotQuestDetail
{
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

    std::vector<BotCreatureSpawnPoint> const& GetCreatureSpawnPoints(uint32 entry)
    {
        static std::vector<BotCreatureSpawnPoint> const empty;
        auto const& index = GetCreatureSpawnIndex();
        auto itr = index.find(entry);
        return itr != index.end() ? itr->second : empty;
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

    /// The on-use spell of an item (the first ON_USE effect with a valid
    /// SpellInfo), or 0 when the item has none.
    uint32 GetItemOnUseSpell(Item* item)
    {
        if (!item)
            return 0;

        for (ItemEffectEntry const* effect : item->GetEffects())
        {
            if (effect->TriggerType != ITEM_SPELLTRIGGER_ON_USE)
                continue;
            if (!sSpellMgr->GetSpellInfo(effect->SpellID, DIFFICULTY_NONE))
                continue;
            return uint32(effect->SpellID);
        }

        return 0;
    }

    /// Find a usable quest item in the bot's bags: a QUEST-class item with an
    /// on-use spell. Quest givers hand these out for interaction objectives
    /// (Milly's Fire Extinguisher, quest 26391). The compiled route's `use`
    /// steps name the item but do not carry its id, so the controller infers it
    /// from the inventory.
    /// The item to use on a quest objective. A guide `use` step names the item it
    /// wants (`use the Milly's Fire Extinguisher##58362`), so that entry wins; the
    /// inventory scan stays as the fallback for steps that carry no id.
    Item* FindUsableQuestItem(Player* bot, uint32 preferredItemId /*= 0*/)
    {
        if (!bot)
            return nullptr;

        Item* found = nullptr;
        bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
        {
            if (found || !item)
                return ItemSearchCallbackResult::Continue;

            if (preferredItemId && item->GetEntry() != preferredItemId)
                return ItemSearchCallbackResult::Continue;

            // The item the guide names is used whatever its class (a consumable whose on-use spell grinds it into
            // the objective item); the inventory scan without one keeps to QUEST-class items.
            ItemTemplate const* proto = item->GetTemplate();
            if (!proto || (!preferredItemId && proto->GetClass() != ITEM_CLASS_QUEST))
                return ItemSearchCallbackResult::Continue;

            if (!GetItemOnUseSpell(item))
                return ItemSearchCallbackResult::Continue;

            found = item;
            return ItemSearchCallbackResult::Continue;
        });

        return found;
    }

    /// True when the bot lacks a reagent item of the spell (Spell::CheckCast refuses
    /// SPELL_FAILED_REAGENTS), as 67402 consumes 7 x 48106. The use waits for the collect to deliver them.
    bool SpellReagentsMissing(Player* bot, Item* castItem, SpellInfo const* spellInfo)
    {
        for (uint32 i = 0; i < MAX_SPELL_REAGENTS; ++i)
        {
            if (spellInfo->Reagent[i] <= 0)
                continue;
            uint32 count = spellInfo->ReagentCount[i];
            // Spell::CheckCast: the cast item is used up by the cast and does not count as its own reagent.
            if (castItem && castItem->GetEntry() == uint32(spellInfo->Reagent[i]))
                for (ItemEffectEntry const* itemEffect : castItem->GetEffects())
                    if (itemEffect->Charges < 0 && abs(castItem->GetSpellCharges(itemEffect)) < 2)
                    {
                        ++count;
                        break;
                    }
            if (!bot->HasItemCount(uint32(spellInfo->Reagent[i]), count))
                return true;
        }
        return false;
    }

    /// True when \a item is *this quest's* item. A bot carries quest items of several quests at
    /// once, and an unrelated one used on an objective does nothing while making the controller
    /// believe it is busy (all vanilla quest items look alike: ITEM_CLASS_QUEST with an on-use
    /// spell), so the item path must be able to tell them apart:
    ///  * the guide named it for the step (`use the Milly's Fire Extinguisher##58362`),
    ///  * the item *starts* this quest,
    ///  * its on-use spell credits or summons one of the quest's objectives - the exact shape of
    ///    "use the item on the objective" (the extinguisher's spray targets the fire trigger, whose
    ///    entry is the objective).
    bool IsQuestItemForQuest(Item* item, uint32 onUseSpell, Quest const* quest, uint32 guideItemId)
    {
        if (!item || !onUseSpell || !quest)
            return false;

        if (guideItemId && item->GetEntry() == guideItemId)
            return true;

        if (ItemTemplate const* proto = item->GetTemplate())
            if (proto->GetStartQuest() == quest->GetQuestId())
                return true;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(onUseSpell, DIFFICULTY_NONE);
        if (!spellInfo)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            // A spell carries only the effect slots its data has (`SpellInfo::GetEffect` asserts
            // when indexed past them), so the list is walked, not MAX_SPELL_EFFECTS.
            for (SpellEffectInfo const& effect : spellInfo->GetEffects())
            {
                switch (effect.Effect)
                {
                    case SPELL_EFFECT_KILL_CREDIT:
                    case SPELL_EFFECT_KILL_CREDIT2:
                    case SPELL_EFFECT_SUMMON:
                    case SPELL_EFFECT_SUMMON_OBJECT_WILD:
                    case SPELL_EFFECT_QUEST_COMPLETE:
                        if (uint32(effect.MiscValue) == uint32(objective.ObjectID))
                            return true;
                        break;
                    default:
                        break;
                }
            }
        }

        return false;
    }

    /// Sum of all stored objective values for \a questId. Used only as a
    /// monotonic "is this objective still moving forward?" signal.
    int32 GetQuestObjectiveTotal(Player* bot, uint32 questId)
    {
        if (!bot || !questId)
            return 0;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return 0;

        int32 total = 0;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            // A PROGRESS_BAR objective is not trackable: its slot data is not stored
            // (`QuestObjective::IsStoringValue` is false) and reading it logs a core ERROR, so it
            // is skipped here - the core computes the bar from the objectives flagged
            // PART_OF_PROGRESS_BAR, which are counted themselves.
            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
                continue;

            total += bot->GetQuestObjectiveData(objective);
        }

        return total;
    }
} // namespace BotQuestDetail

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
} // namespace BotQuestDetail

namespace
{

    /// True when `prevId` is a prerequisite \a bot can never be offered at all: its own race/class
    /// mask excludes the bot. Such a prerequisite is unsatisfiable for this bot, so a quest behind it
    /// is another race's or class's variant of the flattened guide group - a correct skip, not a
    /// quest-data defect.
    bool PrerequisiteNeverOfferedToBot(Player* bot, uint32 prevId)
    {
        Quest const* prevQuest = sObjectMgr->GetQuestTemplate(prevId);
        if (!prevQuest)
            return false;

        if (uint32 const reqClass = prevQuest->GetAllowableClasses(); reqClass && !(reqClass & bot->GetClassMask()))
            return true;

        return !prevQuest->GetAllowableRaces().HasRace(bot->GetRace());
    }

    /// The quest on \a quest's `PrevQuestID` chain that \a bot can never be offered and that every
    /// unsatisfied link between them waits on, or 0. Walks the chain while each link is unsatisfied:
    /// a satisfied link ends it (0), so does a link the bot can be offered whose own chain is clear.
    /// Quest 27184 waits on 27183, which waits on the Horde-only 27182: for an Alliance bot 27184 is
    /// as much another side's variant as 27183 is.
    uint32 NeverOfferedPrevChainHead(Player* bot, Quest const* quest)
    {
        std::set<uint32> seen;
        for (Quest const* link = quest; link; )
        {
            int32 const prev = link->GetPrevQuestId();
            if (!prev)
                return 0;

            uint32 const prevId = uint32(prev < 0 ? -prev : prev);
            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (satisfied)
                return 0;
            if (PrerequisiteNeverOfferedToBot(bot, prevId))
                return prevId;
            if (!seen.insert(prevId).second)
                return 0;

            link = sObjectMgr->GetQuestTemplate(prevId);
        }

        return 0;
    }

    /// True when \a memberId, a quest of some dependent previous quest set, can never be offered to
    /// \a bot: its own race/class mask excludes the bot or its `PrevQuestID` chain reaches such a quest.
    bool DependentMemberNeverOffered(Player* bot, uint32 memberId)
    {
        if (PrerequisiteNeverOfferedToBot(bot, memberId))
            return true;

        Quest const* member = sObjectMgr->GetQuestTemplate(memberId);
        return member && NeverOfferedPrevChainHead(bot, member) != 0;
    }

    /// The first member of \a quest's unsatisfied `DependentPreviousQuests` set (the quests whose
    /// `NextQuestID` is \a quest) when every member can never be offered to \a bot, or 0 (set
    /// satisfied, empty, or some member reachable). Such a quest is another race's or class's variant.
    uint32 DependentSetNeverOfferedHead(Player* bot, Quest const* quest)
    {
        if (quest->DependentPreviousQuests.empty() || bot->SatisfyQuestDependentPreviousQuests(quest, false))
            return 0;

        for (uint32 memberId : quest->DependentPreviousQuests)
            if (!DependentMemberNeverOffered(bot, memberId))
                return 0;

        return quest->DependentPreviousQuests.front();
    }
}

namespace BotQuestDetail
{
    /// The quest on \a quest's `PrevQuestID` chain that \a bot can never be offered, or, when that
    /// walk finds none, the first member of its dependent previous quest set when every member is
    /// never offered (`DependentSetNeverOfferedHead`), or 0.
    uint32 NeverOfferedPrerequisiteHead(Player* bot, Quest const* quest)
    {
        if (uint32 const head = NeverOfferedPrevChainHead(bot, quest))
            return head;

        return DependentSetNeverOfferedHead(bot, quest);
    }
} // namespace BotQuestDetail

namespace
{

    /// True when \a route has a step of \a questId at an index below \a beforeStep.
    bool RouteHasStepOf(BotGuideRoute const* route, uint32 questId, uint32 beforeStep)
    {
        if (!route)
            return false;

        uint32 const end = std::min<uint32>(beforeStep, uint32(route->Steps.size()));
        for (uint32 i = 0; i < end; ++i)
            if (route->Steps[i].QuestId == questId)
                return true;

        return false;
    }
}

namespace BotQuestDetail
{
    /// The member of \a quest's `DependentPreviousQuests` that blocks it for \a bot, or 0 when the set is
    /// satisfied or no member can ever be offered. The core wants one member rewarded and, for a member in
    /// a negative (each-from-all) exclusive group, every member of that group rewarded. Returns the first
    /// unrewarded member of an incomplete group (one on the log preferred); otherwise the best candidate
    /// the bot can be offered: COMPLETE, INCOMPLETE, a NONE one it can take now, then any other. With a
    /// \a route, a member that has a step of the route below \a beforeStep ranks above every member that
    /// has none: any one member opens the quest, and only a member with such a step is one the route can
    /// walk back to (`RewindToPrerequisite`) or walks the bot through (`OpeningPrerequisiteBlock`).
    uint32 GetBlockingDependentPrevious(Player* bot, Quest const* quest, BotGuideRoute const* route /*= nullptr*/,
        uint32 beforeStep /*= UINT32_MAX*/)
    {
        if (quest->DependentPreviousQuests.empty() || bot->SatisfyQuestDependentPreviousQuests(quest, false))
            return 0;

        for (uint32 memberId : quest->DependentPreviousQuests)
        {
            if (!bot->IsQuestRewarded(memberId))
                continue;
            Quest const* member = sObjectMgr->GetQuestTemplate(memberId);
            if (!member || member->GetExclusiveGroup() >= 0)
                continue;

            uint32 firstUnrewarded = 0;
            auto bounds = sObjectMgr->GetExclusiveQuestGroupBounds(member->GetExclusiveGroup());
            for (auto itr = bounds.first; itr != bounds.second; ++itr)
            {
                uint32 const other = itr->second;
                if (other == memberId || bot->IsQuestRewarded(other))
                    continue;
                if (bot->GetQuestStatus(other) != QUEST_STATUS_NONE)
                    return other;
                if (!firstUnrewarded)
                    firstUnrewarded = other;
            }
            if (firstUnrewarded)
                return firstUnrewarded;
        }

        uint32 best = 0;
        int rank = -1;
        for (uint32 memberId : quest->DependentPreviousQuests)
        {
            if (DependentMemberNeverOffered(bot, memberId))
                continue;
            Quest const* member = sObjectMgr->GetQuestTemplate(memberId);
            if (!member)
                continue;

            QuestStatus const status = bot->GetQuestStatus(memberId);
            int r = 0;
            if (status == QUEST_STATUS_COMPLETE)
                r = 3;
            else if (status == QUEST_STATUS_INCOMPLETE)
                r = 2;
            else if (status == QUEST_STATUS_NONE && bot->CanTakeQuest(member, false))
                r = 1;
            if (RouteHasStepOf(route, memberId, beforeStep))
                r += 4;
            if (r > rank)
            {
                rank = r;
                best = memberId;
            }
        }

        return best;
    }

    /// Is \a npcEntry listed as an *ender* of \a questId (`creature_questender`)?
    ///
    /// The reward and the turn-in may only be driven at the quest's own source: the
    /// core's handler validates `hasInvolvedQuest` against exactly these loaded
    /// relations, so a source without one is refused no matter what, and a source
    /// that cannot succeed must not be picked. \a npcEntry 0 is never an ender.
    bool IsQuestEnderCreature(uint32 questId, uint32 npcEntry)
    {
    if (!npcEntry)
        return false;

    for (auto const& entry : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(questId))
        if (entry.second == npcEntry)
            return true;

    return false;
    }
} // namespace BotQuestDetail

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
    char const* const STOP_WALK_OSCILLATION = "walk_oscillation";
    /// A step's quest walk that flips back to its previous target this many times, over at least this long, is two
    /// targets of the step pulling the bot back and forth: the step fails instead of walking between them for its
    /// whole travel budget.
    constexpr uint32 QUEST_WALK_FLIP_FAIL_COUNT = 20;
    constexpr uint32 QUEST_WALK_FLIP_FAIL_MS = 30000;   // inside ROUTED_WALK_STALL_MS: the fail comes before a stall trip
    /// A step's quest walk BotSteer accepts no leg for (Travel.steer.blocked) on every call for this long does not move the
    /// bot at all: it is handed to the routed stall handling then, without waiting out ROUTED_WALK_STALL_MS.
    constexpr uint32 QUEST_WALK_BLOCKED_FIRE_MS = 10000;
}

namespace BotQuestDetail
{
    /// The quest \a quest is blocked on - its `PrevQuestID`, the breadcrumb target or a dependent
    /// previous quest (`NextQuestID`, `GetBlockingDependentPrevious`) that is not
    /// satisfied for \a bot - or 0 when none blocks it. Used both to classify an accept failure
    /// and to cascade a give-up to the successors of a quest this route abandoned. \a route and
    /// \a beforeStep pick among the dependent previous quests (`GetBlockingDependentPrevious`).
    uint32 GetBlockingPrerequisite(Player* bot, Quest const* quest, BotGuideRoute const* route /*= nullptr*/,
        uint32 beforeStep /*= UINT32_MAX*/)
    {
        if (int32 const prev = quest->GetPrevQuestId())
        {
            uint32 const prevId = uint32(prev < 0 ? -prev : prev);

            bool const satisfied = prev > 0 ? bot->IsQuestRewarded(prevId)
                                            : bot->GetQuestStatus(prevId) == QUEST_STATUS_INCOMPLETE;
            if (!satisfied)
                return prevId;
        }

        if (int32 const breadcrumb = quest->GetBreadcrumbForQuestId())
        {
            uint32 const targetId = uint32(breadcrumb < 0 ? -breadcrumb : breadcrumb);
            Quest const* target = sObjectMgr->GetQuestTemplate(targetId);
            if (!target || !bot->CanTakeQuest(target, false))
                return targetId;
        }

        return GetBlockingDependentPrevious(bot, quest, route, beforeStep);
    }

    /// True when \a questId is still on the log and has an incomplete objective a
    /// quest item could be used on (a MONSTER or GAMEOBJECT objective). Whether
    /// the bot actually carries such an item is a separate question - see
    /// BotQuestMgr::HasIncompleteQuestItemObjective.
    bool HasIncompleteInteractionObjective(Player* bot, uint32 questId)
    {
        if (!bot || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER && objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
                continue;
            if (bot->GetQuestObjectiveData(objective) < objective.Amount)
                return true;
        }

        return false;
    }

    /// The incomplete objectives of \a questId whose *type* the controller cannot
    /// credit at all, as human-readable text. Empty when every remaining
    /// objective is of a type it does handle (MONSTER, ITEM, GAMEOBJECT, TALKTO,
    /// AREATRIGGER, ...), i.e. when a step that burned its budget did so for
    /// another reason.
    ///
    /// GAMEOBJECT and TALKTO left this list when they got their handlers
    /// (CreditGameObjectObjective / CreditTalkToObjective): a step that reaches
    /// the gameobject/NPC and credits the objective is no longer a defect, so
    /// what remains here is the objective types with *no* handler at all.
    std::string DescribeUnhandledObjectives(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return std::string();

        std::string result;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            // A PROGRESS_BAR objective is not a bot-side gap and not readable either (see
            // GetQuestObjectiveTotal): the core fills it from the PART_OF_PROGRESS_BAR objectives.
            // It is reported only while the bar itself is short; a full bar leaves the unmet
            // non-bar objectives below to be named.
            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            {
                uint16 const slot = bot->FindQuestSlot(questId);
                if (slot < MAX_QUEST_LOG_SIZE && !bot->IsQuestObjectiveProgressBarComplete(slot, quest))
                {
                    if (!result.empty())
                        result += "; ";
                    result += "PROGRESS_BAR objective " + std::to_string(objective.ID)
                        + " is not full: the core computes it from the objectives flagged PART_OF_PROGRESS_BAR";
                }
                continue;
            }

            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;

            // Neither type below is a bot-side gap, so the detail states what the
            // *core* is waiting for instead of claiming "no handler": both are
            // credited by the core itself from the data underneath them, and the
            // ledger's job is to name which of those did not complete.
            if (objective.Type == QUEST_OBJECTIVE_CRITERIA_TREE)
            {
                // The tree's criteria are evaluated by CriteriaHandler (the bot's
                // own kills/loot/talk/explore advance them) and
                // QuestObjectiveCriteriaMgr::CompletedObjective then calls
                // Player::KillCreditCriteriaTreeObjective. Which criterion of the
                // tree is missing is what to look up in the client data.
                if (!result.empty())
                    result += "; ";
                result += "CRITERIA_TREE objective " + std::to_string(objective.ID)
                    + " (criteria tree " + std::to_string(objective.ObjectID)
                    + ") is unmet: the core credits it from the tree, so a criterion of that tree did not complete (no bot-side credit path, by design)";
                continue;
            }

            if (objective.Type == QUEST_OBJECTIVE_PROGRESS_BAR)
            {
                // The bar is the core's own aggregate over the objectives flagged
                // QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR
                // (Player::IsQuestObjectiveProgressBarComplete, consulted by both the
                // credit path and CanCompleteQuest).
                if (!result.empty())
                    result += "; ";
                result += "PROGRESS_BAR objective " + std::to_string(objective.ID)
                    + " (OBJECTID " + std::to_string(objective.ObjectID)
                    + ") is unmet: the core computes it from the objectives flagged PART_OF_PROGRESS_BAR, so one of those did not complete (no bot-side credit path, by design)";
            }
        }

        return result;
    }
} // namespace BotQuestDetail

namespace
{

    // ---- in-memory reverse indexes over the loaded loot stores ----------
    //
    // No cache below runs a `WorldDatabase.Query` per key from a map thread under the
    // cache's mutex. The data is
    // already in memory (the LootStores, the ObjectMgr quest-item maps, the creature
    // templates), so each index is built whole, once, on first use (a function-
    // static initialiser: thread-safe, and the build happens before any cache mutex is
    // taken) and answers every later key without touching the database.
    //
    // The in-memory rows are the rows the loaders accepted: `LootStoreItem::IsValid`
    // drops a row with MinCount 0, a nonexistent item/currency, a zero chance
    // outside a group, a chance under 0.0001, MaxCount < MinCount, or a reference
    // with zero chance. A row the SQL tables hold but the loader rejects therefore no
    // longer counts as a source - it could never have dropped anyway.

    struct BotLootSourceSet
    {
        std::vector<uint32> All;        ///< loot ids with a matching row
        std::vector<uint32> NoQuest;    ///< the same, rows with QuestRequired = 0 only
    };

    struct BotLootStoreIndex
    {
        std::unordered_map<uint32, BotLootSourceSet> Direct;   ///< item id -> loot ids holding an item row of it
        std::unordered_map<uint32, BotLootSourceSet> ViaRef;   ///< reference id -> loot ids holding a reference row to it
    };
}

namespace BotQuestDetail
{
    void SortUnique(std::vector<uint32>& v)
    {
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
        v.shrink_to_fit();
    }
} // namespace BotQuestDetail

namespace
{

    BotLootStoreIndex BuildBotLootStoreIndex(LootStore const& store)
    {
        BotLootStoreIndex built;
        store.ForEachTemplate([&](uint32 lootId, LootTemplate const& tmpl)
        {
            tmpl.ForEachStoreItem([&](LootStoreItem const& row)
            {
                BotLootSourceSet* set = nullptr;
                if (row.type == LootStoreItem::Type::Item)
                    set = &built.Direct[row.itemid];
                else if (row.type == LootStoreItem::Type::Reference)
                    set = &built.ViaRef[row.itemid];
                else
                    return;
                set->All.push_back(lootId);
                if (!row.needs_quest)
                    set->NoQuest.push_back(lootId);
            });
        });
        for (auto* map : { &built.Direct, &built.ViaRef })
            for (auto& pair : *map)
            {
                SortUnique(pair.second.All);
                SortUnique(pair.second.NoQuest);
            }
        return built;
    }

    BotLootStoreIndex const& GetCreatureLootIndex()
    {
        static BotLootStoreIndex const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            BotLootStoreIndex built = BuildBotLootStoreIndex(LootTemplates_Creature);
            BotEvent("Debug", "startup", "creature_loot_index").By("framework").UInt("items", built.Direct.size()).UInt("references", built.ViaRef.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    BotLootStoreIndex const& GetGameObjectLootIndex()
    {
        static BotLootStoreIndex const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            BotLootStoreIndex built = BuildBotLootStoreIndex(LootTemplates_Gameobject);
            BotEvent("Debug", "startup", "gameobject_loot_index").By("framework").UInt("items", built.Direct.size()).UInt("references", built.ViaRef.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// `reference_loot_template`, indexed both ways a source lookup reads it.
    struct BotReferenceIndex
    {
        std::unordered_map<uint32, std::vector<uint32>> ItemToRefs;   ///< item id -> reference ids holding an item row of it
        std::unordered_map<uint32, std::vector<uint32>> RefToRefs;    ///< reference id R -> reference ids holding a reference row whose Item is R
    };

    BotReferenceIndex const& GetReferenceLootIndex()
    {
        static BotReferenceIndex const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            BotReferenceIndex built;
            LootTemplates_Reference.ForEachTemplate([&](uint32 refId, LootTemplate const& tmpl)
            {
                tmpl.ForEachStoreItem([&](LootStoreItem const& row)
                {
                    if (row.type == LootStoreItem::Type::Item)
                        built.ItemToRefs[row.itemid].push_back(refId);
                    else if (row.type == LootStoreItem::Type::Reference)
                        built.RefToRefs[row.itemid].push_back(refId);
                });
            });
            for (auto* map : { &built.ItemToRefs, &built.RefToRefs })
                for (auto& pair : *map)
                    SortUnique(pair.second);
            BotEvent("Debug", "startup", "reference_loot_index").By("framework").UInt("items", built.ItemToRefs.size()).UInt("references", built.RefToRefs.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// The loot ids of \a store that can hand out \a itemId: a direct item row, and a
    /// reference row to any reference that reaches the item. The core rolls a
    /// reference row by processing the referenced template, which can hold further
    /// reference rows (LootTemplate::Process), so the references holding the item are
    /// closed over their parent references: reference -> reference -> item is followed
    /// at any depth (a seen set guards a cycle). \a withoutQuest filters the store's
    /// own rows only.
    std::vector<uint32> ResolveBotLootIds(BotLootStoreIndex const& store, uint32 itemId, bool withoutQuest)
    {
        BotReferenceIndex const& refs = GetReferenceLootIndex();
        std::vector<uint32> out;

        auto addSet = [&](BotLootSourceSet const& set)
        {
            std::vector<uint32> const& ids = withoutQuest ? set.NoQuest : set.All;
            out.insert(out.end(), ids.begin(), ids.end());
        };

        if (auto itr = store.Direct.find(itemId); itr != store.Direct.end())
            addSet(itr->second);

        std::vector<uint32> work;
        std::unordered_set<uint32> seen;
        if (auto itr = refs.ItemToRefs.find(itemId); itr != refs.ItemToRefs.end())
            for (uint32 refId : itr->second)
                if (seen.insert(refId).second)
                    work.push_back(refId);
        while (!work.empty())
        {
            uint32 const refId = work.back();
            work.pop_back();
            if (auto itr = store.ViaRef.find(refId); itr != store.ViaRef.end())
                addSet(itr->second);
            if (auto itr = refs.RefToRefs.find(refId); itr != refs.RefToRefs.end())
                for (uint32 parent : itr->second)
                    if (seen.insert(parent).second)
                        work.push_back(parent);
        }

        SortUnique(out);
        return out;
    }
}

namespace BotQuestDetail
{
    /// True when a gameobject loot table yields \a itemId (an item row in
    /// `LootTemplates_Gameobject`). The counterpart of GetItemSourceGameObjects for
    /// the `no_drop_source` detail: a loot table no gameobject references (orphaned
    /// data) is a different defect from an item no loot table mentions at all.
    bool HasGameObjectLootSource(uint32 itemId)
    {
        return GetGameObjectLootIndex().Direct.contains(itemId);
    }
} // namespace BotQuestDetail

namespace
{

    /// loot id -> the gameobject entries that carry it, built once from the
    /// loaded templates. Which columns hold a loot id is the core's business
    /// (`GameObjectTemplate::GetLootId`, plus a chest's personal and push loot),
    /// so this indexes the templates the way the loot loader and
    /// `GameObject::Use` read them instead of hard-coding column names in SQL.
    std::unordered_map<uint32, std::vector<uint32>> const& GetGameObjectLootIdIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> index;
        static bool built = false;
        // The index and its `built` flag are one cache; the lock covers
        // both and is what publishes a fully built index to the other threads.
        static std::mutex indexMutex;

        std::lock_guard<std::mutex> lock(indexMutex);

        if (built)
            return index;
        built = true;

        auto addLootId = [](uint32 lootId, uint32 entry)
        {
            if (!lootId)
                return;
            std::vector<uint32>& entries = index[lootId];
            if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                entries.push_back(entry);
        };

        for (auto const& pair : sObjectMgr->GetGameObjectTemplates())
        {
            GameObjectTemplate const& goTemplate = pair.second;
            addLootId(goTemplate.GetLootId(), goTemplate.entry);
            if (goTemplate.type == GAMEOBJECT_TYPE_CHEST)
            {
                addLootId(goTemplate.chest.chestPersonalLoot, goTemplate.entry);
                addLootId(goTemplate.chest.chestPushLoot, goTemplate.entry);
            }
        }

        return index;
    }
}

namespace
{
    /// item id -> the GOOBER gameobjects whose use spell hands the item out through a
    /// SPELL_EFFECT_LOOT effect (`spell_loot_template` keyed by the effect's MiscValue)
    /// or a SPELL_EFFECT_CREATE_ITEM effect (the effect's item).
    /// Such a gameobject has no loot view: the player-cast goober spell stores the item
    /// straight into the bags. The bool is the loot row's QuestRequired flag, or for a
    /// created item whether the goober is bound to a quest.
    std::unordered_map<uint32, std::vector<std::pair<uint32, bool>>> const& GetGameObjectSpellLootIndex()
    {
        static std::unordered_map<uint32, std::vector<std::pair<uint32, bool>>> const index = []
        {
            std::unordered_map<uint32, std::vector<std::pair<uint32, bool>>> built;
            for (auto const& pair : sObjectMgr->GetGameObjectTemplates())
            {
                GameObjectTemplate const& goTemplate = pair.second;
                if (goTemplate.type != GAMEOBJECT_TYPE_GOOBER || !goTemplate.goober.spell)
                    continue;
                SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(goTemplate.goober.spell, DIFFICULTY_NONE);
                if (!spellInfo)
                    continue;
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                {
                    if (effect.Effect == SPELL_EFFECT_CREATE_ITEM && effect.ItemType)
                    {
                        auto& entries = built[effect.ItemType];
                        std::pair<uint32, bool> const value{ goTemplate.entry, goTemplate.goober.questID != 0 };
                        if (std::find(entries.begin(), entries.end(), value) == entries.end())
                            entries.push_back(value);
                        continue;
                    }
                    if (effect.Effect != SPELL_EFFECT_LOOT || effect.MiscValue <= 0)
                        continue;
                    if (SpellInfo const* owner = sSpellMgr->GetSpellInfo(uint32(effect.MiscValue), DIFFICULTY_NONE); owner && owner->IsLootCrafting())
                        continue;
                    LootTemplate const* tmpl = LootTemplates_Spell.GetLootFor(uint32(effect.MiscValue));
                    if (!tmpl)
                        continue;
                    tmpl->ForEachStoreItem([&](LootStoreItem const& row)
                    {
                        if (row.type != LootStoreItem::Type::Item)
                            return;
                        auto& entries = built[row.itemid];
                        std::pair<uint32, bool> const value{ goTemplate.entry, row.needs_quest };
                        if (std::find(entries.begin(), entries.end(), value) == entries.end())
                            entries.push_back(value);
                    });
                }
            }
            return built;
        }();
        return index;
    }
}

namespace BotQuestDetail
{
    /// The gameobject entries whose loot can yield \a itemId, resolved from the
    /// world database and cached for the lifetime of the process.
    ///
    /// The item-objective hunt killed creatures only, so an item that comes out
    /// of a chest, a gathering node or a clickable quest object (item 10958 from
    /// Redridge's "Glinting Mud", item 13872 from Elwynn's "Bundle of Wood") was
    /// a dead end: `no_drop_source` rows in the triage ledger. The direction
    /// that has to come from SQL is item -> loot id (`gameobject_loot_template`,
    /// keyed like the creature one and followed through nested references in
    /// `reference_loot_template`); loot id -> gameobject comes from the loaded
    /// templates (GetGameObjectLootIdIndex).
    ///
    /// \a withoutQuest keeps only the rows the core can roll for a player who is
    /// *not* on the quest the item starts (`QuestRequired = 0`). An accept step
    /// looking for the item that starts its quest is in exactly that position -
    /// and a `QuestRequired = 1` row is skipped for such a player
    /// (`LootItem::AllowedForPlayer` -> `Player::HasQuestForItem`) - so such a
    /// row is not a source there. Quest 26296's item 58117 has one loot row and
    /// it is that one (a chicken-and-egg starter).
    std::vector<uint32> const& GetItemSourceGameObjects(uint32 itemId, bool withoutQuest /*= false*/)
    {
        static std::unordered_map<uint64, std::vector<uint32>> cache;
        // The lock is held through the fill, so no other thread can see
        // (or grow) this key's vector while it is being built.
        static std::mutex cacheMutex;

        // The (once-built, in-memory) indexes are fetched before the cache
        // lock, so no thread ever waits on the cache mutex for an index build.
        BotLootStoreIndex const& lootStore = GetGameObjectLootIndex();
        GetReferenceLootIndex();
        GetGameObjectLootIdIndex();
        GetGameObjectSpellLootIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);

        uint64 const key = (uint64(itemId) << 1) | (withoutQuest ? 1 : 0);
        auto itr = cache.find(key);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& entries = cache[key];
        std::unordered_map<uint32, std::vector<uint32>> const& lootIndex = GetGameObjectLootIdIndex();
        for (uint32 lootId : ResolveBotLootIds(lootStore, itemId, withoutQuest))
        {
            auto indexItr = lootIndex.find(lootId);
            if (indexItr == lootIndex.end())
                continue;      // a loot table no gameobject references (orphaned data)
            for (uint32 entry : indexItr->second)
                if (std::find(entries.begin(), entries.end(), entry) == entries.end())
                    entries.push_back(entry);
        }

        // A goober whose use spell loots the item into the bags is a source too.
        auto const& spellLoot = GetGameObjectSpellLootIndex();
        if (auto spellItr = spellLoot.find(itemId); spellItr != spellLoot.end())
            for (auto const& [entry, needsQuest] : spellItr->second)
                if ((!withoutQuest || !needsQuest) && std::find(entries.begin(), entries.end(), entry) == entries.end())
                    entries.push_back(entry);

        return entries;
    }

    /// The creature entries whose spell click hands \a itemId out: a `npc_spellclick_spells` spell with a
    /// SPELL_EFFECT_LOOT effect (`spell_loot_template` keyed by the effect's MiscValue) or a SPELL_EFFECT_CREATE_ITEM
    /// effect naming the item. The click's spell stores the item straight into the clicker's bags (no loot view),
    /// so such a creature is the item's source the way a dropper or a chest is. Built once, ascending.
    std::vector<uint32> const& GetItemSpellClickCreatures(uint32 itemId)
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
            {
                for (auto const& [npcEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(entry))
                {
                    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE);
                    if (!spellInfo)
                        continue;
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                    {
                        if (effect.Effect == SPELL_EFFECT_CREATE_ITEM && effect.ItemType)
                        {
                            built[effect.ItemType].push_back(entry);
                            continue;
                        }
                        if (effect.Effect != SPELL_EFFECT_LOOT || effect.MiscValue <= 0)
                            continue;
                        if (SpellInfo const* owner = sSpellMgr->GetSpellInfo(uint32(effect.MiscValue), DIFFICULTY_NONE); owner && owner->IsLootCrafting())
                            continue;
                        if (LootTemplate const* loot = LootTemplates_Spell.GetLootFor(uint32(effect.MiscValue)))
                            loot->ForEachStoreItem([&](LootStoreItem const& row)
                            {
                                if (row.type == LootStoreItem::Type::Item)
                                    built[row.itemid].push_back(entry);
                            });
                    }
                }
            }
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "spell_click_item_index").By("framework").UInt("items", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        static std::vector<uint32> const none;
        auto const itr = index.find(itemId);
        return itr != index.end() ? itr->second : none;
    }

    /// True when the world spawns \a entry anywhere (any map, any phase) - the
    /// test that separates a kill objective the bot can hunt from a credit
    /// placeholder. Resolved from `world.creature` and cached for the process
    /// lifetime, like the item drop sources (the spawn table does not change while
    /// the server runs).
    bool CreatureEntryIsSpawned(uint32 entry)
    {
        return GetCreatureSpawnIndex().contains(entry);
    }

    /// The incomplete MONSTER objectives of \a questId whose creature entry the
    /// world never spawns. The core credits such an objective by *entry*
    /// (`Player::KilledMonsterCredit` -> `UpdateQuestObjectiveProgress`), so
    /// nothing can be killed for it and the client's interaction is the only thing
    /// that delivers it. Quest 26209's four "Clue #N obtained" rows are the case in
    /// this data: they name the info creatures 42414-42417, none of which has a
    /// spawn in any table, and the homeless NPCs' priced gossip option credits them
    /// (local_sql_fixes/world/2026_09_26_02_world_quest_26209.sql).
    std::vector<uint32> GetSpawnlessMonsterObjectives(Player* bot, uint32 questId)
    {
        std::vector<uint32> entries;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return entries;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_MONSTER)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            if (objective.ObjectID <= 0)
                continue;

            uint32 const entry = uint32(objective.ObjectID);
            if (CreatureEntryIsSpawned(entry))
                continue;

            entries.push_back(entry);
        }

        return entries;
    }

    // The spell a gameobject's lock names as its key (LOCK_KEY_SPELL), the one a
    // client's click casts at the object (WorldSession::HandleCastSpellOpcode lets a
    // player cast it unlearned: Player.cpp's GetSpellForLock check). Use() alone skips
    // the lock and the spell, so a door that summons by its key spell does nothing.
    SpellInfo const* GetLockKeySpell(GameObject const* go)
    {
        if (!go)
            return nullptr;

        LockEntry const* lock = sLockStore.LookupEntry(go->GetGOInfo()->GetLockId());
        if (!lock)
            return nullptr;

        for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
            if (lock->Type[i] == LOCK_KEY_SPELL)
                return sSpellMgr->GetSpellInfo(lock->Index[i], go->GetMap()->GetDifficultyID());

        return nullptr;
    }

    /// True when \a go is a gameobject whose *use* runs server-side logic: a
    /// SmartGameObjectAI script, a C++ script (`gameobject_template.ScriptId`) or a spell the use casts.
    /// A plain doodad standing at the same spot cannot be what credits a quest -
    /// and using one would only log "tries to use object of unknown type"
    /// (`GameObject::Use`).
    bool GameObjectIsScripted(GameObject* go)
    {
        GameObjectTemplate const* info = go->GetGOInfo();
        if (!info)
            return false;

        // A spellcaster object (type 22, the allied DK starter's Death Gate,
        //) runs its logic through the spell it casts on use.
        if (info->type == GAMEOBJECT_TYPE_SPELLCASTER && info->spellCaster.spell)
            return true;

        // A chest with a spell makes each user cast it on the first opening: its credit is the chest's own.
        if (info->type == GAMEOBJECT_TYPE_CHEST && info->chest.spell)
            return true;

        return info->AIName == "SmartGameObjectAI" || info->ScriptId != 0;
    }

    /// True when \a go is a spellcaster portal whose teleport lands in a zone owned
    /// by the other faction (AreaTable FactionGroupMask of the destination zone).
    /// The Non-Evoker Dracthyr starter stands "Portal to Stormwind"
    /// (462394) and "Portal to Orgrimmar" (467029) on one point, both crediting the
    /// same objective, so nearest-wins picked either; a player only clicks their own.
    bool IsOppositeFactionPortal(Player* bot, GameObject* go)
    {
        GameObjectTemplate const* info = go->GetGOInfo();
        if (!info || info->type != GAMEOBJECT_TYPE_SPELLCASTER || !info->spellCaster.spell)
            return false;

        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(info->spellCaster.spell, DIFFICULTY_NONE);
        if (!spellInfo)
            return false;

        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if (!effect.IsEffect(SPELL_EFFECT_TELEPORT_UNITS) && !effect.IsEffect(SPELL_EFFECT_TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN))
                continue;

            SpellTargetPosition const* dest = sSpellMgr->GetSpellTargetPosition(spellInfo->Id, effect.EffectIndex);
            if (!dest)
                continue;

            uint32 const zoneId = sTerrainMgr.GetZoneId(PhasingHandler::GetEmptyPhaseShift(), dest->GetMapId(), *dest);
            AreaTableEntry const* zone = sAreaTableStore.LookupEntry(zoneId);
            if (!zone)
                continue;

            uint8 const ownMask = bot->GetTeam() == ALLIANCE ? AREATEAM_ALLY : AREATEAM_HORDE;
            if ((zone->FactionGroupMask & AREATEAM_ANY) && !(zone->FactionGroupMask & ownMask))
                return true;
        }

        return false;
    }

    /// The scripted gameobject closest to the point \a x,\a y,\a z - the object an
    /// objective step's own guide point names, which a client's click would target.
    /// The range is measured from that point and not from the bot, so a bot still
    /// walking in cannot match a different object on the way; nullptr when none
    /// stands there.
    GameObject* FindObjectiveGameObject(Player* bot, float x, float y, float z, float range)
    {
        constexpr float OBJECT_ON_POINT_SPELLCASTER_YD = 10.0f;
        std::list<GameObject*> gameObjects;
        bot->GetGameObjectListWithEntryInGrid(gameObjects, 0, range);

        GameObject* nearest = nullptr;
        float nearestDistance = 0.0f;
        for (GameObject* go : gameObjects)
        {
            if (!go->InSamePhase(bot) || !GameObjectIsScripted(go))
                continue;

            float const distance = go->GetDistance(x, y, z);
            if (distance <= range && IsOppositeFactionPortal(bot, go))
                continue;
            if (distance > range)
                continue;

            // A spellcaster standing away from the point is not the object the point names (its credit, when it has
            // one, is the spell-credit search's); using a portal there only teleports the bot off its route.
            if (go->GetGoType() == GAMEOBJECT_TYPE_SPELLCASTER && distance > OBJECT_ON_POINT_SPELLCASTER_YD)
                continue;

            if (!nearest || distance < nearestDistance)
            {
                nearest = go;
                nearestDistance = distance;
            }
        }

        return nearest;
    }

    /// \a text as a gossip text match compares it: leading and trailing whitespace dropped and every internal
    /// whitespace run collapsed to one space (Zygor's "I am ready, Highlord.  Let the siege of Light's Hope begin!" carries
    /// a doubled space the core's OptionText does not).
    std::string NormalizeGossipText(std::string_view text)
    {
        std::string out;
        out.reserve(text.size());
        bool pendingSpace = false;
        for (char c : text)
        {
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
            {
                pendingSpace = !out.empty();
                continue;
            }
            if (pendingSpace)
                out.push_back(' ');
            pendingSpace = false;
            out.push_back(c);
        }
        return out;
    }

    /// The option of \a menu with GossipOptionID \a gossipOptionId, else the one whose OptionText equals
    /// \a text (case-insensitive, after NormalizeGossipText on both). This world DB's gossip_menu_option rows mostly carry
    /// negative placeholder GossipOptionIDs, not the retail ids Zygor's `|gossip N` names, so the text is the match that
    /// holds there. \a pickedBy gets "step_gossip_id" or "step_gossip_text"; nullptr when neither matches.
    GossipMenuItem const* FindGossipOptionByIdOrText(GossipMenu const& menu, int32 gossipOptionId, std::string_view text,
        char const** pickedBy /*= nullptr*/)
    {
        if (gossipOptionId)
            if (GossipMenuItem const* item = menu.GetItem(gossipOptionId))
            {
                if (pickedBy)
                    *pickedBy = "step_gossip_id";
                return item;
            }
        std::string const wanted = NormalizeGossipText(text);
        if (wanted.empty())
            return nullptr;
        for (GossipMenuItem const& item : menu.GetMenuItems())
            if (StringEqualI(NormalizeGossipText(item.OptionText), wanted))
            {
                if (pickedBy)
                    *pickedBy = "step_gossip_text";
                return &item;
            }
        return nullptr;
    }
} // namespace BotQuestDetail

namespace
{

    /// Where a teleport gameobject's spell (a goober's or a spellcaster's) puts the player who uses it: the
    /// spell_target_position of its teleport effect. False for any other object.
    bool TeleportObjectLanding(GameObject const* go, WorldLocation& landing, uint32& spellId)
    {
        GameObjectTemplate const* info = go ? go->GetGOInfo() : nullptr;
        if (!info)
            return false;
        spellId = info->type == GAMEOBJECT_TYPE_GOOBER ? info->goober.spell
            : info->type == GAMEOBJECT_TYPE_SPELLCASTER ? info->spellCaster.spell : 0;
        SpellInfo const* spell = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (!spell)
            return false;
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_TELEPORT_UNITS))
                if (SpellTargetPosition const* pos = sSpellMgr->GetSpellTargetPosition(spellId, effect.EffectIndex))
                {
                    landing.WorldRelocate(*pos);
                    return true;
                }
        return false;
    }

    /// The most gossip pages a gameobject's chain is followed through after the step's own pick.
    constexpr uint32 BOT_GAMEOBJECT_GOSSIP_CHAIN_MAX_PAGES = 8;

    /// A gameobject gossip whose pages a player reads through one at a time (the Embassy Visitor Log
    /// 378435: 28713 -> 91131 -> 91132 -> 91133, each option's ActionMenuID opening the next page, the last
    /// page's pick being what its SmartGameObjectAI credits). After the step's pick, while the pick opened a new
    /// page of the same object's gossip that offers exactly one option, pick it through the handler a client's
    /// pick drives. Stops on a closed gossip, an empty page, a page of more than one option (a choice the guide
    /// did not name), a page already visited, or BOT_GAMEOBJECT_GOSSIP_CHAIN_MAX_PAGES. The object and the menu
    /// are re-read after every pick: the object's script may close the gossip or despawn it.
    void FollowGameObjectGossipChain(Player* bot, ObjectGuid goGuid, uint32 goEntry, uint32 firstMenuId, uint32 questId)
    {
        std::set<uint32> visited = { firstMenuId };
        for (uint32 page = 1; page <= BOT_GAMEOBJECT_GOSSIP_CHAIN_MAX_PAGES; ++page)
        {
            if (!bot->PlayerTalkClass->GetInteractionData().IsInteractingWith(goGuid, PlayerInteractionType::Gossip))
                return;                                         // the pick closed the gossip (a script's close)
            GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
            uint32 const menuId = menu.GetMenuId();
            if (menu.Empty() || visited.count(menuId))
                return;                                         // no new page: the pick's own effect was the end
            if (menu.GetMenuItemCount() != 1)
            {
                InteractEvBot("gossip", bot, goEntry, goGuid, questId, "chain_stopped").Int("menu", menuId)
                    .UInt("options", menu.GetMenuItemCount()).UInt("page", page).Str("reason", "several_options").Emit();
                return;
            }
            GameObject* go = ObjectAccessor::GetGameObject(*bot, goGuid);
            if (!go || !go->IsInWorld())
                return;
            visited.insert(menuId);
            GossipMenuItem const& item = menu.GetMenuItems().front();
            int32 const optionId = item.GossipOptionID;
            std::string const text = item.OptionText;
            WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
            select.GossipUnit = goGuid;
            select.GossipOptionID = optionId;
            select.GossipID = int32(menuId);
            bot->GetSession()->HandleGossipSelectOptionOpcode(select);
            InteractEvBot("gossip", bot, goEntry, goGuid, questId, "picked").Int("option", optionId).Int("menu", menuId)
                .Str("option_text", text).Bool("chained", true).UInt("page", page).Emit();
        }
        InteractEvBot("gossip", bot, goEntry, goGuid, questId, "chain_stopped")
            .Int("menu", bot->PlayerTalkClass->GetGossipMenu().GetMenuId()).UInt("page", BOT_GAMEOBJECT_GOSSIP_CHAIN_MAX_PAGES)
            .Str("reason", "page_bound").Emit();
    }
}

namespace BotQuestDetail
{
    /// After a gameobject's use opened its gossip (a goober's gossipID, or its script's menu), pick the
    /// option the step names by GossipOptionID through the handler a client's pick drives. False when the step
    /// names none or the open menu does not offer it (the use's own effect is then all the click does).
    bool SelectGameObjectGossipOption(Player* bot, GameObject* go, int32 gossipOptionId, uint32 questId, std::string_view gossipOptionText /*= {}*/)
    {
        if (!bot || !go || (!gossipOptionId && NormalizeGossipText(gossipOptionText).empty()))
            return false;
        GossipMenu const& menu = bot->PlayerTalkClass->GetGossipMenu();
        uint32 const menuId = menu.GetMenuId();
        char const* pickedBy = "";
        GossipMenuItem const* item = FindGossipOptionByIdOrText(menu, gossipOptionId, gossipOptionText, &pickedBy);
        if (!item)
        {
            // An empty menu: the use opened no gossip (an activated waygate teleports instead); nothing to say.
            if (!menu.Empty())
                InteractEvBot("gossip", bot, go->GetEntry(), go->GetGUID(), questId, "no_option").Int("option", gossipOptionId).Int("menu", menuId)
                    .Str("step_option_text", std::string(gossipOptionText)).UInt("options", menu.GetMenuItemCount()).Emit();
            return false;
        }
        std::string const text = item->OptionText;
        int32 const pickedOptionId = item->GossipOptionID;
        WorldPackets::NPC::GossipSelectOption select((WorldPacket(CMSG_GOSSIP_SELECT_OPTION)));
        select.GossipUnit = go->GetGUID();
        select.GossipOptionID = pickedOptionId;
        select.GossipID = int32(menuId);
        ObjectGuid const goGuid = go->GetGUID();
        uint32 const goEntry = go->GetEntry();
        bot->GetSession()->HandleGossipSelectOptionOpcode(select);
        InteractEvBot("gossip", bot, goEntry, goGuid, questId, "picked").Int("option", pickedOptionId).Int("menu", menuId)
            .Str("picked_by", pickedBy).Str("option_text", text).Emit();
        FollowGameObjectGossipChain(bot, goGuid, goEntry, menuId, questId);
        return true;
    }

    /// True when a spawned creature or gameobject loots \a itemId.
    bool ItemHasSpawnedLootSource(uint32 itemId)
    {
        for (uint32 entry : GetItemSourceCreatures(itemId))
            if (CreatureEntryIsSpawned(entry))
                return true;
        for (uint32 entry : GetItemSourceGameObjects(itemId))
            if (!BotWorldIndex::GameObjectSpawns(entry).empty())
                return true;
        return false;
    }

    /// The first ITEM objective of \a questId that the bot has not collected
    /// yet, as its item id. Item objectives are only credited by *having* the
    /// item, so an uncollected one means the bot still has to loot the drop.
    /// An optional objective (one of several books, any four of which count) is
    /// picked only when a spawned creature or gameobject loots its item; when
    /// every open one lacks such a source, the first open one is returned.
    bool FindIncompleteItemObjective(Player* bot, uint32 questId, uint32& itemId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        uint32 unsourcedOptional = 0;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_ITEM)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;

            if ((objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && !ItemHasSpawnedLootSource(uint32(objective.ObjectID)))
            {
                if (!unsourcedOptional)
                    unsourcedOptional = uint32(objective.ObjectID);
                continue;
            }

            itemId = objective.ObjectID;
            return true;
        }

        if (unsourcedOptional)
        {
            itemId = unsourcedOptional;
            return true;
        }
        return false;
    }

    /// True when \a step is a `collect` whose own item is not one of
    /// its quest's ITEM objectives - a source item the quest hands out through
    /// its `ItemDrop` list and the player turns into the objective item (a sword
    /// looted from a rack and channelled at a runeforge into the item the quest
    /// asks for). Holding such an item credits nothing, so the objective-driven
    /// hunt never looks for it: the step's own item is the one to loot.
    bool IsCollectSourceItemStep(BotGuideStep const& step)
    {
        if (step.Action != BotGuideAction::Collect || !step.QuestId || !step.ItemId)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == step.ItemId)
                return false;

        return true;
    }

    /// True when the row's own Zygor objective (`|q Q/O`, 1-based) of \a questId is complete (Player::IsQuestObjectiveComplete: the
    /// count reached Amount, or a nonzero credit for area trigger / criteria tree objectives) while the quest's
    /// other objectives may not be: the row is done (a `collect ... |q 66112/2` after its item filled).
    bool StepOwnObjectiveFull(Player* bot, BotGuideStep const& step, uint32 questId)
    {
        if (!questId || step.QuestId != questId || step.ObjectiveIndex < 1)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        QuestObjective const* objective = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        if (!objective)
            return false;
        return IsGuideQuestObjectiveDone(bot, questId, *objective) || StepLaterItemObjectiveFull(bot, step, questId);
    }

    /// A `click` row whose quest has a full hidden ITEM objective for an item a later row of the same Zygor step collects or
    /// uses: the click only sourced that item, and the visible objective the row names is made by those later rows.
    bool StepLaterItemObjectiveFull(Player* bot, BotGuideStep const& step, uint32 questId)
    {
        if (step.Action != BotGuideAction::Click || step.LaterItemIds.empty() || !questId || step.QuestId != questId)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_ITEM && (objective.Flags & QUEST_OBJECTIVE_FLAG_HIDDEN)
                && std::find(step.LaterItemIds.begin(), step.LaterItemIds.end(), uint32(objective.ObjectID)) != step.LaterItemIds.end()
                && IsGuideQuestObjectiveDone(bot, questId, objective))
                return true;
        return false;
    }

    /// How many of a source item the step collects - Zygor's count on the row, 1 without one.
    uint32 SourceItemCollectCount(BotGuideStep const& step)
    {
        return std::max<uint32>(1, step.ItemCount);
    }
} // namespace BotQuestDetail

namespace
{

    /// creature loot id (`CreatureDifficulty::LootID`, what `Creature::GetLootId`
    /// reads) -> the creature entries that carry it on any difficulty, ascending.
    std::unordered_map<uint32, std::vector<uint32>> const& GetCreatureLootIdIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
                for (auto const& diffPair : tmpl.difficultyStore)
                    built[diffPair.second.LootID].push_back(entry);
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "creature_loot_id_index").By("framework").UInt("loot_ids", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }
}

namespace BotQuestDetail
{
    /// The creature entries whose loot can contain \a itemId, resolved from the
    /// world database and cached for the lifetime of the process.
    ///
    /// The compiled guide's `collect` steps carry no creature id (Zygor names
    /// the mob on a sibling `kill` step, and several guides omit even that), so
    /// an item objective has to find its own drop source. creature_loot_template
    /// is keyed by the *creature difficulty's* LootID rather than by the creature
    /// entry (see Creature::GetLootId), hence the join; reference rows are
    /// followed through nested references as the core rolls them.
    ///
    /// \a withoutQuest keeps only the rows the core can roll for a player who is
    /// *not* on the quest \a itemId starts (`QuestRequired = 0`, see
    /// GetItemSourceGameObjects).
    std::vector<uint32> const& GetItemSourceCreatures(uint32 itemId, bool withoutQuest /*= false*/)
    {
        static std::unordered_map<uint64, std::vector<uint32>> cache;
        // See GetItemSourceGameObjects.
        static std::mutex cacheMutex;

        // See GetItemSourceGameObjects.
        BotLootStoreIndex const& lootStore = GetCreatureLootIndex();
        GetReferenceLootIndex();
        GetCreatureLootIdIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);

        uint64 const key = (uint64(itemId) << 1) | (withoutQuest ? 1 : 0);
        auto itr = cache.find(key);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& entries = cache[key];
        std::unordered_map<uint32, std::vector<uint32>> const& lootIdToEntries = GetCreatureLootIdIndex();
        for (uint32 lootId : ResolveBotLootIds(lootStore, itemId, withoutQuest))
            if (auto itr2 = lootIdToEntries.find(lootId); itr2 != lootIdToEntries.end())
                entries.insert(entries.end(), itr2->second.begin(), itr2->second.end());
        SortUnique(entries);

        return entries;
    }

    /// The startup index (BotWorldIndex), no query; \a table is "creature" or "gameobject".
    PhasedSpawnInfo const& GetPhasedSpawnInfo(std::string const& table, uint32 entry)
    {
        return table == "gameobject" ? BotWorldIndex::GameObject(entry) : BotWorldIndex::Creature(entry);
    }

    /// Level objective entry -> the counter entries behind it: a SEQUENCED MONSTER objective directly followed by a
    /// HIDDEN and OPTIONAL MONSTER objective of the same quest, whose count the quest's script turns into the level
    /// objective's credit. Built once.
    std::unordered_map<uint32, std::vector<uint32>> const& GetCounterObjectiveIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            uint32 const counterFlags = QUEST_OBJECTIVE_FLAG_HIDDEN | QUEST_OBJECTIVE_FLAG_OPTIONAL;
            for (auto const& [questId, quest] : sObjectMgr->GetQuestTemplates())
            {
                QuestObjectives const& objectives = quest->GetObjectives();
                for (std::size_t i = 1; i < objectives.size(); ++i)
                {
                    QuestObjective const& level = objectives[i - 1];
                    QuestObjective const& counter = objectives[i];
                    if (level.Type == QUEST_OBJECTIVE_MONSTER && level.ObjectID > 0 && (level.Flags & QUEST_OBJECTIVE_FLAG_SEQUENCED)
                        && counter.Type == QUEST_OBJECTIVE_MONSTER && counter.ObjectID > 0 && (counter.Flags & counterFlags) == counterFlags)
                        built[uint32(level.ObjectID)].push_back(uint32(counter.ObjectID));
                }
            }
            for (auto& pair : built)
                SortUnique(pair.second);
            return built;
        }();
        return index;
    }

    /// KillCredit entry -> the creature template entries that name it in
    /// `KillCredit[0..MAX_KILL_CREDIT)`, or whose SmartAI death event casts a spell with a KILL_CREDIT/KILL_CREDIT2
    /// effect naming it, ascending. Built once.
    std::unordered_map<uint32, std::vector<uint32>> const& GetKillCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            auto const start = std::chrono::steady_clock::now();
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, tmpl] : sObjectMgr->GetCreatureTemplates())
                for (uint32 credit : tmpl.KillCredit)
                    if (credit)
                        built[credit].push_back(entry);
            std::string const deathCasts = Trinity::StringFormat("SELECT entryorguid, action_param1 FROM smart_scripts"
                " WHERE source_type = 0 AND event_type = {} AND action_type IN ({}, {}, {})", uint32(SMART_EVENT_DEATH),
                uint32(SMART_ACTION_CAST), uint32(SMART_ACTION_SELF_CAST), uint32(SMART_ACTION_INVOKER_CAST));
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncSaiKillCredit, [&] { return WorldDatabase.Query(deathCasts.c_str()); }))
                do
                {
                    Field* fields = result->Fetch();
                    int64 const owner = fields[0].GetInt64();
                    uint32 entry = owner > 0 ? uint32(owner) : 0;
                    if (owner < 0)
                        if (CreatureData const* data = sObjectMgr->GetCreatureData(ObjectGuid::LowType(-owner)))
                            entry = data->id;
                    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(fields[1].GetUInt32(), DIFFICULTY_NONE);
                    if (!entry || !spellInfo)
                        continue;
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                        if ((effect.Effect == SPELL_EFFECT_KILL_CREDIT || effect.Effect == SPELL_EFFECT_KILL_CREDIT2) && effect.MiscValue > 0)
                            built[uint32(effect.MiscValue)].push_back(entry);
                } while (result->NextRow());
            for (auto& pair : built)
                SortUnique(pair.second);
            BotEvent("Debug", "startup", "kill_credit_index").By("framework").UInt("credit_entries", built.size())
                .Int("us", std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count()).Emit();
            return built;
        }();
        return index;
    }

    /// The creatures whose death credits \a creditEntry: the entry itself when the
    /// world spawns it, plus every creature of GetKillCreditIndex, most-spawned first.
    /// A level objective's entry that none of these, no SmartAI kill credit and no
    /// spell click credits is hunted through its counter's creatures
    /// (GetCounterObjectiveIndex).
    ///
    /// A MONSTER objective's ObjectID is often a *credit* entry the world never spawns
    /// - "Skullsplitter Troll" (43024), "Splinter Fist Ogre Proxy Kill Credit" (43754),
    /// "Raven Hill Ghoul Kill Credit" (44032) - because the credit arrives with the
    /// death of the real creatures, which name it in `KillCredit1`
    /// (`Player::KilledMonster` credits every `KillCredit` of the corpse). A hunt for
    /// such an objective therefore has to be a hunt for those templates, and a step
    /// that names no creature of its own (Zygor's counted-kill form, "#16# Skullsplitter
    /// Trolls |q 26779/1") has no other way to find a target at all. Cached per credit
    /// entry; entries with no spawn at all are dropped, because they can never be found.
    std::vector<uint32> const& GetKillCreditCreatures(uint32 creditEntry)
    {
        static std::unordered_map<uint32, std::vector<uint32>> cache;
        // Map threads call this; the index is built before the lock is taken.
        static std::mutex cacheMutex;

        auto const& index = GetKillCreditIndex();
        auto const& counterIndex = GetCounterObjectiveIndex();
        auto const& saiCredits = GetSaiCreditIndex();
        auto const& clickCredits = GetSpellClickCreditIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);

        auto itr = cache.find(creditEntry);
        if (itr != cache.end())
            return itr->second;

        std::vector<uint32>& entries = cache[creditEntry];
        if (!creditEntry)
            return entries;

        auto const addSpawnedCreditors = [&entries, &index](uint32 credit)
        {
            auto const add = [&entries](uint32 entry)
            {
                if (GetPhasedSpawnInfo("creature", entry).Spawns && std::ranges::find(entries, entry) == entries.end())
                    entries.push_back(entry);
            };
            add(credit);
            if (auto const credited = index.find(credit); credited != index.end())
                for (uint32 entry : credited->second)
                    add(entry);
        };

        addSpawnedCreditors(creditEntry);
        if (entries.empty() && !saiCredits.contains(creditEntry) && !clickCredits.contains(creditEntry))
            if (auto const counters = counterIndex.find(creditEntry); counters != counterIndex.end())
                for (uint32 counter : counters->second)
                    addSpawnedCreditors(counter);

        std::stable_sort(entries.begin(), entries.end(), [](uint32 left, uint32 right)
        {
            return GetPhasedSpawnInfo("creature", left).Spawns > GetPhasedSpawnInfo("creature", right).Spawns;
        });

        return entries;
    }

    std::unordered_map<uint32, std::vector<SaiCreditSource>> const& GetSaiCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<SaiCreditSource>> const credited = []
        {
            std::unordered_map<uint32, std::vector<SaiCreditSource>> built;
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncSaiKillCredit, [] {
                    return WorldDatabase.Query("SELECT action_param1, source_type, entryorguid FROM smart_scripts WHERE action_type = 33"); }))
                do
                {
                    Field* fields = result->Fetch();
                    SaiCreditSource const source(fields[1].GetInt32(), fields[2].GetInt32());
                    std::vector<SaiCreditSource>& sources = built[fields[0].GetUInt32()];
                    if (std::find(sources.begin(), sources.end(), source) == sources.end())
                        sources.push_back(source);
                } while (result->NextRow());
            return built;
        }();
        return credited;
    }

    std::unordered_map<uint32, std::vector<SaiCreditSource>> const& GetSaiItemIndex()
    {
        static std::unordered_map<uint32, std::vector<SaiCreditSource>> const given = []
        {
            std::unordered_map<uint32, std::vector<SaiCreditSource>> built;
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, [&] { return WorldDatabase.Query("SELECT action_param1, source_type, entryorguid FROM smart_scripts WHERE action_type = 56"); }))
                do
                {
                    Field* fields = result->Fetch();
                    SaiCreditSource const source(fields[1].GetInt32(), fields[2].GetInt32());
                    std::vector<SaiCreditSource>& sources = built[fields[0].GetUInt32()];
                    if (std::find(sources.begin(), sources.end(), source) == sources.end())
                        sources.push_back(source);
                } while (result->NextRow());
            return built;
        }();
        return given;
    }
} // namespace BotQuestDetail

namespace
{

    bool SaiCreditsCreature(uint32 entry)
    {
        return GetSaiCreditIndex().contains(entry);
    }

    /// A spawned creature's SmartAI summons \a entry for a player who comes near it (an out of combat line of sight
    /// event, or an event linked to one). A summon behind any other event does not count: a bot may never set it off.
    /// Built once from the scripts and cached for the process lifetime.
    bool SaiSummonsCreatureOnApproach(uint32 entry)
    {
        static std::unordered_set<uint32> const summoned = []
        {
            std::unordered_set<uint32> built;
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, []
                {
                    return WorldDatabase.Query("SELECT s.action_param1, s.entryorguid FROM smart_scripts s "
                        "WHERE s.source_type = 0 AND s.action_type = 12 AND (s.event_type = 10 OR (s.event_type = 61 AND EXISTS "
                        "(SELECT 1 FROM smart_scripts p WHERE p.source_type = 0 AND p.entryorguid = s.entryorguid "
                        "AND p.link = s.id AND p.event_type = 10)))");
                }))
                do
                {
                    Field* fields = result->Fetch();
                    int64 const source = fields[1].GetInt64();
                    if (source < 0 ? sObjectMgr->GetCreatureData(ObjectGuid::LowType(-source)) != nullptr : CreatureEntryIsSpawned(uint32(source)))
                        built.insert(fields[0].GetUInt32());
                } while (result->NextRow());
            return built;
        }();
        return summoned.contains(entry);
    }
}

namespace BotQuestDetail
{
    /// Credit entry -> the spells with a SPELL_EFFECT_KILL_CREDIT / SPELL_EFFECT_KILL_CREDIT2 effect whose
    /// MiscValue is that entry, ascending, one id per spell across difficulties. Built once from the spell store.
    std::unordered_map<uint32, std::vector<uint32>> const& GetSpellCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            BotPerf::Timed(BotPerf::Id::SyncSpellKillCredit, [&]
            {
                sSpellMgr->ForEachSpellInfo([&](SpellInfo const* spellInfo)
                {
                    // The list is walked, not MAX_SPELL_EFFECTS (`SpellInfo::GetEffect` asserts past the data).
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                        if ((effect.Effect == SPELL_EFFECT_KILL_CREDIT || effect.Effect == SPELL_EFFECT_KILL_CREDIT2) && effect.MiscValue > 0)
                            built[uint32(effect.MiscValue)].push_back(spellInfo->Id);
                });
                return 0;
            });
            for (auto& pair : built)
                SortUnique(pair.second);
            return built;
        }();
        return index;
    }

    /// Credit entry -> the (spellclick creature entry, click spell) pairs whose click gives that credit: the spell
    /// carries a SPELL_EFFECT_KILL_CREDIT / KILL_CREDIT2 effect naming the entry, or the clicked creature's own SmartAI
    /// credits an entry other than the creature's (or casts a spell with such an effect) on the click (SMART_EVENT_ON_SPELLCLICK) or on being hit
    /// (SMART_EVENT_SPELLHIT) by the click spell or a spell its TRIGGER_SPELL/TRIGGER_MISSILE/FORCE_CAST/FORCE_CAST_2
    /// effects cast, two levels deep, from that row or along its link chain. Built once from the creature templates with
    /// UNIT_NPC_FLAG_SPELLCLICK and the npc_spellclick_spells rows.
    std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> const& GetSpellClickCreditIndex()
    {
        static std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> const index = []
        {
            std::unordered_map<uint32, std::vector<std::pair<uint32, uint32>>> built;
            auto const add = [&built](uint32 credit, uint32 entry, uint32 spellId)
            {
                auto& list = built[credit];
                std::pair<uint32, uint32> const source(entry, spellId);
                if (std::find(list.begin(), list.end(), source) == list.end())
                    list.push_back(source);
            };
            auto const castSpells = [](auto&& self, uint32 spellId, uint32 depth, std::vector<uint32>& spells) -> void
            {
                spells.push_back(spellId);
                SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                if (!spellInfo || depth >= 2)
                    return;
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                    if (effect.TriggerSpell && effect.TriggerSpell != spellId
                        && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_MISSILE)
                            || effect.IsEffect(SPELL_EFFECT_FORCE_CAST) || effect.IsEffect(SPELL_EFFECT_FORCE_CAST_2)))
                        self(self, effect.TriggerSpell, depth + 1, spells);
            };
            for (auto const& [entry, creatureTemplate] : sObjectMgr->GetCreatureTemplates())
            {
                if (!(creatureTemplate.npcflag & UNIT_NPC_FLAG_SPELLCLICK))
                    continue;
                SmartAIEventList const events = creatureTemplate.AIName == "SmartAI"
                    ? sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE) : SmartAIEventList();
                for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(entry))
                {
                    SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE);
                    if (!spellInfo)
                        continue;
                    for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                        if ((effect.Effect == SPELL_EFFECT_KILL_CREDIT || effect.Effect == SPELL_EFFECT_KILL_CREDIT2) && effect.MiscValue > 0)
                            add(uint32(effect.MiscValue), entry, info.spellId);
                    if (events.empty())
                        continue;
                    std::vector<uint32> spells;
                    castSpells(castSpells, info.spellId, 0, spells);
                    std::vector<uint32> credits;
                    for (SmartScriptHolder const& holder : events)
                        if (holder.event.type == SMART_EVENT_ON_SPELLCLICK || (holder.event.type == SMART_EVENT_SPELLHIT
                                && std::find(spells.begin(), spells.end(), holder.event.spellHit.spell) != spells.end()))
                        {
                            AppendSaiLinkCredits(events, holder, credits);
                            AppendSaiLinkCastCredits(events, holder, credits);
                        }
                    for (uint32 credit : credits)
                        if (credit != entry)
                            add(credit, entry, info.spellId);
                }
            }
            return built;
        }();
        return index;
    }

    /// A sticky kill row is shown beside the steps after it and not waited on: this is how far ahead (in guide steps) a
    /// row of the same objective is looked for to hold the bot instead.
    constexpr uint32 BOT_STICKY_HOLD_STEPS = 10;

    /// A later row of the route, within BOT_STICKY_HOLD_STEPS guide steps and not sticky itself, names the row's quest
    /// objective.
    bool LaterRowHoldsObjective(BotGuideRoute const& route, uint32 index, BotGuideStep const& step)
    {
        for (uint32 i = index + 1; i < route.Steps.size(); ++i)
        {
            BotGuideStep const& later = route.Steps[i];
            if (later.Order > step.Order + BOT_STICKY_HOLD_STEPS)
                break;
            if (!later.Sticky && later.QuestId == step.QuestId && later.ObjectiveIndex == step.ObjectiveIndex)
                return true;
        }
        return false;
    }

    bool SpellClickIsTheCredit(uint32 creditEntry)
    {
        return GetSpellClickCreditIndex().contains(creditEntry)
            && std::ranges::all_of(GetKillCreditCreatures(creditEntry), [creditEntry](uint32 killer)
            {
                return killer == creditEntry || SpellClickCreditsEntry(killer, creditEntry);
            });
    }

    bool SpellClickCreditsEntry(uint32 clickNpc, uint32 creditEntry)
    {
        auto const& index = GetSpellClickCreditIndex();
        auto const it = index.find(creditEntry);
        if (it == index.end())
            return false;
        return std::any_of(it->second.begin(), it->second.end(), [clickNpc](auto const& pair) { return pair.first == clickNpc; });
    }

    bool SpellClickCanCreditEntry(uint32 clickNpc, uint32 creditEntry)
    {
        if (SpellClickCreditsEntry(clickNpc, creditEntry))
            return true;
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(clickNpc);
        if (!creatureTemplate)
            return false;
        // A C++ script on the creature (npc_drowning_watchman credits 36450).
        if (creatureTemplate->ScriptID)
            return true;
        // SmartAI rows on the creature (Staff of Disintegration 240963 credits 240919).
        if (creatureTemplate->AIName == "SmartAI" && !sSmartScriptMgr->GetScript(int32(clickNpc), SMART_SCRIPT_TYPE_CREATURE).empty())
            return true;
        // A spell script on one of its click spells.
        for (auto const& [clickEntry, info] : sObjectMgr->GetSpellClickInfoMapBounds(clickNpc))
        {
            auto const bounds = sObjectMgr->GetSpellScriptsBounds(info.spellId);
            if (bounds.first != bounds.second)
                return true;
        }
        return false;
    }

    bool GossipSelectSpellCreditsEntry(uint32 npcEntry, uint32 creditEntry)
    {
        CreatureTemplate const* creatureTemplate = sObjectMgr->GetCreatureTemplate(npcEntry);
        if (!creatureTemplate || creatureTemplate->AIName != "SmartAI")
            return false;
        SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(npcEntry), SMART_SCRIPT_TYPE_CREATURE);
        auto const credits = [creditEntry](SmartScriptHolder const& holder)
        {
            switch (holder.action.type)
            {
                case SMART_ACTION_CAST:
                case SMART_ACTION_SELF_CAST:
                case SMART_ACTION_INVOKER_CAST:
                    return SpellCreditsEntry(holder.action.cast.spell, creditEntry);
                case SMART_ACTION_CROSS_CAST:
                    return SpellCreditsEntry(holder.action.crossCast.spell, creditEntry);
                default:
                    return false;
            }
        };
        for (SmartScriptHolder const& holder : events)
        {
            if (holder.event.type != SMART_EVENT_GOSSIP_SELECT)
                continue;
            if (credits(holder))
                return true;
            uint32 link = holder.link;
            for (uint32 hop = 0; link && hop < 8; ++hop)
            {
                auto const next = std::ranges::find_if(events, [link](SmartScriptHolder const& h) { return h.event_id == link; });
                if (next == events.end())
                    break;
                if (credits(*next))
                    return true;
                link = next->link;
            }
        }
        return false;
    }

    /// True when \a spellId credits \a entry: a KILL_CREDIT/KILL_CREDIT2 effect naming it, its own or one of the
    /// spell its TRIGGER_SPELL/FORCE_CAST/FORCE_CAST_2 effects cast (a gameobject's use spell that makes its user
    /// cast the credit spell), two levels deep; or the SmartAI spell-hit credit of a creature the spell's target
    /// conditions name (SpellTargetSaiCreditEntries).
    bool SpellCreditsEntry(uint32 spellId, uint32 entry, uint32 depth /*= 0*/)
    {
        SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (!spellInfo || !entry)
            return false;
        {
            std::vector<uint32> const saiCredits = SpellTargetSaiCreditEntries(spellId);
            if (std::find(saiCredits.begin(), saiCredits.end(), entry) != saiCredits.end())
                return true;
        }
        for (SpellEffectInfo const& effect : spellInfo->GetEffects())
        {
            if ((effect.IsEffect(SPELL_EFFECT_KILL_CREDIT) || effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2))
                && uint32(effect.MiscValue) == entry)
                return true;
            if (depth < 2 && effect.TriggerSpell && effect.TriggerSpell != spellId
                && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_FORCE_CAST)
                    || effect.IsEffect(SPELL_EFFECT_FORCE_CAST_2))
                && SpellCreditsEntry(effect.TriggerSpell, entry, depth + 1))
                return true;
        }
        return false;
    }

    std::vector<uint32> GameObjectUseSpells(GameObjectTemplate const& info)
    {
        std::vector<uint32> spells;
        if (info.type == GAMEOBJECT_TYPE_SPELLCASTER && info.spellCaster.spell)
            spells.push_back(info.spellCaster.spell);
        else if (info.type == GAMEOBJECT_TYPE_GOOBER && info.goober.spell)
            spells.push_back(info.goober.spell);
        else if (info.type == GAMEOBJECT_TYPE_CHEST && info.chest.spell)
            spells.push_back(info.chest.spell);
        else if (info.type == GAMEOBJECT_TYPE_CHEST && info.AIName == "SmartGameObjectAI")
        {
            SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(info.entry), SMART_SCRIPT_TYPE_GAMEOBJECT);
            auto const collect = [&spells](SmartScriptHolder const& holder)
            {
                if (holder.action.type == SMART_ACTION_INVOKER_CAST
                    || (holder.action.type == SMART_ACTION_CAST && holder.target.type == SMART_TARGET_ACTION_INVOKER))
                    spells.push_back(holder.action.cast.spell);
            };
            for (SmartScriptHolder const& holder : events)
            {
                if (holder.event.type != SMART_EVENT_GOSSIP_HELLO)
                    continue;
                collect(holder);
                uint32 link = holder.link;
                for (uint32 hop = 0; link && hop < 8; ++hop)
                {
                    auto const next = std::ranges::find_if(events, [link](SmartScriptHolder const& h) { return h.event_id == link; });
                    if (next == events.end())
                        break;
                    collect(*next);
                    link = next->link;
                }
            }
        }
        // The key spell of the object's lock: a client's click casts it at the object, so its effects are the use's too.
        if (info.type == GAMEOBJECT_TYPE_GOOBER)
            if (LockEntry const* lock = sLockStore.LookupEntry(info.GetLockId()))
                for (uint8 i = 0; i < MAX_LOCK_CASE; ++i)
                    if (lock->Type[i] == LOCK_KEY_SPELL && lock->Index[i] > 0)
                        spells.push_back(uint32(lock->Index[i]));
        return spells;
    }

    /// True when a spell that using a spawned gameobject casts on its user (GameObjectUseSpells) credits \a entry
    /// (SpellCreditsEntry). Built once from the gameobject spawns and cached for the process lifetime.
    bool SpawnedGameObjectSpellCredits(uint32 entry)
    {
        static std::unordered_set<uint32> const credited = []
        {
            std::unordered_set<uint32> spells;
            std::unordered_set<uint32> seen;
            for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
            {
                if (!seen.insert(data.id).second)
                    continue;
                if (GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(data.id))
                    for (uint32 spellId : GameObjectUseSpells(*info))
                        spells.insert(spellId);
            }
            std::unordered_set<uint32> entries;
            auto collect = [&entries](auto&& self, uint32 spellId, uint32 depth) -> void
            {
                SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
                if (!spellInfo)
                    return;
                for (uint32 credit : SpellTargetSaiCreditEntries(spellId))
                    entries.insert(credit);
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                {
                    if ((effect.IsEffect(SPELL_EFFECT_KILL_CREDIT) || effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2)) && effect.MiscValue > 0)
                        entries.insert(uint32(effect.MiscValue));
                    if (depth < 2 && effect.TriggerSpell && effect.TriggerSpell != spellId
                        && (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_FORCE_CAST)
                            || effect.IsEffect(SPELL_EFFECT_FORCE_CAST_2)))
                        self(self, effect.TriggerSpell, depth + 1);
                }
            };
            for (uint32 spellId : spells)
                collect(collect, spellId, 0);
            return entries;
        }();
        return credited.contains(entry);
    }

    /// The creatures \a npcEntry's SmartAI summons when one of its gossip options is picked: the summon actions of the
    /// gossip event and of the rows linked to it. Cached per entry for the process lifetime.
    std::vector<uint32> const& GossipSummons(uint32 npcEntry)
    {
        constexpr uint32 MAX_LINKS = 32;
        static std::unordered_map<uint32, std::vector<uint32>> cache;
        static std::mutex cacheMutex;
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto const [itr, added] = cache.try_emplace(npcEntry);
        if (!added)
            return itr->second;
        SmartAIEventList const events = sSmartScriptMgr->GetScript(int32(npcEntry), SMART_SCRIPT_TYPE_CREATURE);
        for (SmartScriptHolder const& first : events)
        {
            if (first.event.type != SMART_EVENT_GOSSIP_SELECT)
                continue;
            SmartScriptHolder const* row = &first;
            for (uint32 hop = 0; row && hop < MAX_LINKS; ++hop)
            {
                if (row->action.type == SMART_ACTION_SUMMON_CREATURE)
                    itr->second.push_back(row->action.summonCreature.creature);
                auto const next = row->link ? std::ranges::find(events, row->link, &SmartScriptHolder::event_id) : events.end();
                row = next == events.end() ? nullptr : &*next;
            }
        }
        return itr->second;
    }

    uint32 SummoningTalkNpc(QuestObjective const& objective)
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0 || CreatureEntryIsSpawned(uint32(objective.ObjectID)))
            return 0;
        CreatureTemplate const* const summoned = sObjectMgr->GetCreatureTemplate(uint32(objective.ObjectID));
        Quest const* const quest = sObjectMgr->GetQuestTemplate(objective.QuestID);
        if (!summoned || !quest)
            return 0;
        for (QuestObjective const& talk : quest->GetObjectives())
        {
            // A talk credited as a kill of the NPC, whose SmartAI names the creature it summons.
            if (talk.Type == QUEST_OBJECTIVE_MONSTER && talk.ObjectID > 0 && talk.ID != objective.ID
                && CreatureEntryIsSpawned(uint32(talk.ObjectID)))
            {
                CreatureTemplate const* const talker = sObjectMgr->GetCreatureTemplate(uint32(talk.ObjectID));
                if (talker && talker->AIName == "SmartAI" && (talker->npcflag & UNIT_NPC_FLAG_GOSSIP)
                    && std::ranges::contains(GossipSummons(talker->Entry), uint32(objective.ObjectID)))
                    return talker->Entry;
            }
            if (!summoned->ScriptID)
                continue;
            if (talk.Type != QUEST_OBJECTIVE_TALKTO || talk.ObjectID <= 0 || !CreatureEntryIsSpawned(uint32(talk.ObjectID)))
                continue;
            CreatureTemplate const* const npc = sObjectMgr->GetCreatureTemplate(uint32(talk.ObjectID));
            if (npc && npc->ScriptID && (npc->npcflag & UNIT_NPC_FLAG_GOSSIP))
                return npc->Entry;
        }
        return 0;
    }

    bool ObjectsOutyieldCreatures(uint32 itemId)
    {
        constexpr float FACTOR = 10.0f;
        static std::unordered_map<uint32, bool> cache;
        static std::mutex cacheMutex;
        BotLootStoreIndex const& objects = GetGameObjectLootIndex();
        BotLootStoreIndex const& creatures = GetCreatureLootIndex();
        GetReferenceLootIndex();

        std::lock_guard<std::mutex> lock(cacheMutex);
        auto const [itr, added] = cache.try_emplace(itemId, false);
        if (!added)
            return itr->second;

        // The mean number of the item one roll of the store's best loot id gives; a row inside a reference is not counted.
        auto best = [itemId](BotLootStoreIndex const& index, LootStore const& store, bool* unknown)
        {
            float most = 0.0f;
            for (uint32 const lootId : ResolveBotLootIds(index, itemId, false))
            {
                float mean = 0.0f;
                if (LootTemplate const* const loot = store.GetLootFor(lootId))
                    loot->ForEachStoreItem([&](LootStoreItem const& row)
                    {
                        if (row.type == LootStoreItem::Type::Item && row.itemid == itemId)
                            mean += row.chance / 100.0f * (row.mincount + row.maxcount) / 2.0f;
                    });
                if (unknown && mean <= 0.0f)
                    *unknown = true;
                most = std::max(most, mean);
            }
            return most;
        };
        bool unknownCreature = false;
        float const object = best(objects, LootTemplates_Gameobject, nullptr);
        float const creature = best(creatures, LootTemplates_Creature, &unknownCreature);
        itr->second = !unknownCreature && creature > 0.0f && object >= FACTOR * creature;
        return itr->second;
    }

    std::map<uint32, uint32> GossipItemCosts(uint32 npcEntry)
    {
        std::map<uint32, uint32> costs;
        CreatureTemplate const* const npc = sObjectMgr->GetCreatureTemplate(npcEntry);
        if (!npc)
            return costs;
        for (uint32 const menuId : npc->GossipMenuIds)
            for (auto const& [_, option] : sObjectMgr->GetGossipMenuItemsMapBounds(menuId))
                if (std::shared_ptr<std::vector<Condition>> const conditions = option.Conditions.Conditions.lock())
                    for (Condition const& condition : *conditions)
                        if (condition.ConditionType == CONDITION_ITEM && !condition.NegativeCondition && condition.ConditionValue1)
                        {
                            uint32 const count = std::max<uint32>(1, condition.ConditionValue2);
                            auto const [itr, added] = costs.try_emplace(condition.ConditionValue1, count);
                            if (!added)
                                itr->second = std::min(itr->second, count);
                        }
        return costs;
    }

    bool MonsterObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective)
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
            return false;
        int32 const data = bot->GetQuestObjectiveData(objective);
        if (data >= objective.Amount)
            return false;

        uint32 const entry = uint32(objective.ObjectID);
        // An objective that already gained credit is deliverable by definition, unless a spell kill-credit
        // effect is what credits it: that credit came from the quest item's own use, and the next credit
        // needs the next use.
        if (data > 0 && !GetSpellCreditIndex().contains(entry))
            return false;

        return !CreatureEntryIsSpawned(entry) && GetKillCreditCreatures(entry).empty() && !SaiCreditsCreature(entry)
            && !SaiSummonsCreatureOnApproach(entry)            // The bot's arrival summons it
            && !SummoningTalkNpc(objective)                    // A talk of the same quest summons it
            && !GetSpellClickCreditIndex().contains(entry)     // A script-summoned creature the bot spell-clicks
            && !SpawnedGameObjectSpellCredits(entry);          // A spawned object whose use casts a spell that credits it
    }
} // namespace BotQuestDetail

namespace
{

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

namespace BotQuestDetail
{
    /// The give-up detail for the objectives above. A give-up row is recorded per quest, and
    /// "objective total 0 at the give-up after 3 rewind(s)" does not say which objective or why.
    /// For 26674/26720/26777 the answer is the whole defect: their creatures are unspawned
    /// kill-credit placeholders (43860 "Lurking Worgen Kill Credit", 43930 "Forlorn Spirit Kill
    /// Credit") or a boss the world never places (315 Stalvan Mistmantle), so neither the bot nor
    /// a real player can credit them from this data. The controller does try the interaction such
    /// a quest's own step names before this detail is written - a priced gossip option, a scripted
    /// gameobject at the step's guide point and the quest's own item
    /// (`CreditGossipObjective`, `CreditGameObjectDeliveredObjective`, `TryUseQuestItemOnObjective`)
    /// - so a row that carries it means those credited nothing *and* no creature can be killed for
    /// the objective either.
    std::string DescribeUndeliverableObjective(uint32 objectiveId, uint32 entry)
    {
        std::string result = "objective " + std::to_string(objectiveId) + " (creature " + std::to_string(entry)
            + ") has no spawn anywhere, no creature_template names " + std::to_string(entry)
            + " in KillCredit1/KillCredit2 and no smart_scripts action 33 credits it";
        // A spell kill-credit effect is the one source left that the objective's checks above do not search.
        auto const& spells = GetSpellCreditIndex();
        if (auto const itr = spells.find(entry); itr != spells.end())
            result += "; kill-credit effect of spell " + JoinCapped(itr->second, [](uint32 id) { return std::to_string(id); })
                + " names it";
        else
            result += "; no spell kill-credit effect names it either, so no credit source exists in the world data"
                " (a C++ creature script is not searched)";
        return result;
    }

    std::string DescribeUndeliverableObjectives(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!bot || !quest)
            return "";

        std::string result;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (!MonsterObjectiveIsUndeliverable(bot, objective))
                continue;

            if (!result.empty())
                result += "; ";
            result += DescribeUndeliverableObjective(objective.ID, uint32(objective.ObjectID));
        }

        return result;
    }

    namespace
    {
        /// The spells a trait node grants (TraitDefinition.SpellID): the client's trait UI learns them.
        std::unordered_set<uint32> const& GetTraitDefinitionSpells()
        {
            static std::unordered_set<uint32> const spells = []
            {
                std::unordered_set<uint32> result;
                for (TraitDefinitionEntry const* definition : sTraitDefinitionStore)
                    if (definition->SpellID > 0)
                        result.insert(uint32(definition->SpellID));
                return result;
            }();
            return spells;
        }

        /// The first criterion under \a tree that nothing server-side delivers to a bot, as "criteria 56161 (earn
        /// achievement 16668, which has no criteria tree)"; empty when the tree has a credit source. An achievement with
        /// no criteria tree is earned by nothing the server runs; an aura that only a trait node's spell gives is learned
        /// in the client's trait UI. Every other criterion type counts as deliverable.
        std::string CriteriaTreeMissingCredit(CriteriaTree const* tree, uint32 depth = 0)
        {
            if (!tree || depth > 8)
                return "";
            if (::Criteria const* criteria = tree->Criteria)
            {
                CriteriaEntry const* entry = criteria->Entry;
                switch (CriteriaType(entry->Type))
                {
                    case CriteriaType::EarnAchievement:
                    {
                        AchievementEntry const* achievement = sAchievementStore.LookupEntry(uint32(entry->Asset.AchievementID));
                        if (!achievement || !achievement->CriteriaTree)
                            return "criteria " + std::to_string(criteria->ID) + " (earn achievement "
                                + std::to_string(entry->Asset.AchievementID) + ", which has no criteria tree)";
                        std::string const inner = CriteriaTreeMissingCredit(sCriteriaMgr->GetCriteriaTree(achievement->CriteriaTree), depth + 1);
                        return inner.empty() ? "" : "criteria " + std::to_string(criteria->ID) + " (earn achievement "
                            + std::to_string(entry->Asset.AchievementID) + ": " + inner + ")";
                    }
                    case CriteriaType::GainAura:
                        if (GetTraitDefinitionSpells().contains(uint32(entry->Asset.SpellID)))
                            return "criteria " + std::to_string(criteria->ID) + " (gain aura " + std::to_string(entry->Asset.SpellID)
                                + ", a trait node's spell learned in the client's trait UI)";
                        return "";
                    default:
                        return "";
                }
            }
            if (tree->Children.empty())
                return "criteria tree " + std::to_string(tree->ID) + " has no criteria";

            // Complete All needs every child; every other operator is met by one child that has a source.
            bool const all = tree->Entry && CriteriaTreeOperator(tree->Entry->Operator) == CriteriaTreeOperator::CompleteAll;
            std::string first;
            for (CriteriaTree const* child : tree->Children)
            {
                std::string const missing = CriteriaTreeMissingCredit(child, depth + 1);
                if (all && !missing.empty())
                    return missing;
                if (!all && missing.empty())
                    return "";
                if (first.empty())
                    first = missing;
            }
            return all ? "" : first;
        }

        bool TalkToObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective)
        {
            if (objective.Type != QUEST_OBJECTIVE_TALKTO || objective.ObjectID <= 0 || bot->GetQuestObjectiveData(objective) > 0)
                return false;
            uint32 const entry = uint32(objective.ObjectID);
            return !CreatureEntryIsSpawned(entry) && GetKillCreditCreatures(entry).empty();
        }

        bool AreaTriggerObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective)
        {
            return objective.Type == QUEST_OBJECTIVE_AREA_TRIGGER_ENTER && objective.ObjectID > 0
                && !bot->IsQuestObjectiveComplete(objective.QuestID, objective.ID)
                && !BotGuideMgr::EnterAreaTriggerCanAppear(uint32(objective.ObjectID));
        }

        bool CriteriaTreeObjectiveIsUndeliverable(Player* bot, QuestObjective const& objective)
        {
            if (objective.Type != QUEST_OBJECTIVE_CRITERIA_TREE || objective.ObjectID <= 0 || bot->GetQuestObjectiveData(objective) > 0)
                return false;
            return !CriteriaTreeMissingCredit(sCriteriaMgr->GetCriteriaTree(uint32(objective.ObjectID))).empty();
        }
    }

    bool ObjectiveIsUncreditable(Player* bot, QuestObjective const& objective)
    {
        return MonsterObjectiveIsUndeliverable(bot, objective) || TalkToObjectiveIsUndeliverable(bot, objective)
            || CriteriaTreeObjectiveIsUndeliverable(bot, objective) || AreaTriggerObjectiveIsUndeliverable(bot, objective);
    }

    bool QuestScriptMayCredit(QuestObjective const& objective)
    {
        if (objective.Type != QUEST_OBJECTIVE_MONSTER || objective.ObjectID <= 0)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(objective.QuestID);
        if (!quest || !quest->GetScriptId())
            return false;
        std::string const& script = sObjectMgr->GetScriptName(quest->GetScriptId());
        return !script.empty() && script != "SmartQuest" && GetSpellCreditIndex().contains(uint32(objective.ObjectID));
    }

    std::string DescribeUncreditableObjective(QuestObjective const& objective)
    {
        uint32 const entry = objective.ObjectID > 0 ? uint32(objective.ObjectID) : 0;
        switch (objective.Type)
        {
            case QUEST_OBJECTIVE_TALKTO:
                return "objective " + std::to_string(objective.ID) + " (talk to creature " + std::to_string(entry)
                    + ") has no spawn of " + std::to_string(entry) + " anywhere and no creature_template names it in"
                    " KillCredit1/KillCredit2, so nothing a bot talks to credits it";
            case QUEST_OBJECTIVE_AREA_TRIGGER_ENTER:
                return "objective " + std::to_string(objective.ID) + " (enter areatrigger " + std::to_string(entry)
                    + ") has no spawn of that areatrigger anywhere and no spell makes it";
            case QUEST_OBJECTIVE_CRITERIA_TREE:
                return "objective " + std::to_string(objective.ID) + " (criteria tree " + std::to_string(entry) + ") needs "
                    + CriteriaTreeMissingCredit(sCriteriaMgr->GetCriteriaTree(entry)) + ", which nothing server-side delivers";
            default:
                return DescribeUndeliverableObjective(objective.ID, entry);
        }
    }

    std::vector<QuestObjective const*> UncreditableObjectives(Player* bot, uint32 questId)
    {
        std::vector<QuestObjective const*> result;
        Quest const* quest = bot && questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
        if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return result;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL) && objective.StorageIndex >= 0
                && ObjectiveIsUncreditable(bot, objective))
                result.push_back(&objective);
        return result;
    }
} // namespace BotQuestDetail

namespace BotQuestDetail
{
// A pure turn-in quest: QUEST_TYPE_TURNIN, no objective that is required, and no gameobject starter
// nor a creature starter that is not also its ender. Only such a quest is handed in at its ender by
// an `accept` step; every other turn-in-typed quest accepts through the normal path. A starter that
// is its own ender (King Genn Greymane 36332, 14375) is the client's case too: the questgiver offers
// a turn-in-typed quest straight as its hand-in (WorldSession::HandleQuestgiverQueryQuestOpcode).
bool IsPureTurnInQuest(Quest const* quest)
{
    if (!quest || !quest->IsTurnIn())
        return false;
    if (sBotGuideMgr->GetQuestStarterGameObject(quest->GetQuestId()))
        return false;
    for (uint32 starter : sBotGuideMgr->GetQuestStarters(quest->GetQuestId()))
        if (!IsQuestEnderCreature(quest->GetQuestId(), starter))
            return false;
    for (QuestObjective const& objective : quest->GetObjectives())
        if (!(objective.Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL))
            return false;
    return true;
}
} // namespace BotQuestDetail

void BotQuestMgr::MoveTo(Player* bot, State& state, float x, float y, float z)
{
    MoveToArriving(bot, state, x, y, z, BOT_ARRIVE_RANGE);
}

bool BotQuestMgr::HoldForLanding(Player* bot, State& state)
{
    if (!BotTravelMgr::InAir(bot))
        return false;
    if (bot->IsFlying() && !bot->IsInFlight() && bot->movespline->Finalized())
    {
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ() + 0.5f, true, 200.0f);
        if (ground > INVALID_HEIGHT)
        {
            // Landed: a flight that ended on the ground leaves MOVEMENTFLAG_FLYING set, and nothing else clears it.
            if (std::fabs(bot->GetPositionZ() - ground) <= 0.5f)
            {
                bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
                BotEvent("Travel", "executor", "landed_flag_cleared").Bot(bot).Real("x", bot->GetPositionX())
                    .Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Real("ground_z", ground).Emit();
                return false;
            }
            MoveToArriving(bot, state, bot->GetPositionX(), bot->GetPositionY(), ground, BOT_ARRIVE_RANGE, /*allowFly*/ false, "land");
        }
    }
    return true;
}

bool BotQuestMgr::RewindToWalkInChain(Player* bot, State& state, BotGuideStep const& step)
{
    // A step on another map whose way in is the guide's own `|walk` chain just before it (Westfall order 71, the
    // Defias Hideout's building, cellar hole and mine tunnel down to Deadmines trigger 78, then order 72 inside map 36).
    // A bot outside that map and away from the chain (back from a graveyard or a hearth) walks the chain again from its
    // first row: the router's own way there is the portal edge's source, a point with no z under the hill over the mine,
    // where a flight lands on the hill and no walk leads down. A bot at the chain (within CHAIN_NEAR_YD of a row and
    // indoors: the building, the tunnel, the portal cave) goes on with the step's own travel.
    constexpr uint32 GAP_ROWS = 3;              // non-`|walk` rows between the chain's last row and the step
    constexpr uint32 CHAIN_ROWS = 40;
    constexpr float CHAIN_NEAR_YD = 60.0f;
    constexpr float WALK_CHAIN_RECHECK_YD = 30.0f;  // a bot this far from its last check's place is checked again
    constexpr uint32 MAX_REWINDS = 3;           // rewinds to one chain start before the bot reaches the step's map
    if (!state.Route || !step.HasMapId || state.Step == 0)
        return false;
    if (step.MapId == bot->GetMapId())
    {
        if (bot->GetMapId() != state.WalkChainRewindMap)
            state.WalkChainRewinds = 0;         // off the chain's map: the chain led in, a later way back starts a new count
        return false;
    }
    if (!bot->IsAlive() || bot->GetVehicle() || bot->GetTransport() || bot->IsBeingTeleported())
        return false;
    // Once per step, map and place: a bot moved WALK_CHAIN_RECHECK_YD since (a graveyard, a hearth, a GM stage on the same
    // step) is asked again, so a death in the tunnel does not send it back by the portal edge's source.
    if (state.WalkChainCheckedRoute == state.Route && state.WalkChainCheckedStep == state.Step
        && state.WalkChainCheckedMap == bot->GetMapId()
        && bot->GetExactDist2d(state.WalkChainCheckedX, state.WalkChainCheckedY) < WALK_CHAIN_RECHECK_YD)
        return false;
    state.WalkChainCheckedRoute = state.Route;
    state.WalkChainCheckedStep = state.Step;
    state.WalkChainCheckedMap = bot->GetMapId();
    state.WalkChainCheckedX = bot->GetPositionX();
    state.WalkChainCheckedY = bot->GetPositionY();
    uint32 i = state.Step;
    uint32 gap = 0;
    while (i > 0 && !state.Route->Steps[i - 1].ForceWalk && gap < GAP_ROWS)
    {
        --i;
        ++gap;
    }
    if (i == 0 || !state.Route->Steps[i - 1].ForceWalk)
        return false;
    uint32 const chainEnd = i;
    while (i > 0 && state.Route->Steps[i - 1].ForceWalk && chainEnd - (i - 1) <= CHAIN_ROWS)
        --i;
    uint32 const chainStart = i;
    // The chain walks in on the bot's map: a bot inside the step's instance on a later step is not sent back out.
    BotGuideStep const& first = state.Route->Steps[chainStart];
    if (!first.HasMapId || first.MapId != bot->GetMapId())
        return false;
    float nearest = std::numeric_limits<float>::infinity();
    for (uint32 r = chainStart; r < state.Step; ++r)
    {
        BotGuideStep const& row = state.Route->Steps[r];
        if (!row.HasCoordinate())
            continue;
        if (row.HasMapId && row.MapId != bot->GetMapId())
            continue;
        if (!row.HasMapId && r < chainEnd)
            return false;                       // a chain row the bot's map cannot place
        float x, y, z;
        if (!sBotGuideMgr->ResolveCoordinate(bot, row, x, y, z))
            continue;
        nearest = std::min(nearest, bot->GetExactDist2d(x, y));
    }
    // At the chain: near a row and under its cover (the building, the tunnel, the portal cave). The ground over the tunnel
    // is near its rows too, but the chain is walked into from its first row.
    bool const underCover = BotSteer::IndoorsAt(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
        bot->GetPositionZ());
    if (!std::isfinite(nearest) || (nearest <= CHAIN_NEAR_YD && underCover))
        return false;
    // A chain the bot never gets through (a cover test that fails on its last rows) is not walked again without end.
    if (state.WalkChainRewindRoute != state.Route || state.WalkChainRewindStart != chainStart)
    {
        state.WalkChainRewindRoute = state.Route;
        state.WalkChainRewindStart = chainStart;
        state.WalkChainRewindMap = first.MapId;
        state.WalkChainRewinds = 0;
    }
    if (state.WalkChainRewinds >= MAX_REWINDS)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "walk_in_chain_cap").UInt("to_step", chainStart)
            .UInt("rewinds", state.WalkChainRewinds).Real("nearest_row_yd", nearest).Bool("under_cover", underCover).Emit();
        return false;
    }
    ++state.WalkChainRewinds;
    uint32 const from = state.Step;
    state.Step = chainStart;
    state.EvWhy = "rewind";
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;
    state.OutmatchedDeaths = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    ClearTravelPlan(state);
    state.CursorDirty = true;
    GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "walk_in_chain").UInt("to_step", state.Step)
        .UInt("from_step", from).UInt("from_order", step.Order).UInt("step_map", step.MapId).UInt("chain_rows", chainEnd - chainStart)
        .Real("nearest_row_yd", nearest).Bool("under_cover", underCover).UInt("rewinds", state.WalkChainRewinds).Emit();
    return true;
}

bool BotQuestMgr::WalkInFirst(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 WALK_IN_CHECK_MS = 1000;
    constexpr uint32 WALK_IN_ROWS = 8;          // the `|walk` row is this close before the step
    constexpr float WALK_IN_KEEP_YD = 40.0f;    // a bot that passed the row stays passed this close to it
    constexpr uint32 WALK_IN_MAX_BEGINS = 3;    // a walk-in that never holds is begun this often per step
    constexpr float WALK_IN_FLY_YD = 250.0f;    // a walk-in farther than this from its row rides and flies
    constexpr float WALK_IN_LAST_YD = 80.0f;    // the flight lands this far short of the row
    constexpr uint32 WALK_IN_MOUNT_RETRY_MS = 10000;
    // A `|walk` row leads to the row's point: an accept row sent on to its starter's spawn is not walked back in to it.
    if (!state.Route || step.ForceWalk || !step.HasCoordinate() || step.InstanceMap || bot->GetVehicle() || bot->GetTransport()
        || !bot->IsAlive() || (step.Action == BotGuideAction::Accept && AcceptStarterSpawnHolds(bot, state)))
        return false;
    uint32 const now = getMSTime();
    if (state.WalkInRoute != state.Route || state.WalkInStep != state.Step)
    {
        state.WalkInRoute = state.Route;
        state.WalkInStep = state.Step;
        state.WalkInRow = -1;
        state.WalkInIndoor = false;
        state.WalkInActive = false;
        state.WalkInPassed = false;
        state.WalkInCheckMs = 0;
        state.WalkInBegins = 0;
        for (uint32 i = state.Step; i-- > 0 && state.Step - i <= WALK_IN_ROWS;)
        {
            BotGuideStep const& row = state.Route->Steps[i];
            if (!row.ForceWalk)
            {
                // A row with its own point away from the step's point is another destination: the `|walk` row before
                // it leads there, not into this step.
                float sx, sy, sz, rx, ry, rz;
                if (row.HasCoordinate() && row.HasMapId && step.HasMapId && row.MapId == step.MapId
                    && sBotGuideMgr->ResolveCoordinate(bot, step, sx, sy, sz) && sBotGuideMgr->ResolveCoordinate(bot, row, rx, ry, rz)
                    && std::hypot(rx - sx, ry - sy) > std::max(BOT_ARRIVE_RANGE, step.ArriveRadius))
                    break;
                continue;
            }
            // A `|walk` row leading out of a building (WalkRowLeadsOut) is no way in: the step after it is
            // outside, its point only the door's (a `talk` row whose location the compiler inherited from the row).
            if (WalkRowLeadsOut(bot, state, i))
            {
                GuideEv("step", "walk_in", bot, state).Str("phase", "walk_out_row").UInt("row", i)
                    .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
                break;
            }
            float x, y, z, fx, fy, fz;
            if (!row.HasCoordinate() || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z)
                || !sBotGuideMgr->ResolveCoordinate(bot, row, fx, fy, fz))
                break;
            state.WalkInRow = int32(i);
            state.WalkInIndoor = BotSteer::IndoorColumn(bot->GetMap(), bot->GetPhaseShift(), x, y, z);
            state.WalkInX = fx;
            state.WalkInY = fy;
            state.WalkInZ = fz;
            state.WalkInRadius = row.ArriveRadius > 0.0f ? row.ArriveRadius : BOT_ARRIVE_RANGE;
            break;
        }
    }
    if (state.WalkInRow < 0 || !state.WalkInIndoor)
        return false;

    bool const atRow = bot->GetExactDist2d(state.WalkInX, state.WalkInY) <= state.WalkInRadius
        && BotTravelMgr::OnTargetFloor(bot, state.WalkInX, state.WalkInY, state.WalkInZ);
    if (atRow)
    {
        if (state.WalkInActive)
            GuideEv("step", "walk_in", bot, state).Str("phase", "passed").UInt("row", uint32(state.WalkInRow))
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
        state.WalkInActive = false;
        state.WalkInPassed = true;
        return false;
    }
    if (!state.WalkInActive)
    {
        if (state.WalkInCheckMs && getMSTimeDiff(state.WalkInCheckMs, now) < WALK_IN_CHECK_MS)
            return false;
        state.WalkInCheckMs = now;
        if (state.WalkInPassed && bot->GetExactDist2d(state.WalkInX, state.WalkInY) <= WALK_IN_KEEP_YD)
            return false;
        if (BotSteer::IndoorsAt(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()))
            return false;
        if (state.WalkInBegins >= WALK_IN_MAX_BEGINS)
            return false;
        ++state.WalkInBegins;
        state.WalkInActive = true;
        state.WalkInPassed = false;
        GuideEv("step", "walk_in", bot, state).Str("phase", "begin").UInt("row", uint32(state.WalkInRow))
            .Real("row_x", state.WalkInX).Real("row_y", state.WalkInY).Real("row_z", state.WalkInZ)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
    }
    // Far from the row and outdoors (a revive at a graveyard across the zone), the walk-in is the routed walk hop's
    // ride: mount, and fly to WALK_IN_LAST_YD short of the row on the line toward the bot, so the arrival at the row
    // is walked. Combat, cover and a refused mount or flight leave the walk below.
    float const rowYd = bot->GetExactDist2d(state.WalkInX, state.WalkInY);
    if (rowYd > WALK_IN_FLY_YD && !bot->IsInCombat()
        && !BotSteer::IndoorsAt(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()))
    {
        if (!bot->IsMounted() && !bot->HasUnitState(UNIT_STATE_CASTING)
            && (!state.WalkInMountMs || getMSTimeDiff(state.WalkInMountMs, now) >= WALK_IN_MOUNT_RETRY_MS))
        {
            state.WalkInMountMs = now;
            std::string summary;
            bool indoors = false;
            bool const mounted = sBotTravelMgr->TryStartMount(bot, rowYd, summary, &indoors, /*walkBlocked*/ false);
            GuideEv("step", "walk_in", bot, state).Str("phase", "mount").UInt("row", uint32(state.WalkInRow))
                .Bool("mounted", mounted).Str("summary", summary).Real("row_yd", rowYd).Emit();
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING))
            return true;
        if (bot->IsMounted())
        {
            float const lx = state.WalkInX + (bot->GetPositionX() - state.WalkInX) / rowYd * WALK_IN_LAST_YD;
            float const ly = state.WalkInY + (bot->GetPositionY() - state.WalkInY) / rowYd * WALK_IN_LAST_YD;
            float const lz = bot->GetMap()->GetHeight(bot->GetPhaseShift(), lx, ly, state.WalkInZ + 200.0f, true, 600.0f);
            if (lz > INVALID_HEIGHT && sBotTravelMgr->TryFlyTo(bot, lx, ly, lz))
            {
                state.HasMoveTarget = true;
                state.MoveX = state.WalkInX;
                state.MoveY = state.WalkInY;
                state.MoveZ = state.WalkInZ;
                return true;
            }
        }
    }
    MoveToArriving(bot, state, state.WalkInX, state.WalkInY, state.WalkInZ, state.WalkInRadius, /*allowFly*/ true, "walk_in", nullptr,
        BotArriveMetric::Horizontal);
    return true;
}

bool BotQuestMgr::ForceWalkLeadsIn(Player* bot, State const& state, uint32 index, uint32 lastQuest) const
{
    constexpr uint32 LEAD_ROWS = 8;
    // A chain of `|walk` rows is one way: a row leads in when the work after the whole chain needs doing,
    // not only when the work comes before the chain's next `|walk` row. The walk out of the Deadmines' mine (Westfall
    // orders 74-76, 18 rows, 26320's `|c` rows satisfied by the vision) was skipped to its last row once 79620 credited
    // the quest, and the trip from the portal cave to that row had no way up (island recovery by hearth).
    constexpr uint32 CHAIN_ROWS = 40;
    uint32 const size = uint32(state.Route->Steps.size());
    uint32 const limit = std::min<uint32>(index + 1 + CHAIN_ROWS, size);
    uint32 rowsAfterChain = 0;
    for (uint32 i = index + 1; i < limit; ++i)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (row.ForceWalk)
        {
            rowsAfterChain = 0;         // the chain goes on
            continue;
        }
        if (++rowsAfterChain > LEAD_ROWS)
            break;
        // A row whose `|only if` excludes this bot is no work after the walk (the intro skip's
        // `accept 78529 |only if not completedq(83621)` after the Dalaran introduction's last `|walk`).
        if (row.HasOnly && !EvaluateBotGuideRole(bot, row, BotGuideStepCondition::Role::Only, true, false, nullptr, nullptr))
            continue;
        uint32 const quest = row.QuestId ? row.QuestId : lastQuest;
        if (!quest || !IsStepSatisfied(bot, row, quest))
            return true;
    }
    return false;
}

bool BotQuestMgr::WalkRowLeadsOut(Player* bot, State& state, uint32 index)
{
    // Judged once per (route, row) for the bot's map.
    constexpr uint32 WALK_OUT_ROWS = 4;         // rows searched each side of the `|walk` row for the two points
    if (!state.Route || index >= state.Route->Steps.size())
        return false;
    BotGuideStep const& row = state.Route->Steps[index];
    if (!row.ForceWalk || !row.HasCoordinate() || !row.HasMapId || row.MapId != bot->GetMapId())
        return false;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const radius = row.ArriveRadius > 0.0f ? row.ArriveRadius : BOT_ARRIVE_RANGE;
    if (state.WalkOutRoute != state.Route || state.WalkOutRow != int32(index))
    {
        state.WalkOutRoute = state.Route;
        state.WalkOutRow = int32(index);
        state.WalkOutLeadsOut = false;
        state.WalkOutKeptLogged = false;
        state.WalkOutPrev = state.WalkOutNext = -1;
        state.WalkOutPrevIndoor = state.WalkOutNextIndoor = false;
        // A point's column from its highest surface down: a tower's top floor, its inner floors and the terrain under
        // them are one column, whatever floor the bot would be routed to.
        auto const indoorColumn = [&](BotGuideStep const& r)
        {
            float const ground = map->GetHeight(ps, r.WorldX, r.WorldY, MAX_HEIGHT);
            float const base = ground > INVALID_HEIGHT ? ground : bot->GetPositionZ();
            float const top = map->GetHeight(ps, r.WorldX, r.WorldY, base + 150.0f, true, 300.0f);
            return BotSteer::IndoorColumn(map, ps, r.WorldX, r.WorldY, top > INVALID_HEIGHT ? top : base);
        };
        // A row at the `|walk` row's own point (a location the compiler inherited from it) tells nothing about the way.
        auto const usable = [&](BotGuideStep const& r)
        {
            return r.HasCoordinate() && r.HasMapId && r.MapId == row.MapId
                && std::hypot(r.WorldX - row.WorldX, r.WorldY - row.WorldY) > radius;
        };
        for (uint32 i = index; i-- > 0 && index - i <= WALK_OUT_ROWS;)
            if (usable(state.Route->Steps[i]))
            {
                state.WalkOutPrev = int32(i);
                break;
            }
        for (uint32 i = index + 1, seen = 0; i < state.Route->Steps.size() && seen < WALK_OUT_ROWS; ++i)
        {
            BotGuideStep const& r = state.Route->Steps[i];
            if (r.ForceWalk)
                continue;
            ++seen;
            if (usable(r))
            {
                state.WalkOutNext = int32(i);
                break;
            }
        }
        if (state.WalkOutPrev >= 0 && state.WalkOutNext >= 0)
        {
            state.WalkOutPrevIndoor = indoorColumn(state.Route->Steps[state.WalkOutPrev]);
            state.WalkOutNextIndoor = indoorColumn(state.Route->Steps[state.WalkOutNext]);
            state.WalkOutLeadsOut = state.WalkOutPrevIndoor && !state.WalkOutNextIndoor;
        }
    }
    return state.WalkOutLeadsOut;
}

bool BotQuestMgr::PassWalkOutRow(Player* bot, State& state, uint32 index)
{
    // Westfall order 55 `Leave the tower |goto 69.96,74.06 < 10 |walk` (Mortwake's Tower's door): the walk out
    // of the tower is kept while the turn-in after it needs doing (ForceWalkLeadsIn) and is walked on foot (MoveToArriving:
    // no flight on a `|walk` row). A bot already outdoors (back from a graveyard, a relog, a recovery) walked to the door
    // through the Moonbrook Mercenaries' camp in front of it and died there. A bot out of the building has nothing to
    // walk out of: the row is passed. A row leading in, and a bot under cover, keep the walk.
    if (!state.Route || index >= state.Route->Steps.size())
        return false;
    BotGuideStep const& row = state.Route->Steps[index];
    if (!row.ForceWalk || !row.HasCoordinate() || !row.HasMapId || row.MapId != bot->GetMapId())
        return false;
    if (!bot->IsAlive() || bot->GetVehicle() || bot->GetTransport() || bot->IsBeingTeleported())
        return false;
    if (!WalkRowLeadsOut(bot, state, index))
        return false;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const radius = row.ArriveRadius > 0.0f ? row.ArriveRadius : BOT_ARRIVE_RANGE;
    float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
    bool const indoors = BotSteer::IndoorsAt(map, ps, bx, by, bz);
    bool const inColumn = !indoors && BotSteer::IndoorColumn(map, ps, bx, by, bz);
    auto const fill = [&](BotEvent& ev)
    {
        ev.UInt("row", index).UInt("step_id", row.StepId).Real("row_x", row.WorldX).Real("row_y", row.WorldY).Real("radius", radius)
            .Int("prev_row", state.WalkOutPrev).Bool("prev_indoor_column", state.WalkOutPrevIndoor)
            .Int("next_row", state.WalkOutNext).Bool("next_indoor_column", state.WalkOutNextIndoor)
            .Real("x", bx).Real("y", by).Real("z", bz).Bool("bot_indoors", indoors).Bool("bot_indoor_column", inColumn)
            .Real("row_dist", bot->GetExactDist2d(row.WorldX, row.WorldY));
    };
    if (indoors || inColumn)
    {
        if (!state.WalkOutKeptLogged)
        {
            state.WalkOutKeptLogged = true;
            BotEvent ev = GuideEv("step", "walk_out", bot, state);
            ev.Str("phase", "kept");
            fill(ev);
            ev.Emit();
        }
        return false;
    }
    BotEvent ev = GuideEv("step", "walk_out", bot, state);
    ev.Str("phase", "passed");
    fill(ev);
    ev.Emit();
    return true;
}

int32 BotQuestMgr::WalkOutPointRow(Player* bot, State& state, BotGuideStep const& step)
{
    constexpr uint32 WALK_OUT_ROWS = 4;
    if (step.Action != BotGuideAction::Talk || step.QuestId || !step.HasCoordinate() || !state.Route)
        return -1;
    for (uint32 i = state.Step; i-- > 0 && state.Step - i <= WALK_OUT_ROWS;)
    {
        BotGuideStep const& row = state.Route->Steps[i];
        if (!row.ForceWalk)
            continue;
        float const radius = row.ArriveRadius > 0.0f ? row.ArriveRadius : BOT_ARRIVE_RANGE;
        if (std::hypot(step.WorldX - row.WorldX, step.WorldY - row.WorldY) <= radius && WalkRowLeadsOut(bot, state, i))
            return int32(i);
        return -1;
    }
    return -1;
}

bool BotQuestMgr::WalkRowFlyClamp(Player* bot, State const& state, float& x, float& y, float& z)
{
    // A `|walk` or `|notravel` row's trip flies while the bot is farther than WALK_ROW_FLY_YD (horizontal) from the row's point and
    // stands outdoors; the flight target is kept WALK_ROW_LAST_YD from the point, on the line toward the bot, so the
    // last stretch (and the arrival) is walked. A bot inside the radius, or under cover, walks all of it.
    constexpr float WALK_ROW_FLY_YD = 250.0f;
    constexpr float WALK_ROW_LAST_YD = 80.0f;
    constexpr float CAVE_ROOF_ABOVE_YD = 30.0f;
    if (!state.Route || state.Step >= state.Route->Steps.size())
        return false;
    BotGuideStep const& row = state.Route->Steps[state.Step];
    if ((!row.ForceWalk && !row.NoTravel) || !row.HasCoordinate() || !row.HasMapId || row.MapId != bot->GetMapId())
        return false;
    float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
    float const away = std::hypot(bx - row.WorldX, by - row.WorldY);
    if (away <= WALK_ROW_FLY_YD)
        return false;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    if (BotSteer::IndoorsAt(map, ps, bx, by, bz) || BotSteer::IndoorColumn(map, ps, bx, by, bz))
        return false;
    // A target already farther from the point than the walked stretch is flown to as given.
    if (std::hypot(x - row.WorldX, y - row.WorldY) >= WALK_ROW_LAST_YD)
        return true;
    float const lx = row.WorldX + (bx - row.WorldX) / away * WALK_ROW_LAST_YD;
    float const ly = row.WorldY + (by - row.WorldY) / away * WALK_ROW_LAST_YD;
    float const lz = map->GetHeight(ps, lx, ly, bz + 200.0f, true, 600.0f);
    if (lz <= INVALID_HEIGHT)
        return false;
    // The ground that far above a `|notravel` row's target is the roof of its cave, which no walk leaves for the inside.
    if (row.NoTravel && lz - z > CAVE_ROOF_ABOVE_YD)
        return false;
    x = lx;
    y = ly;
    z = lz;
    return true;
}

namespace
{
    /// The landing beside the step's NPC is this much inside BOT_INTERACT_RANGE.
    constexpr float INTERACT_LAND_MARGIN_YD = 0.5f;
}

BotMoveOutcome BotQuestMgr::MoveToArriving(Player* bot, State& state, float x, float y, float z, float arrivalRange, bool allowFly,
    char const* caller, BotSteer::Issue* issue, BotArriveMetric metric)
{
    // A point hanging in the air over the floor under it (a flying creature's position) is no walk or flight goal: the
    // bot goes to that floor and acts from there. Near the bot, a floor far off the bot's own level (the ground below a
    // ledge the point hangs past) is not one either: the bot keeps its level, under the point where that level reaches
    // it, else at its own height. A point in water keeps its depth.
    constexpr float AIR_POINT_ABOVE_FLOOR_YD = 10.0f;
    constexpr float AIR_POINT_OWN_LEVEL_YD = 100.0f;
    {
        Map* const map = bot->GetMap();
        PhaseShift const& ps = bot->GetPhaseShift();
        float const groundZ = map->GetHeight(ps, x, y, z + 0.5f, true, 400.0f);
        if (groundZ > INVALID_HEIGHT && z - groundZ > AIR_POINT_ABOVE_FLOOR_YD
            && !(map->GetLiquidStatus(ps, x, y, z, {}, nullptr, bot->GetCollisionHeight()) & (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER)))
        {
            float const botZ = bot->GetPositionZ();
            float floorZ = groundZ;
            char const* floorKind = "under_point";
            if (std::fabs(groundZ - botZ) > AIR_POINT_ABOVE_FLOOR_YD && bot->GetExactDist2d(x, y) <= AIR_POINT_OWN_LEVEL_YD)
            {
                float const level = map->GetHeight(ps, x, y, botZ + AIR_POINT_ABOVE_FLOOR_YD, true, 2.0f * AIR_POINT_ABOVE_FLOOR_YD);
                bool const onLevel = level > INVALID_HEIGHT && std::fabs(level - botZ) <= AIR_POINT_ABOVE_FLOOR_YD;
                floorZ = onLevel ? level : botZ;
                floorKind = onLevel ? "bot_level" : "bot_height";
            }
            if (std::fabs(state.AirFlooredX - x) > 1.0f || std::fabs(state.AirFlooredY - y) > 1.0f
                || std::fabs(state.AirFlooredZ - floorZ) > 1.0f)
            {
                state.AirFlooredX = x;
                state.AirFlooredY = y;
                state.AirFlooredZ = floorZ;
                BotEvent("Travel", "steer", "air_point_floored").Bot(bot).Str("caller", caller ? caller : "")
                    .Real("x", x).Real("y", y).Real("z", z).Real("ground_z", groundZ).Real("floor_z", floorZ).Str("floor", floorKind)
                    .Real("bot_z", botZ).Emit();
            }
            z = floorZ;
        }
    }

    // Horizontal is BotTravelMgr::HorizontalDistance, the measure the travel code tests its own radii with.
    float const distance = metric == BotArriveMetric::Horizontal
        ? BotTravelMgr::HorizontalDistance(bot, Position(x, y, z))
        : bot->GetDistance(x, y, z);
    // A horizontal arrival also needs the bot on the target's floor (BotTravelMgr::OnTargetFloor).
    // Either metric arrives on the ground only (OnTargetFloor answers false in the air).
    if (distance <= arrivalRange && (metric != BotArriveMetric::Horizontal || BotTravelMgr::OnTargetFloor(bot, x, y, z))
        && !BotTravelMgr::InAir(bot))
    {
        sBotTravelMgr->NoteArrival(bot);
        return BotMoveOutcome::Arrived;
    }

    // A mounted bot with a flying capability takes the air leg - unless the step is
    // `|notravel` (a goal inside a cave floor is walked in from its mouth)
    // or `|walk` - the step's own trip is walked too ('Enter the building |walk': a flight to its doorway landed
    // on the roof above it) - except while the bot is far from the row's point and outdoors: that stretch is flown and
    // lands WALK_ROW_LAST_YD short of the point, so the arrival at the point is on foot (WalkRowFlyClamp).
    // The walk-in-first leg to such a row runs under a later step and may still fly.
    BotGuideStep const* const current = state.Route && state.Step < state.Route->Steps.size() ? &state.Route->Steps[state.Step] : nullptr;
    // A flight leg already in the air (the walk watchdog's stuck recovery on such a row) is flown on, not walked under.
    bool const rowNoTravel = current && RowNoTravel(bot, state, *current);
    bool const noTravel = current && (rowNoTravel || current->ForceWalk) && !BotTravelMgr::OnFlightLeg(bot);
    float flyX = x, flyY = y, flyZ = z;
    bool const farWalkRow = allowFly && current && (current->ForceWalk || rowNoTravel) && WalkRowFlyClamp(bot, state, flyX, flyY, flyZ);
    // A talk, accept or turn-in step's NPC: a trip to the step's point may land beside the NPC (TryFlyTo).
    BotFlightInteract interactNpc;
    if (current && !rowNoTravel && !current->ForceWalk)
    {
        if (current->Action == BotGuideAction::Talk || current->Action == BotGuideAction::Accept || current->Action == BotGuideAction::TurnIn)
        {
            if (current->NpcId)
                interactNpc.Entries.push_back(current->NpcId);
            else if (current->Action == BotGuideAction::Accept)
                interactNpc.Entries = sBotGuideMgr->GetQuestStarters(current->QuestId);
            else if (current->Action == BotGuideAction::TurnIn)
                for (auto const& [quest, entry] : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(current->QuestId))
                    interactNpc.Entries.push_back(entry);
        }
    }
    bool const interactStep = !interactNpc.Entries.empty();
    if (interactStep)
    {
        interactNpc.RangeYd = BOT_INTERACT_RANGE - INTERACT_LAND_MARGIN_YD;
        if (allowFly && sBotTravelMgr->AtInteractLanding(bot, flyX, flyY))
        {
            sBotTravelMgr->NoteArrival(bot);
            return BotMoveOutcome::Arrived;
        }
    }
    if (allowFly && (!noTravel || farWalkRow)
        && sBotTravelMgr->TryFlyTo(bot, flyX, flyY, flyZ, nullptr, interactStep ? &interactNpc : nullptr))
    {
        state.HasMoveTarget = true;
        state.MoveX = x;
        state.MoveY = y;
        state.MoveZ = z;
        return BotMoveOutcome::Flying;
    }

    state.HasMoveTarget = true;
    state.MoveX = x;
    state.MoveY = y;
    state.MoveZ = z;
    // The walk steers within the visible horizon. An in-flight path to the same destination
    // is not reset every tick (BotSteer compares against this target); a horizon leg hands over to the
    // next one when it ends. Arrival stays the range check above.
    // The step's own walk (no trip) has the routed walk hop's progress watchdog, judged after the steer call as
    // the executor's is (the leg it issued, a nav link's or another away leg, is its input). A fire opens a routed trip
    // from here whose first walk hop is already expired, so the stall handling (island search, exit object, island
    // recovery, hop_failed) is the routed one.
    bool const questWalk = !state.Trip.Mode && caller && !strcmp(caller, "quest");
    BotSteer::Issue steer;
    // A flight that starts from an open place the bot walks to first: that walk may lead away from the target.
    BotSteer::Issue* const issued = issue ? issue : &steer;
    float lx = 0.0f, ly = 0.0f, lz = 0.0f;
    bool const toLaunch = allowFly && (!noTravel || farWalkRow) && sBotTravelMgr->LaunchWalk(bot, flyX, flyY, lx, ly, lz);
    bool const walking = toLaunch ? BotSteer::MoveTo(bot, lx, ly, lz, caller, issued) : BotSteer::MoveTo(bot, x, y, z, caller, issued);
    if (toLaunch && issued->Issued)
        issued->AwayLeg = true;
    if (questWalk && (issue ? issue->Blocked : steer.Blocked))
        state.QuestWalkRefused = true;
    if (questWalk && WatchQuestWalk(bot, state, x, y, z, issue ? *issue : steer))
        return BotMoveOutcome::Holding;
    return walking ? BotMoveOutcome::Walking : BotMoveOutcome::Holding;
}

bool BotQuestMgr::WatchQuestWalk(Player* bot, State& state, float x, float y, float z, BotSteer::Issue const& steer)
{
    using namespace BotRoutedWalk;
    uint32 const now = getMSTime();
    uint32 const step = state.Step;
    // The routed walk hop's measures (BotTravelMgr::ReadWalkProgress): the 3D distance always, the navmesh path left off
    // the target's floor; `progress` is the one in use, `best` its best, `best_d3`/`best_path` both, `d2` the horizontal
    // distance kept for the readers of these rows.
    BotTravelMgr::WalkProgress const prog = BotTravelMgr::ReadWalkProgress(bot, x, y, z, now, state.QuestWalkGauge);
    float const d2 = prog.M.D2;
    bool const held = FightHolds(bot) || BotTravelMgr::WaitsOutCast(bot);
    auto emit = [&](char const* change, char const* why)
    {
        BotEvent ev("Travel", "quest_walk", "watchdog");
        ev.Bot(bot).Str("change", change).Str("caller", "quest").UInt("step", step).Real("d2", d2)
            .Real("best", BotTravelMgr::WalkBestInUse(state.QuestWalkGauge, prog))
            .UInt("best_age_ms", now - state.QuestWalkBestMs).Real("x", x).Real("y", y).Real("z", z)
            .Real("d3", prog.M.D3).Real("dz", prog.M.Dz).Real("path_left", prog.PathLeft).Str("measure", prog.Kind).Real("progress", prog.Value)
            .Real("best_d3", state.QuestWalkGauge.BestD3).Real("best_path", state.QuestWalkGauge.BestPath);
        if (*why)
            ev.Str("why", why);
        ev.Emit();
    };
    // A new step or another target is a new walk: a target moved more than a few yards, or to another floor
    // (BotTravelMgr::SameTarget).
    bool const fresh = state.QuestWalkStep != step || !state.QuestWalkBest
        || !BotTravelMgr::SameTarget(state.QuestWalkX, state.QuestWalkY, state.QuestWalkZ, x, y, z, 3.0f);
    uint32 const gap = state.QuestWalkTickMs ? now - state.QuestWalkTickMs : 0;
    // A target that changed back to the one before it within the step (A, B, A, ...) is not a new walk: it does not
    // restart the stall clock, and a run of such flips fails the step. A third target, another step or a pause in
    // the walk ends the run.
    bool const retarget = state.QuestWalkStep == step && state.QuestWalkBest
        && !BotTravelMgr::SameTarget(state.QuestWalkX, state.QuestWalkY, state.QuestWalkZ, x, y, z, 3.0f);
    bool const flipBack = retarget && gap <= ROUTED_WALK_GAP_MS && state.QuestWalkHasPrev
        && BotTravelMgr::SameTarget(state.QuestWalkPrevX, state.QuestWalkPrevY, state.QuestWalkPrevZ, x, y, z, 3.0f);
    if (state.QuestWalkStep != step || (retarget && !flipBack) || gap > ROUTED_WALK_GAP_MS)
    {
        state.QuestWalkFlips = 0;
        state.QuestWalkFlipSinceMs = 0;
    }
    if (state.QuestWalkStep != step)
        state.QuestWalkHasPrev = false;
    if (flipBack)
    {
        if (!state.QuestWalkFlipSinceMs)
            state.QuestWalkFlipSinceMs = now;
        ++state.QuestWalkFlips;
    }
    if (retarget)
    {
        state.QuestWalkHasPrev = true;
        state.QuestWalkPrevX = state.QuestWalkX;
        state.QuestWalkPrevY = state.QuestWalkY;
        state.QuestWalkPrevZ = state.QuestWalkZ;
    }
    bool const rebase = !fresh && !held && (state.QuestWalkHeld || gap > ROUTED_WALK_GAP_MS);
    if (rebase)
        emit("rebase", state.QuestWalkHeld ? "hold_ended" : "gap");
    state.QuestWalkTickMs = now;
    state.QuestWalkHeld = held;
    if (fresh)
    {
        state.QuestWalkStep = step;
        state.QuestWalkX = x;
        state.QuestWalkY = y;
        state.QuestWalkZ = z;
        state.QuestWalkAwayLeg = false;
        state.QuestWalkAwaySinceMs = 0;
        if (!flipBack)
            state.QuestWalkEvWatch = 0;
    }
    // The routed walk hop's away-leg rule (UpdateRoutedTrip): a leg that leads away from the target on purpose
    // (a nav link's mouth, the polygon-capped prefix of a way out that winds away) counts the bot moving as progress, and
    // an away leg issued or the first plain leg after one restarts the watchdog, for ROUTED_NAV_LINK_WINDOW_MS from the
    // walk's first away leg.
    bool awayRebase = false;
    if (steer.Issued && (steer.AwayLeg || state.QuestWalkAwayLeg))
    {
        if (!state.QuestWalkAwaySinceMs)
            state.QuestWalkAwaySinceMs = now;
        bool const inWindow = getMSTimeDiff(state.QuestWalkAwaySinceMs, now) <= ROUTED_NAV_LINK_WINDOW_MS;
        awayRebase = inWindow;
        state.QuestWalkAwayLeg = steer.AwayLeg && inWindow;
    }
    if (awayRebase)
        emit("rebase", !steer.AwayLeg ? "nav_link_done" : steer.NavLink ? "nav_link_leg" : "away_leg");
    float const moved = bot->GetExactDist(state.QuestWalkAnchorX, state.QuestWalkAnchorY, state.QuestWalkAnchorZ);
    // Each measure keeps its own best (BotTravelMgr::NoteWalkProgress): the bot stepping onto or off the target's floor
    // neither counts as progress nor resets one.
    bool const restart = fresh || held || rebase || awayRebase || (state.QuestWalkAwayLeg && moved > ROUTED_WALK_PROGRESS_YD);
    // A flip back restarts the measure (the distances are to another target now) but keeps the stall clock.
    bool const flipOnly = flipBack && !held && !rebase && !awayRebase;
    if (restart || (!state.QuestWalkAwayLeg && BotTravelMgr::NoteWalkProgress(state.QuestWalkGauge, prog)))
    {
        if (restart)
            BotTravelMgr::RestartWalkBest(state.QuestWalkGauge, prog);
        state.QuestWalkBest = state.QuestWalkGauge.BestD3;
        if (!flipOnly)
            state.QuestWalkBestMs = now;
        state.QuestWalkAnchorX = bot->GetPositionX();
        state.QuestWalkAnchorY = bot->GetPositionY();
        state.QuestWalkAnchorZ = bot->GetPositionZ();
    }
    if (state.QuestWalkFlips >= QUEST_WALK_FLIP_FAIL_COUNT && now - state.QuestWalkFlipSinceMs >= QUEST_WALK_FLIP_FAIL_MS)
    {
        emit("oscillating", "target_flips");
        std::string const detail = Trinity::StringFormat("the step's walk flipped {} times in {} ms between ({:.1f}, {:.1f}, {:.1f}) and "
            "({:.1f}, {:.1f}, {:.1f}) without arriving", state.QuestWalkFlips, now - state.QuestWalkFlipSinceMs, x, y, z,
            state.QuestWalkPrevX, state.QuestWalkPrevY, state.QuestWalkPrevZ);
        state.QuestWalkFlips = 0;
        state.QuestWalkFlipSinceMs = 0;
        state.QuestWalkHasPrev = false;
        bot->StopMoving();
        state.HasMoveTarget = false;
        FailStep(bot, state, 0, STOP_WALK_OSCILLATION, detail);
        return true;
    }
    // Every call of the walk blocked (no leg accepted) since QuestWalkBlockedSinceMs; a hold, a new walk or a leg ends the run.
    if (!steer.Blocked || held || fresh || rebase)
        state.QuestWalkBlockedSinceMs = 0;
    else if (!state.QuestWalkBlockedSinceMs)
        state.QuestWalkBlockedSinceMs = now ? now : 1;
    bool const blockedStall = state.QuestWalkBlockedSinceMs && now - state.QuestWalkBlockedSinceMs >= QUEST_WALK_BLOCKED_FIRE_MS;
    // A walk that is refused, or has come under its point, ends there when the point is held above the floor
    // (BotTravelMgr::PointHeldAloft): the routed stall handling flies to it at once. Until then the walk goes on, since a
    // target a few yards up may come into the step's own range from below.
    constexpr float QUEST_WALK_UNDER_YD = 1.0f;
    bool const aloft = !held && (steer.Blocked || d2 <= QUEST_WALK_UNDER_YD) && z - bot->GetPositionZ() > BotTravelMgr::FLOOR_YD
        && BotTravelMgr::CanFlyByTravel(bot) && BotTravelMgr::PointHeldAloft(bot, x, y, z);
    if (!blockedStall && !aloft && ((restart && !flipOnly) || now - state.QuestWalkBestMs <= ROUTED_WALK_STALL_MS))
    {
        // The watchdog's own state, written when it changes (the executor's rows): held by combat/a cast, progressing,
        // or 5 s without progress.
        uint8 const watch = held ? 2 : (now - state.QuestWalkBestMs > 5000 ? 3 : 1);
        if (watch != state.QuestWalkEvWatch)
        {
            static char const* const WATCH[] = { "", "progress", "held", "no_progress_5s" };
            emit(WATCH[watch], "");
            state.QuestWalkEvWatch = watch;
        }
        return false;
    }
    emit("fired", aloft ? "aloft" : blockedStall ? "steer_blocked" : "");
    state.QuestWalkBlockedSinceMs = 0;
    // The routed stall handling takes the bot from here: a trip from where it stands to the walk's target.
    BotGuideStep const* gstep = state.Route && step < state.Route->Steps.size() ? &state.Route->Steps[step] : nullptr;
    // The bot stands at the step's own point, on what the routed trip reads as its floor, and only the resolved height keeps
    // the walk from arriving: a trip would close as arrived and the same walk start over. The point takes the bot's height.
    if (gstep && !aloft && d2 <= QUEST_WALK_UNDER_YD && BotTravelMgr::OnTargetFloor(bot, x, y, z)
        && sBotGuideMgr->SettleStepPoint(bot, *gstep, x, y))
    {
        emit("settled", "own_height");
        state.QuestWalkBest = 0.0f;
        state.QuestWalkGauge = BotWalkGauge();
        state.QuestWalkEvWatch = 0;
        state.HasMoveTarget = false;
        return true;
    }
    WorldLocation const dest(bot->GetMapId(), x, y, z);
    BotRouterResult const r = PlanRoute(bot, state, dest);
    state.TravelStartedStep = step;
    state.QuestWalkBest = 0.0f;
    state.QuestWalkGauge = BotWalkGauge();
    state.QuestWalkAwayLeg = false;
    state.QuestWalkAwaySinceMs = 0;
    state.QuestWalkEvWatch = 0;
    TravelHost host(*this, bot, state);
    sBotTravelMgr->StartStallTrip(bot, state.Trip, host, dest, gstep ? gstep->LocUiMap : 0u, gstep ? gstep->TravelCfg : std::string(),
        gstep && RowNoTravelTo(bot, state, *gstep, dest), r);
    return true;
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
    uint32 const normal = StepActionTimeout(bot, step);
    // A bound row waits for its target's respawn - at least 1.5x the respawn time.
    if (step.Bound && step.RespawnS)
        return std::max<uint32>(normal, step.RespawnS * 1500u);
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

void BotQuestMgr::WalkToTarget(Player* bot, State& state, float x, float y, float z)
{
    // Already at the point (MoveToArriving's metric and radius): nothing to walk, so the
    // travel clock is not charged - a kill step with no target in reach would otherwise
    // re-walk the point it stands on every tick until the travel budget fails the step.
    // NoteArrival is what MoveToArriving does on arrival, so a flight landing is still recorded.
    if (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE)
    {
        sBotTravelMgr->NoteArrival(bot);
        return;
    }

    // Only a step that interacts with what it walks to has two budgets
    // (StepSplitsTravelBudget); every other walk keeps the single one it had.
    if (state.Route && state.Step < state.Route->Steps.size()
        && StepSplitsTravelBudget(state.Route->Steps[state.Step]))
        BeginTravelPhase(state, getMSTime());

    MoveTo(bot, state, x, y, z);
}

void BotQuestMgr::RideToTarget(Player* bot, State& state, float x, float y, float z)
{
    constexpr uint32 MOUNT_RETRY_MS = 10000;
    uint32 const now = getMSTime();
    if (!bot->IsMounted() && !bot->IsInCombat() && !bot->HasUnitState(UNIT_STATE_CASTING)
        && (!state.HuntMountMs || getMSTimeDiff(state.HuntMountMs, now) >= MOUNT_RETRY_MS))
    {
        state.HuntMountMs = now ? now : 1;
        std::string summary;
        sBotTravelMgr->TryStartMount(bot, bot->GetExactDist2d(x, y), summary);
    }
    // A step taken now would break the mount's cast.
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return;
    BeginTravelPhase(state, now);   // the way between far spawns is no time spent at the objective
    WalkToTarget(bot, state, x, y, z);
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
        if (UpdateTravelPlan(bot, state))
            return true;

        // The plan is gone and the bot is not on the route's map: it landed
        // nowhere (a trip that could not be started, or one that was held too
        // long). One retry is reasonable - a pier whose transport is on its other
        // map, a portal in a phase - but a trip that cannot be made must not
        // restart forever.
        if (bot->GetMapId() != tgtMap && ++state.RouteTravelFailures >= MAX_ROUTE_TRAVEL_ATTEMPTS)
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

// --- The routed trip -------------------------------------------------------
// BotRouter plans the whole trip and BotTravelMgr runs it hop by hop (StartTrip / UpdateTrip on State::Trip); the guide
// side it reaches is TravelHost below. A failed edge is banned (deterministic) or backed off (bot state) and the trip
// replans once from where the bot stands; a second failure or a replan that finds nothing stops the bot
// (`bot_stopped` 'route', StopForRoute).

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

bool BotQuestMgr::RowNoTravel(Player const* bot, State const& state, BotGuideStep const& step)
{
    if (!step.NoTravel)
        return false;
    if (state.Trip.Mode)
        return state.Trip.NoTravel;
    if (state.Route && state.NoTravelLiftedRoute == state.Route)
    {
        if (!step.HasCoordinate() || !step.HasMapId || step.MapId != bot->GetMapId()
            || bot->GetExactDist2d(step.WorldX, step.WorldY) > BOT_NPC_SEARCH_RANGE)
            return false;
        state.NoTravelLiftedRoute = nullptr;
    }
    if (!state.Route || !step.HasCoordinate() || !step.HasMapId || step.MapId != bot->GetMapId()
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

bool BotQuestMgr::FindTeleportObjectExit(Player* bot, WorldLocation const& dest, GameObject*& exit, WorldLocation& landing) const
{
    constexpr float EXIT_SEARCH_RANGE = 150.0f;     // an enclosed place's exit: the Vault of Memory's is 56 yd from its centre
    constexpr float EXIT_MIN_JUMP = 50.0f;          // a landing next to the bot is no way out
    constexpr float EXIT_MAX_JUMP = 1000.0f;        // a way out lands nearby (the vault's: 565 yd); a portal to another zone is no exit
    constexpr float EXIT_UNDER_TERRAIN = 10.0f;     // the bot stands this far under the map's terrain
    constexpr uint32 EXIT_ISLAND_NODES = 4096;      // the island test's budget: a small island is searched whole
    constexpr uint32 EXIT_ISLAND_POLYS = 8192;
    exit = nullptr;
    if (!bot)
        return false;
    // The enclosed place the travel data does not know lies under the map's terrain (the Vault of Memory's floor is
    // 475 yd under the Dornogal surface): a bot on the surface or in a city built on it (Valdrakken, Stormwind) takes
    // the router's own trip, never a teleporter that stands nearby.
    // Or the bot stands on a navmesh island the destination is not on (the Quel'Danas Armory's top floor,
    // reached only by the Translocation Portal 540373; the router's walk links are 2D and plan a straight walk off it):
    // a search from the bot that exhausts its island without reaching the destination. Such a place's way out may land
    // close by (the down portal 540376 lands 21 yd away, a floor below), so the landing's distance is not asked; the
    // landing still has to be off the bot's island and the router has to go on from it.
    float const terrain = bot->GetMap()->GetGridHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY());
    bool const underTerrain = terrain > INVALID_HEIGHT && terrain >= bot->GetPositionZ() + EXIT_UNDER_TERRAIN;
    bool const islandExit = !underTerrain;
    if (islandExit && dest.GetMapId() != bot->GetMapId())
        return false;
    // The island search runs once, and only when a teleport object near the bot lands on this map: a routed trip on
    // open ground (every trip start that walks or flies asks this) pays for a grid scan, not a 4096-node search.
    bool islandTested = false;
    bool islandOff = false;
    auto offIsland = [&]() -> bool
    {
        if (!islandTested)
        {
            islandTested = true;
            PathGenerator path(bot);
            if (!path.SearchLongPath(G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()),
                    G3D::Vector3(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ()), EXIT_ISLAND_NODES, EXIT_ISLAND_POLYS).OffIsland())
                return false;
            islandOff = true;
        }
        return islandOff;
    };

    std::list<GameObject*> objects;
    bot->GetGameObjectListWithEntryInGrid(objects, 0, EXIT_SEARCH_RANGE);
    BotRouterConfig cfg;
    cfg.CanFly = BotTravelMgr::CanFlyByTravel(bot);
    BotRouterPos const to{ dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), 0 };
    float nearest = 0.0f;
    for (GameObject* go : objects)
    {
        WorldLocation where;
        uint32 spellId = 0;
        // The grid search measures 2D: an object far above or below the bot (the vault's exit under a bot on the
        // Dornogal surface) is out of range here.
        if (!go->isSpawned() || !bot->InSamePhase(go) || bot->GetExactDist(go) > EXIT_SEARCH_RANGE
            || !TeleportObjectLanding(go, where, spellId))
            continue;
        // An enclosed place's way out lands on the same map, somewhere the bot cannot walk to from here.
        if (where.GetMapId() != bot->GetMapId() || (!islandExit && bot->GetExactDist(where) < EXIT_MIN_JUMP)
            || bot->GetExactDist(where) > EXIT_MAX_JUMP)
            continue;
        if (islandExit && !offIsland())
            return false;   // the bot's island reaches the destination: no exit is needed
        // ... and stands where the bot walks to: an object the navmesh does not reach from here is not this place's exit.
        {
            PathGenerator path(bot);
            path.CalculatePath(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() != PATHFIND_NORMAL || pts.empty()
                || (pts.back() - G3D::Vector3(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ())).length() > INTERACTION_DISTANCE - 1.0f)
                continue;
        }
        {
            PathGenerator path(bot);
            path.CalculatePath(where.GetPositionX(), where.GetPositionY(), where.GetPositionZ(), false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() == PATHFIND_NORMAL && !pts.empty()
                && (pts.back() - G3D::Vector3(where.GetPositionX(), where.GetPositionY(), where.GetPositionZ())).length() <= 3.0f)
                continue;
        }
        BotRouterPos const from{ where.GetMapId(), where.GetPositionX(), where.GetPositionY(), where.GetPositionZ(), 0 };
        if (!sBotRouter->Plan(bot, from, to, cfg).Found)
            continue;
        float const distance = bot->GetExactDist(go);
        if (!exit || distance < nearest)
        {
            exit = go;
            nearest = distance;
            landing = where;
        }
    }
    return exit != nullptr;
}

bool BotQuestMgr::DriveTeleportObjectExit(Player* bot, State& state)
{
    if (state.ExitObject.IsEmpty())
        return false;
    if (state.ExitObjectStep != state.Step)
    {
        state.ExitObject.Clear();
        return false;
    }

    constexpr float EXIT_MOVED_YD = 50.0f;
    constexpr float EXIT_LANDED_YD = 5.0f;
    constexpr uint32 EXIT_USE_WAIT_MS = 10 * IN_MILLISECONDS;
    constexpr uint32 EXIT_WALK_MAX_MS = 90 * IN_MILLISECONDS;   // the search admits an object within 150 yd by navmesh
    GameObject* go = ObjectAccessor::GetGameObject(*bot, state.ExitObject);
    if (state.ExitObjectUsedMs)
    {
        // The use's teleport moved the bot: the step's travel plans again from the landing. An island's way
        // out can land near its object (the Armory's down portal: 21 yd, a floor below), so standing at the object's
        // landing counts too.
        WorldLocation landing;
        uint32 landingSpell = 0;
        bool const landed = go && TeleportObjectLanding(go, landing, landingSpell) && landing.GetMapId() == bot->GetMapId()
            && bot->GetExactDist(landing) < EXIT_LANDED_YD;
        if (!go || bot->GetMapId() != go->GetMapId() || bot->GetExactDist(go) > EXIT_MOVED_YD || landed)
        {
            BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "took").UInt("map", bot->GetMapId())
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).UInt("area", bot->GetAreaId()).Emit();
            state.ExitObject.Clear();
            state.TravelStartedStep = UINT32_MAX;
            state.TravelCheckStep = UINT32_MAX;
            return false;
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported() || getMSTimeDiff(state.ExitObjectUsedMs, getMSTime()) < EXIT_USE_WAIT_MS)
            return true;
        BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "not_moved").Str("object", go->GetName()).UInt("entry", go->GetEntry()).Emit();
        state.ExitObject.Clear();
        state.TravelCheckStep = UINT32_MAX;
        return false;    // the next travel check stops the step with no_route (one exit per step)
    }

    if (!go || !go->isSpawned())
    {
        state.ExitObject.Clear();
        return false;
    }
    if (!go->IsWithinDistInMap(bot, INTERACTION_DISTANCE - 1.0f))
    {
        // The walk to the object is bounded: one that does not arrive gives the step back to its own travel.
        if (getMSTimeDiff(state.ExitObjectChosenMs, getMSTime()) > EXIT_WALK_MAX_MS)
        {
            BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "not_reached").Str("object", go->GetName())
                .UInt("entry", go->GetEntry()).UInt("after_s", EXIT_WALK_MAX_MS / IN_MILLISECONDS).Real("left_yd", bot->GetExactDist(go)).Emit();
            state.ExitObject.Clear();
            state.HasMoveTarget = false;
            state.TravelStartedStep = UINT32_MAX;
            state.TravelCheckStep = UINT32_MAX;
            return false;
        }
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }
    if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsInCombat())
        return true;

    // The use's spell has a cast time (Translocate 1235254: 3 s) that a walk still running from the step's
    // own travel breaks: the bot stands still for it, as the island recovery does for the Hearthstone.
    bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
    bot->StopMoving();
    state.ExitObjectUsedMs = getMSTime();
    BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "use").Str("object", go->GetName()).UInt("entry", go->GetEntry())
        .Real("x", go->GetPositionX()).Real("y", go->GetPositionY()).Real("z", go->GetPositionZ()).Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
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
    CloseAttemptEvent(state, "route_stop", reason);
    StopCombat(bot, state);
    state.Halted = true;
    state.RouteTravelActive = false;
    state.GrindStep = UINT32_MAX;

    bool const onStep = state.Route && state.Step < state.Route->Steps.size();
    uint32 const stepIndex = onStep ? state.Step : 0;
    uint32 const questId = onStep ? state.Route->Steps[stepIndex].QuestId : 0;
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

namespace
{
    /// The map each type 15 (MAP_OBJ_TRANSPORT) gameobject's passengers spawn on, inverted: spawn map ->
    /// the transport entries whose `Data6` (moTransport.SpawnMap) names it. Built once from the template store.
    std::unordered_map<uint32, std::vector<uint32>> const& TransportEntriesBySpawnMap()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, goInfo] : sObjectMgr->GetGameObjectTemplates())
                if (goInfo.type == GAMEOBJECT_TYPE_MAP_OBJ_TRANSPORT && goInfo.moTransport.SpawnMap > 0)
                    built[uint32(goInfo.moTransport.SpawnMap)].push_back(entry);
            return built;
        }();
        return index;
    }
}

void BotQuestDetail::BuildCreatureIndexes()
{
    GetCreatureLootIndex();
    GetReferenceLootIndex();
    GetCreatureLootIdIndex();
    GetKillCreditIndex();
    GetCreatureSpawnIndex();
    GetGameObjectLootIndex();
    GetGameObjectSpellLootIndex();
    GetSaiCreditIndex();
    GetSaiItemIndex();
    BuildSpellCasterIndex();
    SaiSummonsCreatureOnApproach(0);
    GetSpellCreditIndex();
    GetSpellClickCreditIndex();
    TransportEntriesBySpawnMap();
    BuildOwnedSummonIndex();
}

namespace
{
    /// A step target that spawns only aboard a transport: the spawn map, the target's entry and its spawn in
    /// the transport's frame (a spawn row on a transport's spawn map is a transport-local offset).
    struct AboardTarget
    {
        uint32 SpawnMap = 0;
        uint32 Entry = 0;
        bool Creature = true;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };

    /// The live transport on \a map whose passengers spawn on \a spawnMap (in the world on this map: a transport
    /// whose path is on another map now is not), \a cached first. Transports are not in the grids, so the map's object
    /// store is walked; the answer is kept per (map, instance, spawn map) and walked again only when it no longer holds
    /// (a "none" answer for TRANSPORT_NONE_RECHECK_MS).
    Transport* LiveTransportFor(Map* map, uint32 spawnMap, ObjectGuid const& cached)
    {
        constexpr uint32 TRANSPORT_NONE_RECHECK_MS = 10000;
        auto valid = [&](ObjectGuid const& guid) -> Transport*
        {
            if (guid.IsEmpty())
                return nullptr;
            Transport* t = map->GetTransport(guid);
            return t && t->IsInWorld() && t->GetMapIdForSpawning() == int32(spawnMap) && t->GetExpectedMapId() == map->GetId() ? t : nullptr;
        };
        if (Transport* t = valid(cached))
            return t;
        auto const& entries = TransportEntriesBySpawnMap();
        auto const itr = entries.find(spawnMap);
        if (itr == entries.end())
            return nullptr;
        static std::mutex lock;
        static std::map<std::tuple<uint32, uint32, uint32>, std::pair<ObjectGuid, uint32>> known;
        auto const key = std::make_tuple(map->GetId(), map->GetInstanceId(), spawnMap);
        uint32 const now = getMSTime();
        {
            std::lock_guard<std::mutex> guard(lock);
            if (auto const k = known.find(key); k != known.end())
            {
                if (Transport* t = valid(k->second.first))
                    return t;
                if (k->second.first.IsEmpty() && getMSTimeDiff(k->second.second, now) < TRANSPORT_NONE_RECHECK_MS)
                    return nullptr;
            }
        }
        Transport* found = nullptr;
        for (auto const& [guid, go] : map->GetObjectsStore().Data.FindContainer<GameObject>())
        {
            if (!guid.IsMOTransport() || !go)
                continue;
            Transport* t = go->ToTransport();
            if (t && t->IsInWorld() && t->GetExpectedMapId() == map->GetId()
                && std::ranges::find(itr->second, t->GetEntry()) != itr->second.end())
            {
                found = t;
                break;
            }
        }
        std::lock_guard<std::mutex> guard(lock);
        known[key] = { found ? found->GetGUID() : ObjectGuid::Empty, now };
        return found;
    }

    /// The step's target (its creature or gameobject entry; for an accept / turnin row with neither, a starter /
    /// ender of its quest) when every spawn of that entry stands on a transport's spawn map. An entry spawned on two
    /// transports (High Captain Justin Bartlett 30344 on The Skybreaker's map 623 and on map 712) is taken on the one
    /// \a preferSpawnMap names (the transport the bot rides), else the one whose transport is live on \a map. False when
    /// the step names no such target (one spawn anywhere else is a target the bot walks or flies to as before).
    bool StepTargetAboard(BotGuideStep const& step, Map* map, int32 preferSpawnMap, AboardTarget& out)
    {
        auto const& transportMaps = TransportEntriesBySpawnMap();
        std::unordered_map<uint32, int32> ranks;
        auto rank = [&](uint32 spawnMap) -> int32
        {
            if (int32(spawnMap) == preferSpawnMap)
                return 2;
            auto [r, isNew] = ranks.try_emplace(spawnMap, 0);
            if (isNew)
                r->second = LiveTransportFor(map, spawnMap, ObjectGuid::Empty) ? 1 : 0;
            return r->second;
        };
        // 1 aboard (t filled, its rank in r), 0 no spawn at all, -1 a spawn off every transport.
        auto pick = [&](uint32 entry, bool creature, auto const& spawns, AboardTarget& t, int32& r) -> int32
        {
            if (spawns.empty())
                return 0;
            r = -1;
            for (auto const& p : spawns)
            {
                if (!transportMaps.contains(p.Map))
                    return -1;
                if (int32 const pr = rank(p.Map); pr > r)
                {
                    r = pr;
                    t = AboardTarget{ p.Map, entry, creature, p.X, p.Y, p.Z };
                }
            }
            return 1;
        };
        auto creatureAboard = [&](uint32 entry, AboardTarget& t, int32& r) { return pick(entry, true, GetCreatureSpawnPoints(entry), t, r); };
        auto objectAboard = [&](uint32 entry, AboardTarget& t, int32& r) { return pick(entry, false, BotWorldIndex::GameObjectSpawns(entry), t, r); };
        int32 r = 0;
        if (step.NpcId)
            return creatureAboard(step.NpcId, out, r) == 1;
        if (step.GameObjectId)
            return objectAboard(step.GameObjectId, out, r) == 1;
        bool const accept = step.QuestId && step.Action == BotGuideAction::Accept;
        bool const turnIn = step.QuestId && step.Action == BotGuideAction::TurnIn;
        if (!accept && !turnIn)
            return false;
        // Every spawned source of the quest must be aboard a transport: one on the ground is the one the step goes to.
        bool any = false;
        int32 bestRank = -1;
        auto take = [&](int32 verdict, AboardTarget const& t, int32 tr) -> bool
        {
            if (verdict == 0)
                return true;                                // an unspawned source is no one's
            if (verdict < 0)
                return false;
            if (tr > bestRank)
            {
                bestRank = tr;
                out = t;
            }
            any = true;
            return true;
        };
        AboardTarget t;
        if (accept)
        {
            for (uint32 const entry : sBotGuideMgr->GetQuestStarters(step.QuestId))
                if (!take(creatureAboard(entry, t, r), t, r))
                    return false;
            for (uint32 const entry : sBotGuideMgr->GetQuestStarterGameObjects(step.QuestId))
                if (!take(objectAboard(entry, t, r), t, r))
                    return false;
        }
        else
        {
            for (auto const& e : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(step.QuestId))
                if (!take(creatureAboard(e.second, t, r), t, r))
                    return false;
            for (auto const& e : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(step.QuestId))
                if (!take(objectAboard(e.second, t, r), t, r))
                    return false;
        }
        return any;
    }

    /// StepTargetAboard through the bot's cache (State::AboardCache), keyed by (route, step, map, instance,
    /// preferred spawn map) and recomputed after ABOARD_VERDICT_TTL_MS (the live-transport rank can change). A \a step that
    /// is not the bot's current route row is computed uncached.
    template <class StateT>
    bool StepTargetAboardCached(StateT& state, BotGuideStep const& step, Map* map, int32 preferSpawnMap, AboardTarget& out)
    {
        constexpr uint32 ABOARD_VERDICT_TTL_MS = 10000;
        if (!state.Route || state.Step >= state.Route->Steps.size() || &state.Route->Steps[state.Step] != &step)
            return StepTargetAboard(step, map, preferSpawnMap, out);
        auto& c = state.AboardCache;
        uint32 const now = getMSTime();
        if (!c.Valid || c.Route != state.Route || c.Step != state.Step || c.MapId != map->GetId() || c.InstanceId != map->GetInstanceId()
            || c.PreferSpawnMap != preferSpawnMap || getMSTimeDiff(c.Ms, now) >= ABOARD_VERDICT_TTL_MS)
        {
            AboardTarget t;
            c.Aboard = StepTargetAboard(step, map, preferSpawnMap, t);
            c.Route = state.Route;
            c.Step = state.Step;
            c.MapId = map->GetId();
            c.InstanceId = map->GetInstanceId();
            c.PreferSpawnMap = preferSpawnMap;
            c.Ms = now;
            c.Valid = true;
            c.SpawnMap = t.SpawnMap;
            c.Entry = t.Entry;
            c.Creature = t.Creature;
            c.X = t.X;
            c.Y = t.Y;
            c.Z = t.Z;
        }
        if (c.Aboard)
            out = AboardTarget{ c.SpawnMap, c.Entry, c.Creature, c.X, c.Y, c.Z };
        return c.Aboard;
    }

    /// Why a bot aboard a transport the boarding driver owns leaves it for \a step, or nullptr when it stays.
    /// It stays for a target aboard the same spawn map (\a targetAboardSame), for a row located on the transport's own
    /// spawn map (a transport-local row), for a row on the bot's map within 5 yd of the boarded point (\a pointSet: the
    /// guide locates every row aboard there), and for a row with no coordinate that names no target (a `stand` use / tip /
    /// ding / cast row: done where the bot stands). It leaves for a row located on another map (other_map), a row on the
    /// bot's map elsewhere (target_not_aboard), and a row with no coordinate that names a target - an npc, a gameobject,
    /// or for an accept / turnin its quest's starter / ender - which StepTargetAboard did not place aboard (no_coordinate).
    char const* TransportTakeOffWhy(Player const* bot, BotGuideStep const& step, bool targetAboardSame, bool pointSet, float pointX, float pointY)
    {
        if (targetAboardSame)
            return nullptr;
        if (step.HasCoordinate() && step.HasMapId)
        {
            if (!OnStepMap(bot, step.MapId))
                return "other_map";
            if (step.MapId != bot->GetMapId())
                return nullptr;
            if (pointSet && std::hypot(step.WorldX - pointX, step.WorldY - pointY) <= 5.0f)
                return nullptr;
            return "target_not_aboard";
        }
        if (step.HasCoordinate())
            return nullptr;
        bool const questGiver = step.QuestId && (step.Action == BotGuideAction::Accept || step.Action == BotGuideAction::TurnIn);
        if (step.NpcId || step.GameObjectId || questGiver)
            return "no_coordinate";
        return nullptr;
    }

    /// Where the transport-local point \a local will be in the world \a aheadMs from now, from the transport's
    /// own path (TransportTemplate::ComputePosition at its path timer plus \a aheadMs); its live position when the path
    /// has no answer.
    Position TransportPointAhead(Transport const* t, Position const& local, uint32 aheadMs, Position* shipOut = nullptr)
    {
        Position ship = t->GetPosition();
        if (aheadMs)
            if (TransportTemplate const* tmpl = sTransportMgr->GetTransportTemplate(t->GetEntry()))
                if (uint32 const period = t->GetTransportPeriod())
                {
                    TransportMovementState moveState;
                    size_t legIndex = 0;
                    if (Optional<Position> p = tmpl->ComputePosition(uint32((uint64(t->GetTimer()) + aheadMs) % period), &moveState, &legIndex))
                        ship = *p;
                }
        if (shipOut)
            *shipOut = ship;
        return ship.GetPositionWithOffset(local);
    }

    // The boarding driver's tunables (constants, no conf key).
    constexpr float BOARD_BODY_LIFT_YD = 1.5f;      // the intercept aims this far above the target's floor
    constexpr float BOARD_ATTACH_YD = 5.0f;         // the bot is attached once this close (3D) to the live aim point
    constexpr float BOARD_LAND_NEAR_YD = 3.0f;      // the bot lands at most this far (2D, transport frame) from the target
    constexpr float BOARD_NEAR_YD = 60.0f;          // within this the intercept is a straight line at BOARD_NEAR_SPEED
    constexpr float BOARD_NEAR_SPEED = 20.0f;
    constexpr uint32 BOARD_TIMEOUT_MS = 240000;     // a boarding that has not attached by then gives up for the step
    constexpr uint32 BOARD_RELAUNCH_MS = 3000;      // a far intercept is re-aimed at least this often
    constexpr uint32 BOARD_AIM_LOG_MS = 2000;
    constexpr uint32 BOARD_MOUNT_TRIES = 8;
    constexpr float TAKEOFF_OUT_YD = 25.0f;         // the take-off flies this far out from the transport's centre line
    constexpr float TAKEOFF_UP_YD = 10.0f;
    constexpr float TAKEOFF_CLEAR_YD = 12.0f;       // The take-off ends this far outside the transport model's side
    constexpr uint32 TAKEOFF_HOLD_MS = 5000;
}

void BotQuestMgr::AdoptRiddenTransport(Player* bot, State& state, TransportBase* ridden)
{
    State::TransportBoard& b = state.Board;
    if (b.Boarded || state.Trip.Mode || !ridden || !ridden->GetTransportGUID().IsMOTransport())
        return;
    // A bot that cannot fly never takes off (the take-off needs a flying mount), so adopting it would only spend its mount
    // tries and write a take_off_no_flying_mount row per step: a new character on the Exile's Reach ship (NPE - Alliance
    // Ship 333479, NPE - Horde Transport 349879, both single-map transports with passengers) is not adopted.
    if (!BotTravelMgr::CanFlyByTravel(bot))
        return;
    Map* const map = bot->GetMap();
    Transport* const t = map->GetTransport(ridden->GetTransportGUID());
    if (!t)
        return;
    int32 const spawnMap = t->GetMapIdForSpawning();
    if (spawnMap <= 0)
        return;
    auto const& entries = TransportEntriesBySpawnMap();
    auto const itr = entries.find(uint32(spawnMap));
    if (itr == entries.end() || std::ranges::find(itr->second, t->GetEntry()) == itr->second.end())
        return;
    // A boat or zeppelin the router rides crosses maps (its template has more than one): never adopted.
    TransportTemplate const* tmpl = sTransportMgr->GetTransportTemplate(t->GetEntry());
    if (!tmpl || tmpl->MapIds.size() != 1)
        return;
    uint32 const now = getMSTime();
    b = State::TransportBoard();
    b.Transport = t->GetGUID();
    b.Entry = t->GetEntry();
    b.SpawnMap = uint32(spawnMap);
    b.Step = state.Step;
    b.Attempt = state.EvAttemptId;
    b.StartedMs = now;
    b.Boarded = true;
    // The boarded point: the nearest route row at or before the cursor whose target is aboard this spawn map and that is
    // located on the bot's map (the guide locates every row aboard at the ground under the ship's path). Once per adoption,
    // so uncached.
    int64 pointFrom = -1;
    if (state.Route)
    {
        for (uint32 i = std::min<uint32>(state.Step + 1, uint32(state.Route->Steps.size())); i-- > 0;)
        {
            BotGuideStep const& s = state.Route->Steps[i];
            if (!(s.HasCoordinate() && s.HasMapId && s.MapId == bot->GetMapId()))
                continue;
            AboardTarget tg;
            if (StepTargetAboard(s, map, spawnMap, tg) && tg.SpawnMap == uint32(spawnMap))
            {
                b.PointX = s.WorldX;
                b.PointY = s.WorldY;
                b.PointSet = true;
                pointFrom = i;
                break;
            }
        }
    }
    BotGuideStep const* cur = state.Route && state.Step < state.Route->Steps.size() ? &state.Route->Steps[state.Step] : nullptr;
    Position const local = bot->m_movementInfo.transport.pos;
    BotEvent("Travel", "transport", "adopted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
        .Str("transport", t->GetName()).UInt("transport_counter", t->GetGUID().GetCounter()).UInt("spawn_map", b.SpawnMap)
        .UInt("step", state.Step).UInt("zygor_step", cur ? cur->Order : 0u).Str("why", "login_aboard").Int("point_from", pointFrom)
        .Real("point_x", b.PointX).Real("point_y", b.PointY).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
        .Real("z", bot->GetPositionZ()).Real("local_x", local.GetPositionX()).Real("local_y", local.GetPositionY())
        .Real("local_z", local.GetPositionZ()).Real("ship_x", t->GetPositionX()).Real("ship_y", t->GetPositionY())
        .Real("ship_z", t->GetPositionZ()).Emit();
}

bool BotQuestMgr::DriveTransportBoard(Player* bot, State& state, BotGuideStep const& step, bool leaveOnly)
{
    State::TransportBoard& b = state.Board;
    uint32 const now = getMSTime();
    if (!bot->IsAlive() || bot->IsBeingTeleported() || bot->IsInFlight() || bot->GetVehicle())
        return false;

    // The take-off spline (below) holds the step until it ends.
    if (b.LeftMs)
    {
        if (b.LeftStep == state.Step && !bot->movespline->Finalized() && getMSTimeDiff(b.LeftMs, now) < TAKEOFF_HOLD_MS)
            return true;
        b.LeftMs = 0;
        b.LeftStep = UINT32_MAX;
    }

    // A bot this driver boarded that is off the transport now (a teleport, a death, a relog) boards afresh.
    if (b.Boarded && !bot->GetTransport())
    {
        b.Boarded = false;
        b.Step = UINT32_MAX;
    }
    if (!bot->GetTransport() && b.Attempt != state.EvAttemptId)
        b.Step = UINT32_MAX;                                // a new attempt at the step (a restage) starts its own boarding

    Map* const map = bot->GetMap();
    AboardTarget target;

    // Aboard: a transport this driver boarded the bot onto (or adopted: a bot the core restored aboard at login). A step
    // whose target rides the same transport stays aboard (the step's own action walks the deck to it); the rest is
    // TransportTakeOffWhy's: a step on another map, one on the bot's map away from the boarded point, or one with no
    // coordinate that names a target takes off.
    if (TransportBase* const ridden = bot->GetTransport())
    {
        if (!b.Boarded)
            AdoptRiddenTransport(bot, state, ridden);
        if (!b.Boarded || ridden->GetTransportGUID() != b.Transport)
            return false;
        bool const targetAboard = StepTargetAboardCached(state, step, map, int32(b.SpawnMap), target);
        char const* const why = TransportTakeOffWhy(bot, step, targetAboard && target.SpawnMap == b.SpawnMap, b.PointSet, b.PointX, b.PointY);
        if (!why)
            return false;
        if (bot->IsInCombat() || b.GaveUpStep == state.Step)
            return false;
        if (bot->HasUnitState(UNIT_STATE_CASTING))
            return true;
        RefreshStepBudget(state, now);
        state.RestExit = "transport take-off";
        if (!bot->IsMounted() && b.LeaveMountTries < BOARD_MOUNT_TRIES)
        {
            ++b.LeaveMountTries;
            std::string summary;
            bool indoors = false;
            bool const ok = sBotTravelMgr->TryStartMount(bot, 1000.0f, summary, &indoors, /*walkBlocked*/ true);
            BotEvent("Travel", "transport", "mount").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("for", "take_off")
                .UInt("transport_entry", b.Entry).Bool("ok", ok).Str("summary", summary).Bool("indoors", indoors)
                .UInt("try", b.LeaveMountTries).Emit();
            return true;
        }
        Transport* const t = map->GetTransport(ridden->GetTransportGUID());
        Position const local = bot->m_movementInfo.transport.pos;
        Position const ship = t ? t->GetPosition() : Position();
        bool const flies = sBotTravelMgr->MountFlies(bot);
        // Off a flying transport only on a flying mount: detached without one, the bot falls from the deck (The Skybreaker
        // flies ~230 yd over the ground). It stays aboard and the step's own path runs (it ends at the step's budget).
        if (!flies)
        {
            if (b.GaveUpStep != state.Step)
            {
                b.GaveUpStep = state.Step;
                BotEvent("Travel", "transport", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                    .UInt("transport_entry", b.Entry).Str("why", "take_off_no_flying_mount").Bool("mounted", bot->IsMounted())
                    .UInt("tries", b.LeaveMountTries).UInt("step", state.Step).UInt("zygor_step", step.Order).Emit();
            }
            return false;
        }
        float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
        bot->StopMoving();
        ridden->RemovePassenger(bot);
        b.Boarded = false;
        b.Transport.Clear();
        // Out sideways past the transport model's bounds (its GameObjectDisplayInfo GeoBox, in the transport's
        // frame) on the bot's side of the deck, and up. The model is in the map's dynamic tree, so a take-off point still
        // under the hull (The Skybreaker's box runs x -110..64, y -50..50: 25 yd astern of Chief Engineer Boltwrench's
        // stern spot is x -70) is covered sky to the flight planner, and every heading of its covered exit is refused.
        // Without display data: out from the transport's centre line, as before.
        G3D::Vector3 out;
        char const* takeoffRule = "centre_line";
        GameObjectDisplayInfoEntry const* const box = t ? sGameObjectDisplayInfoStore.LookupEntry(t->GetGOInfo()->displayId) : nullptr;
        if (box)
        {
            float const side = local.GetPositionY() < 0.0f ? -1.0f : 1.0f;
            float const half = (side > 0.0f ? box->GeoBoxMax.Y : -box->GeoBoxMin.Y) * t->GetObjectScale();
            Position const outLocal(local.GetPositionX(), side * (std::max(half, std::fabs(local.GetPositionY())) + TAKEOFF_CLEAR_YD),
                local.GetPositionZ() + TAKEOFF_UP_YD);
            Position const w = t->GetPositionWithOffset(outLocal);
            out = G3D::Vector3(w.GetPositionX(), w.GetPositionY(), w.GetPositionZ());
            takeoffRule = "model_box";
        }
        else
        {
            float dx = bx - ship.GetPositionX(), dy = by - ship.GetPositionY();
            float const d = std::hypot(dx, dy);
            if (d < 1.0f)
            {
                dx = std::cos(ship.GetOrientation() + float(M_PI) / 2.0f);
                dy = std::sin(ship.GetOrientation() + float(M_PI) / 2.0f);
            }
            else
            {
                dx /= d;
                dy /= d;
            }
            out = G3D::Vector3(bx + dx * TAKEOFF_OUT_YD, by + dy * TAKEOFF_OUT_YD, bz + TAKEOFF_UP_YD);
        }
        if (flies)
        {
            bot->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
            float const speed = BOARD_NEAR_SPEED;
            bot->GetMotionMaster()->LaunchMoveSpline([out, speed](Movement::MoveSplineInit& init)
            {
                init.MoveTo(out.x, out.y, out.z, false);
                init.SetFly();
                init.SetVelocity(speed);
            }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
            b.LeftMs = now;
            b.LeftStep = state.Step;
        }
        BotEvent("Travel", "transport", "left").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("transport", t ? t->GetName() : std::string()).Str("why", why)
            .Int("step_map", step.HasCoordinate() && step.HasMapId ? int64(step.MapId) : -1).Bool("pre_route", leaveOnly)
            .UInt("step", state.Step).UInt("zygor_step", step.Order)
            .Real("x", bx).Real("y", by).Real("z", bz).Real("ship_x", ship.GetPositionX()).Real("ship_y", ship.GetPositionY())
            .Real("ship_z", ship.GetPositionZ()).Real("ship_o", ship.GetOrientation()).Real("local_x", local.GetPositionX())
            .Real("local_y", local.GetPositionY()).Real("local_z", local.GetPositionZ()).Bool("mounted", bot->IsMounted())
            .Bool("flies", flies).Str("takeoff_rule", takeoffRule).Real("takeoff_x", out.x).Real("takeoff_y", out.y).Real("takeoff_z", out.z)
            .Real("next_x", step.WorldX).Real("next_y", step.WorldY).Emit();
        state.TravelStartedStep = UINT32_MAX;
        state.TravelCheckStep = UINT32_MAX;
        state.HasMoveTarget = false;
        return flies;
    }

    // Not aboard: board when the step's target spawns only aboard a transport that is live on this map. The pre-route call
    // never boards.
    if (leaveOnly)
        return false;
    bool const targetAboard = StepTargetAboardCached(state, step, map, b.Boarded ? int32(b.SpawnMap) : -1, target);
    if (!targetAboard || b.GaveUpStep == state.Step)
        return false;
    Transport* const t = LiveTransportFor(map, target.SpawnMap, b.Transport);
    if (!t)
    {
        if (b.RefusedStep != state.Step)
        {
            b.RefusedStep = state.Step;
            BotEvent("Travel", "transport", "refused").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("why", "no_live_transport")
                .UInt("spawn_map", target.SpawnMap).UInt("target_entry", target.Entry).UInt("map", bot->GetMapId())
                .UInt("step", state.Step).UInt("zygor_step", step.Order).Emit();
        }
        return false;
    }
    if (b.Step != state.Step || b.Transport != t->GetGUID() || b.TargetEntry != target.Entry)
    {
        b = State::TransportBoard();
        b.Transport = t->GetGUID();
        b.Entry = t->GetEntry();
        b.SpawnMap = target.SpawnMap;
        b.TargetEntry = target.Entry;
        b.LocalX = target.X;
        b.LocalY = target.Y;
        b.LocalZ = target.Z;
        b.Step = state.Step;
        b.Attempt = state.EvAttemptId;
        b.PointX = step.WorldX;
        b.PointY = step.WorldY;
        b.PointSet = step.HasWorldCoordinate;
        b.StartedMs = now;
        sBotTravelMgr->CancelFlightLeg(bot, "transport_board");
        if (state.Trip.Mode)
        {
            CloseTripEvent(bot, state, "abandoned", "the step's target rides a transport: boarding it by flight");
            ClearTravelPlan(state);
        }
        state.HasMoveTarget = false;
        BotEvent("Travel", "transport", "target").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("transport", t->GetName()).Str("transport_guid", t->GetGUID().ToString()).UInt("transport_counter", t->GetGUID().GetCounter()).UInt("spawn_map", b.SpawnMap)
            .UInt("target_entry", target.Entry).Bool("target_creature", target.Creature).Real("local_x", b.LocalX)
            .Real("local_y", b.LocalY).Real("local_z", b.LocalZ).Real("ship_x", t->GetPositionX()).Real("ship_y", t->GetPositionY())
            .Real("ship_z", t->GetPositionZ()).Real("ship_o", t->GetOrientation()).UInt("path_timer", t->GetTimer() % std::max<uint32>(1, t->GetTransportPeriod()))
            .UInt("period", t->GetTransportPeriod()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .Real("dist", bot->GetExactDist(t->GetPositionWithOffset(Position(b.LocalX, b.LocalY, b.LocalZ)))).UInt("step", state.Step)
            .UInt("zygor_step", step.Order).Emit();
    }
    if (getMSTimeDiff(b.StartedMs, now) > BOARD_TIMEOUT_MS)
    {
        b.GaveUpStep = state.Step;
        Position const live = t->GetPositionWithOffset(Position(b.LocalX, b.LocalY, b.LocalZ + BOARD_BODY_LIFT_YD));
        BotEvent("Travel", "transport", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("why", "timeout").UInt("after_s", BOARD_TIMEOUT_MS / IN_MILLISECONDS).UInt("launches", b.Launches)
            .Real("dist", bot->GetExactDist(live)).Bool("mounted", bot->IsMounted()).Bool("flies", sBotTravelMgr->MountFlies(bot)).Emit();
        if (!bot->movespline->Finalized())
            bot->StopMoving();
        return false;
    }
    if (bot->IsInCombat())
        return false;
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;
    RefreshStepBudget(state, now);
    state.RestExit = "transport board";

    Position const localAim(b.LocalX, b.LocalY, b.LocalZ + BOARD_BODY_LIFT_YD);
    Position const liveAim = t->GetPositionWithOffset(localAim);
    float const dist = bot->GetExactDist(liveAim);

    // Close enough: on the deck. A client in the air over the deck lands on it and its movement packets carry the
    // transport (WorldSession::HandleMovementOpcode adds it as a passenger); the bot is attached the same way, at its own
    // place over the deck, on the target's floor.
    if (dist <= BOARD_ATTACH_YD && sBotTravelMgr->MountFlies(bot))
    {
        Position local = t->GetPositionOffsetTo(bot->GetPosition());
        float ldx = local.GetPositionX() - b.LocalX, ldy = local.GetPositionY() - b.LocalY;
        float const ld = std::hypot(ldx, ldy);
        if (ld > BOARD_LAND_NEAR_YD)
        {
            ldx *= BOARD_LAND_NEAR_YD / ld;
            ldy *= BOARD_LAND_NEAR_YD / ld;
        }
        float const lo = Position::NormalizeOrientation(std::atan2(-ldy, -ldx));   // facing the target
        local.Relocate(b.LocalX + ldx, b.LocalY + ldy, b.LocalZ, lo);
        float const fromX = bot->GetPositionX(), fromY = bot->GetPositionY(), fromZ = bot->GetPositionZ();
        bot->StopMoving();
        t->AddPassenger(bot, local);
        bot->m_movementInfo.transport.seat = -1;
        bot->m_movementInfo.transport.time = getMSTime();
        Position const world = t->GetPositionWithOffset(local);
        map->PlayerRelocation(bot, world.GetPositionX(), world.GetPositionY(), world.GetPositionZ(), world.GetOrientation());
        sBotTravelMgr->Dismount(bot);
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
        bot->StopMoving();
        b.Boarded = bot->GetTransport() != nullptr;
        b.LeaveMountTries = 0;
        BotEvent("Travel", "transport", "boarded").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("transport", t->GetName()).Str("transport_guid", t->GetGUID().ToString()).UInt("transport_counter", t->GetGUID().GetCounter()).Bool("attached", b.Boarded)
            .Str("how", "flight").Real("from_x", fromX).Real("from_y", fromY).Real("from_z", fromZ)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .Real("ship_x", t->GetPositionX()).Real("ship_y", t->GetPositionY()).Real("ship_z", t->GetPositionZ())
            .Real("ship_o", t->GetOrientation()).UInt("path_timer", t->GetTimer() % std::max<uint32>(1, t->GetTransportPeriod()))
            .Bool("ship_stopped", t->IsStopped()).Real("local_x", local.GetPositionX()).Real("local_y", local.GetPositionY())
            .Real("local_z", local.GetPositionZ()).Real("target_local_x", b.LocalX).Real("target_local_y", b.LocalY)
            .Real("target_local_z", b.LocalZ).Real("dist", dist).UInt("target_entry", b.TargetEntry).UInt("launches", b.Launches)
            .UInt("ms", getMSTimeDiff(b.StartedMs, now)).UInt("step", state.Step).UInt("zygor_step", step.Order).Emit();
        state.TravelStartedStep = UINT32_MAX;
        state.TravelCheckStep = UINT32_MAX;
        return true;
    }

    // Mount up (on the warband flying mount) before the flight.
    if (!bot->IsMounted())
    {
        if (b.MountTries >= BOARD_MOUNT_TRIES)
        {
            b.GaveUpStep = state.Step;
            BotEvent("Travel", "transport", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
                .Str("why", "no_mount").UInt("tries", b.MountTries).Emit();
            return false;
        }
        ++b.MountTries;
        std::string summary;
        bool indoors = false;
        bool const ok = sBotTravelMgr->TryStartMount(bot, 1000.0f, summary, &indoors, /*walkBlocked*/ true);
        BotEvent("Travel", "transport", "mount").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("for", "board")
            .UInt("transport_entry", b.Entry).Bool("ok", ok).Str("summary", summary).Bool("indoors", indoors).UInt("try", b.MountTries).Emit();
        return true;
    }
    if (!sBotTravelMgr->MountFlies(bot))
    {
        b.GaveUpStep = state.Step;
        AreaTableEntry const* here = sAreaTableStore.LookupEntry(bot->GetAreaId());
        BotEvent("Travel", "transport", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("why", "mount_does_not_fly_here").UInt("area", bot->GetAreaId())
            .UInt("mountflags", here ? uint32(here->GetMountFlags().AsUnderlyingType()) : 0u).Emit();
        return false;
    }

    // The intercept: where the deck point will be when the bot gets there (the transport's own path ahead), re-aimed as
    // the bot closes in. Far, the open-flight shape (climb, cruise, descend) to it; near, a straight line.
    float const flySpeed = std::max(sBotConfig->Travel.Flight.Speed, 7.0f);
    bool const near = dist <= BOARD_NEAR_YD;
    float const speed = near ? std::min(BOARD_NEAR_SPEED, flySpeed) : flySpeed;
    Position aim = liveAim, ship = t->GetPosition();
    uint32 aheadMs = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        aheadMs = std::min<uint32>(120000, uint32(bot->GetExactDist(aim) / speed * 1000.0f));
        aim = TransportPointAhead(t, localAim, aheadMs, &ship);
    }
    std::vector<G3D::Vector3> path;
    std::string shape = "direct";
    std::string refusal;
    G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 const to(aim.GetPositionX(), aim.GetPositionY(), aim.GetPositionZ());
    if (!near)
    {
        BotTravelMgr::FlightPlan const plan = sBotTravelMgr->PlanFlightLine(bot, to.x, to.y, to.z);
        if (plan.Ok && plan.Path.size() >= 2)
        {
            path = plan.Path;
            shape = "open";
            // The plan's own length is the time to the deck: aim once more at the deck at that time.
            uint32 const planMs = std::min<uint32>(120000, uint32(plan.Length / speed * 1000.0f));
            Position const again = TransportPointAhead(t, localAim, planMs, &ship);
            if (again.GetExactDist(aim) > 3.0f)
            {
                aheadMs = planMs;
                aim = again;
                path.back() = G3D::Vector3(aim.GetPositionX(), aim.GetPositionY(), aim.GetPositionZ());
            }
        }
        else
            refusal = plan.Refusal;
    }
    if (path.empty())
        path = { from, G3D::Vector3(aim.GetPositionX(), aim.GetPositionY(), aim.GetPositionZ()) };
    else
        path.front() = from;

    G3D::Vector3 const end = path.back();
    bool const splineDone = bot->movespline->Finalized();
    float const moved = std::hypot(end.x - b.AimX, end.y - b.AimY) + std::fabs(end.z - b.AimZ);
    bool const relaunch = !b.Launches || splineDone || moved > std::max(1.5f, dist * 0.05f)
        || (!near && getMSTimeDiff(b.LaunchMs, now) >= BOARD_RELAUNCH_MS);
    if (relaunch && (end - from).length() >= 0.5f)
    {
        bot->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
        bot->GetMotionMaster()->LaunchMoveSpline([path, speed](Movement::MoveSplineInit& init)
        {
            init.MovebyPath(path);
            init.SetFly();
            init.SetVelocity(speed);
        }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
        b.AimX = end.x;
        b.AimY = end.y;
        b.AimZ = end.z;
        b.LaunchMs = now;
        ++b.Launches;
    }
    if (!b.AimLogMs || getMSTimeDiff(b.AimLogMs, now) >= BOARD_AIM_LOG_MS)
    {
        b.AimLogMs = now;
        BotEvent ev("Travel", "transport", "aim");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry).Str("transport", t->GetName())
            .Real("x", from.x).Real("y", from.y).Real("z", from.z)
            .Real("ship_x", t->GetPositionX()).Real("ship_y", t->GetPositionY()).Real("ship_z", t->GetPositionZ()).Real("ship_o", t->GetOrientation())
            .UInt("path_timer", t->GetTimer() % std::max<uint32>(1, t->GetTransportPeriod())).Bool("ship_stopped", t->IsStopped())
            .Real("local_x", localAim.GetPositionX()).Real("local_y", localAim.GetPositionY()).Real("local_z", localAim.GetPositionZ())
            .Real("live_x", liveAim.GetPositionX()).Real("live_y", liveAim.GetPositionY()).Real("live_z", liveAim.GetPositionZ())
            .Real("aim_x", aim.GetPositionX()).Real("aim_y", aim.GetPositionY()).Real("aim_z", aim.GetPositionZ()).UInt("ahead_ms", aheadMs)
            .Real("dist", dist).Real("speed", speed).Str("shape", shape).UInt("points", uint32(path.size())).Bool("relaunched", relaunch)
            .UInt("launches", b.Launches);
        if (!refusal.empty())
            ev.Str("open_refused", refusal);
        ev.Emit();
    }
    return true;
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

std::set<uint32> BotQuestMgr::RemainingRouteQuestIds(State const& state) const
{
    std::set<uint32> remaining;

    if (state.Route)
        for (std::size_t i = state.Step; i < state.Route->Steps.size(); ++i)
            if (state.Route->Steps[i].QuestId)
                remaining.insert(state.Route->Steps[i].QuestId);

    return remaining;
}

uint32 BotQuestMgr::LogOccupancy(Player* bot) const
{
    uint32 used = 0;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
        if (bot->GetQuestSlotQuestId(slot))
            ++used;

    return used;
}

std::set<uint32> BotQuestMgr::RouteQuestIds(State const& state) const
{
    std::set<uint32> named;

    if (state.Route)
        for (BotGuideStep const& step : state.Route->Steps)
            if (step.QuestId)
                named.insert(step.QuestId);

    return named;
}

std::string BotQuestMgr::AbandonRefusal(Player* bot, State& state, uint32 questId,
    std::set<uint32> const& remaining, bool keepComplete) const
{
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return "no quest_template row for it";

    QuestStatus const status = bot->GetQuestStatus(questId);
    if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_REWARDED)
        return "it is not on the log";

    if (keepComplete && status == QUEST_STATUS_COMPLETE)
        return "its objectives are complete and it waits for its turn-in";

    // ...unless this pass has already given up on the quest: the step walk
    // skips every step of a given-up quest as a unit (`AdvancePastQuest`) and
    // `RewindToQuestObjectives` refuses to walk back into it, so a step of it that is still ahead
    // of the cursor is one the route will never run. Holding its slot for the whole route is what
    // kept given-up quests on full logs - the sweep of `State::GivenUpQuests` could only ever free
    // the ones whose steps were already behind the cursor.
    if (remaining.count(questId) && !state.GivenUpQuests.count(questId))
        return "the route still runs one of its steps";

    // What the bot is working on right now: Zygor puts the quest id on the `collect` line, never on
    // the `kill`/`use` that feeds it, so the *resolved* quest of the current step is the one to
    // compare - the same resolution the step watchdog charges objective progress to. A quest the
    // route gave up on can still be the one a step is crediting (its give-up came from an earlier
    // step of the same quest), and abandoning it mid-credit would throw the work away.
    if (state.Route && state.Step < state.Route->Steps.size()
        && ResolveStepQuest(state, state.Route->Steps[state.Step]) == questId)
        return "the current step is working on it";

    if (state.ProgressQuestId == questId)
        return "its objectives are the ones this step has been crediting";

    // A Prey hunt under way whose target gives the kill credit another logged quest still counts.
    if (Prey::HuntTarget const* const hunt = sPreyHuntMgr->GetActiveTarget(bot); hunt && hunt->QuestId == questId)
        for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
            if (Quest const* const logged = sObjectMgr->GetQuestTemplate(bot->GetQuestSlotQuestId(slot)))
                for (QuestObjective const& objective : logged->GetObjectives())
                    if (objective.Type == QUEST_OBJECTIVE_MONSTER && !bot->IsQuestObjectiveComplete(slot, logged, objective)
                        && PreyHuntMgr::GivesKillCredit(*hunt, uint32(objective.ObjectID)))
                        return "it is the hunt whose target quest " + std::to_string(logged->GetQuestId()) + " counts";

    // Never a quest a successor the route wants is judged by. The core reads its *log state*:
    // `SatisfyQuestPreviousQuest` (a negative PrevQuestID wants it INCOMPLETE), the
    // `DependentPreviousQuests` list, and the quest's own `NextQuestID` all decide whether that
    // successor can be taken at all - abandoning this one would change the answer.
    if (uint32 const next = quest->GetNextQuestId())
        if (remaining.count(next))
            return "quest " + std::to_string(next) + " (its successor) is still wanted";

    for (uint32 const successor : remaining)
    {
        if (successor == questId)
            continue;

        Quest const* const wanted = sObjectMgr->GetQuestTemplate(successor);
        if (!wanted)
            continue;

        if (uint32(std::abs(wanted->GetPrevQuestId())) == questId)
            return "quest " + std::to_string(successor) + " still needs it as its prerequisite";

        for (uint32 const prev : wanted->DependentPreviousQuests)
            if (prev == questId)
                return "quest " + std::to_string(successor) + " still lists it as a dependent previous quest";
    }

    // The core's own gate for a quest a client may not abandon once begun
    // (`QUEST_FLAGS_EX_NO_ABANDON_ONCE_BEGUN`, `HandleQuestLogRemoveQuest`): a bot must not drive
    // the handler past it, and the flag is only meaningful when an objective is already complete.
    if (quest->HasFlagEx(QUEST_FLAGS_EX_NO_ABANDON_ONCE_BEGUN))
    {
        uint16 const slot = bot->FindQuestSlot(questId);
        if (slot < MAX_QUEST_LOG_SIZE)
            for (QuestObjective const& objective : quest->GetObjectives())
                if (bot->IsQuestObjectiveComplete(slot, quest, objective))
                    return "an objective is complete and it may not be abandoned once begun";
    }

    return std::string();
}

void BotQuestMgr::ObserveQuestObjectives(Player* bot, State& state)
{
    if (!sBotEventLog->Enabled())
        return;

    // One compare per objective of each quest on the log; an event only where the count moved. A count first seen
    // is the baseline (a relog, a quest accepted before the log was on), not a change. Quest completion has the same
    // baseline: a quest already COMPLETE the first time it is seen on the log (at login, or accepted complete) writes
    // no objectives_done; only a quest seen not COMPLETE and later COMPLETE does. The only writer of objectives_done.
    std::set<uint32> live;
    std::set<uint32> liveQuests;
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 const questId = bot->GetQuestSlotQuestId(slot);
        if (!questId)
            continue;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            continue;
        // The objectives of a quest on the log are all met (the quest reads COMPLETE): announced once while it stays.
        liveQuests.insert(questId);
        bool const firstSight = !state.QuestSeen.count(questId);
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.StorageIndex < 0)
                continue;
            live.insert(objective.ID);
            int32 const now = bot->GetQuestObjectiveData(objective);
            auto [it, fresh] = state.ObjSeen.try_emplace(objective.ID, now);
            if (fresh || it->second == now)
                continue;
            GuideEv("quest", "objective", bot, state).UInt("quest", questId).UInt("objective", objective.ID)
                .Int("objective_type", int64(objective.Type)).Int("object", objective.ObjectID)
                .Int("from", it->second).Int("to", now).Int("required", objective.Amount).Emit();
            it->second = now;
        }
        // After this quest's objective rows, so the row that reaches `required` has the lower id. Complete at first
        // sight enters ObjDone silently (the baseline).
        if (bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE && state.ObjDone.insert(questId).second && !firstSight)
            GuideEv("quest", "objectives_done", bot, state).UInt("quest", questId).Emit();
    }
    for (auto it = state.ObjSeen.begin(); it != state.ObjSeen.end();)
        it = live.count(it->first) ? std::next(it) : state.ObjSeen.erase(it);
    for (auto it = state.ObjDone.begin(); it != state.ObjDone.end();)
        it = liveQuests.count(*it) ? std::next(it) : state.ObjDone.erase(it);
    state.QuestSeen = std::move(liveQuests);
}

void BotQuestMgr::EventSpanOf(ObjectGuid guid, uint64& attempt, uint64& trip, int64& step) const
{
    if (State const* st = FindState(guid))
    {
        attempt = st->EvAttemptId;
        trip = st->Trip.EvTripId;
        step = st->Route ? int64(st->Step) : -1;
    }
}

BotEvent BotQuestMgr::GivenUpEv(Player* bot, uint32 questId, std::string const& reason, char const* then) const
{
    State const* st = FindState(bot->GetGUID());
    BotEvent ev("Guide", "quest", "given_up");
    ev.Bot(bot);
    if (st)
        ev.Span(st->EvAttemptId, st->Trip.EvTripId).Int("step", st->Route ? int64(st->Step) : -1);
    ev.UInt("quest", questId).Str("reason", reason).Str("then", then);
    return ev;
}

bool BotQuestMgr::AbandonLogQuest(Player* bot, uint32 questId, std::string const& why)
{
    uint16 const slot = bot->FindQuestSlot(questId);
    if (slot >= MAX_QUEST_LOG_SIZE)
        return false;

    // The core's own abandon path, driven with a synthetic packet exactly as `DoAccept` drives the
    // accept handler: the source item the bot cannot put down still refuses the abandon
    // (`TakeQuestSourceItem`), the timed-quest bookkeeping, the spawn-tracking update, the
    // quest-tracker row and the script hook all run, and nothing here re-implements them.
    WorldPackets::Quest::QuestLogRemoveQuest packet((WorldPacket(CMSG_QUEST_LOG_REMOVE_QUEST)));
    packet.Entry = uint8(slot);
    bot->GetSession()->HandleQuestLogRemoveQuest(packet);

    if (bot->FindQuestSlot(questId) < MAX_QUEST_LOG_SIZE)
    {
        GivenUpEv(bot, questId, why, "abandon_refused").Emit();
        return false;
    }

    GivenUpEv(bot, questId, why, "abandoned").Emit();
    return true;
}

uint32 BotQuestMgr::AbandonGivenUpLogQuests(Player* bot, State& state, uint32 wantQuestId,
    std::set<uint32> const& remaining, bool logKeepers)
{
    uint32 dropped = 0;

    // What this route pass has already given up on. `State::GivenUpQuests` is what makes the
    // controller skip a quest's steps, and it is persisted with the cursor; the quest, however,
    // stays on the log and keeps its slot, so the give-up that saved one quest's budget ends up
    // costing every accept behind it. All of them are swept (not just enough for one slot): the
    // set is per route pass and grows as the route runs, so the rest would each cost the next
    // accept the same walk to a giver it cannot use.
    for (auto const& [questId, note] : state.GivenUpQuests)
    {
        std::string const refusal = AbandonRefusal(bot, state, questId, remaining, true);
        if (!refusal.empty())
        {
            // Only a quest that is actually on the log is worth a line: a give-up for a quest the
            // bot never accepted has no slot to free.
            if (logKeepers && bot->FindQuestSlot(questId) < MAX_QUEST_LOG_SIZE)
                GivenUpEv(bot, questId, refusal, "kept").UInt("for_quest", wantQuestId).Emit();
            continue;
        }

        std::string why = "the route gave up on it for this pass";
        if (note.Head && note.Head != questId)
            why += " (with quest " + std::to_string(note.Head) + ")";
        if (!note.Reason.empty())
            why += " [" + note.Reason + "]";

        if (AbandonLogQuest(bot, questId, why))
            ++dropped;
    }

    return dropped;
}

void BotQuestMgr::CollectUnwantedLogQuests(Player* bot, State& state, uint32 keepQuestId,
    std::set<uint32> const& remaining, std::set<uint32> const& routeQuestIds,
    std::vector<UnwantedLogQuest>& out, bool keepComplete) const
{
    for (uint16 slot = 0; slot < MAX_QUEST_LOG_SIZE; ++slot)
    {
        uint32 const questId = bot->GetQuestSlotQuestId(slot);
        if (!questId || questId == keepQuestId || routeQuestIds.count(questId))
            continue;

        if (!AbandonRefusal(bot, state, questId, remaining, keepComplete).empty())
            continue;

        out.push_back(UnwantedLogQuest{ questId, GetQuestObjectiveTotal(bot, questId),
            bot->GetQuestStatus(questId) == QUEST_STATUS_COMPLETE });
    }

    // The rule, so that two bots with the same log always drop the same quest and two ledger rows
    // compare: incomplete quests before complete ones (a finished quest is only a last resort),
    // then the fewest credited objectives (the least paid-for work is thrown away), then the
    // lowest quest id.
    std::sort(out.begin(), out.end(), [](UnwantedLogQuest const& left, UnwantedLogQuest const& right)
    {
        if (left.Complete != right.Complete)
            return !left.Complete;
        return left.Objectives != right.Objectives ? left.Objectives < right.Objectives
                                                   : left.QuestId < right.QuestId;
    });
}

uint32 BotQuestMgr::SweepUnwantedLogQuests(Player* bot, State& state)
{
    if (!state.Route)
        return 0;

    if (!sBotConfig->Questing.AbandonUnwantedQuests)
        return 0;

    // No occupancy test: a quest no step of the current route names is dead weight whether or not
    // the log happens to be full, and the accept-time sweep's own reasoning ("the set is per route
    // pass and grows as the route runs, so the rest would each cost the next accept the same walk
    // to a giver it cannot use") is about the *next* accept, not the current one. Gating on a full
    // log would leave dead rows in the log for hours - the only accept that would
    // ever pay for them is the one already being refused.
    uint32 const slotsBefore = LogOccupancy(bot);
    std::set<uint32> const remaining = RemainingRouteQuestIds(state);
    std::set<uint32> const routeQuestIds = RouteQuestIds(state);

    // The accept-time sweep's two rules (`FreeQuestLogSlot`), applied to *every* candidate rather
    // than to the one slot an accept asked for. `keepQuestId` is 0 - no accept is in flight, so
    // nothing on the log has to be held back for one.
    uint32 dropped = AbandonGivenUpLogQuests(bot, state, 0, remaining, false);

    std::vector<UnwantedLogQuest> unwanted;
    CollectUnwantedLogQuests(bot, state, 0, remaining, routeQuestIds, unwanted, true);
    for (UnwantedLogQuest const& victim : unwanted)
        if (AbandonLogQuest(bot, victim.QuestId,
                "no step of the current route names it, so the slot is dead weight (the log held "
                + std::to_string(slotsBefore) + " of " + std::to_string(MAX_QUEST_LOG_SIZE)
                + " slots); swept on the bot's own clock ("
                + std::to_string(victim.Objectives) + " credited objective(s), "
                + std::to_string(unwanted.size()) + " such quests: Bot.Questing.AbandonUnwantedQuests)"))
            ++dropped;

    return dropped;
}

bool BotQuestMgr::FreeQuestLogSlot(Player* bot, State& state, uint32 wantQuestId)
{
    if (bot->SatisfyQuestLog(false))
        return true;

    bool const firstNote = state.LogSlotSweepStep != state.Step;
    state.LogSlotSweepStep = state.Step;

    uint32 const slotsBefore = LogOccupancy(bot);
    std::set<uint32> const remaining = RemainingRouteQuestIds(state);
    std::set<uint32> const routeQuestIds = RouteQuestIds(state);

    // 1. What this route pass has already given up on (`AbandonGivenUpLogQuests`): the controller
    //    skips their steps but never handed the log slot back, so every one of them that the guards
    //    allow is abandoned - the rest would each cost the next accept the same walk to a giver it
    //    cannot use.
    AbandonGivenUpLogQuests(bot, state, wantQuestId, remaining, firstNote);

    if (bot->SatisfyQuestLog(false))
    {
        GuideEv("quest", "given_up", bot, state).UInt("quest", wantQuestId).Str("reason", "slot_freed_for_this_quest")
            .Str("then", "abandoned").UInt("slots_used", LogOccupancy(bot)).UInt("slots", MAX_QUEST_LOG_SIZE).Emit();
        return true;
    }

    // 2. Still no free slot: the slots are held by quests this route still wants, or by quests it
    //    can no longer use at all - the live shape. A quest absent from *every* step of the guide
    //    has no accept to retry, no objective step for `RewindToQuestObjectives` (it walks back from
    //    a step of the quest) and nothing for `RewindToUnfinishedQuest` (it scans the whole step
    //    list at the route's end) to requeue: for this route pass it is dead weight, and it is what
    //    the policy below spends a slot on.
    bool abandonedForSlot = false;
    if (sBotConfig->Questing.AbandonUnwantedQuests)
    {
        std::vector<UnwantedLogQuest> unwanted;
        CollectUnwantedLogQuests(bot, state, wantQuestId, remaining, routeQuestIds, unwanted, false);

        if (!unwanted.empty())
        {
            uint32 const victim = unwanted.front().QuestId;
            int32 const victimObjectives = unwanted.front().Objectives;
            bool const victimComplete = unwanted.front().Complete;
            AbandonLogQuest(bot, victim, "the route has no step for it left and the log is full while accepting "
                + std::to_string(wantQuestId) + " ("
                + (victimComplete ? "its objectives are complete and it was never turned in, dropped as the last resort; " : "")
                + std::to_string(victimObjectives) + " credited objective(s), the fewest of "
                + std::to_string(unwanted.size()) + " such quests: Bot.Questing.AbandonUnwantedQuests)");

            if (bot->SatisfyQuestLog(false))
            {
                RecordProblem(bot, state, victim, PROBLEM_QUEST_LOG_FULL,
                    "dropped while accepting " + std::to_string(wantQuestId) + ": the quest log was full ("
                    + std::to_string(slotsBefore) + "/" + std::to_string(MAX_QUEST_LOG_SIZE)
                    + ") with quests this route still wants and quests it has no step for; the rule took the quest with the fewest credited objectives ("
                    + std::to_string(victimObjectives) + ")"
                    + (victimComplete ? ", a COMPLETE quest still waiting for its turn-in, the last resort because no incomplete one was droppable" : "")
                    + " of " + std::to_string(unwanted.size())
                    + " unusable ones, lowest quest id on a tie (Bot.Questing.AbandonUnwantedQuests)");

                return true;
            }

            abandonedForSlot = true;
        }
    }

    // Legitimately full: the route wants more quests than the log holds, and every slot is one of
    // them (or the one the handler itself refused to give up). The ledger row is what makes that
    // durable - an INFO line is not - and the caller skips the accept instead of
    // standing at the giver for its whole interaction budget (and a row naming the wrong reason would mislead: `accept_refused` / `CanAddQuest false` reads as a
    // defect of the quest's data, and the quest's data is fine).
    if (firstNote)
        GuideEv("quest", "given_up", bot, state).UInt("quest", wantQuestId).Str("reason", "no_log_slot_to_free")
            .Str("then", abandonedForSlot ? "abandon_refused" : "kept").UInt("slots_used", slotsBefore).UInt("slots", MAX_QUEST_LOG_SIZE).Emit();

    RecordProblem(bot, state, wantQuestId, PROBLEM_QUEST_LOG_FULL,
        "the quest log holds all " + std::to_string(slotsBefore) + " of " + std::to_string(MAX_QUEST_LOG_SIZE)
        + " slots and none of them is the route's to drop: no quest of `State::GivenUpQuests` is on the log, "
        + "and every quest the route has no step for is held back by a guard (a wanted successor, an "
        + "objective being credited, `QUEST_FLAGS_EX_NO_ABANDON_ONCE_BEGUN`)"
        + (abandonedForSlot ? ", or the core's own abandon path refused the drop" : "")
        + "; the accept is skipped (Bot.Questing.AbandonUnwantedQuests)");

    return false;
}
