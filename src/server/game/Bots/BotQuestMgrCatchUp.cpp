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

// BotQuestMgr: the guide read again at the first login after a server start, and the way back to the row the bot was on.

#include "BotQuestMgr.h"
#include "BotCatchUpRules.h"
#include "BotGuideCondition.h"
#include "BotMgr.h"
#include "BotQuestMgrInternal.h"
#include "DatabaseEnv.h"
#include "GitRevision.h"
#include "Group.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Util.h"
#include <algorithm>
#include <chrono>

using namespace BotQuestDetail;

namespace BotCatchUpRules
{
    std::string Write(Kept const& kept)
    {
        if (kept.ReturnOrder == Kept::NO_RETURN && kept.Tried.empty())
            return "";
        auto const list = [](std::set<uint32> const& quests)
        {
            std::string out;
            for (uint32 quest : quests)
                out += (out.empty() ? "" : ",") + std::to_string(quest);
            return out;
        };
        return Trinity::StringFormat("{};{};{};{}", kept.Build,
            kept.ReturnOrder == Kept::NO_RETURN ? std::string("-") : std::to_string(kept.ReturnOrder), list(kept.Working), list(kept.Tried));
    }

    Kept Read(std::string_view text, std::string_view build)
    {
        Kept kept;
        kept.Build = build;
        std::vector<std::string_view> const parts = Trinity::Tokenize(text, ';', true);
        if (parts.size() != 4)
            return kept;
        kept.ReturnOrder = Trinity::StringTo<uint32>(parts[1]).value_or(Kept::NO_RETURN);
        if (parts[0] != build)
            return kept;
        auto const read = [](std::string_view list, std::set<uint32>& quests)
        {
            for (std::string_view item : Trinity::Tokenize(list, ',', false))
                if (Optional<uint32> quest = Trinity::StringTo<uint32>(item))
                    quests.insert(*quest);
        };
        read(parts[2], kept.Working);
        read(parts[3], kept.Tried);
        return kept;
    }

    std::string BuildName(std::string_view revision, std::string_view applied)
    {
        uint64 hash = 14695981039346656037ull;      // FNV-1a
        for (std::string_view part : { revision, std::string_view("|"), applied })
            for (char c : part)
                hash = (hash ^ uint8(c)) * 1099511628211ull;
        return Trinity::StringFormat("{:016x}", hash);
    }
}

namespace
{
    // The step jumps one reading may take: a guide whose jumps lead back in a circle is not read further.
    constexpr uint32 MAX_SCAN_JUMPS = 64;

    std::string& Build()
    {
        static std::string build = BotCatchUpRules::BuildName(GitRevision::GetHash(), "");
        return build;
    }

    BotCatchUpRules::Status StatusOf(Player const* bot, uint32 questId)
    {
        using BotCatchUpRules::Status;
        switch (bot->GetQuestStatus(questId))
        {
            case QUEST_STATUS_NONE: return Status::None;
            case QUEST_STATUS_INCOMPLETE: return Status::Incomplete;
            case QUEST_STATUS_COMPLETE: return Status::Complete;
            case QUEST_STATUS_REWARDED: return Status::Rewarded;
            default: return Status::Failed;
        }
    }

    BotCatchUpRules::Kind KindOf(BotGuideStep const& row)
    {
        using BotCatchUpRules::Kind;
        switch (row.Action)
        {
            case BotGuideAction::Accept:
                return Kind::Accept;
            case BotGuideAction::TurnIn:
                return Kind::TurnIn;
            case BotGuideAction::Objective:
            case BotGuideAction::Collect:
            case BotGuideAction::Complete:
            case BotGuideAction::Kill:
            case BotGuideAction::Mob:
            case BotGuideAction::Use:
            case BotGuideAction::Cast:
            case BotGuideAction::Click:
                return Kind::Objective;
            case BotGuideAction::Talk:
            case BotGuideAction::Target:
            case BotGuideAction::Buy:
                return row.ObjectiveIndex >= 1 ? Kind::Objective : Kind::Other;
            default:
                return Kind::Other;
        }
    }

    bool HasStarter(uint32 questId)
    {
        return !sBotGuideMgr->GetQuestStarters(questId).empty() || !sBotGuideMgr->GetQuestStarterGameObjects(questId).empty()
            || sBotGuideMgr->GetQuestStarterItem(questId) || sBotGuideMgr->HasAdventureMapStarter(questId);
    }

    /// The jump that takes the reading off the step \a order: its completion jumps when the step is left, else its entry
    /// jumps. The route's size for a jump out of the guide.
    Optional<uint32> JumpFrom(Player* bot, BotGuideRoute const& route, uint32 order, bool onComplete)
    {
        if (std::vector<BotGuideStepJump> const* const jumps = route.JumpsAt(order))
            for (BotGuideStepJump const& jump : *jumps)
            {
                if (jump.OnComplete != onComplete || (!onComplete && (jump.Cond.empty() || (jump.HasTargetOrder && jump.TargetOrder == order))))
                    continue;
                if (EvaluateBotGuideJumpCondition(bot, jump.Cond))
                    return jump.HasTargetOrder ? route.IndexOfOrder(jump.TargetOrder) : uint32(route.Steps.size());
            }
        return {};
    }

    /// A row without a quest that is walked on the way to the row after it, not one that grinds, binds or buys.
    bool LeadsOn(BotGuideStep const& row)
    {
        return !row.QuestId && row.Action != BotGuideAction::Ding && row.Action != BotGuideAction::Home && row.Action != BotGuideAction::Buy;
    }
}

void BotQuestMgr::LoadCatchUpBuild()
{
    // The updater writes the hash of every file it applies, so an edited file changes the sum.
    std::string applied;
    auto const add = [&applied](QueryResult result)
    {
        if (result)
            applied += Trinity::StringFormat("{}:{};", (*result)[0].GetUInt64(), (*result)[1].GetUInt64());
    };
    constexpr char const* SUM = "SELECT COUNT(*), CAST(COALESCE(BIT_XOR(CRC32(CONCAT(name, hash))), 0) AS UNSIGNED) FROM updates";
    add(WorldDatabase.Query(SUM));
    add(CharacterDatabase.Query(SUM));
    add(HotfixDatabase.Query(SUM));
    Build() = BotCatchUpRules::BuildName(GitRevision::GetHash(), applied);
    BotEvent("Debug", "startup", "catch_up_build").By("framework").Str("build", Build()).Str("revision", GitRevision::GetHash())
        .Str("applied_sql", applied).Emit();
}

std::string BotQuestMgr::PersistedCatchUp(Player const* bot, State const& state)
{
    BotCatchUpRules::Kept kept;
    kept.Build = Build();
    if (state.CatchUpRoute && state.CatchUpRoute == state.Route)
    {
        kept.ReturnOrder = CursorStepOrder(*state.Route, state.CatchUpReturn);
        kept.Working = state.CatchUpWorking;
    }
    kept.Tried = state.CatchUpTried;
    // A quest given up on this build is one that failed on it.
    for (auto const& [questId, note] : state.GivenUpQuests)
        if (!note.Restored && note.Reason != PROBLEM_INSTANCE_CONTENT && note.Reason != PROBLEM_QUEST_DECLINED)
            kept.Tried.insert(questId);
    std::erase_if(kept.Tried, [bot](uint32 questId) { return bot->IsQuestRewarded(questId); });
    return BotCatchUpRules::Write(kept);
}

void BotQuestMgr::RestoreCatchUp(State& state, BotGuideRoute const& route, std::string const& stored)
{
    BotCatchUpRules::Kept kept = BotCatchUpRules::Read(stored, Build());
    state.CatchUpTried = std::move(kept.Tried);
    if (kept.ReturnOrder == BotCatchUpRules::Kept::NO_RETURN)
        return;
    BotRouteCursor back;
    back.StepOrder = kept.ReturnOrder;
    state.CatchUpRoute = &route;
    state.CatchUpReturn = CursorIndexIn(route, back);
    state.CatchUpWorking = std::move(kept.Working);
    state.CatchUpAt = UINT32_MAX;
}

bool BotQuestMgr::CatchUpGoesBackTo(Player* bot, State const& state, BotGuideRoute const& route, uint32 index, uint32 kept) const
{
    BotGuideStep const& step = route.Steps[index];
    uint32 const questId = step.QuestId;
    if (!questId || bot->IsQuestRewarded(questId) || state.CatchUpTried.contains(questId))
        return false;

    BotCatchUpRules::Row row;
    row.Quest = StatusOf(bot, questId);
    row.Work = KindOf(step);
    row.Working = state.CatchUpWorking.contains(questId);
    // Off the log only a row that takes the quest is of use, on it the accept is done.
    bool const taking = row.Quest == BotCatchUpRules::Status::None;
    if (taking ? row.Work != BotCatchUpRules::Kind::Accept && !step.AreaQuest : row.Work == BotCatchUpRules::Kind::Accept)
        return false;

    if (auto const note = state.GivenUpQuests.find(questId); note != state.GivenUpQuests.end()
        && (!note->second.Restored || bot->GetLevel() < note->second.Level + (note->second.Level ? DEADLY_RETRY_LEVELS : 0)))
        return false;
    if (std::vector<BotGuideStepDefect> const* const defects = sBotGuideMgr->GetStepDefects(step.StepId); defects && !defects->empty())
        return false;
    if (!CatchUpRowApplies(bot, step))
        return false;
    Quest const* const quest = sObjectMgr->GetQuestTemplate(questId);
    if (quest->IsRepeatable() || quest->IsDailyOrWeekly() || quest->IsMonthly() || quest->IsSeasonal() || quest->IsWorldQuest())
        return false;

    row.Done = IsStepSatisfied(bot, step, questId) || (!step.Bound && step.HasComplete
        && EvaluateBotGuideRole(bot, step, BotGuideStepCondition::Role::Complete, false, false, nullptr, nullptr));
    if (row.Done)
        return false;
    if (taking)
        row.Takeable = AwaitsTaskQuestArea(bot, step) || (row.Work == BotCatchUpRules::Kind::Accept && bot->CanTakeQuest(quest, false)
            && HasStarter(questId) && (!IsPureTurnInQuest(quest) || bot->CanRewardQuest(quest, false)));
    else if (step.ObjectiveIndex >= 1 && !step.Sticky)
        if (QuestObjective const* const objective = GetGuideQuestObjective(quest, step.ObjectiveIndex))
        {
            uint16 const slot = bot->FindQuestSlot(questId);
            row.OwnObjective = true;
            row.OwnOpen = slot < MAX_QUEST_LOG_SIZE && !(objective->Flags & QUEST_OBJECTIVE_FLAG_OPTIONAL)
                && !IsGuideQuestObjectiveDone(bot, questId, *objective) && bot->IsQuestObjectiveCompletable(slot, quest, *objective);
        }
    if (!BotCatchUpRules::GoesBackTo(row))
        return false;

    // The guide does the same work again from the kept row on: a repeated accept or turn-in, another row of the objective.
    // An objective row that names none, or a sticky one, is made up for by any row the quest has there.
    for (uint32 i = kept; i < route.Steps.size() && !row.Later; ++i)
    {
        BotGuideStep const& later = route.Steps[i];
        if (later.QuestId != questId || !CatchUpRowApplies(bot, later))
            continue;
        BotCatchUpRules::Kind const work = KindOf(later);
        row.Later = taking || row.Work == BotCatchUpRules::Kind::TurnIn ? work == row.Work
            : !row.OwnObjective || later.ObjectiveIndex == step.ObjectiveIndex;
    }
    return BotCatchUpRules::GoesBackTo(row) && !RowInstanceMap(bot, &route, index) && !QuestInstanceRowMap(bot, &route, questId);
}

BotQuestMgr::CatchUpScan BotQuestMgr::FindCatchUpStep(Player* bot, State const& state, BotGuideRoute const& route, uint32 from, uint32 kept) const
{
    CatchUpScan scan;
    scan.Step = kept;
    std::vector<BotGuideStep> const& steps = route.Steps;
    kept = std::min<uint32>(kept, uint32(steps.size()));
    uint32 jumps = 0;
    for (uint32 i = from; i < kept;)
    {
        if (i == from || steps[i].Order != steps[i - 1].Order)
        {
            // The guide's own way: a section it jumps over for this bot is not read.
            Optional<uint32> to;
            if (i != from)
                to = JumpFrom(bot, route, steps[i - 1].Order, true);
            if (!to)
                to = JumpFrom(bot, route, steps[i].Order, false);
            if (to)
            {
                if (++jumps > MAX_SCAN_JUMPS || *to >= kept)
                    break;
                // The step jumped to is entered by its own jumps.
                i = *to;
                from = i;
                continue;
            }
        }
        if (JumpHeldRow(route, i))
            break;                          // which way the guide went on from here is not known
        ++scan.Rows;
        if (CatchUpGoesBackTo(bot, state, route, i, kept))
        {
            scan.Step = i;
            scan.Quest = steps[i].QuestId;
            break;
        }
        ++i;
    }
    return scan;
}

uint32 BotQuestMgr::CatchUpAtLogin(Player* bot, State& state, uint32 step)
{
    BotGoal const goal = sBotMgr->GetBotGoal(bot);
    if (!state.Route || state.Route->Key == BotGuideMgr::CHROMIE_TIME_GUIDE_KEY || (goal != BotGoal::Questing && goal != BotGoal::Leveling)
        || bot->GetGroup())
        return step;

    auto const start = std::chrono::steady_clock::now();
    BotGuideRoute const& route = *state.Route;
    uint32 const kept = state.CatchUpRoute == &route ? std::max(step, state.CatchUpReturn) : step;
    state.CatchUpWorking.clear();
    CatchUpScan const scan = FindCatchUpStep(bot, state, route, 0, kept);

    // The step the row belongs to is entered at its first row: the rows that lead there and its accept come with it.
    uint32 to = scan.Step;
    while (scan.Quest && to > 0 && route.Steps[to - 1].Order == route.Steps[to].Order)
        --to;
    char const* reason = "nothing_open";
    if (scan.Quest)
    {
        reason = bot->GetQuestStatus(scan.Quest) == QUEST_STATUS_NONE ? "quest_not_taken" : "quest_left_open";
        state.CatchUpRoute = &route;
        state.CatchUpReturn = kept;
        WorkOnCaughtUpQuest(state, scan.Quest);
    }
    else
    {
        state.CatchUpRoute = nullptr;
        state.CatchUpReturn = UINT32_MAX;
    }
    state.CatchUpAt = UINT32_MAX;
    if (to != step)
    {
        state.StepAttempts = 0;
        state.FailStepIndex = UINT32_MAX;
        state.CursorDirty = true;
    }
    auto const us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
    BotEvent("Guide", "cursor", "caught_up").Bot(bot).Str("guide", route.Key).UInt("from_step", step).UInt("to_step", to)
        .UInt("return_step", kept).UInt("quest", scan.Quest).Str("reason", reason).UInt("rows_read", scan.Rows).UInt("us", uint64(us)).Emit();
    return to;
}

void BotQuestMgr::WorkOnCaughtUpQuest(State& state, uint32 questId)
{
    if (!state.CatchUpWorking.insert(questId).second)
        return;
    state.GivenUpQuests.erase(questId);
    state.RewindBudgets.erase(questId);
    state.PrereqRewound.erase(questId);
}

bool BotQuestMgr::TickCatchUp(QuestTick& tick)
{
    Player* const bot = tick.Bot;
    State& state = tick.BotState;
    if (!state.CatchUpRoute)
        return false;
    if (state.CatchUpRoute != state.Route || state.Step >= state.CatchUpReturn)
    {
        EndCatchUp(bot, state);
        return false;
    }
    if (state.CatchUpAt == state.Step || bot->IsBeingTeleported())
        return false;

    std::vector<BotGuideStep> const& steps = state.Route->Steps;
    uint32 const from = state.Step;
    CatchUpScan const scan = FindCatchUpStep(bot, state, *state.Route, from, state.CatchUpReturn);     // behind the cursor when a jump leads back
    bool const atWork = state.CatchUpWorking.contains(scan.Quest);
    if (scan.Quest)
        WorkOnCaughtUpQuest(state, scan.Quest);

    // The rows without a quest just before the row lead to it: all of them for a quest at work, else those of its own step.
    uint32 to = scan.Step;
    if (scan.Quest)
    {
        while (to > from && LeadsOn(steps[to - 1]) && (atWork || steps[to - 1].Order == steps[scan.Step].Order))
            --to;
        // A cursor already on the way there stays on it.
        if (to > from && std::all_of(steps.begin() + from, steps.begin() + to, LeadsOn))
            to = from;
        if (to == scan.Step && steps[to].Bound)
        {
            uint32 first = 0, end = 0;
            BoundGroupRange(state, to, first, end);
            to = std::max(first, from);
        }
    }
    state.CatchUpAt = to;
    if (to == from)
        return false;

    StopCombat(bot, state);
    state.BoundGuard = false;
    state.BoundWaitStep = UINT32_MAX;
    state.BoundTalkTryStep = UINT32_MAX;
    state.GrindStep = UINT32_MAX;
    state.TravelCheckStep = UINT32_MAX;
    state.TravelStartedStep = UINT32_MAX;
    state.GameObjectTarget.Clear();
    state.PendingJump = nullptr;
    state.PendingJumpRoute = nullptr;
    ClearHuntPoints(state);
    MoveCursorBack(state, to);
    state.EvWhy = "caught_up";
    state.DeathCount = 0;
    state.OutmatchedDeaths = 0;
    state.EventRetreats = 0;
    state.CurrentQuest = 0;                 // the rows before the next quest row belong to that one
    state.RouteTravelActive = false;        // armed for the row the cursor left
    if (!scan.Quest)
        EndCatchUp(bot, state);
    SaveRouteCursor(bot, state);
    BotEvent("Guide", "cursor", "skipped").Bot(bot).Str("guide", state.Route->Key).Int("n", int64(to) - int64(from)).UInt("now_at", to)
        .UInt("steps", steps.size()).UInt("quest", scan.Quest).Str("after", "caught_up").Emit();
    return true;
}

void BotQuestMgr::EndCatchUp(Player* bot, State& state)
{
    // A quest the cursor went by without its reward had its try on this build.
    for (uint32 questId : state.CatchUpWorking)
        if (!bot->IsQuestRewarded(questId))
            state.CatchUpTried.insert(questId);
    state.CatchUpWorking.clear();
    state.CatchUpRoute = nullptr;
    state.CatchUpReturn = UINT32_MAX;
    state.CatchUpAt = UINT32_MAX;
    state.CursorDirty = true;
}

bool BotQuestMgr::GiveUpCaughtUpQuest(Player* bot, State& state, uint32 questId, char const* reason, std::string const& detail)
{
    if (!state.CatchUpRoute || state.CatchUpRoute != state.Route || state.Step >= state.CatchUpReturn)
        return false;

    StopCombat(bot, state);
    ClearTravelPlan(state);
    state.RouteTravelActive = false;
    GuideEv("quest", "given_up", bot, state).UInt("quest", questId).Str("reason", reason).Str("then", "catch_up_goes_on")
        .UInt("return_step", state.CatchUpReturn).UInt("level", bot->GetLevel()).Str("detail", detail).Emit();
    if (questId && !bot->IsQuestRewarded(questId))
    {
        std::string_view const why(reason);
        bool const deadly = why == PROBLEM_STEP_KILLS_BOT || why == PROBLEM_OBJECTIVE_OUTMATCHED;
        state.CatchUpTried.insert(questId);
        state.CatchUpWorking.erase(questId);
        state.GivenUpQuests.insert_or_assign(questId, State::GiveUpNote{ questId, reason, deadly ? uint8(bot->GetLevel()) : uint8(0) });
        state.RewindBudgets.erase(questId);
    }
    LeaveGivenUpQuest(bot, state, questId);
    SaveRouteCursor(bot, state);
    return true;
}
