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
// BotQuestMgr: the step's quest and cursor, DoHint, DoHome, DoBuy and what a later row still delivers.

#include "BotQuestMgr.h"
#include "BotPerf.h"
#include "AdventureMapPackets.h"
#include "AreaTrigger.h"
#include "AreaTriggerTemplate.h"
#include "BotHazardMgr.h"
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
    // How close to the guide's own exploration point a bound area trigger has to
    // be before the bot walks to it and announces entering it, instead of
    // crediting the objective at that point. Quest 62's involvedrelation rows
    // point ~600 yd away at (x, 0, 0), under the world, and the bot that walked
    // there died in the mine; a trigger that really is at the guide's point is
    // worth the faithful path.
    constexpr float BOT_TRIGGER_AT_POINT_RANGE = 40.0f;

    /// How long a `|noway` arrival row waits on its walk row's point for the transport (the Heart of Acherus
    /// pad's aura teleports within its 1 s period).
    constexpr uint32 NOWAY_ARRIVAL_WAIT_MS = 15000;
    char const* const PROBLEM_AREATRIGGER_STALE = "areatrigger_stale";
    char const* const STOP_HOME_NO_INNKEEPER = "home_no_innkeeper";
    char const* const STOP_BUY_NOT_SOLD = "not_sold";

    /// A `collect` row whose own item is an ITEM objective of its quest still short of its amount: the row gathers
    /// that item. The same item can also be the quest's use item for another objective; using it or waiting to use
    /// it then spends what the row is still collecting, so neither comes before the hunt.
    bool CollectRowItemObjectiveOpen(Player* bot, BotGuideStep const& step)
    {
        if (step.Action != BotGuideAction::Collect || !step.ItemId || !step.QuestId)
            return false;
        Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        if (!quest)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == step.ItemId
                && bot->GetQuestObjectiveData(objective) < objective.Amount)
                return true;
        return false;
    }

    /// The item a `collect`/hint step hunts: the step's own source item while the
    /// bot does not hold it (IsCollectSourceItemStep), else the first incomplete
    /// ITEM objective of the step's quest (FindIncompleteItemObjective).
    bool FindStepHuntItem(Player* bot, BotGuideStep const& step, uint32& itemId)
    {
        if (IsCollectSourceItemStep(step))
        {
            if (bot->HasItemCount(step.ItemId, SourceItemCollectCount(step), true))
                return false;
            itemId = step.ItemId;
            return true;
        }

        // A `collect` whose own item is an open ITEM objective of its quest hunts that item, not the quest's
        // first open one (66112: 190386 at Baron Crustcore, not 194548 at Baron Ashflow).
        if (step.Action == BotGuideAction::Collect && step.ItemId)
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
                for (QuestObjective const& objective : quest->GetObjectives())
                    if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == step.ItemId
                        && bot->GetQuestObjectiveData(objective) < objective.Amount)
                    {
                        itemId = step.ItemId;
                        return true;
                    }

        // Any other row naming an open ITEM objective (`|q Q/N`) hunts that objective's item when the world has a source for
        // it: the quest's other items are its other rows' business, and one of them can come from a talk no hunt finds.
        if (step.ObjectiveIndex >= 1)
            if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_ITEM && own->ObjectID > 0 && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
                && bot->GetQuestObjectiveData(*own) < own->Amount)
                if (uint32 const ownItem = uint32(own->ObjectID); !GetItemSourceCreatures(ownItem).empty()
                    || !GetItemSourceGameObjects(ownItem).empty() || !GetItemSpellClickCreatures(ownItem).empty())
                {
                    itemId = ownItem;
                    return true;
                }

        if (!FindIncompleteItemObjective(bot, step.QuestId, itemId))
            return false;

        // An `objective` row naming its own open MONSTER objective does not hunt an ITEM objective sequenced behind an
        // open one: the item can be looted early (a quest's item drop list allows it) but credits nothing then, and the
        // row's own credit would never be tried.
        if (step.Action == BotGuideAction::Objective && step.ObjectiveIndex >= 1)
            if (Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId))
                if (QuestObjective const* own = GetGuideQuestObjective(quest, step.ObjectiveIndex);
                    own && own->Type == QUEST_OBJECTIVE_MONSTER && bot->GetQuestObjectiveData(*own) < own->Amount)
                    for (QuestObjective const& objective : quest->GetObjectives())
                        if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == itemId
                            && !bot->IsQuestObjectiveCompletable(step.QuestId, objective.ID))
                        {
                            itemId = 0;
                            return false;
                        }
        return true;
    }

    /// The area triggers the world database binds to \a questId (areatrigger_involvedrelation, through
    /// ObjectMgr's quest area trigger store).
    ///
    /// An AREATRIGGER objective has no usable ObjectID (the client stores -1 and
    /// resolves the trigger from that table), and it is only credited when the
    /// *client* reports entering the trigger; see AnnounceQuestAreaTrigger.
    std::vector<uint32> const& GetQuestAreaTriggers(uint32 questId)
    {
        return BotWorldIndex::QuestAreaTriggers(questId);
    }

    /// True when \a questId is on the log, still incomplete, and is an exploration
    /// quest: one with an AREATRIGGER objective ("scout through the mine") or the
    /// `QUEST_FLAGS_COMPLETION_AREA_TRIGGER` flag. Those are completed by walking
    /// the area, which a socket-less bot can never report.
    ///
    /// Deliberately not "has an uncredited objective": a bot whose objective was
    /// credited by an earlier run (or by a real client) but whose explored flag is
    /// unset still cannot complete the quest - `Player::CanCompleteQuest` refuses a
    /// `QUEST_FLAGS_COMPLETION_AREA_TRIGGER` quest until `QuestStatusData::Explored`
    /// is true - and the credit path below is idempotent, so it is safe to run on
    /// every visit until the quest is done.
    /// \a questId is incomplete only for its completion event (QUEST_FLAGS_COMPLETION_EVENT or
    /// COMPLETION_AREA_TRIGGER, Player::CanCompleteQuest's `Explored`): every required objective is complete.
    bool AwaitsQuestCompletionEvent(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || !(quest->HasFlag(QUEST_FLAGS_COMPLETION_EVENT) || quest->HasFlag(QUEST_FLAGS_COMPLETION_AREA_TRIGGER)))
            return false;
        uint16 const slot = bot->FindQuestSlot(questId);
        if (slot >= MAX_QUEST_LOG_SIZE || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;
        for (QuestObjective const& objective : quest->GetObjectives())
            if (!(objective.Flags & (QUEST_OBJECTIVE_FLAG_OPTIONAL | QUEST_OBJECTIVE_FLAG_PART_OF_PROGRESS_BAR))
                && !bot->IsQuestObjectiveComplete(slot, quest, objective))
                return false;
        return true;
    }

    bool NeedsExplorationCredit(Player* bot, uint32 questId)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
        if (!quest || bot->FindQuestSlot(questId) >= MAX_QUEST_LOG_SIZE)
            return false;
        if (bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
            return false;

        if (quest->HasFlag(QUEST_FLAGS_COMPLETION_AREA_TRIGGER))
            return true;

        for (QuestObjective const& objective : quest->GetObjectives())
            if (objective.Type == QUEST_OBJECTIVE_AREATRIGGER)
                return true;

        return false;
    }

    /// \a at as "id (map M, x, y, z, radius R)", for the step diagnostics.
    std::string DescribeAreaTrigger(AreaTriggerEntry const* at)
    {
        if (!at)
            return "missing from AreaTrigger.db2";

        return "id " + std::to_string(at->ID) + " (map " + std::to_string(uint32(at->ContinentID))
            + ", " + std::to_string(int32(at->Pos.X)) + ", " + std::to_string(int32(at->Pos.Y))
            + ", " + std::to_string(int32(at->Pos.Z)) + ", radius " + std::to_string(uint32(at->Radius))
            + ", shape " + std::to_string(int32(at->ShapeType)) + ")";
    }
}

namespace BotQuestDetail
{
    std::unordered_map<uint32, std::vector<uint32>> const& GetSaiSpellCasterIndex()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            std::unordered_map<int64, std::vector<uint32>> spellsOfList;      // timed action list id -> spells it casts
            std::unordered_map<int64, std::vector<uint32>> directSpells;      // creature entry -> spells
            std::vector<std::pair<uint32, std::vector<int64>>> calls;         // creature entry -> lists it calls
            // Getters match the column types (source_type/action_type tinyint unsigned, entryorguid bigint,
            // action_param* int unsigned): a narrower getter ASSERTs on a value it would truncate.
            if (QueryResult result = BotPerf::Timed(BotPerf::Id::SyncOnceIndex, [&] { return WorldDatabase.Query("SELECT source_type, entryorguid, action_type, action_param1, action_param2,"
                    " action_param3, action_param4, action_param5, action_param6 FROM smart_scripts"
                    " WHERE action_type IN (11, 80, 87, 88)"); }))
                do
                {
                    Field* f = result->Fetch();
                    uint8 const sourceType = f[0].GetUInt8();
                    int64 const owner = f[1].GetInt64();
                    uint8 const action = f[2].GetUInt8();
                    if (action == 11)
                    {
                        if (sourceType == 9)
                            spellsOfList[owner].push_back(f[3].GetUInt32());
                        else if (sourceType == 0 && owner > 0)
                            directSpells[owner].push_back(f[3].GetUInt32());
                        continue;
                    }
                    if (sourceType != 0 || owner <= 0 || owner > int64(std::numeric_limits<uint32>::max()))
                        continue;
                    std::vector<int64> lists;
                    if (action == 80)
                        lists.push_back(f[3].GetUInt32());
                    else if (action == 87)
                    {
                        for (int i = 3; i < 9; ++i)
                            if (uint32 const id = f[i].GetUInt32())
                                lists.push_back(id);
                    }
                    else
                    {
                        int64 const first = f[3].GetUInt32();
                        int64 const last = f[4].GetUInt32();
                        for (int64 id = first; id > 0 && id <= last && id < first + 16; ++id)
                            lists.push_back(id);
                    }
                    calls.emplace_back(uint32(owner), std::move(lists));
                } while (result->NextRow());
            for (auto const& [entry, spells] : directSpells)
                for (uint32 spell : spells)
                    built[spell].push_back(uint32(entry));
            for (auto const& [entry, lists] : calls)
                for (int64 list : lists)
                    if (auto const itr = spellsOfList.find(list); itr != spellsOfList.end())
                        for (uint32 spell : itr->second)
                            built[spell].push_back(entry);
            for (auto& pair : built)
                SortUnique(pair.second);
            return built;
        }();
        return index;
    }
}

namespace
{
    /// The creature entries whose SmartAI casts a spell with a KILL_CREDIT/KILL_CREDIT2 effect naming \a creditEntry.
    std::vector<uint32> GetCreditCasterEntries(uint32 creditEntry)
    {
        std::vector<uint32> casters;
        auto const& spellIndex = GetSpellCreditIndex();
        auto const& casterIndex = GetSaiSpellCasterIndex();
        if (auto const itr = spellIndex.find(creditEntry); itr != spellIndex.end())
            for (uint32 spell : itr->second)
                if (auto const c = casterIndex.find(spell); c != casterIndex.end())
                    casters.insert(casters.end(), c->second.begin(), c->second.end());
        SortUnique(casters);
        return casters;
    }
}

uint32 BotQuestMgr::ResolveStepQuest(State& state, BotGuideStep const& step) const
{
    if (step.QuestId)
        return step.QuestId;

    if (!state.Route)
        return state.CurrentQuest;

    // Zygor puts the quest id on the `collect`/`objective` line, not on the
    // `kill` that feeds it. Prefer a quest-bearing step in the same `Order`
    // group (forward first, then back) over the last objective seen, so a kill
    // is gated by its own quest (e.g. Blackrock Invasion, not the fire quest
    // that ran just before it).
    uint32 const forwardLimit = std::min<uint32>(state.Step + 8, uint32(state.Route->Steps.size()));
    for (uint32 i = state.Step + 1; i < forwardLimit; ++i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i];
        if (candidate.Order != step.Order)
            break;
        if (candidate.QuestId)
            return candidate.QuestId;
    }

    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i - 1];
        if (candidate.Order != step.Order)
            break;
        if (candidate.QuestId)
            return candidate.QuestId;
    }

    // A row whose done rule names one quest (`|complete readyq(N) or completedq(N)`) belongs to that quest.
    uint32 condQuest = 0;
    for (BotGuideStepCondition const& cond : step.Conditions)
    {
        if (cond.StepRole != BotGuideStepCondition::Role::Complete || cond.Negate || !cond.HasArg1 || cond.Arg1 <= 0)
            continue;
        if (cond.KindId != BotGuideCondKind::QuestReady && cond.KindId != BotGuideCondKind::QuestCompleted
            && cond.KindId != BotGuideCondKind::ObjectiveRemaining)
            continue;
        if (condQuest && condQuest != uint32(cond.Arg1))
        {
            condQuest = 0;
            break;
        }
        condQuest = uint32(cond.Arg1);
    }
    if (condQuest)
        return condQuest;

    return state.CurrentQuest;
}

namespace BotQuestDetail
{
    bool ApproachCreditsEntry(uint32 entry, uint32 creditEntry)
    {
        return ApproachCreditRange(entry, creditEntry) > 0.0f;
    }

    bool TimedActionListCredits(uint32 creditEntry)
    {
        auto const& index = GetSaiCreditIndex();
        auto const sources = index.find(creditEntry);
        return sources != index.end() && std::ranges::any_of(sources->second, [](SaiCreditSource const& source)
        {
            return source.first == SMART_SCRIPT_TYPE_TIMED_ACTIONLIST;
        });
    }
}

void BotQuestMgr::MoveCursorBack(State& state, uint32 row)
{
    state.Step = row;
    state.EvWhy = "rewind";
    ResetStepInteraction(state);
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    ClearTravelPlan(state);
    state.CursorDirty = true;
}

bool BotQuestMgr::AnnounceQuestAreaTrigger(Player* bot, State& state, uint32 questId)
{
    for (uint32 triggerId : GetQuestAreaTriggers(questId))
    {
        AreaTriggerEntry const* at = sAreaTriggerStore.LookupEntry(triggerId);
        if (!at || uint32(at->ContinentID) != bot->GetMapId())
            continue;

        if (bot->IsInAreaTrigger(at))
        {
            // Inside: the client stand-in (BotMgr::ReportAreaTriggers) reports the entry,
            // as a client does, and the handler credits the objective. The step waits.
            return true;
        }

        // Walk to a trigger only when it sits at the exploration point the guide
        // itself names. The bound rows cannot be trusted further than that: quest
        // 62's sit ~600 yd away at (x, 0, 0) under the world, and a bot that
        // walked to them died in the mine, 35 yd short.
        if (!state.Route || state.Step >= state.Route->Steps.size())
            continue;

        BotGuideStep const& step = state.Route->Steps[state.Step];
        if (!step.HasCoordinate())
            continue;

        float guideX = 0.0f;
        float guideY = 0.0f;
        float guideZ = 0.0f;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, guideX, guideY, guideZ))
            continue;

        // Compare in 2D: a tunnel trigger's Z sits well below the surface, which
        // is exactly the case that must not be walked to from the entrance.
        float const dx = at->Pos.X - guideX;
        float const dy = at->Pos.Y - guideY;
        if (std::sqrt(dx * dx + dy * dy) > BOT_TRIGGER_AT_POINT_RANGE)
            continue;

        WalkToTarget(bot, state, at->Pos.X, at->Pos.Y, at->Pos.Z);
        return true;
    }

    return false;
}

bool BotQuestMgr::HasIncompleteQuestItemObjective(Player* bot, uint32 questId, uint32 guideItemId) const
{
    // Both halves are needed: an item *of this quest* to use, and an objective to use it on. The
    // interaction-objective test also requires the quest to still be INCOMPLETE, so a FAILED quest
    // no longer keeps the step waiting for an item it can no longer use (TryUseQuestItemOnObjective
    // already refuses that state).
    if (!bot || !questId)
        return false;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return false;

    Item* item = FindUsableQuestItem(bot, guideItemId);
    if (!item && !guideItemId)
        item = FindUsableQuestItem(bot);

    if (!item || !IsQuestItemForQuest(item, GetItemOnUseSpell(item), quest, guideItemId))
        return false;

    // An item whose spell consumes reagents the bot does not hold yet is not waited for.
    if (SpellInfo const* useInfo = sSpellMgr->GetSpellInfo(GetItemOnUseSpell(item), DIFFICULTY_NONE))
        if (SpellReagentsMissing(bot, item, useInfo))
            return false;

    return HasIncompleteInteractionObjective(bot, questId);
}

bool BotQuestMgr::QuestHasActionableStep(State const& state, uint32 questId) const
{
    if (!state.Route || !questId)
        return false;

    // The quest's own steps are one contiguous block of the route (the compiled
    // order *is* the guide's), so an unbound interaction line the compiler could
    // not attribute to a quest (`|q` absent) sits inside it. Only a `click` with a
    // gameobject is allowed to count from that neighbourhood: it is the one
    // interaction a quest's own spawn-less objective is delivered by in this data
    // (quest 26736's Kurzen Cage), while the `talk` steps a
    // block carries between its accept and its turn-in are the ordinary
    // "talk to the giver" lines and credit nothing.
    size_t first = state.Route->Steps.size();
    size_t last = 0;
    for (size_t i = 0; i < state.Route->Steps.size(); ++i)
    {
        if (state.Route->Steps[i].QuestId != questId)
            continue;

        first = std::min(first, i);
        last = std::max(last, i);
    }

    if (first > last)
        return false;

    for (size_t i = first; i <= last; ++i)
    {
        BotGuideStep const& step = state.Route->Steps[i];

        if (!step.QuestId && step.Action == BotGuideAction::Click && step.GameObjectId)
            return true;

        if (step.QuestId != questId)
            continue;

        switch (step.Action)
        {
            // These resolve their own target from the world (a dropper, a spawn
            // grid, a friendly NPC), so the step itself carries all it needs.
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Collect:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                return true;

            // A hint step is only executable when it names where to go or what to
            // interact with: DoHint's own order is NPC, quest item, walk, and with
            // none of the three it can do nothing but advance.
            case BotGuideAction::Objective:
            case BotGuideAction::Complete:
                if (step.HasCoordinate() || step.NpcId || step.GameObjectId || step.ItemId)
                    return true;
                break;

            default:
                break;
        }
    }

    return false;
}

bool BotQuestMgr::LaterStepDeliversQuest(State const& state, uint32 questId) const
{
    if (!state.Route || !questId)
        return false;

    for (size_t i = size_t(state.Step) + 1; i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& later = state.Route->Steps[i];
        if (!later.QuestId && later.Action == BotGuideAction::Click && later.GameObjectId)
            return true;
        if (later.QuestId != questId)
            continue;
        // The quest's turn-in ends its block: nothing after it delivers this quest's event.
        return later.Action != BotGuideAction::TurnIn;
    }

    return false;
}

bool BotQuestMgr::LaterRowNamesOpenObjective(Player* bot, State const& state, uint32 questId) const
{
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    if (!state.Route || !quest || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;
    for (std::size_t i = std::size_t(state.Step) + 1; i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& later = state.Route->Steps[i];
        if (later.QuestId != questId)
            continue;
        if (later.Action == BotGuideAction::TurnIn)
            return false;
        if (QuestObjective const* const objective = GetGuideQuestObjective(quest, later.ObjectiveIndex);
            objective && !IsGuideQuestObjectiveDone(bot, questId, *objective))
            return true;
    }
    return false;
}

void BotQuestMgr::DoHint(Player* bot, State& state, BotGuideStep const& step)
{
    // A `collect` row with no quest of its own (Zygor's `collect <item> |n` ahead of the `use` that turns the item into
    // the objective item) gathers its item for the quest on the log whose ITEM objective names it (the core's own
    // Player::GetQuestObjectiveForItem, the rule its quest loot follows): the row hunts the item under that quest while
    // the objective is open, and is done once it is full.
    if (step.Action == BotGuideAction::Collect && !step.QuestId && step.ItemId)
    {
        if (QuestObjective const* objective = bot->GetQuestObjectiveForItem(step.ItemId, true))
        {
            BotGuideStep adopted = step;
            adopted.QuestId = objective->QuestID;
            DoHint(bot, state, adopted);
            return;
        }
        if (bot->GetQuestObjectiveForItem(step.ItemId, false))
        {
            BOT_QUEST_DIAG(bot, state, "the quest objective naming the row's item is full");
            state.EvDoneWhy = "item_objective_full";
            Advance(bot, state);
            return;
        }
    }

    // A zone change through the spellcaster object at the step point (a portal): use it the way a client's click
    // does (GameObject::Use casts its spell on the user); the step ends when the zone condition holds.
    if (step.Action == BotGuideAction::Objective)
    {
        if (GameObject* caster = FindStepZoneExitCaster(bot, step))
        {
            if (step.QuestId)
                state.CurrentQuest = step.QuestId;
            if (bot->IsBeingTeleported() || bot->HasUnitState(UNIT_STATE_CASTING))
                return;
            if (!caster->IsWithinDistInMap(bot))
            {
                BOT_QUEST_DIAG(bot, state, "walking to spellcaster '" + caster->GetName() + "' (entry "
                    + std::to_string(caster->GetEntry()) + ") for the step's zone change",
                    std::to_string(uint32(bot->GetDistance(caster))) + " yd away");
                WalkToTarget(bot, state, caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ());
                return;
            }
            uint32 const now = getMSTime();
            if (state.LastPaidGossipMs && getMSTimeDiff(state.LastPaidGossipMs, now) < 5000)
                return;     // the last use's cast/teleport is still under way
            state.LastPaidGossipMs = now;
            if (bot->isMoving())
                bot->StopMoving();
            InteractEv("use", bot, state, caster->GetEntry(), caster->GetGUID(), step.QuestId, "used").Str("kind", "spellcaster")
                .UInt("spell", caster->GetGOInfo()->spellCaster.spell).Str("why", "zone_change").Emit();
            caster->Use(bot);
            BotReportGameObjectUse(bot, caster);
            return;
        }
    }

    // A completable arrival row whose quest is complete in the log is done by its goto distance test
    // (IsStepSatisfied), which the cursor reads: the bot gets there. A `|noway` row is reached by its step's walk row
    // (the pad it was walked onto): it stands on that point, on its exact spot, until the transport lands it; without
    // a walk row it is a hop (advanced; the router takes the bot to the next step). Any other walks to its point.
    if (IsCompletableArrivalRow(step) && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_COMPLETE
        && !bot->IsQuestRewarded(step.QuestId) && state.Route)
    {
        state.CurrentQuest = step.QuestId;
        BotGuideStep const* const walk = step.NoWalk ? WalkRowBefore(*state.Route, state.Step) : nullptr;
        if (!step.NoWalk || walk)
        {
            BotGuideStep const& target = walk ? *walk : step;
            float x = 0.0f, y = 0.0f, z = 0.0f;
            if (!sBotGuideMgr->ResolveCoordinate(bot, target, x, y, z))
                BOT_QUEST_DIAG(bot, state, "arrival row's coordinate could not be resolved");
            else if (!walk)
            {
                if (AtArrivalRowPoint(bot, step))
                {
                    BOT_QUEST_DIAG(bot, state, "arrival row reached", Trinity::StringFormat("{:.1f} yd (2D)", bot->GetExactDist2d(x, y)));
                    Advance(bot, state);
                }
                // WalkToTarget's arrival (3D, less the bot's reach) is wider than the row's 2D radius: a bot it holds
                // as arrived outside that radius steps in to half of it.
                else if (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE)
                    MoveToArriving(bot, state, x, y, z, 0.5f * (step.ArriveRadius > 0.0f ? step.ArriveRadius : BOT_ARRIVE_RANGE));
                else
                    WalkToTarget(bot, state, x, y, z);
            }
            else if (bot->IsBeingTeleported())
                return;
            else if (bot->GetExactDist2d(x, y) > 2.0f * BOT_ARRIVE_RANGE)
            {
                // Not on the walk row's point (staged or resumed onto this row): walk there first; the wait starts on it.
                state.NowayWaitStep = UINT32_MAX;
                WalkToTarget(bot, state, x, y, z);
            }
            else if (state.NowayWaitStep != state.Step || state.NowayWaitRoute != state.Route)
            {
                state.NowayWaitStep = state.Step;
                state.NowayWaitRoute = state.Route;
                state.NowayWaitMs = getMSTime();
            }
            // A walk row whose transport the controller does not take (a portal or lift to click, a gossip) lands the
            // bot nowhere: after the wait the row is a hop (advanced; the router takes the bot to the next step).
            else if (getMSTimeDiff(state.NowayWaitMs, getMSTime()) >= NOWAY_ARRIVAL_WAIT_MS)
            {
                BOT_QUEST_DIAG(bot, state, "no `|noway` arrival from the walk row's point; advancing as the hop",
                    Trinity::StringFormat("{} s, {:.1f} yd (2D) of the walk point", NOWAY_ARRIVAL_WAIT_MS / 1000, bot->GetExactDist2d(x, y)));
                state.EvDoneWhy = "noway_arrival_wait_ended";
                Advance(bot, state);
            }
            else if (bot->GetExactDist2d(x, y) > 1.0f && !bot->isMoving())
            {
                // The walk row's arrival (3 yd) can stop the bot at the edge of a pad whose aura reaches 3 yd from
                // its trigger: the exact point is the pad's centre.
                BOT_QUEST_DIAG(bot, state, "onto the walk row's exact point for the `|noway` arrival",
                    Trinity::StringFormat("{:.1f} yd (2D)", bot->GetExactDist2d(x, y)));
                bot->GetMotionMaster()->MovePoint(0, x, y, z);
            }
            else
                BOT_QUEST_DIAG(bot, state, "at the walk row's point, waiting for the `|noway` arrival",
                    Trinity::StringFormat("quest {} complete, arrival {:.0f} yd", step.QuestId, step.ArriveRadius));
            return;
        }
    }

    if (step.QuestId)
    {
        state.CurrentQuest = step.QuestId;

        QuestStatus const status = bot->GetQuestStatus(step.QuestId);
        if (status == QUEST_STATUS_NONE || status == QUEST_STATUS_COMPLETE || status == QUEST_STATUS_REWARDED)
        {
            BOT_QUEST_DIAG(bot, state, std::string("objective step's quest is not active (")
                + QuestStatusName(status) + ")");
            Advance(bot, state);
            return;
        }

        // The aura the step waits for comes from an extra action button the bot holds: press it.
        if (CastOverrideSpellForAura(bot, state, step))
            return;

        // The row's own objective is still open and the quest's `|invehicle` leg just before it is where its credit
        // comes from (Luminous Wings 86806: Distressed civilians are rescued only by the Empowered Dragonhawk 240226's
        // Grappling Rope): a bot that is not seated (the vehicle died, or it was never boarded) rides the leg again
        // instead of reaching the point on foot and advancing with nothing credited.
        // Only a leg whose row names a spellclick creature (the vehicle a player right-clicks) is ridden again; a scene
        // `|invehicle` leg has nothing to board.
        if (step.Action == BotGuideAction::Objective && step.ObjectiveIndex >= 1 && state.Route && !bot->GetVehicle()
            && !StepOwnObjectiveFull(bot, step, step.QuestId))
        {
            BotGuideStep const* clickLeg = nullptr;
            for (uint32 i = state.Step; i > 0 && state.Step - i < 6; --i)
            {
                BotGuideStep const& row = state.Route->Steps[i - 1];
                if (row.InVehicle && row.QuestId == step.QuestId)
                {
                    auto const clicks = sObjectMgr->GetSpellClickInfoMapBounds(row.NpcId);
                    if (row.NpcId && clicks.begin() != clicks.end())
                        clickLeg = &row;
                    break;
                }
            }
            // A bound leg already done (its click's credit is held) would be passed again at once: its NPC is clicked
            // from this row instead.
            if (clickLeg)
            {
                if (clickLeg->Bound && IsBoundStepDone(bot, *clickLeg)
                        ? ReboardQuestVehicle(bot, state, step, step.QuestId)
                        : RewindToVehicleLeg(bot, state, step, step.QuestId))
                    return;
            }
        }
    }

    if (step.Action == BotGuideAction::Objective && SummonByTalk(bot, state, step))
        return;

    // A quest-less objective row naming a gossip option and no creature picks it from a creature at its point.
    if (step.Action == BotGuideAction::Objective && !step.QuestId && !step.NpcId && PickTalkStepGossipOption(bot, state, step))
        return;

    // An open required objective nothing in the world data credits (no spawn, no KillCredit1/KillCredit2, no
    // SmartAI credit: a client-side course such as skyriding rings) is credited at the point the guide names for it;
    // a point no walk path reaches is where the mechanic lands a player, and the bot is set down there.
    if (step.Action == BotGuideAction::Objective && step.QuestId && step.HasCoordinate()
        && !UncreditableObjectives(bot, step.QuestId).empty())
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
        {
            bool const setDown = state.GlideStep == state.Step && state.GlideRoute == state.Route;
            if (setDown || WithinStepArriveRadius(bot, step, x, y, z)
                || (bot->GetDistance(x, y, z) <= BOT_ARRIVE_RANGE && !BotTravelMgr::InAir(bot)))
            {
                if (!AwaitsQuestScriptCredit(bot, state, step) && MechanicSkipObjectives(bot, state, step))
                    return;
            }
            else if (MechanicSkipGlideToRow(bot, state, step, x, y, z))
                return;
        }
    }

    // The interaction credit for the preceding `talk`
    // leg (`state.LastInteractNpcId`) is the bound `talk` row's own (DoBoundTalk): the
    // compiler binds that talk line to its step's `|q` objective and emits no objective row.

    // Interaction objectives are sometimes completed by using the quest item
    // the giver provided (Milly's Fire Extinguisher). Do it before walking to
    // the objective's hint coordinate: the coordinate may itself sit inside a
    // hazard the item is supposed to remove.
    bool const collectingOwnItem = CollectRowItemObjectiveOpen(bot, step);
    if (step.QuestId && !collectingOwnItem && TryUseQuestItemOnObjective(bot, state, step.QuestId, step.ItemId))
        return;

    // The row's own objective creature is a friendly gossip creature its own SmartAI credits (`click Lush Seed Pod+`).
    if (GossipObjectiveCreature(bot, state, step))
        return;

    // The row's objective creature is a credit-only entry a nearby creature's SmartAI gossip hello gives: that hello
    // at the creature within reach of the row's point, retried a few times while it credits nothing.
    // A `collect` row's ITEM objective whose item a nearby creature's gossip hello adds is that hello the same way.
    if (((step.Action == BotGuideAction::Objective && !step.NpcId) || step.Action == BotGuideAction::Collect) && step.QuestId
        && !state.ObjectiveCreditStalled)
    {
        if (CreditGossipHelloRowObjective(bot, state, step, /*forgetRow*/ false))
            return;
    }

    // A row naming no creature, gameobject or item whose own objective is an open MONSTER objective is that
    // objective's kill when the world spawns a creature crediting it that the bot may fight: the row hunts those
    // creatures as a `kill` row does, and walks up to a friendly one whose script credits that. The guide's own way to the
    // credit (a vehicle, a minigame the core does not run) is not needed for a kill credit. A row with no objective index takes the quest's only open MONSTER objective.
    if ((step.Action == BotGuideAction::Objective || step.Action == BotGuideAction::Collect) && step.QuestId && !step.NpcId
        && !step.GameObjectId && !step.ItemId && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
    {
        Quest const* const quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* own = nullptr;
        if (quest && step.ObjectiveIndex >= 1)
            own = GetGuideQuestObjective(quest, step.ObjectiveIndex);
        else if (quest && step.ObjectiveIndex < 0)
        {
            uint32 open = 0;
            for (QuestObjective const& candidate : quest->Objectives)
                if (candidate.Type == QUEST_OBJECTIVE_MONSTER && candidate.ObjectID > 0 && candidate.StorageIndex >= 0
                    && !IsGuideQuestObjectiveDone(bot, step.QuestId, candidate))
                {
                    own = &candidate;
                    ++open;
                }
            if (open != 1)
                own = nullptr;
        }
        // A progress bar fills from the kills of its parts.
        bool const bar = own && own->Type == QUEST_OBJECTIVE_PROGRESS_BAR;
        if (own && (bar || (own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0 && own->StorageIndex >= 0))
            && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own))
        {
            std::vector<uint32> creditors;
            if (bar)
                AddProgressBarKillTargets(bot, step.QuestId, own, creditors);
            else
                creditors = GetKillCreditCreatures(uint32(own->ObjectID));
            if (!bar && creditors.empty() && SummoningTalkNpc(*own, step.GossipOptionId)
                && bot->FindNearestCreature(uint32(own->ObjectID), BOT_CREATURE_SEARCH_RANGE, true))
                creditors.push_back(uint32(own->ObjectID));
            std::vector<uint32> prey;
            std::vector<Creature*> const seenCreditors = NearestOfEachEntry(bot, creditors, BOT_CREATURE_SEARCH_RANGE, true);
            for (std::size_t i = 0; i < creditors.size(); ++i)
            {
                uint32 const entry = creditors[i];
                // A spawned one in sight answers for itself; otherwise its template's faction and flags do. One another
                // player fights is prey too: the hunt goes on to the next.
                bool fightable = false;
                if (Creature* const seen = seenCreditors[i])
                    fightable = BotTargetMgr::IsFightable(bot, seen, nullptr, &creditors)
                        || (!seen->GetTapList().empty() && !seen->isTappedBy(bot) && bot->IsValidAttackTarget(seen));
                else if (CreatureTemplate const* const info = sObjectMgr->GetCreatureTemplate(entry))
                {
                    FactionTemplateEntry const* const mine = bot->GetFactionTemplateEntry();
                    FactionTemplateEntry const* const theirs = sFactionTemplateStore.LookupEntry(info->faction);
                    fightable = mine && theirs && !mine->IsFriendlyTo(theirs) && info->type != CREATURE_TYPE_NON_COMBAT_PET
                        && info->type != CREATURE_TYPE_TOTEM
                        && !(info->unit_flags & (UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_IMMUNE_TO_PC | UNIT_FLAG_UNINTERACTIBLE));
                }
                if (fightable || ApproachCreditsEntry(entry, bar ? entry : uint32(own->ObjectID)))
                    prey.push_back(entry);
            }
            // The friendly creatures whose spell click fills a part of the bar are gone to as well, spawn after spawn.
            if (bar)
                for (QuestObjective const& part : quest->GetObjectives())
                    if (IsBarCreaturePart(part) && bot->GetQuestObjectiveData(part) < part.Amount)
                        if (auto const click = GetSpellClickCreditIndex().find(uint32(part.ObjectID)); click != GetSpellClickCreditIndex().end())
                            for (auto const& [entry, spellId] : click->second)
                                if (IsFriendlyCreditStandIn(bot, entry) && std::ranges::find(prey, entry) == prey.end())
                                    prey.push_back(entry);
            if (!prey.empty())
            {
                if (state.ObjectiveKillStep != state.Step || state.ObjectiveKillRoute != state.Route)
                {
                    state.ObjectiveKillStep = state.Step;
                    state.ObjectiveKillRoute = state.Route;
                    // The layer's hunt point resolves again without the row's point.
                    state.LayerHints.PointTried = false;
                    state.LayerHints.HasPoint = false;
                    // The trip the step opened to the row's point ends: the hunt walks to the creature's spawn.
                    if (state.Trip.Mode && !state.Trip.ForRoute && !state.CrossMapActive)
                    {
                        CloseTripEvent(bot, state, "arrived", "the row hunts its quest's kill objective");
                        ClearTravelPlan(state);
                        state.HasMoveTarget = false;
                    }
                    GuideEv("step", "objective_kill", bot, state).UInt("quest", step.QuestId).UInt("objective", own->ID)
                        .UInt("creature", uint32(own->ObjectID)).UInt("prey", prey.front()).UInt("prey_entries", uint32(prey.size()))
                        .Emit();
                }
                BotGuideStep kill = step;
                kill.Action = BotGuideAction::Kill;
                kill.TargetIds = std::move(prey);
                // The row's point is the guide's way to the credit, not the creatures' camp: with none in sight the
                // hunt walks to the nearest spawn of the creature.
                kill.HasWorldCoordinate = false;
                DoKill(bot, state, kill);
                return;
            }
        }
    }

    // An arrival row is done at its point when a later row of the quest names an objective that is still open: that row
    // gets the credit, and hunting its item from here would search round the wrong place.
    if (IsCompletableArrivalRow(step) && LaterRowNamesOpenObjective(bot, state, step.QuestId) && AtArrivalRowPoint(bot, step))
    {
        BOT_QUEST_DIAG(bot, state, "arrival row reached, a later row names the open objective");
        Advance(bot, state);
        return;
    }

    // A quest-item objective that is still incomplete must not be skipped just
    // because the bot happens to be standing on the hint coordinate. Walk to
    // the coordinate if needed, then keep trying (the watchdog / next item use
    // handles the rest). This is what lets an 8-fire objective finish in one
    // pass instead of one fire per turn-in retry.
    // A row naming no item whose quest has an open GAMEOBJECT objective is that object's credit (a goober's use), not
    // an item use: a quest item the bot carries from an earlier row is not waited for here.
    uint32 ownGameObjectEntry = 0;
    bool const gameObjectCredit = step.Action == BotGuideAction::Objective && !step.ItemId && step.QuestId
        && FindIncompleteGameObjectObjective(bot, step.QuestId, ownGameObjectEntry);
    if (step.QuestId && !gameObjectCredit && !collectingOwnItem
        && HasIncompleteQuestItemObjective(bot, step.QuestId, step.ItemId))
    {
        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                WalkToTarget(bot, state, x, y, z);
        }

        BOT_QUEST_DIAG(bot, state, "waiting to use the quest item on the remaining objective",
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, step.QuestId)));
        return;
    }

    // A quest whose ITEM objective has no drop source at all - neither a
    // creature nor a gameobject loots the item - can never be credited by
    // hunting. The hunt below resolves its prey from `creature_loot_template` /
    // `gameobject_loot_template`, so with both empty there is nothing for the
    // controller to walk *to*: falling through to the hint handling below walks
    // the step's coordinate for the whole travel budget (`Bot.Questing.TravelTimeout`,
    // 900 s) and is then recorded as `objective_unreachable` - a row that blames
    // the walk for a defect of the data. Record `no_drop_source` and give the
    // quest up for this route pass instead.
    //
    // The give-up is not permanent: `character_bot_route.giveups` restores it only
    // while this row is open, so fixing the data - or a mechanism the
    // runtime does not model (a reward handed out by another turn-in, a spell that
    // creates the item) - gets another attempt on the next route pass.
    if (step.QuestId)
    {
        uint32 itemId = 0;
        // A creature whose spell click stores the item in the bags is its source: walk to it and click it.
        if (!gameObjectCredit && FindStepHuntItem(bot, step, itemId) && GetItemSourceCreatures(itemId).empty()
            && GetItemSourceGameObjects(itemId).empty() && !GetItemSpellClickCreatures(itemId).empty())
        {
            if (SpellClickStepCreature(bot, state, step, GetItemSpellClickCreatures(itemId), "item_spell_click", /*walkToSpawn*/ true))
                return;
            BOT_QUEST_DIAG(bot, state, "no creature in sight whose spell click hands out item " + std::to_string(itemId)
                + " for quest " + std::to_string(step.QuestId));
        }
        else if (!gameObjectCredit && FindStepHuntItem(bot, step, itemId)
            && GetItemSourceCreatures(itemId).empty() && GetItemSourceGameObjects(itemId).empty())
        {
            std::string detail = DescribeMissingDropSource(itemId);

            // A gold vendor with a spawn on this map sells the item: buy it here (the step stays
            // current; the next tick finds the objective complete).
            uint32 vendorEntry = 0;
            float vx = 0.0f, vy = 0.0f, vz = 0.0f, bestDist = 0.0f;
            for (uint32 entry : GetItemGoldVendors(itemId))
            {
                float x = 0.0f, y = 0.0f, z = 0.0f;
                if (!FindCreatureSpawn(bot, entry, x, y, z))
                    continue;
                float const d = (x - bot->GetPositionX()) * (x - bot->GetPositionX()) + (y - bot->GetPositionY()) * (y - bot->GetPositionY());
                if (!vendorEntry || d < bestDist)
                {
                    vendorEntry = entry; vx = x; vy = y; vz = z; bestDist = d;
                }
            }
            if (vendorEntry)
            {
                BotGuideStep buy = step;
                buy.Action = BotGuideAction::Buy;
                buy.ItemId = itemId;
                buy.NpcId = vendorEntry;
                float const pt[3] = { vx, vy, vz };
                char const* reason = "";
                if (BuyCore(bot, state, buy, "collect_fallback", reason, pt) != BuyResult::Failed)
                    return;
                detail += std::string("; vendor fallback: ") + reason;
            }
            // The accept hands it out, and a quest taken before its data did so never got it.
            if (RetakeQuestForSourceItem(bot, state, step.QuestId, itemId))
                return;
            RecordProblem(bot, state, step.QuestId, PROBLEM_NO_DROP_SOURCE, detail);
            FailStep(bot, state, step.QuestId, PROBLEM_NO_DROP_SOURCE,
                "nothing in this world loots item " + std::to_string(itemId) + ": " + detail);
            return;
        }
    }

    // An item objective (e.g. 8x Large Candle for Kobold Candles) is only
    // credited by *looting* the drop, and the compiled `collect` step carries no
    // creature id: Zygor names the mob on a sibling `kill` step, and several
    // guides omit even that. Resolve the drop source from the world database and
    // hunt it exactly like a `kill` step. Item objectives with no known drop
    // source fall through to the hint-coordinate handling below.
    //
    // A `collect` of a source item (one the quest hands out and the
    // player turns into the objective item, not an objective itself) hunts the
    // step's own item - the objective item has no loot source, and the gate
    // above would otherwise give the quest up at the step that loots its source.
    if (step.QuestId)
    {
        // A row whose own open MONSTER objective the spell of an object at its point credits takes that object: the hunt
        // for a chest item of the quest would open another row's chest first.
        if (step.ObjectiveIndex >= 1 && !step.ItemId && !step.GameObjectId)
            if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
                own && own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0 && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own)
                && SpellCreditObjectAtRowPoint(bot, step, uint32(own->ObjectID)) && CreditGameObjectDeliveredObjective(bot, state, step))
                return;

        uint32 itemId = 0;
        if (FindStepHuntItem(bot, step, itemId))
        {
            // the spawns the hunt below empties are remembered
            // for *this* step and *this* item. A different step - or a hunt that
            // moved on to the quest's other item objective once this one filled
            // up - starts a fresh list, so one item's spawns never stand in for
            // the other's.
            if (state.HuntSpawnStep != state.Step || state.HuntSpawnItemId != itemId)
            {
                state.HuntSpawnStep = state.Step;
                state.HuntSpawnItemId = itemId;
                state.HuntEmptiedSpawns.clear();
            }

            // Creatures first: a mob the guide names is the drop source of most
            // item objectives, and killing it is what a player would do. An object that hands out many times more
            // comes before them.
            std::vector<uint32> const& sources = GetItemSourceCreatures(itemId);
            float objectX = 0.0f, objectY = 0.0f, objectZ = 0.0f;
            bool const objectsFirst = !sources.empty() && ObjectsOutyieldCreatures(itemId)
                && std::ranges::any_of(GetItemSourceGameObjects(itemId), [&](uint32 entry) { return FindGameObjectSpawn(bot, entry, objectX, objectY, objectZ); });
            if (!sources.empty() && !objectsFirst)
            {
                // The droppers are the target layer's objectives (it engages them on
                // its decision, from wherever the bot stands); the step walks to them and hunts
                // their spawns.
                if (HandObjectivesToLayer(bot, state, sources, step.QuestId, itemId))
                    return;

                if (Creature* const source = FindNearestOfEntries(bot, sources, BOT_QUEST_ITEM_SEARCH_RANGE, /*attackableOnly*/ true);
                    source && WalkableObjective(bot, state, source))
                {
                    ApproachUnfoughtObjective(bot, state, source);
                    return;
                }

                // A dropper whose spawns are all in a phase the bot does not hold:
                // the ledger explains the stall.
                if (std::string const phasedDetail = DescribePhasedAwayItemSource(bot, itemId); !phasedDetail.empty())
                    RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);

                // A dropper the bot cannot *see* yet is still a dropper. The search
                // above is a visibility-filtered one (`IsValidAttackTarget` ->
                // `CanSeeOrDetect`), so a source whose creature is undetectable from
                // where the bot stands is invisible to it while the spawn list is
                // full: Stranglethorn's Elder Shadowmaw Panther (1713) carries the
                // stealth aura 22766 (`creature_template_addon.auras`) and most of its
                // spawns stand within 250 yd of quest 26818's own guide point, yet the
                // step would report "no creature dropping 58813 within
                // 250 yd" on every pass until its budget wrote `objective_no_credit`. Walk to the nearest spawn of a source entry
                // - the same resolution a `kill` step's `MoveToResolved` uses - and
                // the creature is detectable there and the hunt engages it.
                //
                // and *then the next one*. The resolution above is
                // the nearest spawn period, which right after a kill is the spawn the
                // bot is standing on - walking back onto it would wait out its respawn
                // (creature 1713: one kill per ~130 s against `spawntimesecs` 120) while the
                // entry's other spawns stand 30-60 yd away. The spawn the bot has
                // arrived at without a dropper appearing (its creature killed and
                // respawning, or never spawned) - and the spawn a dropper it looted
                // stood on (`LootKilledTarget`) - is remembered, and the walk moves to
                // the entry's next spawn. The walk destination itself is *not* marked:
                // it stays the nearest un-tried spawn until the bot gets there, which
                // is what keeps `MoveToArriving` from re-pathing every tick.
                bool advance = true;
                while (advance)
                {
                    advance = false;

                    for (uint32 entry : sources)
                    {
                        float spawnX = 0.0f;
                        float spawnY = 0.0f;
                        float spawnZ = 0.0f;
                        if (!FindCreatureSpawnNear(bot->GetMapId(), entry, bot->GetPositionX(), bot->GetPositionY(),
                                spawnX, spawnY, spawnZ, &state))
                            continue;

                        float standX = spawnX;
                        float standY = spawnY;
                        float standZ = spawnZ;
                        DryStandPoint(bot, state, standX, standY, standZ);
                        if (bot->GetDistance(standX, standY, standZ) > BOT_ARRIVE_RANGE)
                        {
                            BOT_QUEST_DIAG(bot, state, "no visible creature dropping item " + std::to_string(itemId)
                                + " within " + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE))
                                + " yd for quest " + std::to_string(step.QuestId)
                                + "; walking to the next spawn of a source entry, ("
                                + std::to_string(int32(spawnX)) + ", " + std::to_string(int32(spawnY))
                                + ") (an undetectable source is only visible inside its own range; "
                                + std::to_string(uint32(state.HuntEmptiedSpawns.size())) + " spawn(s) tried here)");
                            WalkToTarget(bot, state, standX, standY, standZ);
                            return;
                        }

                        // Standing on this spawn and still nothing visible: its
                        // creature is not here, so look at the entry's next one
                        // instead of waiting out this one's respawn.
                        RememberEmptiedHuntSpawnPoint(state, spawnX, spawnY, spawnZ);
                        advance = true;
                    }
                }

                // Every spawn of every source entry has been tried this step, or the
                // table has none: fall back to the guide's own point - where the guide
                // says the droppers are, and where their respawns wander into the
                // visibility search. Deliberately *after* the spawn walk:
                // insisting on the guide's point first fights the spawn
                // approach tick by tick and, when the point itself is unreachable,
                // parks the bot in front of it while the known spawns stand 30-60 yd away.
                if (step.HasCoordinate())
                {
                    float x = 0.0f;
                    float y = 0.0f;
                    float z = 0.0f;
                    if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && (DryStandPoint(bot, state, x, y, z), true)
                        && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                    {
                        WalkToTarget(bot, state, x, y, z);   // hunt where the guide points
                        return;
                    }
                }

                BOT_QUEST_DIAG(bot, state, "no creature dropping item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd for quest "
                    + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
                return;
            }

            // No creature drops it, or far fewer than an object does: the source is a gameobject (10958 from
            // Redridge's "Glinting Mud", 13872 from Elwynn's "Bundle of
            // Wood"). Walk to a spawn and loot it
            // the way a client clicks a chest - `StoreLootItem` credits the ITEM
            // objective, so this is the same credit path as the creature hunt.
            if (!GetItemSourceGameObjects(itemId).empty())
            {
                GameObject* source = nullptr;
                if (!state.GameObjectTarget.IsEmpty())
                {
                    source = ObjectAccessor::GetGameObject(*bot, state.GameObjectTarget);
                    if (source && !IsItemSourceGameObject(itemId, source->GetEntry()))
                        source = nullptr;
                    if (source)
                        if (Loot const* loot = source->GetLootForPlayer(bot); loot && loot->isLooted())
                            source = nullptr;   // already emptied it
                    if (source && !BotLootMgr::ChestOpenableBy(bot, source))
                        source = nullptr;   // restocking after its last loot
                    if (source && ItemHuntSkipsChest(bot, state, source, step.GameObjectEntries()))
                        source = nullptr;
                }

                if (!source)
                    source = FindItemSourceGameObject(bot, itemId, BOT_QUEST_ITEM_SEARCH_RANGE, false,
                        [&](GameObject* chest) { return ItemHuntSkipsChest(bot, state, chest, step.GameObjectEntries()); });

                if (source && objectsFirst && HuntSpawnUnreached(bot, state, source->GetPositionX(), source->GetPositionY(), source->GetPositionZ()))
                {
                    BotEvent("Items", "loot", "skip").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("why", "unreached")
                        .UInt("entry", source->GetEntry()).UInt("guid", source->GetGUID().GetCounter()).Emit();
                    if (state.EmptiedChestStep != state.Step)
                    {
                        state.EmptiedChestStep = state.Step;
                        state.EmptiedChests.clear();
                        state.SkipReportedChests.clear();
                    }
                    state.EmptiedChests.push_back(source->GetGUID());
                    state.GameObjectTarget.Clear();
                    return;     // the next tick looks for another
                }

                if (source)
                {
                    state.GameObjectTarget = source->GetGUID();
                    if (LootQuestGameObject(bot, state, source, step.QuestId, itemId))
                        return;
                    // The gameobject yielded nothing: fall through with the target
                    // cleared, so the next tick finds another spawn of the entry.
                }

                if (objectsFirst)
                {
                    if (!NextObjectSourceSpawn(bot, state, GetItemSourceGameObjects(itemId), objectX, objectY, objectZ))
                        return;
                    if (HuntSpawnUnreached(bot, state, objectX, objectY, objectZ))
                        RememberEmptiedHuntSpawnPoint(state, objectX, objectY, objectZ);
                    else
                        RideToTarget(bot, state, objectX, objectY, objectZ);
                    return;
                }

                if (step.HasCoordinate())
                {
                    float x = 0.0f;
                    float y = 0.0f;
                    float z = 0.0f;
                    if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && (DryStandPoint(bot, state, x, y, z), true)
                        && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
                    {
                        WalkToTarget(bot, state, x, y, z);   // hunt where the guide points
                        return;
                    }
                }

                // A container whose spawns are all in a phase the bot does not hold
                // cannot be reached by the search: the ledger says so.
                for (uint32 entry : GetItemSourceGameObjects(itemId))
                    if (std::string const phasedDetail = DescribePhasedAway(bot, "gameobject", entry); !phasedDetail.empty())
                    {
                        RecordProblem(bot, state, step.QuestId, PROBLEM_TARGET_PHASED, phasedDetail);
                        break;
                    }

                BOT_QUEST_DIAG(bot, state, "no gameobject yielding item " + std::to_string(itemId) + " within "
                    + std::to_string(uint32(BOT_QUEST_ITEM_SEARCH_RANGE)) + " yd for quest "
                    + std::to_string(step.QuestId), DescribeTravelTarget(bot, step));
                return;
            }
        }
    }

    // A GAMEOBJECT objective ("use the detonator", "loot the mound") is credited
    // by reaching the gameobject it names: 3 078 guide steps / 816 quests were
    // "walk to the hint coordinate and time out" before this. Tried after the
    // quest-item path above, which is the content's own way of doing some of
    // these, and before the AREATRIGGER handling below.
    // A row naming its own open objective of another type leaves the quest's GAMEOBJECT objective to its own row: used
    // here it is out of sequence, credits nothing and stalls the row's own credit.
    bool ownOtherObjectiveOpen = false;
    if (step.QuestId && step.ObjectiveIndex >= 1)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex))
            ownOtherObjectiveOpen = own->Type != QUEST_OBJECTIVE_GAMEOBJECT && own->StorageIndex >= 0
                && bot->GetQuestObjectiveData(*own) < own->Amount;

    // The row's own objective is what an extra action button the bot holds credits: it is pressed at the row's point.
    if (step.QuestId && ownOtherObjectiveOpen && PressRowObjectiveButton(bot, state, step))
        return;

    if (step.QuestId && !ownOtherObjectiveOpen
        && CreditGameObjectObjective(bot, state, step.QuestId, 0, step.GossipOptionId, step.GossipOptionText))
        return;

    // A TALKTO objective ("speak with Wrathion") is credited by talking to the
    // creature it names. Guides walk to these NPCs on a `talk` step, so the step
    // dispatch below credits it too; an objective/complete step that carries the
    // quest credits it here.
    if (step.QuestId && CreditTalkToObjective(bot, state, step.QuestId))
        return;

    // An object at the row's own point that gives the row's credit by its spell comes before a creature farther off.
    if (ownOtherObjectiveOpen)
        if (QuestObjective const* own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
            own->Type == QUEST_OBJECTIVE_MONSTER && own->ObjectID > 0 && SpellCreditObjectAtRowPoint(bot, step, uint32(own->ObjectID))
            && CreditGameObjectDeliveredObjective(bot, state, step))
            return;

    // A creature whose spell click credits an open MONSTER objective of the step's quest: one a script summoned for
    // the bot (no spawn row), or the objective's own spawned creature its quest-bound click credits.
    if (CreditSpellClickObjective(bot, state, step))
        return;

    // A MONSTER objective the world never spawns is a *credit placeholder*: there
    // is no creature to hunt, and what credits it instead is an interaction at the
    // step's own point - quest 26209's four "Clue #N obtained" rows are credited by
    // the homeless NPCs the guide tells the player to click, one clue per 2-copper
    // gossip option.
    if (CreditGossipObjective(bot, state, step))
        return;

    // The same spawn-less MONSTER objective can be delivered by an *object*
    // instead: Zygor's step for quest 26736's three "Rescue ..." objectives is
    // `click Kurzen Cage`, and that line is dropped by the route compiler (no
    // gameobject-click verb), so the objective step survives with only its
    // coordinate - which is the cage's own spot. Using the scripted gameobject
    // standing there is what a client's click does.
    if (CreditGameObjectDeliveredObjective(bot, state, step))
        return;

    // ... or by a text emote at a creature: quest 58877's "Fealty sworn" is a
    // `/kneel` before The Lich King (the allied death knight starter).
    if (CreditEmoteDeliveredObjective(bot, state, step))
        return;

    // ... or by standing inside a scripted area trigger at the point: quest 58146's
    // "Teleport to Stormwind" is the Mechagon teleporter's OnUnitEnter.
    if (EnterObjectiveAreaTrigger(bot, state, step))
        return;

    // An AREATRIGGER objective ("explore the Fargodeep Mine") is credited only
    // when the *client* reports entering the trigger the quest is bound to
    // (CMSG_AREA_TRIGGER). A socket-less bot never sends that
    // packet, so the objective stayed at zero: the step advanced, and its turn-in
    // then looped between rewind and retry forever, wedging the whole Goldshire
    // chain behind it.
    //
    // The client stand-in (BotMgr::ReportAreaTriggers) sends that packet for every
    // trigger the bot walks into, whatever it is doing, so this step only gets the
    // bot there: into a bound trigger near the guide's point, else to the point
    // itself, and waits for the objective. Nothing here credits it.
    if (step.QuestId && NeedsExplorationCredit(bot, step.QuestId))
    {
        if (AnnounceQuestAreaTrigger(bot, state, step.QuestId))
            return;

        // Walk the guide's own point first: that is where Zygor says to go for
        // this objective, and unlike the bound triggers it is on the surface.
        if (step.HasCoordinate())
        {
            float x = 0.0f;
            float y = 0.0f;
            float z = 0.0f;
            if (sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z) && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE)
            {
                WalkToTarget(bot, state, x, y, z);
                return;
            }
        }

        std::string detail;
        for (uint32 triggerId : GetQuestAreaTriggers(step.QuestId))
            detail += (detail.empty() ? "" : "; ") + DescribeAreaTrigger(sAreaTriggerStore.LookupEntry(triggerId));
        if (!detail.empty())
        {
            // Bound rows exist, but the bot stands at the guide point and inside none of
            // them (none sits within reach of the point): a data defect. Nothing credits
            // the objective without the client packet, so it is reported, not credited.
            RecordProblem(bot, state, step.QuestId, PROBLEM_AREATRIGGER_STALE, detail);
            BOT_QUEST_DIAG(bot, state, "at the guide point, outside every bound trigger: the exploration is not credited", detail);
            return;
        }
    }

    // The step's own objective is a MONSTER objective whose creature has no spawn and is named by a
    // KILL_CREDIT/KILL_CREDIT2 spell that a creature's SmartAI casts (the Soothsayer of quest 24489 casts it
    // ~13 s after a periodic aura's spell hits it within 10 yd). The kill credit lands on players near the
    // caster, so the bot walks to the nearest such caster and waits there, bounded by the step's interaction
    // budget (the step watchdog). No caster in reach: the step advances as before.
    float nearX = 0.0f, nearY = 0.0f, nearZ = 0.0f;
    if (step.QuestId && step.ObjectiveIndex >= 1 && step.HasCoordinate()
        && sBotGuideMgr->ResolveCoordinate(bot, step, nearX, nearY, nearZ) && bot->GetExactDist2d(nearX, nearY) <= 40.0f)
    {
        Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
        QuestObjective const* objective = GetGuideQuestObjective(quest, step.ObjectiveIndex);
        uint16 const slot = bot->FindQuestSlot(step.QuestId);
        if (objective && slot < MAX_QUEST_LOG_SIZE && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE
            && objective->Type == QUEST_OBJECTIVE_MONSTER && objective->ObjectID > 0
            && objective->StorageIndex >= 0 && !bot->IsQuestObjectiveComplete(slot, quest, *objective)
            && !CreatureEntryIsSpawned(uint32(objective->ObjectID)))
        {
            Creature* caster = nullptr;
            for (Creature* found : NearestOfEachEntry(bot, GetCreditCasterEntries(uint32(objective->ObjectID)), 60.0f, true))
                if (found)
                    if (!caster || bot->GetExactDist2d(found) < bot->GetExactDist2d(caster))
                        caster = found;
            if (caster)
            {
                float const dist = bot->GetExactDist2d(caster);
                if (dist > 4.0f)
                {
                    BOT_QUEST_DIAG(bot, state, "walking to the credit caster of the objective",
                        "creature " + std::to_string(caster->GetEntry()) + " " + std::to_string(uint32(dist))
                        + " yd (2D) away, objective creature " + std::to_string(objective->ObjectID));
                    WalkToTarget(bot, state, caster->GetPositionX(), caster->GetPositionY(), caster->GetPositionZ());
                    return;
                }
                if (bot->isMoving())
                    bot->StopMoving();
                BOT_QUEST_DIAG(bot, state, "waiting at the credit caster for the objective",
                    "creature " + std::to_string(caster->GetEntry()) + " (SmartAI casts the kill-credit spell of creature "
                    + std::to_string(objective->ObjectID) + ") " + Trinity::StringFormat("{:.1f}", dist) + " yd (2D) away");
                return;
            }
        }
    }

    if (step.HasCoordinate())
    {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        bool atPoint = false;
        if (!sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z))
            BOT_QUEST_DIAG(bot, state, "objective coordinate could not be resolved");
        else if (WithinStepArriveRadius(bot, step, x, y, z))
        {
            atPoint = true;
            BOT_QUEST_DIAG(bot, state, "objective hint reached within the guide's arrive radius",
                Trinity::StringFormat("{:.1f} yd (2D) of {:.0f}", bot->GetExactDist2d(x, y), step.ArriveRadius));
        }
        else if (bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE || BotTravelMgr::InAir(bot))
        {
            WalkToTarget(bot, state, x, y, z);   // the point is reached on the ground
            return;
        }
        else
        {
            atPoint = true;
            if (!step.QuestId || !AwaitsQuestCompletionEvent(bot, step.QuestId))
                BOT_QUEST_DIAG(bot, state, "objective hint reached, nothing left to credit");
        }

        // An extra action button (an OVERRIDE_SPELLS aura the point gives) whose spell credits an open
        // objective of the step's quest is pressed here, and the step waits while what it started runs.
        if (atPoint && step.QuestId && CastOverrideSpellForObjective(bot, state, step))
            return;

        // A quest completed by an event (QUEST_FLAGS_COMPLETION_EVENT / COMPLETION_AREA_TRIGGER) whose
        // objectives are all done - quest 26290 has none - is credited by what happens at the point: trigger 5994's
        // scene on Mortwake's Tower casts its credit spell some 55 s after the bot steps in. Advancing would put the
        // bot on the turn-in with the quest incomplete (objective_no_credit); it waits at the point instead, bounded
        // by the step's interaction budget (Bot.Questing.ObjectiveTimeout). DoHint's status check above advances it
        // once the quest is complete.
        // A later step of the same quest (12687's `use`, 13562's `click`, 27261's `kill`) delivers the event
        // instead: the step advances to it, as before.
        if (atPoint && step.QuestId && AwaitsQuestCompletionEvent(bot, step.QuestId)
            && !LaterStepDeliversQuest(state, step.QuestId))
        {
            BOT_QUEST_DIAG(bot, state, "at the point, waiting for the quest's completion event",
                "quest " + std::to_string(step.QuestId) + " incomplete, no objective left");
            return;
        }

        // The row's own objective (`|q Q/N`) is an open MONSTER objective whose creature has no spawn (a credit
        // placeholder such as "Kill Credit: Find Eggs [DNT]") and no later row of the quest names that objective:
        // nothing the route does afterwards can credit it, and what credits it is at the point (a creature's SmartAI
        // line-of-sight credit). The bot waits there, bounded by the step's interaction budget
        // (Bot.Questing.ObjectiveTimeout); the cursor leaves the row once the objective is full (IsStepSatisfied).
        if (atPoint && step.QuestId && step.ObjectiveIndex >= 1 && state.Route
            && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE)
        {
            Quest const* quest = sObjectMgr->GetQuestTemplate(step.QuestId);
            QuestObjective const* objective = GetGuideQuestObjective(quest, step.ObjectiveIndex);
            uint16 const slot = bot->FindQuestSlot(step.QuestId);
            bool laterRowNamesIt = false;
            for (uint32 i = state.Step + 1; i < state.Route->Steps.size() && !laterRowNamesIt; ++i)
            {
                BotGuideStep const& later = state.Route->Steps[i];
                if (later.QuestId != step.QuestId)
                    continue;
                if (later.Action == BotGuideAction::TurnIn)
                    break;
                laterRowNamesIt = later.ObjectiveIndex == step.ObjectiveIndex;
            }
            if (!laterRowNamesIt && objective && slot < MAX_QUEST_LOG_SIZE && objective->Type == QUEST_OBJECTIVE_MONSTER
                && objective->ObjectID > 0 && objective->StorageIndex >= 0 && !bot->IsQuestObjectiveComplete(slot, quest, *objective)
                && !CreatureEntryIsSpawned(uint32(objective->ObjectID)))
            {
                if (bot->isMoving())
                    bot->StopMoving();
                BOT_QUEST_DIAG(bot, state, "at the point, waiting for the row's own objective credit",
                    "quest " + std::to_string(step.QuestId) + " objective " + std::to_string(objective->ID)
                    + " (creature " + std::to_string(objective->ObjectID) + " has no spawn; no later row names it)");
                return;
            }
        }
    }
    else
    {
        BOT_QUEST_DIAG(bot, state, "objective step without a coordinate, no usable quest item and no matching NPC");

        // ... unless that is *all* this quest's route gives the controller. The
        // guide's own line for such a quest is an interaction the compiler did not
        // carry: Zygor's `Begin the Mind Vision |invehicle` (quest 26773) is the
        // shape - the `|invehicle` marker is on a sibling line the compiler maps to
        // an `objective` step of its own (with no `|q`), so the step the bot lands
        // on names the quest's objective and carries no coordinate, no NPC, no
        // gameobject and no item. Walking the route to its turn-in and rewinding
        // three times (three `Bot.Questing.TurnInTimeout` budgets, 9 minutes at the
        // default) cannot change that: the rewind target is this same no-op step.
        // Record *that* instead of an objective failure, and give the quest up now.
        if (step.QuestId && !QuestHasActionableStep(state, step.QuestId))
        {
            std::string const undeliverable = DescribeUndeliverableObjectives(bot, step.QuestId);
            if (!undeliverable.empty())
            {
                std::string const detail = "the step this quest's objective lands on is an objective with no"
                    " coordinate, no NPC, no gameobject and no item, so the controller never runs it (the"
                    " guide's own line for it is an interaction the compiled route does not carry - Zygor's"
                    " `|invehicle` vehicle/scene step is the shape); " + undeliverable;

                RecordProblem(bot, state, step.QuestId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE, detail);
                FailStep(bot, state, step.QuestId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE, detail);
                return;
            }
        }
    }

    // The controller has nothing left to try at this step. If the quest still has
    // an incomplete objective whose *type* it cannot credit at all (a GAMEOBJECT
    // without a usable quest item, CRITERIA_TREE, PROGRESS_BAR), that is a
    // structural defect - and this is exactly where such a step would vanish
    // silently, because the controller just advances. A quest whose remaining
    // objectives are of handleable types (MONSTER, ITEM, AREATRIGGER, ...) is not
    // recorded: "hint reached, nothing left to credit" is normal for those.
    if (step.QuestId)
    {
        std::string const unhandled = DescribeUnhandledObjectives(bot, step.QuestId);

        // A later row of the quest (before its turn-in) is where such an objective gets credited (the delve's
        // criteria objectives follow the rows that open its supplies): only the quest's last row fails on it.
        bool laterQuestRow = false;
        if (!unhandled.empty() && state.Route)
            for (uint32 i = state.Step + 1; i < state.Route->Steps.size(); ++i)
            {
                BotGuideStep const& later = state.Route->Steps[i];
                if (later.QuestId != step.QuestId)
                    continue;
                if (later.Action == BotGuideAction::TurnIn)
                    break;
                if (later.Action != BotGuideAction::Accept)
                {
                    laterQuestRow = true;
                    break;
                }
            }

        if (!unhandled.empty() && !laterQuestRow)
        {
            // A defense credits its parts as the attackers fall: the row waits while credits keep coming.
            if (AwaitsNextCredit(bot, state, step.QuestId))
                return;
            if (RewindUncreditedStep(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNHANDLED))
                return;
            // An objective no handler can credit is a defect - stop, not skip.
            RecordProblem(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNHANDLED, unhandled);
            FailStep(bot, state, step.QuestId, PROBLEM_OBJECTIVE_UNHANDLED, unhandled);
            return;
        }
    }

    // The hint was reached and its quest's remaining objectives are of handled types: the
    // steps that credit them follow (a normal advance).
    Advance(bot, state);
}

void BotQuestMgr::DoHome(Player* bot, State& state, BotGuideStep const& step)
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    bool const havePoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);

    // A repeated `home <inn>`: already bound near this point.
    if (havePoint && bot->m_homebind.GetMapId() == bot->GetMapId() && bot->m_homebind.GetExactDist(x, y, z) <= 50.0f)
    {
        BOT_QUEST_DIAG(bot, state, "hearthstone already bound within 50 yd of the home step point");
        Advance(bot, state);
        return;
    }

    // The innkeeper is searched around the step point (walk there when it is not loaded).
    float const px = havePoint ? x : bot->GetPositionX();
    float const py = havePoint ? y : bot->GetPositionY();
    float const pz = havePoint ? z : bot->GetPositionZ();

    constexpr float INN_RANGE = 30.0f;
    Creature* inn = nullptr;
    float best = 0.0f;
    auto consider = [&](Creature* c)
    {
        float const d = c->GetExactDist(px, py, pz);
        if (d <= INN_RANGE && (!inn || d < best))
        {
            inn = c;
            best = d;
        }
    };

    std::list<Creature*> nearby;
    if (step.NpcId)
    {
        FindCreatureOptions opts;
        opts.CreatureId = step.NpcId;
        opts.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, 250.0f, opts);
        for (Creature* c : nearby)
            consider(c);
    }
    if (!inn)
    {
        nearby.clear();
        FindCreatureOptions opts;
        opts.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, 250.0f, opts);
        for (Creature* c : nearby)
            if (c->HasNpcFlag(UNIT_NPC_FLAG_INNKEEPER))
                consider(c);
    }

    if (!inn)
    {
        if (havePoint && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
        {
            BOT_QUEST_DIAG(bot, state, "walking to the innkeeper point for a home step",
                std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
            WalkToTarget(bot, state, x, y, z);
            return;
        }
        BOT_QUEST_DIAG(bot, state, "no innkeeper (entry " + std::to_string(step.NpcId) + " or any) within 30 yd of the home step point");
        FailStep(bot, state, 0, STOP_HOME_NO_INNKEEPER, "no innkeeper (entry " + std::to_string(step.NpcId)
            + " or any) within 30 yd of the home step point");
        return;
    }

    if (bot->GetDistance(inn) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to innkeeper '" + inn->GetName() + "' (entry "
            + std::to_string(inn->GetEntry()) + ") to bind", std::to_string(uint32(bot->GetDistance(inn))) + " yd away");
        WalkToTarget(bot, state, inn->GetPositionX(), inn->GetPositionY(), inn->GetPositionZ());
        return;
    }

    bot->GetSession()->SendBindPoint(inn);

    if (bot->m_homebind.GetMapId() == inn->GetMapId() && bot->m_homebind.GetExactDist(inn) <= 50.0f)
        GuideEv("interact", "use", bot, state).UInt("entry", inn->GetEntry()).Str("guid", inn->GetGUID().ToString()).UInt("quest", 0)
            .Str("result", "bound_hearthstone").Str("kind", "inn").UInt("home_map", bot->m_homebind.GetMapId())
            .Real("home_x", bot->m_homebind.GetPositionX()).Real("home_y", bot->m_homebind.GetPositionY())
            .Real("home_z", bot->m_homebind.GetPositionZ()).Emit();
    else
        BOT_QUEST_DIAG(bot, state, "bind at '" + inn->GetName() + "' did not move the homebind (instance map or refused)");
    Advance(bot, state);
}

void BotQuestMgr::DoBuy(Player* bot, State& state, BotGuideStep const& step)
{
    // The buy step: any outcome but a walk moves the route on (a failure is one event, then the step is skipped),
    // except a vendor that does not sell the item: the quest cannot be finished from here, so the step stops.
    char const* reason = "";
    BuyResult const result = BuyCore(bot, state, step, "buy_step", reason);
    if (result == BuyResult::Failed && !strcmp(reason, STOP_BUY_NOT_SOLD))
    {
        FailStep(bot, state, step.QuestId, STOP_BUY_NOT_SOLD, "vendor " + std::to_string(step.NpcId)
            + " does not sell item " + std::to_string(step.ItemId));
        return;
    }
    // The vendor credits the purchase itself a moment later: the bot stays beside it for that.
    if (result == BuyResult::Done && step.QuestId && step.ObjectiveIndex >= 1 && bot->GetItemCount(step.ItemId))
        if (QuestObjective const* const own = GetGuideQuestObjective(sObjectMgr->GetQuestTemplate(step.QuestId), step.ObjectiveIndex);
            own && own->Type == QUEST_OBJECTIVE_MONSTER && !IsGuideQuestObjectiveDone(bot, step.QuestId, *own)
            && bot->GetQuestStatus(step.QuestId) == QUEST_STATUS_INCOMPLETE && VendorCastCreditsEntry(step.NpcId, uint32(own->ObjectID))
            && AwaitsNextCredit(bot, state, step.QuestId))
            return;
    // A purchase credits a creature objective of the row's quest that nothing in the world data credits: the
    // mechanic skip counts it once the item is in the bags.
    if (result == BuyResult::Done && step.QuestId && step.ObjectiveIndex >= 1 && bot->GetItemCount(step.ItemId))
        MechanicSkipObjectives(bot, state, step);
    if (result != BuyResult::Walking)
        Advance(bot, state);
}

BotQuestMgr::BuyResult BotQuestMgr::BuyCore(Player* bot, State& state, BotGuideStep const& step, char const* from, char const*& failReason, float const* point)
{
    uint32 const itemId = step.ItemId;
    uint32 const vendorEntry = step.NpcId;
    uint32 const questId = step.QuestId;

    // One outcome: a structured event, then the route moves on (never FailStep).
    auto skip = [&](char const* reason)
    {
        GuideEv("buy", reason, bot, state).UInt("item_id", itemId).UInt("vendor", vendorEntry)
            .UInt("quest_id", questId).UInt("count", 0).UInt("copper", 0).Str("from", from).Emit();
        failReason = reason;
        return BuyResult::Failed;
    };

    if (!vendorEntry || !itemId)
        return skip("no_vendor");

    // Want: the objective's amount (the row's 1-based ObjectiveIndex, as everywhere else) less what the bot holds.
    int64 required = 1;
    QuestObjective const* boundObjective = nullptr;
    if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
    {
        auto const& objectives = quest->GetObjectives();
        QuestObjective const* found = nullptr;
        if (step.ObjectiveIndex >= 1 && size_t(step.ObjectiveIndex) <= objectives.size())
        {
            QuestObjective const& objective = objectives[size_t(step.ObjectiveIndex - 1)];
            if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == itemId)
                found = &objective;
        }
        // The collect fallback's row names another objective: take the quest's item objective for this item.
        if (!found)
            for (QuestObjective const& objective : objectives)
                if (objective.Type == QUEST_OBJECTIVE_ITEM && uint32(objective.ObjectID) == itemId)
                {
                    found = &objective;
                    break;
                }
        if (found)
        {
            required = found->Amount;
            // A quest-bound item is never stored: the objective counter is what the purchase fills.
            if (found->Flags2 & QUEST_OBJECTIVE_FLAG_2_QUEST_BOUND_ITEM)
                boundObjective = found;
        }
    }
    int64 const held = boundObjective ? int64(bot->GetQuestObjectiveData(*boundObjective)) : int64(bot->GetItemCount(itemId));
    int64 const want = required - held;
    if (want <= 0)
    {
        BOT_QUEST_DIAG(bot, state, "buy step: the bot already holds the item");
        return BuyResult::Done;
    }

    float x = 0.0f, y = 0.0f, z = 0.0f;
    bool havePoint = false;
    if (point)
    {
        x = point[0]; y = point[1]; z = point[2];
        havePoint = true;
    }
    else
        havePoint = sBotGuideMgr->ResolveCoordinate(bot, step, x, y, z);
    float const px = havePoint ? x : bot->GetPositionX();
    float const py = havePoint ? y : bot->GetPositionY();
    float const pz = havePoint ? z : bot->GetPositionZ();

    // The guide's point can be a stop on the way to the vendor: the vendor in sight nearest the point is the one meant.
    Creature* vendor = nullptr;
    {
        std::list<Creature*> nearby;
        FindCreatureOptions opts;
        opts.CreatureId = vendorEntry;
        opts.IsAlive = FindCreatureAliveState::Alive;
        bot->GetCreatureListWithOptionsInGrid(nearby, 250.0f, opts);
        for (Creature* c : nearby)
            if (!vendor || c->GetExactDist(px, py, pz) < vendor->GetExactDist(px, py, pz))
                vendor = c;
    }

    if (!vendor)
    {
        if (havePoint && bot->GetDistance(x, y, z) > BOT_ARRIVE_RANGE * 3.0f)
        {
            BOT_QUEST_DIAG(bot, state, "walking to the vendor point for a buy step", std::to_string(uint32(bot->GetDistance(x, y, z))) + " yd away");
            WalkToTarget(bot, state, x, y, z);
            return BuyResult::Walking;
        }
        return skip("no_vendor");
    }

    if (bot->GetDistance(vendor) > BOT_INTERACT_RANGE)
    {
        BOT_QUEST_DIAG(bot, state, "walking to vendor '" + vendor->GetName() + "' (entry " + std::to_string(vendorEntry) + ") to buy",
            std::to_string(uint32(bot->GetDistance(vendor))) + " yd away");
        WalkToTarget(bot, state, vendor->GetPositionX(), vendor->GetPositionY(), vendor->GetPositionZ());
        return BuyResult::Walking;
    }

    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(itemId);
    VendorItemData const* vItems = vendor->GetVendorItems();
    uint32 index = 0;
    VendorItem const* vItem = nullptr;
    if (vItems)
        for (uint32 i = 0; i < vItems->GetItemCount(); ++i)
            if (VendorItem const* candidate = vItems->GetItem(i); candidate && candidate->item == itemId && candidate->Type == ITEM_VENDOR_TYPE_ITEM)
            {
                vItem = candidate;
                index = i;
                break;
            }
    if (!proto || !vItem)
        return skip("not_sold");
    if (vItem->ExtendedCost)
        return skip("extended_cost");

    // The price TC charges (Player::BuyItemFromVendorSlot): base per item x count, reputation discount, aura modifier.
    uint32 const stack = std::max<uint32>(1, proto->GetBuyCount());
    auto priceOf = [&](uint32 count) -> uint64
    {
        uint64 basePrice = proto->GetBuyPrice();
        if (!basePrice)
            return 0;
        uint64 price = uint64(double(basePrice) / stack * count);
        price = uint64(floor(price * bot->GetReputationPriceDiscount(vendor)));
        price = std::max(uint64(1), price);
        if (float priceMod = bot->GetTotalAuraModifier(SPELL_AURA_MOD_VENDOR_ITEMS_PRICES))
            price -= CalculatePct(price, priceMod);
        return price;
    };
    uint32 const chunks = uint32((want + stack - 1) / stack);
    uint64 const need = priceOf(stack) * chunks;
    if (bot->GetMoney() < need)
        return skip("could_not_afford");

    uint64 const moneyBefore = bot->GetMoney();
    uint32 bought = 0;
    std::string refusal;
    for (uint32 i = 0; i < chunks; ++i)
    {
        // The return value is "limited stock" (maxcount != 0), not success: the purchase is what grew - the item count,
        // or the objective counter of a quest-bound item. The core stores a real item instead when it does not credit
        // the bound objective (an earlier sequenced objective still open), so both are read.
        auto objectiveNow = [&]() -> uint32 { return boundObjective ? uint32(bot->GetQuestObjectiveData(*boundObjective)) : 0; };
        uint32 const itemsBefore = bot->GetItemCount(itemId);
        uint32 const creditBefore = objectiveNow();
        bot->GetSession()->SetBotRefusal({});
        bot->BuyItemFromVendorSlot(vendor->GetGUID(), index, itemId, stack, NULL_BAG, NULL_SLOT);
        uint32 const itemsAfter = bot->GetItemCount(itemId);
        uint32 const creditAfter = objectiveNow();
        uint32 const gained = (itemsAfter > itemsBefore ? itemsAfter - itemsBefore : 0)
            + (creditAfter > creditBefore ? creditAfter - creditBefore : 0);
        if (!gained)
        {
            refusal = bot->GetSession()->GetBotRefusal();
            break;
        }
        bought += gained;
    }
    uint64 const spent = moneyBefore - bot->GetMoney();
    if (!bought)
    {
        GuideEv("buy", "buy_refused", bot, state).UInt("item_id", itemId).UInt("vendor", vendorEntry)
            .UInt("quest_id", questId).UInt("count", 0).UInt("copper", 0).Str("from", from)
            .Str("reason", !refusal.empty() ? refusal : boundObjective ? "none_sent_objective_not_credited" : "none_sent").Emit();
        failReason = "buy_refused";
        return BuyResult::Failed;
    }

    GuideEv("buy", "bought", bot, state).UInt("item_id", itemId).UInt("vendor", vendorEntry)
        .UInt("quest_id", questId).UInt("count", bought).UInt("copper", spent).Str("from", from).Emit();
    return BuyResult::Done;
}

/// Item -> gold-priced vendor entries, built once from the vendor store.
std::vector<uint32> const& BotQuestMgr::GetItemGoldVendors(uint32 itemId)
{
    static std::unordered_map<uint32, std::vector<uint32>> const index = []
    {
        std::unordered_map<uint32, std::vector<uint32>> out;
        for (auto const& [entry, data] : sObjectMgr->GetCacheVendorItemContainer())
            for (VendorItem const& vi : data.m_items)
                if (vi.Type == ITEM_VENDOR_TYPE_ITEM && !vi.ExtendedCost)
                    out[vi.item].push_back(entry);
        return out;
    }();
    static std::vector<uint32> const none;
    auto itr = index.find(itemId);
    return itr == index.end() ? none : itr->second;
}
