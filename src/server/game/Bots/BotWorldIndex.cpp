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
// BotWorldIndex: the spawn indexes of the world data, built once.

#include "BotQuestMgr.h"
#include "Loot.h"
#include "BotAI.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "SpellAuraEffects.h"
#include "CellImpl.h"
#include "ConditionMgr.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include <map>
#include <mutex>
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "Opcodes.h"
#include "PetPackets.h"
#include "CharmInfo.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Vehicle.h"
#include "WaypointManager.h"
#include "QuestDef.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "TemporarySummon.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <unordered_map>
#include <cmath>
#include <limits>
#include <mutex>
#include "BotQuestMgrInternal.h"
#include "BotQuestMgrUseShared.h"

namespace BotWorldIndex
{
    namespace
    {
        bool s_built = false;
        std::unordered_map<uint32, SpawnSummary> s_creatures;
        std::unordered_map<uint32, SpawnSummary> s_gameObjects;
        std::unordered_map<uint32, std::vector<SpawnPos>> s_gameObjectSpawns;
        std::unordered_map<uint32, std::vector<uint32>> s_questAreaTriggers;
        SpawnSummary const s_noSpawns;
        std::vector<SpawnPos> const s_noSpawnPos;
        std::vector<uint32> const s_noTriggers;

        template <typename Data>
        void Count(std::unordered_map<uint32, SpawnSummary>& index, Data const& data)
        {
            SpawnSummary& info = index[data.id];
            ++info.Spawns;
            PhaseShift shift;
            PhasingHandler::InitDbPhaseShift(shift, data.phaseUseFlags, data.phaseId, data.phaseGroup);
            // the core's own visibility test against a bot with no special phase: Unphased (no phase /
            // DEFAULT_PHASE / ALWAYS_VISIBLE) or Inverse (seen by everyone outside the phase) is visible
            static PhaseShift const noSpecialPhase;
            if (noSpecialPhase.CanSee(shift))
                ++info.Unphased;
            for (PhaseShift::PhaseRef const& phase : shift.GetPhases())
                info.Phases.push_back(phase.Id);
        }

        void SortPhases(std::unordered_map<uint32, SpawnSummary>& index)
        {
            for (auto& [entry, info] : index)
            {
                std::ranges::sort(info.Phases);
                info.Phases.erase(std::unique(info.Phases.begin(), info.Phases.end()), info.Phases.end());
            }
        }

        template <typename Map, typename Value>
        Value const& Find(Map const& index, uint32 key, Value const& none)
        {
            auto const itr = index.find(key);
            return itr == index.end() ? none : itr->second;
        }
    }

    void Build()
    {
        if (s_built)
            return;
        s_built = true;

        auto const start = std::chrono::steady_clock::now();
        for (auto const& [spawnId, data] : sObjectMgr->GetAllCreatureData())
            Count(s_creatures, data);
        for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
        {
            Count(s_gameObjects, data);
            s_gameObjectSpawns[data.id].push_back({ data.mapId, data.spawnPoint.GetPositionX(),
                data.spawnPoint.GetPositionY(), data.spawnPoint.GetPositionZ() });
        }
        SortPhases(s_creatures);
        SortPhases(s_gameObjects);

        // ObjectMgr keeps trigger -> quests; the questing code asks quest -> triggers. The store also holds the
        // ObjectID of every AREATRIGGER objective, which is -1 (no trigger) on most of them: only a trigger the
        // AreaTrigger DB2 has is a place to walk to.
        for (auto const& [trigger, quests] : sObjectMgr->GetAllQuestAreaTriggers())
        {
            if (!sAreaTriggerStore.LookupEntry(trigger))
                continue;
            for (uint32 quest : quests)
                s_questAreaTriggers[quest].push_back(trigger);
        }
        for (auto& [quest, triggers] : s_questAreaTriggers)
            std::ranges::sort(triggers);

        TC_LOG_INFO("server.loading", "BotWorldIndex: {} creature entries, {} gameobject entries ({} gameobject spawns), "
            "{} quests with area triggers, built in {} ms", uint32(s_creatures.size()), uint32(s_gameObjects.size()),
            uint32(sObjectMgr->GetAllGameObjectData().size()), uint32(s_questAreaTriggers.size()),
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
    }

    SpawnSummary const& Creature(uint32 entry) { return Find(s_creatures, entry, s_noSpawns); }
    SpawnSummary const& GameObject(uint32 entry) { return Find(s_gameObjects, entry, s_noSpawns); }
    std::vector<SpawnPos> const& GameObjectSpawns(uint32 entry) { return Find(s_gameObjectSpawns, entry, s_noSpawnPos); }
    std::vector<uint32> const& QuestAreaTriggers(uint32 questId) { return Find(s_questAreaTriggers, questId, s_noTriggers); }
}
