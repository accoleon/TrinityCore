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

// The constants, types and helpers more than one BotMgr*.cpp part uses: the types, templates and constants
// are defined here, the functions are declared here and defined in BotMgrInternal.cpp. Only
// BotMgr*.cpp include this header.

#ifndef TRINITYCORE_BOT_MGR_INTERNAL_H
#define TRINITYCORE_BOT_MGR_INTERNAL_H

#include "BotMgr.h"
#include "BotConfig.h"
#include "BotHazardMgr.h"
#include "BotSteer.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "BotGuideCondition.h"
#include "BotPerf.h"
#include "BotArchaeologyMgr.h"
#include "BotAI.h"
#include "BotCombatMetrics.h"
#include "BotEncounterReport.h"
#include "BotOutputModel.h"
#include "BotHealPredict.h"
#include "BotTimeline.h"
#include "GameTime.h"
#include "BotFightMgr.h"
#include "BotDungeonMgr.h"
#include "BotInstanceController.h"
#include "BotEncounter.h"
#include "BotGearMgr.h"
#include "BotGuideMgr.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "BotPoolMgr.h"
#include "BotQuestMgr.h"
#include "BotRotationMgr.h"
#include "BotTargetMgr.h"
#include "BotSpecMgr.h"
#include "BotStageMgr.h"
#include "BotTalentMgr.h"
#include "BotRouter.h"
#include "BotTravelMgr.h"
#include "BotVendorMgr.h"
#include "BotGroupStuckMgr.h"
#include "AccountMgr.h"
#include "AreaTriggerPackets.h"
#include "Bag.h"
#include "BattlenetAccountMgr.h"
#include "CharacterCache.h"
#include "CharacterPackets.h"
#include "ChatPackets.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "DisableMgr.h"
#include "RBAC.h"
#include "FlightPathMovementGenerator.h"
#include "GossipDef.h"
#include "Group.h"
#include "InstanceScript.h"
#include "Log.h"
#include "MapManager.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "MovementPackets.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PhasingHandler.h"
#include "ScenePackets.h"
#include "Opcodes.h"
#include "PartyPackets.h"
#include "QuestPackets.h"
#include "Player.h"
#include "StringConvert.h"
#include "StringFormat.h"
#include "Timer.h"
#include "SRP6.h"
#include "Util.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <iterator>
#include <string_view>
#include <limits>
#include <chrono>
#include <mutex>

namespace BotMgrDetail
{
}

using namespace BotMgrDetail;

#endif
