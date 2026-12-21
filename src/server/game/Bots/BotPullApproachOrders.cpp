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
#include "BotCarryOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotGatherCapacity.h"
#include "BotOrderEmit.h"
#include "BotPullApproach.h"
#include "BotTankFacing.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotTankOrders.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "SpellInfo.h"
#include "Timer.h"
#include "World.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using Run = BotInstanceController::Run;
    using WalkPlanState = Run::PullState::WalkPlanState;
    using WalkLeg = Run::PullState::WalkLeg;

    /// The walk's margin past a creature's aggro radius: the party trails the puller and spreads behind it, and a creature
    /// that draws on the puller pulls the pack on its tail across it.
    constexpr float WALK_MARGIN_YD = 7.0f;
    /// The margin of a gather leg walked while the creatures the puller drew fight it: the members wait on its trail behind
    /// it, nobody trails it, and the drawn creatures chase it at its heels. The reference Brewmaster's gather walk crosses the
    /// Spirit of Hunger patrol's course (its Ring of Peace lands on it) while the patrol walks the far end.
    constexpr float GATHER_FIGHT_MARGIN_YD = 2.0f;
    /// A `Party` stand's members walking up the tank's trail keep this far from the stand's own pack not yet drawn and from
    /// the creatures the tank draws: the healer's heals reach the tank at the stand from there (a healer that heals on its
    /// way stands to cast and reaches the stand seconds after the tank).
    constexpr float CHAIN_OWN_KEEP_YD = 28.0f;
    constexpr float CHAIN_DRAWN_KEEP_YD = 25.0f;
    /// After a carry gather the puller brings the pack to its boss when it stands farther than this from its front.
    constexpr float REGROUP_YD = 8.0f;
    /// Creatures this far above or below every point of the walk are on another floor.
    constexpr float WALK_HEIGHT_YD = 10.0f;
    /// The search past the walk's reach round its centre.
    constexpr float WALK_SEARCH_SLACK_YD = 40.0f;
    /// A waypoint is reached within this.
    constexpr float WALK_ARRIVE_YD = 3.0f;
    /// A leg's navmesh walk longer than this many times its straight line (plus a margin) is no way round.
    constexpr float LEG_STRETCH = 1.6f;
    constexpr float LEG_MARGIN_YD = 8.0f;
    /// A leg whose waypoints are not walked within this is given up; a leg with no way round is given up after this.
    constexpr uint32 LEG_WALK_MS = 30000;
    constexpr uint32 LEG_HOLD_MS = 10000;
    /// While the creatures the gather drew fight the puller, a leg with no way round, or a creature that does not join
    /// while the puller stands in its melee reach, is left after this: the drawn pack does not beat on a puller that
    /// stands still.
    constexpr uint32 LEG_FIGHTING_MS = 2500;
    /// The current leg's way is checked again this often while it is walked.
    constexpr uint32 LEG_CHECK_MS = 250;
    /// An asked plan the controller has not made within this is dropped (the puller opens as it would without one).
    constexpr uint32 ASK_MAX_MS = 5000;
    /// The boon guard's margin past a creature's aggro radius (at least the walk clear's range).
    constexpr float GUARD_MARGIN_YD = 5.0f;
    /// A closed record stays this long.
    constexpr uint32 KEEP_MS = 30000;
    /// A carry gather (`route ... into BOSS`): the chain id its rows carry (the boss entry with this bit) and how far in front
    /// of the boss's body the puller stops before it pulls the boss.
    constexpr uint32 CARRY_CHAIN_BIT = 0x80000000u;
    constexpr float CARRY_BOSS_FRONT_YD = 3.0f;

    /// The creatures a walk must not wake, read from the world: alive, aggressive, not fighting, not in the run's pack,
    /// within \a reach of (\a cx, \a cy) and between the floor heights \a zLo and \a zHi. A creature on the move is a
    /// threat where it stands and where its current move ends (a patrol's next node).
    struct WalkWorld
    {
        std::vector<BotPullApproach::Threat> Threats;
        std::vector<Creature*> Creatures;   // per threat
    };

    WalkWorld ReadThreats(Player* tank, Run const& run, float cx, float cy, float reach, float zLo, float zHi, float margin,
        std::vector<ObjectGuid> const* later = nullptr, Creature const* legTarget = nullptr)
    {
        WalkWorld world;
        for (auto const& [spawnId, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
        {
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat()
                || !creature->HasReactState(REACT_AGGRESSIVE) || creature->GetExactDist2d(cx, cy) > reach
                || creature->GetPositionZ() < zLo - WALK_HEIGHT_YD || creature->GetPositionZ() > zHi + WALK_HEIGHT_YD
                || !IsFightableHostile(tank, creature))
                continue;
            float const radius = AggroRadius(creature, tank) + margin;
            // The pull's own creatures are drawn on purpose, except a later leg's creature away from this leg's: the walk
            // goes round it so it is not woken before its turn (one standing beside this leg's creature comes with it).
            if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()
                && (!later || std::find(later->begin(), later->end(), creature->GetGUID()) == later->end()
                    || (legTarget && creature->GetExactDist2d(legTarget) <= radius)))
                continue;
            world.Threats.push_back({ creature->GetPositionX(), creature->GetPositionY(), radius, spawnId });
            world.Creatures.push_back(creature);
            if (creature->isMoving() && !creature->movespline->Finalized())
            {
                G3D::Vector3 const end = creature->movespline->FinalDestination();
                world.Threats.push_back({ end.x, end.y, radius, spawnId });
                world.Creatures.push_back(creature);
            }
        }
        return world;
    }

    /// The threats of a walk from \a from to every creature of \a legs from \a first on.
    WalkWorld WalkThreats(Player* tank, Run const& run, G3D::Vector3 const& from, std::vector<WalkLeg> const& legs, std::size_t first,
        float margin)
    {
        float minX = from.x, maxX = from.x, minY = from.y, maxY = from.y, zLo = from.z, zHi = from.z;
        for (std::size_t i = first; i < legs.size(); ++i)
            if (Creature const* const c = ObjectAccessor::GetCreature(*tank, legs[i].Target))
            {
                minX = std::min(minX, c->GetPositionX());
                maxX = std::max(maxX, c->GetPositionX());
                minY = std::min(minY, c->GetPositionY());
                maxY = std::max(maxY, c->GetPositionY());
                zLo = std::min(zLo, c->GetPositionZ());
                zHi = std::max(zHi, c->GetPositionZ());
            }
        float const cx = (minX + maxX) / 2.0f, cy = (minY + maxY) / 2.0f;
        float const reach = std::hypot(maxX - minX, maxY - minY) / 2.0f + WALK_SEARCH_SLACK_YD;
        // A gather's later legs (after `first`) are walked round on the way to the leg at `first`.
        std::vector<ObjectGuid> later;
        for (std::size_t i = first + 1; i < legs.size(); ++i)
        {
            later.push_back(legs[i].Target);
            later.insert(later.end(), legs[i].Members.begin(), legs[i].Members.end());
        }
        Creature const* const legTarget = first < legs.size() ? ObjectAccessor::GetCreature(*tank, legs[first].Target) : nullptr;
        return ReadThreats(tank, run, cx, cy, reach, zLo, zHi, margin, &later, legTarget);
    }

    /// The creatures the gather drew that have not reached the puller and stand ahead of it on its way to \a toX, \a toY
    /// (within `DRAWN_AHEAD_DEG` of the walk's heading, farther than `DRAWN_NEAR_YD`): the next leg goes round them, as the
    /// reference Brewmaster walks past route pull 10's pack on its south side while the pack closes on it, not through it.
    void AddDrawnAhead(Player* tank, Run const& run, float toX, float toY, WalkWorld& world)
    {
        constexpr float DRAWN_NEAR_YD = 10.0f;
        constexpr float DRAWN_RADIUS_YD = 6.0f;
        constexpr float DRAWN_AHEAD_DEG = 60.0f;
        Group* const group = tank->GetGroup();
        float const heading = std::atan2(toY - tank->GetPositionY(), toX - tank->GetPositionX());
        float const toYd = tank->GetExactDist2d(toX, toY);
        for (ObjectGuid const& guid : run.Pack)
        {
            Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
            if (!creature || !creature->IsAlive() || !BotDungeonMgr::FightsParty(creature, group))
                continue;
            float const yd = tank->GetExactDist2d(creature);
            if (yd <= DRAWN_NEAR_YD || yd >= toYd)
                continue;
            float off = std::fabs(std::remainder(tank->GetAbsoluteAngle(creature) - heading, 2.0f * float(M_PI)));
            if (off > DRAWN_AHEAD_DEG * float(M_PI) / 180.0f)
                continue;
            world.Threats.push_back({ creature->GetPositionX(), creature->GetPositionY(), DRAWN_RADIUS_YD + creature->GetCombatReach(),
                creature->GetSpawnId() });
            world.Creatures.push_back(creature);
        }
    }

    /// Whether the navmesh walk of \a tank from \a from to \a to stays out of every threat's disk and within its stretch;
    /// \a z receives the walk's end height.
    bool LegClear(Player* tank, G3D::Vector3 const& from, float toX, float toY, float toZ, std::vector<BotPullApproach::Threat> const& threats,
        float& z, char const*& why, int32* entered = nullptr)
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
            if (int32 const k = BotPullApproach::FirstOnSegment({ points[i].x, points[i].y }, { points[i + 1].x, points[i + 1].y }, threats); k >= 0)
            {
                why = "path_enters";
                if (entered)
                    *entered = k;
                return false;
            }
        }
        if (length > std::hypot(toX - from.x, toY - from.y) * LEG_STRETCH + LEG_MARGIN_YD)
        {
            why = "path_long";
            return false;
        }
        z = points.back().z;
        return true;
    }

    /// A leg's way from \a from to \a target round the threats of \a world.
    struct LegWay
    {
        bool Found = false;                             // a way (straight or round) exists
        std::vector<BotPullApproach::WalkPoint> Waypoints;
        int32 Side = 0;
        float Length = 0.0f;
        int32 OnWay = -1;                               // the first threat on the straight walk (index into the world)
        bool Roamer = false;                            // no way round, and a creature in the way walks (it may walk off)
        std::string Tried;                              // per side why it was refused
    };

    /// A creature not fighting that walks (it may walk off the way); a drawn creature chasing the puller is not waited for.
    bool Roams(Creature const* creature)
    {
        return !creature->IsInCombat() && (creature->isMoving() || creature->GetDefaultMovementType() != IDLE_MOTION_TYPE);
    }

    LegWay PlanLeg(Player* tank, G3D::Vector3 const& from, G3D::Vector3 const& to, WalkWorld const& world)
    {
        LegWay way;
        BotPullApproach::Point const a{ from.x, from.y };
        BotPullApproach::Point const b{ to.x, to.y };
        way.OnWay = BotPullApproach::FirstOnSegment(a, b, world.Threats);
        way.Roamer = way.OnWay >= 0 && Roams(world.Creatures[way.OnWay]);
        // The ways are planned on the straight line; a straight walk whose navmesh path bends into a disk plans again with
        // that disk widened to the line, so the way goes round it.
        std::vector<BotPullApproach::Threat> planned = world.Threats;
        std::vector<BotPullApproach::Plan> plans = BotPullApproach::Plans(a, b, planned);
        if (!plans.empty() && !plans.front().Blocked && plans.front().Waypoints.empty())
        {
            float endZ = to.z;
            char const* why = "";
            int32 entered = -1;
            if (LegClear(tank, from, to.x, to.y, to.z, world.Threats, endZ, why, &entered))
            {
                way.Found = true;
                way.Length = plans.front().Length;
                return way;
            }
            way.Tried = Trinity::StringFormat("straight {}", why);
            if (entered < 0)
                return way;
            way.OnWay = entered;
            way.Roamer = Roams(world.Creatures[entered]);
            BotPullApproach::Threat& widened = planned[entered];
            float const dx = b.first - a.first, dy = b.second - a.second;
            float const len = std::hypot(dx, dy);
            float const line = len > 0.0f ? std::fabs((widened.X - a.first) * dy - (widened.Y - a.second) * dx) / len : 0.0f;
            widened.Radius = std::max(widened.Radius, line + 2.0f);
            plans = BotPullApproach::Plans(a, b, planned);
        }
        for (BotPullApproach::Plan const& plan : plans)
        {
            if (plan.Blocked)
            {
                way.Roamer = way.Roamer || (plan.Blocker >= 0 && Roams(world.Creatures[plan.Blocker]));
                way.Tried += Trinity::StringFormat("{}side {} blocked by {}", way.Tried.empty() ? "" : "; ", plan.Side,
                    plan.Blocker >= 0 ? world.Creatures[plan.Blocker]->GetName() : std::string("-"));
                continue;
            }
            if (plan.Waypoints.empty())
                continue;
            // Every leg's navmesh walk stays out of the disks: the waypoints' heights come from it.
            std::vector<BotPullApproach::WalkPoint> points;
            G3D::Vector3 cur = from;
            char const* why = "";
            bool ok = true;
            for (BotPullApproach::Point const& w : plan.Waypoints)
            {
                float const z = tank->GetMap()->GetHeight(tank->GetPhaseShift(), w.first, w.second, cur.z + 5.0f, true, 20.0f);
                if (!std::isfinite(z) || z <= INVALID_HEIGHT)
                {
                    why = "no_floor";
                    ok = false;
                    break;
                }
                float endZ = z;
                if (!LegClear(tank, cur, w.first, w.second, z, world.Threats, endZ, why))
                {
                    ok = false;
                    break;
                }
                points.push_back({ w.first, w.second, endZ });
                cur = G3D::Vector3(w.first, w.second, endZ);
            }
            float endZ = to.z;
            if (ok && !LegClear(tank, cur, b.first, b.second, to.z, world.Threats, endZ, why))
                ok = false;
            if (!ok)
            {
                way.Tried += Trinity::StringFormat("{}side {} {}", way.Tried.empty() ? "" : "; ", plan.Side, why);
                continue;
            }
            way.Found = true;
            way.Waypoints = std::move(points);
            way.Side = plan.Side;
            way.Length = plan.Length;
            return way;
        }
        return way;
    }

    std::string WaypointText(std::vector<BotPullApproach::WalkPoint> const& points)
    {
        std::string out;
        for (BotPullApproach::WalkPoint const& p : points)
            out += Trinity::StringFormat("{}({:.1f},{:.1f},{:.1f})", out.empty() ? "" : " ", p.X, p.Y, p.Z);
        return out;
    }

    /// The `Group.pull.approach` row of a leg's way.
    void LegRow(Player* tank, Run const& run, uint32 legIdx, Creature const* target, G3D::Vector3 const& from, WalkWorld const& world,
        LegWay const& way, char const* result, char const* when)
    {
        BotEvent ev = RunRow("pull", "approach", tank, run.Group, run.InstanceId);
        ev.Str("result", result).Str("when", when).UInt("pull_n", run.Pulls).UInt("leg", legIdx).UInt("legs", run.Pull.WalkLegs.size())
            .UInt("head_entry", target->GetEntry()).Str("head", target->GetName()).UInt("head_spawn", target->GetSpawnId())
            .Real("from_x", from.x).Real("from_y", from.y).Real("head_yd", std::hypot(target->GetPositionX() - from.x, target->GetPositionY() - from.y))
            .UInt("threats", world.Threats.size());
        if (way.OnWay >= 0)
        {
            Creature const* const on = world.Creatures[way.OnWay];
            BotPullApproach::Threat const& t = world.Threats[way.OnWay];
            float const dx = target->GetPositionX() - from.x, dy = target->GetPositionY() - from.y;
            float const len = std::hypot(dx, dy);
            ev.UInt("on_way_entry", on->GetEntry()).Str("on_way", on->GetName()).UInt("on_way_spawn", on->GetSpawnId())
                .Real("on_way_radius", t.Radius).Real("on_way_x", t.X).Real("on_way_y", t.Y)
                .Real("on_way_line_yd", len > 0.0f ? std::fabs((t.X - from.x) * dy - (t.Y - from.y) * dx) / len : 0.0f);
        }
        if (way.Found)
            ev.Int("side", way.Side).UInt("waypoints_n", way.Waypoints.size()).Str("waypoints", WaypointText(way.Waypoints))
                .Real("length_yd", way.Length);
        ev.Str("tried", way.Tried).Emit();
    }


    Order* OpenOrder(BotOrder::Board& board, uint64 id)
    {
        if (!id)
            return nullptr;
        Order* const order = board.Find(id);
        return order && BotOrder::IsOpen(order->State) ? order : nullptr;
    }

    void CloseOrder(BotOrder::Board& board, Run& run, OrderState state, Reason why, uint32 now)
    {
        if (Order* const order = OpenOrder(board, run.Pull.WalkOrder))
            board.SetState(*order, state, why, now);
        run.Pull.WalkOrder = 0;
    }

    void ClearPlan(Run& run)
    {
        run.Pull.Walk = WalkPlanState::None;
        run.Pull.WalkAskedMs = 0;
        run.Pull.WalkHead.Clear();
        run.Pull.WalkChainAllowed = false;
        run.Pull.WalkGather = false;
        run.Pull.WalkRegroup = false;
        run.Pull.WalkCollapseMs = 0;
        run.Pull.WalkStopWhy.clear();
        run.Pull.WalkCarryBoss.Clear();
        run.Pull.WalkLegs.clear();
        run.Pull.WalkLegIdx = 0;
        run.Pull.WalkOrder = 0;
        run.Pull.WalkHoldSinceMs = 0;
        run.Pull.WalkCheckMs = 0;
        run.Pull.WalkSecureSinceMs = 0;
        run.Pull.WalkSecureSpentMs = 0;
        run.Pull.WalkSecureLeg = 0;
        run.Pull.WalkSecureLegSpentMs = 0;
    }

    /// A drawn creature this close to the puller walks with it to the next leg.
    constexpr float SECURE_YD = 10.0f;
    /// The puller holds a drawn creature when the creature attacks it and the puller's threat on it is this many times any
    /// other member's (a damage dealer's threat ceiling over several enemies is half the tank's, `Bot.Assist.ThreatCeilingAoe`).
    constexpr float SECURE_LEAD = 2.0f;
    /// The longest the puller works the drawn creatures before one leg, and over the whole gather.
    constexpr uint32 SECURE_LEG_MS = 4000;
    constexpr uint32 SECURE_TOTAL_MS = 12000;

    /// The drawn creature beside the puller that attacks another member and that it holds least (the smallest lead of the
    /// puller's threat over any other member's); nullptr when every one attacks the puller. \a unheld counts the others.
    Creature* LeastHeld(Player* tank, Run const& run, uint32& unheld, float& worstLead)
    {
        unheld = 0;
        worstLead = SECURE_LEAD;
        Group const* const group = tank->GetGroup();
        Creature* worst = nullptr;
        for (auto const& [guid, alive] : run.PackAlive)
        {
            if (!alive)
                continue;
            Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
            if (!creature || !creature->IsAlive() || !creature->IsInCombat() || !ThreatManager::CanHaveThreatList(creature)
                || tank->GetExactDist2d(creature) > SECURE_YD || !tank->IsValidAttackTarget(creature))
                continue;
            // A creature that attacks the puller follows it to the next pack: the puller does not stop for it.
            if (creature->GetVictim() == tank)
                continue;
            float const mine = creature->GetThreatManager().GetThreat(tank);
            float other = 0.0f;
            if (group)
                for (GroupReference const& reference : group->GetMembers())
                    if (Player const* const member = reference.GetSource(); member && member != tank)
                        other = std::max(other, creature->GetThreatManager().GetThreat(member));
            float const lead = creature->GetVictim() != tank ? 0.0f
                : other > 0.0f ? mine / other : (mine > 0.0f ? SECURE_LEAD : 0.0f);
            if (lead >= SECURE_LEAD)
                continue;
            ++unheld;
            if (!worst || lead < worstLead)
            {
                worst = creature;
                worstLead = lead;
            }
        }
        return worst;
    }

    /// During a chained gather the puller works the creatures it drags along until it holds each of them (they attack it
    /// and its threat leads every other member's), bounded per leg and per gather, before it walks to the next creature:
    /// the walk to a far creature otherwise leaves the drawn pack to the members' damage and heals. True while it works.
    bool SecureDrawn(Player* tank, Run& run, uint32 now, bool movementOverridden)
    {
        uint32 const leg = run.Pull.WalkLegIdx + (run.Pull.WalkRegroup ? 2u : 1u);
        if (run.Pull.WalkSecureLeg != leg)
        {
            run.Pull.WalkSecureLeg = leg;
            run.Pull.WalkSecureLegSpentMs = 0;
        }
        uint32 unheld = 0;
        float lead = 0.0f;
        Creature* const worst = LeastHeld(tank, run, unheld, lead);
        uint32 const elapsed = run.Pull.WalkSecureSinceMs ? getMSTimeDiff(run.Pull.WalkSecureSinceMs, now) : 0;
        auto const end = [&](char const* why)
        {
            if (run.Pull.WalkSecureSinceMs)
            {
                run.Pull.WalkSecureSpentMs += elapsed;
                run.Pull.WalkSecureLegSpentMs += elapsed;
                run.Pull.WalkSecureSinceMs = 0;
                RunRow("pull", "secure", tank, run.Group, run.InstanceId).Str("result", why).UInt("pull_n", run.Pulls)
                    .UInt("leg", run.Pull.WalkLegIdx).Bool("regroup", run.Pull.WalkRegroup).UInt("unheld", unheld)
                    .Real("seconds", elapsed / 1000.0).Real("gather_seconds", run.Pull.WalkSecureSpentMs / 1000.0)
                    .Real("tank_hp_pct", tank->GetHealthPct()).Emit();
            }
            return false;
        };
        if (!worst)
            return end("held");
        if (run.Pull.WalkSecureLegSpentMs + elapsed >= SECURE_LEG_MS || run.Pull.WalkSecureSpentMs + elapsed >= SECURE_TOTAL_MS)
            return end("bound");
        if (!run.Pull.WalkSecureSinceMs)
        {
            run.Pull.WalkSecureSinceMs = now ? now : 1;
            RunRow("pull", "secure", tank, run.Group, run.InstanceId).Str("result", "begin").UInt("pull_n", run.Pulls)
                .UInt("leg", run.Pull.WalkLegIdx).Bool("regroup", run.Pull.WalkRegroup).UInt("unheld", unheld)
                .UInt("entry", worst->GetEntry()).Str("name", worst->GetName()).Real("lead", lead)
                .Str("victim", worst->GetVictim() ? worst->GetVictim()->GetName() : std::string())
                .Real("tank_hp_pct", tank->GetHealthPct()).Emit();
        }
        if (movementOverridden)
            return true;
        if (tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_secure"))
        {
            tank->GetMotionMaster()->MoveIdle();
            tank->StopMoving();
        }
        if (tank->IsMounted() || tank->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(tank);
        if (tank->GetVictim() != worst)
            tank->Attack(worst, true);
        BotAI::FaceForAction(tank, worst);
        return true;
    }

    /// A gather leg's creature within the puller's taunt range (less this) and in its sight is drawn from where the puller
    /// stands: the creature walks to the puller, which does not walk into it.
    constexpr float DRAW_SLACK_YD = 2.0f;
    /// A later leg's creature is drawn first when it stands within this of the puller and the leg's own creature is not
    /// within `LATER_DRAW_SKIP_YD` (the taunt's range bounds both).
    constexpr float LATER_DRAW_YD = 30.0f;
    constexpr float LATER_DRAW_SKIP_YD = 40.0f;
    /// The gather's end: the puller stands until this share of the creatures fighting the party
    /// stands within `COLLAPSE_YD` of it (the reference's packs close to 6-9 yd round the tank before its area damage), or
    /// `COLLAPSE_MS` passes.
    constexpr float COLLAPSE_YD = 8.0f;
    /// A `Party` stand's own pack: the creatures within this of its spot (the first gather's Earthwhisper Tender 11000528
    /// stands 13 yd from it). The reference party fights them at the stand as the Brewmaster walks the pack back; drawn
    /// first, the Tender casts Earth Bolt at the puller from its spot for the whole gather.
    constexpr float STAND_OWN_YD = 20.0f;
    // A moved `Party` stand is looked for on rings this far apart round the stand, out to STAND_MOVE_MAX_YD, on ground within
    // STAND_MOVE_MAX_DZ of the centre's height.
    constexpr float STAND_MOVE_STEP_YD = 5.0f;
    constexpr float STAND_MOVE_MAX_YD = 40.0f;
    constexpr uint32 STAND_MOVE_BEARINGS = 12;
    constexpr float STAND_MOVE_MAX_DZ = 4.0f;
    // A stand moved to a summoner keeps this far from it (the puller draws it last on the way back to the stand).
    constexpr float STAND_SUMMONER_MIN_YD = 8.0f;

    constexpr float COLLAPSE_SHARE = 0.8f;
    constexpr uint32 COLLAPSE_MS = 8000;
    /// The members' wait point of the gather in progress.
    Position GatherWait(Run const& run)
    {
        if (run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party)
            return run.Chain.ChainWait;
        return run.Chain.ChainTrail.empty() ? Position(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ) : run.Chain.ChainWait;
    }

    /// The puller draws the leg's creature with its taunt from where it stands: ready, within range and in sight.
    bool RangedDraw(Player* tank, Run& run, Creature* target, WalkLeg& leg, uint32 now)
    {
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(tank, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, tank->GetMap()->GetDifficultyID()) : nullptr;
        if (!info || !tank->GetSpellHistory()->IsReady(info) || tank->GetSpellHistory()->HasGlobalCooldown(info) || tank->IsNonMeleeSpellCast(false)
            || (leg.DrawFailedMs && getMSTimeDiff(leg.DrawFailedMs, now) < 1000)
            || !tank->IsWithinDistInMap(target, std::max(0.0f, info->GetMaxRange(false, tank) - DRAW_SLACK_YD))
            || !tank->IsWithinLOSInMap(target))
            return false;
        float const yd = tank->GetExactDist(target);
        if (tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_draw"))
        {
            tank->GetMotionMaster()->MoveIdle();
            tank->StopMoving();
        }
        if (tank->IsMounted() || tank->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(tank);
        BotAI::FaceForAction(tank, target);
        SpellCastResult const result = tank->CastSpell(target, taunt, CastSpellExtraArgs());
        bool const cast = result == SPELL_CAST_OK;
        leg.DrawFailedMs = cast ? 0 : (now ? now : 1);
        if (cast && tank->GetVictim() != target)
            tank->Attack(target, true);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", cast ? "draw" : "draw_failed").UInt("cast_result", uint32(result)).UInt("chain", run.Chain.ChainId)
            .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
            .UInt("leg", run.Pull.WalkLegIdx).UInt("spell", taunt).Real("distance", yd).Real("wait_yd", tank->GetExactDist2d(GatherWait(run)))
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, getMSTime()) / 1000.0).Emit();
        return cast;
    }
}

namespace
{
    /// The gather's ring: a ground spell at the puller's feet that knocks every enemy entering it away (Ring of Peace 116844,
    /// area trigger 718). The reference Brewmaster drops it as the pack it drew closes on it while it walks to the next pack
    /// (route pull 10, 116.45 s): the pack reaches its stand 11 s after the tag with no swing on the way.
    constexpr uint32 GATHER_RING_SPELL = 116844;
    /// The ring is dropped when a creature attacking the puller stands within this and the walk ahead is at least
    /// `GATHER_RING_WALK_YD` long.
    constexpr float GATHER_RING_NEAR_YD = 6.0f;
    constexpr float GATHER_RING_WALK_YD = 15.0f;
    /// A refused ring cast is tried again only after this (a cast refused for its target spot repeats every tick).
    constexpr uint32 GATHER_RING_RETRY_MS = 1000;

    bool GatherRing(Player* tank, Run& run, float toX, float toY)
    {
        if (!tank->IsInCombat() || !tank->HasSpell(GATHER_RING_SPELL) || tank->GetExactDist2d(toX, toY) < GATHER_RING_WALK_YD
            || tank->IsNonMeleeSpellCast(false)
            || (run.Chain.RingFailedMs && getMSTimeDiff(run.Chain.RingFailedMs, getMSTime()) < GATHER_RING_RETRY_MS))
            return false;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(GATHER_RING_SPELL, tank->GetMap()->GetDifficultyID());
        if (!info || !tank->GetSpellHistory()->IsReady(info) || tank->GetSpellHistory()->HasGlobalCooldown(info))
            return false;
        uint32 near = 0;
        for (auto const& [guid, alive] : run.PackAlive)
            if (Creature const* const creature = alive ? ObjectAccessor::GetCreature(*tank, guid) : nullptr; creature && creature->IsAlive()
                && creature->GetVictim() == tank && tank->GetExactDist2d(creature) <= GATHER_RING_NEAR_YD)
                ++near;
        if (!near)
            return false;
        SpellCastResult const result = tank->CastSpell(tank->GetPosition(), GATHER_RING_SPELL, CastSpellExtraArgs());
        run.Chain.RingFailedMs = result == SPELL_CAST_OK ? 0 : std::max<uint32>(getMSTime(), 1);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "ring" : "ring_failed")
            .UInt("chain", run.Chain.ChainId).UInt("leg", run.Pull.WalkLegIdx).UInt("near", near).UInt("cast_result", uint32(result))
            .Real("walk_yd", tank->GetExactDist2d(toX, toY)).Real("tank_hp_pct", tank->GetHealthPct())
            .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, getMSTime()) / 1000.0).Emit();
        return result == SPELL_CAST_OK;
    }

    /// The carry gather's end: the puller pulls the boss it brought the pack to (its taunt, else its attack).
    bool DrawBoss(Player* tank, Creature* boss)
    {
        if (tank->IsMounted() || tank->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(tank);
        BotAI::FaceForAction(tank, boss);
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(tank, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, tank->GetMap()->GetDifficultyID()) : nullptr;
        bool const cast = info && tank->GetSpellHistory()->IsReady(info) && !tank->IsNonMeleeSpellCast(false)
            && tank->IsWithinDistInMap(boss, info->GetMaxRange(false, tank)) && tank->IsWithinLOSInMap(boss)
            && tank->CastSpell(boss, taunt, CastSpellExtraArgs()) == SPELL_CAST_OK;
        if (tank->GetVictim() != boss)
            tank->Attack(boss, true);
        return cast || boss->IsInCombat();
    }

    /// The carried creatures still alive.
    uint32 CarriedAlive(Player* tank, Run const& run)
    {
        uint32 alive = 0;
        for (ObjectGuid const& guid : run.Carry.Carried)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive())
                ++alive;
        return alive;
    }
}

/// The chain the committed pack holds a spawn of and the run has not gathered yet (`bot_dungeon_pull_chain`), with its
/// spawns in ordinal order; 0 when none.
uint32 BotPullApproachOrders::FindChain(Player* tank, Run const& run, std::vector<uint64>& spawns)
{
    std::lock_guard<std::recursive_mutex> navLock(sBotDungeonMgr->_navMutex);
    auto const of = sBotDungeonMgr->_pullChainOf.find(run.MapId);
    if (of == sBotDungeonMgr->_pullChainOf.end())
        return 0;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature const* const member = ObjectAccessor::GetCreature(*tank, guid))
            if (auto const it = of->second.find(member->GetSpawnId()); it != of->second.end() && !run.Chain.ChainsDone.count(it->second))
            {
                spawns = sBotDungeonMgr->_pullChains[run.MapId][it->second];
                return it->second;
            }
    return 0;
}

/// Ends the plan: the open order closes as \a state, a gather in progress ends with \a chainReason (none: the
/// gather is not ended here).
void BotPullApproachOrders::EndPlan(BotOrder::Board& board, Player* tank, Run& run, uint32 now, char const* why, OrderState state, Reason reason,
    char const* chainReason)
{
    CloseOrder(board, run, state, reason, now);
    if (tank)
        RunRow("pull", "walk_plan", tank, run.Group, run.InstanceId).Str("result", "ended").Str("why", why).UInt("pull_n", run.Pulls)
            .UInt("leg", run.Pull.WalkLegIdx).UInt("legs", run.Pull.WalkLegs.size()).Bool("gather", run.Pull.WalkGather).Emit();
    bool const gathering = run.Pull.WalkGather && run.Chain.ChainGathering;
    ClearPlan(run);
    if (gathering && chainReason && tank)
        sBotDungeonMgr->ChainEnd(tank, run, now, chainReason);
}

namespace
{
    /// While the pack closes on the puller at its stand (the plan holds it there, so the melee gate's step and pack target do
    /// not run), the puller turns to put the most of the creatures in its melee reach in front of it, its victim inside the
    /// swing arc (a player dodges, parries and blocks nothing from behind). True when it turned.
    bool FaceStandPack(Player* tank, uint32& turned)
    {
        constexpr float SwingHalfArcRad = float(M_PI) / 3.0f - 0.1f;
        constexpr float MinTurnRad = 0.26f;
        if (tank->isMoving() || tank->IsNonMeleeSpellCast(false) || tank->HasUnitState(UNIT_STATE_LOST_CONTROL | UNIT_STATE_ROTATING))
            return false;
        std::vector<float> bearings;
        for (Unit* const attacker : tank->getAttackers())
            if (attacker->IsAlive() && attacker->IsWithinMeleeRange(tank))
                bearings.push_back(tank->GetAbsoluteAngle(attacker));
        if (bearings.size() < 2)
            return false;
        float facing = 0.0f;
        unsigned best = 0;
        Unit const* const victim = tank->GetVictim();
        if (victim && victim->IsWithinMeleeRange(tank))
        {
            facing = BotTankFacing::PackFacing(tank->GetAbsoluteAngle(victim), bearings, SwingHalfArcRad);
            best = BotTankFacing::InFront(facing, bearings);
        }
        else
            for (float const bearing : bearings)
                if (float const candidate = BotTankFacing::PackFacing(bearing, bearings, SwingHalfArcRad);
                    BotTankFacing::InFront(candidate, bearings) > best)
                {
                    best = BotTankFacing::InFront(candidate, bearings);
                    facing = candidate;
                }
        unsigned const here = BotTankFacing::InFront(tank->GetOrientation(), bearings);
        if (best <= here || std::fabs(BotTankFacing::AngleDiff(facing, tank->GetOrientation())) < MinTurnRad)
            return false;
        tank->SetFacingTo(Position::NormalizeOrientation(facing));
        ++turned;
        return true;
    }
}

/// The gather's last step: the puller stands at its stand (`Advance`; a carry gather: in front of its boss) and the
/// creatures fighting the party close on it; the gather ends once `COLLAPSE_SHARE` of them stand within `COLLAPSE_YD` of the puller, or at
/// `COLLAPSE_MS`.
void BotPullApproachOrders::Collapse(BotOrder::Board& board, Player* tank, Run& run, uint32 now)
{
    Group* const group = tank->GetGroup();
    uint32 fighting = 0, near = 0;
    float farYd = 0.0f;
    uint32 farEntry = 0;
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
        if (!creature || !creature->IsAlive() || !BotDungeonMgr::FightsParty(creature, group))
            continue;
        ++fighting;
        float const yd = tank->GetExactDist2d(creature);
        if (yd <= COLLAPSE_YD)
            ++near;
        else if (yd > farYd)
        {
            farYd = yd;
            farEntry = creature->GetEntry();
        }
    }
    bool const fresh = !run.Pull.WalkCollapseMs;
    if (fresh)
    {
        run.Pull.WalkCollapseMs = now ? now : 1;
        run.Pull.WalkCollapseTurns = 0;
        // The stand's start: the lust lane and the rotation gate `stand_ms` read it.
        if (run.Chain.StandKind != BotDungeonMgr::ChainStandKind::None)
        {
            uint32 const standMs = getMSTime();
            run.Chain.StandAtMs = standMs ? standMs : 1;
        }
        Position const wait = GatherWait(run);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "stand").UInt("chain", run.Chain.ChainId)
            .Str("kind", run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party ? "party"
                : run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Tank ? "tank" : "wait")
            .Real("members_yd", tank->GetExactDist2d(wait)).Real("wait_x", wait.GetPositionX()).Real("wait_y", wait.GetPositionY())
            .Real("x", tank->GetPositionX()).Real("y", tank->GetPositionY()).UInt("fighting", fighting)
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    }
    FaceStandPack(tank, run.Pull.WalkCollapseTurns);
    uint32 const spent = getMSTimeDiff(run.Pull.WalkCollapseMs, now);
    bool const stacked = float(near) >= COLLAPSE_SHARE * float(fighting);
    if (!fresh && !stacked && spent < COLLAPSE_MS)
        return;
    if (fresh && !stacked)
    {
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "collapse_begin").UInt("chain", run.Chain.ChainId)
            .UInt("fighting", fighting).UInt("near", near).Real("far_yd", farYd).UInt("far_entry", farEntry)
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        return;
    }
    RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", stacked ? "collapsed" : "collapse_bound").UInt("chain", run.Chain.ChainId)
        .UInt("fighting", fighting).UInt("near", near).Real("far_yd", farYd).UInt("far_entry", farEntry).UInt("stand_ms", spent)
        .UInt("turns", run.Pull.WalkCollapseTurns)
        .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    std::string const why = run.Pull.WalkStopWhy.empty() ? "gathered" : run.Pull.WalkStopWhy;
    EndPlan(board, tank, run, now, why.c_str(), OrderState::Landed, Reason::None, why.c_str());
}

bool BotPullApproachOrders::ClearStandSpot(Player* tank, BotDungeonMgr::Run const& run, std::initializer_list<Position> centres, Position& spot,
    uint32& tested, Creature*& blocker, float& blockerMargin, float minYd)
{
    Map* const map = tank->GetMap();
    for (Position const& centre : centres)
        for (float ring = minYd; ring <= STAND_MOVE_MAX_YD; ring += STAND_MOVE_STEP_YD)
        {
            uint32 const bearings = ring > 0.0f ? STAND_MOVE_BEARINGS : 1;
            for (uint32 b = 0; b < bearings; ++b)
            {
                float const angle = float(2.0 * M_PI) * float(b) / float(bearings);
                float const x = centre.GetPositionX() + ring * std::cos(angle);
                float const y = centre.GetPositionY() + ring * std::sin(angle);
                float const z = map->GetHeight(tank->GetPhaseShift(), x, y, centre.GetPositionZ() + 3.0f, true, 10.0f);
                if (z <= INVALID_HEIGHT || std::fabs(z - centre.GetPositionZ()) > STAND_MOVE_MAX_DZ)
                    continue;
                if (ring > 0.0f && !map->isInLineOfSight(tank->GetPhaseShift(), centre.GetPositionX(), centre.GetPositionY(), centre.GetPositionZ() + 2.0f,
                    x, y, z + 2.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                    continue;
                ++tested;
                Creature* nearest = nullptr;
                float margin = 0.0f;
                if (sBotDungeonMgr->ClearOfUnengaged(tank, run, x, y, z, nearest, margin, BOT_DUNGEON_PARTY_SPREAD_YD))
                {
                    spot.Relocate(x, y, z);
                    return true;
                }
                if (!blocker || margin > blockerMargin)
                {
                    blocker = nearest;
                    blockerMargin = margin;
                }
            }
        }
    return false;
}

/// Makes the plan of an asked pull: the gather's legs (a chained pull) or the one leg to the head, each leg's way.
void BotPullApproachOrders::MakePlan(BotInstanceController& controller, Player* tank, Run& run, uint32 now)
{
    Creature* const head = ObjectAccessor::GetCreature(*tank, run.Pull.WalkHead);
    BotDungeonRoute::Route const* const route = sBotDungeonMgr->RunRoute(tank, run);
    Group* const group = tank->GetGroup();

    // A chained pull the committed pack holds a spawn of: its living spawns join the pack and are drawn one by one. A
    // carried route pull (`route ... into BOSS`) of the head is gathered with every other pull carried into the same boss,
    // and the gather ends at the boss, which the puller pulls with them alive.
    std::vector<uint64> chainSpawns;
    uint32 chain = 0;
    bool trimmed = false;
    Creature* carryBoss = nullptr;
    if (run.Pull.WalkChainAllowed && !run.Chain.ChainGathering && !tank->IsInCombat())
    {
        uint32 const into = route && head ? BotCarryOrders::IntoOf(run, head) : 0;
        carryBoss = into ? BotCarryOrders::ReadyBoss(tank, run, into) : nullptr;
        if (carryBoss)
        {
            chain = CARRY_CHAIN_BIT | into;
            for (BotDungeonRoute::Pull const& pull : route->Pulls)
                if (BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel) == into)
                    chainSpawns.insert(chainSpawns.end(), pull.Spawns.begin(), pull.Spawns.end());
            // A pull chain that holds a carried spawn is gathered here: it is not gathered again on its own.
            std::lock_guard<std::recursive_mutex> navLock(sBotDungeonMgr->_navMutex);
            if (auto const of = sBotDungeonMgr->_pullChainOf.find(run.MapId); of != sBotDungeonMgr->_pullChainOf.end())
                for (uint64 const spawn : chainSpawns)
                    if (auto const it = of->second.find(spawn); it != of->second.end())
                        run.Chain.ChainsDone.insert(it->second);
        }
        else if ((chain = FindChain(tank, run, chainSpawns)))
            trimmed = BotGatherCapacity::Choose(controller, tank, run, chain, chainSpawns, route, now);
    }
    std::vector<Creature*> stops;
    std::vector<uint32> ordinal;
    uint32 added = 0;
    uint32 living = 0;
    if (chain)
    {
        // A gather the capacity lane trimmed leaves its chain open: the next commit on a pack left over gathers the rest.
        if (!trimmed)
            run.Chain.ChainsDone.insert(chain);
        Map* const map = tank->GetMap();
        for (std::size_t k = 0; k < chainSpawns.size(); ++k)
        {
            auto const range = map->GetCreatureBySpawnIdStore().equal_range(chainSpawns[k]);
            for (auto it = range.first; it != range.second; ++it)
            {
                Creature* const creature = it->second;
                if (!creature || !creature->IsAlive() || !IsFightableHostile(tank, creature) || BotAI::HoldsUnreachable(tank, creature->GetGUID())
                    || sBotDungeonMgr->RouteWalksPast(tank, run, creature))
                    continue;
                ++living;
                stops.push_back(creature);
                ordinal.push_back(uint32(k) + 1);
                if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
                    continue;
                run.Pack.push_back(creature->GetGUID());
                run.PackAlive[creature->GetGUID()] = true;
                run.Pull.PackHealth[creature->GetGUID()] = creature->GetHealth();
                ++added;
            }
        }
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", added ? "begin" : "nothing_to_gather").UInt("chain", chain)
            .UInt("spawns", chainSpawns.size()).UInt("living", living).UInt("added", added).UInt("pack", run.Pack.size())
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("x", tank->GetPositionX()).Real("y", tank->GetPositionY()).Emit();
    }

    bool const gather = chain && (added || (carryBoss && living));
    std::vector<WalkLeg> legs;
    BotDungeonMgr::ChainStand stand = gather && !carryBoss ? sBotDungeonMgr->ChainStandOf(run.MapId, chain) : BotDungeonMgr::ChainStand();
    // A trimmed gather that leaves a `Party` stand's own pack out is not fought beside that waiting pack: the stand moves to the
    // nearest point round it (then round the puller's start) that no waiting creature's aggro radius plus the party's spread
    // reaches, on the ground and in sight of where it was looked for from; none found: where the puller started.
    if (trimmed && stand.Kind == BotDungeonMgr::ChainStandKind::Party
        && std::none_of(stops.begin(), stops.end(), [&](Creature const* creature) { return creature->GetExactDist2d(stand.Pos) <= STAND_OWN_YD; }))
    {
        Position const from = stand.Pos;
        Position const start(run.Spot.HoldSpotSet ? run.Spot.HoldX : tank->GetPositionX(), run.Spot.HoldSpotSet ? run.Spot.HoldY : tank->GetPositionY(),
            run.Spot.HoldSpotSet ? run.Spot.HoldZ : tank->GetPositionZ());
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        uint32 tested = 0;
        Position spot;
        bool const found = ClearStandSpot(tank, run, { from, start }, spot, tested, blocker, blockerMargin);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", found ? "stand_moved" : "stand_dropped").UInt("chain", chain)
            .Real("from_x", from.GetPositionX()).Real("from_y", from.GetPositionY()).Real("x", found ? spot.GetPositionX() : start.GetPositionX())
            .Real("y", found ? spot.GetPositionY() : start.GetPositionY()).Real("moved_yd", found ? from.GetExactDist2d(spot) : from.GetExactDist2d(start))
            .UInt("tested", tested).UInt("blocker_entry", blocker ? blocker->GetEntry() : 0).Real("blocker_margin_yd", blockerMargin).Emit();
        if (found)
        {
            stand.Pos = spot;
            stand.Tags.clear();
        }
        else
            stand = BotDungeonMgr::ChainStand();
    }
    // A creature of the gather that summons a kill-first immobile creature (a Spirit of Hunger's Starvation Effigy, cast a
    // few seconds after its aggro where it stands): it is drawn last, at the stand, so what it summons appears in the stack.
    // A stand farther from it than its own pack's reach (or none) moves to the clear spot nearest it.
    Creature* summoner = nullptr;
    if (gather && !carryBoss)
        for (Creature* const creature : stops)
            if (SummonsKillFirst(creature) && (!summoner || tank->GetExactDist2d(creature) > tank->GetExactDist2d(summoner)))
                summoner = creature;
    if (summoner && stand.Kind != BotDungeonMgr::ChainStandKind::Tank && (stand.Kind == BotDungeonMgr::ChainStandKind::None
        || summoner->GetExactDist2d(stand.Pos) > STAND_OWN_YD))
    {
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        uint32 tested = 0;
        Position spot;
        bool const found = ClearStandSpot(tank, run, { summoner->GetPosition() }, spot, tested, blocker, blockerMargin, STAND_SUMMONER_MIN_YD);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", found ? "stand_summoner" : "stand_summoner_none").UInt("chain", chain)
            .UInt("summoner_entry", summoner->GetEntry()).Real("from_x", stand.Pos.GetPositionX()).Real("from_y", stand.Pos.GetPositionY())
            .Bool("had_stand", stand.Kind != BotDungeonMgr::ChainStandKind::None).Real("x", spot.GetPositionX()).Real("y", spot.GetPositionY())
            .Real("summoner_yd", found ? summoner->GetExactDist2d(spot) : -1.0f).UInt("tested", tested)
            .UInt("blocker_entry", blocker ? blocker->GetEntry() : 0).Real("blocker_margin_yd", blockerMargin).Emit();
        if (found)
        {
            stand.Kind = BotDungeonMgr::ChainStandKind::Party;
            stand.Pos = spot;
            stand.Tags.clear();
        }
    }
    std::vector<ObjectGuid> tags;
    Player* tagger = nullptr;
    if (stand.Kind == BotDungeonMgr::ChainStandKind::Party && !stand.Tags.empty())
    {
        // A `Party` stand's tag creatures are a member's to draw: the damage dealer with the preferred ranged tag
        // (`ChainRangedTagRank`), the nearest the first of them among equals, else the damage dealer nearest it; the
        // puller's legs leave them out.
        for (uint64 const spawn : stand.Tags)
            for (std::size_t i = 0; i < stops.size(); ++i)
                if (stops[i]->GetSpawnId() == spawn && !BotDungeonMgr::FightsParty(stops[i], group))
                    tags.push_back(stops[i]->GetGUID());
        Creature const* const first = tags.empty() ? nullptr : ObjectAccessor::GetCreature(*tank, tags.front());
        float best = std::numeric_limits<float>::max();
        if (first && group)
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member != tank && member->IsAlive() && member->GetMap() == tank->GetMap()
                    && !sBotLfgMgr->IsPartyTank(member) && !sBotRotationMgr->IsPartyHealer(member) && sBotMgr->IsDrivenBot(member->GetGUID()))
                    if (float const yd = member->GetExactDist2d(first) + 1000.0f * float(BotDungeonMgr::ChainRangedTagRank(member)); yd < best)
                    {
                        best = yd;
                        tagger = member;
                    }
        if (tagger)
        {
            for (std::size_t i = stops.size(); i-- > 0;)
                if (std::find(tags.begin(), tags.end(), stops[i]->GetGUID()) != tags.end())
                {
                    stops.erase(stops.begin() + i);
                    ordinal.erase(ordinal.begin() + i);
                }
        }
        else
            tags.clear();
    }
    if (gather)
    {
        // The committed pack's creatures outside the chain come after the chain's, nearest first.
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
                && std::find(stops.begin(), stops.end(), creature) == stops.end() && !BotDungeonMgr::FightsParty(creature, group))
            {
                stops.push_back(creature);
                ordinal.push_back(UINT32_MAX);
            }
        // The gather draws pack by pack: the creatures one draw brings (those within the assistance radius of each other,
        // a formation whose members assist each other) are one leg, drawn on its nearest creature. A carry gather goes
        // route pull by route pull (its kill order), a chain on a run with a route nearest pack first over all its route
        // pulls (the reference tank's walk past them), a chain without a route in the chain's own order.
        std::vector<BotPullApproach::Stop> points;
        for (std::size_t i = 0; i < stops.size(); ++i)
        {
            uint32 groupKey = ordinal[i];
            if (route && ordinal[i] != UINT32_MAX)
            {
                groupKey = 0;
                if (carryBoss)
                {
                    groupKey = UINT32_MAX - 1;
                    for (BotDungeonRoute::Pull const& pull : route->Pulls)
                        if (std::find(pull.Spawns.begin(), pull.Spawns.end(), stops[i]->GetSpawnId()) != pull.Spawns.end())
                        {
                            groupKey = pull.Number;
                            break;
                        }
                }
            }
            uint64 link = 0;
            if (FormationInfo const* const formation = sFormationMgr->GetFormationInfo(stops[i]->GetSpawnId());
                formation && (formation->GroupAI & FLAG_MEMBERS_ASSIST_MEMBER) == FLAG_MEMBERS_ASSIST_MEMBER)
                link = formation->LeaderSpawnId;
            points.push_back({ stops[i]->GetPositionX(), stops[i]->GetPositionY(), groupKey, link });
        }
        float const linkYd = std::max(0.0f, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS));
        for (std::vector<uint32> const& pack : BotPullApproach::GatherPacks({ tank->GetPositionX(), tank->GetPositionY() }, points, linkYd))
        {
            WalkLeg leg{ stops[pack.front()]->GetGUID(), stops[pack.front()]->GetEntry(), stops[pack.front()]->GetSpawnId(), {}, false };
            for (std::size_t k = 1; k < pack.size(); ++k)
                leg.Members.push_back(stops[pack[k]]->GetGUID());
            legs.push_back(std::move(leg));
        }
        // A `Party` stand's own pack is the last of the gather: the puller walks round it on the way out (a later leg is a
        // creature to walk round) and draws it as it brings the pack back to the stand, where the members fight it.
        if (stand.Kind == BotDungeonMgr::ChainStandKind::Party)
        {
            for (WalkLeg& leg : legs)
            {
                auto const own = [&](ObjectGuid const& guid)
                {
                    Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
                    return creature && creature->GetExactDist2d(stand.Pos) <= STAND_OWN_YD;
                };
                leg.StandOwn = own(leg.Target) || std::any_of(leg.Members.begin(), leg.Members.end(), own);
            }
            std::stable_partition(legs.begin(), legs.end(), [](WalkLeg const& leg) { return !leg.StandOwn; });
        }
        if (summoner)
            std::stable_partition(legs.begin(), legs.end(), [&](WalkLeg const& leg)
            {
                return leg.Target != summoner->GetGUID() && std::find(leg.Members.begin(), leg.Members.end(), summoner->GetGUID()) == leg.Members.end();
            });

        run.Chain.ChainId = chain;
        run.Chain.ChainGathering = true;
        run.Chain.ChainFighting = false;
        run.Chain.ChainStartMs = now ? now : 1;
        run.Chain.ChainStopX = run.Spot.HoldSpotSet ? run.Spot.HoldX : tank->GetPositionX();
        run.Chain.ChainStopY = run.Spot.HoldSpotSet ? run.Spot.HoldY : tank->GetPositionY();
        run.Chain.ChainStopZ = run.Spot.HoldSpotSet ? run.Spot.HoldZ : tank->GetPositionZ();
        run.Chain.ChainTarget = ObjectGuid::Empty;
        run.Chain.ChainTargetSinceMs = 0;
        run.Chain.ChainSkipped.clear();
        run.Chain.ChainTrail.clear();
        run.Chain.ChainWait.Relocate(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWaitIdx = 0;
        run.Chain.ChainWaitMs = 0;
        run.Chain.StandKind = stand.Kind;
        run.Chain.StandPos = stand.Pos;
        run.Chain.Tags = tags;
        run.Chain.Tagger = tagger ? tagger->GetGUID() : ObjectGuid::Empty;
        run.Chain.TagTarget = ObjectGuid::Empty;
        run.Chain.TagSinceMs = 0;
        run.Chain.StandAtMs = 0;
        if (stand.Kind != BotDungeonMgr::ChainStandKind::None)
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "stand_plan").UInt("chain", chain)
                .Str("kind", stand.Kind == BotDungeonMgr::ChainStandKind::Party ? "party" : "tank")
                .Real("x", stand.Pos.GetPositionX()).Real("y", stand.Pos.GetPositionY()).Real("stand_yd", tank->GetExactDist2d(stand.Pos))
                .UInt("tags", tags.size()).Str("tagger", tagger ? tagger->GetName() : std::string()).Emit();
        run.Chain.ChainOrder.clear();
        for (WalkLeg const& leg : legs)
        {
            run.Chain.ChainOrder.push_back(leg.Target);
            run.Chain.ChainOrder.insert(run.Chain.ChainOrder.end(), leg.Members.begin(), leg.Members.end());
        }
        if (carryBoss)
        {
            run.Carry.Boss = carryBoss->GetGUID();
            run.Carry.Carried.clear();
            for (WalkLeg const& leg : legs)
            {
                run.Carry.Carried.insert(leg.Target);
                run.Carry.Carried.insert(leg.Members.begin(), leg.Members.end());
            }
            RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "gather").UInt("boss", carryBoss->GetEntry())
                .Str("boss_name", carryBoss->GetName()).UInt("key_level", run.PullRoute.KeyLevel).UInt("creatures", legs.size())
                .Real("boss_yd", tank->GetExactDist(carryBoss)).Emit();
        }
    }
    else if (head && head->IsAlive())
        legs.push_back({ head->GetGUID(), head->GetEntry(), head->GetSpawnId(), {}, false });

    run.Pull.WalkLegs = std::move(legs);
    run.Pull.WalkGather = gather;
    run.Pull.WalkCarryBoss = gather && carryBoss ? carryBoss->GetGUID() : ObjectGuid::Empty;
    run.Pull.WalkLegIdx = 0;
    run.Pull.WalkOrder = 0;
    run.Pull.WalkHoldSinceMs = 0;
    run.Pull.WalkCheckMs = 0;
    run.Pull.Walk = WalkPlanState::Planned;

    // Every leg's way, planned from where the walk stands then (the puller, then the creature before it). A run with
    // no route walks straight.
    std::string order;
    uint32 detours = 0, blocked = 0;
    G3D::Vector3 from(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
    std::size_t threats = 0;
    for (std::size_t i = 0; i < run.Pull.WalkLegs.size(); ++i)
    {
        WalkLeg& leg = run.Pull.WalkLegs[i];
        Creature const* const target = ObjectAccessor::GetCreature(*tank, leg.Target);
        if (!target)
            continue;
        WalkWorld const world = route ? WalkThreats(tank, run, from, run.Pull.WalkLegs, i, WALK_MARGIN_YD) : WalkWorld();
        threats = std::max(threats, world.Threats.size());
        order += Trinity::StringFormat("{}{}", order.empty() ? "" : ",", leg.Spawn);
        if (!leg.Members.empty())
            order += Trinity::StringFormat("+{}", leg.Members.size());
        if (route)
        {
            LegWay const way = PlanLeg(tank, from, G3D::Vector3(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()), world);
            leg.Waypoints = way.Waypoints;
            detours += way.Waypoints.empty() ? 0 : 1;
            blocked += way.Found ? 0 : 1;
            if (!way.Waypoints.empty() || !way.Found)
                LegRow(tank, run, uint32(i), target, from, world, way, way.Found ? "detour" : "blocked", "plan");
        }
        from = G3D::Vector3(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
    }
    RunRow("pull", "walk_plan", tank, run.Group, run.InstanceId).Str("result", "planned").UInt("pull_n", run.Pulls)
        .UInt("head_spawn", head ? head->GetSpawnId() : 0).Bool("gather", gather).UInt("chain", chain).UInt("legs", run.Pull.WalkLegs.size())
        .Str("order", order).UInt("detours", detours).UInt("blocked", blocked).Bool("route", route != nullptr)
        .UInt("threats", threats).UInt("stand_own", uint32(std::count_if(run.Pull.WalkLegs.begin(), run.Pull.WalkLegs.end(),
            [](WalkLeg const& leg) { return leg.StandOwn; }))).Real("asked_ms", getMSTimeDiff(run.Pull.WalkAskedMs, now)).Emit();
}

/// The controller's step of a planned walk: closes the current leg when its creature joined the fight (or it is spent),
/// checks the current leg's way and issues its order.
void BotPullApproachOrders::Advance(BotOrder::Board& board, Player* tank, Run& run, uint32 now)
{
    Group* const group = tank->GetGroup();
    bool const gather = run.Pull.WalkGather;

    if (gather)
    {
        // The gather's bound or the puller's health stops the drawing: the creatures not drawn yet are left, and the
        // puller goes to its stand as after the last creature.
        char const* const stop = getMSTimeDiff(run.Chain.ChainStartMs, now) >= (run.Pull.WalkCarryBoss.IsEmpty() ? BOT_DUNGEON_CHAIN_GATHER_MS : BOT_DUNGEON_CARRY_GATHER_MS) ? "timeout"
            : tank->GetHealthPct() < BOT_DUNGEON_CHAIN_TANK_HP_PCT ? "tank_health" : nullptr;
        if (stop && !run.Pull.WalkRegroup && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size())
        {
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "stop").Str("why", stop).UInt("chain", run.Chain.ChainId)
                .UInt("leg", run.Pull.WalkLegIdx).UInt("legs", run.Pull.WalkLegs.size()).Real("tank_hp_pct", tank->GetHealthPct())
                .Real("wait_yd", tank->GetExactDist2d(GatherWait(run))).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
            CloseOrder(board, run, std::string_view(stop) == "timeout" ? OrderState::Expired : OrderState::Cancelled,
                std::string_view(stop) == "timeout" ? Reason::Deadline : Reason::OtherOrder, now);
            run.Pull.WalkStopWhy = stop;
            run.Pull.WalkLegIdx = uint32(run.Pull.WalkLegs.size());
        }
    }
    else if (tank->IsInCombat())
    {
        // The leg that opens the pull ends once the puller fights: it opened, or something met it on the way; the
        // puller's own fight rules take it from here.
        Order const* const open = OpenOrder(board, run.Pull.WalkOrder);
        return EndPlan(board, tank, run, now, open && open->State == OrderState::Fired ? "opened" : "combat",
            open && open->State == OrderState::Fired ? OrderState::Landed : OrderState::Cancelled, Reason::None, nullptr);
    }

    bool const fighting = gather && tank->IsInCombat();
    while (run.Pull.WalkLegIdx < run.Pull.WalkLegs.size())
    {
        WalkLeg const& leg = run.Pull.WalkLegs[run.Pull.WalkLegIdx];
        Creature* const target = ObjectAccessor::GetCreature(*tank, leg.Target);
        Order* const order = OpenOrder(board, run.Pull.WalkOrder);
        char const* done = nullptr;
        OrderState state = OrderState::Landed;
        Reason reason = Reason::None;
        // A pack leg is drawn when any of its creatures fights the party: the rest follow it (assistance, the formation).
        bool packJoined = false;
        if (gather)
            for (ObjectGuid const& guid : leg.Members)
                if (Creature* const member = ObjectAccessor::GetCreature(*tank, guid); member && member->IsAlive()
                    && BotDungeonMgr::FightsParty(member, group))
                    packJoined = true;
        if ((!target || !target->IsAlive()) && !packJoined)
            done = "gone", state = OrderState::Cancelled, reason = Reason::TargetGone;
        else if (gather && (packJoined || BotDungeonMgr::FightsParty(target, group)))
            done = "joined";
        else if (gather && run.Chain.ChainSkipped.count(leg.Target))
            done = "skipped", state = OrderState::Missed, reason = Reason::NoOutcome;
        else if (!gather && order && order->State == OrderState::Fired)
            done = "opened";
        else if (order && order->Walk.ArrivedMs && getMSTimeDiff(order->Walk.ArrivedMs, now)
            >= (fighting && tank->IsWithinMeleeRange(target) ? LEG_FIGHTING_MS : BOT_DUNGEON_CHAIN_TARGET_MS))
            done = "no_join", state = OrderState::Missed, reason = Reason::NoOutcome;
        else if (order && !order->Walk.ArrivedMs && !order->Walk.Hold && getMSTimeDiff(order->IssuedMs, now) >= LEG_WALK_MS)
            done = "walk_timeout", state = OrderState::Expired, reason = Reason::Deadline;
        else if (run.Pull.WalkHoldSinceMs && getMSTimeDiff(run.Pull.WalkHoldSinceMs, now) >= (fighting ? LEG_FIGHTING_MS : LEG_HOLD_MS))
            done = "no_way", state = OrderState::Missed, reason = Reason::Range;
        if (!done)
            break;

        if (gather && state != OrderState::Landed && state != OrderState::Cancelled && target)
        {
            run.Chain.ChainSkipped.insert(leg.Target);
            run.Chain.ChainSkipped.insert(leg.Members.begin(), leg.Members.end());
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "skip").Str("why", done).UInt("chain", run.Chain.ChainId)
                .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
                .UInt("members", leg.Members.size()).Real("distance", tank->GetExactDist(target)).Emit();
        }
        // A pack drawn (or whose drawn creature died) with creatures not fighting yet: each gets a leg of its own at the
        // gather's end, which ends at once when it joined on the way.
        if (gather && (state == OrderState::Landed || state == OrderState::Cancelled))
        {
            std::vector<WalkLeg> stragglers;
            for (ObjectGuid const& guid : leg.Members)
                if (Creature* const member = ObjectAccessor::GetCreature(*tank, guid); member && member->IsAlive()
                    && !BotDungeonMgr::FightsParty(member, group))
                    stragglers.push_back({ member->GetGUID(), member->GetEntry(), member->GetSpawnId(), {}, false });
            if (!stragglers.empty())
            {
                RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "pack_drawn").Str("why", done).UInt("chain", run.Chain.ChainId)
                    .UInt("leg", run.Pull.WalkLegIdx).UInt("members", leg.Members.size()).UInt("not_joined", stragglers.size())
                    .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
                run.Pull.WalkLegs[run.Pull.WalkLegIdx].Members.clear();
                for (WalkLeg& straggler : stragglers)
                    run.Pull.WalkLegs.push_back(std::move(straggler));
            }
        }
        CloseOrder(board, run, state, reason, now);
        if (!gather)
            return EndPlan(board, tank, run, now, done, OrderState::Landed, Reason::None, nullptr);
        // The next leg's way was planned from this creature's spot; the puller draws a pack from range or as it comes
        // within its aggro radius and stands elsewhere, so the way is checked (and planned again when blocked) from where
        // it stands.
        if (run.Pull.WalkLegIdx + 1 < run.Pull.WalkLegs.size())
            run.Pull.WalkLegs[run.Pull.WalkLegIdx + 1].Waypoints.clear();
        ++run.Pull.WalkLegIdx;
        run.Pull.WalkHoldSinceMs = 0;
        run.Pull.WalkCheckMs = 0;
    }
    if (run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size())
    {
        if (!gather)
            return EndPlan(board, tank, run, now, "no_legs", OrderState::Landed, Reason::None, nullptr);
        // Every creature is drawn: the gather's stand (the guide's `stand chain` line) - at the puller's last pack (`Tank`),
        // at the party's spot (`Party`), else back at the members' wait point; a carry gather walks the pack to its boss.
        Order const* const back = OpenOrder(board, run.Pull.WalkOrder);
        // A carry gather brings the pack to the boss: the walk ends in front of it, and the puller pulls it there (or the
        // boss joined on the way).
        Creature* const carryBoss = run.Pull.WalkCarryBoss.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, run.Pull.WalkCarryBoss);
        if (!run.Pull.WalkCarryBoss.IsEmpty() && (!carryBoss || !carryBoss->IsAlive()))
            return EndPlan(board, tank, run, now, "carry_boss_gone", OrderState::Cancelled, Reason::TargetGone, "carry_boss_gone");
        if (carryBoss && run.Pull.WalkRegroup)
        {
            bool const joined = BotDungeonMgr::FightsParty(carryBoss, group);
            if (joined || !back || back->Walk.ArrivedMs || getMSTimeDiff(back->IssuedMs, now) >= LEG_WALK_MS)
            {
                bool const drawn = joined || DrawBoss(tank, carryBoss);
                RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", joined ? "boss_joined" : drawn ? "boss_pulled" : "boss_pull_failed")
                    .UInt("boss", carryBoss->GetEntry()).Real("boss_yd", tank->GetExactDist(carryBoss))
                    .UInt("carried_alive", CarriedAlive(tank, run)).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0)
                    .Real("tank_hp_pct", tank->GetHealthPct()).Emit();
                return EndPlan(board, tank, run, now, "gathered", OrderState::Landed, Reason::None, "gathered");
            }
            return;
        }
        if (run.Pull.WalkRegroup)
        {
            if (!back || back->Walk.ArrivedMs || getMSTimeDiff(back->IssuedMs, now) >= LEG_WALK_MS)
                return Collapse(board, tank, run, now);
            return;
        }
        // The tag creatures the tagger handed back are the puller's last legs.
        if (!carryBoss && !run.Chain.TagsHandback.empty() && run.Pull.WalkStopWhy.empty())
        {
            uint32 handed = 0;
            for (ObjectGuid const& guid : run.Chain.TagsHandback)
                if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
                    && !BotDungeonMgr::FightsParty(creature, group))
                {
                    run.Pull.WalkLegs.push_back({ creature->GetGUID(), creature->GetEntry(), creature->GetSpawnId(), {}, false });
                    ++handed;
                }
            run.Chain.TagsHandback.clear();
            if (handed)
                return;
        }
        // A `Tank` stand: the puller stands where it drew its last pack and the members' wait point moves up its trail to it.
        if (!carryBoss && run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Tank)
        {
            run.Pull.WalkRegroup = true;
            sBotDungeonMgr->ChainStandAt(tank, run);
            return Collapse(board, tank, run, now);
        }
        // A `Party` stand: the puller brings the pack to the stand, where the members wait. Without a stand line: back to
        // the members' wait point on its trail.
        if (!carryBoss && run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party)
            run.Chain.ChainWait = run.Chain.StandPos;
        Position wait = GatherWait(run);
        if (carryBoss)
        {
            // In front of the boss's body on the side the puller comes from.
            float const angle = carryBoss->GetAbsoluteAngle(tank);
            float const yd = carryBoss->GetCombatReach() + CARRY_BOSS_FRONT_YD;
            float x = carryBoss->GetPositionX() + yd * std::cos(angle);
            float y = carryBoss->GetPositionY() + yd * std::sin(angle);
            float z = carryBoss->GetPositionZ();
            carryBoss->UpdateAllowedPositionZ(x, y, z);
            wait.Relocate(x, y, z);
        }
        float const waitYd = tank->GetExactDist2d(wait);
        run.Pull.WalkRegroup = true;
        if (waitYd <= REGROUP_YD)
            return carryBoss ? void() : Collapse(board, tank, run, now);
        G3D::Vector3 const from(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
        G3D::Vector3 const to(wait.GetPositionX(), wait.GetPositionY(), wait.GetPositionZ());
        LegWay way;
        if (sBotDungeonMgr->RunRoute(tank, run))
        {
            WalkWorld const world = ReadThreats(tank, run, (from.x + to.x) / 2.0f, (from.y + to.y) / 2.0f,
                waitYd / 2.0f + WALK_SEARCH_SLACK_YD, std::min(from.z, to.z), std::max(from.z, to.z), WALK_MARGIN_YD);
            way = PlanLeg(tank, from, to, world);
        }
        Order fresh;
        fresh.Kind = OrderKind::PullWalk;
        fresh.Bot = tank->GetGUID();
        fresh.BotName = tank->GetName();
        fresh.Party = run.Group;
        fresh.Walk.PullN = run.Pulls;
        fresh.Walk.Leg = uint32(run.Pull.WalkLegs.size());
        fresh.Walk.Legs = uint32(run.Pull.WalkLegs.size()) + 1;
        if (way.Found)
            fresh.Walk.Waypoints = way.Waypoints;
        fresh.Walk.Waypoints.push_back({ to.x, to.y, to.z });
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", carryBoss ? "carry_to_boss" : "regroup").UInt("chain", run.Chain.ChainId)
            .Real("wait_yd", waitYd).Real("wait_x", to.x).Real("wait_y", to.y).UInt("waypoints_n", fresh.Walk.Waypoints.size())
            .Bool("way_found", way.Found).Str("tried", way.Tried).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        run.Pull.WalkOrder = board.Issue(std::move(fresh), now).Id;
        return;
    }

    WalkLeg& leg = run.Pull.WalkLegs[run.Pull.WalkLegIdx];
    Creature* const target = ObjectAccessor::GetCreature(*tank, leg.Target);
    Order* order = OpenOrder(board, run.Pull.WalkOrder);
    if (order && order->Walk.ArrivedMs)
        return;   // the puller stands at its creature and draws it: nothing is in the way any more

    // The leg's way from where the puller stands now: the planned waypoints still ahead while nothing stands on them,
    // else a new way round (a patrol walked onto it, or the puller stands elsewhere than the plan's start).
    if (order && run.Pull.WalkCheckMs && getMSTimeDiff(run.Pull.WalkCheckMs, now) < LEG_CHECK_MS)
        return;
    run.Pull.WalkCheckMs = now ? now : 1;
    BotDungeonRoute::Route const* const route = sBotDungeonMgr->RunRoute(tank, run);
    G3D::Vector3 const from(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
    std::vector<BotPullApproach::WalkPoint> ahead = order ? std::vector<BotPullApproach::WalkPoint>(
        order->Walk.Waypoints.begin() + std::min<std::size_t>(order->Walk.Next, order->Walk.Waypoints.size()), order->Walk.Waypoints.end())
        : leg.Waypoints;
    bool replan = false;
    LegWay way;
    WalkWorld world;
    if (route)
    {
        world = WalkThreats(tank, run, from, run.Pull.WalkLegs, run.Pull.WalkLegIdx,
            gather && tank->IsInCombat() ? GATHER_FIGHT_MARGIN_YD : WALK_MARGIN_YD);
        if (gather && tank->IsInCombat())
            AddDrawnAhead(tank, run, target->GetPositionX(), target->GetPositionY(), world);
        std::vector<BotPullApproach::Point> walk;
        for (BotPullApproach::WalkPoint const& p : ahead)
            walk.push_back({ p.X, p.Y });
        walk.push_back({ target->GetPositionX(), target->GetPositionY() });
        if (BotPullApproach::FirstOnWalk({ from.x, from.y }, walk, world.Threats) >= 0 || (order && order->Walk.Hold))
        {
            way = PlanLeg(tank, from, G3D::Vector3(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()), world);
            replan = true;
        }
    }
    if (order && !replan)
        return;
    // No way round a creature that waits for its carry boss (`BotCarryOrders`): the straight walk would wake it before its
    // boss can be pulled. The pull is deferred behind the carry; a gather's leg holds (and is left at its bound).
    Creature* carryBlocker = nullptr;
    if (replan && !way.Found && !run.Carry.Waiting.empty())
    {
        std::vector<BotPullApproach::Threat> waiting;
        std::vector<Creature*> waitingCreatures;
        for (std::size_t i = 0; i < world.Threats.size(); ++i)
            if (BotCarryOrders::Waits(run, world.Creatures[i]))
            {
                waiting.push_back(world.Threats[i]);
                waitingCreatures.push_back(world.Creatures[i]);
            }
        int32 const on = BotPullApproach::FirstOnSegment({ from.x, from.y }, { target->GetPositionX(), target->GetPositionY() }, waiting);
        if (on >= 0)
            carryBlocker = waitingCreatures[on];
    }
    if (carryBlocker && !gather && BotCarryOrders::Defer(run, tank, target, carryBlocker))
        return EndPlan(board, tank, run, now, "carry_blocked", OrderState::Cancelled, Reason::OtherOrder, nullptr);
    // No way round: a walking creature in the way may walk off, so the puller holds; a creature that stands is walked
    // past straight, as the pull would without a plan.
    bool const holdNow = replan && !way.Found && (way.Roamer || carryBlocker);
    // While the drawn creatures fight the puller it does not stand and wait for a way round while another pack can be drawn:
    // the leg goes to the gather's end once (a walking creature in the way may have walked off by then). When only deferred
    // legs are left the puller holds for the way to open, bounded as before.
    bool anotherLeg = false;
    for (std::size_t i = run.Pull.WalkLegIdx + 1; i < run.Pull.WalkLegs.size() && !anotherLeg; ++i)
        anotherLeg = !run.Pull.WalkLegs[i].Deferred;
    if (gather && holdNow && tank->IsInCombat() && !leg.Deferred && anotherLeg)
    {
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "defer").UInt("chain", run.Chain.ChainId)
            .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
            .UInt("leg", run.Pull.WalkLegIdx).UInt("members", leg.Members.size()).Str("tried", way.Tried)
            .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        CloseOrder(board, run, OrderState::Missed, Reason::Range, now);
        run.Pull.WalkHoldSinceMs = 0;
        run.Pull.WalkCheckMs = 0;
        WalkLeg moved = std::move(leg);
        moved.Deferred = true;
        moved.Waypoints.clear();
        run.Pull.WalkLegs.erase(run.Pull.WalkLegs.begin() + run.Pull.WalkLegIdx);
        run.Pull.WalkLegs.push_back(std::move(moved));
        return;
    }
    if (replan)
    {
        std::vector<BotPullApproach::WalkPoint> const want = way.Found ? way.Waypoints : std::vector<BotPullApproach::WalkPoint>();
        if (order && order->Walk.Hold == holdNow && want.size() == ahead.size())
        {
            // The walk in progress already is this way: re-issued only when the way changed.
            bool same = true;
            for (std::size_t i = 0; i < ahead.size() && same; ++i)
                same = std::hypot(ahead[i].X - want[i].X, ahead[i].Y - want[i].Y) < 2.0f;
            if (same)
                return;
        }
        LegRow(tank, run, run.Pull.WalkLegIdx, target, from, world, way, way.Found ? "detour" : holdNow ? "blocked" : "blocked_straight",
            order ? "walking" : "leg_start");
        leg.Replanned = true;
        CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
        order = nullptr;
        ahead = want;
    }

    Order fresh;
    fresh.Kind = OrderKind::PullWalk;
    fresh.Bot = tank->GetGUID();
    fresh.BotName = tank->GetName();
    fresh.Party = run.Group;
    fresh.Target = leg.Target;
    fresh.TargetEntry = leg.Entry;
    fresh.Walk.PullN = run.Pulls;
    fresh.Walk.Leg = run.Pull.WalkLegIdx;
    fresh.Walk.Legs = uint32(run.Pull.WalkLegs.size());
    fresh.Walk.Waypoints = ahead;
    fresh.Walk.Open = !gather;
    fresh.Walk.Hold = holdNow;
    if (fresh.Walk.Hold)
    {
        fresh.Walk.Waypoints.clear();
        if (!run.Pull.WalkHoldSinceMs)
            run.Pull.WalkHoldSinceMs = now ? now : 1;
    }
    else
        run.Pull.WalkHoldSinceMs = 0;
    if (gather)
    {
        run.Chain.ChainTarget = leg.Target;
        run.Chain.ChainTargetSinceMs = now ? now : 1;
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "target").UInt("chain", run.Chain.ChainId)
            .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
            .Int("order", int64(run.Pull.WalkLegIdx)).Real("distance", tank->GetExactDist(target))
            .UInt("waypoints_n", fresh.Walk.Waypoints.size()).Bool("hold", fresh.Walk.Hold)
            .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    }
    run.Pull.WalkOrder = board.Issue(std::move(fresh), now).Id;
}

void BotPullApproachOrders::Ask(Run& run, Creature* head, bool chainAllowed, uint32 now)
{
    ClearPlan(run);
    if (!head)
        return;
    run.Pull.Walk = WalkPlanState::Asked;
    run.Pull.WalkAskedMs = now ? now : 1;
    run.Pull.WalkHead = head->GetGUID();
    run.Pull.WalkChainAllowed = chainAllowed;
}

void BotPullApproachOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    BotOrder::Board& board = controller.OrderBoard();
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run* const runPtr = controller.FindRun(groupGuid);
        if (!runPtr)
            continue;
        Run& run = *runPtr;
        if (map->GetId() != run.MapId)
            continue;
        Player* const tank = ObjectAccessor::GetPlayer(map, run.Tank);
        if (tank && tank->IsAlive() && !run.Wipe && !run.Ending)
        {
            StandPackRow(controller, tank, run);
            // The stand lane every controller tick of the stand, unless a mechanic's move holds the tank's feet (the
            // walk's Execute and the melee posture reach it only in part of the stand).
            BotAI* const ai = dynamic_cast<BotAI*>(tank->GetAI());
            MoveOwner const held = ai ? ai->MoveOwnerLive() : MoveOwner::None;
            bool const mechanic = held != MoveOwner::None && held != MoveOwner::Run && held != MoveOwner::Assist && held != MoveOwner::FaceHold
                && held != MoveOwner::Stand && held != MoveOwner::Follow && held != MoveOwner::Kick;
            if (run.Chain.StandAtMs && !mechanic && tank->GetMap() == map)
                Stand(controller, tank, run, "controller");
            else if (run.Chain.StandAtMs && mechanic)
                if (auto it = controller.TankState().StandStep.find(tank->GetGUID()); it != controller.TankState().StandStep.end()
                    && it->second.ChainId == run.Chain.ChainId)
                    it->second.Gate = MoveOwnerName(held);
        }
        // An order of an earlier plan (a new pull asked over it) closes.
        for (Order const& view : std::as_const(board).Of(OrderKind::PullWalk))
            if (view.Party == run.Group && view.Id != run.Pull.WalkOrder && BotOrder::IsOpen(view.State))
                board.SetState(*board.Find(view.Id), OrderState::Cancelled, Reason::OtherOrder, now);
        Order const* const open = OpenOrder(board, run.Pull.WalkOrder);
        if (run.Pull.Walk == WalkPlanState::None)
        {
            if (open)
                CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
            continue;
        }
        if (!tank || !tank->IsAlive() || run.Wipe || run.Ending || run.Pack.empty())
        {
            // The puller's prelude ends a gather in progress (`ChainEnd`) for the same reasons.
            EndPlan(board, tank, run, now, !tank || !tank->IsAlive() ? "tank_dead" : run.Wipe ? "wipe" : run.Ending ? "ending" : "pack_gone",
                OrderState::Cancelled, Reason::CasterDead, nullptr);
            continue;
        }
        if (open && open->Bot != tank->GetGUID())
            CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
        if (run.Pull.Walk == WalkPlanState::Asked)
            MakePlan(controller, tank, run, now);
        if (run.Pull.Walk == WalkPlanState::Planned)
            Advance(board, tank, run, now);
    }

    if (board.HasChanges())
        BotOrder::EmitChanges(board, map);
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::PullWalk && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
}

/// A `Party` stand's members while the tank draws: the wait point walks up the tank's trail to its point nearest the stand
/// that is clear, far enough behind the tank and out of reach of the drawn creatures and the stand's own pack, and moves to
/// the stand once the tank turns back to draw that pack.
void BotPullApproachOrders::PartyApproach(Player* bot, Run& run, uint32 now)
{
    if (run.Chain.ChainTrail.empty())
    {
        run.Chain.ChainTrail.emplace_back(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWaitIdx = 0;
        run.Chain.ChainWaitMs = 0;
    }
    if (bot->GetExactDist2d(run.Chain.ChainTrail.back()) >= BOT_DUNGEON_CHAIN_TRAIL_STEP_YD)
        run.Chain.ChainTrail.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    if (run.Chain.ChainWaitMs && getMSTimeDiff(run.Chain.ChainWaitMs, now) < BOT_DUNGEON_CHAIN_WAIT_PICK_MS)
        return;
    run.Chain.ChainWaitMs = now ? now : 1;
    if (run.Chain.ChainWait.GetExactDist2d(run.Chain.StandPos) < 0.5f)
        return;

    Group* const group = bot->GetGroup();
    // The stand's own pack (the puller's last legs, `StandOwn`): the members take the stand once the puller turns back to
    // draw it; until then they keep out of its reach.
    std::vector<Creature const*> ownLeft;
    bool turning = false;
    for (std::size_t i = 0; i < run.Pull.WalkLegs.size(); ++i)
    {
        auto const& leg = run.Pull.WalkLegs[i];
        if (!leg.StandOwn)
            continue;
        turning = turning || i == run.Pull.WalkLegIdx;
        auto const note = [&](ObjectGuid const& guid)
        {
            if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive()
                && !BotDungeonMgr::FightsParty(creature, group))
                ownLeft.push_back(creature);
        };
        note(leg.Target);
        for (ObjectGuid const& guid : leg.Members)
            note(guid);
    }
    if (turning)
    {
        run.Chain.ChainWait = run.Chain.StandPos;
        RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "stand_turn").UInt("chain", run.Chain.ChainId)
            .Real("tank_yd", bot->GetExactDist2d(run.Chain.StandPos)).UInt("own_left", uint32(ownLeft.size()))
            .Real("tank_hp_pct", bot->GetHealthPct())
            .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).Emit();
        return;
    }

    // The creatures the puller draws chase it along its trail: the members' point keeps out of their reach.
    std::vector<Creature const*> drawn;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive()
            && BotDungeonMgr::FightsParty(creature, group))
            drawn.push_back(creature);
    auto const keeps = [&](Position const& point)
    {
        for (Creature const* const creature : ownLeft)
            if (creature->GetExactDist2d(point) < CHAIN_OWN_KEEP_YD)
                return false;
        for (Creature const* const creature : drawn)
            if (creature->GetExactDist2d(point) < CHAIN_DRAWN_KEEP_YD)
                return false;
        return sBotDungeonMgr->ChainPointClear(bot, run, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());
    };
    float best = run.Chain.ChainWait.GetExactDist2d(run.Chain.StandPos) - BOT_DUNGEON_CHAIN_TRAIL_STEP_YD;
    int32 chosen = -1;
    for (size_t i = run.Chain.ChainWaitIdx + 1; i < run.Chain.ChainTrail.size(); ++i)
    {
        Position const& point = run.Chain.ChainTrail[i];
        float const standYd = point.GetExactDist2d(run.Chain.StandPos);
        if (standYd >= best || bot->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_TRAIL_BACK_YD || !keeps(point))
            continue;
        best = standYd;
        chosen = int32(i);
    }
    if (chosen < 0)
        return;
    run.Chain.ChainWait = run.Chain.ChainTrail[chosen];
    run.Chain.ChainWaitIdx = uint32(chosen);
    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "party_approach").UInt("chain", run.Chain.ChainId)
        .Real("x", run.Chain.ChainWait.GetPositionX()).Real("y", run.Chain.ChainWait.GetPositionY()).Real("stand_yd", best)
        .Real("tank_yd", bot->GetExactDist2d(run.Chain.ChainWait)).UInt("trail_idx", uint32(chosen))
        .UInt("own_left", uint32(ownLeft.size())).UInt("drawn", uint32(drawn.size()))
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).Emit();
}

bool BotPullApproachOrders::PackStacked(Player* bot, float yd, float pct)
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return true;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return true;

    BotDungeonMgr::Run const& r = *entry;
    if (r.MapId != bot->GetMapId() || !r.Pull.WalkGather || !r.Chain.ChainGathering)
        return true;
    if (!r.Pull.WalkCollapseMs)
        return false;
    Player* const tank = r.Tank.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(*bot, r.Tank);
    if (!tank || !tank->IsAlive() || tank->GetMap() != bot->GetMap())
        return true;
    Group const* const group = bot->GetGroup();
    uint32 fighting = 0, near = 0;
    for (ObjectGuid const& guid : r.Pack)
    {
        Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
        if (!creature || !creature->IsAlive() || !BotDungeonMgr::FightsParty(creature, group))
            continue;
        ++fighting;
        if (tank->GetExactDist2d(creature) <= yd)
            ++near;
    }
    return !fighting || float(near) * 100.0f >= pct * float(fighting);
}

uint32 BotPullApproachOrders::StandWalkMs(Player* bot)
{
    if (sBotDungeonMgr->PullGatherPhase(bot) != 1)
        return 0;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return 0;

    BotDungeonMgr::Run const& r = *entry;
    if (r.Chain.StandKind != BotDungeonMgr::ChainStandKind::Party)
        return 0;
    float const speed = std::max(1.0f, bot->GetSpeed(MOVE_RUN));
    return uint32(bot->GetExactDist2d(r.Chain.StandPos) / speed * 1000.0f);
}

namespace
{
    /// The stand lane runs over a chained gather's stand's first `STAND_LANE_MS` (the `stand_pack` row with it).
    constexpr uint32 STAND_LANE_MS = 60000;
    constexpr uint32 STAND_PACK_ROW_MS = 500;
    constexpr float STAND_PACK_NEAR_YD = 8.0f;
    constexpr std::size_t STAND_PACK_FAR_LISTED = 5;
    /// The creatures fighting the party within this of the tank are the stand's (a farther one is another fight).
    constexpr float STAND_SCAN_YD = 60.0f;
    /// Compaction: while a creature coming to the tank stands farther than `STAND_COMPACT_NEAR_YD`, or the coming creatures'
    /// spread round their centroid is above `STAND_COMPACT_SPREAD_YD`, the tank takes a `STAND_STEP_YD` side or back step at
    /// `STAND_STEP_SPEED` every `STAND_STEP_GAP_MS` (the reference Brewmaster: 2.1 yd/s at its stand, 51% of its moving samples
    /// strafing and 44% backing, about 7 yd net in 7 s), within `STAND_DRIFT_YD` of where the stand began, over the stand's first
    /// `STAND_COMPACT_MS`.
    constexpr float STAND_COMPACT_NEAR_YD = 5.0f;
    /// A coming creature farther than this is still walking in: the steps do not wait for it.
    constexpr float STAND_STRAGGLER_YD = 15.0f;
    constexpr float STAND_COMPACT_SPREAD_YD = 3.0f;
    constexpr float STAND_STEP_YD = 2.0f;
    constexpr float STAND_STEP_SPEED = 3.0f;
    constexpr uint32 STAND_STEP_GAP_MS = 1000;
    constexpr uint32 STAND_STEP_MAX_MS = 2000;
    constexpr uint32 STAND_STEP_START_MS = 300;
    constexpr float STAND_DRIFT_YD = 10.0f;
    constexpr uint32 STAND_COMPACT_MS = 25000;
    /// The stack point: an immobile creature fighting the party (a kill-first summon such as Starvation Effigy, a rooted one)
    /// within `STAND_ANCHOR_YD` of the tank, or a caster standing still `STAND_CASTER_STILL_MS` at `STAND_CASTER_MIN_YD` to
    /// `STAND_CASTER_MAX_YD` from it, is where the tank takes the pack: it walks there in steps of `STAND_STACK_STEP_YD` at
    /// `STAND_STACK_SPEED`, facing the pack, and holds within `STAND_ANCHOR_REACH_YD` of the immobile creature (the reference
    /// Brewmaster walks its pack onto the Effigy at 2-5 yd/s and holds 2.2 yd from it) or `STAND_CASTER_REACH_YD` of the
    /// caster. A walk ends after `STAND_ANCHOR_MAX_MS`.
    constexpr float STAND_ANCHOR_YD = 30.0f;
    constexpr float STAND_ANCHOR_REACH_YD = 2.5f;
    constexpr float STAND_ANCHOR_DRIFT_YD = 4.0f;
    constexpr float STAND_CASTER_MIN_YD = 8.0f;
    constexpr float STAND_CASTER_MAX_YD = 25.0f;
    constexpr float STAND_CASTER_REACH_YD = 5.0f;
    constexpr uint32 STAND_CASTER_STILL_MS = 2000;
    constexpr float STAND_STACK_STEP_YD = 3.0f;
    constexpr float STAND_STACK_SPEED = 4.0f;
    constexpr uint32 STAND_ANCHOR_MAX_MS = 12000;
    /// A lasting ground area under the tank (Rotten Ground) is stepped out of to the spot out of every ground area, at
    /// `STAND_GROUND_RINGS_YD` from the tank, nearest the stack point (the stand's origin when none), facing the pack: a
    /// backpedal at `STAND_GROUND_SPEED`, a side or forward step at the run speed; with no spot out of every area, to the spot
    /// in the fewest of them.
    constexpr float STAND_GROUND_RINGS_YD[] = { 2.5f, 4.0f, 5.5f, 7.0f, 9.0f };
    constexpr float STAND_GROUND_SPEED = 4.5f;
    /// A step's end stays within this of the party's healer, in its sight.
    constexpr float STAND_HEALER_YD = 30.0f;
    /// The lane holds the tank (no chase) while a creature that walks fights the party within this of it.
    constexpr float STAND_HOLD_YD = 10.0f;

    enum class StandUnitKind : uint8 { Coming, StandOff, Immobile, Held };

    struct StandUnit
    {
        Creature* C = nullptr;
        float Yd = 0.0f;
        StandUnitKind Kind = StandUnitKind::Coming;
    };

    char StandKindChar(StandUnitKind kind)
    {
        switch (kind)
        {
            case StandUnitKind::Coming: return 'c';
            case StandUnitKind::StandOff: return 'o';
            case StandUnitKind::Immobile: return 'i';
            case StandUnitKind::Held: return 'h';
        }
        return '?';
    }

    /// Whether \a creature never walks to the party: a totem, or a kill-first creature (the guide's summons that cast where
    /// they stand) that is not moving. A creature a member's root holds is held, not immobile: it walks again when it ends.
    bool StandImmobile(Player const* tank, Creature const* creature)
    {
        return creature->IsTotem() || (BotInstanceController::IsKillFirst(tank->GetMapId(), creature->GetEntry()) && !creature->isMoving());
    }

    /// The living creatures fighting the party round the tank at its stand: the run's pack and the creatures holding the tank
    /// on their threat list (a summon such as Starvation Effigy is no pack creature), each with its kind: coming to the tank,
    /// standing off (still for `STAND_CASTER_STILL_MS` beyond `STAND_PACK_NEAR_YD`), immobile, or held (stunned, feared).
    std::vector<StandUnit> StandUnits(Player* tank, Run const& run, BotTankOrders::StandStepState& state, uint32 now)
    {
        Group const* const group = tank->GetGroup();
        std::vector<StandUnit> units;
        auto const add = [&](Creature* creature)
        {
            if (!creature || !creature->IsAlive() || !creature->IsInWorld() || creature->GetMap() != tank->GetMap()
                || std::any_of(units.begin(), units.end(), [creature](StandUnit const& u) { return u.C == creature; })
                || !BotDungeonMgr::FightsParty(creature, group))
                return;
            float const yd = tank->GetExactDist2d(creature);
            if (yd > STAND_SCAN_YD)
                return;
            StandUnit unit{ creature, yd, StandUnitKind::Coming };
            if (StandImmobile(tank, creature))
                unit.Kind = StandUnitKind::Immobile;
            else if (creature->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_ROOT))
                unit.Kind = StandUnitKind::Held;
            else if (yd > STAND_PACK_NEAR_YD && !creature->isMoving())
            {
                auto const [it, fresh] = state.StillSince.try_emplace(creature->GetGUID(), now ? now : 1);
                if (!fresh && getMSTimeDiff(it->second, now) >= STAND_CASTER_STILL_MS)
                    unit.Kind = StandUnitKind::StandOff;
            }
            if (unit.Kind != StandUnitKind::StandOff && (creature->isMoving() || yd <= STAND_PACK_NEAR_YD))
                state.StillSince.erase(creature->GetGUID());
            units.push_back(unit);
        };
        for (ObjectGuid const& guid : run.Pack)
            add(ObjectAccessor::GetCreature(*tank, guid));
        for (auto const& [guid, reference] : tank->GetThreatManager().GetThreatenedByMeList())
            add(reference->GetOwner());
        return units;
    }

    /// The centroid of the units \a pick takes, and their mean distance to it; false when it takes none.
    template <typename Pick>
    bool StandCentroid(std::vector<StandUnit> const& units, Pick pick, float& cx, float& cy, float& spread)
    {
        cx = cy = spread = 0.0f;
        uint32 n = 0;
        for (StandUnit const& u : units)
            if (pick(u))
            {
                cx += u.C->GetPositionX();
                cy += u.C->GetPositionY();
                ++n;
            }
        if (!n)
            return false;
        cx /= float(n);
        cy /= float(n);
        for (StandUnit const& u : units)
            if (pick(u))
                spread += std::hypot(u.C->GetPositionX() - cx, u.C->GetPositionY() - cy);
        spread /= float(n);
        return true;
    }

    /// The party's living healer other than \a tank, or null.
    Player* StandHealer(Player* tank)
    {
        Group* const group = tank->GetGroup();
        if (!group)
            return nullptr;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member != tank && member->IsAlive()
                && member->GetMap() == tank->GetMap() && sBotRotationMgr->IsPartyHealer(member))
                return member;
        return nullptr;
    }

    /// Whether the tank may step to (\a x, \a y, \a z): the ground there is the tank's floor and in its sight, outside every
    /// ground area round it, within `STAND_HEALER_YD` of the healer and in its sight, and clear of every creature not
    /// fighting the party.
    /// Why a step spot was refused (`StandSpotSafe`), counted for the lane's `compact_none` row.
    struct StandRefusals
    {
        uint32 Ground = 0, Hazard = 0, Healer = 0, Unengaged = 0, Drift = 0;
    };

    template <typename Clear>
    bool StandSpotSafe(Player* tank, Clear const& clear, Player const* healer, std::vector<BotHazard::Hazard> const& hazards,
        float x, float y, float& z, StandRefusals* why = nullptr)
    {
        StandRefusals none;
        StandRefusals& out = why ? *why : none;
        z = tank->GetPositionZ();
        tank->UpdateAllowedPositionZ(x, y, z);
        if (std::fabs(z - tank->GetPositionZ()) > 2.5f || !tank->IsWithinLOS(x, y, z + 1.0f))
        {
            ++out.Ground;
            return false;
        }
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!hazard.Source || hazard.Frontal || (!hazard.HasPoint && hazard.Source->ToUnit()))
                continue;
            float hx = 0.0f, hy = 0.0f;
            BotHazard::GetCentre(hazard, hx, hy);
            if (std::hypot(x - hx, y - hy) <= hazard.Radius + tank->GetCombatReach() + 0.5f)
            {
                ++out.Hazard;
                return false;
            }
        }
        // The healer's reach: within `STAND_HEALER_YD`, or no farther than the tank stands now; in its sight.
        if (healer && ((healer->GetExactDist2d(x, y) > STAND_HEALER_YD && healer->GetExactDist2d(x, y) > healer->GetExactDist2d(tank) + 0.5f)
            || !healer->GetMap()->isInLineOfSight(healer->GetPhaseShift(), healer->GetPositionX(), healer->GetPositionY(),
                healer->GetPositionZ() + 1.5f, x, y, z + 1.5f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)))
        {
            ++out.Healer;
            return false;
        }
        if (!clear(x, y, z))
        {
            ++out.Unengaged;
            return false;
        }
        return true;
    }

    /// The tank's step to (\a x, \a y, \a z) at \a speed, facing \a facing throughout: a side step or a backpedal when the
    /// step leads away from where it faces.
    bool StandLaunchStep(Player* tank, float x, float y, float z, float facing, float speed)
    {
        if (!BotAI::MayMoveBot(tank, MoveOwner::Run, "stand_step"))
            return false;
        // The step holds the tank's feet for its length as the posture's stand: the engage chase and the facing hold's
        // restored chase (which outrank the run's moves) would replace the point move on the next tick.
        if (BotAI* const ai = dynamic_cast<BotAI*>(tank->GetAI()))
            ai->ClaimMove(MoveOwner::Stand, "stand_step", getMSTime() + uint32(tank->GetExactDist2d(x, y) / speed * 1000.0f) + 200);
        float const angle = Position::NormalizeOrientation(facing);
        tank->SetOrientation(angle);
        tank->GetMotionMaster()->LaunchMoveSpline([x, y, z, angle, speed](Movement::MoveSplineInit& init)
        {
            init.MoveTo(x, y, z, true);
            init.SetOrientationFixed(true);
            init.SetFacing(angle);
            init.SetVelocity(speed);
        }, 0, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
        return true;
    }
}

void BotPullApproachOrders::StandPackRow(BotInstanceController& controller, Player* tank, Run& run)
{
    if ((!run.Chain.StandAtMs && !run.Chain.ChainGathering) || run.Pack.empty())
        return;
    uint32 const now = getMSTime();
    BotTankOrders::StandStepState& state = controller.TankState().StandStep[tank->GetGUID()];
    if (state.ChainId != run.Chain.ChainId)
        state = BotTankOrders::StandStepState{ run.Chain.ChainId };
    // the gather's walk (negative seconds, from the chain's start) and the stand's first 60 s
    int32 const since = run.Chain.StandAtMs ? int32(getMSTimeDiff(run.Chain.StandAtMs, now)) : -int32(getMSTimeDiff(run.Chain.ChainStartMs, now));
    if (since > int32(STAND_LANE_MS) || (state.RowMs && getMSTimeDiff(state.RowMs, now) < STAND_PACK_ROW_MS))
        return;
    state.RowMs = now ? now : 1;
    std::vector<StandUnit> units = StandUnits(tank, run, state, now);
    if (units.empty())
        return;
    float cx = 0.0f, cy = 0.0f, spread = 0.0f;
    StandCentroid(units, [](StandUnit const& u) { return u.Kind != StandUnitKind::Immobile; }, cx, cy, spread);
    uint32 near = 0, onTank = 0;
    for (StandUnit const& u : units)
    {
        near += u.Yd <= STAND_PACK_NEAR_YD ? 1 : 0;
        onTank += u.C->GetVictim() == tank ? 1 : 0;
    }
    std::sort(units.begin(), units.end(), [](StandUnit const& a, StandUnit const& b) { return a.Yd > b.Yd; });
    std::ostringstream list;
    for (StandUnit const& u : units)
        list << (list.tellp() > 0 ? ";" : "") << u.C->GetEntry() << ":" << int32(u.C->GetPositionX() * 10.0f) / 10.0f << ":"
             << int32(u.C->GetPositionY() * 10.0f) / 10.0f << ":" << int32(u.C->GetHealthPct()) << ":" << StandKindChar(u.Kind);
    std::ostringstream far;
    std::size_t listed = 0;
    for (StandUnit const& u : units)
    {
        if (u.Yd <= STAND_PACK_NEAR_YD || listed >= STAND_PACK_FAR_LISTED)
            break;
        Unit const* const victim = u.C->GetVictim();
        Spell const* const casting = u.C->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        far << (listed ? ";" : "") << u.C->GetEntry() << ":" << int32(u.Yd) << ":" << (casting ? casting->GetSpellInfo()->Id : 0) << ":"
            << (!victim ? "none" : victim == tank ? "tank" : victim->GetName()) << ":"
            << (u.Kind == StandUnitKind::Held ? "held" : u.C->isMoving() ? "moving" : "still") << ":"
            << uint32(u.C->GetMotionMaster()->GetCurrentMovementGeneratorType()) << ":" << StandKindChar(u.Kind) << ":"
            << (u.C->GetCurrentSpell(CURRENT_CHANNELED_SPELL) ? u.C->GetCurrentSpell(CURRENT_CHANNELED_SPELL)->GetSpellInfo()->Id : 0) << ":"
            << (u.C->CanNotReachTarget() ? 1 : 0);
        ++listed;
    }
    RunRow("pull", "stand_pack", tank, run.Group, run.InstanceId).UInt("chain", run.Chain.ChainId).Real("s", since / 1000.0)
        .UInt("fighting", uint32(units.size())).UInt("near", near).UInt("on_tank", onTank).Real("spread_yd", spread)
        .Real("far_yd", units.front().Yd).Bool("tank_moving", tank->isMoving()).Real("tank_hp_pct", tank->GetHealthPct())
        .Str("far", far.str()).Real("tank_x", tank->GetPositionX()).Real("tank_y", tank->GetPositionY())
        .Real("tank_o", tank->GetOrientation()).Bool("stand", run.Chain.StandAtMs != 0).Str("units", list.str())
        .Str("step", state.StepWhy).Str("anchor", state.Anchor.IsEmpty() ? "" : state.AnchorWhy)
        .Real("stack_x", state.Anchor.IsEmpty() ? 0.0f : state.StackPoint.GetPositionX())
        .Real("stack_y", state.Anchor.IsEmpty() ? 0.0f : state.StackPoint.GetPositionY())
        .Str("gate", state.Gate).Str("lane_src", state.LaneSrc).UInt("steps", state.Steps).UInt("cuts", state.Cuts)
        .UInt("ground_steps", state.GroundSteps).Bool("in_ground", [&]()
        {
            std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
            return std::any_of(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
            {
                float hx = 0.0f, hy = 0.0f;
                BotHazard::GetCentre(hazard, hx, hy);
                return StandGround(hazard) && tank->GetExactDist2d(hx, hy) <= hazard.Radius + tank->GetCombatReach();
            });
        }())
        .Int("posture_age_ms", state.PostureMs ? int32(getMSTimeDiff(state.PostureMs, now)) : -1).Int("lane_age_ms", state.LaneMs ? int32(getMSTimeDiff(state.LaneMs, now)) : -1)
        .UInt("tank_cast", tank->GetCurrentSpell(CURRENT_GENERIC_SPELL) ? tank->GetCurrentSpell(CURRENT_GENERIC_SPELL)->GetSpellInfo()->Id : 0)
        .UInt("tank_channel", tank->GetCurrentSpell(CURRENT_CHANNELED_SPELL) ? tank->GetCurrentSpell(CURRENT_CHANNELED_SPELL)->GetSpellInfo()->Id : 0)
        .Bool("cast_holds", tank->IsMovementPreventedByCasting())
        .UInt("tank_motion", uint32(tank->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE))).Emit();
}

bool BotPullApproachOrders::Stand(BotInstanceController& controller, Player* tank, Run& run, char const* source)
{
    // The stand's start is set only for a chain with a stand and cleared when the next chain begins; the chain's end (the
    // pack collapsed, the walk's order closed) clears the stand's kind but not the lane, which runs while the party fights
    // the gathered pack.
    if (!run.Chain.StandAtMs || !tank->IsAlive())
        return false;
    uint32 const now = getMSTime();
    uint32 const standMs = getMSTimeDiff(run.Chain.StandAtMs, now);
    if (standMs > STAND_LANE_MS)
        return false;
    BotTankOrders::StandStepState& state = controller.TankState().StandStep[tank->GetGUID()];
    if (state.ChainId != run.Chain.ChainId)
        state = BotTankOrders::StandStepState{ run.Chain.ChainId };
    if (!run.Chain.ChainGathering && !run.Chain.ChainFighting)
    {
        state.Gate = "chain_over";
        return false;
    }
    if (tank->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING) || tank->GetVehicle())
    {
        state.Gate = "tank_held";
        return false;
    }
    if (!state.OriginSet)
    {
        state.Origin = tank->GetPosition();
        state.OriginSet = true;
    }
    state.LaneMs = now ? now : 1;
    state.LaneSrc = source;
    MotionMaster* const motion = tank->GetMotionMaster();
    std::vector<StandUnit> const units = StandUnits(tank, run, state, now);

    // A lasting ground area the tank stands in, and whether a spot is in one.
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
    auto const groundAt = [&](float x, float y)
    {
        return std::any_of(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
        {
            if (!StandGround(hazard))
                return false;
            float hx = 0.0f, hy = 0.0f;
            BotHazard::GetCentre(hazard, hx, hy);
            return std::hypot(x - hx, y - hy) <= hazard.Radius + tank->GetCombatReach();
        });
    };
    bool const inGround = groundAt(tank->GetPositionX(), tank->GetPositionY());

    // A step in flight runs to its end, unless the tank stands in ground and the step ends in it too.
    if (state.Stepping && inGround && groundAt(state.StepSpot.GetPositionX(), state.StepSpot.GetPositionY()))
        state.Stepping = false;
    if (state.Stepping)
    {
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        // A spline launched this tick starts moving at the motion master's next update.
        if (active == POINT_MOTION_TYPE && (tank->isMoving() || getMSTimeDiff(state.StepMs, now) < STAND_STEP_START_MS)
            && getMSTimeDiff(state.StepMs, now) < STAND_STEP_MAX_MS)
        {
            state.Gate = "stepping";
            return true;
        }
        state.Stepping = false;
        // A step another mover replaced before it reached its spot.
        if (float const left = tank->GetExactDist2d(state.StepSpot); left > 0.75f)
        {
            ++state.Cuts;
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "step_cut").UInt("chain", run.Chain.ChainId)
                .UInt("motion", uint32(active)).Bool("moving", tank->isMoving()).Real("left_yd", left)
                .UInt("ms", getMSTimeDiff(state.StepMs, now)).Str("kind", state.StepWhy).Real("seconds", standMs / 1000.0).Emit();
        }
    }

    auto const row = [&](char const* result, Creature const* creature, float x, float y)
    {
        RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", result).UInt("chain", run.Chain.ChainId)
            .UInt("entry", creature ? creature->GetEntry() : 0).Real("creature_yd", creature ? tank->GetExactDist2d(creature) : 0.0f)
            .Real("x", x).Real("y", y).Real("origin_yd", tank->GetExactDist2d(state.Origin)).UInt("steps", state.Steps)
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", standMs / 1000.0).Emit();
    };

    // The stack point: an immobile creature that appeared within reach (each picked once), else a caster standing off.
    Creature* anchor = state.Anchor.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, state.Anchor);
    if (anchor && (!anchor->IsAlive() || getMSTimeDiff(state.AnchorMs, now) >= STAND_ANCHOR_MAX_MS
        || (std::string_view(state.AnchorWhy) == "caster" && tank->GetExactDist2d(anchor) <= STAND_CASTER_REACH_YD)))
    {
        row("stack_end", anchor, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY());
        anchor = nullptr;
        state.Anchor = ObjectGuid::Empty;
    }
    if (!anchor)
    {
        Creature* pick = nullptr;
        char const* why = "";
        for (StandUnit const& u : units)
            if (u.Kind == StandUnitKind::Immobile && u.Yd <= STAND_ANCHOR_YD && !state.AnchorsDone.count(u.C->GetGUID())
                && (!pick || u.Yd < tank->GetExactDist2d(pick)))
            {
                pick = u.C;
                why = "immobile";
            }
        if (!pick)
            for (StandUnit const& u : units)
                if (u.Kind == StandUnitKind::StandOff && u.Yd >= STAND_CASTER_MIN_YD && u.Yd <= STAND_CASTER_MAX_YD
                    && u.C->GetVictim() == tank && !state.AnchorsDone.count(u.C->GetGUID()) && tank->IsWithinLOSInMap(u.C)
                    && (!pick || u.Yd < tank->GetExactDist2d(pick)))
                {
                    pick = u.C;
                    why = "caster";
                }
        if (pick)
        {
            anchor = pick;
            state.Anchor = pick->GetGUID();
            state.AnchorWhy = why;
            state.AnchorMs = now ? now : 1;
            state.AnchorsDone.insert(pick->GetGUID());
            state.AnchorArrived = false;
            float const reach = std::string_view(why) == "immobile" ? STAND_ANCHOR_REACH_YD : STAND_CASTER_REACH_YD;
            float const toTank = pick->GetAbsoluteAngle(tank);
            state.StackPoint.Relocate(pick->GetPositionX() + std::cos(toTank) * reach, pick->GetPositionY() + std::sin(toTank) * reach,
                pick->GetPositionZ());
            row(std::string_view(why) == "immobile" ? "stack_immobile" : "stack_caster", pick, state.StackPoint.GetPositionX(),
                state.StackPoint.GetPositionY());
        }
    }

    // The pack the tank faces: the coming and held creatures within the hold reach (the stack point's creature when none).
    float cx = 0.0f, cy = 0.0f, spread = 0.0f;
    bool const pack = StandCentroid(units, [](StandUnit const& u)
        { return (u.Kind == StandUnitKind::Coming || u.Kind == StandUnitKind::Held) && u.Yd <= STAND_HOLD_YD; }, cx, cy, spread);
    bool const owns = pack || anchor;
    if (inGround)
    {
        // Out of the ground to the spot nearest the stack point (the stand's origin when none), the pack kept in front.
        float const facing = pack && std::hypot(cx - tank->GetPositionX(), cy - tank->GetPositionY()) > 0.5f
            ? tank->GetAbsoluteAngle(cx, cy) : anchor ? tank->GetAbsoluteAngle(anchor)
            : tank->GetVictim() ? tank->GetAbsoluteAngle(tank->GetVictim()) : tank->GetOrientation();
        Position const& goal = anchor ? state.StackPoint : state.Origin;
        Player* const healer = StandHealer(tank);
        Creature* hereNearest = nullptr;
        float hereMargin = 0.0f;
        bool const hereClear = sBotDungeonMgr->ClearOfUnengaged(tank, run, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(),
            hereNearest, hereMargin);
        auto const clear = [&](float x, float y, float z)
        {
            Creature* nearest = nullptr;
            float margin = 0.0f;
            return sBotDungeonMgr->ClearOfUnengaged(tank, run, x, y, z, nearest, margin) || (!hereClear && margin >= hereMargin);
        };
        StandRefusals refused;
        float best = -std::numeric_limits<float>::max();
        float tx = 0.0f, ty = 0.0f, tz = 0.0f;
        for (float const ring : STAND_GROUND_RINGS_YD)
            for (uint32 k = 0; k < 16; ++k)
            {
                float const angle = float(k) * float(M_PI) / 8.0f;
                float const dx = std::cos(angle), dy = std::sin(angle);
                float const x = tank->GetPositionX() + dx * ring;
                float const y = tank->GetPositionY() + dy * ring;
                // The pack stays in front: a step through it costs as much as its length again.
                float const through = pack ? std::max(0.0f, dx * std::cos(facing) + dy * std::sin(facing)) * ring : 0.0f;
                float const score = -ring - 0.5f * goal.GetExactDist2d(x, y) - through;
                if (score <= best)
                    continue;
                float z = 0.0f;
                if (!StandSpotSafe(tank, clear, healer, hazards, x, y, z, &refused))
                    continue;
                best = score;
                tx = x, ty = y, tz = z;
            }
        // No spot out of every area: the spot in the fewest of them, fewer than here.
        if (best == -std::numeric_limits<float>::max())
        {
            auto const groundCount = [&](float x, float y)
            {
                uint32 n = 0;
                for (BotHazard::Hazard const& hazard : hazards)
                {
                    if (!StandGround(hazard))
                        continue;
                    float hx = 0.0f, hy = 0.0f;
                    BotHazard::GetCentre(hazard, hx, hy);
                    n += std::hypot(x - hx, y - hy) <= hazard.Radius + tank->GetCombatReach() ? 1 : 0;
                }
                return n;
            };
            uint32 const here = groundCount(tank->GetPositionX(), tank->GetPositionY());
            std::vector<BotHazard::Hazard> const none;
            for (float const ring : STAND_GROUND_RINGS_YD)
                for (uint32 k = 0; k < 16; ++k)
                {
                    float const angle = float(k) * float(M_PI) / 8.0f;
                    float const x = tank->GetPositionX() + std::cos(angle) * ring;
                    float const y = tank->GetPositionY() + std::sin(angle) * ring;
                    uint32 const there = groundCount(x, y);
                    float const score = -10.0f * float(there) - ring - 0.5f * goal.GetExactDist2d(x, y);
                    if (there >= here || score <= best)
                        continue;
                    float z = 0.0f;
                    if (!StandSpotSafe(tank, clear, healer, none, x, y, z))
                        continue;
                    best = score;
                    tx = x, ty = y, tz = z;
                }
        }
        bool const found = best > -std::numeric_limits<float>::max();
        // A backpedal at its pace; a side or forward step at the run's.
        float const along = std::cos(tank->GetAbsoluteAngle(tx, ty) - facing);
        float const speed = along < -0.7f ? STAND_GROUND_SPEED : std::max(STAND_GROUND_SPEED, tank->GetSpeed(MOVE_RUN));
        if (found && StandLaunchStep(tank, tx, ty, tz, facing, speed))
        {
            state.Stepping = true;
            state.StepSpot.Relocate(tx, ty, tz);
            state.StepMs = now ? now : 1;
            state.StepWhy = "ground";
            state.Gate = "ground";
            ++state.Steps;
            ++state.GroundSteps;
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "ground_step").UInt("chain", run.Chain.ChainId)
                .Real("x", tx).Real("y", ty).Real("step_yd", tank->GetExactDist2d(tx, ty)).Real("goal_yd", goal.GetExactDist2d(tx, ty))
                .Bool("anchor", anchor != nullptr).Bool("pack", pack).Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", standMs / 1000.0).Emit();
            return true;
        }
        state.Gate = found ? "ground_refused" : "ground_none";
        if (!state.GroundNoneMs || getMSTimeDiff(state.GroundNoneMs, now) >= STAND_STEP_GAP_MS)
        {
            state.GroundNoneMs = now ? now : 1;
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", state.Gate).UInt("chain", run.Chain.ChainId)
                .UInt("ground", refused.Ground).UInt("hazard", refused.Hazard).UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged)
                .Real("seconds", standMs / 1000.0).Emit();
        }
        return true;
    }
    if (!owns)
    {
        state.StepWhy = "";
        state.Gate = "no_pack";
        return false;
    }
    float const facing = pack && std::hypot(cx - tank->GetPositionX(), cy - tank->GetPositionY()) > 0.5f
        ? tank->GetAbsoluteAngle(cx, cy) : anchor ? tank->GetAbsoluteAngle(anchor) : tank->GetOrientation();
    // A cast the step would cut (a channel such as Spinning Crane Kick walks on).
    bool const busy = tank->IsMovementPreventedByCasting();
    Player* const healer = StandHealer(tank);
    // Clear of every creature not fighting the party; where the tank already stands inside one's margin, a spot no nearer it.
    Creature* hereNearest = nullptr;
    float hereMargin = 0.0f;
    bool const hereClear = sBotDungeonMgr->ClearOfUnengaged(tank, run, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(),
        hereNearest, hereMargin);
    auto const clear = [&](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f;
        return sBotDungeonMgr->ClearOfUnengaged(tank, run, x, y, z, nearest, margin) || (!hereClear && margin >= hereMargin);
    };

    // The walk to the stack point.
    if (anchor && tank->GetExactDist2d(state.StackPoint) <= 1.0f)
        state.AnchorArrived = true;
    if (anchor && tank->GetExactDist2d(state.StackPoint) > (state.AnchorArrived ? STAND_ANCHOR_DRIFT_YD + 1.0f : 1.0f))
    {
        if (busy || (state.StepMs && getMSTimeDiff(state.StepMs, now) < STAND_STEP_GAP_MS / 2))
        {
            state.Gate = busy ? "stack_busy" : "stack_gap";
            return true;
        }
        float const yd = tank->GetExactDist2d(state.StackPoint);
        float const step = std::min(yd, STAND_STACK_STEP_YD);
        float const bearing = tank->GetAbsoluteAngle(state.StackPoint);
        float const x = tank->GetPositionX() + std::cos(bearing) * step;
        float const y = tank->GetPositionY() + std::sin(bearing) * step;
        float z = 0.0f;
        if (StandSpotSafe(tank, clear, healer, hazards, x, y, z) && StandLaunchStep(tank, x, y, z, facing, STAND_STACK_SPEED))
        {
            state.Stepping = true;
            state.StepSpot.Relocate(x, y, z);
            state.StepMs = now ? now : 1;
            state.StepWhy = "stack";
            state.Gate = "stack";
            ++state.Steps;
            return true;
        }
        row("stack_blocked", anchor, x, y);
        state.Anchor = ObjectGuid::Empty;
        anchor = nullptr;
    }

    // Compaction: short side or back steps while a coming creature is still away or the pack is loose.
    bool loose = false;
    float sx = 0.0f, sy = 0.0f;
    uint32 stragglers = 0;
    float comingX = 0.0f, comingY = 0.0f, comingSpread = 0.0f;
    bool const coming = StandCentroid(units, [](StandUnit const& u) { return u.Kind == StandUnitKind::Coming; }, comingX, comingY, comingSpread);
    for (StandUnit const& u : units)
        if (u.Kind == StandUnitKind::Coming && u.Yd > STAND_COMPACT_NEAR_YD && u.Yd <= STAND_STRAGGLER_YD)
        {
            sx += u.C->GetPositionX();
            sy += u.C->GetPositionY();
            ++stragglers;
        }
    loose = coming && (stragglers || comingSpread > STAND_COMPACT_SPREAD_YD);
    // At an immobile creature's stack point the steps stay within `STAND_ANCHOR_DRIFT_YD` of it, so the pack stays on it.
    bool const atAnchor = anchor && std::string_view(state.AnchorWhy) == "immobile";
    Position const& centre = atAnchor ? state.StackPoint : state.Origin;
    float const driftYd = atAnchor ? STAND_ANCHOR_DRIFT_YD : STAND_DRIFT_YD;
    state.Gate = !loose ? (coming ? "tight" : "no_coming") : anchor && !atAnchor ? "caster_anchor"
        : !atAnchor && standMs > STAND_COMPACT_MS ? "late" : busy ? "busy"
        : state.StepMs && getMSTimeDiff(state.StepMs, now) < STAND_STEP_GAP_MS ? "gap" : "";
    if (loose && (!anchor || atAnchor) && (atAnchor || standMs <= STAND_COMPACT_MS) && !busy
        && (!state.StepMs || getMSTimeDiff(state.StepMs, now) >= STAND_STEP_GAP_MS))
    {
        // Back from the pack (the coming creatures then close from the front), and sideways away from the stragglers' side
        // so they walk in past the front; the step stays near where the stand began.
        float bx = tank->GetPositionX() - comingX, by = tank->GetPositionY() - comingY;
        if (float const len = std::hypot(bx, by); len > 0.5f)
            bx /= len, by /= len;
        else
            bx = -std::cos(tank->GetOrientation()), by = -std::sin(tank->GetOrientation());
        float ax = 0.0f, ay = 0.0f;
        if (stragglers)
        {
            ax = tank->GetPositionX() - sx / float(stragglers);
            ay = tank->GetPositionY() - sy / float(stragglers);
            if (float const len = std::hypot(ax, ay); len > 0.5f)
                ax /= len, ay /= len;
            else
                ax = ay = 0.0f;
        }
        StandRefusals refused;
        float best = -std::numeric_limits<float>::max();
        float tx = 0.0f, ty = 0.0f, tz = 0.0f;
        for (uint32 k = 0; k < 16; ++k)
        {
            float const angle = float(k) * float(M_PI) / 8.0f;
            float const dx = std::cos(angle), dy = std::sin(angle);
            float const x = tank->GetPositionX() + dx * STAND_STEP_YD;
            float const y = tank->GetPositionY() + dy * STAND_STEP_YD;
            float const drift = centre.GetExactDist2d(x, y);
            if (drift > driftYd && drift >= centre.GetExactDist2d(tank) - 0.5f)
            {
                ++refused.Drift;
                continue;
            }
            float const score = (dx * bx + dy * by) + (dx * ax + dy * ay) - (atAnchor ? 0.3f : 0.05f) * drift;
            if (score <= best)
                continue;
            float z = 0.0f;
            if (!StandSpotSafe(tank, clear, healer, hazards, x, y, z, &refused))
                continue;
            best = score;
            tx = x, ty = y, tz = z;
        }
        if (best > -std::numeric_limits<float>::max() && StandLaunchStep(tank, tx, ty, tz, facing, STAND_STEP_SPEED))
        {
            state.Stepping = true;
            state.StepSpot.Relocate(tx, ty, tz);
            state.StepMs = now ? now : 1;
            state.StepWhy = "compact";
            state.Gate = "compact";
            ++state.Steps;
            return true;
        }
        state.StepMs = now ? now : 1;
        state.Gate = best > -std::numeric_limits<float>::max() ? "launch_refused" : "compact_none";
        RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "compact_none").UInt("chain", run.Chain.ChainId)
            .UInt("ground", refused.Ground).UInt("hazard", refused.Hazard).UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged)
            .UInt("drift", refused.Drift).Real("healer_yd", healer ? healer->GetExactDist2d(tank) : -1.0f).Bool("here_clear", hereClear)
            .Real("origin_yd", tank->GetExactDist2d(state.Origin)).Real("seconds", standMs / 1000.0).Emit();
    }

    // Hold: stand facing the pack, the victim inside the swing arc.
    if (!tank->isMoving() || motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        MovementGeneratorType const active = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if ((active == CHASE_MOTION_TYPE || active == FOLLOW_MOTION_TYPE) && BotAI::MayMoveBot(tank, MoveOwner::Run, "stand_hold"))
        {
            motion->MoveIdle();
            tank->StopMoving();
        }
    }
    state.StepWhy = loose ? "loose" : "hold";
    if (!tank->isMoving() && !busy && !FaceStandPack(tank, run.Pull.WalkCollapseTurns))
        if (Unit* const victim = tank->GetVictim(); victim && !tank->HasInArc(float(M_PI) / 2.0f, victim))
            BotAI::FaceForAction(tank, victim);
    return true;
}

/// Whether \a creature summons a kill-first creature of the guide that stands where it is summoned (a SmartAI cast or a
/// creature spell with a summon effect of such an entry, such as Spirit of Hunger's Starvation Effigy). Read once per entry.
bool BotPullApproachOrders::SummonsKillFirst(Creature const* creature)
{
    static std::mutex lock;
    static std::unordered_map<uint64, bool> byEntry;
    uint64 const key = (uint64(creature->GetMapId()) << 32) | creature->GetEntry();
    {
        std::lock_guard<std::mutex> guard(lock);
        if (auto const found = byEntry.find(key); found != byEntry.end())
            return found->second;
    }
    std::set<uint32> spells;
    for (uint32 const spell : creature->m_spells)
        if (spell)
            spells.insert(spell);
    for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
        if (holder.action.type == SMART_ACTION_CAST && holder.action.cast.spell)
            spells.insert(holder.action.cast.spell);
    bool summons = false;
    for (uint32 const spell : spells)
        if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
            for (SpellEffectInfo const& effect : info->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_SUMMON) && effect.MiscValue > 0
                    && BotInstanceController::IsKillFirst(creature->GetMapId(), uint32(effect.MiscValue)))
                    summons = true;
    std::lock_guard<std::mutex> guard(lock);
    byEntry[key] = summons;
    return summons;
}

bool BotPullApproachOrders::TaggerStops(Player* tagger, Run& run, Creature const* next)
{
    // Once the puller walks its pack back (or the stand began) the tagger takes no further pack: it reaches the stand with
    // the puller (the reference taggers are at the stand when the pack lands); the creatures it did not tag wait.
    if (!run.Chain.StandAtMs && !(run.Pull.WalkRegroup && next && run.Chain.TagTarget != next->GetGUID()))
        return false;
    Group const* const group = tagger->GetGroup();
    uint32 left = 0;
    for (ObjectGuid const& guid : run.Chain.Tags)
        if (Creature* const creature = ObjectAccessor::GetCreature(*tagger, guid); creature && creature->IsAlive()
            && !BotDungeonMgr::FightsParty(creature, group))
        {
            run.Chain.ChainSkipped.insert(guid);
            ++left;
        }
    Player* const tank = ObjectAccessor::GetPlayer(*tagger, run.Tank);
    uint32 const now = getMSTime();
    RunRow("pull", "chain", tagger, run.Group, run.InstanceId).Str("result", "tag_late").UInt("chain", run.Chain.ChainId)
        .UInt("creatures", left).Real("tank_yd", tank ? tagger->GetExactDist2d(tank) : -1.0f).Bool("stand", run.Chain.StandAtMs != 0)
        .Real("stand_s", run.Chain.StandAtMs ? getMSTimeDiff(run.Chain.StandAtMs, now) / 1000.0 : -1.0)
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).Emit();
    run.Chain.Tags.clear();
    run.Chain.TagTarget = ObjectGuid::Empty;
    if (tagger->isMoving() && BotAI::MayMoveBot(tagger, MoveOwner::Run, "chain_tag_done"))
    {
        tagger->GetMotionMaster()->MoveIdle();
        tagger->StopMoving();
    }
    return true;
}

bool BotPullApproachOrders::StandGround(BotHazard::Hazard const& hazard)
{
    return hazard.Source && !hazard.Source->ToUnit() && !hazard.Frontal && !hazard.Moving && hazard.HalfWidth <= 0.0f && !hazard.LandsAtMs
        && !hazard.TriggerSpellId && !hazard.ReachEntry && !hazard.HasPoint;
}

bool BotPullApproachOrders::StandTakesGround(Player* tank)
{
    return !*StandGroundRefusal(tank);
}

char const* BotPullApproachOrders::StandGroundRefusal(Player* tank)
{
    if (!tank || !tank->IsAlive())
        return "dead";
    if (tank->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING) || tank->GetVehicle())
        return "held";
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member() || !entry)
        return "no_run";
    if (entry->Tank != tank->GetGUID())
        return "not_tank";
    if (entry->MapId != tank->GetMapId() || entry->Wipe || entry->Ending)
        return "run_over";
    if (!entry->Chain.StandAtMs)
        return "no_stand";
    if (!entry->Chain.ChainGathering && !entry->Chain.ChainFighting)
        return "chain_over";
    if (getMSTimeDiff(entry->Chain.StandAtMs, getMSTime()) > STAND_LANE_MS)
        return "late";
    return "";
}

bool BotPullApproachOrders::StandStepping(Player* tank)
{
    if (!tank)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member() || !entry || entry->Tank != tank->GetGUID())
        return false;
    auto const& steps = entry.Controller()->TankState().StandStep;
    auto const it = steps.find(tank->GetGUID());
    return it != steps.end() && it->second.ChainId == entry->Chain.ChainId && it->second.Stepping
        && getMSTimeDiff(it->second.StepMs, getMSTime()) < STAND_STEP_MAX_MS;
}

bool BotPullApproachOrders::AtGatherStand(Player* bot)
{
    if (!bot)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->MapId != bot->GetMapId() || entry->Wipe || entry->Ending || !entry->Chain.StandAtMs
        || (!entry->Chain.ChainGathering && !entry->Chain.ChainFighting))
        return false;
    return getMSTimeDiff(entry->Chain.StandAtMs, getMSTime()) <= STAND_LANE_MS;
}

bool BotPullApproachOrders::StandOwns(Player* tank)
{
    if (!tank)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member() || !entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId() || entry->Wipe || entry->Ending)
        return false;
    BotTankOrders::StandStepState& state = entry.Controller()->TankState().StandStep[tank->GetGUID()];
    if (state.ChainId == entry->Chain.ChainId)
        state.PostureMs = getMSTime();
    return Stand(*entry.Controller(), tank, *entry, "posture");
}

bool BotPullApproachOrders::Execute(BotInstanceController& controller, Player* tank, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Pull.Walk == WalkPlanState::None)
        return false;
    MotionMaster* const motion = tank->GetMotionMaster();
    auto const hold = [&]
    {
        if (!movementOverridden && tank->isMoving() && !tank->IsInCombat() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_walk_hold"))
        {
            motion->MoveIdle();
            tank->StopMoving();
        }
        return true;
    };

    if (run.Pull.Walk == WalkPlanState::Asked)
    {
        if (getMSTimeDiff(run.Pull.WalkAskedMs, now) < ASK_MAX_MS || int32(now - run.Pull.WalkAskedMs) < 0)
            return hold();
        RunRow("pull", "walk_plan", tank, run.Group, run.InstanceId).Str("result", "ended").Str("why", "not_planned").UInt("pull_n", run.Pulls).Emit();
        ClearPlan(run);
        return false;
    }

    // The members' wait point: a `Party` stand's spot once it is clear; else it follows the puller's walk while it draws and
    // stays put while it brings the pack back (a `Tank` stand: the point beside the puller, `ChainStandAt`). A carry
    // gather's members follow the puller's walk to the boss too.
    if (run.Pull.WalkGather && run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party)
    {
        // The members walk up the puller's trail toward the stand while it draws (the reference party is 55-65 yd short of
        // its stand mid-gather and at it as the Brewmaster walks the pack back), and take the stand as it turns back.
        if (run.Pull.WalkRegroup)
            sBotDungeonMgr->ChainPartyWait(tank, run);
        else
            PartyApproach(tank, run, now);
    }
    else if (run.Pull.WalkGather && (!run.Pull.WalkRegroup || !run.Pull.WalkCarryBoss.IsEmpty()))
        sBotDungeonMgr->ChainTrailStep(tank, run, now);

    // The stand: the stand lane moves the puller while the pack closes on it (the walk back's order is still open).
    if (run.Pull.WalkGather && run.Pull.WalkRegroup && run.Pull.WalkCollapseMs && !movementOverridden && Stand(controller, tank, run, "walk"))
        return true;

    BotOrder::Board& board = controller.OrderBoard();
    Order* const order = OpenOrder(board, run.Pull.WalkOrder);
    if (!order || order->Bot != tank->GetGUID())
    {
        // The stand: the puller stays where the pack closes on it.
        if (run.Pull.WalkGather && run.Pull.WalkRegroup && !movementOverridden && tank->isMoving()
            && BotAI::MayMoveBot(tank, MoveOwner::Run, "chain_collapse"))
        {
            motion->MoveIdle();
            tank->StopMoving();
        }
        return run.Pull.WalkGather ? true : hold();   // between legs: the controller issues the next one
    }

    Map* const map = tank->GetMap();
    bool changed = false;
    auto const finish = [&](bool owns)
    {
        if (changed)
            BotOrder::EmitChanges(board, map);
        return owns;
    };
    if (order->State == OrderState::Issued)
    {
        board.Ack(order->Id, Reason::None, now);
        changed = true;
    }
    if (run.Pull.WalkGather && SecureDrawn(tank, run, now, movementOverridden))
        return finish(true);

    if (order->Walk.Hold)
    {
        hold();
        if (run.Pull.WalkGather)
            if (Creature const* const held = order->Target.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, order->Target))
                GatherRing(tank, run, held->GetPositionX(), held->GetPositionY());
        return finish(true);
    }

    Creature* const target = order->Target.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, order->Target);
    if (!order->Target.IsEmpty() && (!target || !target->IsAlive()))
        return finish(true);

    if (run.Pull.WalkGather && target && !order->Walk.Open)
    {
        // A later leg's creature the puller already sees within its taunt's reach (and this leg's does not) is drawn from
        // where it stands; its leg ends when it joins the fight.
        if (!movementOverridden && !target->IsInCombat() && !tank->IsWithinDistInMap(target, LATER_DRAW_SKIP_YD))
            for (std::size_t i = run.Pull.WalkLegIdx + 1; i < run.Pull.WalkLegs.size(); ++i)
                if (Creature* const later = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target);
                    later && later->IsAlive() && !later->IsInCombat() && !run.Pull.WalkLegs[i].StandOwn && tank->IsWithinDistInMap(later, LATER_DRAW_YD)
                    && RangedDraw(tank, run, later, run.Pull.WalkLegs[i], now))
                {
                    run.Pull.WalkLegs[i].Drawn = true;
                    return finish(true);
                }
        // The leg's creature is drawn from range when the puller sees it within its taunt's reach (on the way or at the
        // leg's end); the leg ends when it joins the fight.
        if (!movementOverridden && !target->IsInCombat() && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size()
            && RangedDraw(tank, run, target, run.Pull.WalkLegs[run.Pull.WalkLegIdx], now))
        {
            if (run.Pull.WalkLegIdx < run.Pull.WalkLegs.size())
                run.Pull.WalkLegs[run.Pull.WalkLegIdx].Drawn = true;
            if (!order->Walk.ArrivedMs)
                order->Walk.ArrivedMs = now ? now : 1;
            order->Walk.Next = uint32(order->Walk.Waypoints.size());
            if (order->State != OrderState::Fired)
            {
                board.SetState(*order, OrderState::Fired, Reason::None, now);
                changed = true;
            }
            return finish(true);
        }
        if (run.Pull.WalkLegIdx < run.Pull.WalkLegs.size() && run.Pull.WalkLegs[run.Pull.WalkLegIdx].Drawn && target->IsInCombat())
            return finish(true);   // drawn: the leg ends on the controller's next step
    }

    // The waypoints first: no attack on the way (the rotation's opener would draw the creature across the walk).
    while (order->Walk.Next < order->Walk.Waypoints.size()
        && tank->GetExactDist2d(order->Walk.Waypoints[order->Walk.Next].X, order->Walk.Waypoints[order->Walk.Next].Y) <= WALK_ARRIVE_YD)
        ++order->Walk.Next;
    if (order->Walk.Next < order->Walk.Waypoints.size())
    {
        if (movementOverridden)
            return finish(true);
        BotPullApproach::WalkPoint const& p = order->Walk.Waypoints[order->Walk.Next];
        // A gather's walk spends the puller's speed and dash abilities and drops its ring on the creatures closing on it:
        // it keeps ahead of the creatures it drew. The walk back to the stand does not: the pack closes there.
        if (run.Pull.WalkGather && !run.Pull.WalkRegroup && GatherRing(tank, run, p.X, p.Y))
            return finish(true);
        if (run.Pull.WalkGather && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_walk") && BotAI::UseGatherWalkAbility(tank, p.X, p.Y, p.Z, run.Pull.WalkRegroup))
            return finish(true);
        bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && tank->isMoving();
        if ((!pointing || order->Walk.MovedIdx != order->Walk.Next) && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_walk"))
        {
            if (tank->IsMounted() || tank->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(tank);
            if (tank->GetVictim() && !tank->IsInCombat())
                tank->AttackStop();
            motion->MovePoint(0, p.X, p.Y, p.Z);
            order->Walk.MovedIdx = order->Walk.Next;
        }
        return finish(true);
    }
    // A gather leg's walk arrives once the puller stands within its creature's aggro radius: the leg's join bound runs
    // from there, not from the leg's start (the walk to a far pack takes longer than the bound).
    if (!order->Walk.ArrivedMs && (!run.Pull.WalkGather || !target || order->Walk.Open
        || tank->IsWithinDist(target, AggroRadius(target, tank))))
        order->Walk.ArrivedMs = now ? now : 1;

    // The walk back to the members' wait point ends at its last waypoint.
    if (!target)
    {
        if (order->State != OrderState::Fired)
        {
            board.SetState(*order, OrderState::Fired, Reason::None, now);
            changed = true;
        }
        return finish(true);
    }

    // The leg that opens the pull: the puller opens on the head as the commit would have.
    if (order->Walk.Open)
    {
        if (order->State != OrderState::Fired)
        {
            sBotDungeonMgr->OpenOn(tank, target, movementOverridden);
            board.SetState(*order, OrderState::Fired, Reason::None, now);
            changed = true;
        }
        return finish(true);
    }

    // A gather leg: the puller walks into the creature; its auto attack and the rotation's opener on the victim draw it.
    if (order->State != OrderState::Fired)
    {
        board.SetState(*order, OrderState::Fired, Reason::None, now);
        changed = true;
    }
    if (tank->IsMounted() || tank->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(tank);
    if (tank->GetVictim() != target)
        tank->Attack(target, true);
    if (movementOverridden)
        return finish(true);
    if (GatherRing(tank, run, target->GetPositionX(), target->GetPositionY()))
        return finish(true);
    if (BotAI::MayMoveBot(tank, MoveOwner::Run, "chain_gather") && (BotAI::UseGatherWalkAbility(tank, target->GetPositionX(),
        target->GetPositionY(), target->GetPositionZ(), run.Pull.WalkRegroup) || BotAI::UsePullWalkAbility(tank, target)))
        return finish(true);
    bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    AbstractFollower* const chase = chasing ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)) : nullptr;
    if ((!chase || chase->GetTarget() != target) && !StandStepping(tank) && BotAI::MayMoveBot(tank, MoveOwner::Run, "chain_gather"))
        motion->MoveChase(target);
    return finish(true);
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
                || (std::fabs(creature->GetPositionZ() - puller->GetPositionZ()) > WALK_HEIGHT_YD && std::fabs(creature->GetPositionZ() - z) > WALK_HEIGHT_YD) || !IsFightableHostile(puller, creature))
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
