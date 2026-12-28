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

#include "BotMgrInternal.h"
#include "BotConfig.h"
#include "BotEventLog.h"
#include "BotPerf.h"


std::string BotMgr::MakeProblemKey(uint32 questId, std::string const& reason, uint8 race, uint8 botClass)
{
    // Same tuple as the table's primary key (quest_id, reason, race, class), so
    // the in-memory set and the ledger cannot disagree about "already seen".
    return std::to_string(questId) + ':' + reason + ':' + std::to_string(uint32(race)) + ':'
        + std::to_string(uint32(botClass));
}

void BotMgr::LoadBotProblems()
{
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    _botProblems.clear();

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_PROBLEMS);
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();
            std::string const key = MakeProblemKey(fields[0].GetUInt32(), fields[1].GetString(),
                fields[2].GetUInt8(), fields[3].GetUInt8());

            _botProblems.insert(std::move(key));
        } while (result->NextRow());
    }

    BotEvent("Debug", "startup", "problem_ledger").By("framework").UInt("known", _botProblems.size()).Emit();
}

bool BotMgr::RecordQuestProblem(uint32 questId, std::string const& reason, std::string const& detail,
    uint8 race, uint8 botClass, std::string const& guideKey, uint32 stepIndex,
    std::string const& problemType, bool* firstSighting)
{
    if (firstSighting)
        *firstSighting = false;
    if (reason.empty())
        return false;

    // A quest the core pushes onto every character at login is not the guide's to
    // run: `ObjectMgr::LoadQuests` collects every `QUEST_FLAGS_EX_AUTO_PUSH` quest
    // into `_questTemplatesAutoPush` and `Player::PushQuests` adds - and the core
    // then completes - each of them, with no guide step and no ender involved.
    // Quest 55660 "Time Trials" is the case: it has no `creature_questender` and no
    // `gameobject_questender` in this world DB, so 31 characters hold it COMPLETE
    // forever. That is noise in the "a COMPLETE quest the bot never turned in"
    // triage, not a defect. The guard is a *quest* rule: it looks
    // the id up in `quest_template`, which another problem type's id space is not.
    if (problemType == "quest")
    {
        if (Quest const* quest = sObjectMgr->GetQuestTemplate(questId))
        {
            if (quest->IsAutoPush())
            {
                // The caller's Guide.quest.problem event says it (recorded = false).
                return false;
            }
        }
    }

    if (!sBotConfig->Questing.LogProblems)
    {
        // Persistence off (a noisy investigation): the defect is still visible in
        // the event (recorded = false), only the ledger rows are suppressed - and nothing is remembered
        // as known, so HasQuestProblem stays an honest answer.
        return false;
    }

    {
        std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
        bool const added = _botProblems.insert(MakeProblemKey(questId, reason, race, botClass)).second;
        if (firstSighting)
            *firstSighting = added;
    }

    // One statement for both cases: the insert creates the row (occurrences = 1),
    // a duplicate counts the known defect up and refreshes its context. The kind is
    // written on the insert only: a duplicate is the same defect, so its kind cannot
    // have changed.
    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_UPS_BOT_PROBLEM);
    stmt->setUInt32(0, questId);
    stmt->setString(1, reason);
    stmt->setUInt8(2, race);
    stmt->setUInt8(3, botClass);
    stmt->setString(4, detail);
    stmt->setString(5, guideKey);
    stmt->setUInt32(6, stepIndex);
    stmt->setString(7, problemType);
    CharacterDatabase.Execute(stmt);

    return true;
}

bool BotMgr::HasQuestProblem(uint32 questId, std::string const& reason, uint8 race, uint8 botClass) const
{
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    return _botProblems.count(MakeProblemKey(questId, reason, race, botClass)) != 0;
}

std::vector<BotQuestProblem> BotMgr::GetQuestProblems(bool fixed, uint32 limit)
{
    std::vector<BotQuestProblem> problems;

    CharacterDatabasePreparedStatement* stmt = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_PROBLEM_LIST);
    stmt->setBool(0, fixed);
    stmt->setUInt32(1, limit);
    if (PreparedQueryResult result = CharacterDatabase.Query(stmt))
    {
        do
        {
            Field* fields = result->Fetch();

            BotQuestProblem problem;
            problem.QuestId     = fields[0].GetUInt32();
            problem.Reason      = fields[1].GetString();
            problem.Race        = fields[2].GetUInt8();
            problem.BotClass    = fields[3].GetUInt8();
            problem.Detail      = fields[4].GetString();
            problem.GuideKey    = fields[5].GetString();
            problem.StepIndex   = fields[6].GetUInt32();
            problem.Occurrences = fields[7].GetUInt32();
            problem.FirstSeen   = fields[8].GetString();
            problem.LastSeen    = fields[9].GetString();
            problem.Decision    = fields[10].GetString();
            problem.Proof       = fields[11].IsNull() ? std::string() : fields[11].GetString();
            problems.push_back(std::move(problem));
        } while (result->NextRow());
    }

    return problems;
}

bool BotMgr::MarkQuestProblemFixed(uint32 questId, std::string const& reason, std::string& error)
{
    CharacterDatabasePreparedStatement* exists = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_PROBLEM_EXISTS);
    exists->setUInt32(0, questId);
    exists->setString(1, reason);
    if (!CharacterDatabase.Query(exists))
    {
        error = Trinity::StringFormat("No ledger row for quest {} / reason '{}'.", questId, reason);
        return false;
    }

    CharacterDatabasePreparedStatement* update = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_PROBLEM_FIXED);
    update->setUInt32(0, questId);
    update->setString(1, reason);
    // Blocking execute: the caller (a command) reports the result, so the next
    // `GetQuestProblems` must see the new `fixed` value.
    BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(update); });

    // Drop every observed variant of the defect from the known set, so a
    // recurrence is reported as a first sighting again instead of being counted
    // up silently.
    std::string const prefix = Trinity::StringFormat("{}:{}:", questId, reason);
    std::lock_guard<std::recursive_mutex> tablesLock(_tablesMutex);
    std::erase_if(_botProblems, [&prefix](std::string const& key) { return key.starts_with(prefix); });

    BotEvent("Guide", "quest", "problem_marked").By("gm").UInt("quest", questId).Str("reason", reason).Str("status", "fixed").Emit();
    return true;
}

std::vector<std::string_view> const& BotMgr::GetProblemDecisions()
{
    // The ledger's triage vocabulary. `undecided` must stay first and keep its
    // spelling: it is the column default in
    // bots_1_schema_bot_problematic_quests.sql, whose header
    // documents what each state means. `fixed` is deliberately not a decision -
    // it is the separate "a shipped fix removed this defect" flag.
    static std::vector<std::string_view> const decisions =
    {
        "undecided",       // not judged yet (the column default)
        "not_a_defect",    // the row records correct controller behaviour
        "bot_gap",         // our controller/core code is what blocks the quest
        "data_gap",        // the world database has no way to run it
        "route_artifact",  // the guide reaches ahead of the content's own order
        "needs_recheck",   // seen but not judged; re-verify before acting
        "wont_fix",        // understood, deliberately not fixed in this dataset
    };
    return decisions;
}

bool BotMgr::IsKnownProblemDecision(std::string_view decision)
{
    for (std::string_view known : GetProblemDecisions())
        if (StringEqualI(decision, known))
            return true;

    return false;
}

std::string BotMgr::GetProblemDecisionNames()
{
    std::string names;
    for (std::string_view known : GetProblemDecisions())
    {
        if (!names.empty())
            names += ", ";
        names += known;
    }

    return names;
}

bool BotMgr::SetQuestProblemDecision(uint32 questId, std::string const& reason,
    std::string_view decision, std::string& error)
{
    if (!IsKnownProblemDecision(decision))
    {
        error = Trinity::StringFormat("Unknown decision '{}' for quest {} / reason '{}'. Known decisions: {}.",
            decision, questId, reason, GetProblemDecisionNames());
        return false;
    }

    CharacterDatabasePreparedStatement* exists = CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_PROBLEM_EXISTS);
    exists->setUInt32(0, questId);
    exists->setString(1, reason);
    if (!CharacterDatabase.Query(exists))
    {
        error = Trinity::StringFormat("No ledger row for quest {} / reason '{}'.", questId, reason);
        return false;
    }

    // The vocabulary is lower case, so the matched name is the lower-cased input.
    std::string canonical(decision);
    std::transform(canonical.begin(), canonical.end(), canonical.begin(), [](unsigned char c) { return char(std::tolower(c)); });

    CharacterDatabasePreparedStatement* update = CharacterDatabase.GetPreparedStatement(CHAR_UPD_BOT_PROBLEM_DECISION);
    update->setString(0, canonical);
    update->setUInt32(1, questId);
    update->setString(2, reason);
    // Blocking execute, like MarkQuestProblemFixed: the caller is a command that
    // reports the result, so the next read has to see the new value. `fixed` is
    // not touched, and neither is the in-memory known set: a decision changes what
    // an operator concluded, not whether the defect has been seen before.
    BotPerf::Timed(BotPerf::Id::SyncDirectWrite, [&] { CharacterDatabase.DirectExecute(update); });

    BotEvent("Guide", "quest", "problem_marked").By("gm").UInt("quest", questId).Str("reason", reason).Str("status", canonical).Emit();
    return true;
}
