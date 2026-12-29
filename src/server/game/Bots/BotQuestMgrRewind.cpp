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
// BotQuestMgr: the cursor's way back to a prerequisite or to a quest's open objectives.

#include "BotQuestMgr.h"
#include "BotHazardMgr.h"
#include "Loot.h"
#include "AreaTrigger.h"
#include "AreaTriggerDataStore.h"
#include "SpellAuraEffects.h"
#include "BotGuideCondition.h"
#include "BotMgr.h"
#include "BotStageMgr.h"
#include "BotWalkValidator.h"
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

using namespace BotQuestDetail;

namespace
{
    // Re-trying an incomplete quest must not loop forever: after this many
    // rewinds the step is skipped (and the route can move on).
    constexpr uint32 MAX_QUEST_RETRIES = 30;

    /// How many rewinds a quest gets before the route gives up on it when its objective total has
    /// not moved at all. The ledger records the defect on the first watchdog, so three round trips
    /// are enough to tell "slow" from "impossible".
    constexpr uint32 REWINDS_BEFORE_GIVING_UP = 3;
    // Same idea for rewinding the finished route to unresolved quests.
    constexpr uint32 MAX_ROUTE_REWINDS = 8;
}

namespace BotQuestDetail
{
    std::unordered_set<uint32> const& OwnedSummonEntries()
    {
        static std::unordered_set<uint32> const owned = []
        {
            std::unordered_set<uint32> built;
            sSpellMgr->ForEachSpellInfo([&](SpellInfo const* spellInfo)
            {
                for (SpellEffectInfo const& effect : spellInfo->GetEffects())
                {
                    if (effect.Effect != SPELL_EFFECT_SUMMON || effect.MiscValue <= 0)
                        continue;
                    SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(uint32(effect.MiscValueB));
                    if (properties && properties->Control != SUMMON_CATEGORY_WILD)
                        built.insert(uint32(effect.MiscValue));
                }
            });
            return built;
        }();
        return owned;
    }
}

namespace
{
    bool CreatureIsSummonedAsOwned(uint32 entry)
    {
        return OwnedSummonEntries().contains(entry);
    }
}

namespace BotQuestDetail
{
    QuestObjective const* FindOpenOwnedSummonObjective(Player* bot, Quest const* quest)
    {
        for (QuestObjective const& o : quest->GetObjectives())
        {
            if (o.Type != QUEST_OBJECTIVE_MONSTER || o.ObjectID <= 0 || bot->GetQuestObjectiveData(o) >= o.Amount)
                continue;
            uint32 const entry = uint32(o.ObjectID);
            if (CreatureEntryIsSpawned(entry) || !GetSpellCreditIndex().contains(entry) || !CreatureIsSummonedAsOwned(entry))
                continue;
            return &o;
        }
        return nullptr;
    }
}

namespace
{
    /// How far from its owner a summon still counts as following it. One left behind (stuck on the path, or
    /// still fighting a Scarlet Ghost at the mine) never reaches the giver's credit radius (Gothik: 10 yd), so it is not
    /// counted: the bot makes another instead of waiting at the giver for it.
    constexpr float OWNED_SUMMON_FOLLOW_YD = 30.0f;
}

namespace BotQuestDetail
{
    uint32 CountLivingOwnedSummons(Player* bot, uint32 entry)
    {
        uint32 have = 0;
        std::list<TempSummon*> owned;
        bot->GetAllMinionsByEntry(owned, entry);
        for (TempSummon* summon : owned)
            if (summon->IsAlive() && bot->IsWithinDistInMap(summon, OWNED_SUMMON_FOLLOW_YD))
                ++have;
        return have;
    }
}

bool BotQuestMgr::RewindToPrerequisite(Player* bot, State& state, uint32 prereqQuestId, uint32 questId)
{
    if (!bot || !state.Route || !prereqQuestId)
        return false;

    // A prerequisite this route already gave up on is skipped as a unit by design, and one rewind
    // per prerequisite per route pass bounds the whole mechanism. Both refusals are logged: this
    // function returning false is what makes the caller write the successor's ledger row, so which
    // refusal fired is the difference between "the route deliberately abandoned the prerequisite"
    // and "the walk back had nowhere to go".
    if (state.GivenUpQuests.count(prereqQuestId))
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "given_up_this_pass").UInt("prereq", prereqQuestId).UInt("quest", questId).Str("detail", DescribeGiveUpHead(state.GivenUpQuests.at(prereqQuestId))).Emit();
        return false;
    }

    if (!state.PrereqRewound.insert(prereqQuestId).second)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "already_rewound_this_pass").UInt("prereq", prereqQuestId).UInt("quest", questId).Emit();
        return false;
    }

    QuestStatus const status = bot->GetQuestStatus(prereqQuestId);

    // A rewarded or failed quest is not something the bot can still act on - and a rewarded one
    // would not have blocked the accept in the first place.
    if (status == QUEST_STATUS_REWARDED || status == QUEST_STATUS_FAILED)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "prereq_status_final").UInt("prereq", prereqQuestId).UInt("quest", questId).Str("prereq_status", QuestStatusName(status)).Emit();
        return false;
    }

    // The step of the prerequisite that can make progress: hand it in while it is COMPLETE, take
    // it while it is not on the log, and re-enter its objectives while they are unfinished. Scanned
    // backwards, so the last such step before the cursor wins (a variant `accept` of the same step
    // group is reached first, and skips itself for a class/race it is not for).
    uint32 target = UINT32_MAX;
    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i - 1];
        if (candidate.QuestId != prereqQuestId)
            continue;

        bool usable = false;
        switch (candidate.Action)
        {
            case BotGuideAction::TurnIn:
                usable = status == QUEST_STATUS_COMPLETE;
                break;
            case BotGuideAction::Accept:
                usable = status == QUEST_STATUS_NONE;
                break;
            case BotGuideAction::Collect:
            case BotGuideAction::Objective:
            case BotGuideAction::Complete:
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                usable = status == QUEST_STATUS_INCOMPLETE;
                break;
            default:
                break;
        }

        if (usable)
        {
            target = i - 1;
            break;
        }
    }

    if (target == UINT32_MAX)
    {
        std::string const routeSteps = DescribeRouteStepsFor(state, prereqQuestId);

        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "no_step_can_make_progress").UInt("prereq", prereqQuestId).UInt("quest", questId)
            .Str("route_steps", routeSteps).Bool("has_route_step", !routeSteps.empty()).UInt("cursor", state.Step)
            .Str("prereq_status", QuestStatusName(status)).Emit();
        return false;
    }

    state.Step = target;
    state.EvWhy = "rewind";
    ResetStepInteraction(state);
    RefreshStepBudget(state, getMSTime());
    state.AttackTarget.Clear();
    state.HasMoveTarget = false;
    state.HazardAvoidCount = 0;
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
    state.RetreatActive = false;
    state.RetreatCount = 0;
    ClearTravelPlan(state);
    state.CursorDirty = true;

    GuideEv("cursor", "rewound", bot, state).Str("result", "rewound").Str("reason", "prereq_step_not_run").UInt("to_step", state.Step).Str("action", ActionName(state.Route->Steps[state.Step].Action))
        .UInt("prereq", prereqQuestId).UInt("quest", questId).Str("prereq_status", QuestStatusName(status)).Emit();
    return true;
}

std::string BotQuestMgr::DescribeGiveUpHead(State::GiveUpNote const& note)
{
    if (note.Reason.empty())
        return std::to_string(note.Head) + " (no ledger row)";

    return std::to_string(note.Head) + " (ledger row '" + note.Reason + "')";
}

std::string BotQuestMgr::DescribeGivenUpBlocker(State const& state, uint32 blocking)
{
    auto const itr = state.GivenUpQuests.find(blocking);
    if (!blocking || itr == state.GivenUpQuests.end())
        return "";

    // This refusal is not the step-order defect the bare gate text reads like: the predecessor is
    // not merely behind the cursor, the route has already abandoned it for this pass (its own
    // step burned its budget with no credit and the ledger recorded why). Nothing can walk back
    // to satisfy it, so the row names the head of the skip and the head's own ledger row - which
    // is the row a human can act on - and says the successor is skipped with it.
    std::string detail = "; this route already gave up on " + DescribeGiveUpHead(itr->second) + " for this pass";
    if (itr->second.Head != blocking)
        detail += ", and " + std::to_string(blocking) + " was skipped with it";

    return detail + ", so no walk back can satisfy the prerequisite: the quest is skipped until a"
        " later pass can finish quest " + std::to_string(itr->second.Head);
}

std::string BotQuestMgr::DescribeRouteStepsFor(State const& state, uint32 questId)
{
    std::string result;
    if (!state.Route || !questId)
        return result;

    for (size_t i = 0; i < state.Route->Steps.size(); ++i)
        if (state.Route->Steps[i].QuestId == questId)
            result += (result.empty() ? "" : ", ") + std::to_string(uint32(i)) + ":"
                + ActionName(state.Route->Steps[i].Action);

    return result;
}

bool BotQuestMgr::RewindToQuestObjectives(Player* bot, State& state, uint32 questId)
{
    if (!bot || !state.Route || !questId)
        return false;

    // Never rewind into a quest this route already gave up on: the rewind would walk the bot back
    // to the objective steps that cannot credit anything.
    if (state.GivenUpQuests.count(questId))
        return false;

    // The open objective credits only a carrier of an aura the bot has lost: the row that gives the aura is the one to
    // run again, whatever rewinds to the objective's own row were spent before.
    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& row = state.Route->Steps[i - 1];
        if (row.QuestId != questId)
            continue;
        if (row.Action == BotGuideAction::Accept)
            break;
        if (TakeCarryAuraAgain(bot, state, i - 1))
            return true;
    }

    // A quest whose step already proved unactionable (`objective_step_unactionable`, recorded by
    // DoHint's "nothing left to try" exit) has nothing to rewind *to*: the only step the rewind
    // could land on is the same no-op, so the three rewinds below would spend three turn-in budgets
    // (`Bot.Questing.TurnInTimeout` each - nine minutes at the default) standing at the giver for
    // no change. Give the quest up on the first request instead, naming the row the step produced.
    // This path is defensive: DoHint already gives such a quest up at the step itself, so it is
    // reached only when the cursor resumes *on* the turn-in.
    if (sBotMgr->HasQuestProblem(questId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE,
            uint8(bot->GetRace()), uint8(bot->GetClass())))
    {
        FailStep(bot, state, questId, PROBLEM_OBJECTIVE_STEP_UNACTIONABLE,
            "turn-in of quest " + std::to_string(questId) + " with its objectives open; the ledger's "
            + PROBLEM_OBJECTIVE_STEP_UNACTIONABLE + " row says no step of it can be run, so no rewind can finish it");
        return true;
    }

    if (state.RetryQuestId != questId)
    {
        state.RetryQuestId = questId;
        state.RetryCount = RewindBudgetOf(bot, state, questId).TurnIn;
        state.RetryObjectiveTotal = GetQuestObjectiveTotal(bot, questId);
    }

    // A quest whose objective total has not moved across REWINDS_BEFORE_GIVING_UP rewinds cannot be
    // credited by anything this data offers (a spawn-less objective, a missing drop source, a stale
    // trigger): stop walking back to the same steps - the route gives up on the quest and keeps
    // questing somewhere it can progress.
    //
    // This path is only ever reached from a *turn-in* step (the only caller of this function), so
    // the step watchdog - which covers objective/collect/complete steps - never ran for the quest:
    // the row has to be written here, or the line below would name one the ledger does not have.
    // It did exactly that for quest 26616 ("It's Never Over"): 19 give-ups, zero ledger rows, 19
    // characters holding it INCOMPLETE with `objective total 0`.
    if (state.RetryCount >= REWINDS_BEFORE_GIVING_UP
        && GetQuestObjectiveTotal(bot, questId) == state.RetryObjectiveTotal
        && !state.GivenUpQuests.count(questId))
    {
        char const* const recorded = RecordObjectiveDefect(bot, state, questId,
            " at the give-up after " + std::to_string(state.RetryCount) + " rewind(s)");

        // Stop at the turn-in (the relog retry first) instead of moving past the quest.
        FailStep(bot, state, questId, recorded ? recorded : PROBLEM_OBJECTIVE_NO_CREDIT,
            "objective total " + std::to_string(GetQuestObjectiveTotal(bot, questId)) + " unchanged after "
            + std::to_string(state.RetryCount) + " rewind(s) to its objective steps");
        return true;
    }

    if (state.RetryCount >= MAX_QUEST_RETRIES)
    {
        GuideEv("cursor", "rewound", bot, state).Str("result", "refused").Str("reason", "no_rewind_left").UInt("quest", questId).UInt("retries", state.RetryCount).Emit();
        return false;
    }

    // The objective leg of the quest's last block before the turn-in. A bound row (an
    // action line bound to its step's `|q`) carries the step's objective itself, so it is the
    // leg to rewind to - the first row of its group - over the block's completion-only line; a
    // bound `talk`/`target` row is such a leg too.
    uint32 rewindIndex = uint32(state.Route->Steps.size());
    uint32 objectiveOrder = uint32(state.Route->Steps.size());
    uint32 fallbackIndex = uint32(state.Route->Steps.size());   // the last objective block when no one's objective is open and creditable
    for (uint32 i = state.Step; i > 0; --i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i - 1];
        if (candidate.QuestId == questId)
        {
            bool objectiveLeg = false;
            switch (candidate.Action)
            {
                case BotGuideAction::Objective:
                case BotGuideAction::Collect:
                case BotGuideAction::Complete:
                case BotGuideAction::Kill:
                case BotGuideAction::Mob:
                case BotGuideAction::Use:
                case BotGuideAction::Cast:
                case BotGuideAction::Click:
                    objectiveLeg = true;
                    break;
                case BotGuideAction::Talk:
                case BotGuideAction::Target:
                    objectiveLeg = candidate.Bound;
                    break;
                case BotGuideAction::Buy:
                    objectiveLeg = candidate.ObjectiveIndex >= 1;
                    break;
                default:
                    break;
            }
            // The leg's own objective must still be open and creditable now (a step with no objective index may
            // credit): a sequenced objective behind an open one (Player::IsQuestObjectiveCompletable) takes no credit,
            // so the rewind goes on back to the row of the objective that blocks it.
            if (objectiveLeg && rewindIndex == state.Route->Steps.size() && candidate.ObjectiveIndex >= 1)
                if (Quest const* rewindQuest = sObjectMgr->GetQuestTemplate(questId))
                    if (QuestObjective const* own = GetGuideQuestObjective(rewindQuest, candidate.ObjectiveIndex))
                    {
                        uint16 const ownSlot = bot->FindQuestSlot(questId);
                        if (ownSlot < MAX_QUEST_LOG_SIZE && (bot->IsQuestObjectiveComplete(ownSlot, rewindQuest, *own)
                                || !bot->IsQuestObjectiveCompletable(ownSlot, rewindQuest, *own)))
                        {
                            if (fallbackIndex == state.Route->Steps.size())
                                fallbackIndex = i - 1;
                            objectiveLeg = false;
                        }
                    }
            if (objectiveLeg)
            {
                if (rewindIndex == state.Route->Steps.size())
                {
                    rewindIndex = i - 1;
                    objectiveOrder = candidate.Order;
                }
                else if (candidate.Bound && candidate.Order == objectiveOrder)
                    rewindIndex = i - 1;
            }
        }
        if (rewindIndex != state.Route->Steps.size() && candidate.Order != objectiveOrder)
            break;
    }

    if (rewindIndex == state.Route->Steps.size())
        rewindIndex = fallbackIndex;    // no leg names an open objective - today's last block

    // The rows of a progress bar each stand where one of its parts is: go back to the first of them that is not done.
    if (rewindIndex != state.Route->Steps.size())
        if (Quest const* const barQuest = sObjectMgr->GetQuestTemplate(questId))
        {
            int32 const barIndex = state.Route->Steps[rewindIndex].ObjectiveIndex;
            QuestObjective const* const bar = barIndex >= 1 ? GetGuideQuestObjective(barQuest, barIndex) : nullptr;
            if (bar && bar->Type == QUEST_OBJECTIVE_PROGRESS_BAR)
                for (uint32 i = rewindIndex; i > 0; --i)
                {
                    BotGuideStep const& row = state.Route->Steps[i - 1];
                    if (row.QuestId != questId)
                        continue;
                    if (row.Action == BotGuideAction::Accept)
                        break;
                    if (row.ObjectiveIndex == barIndex
                        && !EvaluateBotGuideRole(bot, row, BotGuideStepCondition::Role::Complete, true, false, nullptr, nullptr))
                        rewindIndex = i - 1;
                }
        }

    if (rewindIndex != state.Route->Steps.size() && state.Route->Steps[rewindIndex].Bound)
    {
        uint32 first = 0, end = 0;
        BoundGroupRange(state, rewindIndex, first, end);
        rewindIndex = first;
    }

    if (rewindIndex == state.Route->Steps.size())
        return false;

    // An objective credited for owned summons (12698's Scarlet Ghouls) is open and fewer of them follow the
    // bot (within OWNED_SUMMON_FOLLOW_YD) than it lacks: the objective leg is a bare hint at the giver that finishes on arrival, so go back to the
    // item use that makes the summons - the nearest earlier `use` row of this quest's item, back to its accept.
    if (Quest const* summonQuest = sObjectMgr->GetQuestTemplate(questId))
        if (QuestObjective const* summonObjective = FindOpenOwnedSummonObjective(bot, summonQuest))
        {
            uint32 const ownedHave = CountLivingOwnedSummons(bot, uint32(summonObjective->ObjectID));
            int32 const lacking = summonObjective->Amount - bot->GetQuestObjectiveData(*summonObjective);
            GuideEv("cursor", "owned_summons", bot, state).UInt("quest", questId).UInt("have", ownedHave).Int("lacking", lacking).Emit();
            if (int32(ownedHave) < lacking)
                for (uint32 i = std::min(rewindIndex, state.Step); i > 0; --i)
                {
                    BotGuideStep const& useRow = state.Route->Steps[i - 1];
                    if (useRow.Action == BotGuideAction::Accept && useRow.QuestId == questId)
                        break;
                    if (useRow.Action == BotGuideAction::Use && useRow.ItemId
                        && ResolveUseStepQuest(bot, questId, useRow.ItemId) == questId)
                    {
                        rewindIndex = i - 1;
                        break;
                    }
                }
        }

    MoveCursorBack(state, rewindIndex);
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
    BotGuideStep const& candidate = state.Route->Steps[state.Step];
    ++state.RetryCount;
    RewindBudgetOf(bot, state, questId).TurnIn = state.RetryCount;

    GuideEv("cursor", "rewound", bot, state).Str("result", "retry").Str("reason", "objectives").UInt("quest", questId).UInt("to_step", state.Step).Str("action", ActionName(candidate.Action)).UInt("attempt", state.RetryCount).Emit();
    return true;
}

BotQuestMgr::State::RewindBudget& BotQuestMgr::RewindBudgetOf(Player* bot, State& state, uint32 questId) const
{
    State::RewindBudget& budget = state.RewindBudgets[questId];
    if (int32 const total = GetQuestObjectiveTotal(bot, questId); total > budget.Total)
    {
        budget = State::RewindBudget();
        budget.Total = total;
    }
    return budget;
}

uint32 BotQuestMgr::OpenLegBefore(Player* bot, State const& state, uint32 questId, uint32 index) const
{
    if (!bot || !state.Route || index >= state.Route->Steps.size() || !questId
        || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE || state.GivenUpQuests.count(questId))
        return UINT32_MAX;
    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    BotGuideStep const& failed = steps[index];
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    uint16 const slot = bot->FindQuestSlot(questId);
    if (!quest || slot >= MAX_QUEST_LOG_SIZE)
        return UINT32_MAX;

    auto const objectiveOf = [&](BotGuideStep const& row)
    {
        return row.QuestId == questId && row.ObjectiveIndex >= 1 ? GetGuideQuestObjective(quest, row.ObjectiveIndex) : nullptr;
    };
    auto const creditable = [&](QuestObjective const* objective)
    {
        return objective && !IsGuideQuestObjectiveDone(bot, questId, *objective) && bot->IsQuestObjectiveCompletable(slot, quest, *objective);
    };
    auto const interacts = [](BotGuideStep const& row)
    {
        return row.Action == BotGuideAction::Talk || row.Action == BotGuideAction::Target || row.Action == BotGuideAction::Click
            || row.Action == BotGuideAction::Use || row.Action == BotGuideAction::Cast;
    };
    auto const works = [&](BotGuideStep const& row)
    {
        return row.QuestId == questId && row.Action != BotGuideAction::TurnIn && row.Action != BotGuideAction::Goto
            && BoundRowApplies(bot, row);
    };
    QuestObjective const* const own = objectiveOf(failed);

    // The quest's own rows start behind its accept.
    uint32 first = index;
    while (first > 0 && !(steps[first - 1].Action == BotGuideAction::Accept && steps[first - 1].QuestId == questId))
        --first;
    if (!first)
        return UINT32_MAX;
    // A guide lists the rows of one step in any order: the quest's rows ahead of the accept in the accept's own step are its too.
    uint32 const acceptOrder = steps[first - 1].Order;
    for (uint32 i = first - 1; i > 0 && steps[i - 1].Order == acceptOrder; --i)
        if (objectiveOf(steps[i - 1]))
            first = i - 1;

    for (uint32 i = first; i < index; ++i)
    {
        QuestObjective const* const objective = objectiveOf(steps[i]);
        if (objective == own || !works(steps[i]) || !creditable(objective))
            continue;
        uint32 begin = i, end = 0;
        if (steps[i].Bound)
            BoundGroupRange(state, i, begin, end);
        return std::max(begin, first);
    }

    // The row's own objective is the only one it waits for: the last Zygor step that interacts for the quest and names no
    // objective (a gossip option that starts a ride) is what brings its credit.
    if (creditable(own))
        for (uint32 i = index; i > first; --i)
        {
            BotGuideStep const& row = steps[i - 1];
            if (!works(row) || row.ObjectiveIndex >= 1 || row.Order == failed.Order)
                continue;
            uint32 begin = i - 1;
            bool interaction = interacts(row);
            while (begin > first && steps[begin - 1].Order == row.Order)
                interaction |= interacts(steps[--begin]);
            if (interaction)
                return begin;
        }
    return UINT32_MAX;
}

bool BotQuestMgr::RewindUncreditedStep(Player* bot, State& state, uint32 questId, char const* reason)
{
    if (!bot || state.Halted || !state.Route || state.Step >= state.Route->Steps.size()
        || state.Route->Steps[state.Step].Action == BotGuideAction::TurnIn)
        return false;
    uint32 const from = state.Step;
    uint32 const target = OpenLegBefore(bot, state, questId, from);
    if (target == UINT32_MAX)
        return false;
    State::RewindBudget& budget = RewindBudgetOf(bot, state, questId);
    if (budget.Relogged || budget.Rewinds >= REWINDS_BEFORE_GIVING_UP)
        return false;
    uint32 const attempt = ++budget.Rewinds;

    StopCombat(bot, state);
    state.BoundGuard = false;
    state.BoundWaitStep = UINT32_MAX;
    state.BoundTalkTryStep = UINT32_MAX;
    state.GameObjectTarget.Clear();
    ClearHuntPoints(state);
    MoveCursorBack(state, target);
    state.DeathCount = 0;   // a new step starts with a clean death count
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
    SaveRouteCursor(bot, state);
    GuideEv("cursor", "rewound", bot, state).Str("result", "retry").Str("reason", "step_not_credited").Str("failed", reason)
        .UInt("quest", questId).UInt("from_step", from).UInt("to_step", target).UInt("zygor_step", state.Route->Steps[target].Order)
        .Str("action", ActionName(state.Route->Steps[target].Action)).Int("total", GetQuestObjectiveTotal(bot, questId))
        .UInt("attempt", attempt).Emit();
    return true;
}

bool BotQuestMgr::RewindToTrainerRow(Player* bot, State& state, uint32 questId, uint32 spellId)
{
    constexpr uint32 TRAINER_ROWS_BACK = 20;
    if (!bot || state.Halted || !state.Route || state.Step >= state.Route->Steps.size())
        return false;
    uint32 const from = state.Step;
    for (uint32 i = from; i > 0 && from - i < TRAINER_ROWS_BACK; --i)
    {
        BotGuideStep const& row = state.Route->Steps[i - 1];
        if (row.Action != BotGuideAction::Talk || row.QuestId || !row.NpcId || (!row.GossipOptionId && row.GossipOptionText.empty()))
            continue;
        CreatureTemplate const* const npc = sObjectMgr->GetCreatureTemplate(row.NpcId);
        if (!npc || !(npc->npcflag & UNIT_NPC_FLAG_TRAINER))
            continue;
        State::RewindBudget& budget = RewindBudgetOf(bot, state, questId);
        if (budget.Rewinds >= REWINDS_BEFORE_GIVING_UP)
            return false;
        uint32 const attempt = ++budget.Rewinds;
        MoveCursorBack(state, i - 1);
        SaveRouteCursor(bot, state);
        GuideEv("cursor", "rewound", bot, state).Str("result", "retry").Str("reason", "spell_not_trained").UInt("quest", questId)
            .UInt("spell", spellId).UInt("from_step", from).UInt("to_step", i - 1).UInt("npc", row.NpcId).UInt("attempt", attempt).Emit();
        return true;
    }
    return false;
}

bool BotQuestMgr::RetakeQuestForSourceItem(Player* bot, State& state, uint32 questId, uint32 itemId)
{
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    if (!bot || !quest || quest->GetSrcItemId() != itemId || bot->HasItemCount(itemId, 1, true) || state.Halted || !state.Route
        || state.Step >= state.Route->Steps.size() || bot->GetQuestStatus(questId) != QUEST_STATUS_INCOMPLETE)
        return false;

    uint32 const from = state.Step;
    uint32 target = from;
    while (target > 0 && !(state.Route->Steps[target].Action == BotGuideAction::Accept && state.Route->Steps[target].QuestId == questId))
        --target;
    if (state.Route->Steps[target].Action != BotGuideAction::Accept || state.Route->Steps[target].QuestId != questId)
        return false;

    State::RewindBudget& budget = RewindBudgetOf(bot, state, questId);
    if (budget.Relogged || budget.Rewinds >= REWINDS_BEFORE_GIVING_UP)
        return false;
    uint32 const attempt = ++budget.Rewinds;
    if (!AbandonLogQuest(bot, questId, "source_item_missing"))
        return false;

    StopCombat(bot, state);
    MoveCursorBack(state, target);
    state.DeathCount = 0;
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
    SaveRouteCursor(bot, state);
    GuideEv("cursor", "rewound", bot, state).Str("result", "retake").Str("reason", "source_item_missing")
        .UInt("quest", questId).UInt("item", itemId).UInt("from_step", from).UInt("to_step", target)
        .UInt("attempt", attempt).Emit();
    return true;
}

bool BotQuestMgr::LaterQuestNeeds(Player* bot, State const& state, uint32 questId)
{
    std::set<uint32> seen;
    std::vector<uint32> open;
    for (uint32 i = state.Step; i < state.Route->Steps.size(); ++i)
        if (BotGuideStep const& row = state.Route->Steps[i]; row.Action == BotGuideAction::Accept && row.QuestId
            && row.QuestId != questId && !bot->IsQuestRewarded(row.QuestId) && seen.insert(row.QuestId).second)
            open.push_back(row.QuestId);
    while (!open.empty())
    {
        Quest const* const quest = sObjectMgr->GetQuestTemplate(open.back());
        open.pop_back();
        if (!quest)
            continue;
        std::vector<uint32> before(quest->DependentPreviousQuests.begin(), quest->DependentPreviousQuests.end());
        if (int32 const prev = quest->GetPrevQuestId())
            before.push_back(uint32(std::abs(prev)));
        for (uint32 id : before)
        {
            if (id == questId)
                return true;
            if (!bot->IsQuestRewarded(id) && seen.insert(id).second)
                open.push_back(id);
        }
    }
    return false;
}

bool BotQuestMgr::GiveUpDeadlyQuest(Player* bot, State& state, uint32 questId, char const* reason, std::string const& detail)
{
    bool const retried = (state.FailStepIndex == state.Step && state.StepAttempts >= 1)
        || (state.RewindBudgets.contains(questId) && RewindBudgetOf(bot, state, questId).Relogged);
    if (!questId || !retried || bot->GetGroup() || LaterQuestNeeds(bot, state, questId))
        return false;
    StopCombat(bot, state);
    GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", reason)
        .Str("then", "retry_higher").UInt("level", bot->GetLevel()).Str("detail", detail).Emit();
    state.GivenUpQuests.insert_or_assign(questId, State::GiveUpNote{ questId, reason, uint8(bot->GetLevel()) });
    state.RewindBudgets.erase(questId);
    LeaveGivenUpQuest(bot, state, questId);
    SaveRouteCursor(bot, state);
    return true;
}

bool BotQuestMgr::RetryDeadlyQuest(Player* bot, State& state, uint8 levels)
{
    if (state.GivenUpQuests.empty() || !state.Route || bot->GetGroup())
        return false;
    for (auto itr = state.GivenUpQuests.begin(); itr != state.GivenUpQuests.end(); ++itr)
    {
        auto const [questId, note] = *itr;
        if (!note.Level || bot->GetLevel() < note.Level + levels)
            continue;
        QuestStatus const status = bot->GetQuestStatus(questId);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_NONE)
            continue;
        // On the log its first working row, off it the row that takes it.
        auto const& steps = state.Route->Steps;
        auto const row = std::ranges::find_if(steps, [&](BotGuideStep const& step)
        {
            return step.QuestId == questId && step.Action != BotGuideAction::TurnIn
                && (step.Action == BotGuideAction::Accept) == (status == QUEST_STATUS_NONE);
        });
        if (row == steps.end())
            continue;
        uint32 const from = state.Step, to = uint32(row - steps.begin());
        state.GivenUpQuests.erase(itr);
        MoveCursorBack(state, to);
        state.DeathCount = 0;
        state.OutmatchedDeaths = 0;
        state.EventRetreats = 0;
        state.Finished = false;
        SaveRouteCursor(bot, state);
        GuideEv("cursor", "rewound", bot, state).Str("result", "retry").Str("reason", "deadly_quest_higher_level").UInt("quest", questId)
            .UInt("from_step", from).UInt("to_step", to).UInt("given_up_level", note.Level).UInt("level", bot->GetLevel()).Emit();
        return true;
    }
    return false;
}

bool BotQuestMgr::RewindToUnfinishedQuest(Player* bot, State& state)
{
    if (!bot || !state.Route)
        return false;

    if (state.RouteRewinds >= MAX_ROUTE_REWINDS)
        return false;

    for (uint32 i = 0; i < state.Route->Steps.size(); ++i)
    {
        BotGuideStep const& candidate = state.Route->Steps[i];
        if (!candidate.QuestId)
            continue;

        if (state.GivenUpQuests.count(candidate.QuestId))
            continue;

        QuestStatus const status = bot->GetQuestStatus(candidate.QuestId);
        if (status != QUEST_STATUS_INCOMPLETE && status != QUEST_STATUS_COMPLETE)
            continue;

        bool const turnInReady = status == QUEST_STATUS_COMPLETE;
        switch (candidate.Action)
        {
            case BotGuideAction::TurnIn:
                if (!turnInReady)
                    continue;
                break;
            case BotGuideAction::Objective:
            case BotGuideAction::Collect:
            case BotGuideAction::Complete:
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                if (turnInReady)
                    continue;
                break;
            default:
                continue;
        }

        state.Step = i;
        state.EvWhy = "rewind";
        RefreshStepBudget(state, getMSTime());
        state.AttackTarget.Clear();
        state.HasMoveTarget = false;
        state.HazardAvoidCount = 0;
        state.DeathCount = 0;   // a new step starts with a clean death count
        state.OutmatchedDeaths = 0;
        state.EventRetreats = 0;
        state.RetreatActive = false;
        state.RetreatCount = 0;
        ClearTravelPlan(state);
        state.CursorDirty = true;
        state.Finished = false;
        ++state.RouteRewinds;

        GuideEv("cursor", "rewound", bot, state).Str("result", "requeued").Str("reason", "unfinished_quest").UInt("quest", candidate.QuestId).UInt("to_step", state.Step).Str("action", ActionName(candidate.Action)).UInt("rewind", state.RouteRewinds).Emit();
        return true;
    }

    return false;
}
