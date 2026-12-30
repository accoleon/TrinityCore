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

#include "BotDungeonMgrInternal.h"
#include "BotAI.h"
#include "BotEncounterBoss.h"
#include "BotGroupEvent.h"
#include "BotGuideMgr.h"
#include "BotLfgMgr.h"
#include "BotRotationMgr.h"
#include "BotStageMgr.h"
#include "BotTurnMemo.h"
#include "BotWayRules.h"
#include "InstanceBotInfo.h"
#include "MoveSpline.h"
#include "ScriptedCreature.h"
#include <array>
#include <atomic>
#include <typeinfo>

namespace
{

    /// The guide vocabulary's own name for a row's action, for the log lines that
    /// name a skipped row.
    char const* GuideActionName(BotGuideAction action)
    {
        switch (action)
        {
            case BotGuideAction::Talk:      return "talk";
            case BotGuideAction::Accept:    return "accept";
            case BotGuideAction::TurnIn:    return "turnin";
            case BotGuideAction::Kill:      return "kill";
            case BotGuideAction::Click:     return "click";
            case BotGuideAction::Use:       return "use";
            case BotGuideAction::Home:      return "home";
            case BotGuideAction::Buy:       return "buy";
            case BotGuideAction::Goto:      return "goto";
            case BotGuideAction::Objective: return "objective";
            default:                        return "step";
        }
    }

    /// The margin of (\a px, \a py, \a pz) to the nearest spot: 2D distance minus the creature's reach there
    /// (aggro radius + `BOT_DUNGEON_CLEAR_SPOT_MARGIN` + the spot's extra); a point off the spot's floor never reaches.
    float RoamSpotMargin(std::vector<RoamSpot> const& spots, float aggro, float px, float py, float pz)
    {
        return BotDungeonPackMath::RoamSpotMargin(spots, aggro, BOT_DUNGEON_CLEAR_SPOT_MARGIN, BOT_DUNGEON_CLEAR_SPOT_HEIGHT,
            px, py, pz);
    }
}

namespace BotDungeonDetail
{

    /// Whether a guide row is one the run can *never* satisfy, and therefore
    /// skips as done instead of waiting on it:
    ///
    ///   * the guide's own quest interactions - the run does not accept, turn in
    ///     or talk through the guide's quests;
    ///   * a `click` row whose object the compiler could not resolve. Zygor's
    ///     informative steps are written for a human reading the viewer
    ///     (`Click here to skip Bael'Gar |confirm`), so they name nothing the run
    ///     can click; walking to the point and holding there for the arrival
    ///     window would spend a step on a button the party cannot press. The row
    ///     is logged and the cursor moves on; its text is still announced, so a
    ///     human in the party reads what the guide said.
    bool IsUncompletableGuideStep(BotGuideStep const& step)
    {
        if (step.Action == BotGuideAction::Talk || step.Action == BotGuideAction::Accept
            || step.Action == BotGuideAction::TurnIn)
            return true;

        return step.Action == BotGuideAction::Click && !step.GameObjectId;
    }

    uint8 GuideRoleIndex(Player* member)
    {
        if (sBotLfgMgr->IsPartyTank(member))
            return GUIDE_ROLE_TANK;
        if (sBotRotationMgr->IsPartyHealer(member))
            return GUIDE_ROLE_HEALER;
        return GUIDE_ROLE_DAMAGE;
    }

    /// The lower-case role name a member's own log line carries ("tank").
    char const* GuideRoleName(uint8 role)
    {
        switch (role)
        {
            case GUIDE_ROLE_TANK:   return "tank";
            case GUIDE_ROLE_HEALER: return "healer";
            default:                return "damage";
        }
    }

    bool GroupHasRealPlayer(Group* group)
    {
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); IsRealPlayer(member) && !sBotStageMgr->IsCameraHandover(member->GetGUID()))
                return true;

        return false;
    }

    /// The creature is a shape the party can actually fight: alive, and not a
    /// critter, a totem or a non-combat pet (never a real fight's participant -
    /// the same exclusion `BotQuestMgr::CountNearbyHostiles` makes).
    bool IsFightableHostile(Player* bot, Creature* creature)
    {
        if (!creature || !creature->IsAlive() || !BotTurnMemo::MayAttack(bot, creature))
            return false;

        if (CreatureTemplate const* const info = creature->GetCreatureTemplate())
            if (info->type == CREATURE_TYPE_CRITTER || info->type == CREATURE_TYPE_TOTEM
                || info->type == CREATURE_TYPE_NON_COMBAT_PET)
                return false;

        return true;
    }

    bool WaitsHostile(Player* bot, Creature* creature, uint32 withinMs)
    {
        if (IsFightableHostile(bot, creature))
            return true;
        if (!creature || !creature->IsAlive() || !creature->IsImmuneToPC() || !creature->IsHostileTo(bot))
            return false;
        uint32 const inMs = InstanceBotInfo::Of(creature->GetInstanceScript()).GetBossAttackableInMs(creature);
        return inMs && BotWayRules::WakesSoon(IsEncounterBoss(creature), true, inMs, withinMs);
    }

    /// The 2D radius inside which \a creature aggroes on \a unit: the core's test (`Creature::CanStartAttack`,
    /// `IsWithinDistInMap`) adds both combat reaches to `Creature::GetAttackDistance`, and for a creature with a large
    /// combat reach (a raid boss scaled up: The Twin Fangs' 17.5 x 1.6) the reaches are most of the radius.
    float AggroRadius(Creature const* creature, Unit const* unit)
    {
        return creature->GetAttackDistance(unit) + creature->GetCombatReach() + unit->GetCombatReach();
    }

    /// The part of `AggroRadius` past a pair of default-sized units: the clear-spot test's margin
    /// (`BOT_DUNGEON_CLEAR_SPOT_MARGIN`) already covers a default pair's reaches, not a large creature's.
    float AggroReachExcess(Creature const* creature, Unit const* unit)
    {
        return std::max(0.0f, creature->GetCombatReach() + unit->GetCombatReach() - 2.0f * DEFAULT_PLAYER_COMBAT_REACH);
    }

    static std::atomic<uint32> g_instanceObjectChanges = 1;

    void NoteInstanceObjectsChanged()
    {
        g_instanceObjectChanges.fetch_add(1, std::memory_order_release);
    }

    /// The creatures the object data of \a script holds for its boss ids, as last read by this thread.
    static std::vector<ObjectGuid> const& BossObjectsOf(InstanceScript const* script)
    {
        struct Kept
        {
            InstanceScript const* Script = nullptr;
            uint32 InstanceId = 0;
            uint32 Changes = 0;
            std::vector<ObjectGuid> Guids;
        };
        thread_local std::array<Kept, 16> memo;
        uint32 const instanceId = script->instance->GetInstanceId();
        uint32 const changes = g_instanceObjectChanges.load(std::memory_order_acquire);
        Kept& kept = memo[instanceId % memo.size()];
        if (kept.Script != script || kept.InstanceId != instanceId || kept.Changes != changes)
        {
            kept.Script = script;
            kept.InstanceId = instanceId;
            kept.Changes = changes;
            kept.Guids.clear();
            for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
                if (ObjectGuid const guid = script->GetObjectGuid(id); !guid.IsEmpty())
                    kept.Guids.push_back(guid);
        }
        return kept.Guids;
    }

    /// The AI is a BossAI. One cast per AI class and thread: the class alone decides it.
    static bool IsBossAI(UnitAI const* ai)
    {
        if (!ai)
            return false;
        thread_local std::array<std::pair<std::type_info const*, bool>, 256> memo;
        std::type_info const* const type = &typeid(*ai);
        std::pair<std::type_info const*, bool>& kept = memo[(reinterpret_cast<std::uintptr_t>(type) >> 4) % memo.size()];
        if (kept.first != type)
            kept = { type, dynamic_cast<BossAI const*>(ai) != nullptr };
        return kept.second;
    }

    bool IsEncounterBoss(Creature const* creature)
    {
        if (!creature)
            return false;
        InstanceScript* const script = creature->GetInstanceScript();
        if (!script)
            return false;
        if (IsBossAI(creature->GetAI()) && script->GetBossDungeonEncounter(creature))
            return true;
        std::vector<ObjectGuid> const& bosses = BossObjectsOf(script);
        return std::find(bosses.begin(), bosses.end(), creature->GetGUID()) != bosses.end();
    }

    /// A Group row about `bot` with the run's join key (`group`, `instance_id`).
    BotEvent RunRow(char const* feature, char const* type, Player const* bot, ObjectGuid const& group, uint32 instanceId,
        char const* by)
    {
        BotEvent ev("Group", feature, type);
        ev.Bot(bot).By(by);
        GroupJoinKey(ev, group, instanceId);
        return ev;
    }

    /// A `Group.run.<type>` row with the instance block (`run.enter` / `run.end` / `run.leave`).
    BotEvent RunBlockRow(char const* type, Player const* bot, uint32 dungeonId, ObjectGuid const& group, uint32 instanceId,
        char const* by)
    {
        BotEvent ev("Group", "run", type);
        if (bot)
            ev.Bot(bot);
        ev.By(by);
        GroupInstanceBlock(ev, dungeonId, group, instanceId);
        return ev;
    }

    /// A `Guide.step.<type>` row about a compiled dungeon guide's step, with the run's join key. `step` is the
    /// guide's step order (a dungeon guide's cursor is its order, not a row index).
    BotEvent DungeonGuideRow(char const* type, Player const* bot, std::string const& guide, BotGuideStep const& step,
        ObjectGuid const& group, uint32 instanceId)
    {
        BotEvent ev("Guide", "step", type);
        ev.Bot(bot);
        ev.Str("guide", guide).UInt("step", step.Order).Str("action", GuideActionName(step.Action))
            .UInt("quest_id", step.QuestId).UInt("npc_id", step.NpcId).Str("npc_name", step.NpcName);
        GroupJoinKey(ev, group, instanceId);
        return ev;
    }

    /// The waypoint path a creature walks - its own (`WAYPOINT_MOTION_TYPE`), or its formation leader's - or 0.
    /// A creature in combat walks no path (its chase holds it).
    uint32 PatrolPathOf(Creature* creature)
    {
        return creature && !creature->IsInCombat() && !creature->IsEngaged() ? WalkPathOf(creature) : 0;
    }

    /// The path it walks out of combat, also while it fights.
    uint32 WalkPathOf(Creature* creature)
    {
        Creature const* walker = creature;
        if (CreatureGroup const* const formation = creature->GetFormation())
            if (Creature const* const leader = formation->GetLeader())
                if (leader != creature && leader->IsAlive() && leader->IsInWorld())
                    walker = leader;
        if (uint32 const current = walker->GetCurrentWaypointInfo().second)
            return current;
        if (walker->GetDefaultMovementType() == WAYPOINT_MOTION_TYPE)
            return walker->GetWaypointPathId();
        return 0;
    }

    /// False for a creature that walks no path and wanders nowhere (or is already fighting).
    bool RoamThreatOf(Player* bot, Creature* creature, float x, float y, float z, float extraYd, RoamThreat& out,
        bool nearMove)
    {
        out = RoamThreat();
        if (!creature || creature->IsInCombat() || creature->IsEngaged())
            return false;

        float const reach = creature->GetAttackDistance(bot) + AggroReachExcess(creature, bot) + BOT_DUNGEON_CLEAR_SPOT_MARGIN + extraYd;
        if (uint32 const pathId = PatrolPathOf(creature))
        {
            WaypointPath const* const path = sWaypointMgr->GetPath(pathId);
            if (!path || path->Nodes.empty())
                return false;

            out.PathId = pathId;
            out.Reach = reach;
            float bestPx = 0.0f;
            float bestPy = 0.0f;
            float bestPz = 0.0f;
            for (size_t i = 0; i < path->Nodes.size(); ++i)
            {
                WaypointNode const& a = path->Nodes[i];
                WaypointNode const& b = path->Nodes[i + 1 < path->Nodes.size() ? i + 1 : i];
                BotDungeonPackMath::SegmentPoint const point = BotDungeonPackMath::NearestOnSegment2D(a.X, a.Y, a.Z, b.X, b.Y, b.Z, x, y);
                float const px = point.X;
                float const py = point.Y;
                float const pz = point.Z;
                if (std::fabs(pz - z) > BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
                    continue;
                float const d = std::hypot(px - x, py - y);
                if (d < out.Distance)
                {
                    out.Distance = d;
                    bestPx = px;
                    bestPy = py;
                    bestPz = pz;
                }
            }
            if (out.Distance == std::numeric_limits<float>::max())
                return false;
            out.Reaches = out.Distance <= reach
                && bot->GetMap()->isInLineOfSight(bot->GetPhaseShift(), bestPx, bestPy, bestPz + 2.0f, x, y, z + 2.0f,
                    LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
            return true;
        }

        Creature const* walker = creature;
        if (CreatureGroup const* const formation = creature->GetFormation())
            if (Creature const* const leader = formation->GetLeader())
                if (leader != creature && leader->IsAlive() && leader->IsInWorld())
                    walker = leader;
        if (walker->GetDefaultMovementType() != RANDOM_MOTION_TYPE || walker->GetWanderDistance() <= 0.0f)
            return false;

        Position const& home = walker->GetHomePosition();
        if (std::fabs(home.GetPositionZ() - z) > BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
            return false;
        out.Wander = walker->GetWanderDistance();
        out.Reach = nearMove
            ? creature->GetAttackDistance(bot) + extraYd + std::max(BOT_DUNGEON_CLEAR_SPOT_MARGIN, out.Wander)
            : reach + out.Wander;
        out.Distance = std::hypot(home.GetPositionX() - x, home.GetPositionY() - y);
        out.Reaches = out.Distance <= out.Reach;
        return true;
    }

    /// Where a patrol stands on its course: the creature that leads its walk, the node it last arrived at, the next one and
    /// the direction, and its speed.
    struct CourseStart
    {
        Creature* Walker = nullptr;
        std::vector<WaypointNode> const* Nodes = nullptr;
        std::size_t At = 0;
        std::size_t Next = 0;
        int Direction = 1;
        bool BackAndForth = false;
        float Speed = 0.5f;
    };
    static bool CourseStartOf(Creature* creature, uint32 pathId, CourseStart& out)
    {
        WaypointPath const* const path = sWaypointMgr->GetPath(pathId);
        if (!creature || !path || path->Nodes.size() < 2)
            return false;

        out.Walker = creature;
        if (CreatureGroup const* const formation = creature->GetFormation())
            if (Creature* const leader = formation->GetLeader())
                if (leader != creature && leader->IsAlive() && leader->IsInWorld())
                    out.Walker = leader;

        out.Nodes = &path->Nodes;
        std::vector<WaypointNode> const& nodes = path->Nodes;
        size_t const count = nodes.size();
        float const px = out.Walker->GetPositionX();
        float const py = out.Walker->GetPositionY();

        // The node it last arrived at (the movement generator's own record), else the nearest.
        out.At = count;
        if (out.Walker->GetCurrentWaypointInfo().second == pathId)
            for (size_t i = 0; i < count; ++i)
                if (nodes[i].Id == out.Walker->GetCurrentWaypointInfo().first)
                    out.At = i;
        if (out.At == count)
            out.At = BotDungeonPackMath::NearestNode2D(nodes, px, py);

        out.BackAndForth = path->Flags.HasFlag(WaypointPathFlags::FollowPathBackwardsFromEndToStart);
        out.Direction = BotDungeonPackMath::CourseStartDirection(nodes, out.At, out.BackAndForth, px, py);
        // While it walks, its spline's end tells the direction: its position follows the spline in steps, so just past a node it still lies before it.
        if (out.BackAndForth && !out.Walker->movespline->Finalized())
        {
            G3D::Vector3 const& end = out.Walker->movespline->FinalDestination();
            if (std::size_t const to = BotDungeonPackMath::NearestNode2D(nodes, end.x, end.y); to != out.At)
                out.Direction = to > out.At ? 1 : -1;
        }
        out.Next = BotDungeonPackMath::CourseStep(out.At, out.Direction, count, out.BackAndForth);
        out.Speed = std::max(0.5f, path->Velocity ? *path->Velocity
            : out.Walker->GetSpeed(path->MoveType == WaypointMoveType::Run ? MOVE_RUN : MOVE_WALK));
        return true;
    }

    std::vector<BotPatrolRules::TrackPoint> PatrolTrackOf(Creature* creature, uint32 pathId, float seconds)
    {
        std::vector<BotPatrolRules::TrackPoint> track;
        CourseStart start;
        if (!CourseStartOf(creature, pathId, start))
            return track;
        track.push_back({ start.Walker->GetPositionX(), start.Walker->GetPositionY(), 0.0f, start.Walker->GetPositionZ() });
        while (track.back().Sec < seconds && track.size() < 256)
        {
            WaypointNode const& node = (*start.Nodes)[start.Next];
            BotPatrolRules::TrackPoint const last = track.back();
            track.push_back({ node.X, node.Y, last.Sec + std::max(0.1f, std::hypot(node.X - last.X, node.Y - last.Y) / start.Speed), node.Z });
            if (node.Delay)
                track.push_back({ node.X, node.Y, track.back().Sec + float(node.Delay->count()) / 1000.0f, node.Z });
            start.Next = BotDungeonPackMath::CourseStep(start.Next, start.Direction, start.Nodes->size(), start.BackAndForth);
        }
        return track;
    }

    bool PatrolCourseOf(Creature* creature, uint32 pathId, float aggro, std::vector<RoamSpot> const& spots, PatrolCourse& out)
    {
        out = PatrolCourse();
        CourseStart start;
        if (!CourseStartOf(creature, pathId, start))
            return false;
        std::vector<WaypointNode> const& nodes = *start.Nodes;
        float const px = start.Walker->GetPositionX();
        float const py = start.Walker->GetPositionY();
        float const pz = start.Walker->GetPositionZ();
        size_t const next = start.Next;
        out.Node = nodes[start.At].Id;
        out.NowMargin = RoamSpotMargin(spots, aggro, px, py, pz);
        float const nextMargin = RoamSpotMargin(spots, aggro, nodes[next].X, nodes[next].Y, nodes[next].Z);
        out.Away = out.NowMargin > 0.0f && nextMargin >= out.NowMargin;

        // Walk the course in short steps until a point of it is in reach.
        out.ReturnMs = BotDungeonPackMath::CourseReturnMs(nodes, next, start.Direction, start.BackAndForth, px, py, pz, start.Speed, spots, aggro,
            BOT_DUNGEON_CLEAR_SPOT_MARGIN, BOT_DUNGEON_CLEAR_SPOT_HEIGHT,
            [](WaypointNode const& node) -> uint32 { return node.Delay ? uint32(node.Delay->count()) : 0; });
        return true;
    }

// A walk's re-issue test: true when no point walk runs (another generator, or its spline ended). A cast or a NOT_MOVE
// state holds the point walk's own generator (PointMovementGenerator waits, INTERRUPTED, and resumes the walk on the
// first update after the hold), so a held walk is not issued again: each new MovePoint replaced it with the same leg.
bool DungeonMoveNeedsIssue(Player* bot)
{
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
        return true;
    if (!bot->movespline->Finalized())
        return false;
    return !(bot->HasUnitState(UNIT_STATE_NOT_MOVE) || bot->IsMovementPreventedByCasting());
}
    /// The member's role on the refusal rows: tank, healer, melee or ranged.
    char const* MemberRole(Player* bot)
    {
        if (sBotLfgMgr->IsPartyTank(bot))
            return "tank";
        switch (BotAI::ResolveCombatPosture(bot))
        {
            case BotAI::CombatPosture::Healer: return "healer";
            case BotAI::CombatPosture::Ranged: return "ranged";
            default: return BotAI::IsMeleeHealer(bot) ? "healer" : "melee";
        }
    }
}
