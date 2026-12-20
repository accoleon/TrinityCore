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

#include "BotPullApproachOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotPullApproach.h"
#include "Creature.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace
{
    using Run = BotInstanceController::Run;

    /// The walk's margin past a creature's aggro radius: the party trails the puller and spreads behind it.
    constexpr float APPROACH_MARGIN_YD = 7.0f;
    /// Creatures this far above or below both ends of the walk are on another floor.
    constexpr float APPROACH_HEIGHT_YD = 10.0f;
    /// The search past the walk's length round the puller.
    constexpr float APPROACH_SEARCH_SLACK_YD = 40.0f;
    /// A waypoint is reached within this.
    constexpr float APPROACH_ARRIVE_YD = 3.0f;
    /// The way round is given up after this (the puller then opens on the pack as before).
    constexpr uint32 APPROACH_MAX_MS = 45000;
    /// A leg's navmesh walk longer than this many times its straight line (plus a margin) is no way round.
    constexpr float APPROACH_LEG_STRETCH = 1.6f;
    constexpr float APPROACH_LEG_MARGIN_YD = 8.0f;
    /// The boon guard's margin past a creature's aggro radius (at least the walk clear's range).
    constexpr float GUARD_MARGIN_YD = 5.0f;

    bool OnFloor(float z, float a, float b)
    {
        return std::fabs(z - a) <= APPROACH_HEIGHT_YD || std::fabs(z - b) <= APPROACH_HEIGHT_YD;
    }

    /// The creatures \a tank's approach to \a head must not wake: alive, aggressive, not fighting, not in the committed
    /// pack, on the walk's floor within its reach, and either off the route or a route spawn of another pull.
    std::vector<BotPullApproach::Threat> Threats(Player* tank, std::vector<ObjectGuid> const& pack, Creature* head,
        std::vector<Creature*>& creatures)
    {
        std::vector<BotPullApproach::Threat> threats;
        float const reach = tank->GetExactDist2d(head) + APPROACH_SEARCH_SLACK_YD;
        for (auto const& [spawnId, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
        {
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature == head || creature->IsInCombat()
                || !creature->HasReactState(REACT_AGGRESSIVE) || tank->GetExactDist2d(creature) > reach
                || !OnFloor(creature->GetPositionZ(), tank->GetPositionZ(), head->GetPositionZ())
                || std::find(pack.begin(), pack.end(), creature->GetGUID()) != pack.end()
                || !IsFightableHostile(tank, creature))
                continue;
            float const radius = AggroRadius(creature, tank) + APPROACH_MARGIN_YD;
            threats.push_back({ creature->GetPositionX(), creature->GetPositionY(), radius, spawnId });
            creatures.push_back(creature);
        }
        return threats;
    }

    /// Whether the navmesh walk of \a tank from \a from to \a to stays out of every threat's disk and within its stretch;
    /// \a z receives the walk's end height.
    bool LegClear(Player* tank, G3D::Vector3 const& from, float toX, float toY, float toZ, std::vector<BotPullApproach::Threat> const& threats,
        float& z, char const*& why)
    {
        PathGenerator path(tank);
        bool const reachable = path.CalculatePath(from.x, from.y, from.z, toX, toY, toZ);
        PathType const type = path.GetPathType();
        if (!reachable || (type & (PATHFIND_NOPATH | PATHFIND_BLANK | PATHFIND_INCOMPLETE)))
        {
            why = "no_path";
            return false;
        }
        Movement::PointsArray const& points = path.GetPath();
        if (points.size() < 2)
        {
            z = toZ;
            return true;
        }
        float length = 0.0f;
        for (std::size_t i = 0; i + 1 < points.size(); ++i)
        {
            length += (points[i + 1] - points[i]).length();
            if (BotPullApproach::FirstOnSegment({ points[i].x, points[i].y }, { points[i + 1].x, points[i + 1].y }, threats) >= 0)
            {
                why = "path_enters";
                return false;
            }
        }
        if (length > std::hypot(toX - from.x, toY - from.y) * APPROACH_LEG_STRETCH + APPROACH_LEG_MARGIN_YD)
        {
            why = "path_long";
            return false;
        }
        z = points.back().z;
        return true;
    }
}

bool BotPullApproachOrders::Begin(Player* tank, Run& run, Creature* head, std::vector<ObjectGuid> const& pack)
{
    Clear(run);
    if (!tank || !head || tank->IsInCombat())
        return false;
    BotDungeonRoute::Route const* const route = sBotDungeonMgr->RunRoute(tank, run);
    if (!route)
        return false;

    std::vector<Creature*> creatures;
    std::vector<BotPullApproach::Threat> const threats = Threats(tank, pack, head, creatures);
    BotPullApproach::Point const from{ tank->GetPositionX(), tank->GetPositionY() };
    BotPullApproach::Point const to{ head->GetPositionX(), head->GetPositionY() };
    std::vector<BotPullApproach::Plan> const plans = BotPullApproach::Plans(from, to, threats);
    if (plans.empty() || (plans.front().Waypoints.empty() && !plans.front().Blocked))
        return false;

    int32 const first = BotPullApproach::FirstOnSegment(from, to, threats);
    Creature* const firstCreature = first >= 0 ? creatures[first] : nullptr;
    auto row = [&](char const* result)
    {
        BotEvent ev = RunRow("pull", "approach", tank, run.Group, run.InstanceId);
        ev.Str("result", result).UInt("pull_n", run.Pulls + 1).UInt("head_entry", head->GetEntry()).Str("head", head->GetName())
            .UInt("head_spawn", head->GetSpawnId()).Real("head_yd", tank->GetExactDist2d(head)).UInt("threats", threats.size());
        if (firstCreature)
            ev.UInt("on_way_entry", firstCreature->GetEntry()).Str("on_way", firstCreature->GetName())
                .UInt("on_way_spawn", firstCreature->GetSpawnId()).Bool("on_way_route", route->Holds(firstCreature->GetSpawnId()))
                .Real("on_way_radius", threats[first].Radius)
                .Real("on_way_line_yd", [&]
                {
                    float const dx = to.first - from.first, dy = to.second - from.second;
                    float const len = std::hypot(dx, dy);
                    return len > 0.0f ? std::fabs((threats[first].X - from.first) * dy - (threats[first].Y - from.second) * dx) / len : 0.0f;
                }());
        return ev;
    };

    std::string tried;
    for (BotPullApproach::Plan const& plan : plans)
    {
        if (plan.Blocked)
        {
            tried += Trinity::StringFormat("{}side {} blocked by {}", tried.empty() ? "" : "; ", plan.Side,
                plan.Blocker >= 0 ? creatures[plan.Blocker]->GetName() : std::string("-"));
            continue;
        }
        // Every leg's navmesh walk stays out of the disks: the waypoints' heights come from it.
        std::vector<Run::PullState::ApproachPoint> points;
        G3D::Vector3 cur(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
        char const* why = "";
        bool ok = true;
        for (BotPullApproach::Point const& w : plan.Waypoints)
        {
            float z = tank->GetMap()->GetHeight(tank->GetPhaseShift(), w.first, w.second, cur.z + 5.0f, true, 20.0f);
            if (!std::isfinite(z) || z <= INVALID_HEIGHT)
            {
                why = "no_floor";
                ok = false;
                break;
            }
            float endZ = z;
            if (!LegClear(tank, cur, w.first, w.second, z, threats, endZ, why))
            {
                ok = false;
                break;
            }
            points.push_back({ w.first, w.second, endZ });
            cur = G3D::Vector3(w.first, w.second, endZ);
        }
        float endZ = head->GetPositionZ();
        if (ok && !LegClear(tank, cur, head->GetPositionX(), head->GetPositionY(), head->GetPositionZ(), threats, endZ, why))
            ok = false;
        if (!ok)
        {
            tried += Trinity::StringFormat("{}side {} {}", tried.empty() ? "" : "; ", plan.Side, why);
            continue;
        }

        run.Pull.Approach = std::move(points);
        run.Pull.ApproachIdx = 0;
        run.Pull.ApproachSinceMs = getMSTime() ? getMSTime() : 1;
        run.Pull.ApproachMovedIdx = UINT32_MAX;
        run.Pull.ApproachHead = head->GetGUID();
        run.Pull.ApproachChain = true;
        std::string waypoints;
        for (Run::PullState::ApproachPoint const& p : run.Pull.Approach)
            waypoints += Trinity::StringFormat("{}({:.1f},{:.1f},{:.1f})", waypoints.empty() ? "" : " ", p.X, p.Y, p.Z);
        row("detour").Int("side", plan.Side).UInt("waypoints_n", run.Pull.Approach.size()).Str("waypoints", waypoints)
            .Real("length_yd", plan.Length).Real("direct_yd", std::hypot(to.first - from.first, to.second - from.second))
            .Str("tried", tried).Emit();
        return true;
    }

    row("blocked").Str("tried", tried).Emit();
    return false;
}

bool BotPullApproachOrders::Step(Player* tank, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Pull.Approach.empty())
        return false;
    Creature* const head = ObjectAccessor::GetCreature(*tank, run.Pull.ApproachHead);
    // The caller's tick time can be older than the plan's own clock (the commit plans and steps in one tick).
    if (int32(now - run.Pull.ApproachSinceMs) < 0)
        now = run.Pull.ApproachSinceMs;
    char const* end = nullptr;
    if (!head || !head->IsAlive())
        end = "head_gone";
    else if (tank->IsInCombat() || head->IsInCombat())
        end = "combat";
    else if (getMSTimeDiff(run.Pull.ApproachSinceMs, now) >= APPROACH_MAX_MS)
        end = "timeout";
    else
    {
        while (run.Pull.ApproachIdx < run.Pull.Approach.size())
        {
            Run::PullState::ApproachPoint const& p = run.Pull.Approach[run.Pull.ApproachIdx];
            if (tank->GetExactDist2d(p.X, p.Y) > APPROACH_ARRIVE_YD)
                break;
            ++run.Pull.ApproachIdx;
        }
        if (run.Pull.ApproachIdx >= run.Pull.Approach.size())
            end = "arrived";
    }
    if (end)
    {
        RunRow("pull", "approach", tank, run.Group, run.InstanceId).Str("result", "ended").Str("why", end).UInt("pull_n", run.Pulls)
            .UInt("reached", run.Pull.ApproachIdx).UInt("waypoints_n", run.Pull.Approach.size())
            .Real("seconds", getMSTimeDiff(run.Pull.ApproachSinceMs, now) / 1000.0).Emit();
        bool const chain = run.Pull.ApproachChain && head && head->IsAlive() && !tank->IsInCombat();
        Clear(run);
        // The chained pull the commit held back is gathered from here.
        if (chain)
        {
            std::size_t const before = run.Pack.size();
            if (sBotDungeonMgr->ChainBegin(tank, run, run.Pack, now))
                for (std::size_t i = before; i < run.Pack.size(); ++i)
                {
                    run.PackAlive[run.Pack[i]] = true;
                    Creature const* const added = ObjectAccessor::GetCreature(*tank, run.Pack[i]);
                    run.Pull.PackHealth[run.Pack[i]] = added && added->IsAlive() ? added->GetHealth() : 0;
                }
        }
        return false;
    }

    if (movementOverridden)
        return true;
    Run::PullState::ApproachPoint const& p = run.Pull.Approach[run.Pull.ApproachIdx];
    MotionMaster* const motion = tank->GetMotionMaster();
    bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && tank->isMoving();
    if ((!pointing || run.Pull.ApproachMovedIdx != run.Pull.ApproachIdx) && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_approach"))
    {
        if (tank->GetVictim())
            tank->AttackStop();
        motion->MovePoint(0, p.X, p.Y, p.Z);
        run.Pull.ApproachMovedIdx = run.Pull.ApproachIdx;
    }
    return true;
}

void BotPullApproachOrders::Clear(Run& run)
{
    run.Pull.Approach.clear();
    run.Pull.ApproachIdx = 0;
    run.Pull.ApproachSinceMs = 0;
    run.Pull.ApproachMovedIdx = UINT32_MAX;
    run.Pull.ApproachHead.Clear();
    run.Pull.ApproachChain = false;
}

Creature* BotPullApproachOrders::RouteGuard(Player* puller, Run& run, float x, float y, float z)
{
    if (!puller)
        return nullptr;
    BotDungeonRoute::Route const* const route = sBotDungeonMgr->RunRoute(puller, run);
    if (!route)
        return nullptr;
    BotPullApproach::Point const from{ puller->GetPositionX(), puller->GetPositionY() };
    BotPullApproach::Point const to{ x, y };
    Creature* best = nullptr;
    float bestYd = 0.0f;
    for (uint64 const spawn : route->Spawns)
    {
        auto const range = puller->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
        for (auto it = range.first; it != range.second; ++it)
        {
            Creature* const creature = it->second;
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat()
                || !OnFloor(creature->GetPositionZ(), puller->GetPositionZ(), z) || !IsFightableHostile(puller, creature))
                continue;
            // The walk to the boon clears what stands within `Bot.Dungeon.WalkClearRange` of it, past the aggro radius.
            BotPullApproach::Threat const threat{ creature->GetPositionX(), creature->GetPositionY(),
                std::max(AggroRadius(creature, puller) + GUARD_MARGIN_YD, sBotConfig->Dungeon.WalkClearRange), spawn };
            bool const atSpawn = std::hypot(x - threat.X, y - threat.Y) < threat.Radius;
            if (!atSpawn && BotPullApproach::FirstOnSegment(from, to, { threat }) < 0)
                continue;
            float const yd = puller->GetExactDist2d(creature);
            if (!best || yd < bestYd)
            {
                best = creature;
                bestYd = yd;
            }
        }
    }
    return best;
}
