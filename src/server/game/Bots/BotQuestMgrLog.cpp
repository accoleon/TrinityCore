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
// BotQuestMgr: the bot's quest log - unwanted and given up quests and free slots.

#include "BotConfig.h"
#include "BotGuideMgr.h"
#include "GitRevision.h"
#include "GridNotifiersImpl.h"
#include "BotQuestMgr.h"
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

std::set<uint32> BotQuestMgr::RemainingRouteQuestIds(State const& state) const
{
    std::set<uint32> remaining;

    if (state.Route)
        for (std::size_t i = state.Step; i < state.Route->Steps.size(); ++i)
            if (state.Route->Steps[i].QuestId)
                remaining.insert(state.Route->Steps[i].QuestId);

    return remaining;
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

    // An area's quest is not swept: the area gives it again at the next entry, and takes it out of the log at the exit.
    std::erase_if(unwanted, [](UnwantedLogQuest const& candidate)
    {
        Quest const* const quest = sObjectMgr->GetQuestTemplate(candidate.QuestId);
        return quest && quest->GetQuestType() == QUEST_TYPE_TASK;
    });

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
