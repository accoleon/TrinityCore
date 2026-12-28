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
// The handlers behind the `.bots` and `.wth` command tables, and the helpers several of them share.

#ifndef TRINITYCORE_BOT_COMMAND_HANDLERS_H
#define TRINITYCORE_BOT_COMMAND_HANDLERS_H

#include "ChatCommand.h"
#include "Define.h"
#include "Optional.h"
#include <string>
#include <string_view>
#include <vector>

class ChatHandler;
class Map;
class Player;
class Quest;

namespace BotCommands
{
    using Trinity::ChatCommands::Tail;

    bool HandleBotsSimHazSpellCommand(ChatHandler* handler, uint32 spellId);
    bool HandleBotsSimHazScanCommand(ChatHandler* handler);
    bool HandleBotsSimTurnInCommand(ChatHandler* handler, std::string_view botName, uint32 questId);
    bool HandleBotsSimHazAtCommand(ChatHandler* handler, std::string_view botName);
    bool HandleWthGetCommand(ChatHandler* handler, std::string_view name, std::string_view query, Tail args);
    bool HandleWthEvalCommand(ChatHandler* handler, std::string_view name, Tail lua);
    bool HandleWthDoCommand(ChatHandler* handler, std::string_view name, std::string_view action, Tail args);
    bool HandleBotsLoginCommand(ChatHandler* handler, std::string_view botName);
    bool HandleBotsStageCommand(ChatHandler* handler, Tail tail);
    bool HandleBotsControllerStrategyCommand(ChatHandler* handler, Optional<std::string_view> mode, Optional<uint32> instanceId);
    bool HandleBotsControllerModelCommand(ChatHandler* handler, Optional<std::string_view> what);
    bool HandleBotsRaidSeatCommand(ChatHandler* handler, std::string_view names, uint8 subgroup);
    bool HandleBotsLevelCommand(ChatHandler* handler, std::string_view botName, int16 level);
    bool HandleBotsCreateCommand(ChatHandler* handler, std::string_view botName,
        Optional<uint8> raceArg, Optional<uint8> classArg, Optional<uint8> genderArg);
    bool HandleBotsGuideCondCommand(ChatHandler* handler, uint32 stepId, Optional<std::string_view> botName);
    bool HandleBotsGuideCondStatsCommand(ChatHandler* handler);
    bool HandleBotsStuckCommand(ChatHandler* handler, Optional<std::string_view> mode);
    bool HandleBotsCoverageCommand(ChatHandler* handler);
    bool HandleBotsListCommand(ChatHandler* handler);
    bool HandleBotsTargetCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> verb,
        Optional<std::string_view> restWord, Optional<uint32> restSeconds);
    bool HandleBotsLogoutCommand(ChatHandler* handler, std::string_view botName);
    bool HandleBotsDeleteCommand(ChatHandler* handler, std::string_view botName);
    bool HandleBotsInviteCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> leaderName);
    bool HandleBotsGoalCommand(ChatHandler* handler, std::string_view botName, std::string_view goalName);
    bool HandleBotsRotationCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& specArg);
    bool HandleBotsStrategyCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& strategyArg);

    std::string DescribeStagedBot(Player* bot);
    bool HandleBotsCastCommand(ChatHandler* handler, std::string_view botName, uint32 spellId, Optional<std::string_view> targetName, Optional<uint32> stageHpPct);

    bool HandleBotsTraitCheckCommand(ChatHandler* handler, std::string_view botName);
    bool HandleBotsStatsCommand(ChatHandler* handler, std::string_view botName);
    bool HandleBotsDmgModsCommand(ChatHandler* handler, std::string_view botName, uint32 spellId);
    bool HandleBotsKnowsCommand(ChatHandler* handler, std::string_view botName, uint32 spellId);
    bool HandleBotsHurtCommand(ChatHandler* handler, std::string_view botName, float pctPerSec, uint32 seconds);
    bool HandleBotsKillCommand(ChatHandler* handler, Tail names);
    bool HandleBotsEnemyCastCommand(ChatHandler* handler, std::string_view botName, uint32 entry, uint32 spellId, Optional<float> yards);
    bool HandleBotsTimelineCommand(ChatHandler* handler, std::string_view playerName);
    bool HandleBotsEnemyHpCommand(ChatHandler* handler, std::string_view botName, uint32 entry, float pct);
    bool HandleBotsOpenCommand(ChatHandler* handler, std::string_view botName, uint32 entry);
    bool HandleBotsCombatCommand(ChatHandler* handler, std::string_view botName);

    // .bots set <bot> hp <pct> | power <powerType> <value> | unaura <spellId> | durability <lossPct> | money <copper>
    Player* FindStagedBot(ChatHandler* handler, std::string_view botName);
    bool HandleBotsPreyCommand(ChatHandler* handler, std::string_view botName, std::string_view action, Optional<uint32> questId);
    bool HandleBotsQuestAddCommand(ChatHandler* handler, std::string_view botName, uint32 questId);
    bool HandleBotsQuestCompleteCommand(ChatHandler* handler, std::string_view botName, uint32 questId);
    bool HandleBotsQuestRewardCommand(ChatHandler* handler, std::string_view botName, uint32 questId);
    bool HandleBotsQuestRemoveCommand(ChatHandler* handler, std::string_view botName, uint32 questId);
    bool HandleBotsQuestCommand(ChatHandler* handler, std::string_view botName, std::string_view verb, uint32 questId, Optional<uint32> count);
    bool HandleBotsGuideStageCommand(ChatHandler* handler, std::string_view botName, uint32 stepOrder, Tail key);
    bool HandleBotsGuideFloorCommand(ChatHandler* handler, std::string_view botName, uint32 stepOrder, Tail key);
    bool HandleBotsSetCommand(ChatHandler* handler, std::string_view botName, std::string_view what, uint32 a, Optional<uint32> b);
    bool HandleBotsTalentsCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& arg);
    bool HandleBotsSpecCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> const& specArg);
    bool HandleBotsGearAll(ChatHandler* handler);
    bool HandleBotsGearProvision(ChatHandler* handler, std::vector<Player*> const& bots,
        std::vector<std::string_view> const& args);
    bool HandleBotsGearCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> arg1,
        Optional<std::string_view> arg2, Optional<std::string_view> arg3, Optional<std::string_view> arg4);

    /// Read the limit argument of `.bots problems` ("20", "fixed 50", ...).
    Optional<uint32> ParseProblemLimit(std::string_view text);
    bool HandleBotsProblemsCommand(ChatHandler* handler, Optional<std::string_view> what,
        Optional<uint32> number, Optional<std::string_view> reason, Optional<std::string_view> decision);
    bool HandleBotsEncounterCommand(ChatHandler* handler, Optional<std::string_view> what);
    bool HandleBotsNavLinksCommand(ChatHandler* handler, Optional<std::string_view> what);
    bool HandleBotsStuckGroupCommand(ChatHandler* handler, Optional<std::string_view> what,
        Optional<uint32> number, Optional<std::string_view> classification, Optional<std::string_view> detail,
        Optional<std::string_view> decision);
    bool HandleBotsDummiesCommand(ChatHandler* handler, std::string_view botName, uint32 count, Optional<uint32> entry, Optional<float> radius,
        Optional<uint32> seconds, Optional<float> dmgPct, Optional<float> healthTimes);
    bool HandleBotsSummonCommand(ChatHandler* handler, std::string_view botName, uint32 creatureEntry, Optional<uint32> hpPct, Optional<float> dmgMult, Optional<std::string_view> mode);
    bool HandleBotsTeleportCommand(ChatHandler* handler, std::string_view name, Tail destination);
    bool HandleBotsRestCommand(ChatHandler* handler, std::string_view botName, Optional<uint32> seconds);
    bool HandleBotsGiveCommand(ChatHandler* handler, std::string_view botName, uint32 itemId, Optional<uint32> count, Optional<uint8> context,
        Optional<std::string_view> bonusLists, Optional<uint8> equipSlot);
    bool HandleBotsAuraCommand(ChatHandler* handler, std::string_view botName, uint32 spellId, Optional<std::string_view> action,
        Optional<uint32> casterEntry);
    bool HandleBotsRouterParityCommand(ChatHandler* handler);
    bool HandleBotsRouterPlanCommand(ChatHandler* handler, std::string_view botName, uint32 map, float x, float y, float z,
        Optional<uint32> fromMap, Optional<float> fromX, Optional<float> fromY, Optional<float> fromZ);
    bool HandleBotsEventLogLabelCommand(ChatHandler* handler, Tail rest);
    bool HandleBotsPerfCommand(ChatHandler* handler);
    bool HandleBotsUnderworldCommand(ChatHandler* handler, Optional<std::string_view> scope);
    bool HandleBotsWalkCheckCommand(ChatHandler* handler, std::string_view botName, float x1, float y1, float z1,
        float x2, float y2, float z2, Optional<std::string_view> kind);
    bool HandleBotsLiquidScanCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z, float radius, float step);
    bool HandleBotsNavPathCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z,
        Optional<uint32> nodes, Optional<uint32> polys, Optional<uint32> corners);
    bool HandleBotsUnitPosCommand(ChatHandler* handler, std::string_view botName, Tail spawnIds);
    bool HandleBotsWidePathCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z);
    bool HandleBotsIslandReloadCommand(ChatHandler* handler, Optional<std::string_view> mode);
    bool HandleBotsWalkProbeCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z);
    bool HandleBotsFlyPlanCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z,
        Optional<float> fromX, Optional<float> fromY, Optional<float> fromZ);
    bool HandleBotsWalkStatsCommand(ChatHandler* handler, Optional<std::string_view> reset);
    bool HandleBotsMoveToCommand(ChatHandler* handler, std::string_view botName, float x, float y, float z,
        Optional<uint32> timeoutSec, Optional<std::string_view> mode);
    bool HandleBotsDifficultyCommand(ChatHandler* handler, std::string_view botName, uint32 difficultyId);
    bool HandleBotsUnbindCommand(ChatHandler* handler, std::string_view botName, Optional<uint32> mapId);
    bool HandleBotsMarkCommand(ChatHandler* handler, std::string_view botName, std::string_view iconArg, std::string_view targetArg);
    bool HandleBotsViewCommand(ChatHandler* handler, std::string_view botName);
    bool HandleBotsPlaceCommand(ChatHandler* handler, std::string_view botName, uint32 mapId, float x, float y, float z);
    bool HandleBotsFloorsCommand(ChatHandler* handler, uint32 mapId, float x, float y, Optional<std::string_view> where);
    bool HandleBotsEyesCommand(ChatHandler* handler, uint32 mapId, float ax, float ay, float az, float bx, float by, float bz, Optional<std::string_view> where);
    bool HandleBotsWmoScanCommand(ChatHandler* handler, uint32 mapId, float x0, float y0, float x1, float y1, float step, Optional<std::string_view> where);
    bool HandleBotsPositionCommand(ChatHandler* handler, std::string_view botName);
    bool HandleBotsChromieTimeCommand(ChatHandler* handler, std::string_view botName, Optional<std::string_view> timeline);
    bool HandleBotsScalingCommand(ChatHandler* handler, std::string_view viewerName, std::string_view otherName, uint32 entry);
    bool HandleBotsLootScaleCommand(ChatHandler* handler, std::string_view viewerName, std::string_view otherName, uint32 itemId, Optional<uint8> contextArg);
    bool HandleBotsAtBossCommand(ChatHandler* handler, std::string_view name, Optional<uint32> first, Optional<uint32> second, Optional<uint32> third);
    bool HandleBotsAfterBossCommand(ChatHandler* handler, std::string_view name, uint32 encounter);
    bool HandleBotsDungeonCommand(ChatHandler* handler, Optional<std::string_view> what, Optional<std::string_view> name,
        Optional<std::string_view> value);
    bool HandleBotsSaveCommand(ChatHandler* handler, Optional<std::string_view> botName);
    bool HandleBotsModeCommand(ChatHandler* handler, std::string_view target, Optional<std::string_view> mode);
    bool HandleBotsLfgJoinCommand(ChatHandler* handler, std::string_view name, uint32 dungeonId, Optional<std::string_view> roleArg);
    bool HandleBotsLfgLeaveCommand(ChatHandler* handler, std::string_view name);
    bool HandleBotsSelfCommand(ChatHandler* handler, std::string_view mode, Optional<std::string> name);
    bool HandleBotsResumeCommand(ChatHandler* handler, std::string_view target);
}

#endif // TRINITYCORE_BOT_COMMAND_HANDLERS_H
