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
        float best = std::numeric_limits<float>::max();
        for (RoamSpot const& spot : spots)
        {
            if (std::fabs(pz - spot.Z) > BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
                continue;
            best = std::min(best, std::hypot(px - spot.X, py - spot.Y) - (aggro + BOT_DUNGEON_CLEAR_SPOT_MARGIN + spot.ExtraYd));
        }
        return best;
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

    /// The creature is a shape the party can actually fight: alive, and not a
    /// critter, a totem or a non-combat pet (never a real fight's participant -
    /// the same exclusion `BotQuestMgr::CountNearbyHostiles` makes).
    bool IsFightableHostile(Player* bot, Creature* creature)
    {
        if (!creature || !creature->IsAlive() || !bot->IsValidAttackTarget(creature))
            return false;

        if (CreatureTemplate const* const info = creature->GetCreatureTemplate())
            if (info->type == CREATURE_TYPE_CRITTER || info->type == CREATURE_TYPE_TOTEM
                || info->type == CREATURE_TYPE_NON_COMBAT_PET)
                return false;

        return true;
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

    /// \a creature is an encounter boss: the dungeon-boss flag, a boss AI the instance script maps to a dungeon
    /// encounter, or the creature the script's object data holds for one of its boss ids (Shadowfang Keep's Baron
    /// Silverlaine 3887 has neither the flag nor a script: `creatureData` maps it to BOSS_BARON_SILVERLAINE).
    bool IsEncounterBoss(Creature* creature)
    {
        if (!creature)
            return false;
        if (creature->IsDungeonBoss())
            return true;
        InstanceScript* const script = creature->GetInstanceScript();
        if (!script)
            return false;
        if (script->GetBossDungeonEncounter(creature))
            return true;
        for (uint32 id = 0; id < script->GetEncounterCount(); ++id)
            if (script->GetObjectGuid(id) == creature->GetGUID())
                return true;
        return false;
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
        if (!creature || creature->IsInCombat() || creature->IsEngaged())
            return 0;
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
                float const dx = b.X - a.X;
                float const dy = b.Y - a.Y;
                float const lenSq = dx * dx + dy * dy;
                float const t = lenSq > 0.0f ? std::clamp(((x - a.X) * dx + (y - a.Y) * dy) / lenSq, 0.0f, 1.0f) : 0.0f;
                float const px = a.X + t * dx;
                float const py = a.Y + t * dy;
                float const pz = a.Z + t * (b.Z - a.Z);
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

    bool PatrolCourseOf(Creature* creature, uint32 pathId, float aggro, std::vector<RoamSpot> const& spots, PatrolCourse& out)
    {
        out = PatrolCourse();
        WaypointPath const* const path = sWaypointMgr->GetPath(pathId);
        if (!creature || !path || path->Nodes.size() < 2)
            return false;

        Creature* walker = creature;
        if (CreatureGroup const* const formation = creature->GetFormation())
            if (Creature* const leader = formation->GetLeader())
                if (leader != creature && leader->IsAlive() && leader->IsInWorld())
                    walker = leader;

        std::vector<WaypointNode> const& nodes = path->Nodes;
        size_t const count = nodes.size();
        if (count < 2)
            return false;
        float const px = walker->GetPositionX();
        float const py = walker->GetPositionY();
        float const pz = walker->GetPositionZ();

        // The node it last arrived at (the movement generator's own record), else the nearest.
        size_t at = count;
        if (walker->GetCurrentWaypointInfo().second == pathId)
            for (size_t i = 0; i < count; ++i)
                if (nodes[i].Id == walker->GetCurrentWaypointInfo().first)
                    at = i;
        if (at == count)
        {
            float bestD = std::numeric_limits<float>::max();
            for (size_t i = 0; i < count; ++i)
            {
                float const d = std::hypot(nodes[i].X - px, nodes[i].Y - py);
                if (d < bestD)
                {
                    bestD = d;
                    at = i;
                }
            }
        }

        auto const segDist = [](WaypointNode const& a, WaypointNode const& b, float x, float y)
        {
            float const dx = b.X - a.X;
            float const dy = b.Y - a.Y;
            float const lenSq = dx * dx + dy * dy;
            float const t = lenSq > 0.0f ? std::clamp(((x - a.X) * dx + (y - a.Y) * dy) / lenSq, 0.0f, 1.0f) : 0.0f;
            return std::hypot(a.X + t * dx - x, a.Y + t * dy - y);
        };

        bool const backAndForth = path->Flags.HasFlag(WaypointPathFlags::FollowPathBackwardsFromEndToStart);
        int dir = 1;
        if (backAndForth)
        {
            if (at + 1 >= count)
                dir = -1;
            else if (at > 0 && segDist(nodes[at], nodes[at - 1], px, py) < segDist(nodes[at], nodes[at + 1], px, py))
                dir = -1;
        }
        auto const step = [&](size_t i, int& d) -> size_t
        {
            if (!backAndForth)
                return (i + 1) % count;
            if (d > 0 && i + 1 >= count)
                d = -1;
            else if (d < 0 && i == 0)
                d = 1;
            return d > 0 ? i + 1 : i - 1;
        };

        int d = dir;
        size_t next = step(at, d);
        out.Node = nodes[at].Id;
        out.NowMargin = RoamSpotMargin(spots, aggro, px, py, pz);
        float const nextMargin = RoamSpotMargin(spots, aggro, nodes[next].X, nodes[next].Y, nodes[next].Z);
        out.Away = out.NowMargin > 0.0f && nextMargin >= out.NowMargin;

        float speed = path->Velocity ? *path->Velocity
            : walker->GetSpeed(path->MoveType == WaypointMoveType::Run ? MOVE_RUN : MOVE_WALK);
        if (speed < 0.5f)
            speed = 0.5f;

        // Walk the course in short steps until a point of it is in reach.
        float walked = 0.0f;
        uint32 delayMs = 0;
        float fx = px;
        float fy = py;
        float fz = pz;
        size_t to = next;
        for (size_t guard = 0; guard < 2 * count + 2; ++guard)
        {
            WaypointNode const& b = nodes[to];
            float const len = std::hypot(b.X - fx, b.Y - fy);
            uint32 const steps = std::max<uint32>(1, uint32(len / 2.0f));
            for (uint32 k = 1; k <= steps; ++k)
            {
                float const t = float(k) / float(steps);
                if (RoamSpotMargin(spots, aggro, fx + t * (b.X - fx), fy + t * (b.Y - fy), fz + t * (b.Z - fz)) <= 0.0f)
                {
                    out.ReturnMs = uint32((walked + t * len) / speed * 1000.0f) + delayMs;
                    return true;
                }
            }
            walked += len;
            if (b.Delay)
                delayMs += uint32(b.Delay->count());
            fx = b.X;
            fy = b.Y;
            fz = b.Z;
            to = step(to, d);
        }
        out.ReturnMs = std::numeric_limits<uint32>::max();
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
