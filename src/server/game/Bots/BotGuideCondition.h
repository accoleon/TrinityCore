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


#ifndef BOT_GUIDE_CONDITION_H
#define BOT_GUIDE_CONDITION_H

#include "BotGuideMgr.h"
#include <string>
#include <vector>

class Player;
class Quest;
struct QuestObjective;

/// Result of one condition row. Unknown = the server cannot see it (an `unparsed` row, an unrecognized
/// kind, a missing DB2 entry); a role decides what unknown means (`only`: true, so the step still runs).
enum class BotCondValue : uint8 { False = 0, True, Unknown };

TC_GAME_API BotGuideCondKind ParseBotGuideCondKind(std::string const& kind);
TC_GAME_API char const* BotGuideCondKindName(BotGuideCondKind kind);

/// The objective a guide's `|q <quest>/<n>` names: Zygor's 1-based index counts the objectives the client's quest log
/// shows, in `Order` - a HIDDEN objective (a scene's or a script's hidden credit) is not one of them. From
/// FIRST_GUIDE_OBJECTIVE_ID on, the number is the objective's own id: a corrected row names a hidden objective that way.
/// nullptr when \a index is out of range.
inline constexpr int32 FIRST_GUIDE_OBJECTIVE_ID = 1000;
TC_GAME_API QuestObjective const* GetGuideQuestObjective(Quest const* quest, int32 index);

/// True when \a objective of the bot's quest \a questId counts as done for a guide row: the core's
/// Player::IsQuestObjectiveComplete for a PROGRESS_BAR objective or one with no storage slot, the count at Amount
/// otherwise. An objective flagged PART_OF_PROGRESS_BAR is also done once the quest's PROGRESS_BAR objective is
/// complete: the bar is what the quest needs, not every objective that feeds it. Never reads the slot data of a
/// PROGRESS_BAR objective.
TC_GAME_API bool IsGuideQuestObjectiveDone(Player* bot, uint32 questId, QuestObjective const& objective);

/// One row, negate applied (an Unknown stays Unknown).
TC_GAME_API BotCondValue EvaluateBotGuideCondition(Player* bot, BotGuideStep const& step, BotGuideStepCondition const& cond);

/// The role's expression: rows sharing an alt are ANDed, alts ORed. A role with no rows passes. Unknown rows
/// count as `unknownValue` (only: true; `complete` passes false). `trace` (optional) receives the
/// per-alt rows; `count` feeds the per-kind counters. `failing` (optional) the first alt's first false row.
TC_GAME_API bool EvaluateBotGuideRole(Player* bot, BotGuideStep const& step, BotGuideStepCondition::Role role,
    bool unknownValue, bool count, std::string* trace, std::string* failing, bool pairNotInLogSatisfied = false);

/// A bound row's done rule. Its step's `complete` (the AND of objective_remaining(q,o) == 0 over the
/// step's `|q` pairs) where a pair whose quest is not INCOMPLETE in the bot's log (not taken, complete, rewarded,
/// failed) counts as satisfied; every other unknown atom counts as not done. A row with no `complete` rows is
/// done when its own quest is not INCOMPLETE.
TC_GAME_API bool EvaluateBotGuideBoundDone(Player* bot, BotGuideStep const& step, std::string* trace = nullptr,
    std::string* failing = nullptr);

/// One condition store for both compilers' rows (`characters.bot_condition`). A guide step's
/// only_cond / complete_cond and a travel gate_id (bot_travel_edge / _greenborder / _wall) are cond_ids of their owner.
enum class BotConditionOwner : uint8 { Guide = 0, Travel = 1 };
using BotConditionRows = std::vector<BotGuideStepCondition>;

/// Loads every `bot_condition` row once (BotMgr::Initialize, before the guide/travel loaders); read-only afterwards.
TC_GAME_API void LoadBotConditions();
/// The rows of one condition (alts ORed, rows of one alt ANDed), or nullptr when the id has no rows.
TC_GAME_API BotConditionRows const* FindBotCondition(BotConditionOwner owner, uint32 condId);

/// The one evaluator of a row vector on the real Player: OR of alts of ANDs; an Unknown row counts as
/// `unknownValue` (guide `only`: true; a travel gate: false, so an unparsed gate keeps its edge closed).
/// `ownQuest` is the bare `questpossible` fallback (a guide step's quest; 0 for a travel gate). No rows = true.
TC_GAME_API bool EvaluateBotConditionRows(Player* bot, BotConditionRows const& rows, bool unknownValue, uint32 ownQuest = 0);

/// A guide's `condition_valid` (`bot_guide_valid` -> a `bot_condition` id). Same OR-of-ANDs as
/// EvaluateBotConditionRows with two guide-validity rules: an Unknown row is true (the guide stays selectable) and
/// a `chromie_time` row reads the bot's real timeline (UiChromieTimeExpansionID; the legacy-zone guides gate on it),
/// except that a bot below Player::ChromieTimeMinLevel cannot hold one and the row is true. \a failing
/// receives the failing alt's rows (`alt 0: level >=; quest_completed 86522 ...`) when it returns false.
TC_GAME_API bool EvaluateBotGuideValidity(Player* bot, BotConditionRows const& rows, std::string* failing = nullptr);

/// A step jump's condition (`bot_guide_step_jump.cond_id`). Same OR-of-ANDs, an Unknown row is false
/// (an unreadable condition never moves the cursor), and a `chromie_time` row reads the bot's real timeline
/// (UiChromieTimeExpansionID, the id Zygor's chromietime() compares with) - the guide's era dispatch.
/// \a trace (optional) receives the rows of the alt that held.
TC_GAME_API bool EvaluateBotGuideJumpCondition(Player* bot, BotConditionRows const& rows, std::string* trace = nullptr);

TC_GAME_API std::string BotGuideCondCounterSummary();
/// Called by the step controller; logs the counter summary every N row evaluations.
TC_GAME_API void BotGuideCondMaybeLogCounters();

#endif
