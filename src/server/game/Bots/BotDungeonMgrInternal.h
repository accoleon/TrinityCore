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

// The constants, types and helpers more than one BotDungeonMgr*.cpp part uses: the types, templates and constants
// are defined here, the functions are declared here and defined in BotDungeonMgrInternal.cpp. Only
// BotDungeonMgr*.cpp include this header.

#ifndef TRINITYCORE_BOT_DUNGEON_MGR_INTERNAL_H
#define TRINITYCORE_BOT_DUNGEON_MGR_INTERNAL_H

#include "BotDungeonMgr.h"
#include "BotEncounterBoss.h"
#include "BotPullApproach.h"
#include "BotPullChainRules.h"
#include "BotConfig.h"
#include "BotIds.h"
#include "BotPerf.h"
#include "BotInstanceController.h"
#include "BotPrePull.h"
#include "BotDungeonPackMath.h"
#include "BotPatrolRules.h"
#include "BotEventLog.h"
#include "BotWalkValidator.h"
#include "BotAI.h"
#include "Random.h"
#include "BotSteer.h"
#include "BotCombatMetrics.h"
#include "BotConsumables.h"
#include "BotEventLog.h"
#include "BotGroupEvent.h"
#include "AbstractFollower.h"
#include "AreaTriggerDataStore.h"
#include "AreaTriggerTemplate.h"
#include "SpellHistory.h"
#include "BotEncounter.h"
#include "BotGuideMgr.h"
#include "BotHazardMgr.h"
#include "BotGuideCondition.h"
#include "BotLfgMgr.h"
#include "BotQuestMgr.h"
#include "BotLootMgr.h"
#include "BotRotationMgr.h"
#include "BotTravelMgr.h"
#include "BotMgr.h"
#include "GameTime.h"
#include "DB2Structure.h"
#include "ObjectMgr.h"
#include "WorldStateMgr.h"
#include "CellImpl.h"
#include "ChatPackets.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "GameObject.h"
#include "DatabaseEnv.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "GroupMgr.h"
#include "InstanceScript.h"
#include "LFG.h"
#include "LFGMgr.h"
#include "Log.h"
#include "LootItemType.h"
#include <chrono>
#include "Map.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Pet.h"
#include "Player.h"
#include "QuestDef.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "ThreatManager.h"
#include "Timer.h"
#include "WaypointManager.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <limits>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace BotDungeonDetail
{
    /// The reach of the trash list written as a guide order's encounter goes in progress (`LogBossPullTrash`): the
    /// boss's floor and the way the party walked onto it.
    constexpr float BOT_DUNGEON_BOSS_PULL_TRASH_RANGE = 130.0f;
    constexpr float BOT_DUNGEON_BOSS_PULL_TRASH_HEIGHT = 12.0f;
    /// The tank's hold spot. The margin on an un-engaged hostile's aggro radius
    /// (`Creature::GetAttackDistance`) a hold spot, a chase or a step back has to stay out of; the height band of
    /// that test; how far back along its trail the tank looks for a spot; the trail's spacing and length; how
    /// long the tank waits on the spot for a pack member that holds range before it may chase one standing clear;
    /// how close to the spot a target counts as at it; and the refused-move row's throttle.
    constexpr float BOT_DUNGEON_CLEAR_SPOT_MARGIN = 5.0f;
    constexpr float BOT_DUNGEON_CLEAR_SPOT_HEIGHT = 6.0f;
    constexpr float BOT_DUNGEON_HOLD_SPOT_BACK_YD = 25.0f;
    /// The party's melee spread round a target the tank fights: the yards the chase test adds to every
    /// un-engaged hostile's aggro radius around the target's point.
    constexpr float BOT_DUNGEON_PARTY_SPREAD_YD = 8.0f;
    /// The gather's trail, by the names `BotPullApproachOrders` reads the pull chain lane's values with.
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_STEP_YD = BotPullChainRules::TRAIL_STEP_YD;
    constexpr float BOT_DUNGEON_CHAIN_TRAIL_BACK_YD = BotPullChainRules::TRAIL_BACK_YD;
    constexpr uint32 BOT_DUNGEON_CHAIN_WAIT_PICK_MS = BotPullChainRules::WAIT_PICK_MS;
    constexpr float BOT_DUNGEON_SIGHT_RING_STEP_YD = 3.0f;
    constexpr uint32 BOT_DUNGEON_SIGHT_BEARINGS = 16;
    constexpr uint32 BOT_DUNGEON_SIGHT_MAX_PATHS = 12;
    constexpr uint32 BOT_DUNGEON_SIGHT_MAX_STOPS = 24;
    /// A chained pull's gather (`bot_dungeon_pull_chain`, `BotPullApproachOrders`): its bound, the bound on one creature
    /// that does not join once the puller stands at it, and the tank's health below which it stops drawing more.
    constexpr uint32 BOT_DUNGEON_CHAIN_GATHER_MS = BotPullChainRules::GATHER_MS;
    constexpr uint32 BOT_DUNGEON_CHAIN_TARGET_MS = 10000;
    constexpr float BOT_DUNGEON_CHAIN_TANK_HP_PCT = BotPullApproach::STOP_PCT;
    /// An instance-entry questgiver farther than this from a member is out of its reach (the member skips the quest).
    constexpr float BOT_DUNGEON_ENTRY_QUEST_RADIUS = 60.0f;
    /// How often a *held* run re-states why it is held (waiting for the party,
    /// no pack in range). The transition is logged at once; this is the
    /// re-statement, so a long pause is never silent.
    constexpr uint32 BOT_DUNGEON_HOLD_RELOG_MS = 15000;
    bool IsUncompletableGuideStep(BotGuideStep const& step);


    /// The party role a member holds in the run, resolved the way the framework
    /// already resolves it everywhere else (the finder's own role or the
    /// specialization behind it): `BotLfgMgr::IsPartyTank` first, then
    /// `BotRotationMgr::IsPartyHealer`, then damage. Indexed 0/1/2 so a chat line
    /// can pick one speaker per role without a second classifier.
    enum GuideRole : uint8
    {
        GUIDE_ROLE_TANK = 0,
        GUIDE_ROLE_HEALER = 1,
        GUIDE_ROLE_DAMAGE = 2,
        GUIDE_ROLE_COUNT = 3
    };
    uint8 GuideRoleIndex(Player* member);

    char const* GuideRoleName(uint8 role);


    /// The run's search point and its march anchor both have to know a real player: a human in the party stays
    /// the centre (the party never pulls away from her).
    using BotIds::IsRealPlayer;
    bool IsFightableHostile(Player* bot, Creature* creature);
    /// `IsFightableHostile`, or an encounter's boss no player can attack yet that the instance lets go within \a withinMs
    /// (`InstanceBotInfo::GetBossAttackableInMs`).
    bool WaitsHostile(Player* bot, Creature* creature, uint32 withinMs);

    float AggroRadius(Creature const* creature, Unit const* unit);

    float AggroReachExcess(Creature const* creature, Unit const* unit);

    BotEvent RunRow(char const* feature, char const* type, Player const* bot, ObjectGuid const& group, uint32 instanceId,
        char const* by = "   ");

    BotEvent RunBlockRow(char const* type, Player const* bot, uint32 dungeonId, ObjectGuid const& group, uint32 instanceId,
        char const* by = "         ");

    BotEvent DungeonGuideRow(char const* type, Player const* bot, std::string const& guide, BotGuideStep const& step,
        ObjectGuid const& group, uint32 instanceId);

    uint32 PatrolPathOf(Creature* creature);
    uint32 WalkPathOf(Creature* creature);



    /// How far a patrol's path (or a wanderer's wander area) comes to a point. `Distance` is the nearest
    /// 2D distance of the path's segments (nodes included) at the point's height, or of the wander area's home;
    /// `Reach` the aggro radius plus the extra plus `BOT_DUNGEON_CLEAR_SPOT_MARGIN` (a wanderer: plus its wander
    /// distance, or with \a nearMove the larger of the two); `Reaches` is Distance <= Reach with a line of sight from
    /// the path's nearest point.
    struct RoamThreat
    {
        float Distance = std::numeric_limits<float>::max();
        float Reach = 0.0f;
        uint32 PathId = 0;
        float Wander = 0.0f;
        bool Reaches = false;
    };
    bool RoamThreatOf(Player* bot, Creature* creature, float x, float y, float z, float extraYd, RoamThreat& out,
        bool nearMove = false);


    /// How far out a patrol or wanderer is looked for (a path's nodes are far from where it stands now).
    constexpr float BOT_DUNGEON_ROAM_SEARCH_YARDS = 120.0f;

    using BotDungeonPackMath::RoamSpot;

    /// Where a waypoint patrol is going. `Away`: out of reach of every spot now and its next node farther
    /// than where it stands; `ReturnMs`: the estimated walk (path length along its direction, node delays included,
    /// at its walk speed) until a point of its path is in reach again (`std::numeric_limits<uint32>::max()` when two
    /// laps never reach); `NowMargin`: its own margin now.
    struct PatrolCourse
    {
        bool Away = false;
        uint32 ReturnMs = 0;
        float NowMargin = 0.0f;
        uint32 Node = 0;
    };
    /// The places \a creature walks through on waypoint path \a pathId in the next \a seconds, from where it stands now
    /// (its leader's walk in a formation, node delays included). Empty without a path.
    std::vector<BotPatrolRules::TrackPoint> PatrolTrackOf(Creature* creature, uint32 pathId, float seconds);
    bool PatrolCourseOf(Creature* creature, uint32 pathId, float aggro, std::vector<RoamSpot> const& spots, PatrolCourse& out);

    bool DungeonMoveNeedsIssue(Player* bot);

    char const* MemberRole(Player* bot);

}

using namespace BotDungeonDetail;

#endif
