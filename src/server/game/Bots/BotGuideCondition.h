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

class Player;

/// Result of one condition row. Unknown = the server cannot see it (an `unparsed` row, an unrecognized
/// kind, a missing DB2 entry); a role decides what unknown means (`only`: true, so the step still runs).
enum class BotCondValue : uint8 { False = 0, True, Unknown };

TC_GAME_API BotGuideCondKind ParseBotGuideCondKind(std::string const& kind);
TC_GAME_API char const* BotGuideCondKindName(BotGuideCondKind kind);

/// One row, negate applied (an Unknown stays Unknown).
TC_GAME_API BotCondValue EvaluateBotGuideCondition(Player* bot, BotGuideStep const& step, BotGuideStepCondition const& cond);

/// The role's expression: rows sharing an alt are ANDed, alts ORed. A role with no rows passes. Unknown rows
/// count as `unknownValue` (only: true; item 586's `complete` passes false). `trace` (optional) receives the
/// per-alt rows; `count` feeds the per-kind counters. `failing` (optional) the first alt's first false row.
TC_GAME_API bool EvaluateBotGuideRole(Player* bot, BotGuideStep const& step, BotGuideStepCondition::Role role,
    bool unknownValue, bool count, std::string* trace, std::string* failing);

TC_GAME_API std::string BotGuideCondCounterSummary();
/// Called by the step controller; logs the counter summary every N row evaluations.
TC_GAME_API void BotGuideCondMaybeLogCounters();

#endif
