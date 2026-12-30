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
// BotQuestMgr: DoClick, objectives that game objects give and the quest loot of chests.

#include "BotQuestMgr.h"
#include "BotPerf.h"
#include "AdventureMapPackets.h"
#include "AreaTrigger.h"
#include "AreaTriggerTemplate.h"
#include "BotGuideCondition.h"
#include "BotLootMgr.h"
#include "CellImpl.h"
#include "ChatPackets.h"
#include "ConditionMgr.h"
#include "ConversationDataStore.h"
#include "CriteriaHandler.h"
#include "Creature.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "GameObject.h"
#include "Containers.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include "Loot.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "NPCPackets.h"
#include "Opcodes.h"
#include "PathGenerator.h"
#include "PhasingHandler.h"
#include "Player.h"
#include "Vehicle.h"
#include "QuestDef.h"
#include "PreyHuntMgr.h"
#include "QuestPackets.h"
#include "ReputationMgr.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SceneMgr.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "TemporarySummon.h"
#include "Util.h"
#include "Timer.h"
#include "WorldPacket.h"
#include "WorldQuestMgr.h"
#include "WorldSession.h"
#include <algorithm>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"
#include "BotQuestMgrActionsShared.h"

using namespace BotQuestDetail;

namespace
{
    // How long a `click` step waits after its lock key spell landed for the credit the
    // spell's effect delivers (a summoned NPC walking to its stalker, Gilneas' Knocking
    // 67869) before it clicks the next instance.
    constexpr uint32 BOT_CLICK_CREDIT_WAIT_MS = 12000;
    constexpr uint32 BOT_CLICK_REUSE_MS = 5000;     // a quest-bound plain use of one object repeats no sooner
    /// Uses a quest-less click on a teleporting spellcaster object gets while its cast keeps being interrupted.
    constexpr uint8 BOT_CLICK_TELEPORT_USES = 3;
    char const* const STOP_CLICK_NO_GAMEOBJECT = "click_no_gameobject";
}

namespace BotQuestDetail
{
    bool IsItemSourceGameObject(uint32 itemId, uint32 entry, bool withoutQuest)
    {
        std::vector<uint32> const& entries = GetItemSourceGameObjects(itemId, withoutQuest);
        return std::find(entries.begin(), entries.end(), entry) != entries.end();
    }
}

namespace
{
    /// The nearest spawned, phase-compatible gameobject whose loot can yield
    /// \a itemId, skipping the ones this bot has already emptied. Used to hunt
    /// the drop source of an item objective when no creature drops it.
    ///
    /// The grid search (`WorldObject::FindNearestGameObject`) is the same one the
    /// creature hunt uses and already filters on phase, so a gameobject the bot
    /// cannot see is never picked.
    /// True when the gameobject entry's SmartAI credits a quest: a
    /// call-areaexplored / call-groupevent / kill-credit action, or a cast of a spell
    /// with a Kill Credit, Kill Credit2 or Quest Complete effect. Computed once per
    /// entry from smart_scripts and the spell data.
    bool GameObjectScriptCreditsQuest(uint32 entry)
    {
        static std::unordered_map<uint32, bool> cache;
        // Bots update on the map threads: the lock covers the lookup and the fill,
        // as GetItemSourceGameObjects' cache does.
        static std::mutex cacheMutex;
        std::lock_guard<std::mutex> lock(cacheMutex);
        auto const it = cache.find(entry);
        if (it != cache.end())
            return it->second;

        bool credits = false;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_GAMEOBJECT))
        {
            switch (holder.GetActionType())
            {
                case SMART_ACTION_CALL_AREAEXPLOREDOREVENTHAPPENS:
                case SMART_ACTION_CALL_GROUPEVENTHAPPENS:
                case SMART_ACTION_CALL_KILLEDMONSTER:
                    credits = true;
                    break;
                case SMART_ACTION_CAST:
                case SMART_ACTION_SELF_CAST:
                case SMART_ACTION_CROSS_CAST:
                    if (SpellInfo const* info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE))
                        credits = info->HasEffect(SPELL_EFFECT_KILL_CREDIT) || info->HasEffect(SPELL_EFFECT_KILL_CREDIT2)
                            || info->HasEffect(SPELL_EFFECT_QUEST_COMPLETE);
                    break;
                default:
                    break;
            }
            if (credits)
                break;
        }

        cache.emplace(entry, credits);
        return credits;
    }
}

namespace BotQuestDetail
{
    bool FindIncompleteGameObjectObjective(Player* bot, uint32 questId, uint32& goEntry)
    {
        if (!bot || !questId || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return false;

        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
                continue;
            if (bot->GetQuestObjectiveData(objective) >= objective.Amount)
                continue;
            if (objective.ObjectID <= 0)
                continue;

            goEntry = uint32(objective.ObjectID);
            return true;
        }

        return false;
    }
}

namespace
{
    /// The spawned gameobject whose use casts a spell (GameObjectUseSpells) crediting one of \a entries (a KILL_CREDIT effect naming
    /// it): quest 67700's 'Take the portal or the ship' (194131) is effect 1 of spell 464137, which the Stormwind
    /// docks' 'Portal to the Dragon Isles' (466766, a type-22 spellcaster) casts on its user. Bounded twice: the
    /// object must stand within \a range (2d) of the step's guide point - the radius the point-gated search uses -
    /// and its spell must name the objective's credit entry, so neither a far object nor an unrelated scripted one
    /// next to the point matches. The grid search is the bot's own (BOT_GAMEOBJECT_SEARCH_RANGE): until the object
    /// is that close, the step's walk toward the point goes on. An object in \a used is not offered again, nor is a
    /// chest the bot cannot activate (its quest loot is already held, or it is restocking). nullptr when none.
    GameObject* FindSpellCreditGameObject(Player* bot, std::vector<uint32> const& entries, float x, float y, float range,
        std::vector<ObjectGuid> const& used)
    {
        if (entries.empty())
            return nullptr;

        auto credits = [&entries](GameObjectTemplate const* info) -> bool
        {
            for (uint32 spellId : GameObjectUseSpells(*info))
                for (uint32 entry : entries)
                    if (SpellCreditsEntry(spellId, entry))
                        return true;
            return false;
        };

        std::list<GameObject*> gameObjects;
        bot->GetGameObjectListWithEntryInGrid(gameObjects, 0, BOT_GAMEOBJECT_SEARCH_RANGE);
        GameObject* nearest = nullptr;
        for (GameObject* go : gameObjects)
        {
            GameObjectTemplate const* info = go->GetGOInfo();
            if (!info || !go->isSpawned() || !go->InSamePhase(bot) || go->GetExactDist2d(x, y) > range
                || IsOppositeFactionPortal(bot, go) || !credits(info) || !BotLootMgr::ChestOpenableBy(bot, go))
                continue;
            // An object its conditions hide from the bot (a locus it has activated) is no source any more.
            if (!sConditionMgr->IsObjectMeetingVisibilityByObjectIdConditions(go, bot))
                continue;
            if (std::ranges::find(used, go->GetGUID()) != used.end())
                continue;
            if (!nearest || go->GetExactDist2d(x, y) < nearest->GetExactDist2d(x, y))
                nearest = go;
        }
        return nearest;
    }

    /// The spawns of every object whose use spells credit \a creditEntry, built once per entry.
    std::vector<GameObjectData const*> const& SpellCreditObjectSpawns(uint32 creditEntry)
    {
        static std::mutex lock;
        static std::unordered_map<uint32, std::vector<GameObjectData const*>> cache;
        std::scoped_lock const guard(lock);
        auto const [it, fresh] = cache.try_emplace(creditEntry);
        if (fresh)
        {
            std::unordered_map<uint32, bool> credits;
            for (auto const& [spawnId, data] : sObjectMgr->GetAllGameObjectData())
            {
                auto const [known, unseen] = credits.try_emplace(data.id, false);
                GameObjectTemplate const* info = unseen ? sObjectMgr->GetGameObjectTemplate(data.id) : nullptr;
                if (info)
                    known->second = std::ranges::any_of(GameObjectUseSpells(*info),
                        [creditEntry](uint32 spellId) { return SpellCreditsEntry(spellId, creditEntry); });
                if (known->second)
                    it->second.push_back(&data);
            }
        }
        return it->second;
    }

    /// The nearest spawn of an object that credits \a creditEntry, is not hidden from \a bot by its conditions and stands
    /// at one of the row's other points (the loop of points a guide names for one objective).
    GameObjectData const* SpellCreditSpawnAtRowPoints(Player* bot, uint32 stepId, uint32 creditEntry)
    {
        constexpr float AT_POINT_YD = 15.0f;
        std::vector<BotGuideHuntPoint> const* points = sBotGuideMgr->GetHuntPoints(stepId);
        if (!points)
            return nullptr;
        GameObjectData const* nearest = nullptr;
        for (GameObjectData const* data : SpellCreditObjectSpawns(creditEntry))
        {
            if (data->mapId != bot->GetMapId()
                || std::ranges::none_of(*points, [data](BotGuideHuntPoint const& point)
                    { return point.MapId == data->mapId && data->spawnPoint.GetExactDist2d(point.X, point.Y) <= AT_POINT_YD; }))
                continue;
            GameObject const* loaded = bot->GetMap()->GetGameObjectBySpawnId(data->spawnId);
            if (loaded && !sConditionMgr->IsObjectMeetingVisibilityByObjectIdConditions(loaded, bot))
                continue;
            if (!nearest || bot->GetExactDist2d(data->spawnPoint) < bot->GetExactDist2d(nearest->spawnPoint))
                nearest = data;
        }
        return nearest;
    }

    /// The gameobject nearest (\a x, \a y) whose SmartAI credits one of \a creditEntries and that \a bot can see.
    GameObject* FindScriptCreditGameObject(Player* bot, std::vector<uint32> const& creditEntries, float x, float y, float range)
    {
        GameObject* nearest = nullptr;
        float nearestDistance = range;
        for (uint32 creditEntry : creditEntries)
        {
            auto const sources = GetSaiCreditIndex().find(creditEntry);
            if (sources == GetSaiCreditIndex().end())
                continue;
            for (auto const& [type, entry] : sources->second)
            {
                if (type != SMART_SCRIPT_TYPE_GAMEOBJECT || entry <= 0)
                    continue;
                std::list<GameObject*> objects;
                bot->GetGameObjectListWithEntryInGrid(objects, uint32(entry), range + bot->GetExactDist2d(x, y));
                for (GameObject* object : objects)
                {
                    float const distance = object->GetExactDist2d(x, y);
                    if (distance > nearestDistance || !object->InSamePhase(bot)
                        || !sConditionMgr->IsObjectMeetingVisibilityByObjectIdConditions(object, bot))
                        continue;
                    nearest = object;
                    nearestDistance = distance;
                }
            }
        }
        return nearest;
    }
    /// The objects named as the row's own object that hold an item the quest still misses, when the row's own holds one of
    /// the quest's items and that one is found; empty otherwise.
    std::vector<uint32> SameNameItemSources(Player* bot, BotGuideStep const& step)
    {
        std::vector<uint32> missing;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        GameObjectTemplate const* const named = sObjectMgr->GetGameObjectTemplate(step.GameObjectId);
        if (!quest || !named || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
            return missing;
        bool ownFound = false;
        for (QuestObjective const& objective : quest->GetObjectives())
        {
            if (objective.Type != QUEST_OBJECTIVE_ITEM || objective.ObjectID <= 0)
                continue;
            bool const found = bot->GetQuestObjectiveData(objective) >= objective.Amount;
            for (uint32 entry : GetItemSourceGameObjects(uint32(objective.ObjectID)))
            {
                if (entry == step.GameObjectId)
                {
                    if (!found)
                        return {};
                    ownFound = true;
                }
                else if (GameObjectTemplate const* const info = !found ? sObjectMgr->GetGameObjectTemplate(entry) : nullptr;
                    info && info->name == named->name && std::ranges::find(missing, entry) == missing.end())
                    missing.push_back(entry);
            }
        }
        return ownFound ? missing : std::vector<uint32>();
    }

    /// The gameobjects whose use fills \a questId's progress bar when \a objective is that bar or one of its parts: for
    /// every PART_OF_PROGRESS_BAR objective still below its Amount, the object of a GAMEOBJECT part and the loot sources
    /// of an ITEM part's item, appended to \a targets after what is already there. A guide row names one object of the
    /// bar; the bar fills from any of them.
    void AddProgressBarGatherTargets(Player* bot, uint32 questId, QuestObjective const* objective, std::vector<uint32>& targets)
    {
        if (!bot || !questId || !objective || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return;
        if (objective->Type != QUEST_OBJECTIVE_PROGRESS_BAR && !(objective->Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
            return;
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest)
            return;
        auto const add = [&targets](uint32 entry)
        {
            if (entry && std::find(targets.begin(), targets.end(), entry) == targets.end())
                targets.push_back(entry);
        };
        for (QuestObjective const& part : quest->GetObjectives())
        {
            if (!(part.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR) || part.ObjectID <= 0 || part.StorageIndex < 0)
                continue;
            if (bot->GetQuestObjectiveData(part) >= part.Amount)
                continue;
            if (part.Type == QUEST_OBJECTIVE_GAMEOBJECT)
                add(uint32(part.ObjectID));
            else if (part.Type == QUEST_OBJECTIVE_ITEM)
                for (uint32 entry : GetItemSourceGameObjects(uint32(part.ObjectID)))
                    add(entry);
        }
    }
}

namespace BotQuestDetail
{
    GameObjectData const* OpenCounterObjectSpawn(Player* bot, Quest const* quest, QuestObjective const& own)
    {
        if (own.Type != QUEST_OBJECTIVE_MONSTER || own.ObjectID <= 0)
            return nullptr;
        std::vector<uint32> open;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_GAMEOBJECT && objective.ObjectID > 0
                && (objective.Flags & QUEST_OBJECTIVE_FLAG_HIDDEN) && bot->GetQuestObjectiveData(objective) < objective.Amount)
                open.push_back(uint32(objective.ObjectID));
        GameObjectData const* nearest = nullptr;
        if (!open.empty())
            for (GameObjectData const* data : SpellCreditObjectSpawns(uint32(own.ObjectID)))
                if (data->mapId == bot->GetMapId() && std::ranges::find(open, data->id) != open.end()
                    && (!nearest || bot->GetExactDist2d(data->spawnPoint) < bot->GetExactDist2d(nearest->spawnPoint)))
                    nearest = data;
        return nearest;
    }

    bool SpellCreditObjectAtRowPoint(Player* bot, BotGuideStep const& step, uint32 creditEntry)
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (!step.HasCoordinate() || !SpawnedGameObjectSpellCredits(creditEntry) || !sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return false;
        return std::ranges::any_of(SpellCreditObjectSpawns(creditEntry), [&](GameObjectData const* data)
        {
            if (data->mapId != bot->GetMapId() || data->spawnPoint.GetExactDist2d(x, y) > BOT_OBJECTIVE_OBJECT_RANGE)
                return false;
            GameObject const* const loaded = bot->GetMap()->GetGameObjectBySpawnId(data->spawnId);
            return !loaded || sConditionMgr->IsObjectMeetingVisibilityByObjectIdConditions(loaded, bot);
        });
    }
}

bool BotQuestMgr::ItemHuntSkipsChest(Player* bot, State& state, GameObject* go, std::vector<uint32> const& allowEntries)
{
    if (!go)
        return false;

    char const* why = nullptr;
    if (state.EmptiedChestStep == state.Step && std::ranges::find(state.EmptiedChests, go->GetGUID()) != state.EmptiedChests.end())
        why = "emptied";
    // A personal-loot chest the bot emptied is hidden from it until its respawn, as it is from a client.
    else if (go->IsInvisibleDueToDespawn(bot))
        why = "despawned_for_bot";
    else if (GameObjectScriptCreditsQuest(go->GetEntry()) && std::ranges::find(allowEntries, go->GetEntry()) == allowEntries.end())
        why = "quest_script";
    if (!why)
        return false;

    if (state.EmptiedChestStep != state.Step)
    {
        state.EmptiedChestStep = state.Step;
        state.EmptiedChests.clear();
        state.SkipReportedChests.clear();
    }
    if (std::ranges::find(state.SkipReportedChests, go->GetGUID()) == state.SkipReportedChests.end())
    {
        state.SkipReportedChests.push_back(go->GetGUID());
        BotEvent("Items", "loot", "skip").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("why", why)
            .UInt("entry", go->GetEntry()).UInt("guid", go->GetGUID().GetCounter()).Emit();
    }
    return true;
}

bool BotQuestMgr::TakeClickCastLoot(Player* bot, State& state, BotGuideStep const& step)
{
    if (state.ClickCastStep != state.Step || bot->IsNonMeleeSpellCast(false) || !step.QuestId
        || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        return false;
    GameObject* chest = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
    if (!chest || chest->GetGoType() != GAMEOBJECT_TYPE_CHEST || !GetLockKeySpell(chest))
        return false;

    // A chest the key spell opened shows its loot to the caster, as a client's loot window does: the view is taken
    // the way the client's autoloot takes it, at once (in a fight too), then released.
    if (bot->GetLootGUID() == chest->GetGUID())
    {
        // Carried out of reach before the view was taken (a fight moved the bot): the click walks back and opens it again.
        if (!bot->GetGameObjectIfCanInteractWith(chest->GetGUID()))
        {
            state.ClickCastStep = UINT32_MAX;
            return false;
        }
        uint32 questItem = 0;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            for (QuestObjective const& objective : quest->Objectives)
                if (objective.Type == QUEST_OBJECTIVE_ITEM && IsItemSourceGameObject(uint32(objective.ObjectID), chest->GetEntry()))
                    questItem = uint32(objective.ObjectID);
        std::string outcome;
        bool const took = sBotLootMgr->OpenGameObject(bot, chest, outcome);
        BotEvent("Items", "loot", took ? "looted" : "empty").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
            .Str("from", "gameobject").UInt("entry", chest->GetEntry()).UInt("guid", chest->GetGUID().GetCounter())
            .Str("name", chest->GetName()).UInt("quest", step.QuestId).UInt("item", questItem).Str("via", "lock_key")
            .Int("total_to", GetQuestObjectiveTotal(bot, step.QuestId)).Str("outcome", outcome).Emit();
        if (!took)
        {
            if (state.EmptiedChestStep != state.Step)
            {
                state.EmptiedChestStep = state.Step;
                state.EmptiedChests.clear();
                state.SkipReportedChests.clear();
            }
            if (std::ranges::find(state.EmptiedChests, chest->GetGUID()) == state.EmptiedChests.end())
                state.EmptiedChests.push_back(chest->GetGUID());
        }
        state.ClickCastStep = UINT32_MAX;
        state.GameObjectTarget.Clear();
        return true;
    }

    // The cast ended and the chest is still closed: a hit, a pull or a move interrupted it. The chest is clicked again
    // at once rather than after the credit wait.
    if (chest->getLootState() == GO_READY)
    {
        InteractEv("click", bot, state, chest->GetEntry(), chest->GetGUID(), step.QuestId, "cast_interrupted")
            .UInt("spell", GetLockKeySpell(chest)->Id).Bool("in_combat", bot->IsInCombat()).Emit();
        state.ClickCastStep = UINT32_MAX;
        return true;
    }
    return false;
}

void BotQuestMgr::WalkToObject(Player* bot, State& state, float x, float y, float z)
{
    // An object on another floor of the place (a street under its terrace) may have no way on foot.
    constexpr float OTHER_FLOOR_YD = 10.0f;
    if (std::fabs(z - bot->GetPositionZ()) > OTHER_FLOOR_YD && state.Route && state.Step < state.Route->Steps.size())
        ApproachPoint(bot, state, state.Route->Steps[state.Step], x, y, z);
    else
        WalkToTarget(bot, state, x, y, z);
}

bool BotQuestMgr::LootQuestGameObject(Player* bot, State& state, GameObject* go, uint32 questId, uint32 itemId)
{
    if (!bot || !go)
        return false;

    float const distance = bot->GetDistance(go);
    if (distance > BOT_GAMEOBJECT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(go->GetEntry()) + ") to loot item " + std::to_string(itemId)
            + " of quest " + std::to_string(questId), std::to_string(uint32(distance)) + " yd away");
        // The objects hunted before their item's creatures stand far apart.
        if (ObjectsOutyieldCreatures(itemId))
            RideToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        else
            WalkToObject(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // The core asks for a position inside the display box grown by the interaction distance, which a bot in range
    // by distance can still be outside: close in on this chest while the walk moves the bot or brings it nearer. A box
    // the walk cannot deliver it into is clicked from where the bot stands, and the refusal drops the chest.
    float const exact = bot->GetExactDist(go);
    if (!go->IsAtInteractDistance(bot) && exact > CONTACT_DISTANCE
        && (state.ChestCloseInTarget != go->GetGUID() || bot->isMoving() || exact < state.ChestCloseInDistance - 0.1f))
    {
        state.ChestCloseInTarget = go->GetGUID();
        state.ChestCloseInDistance = exact;
        MoveToArriving(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), CONTACT_DISTANCE);
        return true;
    }
    state.ChestCloseInTarget.Clear();

    if (bot->IsMounted())
        BotTravelMgr::Dismount(bot);

    // A chest another player just emptied is not ready until its restock: waited for in place, within the step's budget.
    if (go->GetGoType() == GAMEOBJECT_TYPE_CHEST && go->getLootState() == GO_NOT_READY)
    {
        BOT_QUEST_DIAG(bot, state, "waiting for gameobject '" + go->GetName() + "' (entry " + std::to_string(go->GetEntry()) + ") to restock", "");
        return true;
    }

    // In range: click it. The loot manager drives the core's own path
    // (GameObject::Use -> the loot view -> StoreLootItem), so the item objective
    // is credited exactly as it would be for a client that opened the chest.
    // A quest-bound item is never in the bags: its objective's counter is what the bot holds.
    auto const held = [bot, itemId] { return bot->GetItemCount(itemId, true) + bot->GetQuestBoundItemCount(itemId); };
    uint32 const countBefore = held();
    std::string why;
    bool const looted = sBotLootMgr->LootGameObject(bot, go, &why);
    // A gameobject whose use spell or use script hands the item over opens no loot view: the
    // bot holding more of the item is its success.
    bool const stored = !looted && held() > countBefore;
    if (looted || stored)
    {
        BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "gameobject")
            .UInt("entry", go->GetEntry()).UInt("guid", go->GetGUID().GetCounter()).Str("name", go->GetName())
            .UInt("quest", questId).UInt("item", itemId).Str("via", looted ? "loot_view" : "use_spell").Emit();
        if (stored)
        {
            // The used goober is not picked again for this step: the next item comes from another spawn.
            if (state.EmptiedChestStep != state.Step)
            {
                state.EmptiedChestStep = state.Step;
                state.EmptiedChests.clear();
                state.SkipReportedChests.clear();
            }
            if (std::ranges::find(state.EmptiedChests, go->GetGUID()) == state.EmptiedChests.end())
                state.EmptiedChests.push_back(go->GetGUID());
            state.GameObjectTarget.Clear();
        }
        return true;
    }

    // Nothing lootable here: the gameobject was already emptied, has no loot for
    // this bot, or its loot table does not hand the item out. Drop it so the next
    // tick searches for another spawn, and let the caller carry on with the step
    // (the objective stays as it was).
    BotEvent("Items", "loot", "empty").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("entry", go->GetEntry())
        .UInt("guid", go->GetGUID().GetCounter()).UInt("item", itemId).Str("why", why).Emit();
    // Remembered for the step: the item hunt does not pick this chest again.
    if (state.EmptiedChestStep != state.Step)
    {
        state.EmptiedChestStep = state.Step;
        state.EmptiedChests.clear();
        state.SkipReportedChests.clear();
    }
    if (std::ranges::find(state.EmptiedChests, go->GetGUID()) == state.EmptiedChests.end())
        state.EmptiedChests.push_back(go->GetGUID());
    state.GameObjectTarget.Clear();
    return false;
}

bool BotQuestMgr::CreditGameObjectObjective(Player* bot, State& state, uint32 questId, uint32 goEntryHint, int32 gossipOptionId, std::string_view gossipOptionText)
{
    if (!bot || !questId)
        return false;

    // The object to use: the one a `click` step names (the guide's own choice), or
    // the incomplete GAMEOBJECT objective's own `ObjectID`. A hint whose quest has
    // no GAMEOBJECT objective left is not this path's business - its objective is
    // the spawn-less MONSTER kind the object's *use* delivers - so it returns before
    // using anything (`CreditGameObjectDeliveredObjective` takes it from there).
    uint32 goEntry = goEntryHint;
    uint32 objectiveEntry = 0;
    bool const hasObjective = FindIncompleteGameObjectObjective(bot, questId, objectiveEntry);
    if (!goEntry)
    {
        if (!hasObjective)
            return false;
        goEntry = objectiveEntry;
    }
    else if (!hasObjective)
        return false;

    // The core already refused to credit this objective for this step: repeating
    // the interaction would not change that (see State::ObjectiveCreditStalled).
    if (state.ObjectiveCreditStalled)
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    GameObject* go = nullptr;
    if (!state.GameObjectTarget.IsEmpty())
    {
        go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (go && go->GetEntry() != goEntry)
            go = nullptr;
    }

    // An Allow Multi-Interact goober is used once per player (GameObject::Use leaves it active for that user
    // alone): the next use is the nearest spawn this bot has not used for the quest. With none in reach the step
    // holds rather than re-using a spent one.
    ResetUsedGoobers(state, questId);
    if (go && IsSpentGoober(bot, state, go))
        go = nullptr;

    if (!go)
    {
        bool anySpent = false;
        auto const pickNearest = [&](uint32 entry)
        {
            std::list<GameObject*> candidates;
            bot->GetGameObjectListWithEntryInGrid(candidates, entry, BOT_GAMEOBJECT_SEARCH_RANGE);
            for (GameObject* candidate : candidates)
            {
                if (!candidate->isSpawned() || !bot->InSamePhase(candidate))
                    continue;
                if (IsSpentGoober(bot, state, candidate))
                {
                    anySpent = true;
                    continue;
                }
                if (!go || bot->GetDistance(candidate) < bot->GetDistance(go))
                    go = candidate;
            }
        };
        pickNearest(goEntry);
        // A progress bar fills from any of its parts: with every object of one part spent for this bot, the next open
        // GAMEOBJECT part's object is used.
        if (!go && anySpent && !goEntryHint)
            for (QuestObjective const& part : quest->GetObjectives())
            {
                if (part.Type != QUEST_OBJECTIVE_GAMEOBJECT || !(part.Flags & QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR)
                    || part.ObjectID <= 0 || uint32(part.ObjectID) == goEntry || bot->GetQuestObjectiveData(part) >= part.Amount)
                    continue;
                pickNearest(uint32(part.ObjectID));
                if (go)
                {
                    goEntry = go->GetEntry();
                    break;
                }
            }
        if (!go && anySpent)
        {
            BOT_QUEST_DIAG(bot, state, "every gameobject " + std::to_string(goEntry) + " within "
                + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd is spent for this bot (quest "
                + std::to_string(questId) + "), waiting for a respawn");
            return true;
        }
    }

    if (!go)
    {
        // Every spawn of the objective's gameobject is in a phase the bot does not
        // hold: the ledger names it. Nothing to walk to from here: the guide's own
        // point is where Zygor says the objective is, so the step's hint handling takes over.
        if (std::string const phased = DescribePhasedAway(bot, "gameobject", goEntry); !phased.empty())
            RecordProblem(bot, state, questId, PROBLEM_TARGET_PHASED, phased);

        BOT_QUEST_DIAG(bot, state, "no gameobject " + std::to_string(goEntry) + " within "
            + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd for quest "
            + std::to_string(questId) + ", walking to the guide point");
        return false;
    }

    state.GameObjectTarget = go->GetGUID();

    // In reach by the core's own rule for a click too (the object's display box expanded by its interaction distance):
    // an object floating above the bot (a beacon over a lava pool) is used from under it.
    if (bot->GetDistance(go) > BOT_GAMEOBJECT_RANGE && !go->IsWithinDistInMap(bot))
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(goEntry) + ") for quest " + std::to_string(questId),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToObject(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // In range. The faithful path first: a goober credits its own GAMEOBJECT
    // objective inside GameObject::Use (that is what a client's click triggers),
    // and a scripted gameobject gets to credit the objective itself. Only when
    // the objective is still pending afterwards is it credited directly, with the
    // same core helper - the precedent of the AREATRIGGER handler .
    // "Scripted" is `GameObjectIsScripted` (a `SmartGameObjectAI` *or* a
    // `ScriptId`), not `ScriptId` alone: a gameobject credited by a
    // `smart_scripts` row (the Kurzen Cage) has no ScriptId and
    // would otherwise be used without its script ever running.
    bool const faithful = GameObjectIsScripted(go)
        || go->GetGoType() == GAMEOBJECT_TYPE_GOOBER
        || go->GetGoType() == GAMEOBJECT_TYPE_QUESTGIVER;

    // The object's spell may have a cast time, which a step or a landing would interrupt: it is used from a standstill on
    // the ground. An object out of reach from the ground under the bot is used in the air.
    if (faithful && BotTravelMgr::InAir(bot))
    {
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(),
            bot->GetPositionZ() + 0.5f, true, 200.0f);
        if (ground > INVALID_HEIGHT && std::fabs(go->GetPositionZ() - ground) <= BOT_GAMEOBJECT_RANGE && HoldForLanding(bot, state))
            return true;
    }
    if (faithful && bot->isMoving())
    {
        bot->StopMoving();
        return true;
    }
    // An aura that disables casting (a whirl of blades) makes the object's spell fail, and the object is used up.
    if (faithful && bot->HasAuraType(SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES))
        return true;

    int32 const before = GetQuestObjectiveTotal(bot, questId);

    if (faithful)
    {
        InteractEv("use", bot, state, goEntry, go->GetGUID(), questId, "used").Str("kind", "gameobject").UInt("gameobject", goEntry)
            .Str("name", go->GetName()).Emit();
        go->Use(bot);
        state.GameObjectUseMs = getMSTime();
        BotReportGameObjectUse(bot, go);
        SelectGameObjectGossipOption(bot, go, gossipOptionId, questId, gossipOptionText);
    }

    // Re-read the progress: Use() may have credited the objective (the goober
    // path) or run a script that did.
    if (GetQuestObjectiveTotal(bot, questId) == before)
    {
        // The direct credit is scoped to the object that was clicked: a `click`
        // step whose quest has no incomplete GAMEOBJECT objective naming *this*
        // object has nothing here to credit directly, and the caller's own path
        // (`CreditGameObjectDeliveredObjective`, reached from DoClick) does it.
        bool const creditsThisEntry = !goEntryHint || objectiveEntry == goEntryHint;
        if (creditsThisEntry)
        {
            InteractEv("use", bot, state, goEntry, go->GetGUID(), questId, "credited").Str("kind", "gameobject_objective")
                .UInt("gameobject", goEntry).Bool("use_did_not_credit", faithful).Emit();
            bot->KillCreditGO(goEntry, go->GetGUID());
        }
        else
        {
            BOT_QUEST_DIAG(bot, state, "gameobject " + std::to_string(goEntry) + " is not the entry of quest "
                + std::to_string(questId) + "'s unfinished GAMEOBJECT objective (" + std::to_string(objectiveEntry)
                + "); nothing credited by this click");
            return false;
        }

        // Still nothing: the core refuses the credit (the objective is sequenced
        // behind an incomplete one, or not completable yet). The bot has done
        // everything this step can do, so stop re-using the gameobject every tick
        // and let the step finish - the turn-in of a quest still blocked by the
        // objective rewinds to it as usual.
        if (GetQuestObjectiveTotal(bot, questId) == before)
        {
            state.ObjectiveCreditStalled = true;
            InteractEv("use", bot, state, goEntry, go->GetGUID(), questId, "gave_up").Str("kind", "gameobject_objective")
                .Str("reason", "objective_not_credited").UInt("gameobject", goEntry).Emit();
            BOT_QUEST_DIAG(bot, state, "gameobject " + std::to_string(goEntry) + " credited nothing for quest "
                + std::to_string(questId) + " (objective sequenced or not completable)");
            return false;
        }
    }

    if (faithful)
        MarkGooberUsed(state, go);

    return true;
}

void BotQuestMgr::ResetUsedGoobers(State& state, uint32 questId)
{
    if (state.UsedGooberQuest == questId)
        return;
    state.UsedGooberQuest = questId;
    state.UsedGoobers.clear();
    state.UsedGooberSpots.clear();
    state.NextGooberSpawnStep = UINT32_MAX;
}

namespace
{
    constexpr float GOOBER_SPOT_MATCH_YD = 2.0f;

    bool IsMultiInteractGoober(GameObjectTemplate const* info)
    {
        return info && info->type == GAMEOBJECT_TYPE_GOOBER && info->goober.AllowMultiInteract;
    }

    /// Whether \a at is the place of a spawn of \a entry among \a spots.
    bool IsUsedGooberSpot(std::vector<std::pair<uint32, Position>> const& spots, uint32 entry, Position const& at)
    {
        return std::ranges::any_of(spots, [&](std::pair<uint32, Position> const& spot)
            { return spot.first == entry && at.GetExactDist(spot.second) <= GOOBER_SPOT_MATCH_YD; });
    }
}

bool BotQuestMgr::IsSpentGoober(Player const* bot, State const& state, GameObject const* go)
{
    return IsMultiInteractGoober(go->GetGOInfo())
        && (go->GetGoStateFor(bot->GetGUID()) != GO_STATE_READY
            || std::ranges::find(state.UsedGoobers, go->GetGUID()) != state.UsedGoobers.end()
            || IsUsedGooberSpot(state.UsedGooberSpots, go->GetEntry(), go->GetPosition()));
}

void BotQuestMgr::MarkGooberUsed(State& state, GameObject const* go)
{
    if (!IsMultiInteractGoober(go->GetGOInfo()))
        return;
    state.UsedGoobers.push_back(go->GetGUID());
    state.UsedGooberSpots.emplace_back(go->GetEntry(), go->GetPosition());
}

bool BotQuestMgr::FindUnusedGooberSpawn(Player const* bot, State const& state, uint32 entry, Position& spawn)
{
    constexpr float GOOBER_SPAWN_WALK_YD = 500.0f;
    float best = GOOBER_SPAWN_WALK_YD;
    bool found = false;
    for (BotWorldIndex::SpawnPos const& each : BotWorldIndex::GameObjectSpawns(entry))
    {
        if (each.Map != bot->GetMapId())
            continue;
        Position const at(each.X, each.Y, each.Z);
        float const dist = bot->GetExactDist(at);
        if (dist > best || IsUsedGooberSpot(state.UsedGooberSpots, entry, at))
            continue;
        best = dist;
        spawn = at;
        found = true;
    }
    return found;
}

bool BotQuestMgr::HuntsUnusedGooberSpawns(Player const* bot, State const& state, BotGuideStep const& step)
{
    Position spawn;
    return step.Action == BotGuideAction::Click && step.GameObjectId && step.QuestId
        && state.UsedGooberQuest == step.QuestId && !state.UsedGoobers.empty()
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
        && IsMultiInteractGoober(sObjectMgr->GetGameObjectTemplate(step.GameObjectId))
        && FindUnusedGooberSpawn(bot, state, step.GameObjectId, spawn);
}

bool BotQuestMgr::HasUnspentGooberAt(Player* bot, State const& state, uint32 entry, Position const& spawn)
{
    std::list<GameObject*> candidates;
    bot->GetGameObjectListWithEntryInGrid(candidates, entry, BOT_GAMEOBJECT_SEARCH_RANGE);
    return std::ranges::any_of(candidates, [&](GameObject* candidate)
    {
        return candidate->GetExactDist(spawn) <= GOOBER_SPOT_MATCH_YD && candidate->isSpawned() && bot->InSamePhase(candidate)
            && !candidate->IsInvisibleDueToDespawn(bot) && !IsSpentGoober(bot, state, candidate);
    });
}

bool BotQuestMgr::WalkToUnusedGooberSpawn(Player* bot, State& state, uint32 questId, uint32 entry)
{
    // A spawn walked up to with nothing usable there (another phase, not spawned) is visited.
    constexpr float GOOBER_SPAWN_VISIT_YD = 10.0f;

    if (state.UsedGooberSpots.empty())
        return false;

    bool walking = state.NextGooberSpawnStep == state.Step
        && !IsUsedGooberSpot(state.UsedGooberSpots, entry, state.NextGooberSpawn);
    if (walking && bot->GetExactDist(state.NextGooberSpawn) <= GOOBER_SPAWN_VISIT_YD
        && !HasUnspentGooberAt(bot, state, entry, state.NextGooberSpawn))
    {
        state.UsedGooberSpots.emplace_back(entry, state.NextGooberSpawn);
        walking = false;
    }
    if (!walking)
    {
        Position spawn;
        if (!FindUnusedGooberSpawn(bot, state, entry, spawn))
            return false;
        // A group of bound rows changes the step while the walk stays the same one.
        if (state.NextGooberSpawnStep == UINT32_MAX || spawn.GetExactDist(state.NextGooberSpawn) > GOOBER_SPOT_MATCH_YD)
            InteractEv("click", bot, state, entry, ObjectGuid::Empty, questId, "next_unused_spawn")
                .Real("x", spawn.GetPositionX()).Real("y", spawn.GetPositionY()).Real("z", spawn.GetPositionZ())
                .UInt("used", uint32(state.UsedGoobers.size())).Emit();
        state.NextGooberSpawn = spawn;
        state.NextGooberSpawnStep = state.Step;
    }

    WalkToTarget(bot, state, state.NextGooberSpawn.GetPositionX(), state.NextGooberSpawn.GetPositionY(),
        state.NextGooberSpawn.GetPositionZ());
    return true;
}

bool BotQuestMgr::ChestSourcesShortItemObjective(Player* bot, uint32 questId, uint32 goEntry)
{
    GameObjectTemplate const* info = goEntry ? sObjectMgr->GetGameObjectTemplate(goEntry) : nullptr;
    if (!bot || !info || info->type != GAMEOBJECT_TYPE_CHEST || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;
    for (QuestObjective const& objective : quest->Objectives)
        if (objective.Type == QUEST_OBJECTIVE_ITEM && IsItemSourceGameObject(uint32(objective.ObjectID), goEntry)
            && bot->GetQuestObjectiveData(objective) < objective.Amount)
            return true;
    return false;
}

namespace BotQuestDetail
{
    bool GameObjectScriptCredits(uint32 creditEntry)
    {
        auto const sources = GetSaiCreditIndex().find(creditEntry);
        return sources != GetSaiCreditIndex().end() && std::ranges::any_of(sources->second,
            [](SaiCreditSource const& source) { return source.first == SMART_SCRIPT_TYPE_GAMEOBJECT; });
    }

    std::vector<uint32> CaptiveObjects(Player* bot, BotGuideStep const& step)
    {
        std::vector<uint32> objects;
        if (!step.QuestId || step.ObjectiveIndex < 1 || step.GameObjectId || step.ItemId
            || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
            return objects;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        if (!own || own->Type != QUEST_OBJECTIVE_MONSTER || own->ObjectID <= 0 || IsGuideQuestObjectiveDone(bot, step.QuestId, *own)
            || !GameObjectScriptCredits(uint32(own->ObjectID)))
            return objects;
        CreatureTemplate const* const captive = sObjectMgr->GetCreatureTemplate(uint32(own->ObjectID));
        if (!captive || captive->npcflag || !IsFriendlyCreditStandIn(bot, captive->Entry))
            return objects;
        for (auto const& [type, entry] : GetSaiCreditIndex().at(captive->Entry))
            if (type == SMART_SCRIPT_TYPE_GAMEOBJECT && entry > 0 && GetPhasedSpawnInfo("gameobject", uint32(entry)).Spawns)
                objects.push_back(uint32(entry));
        return objects;
    }

    std::vector<uint32> ScriptCountedOptionalCredits(Player* bot, BotGuideStep const& step)
    {
        std::vector<uint32> optional;
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* const own = quest ? GetGuideQuestObjective(quest, step.ObjectiveIndex) : nullptr;
        if (!own || own->Type != QUEST_OBJECTIVE_MONSTER || own->ObjectID <= 0
            || bot->GetQuestObjectiveData(*own) >= own->Amount || SpawnedGameObjectSpellCredits(uint32(own->ObjectID)))
            return optional;
        auto const& index = GetSaiCreditIndex();
        auto const sources = index.find(uint32(own->ObjectID));
        if (sources == index.end() || std::ranges::find(sources->second,
                SaiCreditSource(SMART_SCRIPT_TYPE_QUEST, int32(step.QuestId))) == sources->second.end())
            return optional;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                && (objective.Flags & (QUEST_OBJECTIVE_FLAG_OPTIONAL | QUEST_OBJECTIVE_FLAG_HIDDEN))
                && bot->GetQuestObjectiveData(objective) < objective.Amount
                && bot->IsQuestObjectiveCompletable(step.QuestId, objective.ID)
                && SpawnedGameObjectSpellCredits(uint32(objective.ObjectID)))
                optional.push_back(uint32(objective.ObjectID));
        return optional;
    }
}

bool BotQuestMgr::UseOpenCounterObject(Player* bot, State& state, BotGuideStep const& step, uint32 questId, QuestObjective const& own)
{
    GameObjectData const* const open = OpenCounterObjectSpawn(bot, sObjectMgr->GetQuestTemplate(questId), own);
    if (!open)
        return false;
    if (bot->GetExactDist2d(open->spawnPoint) > BOT_OBJECTIVE_OBJECT_RANGE)
    {
        WalkToTarget(bot, state, open->spawnPoint.GetPositionX(), open->spawnPoint.GetPositionY(), open->spawnPoint.GetPositionZ());
        return true;
    }
    return CreditGameObjectObjective(bot, state, questId, open->id, step.GossipOptionId, step.GossipOptionText);
}

bool BotQuestMgr::CreditGameObjectDeliveredObjective(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.ObjectiveCreditStalled)
        return false;

    // Only for a MONSTER objective no creature can be killed for: the world spawns
    // none of the objective's entry, so the interaction is the only thing that can
    // deliver it (see GetSpawnlessMonsterObjectives). A spawned objective creature
    // is the kill path's business, not this one's.
    std::vector<uint32> spawnless = GetSpawnlessMonsterObjectives(bot, step.QuestId);

    // A row that names its open MONSTER objective and no object, whose credit entry has a spawn (a proxy creature
    // that cannot be killed for it) while a spawned object's use spell gives that credit: the object at the row's
    // point is the interaction, found by its spell only (no on-point or scripted-object guess).
    // A kill or use row's object is found the same way whether or not its credit entry has a spawn: another scripted
    // object near its point is not the row's.
    bool ownSpellCreditOnly = false;
    if (step.ObjectiveIndex >= 1 && !step.GameObjectId)
    {
        QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
        if (own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0
            && bot->GetQuestObjectiveData(*own) < own->Amount
            && (step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob || step.Action == BotGuideAction::Use
                || CreatureEntryIsSpawned(uint32(own->ObjectID)))
            && SpawnedGameObjectSpellCredits(uint32(own->ObjectID)))
        {
            spawnless = { uint32(own->ObjectID) };
            ownSpellCreditOnly = true;
        }
    }

    // An objective or kill row whose open MONSTER objective the quest's own script credits, and no spawned object's
    // spell, is filled through the quest's open optional or hidden objectives: the objects at the row's point that credit one of
    // those by their spell are what the script counts.
    if (!ownSpellCreditOnly && step.ObjectiveIndex >= 1 && !step.GameObjectId
        && (step.Action == BotGuideAction::Objective || step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob))
    {
        std::vector<uint32> optional = ScriptCountedOptionalCredits(bot, step);
        if (!optional.empty())
        {
            spawnless = std::move(optional);
            ownSpellCreditOnly = true;
        }
    }

    if (spawnless.empty())
        return false;

    // A row that names its objective (`|q q/n`) serves that objective only: another open spawnless objective of
    // the quest is a later row's (78464's "Speak to Brann outside the delve", a gossip credit), and an object -
    // the step's named one or one near its point - is not what delivers it; a named chest of an ITEM objective
    // is the loot path's.
    if (step.ObjectiveIndex >= 1 && !ownSpellCreditOnly)
    {
        QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
        if (!own || own->Type != QUEST_OBJECTIVE_MONSTER
            || std::find(spawnless.begin(), spawnless.end(), uint32(own->ObjectID)) == spawnless.end())
            return false;
    }

    GameObject* go = nullptr;
    bool spellCredit = false;      // the object's own spell names the objective's credit
    if (step.GameObjectId)
    {
        // A compiled `click` step names the object: no proximity
        // guess and no "must be scripted" filter - the object is the guide's own,
        // and the fallback below credits by *entry* when its use does nothing, which
        // is what a `SMART_ACTION_CALL_KILLEDMONSTER` row does for the 14 scripted
        // ones of the class. DoClick has already walked the bot to it, so all this
        // path needs is the instance it found.
        if (!state.GameObjectTarget.IsEmpty())
            go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (!go || go->GetEntry() != step.GameObjectId)
            return false;

        // A chest that sources a short ITEM objective of the quest is looted by the click path, which then gives the
        // stand-in credit; a bare use here would credit the objective without the chest's item ever being taken.
        if (ChestSourcesShortItemObjective(bot, step.QuestId, go->GetEntry()))
            return false;

        // The object's own spell credits only objectives the bot already holds full (the Tower Fragment
        // 414919's 211995 / 212457, delivered when the previous `objective` row used it from its point): the click
        // is done, and the quest's other objectives are the next rows'. A use now would credit nothing and stall the row -
        // a bound row's `|count` too, which this object can no longer raise.
        {
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            {
                GameObjectTemplate const* info = go->GetGOInfo();
                uint32 const spellId = info->type == GAMEOBJECT_TYPE_GOOBER ? info->goober.spell
                    : info->type == GAMEOBJECT_TYPE_SPELLCASTER ? info->spellCaster.spell : 0;
                uint32 served = 0;
                bool allFull = true;
                // Kill credit counts from the object's spell and from the spells it force-casts or triggers, one level deep.
                auto countCredits = [&](SpellInfo const* from, auto&& self, bool follow) -> void
                {
                    for (SpellEffectInfo const& effect : from->GetEffects())
                    {
                        if (follow && (effect.IsEffect(SPELL_EFFECT_FORCE_CAST) || effect.IsEffect(SPELL_EFFECT_FORCE_CAST_2)
                            || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) || effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL_2)))
                        {
                            if (SpellInfo const* inner = effect.TriggerSpell ? sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE) : nullptr)
                                self(inner, self, false);
                            continue;
                        }
                        if (!effect.IsEffect(SPELL_EFFECT_KILL_CREDIT) && !effect.IsEffect(SPELL_EFFECT_KILL_CREDIT2))
                            continue;
                        for (QuestObjective const& objective : quest->GetObjectives())
                            if (objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID == effect.MiscValue)
                            {
                                ++served;
                                if (bot->GetQuestObjectiveData(objective) < objective.Amount)
                                    allFull = false;
                            }
                    }
                };
                if (SpellInfo const* spellInfo = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr)
                    countCredits(spellInfo, countCredits, true);
                if (served && allFull)
                {
                    // A bound row alone in its group: no other row of the group can raise its `|count` either.
                    bool loneBound = false;
                    if (step.Bound && state.Route && state.Step < state.Route->Steps.size())
                    {
                        auto groupRow = [&](uint32 i) { return i < state.Route->Steps.size() && state.Route->Steps[i].Bound
                            && state.Route->Steps[i].Order == step.Order; };
                        loneBound = !(state.Step > 0 && groupRow(state.Step - 1)) && !groupRow(state.Step + 1);
                    }
                    if (step.Bound && !loneBound)
                        return false;
                    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "already_credited")
                        .Str("kind", "gameobject_spell_credit").UInt("gameobject", go->GetEntry()).UInt("spell", spellId)
                        .Bool("bound", step.Bound).Emit();
                    if (step.Bound)
                        AdvancePastBoundGroup(bot, state);
                    else
                        Advance(bot, state);
                    return true;
                }
            }
        }
    }
    else
    {
        // The object belongs to the step's own guide point - that is the whole match
        // (Zygor's `click Kurzen Cage` line carries the step's own coordinate) - so wait
        // for the step's own walk to get there first. That is what keeps the search
        // below from matching a scripted gameobject on the other side of the map.
        if (!step.HasCoordinate())
            return false;

        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            return false;

        // An objective credited by a spawned object's own spell is that object's: the bot walks to and uses
        // it, not the guide's point (67700's point is the pier end over the water, 30 yd from the docks portal, and
        // the walk from there was refused), so the 3 yd point gate does not apply. The search only runs once the bot
        // is near enough for its grid search to reach an object within BOT_OBJECTIVE_OBJECT_RANGE of the point:
        // farther out none can match, and the grid scan is not paid on every tick of the walk.
        if (bot->GetExactDist2d(x, y) <= BOT_GAMEOBJECT_SEARCH_RANGE + BOT_OBJECTIVE_OBJECT_RANGE)
        {
            // An Allow Multi-Interact goober is used once per player, as on a `click` step (State::UsedGoobers).
            ResetUsedGoobers(state, step.QuestId);
            go = FindSpellCreditGameObject(bot, spawnless, x, y, BOT_OBJECTIVE_OBJECT_RANGE, state.UsedGoobers);
            // Every object in reach is used and the objective is still open (fewer objects than credits, or the quest
            // taken again): a new round over the same objects.
            if (!go && !state.UsedGoobers.empty())
            {
                state.UsedGoobers.clear();
                state.UsedGooberSpots.clear();
                go = FindSpellCreditGameObject(bot, spawnless, x, y, BOT_OBJECTIVE_OBJECT_RANGE, state.UsedGoobers);
            }
        }
        // Nothing left at the row's point: the object at another point of the row.
        if (!go && ownSpellCreditOnly)
            if (GameObjectData const* spawn = SpellCreditSpawnAtRowPoints(bot, step.StepId, spawnless.front()))
            {
                x = spawn->spawnPoint.GetPositionX();
                y = spawn->spawnPoint.GetPositionY();
                z = spawn->spawnPoint.GetPositionZ();
                go = FindSpellCreditGameObject(bot, spawnless, x, y, 1.0f, state.UsedGoobers);
                if (!go && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                {
                    WalkToTarget(bot, state, x, y, z);
                    return true;
                }
            }
        // The guide's point is the way in (a cave's mouth) and the object lies deeper, beyond the point's own radius: it is
        // looked for from anywhere near the point, for a fight on the way moves the bot off the point.
        if (!go && ownSpellCreditOnly && bot->GetExactDist2d(x, y) <= BOT_GAMEOBJECT_SEARCH_RANGE)
            go = FindSpellCreditGameObject(bot, spawnless, x, y, BOT_GAMEOBJECT_SEARCH_RANGE, state.UsedGoobers);
        spellCredit = go != nullptr;
        if (ownSpellCreditOnly && !go)
            return false;
        // A scripted object standing on the step's own point is the one the guide names, ahead of a
        // spell-credit object elsewhere in the radius (the Hastily-Prepared Antidote 414957 on Zygor's point, the
        // Tower Fragment 414919 50 yd off: using the fragment here spent the next `click` row's own object).
        constexpr float OBJECT_ON_POINT_YD = 5.0f;
        bool guessedOnPoint = false;
        if (go && !ownSpellCreditOnly && go->GetExactDist2d(x, y) > OBJECT_ON_POINT_YD
            && bot->GetExactDist2d(x, y) <= BOT_GAMEOBJECT_SEARCH_RANGE - OBJECT_ON_POINT_YD)
            if (GameObject* onPoint = FindObjectiveGameObject(bot, x, y, z, OBJECT_ON_POINT_YD))
            {
                go = onPoint;
                spellCredit = false;
                guessedOnPoint = true;
            }
        // A kill row's object is the one whose script credits the row's objective, wherever around the point it stands.
        if (!go && (step.Action == BotGuideAction::Kill || step.Action == BotGuideAction::Mob))
            go = FindScriptCreditGameObject(bot, spawnless, x, y, BOT_OBJECTIVE_OBJECT_RANGE);
        if (!go && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            return false;

        // Only its place speaks for an object that neither a spell nor a script proves: one the quest counts by itself is that
        // objective's, not what gives a creature credit.
        bool const proven = go && !guessedOnPoint;
        if (!go)
            go = FindObjectiveGameObject(bot, x, y, z, BOT_OBJECTIVE_OBJECT_RANGE);
        if (Quest const* const quest = go && !proven ? sObjectMgr->GetQuestTemplate(step.QuestId) : nullptr;
            quest && std::ranges::any_of(quest->GetObjectives(), [go](QuestObjective const& objective)
                { return objective.Type == QUEST_OBJECTIVE_GAMEOBJECT && uint32(objective.ObjectID) == go->GetEntry(); }))
            return false;
        if (!go)
        {
            BOT_QUEST_DIAG(bot, state, "no scripted gameobject within "
                + std::to_string(uint32(BOT_OBJECTIVE_OBJECT_RANGE)) + " yd of the objective point for quest "
                + std::to_string(step.QuestId) + " (its MONSTER objective has no spawn, so the interaction the guide"
                  " names is missing from this data)");
            return false;
        }
    }

    // An object hidden from the player by its visibility conditions (a portal not yet opened) cannot be clicked: the
    // row waits for it, whichever way the object was matched.
    if (!sConditionMgr->IsObjectMeetingVisibilityByObjectIdConditions(go, bot))
        return false;

    // In range by the core's own rule for a click: WorldSession::HandleGameObjectUseOpcode
    // only calls Use() when Player::GetGameObjectIfCanInteractWith accepted, which is
    // GameObject::IsWithinDistInMap - the object's display box expanded by its type's
    // interaction distance (5 yd for a door). The box, not a fixed radius from the object's
    // origin, is what lets a large object like the cage be used from the room its origin sits
    // inside; a fixed sphere had the bot oscillate 5-7 yd short of it and never click.
    if (!go->IsWithinDistInMap(bot))
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(go->GetEntry()) + ") for quest " + std::to_string(step.QuestId)
            + (spellCredit ? " (its spell credits the objective)" : ""),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToObject(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }

    // The object's spell is still being cast, or its teleport is under way: the credit comes with it.
    if (spellCredit && (bot->IsBeingTeleported() || BotTravelMgr::WaitsOutCast(bot)))
        return true;

    if (spellCredit)
    {
        // The last use's credit is still on its way (the object's spell makes its user cast the credit spell, which
        // has a cast time): hold still until it lands or the wait runs out, as DoClick does.
        if (state.ClickCastStep == state.Step && state.ClickUseWaitStep == state.Step
            && GetQuestObjectiveTotal(bot, step.QuestId) == state.ClickCastBefore
            && getMSTimeDiff(state.ClickCastMs, getMSTime()) < BOT_CLICK_CREDIT_WAIT_MS)
            return true;

        // A cast the use starts is interrupted by movement: the walk that brought the bot into the object's
        // interaction range stops first, and the use goes out on the next tick from a standstill.
        if (bot->isMoving())
        {
            bot->StopMoving();
            return true;
        }
    }

    // A player-cast use spell with a cast time is refused while the user moves (SPELL_FAILED_MOVING): the walk that
    // brought the bot into range stops first, and the use goes out on the next tick from a standstill, as a player's would.
    // The same spell's effect aimed at the object by entry (TARGET_GAMEOBJECT_NEARBY_ENTRY)
    // finds it only within the spell's own range of the user (5 yd, the Interact range), which is shorter than the
    // object's interaction box the click is accepted from: the bot steps up to the object first, or the cast fails
    // with no target.
    if (GameObjectTemplate const* info = go->GetGOInfo(); info && info->type == GAMEOBJECT_TYPE_GOOBER
        && info->goober.spell && info->goober.playerCast)
        if (SpellInfo const* useSpell = sSpellMgr->GetSpellInfo(info->goober.spell, bot->GetMap()->GetDifficultyID()))
        {
            bool targetsNearbyObject = false;
            for (SpellEffectInfo const& effect : useSpell->GetEffects())
                if (effect.TargetA.GetTarget() == TARGET_GAMEOBJECT_NEARBY_ENTRY || effect.TargetB.GetTarget() == TARGET_GAMEOBJECT_NEARBY_ENTRY)
                    targetsNearbyObject = true;
            float const spellRange = useSpell->GetMaxRange(true, bot);
            if (targetsNearbyObject && spellRange > 1.0f && go->GetDistance(*bot) >= spellRange - 1.0f)
            {
                BOT_QUEST_DIAG(bot, state, "stepping up to gameobject '" + go->GetName() + "' (entry " + std::to_string(go->GetEntry())
                    + ") within its use spell " + std::to_string(useSpell->Id) + "'s range",
                    std::to_string(go->GetDistance(*bot)) + " yd away");
                WalkToObject(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
                return true;
            }
            if (bot->isMoving() && useSpell->CalcCastTime() > 0)
            {
                bot->StopMoving();
                return true;
            }
        }

    // A quest chest the player cannot activate (it no longer needs the chest's quest loot) is one a client cannot
    // click: using it anyway would run the chest's own credit again.
    if (!BotLootMgr::ChestOpenableBy(bot, go))
    {
        state.ObjectiveCreditStalled = true;
        InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "gave_up").Str("kind", "gameobject_objective")
            .Str("reason", "not_interactable").UInt("gameobject", go->GetEntry()).Emit();
        return false;
    }

    // The click row of an object behind a key spell casts that spell at it (DoClick): a plain use credits nothing.
    SpellInfo const* const keySpell = GetLockKeySpell(go);
    if (step.Action == BotGuideAction::Click && keySpell)
        return false;

    int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);

    // Another row whose open MONSTER objective the key spell itself credits: the client's click is that cast, which opens
    // the object. The credit wait above holds the bot still until it lands.
    if (spellCredit && keySpell)
    {
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        bool const credits = quest && std::ranges::any_of(quest->GetObjectives(), [&](QuestObjective const& objective)
        {
            return objective.Type == QUEST_OBJECTIVE_MONSTER && objective.ObjectID > 0
                && bot->GetQuestObjectiveData(objective) < objective.Amount && SpellCreditsEntry(keySpell->Id, uint32(objective.ObjectID));
        });
        if (credits)
        {
            if (bot->IsMounted())
            {
                sBotTravelMgr->Dismount(bot);
                return true;
            }
            SpellCastResult const result = bot->CastSpell(go, keySpell->Id, CastSpellExtraArgs());
            InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, result == SPELL_CAST_OK ? "cast_started" : "cast_refused")
                .Str("kind", "lock_key").UInt("spell", keySpell->Id).UInt("cast_result", uint32(result)).Int("total_from", before).Emit();
            if (result == SPELL_CAST_OK)
            {
                BotReportGameObjectUse(bot, go);
                state.ClickCastStep = state.Step;
                state.ClickUseWaitStep = state.Step;
                state.ClickCastMs = getMSTime();
                state.ClickCastBefore = before;
                return true;
            }
            // Refused: the plain use below, whose missing credit gives the object up.
        }
    }

    // The faithful path: the same `GameObject::Use` a client's click drives
    // (WorldSession::HandleGameObjectUseOpcode -> obj->Use(player)), so the object's
    // own script credits whatever the data grants it. For this shape that is a
    // SmartGameObjectAI's SMART_ACTION_CALL_KILLEDMONSTER, which credits by *entry*
    // and therefore needs no spawn.
    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "used").Str("kind", "spawnless_monster")
        .UInt("gameobject", go->GetEntry()).Str("name", go->GetName()).Real("dist", go->GetDistance(*bot)).Emit();
    // A chest found by its spell is looted as well as used: its on-use credit is given again on every use until the
    // bot holds the chest's own loot. A use spell that stores that item itself leaves nothing in the loot view: a
    // quest item objective rising is then what was taken.
    bool looted = false;
    uint32 storedItem = 0;
    if (spellCredit && go->GetGoType() == GAMEOBJECT_TYPE_CHEST)
    {
        std::vector<std::pair<QuestObjective const*, int32>> itemCounts;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            for (QuestObjective const& objective : quest->GetObjectives())
                if (objective.Type == QUEST_OBJECTIVE_ITEM)
                    itemCounts.emplace_back(&objective, bot->GetQuestObjectiveData(objective));
        std::string why;
        looted = sBotLootMgr->LootGameObject(bot, go, &why);
        if (!looted)
            for (auto const& [objective, count] : itemCounts)
                if (bot->GetQuestObjectiveData(*objective) > count)
                    storedItem = uint32(objective->ObjectID);
        if (!looted && !storedItem)
            BotEvent("Items", "loot", "empty").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                .UInt("entry", go->GetEntry()).UInt("guid", go->GetGUID().GetCounter()).Str("why", why).Emit();
    }
    else
    {
        go->Use(bot);
        BotReportGameObjectUse(bot, go);
    }
    auto const reportLoot = [&]
    {
        if (looted || storedItem)
            BotEvent("Items", "loot", "looted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("from", "gameobject")
                .UInt("entry", go->GetEntry()).UInt("guid", go->GetGUID().GetCounter()).Str("name", go->GetName())
                .UInt("quest", step.QuestId).UInt("item", storedItem).Str("via", looted ? "loot_view" : "use_spell").Emit();
    };
    // The use opened the object's gossip; the option the guide names is the interaction (Zygor's
    // `click Deactivated Waygate` + `Select _"<Gently tap the center of the waypoint.>"_ |gossip 122852`).
    SelectGameObjectGossipOption(bot, go, step.GossipOptionId, step.QuestId, step.GossipOptionText);

    // The use's own credit may land later than this tick: the object's spell, the scene it plays or a script's
    // delayed credit. A client's player waits for it; so does the step, once per step, before the by-entry
    // fallback below (DoClick holds while ClickCastStep is this step).
    if (GetQuestObjectiveTotal(bot, step.QuestId) == before && (step.GameObjectId || spellCredit) && state.ClickUseWaitStep != state.Step)
    {
        state.ClickUseWaitStep = state.Step;
        state.ClickCastStep = state.Step;
        state.ClickCastMs = getMSTime();
        state.ClickCastBefore = before;
        InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "holding").Str("kind", "click_credit_wait")
            .UInt("gameobject", go->GetEntry()).UInt("wait_ms", BOT_CLICK_CREDIT_WAIT_MS).Emit();
        reportLoot();
        return true;
    }

    // Nothing moved: the object's data credits nothing for this quest (there is no
    // script, or a script that does not grant it). A `click` step's object is the one
    // the guide names, so the interaction itself is the credit: `Player::KilledMonsterCredit`
    // is the tail of `SMART_ACTION_CALL_KILLEDMONSTER` (its rows end there) and
    // credits by *entry*, which is exactly what a spawn-less objective needs. The
    // object's own guid goes with it - it is the credited source, and an empty guid is
    // refused for a MONSTER objective of a `QUEST_FLAGS_EX_NO_CREDIT_FOR_PROXY` quest.
    // 523 of the class's 537 objects have no script at all, so this is the path that
    // delivers them.
    // A scripted object (SmartGameObjectAI, ScriptName, or a spellcaster) is not faked: its own conditions
    // (the user lacks the item, the quest is in progress) decide the credit, and a refusal stands.
    bool const scripted = GameObjectIsScripted(go);
    if (GetQuestObjectiveTotal(bot, step.QuestId) == before && step.GameObjectId && !scripted)
    {
        // A row that names one of them (`|q Q/N`) credits that one; another is a later row's.
        std::vector<uint32> entries = GetSpawnlessMonsterObjectives(bot, step.QuestId);
        QuestObjective const* const own = step.ObjectiveIndex >= 1
            ? GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex) : nullptr;
        if (own && own->Type == QUEST_OBJECTIVE_MONSTER && std::ranges::find(entries, uint32(own->ObjectID)) != entries.end())
            entries = { uint32(own->ObjectID) };
        for (uint32 const entry : entries)
        {
            InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "credited").Str("kind", "spawnless_objective")
                .UInt("gameobject", go->GetEntry()).UInt("objective_entry", entry).Emit();
            bot->KilledMonsterCredit(entry, go->GetGUID());
        }
    }

    // Still nothing: the objective is sequenced behind an incomplete one, the script
    // grants it under a condition the bot does not meet, or the credit is refused.
    // Do not use the object every tick - the step finishes, and a turn-in still
    // blocked by the objective rewinds and gives up as usual.
    if (GetQuestObjectiveTotal(bot, step.QuestId) == before)
    {
        state.ObjectiveCreditStalled = true;
        InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "gave_up").Str("kind", "gameobject_objective")
            .Str("reason", scripted ? "script_refused" : "objective_not_credited").UInt("gameobject", go->GetEntry()).Emit();
        BOT_QUEST_DIAG(bot, state, "gameobject " + std::to_string(go->GetEntry())
            + " credited nothing for quest " + std::to_string(step.QuestId)
            + " (its script does not grant the objective)");
        reportLoot();
        return false;
    }

    if (spellCredit)
        MarkGooberUsed(state, go);

    InteractEv("use", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "credited").Str("kind", "spawnless_objective")
        .UInt("gameobject", go->GetEntry()).UInt("total_from", before).UInt("total_to", GetQuestObjectiveTotal(bot, step.QuestId)).Emit();
    reportLoot();
    return true;
}

bool BotQuestMgr::RideTaxiClick(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.NpcId || !state.Route || state.Step >= state.Route->Steps.size())
        return false;
    // Only Zygor's `clicknpc` shape: a quest-less, gossip-less talk row. A talk row bound to a quest (a TALKTO credit) or
    // one whose order also accepts or turns in at the creature is an interaction with it, not a ride.
    if (step.QuestId || step.GossipOptionId || !step.GossipOptionText.empty())
        return false;
    {
        std::vector<BotGuideStep> const& rows = state.Route->Steps;
        auto interactsAtNpc = [&](BotGuideStep const& row)
        {
            return row.Action == BotGuideAction::Accept || row.Action == BotGuideAction::TurnIn;
        };
        for (uint32 i = state.Step; i > 0 && rows[i - 1].Order == step.Order; --i)
            if (interactsAtNpc(rows[i - 1]))
                return false;
        for (uint32 i = state.Step + 1; i < rows.size() && rows[i].Order == step.Order; ++i)
            if (interactsAtNpc(rows[i]))
                return false;
    }

    // The creature's spell click that sends a taxi, whatever conditions it carries (npc_spellclick_spells: 29501's 54575,
    // TaxiPath 1054 from Death's Breach up to Acherus; 29488's 54568, TaxiPath 1053 down).
    uint32 taxiSpell = 0;
    for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(step.NpcId))
        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info.spellId, DIFFICULTY_NONE); spell && spell->HasEffect(SPELL_EFFECT_SEND_TAXI))
        {
            taxiSpell = info.spellId;
            break;
        }
    if (!taxiSpell)
        return false;

    if (state.TaxiClickRoute != state.Route || state.TaxiClickStep != state.Step)
    {
        state.TaxiClickRoute = state.Route;
        state.TaxiClickStep = state.Step;
        state.TaxiClickTries = 0;
        state.TaxiClickMs = 0;
        state.TaxiClickFlown = false;
        state.TaxiHoldLogged = false;
    }

    // The flight this row started has landed (the step tick holds while the bot is on it, NoteTaxiFlight marks it).
    if (state.TaxiClickFlown && !bot->IsInFlight() && bot->m_taxi.empty())
    {
        InteractEv("click", bot, state, step.NpcId, ObjectGuid::Empty, state.CurrentQuest, "taxi_landed").UInt("spell", taxiSpell)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
        state.EvDoneWhy = "taxi_landed";
        Advance(bot, state);
        return true;
    }

    // The bot is already on the flight's destination side (on Acherus, away from the arrival row's point).
    {
        float toNode = 0.0f, toClick = 0.0f;
        if (TaxiClickDestinationSide(bot, *state.Route, state.Step, toNode, toClick))
        {
            InteractEv("click", bot, state, step.NpcId, ObjectGuid::Empty, state.CurrentQuest, "taxi_destination_side").UInt("spell", taxiSpell)
                .Real("to_node", toNode).Real("to_click", toClick).Emit();
            BOT_QUEST_DIAG(bot, state, "taxi click row: bot on the destination side", Trinity::StringFormat("to_node {:.1f} to_click {:.1f}", toNode, toClick));
            state.EvDoneWhy = "taxi_destination_side";
            Advance(bot, state);
            return true;
        }
    }

    // The bot already stands where the flight lands (the arrival row after it, `Fly Up to Archerus |goto ... < 10 |noway`):
    // a resumed or re-staged row does not fly again.
    for (uint32 i = state.Step + 1; i < state.Route->Steps.size() && state.Route->Steps[i].Order == step.Order; ++i)
        if (IsCompletableArrivalRow(state.Route->Steps[i]))
        {
            if (AtArrivalRowPoint(bot, state.Route->Steps[i]))
            {
                BOT_QUEST_DIAG(bot, state, "taxi click row: already on the arrival row's point", std::to_string(i));
                state.EvDoneWhy = "taxi_arrival_reached";
                Advance(bot, state);
                return true;
            }
            break;
        }

    constexpr uint32 TAXI_CLICK_MAX_TRIES = 3;
    constexpr uint32 TAXI_CLICK_RETRY_MS = 3000;
    if (state.TaxiClickTries >= TAXI_CLICK_MAX_TRIES)
    {
        BOT_QUEST_DIAG(bot, state, "taxi click row: no flight after " + std::to_string(TAXI_CLICK_MAX_TRIES) + " clicks on NPC "
            + std::to_string(step.NpcId));
        return false;
    }

    // The nearest one this bot can click (its npcflag set, the click's conditions met: 29501's "only for DKs").
    std::list<Creature*> all;
    bot->GetCreatureListWithEntryInGrid(all, step.NpcId, BOT_NPC_SEARCH_RANGE);
    Creature* npc = nullptr;
    SpellClickInfo const* click = nullptr;
    for (Creature* c : all)
    {
        if (!c->IsAlive() || !c->HasNpcFlag(UNIT_NPC_FLAG_SPELLCLICK) || !bot->InSamePhase(c) || bot->IsValidAttackTarget(c))
            continue;
        SpellClickInfo const* fits = nullptr;
        for (auto const& [entry, info] : sObjectMgr->GetSpellClickInfoMapBounds(c->GetEntry()))
            if (info.spellId == taxiSpell && info.IsFitToRequirements(bot, c)
                && sConditionMgr->IsObjectMeetingSpellClickConditions(c->GetEntry(), info.spellId, bot, c))
                fits = &info;
        if (fits && (!npc || bot->GetExactDist(c) < bot->GetExactDist(npc)))
        {
            npc = c;
            click = fits;
        }
    }
    if (!npc)
    {
        BOT_QUEST_DIAG(bot, state, "taxi click row: no " + std::to_string(step.NpcId) + " this bot can click in range");
        return false;
    }

    if (bot->GetDistance(npc) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to '" + npc->GetName() + "' (entry " + std::to_string(npc->GetEntry()) + ") to ride its taxi");
        WalkToTarget(bot, state, npc->GetPositionX(), npc->GetPositionY(), npc->GetPositionZ());
        return true;
    }

    uint32 const now = getMSTime();
    if (state.TaxiClickMs && getMSTimeDiff(state.TaxiClickMs, now) < TAXI_CLICK_RETRY_MS)
        return true;    // the click's flight starts on a later tick
    if (bot->IsNonMeleeSpellCast(false) || bot->GetVehicle() || bot->IsInCombat())
        return true;
    if (HoldForLanding(bot, state))
        return true;
    // The click's cast carries no trigger flags: a mounted bot is refused SPELL_FAILED_NOT_MOUNTED.
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);

    bot->StopMoving();
    state.HasMoveTarget = false;
    state.TaxiClickMs = now;
    ++state.TaxiClickTries;
    // The client's right-click: CMSG_SPELL_CLICK -> Unit::HandleSpellClick -> the SEND_TAXI effect's ActivateTaxiPathTo.
    bool const handled = npc->HandleSpellClick(bot, -1, click->spellId, TRIGGERED_NONE, click);
    // A handled click credits a talk-to objective naming the creature, as the core's loop does.
    if (handled)
        bot->TalkedToCreature(npc->GetEntry(), npc->GetGUID());
    if (npc->IsAIEnabled())
        npc->AI()->OnSpellClick(bot, handled);
    state.LastInteractNpcId = npc->GetEntry();
    InteractEv("click", bot, state, npc->GetEntry(), npc->GetGUID(), state.CurrentQuest, handled ? "clicked" : "refused")
        .Str("kind", "spell_click_taxi").UInt("spell", taxiSpell).UInt("try", state.TaxiClickTries)
        .Bool("in_flight", bot->IsInFlight()).Emit();
    if (bot->IsInFlight())
        state.TaxiClickFlown = true;
    return true;
}

GameObject* BotQuestMgr::PickClickObject(Player* bot, std::vector<uint32> const& entries, uint32 questId /*= 0*/,
    uint32 ownEntry /*= 0*/, State const* state /*= nullptr*/) const
{
    // An object whose own GAMEOBJECT objective of the step's quest the bot already filled is spent for this quest.
    Quest const* const quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    auto objectiveFilled = [bot, quest](GameObject* go)
    {
        if (!quest || bot->GetQuestStatus(quest->GetQuestId()) != QUEST_STATUS_INCOMPLETE)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_GAMEOBJECT && uint32(objective.ObjectID) == go->GetEntry())
                return bot->GetQuestObjectiveData(objective) >= objective.Amount;
        return false;
    };

    std::vector<GameObjectTemplate const*> templates;
    for (uint32 entry : entries)
        if (GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(entry))
            templates.push_back(info);
    if (templates.empty())
        return nullptr;

    std::list<GameObject*> candidates;
    FindGameObjectOptions options;
    if (std::all_of(templates.begin(), templates.end(), [&](GameObjectTemplate const* t) { return t->type == templates.front()->type; }))
        options.GameObjectType = GameobjectTypes(templates.front()->type);
    bot->GetGameObjectListWithOptionsInGrid(candidates, BOT_GAMEOBJECT_SEARCH_RANGE, options);

    // A use that leaves the object active until a reset: the button/door/goober state, or a lock key spell. The state
    // read is the one this bot sees: a multi-interact object keeps its use per player, and stays ready for the others.
    auto leftUsed = [bot, questId, state, &objectiveFilled](GameObject* go)
    {
        if (objectiveFilled(go))
            return true;
        // A multi-interact goober this bot used for the quest takes no second use, whatever state it shows.
        if (state && state->UsedGooberQuest == questId && IsSpentGoober(bot, *state, go))
            return true;
        if (go->GetGoStateFor(bot->GetGUID()) == GO_STATE_READY)
            return false;
        GameobjectTypes const type = go->GetGoType();
        return type == GAMEOBJECT_TYPE_BUTTON || type == GAMEOBJECT_TYPE_DOOR || type == GAMEOBJECT_TYPE_GOOBER
            || GetLockKeySpell(go);
    };

    // The entries named come first, as DoClick's own search: a same-named object stands in only for one left used.
    GameObject* nearestOwn = nullptr;
    GameObject* nearestNamed = nullptr;
    GameObject* nearestAlike = nullptr;
    GameObject* nearestReady = nullptr;
    for (GameObject* candidate : candidates)
    {
        bool const named = std::find(entries.begin(), entries.end(), candidate->GetEntry()) != entries.end();
        bool const alike = named || std::any_of(templates.begin(), templates.end(), [&](GameObjectTemplate const* t)
            { return t->type == candidate->GetGoType() && t->name == candidate->GetGOInfo()->name; });
        if (!alike || candidate->IsInvisibleDueToDespawn(bot))
            continue;
        float const dist = bot->GetDistance(candidate);
        if (ownEntry && candidate->GetEntry() == ownEntry && !leftUsed(candidate)
            && (!nearestOwn || dist < bot->GetDistance(nearestOwn)))
            nearestOwn = candidate;
        if (named && (!nearestNamed || dist < bot->GetDistance(nearestNamed)))
            nearestNamed = candidate;
        if (!nearestAlike || dist < bot->GetDistance(nearestAlike))
            nearestAlike = candidate;
        if (!leftUsed(candidate) && (!nearestReady || dist < bot->GetDistance(nearestReady)))
            nearestReady = candidate;
    }
    if (nearestOwn)
        return nearestOwn;
    if (nearestNamed && !leftUsed(nearestNamed))
        return nearestNamed;
    if (nearestReady)
        return nearestReady;
    return nearestNamed ? nearestNamed : nearestAlike;
}

bool BotQuestMgr::WalkOutOfHeldCreaturePull(Player* bot, State& state, BotGuideStep const& step)
{
    if (!bot || !step.QuestId || state.SpellClickGuid.IsEmpty() || !bot->IsAlive() || bot->IsInCombat())
        return false;
    Creature const* creature = ObjectAccessor::GetCreature(*bot, state.SpellClickGuid);
    if (!creature || !creature->IsAlive())
        return false;
    SpellInfo const* pull = nullptr;
    for (auto const& [entry, click] : sObjectMgr->GetSpellClickInfoMapBounds(creature->GetEntry()))
        if (Aura const* held = bot->GetAura(click.spellId, bot->GetGUID());
            held && creature->HasAura(click.spellId, bot->GetGUID()) && held->GetSpellInfo()->HasAura(SPELL_AURA_PERIODIC_DUMMY)
            && !held->GetSpellInfo()->HasAuraInterruptFlag(SpellAuraInterruptFlags::Moving))
            pull = held->GetSpellInfo();
    if (!pull)
        return false;
    if (bot->isMoving())
        return true;    // the pull ends with the credit or with the aura

    // The distance is the spell script's: a walk that ended short of it is followed by a longer one.
    constexpr float PULL_WALK_YD = 14.0f;
    float const fromYd = bot->GetExactDist2d(creature);
    float const angle = fromYd > 0.5f ? creature->GetAbsoluteAngle(bot) : bot->GetOrientation();
    float px = 0.0f;
    float py = 0.0f;
    float pz = 0.0f;
    creature->GetNearPoint(bot, px, py, pz, fromYd + PULL_WALK_YD, angle);
    InteractEv("click", bot, state, creature->GetEntry(), creature->GetGUID(), step.QuestId, "pull_walk")
        .UInt("spell", pull->Id).Real("yd", fromYd + PULL_WALK_YD).Real("from_yd", fromYd).Emit();
    WalkToTarget(bot, state, px, py, pz);
    return true;
}

bool BotQuestMgr::WalkOutOfHeldPull(Player* bot, State& state, BotGuideStep const& step)
{
    // A `click` step whose object's use left the bot holding it: an aura of the object's own use spell that ticks a
    // periodic dummy and that moving does not break (a channel that credits when the user walks away from the
    // object). The credit comes from the walk, so the bot walks
    // away from the object while the aura lasts instead of standing in the channel until it expires.
    if (WalkOutOfHeldCreaturePull(bot, state, step))
        return true;
    if (!bot || state.ClickCastStep != state.Step || !step.QuestId || !step.GameObjectId || bot->isMoving()
        || GetQuestObjectiveTotal(bot, step.QuestId) != state.ClickCastBefore)
        return false;
    GameObject* go = state.GameObjectTarget.IsEmpty() ? nullptr : ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
    if (!go || go->GetEntry() != step.GameObjectId)
        go = bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE, true);
    GameObjectTemplate const* info = go ? go->GetGOInfo() : nullptr;
    if (!info || info->type != GAMEOBJECT_TYPE_GOOBER || !info->goober.spell)
        return false;
    Aura const* held = bot->GetAura(info->goober.spell);
    if (!held || !held->GetSpellInfo()->HasAura(SPELL_AURA_PERIODIC_DUMMY)
        || held->GetSpellInfo()->HasAuraInterruptFlag(SpellAuraInterruptFlags::Moving))
        return false;

    // The pull's distance is the object's script's, not the data's: each walk goes PULL_WALK_YD beyond where the bot
    // stands, so a walk that ended short of the credit is followed by a longer one.
    constexpr float PULL_WALK_YD = 12.0f;
    float const fromYd = bot->GetExactDist2d(go);
    float const angle = fromYd > 0.5f ? go->GetAbsoluteAngle(bot) : bot->GetOrientation();
    float px = 0.0f;
    float py = 0.0f;
    float pz = 0.0f;
    go->GetNearPoint(bot, px, py, pz, fromYd + PULL_WALK_YD, angle);
    InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "pull_walk")
        .UInt("spell", info->goober.spell).Real("yd", fromYd + PULL_WALK_YD).Real("from_yd", fromYd).Emit();
    WalkToTarget(bot, state, px, py, pz);
    return true;
}

// True when the bot's own GAMEOBJECT objective of the quest for this entry is already full and using the object gives
// no other open objective of the quest. An object whose use spell credits a kill objective some seconds later (a
// planted seed that matures) is used again when that credit was lost, as it is by a logout in between.
static bool GameObjectObjectiveFull(Player* bot, uint32 questId, uint32 entry)
{
    Quest const* quest = questId ? sObjectMgr->GetQuestTemplate(questId) : nullptr;
    if (!quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    bool full = false;
    for (QuestObjective const& objective : quest->GetObjectives())
        if (objective.Type == QUEST_OBJECTIVE_GAMEOBJECT && uint32(objective.ObjectID) == entry)
        {
            full = bot->GetQuestObjectiveData(objective) >= objective.Amount;
            break;
        }
    GameObjectTemplate const* info = full ? sObjectMgr->GetGameObjectTemplate(entry) : nullptr;
    if (!info)
        return full;
    std::vector<uint32> const spells = GameObjectUseSpells(*info);
    return std::ranges::none_of(quest->GetObjectives(), [&](QuestObjective const& objective)
    {
        return objective.Type == QUEST_OBJECTIVE_MONSTER && bot->GetQuestObjectiveData(objective) < objective.Amount
            && std::ranges::any_of(spells, [&](uint32 spell) { return SpellCreditsEntry(spell, uint32(objective.ObjectID)); });
    });
}

namespace
{
    constexpr float BOT_CLICK_IN_RANGE_SEARCH_YD = 30.0f;   // past every click object's interaction box
}

void BotQuestMgr::DoClick(Player* bot, State& state, BotGuideStep const& step)
{
    // DoClick re-enters itself once per substitution (several ids, same-name alias, sibling objective, ready object);
    // a chain of substitutions that never settles stops here instead of exhausting the map thread's stack.
    static thread_local uint32 clickDepth = 0;
    struct DepthScope
    {
        DepthScope() { ++clickDepth; }
        ~DepthScope() { --clickDepth; }
    } depthScope;
    if (clickDepth > 6)
    {
        InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, step.QuestId, "substitution_loop").Emit();
        return;
    }

    // The spell of the object just used is still casting: the walk to the next object would interrupt it.
    constexpr uint32 GAMEOBJECT_CAST_MAX_MS = 10000;
    if (state.GameObjectUseMs && getMSTimeDiff(state.GameObjectUseMs, getMSTime()) < GAMEOBJECT_CAST_MAX_MS
        && bot->IsNonMeleeSpellCast(false))
        return;

    // The row's own objective counts a creature nothing spawns or credits, and its object is not there: a client-side
    // mechanic, credited at the row's point.
    if (step.GameObjectId && step.QuestId && step.ObjectiveIndex >= 1 && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
        && !bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE))
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
            own && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own)
            && MechanicSkipRowObjective(bot, state, step))
            return;

    // A `click` step carries the gameobject Zygor's line clicks (`click Kurzen
    // Cage##4154` -> 204828). Without one (a hand-written row, or
    // a route compiled without it) the step is an objective step walking to its own point.
    if (!step.GameObjectId)
    {
        DoHint(bot, state, step);
        return;
    }

    // The click names a creature when the row's own objective is a MONSTER objective of that same id: the guide's
    // `##id` is the creature's, and a gameobject template sharing the number is a different object. The row is that
    // creature's interaction, run as the `objective` row of that objective (the creature's own gossip credit, or the
    // creature whose gossip hello gives it), not a gameobject use.
    if (step.TargetIds.empty() && step.QuestId && step.ObjectiveIndex >= 1)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
            own && own->Type == QUEST_OBJECTIVE_MONSTER && uint32(own->ObjectID) == step.GameObjectId
            && sObjectMgr->GetCreatureTemplate(step.GameObjectId))
        {
            BotGuideStep creatureStep = step;
            creatureStep.Action = BotGuideAction::Objective;
            creatureStep.NpcId = 0;
            creatureStep.GameObjectId = 0;
            DoHint(bot, state, creatureStep);
            return;
        }

    // The row's own objective (`|q Q/N`) full while the quest's others are open is the row done: clicking on
    // only loots what the full objective no longer takes. A chest that sources a short item objective of the quest
    // is still looted: the row is done by the chest's item (IsBoundStepDone).
    if (StepOwnObjectiveFull(bot, step, step.QuestId)
        && !ChestSourcesShortItemObjective(bot, step.QuestId, step.GameObjectId))
    {
        BOT_QUEST_DIAG(bot, state, "objective " + std::to_string(step.ObjectiveIndex) + " of quest "
            + std::to_string(step.QuestId) + " is full; the row is done");
        Advance(bot, state);
        return;
    }

    // A disguise the quest's earlier row put on is put on again before the click when it has dropped.
    if (step.TargetIds.empty() && CastOverrideSpellForAura(bot, state, step))
        return;

    // A row naming one of several objects of the same name, each holding another item the quest counts: once the named
    // one's item is found, the objects of that name whose items are still missing are clicked.
    if (step.TargetIds.empty() && step.QuestId)
        if (std::vector<uint32> missing = SameNameItemSources(bot, step); !missing.empty())
        {
            BotGuideStep other = step;
            other.GameObjectId = missing.front();
            other.TargetIds = std::move(missing);
            DoClick(bot, state, other);
            return;
        }

    // A click line naming several `##ids` clicks the nearest spawned one of them (the
    // nearest one not left used by an earlier click, when one is).
    // The step's own GAMEOBJECT objective names which of them credits it, so its object is preferred.
    // A row whose objective is a progress bar (or a part of one) also clicks every object that fills the bar, after the
    // ones it names: the bar takes any mix of them, and the named object alone can be a few slow respawns.
    // The picked object is passed on as the row's single target (TargetIds of one), which this expansion leaves alone.
    std::vector<uint32> clickEntries = step.TargetIds.empty() ? step.GameObjectEntries() : step.TargetIds;
    // The row counts objects that each count once: the ones still open are clicked, wherever they stand.
    if (clickEntries.size() > 1 && step.QuestId && step.ObjectiveIndex >= 1 && !bot->IsInCombat()
        && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
        if (QuestObjective const* const counted = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
            counted && !IsGuideQuestObjectiveDone(bot, step.QuestId, *counted) && UseOpenCounterObject(bot, state, step, step.QuestId, *counted))
            return;
    if (step.TargetIds.empty() && step.QuestId && step.ObjectiveIndex >= 1)
        if (Quest const* const barQuest = sObjectMgr->GetQuestTemplate(step.QuestId))
            AddProgressBarGatherTargets(bot, step.QuestId, GetGuideQuestObjective(barQuest, step.ObjectiveIndex), clickEntries);
    if (clickEntries.size() > 1 && step.TargetIds.size() <= 1)
    {
        // The object whose lock key cast or loot view this row is waiting on, or the loot source it holds, stays the
        // target until that use resolves.
        GameObject* pick = nullptr;
        auto const keep = [&](ObjectGuid guid)
        {
            if (GameObject* held = ObjectAccessor::GetGameObject(*bot, guid);
                held && std::find(clickEntries.begin(), clickEntries.end(), held->GetEntry()) != clickEntries.end())
                pick = held;
        };
        if (state.ClickCastStep == state.Step && !state.GameObjectTarget.IsEmpty()
            && (BotTravelMgr::WaitsOutCast(bot) || bot->GetLootGUID() == state.GameObjectTarget))
            keep(state.GameObjectTarget);
        if (!pick && state.ClickLootStep == state.Step)
            keep(state.ClickLootSource);
        if (!pick)
            pick = PickClickObject(bot, clickEntries, step.QuestId, 0, &state);
        // Another part of the bar the bot has used is no stand-in for the row's own object, which is walked to.
        if (pick && pick->GetEntry() != step.GameObjectId && state.UsedGooberQuest == step.QuestId && IsSpentGoober(bot, state, pick))
            pick = nullptr;
        BotGuideStep single = step;
        if (pick)
            single.GameObjectId = pick->GetEntry();
        single.TargetIds = { single.GameObjectId };
        DoClick(bot, state, single);
        return;
    }
    if (step.TargetIds.size() > 1)
    {
        uint32 ownEntry = 0;
        if (step.QuestId && step.ObjectiveIndex >= 1)
            if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_GAMEOBJECT
                && std::find(step.TargetIds.begin(), step.TargetIds.end(), uint32(own->ObjectID)) != step.TargetIds.end())
                ownEntry = uint32(own->ObjectID);
        GameObject* nearest = PickClickObject(bot, step.TargetIds, step.QuestId, ownEntry, &state);
        BotGuideStep single = step;
        single.TargetIds.clear();
        if (nearest)
            single.GameObjectId = nearest->GetEntry();
        DoClick(bot, state, single);
        return;
    }

    // An entry the world does not have is neither walkable nor usable, so the step
    // is skipped *with a reason* rather than walked (or held) forever: this is what
    // the 333 stale ids of the guide's own `click` lines hit when the compiler could
    // not resolve them (a compile without the world DB), and what a row naming an
    // object this data never had hits.
    if (!sObjectMgr->GetGameObjectTemplate(step.GameObjectId))
    {
        InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, step.QuestId, "no_such_gameobject").Emit();
        FailStep(bot, state, step.QuestId, STOP_CLICK_NO_GAMEOBJECT, "the gameobject the click names (entry "
            + std::to_string(step.GameObjectId) + ") has no gameobject_template");
        return;
    }

    // The guide names one entry for objects a player tells apart only by place: Mardum's three Legion Gateway
    // Activators are 241751 (Ashtongue), 241756 (Coilskar) and 241757 (Shivarra), and every click line names 241757.
    // A player clicks the object in front of them: when no object of the named entry is in reach but one of the
    // same name and type is, the step clicks that one. An object of the named entry standing at the row's own point is
    // the one to go to, however near another of its name is: that one can be a different quest's.
    float ownX = 0.0f, ownY = 0.0f, ownZ = 0.0f;
    bool const standsAtPoint = sBotGuideMgr->ResolveCoordinate(bot, step, ownX, ownY, ownZ) && SnapClickPointToSpawn(bot, step, ownX, ownY, ownZ);
    if (GameObjectTemplate const* named = sObjectMgr->GetGameObjectTemplate(step.GameObjectId);
        named && !standsAtPoint && !bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE, true))
    {
        std::list<GameObject*> candidates;
        FindGameObjectOptions options;
        options.GameObjectType = GameobjectTypes(named->type);
        bot->GetGameObjectListWithOptionsInGrid(candidates, BOT_GAMEOBJECT_SEARCH_RANGE, options);
        GameObject* alias = nullptr;
        for (GameObject* candidate : candidates)
            if (candidate->GetEntry() != step.GameObjectId && candidate->GetGOInfo()->name == named->name
                && !GameObjectObjectiveFull(bot, step.QuestId, candidate->GetEntry())
                && (!alias || bot->GetDistance(candidate) < bot->GetDistance(alias)))
                alias = candidate;
        if (alias)
        {
            if (state.GameObjectTarget != alias->GetGUID())
                InteractEv("click", bot, state, alias->GetEntry(), alias->GetGUID(), step.QuestId, "substituted_same_name")
                    .UInt("wanted_entry", step.GameObjectId).Emit();
            BotGuideStep aliased = step;
            aliased.GameObjectId = alias->GetEntry();
            DoClick(bot, state, aliased);
            return;
        }

        // Nor one of its name: a creature here whose spell click credits the row's quest stands in for the object.
        if (CreditSpellClickObjective(bot, state, step))
            return;

        // Nor a spell click: a gossip creature of the object's name stands in, when the row names the option to pick.
        if (step.QuestId && (step.GossipOptionId || !step.GossipOptionText.empty()))
        {
            std::list<Creature*> nearby;
            bot->GetCreatureListWithOptionsInGrid(nearby, BOT_NPC_SEARCH_RANGE, FindCreatureOptions());
            for (Creature* creature : nearby)
                if (creature->IsAlive() && creature->IsGossip() && bot->InSamePhase(creature) && creature->GetName() == named->name)
                {
                    BotGuideStep aliased = step;
                    aliased.Action = BotGuideAction::Talk;
                    aliased.NpcId = creature->GetEntry();
                    aliased.GameObjectId = 0;
                    if (CreditGossipSelectObjective(bot, state, aliased))
                        return;
                    break;
                }
        }
    }

    // A click line names one tablet-like object of a quest whose objectives are several gameobjects (one objective per
    // object, the line repeated per spot): once this entry's objective is full, the click goes to the quest's other
    // unfinished gameobject objective, whose object is the one that credits.
    if (step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
        {
            bool ownFull = false;
            uint32 sibling = 0;
            for (QuestObjective const& objective : quest->Objectives)
            {
                if (objective.Type != QUEST_OBJECTIVE_GAMEOBJECT)
                    continue;
                bool const full = bot->GetQuestObjectiveData(objective) >= objective.Amount;
                if (uint32(objective.ObjectID) == step.GameObjectId)
                    ownFull = ownFull || full;
                else if (!full && !sibling && sObjectMgr->GetGameObjectTemplate(uint32(objective.ObjectID))
                    && bot->FindNearestGameObject(uint32(objective.ObjectID), BOT_GAMEOBJECT_SEARCH_RANGE, true))
                    sibling = uint32(objective.ObjectID);
            }
            if (ownFull && sibling)
            {
                if (state.GameObjectTarget.IsEmpty() || ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget) == nullptr
                    || ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget)->GetEntry() != sibling)
                    InteractEv("click", bot, state, sibling, ObjectGuid::Empty, step.QuestId, "substituted_objective")
                        .UInt("wanted_entry", step.GameObjectId).Emit();
                BotGuideStep aliased = step;
                aliased.GameObjectId = sibling;
                aliased.TargetIds.clear();
                DoClick(bot, state, aliased);
                return;
            }
        }

    if (step.QuestId)
        state.CurrentQuest = step.QuestId;

    // Where the object is: the step's own point first (the compiler copies it from
    // the guide block the click line belongs to), else the object's own spawn from
    // `world.gameobject`.
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool havePoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);
    if (havePoint)
        SnapClickPointToSpawn(bot, step, x, y, z);   // the object's own floor, as the step's trip takes
    else
        havePoint = FindGameObjectSpawn(bot, step.GameObjectId, x, y, z);

    // With the quest's GAMEOBJECT objective open, a multi-interact goober spent for this bot is no walk target while an
    // unused one is left.
    uint32 openObjectEntry = 0;
    bool const usesOncePerSpawn = step.QuestId && IsMultiInteractGoober(sObjectMgr->GetGameObjectTemplate(step.GameObjectId))
        && FindIncompleteGameObjectObjective(bot, step.QuestId, openObjectEntry);
    if (usesOncePerSpawn)
        ResetUsedGoobers(state, step.QuestId);
    auto const spentGoober = [&](GameObject const* candidate)
    {
        return usesOncePerSpawn && IsSpentGoober(bot, state, candidate);
    };

    // A live instance of the named object, kept across ticks like every other
    // target. The search is the same one the objective paths use, so the object
    // cannot be missed just because the walk stopped a few yards short.
    GameObject* go = nullptr;
    if (!state.GameObjectTarget.IsEmpty())
    {
        go = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
        if (go && (go->GetEntry() != step.GameObjectId || spentGoober(go)))
            go = nullptr;
    }

    // A click whose lock key spell is in flight, or whose effect's credit is still on
    // its way (the summoned citizen walking to its stalker): hold still - a walk would
    // interrupt the cast - and let the credit land before the next click.
    uint32 const nowMs = getMSTime();
    if (TakeClickCastLoot(bot, state, step))
        return;
    if (state.ClickCastStep == state.Step)
    {
        if (BotTravelMgr::WaitsOutCast(bot))
            return;

        // The use's own credit landed during the wait: the object credits through its own use, so the step's next use
        // waits for its credit again rather than taking the by-entry fallback.
        if (step.QuestId && state.ClickUseWaitStep == state.Step && GetQuestObjectiveTotal(bot, step.QuestId) != state.ClickCastBefore)
            state.ClickUseWaitStep = UINT32_MAX;

        // A quest-less use's cast waits for no credit: its effect is the step.
        if (step.QuestId && getMSTimeDiff(state.ClickCastMs, nowMs) < BOT_CLICK_CREDIT_WAIT_MS
            && GetQuestObjectiveTotal(bot, step.QuestId) == state.ClickCastBefore)
            return;

        // A quest-less use whose spell teleports, and the bot still stands where the cast started: the cast was
        // interrupted (an attacker's hit, a pull), so the object is used again rather than the step advanced with
        // the bot left on the wrong floor. Three uses per step, then the step advances as before.
        if (!step.QuestId && state.ClickCastUseStep == state.Step && state.ClickCastUses < BOT_CLICK_TELEPORT_USES
            && bot->GetExactDist(state.ClickCastFrom) < 2.0f)
            if (GameObjectTemplate const* info = sObjectMgr->GetGameObjectTemplate(step.GameObjectId);
                info && info->type == GAMEOBJECT_TYPE_SPELLCASTER)
                if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(info->spellCaster.spell, bot->GetMap()->GetDifficultyID());
                    spell && (spell->HasEffect(SPELL_EFFECT_TELEPORT_UNITS)
                        || spell->HasEffect(SPELL_EFFECT_TELEPORT_WITH_SPELL_VISUAL_KIT_LOADING_SCREEN)))
                {
                    InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, 0, "cast_interrupted")
                        .UInt("spell", spell->Id).UInt("uses", state.ClickCastUses).Emit();
                    state.ClickCastStep = UINT32_MAX;
                    return;     // the next tick uses the object again
                }

        if (!step.QuestId || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
        {
            InteractEv("click", bot, state, step.GameObjectId, ObjectGuid::Empty, step.QuestId, step.QuestId ? "lock_key_finished" : "cast_finished")
                .Int("total_to", GetQuestObjectiveTotal(bot, step.QuestId))
                .Real("z", bot->GetPositionZ()).Emit();
            Advance(bot, state);
            return;
        }
    }

    // The item of the step's quest's ITEM objectives that a chest of `entry` yields and the bot is still short of.
    auto const shortLootItem = [&](uint32 entry) -> uint32
    {
        if (!step.QuestId || bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_INCOMPLETE)
            return 0;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            for (QuestObjective const& objective : quest->Objectives)
                if (objective.Type == QUEST_OBJECTIVE_ITEM && IsItemSourceGameObject(uint32(objective.ObjectID), entry)
                    && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    return uint32(objective.ObjectID);
        return 0;
    };
    auto const lootSkips = [&](GameObject* chest) { return ItemHuntSkipsChest(bot, state, chest, step.GameObjectEntries()); };
    auto const lootSpent = [&](GameObject* chest)
    {
        Loot const* loot = chest->GetLootForPlayer(bot);
        return (loot && loot->isLooted()) || lootSkips(chest);
    };

    // The loot source this step entry chose stays its destination until it is looted, despawns or is found unusable.
    if (!go && state.ClickLootStep == state.Step)
    {
        GameObject* held = ObjectAccessor::GetGameObject(*bot, state.ClickLootSource);
        if (held && held->isSpawned() && held->InSamePhase(bot) && BotLootMgr::ChestOpenableBy(bot, held)
            && !lootSpent(held) && shortLootItem(held->GetEntry()))
            go = held;
        else
            state.ClickLootStep = UINT32_MAX;
    }

    // An object of the step's entry the bot already stands in range of is clicked from there, before any other is
    // walked to (a fuse on a beam the bot has landed on). A used object's state for the bot is not ready, so it is
    // not taken again.
    if (!go)
    {
        std::list<GameObject*> near;
        bot->GetGameObjectListWithEntryInGrid(near, step.GameObjectId, BOT_CLICK_IN_RANGE_SEARCH_YD);
        for (GameObject* each : near)
            if (each->IsWithinDistInMap(bot) && each->isSpawned() && !each->IsInvisibleDueToDespawn(bot)
                && each->InSamePhase(bot) && BotLootMgr::ChestOpenableBy(bot, each) && !lootSpent(each)
                && each->GetGoStateFor(bot->GetGUID()) == GO_STATE_READY && !spentGoober(each) && (!go || bot->GetDistance(each) < bot->GetDistance(go)))
                go = each;
    }

    // After the first use the walk goes spawn by spawn: the nearest unused one, kept while others come into range.
    if (!go && usesOncePerSpawn && WalkToUnusedGooberSpawn(bot, state, step.QuestId, step.GameObjectId))
        return;

    // The approach lane planner's pick among the step's objects (the one with the cheapest way in, the one whose way
    // the target layer clears) is the one walked to and clicked.
    if (!go)
        if (ObjectGuid const planned = BotTargetMgr::ApproachPick(state.Layer, TargetHintKey(state, &step)); planned.IsGameObject())
            if (GameObject* pick = ObjectAccessor::GetGameObject(*bot, planned); pick && pick->GetEntry() == step.GameObjectId
                && pick->isSpawned() && !pick->IsInvisibleDueToDespawn(bot) && pick->InSamePhase(bot) && BotLootMgr::ChestOpenableBy(bot, pick) && !lootSpent(pick) && !spentGoober(pick))
                go = pick;

    if (!go)
        go = bot->FindNearestGameObject(step.GameObjectId, BOT_GAMEOBJECT_SEARCH_RANGE, true);

    // A chest this step entry already emptied is not walked back to: the nearest unspent source of the item it was
    // looted for becomes the destination, and is held.
    if (go && lootSpent(go))
        if (uint32 const item = shortLootItem(go->GetEntry()))
            if (GameObject* next = FindItemSourceGameObject(bot, item, BOT_QUEST_ITEM_SEARCH_RANGE, false, lootSkips))
            {
                go = next;
                state.ClickLootStep = state.Step;
                state.ClickLootSource = next->GetGUID();
            }

    // An object opened by its lock key spell is clicked once per instance until it
    // resets (a Merchant Square Door stays open for its autoClose time): take the
    // nearest instance that is still closed, so a quest needing several clicks walks
    // from door to door instead of re-casting at an open one. The same for
    // a button, door or goober a use leaves active until its script resets it - an
    // Acherus Soul Prison (191577, 191580-191590, autoClose 0) stays active until its
    // freed Unworthy Initiate respawns, and a click on it then frees nobody - and among
    // the same-named objects too, since the guide pins one of them.
    if (go && go->GetGoStateFor(bot->GetGUID()) != GO_STATE_READY)
        if (GameObject* ready = PickClickObject(bot, { step.GameObjectId }, 0, 0, &state);
            ready && ready != go && ready->GetGoStateFor(bot->GetGUID()) == GO_STATE_READY)
        {
            if (ready->GetEntry() != step.GameObjectId)
            {
                if (state.GameObjectTarget != ready->GetGUID())
                    InteractEv("click", bot, state, ready->GetEntry(), ready->GetGUID(), step.QuestId, "substituted_ready")
                        .UInt("wanted_entry", step.GameObjectId).UInt("used_guid", go->GetSpawnId()).Emit();
                state.GameObjectTarget = ready->GetGUID();
                BotGuideStep aliased = step;
                aliased.GameObjectId = ready->GetEntry();
                DoClick(bot, state, aliased);
                return;
            }
            go = ready;
        }

    // No object of the entry stands here while a creature of the same entry offers the bot a spell click: the guide's
    // `##id` is that creature's (the two template tables share the number), and the click is its spell click.
    if (!go && sObjectMgr->GetCreatureTemplate(step.GameObjectId)
        && SpellClickStepCreature(bot, state, step, { step.GameObjectId }, "click_creature", /*walkToSpawn*/ false))
        return;

    if (!go)
    {
        // Nothing of that entry is in the bot's grid yet. Walk to where the guide -
        // or the spawn table - says it is, and look again from there - once: a bot that
        // already stood there and found nothing keeps the hint fallback below (it walks
        // to a loot source of the objective's item, say), instead of being pulled back
        // to the empty point every other tick (Worgen Starter's Supply Crate 234563 for
        // quest 14094, whose real crates are 195306 spawns 20 yd off the point).
        if (havePoint && state.ClickAbsentStep != state.Step && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
        {
            BOT_QUEST_DIAG(bot, state, "walking to gameobject " + std::to_string(step.GameObjectId)
                + " for quest " + std::to_string(step.QuestId),
                std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
            WalkToObject(bot, state, x, y, z);
            return;
        }

        // The bot is where the object should be and it is not there: it is spawned
        // in another phase, is created dynamically by a script the world data does
        // not carry, or this map simply has none. Fall back to the step's own hint
        // handling - which is what the runtime did with this line before the click
        // was compiled - instead of holding the step on an object that is not here.
        // What the search could not see: an instance hidden by phase or not spawned, or none in the grid at all.
        std::string seen = "none in the grid even ignoring phases";
        FindGameObjectOptions anyPhase;
        anyPhase.GameObjectId = step.GameObjectId;
        anyPhase.IgnorePhases = true;
        if (GameObject const* hidden = bot->FindNearestGameObjectWithOptions(BOT_GAMEOBJECT_SEARCH_RANGE, anyPhase))
            seen = "an instance " + std::to_string(uint32(bot->GetDistance(hidden))) + " yd away, spawned "
                + (hidden->isSpawned() ? "yes" : "no") + ", in the bot's phase " + (bot->InSamePhase(hidden) ? "yes" : "no")
                + ", its phases [" + PhasingHandler::FormatPhases(hidden->GetPhaseShift()) + "], the bot's ["
                + PhasingHandler::FormatPhases(bot->GetPhaseShift()) + "]";
        BOT_QUEST_DIAG(bot, state, "no gameobject " + std::to_string(step.GameObjectId)
            + " within " + std::to_string(uint32(BOT_GAMEOBJECT_SEARCH_RANGE)) + " yd of the guide point for quest "
            + std::to_string(step.QuestId) + " (`click` step's object is not spawned here)", seen);
        state.ClickAbsentStep = state.Step;
        DoHint(bot, state, step);
        return;
    }

    // In range by the core's own rule for a click (the object's display box expanded
    // by its type's interaction distance), not a fixed radius from its origin.
    if (!go->IsWithinDistInMap(bot))
    {
        BOT_QUEST_DIAG(bot, state, "walking to gameobject '" + go->GetName() + "' (entry "
            + std::to_string(go->GetEntry()) + ") to click for quest " + std::to_string(step.QuestId),
            std::to_string(uint32(bot->GetDistance(go))) + " yd away");
        WalkToObject(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return;
    }

    state.GameObjectTarget = go->GetGUID();

    // The two credit paths a spawn-less-objective step already takes, aimed at the
    // object the guide names: the quest's own GAMEOBJECT objective (the object's
    // `Use`, then `Player::KillCreditGO`), and then the
    // spawn-less MONSTER objective the object *delivers* (which needs
    // no script once the entry is known).
    if (step.QuestId && CreditGameObjectObjective(bot, state, step.QuestId, step.GameObjectId, step.GossipOptionId, step.GossipOptionText))
        return;

    if (step.QuestId && CreditGameObjectDeliveredObjective(bot, state, step))
        return;

    // An Allow Multi-Interact goober this bot has used stays active for it alone until it resets, and takes no second
    // use: a bound row leaves it for the group's other rows.
    if (GameObjectTemplate const* info = go->GetGOInfo(); step.Bound && info->type == GAMEOBJECT_TYPE_GOOBER
        && info->goober.AllowMultiInteract && go->GetGoState() == GO_STATE_READY && go->GetGoStateFor(bot->GetGUID()) != GO_STATE_READY)
    {
        InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "spent").Str("kind", "multi_interact").Emit();
        Advance(bot, state);
        return;
    }

    // A locked object whose lock names a key spell: a client's click casts that spell at
    // the object (CMSG_CAST_SPELL; Spell::EffectOpenLock then calls GameObject::Use), and
    // the spell's own effects are what the quest credits - Knocking (67869) at a Merchant
    // Square Door summons a Frightened Citizen whose walk to the evacuation stalker
    // credits quest 14098. `Use` alone skips the spell. While the step's quest is
    // incomplete the step holds and clicks the next closed instance after each credit.
    if (SpellInfo const* keySpell = GetLockKeySpell(go))
    {
        bool const questOpen = step.QuestId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE;

        if (go->GetGoState() != GO_STATE_READY)
        {
            BOT_QUEST_DIAG(bot, state, "waiting for gameobject '" + go->GetName() + "' (entry "
                + std::to_string(go->GetEntry()) + ") to close before casting its lock key spell "
                + std::to_string(keySpell->Id));
            return;
        }

        // The key spell has a cast time and the core refuses it while moving
        // (SPELL_FAILED_MOVING): the walk that brought the bot into range stops first,
        // and the cast goes out on the next tick from a standstill, as a player's would.
        if (bot->isMoving())
        {
            bot->StopMoving();
            return;
        }

        // The key spell is refused while mounted (SPELL_FAILED_NOT_MOUNTED): a player dismounts before the click.
        if (bot->IsMounted())
        {
            sBotTravelMgr->Dismount(bot);
            return;
        }

        int32 const before = GetQuestObjectiveTotal(bot, step.QuestId);
        SpellCastResult const result = bot->CastSpell(go, keySpell->Id, CastSpellExtraArgs());
        if (result == SPELL_CAST_OK)
            BotReportGameObjectUse(bot, go);
        InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, result == SPELL_CAST_OK ? "cast_started" : "cast_refused")
            .Str("kind", "lock_key").UInt("spell", keySpell->Id).UInt("cast_result", uint32(result)).Int("total_from", before).Emit();
        if (result == SPELL_CAST_OK)
        {
            if (questOpen)
            {
                state.ClickCastStep = state.Step;
                state.ClickCastMs = nowMs;
                state.ClickCastBefore = before;
            }
            else
                Advance(bot, state);
            return;
        }
        // Refused: fall through to the plain use below, which advances the step.
    }

    // A chest whose loot holds the item of one of the step's quest's ITEM objectives
    // ("click Melithar's Stolen Bag" for quest 28715's five Stolen Bags 46700): a
    // client's click opens the loot window and takes the item, so the step loots it
    // through the same path as the item hunt (`LootQuestGameObject`: Use, the loot
    // view, StoreLootItem, release) instead of a bare `Use` that leaves the loot
    // unread. The step holds while the objective is short - each emptied spawn
    // despawns and the next tick takes the nearest one this bot has not emptied - and
    // advances once every such objective is full; a plain `Use` and `Advance` would
    // re-click the same spawn forever on a bound one-row group.
    if (step.QuestId && bot->GetQuestStatus(step.QuestId) != QUEST_STATUS_NONE)
    {
        uint32 lootItem = 0;
        bool sourced = false;
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
            for (QuestObjective const& objective : quest->Objectives)
            {
                if (objective.Type != QUEST_OBJECTIVE_ITEM || !IsItemSourceGameObject(uint32(objective.ObjectID), go->GetEntry()))
                    continue;
                sourced = true;
                if (bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
                    && bot->GetQuestObjectiveData(objective) < objective.Amount)
                {
                    lootItem = uint32(objective.ObjectID);
                    break;
                }
            }

        // A bound row whose own objective is a kill that the goober's use also brings on is not done with the item: the goober
        // is used again while that objective is open.
        QuestObjective const* const rowObjective = step.Bound && step.ObjectiveIndex >= 1 && go->GetGoType() == GAMEOBJECT_TYPE_GOOBER
            ? GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex) : nullptr;
        bool const usedForKill = rowObjective && rowObjective->Type == QUEST_OBJECTIVE_MONSTER
            && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE && !IsGuideQuestObjectiveDone(bot, step.QuestId, *rowObjective);

        if (sourced && !lootItem && !usedForKill)
        {
            state.EvDoneWhy = "item_objectives_full";
            Advance(bot, state);
            return;
        }

        if (lootItem)
        {
            GameObject* source = go;
            bool const looted = [&] { Loot const* loot = source->GetLootForPlayer(bot); return loot && loot->isLooted(); }();
            if (looted || ItemHuntSkipsChest(bot, state, source, step.GameObjectEntries()))
                source = FindItemSourceGameObject(bot, lootItem, BOT_QUEST_ITEM_SEARCH_RANGE, false,   // emptied: the next spawn
                    [&](GameObject* chest) { return ItemHuntSkipsChest(bot, state, chest, step.GameObjectEntries()); });

            if (source)
            {
                state.GameObjectTarget = source->GetGUID();
                state.ClickLootStep = state.Step;
                state.ClickLootSource = source->GetGUID();
                bool const inReach = bot->GetDistance(source) <= BOT_GAMEOBJECT_RANGE && source->IsAtInteractDistance(bot);
                QuestObjective const* const own = step.ObjectiveIndex >= 1
                    ? GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex) : nullptr;
                int32 const ownBefore = own ? bot->GetQuestObjectiveData(*own) : 0;
                if (LootQuestGameObject(bot, state, source, step.QuestId, lootItem))
                {
                    // The chest was opened in reach (its item goes to the bags with the loot view): the open spawnless
                    // MONSTER objective the row names (`|q Q/N`) is credited once, by entry with the chest's guid, as the
                    // bare-use fallback does for an unscripted object. Another spawnless objective of the quest is a
                    // later row's. A loot whose own completion effect raised the objective already gave the credit.
                    if (inReach && own && own->Type == QUEST_OBJECTIVE_MONSTER && !GameObjectIsScripted(source)
                        && bot->GetQuestObjectiveData(*own) == ownBefore)
                        for (uint32 const entry : GetSpawnlessMonsterObjectives(bot, step.QuestId))
                        {
                            if (entry != uint32(own->ObjectID))
                                continue;
                            InteractEv("use", bot, state, source->GetEntry(), source->GetGUID(), step.QuestId, "credited")
                                .Str("kind", "spawnless_objective").UInt("gameobject", source->GetEntry())
                                .UInt("objective_entry", entry).Emit();
                            bot->KilledMonsterCredit(entry, source->GetGUID());
                        }
                    // The loot that fills the quest closes the step it was taken for (as
                    // DoKill does for its last kill), rather than leaving it to be skipped
                    // as satisfied on the next tick.
                    if (bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_COMPLETE)
                    {
                        state.EvDoneWhy = "objectives_complete";
                        Advance(bot, state);
                    }
                    return;   // looted, or walking to it; the next tick re-reads the objective
                }
            }

            // No spawn in reach this bot has not emptied, or the chest yielded nothing:
            // hold the step (the target is cleared, so the next tick searches again) and
            // leave a credit that never comes to the quest's own give-up path.
            BOT_QUEST_DIAG(bot, state, "no lootable gameobject yielding item " + std::to_string(lootItem)
                + " of quest " + std::to_string(step.QuestId) + " for click step on entry "
                + std::to_string(step.GameObjectId));
            return;
        }
    }

    // Nothing credited. Either the step is a navigation click with no quest of its
    // own (Zygor uses the line for a mail box, a waygate, a soulwell), or the quest's
    // objectives are ones no path could move. Use the object - the step *is* the
    // click - and move on: a credit nothing can deliver is the quest's own give-up
    // path's business (`objective_no_credit`), and holding the step only delays it.
    // A spellcaster object (GAMEOBJECT_TYPE_SPELLCASTER) makes its user cast the object's spell, and a
    // spell with a cast time is refused while moving and interrupted by a move (the Translocation Portal 540373 casts
    // teleport 1235253, 3 s). The walk that brought the bot stops first; a quest-less use then holds its step until
    // the cast ends, since the next step's walk or pull would break it.
    // A goober whose spell its user casts (playerCast) is the same: the user's own cast, refused while moving.
    GameObjectTemplate const* const useInfo = go->GetGOInfo();
    uint32 const useSpell = useInfo->type == GAMEOBJECT_TYPE_SPELLCASTER ? useInfo->spellCaster.spell
        : useInfo->type == GAMEOBJECT_TYPE_GOOBER && useInfo->goober.playerCast ? useInfo->goober.spell : 0;
    SpellInfo const* const useSpellInfo = useSpell ? sSpellMgr->GetSpellInfo(useSpell, bot->GetMap()->GetDifficultyID()) : nullptr;
    if (useSpellInfo && useSpellInfo->CalcCastTime() > 0 && bot->isMoving())
    {
        bot->StopMoving();
        return;
    }

    int32 const totalBeforeUse = step.QuestId ? GetQuestObjectiveTotal(bot, step.QuestId) : 0;
    // A quest-bound use that credited nothing is not repeated on the same object every tick: the bound row's loop
    // comes back to this click until the quest's objective moves.
    if (step.QuestId)
    {
        if (state.PlainUseGuid == go->GetGUID() && getMSTimeDiff(state.PlainUseMs, nowMs) < BOT_CLICK_REUSE_MS)
        {
            BOT_QUEST_DIAG(bot, state, "gameobject '" + go->GetName() + "' was used " + std::to_string(getMSTimeDiff(state.PlainUseMs, nowMs))
                + " ms ago for quest " + std::to_string(step.QuestId) + " and credited nothing; holding before the next use");
            return;
        }
        state.PlainUseGuid = go->GetGUID();
        state.PlainUseMs = nowMs;
    }
    InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, step.QuestId ? "used_no_credit" : "used").Str("kind", "plain_use").Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
    // A goober that answers the use with a gossip menu: the option the step names is the interaction.
    if (StepNamesGossipOption(step))
        SelectGameObjectGossipOption(bot, go, step.GossipOptionId, step.QuestId, step.GossipOptionText);

    // A use whose spell the bot now casts, for a quest still open: the credit comes with the spell (its effects, or the
    // walk away that a held pull's aura waits for, WalkOutOfHeldPull), so the step holds for it as a lock key cast does,
    // and the next step's walk does not break the cast.
    if (step.QuestId && useSpellInfo && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
        && bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)
        && bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)->GetSpellInfo()->Id == useSpell)
    {
        state.ClickCastStep = state.Step;
        state.ClickCastMs = nowMs;
        state.ClickCastBefore = totalBeforeUse;
        InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), step.QuestId, "cast_started").Str("kind", "use_spell")
            .UInt("spell", useSpell).UInt("cast_ms", uint32(useSpellInfo->CalcCastTime())).Int("total_from", totalBeforeUse).Emit();
        return;
    }
    if (!step.QuestId && useSpellInfo && bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)
        && bot->GetCurrentSpell(CURRENT_GENERIC_SPELL)->GetSpellInfo()->Id == useSpell)
    {
        state.ClickCastStep = state.Step;
        state.ClickCastMs = nowMs;
        state.ClickCastBefore = 0;
        if (state.ClickCastUseStep != state.Step)
        {
            state.ClickCastUseStep = state.Step;
            state.ClickCastUses = 0;
        }
        ++state.ClickCastUses;
        state.ClickCastFrom = bot->GetPosition();
        InteractEv("click", bot, state, go->GetEntry(), go->GetGUID(), 0, "cast_started").Str("kind", "use_spell")
            .UInt("spell", useSpell).UInt("cast_ms", uint32(useSpellInfo->CalcCastTime())).Emit();
        return;
    }
    Advance(bot, state);
}
