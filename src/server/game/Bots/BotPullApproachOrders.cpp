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
#include "BotBossFloorOrders.h"
#include "BotChainValues.h"
#include "BotConfig.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotFloor.h"
#include "BotForcesOrders.h"
#include "BotGateRules.h"
#include "BotGroundWalk.h"
#include "BotLfgMgr.h"
#include "BotMgr.h"
#include "BotPaceRules.h"
#include "BotInstanceLog.h"
#include "BotPaceOrders.h"
#include "BotPrepOrders.h"
#include "BotDungeonPrepRules.h"
#include "BotCarryOrders.h"
#include "BotCarryRules.h"
#include "BotGateOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotPullJail.h"
#include "BotStandOpener.h"
#include "BotGatherCapacity.h"
#include "BotHealerReach.h"
#include "BotHeldMember.h"
#include "BotHoldOrders.h"
#include "BotPatrolRules.h"
#include "BotOrderEmit.h"
#include "BotPullApproach.h"
#include "BotPullChainOrders.h"
#include "BotLedgeRules.h"
#include "BotRouteView.h"
#include "BotTargetPlanner.h"
#include "BotWayOrders.h"
#include "BotPullChainRules.h"
#include "BotPullLead.h"
#include "BotBoonOrders.h"
#include "BotPullerOrders.h"
#include "BotRotationMgr.h"
#include "BotRotationMgrInternal.h"
#include "BotShelterOrders.h"
#include "BotShelterPlan.h"
#include "BotTankFacing.h"
#include "BotTankRelief.h"
#include "BotTankRules.h"
#include "BotTankTools.h"
#include "BotThreatPictures.h"
#include "BotTrailWait.h"
#include "BotTurnMemo.h"
#include "BotAI.h"
#include "BotHazardMgr.h"
#include "BotInstanceController.h"
#include "BotPassageOrders.h"
#include "BotTankOrders.h"
#include "BotSteer.h"
#include "BotWayRules.h"
#include "BotPerf.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "DetourNavMeshQuery.h"
#include "Group.h"
#include "InstanceBotInfo.h"
#include "InstanceScript.h"
#include "GroupMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "SmartAI.h"
#include "SmartScriptMgr.h"
#include "SpellAuraEffects.h"
#include "Spell.h"
#include "SpellMgr.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "Timer.h"
#include "World.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <limits>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>

namespace
{
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotPullApproach::ClosedWay;
    using Run = BotInstanceController::Run;
    using WalkPlanState = Run::PullState::WalkPlanState;
    using WalkLeg = Run::PullState::WalkLeg;

    /// The walk's margin past a creature's aggro radius covers what the walk strays from its plan and a creature's step, as the
    /// members' own walks do (`BotWayRules`), which keep the members out of the same radius behind the puller. The reference tanks pass
    /// a creature they do not fight at 17 to 22 yd between centres, half a yard and more outside its aggro radius.
    constexpr float WALK_MARGIN_YD = BotWayRules::MARGIN_YD;
    /// A `Party` stand's members walking up the tank's trail keep this far from the stand's own pack not yet drawn: the healer's
    /// heals reach the tank at the stand from there (a healer that heals on its way stands to cast and reaches the stand seconds
    /// after the tank). Their distance from the drawn creatures: `BotPullApproach::DrawnKeepYd`.
    constexpr float CHAIN_OWN_KEEP_YD = 28.0f;
    /// After a carry gather the puller brings the pack to its boss when it stands farther than this from its front.
    constexpr float REGROUP_YD = 8.0f;
    /// While the puller waits before a jailer's leg the members' wait point stays within this of it.
    constexpr float JAIL_WAIT_POINT_YD = 14.0f;
    /// The last yards of the walk back to the stand, looked over for lasting ground areas: Keg Smash's reach, the puller still
    /// draws the creatures beside the members from there.
    constexpr float WALK_BACK_GROUND_YD = 15.0f;
    /// The puller that walks back to the stand with the pack behind it keeps this far outside the aggro radius of what stands beside the way, where
    /// such a way is not much longer: the reach of its area damage and of the pack's spread. The logged tanks keep it.
    constexpr float WALK_BACK_MARGIN_YD = 12.0f;
    /// The margins it asks for in turn: where creatures stand on both sides of every way, the widest one that leads between them.
    constexpr std::array<float, 3> WALK_BACK_MARGINS_YD = { WALK_BACK_MARGIN_YD, 8.0f, 5.0f };
    constexpr float WALK_BACK_LONGER = 1.5f;
    /// The least margin a way round keeps when none is found with the walk's own: between two packs that stand close.
    constexpr float ROUND_MARGIN_YD = 1.0f;
    constexpr float ROUND_SPARE_YD = 0.75f;
    /// What a yard inside an aggro area costs in the search for the creatures that close every way.
    constexpr float ROUND_INSIDE_COST = 6.0f;
    /// A way ends this far inside the aggro radius of the creature it leads to, which notices the puller there; where no such place is
    /// reached and the taunt is ready, in the taunt's range.
    constexpr float NOTICED_YD = 1.0f;
    /// While the puller holds, the way round is searched again this often.
    constexpr uint32 LEG_ROUND_MS = 1000;
    /// How long the puller waits for creatures that walk to leave its way, or before a pack on the way the party does not live
    /// through at once; then they are pulled.
    constexpr uint32 LEG_WAY_HOLD_MS = 8000;
    /// The same before a creature the logs leave alone, counted over the legs and pulls it closes the way to.
    constexpr uint32 LEG_LEFT_ALONE_HOLD_MS = 20000;
    /// Creatures this far above or below every point of the walk are on another floor.
    constexpr float WALK_HEIGHT_YD = 10.0f;
    /// The search past the walk's reach round its centre.
    constexpr float WALK_SEARCH_SLACK_YD = 40.0f;
    /// A waypoint is reached within this: turning off earlier cuts the corner it leads round, into the radius of the creature there.
    constexpr float WALK_ARRIVE_YD = 1.0f;
    /// The same where the walk to it has ended short of it.
    constexpr float WALK_ENDED_YD = 3.0f;
    /// The place beside lasting ground a walk goes to instead of a waypoint in it is at most this far from the waypoint.
    constexpr float WALK_OFF_GROUND_YD = 8.0f;
    /// The end of a way the puller draws from is reached within this.
    constexpr float FAR_END_YD = 0.75f;
    /// The walk of a puller that rides to a creature is given again once the creature is this far from where it was.
    constexpr float RIDE_TARGET_YD = 5.0f;
    /// A leg's navmesh walk longer than this many times its straight line (plus a margin) is no way round.
    constexpr float LEG_STRETCH = 1.6f;
    constexpr float LEG_MARGIN_YD = 8.0f;
    /// A leg whose waypoints are not walked within this, or within `LEG_WALK_SHARE` of the time its walk takes at the puller's run
    /// speed where that is longer, is given up; a leg with no way round is given up after `LEG_HOLD_MS`.
    constexpr uint32 LEG_WALK_MS = 30000;
    constexpr float LEG_WALK_SHARE = 1.5f;
    constexpr uint32 LEG_HOLD_MS = 10000;
    /// While the creatures the gather drew fight the puller, a leg with no way round, or a creature that does not join
    /// while the puller stands in its melee reach, is left after this: the drawn pack does not beat on a puller that
    /// stands still.
    constexpr uint32 LEG_FIGHTING_MS = 2500;
    /// How long the puller waits at the far end of a leg for its taunt, when a nearer draw wakes a creature the route leaves alone.
    constexpr float TAUNT_WAIT_SEC = 8.0f;
    /// The guide's walk is given again about once a second: the puller that leaves a fight is on it for this long after its last step.
    constexpr uint32 LEAVE_WALK_MS = 1500;
    /// The current leg's way is checked again this often while it is walked.
    constexpr uint32 LEG_CHECK_MS = 250;
    /// A way leads over a patrol's walk where one of its points, this far apart, lies this near it (the patrol's notice range, less its own reach).
    constexpr float OVER_WALK_STEP_YD = 5.0f;
    constexpr float OVER_WALK_YD = 16.0f;
    /// How often a gather's way is looked at against where the patrols will be.
    constexpr uint32 TIMED_CHECK_MS = 750;
    /// A pack farther than this from the puller is fought where it stands when its gather's stand is the tank's (`StandsAtPack`).
    constexpr float STAND_AT_PACK_YD = 40.0f;
    /// `WayRound` answers for a target from its last search for this long.
    constexpr uint32 WAY_KEEP_MS = 1000;
    /// An asked plan the controller has not made within this is dropped (the puller opens as it would without one).
    constexpr uint32 ASK_MAX_MS = 5000;
    /// The boon guard's margin past a creature's aggro radius (at least the walk clear's range): that of every walk.
    constexpr float GUARD_MARGIN_YD = BotWayRules::MARGIN_YD;
    /// A closed record stays this long.
    constexpr uint32 KEEP_MS = 30000;
    /// A carry gather (`route ... into BOSS`): the chain id its rows carry (the boss entry with this bit).
    constexpr uint32 CARRY_CHAIN_BIT = 0x80000000u;
    /// The chain id of a single route pull brought to a fight: this bit and the pull's number.
    constexpr uint32 BESIDE_CHAIN_BIT = 0x40000000u;

    /// A creature not fighting that walks (it may walk off the way); a drawn creature chasing the puller is not waited for.
    bool Roams(Creature const* creature)
    {
        return !creature->IsInCombat() && (creature->isMoving() || creature->GetDefaultMovementType() != IDLE_MOTION_TYPE);
    }

    /// The creatures a walk must not wake, read from the world: alive, aggressive, not fighting, not in the run's pack,
    /// within \a reach of (\a cx, \a cy) and between the floor heights \a zLo and \a zHi. A creature on the move is a
    /// threat where it stands and where its current move ends (a patrol's next node).
    struct WalkWorld
    {
        std::vector<BotPullApproach::Threat> Threats;
        std::vector<Creature*> Creatures;   // per threat
        std::vector<float> Aggro;           // per threat: its aggro radius without the margin (0: a drawn creature)
        float MarginYd = 0.0f;              // the margin of the standing ones

        /// The threats with a margin of \a marginYd, a patrol's as much wider as it was.
        std::vector<BotPullApproach::Threat> Within(float marginYd) const
        {
            std::vector<BotPullApproach::Threat> threats = Threats;
            for (std::size_t i = 0; i < threats.size(); ++i)
                if (Aggro[i] > 0.0f)
                    threats[i].Radius = std::max(Aggro[i], threats[i].Radius - std::max(0.0f, MarginYd - marginYd));
            return threats;
        }
    };

    WalkWorld ReadThreats(Player* tank, Run& run, float cx, float cy, float reach, float zLo, float zHi, float margin,
        std::vector<ObjectGuid> const* later = nullptr, Creature const* legTarget = nullptr)
    {
        WalkWorld world;
        world.MarginYd = margin;
        for (Run::RouteViewState::Stander const& stander : BotRouteView::Standers(tank, run))
        {
            uint64 const spawnId = stander.Spawn;
            Creature* const creature = BotRouteView::CreatureOf(tank, stander);
            if (!creature || creature->IsInCombat()
                || !creature->HasReactState(REACT_AGGRESSIVE) || creature->GetExactDist2d(cx, cy) > reach
                || creature->GetPositionZ() < zLo - WALK_HEIGHT_YD || creature->GetPositionZ() > zHi + WALK_HEIGHT_YD
                || !IsFightableHostile(tank, creature))
                continue;
            bool const moves = creature->isMoving() && !creature->movespline->Finalized();
            // A standing creature the corridor keeps the tank from: the yards kept cover the pack behind the tank and the area damage on it.
            float const own = std::max(AggroRadius(creature, tank), Roams(creature) ? 0.0f : stander.KeepYd - margin);
            float const radius = own + margin + (moves ? BotWayRules::PATROL_MARGIN_YD - BotWayRules::MARGIN_YD : 0.0f);
            // The pull's own creatures are drawn on purpose, except a later leg's creature away from this leg's: the walk
            // goes round it so it is not woken before its turn (one standing beside this leg's creature comes with it).
            if (std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()
                && (!later || std::find(later->begin(), later->end(), creature->GetGUID()) == later->end()
                    || (legTarget && creature->GetExactDist2d(legTarget) <= radius)))
                continue;
            world.Threats.push_back({ creature->GetPositionX(), creature->GetPositionY(), radius, spawnId });
            world.Creatures.push_back(creature);
            world.Aggro.push_back(own);
            if (moves)
            {
                G3D::Vector3 const end = creature->movespline->FinalDestination();
                world.Threats.push_back({ end.x, end.y, radius, spawnId });
                world.Creatures.push_back(creature);
                world.Aggro.push_back(own);
            }
        }
        return world;
    }

    /// \a world with the standing creatures the logs leave alone at their own aggro radius in place of the yards the logs keep from them.
    WalkWorld PassedNear(Player* tank, Run& run, WalkWorld world)
    {
        for (std::size_t i = 0; i < world.Threats.size(); ++i)
            if (Creature const* const creature = world.Creatures[i]; world.Aggro[i] > 0.0f && !Roams(creature) && BotRouteView::LeftAlone(run, creature->GetSpawnId()))
            {
                float const own = std::min(world.Aggro[i], AggroRadius(creature, tank));
                world.Threats[i].Radius = std::min(world.Threats[i].Radius, own + world.MarginYd);
                world.Aggro[i] = own;
            }
        return world;
    }

    /// The threats of a walk from \a from to every creature of \a legs from \a first on.
    WalkWorld WalkThreats(Player* tank, Run& run, G3D::Vector3 const& from, std::vector<WalkLeg> const& legs, std::size_t first,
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
            world.Aggro.push_back(0.0f);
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
        bool Corridor = false;                          // it stays inside the run's corridor
    };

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

    /// How the navmesh leads from one point straight to the next.
    BotPullApproach::FloorStep NavStep(Player* tank)
    {
        dtNavMeshQuery const* const query = BotSteer::NavQuery(tank->GetMap(), tank->GetPhaseShift(), tank->GetPositionX(), tank->GetPositionY());
        dtQueryFilter filter;
        filter.setIncludeFlags(NAV_GROUND | NAV_WATER);
        filter.setExcludeFlags(0);
        return [query, filter](BotPullApproach::Point from, BotPullApproach::Floor const& at, BotPullApproach::Point to, BotPullApproach::Floor& end)
        {
            constexpr float ReachedYd = 0.3f;
            constexpr int VisitedMax = 32;
            if (!query)
                return false;
            float start[3] = { from.second, at.Z, from.first };
            dtPolyRef ref = at.Ref;
            if (!ref)
            {
                float const extents[3] = { 3.0f, 5.0f, 3.0f };
                float nearest[3];
                if (dtStatusFailed(query->findNearestPoly(start, extents, &filter, &ref, nearest)) || !ref)
                    return false;
                std::copy(nearest, nearest + 3, start);
            }
            float const goal[3] = { to.second, start[1], to.first };
            float reached[3];
            dtPolyRef visited[VisitedMax];
            int count = 0;
            if (dtStatusFailed(query->moveAlongSurface(ref, start, goal, &filter, reached, visited, &count, VisitedMax)) || !count
                || std::hypot(reached[0] - goal[0], reached[2] - goal[2]) > ReachedYd)
                return false;
            end.Ref = visited[count - 1];
            float height = start[1];
            query->getPolyHeight(end.Ref, reached, &height);
            end.Z = height;
            return true;
        };
    }

    /// How far from \a target a walk to it may end: it notices the puller there. 0 for a boss and a passive creature.
    float NoticedYd(Player* tank, Creature* target)
    {
        return target->HasReactState(REACT_AGGRESSIVE) && !IsEncounterBoss(target) ? AggroRadius(target, tank) - NOTICED_YD : 0.0f;
    }

    /// What `LegWay::Tried` says of a way along the corridor's own line (`BotCorridorRules::Line`).
    constexpr char const* CORRIDOR_LINE = "corridor line";

    /// The way from \a from to \a to inside the run's corridor up to route pull \a pull (`BotRouteView::StretchesTo`), round the creatures of
    /// \a threats. Not found, and nothing tried, where the run has no corridor or the walk sets out far from it.
    LegWay CorridorWay(Player* tank, Run& run, G3D::Vector3 const& from, G3D::Vector3 const& to, std::vector<BotPullApproach::Threat> const& threats, uint32 pull,
        float reachYd = 0.0f)
    {
        LegWay way;
        // A member goes back the way the party came, from wherever it stands; the tank is led to its next pull.
        bool const member = run.Tank != tank->GetGUID();
        std::vector<BotCorridorRules::Stretch> const wide = member ? BotRouteView::StretchesCome(run) : BotRouteView::StretchesTo(run, pull);
        if (wide.empty() || (!member && BotCorridorRules::OutsideYd(wide, from.x, from.y) > BotCorridorRules::JOIN_YD))
            return way;
        BotPerf::Scope const scope(BotPerf::Id::PullWay);
        BotPullApproach::FloorStep const floor = NavStep(tank);
        BotPullApproach::RoundConfig config = BotWayRules::FloorSearch();
        config.ReachYd = reachYd;
        config.Drops = BotRouteView::Drops(tank, run);
        config.Sees = [&](BotPullApproach::Point at, BotPullApproach::Floor const& ground)
        {
            return tank->GetMap()->isInLineOfSight(tank->GetPhaseShift(), at.first, at.second, ground.Z + 2.0f, to.x, to.y, to.z + 2.0f,
                LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
        };
        std::vector<BotCorridorRules::Stretch> const line = BotCorridorRules::Line(wide);
        for (auto const& [stretches, slackYd] : { std::pair(&line, 0.0f), std::pair(&wide, BotCorridorRules::SLACK_YD) })
        {
            BotPullApproach::FloorStep const step = [&, stretches = stretches, slackYd = slackYd](BotPullApproach::Point a, BotPullApproach::Floor const& at,
                BotPullApproach::Point b, BotPullApproach::Floor& end)
            {
                return BotCorridorRules::StepStays(*stretches, a.first, a.second, b.first, b.second, to.x, to.y, slackYd) && floor(a, at, b, end);
            };
            BotPullApproach::RoundWay const round = BotPullApproach::Round({ from.x, from.y }, from.z, { to.x, to.y }, threats, step, config);
            if (!round.Found)
                continue;
            way.Found = true;
            way.Waypoints = round.Waypoints;
            way.Length = round.Length;
            way.Tried = slackYd > 0.0f ? "corridor" : CORRIDOR_LINE;
            way.Corridor = true;
            return way;
        }
        way.Tried = "corridor none";
        return way;
    }

    /// The places of the whole walks of the patrols that no pull of the route holds and nobody fights, as wide as each notices \a tank from; \a aggro
    /// receives that radius without the margin.
    std::vector<BotPullApproach::Threat> PatrolWalks(Player* tank, Run const& run, std::vector<float>& aggro)
    {
        /// The seconds a patrol's whole round takes at most, and how far apart the places are.
        constexpr float ROUND_SEC = 120.0f;
        constexpr float APART_YD = 5.0f;
        /// Past the margin the draw waits for a patrol at (`BotPatrolOrders`), and no wider: a corridor beside a patrol's round is narrow.
        constexpr float MARGIN_YD = 2.0f;
        /// The answer for the open turn: a controller plans many ways in one, and no creature moves within it.
        struct Kept
        {
            uint64 Turn = 0;
            ObjectGuid Tank;
            BotDungeonRoute::Route const* Route = nullptr;
            bool TankFights = false;
            float X = 0.0f, Y = 0.0f;
            std::vector<Creature const*> Patrols;
            std::vector<BotPullApproach::Threat> Walks;
            std::vector<float> Aggro;
        };
        thread_local Kept kept;
        std::vector<BotPullApproach::Threat> walks;
        BotDungeonRoute::Route const* const route = run.PullRoute.Route.get();
        if (!route || !run.PullRoute.KeyLevel)
            return walks;
        if (BotTurnMemo::t_turn && kept.Turn == BotTurnMemo::t_turn && kept.Tank == tank->GetGUID() && kept.Route == route
            && kept.TankFights == tank->IsInCombat() && kept.X == tank->GetPositionX() && kept.Y == tank->GetPositionY()
            && std::all_of(kept.Patrols.begin(), kept.Patrols.end(), [](Creature const* patrol)
                { return patrol->IsInWorld() && patrol->IsAlive() && !patrol->IsInCombat() && patrol->HasReactState(REACT_AGGRESSIVE); }))
        {
            aggro.insert(aggro.end(), kept.Aggro.begin(), kept.Aggro.end());
            return kept.Walks;
        }
        std::vector<Creature const*> patrols;
        for (auto const& [spawnId, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
        {
            if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || route->Holds(spawnId)
                || !creature->HasReactState(REACT_AGGRESSIVE) || tank->GetExactDist2d(creature) > BOT_DUNGEON_ROAM_SEARCH_YARDS)
                continue;
            // Most creatures walk nowhere: that is asked before whether it is an enemy.
            uint32 const path = PatrolPathOf(creature);
            if (!path || !IsFightableHostile(tank, creature))
                continue;
            patrols.push_back(creature);
            float const reach = AggroRadius(creature, tank);
            for (BotPatrolRules::TrackPoint const& at : BotPatrolRules::Spread(PatrolTrackOf(creature, path, ROUND_SEC), APART_YD))
            {
                walks.push_back({ at.X, at.Y, reach + MARGIN_YD, spawnId });
                aggro.push_back(reach);
            }
        }
        kept = { BotTurnMemo::t_turn, tank->GetGUID(), route, tank->IsInCombat(), tank->GetPositionX(), tank->GetPositionY(), std::move(patrols), walks, aggro };
        return walks;
    }

    /// Whether \a way, from \a from to \a to, leads through one of \a walks.
    bool LeadsThrough(LegWay const& way, G3D::Vector3 const& from, G3D::Vector3 const& to, std::vector<BotPullApproach::Threat> const& walks)
    {
        BotPullApproach::Point at{ from.x, from.y };
        auto const meets = [&](float x, float y)
        {
            bool const met = std::any_of(walks.begin(), walks.end(), [&](BotPullApproach::Threat const& walk)
                { return BotDungeonPackMath::SegmentDistance2D(at.first, at.second, x, y, walk.X, walk.Y) < walk.Radius; });
            at = { x, y };
            return met;
        };
        return std::any_of(way.Waypoints.begin(), way.Waypoints.end(), [&](BotPullApproach::WalkPoint const& point) { return meets(point.X, point.Y); })
            || meets(to.x, to.y);
    }

    /// The puller's way to \a to on its pull \a pull: inside the corridor where it is free there, else `PlanLeg`'s. While a patrol alone shuts
    /// the corridor the puller waits for it (`PATROL_WAIT_MS`), and \a waits says so. \a reachYd receives how far from \a to the way ends: 0, \a noticedYd,
    /// where a creature there notices the puller, or \a tauntYd, from where it taunts it.
    LegWay RouteWay(Player* tank, Run& run, G3D::Vector3 const& from, G3D::Vector3 const& to, WalkWorld const& world, uint32 pull, bool* waits = nullptr,
        float noticedYd = 0.0f, float* reachYd = nullptr, float tauntYd = 0.0f)
    {
        BotPullApproach::Point const a{ from.x, from.y }, b{ to.x, to.y };
        LegWay inside = CorridorWay(tank, run, from, to, BotPullApproach::Eased(world.Threats, world.Aggro, a, b), pull);
        // A way beside the whole walk of a patrol the route leaves alone needs no wait for it. One this much longer costs more than a wait.
        if (inside.Found)
        {
            constexpr float ROUND_WALK_YD = 40.0f;
            std::vector<float> aggro;
            std::vector<BotPullApproach::Threat> walks = PatrolWalks(tank, run, aggro);
            if (LeadsThrough(inside, from, to, walks))
            {
                walks.insert(walks.end(), world.Threats.begin(), world.Threats.end());
                aggro.insert(aggro.end(), world.Aggro.begin(), world.Aggro.end());
                if (LegWay beside = CorridorWay(tank, run, from, to, BotPullApproach::Eased(std::move(walks), aggro, a, b), pull);
                    beside.Found && beside.Length <= inside.Length + ROUND_WALK_YD)
                    inside = std::move(beside);
            }
        }
        // To the creature itself, else to where it notices the puller: another one may stand beside it.
        // From the corridor the puller taunts a creature that stands beside others outside of it, before it leaves the corridor for it.
        for (float const endsYd : { noticedYd, tauntYd > noticedYd ? tauntYd : 0.0f })
            if (!inside.Found && !inside.Tried.empty() && endsYd > 0.0f && reachYd)
                if (LegWay near = CorridorWay(tank, run, from, to, BotPullApproach::Eased(world.Threats, world.Aggro, a, b), pull, endsYd); near.Found)
                {
                    inside = std::move(near);
                    *reachYd = endsYd;
                }
        if (inside.Found)
        {
            if (waits)
                run.RouteView.PatrolMs = 0;
            return inside;
        }
        if (inside.Tried.empty())
            return PlanLeg(tank, from, to, world);
        uint32 const now = getMSTime();
        if (waits && (!run.RouteView.PatrolMs || getMSTimeDiff(run.RouteView.PatrolMs, now) < BotCorridorRules::PATROL_WAIT_MS))
        {
            std::vector<BotPullApproach::Threat> standing;
            std::vector<float> aggro;
            for (std::size_t i = 0; i < world.Threats.size(); ++i)
                if (!Roams(world.Creatures[i]))
                {
                    standing.push_back(world.Threats[i]);
                    aggro.push_back(world.Aggro[i]);
                }
            if (standing.size() < world.Threats.size() && CorridorWay(tank, run, from, to, BotPullApproach::Eased(standing, aggro, a, b), pull).Found)
            {
                if (!run.RouteView.PatrolMs)
                    run.RouteView.PatrolMs = now ? now : 1;
                *waits = true;
                inside.Roamer = true;
                inside.Tried = "corridor shut by a patrol";
                return inside;
            }
        }
        run.RouteView.NoWayMs = now ? now : 1;
        LegWay way = PlanLeg(tank, from, to, world);
        way.Tried = Trinity::StringFormat("{}{}{}", inside.Tried, way.Tried.empty() ? "" : "; ", way.Tried);
        return way;
    }

    /// The number of the route pull \a spawn is on, 0 for none.
    uint32 PullNumberOf(Run const& run, uint64 spawn)
    {
        BotDungeonRoute::Pull const* const pull = run.PullRoute.Route ? run.PullRoute.Route->PullOfSpawn(spawn) : nullptr;
        return pull ? pull->Number : 0;
    }

    /// A gather leg's creature within the puller's taunt range (less this) and in its sight is drawn from where the puller
    /// stands: the creature walks to the puller, which does not walk into it.
    constexpr float DRAW_SLACK_YD = 2.0f;

    /// The range the puller draws a creature from without the creature noticing it: its taunt's, when that is ready or will be after
    /// \a sec; 0 else.
    float TauntReachYd(Player* tank, float sec)
    {
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(tank, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, tank->GetMap()->GetDifficultyID()) : nullptr;
        if (!info || std::chrono::duration<float>(tank->GetSpellHistory()->GetRemainingCooldown(info)).count() > sec)
            return 0.0f;
        return std::max(0.0f, info->GetMaxRange(false, tank) - DRAW_SLACK_YD);
    }

    /// The range the puller draws \a target from without it noticing: its taunt's, when after \a sec the taunt, the ranged strike that reaches as far,
    /// or now a pull is ready (`DrawsWith` takes either from a far end); a boss is drawn with the taunt alone. 0 with none.
    float DrawReachYd(Player* tank, Creature const* target, float sec)
    {
        float const tauntYd = TauntReachYd(tank, sec);
        if (tauntYd > 0.0f || IsEncounterBoss(target))
            return tauntYd;
        float const rangeYd = TauntReachYd(tank, std::numeric_limits<float>::max());
        if (rangeYd <= 0.0f)
            return 0.0f;
        BotTankTools::Tag const strike = BotTankTools::GatherTag(tank);
        if (strike.Spell && BotTankRules::ReachesLikeTaunt(strike.RangeYd, rangeYd + DRAW_SLACK_YD) && BotTankTools::RemainingSec(tank, strike.Spell) <= sec)
            return std::min(rangeYd, strike.RangeYd - DRAW_SLACK_YD);
        return std::min(rangeYd, std::max(0.0f, BotTankTools::PullRangeYd(tank) - DRAW_SLACK_YD));
    }

    /// Whether \a leg to \a target is the one pack the puller fetches to the party's stand (`BotPullApproach::FetchesPack`).
    bool Fetches(Run const& run, Creature const* target, WalkLeg const& leg)
    {
        return run.Pull.WalkGather && !IsEncounterBoss(target) && BotPullApproach::FetchesPack(run.PullRoute.KeyLevel != 0,
            run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party, run.Pull.WalkLegs.size(), leg.Members.size());
    }

    /// Whether the leg's way ends outside its creature's aggro radius: only the taunt draws it from there, a step nearer wakes others.
    bool EndsFar(WalkLeg const& leg, Creature const* target, Player const* tank)
    {
        return leg.ReachYd > AggroRadius(target, tank);
    }

    /// Whether \a target has walked out of the puller's taunt since the leg's far end was planned (`BotPullApproach::WalkedOff`).
    bool DrawWalkedOff(Player* tank, WalkLeg const& leg, Creature const* target)
    {
        float const reachYd = DrawReachYd(tank, target, 0.0f);
        return EndsFar(leg, target, tank) && !target->IsInCombat()
            && BotPullApproach::WalkedOff(tank->GetExactDist(target) - tank->GetCombatReach() - target->GetCombatReach(), reachYd > 0.0f ? reachYd + DRAW_SLACK_YD : 0.0f);
    }

    /// The way of a leg searched over the floor (`BotPullApproach::Round`). It ends where \a target notices the puller, else (\a tauntYd)
    /// where the puller sees it in its taunt's range, with the walk's margin and then the least one; to a boss, and to a creature that
    /// attacks nobody of itself, it leads all the way. With no way, the creatures the cheapest walk would wake.
    struct FloorWay
    {
        LegWay Way;
        float MarginYd = 0.0f;
        float ReachYd = 0.0f;
        std::vector<Creature*> Blockers;    // in walk order
        bool Roams = false;             // one of them walks
    };

    FloorWay RoundTo(Player* tank, Run& run, G3D::Vector3 const& from, G3D::Vector3 const& to, float noticedYd, WalkWorld const& world, float marginYd,
        float tauntYd)
    {
        FloorWay out;
        bool const notices = noticedYd > 0.0f;
        std::vector<BotPullApproach::Threat> threats;
        BotPullApproach::Point const a{ from.x, from.y };
        BotPullApproach::Point const b{ to.x, to.y };
        BotPullApproach::FloorStep const step = NavStep(tank);
        BotPullApproach::RoundConfig config;
        config.Drops = BotRouteView::Drops(tank, run);
        config.Sees = [&](BotPullApproach::Point at, BotPullApproach::Floor const& floor)
        {
            return tank->GetMap()->isInLineOfSight(tank->GetPhaseShift(), at.first, at.second, floor.Z + 2.0f, to.x, to.y, to.z + 2.0f,
                LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
        };
        config.Walks = [&](BotPullApproach::Point begin, BotPullApproach::Floor const& at, BotPullApproach::Point end, BotPullApproach::Floor const& floor)
        {
            float endZ = floor.Z;
            char const* why = "";
            return LegClear(tank, { begin.first, begin.second, at.Z }, end.first, end.second, floor.Z, threats, endZ, why);
        };
        int32 entered = -1;
        bool searched = false, throughAsked = false;
        float triedMargin = 0.0f;
        std::vector<uint32> through;
        BotPullApproach::RoundWay free;         // the least margin's cheapest way, when it wakes nobody
        auto const search = [&](std::vector<BotPullApproach::Threat> const& disks)
        {
            BotPerf::Scope const scope(BotPerf::Id::PullWay);
            return BotPullApproach::Round(a, from.z, b, disks, step, config);
        };
        for (auto const& [margin, reach] : { std::pair(marginYd, noticedYd), std::pair(marginYd, notices ? tauntYd : 0.0f),
            std::pair(std::min(marginYd, ROUND_MARGIN_YD), noticedYd), std::pair(std::min(marginYd, ROUND_MARGIN_YD), notices ? tauntYd : 0.0f) })
        {
            // The taunt's range adds nothing inside the aggro radius, nor to a creature the walk leads all the way to.
            if (searched && margin == triedMargin && reach <= out.ReachYd)
                continue;
            searched = true;
            triedMargin = margin;
            out.MarginYd = BotPullApproach::KeptMargin(margin);
            out.ReachYd = reach;
            config.ReachYd = reach;
            // The pathfinder bends a leg off the searched line inside its corridor of polygons: its walk may use a part of the margin.
            threats = BotPullApproach::Eased(world.Within(out.MarginYd), world.Aggro, a, b);
            BotPullApproach::RoundWay const round = search(BotPullApproach::Spared(BotPullApproach::Eased(world.Within(margin), world.Aggro, a, b),
                ROUND_SPARE_YD, a, b));
            entered = -1;
            char const* why = "";
            bool ok = round.Found;
            G3D::Vector3 cur = from;
            for (BotPullApproach::WalkPoint const& point : round.Waypoints)
            {
                float endZ = point.Z;
                ok = ok && (BotLedgeRules::LandsAt(config.Drops, point) || LegClear(tank, cur, point.X, point.Y, point.Z, threats, endZ, why, &entered));
                cur = G3D::Vector3(point.X, point.Y, endZ);
            }
            float endZ = to.z;
            ok = ok && (reach > 0.0f || LegClear(tank, cur, to.x, to.y, to.z, threats, endZ, why, &entered));
            if (ok)
            {
                out.Way.Found = true;
                out.Way.Waypoints = round.Waypoints;
                out.Way.Length = round.Length;
                out.Way.Tried = Trinity::StringFormat("round {:.0f} yd clear, ends {:.0f} yd short", margin, reach);
                return out;
            }
            out.Way.Tried += Trinity::StringFormat("{}round {:.0f} yd to {:.0f} {}", out.Way.Tried.empty() ? "" : "; ", margin, reach, round.Found ? why : "none");
            if (throughAsked)
                continue;
            // What the least margin's cheapest way wakes. Where even that one does not lead there the floor does not, and no other
            // margin is tried.
            throughAsked = true;
            config.ReachYd = noticedYd;
            config.InsideCost = ROUND_INSIDE_COST;
            BotPullApproach::RoundWay const cheapest = search(BotPullApproach::Eased(world.Within(ROUND_MARGIN_YD), world.Aggro, a, b));
            config.InsideCost = 0.0f;
            through = cheapest.Entered;
            if (cheapest.Found && through.empty())
                free = cheapest;
            if (!cheapest.Found && !round.Found)
            {
                out.Way.Tried += ", no floor leads there";
                break;
            }
        }
        // Every search spares more than its margin: where only that closes the ways, the least margin's own one is walked. What the walk there,
        // or the straight one no way is left but, comes to closes the way: nobody is walked into because the search named no creature.
        if (BotPullApproach::TriesFree(through.empty(), entered >= 0))
        {
            threats = BotPullApproach::Eased(world.Within(BotPullApproach::KeptMargin(ROUND_MARGIN_YD)), world.Aggro, a, b);
            char const* why = "";
            bool ok = free.Found;
            G3D::Vector3 cur = from;
            for (BotPullApproach::WalkPoint const& point : free.Waypoints)
            {
                float endZ = point.Z;
                ok = ok && (BotLedgeRules::LandsAt(config.Drops, point) || LegClear(tank, cur, point.X, point.Y, point.Z, threats, endZ, why, &entered));
                cur = G3D::Vector3(point.X, point.Y, endZ);
            }
            float endZ = to.z;
            ok = ok && (noticedYd > 0.0f || LegClear(tank, cur, to.x, to.y, to.z, threats, endZ, why, &entered));
            if (ok)
            {
                out.Way.Found = true;
                out.Way.Waypoints = free.Waypoints;
                out.Way.Length = free.Length;
                out.MarginYd = BotPullApproach::KeptMargin(ROUND_MARGIN_YD);
                out.ReachYd = noticedYd;
                out.Way.Tried += "; the least margin's own way";
                return out;
            }
            if (entered < 0)
                LegClear(tank, from, to.x, to.y, to.z, threats, endZ, why, &entered);
        }
        // The search finds a way the pathfinder does not walk: the creature its walk comes to.
        if (through.empty() && entered >= 0)
            through.push_back(uint32(entered));
        for (uint32 const i : through)
        {
            Creature* const creature = world.Creatures[i];
            if (creature->IsInCombat() || std::find(out.Blockers.begin(), out.Blockers.end(), creature) != out.Blockers.end())
                continue;
            out.Blockers.push_back(creature);
            out.Roams = out.Roams || Roams(creature);
            out.Way.Tried += Trinity::StringFormat("{}{}", out.Blockers.size() == 1 ? " through " : ",", creature->GetSpawnId());
        }
        return out;
    }

    /// `RoundTo` for a leg's creature: the walk may end where it notices the puller, a boss and a passive creature apart.
    FloorWay RoundLeg(Player* tank, Run& run, G3D::Vector3 const& from, Creature* target, WalkWorld const& world, float marginYd, float tauntYd)
    {
        return RoundTo(tank, run, from, { target->GetPositionX(), target->GetPositionY(), target->GetPositionZ() }, NoticedYd(tank, target), world, marginYd, tauntYd);
    }

    /// Creatures that close every way to a gather's leg join the gather, with the packs they call, when the party lives through them beside
    /// what it fights and has still to draw (`BotGatherCapacity::FitsBeside`) and the gather's bound holds them: \a legOf is the leg that
    /// draws them. A carry gather takes nobody to its boss.
    bool TakeAlong(BotInstanceController& controller, Player* tank, Run& run, std::vector<Creature*> const& blockers, Creature const* target,
        WalkLeg& legOf, char const*& why)
    {
        why = "";
        if (!run.Pull.WalkCarryBoss.IsEmpty() || !run.PullRoute.KeyLevel)
        {
            why = "carry";
            return false;
        }
        if (std::ranges::any_of(blockers, [&](Creature const* blocker) { return BotRouteView::LeftAlone(run, blocker->GetSpawnId()); }))
        {
            why = "left_alone";
            return false;
        }
        std::vector<Creature*> pack;
        if (!BotForcesOrders::PackOfWay(controller, run, tank, blockers, target, pack, why))
            return false;
        Group* const group = tank->GetGroup();
        std::vector<Creature*> fighting, next;
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive())
            {
                pack.erase(std::remove(pack.begin(), pack.end(), creature), pack.end());
                (BotDungeonMgr::FightsParty(creature, group) ? fighting : next).push_back(creature);
            }
        if (pack.empty())
        {
            why = "own_pack";
            return false;
        }
        next.insert(next.begin(), pack.begin(), pack.end());
        uint32 const gatherMax = run.GatherMax ? *run.GatherMax : sBotConfig->Dungeon.GatherMaxCreatures;
        if (!BotDungeonPrepRules::GatherSizeHolds(float(fighting.size()), next.size(), gatherMax))
        {
            why = "gather_max";
            return false;
        }
        double killSec = 0.0;
        if (!BotGatherCapacity::FitsBeside(controller, tank, run, fighting, next, killSec))
        {
            why = "capacity";
            return false;
        }
        legOf = { pack.front()->GetGUID(), pack.front()->GetEntry(), pack.front()->GetSpawnId(), {}, false };
        legOf.Promoted = true;
        legOf.TakenAlong = true;
        for (Creature* const creature : pack)
        {
            if (creature != pack.front())
                legOf.Members.push_back(creature->GetGUID());
            run.Pack.push_back(creature->GetGUID());
            run.PackAlive[creature->GetGUID()] = true;
            run.Pull.PackHealth[creature->GetGUID()] = creature->GetHealth();
            run.Chain.ChainOrder.push_back(creature->GetGUID());
            run.PullRoute.WalkedPast.erase(creature->GetGUID());
        }
        return true;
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
        run.Pull.WalkJoinedMs = 0;
        run.Pull.WalkJoined = 0;
        run.Pull.WalkCarryBoss.Clear();
        run.Pull.WalkLegs.clear();
        run.Pull.WalkLegIdx = 0;
        run.Pull.WalkOrder = 0;
        run.Pull.WalkHoldSinceMs = 0;
        run.Pull.WalkCheckMs = 0;
        run.Pull.WalkRoundMs = 0;
        run.Pull.Jail = {};
        run.Pull.WalkLowMs = 0;
        run.Pull.WalkSecureSinceMs = 0;
        run.Pull.WalkSecureSpentMs = 0;
        run.Pull.WalkSecureLeg = 0;
        run.Pull.WalkSecureLegSpentMs = 0;
    }

    /// A drawn creature this close to the puller walks with it to the next leg. A carry gather's puller also stops for a loose
    /// creature within its taunt's reach: its members stand at the boss's gate, not at the walk's end.
    constexpr float SECURE_YD = 10.0f;
    constexpr float CARRY_SECURE_YD = 30.0f;
    /// One that attacks a member behind the puller counts within the taunt's reach: the puller turns back to it, the member comes to
    /// the puller (`BotPullChainOrders::MemberWaitOf`).
    constexpr float MEMBER_SECURE_YD = 30.0f;
    /// And within this when it joined the gather from outside: the member it attacks is alone with it, and nobody planned for it.
    constexpr float JOINED_SECURE_YD = 45.0f;
    /// The puller holds a drawn creature when the creature attacks it and the puller's threat on it is this many times any
    /// other member's (a damage dealer's threat ceiling over several enemies is half the tank's, `Bot.Assist.ThreatCeilingAoe`).
    constexpr float SECURE_LEAD = 2.0f;
    /// The longest the puller works the drawn creatures before one leg, and over the whole gather.
    constexpr uint32 SECURE_LEG_MS = 4000;
    constexpr uint32 SECURE_TOTAL_MS = 12000;

    /// Whether \a creature fights a member of the puller's party that is neither the puller nor the tagger, who brings its packs itself.
    bool OnMember(Player const* tank, Run const& run, Creature const* creature)
    {
        Unit const* const victim = creature->GetVictim();
        Player const* const member = victim ? victim->ToPlayer() : nullptr;
        return member && member != tank && member->GetGUID() != run.Chain.Tagger && member->GetGroup() && member->GetGroup() == tank->GetGroup();
    }

    /// Whether the walk of \a tank to the point (\a x, \a y, \a z) enters the aggro radius of a waiting creature that is no part of its pull.
    bool WayWakes(Player* tank, Run& run, float x, float y, float z)
    {
        float const midX = (tank->GetPositionX() + x) / 2.0f, midY = (tank->GetPositionY() + y) / 2.0f;
        WalkWorld const world = ReadThreats(tank, run, midX, midY, tank->GetExactDist2d(x, y) / 2.0f + WALK_SEARCH_SLACK_YD,
            std::min(tank->GetPositionZ(), z), std::max(tank->GetPositionZ(), z), WALK_MARGIN_YD);
        if (world.Threats.empty())
            return false;
        std::vector<BotPullApproach::Threat> const threats = BotPullApproach::Eased(world.Threats, world.Aggro,
            { tank->GetPositionX(), tank->GetPositionY() }, { x, y });
        float endZ = z;
        char const* why = "";
        int32 entered = -1;
        LegClear(tank, G3D::Vector3(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ()), x, y, z, threats, endZ, why, &entered);
        return entered >= 0;
    }

    constexpr float DRAWN_MEETS_YD = 8.0f;      // nearer than this the drawn creature is at the puller

    /// Ends a chase of the puller whose way wakes a creature that is no part of its pull: the chased creature comes to it instead.
    void EndWakingChase(Player* tank, Run& run)
    {
        MotionMaster* const motion = tank->GetMotionMaster();
        if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != CHASE_MOTION_TYPE)
            return;
        AbstractFollower const* const chase = dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
        Unit const* const chased = chase ? chase->GetTarget() : nullptr;
        // One far off comes to it, or is no part of the pack: the way there leads past what waits beside the draw.
        if (!chased || (tank->GetExactDist2d(chased) <= MEMBER_SECURE_YD
                && !WayWakes(tank, run, chased->GetPositionX(), chased->GetPositionY(), chased->GetPositionZ()))
            || !BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_draw"))
            return;
        // An idle generator alone leaves the chase in its slot, which moves the puller again.
        motion->Clear(MOTION_SLOT_ACTIVE);
        motion->MoveIdle();
        tank->StopMoving();
    }

    /// The creatures of the legs still ahead that do not fight are no part of this pull any more: the route picks them again, and a walk counts them
    /// among those it must not wake.
    void LeaveUndrawn(Player* tank, Run& run)
    {
        uint32 left = 0;
        for (std::size_t i = run.Pull.WalkLegIdx; i < run.Pull.WalkLegs.size(); ++i)
        {
            std::vector<ObjectGuid> guids = run.Pull.WalkLegs[i].Members;
            guids.push_back(run.Pull.WalkLegs[i].Target);
            for (ObjectGuid const& guid : guids)
                if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
                    && !BotDungeonMgr::FightsParty(creature, tank->GetGroup()) && std::erase(run.Pack, guid))
                {
                    run.PackAlive.erase(guid);
                    run.Pull.PackHealth.erase(guid);
                    ++left;
                }
        }
        if (!left)
            return;
        run.Chain.ChainsDone.erase(run.Chain.GuideChain);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "undrawn_left").UInt("chain", run.Chain.ChainId).UInt("left", left).Emit();
    }

    /// Creatures that joined the gather and are no part of it end the drawing when the party is not projected to live through all that fights
    /// with the creatures still to draw. Asked again when another one joins. The gather of a route given to the party is drawn whole all the same, unless
    /// a patrol joined: one that brings the chance of a death past the limit ends it however many seconds the rest drawn along would save. What joined is of the pack from here on: the tank takes it from the members, and the plans of the fight count it.
    bool StopsForJoined(BotInstanceController& controller, Player* tank, Run& run, uint32 now)
    {
        if (!run.PullRoute.KeyLevel || run.Pull.WalkRegroup || run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size()
            || (run.Pull.WalkJoinedMs && getMSTimeDiff(run.Pull.WalkJoinedMs, now) < LEG_CHECK_MS))
            return false;
        run.Pull.WalkJoinedMs = now ? now : 1;
        Group* const group = tank->GetGroup();
        std::vector<Creature*> fighting, undrawn, strays;
        std::size_t joined = 0;
        bool patrol = false, drew = false;
        double joinedHealth = 0.0, ownHealth = 0.0;
        for (auto const& [spawnId, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
        {
            if (!creature || !creature->IsInWorld() || !creature->IsAlive())
                continue;
            bool const own = std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end();
            if (creature->IsInCombat() && BotDungeonMgr::FightsParty(creature, group) && IsFightableHostile(tank, creature))
            {
                fighting.push_back(creature);
                if (own)
                {
                    drew = drew || !run.Pull.Leftover.count(creature->GetGUID());
                    ownHealth += double(creature->GetHealth());
                }
                else if (!run.Pull.Leftover.count(creature->GetGUID()))
                {
                    ++joined;
                    joinedHealth += double(creature->GetHealth());
                    strays.push_back(creature);
                    patrol = patrol || WalkPathOf(creature) != 0;
                }
            }
            else if (own)
            {
                undrawn.push_back(creature);
                ownHealth += double(creature->GetHealth());
            }
        }
        if (!joined)
            return false;
        run.Pull.WalkJoined += joined;
        double killSec = 0.0;
        BotGatherCapacity::EitherWay together;
        double const share = ownHealth > 0.0 ? joinedHealth / ownHealth : 1.0;
        bool const fits = !undrawn.empty() && BotGatherCapacity::FitsBeside(controller, tank, run, fighting, undrawn, killSec, nullptr, nullptr, nullptr, &together);
        bool const stops = (!fits || patrol) && (patrol || BotInstanceController::RouteGivenTo(run.Group).empty())
            && BotPullApproach::StopsForJoined(joined, undrawn.size(), share, together.Chance, BotGatherProjection::MAX_DEATH_CHANCE, patrol, drew);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "joined").UInt("chain", run.Chain.ChainId).UInt("leg", run.Pull.WalkLegIdx)
            .UInt("joined", uint32(run.Pull.WalkJoined)).UInt("fighting", uint32(fighting.size())).UInt("undrawn", uint32(undrawn.size()))
            .Real("health_share", share).Real("chance", together.Chance).Real("proj_kill_s", killSec).Bool("patrol", patrol)
            .UInt("spawn_id", uint32(strays.front()->GetSpawnId())).Bool("stops", stops).Emit();
        for (Creature const* const creature : strays)
        {
            run.Pack.push_back(creature->GetGUID());
            run.PackAlive[creature->GetGUID()] = true;
            run.Pull.PackHealth[creature->GetGUID()] = creature->GetHealth();
        }
        return stops;
    }

    /// The drawn creature beside the puller that attacks another member and that it holds least (the smallest lead of the
    /// puller's threat over any other member's); nullptr when every one attacks the puller. \a unheld counts the others.
    Creature* LeastHeld(Player* tank, Run& run, uint32& unheld, float& worstLead)
    {
        unheld = 0;
        worstLead = SECURE_LEAD;
        float const secureYd = run.Pull.WalkCarryBoss.IsEmpty() ? SECURE_YD : CARRY_SECURE_YD;
        Group const* const group = tank->GetGroup();
        Creature* worst = nullptr;
        for (auto const& [guid, alive] : run.PackAlive)
        {
            if (!alive)
                continue;
            Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
            if (!creature || !creature->IsAlive() || !creature->IsInCombat() || !ThreatManager::CanHaveThreatList(creature)
                || tank->GetExactDist2d(creature) > (!OnMember(tank, run, creature) ? secureYd
                    : std::find(run.Chain.ChainOrder.begin(), run.Chain.ChainOrder.end(), guid) == run.Chain.ChainOrder.end() ? JOINED_SECURE_YD : MEMBER_SECURE_YD)
                || !tank->IsValidAttackTarget(creature))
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

    /// Whether the puller takes \a creature back from its walk (`BotTankRules::TakesBack`), \a looseMs after it began to work on it.
    /// \a reaches: the taunt gets there from where it is.
    bool TakesBackOnTheRun(Player* tank, Run const& run, Creature const* creature, uint32 looseMs, bool* reaches = nullptr)
    {
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(tank, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, tank->GetMap()->GetDifficultyID()) : nullptr;
        BotTankRules::LooseCreature loose;
        loose.Yd = tank->GetDistance(creature);
        loose.ReachYd = info ? info->GetMaxRange(false, tank) : 0.0f;
        loose.InSight = loose.Yd <= loose.ReachYd && tank->IsWithinLOSInMap(creature);     // out of the taunt's reach the sight decides nothing
        loose.Ready = (info && tank->GetSpellHistory()->IsReady(info)) || BotTankTools::ReadyPull(tank, creature, false);
        loose.LooseMs = looseMs;
        // The members of a carry gather stand at the boss's gate; any other gather's go with the puller.
        if (Unit const* const member = creature->GetVictim(); member && run.Pull.WalkCarryBoss.IsEmpty() && OnMember(tank, run, creature))
            loose.MemberPct = member->GetHealthPct();
        if (reaches)
            *reaches = loose.InSight && loose.Yd <= loose.ReachYd;
        return BotTankRules::TakesBack(loose) == BotTankRules::TakeBack::Runs;
    }

    /// During a chained gather the puller works the creatures it drags along until it holds each of them (they attack it
    /// and its threat leads every other member's), bounded per leg and per gather, on the way to the next creature (not
    /// on the walk back to its stand): the walk to a far creature otherwise leaves the drawn pack to the members' damage and
    /// heals. It makes the loose creature its victim, which the rotation taunts, pulls and strikes from the walk; it stops or turns back
    /// only for one it does not reach or that its casts have not turned (\a stands: always, the puller waits where it is).
    /// True while it does not walk on.
    bool SecureDrawn(Player* tank, Run& run, uint32 now, bool movementOverridden, bool stands = false)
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
        if (bool reaches = false; !stands && TakesBackOnTheRun(tank, run, worst, elapsed, &reaches))
        {
            if (!reaches)
                return false;
            if (tank->IsMounted() || tank->HasAuraType(SPELL_AURA_MOUNTED))
                BotTravelMgr::Dismount(tank);
            if (tank->GetVictim() != worst)
                tank->Attack(worst, true);
            return false;
        }
        if (movementOverridden)
            return true;
        // Until its strikes reach it: a stop short of that watches the creature hit the member.
        bool const goes = !tank->IsWithinMeleeRange(worst) && OnMember(tank, run, worst)
            && BotPullChainOrders::PointClear(tank, run, worst->GetPositionX(), worst->GetPositionY(), worst->GetPositionZ())
            && !WayWakes(tank, run, worst->GetPositionX(), worst->GetPositionY(), worst->GetPositionZ());
        if (goes)
        {
            AbstractFollower* const chase = dynamic_cast<AbstractFollower*>(tank->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
            if ((!chase || chase->GetTarget() != worst) && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_secure"))
                tank->GetMotionMaster()->MoveChase(worst);
        }
        else if (tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_secure"))
        {
            // An idle generator alone leaves a chase in its slot, which moves the puller again.
            tank->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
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

    /// A later leg's creature is drawn first when it stands within this of the puller and the leg's own creature is not
    /// within `LATER_DRAW_SKIP_YD` (the taunt's range bounds both).
    constexpr float LATER_DRAW_YD = 30.0f;
    constexpr float LATER_DRAW_SKIP_YD = 40.0f;
    /// The gather's end: the puller stands until this share of the creatures fighting the party
    /// stands within `COLLAPSE_YD` of it (the reference's packs close to 6-9 yd round the tank before its area damage), or
    /// `COLLAPSE_MS` passes.
    constexpr float COLLAPSE_YD = BotPullApproach::MEET_NEAR_YD;
    /// A `Party` stand's own pack: the creatures within this of its spot (the first gather's Earthwhisper Tender 11000528
    /// stands 13 yd from it). The reference party fights them at the stand as the Brewmaster walks the pack back; drawn
    /// first, the Tender casts Earth Bolt at the puller from its spot for the whole gather.
    constexpr float STAND_OWN_YD = 20.0f;
    // A moved `Party` stand is looked for on rings `STAND_MOVE_STEP_YD` apart round the stand, out to STAND_MOVE_MAX_YD, on ground within
    // STAND_MOVE_MAX_DZ of the centre's height.
    constexpr float STAND_MOVE_MAX_YD = 40.0f;
    constexpr uint32 STAND_MOVE_BEARINGS = 12;
    constexpr float STAND_MOVE_MAX_DZ = 4.0f;
    // A waiting creature this much higher or lower than the puller is not looked at for a stand.
    constexpr float STAND_WAITS_DZ = 15.0f;
    // A stand moved to a summoner keeps this far from it (the puller draws it last on the way back to the stand).
    constexpr float STAND_SUMMONER_MIN_YD = 8.0f;

    // How many of the spots to meet the pack at are looked at, the best first, and how much longer than the straight line the way to one may be.
    constexpr uint32 MEET_TESTS = 12;
    constexpr float MEET_STRETCH = 1.25f;

    constexpr float COLLAPSE_SHARE = BotPullApproach::MEET_SHARE;
    constexpr uint32 COLLAPSE_MS = 8000;
    /// Where the gather in progress is brought to: the members' wait point, on the walk back to a `Party` stand the stand itself
    /// (the members take it later than the puller turns back, `MembersClose`).
    Position GatherWait(Run const& run)
    {
        if (run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party)
            return run.Pull.WalkRegroup ? run.Chain.StandPos : run.Chain.ChainWait;
        return run.Chain.ChainTrail.empty() ? Position(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ) : run.Chain.ChainWait;
    }

    /// Where the members of a gather that begins wait until the tank's trail leads on (`Rules::StopsAtHoldSpot`).
    Position GatherStop(Player* tank, Run const& run)
    {
        if (!run.Spot.HoldSpotSet)
            return tank->GetPosition();
        Position const spot(run.Spot.HoldX, run.Spot.HoldY, run.Spot.HoldZ);
        float spotYd = std::numeric_limits<float>::max(), tankYd = std::numeric_limits<float>::max();
        for (ObjectGuid const& guid : run.Pack)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
                && !BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
            {
                spotYd = std::min(spotYd, creature->GetExactDist2d(spot));
                tankYd = std::min(tankYd, creature->GetExactDist2d(tank));
            }
        return BotPullChainRules::StopsAtHoldSpot(spotYd, tankYd) ? spot : tank->GetPosition();
    }

    /// Whether the \a boss of a carry gather can be pulled now.
    bool BossPullable(Creature const* boss)
    {
        return boss->IsAlive() && !boss->IsInCombat() && !boss->IsImmuneToPC() && !boss->HasUnitFlag(UNIT_FLAG_NON_ATTACKABLE)
            && !boss->HasUnitFlag(UNIT_FLAG_UNINTERACTIBLE) && !InstanceBotInfo::Of(boss->GetInstanceScript()).GetBossAttackableInMs(boss);
    }

    /// How long after a refused cast of the draw it is tried again: at once when a dash still under way refused it.
    uint32 CastRetryMs(SpellCastResult result) { return result == SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW ? 100 : 1000; }

    /// The spell the puller draws \a target with now: its taunt when it is ready, within range and in sight, else a pull (\a pulls). 0 with none.
    uint32 ReadyDraw(Player* tank, Creature const* target, bool pulls)
    {
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(tank, BotRotationDsl::DerivedSpell::Taunt);
        SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, tank->GetMap()->GetDifficultyID()) : nullptr;
        if (info && tank->GetSpellHistory()->IsReady(info) && !tank->GetSpellHistory()->HasGlobalCooldown(info)
            && tank->IsWithinDistInMap(target, std::max(0.0f, info->GetMaxRange(false, tank) - DRAW_SLACK_YD)) && tank->IsWithinLOSInMap(target))
            return taunt;
        return !pulls || IsEncounterBoss(target) ? 0 : BotTankTools::ReadyPull(tank, target);
    }

    std::set<uint32> CastsOf(Creature const* creature);

    /// Whether \a creature casts at an enemy from afar with a cast time: it stands off from the stand while it does.
    bool CastsFromAfar(Creature const* creature)
    {
        constexpr float AFAR_YD = 20.0f;
        static std::mutex lock;
        static std::unordered_map<uint32, bool> byEntry;    // guarded by lock
        std::lock_guard<std::mutex> guard(lock);
        if (auto const found = byEntry.find(creature->GetEntry()); found != byEntry.end())
            return found->second;
        bool casts = false;
        for (uint32 const spell : CastsOf(creature))
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
                casts |= !info->IsPositive() && info->GetMaxRange(false) >= AFAR_YD && (info->CalcCastTime() > 0 || info->IsChanneled());
        byEntry[creature->GetEntry()] = casts;
        return casts;
    }

    /// The caster of \a leg's pack that a pull of the puller draws now: it would stand off from the stand, the rest walk in of themselves.
    Creature* CasterToPull(Player* tank, WalkLeg const& leg, uint32& spell)
    {
        auto const pulls = [&](ObjectGuid const& guid) -> Creature*
        {
            Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
            if (!creature || !creature->IsAlive() || creature->IsInCombat() || IsEncounterBoss(creature) || !tank->IsValidAttackTarget(creature)
                || !CastsFromAfar(creature))
                return nullptr;
            spell = BotTankTools::ReadyPull(tank, creature);
            return spell ? creature : nullptr;
        };
        if (Creature* const creature = pulls(leg.Target))
            return creature;
        for (ObjectGuid const& guid : leg.Members)
            if (Creature* const creature = pulls(guid))
                return creature;
        return nullptr;
    }

    /// \a tank strikes the creature of its gather that joined the fight with a pack drawn by a taunt on another one and that it has no threat on yet: the
    /// first heal turns such a creature on the healer. Of several the one whose blows are the hardest.
    bool StrikesUntouched(Player* tank, Run& run)
    {
        constexpr float AREA_MEETS_YD = 12.0f;      // one on its way to the tank from no farther meets its area strikes
        BotTankTools::Tag const strike = BotTankTools::GatherTag(tank);
        if (!strike.Spell || !BotTankTools::CanCast(tank, strike.Spell))
            return false;
        Creature* hardest = nullptr;
        for (auto const& [guid, alive] : run.PackAlive)
        {
            Creature* const creature = alive ? ObjectAccessor::GetCreature(*tank, guid) : nullptr;
            if (!creature || !creature->IsAlive() || !creature->IsInCombat() || IsEncounterBoss(creature) || run.Pull.Leftover.count(guid)
                || tank->IsWithinMeleeRange(creature) || (creature->GetVictim() == tank && tank->GetExactDist2d(creature) <= AREA_MEETS_YD)
                || !ThreatManager::CanHaveThreatList(creature) || !BotDungeonMgr::FightsParty(creature, tank->GetGroup())
                || creature->GetThreatManager().GetThreat(tank) > 0.0f || BotThreatPictures::TankStruck(tank, creature) || !tank->IsValidAttackTarget(creature)
                || !tank->IsWithinDistInMap(creature, std::max(0.0f, strike.RangeYd - DRAW_SLACK_YD)) || !tank->IsWithinLOSInMap(creature))
                continue;
            if (!hardest || creature->GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE) > hardest->GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE))
                hardest = creature;
        }
        if (!hardest)
            return false;
        BotAI::FaceForAction(tank, hardest);
        if (tank->CastSpell(hardest, strike.Spell, CastSpellExtraArgs()) != SPELL_CAST_OK)
            return false;
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "strike_untouched").UInt("chain", run.Chain.ChainId).UInt("entry", hardest->GetEntry())
            .Str("name", hardest->GetName()).UInt("spawn_id", hardest->GetSpawnId()).UInt("spell", strike.Spell).Real("distance", tank->GetExactDist(hardest))
            .Str("victim", hardest->GetVictim() ? hardest->GetVictim()->GetName() : std::string()).Emit();
        return true;
    }

    /// \a tank strikes a caster of its gather that already fights and stands off from its way, once, as it passes in reach of the spell it opens with
    /// (\a tank's pull where that is ready, else its gather's strike): the creature takes its threat from the first cast on. It walks on meanwhile.
    bool StrikesPassed(Player* tank, Run& run)
    {
        if (!run.Pull.WalkGather || run.Pull.WalkRegroup || tank->IsNonMeleeSpellCast(false))
            return false;
        BotTankTools::Tag const strike = BotTankTools::GatherTag(tank);
        for (WalkLeg& leg : run.Pull.WalkLegs)
        {
            auto const strikes = [&](ObjectGuid const& guid)
            {
                Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
                if (!creature || !creature->IsAlive() || !creature->IsInCombat() || IsEncounterBoss(creature) || !CastsFromAfar(creature)
                    || tank->IsWithinMeleeRange(creature) || !BotDungeonMgr::FightsParty(creature, tank->GetGroup()) || !tank->IsValidAttackTarget(creature)
                    || std::ranges::find(leg.Struck, guid) != leg.Struck.end() || BotThreatPictures::TankStruck(tank, creature))
                    return false;
                uint32 spell = BotTankTools::ReadyPull(tank, creature);
                if (!spell && strike.Spell && BotTankTools::CanCast(tank, strike.Spell)
                    && tank->IsWithinDistInMap(creature, std::max(0.0f, strike.RangeYd - DRAW_SLACK_YD)) && tank->IsWithinLOSInMap(creature))
                    spell = strike.Spell;
                if (!spell)
                    return false;
                BotAI::FaceForAction(tank, creature);
                if (tank->CastSpell(creature, spell, CastSpellExtraArgs()) != SPELL_CAST_OK)
                    return false;
                leg.Struck.push_back(guid);
                RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "strike_passed").UInt("chain", run.Chain.ChainId).UInt("entry", creature->GetEntry())
                    .Str("name", creature->GetName()).UInt("spawn_id", creature->GetSpawnId()).UInt("spell", spell).Real("distance", tank->GetExactDist(creature)).Emit();
                return true;
            };
            if (strikes(leg.Target) || std::ranges::any_of(leg.Members, strikes))
                return true;
        }
        return run.PullRoute.KeyLevel && StrikesUntouched(tank, run);
    }

    /// \a tank's way to a caster of its gather that stands off from its stand and casts, before it goes there: interrupted at the puller's feet the
    /// caster walks in with the pack, left alone it casts from afar for the whole fight. False: there is none, or it was interrupted.
    bool FetchesCaster(Player* tank, Run& run, uint32 now)
    {
        constexpr float OFF_STAND_YD = 20.0f;
        constexpr float FETCH_YD = 20.0f;           // reached and interrupted within FETCH_MAX_MS
        constexpr float FETCH_HP_PCT = 60.0f;
        constexpr uint32 FETCH_MAX_MS = 2500;       // a caster it does not reach in this time costs more of the draw than its casts
        constexpr uint32 KICK_SOON_MS = 2500;
        Run::PullState::FetchState& fetch = run.Pull.Fetch;
        if (fetch.Chain != run.Chain.ChainId)
        {
            fetch = {};
            fetch.Chain = run.Chain.ChainId;
        }
        if (fetch.Over || !run.PullRoute.KeyLevel || !run.Pull.WalkStopWhy.empty() || !run.Pull.WalkCarryBoss.IsEmpty() || !tank->IsInCombat())
            return false;
        auto const over = [&](char const* why)
        {
            fetch.Over = true;
            if (fetch.SinceMs)
                RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "fetch_end").Str("why", why).UInt("chain", run.Chain.ChainId)
                    .UInt("ms", getMSTimeDiff(fetch.SinceMs, now)).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
            return false;
        };
        uint32 leftMs = 0, recoveryMs = 0;
        SpellInfo const* const kick = sBotRotationMgr->KickSpellOf(tank, leftMs, recoveryMs);
        if (!kick || leftMs > KICK_SOON_MS || tank->GetHealthPct() < FETCH_HP_PCT)
            return over(!kick || leftMs > KICK_SOON_MS ? "no_interrupt" : "tank_health");
        if (fetch.SinceMs && getMSTimeDiff(fetch.SinceMs, now) > FETCH_MAX_MS)
            return over("bound");

        Creature* caster = fetch.Caster.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, fetch.Caster);
        if (!fetch.SinceMs)
        {
            auto const look = [&](ObjectGuid const& guid)
            {
                Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
                if (!creature || !creature->IsAlive() || IsEncounterBoss(creature) || !CastsFromAfar(creature) || (!creature->IsNonMeleeSpellCast(false) && creature->isMoving())
                    || !BotDungeonMgr::FightsParty(creature, tank->GetGroup()) || creature->IsImmunedToSpell(kick, MAX_EFFECT_MASK, tank)
                    || creature->GetExactDist2d(run.Chain.StandPos) <= OFF_STAND_YD || tank->GetExactDist2d(creature) > FETCH_YD
                    || !tank->IsWithinLOSInMap(creature))
                    return;
                if (!caster || tank->GetExactDist2d(creature) < tank->GetExactDist2d(caster))
                    caster = creature;
            };
            for (WalkLeg const& leg : run.Pull.WalkLegs)
            {
                look(leg.Target);
                std::ranges::for_each(leg.Members, look);
            }
            if (!caster)
                return over("none");
            fetch.Caster = caster->GetGUID();
            fetch.SinceMs = now ? now : 1;
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "fetch").UInt("chain", run.Chain.ChainId).UInt("entry", caster->GetEntry())
                .Str("name", caster->GetName()).UInt("spawn_id", caster->GetSpawnId()).Real("distance", tank->GetExactDist2d(caster))
                .Real("stand_yd", caster->GetExactDist2d(run.Chain.StandPos)).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
        }
        if (!caster || !caster->IsAlive())
            return over("gone");
        bool const casts = caster->IsNonMeleeSpellCast(false);
        // Another member's interrupt sent it on its way.
        if (!casts && caster->isMoving())
            return over("walks");
        if (BotRotationDetail::KickInRange(tank, kick, caster))
        {
            if (!casts || leftMs)
                return true;
            BotAI::FaceForAction(tank, caster);
            return tank->CastSpell(caster, kick->Id, CastSpellExtraArgs()) == SPELL_CAST_OK ? over("interrupted") : true;
        }
        MotionMaster* const motion = tank->GetMotionMaster();
        if ((motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE || !tank->isMoving() || getMSTimeDiff(fetch.MovedMs, now) > 1000)
            && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_fetch"))
        {
            fetch.MovedMs = now;
            Position to = caster->GetPosition();
            float const angle = caster->GetAbsoluteAngle(tank);
            to.m_positionX += std::cos(angle) * 2.0f;
            to.m_positionY += std::sin(angle) * 2.0f;
            motion->MovePoint(0, to.GetPositionX(), to.GetPositionY(), to.GetPositionZ(), true);
        }
        return true;
    }

    /// The seconds \a tank still draws: its walk over the creatures of the legs left, at its speed now. 0 on the walk back.
    float DrawLeftSec(Player* tank, Run const& run)
    {
        if (!run.Pull.WalkGather || run.Pull.WalkRegroup)
            return 0.0f;
        float x = tank->GetPositionX(), y = tank->GetPositionY(), yd = 0.0f;
        for (std::size_t i = run.Pull.WalkLegIdx; i < run.Pull.WalkLegs.size(); ++i)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target);
                creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
            {
                yd += std::hypot(creature->GetPositionX() - x, creature->GetPositionY() - y);
                x = creature->GetPositionX();
                y = creature->GetPositionY();
            }
        return yd / std::max(1.0f, BotPaceOrders::FootSpeed(tank));
    }

    /// The seconds until \a tank stands with the gather it draws.
    float SecToStandOf(Player* tank, Run const& run)
    {
        return run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party ? BotPullApproachOrders::PullerStandSec(tank, run) : DrawLeftSec(tank, run);
    }

    /// Whether \a tank can put its ground strike \a area at \a centre now without reaching a creature that is no part of its pull.
    bool AreaCastable(Player* tank, BotTankTools::Tag const& area, Position const& centre, float& radius)
    {
        if (!BotTankTools::CanCast(tank, area.Spell) || tank->GetExactDist(centre) > area.RangeYd
            || !tank->IsWithinLOS(centre.GetPositionX(), centre.GetPositionY(), centre.GetPositionZ() + tank->GetCollisionHeight()))
            return false;
        bool casterCentered = false;
        radius = BotDungeonMgr::EnemyAreaRadius(sSpellMgr->GetSpellInfo(area.Spell, tank->GetMap()->GetDifficultyID()), tank, casterCentered);
        return radius > 0.0f && !casterCentered && sBotDungeonMgr->AreaOpenAllowed(tank, centre.GetPositionX(), centre.GetPositionY(),
            centre.GetPositionZ(), radius, "gather_area", area.Spell, false);
    }

    /// The creature of \a leg's waiting pack round which \a tank's ground strike hits the most of it now, and \a hits, how many.
    Creature* AreaDraw(Player* tank, Run const& run, WalkLeg const& leg, BotTankTools::Tag const& area, uint32& hits)
    {
        hits = 0;
        if (!BotTankTools::CanCast(tank, area.Spell))
            return nullptr;
        // The last pack of a gather that is fought where it stands is the stand: the strike is due there.
        bool const atStand = run.Chain.StandKind != BotDungeonMgr::ChainStandKind::Party && run.Pull.WalkLegIdx + 1 >= run.Pull.WalkLegs.size();
        if (!atStand && !BotTankRules::AreaBackAtStand(BotTankTools::RecoverySec(tank, area.Spell), SecToStandOf(tank, run)))
            return nullptr;
        std::vector<Creature*> waiting;
        auto const add = [&](ObjectGuid const& guid)
        {
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive() && !creature->IsInCombat()
                && tank->IsValidAttackTarget(creature))
                waiting.push_back(creature);
        };
        add(leg.Target);
        for (ObjectGuid const& guid : leg.Members)
            add(guid);
        if (waiting.size() < BotTankRules::AREA_DRAW_MIN)
            return nullptr;
        Creature* best = nullptr;
        for (Creature* const centre : waiting)
        {
            float radius = 0.0f;
            if (!AreaCastable(tank, area, centre->GetPosition(), radius))
                continue;
            uint32 const count = uint32(std::ranges::count_if(waiting, [&](Creature const* other) { return centre->GetExactDist(other) <= radius; }));
            if (count > hits)
            {
                hits = count;
                best = centre;
            }
        }
        return best;
    }

    /// Whether the pack of \a leg, a later one of the walk, is drawn ahead of its turn (`BotPullApproach::DrawnAhead`).
    bool DrawnAhead(Player* tank, Run const& run, WalkLeg const& leg)
    {
        auto const waits = [&](ObjectGuid const& guid)
        {
            Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
            return creature && creature->IsAlive() && !creature->IsInCombat() && BotPullApproachOrders::SummonsKillFirst(creature)
                && !BotPullApproach::DrawnAhead(true, BotPullApproachOrders::FirstSummonSec(creature), SecToStandOf(tank, run));
        };
        return !waits(leg.Target) && std::ranges::none_of(leg.Members, waits);
    }

    /// Whether \a leg is the pack beside the place of the gather's `Tank` stand and \a tank is not there yet: it walks on to the place.
    bool AwaitsPlace(Player const* tank, Run const& run, WalkLeg const& leg)
    {
        return BotPullApproach::AwaitsPlace(run.Chain.TankPlace, leg.StandOwn, tank->GetExactDist2d(run.Chain.StandPos));
    }

    /// Whether a creature that fights only when it is hit stands beside \a target, in reach of what a strike at that one sets off.
    bool StaysUnlessHit(Player const* tank, Creature const* target)
    {
        std::list<Creature*> round;
        target->GetCreatureListWithOptionsInGrid(round, BotTankRules::APART_YD, FindCreatureOptions());
        return std::any_of(round.begin(), round.end(), [tank, target](Creature const* other)
        {
            return other != target && other->IsAlive() && !other->IsInCombat() && other->HasReactState(REACT_DEFENSIVE) && other->GetSpawnId()
                && !other->IsCritter() && tank->IsValidAttackTarget(other);
        });
    }

    /// Whether \a tank is about to draw the creature of its gather's leg from range (`BotPullApproach::WalksToDraw`).
    bool WalksToDraw(Player* tank, Run const& run, WalkLeg const& leg, Creature const* target)
    {
        if (!run.Pull.WalkGather || run.Pull.WalkRegroup || leg.Drawn || target->IsInCombat())
            return false;
        float const reachYd = DrawReachYd(tank, target, 0.0f);
        return reachYd > 0.0f && BotPullApproach::WalksToDraw(tank->GetDistance(target) - reachYd);
    }

    /// Whether and how a pack was drawn from the walk.
    enum class Drew : uint8 { No, Stays, RunsIn };

    /// Whether the puller draws the creature of the gather's leg \a index beside it (`BotPullApproach::DrawsBeside`); not where the walk up to it
    /// wakes others.
    bool DrawnBeside(Player* tank, Run& run, std::size_t index, Creature const* target)
    {
        if (!run.PullRoute.KeyLevel || !run.Pull.WalkGather || index >= run.Pull.WalkLegs.size() || target->IsInCombat())
            return false;
        bool const together = std::ranges::none_of(run.Pull.WalkLegs[index].Members, [&](ObjectGuid const& guid)
        {
            Creature const* const member = ObjectAccessor::GetCreature(*tank, guid);
            return member && member->IsAlive() && member->GetVehicleBase() != target && member->GetExactDist2d(target) > BotPullApproach::BESIDE_PACK_YD;
        });
        Creature const* next = nullptr;
        for (std::size_t i = index + 1; together && !next && i < run.Pull.WalkLegs.size(); ++i)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target); creature && creature->IsAlive() && !creature->IsInCombat())
                next = creature;
        if (!next)
            return false;
        float const turn = std::fabs(Position::NormalizeOrientation(target->GetAbsoluteAngle(next) - tank->GetAbsoluteAngle(target)));
        float const turnDeg = std::min(turn, 2.0f * float(M_PI) - turn) * 180.0f / float(M_PI);
        return BotPullApproach::DrawsBeside(together, target->GetExactDist2d(next), turnDeg)
            && !WayWakes(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
    }

    /// The puller draws the leg's creature on its walk (\a stops: from where it stands then): a pull on the pack's caster, else what
    /// `BotTankRules::DrawsWith` names. `BotTankRules::RunsIn`: whether it goes on into the pack.
    Drew RangedDraw(Player* tank, Run& run, Creature* target, WalkLeg& leg, uint32 now, bool stops)
    {
        if (tank->IsNonMeleeSpellCast(false) || (leg.DrawFailedMs && getMSTimeDiff(leg.DrawFailedMs, now) < leg.DrawRetryMs))
            return Drew::No;
        bool const fetches = Fetches(run, target, leg);
        if (!BotPullApproach::DrawsFrom(fetches, tank->GetExactDist2d(target)))
            return Drew::No;
        uint32 spell = 0;
        BotTankRules::DrawWith with = BotTankRules::DrawWith::Tool;
        bool const fromAfar = stops || EndsFar(leg, target, tank);
        if (Creature* const caster = fetches || IsEncounterBoss(target) ? nullptr : CasterToPull(tank, leg, spell))
            target = caster;
        else
        {
            BotTankTools::Tag const area = BotTankTools::GatherArea(tank);
            BotTankRules::DrawChoice choice;
            Creature* centre = nullptr;
            if (!IsEncounterBoss(target))
            {
                BotTankTools::Tag const strike = BotTankTools::GatherTag(tank);
                uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(tank, BotRotationDsl::DerivedSpell::Taunt);
                SpellInfo const* const info = taunt ? sSpellMgr->GetSpellInfo(taunt, tank->GetMap()->GetDifficultyID()) : nullptr;
                choice.HasStrike = strike.Spell && BotTankRules::ReachesLikeTaunt(strike.RangeYd, info ? info->GetMaxRange(false, tank) : 0.0f);
                choice.StrikeReady = choice.HasStrike && BotTankTools::CanCast(tank, strike.Spell)
                    && tank->IsWithinDistInMap(target, std::max(0.0f, strike.RangeYd - DRAW_SLACK_YD)) && tank->IsWithinLOSInMap(target);
                choice.StrikeAway = choice.HasStrike && BotTankRules::StrikeComesLate(BotTankTools::RemainingSec(tank, strike.Spell), tank->GetExactDist2d(target),
                    BotPaceOrders::FootSpeed(tank));
                choice.FromAfar = fromAfar;
                choice.Apart = StaysUnlessHit(tank, target) || !sBotDungeonMgr->ProcSpares(tank, target);
                centre = area.Spell ? AreaDraw(tank, run, leg, area, choice.InArea) : nullptr;
                spell = strike.Spell;
            }
            with = BotTankRules::DrawsWith(choice);
            if (with == BotTankRules::DrawWith::None)
                return Drew::No;
            if (with == BotTankRules::DrawWith::Area)
            {
                target = centre;
                spell = area.Spell;
            }
            else if (with == BotTankRules::DrawWith::Tool)
                spell = ReadyDraw(tank, target, !fetches);
        }
        if (!spell)
            return Drew::No;
        bool const strikes = with != BotTankRules::DrawWith::Tool;
        float const yd = tank->GetExactDist(target);
        if (stops && tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_draw"))
        {
            tank->GetMotionMaster()->MoveIdle();
            tank->StopMoving();
        }
        if (tank->IsMounted() || tank->HasAuraType(SPELL_AURA_MOUNTED))
            BotTravelMgr::Dismount(tank);
        // Travel Form casts no strike: the client leaves it first.
        if (tank->GetShapeshiftForm() == FORM_TRAVEL_FORM)
            tank->RemoveAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
        BotAI::FaceForAction(tank, target);
        SpellCastResult const result = with == BotTankRules::DrawWith::Area ? tank->CastSpell(target->GetPosition(), spell, CastSpellExtraArgs())
            : tank->CastSpell(target, spell, CastSpellExtraArgs());
        bool const cast = result == SPELL_CAST_OK;
        // A strike lands after its flight or with the ground's first tick: the next draw of the leg waits for it.
        constexpr uint32 STRIKE_LANDS_MS = 1500;
        leg.DrawFailedMs = cast && !strikes ? 0 : (now ? now : 1);
        leg.DrawRetryMs = cast ? STRIKE_LANDS_MS : CastRetryMs(result);
        // What it has drawn is not struck a second time in passing (`StrikesPassed`).
        if (cast)
            leg.Struck.push_back(target->GetGUID());
        if (cast && tank->GetVictim() != target)
            tank->Attack(target, true);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", cast ? "draw" : "draw_failed").UInt("cast_result", uint32(result)).UInt("chain", run.Chain.ChainId)
            .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
            .UInt("leg", run.Pull.WalkLegIdx).UInt("spell", spell).Str("with", !strikes ? "tool" : with == BotTankRules::DrawWith::Area ? "area" : "strike")
            .Bool("moving", tank->isMoving()).Real("distance", yd).Real("wait_yd", tank->GetExactDist2d(GatherWait(run)))
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, getMSTime()) / 1000.0).Emit();
        return !cast ? Drew::No : BotTankRules::RunsIn(with, fromAfar, BotTankTools::HasGatherSweep(tank)) ? Drew::RunsIn : Drew::Stays;
    }

    /// On the walk back to a `Party` stand the puller puts its ground strike on the stand just before it is there: the pack behind it is struck as it closes.
    void StandArea(Player* tank, Run& run, uint32 now)
    {
        if (run.Chain.StandKind != BotDungeonMgr::ChainStandKind::Party || !run.Pull.WalkRegroup || run.Pull.WalkCollapseMs
            || tank->IsNonMeleeSpellCast(false) || (run.Chain.AreaFailedMs && getMSTimeDiff(run.Chain.AreaFailedMs, now) < run.Chain.AreaRetryMs))
            return;
        float const standSec = tank->GetExactDist2d(run.Chain.StandPos) / std::max(1.0f, BotPaceOrders::FootSpeed(tank));
        uint32 const following = uint32(std::ranges::count_if(tank->getAttackers(), [&](Unit const* unit)
        {
            return unit->IsAlive() && unit->IsCreature() && unit->GetVictim() == tank;
        }));
        if (!BotTankRules::AreaAheadOfStand(standSec, following))
            return;
        BotTankTools::Tag const area = BotTankTools::GatherArea(tank);
        float radius = 0.0f;
        if (!area.Spell || !AreaCastable(tank, area, run.Chain.StandPos, radius))
            return;
        SpellCastResult const result = tank->CastSpell(run.Chain.StandPos, area.Spell, CastSpellExtraArgs());
        run.Chain.AreaFailedMs = result == SPELL_CAST_OK ? 0 : (now ? now : 1);
        run.Chain.AreaRetryMs = CastRetryMs(result);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "stand_area" : "stand_area_failed")
            .UInt("chain", run.Chain.ChainId).UInt("spell", area.Spell).UInt("cast_result", uint32(result)).UInt("following", following)
            .Real("stand_s", standSec).Real("tank_hp_pct", tank->GetHealthPct())
            .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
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

    bool GatherRing(Player* tank, Run& run, float toX, float toY)
    {
        if (!tank->IsInCombat() || !tank->HasSpell(GATHER_RING_SPELL) || tank->GetExactDist2d(toX, toY) < GATHER_RING_WALK_YD
            || tank->IsNonMeleeSpellCast(false)
            || (run.Chain.RingFailedMs && getMSTimeDiff(run.Chain.RingFailedMs, getMSTime()) < run.Chain.RingRetryMs))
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
        run.Chain.RingRetryMs = CastRetryMs(result);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "ring" : "ring_failed")
            .UInt("chain", run.Chain.ChainId).UInt("leg", run.Pull.WalkLegIdx).UInt("near", near).UInt("cast_result", uint32(result))
            .Real("walk_yd", tank->GetExactDist2d(toX, toY)).Real("tank_hp_pct", tank->GetHealthPct())
            .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, getMSTime()) / 1000.0).Emit();
        return result == SPELL_CAST_OK;
    }

    /// The creatures of \a leg that fight the party and that the puller has not struck; with \a untouched those it has no threat on.
    uint32 Unstruck(Player* tank, WalkLeg const& leg, bool untouched = false)
    {
        uint32 unstruck = 0;
        auto const count = [&](ObjectGuid const& guid)
        {
            Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
            if (!creature || !creature->IsAlive() || !ThreatManager::CanHaveThreatList(creature) || !BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
                return;
            float const threat = creature->GetThreatManager().GetThreat(tank);
            if (untouched ? threat <= 0.0f : !BotStandOpener::Struck(100.0f * threat / float(std::max<uint64>(creature->GetMaxHealth(), 1))))
                ++unstruck;
        };
        count(leg.Target);
        for (ObjectGuid const& guid : leg.Members)
            count(guid);
        return unstruck;
    }

    /// The creatures of \a leg that fight a member behind the puller (`OnMember`).
    uint32 OnMembers(Player* tank, Run const& run, WalkLeg const& leg)
    {
        auto const on = [&](ObjectGuid const& guid)
        {
            Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
            return creature && creature->IsAlive() && OnMember(tank, run, creature);
        };
        return uint32(on(leg.Target)) + uint32(std::count_if(leg.Members.begin(), leg.Members.end(), on));
    }

    /// Whether the puller of a key goes on from the end of a way at its taunt's range: the taunt cools down, and the walk to the creature wakes nobody else.
    bool WalksOnWithoutTaunt(Player* tank, Run& run, Creature const* target)
    {
        if (!run.PullRoute.KeyLevel || !BotTankTools::HasGatherSweep(tank))
            return false;
        uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(tank, BotRotationDsl::DerivedSpell::Taunt);
        return taunt && BotTankRules::WalksOnForDraw(BotTankTools::RemainingSec(tank, taunt))
            && !WayWakes(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
    }

    /// Whether the puller's next walk is the one to a stand apart from the pack it draws now: nothing after this leg is still to be drawn.
    bool GoesToStandNext(Player* tank, Run const& run)
    {
        if (run.Chain.StandKind != BotDungeonMgr::ChainStandKind::Party && !run.Chain.TankPlace)
            return false;
        auto const waits = [&](ObjectGuid const& guid)
        {
            Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
            return creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, tank->GetGroup());
        };
        for (std::size_t i = run.Pull.WalkLegIdx + 1; i < run.Pull.WalkLegs.size(); ++i)
            if (waits(run.Pull.WalkLegs[i].Target) || std::ranges::any_of(run.Pull.WalkLegs[i].Members, waits))
                return false;
        return true;
    }

    /// Where the pack of \a creatures carried into \a boss is fought until the boss can be pulled: `BotCarryRules::STAND_YD` of walk
    /// before the boss, on the puller's way to it, or the nearest point to that clear of every other creature. While spending spawns of the boss's gate are
    /// open it lies farther back on that way, clear of them (`BotGateRules::SPENDS_CLEAR_YD`), where a place is found.
    bool CarryStand(BotInstanceController& controller, Player* tank, Run const& run, Creature const* boss, std::vector<Creature*> const& creatures, Position& spot)
    {
        BotCarryRules::Point const goal{ boss->GetPositionX(), boss->GetPositionY(), boss->GetPositionZ() };
        std::vector<BotCarryRules::Point> points;
        auto const take = [&points](Movement::PointsArray const& way)
        {
            points.clear();
            for (G3D::Vector3 const& p : way)
                points.push_back({ p.x, p.y, p.z });
        };
        Movement::PointsArray way;
        if (BotSteer::WalkedPath(tank, goal.X, goal.Y, goal.Z, way))
            take(way);
        // From far away the path is cut short: the way of the pack, which stands nearer the boss, ends the same.
        for (auto it = creatures.rbegin(); it != creatures.rend() && !BotCarryRules::EndsAt(points, goal); ++it)
        {
            PathGenerator path(tank);
            if (path.CalculatePath((*it)->GetPositionX(), (*it)->GetPositionY(), (*it)->GetPositionZ(), goal.X, goal.Y, goal.Z))
                take(path.GetPath());
        }
        if (!BotCarryRules::EndsAt(points, goal))
        {
            RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "stand_cut").UInt("boss", boss->GetEntry())
                .Real("tank_yd", tank->GetExactDist2d(boss)).Emit();
            return false;
        }
        BotCarryRules::Point at = BotCarryRules::PointBefore(points, BotCarryRules::STAND_YD);
        std::vector<ObjectGuid> own;
        for (Creature const* const creature : creatures)
            own.push_back(creature->GetGUID());
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        uint32 tested = 0;
        auto const clear = [&](BotCarryRules::Point const& centre, Position& place)
        {
            return BotPullApproachOrders::ClearStandSpot(tank, run, { Position(centre.X, centre.Y, centre.Z) }, place, tested, blocker, blockerMargin, 0.0f,
                nullptr, 0.0f, &own);
        };
        std::vector<Position> const spends = BotGateOrders::SpendsOpen(controller, tank, run, boss->GetEntry());
        auto const besideSpend = [&spends](Position const& place)
        {
            return std::any_of(spends.begin(), spends.end(), [&place](Position const& open) { return open.GetExactDist2d(place) < BotGateRules::SPENDS_CLEAR_YD; });
        };
        bool found = clear(at, spot);
        if (found && besideSpend(spot))
            for (float yd = BotCarryRules::STAND_YD + BotGateRules::STAND_STEP_YD; yd <= BotGateRules::STAND_FAR_YD; yd += BotGateRules::STAND_STEP_YD)
            {
                BotCarryRules::Point const back = BotCarryRules::PointBefore(points, yd);
                if (Position place; !besideSpend(Position(back.X, back.Y, back.Z)) && clear(back, place) && !besideSpend(place))
                {
                    at = back;
                    spot = place;
                    break;
                }
            }
        RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", found ? "stand" : "stand_none").UInt("boss", boss->GetEntry())
            .Real("way_x", at.X).Real("way_y", at.Y).Real("x", found ? spot.GetPositionX() : 0.0f).Real("y", found ? spot.GetPositionY() : 0.0f)
            .Real("boss_yd", found ? spot.GetExactDist2d(boss) : -1.0f).UInt("spends_open", spends.size()).Bool("beside_spend", found && besideSpend(spot)).UInt("tested", tested)
            .UInt("blocker_entry", blocker ? blocker->GetEntry() : 0).Real("blocker_margin_yd", blockerMargin).Emit();
        return found;
    }
}

bool BotPullApproachOrders::WayRound(Player* tank, Run& run, Creature* target, std::vector<ObjectGuid> const& pack)
{
    uint32 const now = getMSTime();
    BotDungeonMgr::Run::PullRouteState& state = run.PullRoute;
    if (state.WayHead == target->GetGUID() && state.WayMs && getMSTimeDiff(state.WayMs, now) < WAY_KEEP_MS)
        return state.WayFound;

    G3D::Vector3 const from(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
    G3D::Vector3 const to(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
    WalkWorld const all = ReadThreats(tank, run, (from.x + to.x) / 2.0f, (from.y + to.y) / 2.0f,
        std::hypot(to.x - from.x, to.y - from.y) / 2.0f + WALK_SEARCH_SLACK_YD, std::min(from.z, to.z), std::max(from.z, to.z), WALK_MARGIN_YD);
    WalkWorld world;
    world.MarginYd = all.MarginYd;
    for (std::size_t i = 0; i < all.Threats.size(); ++i)
    {
        if (std::find(pack.begin(), pack.end(), all.Creatures[i]->GetGUID()) != pack.end())
            continue;
        world.Threats.push_back(all.Threats[i]);
        world.Creatures.push_back(all.Creatures[i]);
        world.Aggro.push_back(all.Aggro[i]);
    }
    world.Threats = BotPullApproach::Eased(std::move(world.Threats), world.Aggro, { from.x, from.y }, { to.x, to.y });

    state.WayHead = target->GetGUID();
    state.WayMs = now ? now : 1;
    float reachYd = 0.0f;
    LegWay way = RouteWay(tank, run, from, to, world, PullNumberOf(run, target->GetSpawnId()), nullptr, NoticedYd(tank, target), &reachYd);
    if (!way.Found)
        way = RoundLeg(tank, run, from, target, world, WALK_MARGIN_YD, 0.0f).Way;
    state.WayFound = way.Found;
    state.Way.clear();
    if (way.Found)
    {
        state.Way.push_back({ from.x, from.y });
        for (BotPullApproach::WalkPoint const& point : way.Waypoints)
            state.Way.push_back({ point.X, point.Y });
        state.Way.push_back({ to.x, to.y });
    }
    return state.WayFound;
}

std::vector<BotPatrolRules::Point> const& BotPullApproachOrders::WayTo(Player* tank, Run& run, Creature* target, std::vector<ObjectGuid> const& pack)
{
    WayRound(tank, run, target, pack);
    return run.PullRoute.Way;
}

BotPullApproach::FloorStep BotPullApproachOrders::FloorStepOf(Player* walker)
{
    return NavStep(walker);
}

BotPullApproach::RoundWay BotPullApproachOrders::FloorRound(Player* walker, BotPullApproach::Point to, std::vector<BotPullApproach::Threat> const& disks)
{
    BotPerf::Scope const scope(BotPerf::Id::FloorRound);
    BotPullApproach::RoundWay way = BotPullApproach::Round({ walker->GetPositionX(), walker->GetPositionY() }, walker->GetPositionZ(), to, disks,
        NavStep(walker), BotWayRules::FloorSearch());
    if (way.Found)
        BotPerf::CountActed(BotPerf::Id::FloorRound);
    return way;
}

BotPullApproach::RoundWay BotPullApproachOrders::CorridorRound(Player* walker, BotDungeonMgr::Run& run, BotPullApproach::WalkPoint const& to,
    std::vector<BotPullApproach::Threat> const& disks)
{
    LegWay const way = CorridorWay(walker, run, { walker->GetPositionX(), walker->GetPositionY(), walker->GetPositionZ() }, { to.X, to.Y, to.Z }, disks, 0);
    BotPullApproach::RoundWay round;
    round.Found = way.Found;
    round.Waypoints = way.Waypoints;
    round.Length = way.Length;
    return round;
}

bool BotPullApproachOrders::StandsAtPack(Player* tank, Run& run, Creature const* head)
{
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run);
    BotDungeonRoute::Pull const* const pull = route ? route->PullOfSpawn(head->GetSpawnId()) : nullptr;
    if (!pull || tank->GetExactDist2d(head) <= STAND_AT_PACK_YD)
        return false;
    for (uint64 const spawn : pull->Spawns)
        if (uint32 const chain = sBotDungeonMgr->PullChainOf(run.MapId, run.PullRoute.RouteId, spawn))
            return sBotDungeonMgr->ChainStandOf(run.MapId, chain).Kind == BotDungeonMgr::ChainStandKind::Tank;
    return false;
}

/// The chain the committed pack holds a spawn of and the run has not gathered yet (`bot_dungeon_pull_chain`), with its
/// spawns in ordinal order; 0 when none. On a route the chain holds its route pulls whole: a spawn no chain lists belongs to
/// the chain of the other spawns of its route pull.
uint32 BotPullApproachOrders::FindChain(Player* tank, Run& run, std::vector<ObjectGuid> const& pack, std::vector<uint64>& spawns)
{
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run);
    std::lock_guard<std::recursive_mutex> tablesLock(sBotDungeonMgr->_guideTablesMutex);
    auto const of = sBotDungeonMgr->_pullChainOf.find({ run.MapId, run.PullRoute.RouteId });
    if (of == sBotDungeonMgr->_pullChainOf.end())
        return 0;
    for (ObjectGuid const& guid : pack)
        if (Creature const* const member = ObjectAccessor::GetCreature(*tank, guid))
            if (auto const it = of->second.find(member->GetSpawnId()); it != of->second.end() && !run.Chain.ChainsDone.count(it->second))
            {
                spawns = sBotDungeonMgr->_pullChains[run.MapId][it->second];
                if (route)
                    spawns = BotDungeonRoute::WholePulls(*route, run.PullRoute.KeyLevel, std::move(spawns));
                return it->second;
            }
    if (!route)
        return 0;
    for (ObjectGuid const& guid : pack)
    {
        Creature const* const member = ObjectAccessor::GetCreature(*tank, guid);
        BotDungeonRoute::Pull const* const pull = member ? route->PullOfSpawn(member->GetSpawnId()) : nullptr;
        if (!pull || of->second.count(member->GetSpawnId()) || BotDungeonRoute::CarriedInto(*pull, run.PullRoute.KeyLevel))
            continue;
        for (uint64 const spawn : pull->Spawns)
            if (auto const it = of->second.find(spawn); it != of->second.end() && !run.Chain.ChainsDone.count(it->second))
            {
                spawns = BotDungeonRoute::WholePulls(*route, run.PullRoute.KeyLevel, sBotDungeonMgr->_pullChains[run.MapId][it->second]);
                return it->second;
            }
    }
    return 0;
}

uint32 BotPullApproachOrders::GatherOf(Player* tank, Run& run, std::vector<ObjectGuid> const& pack, std::vector<uint64>& spawns)
{
    uint32 const chain = FindChain(tank, run, pack, spawns);
    if (!chain)
        return 0;
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run);
    // A creature its own route pull carries into a boss later is no part of this gather.
    std::vector<uint64> own = BotDungeonRoute::WithoutCarried(route, spawns, run.PullRoute.KeyLevel,
        [&run](uint32 boss) { return run.Carry.Done.count(boss) != 0; });
    // Nor is one the route walks past: the capacity lane would project its damage and count it as a pack left over.
    spawns = BotDungeonRoute::WithoutWalkedPast(route, std::move(own), [&](uint64 spawn)
    {
        auto const range = tank->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
        return std::any_of(range.first, range.second, [&](auto const& entry)
            { return entry.second && !BotPullerOrders::RouteWalksPast(tank, run, entry.second); });
    });
    return spawns.empty() ? 0 : chain;
}

bool BotPullApproachOrders::AskGather(BotInstanceController& controller, Player* tank, Run& run, std::vector<Creature*> const& pack, uint32 now,
    BotGatherCapacity::Asked& asked)
{
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run);
    if (!route || pack.empty() || BotCarryOrders::IntoOf(run, pack.front()))
        return false;
    std::vector<ObjectGuid> guids;
    for (Creature const* const creature : pack)
        guids.push_back(creature->GetGUID());
    std::vector<uint64> spawns;
    uint32 const chain = GatherOf(tank, run, guids, spawns);
    if (!chain)
        return false;
    GoOn(controller, tank, run, *route, chain, spawns, false);
    asked.Head = pack.front();
    BotGatherCapacity::Choose(controller, tank, run, chain, spawns, route, now, &asked);
    return true;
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
        BotPullChainOrders::End(tank, run, now, chainReason);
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

namespace
{
    /// Whether the pack of \a leg holds a creature that imprisons members.
    bool LegJails(Player* tank, WalkLeg const& leg)
    {
        auto const jails = [&](ObjectGuid const& guid)
        {
            Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
            return creature && creature->IsAlive() && BotPullApproachOrders::Jails(creature);
        };
        return jails(leg.Target) || std::any_of(leg.Members.begin(), leg.Members.end(), jails);
    }

    /// The puller's distance to the nearest creature of the gather that imprisons members, does not fight yet and stands beside
    /// \a target: a draw of the target's pack brings it along. Below 0 without one.
    float BesideJailerYd(Player* tank, Run const& run, Creature const* target)
    {
        float nearest = -1.0f;
        auto look = [&](std::vector<ObjectGuid> const& guids)
        {
            for (ObjectGuid const& guid : guids)
                if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
                    && !creature->IsInCombat() && creature->GetExactDist2d(target) <= BotPullJail::BESIDE_YD
                    && BotPullApproachOrders::Jails(creature))
                {
                    float const yd = tank->GetExactDist2d(creature);
                    nearest = nearest < 0.0f ? yd : std::min(nearest, yd);
                }
        };
        look(run.Pack);
        for (WalkLeg const& leg : run.Pull.WalkLegs)
        {
            look({ leg.Target });
            look(leg.Members);
        }
        return nearest;
    }

    /// The living damage dealers of \a tank's party and how many of them are near it.
    void CountDealers(Player* tank, BotPullJail::View& view)
    {
        Group const* const group = tank->GetGroup();
        if (!group)
            return;
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member != tank && member->IsAlive()
                && member->GetMap() == tank->GetMap() && !sBotRotationMgr->IsPartyHealer(member))
            {
                float const yd = member->GetExactDist2d(tank);
                ++view.Dealers;
                view.Near += yd <= BotPullJail::NEAR_YD ? 1 : 0;
                view.Close += yd <= BotPullJail::CLOSE_YD ? 1 : 0;
            }
    }

    /// The next prison of the jailers that fight \a tank's party, at their SmartAI timers and the cast's time, and whether one holds a member.
    void ReadPrisons(Player* tank, BotPullJail::View& view)
    {
        std::set<Creature const*> jailers;
        Group const* const group = tank->GetGroup();
        if (!group)
            return;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            if (!member || !member->IsAlive() || member->GetMap() != tank->GetMap())
                continue;
            view.Prisoned = view.Prisoned || BotPullApproachOrders::Imprisoned(member);
            for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
                if (Creature const* const creature = combat->GetOther(member)->ToCreature(); creature && creature->IsAlive() && BotPullApproachOrders::Jails(creature))
                    jailers.insert(creature);
        }
        for (Creature const* const jailer : jailers)
        {
            int32 const ms = BotPullApproachOrders::PrisonLandsMs(jailer);
            // One whose prisons cannot be told leaves the next one unknown.
            if (ms < 0)
            {
                view.PrisonMs = -1;
                return;
            }
            view.PrisonMs = view.PrisonMs < 0 ? ms : std::min(view.PrisonMs, ms);
        }
    }

    /// Whether every jailer that fights \a tank's party is left over from the fight the puller walked on from.
    bool JailersLeft(Player* tank, Run const& run)
    {
        Group const* const group = tank->GetGroup();
        if (!group || run.Pull.Leftover.empty())
            return false;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->GetMap() == tank->GetMap())
                for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
                    if (Creature const* const creature = combat->GetOther(member)->ToCreature(); creature && creature->IsAlive()
                        && BotPullApproachOrders::Jails(creature) && !run.Pull.Leftover.count(guid))
                        return false;
        return true;
    }

    /// The wait before the leg of a creature that imprisons members, and before each further leg once one fights (`BotPullJail`).
    /// True while the puller waits (`JailStand`): the leg has no order then.
    bool JailHolds(BotOrder::Board& board, Player* tank, Run& run, WalkLeg const& leg, Creature* target, uint32 now)
    {
        auto& jail = run.Pull.Jail;
        if (!run.Pull.WalkCarryBoss.IsEmpty() || jail.Settled == leg.Target)
            return false;
        BotPullJail::View view;
        float const besideYd = BesideJailerYd(tank, run, target);
        view.LegJails = besideYd >= 0.0f || LegJails(tank, leg);
        bool const fights = BotPullApproachOrders::JailerFights(tank);
        view.JailerFights = BotPullJail::Holds(fights && BotPullApproachOrders::JailerHolds(tank), fights && JailersLeft(tank, run), run.Pull.OverlapPull != 0);
        view.Waiting = jail.Wait == BotPullJail::Wait::Party;
        view.Beside = run.Pull.OverlapBoss.IsEmpty();
        view.UnderWay = jail.UnderWay == leg.Target;
        view.AtStand = run.Pull.WalkGather && target->GetExactDist2d(run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party
            ? run.Chain.StandPos : GatherWait(run)) <= BotPullJail::DRAW_YD;
        BotPullJail::Wait const before = jail.Wait;
        if (jail.Leg != leg.Target)
        {
            jail.Leg = leg.Target;
            jail.PartyMs = 0;
            jail.HazardCheckMs = 0;
        }
        uint32 const elapsed = before != BotPullJail::Wait::None && jail.TickMs ? getMSTimeDiff(jail.TickMs, now) : 0;
        jail.TickMs = now;
        jail.HeldMs += elapsed;
        jail.PartyMs += before == BotPullJail::Wait::Party ? elapsed : 0;
        jail.PrisonMs += before == BotPullJail::Wait::Prison ? elapsed : 0;
        if (view.LegJails || fights)
        {
            view.LegYd = tank->GetExactDist2d(target);
            if (besideYd >= 0.0f)
                view.LegYd = std::min(view.LegYd, besideYd);
            for (ObjectGuid const& guid : leg.Members)
                if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive())
                    view.LegYd = std::min(view.LegYd, tank->GetExactDist2d(creature));
            CountDealers(tank, view);
            if (view.JailerFights)
                ReadPrisons(tank, view);
            if (!view.Prisoned && (view.PrisonMs < 0 || uint32(view.PrisonMs) > BotPullJail::PRISON_STAND_MS))
                jail.PrisonMs = 0;
            view.StoodMs = jail.PrisonMs;
            bool const asks = view.JailerFights ? view.Beside && !view.UnderWay && view.LegYd > BotPullJail::WALK_ON_YD : view.LegJails;
            if (asks && (!jail.HazardCheckMs || getMSTimeDiff(jail.HazardCheckMs, now) >= LEG_CHECK_MS))
            {
                jail.HazardCheckMs = now ? now : 1;
                jail.HazardMeets = BotShelterOrders::WindMeets(tank, target, view.JailerFights ? BotPullJail::PauseMs(view) : BotPullJail::TogetherMs(view))
                    && (view.JailerFights || !BotShelterOrders::DrawsThrough(tank));
            }
            view.HazardMeets = jail.HazardMeets;
        }
        view.PartyMs = jail.PartyMs;
        view.HeldMs = jail.HeldMs;
        view.FoughtHeldMs = BotPullJail::HeldFighting(run.Pull.WalkGather && run.Chain.ContactMs, jail.HeldMs - std::min(jail.HeldMs, jail.MemberMs), run.Chain.ContactHeldMs);
        BotPullJail::Wait const wait = BotPullJail::Decide(view);
        if (wait != before)
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", wait == BotPullJail::Wait::None ? "jail_go"
                : wait == BotPullJail::Wait::Leave ? "jail_leave" : "jail_wait").Str("why", BotPullJail::WaitName(wait)).UInt("chain", run.Chain.ChainId)
                .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
                .UInt("leg", run.Pull.WalkLegIdx).Bool("leg_jails", view.LegJails).Bool("jailer_fights", view.JailerFights).Real("leg_yd", view.LegYd)
                .UInt("dealers", view.Dealers).UInt("near", view.Near).UInt("close", view.Close).UInt("party_ms", view.PartyMs).UInt("held_ms", view.HeldMs)
                .UInt("fought_held_ms", view.FoughtHeldMs).Bool("hazard_meets", view.HazardMeets).Bool("at_stand", view.AtStand)
                .Bool("under_way", view.UnderWay).Int("prison_ms", view.PrisonMs).Bool("prisoned", view.Prisoned)
                .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        jail.Wait = wait == BotPullJail::Wait::Leave ? BotPullJail::Wait::None : wait;
        if (wait == BotPullJail::Wait::Leave)
        {
            // The controller's next step closes the leg as skipped.
            run.Chain.ChainSkipped.insert(leg.Target);
            return true;
        }
        if (wait == BotPullJail::Wait::None)
        {
            if ((view.LegJails || view.JailerFights) && BotPullJail::Settles(view))
                jail.Settled = leg.Target;
            else if (fights && view.LegYd > BotPullJail::WALK_ON_YD)
                jail.UnderWay = leg.Target;
            return false;
        }
        if (before == BotPullJail::Wait::None)
        {
            // The way is searched anew after the wait: a hold for a closed one does not run on through it.
            run.Pull.WalkHoldSinceMs = 0;
            // A walk stopped on its way goes on with the waypoints left.
            if (Order const* const order = view.UnderWay ? OpenOrder(board, run.Pull.WalkOrder) : nullptr)
            {
                std::vector<BotPullApproach::WalkPoint>& ahead = run.Pull.WalkLegs[run.Pull.WalkLegIdx].Waypoints;
                ahead.assign(order->Walk.Waypoints.begin() + std::min<std::size_t>(order->Walk.Next, order->Walk.Waypoints.size()), order->Walk.Waypoints.end());
            }
            CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
            if (tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_jail_wait"))
            {
                tank->GetMotionMaster()->MoveIdle();
                tank->StopMoving();
            }
        }
        // The members close up on the puller where it waits.
        if (run.Pull.WalkGather && run.Chain.StandKind != BotDungeonMgr::ChainStandKind::Party && tank->GetExactDist2d(run.Chain.ChainWait) > JAIL_WAIT_POINT_YD)
            BotPullChainOrders::StandAt(tank, run);
        return true;
    }

    /// The puller while it waits before a jailer's leg: in its shelter when the party seeks one (the gather otherwise keeps the
    /// puller out of the posture's shelter walk), else where it stands, on the creatures it drew. A draw a hazard interrupts has its own place.
    bool JailStand(Player* tank, Run& run, uint32 now, bool movementOverridden)
    {
        if (movementOverridden)
            return true;
        bool const cover = run.Pull.Jail.Wait == BotPullJail::Wait::Cover;
        float x = run.Pull.Jail.CoverPos.GetPositionX(), y = run.Pull.Jail.CoverPos.GetPositionY(), z = run.Pull.Jail.CoverPos.GetPositionZ();
        if ((cover || BotShelterOrders::TankSpot(tank, x, y, z)) && tank->GetExactDist2d(x, y) > 1.5f)
        {
            MotionMaster* const motion = tank->GetMotionMaster();
            if ((motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE || !tank->isMoving())
                && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_jail_shelter"))
                motion->MovePoint(0, x, y, z, true);
            return true;
        }
        if (SecureDrawn(tank, run, now, movementOverridden, true))
            return true;
        if (Unit* const victim = tank->GetVictim(); !victim || !tank->IsWithinMeleeRange(victim))
            for (Unit* const attacker : tank->getAttackers())
                if (attacker->IsAlive() && tank->IsWithinMeleeRange(attacker) && tank->IsValidAttackTarget(attacker))
                {
                    tank->Attack(attacker, true);
                    break;
                }
        FaceStandPack(tank, run.Pull.WalkCollapseTurns);
        return true;
    }
}

/// The gather's last step: the puller stands at its stand (`Advance`; a carry gather: in front of its boss) and the
/// creatures fighting the party close on it; the gather ends once `COLLAPSE_SHARE` of them stand within `COLLAPSE_YD` of the puller, or at
/// `COLLAPSE_MS`. A carry gather whose boss can be pulled does not wait for that (`BotCarryRules::GoesOnToBoss`)
/// when the party takes that boss beside the pack (`BotPrepOrders::BossHolds`).
void BotPullApproachOrders::Collapse(BotOrder::Board& board, Player* tank, Run& run, uint32 now)
{
    Group* const group = tank->GetGroup();
    uint32 fighting = 0, near = 0, loose = 0;
    float farYd = 0.0f;
    uint32 farEntry = 0;
    for (ObjectGuid const& guid : run.Pack)
    {
        Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
        if (!creature || !creature->IsAlive() || !BotDungeonMgr::FightsParty(creature, group))
            continue;
        ++fighting;
        if (creature->GetVictim() != tank && !creature->IsSessile())
            ++loose;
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
        run.Pull.WalkCollapseAsked = false;
        // The stand's start: the lust lane and the rotation gate `stand_ms` read it.
        if (run.Chain.StandKind != BotDungeonMgr::ChainStandKind::None)
        {
            uint32 const standMs = getMSTime();
            run.Chain.StandAtMs = standMs ? standMs : 1;
        }
        if (run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party)
            run.Chain.ChainWait = run.Chain.StandPos;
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
    // A pack carried to a boss that can be pulled closes on the puller at the boss.
    bool goesOn = false;
    if (Creature* const boss = run.Pull.WalkCarryBoss.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, run.Pull.WalkCarryBoss); boss && fighting)
    {
        std::string healer;
        bool const pullable = BossPullable(boss) || BotCarryOrders::LeavesForBoss(tank, run, boss);
        float const mana = BotPrepOrders::HealerManaFloor(tank, run, healer);
        std::vector<Creature*> pack;
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature != boss)
                pack.push_back(creature);
        // What an earlier fight left on the party comes to the boss too.
        for (GroupReference const& reference : group->GetMembers())
            if (Player* const member = reference.GetSource(); member && member->IsInMap(tank))
                for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
                    if (Creature* const creature = combat->GetOther(member)->ToCreature(); creature && creature != boss && creature->IsAlive()
                        && !creature->IsControlledByPlayer() && BotDungeonMgr::AnswersFight(creature)
                        && std::find(pack.begin(), pack.end(), creature) == pack.end())
                        pack.push_back(creature);
        BotControllerRef const controller = BotControllerRef::OfObject(tank);
        BotDungeonPrepRules::BossDemand const demand = controller ? BotGatherCapacity::DemandOf(*controller, tank, run, boss, pack) : BotDungeonPrepRules::BossDemand();
        goesOn = BotCarryRules::GoesOnToBoss(pullable, loose, BotDungeonPrepRules::HealerTakesBoss(mana, demand),
            !BotPullApproach::StopsDraw(tank->GetHealthPct(), -1.0f));
        // The projection is asked once, as the puller comes to its stand or as the boss is first worth the walk: refused, the pack closes
        // on it there and is fought.
        double killSec = -1.0;
        if (fresh)
            run.Carry.Floor.Takes = false;
        if (pullable && !run.Pull.WalkCollapseAsked)
        {
            run.Pull.WalkCollapseAsked = true;
            run.Carry.Floor.Takes = goesOn && controller && BotPrepOrders::BossHolds(*controller, tank, run, boss, pack, killSec);
        }
        // The puller of a boss whose floor hurts outside waits at the stand for the members to be on it, however long the pack closes.
        BotBossFloorRules::Answer const floor = run.Carry.Floor.Takes ? BotBossFloorOrders::Ask(tank, run, boss, now) : BotBossFloorRules::Answer::Refused;
        bool const able = BotCarryRules::GoesOnToBoss(pullable, 0, BotDungeonPrepRules::HealerTakesBoss(mana, demand),
            !BotPullApproach::StopsDraw(tank->GetHealthPct(), -1.0f));
        if (able && (floor == BotBossFloorRules::Answer::Waits || (floor == BotBossFloorRules::Answer::Begins && !goesOn && spent < BotBossFloorRules::WAIT_MS)))
            return;
        goesOn = goesOn && floor == BotBossFloorRules::Answer::Begins;
        // Only a door that would shut a creature of the pack out is waited for: the rest follows the puller to the boss.
        if (goesOn && spent < BotCarryRules::FOLLOW_WAIT_MS
            && std::any_of(pack.begin(), pack.end(), [&](Creature const* creature) { return BotBossFloorOrders::LeavesOutside(boss, tank, creature); }))
        {
            if (fresh)
                RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "pack_waits").UInt("boss", boss->GetEntry()).UInt("fighting", fighting)
                    .UInt("near", near).Real("far_yd", farYd).UInt("far_entry", farEntry).Real("boss_yd", tank->GetExactDist2d(boss)).Emit();
            return;
        }
        if (!goesOn)
            BotBossFloorOrders::Release(run);
    }
    if (!fresh && !stacked && !goesOn && spent < COLLAPSE_MS)
        return;
    if (fresh && !stacked && !goesOn)
    {
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "collapse_begin").UInt("chain", run.Chain.ChainId)
            .UInt("fighting", fighting).UInt("near", near).Real("far_yd", farYd).UInt("far_entry", farEntry)
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        return;
    }
    RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", stacked ? "collapsed" : goesOn ? "goes_on" : "collapse_bound").UInt("chain", run.Chain.ChainId)
        .UInt("fighting", fighting).UInt("near", near).Real("far_yd", farYd).UInt("far_entry", farEntry).UInt("stand_ms", spent)
        .UInt("turns", run.Pull.WalkCollapseTurns)
        .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    std::string const why = run.Pull.WalkStopWhy.empty() ? "gathered" : run.Pull.WalkStopWhy;
    EndPlan(board, tank, run, now, why.c_str(), OrderState::Landed, Reason::None, why.c_str());
}

bool BotPullApproachOrders::ClearStandSpot(Player* tank, BotDungeonMgr::Run const& run, std::initializer_list<Position> centres, Position& spot,
    uint32& tested, Creature*& blocker, float& blockerMargin, float minYd, BotPatrolOrders::StandWatch const* watch, float maxYd,
    std::vector<ObjectGuid> const* own, bool straight)
{
    Map* const map = tank->GetMap();
    // What waits is woken from a stand within its aggro radius though a corner hides it now: the fight and the members' spells move round it.
    std::vector<BotPullApproach::Threat> waiting;
    for (auto const& [spawnId, creature] : map->GetCreatureBySpawnIdStore())
        if (creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && !creature->IsCritter() && creature->HasReactState(REACT_AGGRESSIVE)
            && std::fabs(creature->GetPositionZ() - tank->GetPositionZ()) <= STAND_WAITS_DZ && WaitsHostile(tank, creature, BotWayRules::WAKES_SOON_MS)
            && std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) == run.Pack.end()
            && (!own || std::find(own->begin(), own->end(), creature->GetGUID()) == own->end()))
            waiting.push_back({ creature->GetPositionX(), creature->GetPositionY(), AggroRadius(creature, tank), spawnId });
    for (Position const& centre : centres)
        for (float ring = minYd; ring <= (maxYd > 0.0f ? maxYd : STAND_MOVE_MAX_YD); ring += STAND_MOVE_STEP_YD)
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
                if (BotPullApproach::StandsIn({ x, y }, waiting) || (straight && BotPullApproach::FirstOnWalk({ tank->GetPositionX(), tank->GetPositionY() },
                    { { x, y } }, waiting) >= 0))
                    continue;
                Creature* nearest = nullptr;
                float margin = 0.0f;
                if (watch && BotPatrolOrders::ReachedAt(tank, *watch, x, y, z, &nearest) >= 0.0f)
                {
                    if (!blocker)
                        blocker = nearest;
                    continue;
                }
                Movement::PointsArray way;
                if (sBotDungeonMgr->ClearOfUnengaged(tank, run, x, y, z, nearest, margin, BOT_DUNGEON_PARTY_SPREAD_YD, false, 0.0f, own)
                    && (!watch || BotSteer::WalkedPath(tank, x, y, z, way)))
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

bool BotPullApproachOrders::WaitPlaceMoves(Player* tank, BotDungeonMgr::Run const& run, Position const& place, Position& spot)
{
    if (!run.PullRoute.KeyLevel)
        return false;
    bool const held = std::ranges::any_of(tank->GetMap()->GetCreatureBySpawnIdStore(), [&](auto const& entry)
        {
            Creature* const creature = entry.second;
            return creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && creature->HasReactState(REACT_AGGRESSIVE)
                && std::fabs(creature->GetPositionZ() - place.GetPositionZ()) <= STAND_WAITS_DZ
                && creature->GetExactDist2d(place) < AggroRadius(creature, tank) + BotWayRules::MARGIN_YD
                && std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) == run.Pack.end()
                && !BotDungeonDetail::PatrolPathOf(creature) && WaitsHostile(tank, creature, BotWayRules::WAKES_SOON_MS);
        });
    if (!held)
        return false;
    Creature* blocker = nullptr;
    float blockerMargin = 0.0f;
    uint32 tested = 0;
    return ClearStandSpot(tank, run, { place }, spot, tested, blocker, blockerMargin, STAND_MOVE_STEP_YD);
}

bool BotPullApproachOrders::LeaveDrawPlace(BotInstanceController& controller, Player* tank, Run& run, uint32 now)
{
    // A pack carried to a boss is fought at the boss, which waits there itself.
    if (!run.PullRoute.KeyLevel || !run.Pull.WalkCarryBoss.IsEmpty())
        return false;
    Position const here = tank->GetPosition();
    Position spot;
    Creature* blocker = nullptr;
    float blockerMargin = 0.0f;
    uint32 tested = 0;
    // The nearest clear place round the puller, then round the place the gather was planned at; one no patrol comes to before any other.
    Group const* const group = tank->GetGroup();
    BotPatrolOrders::StandWatch const watch = BotPatrolOrders::WatchOf(tank, here, [&](Creature const* creature)
        {
            return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end() || BotDungeonMgr::FightsParty(creature, group);
        }, 0.0f, BotGatherCapacity::KillLeftSec(controller, run.Group, now));
    // Clear of what stands there, and no patrol notices the party before the fight ends.
    BotPatrolOrders::StandWatch const noticing = BotPatrolOrders::Noticing(watch);
    if (ClearStandSpot(tank, run, { here }, spot, tested, blocker, blockerMargin, 0.0f, &noticing, STAND_MOVE_STEP_YD * 0.5f) || !tested)
        return false;
    if (!blocker)
        sBotDungeonMgr->ClearOfUnengaged(tank, run, here.GetPositionX(), here.GetPositionY(), here.GetPositionZ(), blocker, blockerMargin, BOT_DUNGEON_PARTY_SPREAD_YD);
    bool const plans = run.Chain.FightChain && run.Chain.FightChain == run.Chain.ChainId && tank->GetExactDist2d(run.Chain.FightPos) <= STAND_MOVE_MAX_YD;
    Creature* other = nullptr;
    float otherMargin = 0.0f;
    bool watched = true, planned = false, found = false;
    for (BotPatrolOrders::StandWatch const* const minded : { &watch, &noticing, static_cast<BotPatrolOrders::StandWatch const*>(nullptr) })
    {
        watched = minded != nullptr;
        planned = false;
        found = ClearStandSpot(tank, run, { here }, spot, tested, other, otherMargin, STAND_MOVE_STEP_YD, minded, STAND_PATROL_MAX_YD, nullptr, true);
        if (!found && plans)
            planned = found = ClearStandSpot(tank, run, { run.Chain.FightPos }, spot, tested, other, otherMargin, 0.0f, minded, STAND_MOVE_STEP_YD, nullptr, true);
        if (found)
            break;
    }
    float const spotYd = found ? tank->GetExactDist2d(spot) : -1.0f;
    bool const leaves = BotPullApproach::LeavesDrawPlace(false, found, spotYd);
    RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", leaves ? "stand_moved" : "stand_beside").UInt("chain", run.Chain.ChainId)
        .UInt("entry", blocker ? blocker->GetEntry() : 0).UInt("spawn_id", blocker ? uint32(blocker->GetSpawnId()) : 0)
        .Real("creature_yd", blocker ? tank->GetExactDist2d(blocker) : -1.0f).Real("from_x", here.GetPositionX()).Real("from_y", here.GetPositionY())
        .Real("x", leaves ? spot.GetPositionX() : 0.0f).Real("y", leaves ? spot.GetPositionY() : 0.0f).Real("spot_yd", spotYd)
        .Bool("planned", planned).Bool("patrol_clear", found && watched).UInt("tested", tested).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
    if (!leaves)
        return false;
    run.Chain.StandKind = BotDungeonMgr::ChainStandKind::Party;
    run.Chain.StandPos = spot;
    run.Chain.StandMoved = true;
    return true;
}

Position BotPullApproachOrders::TrimmedStand(Player* tank, BotDungeonMgr::Run const& run, Position const& stand, std::vector<Creature*> const& creatures,
    std::vector<ObjectGuid> const* own, bool& found, uint32& tested, Creature*& blocker, float& blockerMargin)
{
    found = true;
    if (std::any_of(creatures.begin(), creatures.end(), [&](Creature const* creature) { return creature->GetExactDist2d(stand) <= STAND_OWN_YD; }))
        return stand;
    Position const start = GatherStop(tank, run);
    Position spot;
    found = ClearStandSpot(tank, run, { stand, start }, spot, tested, blocker, blockerMargin, 0.0f, nullptr, 0.0f, own);
    return found ? spot : start;
}

/// The stand of a gather that holds the creature whose death ends the instance's hazard: the first place beside it that no waiting creature
/// reaches and the puller can walk to becomes the party's (`MakePlan`). Null with \a stand kept when there is none.
Creature* BotPullApproachOrders::StandAtEnder(Player* tank, Run const& run, uint32 chain, std::vector<Creature*> const& stops, BotDungeonMgr::ChainStand& stand)
{
    std::vector<Position> places;
    Creature* const ender = BotShelterOrders::EnderStands(tank, stops, places);
    if (!ender)
        return nullptr;
    Creature* blocker = nullptr;
    float blockerMargin = 0.0f;
    uint32 tested = 0;
    Position spot;
    bool const found = std::any_of(places.begin(), places.end(), [&](Position const& place)
    {
        Movement::PointsArray way;
        return ClearStandSpot(tank, run, { place }, spot, tested, blocker, blockerMargin, 0.0f, nullptr, STAND_MOVE_STEP_YD * 0.5f)
            && BotSteer::WalkedPath(tank, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), way);
    });
    RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", found ? "stand_ender" : "stand_ender_none").UInt("chain", chain)
        .UInt("entry", ender->GetEntry()).UInt("spawn_id", uint32(ender->GetSpawnId())).Real("x", found ? spot.GetPositionX() : 0.0f)
        .Real("y", found ? spot.GetPositionY() : 0.0f).Real("ender_yd", found ? ender->GetExactDist2d(spot) : -1.0f).UInt("tested", tested)
        .UInt("blocker_entry", blocker ? blocker->GetEntry() : 0).Real("blocker_margin_yd", blockerMargin).Emit();
    if (!found)
        return nullptr;
    stand.Kind = BotDungeonMgr::ChainStandKind::Party;
    stand.Pos = spot;
    stand.Tags.clear();
    return ender;
}

/// The stand of a gather that holds \a summoner, a creature that summons where it stands: \a stand is kept or moved (`MakePlan`).
void BotPullApproachOrders::StandForSummoner(Player* tank, Run const& run, uint32 chain, std::vector<Creature*> const& stops, Creature& summoner,
    BotDungeonMgr::ChainStand& stand)
{
    bool const had = stand.Kind != BotDungeonMgr::ChainStandKind::None;
    Position const from = had ? stand.Pos : summoner.GetPosition();
    float const firstSec = FirstSummonSec(&summoner);
    float const reachYd = std::max(STAND_OWN_YD, BotPullApproach::BroughtYd(firstSec, summoner.GetSpeed(MOVE_RUN)));
    uint32 const path = PatrolPathOf(&summoner);
    std::vector<BotPatrolRules::TrackPoint> const track = path ? PatrolTrackOf(&summoner, path, float(BOT_DUNGEON_CHAIN_GATHER_MS) / 1000.0f)
        : std::vector<BotPatrolRules::TrackPoint>();
    float const linkYd = std::max(0.0f, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS));
    // Where the summoner is drawn once the others are: the tag creatures are a member's while the stand keeps them.
    float drawSec = 0.0f;
    auto const drawnAt = [&](bool tags)
    {
        std::vector<BotPullApproach::Stop> others;
        for (Creature const* const creature : stops)
            if (creature != &summoner && !(tags && std::find(stand.Tags.begin(), stand.Tags.end(), creature->GetSpawnId()) != stand.Tags.end()))
                others.push_back({ creature->GetPositionX(), creature->GetPositionY(), 0, 0 });
        drawSec = BotPullApproach::DrawWalkYd({ tank->GetPositionX(), tank->GetPositionY() }, others, linkYd, { from.GetPositionX(), from.GetPositionY() })
            / (BotPullApproach::DRAW_PACE * std::max(1.0f, BotPaceOrders::FootSpeed(tank)));
        if (track.empty())
            return summoner.GetPosition();
        BotPatrolRules::TrackPoint const at = BotPatrolRules::PlaceAt(track, drawSec);
        return Position(at.X, at.Y, at.Z);
    };
    Position place = drawnAt(true);
    auto const standFor = [&]
    {
        BotPullApproach::Point const guide = { from.GetPositionX(), from.GetPositionY() };
        BotPullApproach::Point const brought = BotPullApproach::SummonerStand(guide, { place.GetPositionX(), place.GetPositionY() }, reachYd);
        return had && !stand.Tags.empty() ? BotPullApproach::TaggedStand(guide, brought) : brought;
    };
    BotPullApproach::Point want = standFor();
    // The tag creatures stay the tagger's while it is at the moved stand with them no later than the puller.
    auto const keepsTags = [&](float x, float y)
    {
        if (BotPullChainRules::KeepsTags(from.GetExactDist2d(x, y)))
            return true;
        std::vector<BotPullApproach::Stop> tags;
        float lastYd = 0.0f;
        for (Creature const* const creature : stops)
            if (std::find(stand.Tags.begin(), stand.Tags.end(), creature->GetSpawnId()) != stand.Tags.end())
            {
                tags.push_back({ creature->GetPositionX(), creature->GetPositionY(), 0, 0 });
                lastYd = std::max(lastYd, creature->GetExactDist2d(x, y));
            }
        float const pace = BotPullApproach::DRAW_PACE * std::max(1.0f, BotPaceOrders::FootSpeed(tank));
        return BotPullChainRules::TagsLate(BotPullApproach::DrawWalkYd({ tank->GetPositionX(), tank->GetPositionY() }, tags, linkYd, { x, y }), lastYd,
            playerBaseMoveSpeed[MOVE_RUN], drawSec * pace + place.GetExactDist2d(x, y), pace);
    };
    if (had && !stand.Tags.empty() && !keepsTags(want.first, want.second))
    {
        stand.Tags.clear();
        place = drawnAt(false);
        want = standFor();
    }
    Position spot = from;
    Creature* blocker = nullptr;
    float blockerMargin = 0.0f;
    uint32 tested = 0;
    char const* result = "stand_kept";
    if (!had || place.GetExactDist2d(from) > reachYd)
    {
        // On the way from the summoner to the stand at the reach of its run, where the puller walks to; none clear there: beside it.
        float const f = reachYd / std::max(reachYd, place.GetExactDist2d(from));
        Position const centre(want.first, want.second, place.GetPositionZ() + f * (from.GetPositionZ() - place.GetPositionZ()));
        Movement::PointsArray way;
        bool found = had && ClearStandSpot(tank, run, { centre }, spot, tested, blocker, blockerMargin)
            && BotSteer::WalkedPath(tank, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), way);
        if (!found)
            found = ClearStandSpot(tank, run, { place }, spot, tested, blocker, blockerMargin, STAND_SUMMONER_MIN_YD);
        result = found ? "stand_summoner" : "stand_summoner_none";
        if (found)
        {
            if (!keepsTags(spot.GetPositionX(), spot.GetPositionY()))
                stand.Tags.clear();
            stand.Kind = BotDungeonMgr::ChainStandKind::Party;
            stand.Pos = spot;
        }
        else
            spot = from;
    }
    RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", result).UInt("chain", chain)
        .UInt("summoner_entry", summoner.GetEntry()).Real("from_x", had ? from.GetPositionX() : 0.0f).Real("from_y", had ? from.GetPositionY() : 0.0f)
        .Bool("had_stand", had).Real("x", spot.GetPositionX()).Real("y", spot.GetPositionY()).Real("summoner_yd", place.GetExactDist2d(spot))
        .Real("summoner_x", place.GetPositionX()).Real("summoner_y", place.GetPositionY()).Real("draw_sec", drawSec).Real("first_summon_sec", firstSec)
        .Real("reach_yd", reachYd).UInt("tags", uint32(stand.Tags.size())).UInt("tested", tested).UInt("blocker_entry", blocker ? blocker->GetEntry() : 0)
        .Real("blocker_margin_yd", blockerMargin).Emit();
}

/// A keystone's gather that the bound leaves room in goes on to the next route pulls whose nearest creature stands within
/// `Bot.Dungeon.OverlapPullYards` of it (`BotDungeonRoute::GoesOnTo`); a gather or a pull with a `Party` stand of its own is fought there alone.
/// The gather of a route given to the party holds what the log's does.
void BotPullApproachOrders::GoOn(BotInstanceController& controller, Player* tank, Run const& run, BotDungeonRoute::Route const& route, uint32 chain, std::vector<uint64>& spawns, bool logged)
{
    uint32 const gatherMax = run.GatherMax ? *run.GatherMax : sBotConfig->Dungeon.GatherMaxCreatures;
    auto const partyStand = [&](uint32 of) { return sBotDungeonMgr->ChainStandOf(run.MapId, of).Kind == BotDungeonMgr::ChainStandKind::Party; };
    if (!run.PullRoute.KeyLevel || !gatherMax || partyStand(chain) || !BotInstanceController::RouteGivenTo(run.Group).empty())
        return;
    Map* const map = tank->GetMap();
    auto const livingOf = [&](uint64 spawn) -> Creature*
    {
        auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
        for (auto it = range.first; it != range.second; ++it)
            if (Creature* const creature = it->second; creature && creature->IsAlive() && IsFightableHostile(tank, creature)
                && !BotAI::HoldsUnreachable(tank, creature->GetGUID()))
                return creature;
        return nullptr;
    };
    auto const chainOf = [&](uint64 spawn) -> uint32
    {
        std::lock_guard<std::recursive_mutex> tablesLock(sBotDungeonMgr->_guideTablesMutex);
        auto const of = sBotDungeonMgr->_pullChainOf.find({ run.MapId, run.PullRoute.RouteId });
        if (of == sBotDungeonMgr->_pullChainOf.end())
            return 0;
        auto const it = of->second.find(spawn);
        return it == of->second.end() ? 0 : it->second;
    };
    std::vector<uint64> const more = BotDungeonRoute::GoesOnTo(route, run.PullRoute.KeyLevel, spawns, gatherMax,
        [&](uint64 spawn) { return livingOf(spawn) != nullptr; }, [&](BotDungeonRoute::Pull const& pull, std::vector<uint64> const& gather)
    {
        if (BotPassageOrders::OpenBefore(controller, tank, run, pull.Number))
            return false;
        float nearest = std::numeric_limits<float>::max();
        for (uint64 const spawn : pull.Spawns)
        {
            if (uint32 const own = chainOf(spawn); own && partyStand(own))
                return false;
            Creature const* const creature = livingOf(spawn);
            if (!creature)
                continue;
            if (BotCarryOrders::Waits(run, creature))
                return false;
            for (uint64 const in : gather)
                if (Creature const* const member = livingOf(in))
                    nearest = std::min(nearest, member->GetExactDist(creature));
        }
        return nearest <= sBotConfig->Dungeon.OverlapPullYards;
    });
    if (more.empty())
        return;
    if (logged)
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "goes_on").UInt("chain", chain).UInt("spawns", spawns.size())
            .UInt("added", more.size()).UInt("next_pull", route.PullOfSpawn(more.front())->Number).UInt("last_pull", route.PullOfSpawn(more.back())->Number).Emit();
    spawns.insert(spawns.end(), more.begin(), more.end());
}

/// Makes the plan of an asked pull: the gather's legs (a chained pull) or the one leg to the head, each leg's way.
float BotPullApproachOrders::PlaceMarginYd(Player* tank, Run const& run, Position const& place, std::vector<Creature*> const& own)
{
    std::vector<ObjectGuid> drawn;
    for (Creature const* const creature : own)
        drawn.push_back(creature->GetGUID());
    Creature* nearest = nullptr;
    float margin = 0.0f;
    sBotDungeonMgr->ClearOfUnengaged(tank, run, place.GetPositionX(), place.GetPositionY(), place.GetPositionZ(), nearest, margin, 0.0f, false, 0.0f, &drawn);
    return margin;
}

bool BotPullApproachOrders::GoesToPlace(Player* tank, Run const& run)
{
    return run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Tank && run.Pull.WalkCarryBoss.IsEmpty()
        && BotPullApproach::GoesToPlace(run.Chain.TankPlace, !run.Pull.WalkStopWhy.empty(), tank->GetExactDist2d(run.Chain.StandPos),
            PlaceMarginYd(tank, run, run.Chain.StandPos, {}));
}

bool BotPullApproachOrders::MeetsPack(BotInstanceController& controller, Player* tank, Run& run, uint32 now)
{
    if (!run.PullRoute.KeyLevel || run.Chain.StandKind != BotDungeonMgr::ChainStandKind::Tank || !run.Pull.WalkCarryBoss.IsEmpty()
        || !run.Pull.WalkStopWhy.empty())
        return false;
    std::vector<BotPullApproach::Comer> pack;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
            && BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
            pack.push_back({ { creature->GetPositionX(), creature->GetPositionY() },
                creature->IsSessile() || creature->HasUnitState(UNIT_STATE_ROOT) ? 0.0f : creature->GetSpeed(MOVE_RUN) });
    if (pack.empty())
        return false;
    BotPullApproach::Point const from{ tank->GetPositionX(), tank->GetPositionY() };
    BotPullApproach::Point const place = GoesToPlace(tank, run) ? BotPullApproach::Point{ run.Chain.StandPos.GetPositionX(), run.Chain.StandPos.GetPositionY() } : from;
    std::vector<BotPullApproach::Comer> members;
    if (Group* const group = tank->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member != tank && member->IsAlive() && member->GetMap() == tank->GetMap()
                && member->GetGUID() != run.Chain.Tagger)
                members.push_back({ { member->GetPositionX(), member->GetPositionY() }, BotPaceOrders::FootSpeed(member) });
    std::vector<BotPullApproach::MeetSpot> const spots = BotPullApproach::MeetSpots(from, place, BotPaceOrders::FootSpeed(tank), pack, members);
    if (spots.empty())
        return false;
    std::vector<BotPullApproach::Threat> grounds;
    for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE))
        if (StandGround(hazard))
        {
            float x = 0.0f, y = 0.0f;
            BotHazard::GetCentre(hazard, x, y);
            grounds.push_back({ x, y, hazard.Radius + tank->GetCombatReach() });
        }
    bool const inGround = BotPullApproach::StandsIn(from, grounds);
    // The pack is fought where it is met: a patrol nobody pulls may not come there before the fight ends.
    Group const* const group = tank->GetGroup();
    BotPatrolOrders::StandWatch const watch = BotPatrolOrders::WatchOf(tank, tank->GetPosition(), [&](Creature const* creature)
        {
            return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end() || BotDungeonMgr::FightsParty(creature, group);
        }, 0.0f, BotGatherCapacity::KillLeftSec(controller, run.Group, now));
    uint32 tested = 0, ground = 0, ways = 0, wakes = 0, patrols = 0;
    for (BotPullApproach::MeetSpot const& spot : spots)
    {
        if (BotPullApproach::StandsIn(spot.At, grounds) || (!inGround && BotPullApproach::EndsAtGround(from, spot.At, grounds)))
        {
            ++ground;
            continue;
        }
        if (++tested > MEET_TESTS)
            break;
        Movement::PointsArray way;
        float wayYd = 0.0f;
        if (spot.WalkYd > 0.0f && BotSteer::WalkedPath(tank, spot.At.first, spot.At.second, tank->GetPositionZ(), way))
            for (std::size_t i = 1; i < way.size(); ++i)
                wayYd += (way[i] - way[i - 1]).length();
        if (spot.WalkYd > 0.0f && (way.size() < 2 || wayYd > MEET_STRETCH * spot.WalkYd
            || std::hypot(way.back().x - spot.At.first, way.back().y - spot.At.second) > BotPullApproach::STAND_LEAVE_MIN_YD))
        {
            ++ways;
            continue;
        }
        Position const at(spot.At.first, spot.At.second, way.empty() ? tank->GetPositionZ() : way.back().z);
        if (!BotPullApproach::HoldsPlace(PlaceMarginYd(tank, run, at, {})) || WayWakes(tank, run, at.GetPositionX(), at.GetPositionY(), at.GetPositionZ()))
        {
            ++wakes;
            continue;
        }
        if (!BotPullApproach::MeetsClear(BotPatrolOrders::ReachedAt(tank, watch, at.GetPositionX(), at.GetPositionY(), at.GetPositionZ(), nullptr, true)))
        {
            ++patrols;
            continue;
        }
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "meets").UInt("chain", run.Chain.ChainId).Real("x", at.GetPositionX())
            .Real("y", at.GetPositionY()).Real("walk_yd", spot.WalkYd).Real("closes_sec", spot.Sec).Real("party_late_sec", spot.LateSec).Real("place_sec", BotPullApproach::ClosesSec(place, pack))
            .Real("place_yd", std::hypot(spot.At.first - place.first, spot.At.second - place.second)).UInt("pack", pack.size())
            .UInt("ground", ground).UInt("ways", ways).UInt("wakes", wakes).UInt("patrols", patrols).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
        run.Chain.StandKind = BotDungeonMgr::ChainStandKind::Party;
        run.Chain.StandPos = at;
        run.Chain.StandMoved = true;
        return true;
    }
    RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "meets_none").UInt("chain", run.Chain.ChainId).UInt("spots", spots.size())
        .UInt("ground", ground).UInt("ways", ways).UInt("wakes", wakes).UInt("patrols", patrols).Emit();
    return false;
}

namespace
{
    /// How long the walk of a gather's puller to its \a stand takes, when the puller stands in the hazard's reach out of combat and the hazard
    /// comes first: the gather waits for the next calm. Nothing when it begins now. The walk is counted straight on without the drawn packs:
    /// their detours are ridden out faster than a plain run. The wait lasts one hazard at most, however long another wait holds the pull after
    /// it (\a sincePullMs: since the pull was chosen).
    /// The gather begins all the same where the calm holds the draw of its nearest creature (\a pack) and the walk with it to a shelter beside the
    /// puller: the party fights what is drawn there through the hazard, and the puller draws the rest after it.
    std::optional<uint32> CalmEndsDraw(Player* tank, Position const* stand, std::vector<Creature*> const& pack, uint32 sincePullMs)
    {
        constexpr uint32 ONE_HAZARD_MS = 50000;
        constexpr uint32 BESIDE_MS = 6000;
        if (!stand || tank->IsInCombat() || sincePullMs >= ONE_HAZARD_MS)
            return std::nullopt;
        Movement::PointsArray way;
        if (!BotSteer::WalkedPath(tank, stand->GetPositionX(), stand->GetPositionY(), stand->GetPositionZ(), way))
            return std::nullopt;
        float yd = 0.0f;
        for (std::size_t i = 1; i < way.size(); ++i)
            yd += (way[i] - way[i - 1]).length();
        uint32 const drawMs = uint32(yd / std::max(baseMoveSpeed[MOVE_RUN], tank->GetSpeed(MOVE_RUN)) * float(IN_MILLISECONDS));
        // Nothing is left of the calm at the stand: the gather is fought there or at the shelter next to it.
        if (BotShelterOrders::CalmHolds(tank, { tank->GetPosition() }, drawMs, 1))
            return std::nullopt;
        auto const nearest = std::min_element(pack.begin(), pack.end(),
            [tank](Creature const* a, Creature const* b) { return tank->GetExactDist2d(a) < tank->GetExactDist2d(b); });
        float const reachYd = BotTankTools::GatherTag(tank).RangeYd;
        if (nearest != pack.end() && !BotPullApproachOrders::Jails(*nearest) && tank->GetExactDist2d(*nearest) <= reachYd
            && BotShelterOrders::ShelterBeside(tank, tank->GetPosition(), BESIDE_MS) && !BotShelterOrders::WindMeets(tank, *nearest, 0, reachYd))
            return std::nullopt;
        return drawMs;
    }
}

void BotPullApproachOrders::MakePlan(BotInstanceController& controller, Player* tank, Run& run, uint32 now)
{
    Creature* const head = ObjectAccessor::GetCreature(*tank, run.Pull.WalkHead);
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run);
    Group* const group = tank->GetGroup();

    // A chained pull the committed pack holds a spawn of: its living spawns join the pack and are drawn one by one. A
    // carried route pull (`route ... into BOSS`) of the head is gathered with every other pull carried into the same boss and
    // fought at a stand before the boss, which the puller pulls once it can be (`BotPrepOrders::UpdateLeftover`).
    std::vector<uint64> chainSpawns;
    uint32 chain = 0;
    bool trimmed = false;
    Creature* carryBoss = nullptr;
    // The place the guide marks for the carried pack: the stand of the pull chain that holds its spawns.
    BotDungeonMgr::ChainStand carryPlace;
    if (run.Pull.WalkChainAllowed && !run.Chain.ChainGathering && !BotPrepOrders::FightsBesidesLeftover(run, tank))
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
            std::lock_guard<std::recursive_mutex> tablesLock(sBotDungeonMgr->_guideTablesMutex);
            if (auto const of = sBotDungeonMgr->_pullChainOf.find({ run.MapId, run.PullRoute.RouteId }); of != sBotDungeonMgr->_pullChainOf.end())
                for (uint64 const spawn : chainSpawns)
                    if (auto const it = of->second.find(spawn); it != of->second.end())
                    {
                        run.Chain.ChainsDone.insert(it->second);
                        if (carryPlace.Kind != BotDungeonMgr::ChainStandKind::Party)
                            carryPlace = sBotDungeonMgr->ChainStandOf(run.MapId, it->second);
                    }
        }
        else if ((chain = GatherOf(tank, run, run.Pack, chainSpawns)))
        {
            std::vector<Creature*> pack;
            for (uint64 const spawn : chainSpawns)
            {
                auto const range = tank->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
                for (auto it = range.first; it != range.second; ++it)
                    if (it->second && it->second->IsAlive() && IsFightableHostile(tank, it->second) && !BotAI::HoldsUnreachable(tank, it->second->GetGUID()))
                        pack.push_back(it->second);
            }
            BotDungeonMgr::ChainStand const fixed = sBotDungeonMgr->ChainStandOf(run.MapId, chain);
            uint32 const sincePullMs = run.Pull.PackStartedMs ? getMSTimeDiff(run.Pull.PackStartedMs, now) : 0;
            if (std::optional<uint32> const drawMs = CalmEndsDraw(tank, fixed.Place(), pack, sincePullMs))
            {
                RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "calm_wait").UInt("chain", chain).UInt("draw_ms", *drawMs)
                    .UInt("since_pull_ms", sincePullMs).Emit();
                run.Pull.WalkAskedMs = now ? now : 1;
                return;
            }
            if (BotPatrolOrders::GatherHolds(controller, tank, run, pack, fixed.Place(), now))
            {
                run.Pull.WalkAskedMs = now ? now : 1;
                return;
            }
            GoOn(controller, tank, run, *route, chain, chainSpawns);
            trimmed = BotGatherCapacity::Choose(controller, tank, run, chain, chainSpawns, route, now);
        }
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
                    || BotPullerOrders::RouteWalksPast(tank, run, creature))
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

    // One pack brought to a fight is a gather too: a walk to its head alone would open on it, and the puller, whose attackers stand at
    // the fight, turn back to them. The stand is where the puller holds the fight now.
    bool const gathersMore = chain && (added || (carryBoss && living));
    bool const stays = gathersMore && route && run.Pull.OverlapPull && [&]()
    {
        uint32 fighting = 0, waiting = 0;
        bool onePull = true;
        float farYd = 0.0f;
        // The fight before the pull is no part of the committed pack, but for what the chain holds of it.
        std::set<ObjectGuid> all(run.Pull.Leftover);
        all.insert(run.Pack.begin(), run.Pack.end());
        for (ObjectGuid const& guid : all)
        {
            Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
            if (!creature || !creature->IsAlive())
                continue;
            if (BotDungeonMgr::FightsParty(creature, group))
            {
                ++fighting;
                continue;
            }
            if (std::find(run.Pack.begin(), run.Pack.end(), guid) == run.Pack.end())
                continue;
            BotDungeonRoute::Pull const* const pull = route->PullOfSpawn(creature->GetSpawnId());
            ++waiting;
            onePull = onePull && pull && pull->Number == run.Pull.OverlapPull;
            farYd = std::max(farYd, tank->GetExactDist2d(creature));
        }
        return BotPullApproach::FightStays(fighting, waiting && onePull, farYd, sBotDungeonMgr->ChainStandOf(run.MapId, chain).Kind == BotDungeonMgr::ChainStandKind::Party);
    }();
    bool const brings = head && !carryBoss && BotPullApproach::BringsToFight(gathersMore && !stays, run.Pull.OverlapPull != 0, !run.Pull.OverlapBoss.IsEmpty(), !run.Pull.Leftover.empty());
    uint32 const guideChain = chain;
    if (brings)
    {
        chain = BESIDE_CHAIN_BIT | run.Pull.OverlapPull;
        stops.clear();
        ordinal.clear();
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
            {
                stops.push_back(creature);
                ordinal.push_back(1);
            }
    }
    bool const gather = gathersMore || (brings && !stops.empty());
    std::vector<WalkLeg> legs;
    BotDungeonMgr::ChainStand stand = gather && !carryBoss ? sBotDungeonMgr->ChainStandOf(run.MapId, chain) : BotDungeonMgr::ChainStand();
    bool const marked = gather && carryBoss && carryPlace.Kind == BotDungeonMgr::ChainStandKind::Party;
    if (marked)
    {
        stand = carryPlace;
        RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", "stand_marked").UInt("boss", carryBoss->GetEntry())
            .Real("x", stand.Pos.GetPositionX()).Real("y", stand.Pos.GetPositionY()).Real("boss_yd", stand.Pos.GetExactDist2d(carryBoss)).Emit();
    }
    else if (gather && carryBoss && CarryStand(controller, tank, run, carryBoss, stops, stand.Pos))
        stand.Kind = BotDungeonMgr::ChainStandKind::Party;
    // A pack far from the fight is fought where it stands: the party and what is left of the fight go there with the puller. Not from a fight that
    // goes on where it is.
    bool const goesThere = brings && !BotPrepOrders::FetchesToFight(controller, run) && std::any_of(stops.begin(), stops.end(),
        [&](Creature const* creature) { return tank->GetExactDist2d(creature) > BotDungeonPrepRules::OVERLAP_NEAR_YD; });
    if (gather && goesThere)
    {
        stand.Kind = BotDungeonMgr::ChainStandKind::Tank;
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "goes_there").UInt("chain", chain).UInt("route_pull", run.Pull.OverlapPull)
            .UInt("creatures", stops.size()).UInt("beside", run.Pull.Leftover.size()).Emit();
    }
    else if (gather && brings)
    {
        stand.Kind = BotDungeonMgr::ChainStandKind::Party;
        stand.Pos = tank->GetPosition();
        // The puller may hold the fight beside another waiting pack: the one it brings is fought at the nearest place clear of it.
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        uint32 tested = 0;
        if (Position spot; ClearStandSpot(tank, run, { stand.Pos }, spot, tested, blocker, blockerMargin))
            stand.Pos = spot;
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "brings_one").Real("moved_yd", tank->GetExactDist2d(stand.Pos)).UInt("chain", chain).UInt("route_pull", run.Pull.OverlapPull)
            .UInt("creatures", stops.size()).UInt("beside", run.Pull.Leftover.size()).Real("x", stand.Pos.GetPositionX()).Real("y", stand.Pos.GetPositionY()).Emit();
    }
    // A trimmed gather that leaves a `Party` stand's own pack out is not fought beside that waiting pack: the stand moves to the
    // nearest point round it (then round the puller's start) that no waiting creature's aggro radius plus the party's spread
    // reaches, on the ground and in sight of where it was looked for from; none found: where the puller started.
    if (trimmed && !brings && stand.Kind == BotDungeonMgr::ChainStandKind::Party
        && std::none_of(stops.begin(), stops.end(), [&](Creature const* creature) { return creature->GetExactDist2d(stand.Pos) <= STAND_OWN_YD; }))
    {
        Position const from = stand.Pos;
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        uint32 tested = 0;
        bool found = false;
        Position const spot = TrimmedStand(tank, run, from, stops, nullptr, found, tested, blocker, blockerMargin);
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", found ? "stand_moved" : "stand_dropped").UInt("chain", chain)
            .Real("from_x", from.GetPositionX()).Real("from_y", from.GetPositionY()).Real("x", spot.GetPositionX())
            .Real("y", spot.GetPositionY()).Real("moved_yd", from.GetExactDist2d(spot))
            .UInt("tested", tested).UInt("blocker_entry", blocker ? blocker->GetEntry() : 0).Real("blocker_margin_yd", blockerMargin).Emit();
        if (found)
        {
            stand.Pos = spot;
            if (!BotPullChainRules::KeepsTags(from.GetExactDist2d(spot)))
                stand.Tags.clear();
        }
        else
            stand = BotDungeonMgr::ChainStand();
    }
    // The place of a `Tank` stand is no place while a creature the gather leaves out would notice the party there, nor for a part of the gather
    // that has no creature near it.
    float placeYd = std::numeric_limits<float>::max();
    for (Creature const* const creature : stops)
        placeYd = std::min(placeYd, creature->GetExactDist2d(stand.Pos));
    if (stand.Placed() && (!BotPullApproach::KeepsPlace(trimmed, placeYd) || !BotPullApproach::HoldsPlace(PlaceMarginYd(tank, run, stand.Pos, stops))))
    {
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "place_dropped").UInt("chain", chain)
            .Real("x", stand.Pos.GetPositionX()).Real("y", stand.Pos.GetPositionY()).Bool("trimmed", trimmed).Emit();
        stand.Pos = Position();
    }
    // A creature of the gather that summons a kill-first immobile creature (a Spirit of Hunger's Starvation Effigy, cast a
    // few seconds after its aggro where it stands): it is drawn last, at the stand, so what it summons appears in the stack.
    // The stand stays while the summoner, run to it from where it is drawn (a patrol: where its walk has it by then), is there by
    // its first summon; else it moves toward that place just as far as needed. With no stand line: the clear spot nearest it.
    Creature* summoner = nullptr;
    if (gather && !carryBoss)
        for (Creature* const creature : stops)
            if (SummonsKillFirst(creature) && (!summoner || tank->GetExactDist2d(creature) > tank->GetExactDist2d(summoner)))
                summoner = creature;
    // A creature of the gather whose death ends the instance's hazard is fought where it stands, inside the area it makes round itself: from
    // outside nobody can strike it, and it does not come. The gather's other creatures are drawn first and brought there.
    Creature* const ender = gather && !carryBoss ? StandAtEnder(tank, run, chain, stops, stand) : nullptr;
    if (summoner && !ender && stand.Kind != BotDungeonMgr::ChainStandKind::Tank)
        StandForSummoner(tank, run, chain, stops, *summoner, stand);
    std::vector<ObjectGuid> tags;
    Player* tagger = nullptr;
    if (stand.Kind == BotDungeonMgr::ChainStandKind::Party && !stand.Tags.empty())
    {
        // A `Party` stand's tag creatures are a member's to draw that can send them to the tank: the damage dealer with a threat
        // redirect and the preferred ranged tag (`BotPullChainOrders::RangedTagRank`), the nearest the first of them among equals;
        // the puller's legs leave them out. Without such a member the puller draws them: creatures drawn by anyone else strike it
        // all the way to the stand.
        for (uint64 const spawn : stand.Tags)
            for (std::size_t i = 0; i < stops.size(); ++i)
                if (stops[i]->GetSpawnId() == spawn && !BotDungeonMgr::FightsParty(stops[i], group))
                    tags.push_back(stops[i]->GetGUID());
        Creature const* const first = tags.empty() ? nullptr : ObjectAccessor::GetCreature(*tank, tags.front());
        float best = std::numeric_limits<float>::max();
        if (first && group)
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && member != tank && member->IsAlive() && member->GetMap() == tank->GetMap()
                    && !sBotLfgMgr->IsPartyTank(member) && !sBotRotationMgr->IsPartyHealer(member) && sBotMgr->IsDrivenBot(member->GetGUID())
                    && BotPullChainOrders::RangedTag(member) && BotPullChainOrders::ThreatRedirect(member))
                    if (float const yd = member->GetExactDist2d(first) + 1000.0f * float(BotPullChainOrders::RangedTagRank(member)); yd < best)
                    {
                        best = yd;
                        tagger = member;
                    }
        // Only a member's creatures are left when none of the puller's legs has one to draw: the chain would end as it begins,
        // which stops the tagger, and begin again for the same creatures. The puller draws them itself.
        auto const pullerDraws = [&](Creature const* creature)
        {
            return creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, group)
                && std::find(tags.begin(), tags.end(), creature->GetGUID()) == tags.end();
        };
        if (std::none_of(stops.begin(), stops.end(), pullerDraws) && std::none_of(run.Pack.begin(), run.Pack.end(),
                [&](ObjectGuid const& guid) { return pullerDraws(ObjectAccessor::GetCreature(*tank, guid)); }))
            tagger = nullptr;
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
        // The committed pack's creatures outside the chain come after the chain's, nearest first. The pack holds the tagger's
        // creatures too: they are no legs of the puller's.
        for (ObjectGuid const& guid : run.Pack)
            if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); creature && creature->IsAlive()
                && std::find(stops.begin(), stops.end(), creature) == stops.end() && !BotDungeonMgr::FightsParty(creature, group)
                && std::find(tags.begin(), tags.end(), guid) == tags.end())
            {
                stops.push_back(creature);
                ordinal.push_back(UINT32_MAX);
            }
        // The gather draws pack by pack: the creatures one draw brings (those within the assistance radius of each other,
        // a formation whose members assist each other) are one leg, drawn on its nearest creature. A chain on a run with a
        // named route goes pull by pull (its pulls are numbered as the logged party hit them), on one with the guide's own route
        // nearest pack first over all its pulls; within that, with a `Party` stand, in the order of the shortest walk that ends at
        // the stand. A chain without a route goes in the chain's own order.
        std::vector<BotPullApproach::Stop> points;
        for (std::size_t i = 0; i < stops.size(); ++i)
        {
            BotDungeonRoute::Pull const* const pull = route ? route->PullOfSpawn(stops[i]->GetSpawnId()) : nullptr;
            uint32 const groupKey = route ? BotPullApproach::GatherGroup(ordinal[i], run.PullRoute.RouteId != 0, pull ? pull->Number : 0) : ordinal[i];
            uint64 link = 0;
            if (FormationInfo const* const formation = sFormationMgr->GetFormationInfo(stops[i]->GetSpawnId());
                formation && (formation->GroupAI & FLAG_MEMBERS_ASSIST_MEMBER) == FLAG_MEMBERS_ASSIST_MEMBER)
                link = formation->LeaderSpawnId;
            points.push_back({ stops[i]->GetPositionX(), stops[i]->GetPositionY(), groupKey, link });
        }
        float const linkYd = std::max(0.0f, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS));
        BotPullApproach::Point const standPoint{ stand.Pos.GetPositionX(), stand.Pos.GetPositionY() };
        bool const toStand = route && stand.Place();
        for (std::vector<uint32> const& pack : BotPullApproach::GatherPacks({ tank->GetPositionX(), tank->GetPositionY() }, points, linkYd,
            toStand ? &standPoint : nullptr))
        {
            WalkLeg leg{ stops[pack.front()]->GetGUID(), stops[pack.front()]->GetEntry(), stops[pack.front()]->GetSpawnId(), {}, false };
            for (std::size_t k = 1; k < pack.size(); ++k)
                leg.Members.push_back(stops[pack[k]]->GetGUID());
            legs.push_back(std::move(leg));
        }
        // The place of the fight keeps clear of the patrols the gather leaves out for as long as it is projected to last: a `Party`
        // stand, or the place of the last draw, that one comes near moves to the nearest free point, where the members wait
        // and the puller brings the pack. A stand without a fixed place holds at this one (`PatrolStep`).
        run.Chain.FightChain = 0;
        BotPatrolOrders::FightPlace fought;
        if (run.PullRoute.KeyLevel && !legs.empty())
        {
            std::vector<Creature*> drawn;
            for (WalkLeg const& leg : legs)
            {
                for (ObjectGuid const& guid : leg.Members)
                    if (Creature* const creature = ObjectAccessor::GetCreature(*tank, guid))
                        drawn.push_back(creature);
                if (Creature* const creature = ObjectAccessor::GetCreature(*tank, leg.Target))
                    drawn.push_back(creature);
            }
            if (summoner)
                drawn.push_back(summoner);
            std::vector<Position> places = BotPatrolOrders::PlacesOf(drawn);
            if (stand.Place() || places.empty())
                places.assign(1, stand.Pos);
            Position const place = places.front();
            std::vector<ObjectGuid> own;
            for (Creature const* const creature : stops)
                own.push_back(creature->GetGUID());
            fought = BotPatrolOrders::PlaceOf(tank, run, places, own, true, BotGatherCapacity::KillLeftSec(controller, run.Group, now));
            if (fought.PatrolSec >= 0.0f)
                RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", fought.Moved ? "stand_patrol" : "stand_patrol_none").UInt("chain", chain)
                    .Str("kind", stand.Kind == BotDungeonMgr::ChainStandKind::Party ? "party" : stand.Kind == BotDungeonMgr::ChainStandKind::Tank ? "tank" : "none")
                    .Real("from_x", place.GetPositionX()).Real("from_y", place.GetPositionY()).Real("x", fought.Pos.GetPositionX())
                    .Real("y", fought.Pos.GetPositionY()).Real("moved_yd", place.GetExactDist2d(fought.Pos)).Real("patrol_sec", fought.PatrolSec)
                    .Real("until_sec", fought.UntilSec).UInt("spawn_id", fought.By ? uint32(fought.By->GetSpawnId()) : 0).UInt("tested", fought.Tested).Emit();
            if (fought.Moved && !ender && stand.Kind != BotDungeonMgr::ChainStandKind::None)
            {
                // The party goes with the puller to a `Tank` stand's place wherever it lies.
                if (!stand.Placed())
                    stand.Kind = BotDungeonMgr::ChainStandKind::Party;
                stand.Pos = fought.Pos;
            }
            run.Chain.FightPos = fought.Pos;
            run.Chain.FightChain = fought.Clear ? chain : 0;
        }
        // A `Party` stand's own pack is the last of the gather: the puller walks round it on the way out (a later leg is a
        // creature to walk round) and draws it as it brings the pack back to the stand, where the members fight it. The pack beside a
        // `Tank` stand's place is drawn last too, on the walk to the place (`AwaitsPlace`). A named route's order holds that of a `Party` stand,
        // and the one beside a place that lies on the way out (`StandPackInOrder`).
        if (stand.Place() && BotPullApproach::StandPackLast(stand.Placed(), run.PullRoute.RouteId != 0))
        {
            for (WalkLeg& leg : legs)
            {
                auto const own = [&](ObjectGuid const& guid)
                {
                    Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
                    return creature && BotPullApproach::StandOwn(creature->GetExactDist2d(stand.Pos), STAND_OWN_YD,
                        tank->GetExactDist2d(creature), tank->GetExactDist2d(stand.Pos));
                };
                leg.StandOwn = own(leg.Target) || std::any_of(leg.Members.begin(), leg.Members.end(), own);
            }
            std::vector<WalkLeg> last = legs;
            std::stable_partition(last.begin(), last.end(), [](WalkLeg const& leg) { return !leg.StandOwn; });
            auto const walkYd = [&](std::vector<WalkLeg> const& order)
            {
                float yd = 0.0f;
                Position at = tank->GetPosition();
                for (WalkLeg const& leg : order)
                    if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, leg.Target))
                    {
                        // The pack beside the place is drawn from the place (`AwaitsPlace`).
                        Position const to = leg.StandOwn ? stand.Pos : creature->GetPosition();
                        yd += at.GetExactDist2d(to);
                        at = to;
                    }
                return yd + at.GetExactDist2d(stand.Pos);
            };
            if (!run.PullRoute.RouteId || !BotPullApproach::StandPackInOrder(walkYd(legs), walkYd(last)))
                legs = std::move(last);
        }
        if (summoner)
            std::stable_partition(legs.begin(), legs.end(), [&](WalkLeg const& leg)
            {
                return leg.Target != summoner->GetGUID() && std::find(leg.Members.begin(), leg.Members.end(), summoner->GetGUID()) == leg.Members.end();
            });
        if (ender)
            std::stable_partition(legs.begin(), legs.end(), [&](WalkLeg const& leg)
            {
                return leg.Target != ender->GetGUID() && std::find(leg.Members.begin(), leg.Members.end(), ender->GetGUID()) == leg.Members.end();
            });
        // The leg before the packs at the place goes behind them where it lies beyond the place and the logged party struck it after them.
        auto const firstOwn = std::find_if(legs.begin(), legs.end(), [](WalkLeg const& leg) { return leg.StandOwn; });
        if (!ender && run.PullRoute.RouteId && stand.Placed() && firstOwn != legs.begin() && firstOwn != legs.end()
            && std::all_of(firstOwn, legs.end(), [](WalkLeg const& leg) { return leg.StandOwn; }))
        {
            auto const beyond = std::prev(firstOwn);
            Creature const* const before = beyond == legs.begin() ? nullptr : ObjectAccessor::GetCreature(*tank, std::prev(beyond)->Target);
            Creature const* const last = ObjectAccessor::GetCreature(*tank, beyond->Target);
            Creature const* const own = ObjectAccessor::GetCreature(*tank, firstOwn->Target);
            uint32 ownPull = 0;
            for (auto leg = firstOwn; leg != legs.end(); ++leg)
                ownPull = std::max(ownPull, PullNumberOf(run, leg->Spawn));
            if (last && own)
            {
                Position const from = before ? before->GetPosition() : tank->GetPosition();
                float const betweenYd = own->GetExactDist2d(last);
                float const ownFirstYd = own->GetExactDist2d(from) + betweenYd, ownLastYd = last->GetExactDist2d(from) + betweenYd;
                if (BotPullApproach::DrawnFromPlace(PullNumberOf(run, beyond->Spawn), ownPull, ownFirstYd, ownLastYd))
                {
                    RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "from_place").UInt("chain", chain).UInt("entry", last->GetEntry())
                        .UInt("spawn_id", uint32(last->GetSpawnId())).UInt("after", uint32(own->GetSpawnId())).Real("own_first_yd", ownFirstYd)
                        .Real("own_last_yd", ownLastYd).Emit();
                    std::rotate(beyond, firstOwn, legs.end());
                }
            }
        }

        run.Chain.ChainId = chain;
        run.Chain.GuideChain = guideChain;
        run.Chain.ChainGathering = true;
        run.Chain.ChainFighting = false;
        run.Chain.ChainStartMs = now ? now : 1;
        run.Chain.ContactMs = 0;
        run.Chain.ContactHeldMs = 0;
        run.Chain.WalkWaitMs = 0;
        run.Chain.WalkTickMs = 0;
        run.Chain.FollowSet = false;
        run.Chain.PartyPlaceAsked = false;
        run.Chain.PartyPlaceSet = false;
        run.Chain.PartyPlaceYd = 0.0f;
        run.Chain.PartyPlaceLeftYd = 0.0f;
        run.Chain.Escort = ObjectGuid::Empty;
        run.Chain.EscortLeft = false;
        run.Chain.FollowIdx = 0;
        run.Chain.FollowMs = 0;
        run.Chain.FollowHeldBy = 0;
        // The place the last fight was led to off a patrol's walk: the puller leaves it, and the members go with the new trail.
        run.Chain.PatrolSpotMs = 0;
        // The members wait there until the stand: no place in reach of a creature that stays behind.
        Position stop = GatherStop(tank, run);
        if (Position clear; WaitPlaceMoves(tank, run, stop, clear))
        {
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "wait_moved").UInt("chain", chain)
                .Real("from_x", stop.GetPositionX()).Real("from_y", stop.GetPositionY()).Real("x", clear.GetPositionX())
                .Real("y", clear.GetPositionY()).Real("moved_yd", stop.GetExactDist2d(clear)).Emit();
            stop = clear;
        }
        run.Chain.ChainStopX = stop.GetPositionX();
        run.Chain.ChainStopY = stop.GetPositionY();
        run.Chain.ChainStopZ = stop.GetPositionZ();
        run.Chain.ChainTarget = ObjectGuid::Empty;
        run.Chain.ChainTargetSinceMs = 0;
        run.Chain.ChainSkipped.clear();
        run.Chain.ChainTrail.clear();
        run.Chain.ChainWait.Relocate(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWaitIdx = 0;
        run.Chain.ChainWaitMs = 0;
        run.Chain.MemberWait.clear();
        run.Chain.StandKind = stand.Kind;
        run.Chain.StandMoved = false;
        run.Chain.StandPos = stand.Pos;
        run.Chain.TankPlace = stand.Placed();
        run.Chain.CarryPlace = marked && stand.Kind == BotDungeonMgr::ChainStandKind::Party;
        run.Chain.Tags = tags;
        run.Chain.Tagger = tagger ? tagger->GetGUID() : ObjectGuid::Empty;
        run.Chain.TagTarget = ObjectGuid::Empty;
        run.Chain.TagSinceMs = 0;
        run.Chain.TagRedirected = false;
        run.Chain.StandAtMs = 0;
        run.Carry.Floor = {};
        if (carryBoss)
        {
            std::vector<ObjectGuid> own;
            for (Creature const* const creature : stops)
                own.push_back(creature->GetGUID());
            BotBossFloorOrders::Plan(tank, run, carryBoss, stand.Kind == BotDungeonMgr::ChainStandKind::Party ? stand.Pos : tank->GetPosition(), own);
        }
        if (stand.Kind != BotDungeonMgr::ChainStandKind::None)
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "stand_plan").UInt("chain", chain)
                .Str("kind", stand.Kind == BotDungeonMgr::ChainStandKind::Party ? "party" : "tank")
                .Real("x", stand.Pos.GetPositionX()).Real("y", stand.Pos.GetPositionY()).Real("stand_yd", tank->GetExactDist2d(stand.Pos))
                .Real("fight_x", fought.Pos.GetPositionX())
                .Real("fight_y", fought.Pos.GetPositionY()).Bool("clear", fought.Clear).Real("patrol_sec", fought.PatrolSec)
                .UInt("tags", tags.size()).Str("tagger", tagger ? tagger->GetName() : std::string()).Emit();
        run.Chain.ChainOrder.clear();
        for (WalkLeg const& leg : legs)
        {
            run.Chain.ChainOrder.push_back(leg.Target);
            run.Chain.ChainOrder.insert(run.Chain.ChainOrder.end(), leg.Members.begin(), leg.Members.end());
        }
        if (carryBoss)
        {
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
    run.Pull.WalkTimed = false;
    run.Pull.WalkTaken = false;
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
            LegWay const way = RouteWay(tank, run, from, G3D::Vector3(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ()), world,
                PullNumberOf(run, leg.Spawn));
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

namespace
{
    /// The leg of a gather's walk whose creature or one of its pack is a summoner (`SummonsKillFirst`) still to be drawn, and the yards
    /// to it; the walk's end and -1 when there is none.
    std::pair<std::size_t, float> SummonerLeft(Player* tank, Run const& run)
    {
        for (std::size_t i = run.Pull.WalkLegIdx; i < run.Pull.WalkLegs.size(); ++i)
        {
            float yd = -1.0f;
            auto const note = [&](ObjectGuid const& guid)
            {
                Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
                if (creature && creature->IsAlive() && !run.Chain.ChainSkipped.count(guid) && !BotDungeonMgr::FightsParty(creature, tank->GetGroup())
                    && BotPullApproachOrders::SummonsKillFirst(creature))
                    yd = tank->GetExactDist2d(creature);
            };
            note(run.Pull.WalkLegs[i].Target);
            for (ObjectGuid const& guid : run.Pull.WalkLegs[i].Members)
                note(guid);
            if (yd >= 0.0f)
                return { i, yd };
        }
        return { run.Pull.WalkLegs.size(), -1.0f };
    }
}

/// The controller's step of a planned walk: closes the current leg when its creature joined the fight (or it is spent),
/// checks the current leg's way and issues its order.
namespace
{
    /// Whether the open walk leg of \a run brings a boss to the party's fight.
    bool BringsBoss(Run const& run)
    {
        return run.Pull.Walk == WalkPlanState::Planned && !run.Pull.WalkGather && !run.Pull.OverlapBoss.IsEmpty()
            && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size() && run.Pull.WalkLegs[run.Pull.WalkLegIdx].Target == run.Pull.OverlapBoss;
    }

    /// Whether a creature of the map fights \a tank that is neither of the fight it left nor its boss. A summon is of that fight.
    bool MetOnBossWalk(Player* tank, Run const& run)
    {
        for (auto const& [guid, reference] : tank->GetCombatManager().GetPvECombatRefs())
            if (Unit* const other = reference->GetOther(tank); other && other->IsAlive() && !run.Pull.Leftover.count(guid) && guid != run.Pull.OverlapBoss)
                if (Creature const* const creature = other->ToCreature(); creature && creature->GetSpawnId())
                    return true;
        return false;
    }
}

namespace
{
    /// How a way back reads the waypoint patrols: where they are now, not at all, or at every place of their walk.
    enum class Patrols : uint8 { Here, None, Walk };

    /// Takes the waypoint patrols out of \a world (`None`) or puts them at every place of their walk of the next \a seconds
    /// (`Walk`), \a fromSec from now on, \a extraYd wider.
    void ForecastPatrols(Player* tank, Patrols patrols, WalkWorld& world, float extraYd, float seconds, float fromSec = 0.0f)
    {
        constexpr float APART_YD = 8.0f;
        if (patrols == Patrols::Here)
            return;
        WalkWorld out;
        out.MarginYd = world.MarginYd;
        std::set<Creature*> walked;
        for (std::size_t i = 0; i < world.Threats.size(); ++i)
        {
            Creature* const creature = world.Creatures[i];
            uint32 const path = PatrolPathOf(creature);
            if (!path)
            {
                out.Threats.push_back(world.Threats[i]);
                out.Creatures.push_back(creature);
                out.Aggro.push_back(world.Aggro[i]);
                continue;
            }
            if (patrols == Patrols::None || !walked.insert(creature).second)
                continue;
            float const own = AggroRadius(creature, tank) + BotWayRules::MARGIN_YD;
            for (BotPatrolRules::TrackPoint const& place : BotPatrolRules::Spread(
                BotPatrolRules::Later(PatrolTrackOf(creature, path, fromSec + seconds), fromSec), APART_YD))
            {
                out.Threats.push_back({ place.X, place.Y, own + extraYd, creature->GetSpawnId() });
                out.Creatures.push_back(creature);
                out.Aggro.push_back(own);
            }
        }
        world = std::move(out);
    }

    /// The way back of a puller with its pack from \a from to \a to round what waits beside it, the patrols read as \a patrols says for \a seconds. \a leaves: it
    /// leaves the run's corridor, which has no way.
    LegWay BackWay(Player* tank, Run& run, G3D::Vector3 const& from, G3D::Vector3 const& to, Patrols patrols, float seconds, bool& leaves,
        float fromSec = 0.0f)
    {
        float const yd = std::hypot(to.x - from.x, to.y - from.y);
        LegWay way;
        WalkWorld wide = ReadThreats(tank, run, (from.x + to.x) / 2.0f, (from.y + to.y) / 2.0f,
            yd / 2.0f + WALK_SEARCH_SLACK_YD, std::min(from.z, to.z), std::max(from.z, to.z), WALK_BACK_MARGIN_YD);
        ForecastPatrols(tank, patrols, wide, WALK_BACK_MARGIN_YD - WALK_MARGIN_YD, seconds, fromSec);
        // A patrol is passed, not walked beside: it keeps the walk's own margin.
        for (std::size_t i = 0; i < wide.Threats.size(); ++i)
            if (Roams(wide.Creatures[i]))
                wide.Threats[i].Radius -= WALK_BACK_MARGIN_YD - WALK_MARGIN_YD;
        // Inside the corridor first, as wide of the creatures beside it as it allows.
        LegWay inside;
        // From a draw beside a creature that waits it leads past that one with the slack a walk strays by, where it leaves a way.
        std::vector<float> slack = wide.Aggro;
        for (float& reachYd : slack)
            reachYd += BotWayRules::REACH_SLACK_YD;
        for (std::vector<float> const* const reach : { &slack, &wide.Aggro })
        {
            for (float const margin : { WALK_BACK_MARGINS_YD[0], WALK_BACK_MARGINS_YD[1], WALK_BACK_MARGINS_YD[2], WALK_MARGIN_YD })
            {
                inside = CorridorWay(tank, run, from, to, BotPullApproach::Eased(wide.Within(margin), *reach, { from.x, from.y }, { to.x, to.y }),
                    run.PullRoute.LastPull);
                if (inside.Found || inside.Tried.empty())
                    break;
            }
            if (inside.Found || inside.Tried.empty())
                break;
        }
        FloorWay apart;
        for (float const margin : WALK_BACK_MARGINS_YD)
        {
            if (inside.Found)
                break;
            apart = RoundTo(tank, run, from, to, 0.0f, wide, margin, 0.0f);
            if (apart.Way.Found && apart.MarginYd > WALK_MARGIN_YD)
                break;
        }
        WalkWorld world = ReadThreats(tank, run, (from.x + to.x) / 2.0f, (from.y + to.y) / 2.0f,
            yd / 2.0f + WALK_SEARCH_SLACK_YD, std::min(from.z, to.z), std::max(from.z, to.z), WALK_MARGIN_YD);
        ForecastPatrols(tank, patrols, world, 0.0f, seconds, fromSec);
        leaves = !inside.Found && !inside.Tried.empty();
        way = inside.Found ? inside : PlanLeg(tank, from, to, world);
        if (inside.Found)
            way.Tried = inside.Tried;
        else if (apart.Way.Found && apart.MarginYd > WALK_MARGIN_YD
            && (!way.Found || apart.Way.Length <= std::max(yd, way.Length) * WALK_BACK_LONGER))
            way = apart.Way;
        else if (!way.Found)
        {
            std::string const sides = way.Tried;
            way = RoundTo(tank, run, from, to, 0.0f, world, WALK_MARGIN_YD, 0.0f).Way;
            way.Tried = Trinity::StringFormat("{}; {}", sides, way.Tried);
        }
        return way;
    }

    std::vector<BotPatrolRules::TrackPoint> TrackOfWay(G3D::Vector3 const& from, LegWay const& way, G3D::Vector3 const& to)
    {
        std::vector<BotPatrolRules::TrackPoint> points{ { from.x, from.y, 0.0f, from.z } };
        for (BotPullApproach::WalkPoint const& p : way.Waypoints)
            points.push_back({ p.X, p.Y, 0.0f, p.Z });
        points.push_back({ to.x, to.y, 0.0f, to.z });
        return BotPatrolRules::WayOf(std::move(points));
    }

    /// The way back the puller takes: the first that keeps outside every patrol's reach while it is walked - straight on, round where the patrols are,
    /// clear of where they walk meanwhile, one of \a judged, the ways the wait before the walk was asked with - else the one that passes farthest from
    /// them. \a passing: how; \a by: the nearest patrol.
    LegWay PickBackWay(Player* tank, Run& run, G3D::Vector3 const& from, G3D::Vector3 const& to, std::vector<std::vector<BotPatrolRules::TrackPoint>> const& judged,
        BotPatrolRules::Passing& passing, Creature*& by)
    {
        float const seconds = WALK_BACK_LONGER * std::hypot(to.x - from.x, to.y - from.y) / std::max(1.0f, BotPaceOrders::FootSpeed(tank));
        std::vector<LegWay> ways;
        std::vector<float> clear;
        std::vector<BotPatrolRules::Passing> passings;
        std::vector<Creature*> nearest;
        std::vector<bool> leaving;
        LegWay none;
        for (Patrols const patrols : { Patrols::None, Patrols::Here, Patrols::Walk })
        {
            bool leaves = false;
            LegWay way = BackWay(tank, run, from, to, patrols, seconds, leaves);
            if (!way.Found)
            {
                none = std::move(way);
                continue;
            }
            leaving.push_back(leaves);
            nearest.push_back(nullptr);
            passings.push_back(BotPatrolOrders::PassingOn(tank, run, TrackOfWay(from, way, to), nearest.back()));
            clear.push_back(passings.back().ClearYd);
            ways.push_back(std::move(way));
            if (clear.back() >= BotPatrolRules::BACK_WANTS_YD)
                break;
        }
        bool const wants = !clear.empty() && clear.back() >= BotPatrolRules::BACK_WANTS_YD;
        for (std::size_t i = 0; i < judged.size() && !wants; ++i)
        {
            if (judged[i].size() < 2)
                continue;
            LegWay way;
            way.Found = true;
            way.Tried = "a way round the patrol's walk";
            way.Length = judged[i].back().Sec;
            for (std::size_t k = 1; k + 1 < judged[i].size(); ++k)
                way.Waypoints.push_back({ judged[i][k].X, judged[i][k].Y, judged[i][k].Z });
            leaving.push_back(false);
            nearest.push_back(nullptr);
            passings.push_back(BotPatrolOrders::PassingOn(tank, run, TrackOfWay(from, way, to), nearest.back()));
            clear.push_back(passings.back().ClearYd);
            ways.push_back(std::move(way));
        }
        std::size_t const picked = BotPatrolRules::PickBack(clear);
        if (ways.empty() || leaving[picked])
            run.RouteView.NoWayMs = std::max<uint32>(1, getMSTime());
        if (ways.empty())
            return none;
        passing = passings[picked];
        by = nearest[picked];
        return std::move(ways[picked]);
    }
}

namespace
{
    /// How the way to a leg's creature lies to the walks of the patrols beside it: off them, led off them by a new way, or through one with no way beside it.
    enum class OffWalk : uint8 { Clear, Takes, None };

    /// Finds the puller's way to the creature of \a leg that stays off the whole walk of every patrol beside it (`BotPullApproach::KeepsOffWalk`). The way
    /// is \a way when that was found just now, else the waypoints \a ahead. `Takes`: the new one is in \a way and \a leg.
    OffWalk RoundWalks(Player* tank, Run& run, G3D::Vector3 const& from, Creature* target, WalkLeg& leg, std::vector<BotPullApproach::WalkPoint> const& ahead,
        WalkWorld const& world, float tauntYd, LegWay& way)
    {
        constexpr float LOOP_SEC = 120.0f;
        constexpr float APART_YD = 8.0f;
        constexpr float ROAM_YD = 15.0f;        // one that paces by its place is gone round where it is
        BotPullApproach::Point const begin{ from.x, from.y }, end{ target->GetPositionX(), target->GetPositionY() };
        WalkWorld there;
        there.MarginYd = world.MarginYd;
        std::vector<BotPullApproach::Threat> walks;
        std::vector<float> notice;
        std::set<Creature*> roamers;
        for (auto const& [spawnId, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
        {
            if (!creature || creature == target || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || !creature->HasReactState(REACT_AGGRESSIVE)
                || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end()
                || std::min(tank->GetExactDist2d(creature), target->GetExactDist2d(creature)) > BOT_DUNGEON_ROAM_SEARCH_YARDS || !IsFightableHostile(tank, creature))
                continue;
            uint32 const path = PatrolPathOf(creature);
            if (!path)
                continue;
            std::vector<BotPatrolRules::TrackPoint> const track = PatrolTrackOf(creature, path, LOOP_SEC);
            if (!BotPatrolRules::Roams(track, ROAM_YD))
                continue;
            roamers.insert(creature);
            float const aggro = AggroRadius(creature, tank);
            for (BotPatrolRules::TrackPoint const& place : BotPatrolRules::Spread(track, APART_YD))
            {
                // Another floor of the same ground plan is not walked on.
                if (std::fabs(place.Z - from.z) > BOT_DUNGEON_CLEAR_SPOT_HEIGHT && std::fabs(place.Z - target->GetPositionZ()) > BOT_DUNGEON_CLEAR_SPOT_HEIGHT)
                    continue;
                walks.push_back({ place.X, place.Y, aggro, creature->GetSpawnId() });
                notice.push_back(aggro);
                there.Threats.push_back({ place.X, place.Y, aggro + WALK_MARGIN_YD, creature->GetSpawnId() });
                there.Creatures.push_back(creature);
                there.Aggro.push_back(aggro);
            }
        }
        if (walks.empty())
            return OffWalk::Clear;
        auto const lineOf = [&](std::vector<BotPullApproach::WalkPoint> const& points, float reachYd)
        {
            std::vector<BotPullApproach::Point> line;
            for (BotPullApproach::WalkPoint const& p : points)
                line.push_back({ p.X, p.Y });
            // A way that ends short of the creature ends at its last point.
            if (reachYd <= 0.0f || points.empty())
                line.push_back(end);
            return line;
        };
        auto const yardsOf = [&](std::vector<BotPullApproach::Point> const& line)
        {
            float yards = 0.0f;
            BotPullApproach::Point at = begin;
            for (BotPullApproach::Point const& next : line)
            {
                yards += std::hypot(next.first - at.first, next.second - at.second);
                at = next;
            }
            return yards;
        };
        std::vector<BotPullApproach::Point> const now = lineOf(way.Found ? way.Waypoints : ahead, leg.ReachYd);
        int32 const on = BotPullApproach::FirstOnWalk(begin, now, BotPullApproach::Eased(walks, notice, begin, end));
        if (on < 0)
            return OffWalk::Clear;
        // What is drawn already runs to the puller: it closes no way beside the walk.
        for (std::size_t i = 0; i < world.Threats.size(); ++i)
            if (!roamers.count(world.Creatures[i]) && !world.Creatures[i]->IsInCombat())
            {
                there.Threats.push_back(world.Threats[i]);
                there.Creatures.push_back(world.Creatures[i]);
                there.Aggro.push_back(world.Aggro[i]);
            }
        there.Threats = BotPullApproach::Eased(std::move(there.Threats), there.Aggro, begin, end);
        float reachYd = 0.0f, marginYd = -1.0f;
        LegWay found = RouteWay(tank, run, from, { target->GetPositionX(), target->GetPositionY(), target->GetPositionZ() }, there, PullNumberOf(run, leg.Spawn),
            nullptr, NoticedYd(tank, target), &reachYd, tauntYd);
        if (!found.Found)
        {
            FloorWay const round = RoundLeg(tank, run, from, target, there, WALK_MARGIN_YD, tauntYd);
            std::string const tried = std::move(found.Tried);
            found = round.Way;
            found.Tried = Trinity::StringFormat("{}; {}", tried, round.Way.Tried);
            marginYd = round.MarginYd;
            reachYd = round.ReachYd;
        }
        float const nowYd = yardsOf(now), wayYd = found.Found ? yardsOf(lineOf(found.Waypoints, reachYd)) : 0.0f;
        // The line of the guide's corridor is the way the route goes, however much longer than the one through the patrol's walk.
        bool const marked = found.Found && found.Corridor && found.Tried == CORRIDOR_LINE;
        bool const takes = marked || BotPullApproach::KeepsOffWalk(true, found.Found, wayYd, nowYd);
        RunRow("pull", "patrol_walk", tank, run.Group, run.InstanceId).Str("result", takes ? "takes" : found.Found ? "too_long" : "none").UInt("leg", run.Pull.WalkLegIdx)
            .UInt("spawn_id", uint32(walks[on].Id)).Real("way_yd", nowYd).Real("round_yd", wayYd).Str("waypoints", WaypointText(found.Waypoints)).Str("tried", found.Tried).Emit();
        if (!takes)
            return OffWalk::None;
        found.Tried += Trinity::StringFormat("; off the walk of patrol {}", walks[on].Id);
        found.OnWay = -1;
        way = std::move(found);
        leg.ReachYd = reachYd;
        leg.MarginYd = marginYd;
        return OffWalk::Takes;
    }

    /// The gather draws first the leg whose way stays off the walk of a patrol, where the one that is next leads through it: that one's way is looked for
    /// again from the drawn pack. The stand's own pack counts too: the puller comes by it and goes on. A creature that jails members is not drawn before
    /// its turn: its tombs hold the party while the rest is still to be drawn. True when a later leg came before it.
    bool DrawsOffWalkFirst(BotOrder::Board& board, Player* tank, Run& run, G3D::Vector3 const& from, Creature const* target, uint32 now)
    {
        std::vector<WalkLeg>& legs = run.Pull.WalkLegs;
        std::size_t const index = run.Pull.WalkLegIdx;
        uint32 const spawn = legs[index].Spawn;
        for (std::size_t i = index + 1; i < legs.size(); ++i)
        {
            Creature* const other = ObjectAccessor::GetCreature(*tank, legs[i].Target);
            if (legs[i].Deferred || !other || !other->IsAlive() || other->IsInCombat() || BotPullApproachOrders::Jails(other)
                || !BotPullApproach::OffWalkFirst(tank->GetExactDist2d(other) + other->GetExactDist2d(target), tank->GetExactDist2d(target)))
                continue;
            std::rotate(legs.begin() + index, legs.begin() + i, legs.begin() + i + 1);
            WalkLeg asked = legs[index];
            asked.ReachYd = 0.0f;
            LegWay way;
            WalkWorld const world = WalkThreats(tank, run, from, legs, index, WALK_MARGIN_YD);
            if (RoundWalks(tank, run, from, other, asked, {}, world, 0.0f, way) != OffWalk::None)
            {
                RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "off_walk_first").UInt("chain", run.Chain.ChainId).UInt("entry", other->GetEntry())
                    .UInt("spawn_id", uint32(other->GetSpawnId())).UInt("before", spawn).UInt("leg", index).Emit();
                CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
                legs[index].Waypoints.clear();
                legs[index].ReachYd = 0.0f;
                run.Pull.WalkHoldSinceMs = 0;
                run.Pull.WalkCheckMs = 0;
                return true;
            }
            std::rotate(legs.begin() + index, legs.begin() + index + 1, legs.begin() + i + 1);
        }
        return false;
    }

    /// The puller goes on to a creature that walked out of its taunt while it came to the draw's place, by a way planned to where the creature is now.
    /// False when it stays: the creature is in its reach, or no way leads nearer that wakes nobody.
    bool GoesAfter(BotOrder::Board& board, Player* tank, Run& run, WalkLeg& leg, Creature* target, uint32 now)
    {
        if (!target || !run.PullRoute.KeyLevel || !DrawWalkedOff(tank, leg, target) || (run.Pull.WalkRoundMs && getMSTimeDiff(run.Pull.WalkRoundMs, now) < LEG_ROUND_MS))
            return false;
        run.Pull.WalkRoundMs = now ? now : 1;
        G3D::Vector3 const from(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
        WalkWorld const world = WalkThreats(tank, run, from, run.Pull.WalkLegs, run.Pull.WalkLegIdx, WALK_MARGIN_YD);
        FloorWay round = RoundLeg(tank, run, from, target, world, WALK_MARGIN_YD, DrawReachYd(tank, target, 0.0f));
        bool const goes = round.Way.Found && !round.Way.Waypoints.empty();
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "walked_off").UInt("chain", run.Chain.ChainId).UInt("entry", target->GetEntry())
            .UInt("spawn_id", uint32(target->GetSpawnId())).UInt("leg", run.Pull.WalkLegIdx).Real("distance", tank->GetExactDist(target)).Bool("goes", goes)
            .Real("way_yd", round.Way.Length).Str("tried", round.Way.Tried).Emit();
        if (!goes)
            return false;
        leg.Waypoints = std::move(round.Way.Waypoints);
        leg.MarginYd = round.MarginYd;
        leg.ReachYd = round.ReachYd;
        CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
        run.Pull.WalkCheckMs = 0;
        return true;
    }

    /// Finds the puller's way to the creature of \a leg round the places of the patrol its way meets first, at the seconds of the meeting. The way is
    /// \a way when that was found just now, else what is left of the walk (\a walking) with the waypoints \a ahead. True with the new one in \a way
    /// and \a leg: \a world is what the way goes round. \a metYd: how far outside the patrol's reach the way walked then passes it.
    /// The new way may end \a drawYd from the creature, from where the puller draws it (0: it leads to the creature).
    bool RoundTimed(Player* tank, Run& run, G3D::Vector3 const& from, Creature* target, WalkLeg& leg, bool walking,
        std::vector<BotPullApproach::WalkPoint> const& ahead, WalkWorld const& world, float drawYd, LegWay& way, float& metYd)
    {
        G3D::Vector3 const at(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        auto const trackOf = [&](std::vector<BotPullApproach::WalkPoint> const& points, float reachYd)
        {
            std::vector<BotPatrolRules::TrackPoint> track{ { from.x, from.y, 0.0f, from.z } };
            for (BotPullApproach::WalkPoint const& p : points)
                track.push_back({ p.X, p.Y, 0.0f, p.Z });
            // A way that ends short of the creature ends at its last point.
            if (reachYd <= 0.0f || points.empty())
                track.push_back({ at.x, at.y, 0.0f, at.z });
            return track;
        };
        std::vector<BotPatrolRules::TrackPoint> now = trackOf(way.Found ? way.Waypoints : ahead, leg.ReachYd);
        // The walk under way bends with the floor to its next point.
        if (walking && !way.Found && now.size() > 1)
        {
            std::vector<BotPatrolRules::TrackPoint> bent;
            for (BotWayRules::Step const& step : BotWayOrders::WalkLeft(tank))
                bent.push_back({ step.X, step.Y, 0.0f, step.Z });
            if (bent.size() > 1 && std::hypot(bent.back().X - now[1].X, bent.back().Y - now[1].Y) <= 2.0f)
            {
                bent.insert(bent.end(), now.begin() + 2, now.end());
                now = std::move(bent);
            }
        }
        now = BotPatrolRules::WayOf(std::move(now));
        Creature* patrol = nullptr;
        BotPatrolRules::Passing const met = BotPatrolOrders::PassingOn(tank, run, now, patrol);
        uint32 const path = patrol && met.Met() && met.MeetSec <= BotPullApproach::TIMED_LOOK_SEC ? PatrolPathOf(patrol) : 0;
        if (!path)
            return false;
        metYd = met.ClearYd;
        WalkWorld there = world;
        ForecastPatrols(tank, Patrols::None, there, 0.0f, 0.0f);
        std::vector<BotPatrolRules::TrackPoint> const track = PatrolTrackOf(patrol, path, met.MeetSec + BotPullApproach::TIMED_AFTER_SEC);
        float const aggro = AggroRadius(patrol, tank);
        for (float sec = std::max(0.0f, met.MeetSec - BotPullApproach::TIMED_BEFORE_SEC); sec <= met.MeetSec + BotPullApproach::TIMED_AFTER_SEC;
            sec += BotPullApproach::TIMED_STEP_SEC)
        {
            BotPatrolRules::TrackPoint const place = BotPatrolRules::PlaceAt(track, sec);
            there.Threats.push_back({ place.X, place.Y, aggro + WALK_MARGIN_YD, patrol->GetSpawnId() });
            there.Creatures.push_back(patrol);
            there.Aggro.push_back(aggro);
        }
        there.Threats = BotPullApproach::Eased(std::move(there.Threats), there.Aggro, { from.x, from.y }, { at.x, at.y });
        float reachYd = 0.0f, marginYd = -1.0f;
        LegWay found = RouteWay(tank, run, from, at, there, PullNumberOf(run, leg.Spawn), nullptr, NoticedYd(tank, target), &reachYd, drawYd);
        if (!found.Found)
        {
            reachYd = 0.0f;
            FloorWay const round = RoundLeg(tank, run, from, target, there, WALK_MARGIN_YD, drawYd);
            std::string const tried = std::move(found.Tried);
            found = round.Way;
            found.Tried = Trinity::StringFormat("{}; {}", tried, round.Way.Tried);
            marginYd = round.MarginYd;
            reachYd = round.ReachYd;
        }
        float clearYd = std::numeric_limits<float>::lowest(), wayYd = 0.0f;
        if (found.Found)
        {
            Creature* by = nullptr;
            std::vector<BotPatrolRules::TrackPoint> const walk = BotPatrolRules::WayOf(trackOf(found.Waypoints, reachYd));
            clearYd = BotPatrolOrders::PassingOn(tank, run, walk, by).ClearYd;
            wayYd = walk.back().Sec;
        }
        bool const takes = found.Found && BotPullApproach::TakesTimedRound(clearYd, met.ClearYd, wayYd, now.back().Sec);
        RunRow("pull", "patrol_round", tank, run.Group, run.InstanceId).Str("result", takes ? "takes" : found.Found ? "no_better" : "none").UInt("leg", run.Pull.WalkLegIdx)
            .UInt("entry", patrol->GetEntry()).UInt("spawn_id", uint32(patrol->GetSpawnId())).Real("patrol_yd", tank->GetExactDist2d(patrol)).Real("meet_sec", met.MeetSec)
            .Real("clear_yd", met.ClearYd).Real("way_yd", now.back().Sec).Real("round_clear_yd", found.Found ? clearYd : 0.0f).Real("round_yd", wayYd)
            .Str("waypoints", WaypointText(found.Waypoints)).Emit();
        if (!takes)
            return false;
        metYd = clearYd;
        found.Tried += Trinity::StringFormat("; round patrol {} met in {:.1f} s", patrol->GetSpawnId(), met.MeetSec);
        // What it names on the way is counted in the world the way was planned in before.
        found.OnWay = -1;
        way = std::move(found);
        leg.ReachYd = reachYd;
        leg.MarginYd = marginYd;
        return true;
    }
}

std::vector<std::vector<BotPatrolRules::TrackPoint>> BotPullApproachOrders::BackWays(Player* tank, Run& run, Position const& from, Position const& to)
{
    // When the tank sets out on the way is not known yet: a way past the patrols' whole loop, and one past each part of it, for a patrol that walks
    // one part leaves the other free.
    constexpr float LOOP_SEC = 120.0f;
    constexpr float PART_SEC = 30.0f;
    G3D::Vector3 const begin(from.GetPositionX(), from.GetPositionY(), from.GetPositionZ());
    G3D::Vector3 const end(to.GetPositionX(), to.GetPositionY(), to.GetPositionZ());
    std::vector<std::vector<BotPatrolRules::TrackPoint>> ways;
    auto const add = [&](Patrols patrols, float seconds, float fromSec)
    {
        bool leaves = false;
        if (LegWay const way = BackWay(tank, run, begin, end, patrols, seconds, leaves, fromSec); way.Found)
            ways.push_back(TrackOfWay(begin, way, end));
    };
    add(Patrols::None, LOOP_SEC, 0.0f);
    add(Patrols::Walk, LOOP_SEC, 0.0f);
    for (uint32 part = 0; part < 3; ++part)
        add(Patrols::Walk, PART_SEC, PART_SEC * float(part));
    return ways;
}

bool BotPullApproachOrders::StrikeAwaitsPlace(Player const* bot, Unit const* target)
{
    if (!bot || !target || !target->IsCreature() || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->Tank != bot->GetGUID() || entry->MapId != bot->GetMapId())
        return false;
    Run const& run = *entry;
    ObjectGuid const guid = target->GetGUID();
    bool const awaits = std::ranges::any_of(run.Pull.WalkLegs, [&](WalkLeg const& leg)
    {
        return (leg.Target == guid || std::ranges::find(leg.Members, guid) != leg.Members.end()) && AwaitsPlace(bot, run, leg);
    });
    return BotPullApproach::StrikeAwaitsPlace(run.Pull.WalkGather && !run.Pull.WalkRegroup, target->IsInCombat(), awaits);
}

bool BotPullApproachOrders::KeepsPull(Player* bot, uint32 spell, Unit const* target)
{
    if (!bot || !target || !BotTankTools::IsPull(spell) || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->Tank != bot->GetGUID() || entry->MapId != bot->GetMapId() || !entry->Pull.WalkGather || entry->Pull.WalkRegroup
        || entry->Pull.WalkLegIdx >= entry->Pull.WalkLegs.size())
        return false;
    WalkLeg const& leg = entry->Pull.WalkLegs[entry->Pull.WalkLegIdx];
    Creature const* const next = ObjectAccessor::GetCreature(*bot, leg.Target);
    SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, bot->GetMap()->GetDifficultyID());
    if (!info || !next || next == target || leg.Drawn || !next->IsAlive() || next->IsInCombat() || next->IsSessile() || next->IsDungeonBoss()
        || next->IsImmunedToSpell(info, MAX_EFFECT_MASK, bot))
        return false;
    Unit const* const member = target->GetVictim();
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
    float const reachSec = std::max(0.0f, bot->GetDistance(next) - info->GetMaxRange(false, bot)) / std::max(1.0f, BotPaceOrders::FootSpeed(bot));
    return BotPullApproach::KeepsPull(EndsFar(leg, next, bot), reachSec, BotTankTools::RemainingSec(bot, taunt), member ? member->GetHealthPct() : 100.0f);
}

bool BotPullApproachOrders::KeepsDraw(Player* bot, SpellInfo const* spell, Unit const* target)
{
    if (!bot || !spell || !target || !spell->StartRecoveryTime || !bot->GetMap()->IsDungeon())
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->Tank != bot->GetGUID() || entry->MapId != bot->GetMapId() || !entry->PullRoute.KeyLevel || !entry->Pull.WalkGather
        || entry->Pull.WalkRegroup || entry->Pull.WalkCollapseMs || entry->Pull.WalkSecureSinceMs || entry->Pull.Jail.Wait != BotPullJail::Wait::None
        || entry->Pull.WalkLegIdx >= entry->Pull.WalkLegs.size())
        return false;
    if (Unit const* const victim = target->GetVictim(); target != bot && victim && victim != bot)
        return false;
    Run& run = *entry;
    WalkLeg const& leg = run.Pull.WalkLegs[run.Pull.WalkLegIdx];
    Creature* const next = ObjectAccessor::GetCreature(*bot, leg.Target);
    if (!next || next == target || leg.Drawn || !next->IsAlive() || next->IsInCombat() || IsEncounterBoss(next)
        || (leg.DrawFailedMs && GetMSTimeDiffToNow(leg.DrawFailedMs) < leg.DrawRetryMs)
        || !BotPullApproach::DrawsFrom(Fetches(run, next, leg), bot->GetExactDist2d(next)) || AwaitsPlace(bot, run, leg))
        return false;
    Order const* const order = OpenOrder(entry.Controller()->OrderBoard(), run.Pull.WalkOrder);
    if (!order || order->Walk.Hold || order->Target != leg.Target)
        return false;
    BotTankTools::Tag const strike = BotTankTools::GatherTag(bot);
    SpellInfo const* const info = strike.Spell ? sSpellMgr->GetSpellInfo(strike.Spell, bot->GetMap()->GetDifficultyID()) : nullptr;
    uint32 const taunt = sBotRotationMgr->ResolveDerivedSpellId(bot, BotRotationDsl::DerivedSpell::Taunt);
    SpellInfo const* const tauntInfo = taunt ? sSpellMgr->GetSpellInfo(taunt, bot->GetMap()->GetDifficultyID()) : nullptr;
    if (!info || info->StartRecoveryCategory != spell->StartRecoveryCategory
        || !BotTankRules::ReachesLikeTaunt(strike.RangeYd, tauntInfo ? tauntInfo->GetMaxRange(false, bot) : 0.0f))
        return false;
    // The walk strikes only while it has the puller, and what it can pay for.
    if (!BotAI::WouldMoveBot(bot, MoveOwner::Run)
        || (!BotTankTools::CanCast(bot, strike.Spell) && !bot->GetSpellHistory()->HasGlobalCooldown(info)))
        return false;
    float const reachSec = std::max(0.0f, bot->GetDistance(next) - std::max(0.0f, strike.RangeYd - DRAW_SLACK_YD)) / std::max(1.0f, bot->GetSpeed(MOVE_RUN));
    return BotPullApproach::KeepsDraw(reachSec, BotTankTools::RemainingSec(bot, strike.Spell), bot->GetHealthPct()) && bot->IsWithinLOSInMap(next)
        && !StaysUnlessHit(bot, next) && sBotDungeonMgr->ProcSpares(bot, next) && !DrawnBeside(bot, run, run.Pull.WalkLegIdx, next);
}

bool BotPullApproachOrders::DrawsBoss(Player* tank)
{
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId() || entry->Wipe || entry->Ending || !BringsBoss(*entry))
        return false;
    Order const* const order = OpenOrder(entry.Controller()->OrderBoard(), entry->Pull.WalkOrder);
    return order && !order->Walk.Hold;
}

bool BotPullApproachOrders::LeavesFight(Player* tank)
{
    if (DrawsBoss(tank) || BotBossFloorOrders::GoesIn(tank))
        return true;
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId() || entry->Wipe || entry->Ending || entry->Pull.Leftover.empty()
        || entry->Pull.OverlapPull || !entry->Pack.empty() || BotPrepOrders::FightsBesidesLeftover(*entry, tank))
        return false;
    // Only while the walk runs: a puller held where it stands goes on striking what is left.
    uint32 const now = getMSTime();
    if (tank->isMoving() && tank->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE)
        entry->Pull.LeaveWalkMs = now ? now : 1;
    return entry->Pull.LeaveWalkMs && getMSTimeDiff(entry->Pull.LeaveWalkMs, now) < LEAVE_WALK_MS;
}

bool BotPullApproachOrders::PausesInGather(BotOrder::Board& board, Player* tank, Run& run, uint32 now)
{
    using BotShelterPlan::DrawPause;
    auto& jail = run.Pull.Jail;
    bool const paused = jail.Wait == BotPullJail::Wait::Cover;
    DrawPause pause = DrawPause::None;
    Position spot;
    // The walk to the stand with what is drawn: a hazard it would meet is waited out before its reach, as before a leg.
    bool const toStand = run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size() && !run.Pull.WalkCollapseMs && run.Pull.WalkCarryBoss.IsEmpty()
        && run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party && tank->IsInCombat()
        && tank->GetExactDist2d(run.Chain.StandPos) > BotPullApproach::RegroupYd(run.Chain.StandMoved, REGROUP_YD);
    if (toStand)
        pause = BotShelterPlan::PausesWalk(BotShelterOrders::DrawPauses(tank, BotPrepOrders::FightsBesidesLeftover(run, tank), true, nullptr, 0.0f,
            run.Chain.ChainTrail, paused, jail.HeldMs, now, spot, &run.Chain.StandPos));
    if (run.Pull.WalkCarryBoss.IsEmpty() && !run.Pull.WalkRegroup && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size()
        && (tank->IsInCombat() || BotShelterOrders::Seeking(tank)))
    {
        auto const undrawn = [&](ObjectGuid const& guid) -> Creature*
        {
            Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
            return creature && creature->IsAlive() && !run.Chain.ChainSkipped.count(guid) && !BotDungeonMgr::FightsParty(creature, tank->GetGroup()) ? creature : nullptr;
        };
        bool const left = std::any_of(run.Pull.WalkLegs.begin() + run.Pull.WalkLegIdx, run.Pull.WalkLegs.end(),
            [&](WalkLeg const& leg) { return undrawn(leg.Target) != nullptr; });
        pause = BotShelterOrders::DrawPauses(tank, BotPrepOrders::FightsBesidesLeftover(run, tank), left, undrawn(run.Pull.WalkLegs[run.Pull.WalkLegIdx].Target),
            BotTankTools::GatherTag(tank).RangeYd, run.Chain.ChainTrail, paused, jail.HeldMs, now, spot);
    }
    if (paused)
        jail.HeldMs += jail.TickMs ? getMSTimeDiff(jail.TickMs, now) : 0;
    if (pause == DrawPause::None && !paused)
        return false;
    jail.TickMs = now;
    if (paused != (pause != DrawPause::None))
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", paused ? "pause_end" : "pause").Str("why", pause == DrawPause::Shelter ? "shelter"
            : pause == DrawPause::Edge ? "steps_back" : pause == DrawPause::Here ? "hazard_edge" : "passed").UInt("chain", run.Chain.ChainId)
            .UInt("leg", run.Pull.WalkLegIdx).UInt("legs", run.Pull.WalkLegs.size()).Bool("to_stand", toStand).Real("spot_yd", tank->GetExactDist2d(spot)).UInt("held_ms", jail.HeldMs)
            .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    if (pause == DrawPause::None)
    {
        jail.Wait = BotPullJail::Wait::None;
        return false;
    }
    if (!paused)
    {
        // The leg's way is planned anew from where the wait ends.
        CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
        if (toStand)
            run.Pull.WalkRegroup = false;
        else
        {
            WalkLeg& leg = run.Pull.WalkLegs[run.Pull.WalkLegIdx];
            leg.Waypoints.clear();
            leg.ReachYd = 0.0f;
        }
        run.Pull.WalkHoldSinceMs = 0;
        run.Pull.WalkCheckMs = 0;
        jail.Wait = BotPullJail::Wait::Cover;
        if (tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_draw_pause"))
        {
            tank->GetMotionMaster()->MoveIdle();
            tank->StopMoving();
        }
    }
    // Outside the reach it keeps the place it stopped at or stepped back to.
    if (!paused || pause != DrawPause::Here)
        jail.CoverPos = spot;
    return true;
}

namespace
{
    Player* StandHealer(Player* tank);
}

bool BotPullApproachOrders::StandsForHealer(Player const* puller)
{
    if (!puller)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(puller->GetGUID());
    return entry && entry->Tank == puller->GetGUID() && entry->Pull.Jail.Wait == BotPullJail::Wait::Healer;
}

bool BotPullApproachOrders::DrawsGather(Player const* tank)
{
    if (!tank)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    return entry && entry->Tank == tank->GetGUID() && BotTankRelief::Draws(entry->Pull.WalkGather, entry->Chain.ChainGathering, entry->Pull.WalkCollapseMs != 0);
}

bool BotPullApproachOrders::OnReliefRun(Player const* tank)
{
    BotControllerRef const controller = tank && tank->GetMap() && tank->GetMap()->IsDungeon() ? BotControllerRef::OfObject(tank) : BotControllerRef();
    if (!controller)
        return false;
    auto const it = controller->TankState().Relief.find(tank->GetGUID());
    return it != controller->TankState().Relief.end() && it->second.Running && GetMSTimeDiffToNow(it->second.RunMs) <= BotTankRelief::RUN_MAX_MS;
}

bool BotPullApproachOrders::ReliefDue(Player const* member, uint32 forMs)
{
    BotControllerRef const controller = member && member->GetMap() && member->GetMap()->IsDungeon() ? BotControllerRef::OfObject(member) : BotControllerRef();
    if (!controller)
        return false;
    auto const it = controller->TankState().Relief.find(member->GetGUID());
    return it != controller->TankState().Relief.end() && it->second.NeedSeenMs && GetMSTimeDiffToNow(it->second.NeedSeenMs) <= BotTankRelief::NEED_HOLD_MS
        && GetMSTimeDiffToNow(it->second.NeedMs) >= forMs;
}

bool BotPullApproachOrders::ReliefGrave(Player const* member)
{
    BotControllerRef const controller = member && member->GetMap() && member->GetMap()->IsDungeon() ? BotControllerRef::OfObject(member) : BotControllerRef();
    if (!controller)
        return true;
    auto const it = controller->TankState().Relief.find(member->GetGUID());
    return it == controller->TankState().Relief.end() || BotTankRelief::Grave(it->second.Defers, member->GetHealthPct(), it->second.AheadPct);
}

float BotPullApproachOrders::HealerBehindYd(Player* puller)
{
    Player const* const healer = StandHealer(puller);
    return healer ? puller->GetExactDist2d(healer) : 0.0f;
}

namespace
{
    /// The puller stops on its walk with what it drew; the way is planned anew from where the wait ends.
    void StopsOnWay(BotOrder::Board& board, Player* tank, Run& run, bool toStand, char const* why, uint32 now)
    {
        CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
        if (toStand)
            run.Pull.WalkRegroup = false;
        else
        {
            WalkLeg& leg = run.Pull.WalkLegs[run.Pull.WalkLegIdx];
            leg.Waypoints.clear();
            leg.ReachYd = 0.0f;
        }
        run.Pull.WalkHoldSinceMs = 0;
        run.Pull.WalkCheckMs = 0;
        if (tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, why))
        {
            tank->GetMotionMaster()->MoveIdle();
            tank->StopMoving();
        }
    }
}

bool BotPullApproachOrders::WaitsForHealer(BotOrder::Board& board, Player* tank, Run& run, uint32 now)
{
    auto& jail = run.Pull.Jail;
    bool const waiting = jail.Wait == BotPullJail::Wait::Healer;
    if (!waiting && jail.Wait != BotPullJail::Wait::None)
        return false;
    BotPullLead::View view;
    Player* const healer = StandHealer(tank);
    view.Healer = healer && run.Pull.WalkCarryBoss.IsEmpty() && run.Chain.ContactMs && tank->IsInCombat() && !run.Pull.WalkCollapseMs
        && !tank->HasUnitState(UNIT_STATE_JUMPING);
    view.Waiting = waiting;
    view.PullerPct = tank->GetHealthPct();
    view.WaitMs = waiting ? getMSTimeDiff(jail.HealerSinceMs, now) : 0;
    view.WaitsMs = jail.HealerMs;
    view.SinceMs = jail.HealerEndMs ? std::max<uint32>(1, getMSTimeDiff(jail.HealerEndMs, now)) : 0;
    bool const toStand = run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size();
    if (toStand)
    {
        Position const stand = run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party ? run.Chain.StandPos : GatherWait(run);
        view.StandYd = tank->GetExactDist2d(stand);
        view.HealerAhead = healer && healer->GetExactDist2d(stand) < view.StandYd;
    }
    if (view.Healer)
    {
        view.HealerYd = tank->GetExactDist2d(healer);
        view.ApartYdS = (tank->isMoving() ? tank->GetSpeed(MOVE_RUN) : 0.0f) - (healer->isMoving() ? healer->GetSpeed(MOVE_RUN) : 0.0f);
        bool const leads = !waiting && view.HealerYd + std::max(0.0f, view.ApartYdS) * BotPullLead::AHEAD_SEC > BotPullLead::LEAD_HURT_YD;
        for (GroupReference const& reference : tank->GetGroup()->GetMembers())
            if (Player* const member = reference.GetSource(); member && member != tank && member->IsInWorld() && member->IsAlive() && member->GetMap() == tank->GetMap())
            {
                view.LowestPct = std::min(view.LowestPct, member->GetHealthPct());
                if (leads && !view.Hurt)
                    view.Hurt = member->GetHealthPct() < BotHealerReach::HURT_PCT || sBotRotationMgr->AuraLossOf(member).LowestPct <= BotHealerReach::DYING_PCT;
            }
    }
    view.Comes = view.Healer && BotPrepOrders::ResterComes(tank, run, healer);
    if (view.Healer)
    {
        /// How long the place of a wait stays free of a patrol.
        constexpr float FREE_SEC = 8.0f;
        view.Held = BotWayOrders::HealerHeld(tank, run) || BotBoonOrders::HoldsBot(healer);
        view.Noticed = !waiting && BotPullLead::Waits(view)
            && !BotWayOrders::StandsUnnoticed(tank, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(), FREE_SEC, tank->GetCombatReach());
    }
    bool const waits = BotPullLead::Waits(view);
    if (waiting)
        jail.HeldMs += jail.TickMs ? getMSTimeDiff(jail.TickMs, now) : 0;
    jail.TickMs = waiting || waits ? now : jail.TickMs;
    if (waits != waiting)
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", waits ? "healer_wait" : "healer_wait_end").UInt("chain", run.Chain.ChainId)
            .UInt("leg", run.Pull.WalkLegIdx).UInt("legs", run.Pull.WalkLegs.size()).Real("healer_yd", view.HealerYd).Real("apart_yd_s", view.ApartYdS).Bool("hurt", view.Hurt).Real("lowest_hp_pct", view.LowestPct).Bool("healer_held", view.Held)
            .Real("healer_hp_pct", healer ? healer->GetHealthPct() : -1.0f).Real("stand_yd", view.StandYd).UInt("wait_ms", view.WaitMs).UInt("waits_ms", view.WaitsMs)
            .Real("tank_hp_pct", view.PullerPct).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    if (!waits)
    {
        if (waiting)
        {
            jail.Wait = BotPullJail::Wait::None;
            jail.HealerMs += view.WaitMs;
            jail.HealerEndMs = now ? now : 1;
        }
        return false;
    }
    if (!waiting)
    {
        StopsOnWay(board, tank, run, toStand, "pull_healer_wait", now);
        jail.Wait = BotPullJail::Wait::Healer;
        jail.HealerSinceMs = now ? now : 1;
    }
    return true;
}

bool BotPullApproachOrders::HealthReached(Player* tank, Run const& run)
{
    Player* const healer = StandHealer(tank);
    if (!healer || !run.Pull.WalkCarryBoss.IsEmpty() || run.Pull.WalkCollapseMs || tank->HasUnitState(UNIT_STATE_JUMPING))
        return false;
    if (BotPullApproach::HealsBeforeDraw(run.Chain.ContactMs != 0, tank->IsInCombat()))
    {
        // The healer comes to it while it stands.
        Creature const* const next = run.Pull.WalkLegIdx < run.Pull.WalkLegs.size() ? ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[run.Pull.WalkLegIdx].Target) : nullptr;
        if (!next || !BotPullApproach::HealsHere(tank->GetExactDist2d(next)))
            return false;
    }
    else if (!run.Chain.ContactMs || !tank->IsInCombat() || !healer->IsWithinDistInMap(tank, sBotRotationMgr->HealRange(healer)) || !healer->IsWithinLOSInMap(tank))
        return false;
    // Any wait under way has its place already.
    return run.Pull.Jail.Wait != BotPullJail::Wait::None || BotWayOrders::StandsUnnoticed(tank, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(),
        float(BotPullApproach::HEALTH_WAIT_MS) / 1000.0f, tank->GetCombatReach());
}

bool BotPullApproachOrders::WaitsForHealth(BotOrder::Board& board, Player* tank, Run& run, float summonerYd, uint32 now)
{
    auto& jail = run.Pull.Jail;
    bool const waiting = jail.Wait == BotPullJail::Wait::Health;
    if (!waiting && jail.Wait != BotPullJail::Wait::None)
        return false;
    if (waiting)
        jail.HeldMs += jail.TickMs ? getMSTimeDiff(jail.TickMs, now) : 0;
    BotPullApproach::HealthView view;
    view.Waiting = waiting;
    view.HealthPct = tank->GetHealthPct();
    view.SummonerYd = summonerYd;
    view.Draws = !run.Pull.WalkRegroup && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size();
    view.Reached = (waiting || BotPullApproach::StopsDraw(view.HealthPct, summonerYd)) && HealthReached(tank, run);
    view.WaitMs = waiting ? getMSTimeDiff(jail.HealthSinceMs, now) : 0;
    view.LowMs = run.Pull.WalkLowMs ? getMSTimeDiff(run.Pull.WalkLowMs, now) : 0;
    view.WaitsMs = jail.HealthMs;
    bool const waits = BotPullApproach::WaitsForHealth(view);
    if (waiting || waits)
        jail.TickMs = now;
    if (waits != waiting)
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", waits ? "health_wait" : "health_wait_end").UInt("chain", run.Chain.ChainId)
            .UInt("leg", run.Pull.WalkLegIdx).UInt("legs", run.Pull.WalkLegs.size()).UInt("low_ms", view.LowMs).UInt("wait_ms", view.WaitMs).UInt("waits_ms", view.WaitsMs).Bool("reached", view.Reached)
            .Real("tank_hp_pct", view.HealthPct).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    if (!waits)
    {
        if (waiting)
        {
            jail.Wait = BotPullJail::Wait::None;
            jail.HealthMs += view.WaitMs;
        }
        return false;
    }
    if (!waiting)
    {
        StopsOnWay(board, tank, run, false, "pull_health_wait", now);
        jail.Wait = BotPullJail::Wait::Health;
        jail.HealthSinceMs = now ? now : 1;
    }
    return true;
}

bool BotPullApproachOrders::WaitsForMember(BotOrder::Board& board, Player* tank, Run& run, uint32 now)
{
    auto& jail = run.Pull.Jail;
    bool const waiting = jail.Wait == BotPullJail::Wait::Member;
    if (!waiting && jail.Wait != BotPullJail::Wait::None)
        return false;
    Group const* const group = tank->GetGroup();
    if (!group || group->isRaidGroup())
        return false;
    if (waiting)
    {
        uint32 const stoodMs = jail.TickMs ? getMSTimeDiff(jail.TickMs, now) : 0;
        jail.HeldMs += stoodMs;
        jail.MemberMs += stoodMs;
    }
    Player* const healer = StandHealer(tank);
    bool const toStand = run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size();
    Creature const* const next = toStand ? nullptr : ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[run.Pull.WalkLegIdx].Target);
    Position const goal = next ? next->GetPosition() : !toStand ? tank->GetPosition()
        : run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party ? run.Chain.StandPos : GatherWait(run);
    BotHeldMember::View view;
    view.Draws = run.Chain.ContactMs && tank->IsInCombat() && !run.Pull.WalkCollapseMs && !tank->HasUnitState(UNIT_STATE_JUMPING);
    view.Waiting = waiting;
    view.PullerPct = tank->GetHealthPct();
    view.WaitMs = waiting ? getMSTimeDiff(jail.MemberSinceMs, now) : 0;
    view.WaitsMs = jail.MemberMs;
    // The held member it stands for first, then another one held, then the one that was freed and comes.
    Player const* member = nullptr;
    for (GroupReference const& reference : group->GetMembers())
    {
        Player* const one = reference.GetSource();
        if (!one || one == tank || !one->IsInWorld() || !one->IsAlive() || one->GetMap() != tank->GetMap())
            continue;
        BotHeldMember::View seen = view;
        seen.Held = Imprisoned(one);
        if (!seen.Held && one->GetGUID() != jail.Member)
            continue;
        seen.Reached = !healer || one == healer || (healer->IsWithinDistInMap(one, sBotRotationMgr->HealRange(healer)) && healer->IsWithinLOSInMap(one));
        seen.PullerYd = tank->GetExactDist2d(one);
        seen.GoalYd = one->GetExactDist2d(goal);
        if (BotHeldMember::Waits(seen) && (!member || (seen.Held && (!view.Held || one->GetGUID() == jail.Member))))
        {
            member = one;
            view = seen;
        }
    }
    bool const waits = member != nullptr;
    if (waits != waiting)
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", waits ? "held_wait" : "held_wait_end").UInt("chain", run.Chain.ChainId)
            .UInt("leg", run.Pull.WalkLegIdx).UInt("legs", run.Pull.WalkLegs.size()).UInt("member", waits ? member->GetGUID().GetCounter() : jail.Member.GetCounter())
            .Bool("reached", view.Reached).Real("member_yd", view.PullerYd).Real("goal_yd", view.GoalYd).UInt("wait_ms", view.WaitMs).UInt("waits_ms", view.WaitsMs)
            .Real("tank_hp_pct", view.PullerPct).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    if (!waits)
    {
        if (waiting)
        {
            jail.Wait = BotPullJail::Wait::None;
            jail.Member.Clear();
        }
        return false;
    }
    if (!waiting)
    {
        StopsOnWay(board, tank, run, toStand, "pull_held_wait", now);
        jail.Wait = BotPullJail::Wait::Member;
        jail.MemberSinceMs = now ? now : 1;
    }
    jail.Member = member->GetGUID();
    jail.TickMs = now;
    return true;
}

bool BotPullApproachOrders::WaitsForTrail(BotOrder::Board& board, Player* tank, Run& run, uint32 now)
{
    auto& jail = run.Pull.Jail;
    bool const waiting = jail.Wait == BotPullJail::Wait::Trail;
    if ((!waiting && jail.Wait != BotPullJail::Wait::None) || (jail.TrailCheckMs && getMSTimeDiff(jail.TrailCheckMs, now) < BotTrailWait::CHECK_MS))
        return waiting;
    jail.TrailCheckMs = now ? now : 1;
    bool const toStand = run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size();
    bool const draws = run.PullRoute.KeyLevel && run.Pull.WalkCarryBoss.IsEmpty() && run.Chain.ContactMs && tank->IsInCombat() && !run.Pull.WalkCollapseMs
        && !tank->HasUnitState(UNIT_STATE_JUMPING);
    BotTrailWait::View view;
    view.Waiting = waiting;
    view.PullerPct = tank->GetHealthPct();
    view.WaitMs = waiting ? getMSTimeDiff(jail.TrailSinceMs, now) : 0;
    view.WaitsMs = jail.TrailMs;
    view.SinceMs = jail.TrailEndMs ? std::max<uint32>(1, getMSTimeDiff(jail.TrailEndMs, now)) : 0;
    auto const carries = [&](Creature const* creature)
    {
        return creature && creature->IsAlive() && creature->GetVictim() == tank && !IsEncounterBoss(creature)
            && std::ranges::any_of(creature->GetAuraEffectsByType(SPELL_AURA_PERIODIC_DAMAGE), [tank](AuraEffect const* effect)
                { Unit const* const caster = effect->GetCaster(); return caster && caster->IsPlayer() && caster->IsInPartyWith(tank); });
    };
    Creature* behind = nullptr;
    uint64 struck = 0;
    if (waiting)
    {
        behind = ObjectAccessor::GetCreature(*tank, jail.Trail);
        view.Carries = draws && carries(behind);
        view.BehindYd = view.Carries ? tank->GetExactDist2d(behind) : 0.0f;
    }
    else if (float const strikeYd = draws ? BotDungeonMgr::WornProcYd(tank) : 0.0f; strikeYd > 0.0f)
    {
        auto const cuts = [strikeYd](Creature const* creature, BotWayRules::Step const& to, std::vector<BotWayRules::Body> const& bodies)
        {
            return BotWayRules::StruckOnWay({ { creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ() }, to },
                std::max(1.0f, creature->GetSpeed(MOVE_RUN)), bodies, strikeYd, BotTrailWait::STRUCK_SEC,
                BotTrailWait::PATROL_STRUCK_SEC);
        };
        std::vector<BotWayRules::Body> bodies;
        std::vector<BotWayRules::Step> ahead;
        BotWayRules::Step const here{ tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ() };
        for (auto const& [guid, reference] : tank->GetCombatManager().GetPvECombatRefs())
        {
            Unit* const other = reference->GetOther(tank);
            Creature* const creature = other ? other->ToCreature() : nullptr;
            float const yd = creature ? tank->GetExactDist2d(creature) : 0.0f;
            if (yd < BotTrailWait::BEHIND_YD || !carries(creature))
                continue;
            if (ahead.empty())
            {
                bodies = BotWayOrders::Unpulled(tank, run, now);
                ahead = BotWayOrders::WalkLeft(tank);
                if (ahead.empty())
                    ahead.push_back(here);
                Creature const* const next = toStand ? nullptr : ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[run.Pull.WalkLegIdx].Target);
                Position const goal = next ? next->GetPosition() : !toStand ? tank->GetPosition()
                    : run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party ? run.Chain.StandPos : GatherWait(run);
                ahead.push_back({ goal.GetPositionX(), goal.GetPositionY(), goal.GetPositionZ() });
            }
            if (bodies.empty())
                break;
            if (cuts(creature, here, bodies) >= 0)
                continue;
            float const speed = std::max(1.0f, creature->GetSpeed(MOVE_RUN));
            int32 const index = BotWayRules::StruckOnWay(BotWayRules::ChaseOf({ creature->GetPositionX(), creature->GetPositionY(), creature->GetPositionZ() },
                speed, ahead, tank->GetSpeed(MOVE_RUN)), speed, bodies, strikeYd, BotTrailWait::STRUCK_SEC,
                BotTrailWait::PATROL_STRUCK_SEC);
            if (index < 0)
                continue;
            struck = bodies[index].Id;
            behind = creature;
            view.Carries = view.CutsOn = true;
            view.BehindYd = yd;
            break;
        }
    }
    // Nobody stands where a patrol comes by.
    view.Noticed = BotTrailWait::Waits(view) && !BotWayOrders::StandsUnnoticed(tank, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(),
        waiting ? BotTrailWait::NOTICED_SEC : float(BotTrailWait::WAIT_MS) / 1000.0f, tank->GetCombatReach());
    bool const waits = BotTrailWait::Waits(view);
    if (waiting)
        jail.HeldMs += jail.TickMs ? getMSTimeDiff(jail.TickMs, now) : 0;
    jail.TickMs = waiting || waits ? now : jail.TickMs;
    if (waits != waiting)
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", waits ? "trail_wait" : "trail_wait_end").UInt("chain", run.Chain.ChainId)
            .UInt("leg", run.Pull.WalkLegIdx).UInt("legs", run.Pull.WalkLegs.size()).UInt("entry", behind ? behind->GetEntry() : 0)
            .UInt("struck_spawn", uint32(struck)).Real("behind_yd", view.BehindYd).UInt("wait_ms", view.WaitMs).UInt("waits_ms", view.WaitsMs)
            .Real("tank_hp_pct", view.PullerPct).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    if (!waits)
    {
        if (waiting)
        {
            jail.Wait = BotPullJail::Wait::None;
            jail.Trail.Clear();
            jail.TrailMs += view.WaitMs;
            jail.TrailEndMs = now ? now : 1;
        }
        return false;
    }
    if (!waiting)
    {
        StopsOnWay(board, tank, run, toStand, "pull_trail_wait", now);
        jail.Wait = BotPullJail::Wait::Trail;
        jail.Trail = behind->GetGUID();
        jail.TrailSinceMs = now ? now : 1;
    }
    return true;
}

bool BotPullApproachOrders::SeeksInGather(BotOrder::Board& board, Player* tank, Run& run, uint32 now)
{
    // A pack carried to a boss closes at the boss, and a puller nothing attacks walks to its shelter by its own order.
    if (!run.Pull.WalkCarryBoss.IsEmpty() || !tank->IsInCombat() || BotShelterOrders::DrawsThrough(tank))
        return false;
    // Outside the hazard's reach the creatures drawn are fought where the puller stands, while the next pack would lead it into the hazard.
    Creature* const next = !run.Pull.WalkRegroup && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size()
        ? ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[run.Pull.WalkLegIdx].Target) : nullptr;
    bool const legLeft = next && next->IsAlive() && !BotDungeonMgr::FightsParty(next, tank->GetGroup());
    bool const edge = BotShelterPlan::StandsBeforeReach(BotShelterOrders::Seeking(tank), BotPrepOrders::FightsBesidesLeftover(run, tank), legLeft,
        legLeft && BotShelterOrders::LegEntersTooLate(tank, next, BotTankTools::GatherTag(tank).RangeYd, now));
    Position spot = tank->GetPosition();
    bool inTime = true;
    if (!edge && !BotShelterOrders::GatherSpot(tank, spot, inTime))
        return false;
    bool const stands = run.Pull.WalkCollapseMs != 0;
    float const spotYd = tank->GetExactDist2d(spot);
    float const standYd = run.Pull.WalkRegroup ? GatherWait(run).GetExactDist2d(spot) : std::numeric_limits<float>::max();
    BotShelterPlan::GatherSeek const seek = BotShelterPlan::SeekInGather(stands, spotYd, standYd, inTime);
    if (seek == BotShelterPlan::GatherSeek::GoesOn)
        return false;
    RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "stop").Str("why", edge ? "hazard_edge" : "shelter").UInt("chain", run.Chain.ChainId)
        .UInt("leg", run.Pull.WalkLegIdx).UInt("legs", run.Pull.WalkLegs.size()).Bool("stands", stands).Real("shelter_yd", spotYd)
        .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
    if (seek == BotShelterPlan::GatherSeek::Ends)
    {
        EndPlan(board, tank, run, now, "shelter", OrderState::Landed, Reason::None, "shelter");
        return true;
    }
    CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
    // The next commit on the chain gathers what is left of it.
    if (run.Pull.WalkLegIdx < run.Pull.WalkLegs.size())
        run.Chain.ChainsDone.erase(run.Chain.ChainId);
    run.Pull.WalkStopWhy = "shelter";
    run.Pull.WalkLegIdx = uint32(run.Pull.WalkLegs.size());
    run.Pull.WalkRegroup = false;
    run.Chain.StandKind = BotDungeonMgr::ChainStandKind::Party;
    run.Chain.StandPos = spot;
    run.Chain.StandMoved = true;
    run.Chain.TankPlace = false;
    return false;
}

void BotPullApproachOrders::Advance(BotInstanceController& controller, BotOrder::Board& board, Player* tank, Run& run, uint32 now)
{
    Group* const group = tank->GetGroup();
    bool const gather = run.Pull.WalkGather;

    if (gather)
    {
        // The gather's bound or the puller's health stops the drawing: the creatures not drawn yet are left, and the
        // puller goes to its stand as after the last creature.
        auto const [summonerLeg, summonerYd] = SummonerLeft(tank, run);
        if (!run.Chain.ContactMs && std::any_of(run.Pack.begin(), run.Pack.end(), [&](ObjectGuid const& guid)
            {
                Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
                return creature && creature->IsAlive() && !run.Pull.Leftover.count(guid) && BotDungeonMgr::FightsParty(creature, group);
            }))
        {
            run.Chain.ContactMs = now ? now : 1;
            run.Chain.ContactHeldMs = run.Pull.Jail.HeldMs;
            // Health that was low on the way to them is judged anew under their blows.
            run.Pull.WalkLowMs = 0;
        }
        run.Chain.WalkWaitMs = BotPullChainRules::WalkWaited(run.Chain.WalkWaitMs, run.Chain.WalkTickMs ? getMSTimeDiff(run.Chain.WalkTickMs, now) : 0,
            controller.PatrolState().Gathers[run.Group].Holds || BotShelterOrders::OwnsMovement(tank) || BotPrepOrders::RestHolding(controller, run, now), run.Chain.ContactMs != 0);
        run.Chain.WalkTickMs = now ? now : 1;
        if (!BotPullApproach::StopsDraw(tank->GetHealthPct(), -1.0f))
            run.Pull.WalkLowMs = 0;
        else if (!run.Pull.WalkLowMs)
            run.Pull.WalkLowMs = now ? now : 1;
        uint32 const lowMs = run.Pull.WalkLowMs ? getMSTimeDiff(run.Pull.WalkLowMs, now) : 0;
        bool const stands = run.Pull.WalkLowMs && run.Pull.Jail.HealthMs < BotPullApproach::HEALTH_WAITS_MS && HealthReached(tank, run);
        bool const heals = run.Pull.WalkCarryBoss.IsEmpty() && BotPullApproach::HealsBeforeDraw(run.Chain.ContactMs != 0, tank->IsInCombat());
        char const* const stop = BotPullChainRules::GatherSpent(BotPullChainOrders::ClockOf(run, now)) ? "timeout"
            : !heals && BotPullApproach::EndsDrawStanding(stands, tank->GetHealthPct(), summonerYd, lowMs) ? "tank_health"
            : StopsForJoined(controller, tank, run, now) ? "joined" : nullptr;
        if (stop && !run.Pull.WalkRegroup && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size())
        {
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "stop").Str("why", stop).UInt("chain", run.Chain.ChainId)
                .UInt("leg", run.Pull.WalkLegIdx).UInt("legs", run.Pull.WalkLegs.size()).Real("tank_hp_pct", tank->GetHealthPct())
                .Real("wait_yd", tank->GetExactDist2d(GatherWait(run))).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
            if (run.Pull.WalkCarryBoss.IsEmpty() && BotPullApproach::JoinedEndsGather(std::string_view(stop) == "joined", run.Chain.ContactMs != 0))
            {
                run.Chain.ChainsDone.erase(run.Chain.GuideChain);
                EndPlan(board, tank, run, now, "joined_first", OrderState::Cancelled, Reason::OtherOrder, "joined_first");
                // The gather's undrawn creatures are no pack in hand any more: the party fights what joined, and the route picks them again.
                return BotPullerOrders::LetGo(controller, run, OrderState::Cancelled, Reason::OtherOrder, now);
            }
            if (run.Pull.WalkCarryBoss.IsEmpty() && run.Chain.GuideChain
                && BotPullApproach::WalksAgain(true, run.Chain.ContactMs != 0, run.Chain.ChainWalks[run.Chain.GuideChain] + 1))
            {
                ++run.Chain.ChainWalks[run.Chain.GuideChain];
                run.Chain.ChainsDone.erase(run.Chain.GuideChain);
                bool const spent = std::string_view(stop) == "timeout";
                return EndPlan(board, tank, run, now, "walks_again", spent ? OrderState::Expired : OrderState::Cancelled, spent ? Reason::Deadline : Reason::OtherOrder, "walks_again");
            }
            CloseOrder(board, run, std::string_view(stop) == "timeout" ? OrderState::Expired : OrderState::Cancelled,
                std::string_view(stop) == "timeout" ? Reason::Deadline : Reason::OtherOrder, now);
            run.Pull.WalkStopWhy = stop;
            // What joined ends the drawing: the walk to the stand keeps clear of the creatures left undrawn, or the party fights here.
            if (std::string_view(stop) == "joined" && run.Pull.WalkCarryBoss.IsEmpty())
                LeaveUndrawn(tank, run);
            run.Pull.WalkLegIdx = uint32(run.Pull.WalkLegs.size());
        }
        // Its health would stop the drawing but for the summoner: that one is next, and the rest is left once it is drawn.
        else if (!heals && !run.Pull.WalkRegroup && summonerLeg != run.Pull.WalkLegIdx && summonerLeg < run.Pull.WalkLegs.size()
            && BotPullApproach::EndsDraw(tank->GetHealthPct(), -1.0f, lowMs))
        {
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "summoner_next").UInt("chain", run.Chain.ChainId)
                .UInt("leg", run.Pull.WalkLegIdx).UInt("summoner_leg", uint32(summonerLeg)).UInt("legs", run.Pull.WalkLegs.size())
                .Real("tank_hp_pct", tank->GetHealthPct()).Real("summoner_yd", summonerYd).Emit();
            CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
            auto const first = run.Pull.WalkLegs.begin() + run.Pull.WalkLegIdx, leg = run.Pull.WalkLegs.begin() + summonerLeg;
            std::rotate(first, leg, leg + 1);
        }
        if (PausesInGather(board, tank, run, now) || SeeksInGather(board, tank, run, now) || WaitsForHealth(board, tank, run, summonerYd, now) || WaitsForMember(board, tank, run, now) || WaitsForHealer(board, tank, run, now) || WaitsForTrail(board, tank, run, now))
            return;
    }
    else if (BringsBoss(run))
    {
        // The leg lasts until the boss fights the party: the puller is in the fight it left all the way.
        using BotPullApproach::BossWalk;
        Creature* const boss = ObjectAccessor::GetCreature(*tank, run.Pull.OverlapBoss);
        BossWalk const walk = BotPullApproach::BossWalkOf(boss && BotDungeonMgr::FightsParty(boss, group), MetOnBossWalk(tank, run), BotPrepOrders::BossLimit(tank));
        if (walk != BossWalk::Goes)
        {
            run.Pull.OverlapHeld = walk == BossWalk::Opened ? "opened" : walk == BossWalk::Met ? "met" : "health";
            if (walk == BossWalk::Opened)
                BotBossFloorOrders::Begin(run, run.Pull.OverlapBoss, now);
            return EndPlan(board, tank, run, now, run.Pull.OverlapHeld.c_str(), walk == BossWalk::Opened ? OrderState::Landed : OrderState::Cancelled,
                Reason::None, nullptr);
        }
    }
    else if (BotPrepOrders::FightsBesidesLeftover(run, tank))
    {
        // The leg that opens the pull ends once the puller fights: it opened, or something met it on the way; the
        // puller's own fight rules take it from here.
        Order const* const open = OpenOrder(board, run.Pull.WalkOrder);
        return EndPlan(board, tank, run, now, open && open->State == OrderState::Fired ? "opened" : "combat",
            open && open->State == OrderState::Fired ? OrderState::Landed : OrderState::Cancelled, Reason::None, nullptr);
    }

    bool const fighting = gather && BotPrepOrders::FightsBesidesLeftover(run, tank);
    while (run.Pull.WalkLegIdx < run.Pull.WalkLegs.size())
    {
        WalkLeg const& leg = run.Pull.WalkLegs[run.Pull.WalkLegIdx];
        Creature* const target = ObjectAccessor::GetCreature(*tank, leg.Target);
        Order* const order = OpenOrder(board, run.Pull.WalkOrder);
        char const* done = nullptr;
        OrderState state = OrderState::Landed;
        Reason reason = Reason::None;
        bool const walkedOff = gather && order && order->Walk.ArrivedMs && target && DrawWalkedOff(tank, leg, target);
        // A pack leg is drawn when any of its creatures fights the party: the rest follow it (assistance, the formation).
        bool packJoined = false;
        if (gather)
            for (ObjectGuid const& guid : leg.Members)
                if (Creature* const member = ObjectAccessor::GetCreature(*tank, guid); member && member->IsAlive()
                    && BotDungeonMgr::FightsParty(member, group))
                    packJoined = true;
        // The wait for a use beside the carried pack has its own bound (`BotGateRules::PEACE_HOLD_MS`).
        if (run.Carry.PeaceWaits && run.Pull.WalkHoldSinceMs)
            run.Pull.WalkHoldSinceMs = now ? now : 1;
        if ((!target || !target->IsAlive()) && !packJoined)
            done = "gone", state = OrderState::Cancelled, reason = Reason::TargetGone;
        else if (gather && (packJoined || BotDungeonMgr::FightsParty(target, group)))
            done = "joined";
        else if (gather && run.Chain.ChainSkipped.count(leg.Target))
            done = "skipped", state = OrderState::Missed, reason = Reason::NoOutcome;
        else if (!gather && order && order->State == OrderState::Fired && !BringsBoss(run))
            done = "opened";
        else if (order && order->Walk.ArrivedMs && getMSTimeDiff(order->Walk.ArrivedMs, now)
            >= ((fighting && tank->IsWithinMeleeRange(target))
                // A draw that is ready and not cast from a far end has no sight or no reach of the creature: waiting changes nothing. One that
                // comes back soon is waited for there.
                || (gather && EndsFar(leg, target, tank) && DrawReachYd(tank, target, 0.0f) > 0.0f && (walkedOff || !tank->IsWithinLOSInMap(target)))
                ? BotPullApproach::AtDrawMs(walkedOff, LEG_FIGHTING_MS) : BOT_DUNGEON_CHAIN_TARGET_MS))
            done = "no_join", state = OrderState::Missed, reason = Reason::NoOutcome;
        else if (order && !order->Walk.ArrivedMs && !order->Walk.Hold && getMSTimeDiff(order->IssuedMs, now) >= std::max(LEG_WALK_MS, order->Walk.BoundMs))
            done = "walk_timeout", state = OrderState::Expired, reason = Reason::Deadline;
        else if (leg.Closed)
            done = "no_way", state = OrderState::Missed, reason = Reason::Range;
        else if (run.Pull.WalkHoldSinceMs && getMSTimeDiff(run.Pull.WalkHoldSinceMs, now) >= (fighting ? LEG_FIGHTING_MS : LEG_HOLD_MS))
            done = "no_way", state = OrderState::Missed, reason = Reason::Range;
        if (!done)
            break;
        // The puller of a carry gather leaves a pack once it has struck every creature of it: one it only woke turns on the first
        // member that heals.
        if (std::string_view(done) == "joined" && !run.Pull.WalkCarryBoss.IsEmpty())
        {
            if (!leg.JoinedMs)
                run.Pull.WalkLegs[run.Pull.WalkLegIdx].JoinedMs = now ? now : 1;
            if (BotCarryRules::StrikesOn(Unstruck(tank, leg), leg.JoinedMs ? getMSTimeDiff(leg.JoinedMs, now) : 0))
                break;
        }
        // Any other gather: the pack the puller walked to. One that joined on the way to another is left to its area strikes.
        else if (std::string_view(done) == "joined" && order && target && target->IsAlive())
        {
            if (!leg.JoinedMs)
                run.Pull.WalkLegs[run.Pull.WalkLegIdx].JoinedMs = now ? now : 1;
            // Creatures it takes back from its walk do not hold it at the pack.
            uint32 unheld = 0;
            float lead = 0.0f;
            Creature const* const loose = LeastHeld(tank, run, unheld, lead);
            bool const running = loose && TakesBackOnTheRun(tank, run, loose, run.Pull.WalkSecureSinceMs ? getMSTimeDiff(run.Pull.WalkSecureSinceMs, now) : 0);
            if (BotCarryRules::GatherStrikesOn(Unstruck(tank, leg, true), running ? 0 : OnMembers(tank, run, leg), leg.JoinedMs ? getMSTimeDiff(leg.JoinedMs, now) : 0,
                !BotPullApproach::StopsDraw(tank->GetHealthPct(), -1.0f), run.PullRoute.KeyLevel && GoesToStandNext(tank, run)))
                break;
        }

        if (gather && state != OrderState::Landed && state != OrderState::Cancelled && target)
        {
            run.Chain.ChainSkipped.insert(leg.Target);
            run.Chain.ChainSkipped.insert(leg.Members.begin(), leg.Members.end());
            // What the way was closed to is no part of a chain that is done: the next commit on it gathers what is left.
            if (std::string_view(done) == "no_way" && run.Pull.WalkCarryBoss.IsEmpty())
                run.Chain.ChainsDone.erase(run.Chain.GuideChain);
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "skip").Str("why", done).UInt("chain", run.Chain.ChainId)
                .UInt("entry", target->GetEntry()).Str("name", target->GetName()).UInt("spawn_id", uint32(target->GetSpawnId()))
                .UInt("members", leg.Members.size()).Real("distance", tank->GetExactDist(target)).Emit();
        }
        // A pack drawn (or whose drawn creature died) with creatures not fighting yet: each gets a leg of its own
        // before the next pack, which ends at once when it joins. Left for the gather's end it is a walk back of the whole route.
        if (gather && (state == OrderState::Landed || state == OrderState::Cancelled))
        {
            std::vector<WalkLeg> stragglers;
            uint32 left = 0;
            for (ObjectGuid const& guid : leg.Members)
                if (Creature* const member = ObjectAccessor::GetCreature(*tank, guid); member && member->IsAlive()
                    && !BotDungeonMgr::FightsParty(member, group))
                {
                    // One that stands by the place of a `Tank` stand is met there.
                    bool const atPlace = run.Chain.TankPlace && member->GetExactDist2d(run.Chain.StandPos) <= BotPullApproach::PLACE_NEAR_YD;
                    if (atPlace || BotPullApproach::FollowsStraggler(run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Tank,
                        run.Pull.WalkLegIdx + 1 == run.Pull.WalkLegs.size(), Roams(member), tank->GetExactDist2d(member)))
                    {
                        stragglers.push_back({ member->GetGUID(), member->GetEntry(), member->GetSpawnId(), {}, false });
                        stragglers.back().StandOwn = atPlace;
                        continue;
                    }
                    // It is no part of this pull any more: the route picks it as one of its own, with a way planned.
                    std::erase(run.Pack, guid);
                    run.PackAlive.erase(guid);
                    run.Pull.PackHealth.erase(guid);
                    ++left;
                }
            if (left)
                RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "straggler_left").UInt("chain", run.Chain.ChainId)
                    .UInt("left", left).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
            if (left && run.Pull.WalkCarryBoss.IsEmpty())
                run.Chain.ChainsDone.erase(run.Chain.GuideChain);
            if (!stragglers.empty())
            {
                RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "pack_drawn").Str("why", done).UInt("chain", run.Chain.ChainId)
                    .UInt("leg", run.Pull.WalkLegIdx).UInt("members", leg.Members.size()).UInt("not_joined", stragglers.size())
                    .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
                run.Pull.WalkLegs[run.Pull.WalkLegIdx].Members.clear();
                run.Pull.WalkLegs.insert(run.Pull.WalkLegs.begin() + run.Pull.WalkLegIdx + 1, std::make_move_iterator(stragglers.begin()),
                    std::make_move_iterator(stragglers.end()));
            }
        }
        CloseOrder(board, run, state, reason, now);
        if (!gather)
        {
            if (BringsBoss(run))
                run.Pull.OverlapHeld = done;
            return EndPlan(board, tank, run, now, done, OrderState::Landed, Reason::None, nullptr);
        }
        // The next leg's way was planned from this creature's spot; the puller draws a pack from range or as it comes
        // within its aggro radius and stands elsewhere, so the way is checked (and planned again when blocked) from where
        // it stands.
        if (run.Pull.WalkLegIdx + 1 < run.Pull.WalkLegs.size())
        {
            run.Pull.WalkLegs[run.Pull.WalkLegIdx + 1].Waypoints.clear();
            run.Pull.WalkLegs[run.Pull.WalkLegIdx + 1].ReachYd = 0.0f;
        }
        ++run.Pull.WalkLegIdx;
        run.Pull.WalkHoldSinceMs = 0;
        run.Pull.WalkCheckMs = 0;
    }
    if (run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size())
    {
        run.Pull.Jail.Wait = BotPullJail::Wait::None;
        if (!gather)
            return EndPlan(board, tank, run, now, "no_legs", OrderState::Landed, Reason::None, nullptr);
        // Every creature is drawn: the gather's stand (the guide's `stand chain` line) - at the puller's last pack (`Tank`),
        // at the party's spot (`Party`), else back at the members' wait point.
        Order const* const back = OpenOrder(board, run.Pull.WalkOrder);
        // A carry gather that drew nothing is no carry: its route pulls are ordinary ones from here.
        if (!run.Pull.WalkCarryBoss.IsEmpty() && !run.Pull.WalkRegroup && !BotPrepOrders::FightsBesidesLeftover(run, tank))
        {
            BotCarryOrders::NothingDrawn(run, tank);
            return EndPlan(board, tank, run, now, "nothing_drawn", OrderState::Missed, Reason::NoOutcome, "nothing_drawn");
        }
        if (run.Pull.WalkRegroup)
        {
            // The stand starts at the distance a puller needs no walk back from, still working a loose creature or not: the
            // cooldowns the gather held are for the pack that closes on it here.
            if (BotPullApproach::StandRunsAway(run.Pull.WalkCollapseMs != 0, !run.Pull.WalkCarryBoss.IsEmpty(), run.PullRoute.KeyLevel)
                || !back || back->Walk.ArrivedMs || getMSTimeDiff(back->IssuedMs, now) >= (run.Pull.WalkCarryBoss.IsEmpty() ? LEG_WALK_MS : std::max(LEG_WALK_MS, back->Walk.BoundMs))
                || tank->GetExactDist2d(GatherWait(run)) <= BotPullApproach::RegroupYd(run.Chain.StandMoved, REGROUP_YD))
                return Collapse(board, tank, run, now);
            return;
        }
        // The tag creatures the tagger handed back are the puller's last legs.
        if (!run.Chain.TagsHandback.empty() && run.Pull.WalkStopWhy.empty())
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
        // A `Tank` stand: the puller turns back to a pack that trails it and stands where they meet, near the place. The members go there too.
        if (MeetsPack(controller, tank, run, now))
            run.Chain.TankPlace = false;
        // One with a place: the puller brings the pack there, and the members, who came with it, go there too.
        if (GoesToPlace(tank, run))
        {
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "to_place").UInt("chain", run.Chain.ChainId)
                .Real("x", run.Chain.StandPos.GetPositionX()).Real("y", run.Chain.StandPos.GetPositionY()).Real("place_yd", tank->GetExactDist2d(run.Chain.StandPos))
                .Str("why", run.Pull.WalkStopWhy).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
            run.Chain.StandKind = BotDungeonMgr::ChainStandKind::Party;
            run.Chain.StandMoved = true;
        }
        run.Chain.TankPlace = false;
        // A `Tank` stand: the puller stands where it drew its last pack and the members' wait point moves up its trail to it. Beside a
        // creature that waits it brings the pack to a clear place instead, which is a `Party` stand from here.
        if (run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Tank && !LeaveDrawPlace(controller, tank, run, now))
        {
            run.Pull.WalkRegroup = true;
            BotPullChainOrders::StandAt(tank, run);
            return Collapse(board, tank, run, now);
        }
        // A caster it drew that stands off from the stand is interrupted at its feet first.
        if (run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party && FetchesCaster(tank, run, now))
            return;
        // A patrol that would meet the puller on every way back goes by first.
        if (run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party
            && tank->GetExactDist2d(run.Chain.StandPos) > BotPullApproach::RegroupYd(run.Chain.StandMoved, REGROUP_YD)
            && BotPatrolOrders::BackHolds(controller, tank, run, now))
            return;
        // A `Party` stand: the puller brings the pack to the stand. Without a stand line: back to the members' wait point on
        // its trail.
        run.Pull.WalkRegroup = true;
        Position const wait = GatherWait(run);
        float const waitYd = tank->GetExactDist2d(wait);
        if (waitYd <= BotPullApproach::RegroupYd(run.Chain.StandMoved, REGROUP_YD))
            return Collapse(board, tank, run, now);
        G3D::Vector3 const from(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
        G3D::Vector3 const to(wait.GetPositionX(), wait.GetPositionY(), wait.GetPositionZ());
        LegWay way;
        BotPatrolRules::Passing passing;
        Creature* by = nullptr;
        if (BotPullerOrders::RunRoute(tank, run))
            way = PickBackWay(tank, run, from, to, BotPatrolOrders::BacksOf(controller, run, tank->GetPosition()), passing, by);
        // No clear way back: the pack is fought here, and the members come to the puller. So is one a patrol meets on every way, where none
        // comes to the fight here.
        bool const routed = BotPullerOrders::RunRoute(tank, run) != nullptr;
        bool const cutOff = way.Found && passing.Met() && BotPatrolOrders::FightClear(tank, run, tank->GetPosition());
        if (cutOff || BotPullApproach::StandsShort(routed, way.Found, routed && !way.Found && WayWakes(tank, run, to.x, to.y, to.z)))
        {
            RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "stand_short").UInt("chain", run.Chain.ChainId)
                .Real("wait_yd", waitYd).Real("wait_x", to.x).Real("wait_y", to.y).Str("tried", way.Tried).Real("patrol_sec", passing.MeetSec).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
            run.Chain.StandKind = BotDungeonMgr::ChainStandKind::Tank;
            BotPullChainOrders::StandAt(tank, run);
            return Collapse(board, tank, run, now);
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
        float walkYd = 0.0f;
        for (G3D::Vector3 at = from; BotPullApproach::WalkPoint const& point : fresh.Walk.Waypoints)
        {
            G3D::Vector3 const next(point.X, point.Y, point.Z);
            walkYd += (next - at).length();
            at = next;
        }
        fresh.Walk.BoundMs = uint32(LEG_WALK_SHARE * 1000.0f * walkYd / std::max(1.0f, BotPaceOrders::FootSpeed(tank)));
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "regroup").UInt("chain", run.Chain.ChainId)
            .Real("wait_yd", waitYd).Real("wait_x", to.x).Real("wait_y", to.y).UInt("waypoints_n", fresh.Walk.Waypoints.size())
            .Bool("way_found", way.Found).Str("tried", way.Tried).Real("walk_yd", walkYd).Real("patrol_sec", passing.MeetSec)
            .Real("patrol_clear_yd", by ? passing.ClearYd : -1.0f).UInt("patrol_spawn", by ? uint32(by->GetSpawnId()) : 0).Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        run.Pull.WalkOrder = board.Issue(std::move(fresh), now).Id;
        return;
    }

    WalkLeg& leg = run.Pull.WalkLegs[run.Pull.WalkLegIdx];
    Creature* const target = ObjectAccessor::GetCreature(*tank, leg.Target);
    Order* order = OpenOrder(board, run.Pull.WalkOrder);
    // In the air it stands on no floor to plan a way from.
    if (order && tank->HasUnitState(UNIT_STATE_JUMPING))
        return;
    // The puller stands at its creature and draws it: nothing is in the way any more. One that walked off is gone after.
    if (order && order->Walk.ArrivedMs)
    {
        if (!gather || !GoesAfter(board, tank, run, leg, target, now))
            return;
        order = nullptr;
    }
    // A pull that is no gather, walked to beside a jailer's fight, stops for the prisons on its way alone (`JailerKeeps` let it go).
    bool const besideJail = !gather && run.Pull.OverlapPull && run.Pull.OverlapBoss.IsEmpty() && JailerHolds(tank);
    if (besideJail && run.Pull.Jail.UnderWay.IsEmpty() && tank->GetExactDist2d(target) > BotPullJail::WALK_ON_YD)
        run.Pull.Jail.UnderWay = leg.Target;
    if (gather || (besideJail && !run.Pull.Jail.UnderWay.IsEmpty()))
    {
        if (JailHolds(board, tank, run, leg, target, now))
            return;
    }
    else
        run.Pull.Jail.Wait = BotPullJail::Wait::None;
    order = OpenOrder(board, run.Pull.WalkOrder);

    // The leg's way from where the puller stands now: the planned waypoints still ahead while nothing stands on them,
    // else a new way round (a patrol walked onto it, or the puller stands elsewhere than the plan's start).
    if (order && run.Pull.WalkCheckMs && getMSTimeDiff(run.Pull.WalkCheckMs, now) < LEG_CHECK_MS)
        return;
    run.Pull.WalkCheckMs = now ? now : 1;
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(tank, run);
    G3D::Vector3 const from(tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ());
    std::vector<BotPullApproach::WalkPoint> ahead = order ? std::vector<BotPullApproach::WalkPoint>(
        order->Walk.Waypoints.begin() + std::min<std::size_t>(order->Walk.Next, order->Walk.Waypoints.size()), order->Walk.Waypoints.end())
        : leg.Waypoints;
    bool replan = false;
    LegWay way;
    FloorWay round;
    WalkWorld world;
    bool const timesDraw = route && gather && BotPatrolOrders::TimesDraw(tank, run);
    // A drawn pack does not beat on a puller that waits for a patrol.
    auto const drawYd = [&]
    {
        return gather && !AwaitsPlace(tank, run, leg) && !DrawnBeside(tank, run, run.Pull.WalkLegIdx, target)
            ? BotPullApproach::DrawEndYd(Fetches(run, target, leg),
                DrawReachYd(tank, target, tank->GetExactDist2d(target) / std::max(1.0f, BotPaceOrders::FootSpeed(tank)))) : 0.0f;
    };
    if (route)
    {
        // The way round ended where its creature notices the puller: the last yards to it are not looked at again.
        if (order && !order->Walk.Hold && leg.ReachYd > 0.0f && ahead.empty())
            return;
        float const marginYd = WALK_MARGIN_YD;
        world = WalkThreats(tank, run, from, run.Pull.WalkLegs, run.Pull.WalkLegIdx, marginYd);
        if (timesDraw || (order && run.Pull.WalkTimed))
            ForecastPatrols(tank, Patrols::None, world, 0.0f, 0.0f);
        std::size_t const standing = world.Threats.size();
        if (gather && !leg.PastDrawn && BotPrepOrders::FightsBesidesLeftover(run, tank))
            AddDrawnAhead(tank, run, target->GetPositionX(), target->GetPositionY(), world);
        std::vector<BotPullApproach::Point> walk;
        for (BotPullApproach::WalkPoint const& p : ahead)
            walk.push_back({ p.X, p.Y });
        if (leg.ReachYd <= 0.0f || ahead.empty())
            walk.push_back({ target->GetPositionX(), target->GetPositionY() });
        BotPullApproach::Point const to{ target->GetPositionX(), target->GetPositionY() };
        // A way round between two packs keeps the margin it was found with.
        if (leg.PassesNear)
            world = PassedNear(tank, run, std::move(world));
        std::vector<BotPullApproach::Threat> const kept = BotPullApproach::Eased(world.Within(leg.MarginYd >= 0.0f ? leg.MarginYd : marginYd), world.Aggro,
            { from.x, from.y }, to);
        // A leg with no waypoints is walked as the pathfinder leads, which bends off the line the disks are tested on.
        int32 bendsInto = -1;
        if (ahead.empty() && leg.ReachYd <= 0.0f)
        {
            float endZ = target->GetPositionZ();
            char const* why = "";
            LegClear(tank, from, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), kept, endZ, why, &bendsInto);
        }
        if (bendsInto >= 0 || BotPullApproach::FirstOnWalk({ from.x, from.y }, walk, kept) >= 0 || (order && order->Walk.Hold))
        {
            if (order && order->Walk.Hold && run.Pull.WalkRoundMs && getMSTimeDiff(run.Pull.WalkRoundMs, now) < LEG_ROUND_MS)
                return;
            G3D::Vector3 const at(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
            world.Threats = BotPullApproach::Eased(std::move(world.Threats), world.Aggro, { from.x, from.y }, to);
            bool waits = false;
            leg.MarginYd = -1.0f;
            leg.ReachYd = 0.0f;
            auto const search = [&]
            {
                float const tauntYd = drawYd();
                way = RouteWay(tank, run, from, at, world, PullNumberOf(run, leg.Spawn), BotPrepOrders::FightsBesidesLeftover(run, tank) ? nullptr : &waits,
                    NoticedYd(tank, target), &leg.ReachYd, tauntYd);
                if (waits || way.Found)
                {
                    if (waits)
                        run.Pull.WalkRoundMs = now ? now : 1;
                    return;
                }
                run.Pull.WalkRoundMs = now ? now : 1;
                round = RoundLeg(tank, run, from, target, world, marginYd, tauntYd);
                // Past a creature the logs leave alone nearer than they pass it, outside the radius it notices the puller in, before it is fought.
                bool const leftAlone = !round.Way.Found && !round.Roams && std::ranges::any_of(round.Blockers,
                    [&](Creature const* blocker) { return BotRouteView::LeftAlone(run, blocker->GetSpawnId()); });
                // First, though, the far end of the taunt that comes back soon: the puller waits there with what it drew, and wakes nobody.
                if (leftAlone && gather && tauntYd <= 0.0f && !AwaitsPlace(tank, run, leg) && !DrawnBeside(tank, run, run.Pull.WalkLegIdx, target))
                    if (float const backYd = DrawReachYd(tank, target, TAUNT_WAIT_SEC); backYd > 0.0f)
                        if (FloorWay far = RoundLeg(tank, run, from, target, world, marginYd, BotPullApproach::DrawEndYd(Fetches(run, target, leg), backYd)); far.Way.Found)
                        {
                            far.Way.Tried = Trinity::StringFormat("{}; for the taunt to come back: {}", round.Way.Tried, far.Way.Tried);
                            round = std::move(far);
                        }
                if (leftAlone && !round.Way.Found)
                    if (FloorWay near = RoundLeg(tank, run, from, target, PassedNear(tank, run, world), marginYd, tauntYd); near.Way.Found)
                    {
                        near.Way.Tried = Trinity::StringFormat("{}; past the left alone: {}", round.Way.Tried, near.Way.Tried);
                        round = std::move(near);
                        leg.PassesNear = true;
                    }
                way.Tried += Trinity::StringFormat("; {}", round.Way.Tried);
                if (round.Way.Found)
                {
                    way.Found = true;
                    way.Waypoints = round.Way.Waypoints;
                    way.Length = round.Way.Length;
                    leg.MarginYd = round.MarginYd;
                    leg.ReachYd = round.ReachYd;
                }
            };
            search();
            bool const foundRound = way.Found || waits;
            float const roundYd = way.Found ? way.Length + leg.ReachYd : 0.0f;
            // Drawn creatures run on to the puller. A way that leaves the corridor for them and leads over a patrol's walk brings that one too.
            auto const overWalk = [&]
            {
                std::vector<BotPatrolRules::TrackPoint> const points = BotPatrolRules::Spread(TrackOfWay(from, way, way.Waypoints.empty() || leg.ReachYd <= 0.0f ? at
                    : G3D::Vector3(way.Waypoints.back().X, way.Waypoints.back().Y, way.Waypoints.back().Z)), OVER_WALK_STEP_YD);
                return std::ranges::any_of(points, [&](BotPatrolRules::TrackPoint const& p)
                    { return BotPatrolOrders::OverWalk(controller, tank, run, p.X, p.Y, p.Z, OVER_WALK_YD) != nullptr; });
            };
            bool const leavesForDrawn = way.Found && !way.Corridor && world.Threats.size() > standing && run.PullRoute.KeyLevel && overWalk();
            if (leavesForDrawn
                || BotPullApproach::LooksPastDrawn(foundRound, world.Threats.size() - standing, roundYd, std::hypot(at.x - from.x, at.y - from.y)))
            {
                LegWay const keptWay = way;
                FloorWay const keptRound = round;
                WalkWorld const keptWorld = world;
                float const keptMarginYd = leg.MarginYd, keptReachYd = leg.ReachYd;
                bool const keptNear = leg.PassesNear;
                world.Threats.resize(standing);
                world.Creatures.resize(standing);
                world.Aggro.resize(standing);
                round = FloorWay();
                leg.MarginYd = -1.0f;
                leg.ReachYd = 0.0f;
                search();
                leg.PastDrawn = BotPullApproach::WalksPastDrawn(foundRound, roundYd, way.Found, way.Length + leg.ReachYd)
                    || (leavesForDrawn && way.Found && way.Corridor);
                if (foundRound && !leg.PastDrawn)
                {
                    way = keptWay;
                    round = keptRound;
                    world = keptWorld;
                    leg.MarginYd = keptMarginYd;
                    leg.ReachYd = keptReachYd;
                    leg.PassesNear = keptNear;
                    waits = false;
                }
                else
                    way.Tried = Trinity::StringFormat("{}; past the drawn: {}", keptWay.Tried, way.Tried);
            }
            float const straightYd = std::hypot(at.x - from.x, at.y - from.y);
            bool const drawn = gather && BotPrepOrders::FightsBesidesLeftover(run, tank);
            if (way.Found && !way.Waypoints.empty() && drawn && way.Length + leg.ReachYd > straightYd + BotPullApproach::DRAWN_ROUND_YD)
            {
                Creature* patrol = nullptr;
                BotPullApproach::WalkPoint const& last = way.Waypoints.back();
                // A way that ends short of the creature ends at its last point.
                float const clearYd = BotPatrolOrders::PassingOn(tank, run,
                    TrackOfWay(from, way, leg.ReachYd > 0.0f ? G3D::Vector3(last.X, last.Y, last.Z) : at), patrol).ClearYd;
                if (patrol && BotPullApproach::RoundPastPatrol(drawn, way.Length + leg.ReachYd, straightYd, clearYd))
                {
                    way.Tried += Trinity::StringFormat("; {:.0f} yd long and met by patrol {} at {:.0f} yd", way.Length + leg.ReachYd, patrol->GetSpawnId(), clearYd);
                    way.Found = false;
                    way.Roamer = true;
                    way.Waypoints.clear();
                    round = FloorWay();
                    leg.MarginYd = -1.0f;
                    leg.ReachYd = 0.0f;
                    run.Pull.WalkRoundMs = now ? now : 1;
                }
            }
            replan = true;
        }
    }
    // The gather is led round the whole walk of a patrol where the floor leaves room for it.
    if (route && gather && run.PullRoute.KeyLevel && (!order || replan) && (!replan || way.Found) && run.Pull.WalkCarryBoss.IsEmpty())
    {
        OffWalk const off = RoundWalks(tank, run, from, target, leg, ahead, world, drawYd(), way);
        if (off == OffWalk::Takes)
            replan = true;
        else if (off == OffWalk::None && !order && !leg.WalkAsked)
        {
            leg.WalkAsked = true;
            if (DrawsOffWalkFirst(board, tank, run, from, target, now))
                return;
        }
    }
    // A patrol walks into the way by the time the puller is there: the way leads round where it is then.
    bool timed = false;
    bool shutByPatrol = false;
    if (route && gather && (!replan || way.Found) && run.Pull.WalkCarryBoss.IsEmpty() && getMSTimeDiff(run.Pull.WalkTimedMs, now) >= TIMED_CHECK_MS
        && !(order && !replan && run.Pull.WalkTaken) && !timesDraw)
    {
        run.Pull.WalkTimedMs = now;
        float metYd = std::numeric_limits<float>::max();
        timed = RoundTimed(tank, run, from, target, leg, order && !replan, ahead, world, drawYd(), way, metYd);
        replan = replan || timed;
        shutByPatrol = BotPullApproach::ShutByPatrol(run.PullRoute.KeyLevel && BotPrepOrders::FightsBesidesLeftover(run, tank), metYd);
        if (shutByPatrol)
        {
            way = LegWay();
            round = FloorWay();
            way.Roamer = true;
            way.Tried = Trinity::StringFormat("a patrol notices the puller on the way, {:.1f} yd inside its reach", -metYd);
            timed = false;
            replan = true;
        }
    }
    // Nothing is drawn yet and a patrol holds a member back: the puller stands until the party can come with it. So it does before a carried pack whose
    // blows would break a member's use beside it (`BotCarryOrders`).
    if (route && !run.Pull.WalkLegIdx && !BotPrepOrders::FightsBesidesLeftover(run, tank) && (run.Carry.PeaceWaits || BotWayOrders::WaitsForMembers(tank, run)))
    {
        way = LegWay();
        round = FloorWay();
        way.Roamer = true;
        way.Tried = run.Carry.PeaceWaits ? "a use needs peace" : "a patrol holds a member";
        run.Pull.WalkRoundMs = now ? now : 1;
        replan = true;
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
    // No way round. Creatures of the gather's own pack that come first on the way are drawn before this leg's. The others join the gather
    // when the party lives through them with it. What it does not: while the drawn creatures fight, the leg goes to the gather's end and
    // is then left to the next pull; else creatures that walk may walk off, so the puller holds for them; the ones that stand, and
    // those that stay, are taken as a pull of their own before this one. Nobody the run has not planned to fight is walked into.
    bool holdNow = replan && !way.Found && (carryBlocker || (round.Blockers.empty() && way.Roamer));
    bool leaves = false;
    bool anotherLeg = false;
    for (std::size_t i = run.Pull.WalkLegIdx + 1; i < run.Pull.WalkLegs.size() && !anotherLeg; ++i)
        anotherLeg = !run.Pull.WalkLegs[i].Deferred;
    leaves = shutByPatrol && (leg.Deferred || !anotherLeg);
    if (carryBlocker && BotPullApproach::ShutByCarry(gather, BotPrepOrders::FightsBesidesLeftover(run, tank), anotherLeg, !run.Pull.WalkCarryBoss.IsEmpty()))
        BotCarryOrders::NoteShut(run, { carryBlocker }, now);
    char const* straightAs = "blocked_straight";
    if (replan && !way.Found && !carryBlocker && !round.Blockers.empty())
    {
        auto const own = [&](Creature const* creature) { return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end(); };
        std::vector<Creature*> others;
        std::copy(round.Blockers.begin(), std::find_if(round.Blockers.begin(), round.Blockers.end(), own), std::back_inserter(others));
        char const* alongWhy = "";
        WalkLeg along;
        bool const joins = !others.empty() && gather && TakeAlong(controller, tank, run, others, target, along, alongWhy);
        ClosedWay const closed = BotPullApproach::AtClosedWay(others.empty(), gather, joins, gather && BotPrepOrders::FightsBesidesLeftover(run, tank),
            anotherLeg && !leg.Deferred, round.Roams);
        if (closed == ClosedWay::DrawFirst)
        {
            straightAs = "blocked_own_pack";
            Creature const* const first = round.Blockers.front();
            for (std::size_t i = run.Pull.WalkLegIdx + 1; i < run.Pull.WalkLegs.size() && !leg.Promoted; ++i)
            {
                WalkLeg const& other = run.Pull.WalkLegs[i];
                if (other.Target != first->GetGUID() && std::find(other.Members.begin(), other.Members.end(), first->GetGUID()) == other.Members.end())
                    continue;
                LegRow(tank, run, run.Pull.WalkLegIdx, target, from, world, way, "drawn_first", order ? "walking" : "leg_start");
                CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
                WalkLeg before = other;
                before.Target = first->GetGUID();
                before.Entry = first->GetEntry();
                before.Spawn = first->GetSpawnId();
                before.Members.clear();
                if (other.Target != before.Target)
                    before.Members.push_back(other.Target);
                std::copy_if(other.Members.begin(), other.Members.end(), std::back_inserter(before.Members),
                    [&](ObjectGuid const& guid) { return guid != before.Target; });
                before.Promoted = true;
                before.Deferred = false;
                before.MarginYd = -1.0f;
                before.ReachYd = 0.0f;
                before.Closed = false;
                before.Waypoints.clear();
                run.Pull.WalkLegs.erase(run.Pull.WalkLegs.begin() + i);
                run.Pull.WalkLegs.insert(run.Pull.WalkLegs.begin() + run.Pull.WalkLegIdx, std::move(before));
                run.Pull.WalkHoldSinceMs = 0;
                run.Pull.WalkCheckMs = 0;
                return;
            }
        }
        else if (closed == ClosedWay::TakeAlong)
        {
            LegRow(tank, run, run.Pull.WalkLegIdx, target, from, world, way, "taken_along", order ? "walking" : "leg_start");
            CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
            run.Pull.WalkLegs.insert(run.Pull.WalkLegs.begin() + run.Pull.WalkLegIdx, std::move(along));
            run.Pull.WalkHoldSinceMs = 0;
            run.Pull.WalkCheckMs = 0;
            return;
        }
        else if (closed != ClosedWay::PullFirst)
        {
            holdNow = true;
            leaves = closed == ClosedWay::Leave;
            way.Tried += Trinity::StringFormat("; not taken along: {}", alongWhy);
        }
        else
        {
            uint32 const heldMs = run.Pull.WalkHoldSinceMs ? getMSTimeDiff(run.Pull.WalkHoldSinceMs, now) : 0;
            uint32 taken = 0;
            bool fits = false;
            char const* why = "";
            BotForcesOrders::WayTake const take = BotForcesOrders::TakeWay(controller, run, tank, others, target, true, taken, fits, why);
            // One the logs leave alone is fought last: a patrol beside it may open the way until then.
            bool const leftAlone = std::ranges::any_of(others, [&](Creature const* creature) { return BotRouteView::LeftAlone(run, creature->GetSpawnId()); });
            bool const waits = leftAlone ? run.Pull.LeftAloneCloses.Seen(now) < LEG_LEFT_ALONE_HOLD_MS : heldMs < LEG_WAY_HOLD_MS;
            if (take == BotForcesOrders::WayTake::Planned)
                straightAs = "blocked_planned";
            else if (take == BotForcesOrders::WayTake::Taken && (!waits || (!round.Roams && fits && !leftAlone)))
            {
                LegRow(tank, run, run.Pull.WalkLegIdx, target, from, world, way, fits ? "way_pull" : "way_pull_unfit", order ? "walking" : "leg_start");
                BotForcesOrders::TakeWay(controller, run, tank, others, target, false, taken, fits, why);
                run.Pull.LeftAloneCloses = {};
                // Nothing of the gather is drawn: its chain stays open, and the way's pack is gathered with what fits beside it.
                if (gather)
                    run.Chain.ChainsDone.erase(run.Chain.GuideChain);
                EndPlan(board, tank, run, now, "way_pull", OrderState::Cancelled, Reason::OtherOrder, "way_pull");
                BotPullerOrders::LetGo(controller, run, OrderState::Cancelled, Reason::OtherOrder, now);
                return;
            }
            else if (take == BotForcesOrders::WayTake::Taken || waits || gather)
                holdNow = true;
            else if (!IsEncounterBoss(target))
            {
                LegRow(tank, run, run.Pull.WalkLegIdx, target, from, world, way, "way_closed", why);
                auto& skip = controller.PullerState().Parties[run.Group].PullSkip;
                for (ObjectGuid const& guid : run.Pack)
                    skip.insert(guid);
                EndPlan(board, tank, run, now, "way_closed", OrderState::Missed, Reason::Range, nullptr);
                BotPullerOrders::LetGo(controller, run, OrderState::Missed, Reason::Range, now);
                return;
            }
        }
    }
    // While the drawn creatures fight the puller it does not stand and wait for a way round while another pack can be drawn:
    // the leg goes to the gather's end once (a walking creature in the way may have walked off by then). When only deferred
    // legs are left the puller holds for the way to open, bounded as before, unless what closes it stands.
    if (gather && holdNow && BotPrepOrders::FightsBesidesLeftover(run, tank) && !leg.Deferred && anotherLeg)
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
        moved.ReachYd = 0.0f;
        run.Pull.WalkLegs.erase(run.Pull.WalkLegs.begin() + run.Pull.WalkLegIdx);
        // A jailing creature that was moved there before stays the last: its way is looked for from the packs drawn before it.
        auto const jails = [tank](WalkLeg const& of) { Creature* const creature = ObjectAccessor::GetCreature(*tank, of.Target); return creature && Jails(creature); };
        auto at = run.Pull.WalkLegs.end();
        if (!jails(moved))
            while (at != run.Pull.WalkLegs.begin() + run.Pull.WalkLegIdx && std::prev(at)->Deferred && jails(*std::prev(at)))
                --at;
        run.Pull.WalkLegs.insert(at, std::move(moved));
        return;
    }
    if (leaves)
    {
        LegRow(tank, run, run.Pull.WalkLegIdx, target, from, world, way, "blocked", order ? "walking" : "leg_start");
        leg.Closed = true;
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
        LegRow(tank, run, run.Pull.WalkLegIdx, target, from, world, way, way.Found ? "detour" : holdNow ? "blocked" : straightAs,
            order ? "walking" : "leg_start");
        leg.Replanned = true;
        run.Pull.WalkTimed = timed;
        run.Pull.WalkTaken = false;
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
    float walkYd = 0.0f;
    G3D::Vector3 at = from;
    for (BotPullApproach::WalkPoint const& point : fresh.Walk.Waypoints)
    {
        G3D::Vector3 const next(point.X, point.Y, point.Z);
        walkYd += (next - at).length();
        at = next;
    }
    walkYd += target->GetExactDist(at.x, at.y, at.z);
    fresh.Walk.BoundMs = uint32(LEG_WALK_SHARE * 1000.0f * walkYd / std::max(1.0f, BotPaceOrders::FootSpeed(tank)));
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
            if ((run.Chain.StandAtMs || tank->IsInCombat()) && !mechanic && tank->GetMap() == map)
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
            // The gather in progress ends here too: a dead puller's own update belongs to its recovery, and one raised at once would
            // leave the gather open with no walk, its members waiting for the pack.
            char const* const why = !tank || !tank->IsAlive() ? "tank_dead" : run.Wipe ? "wipe" : run.Ending ? "ending" : "pack_gone";
            EndPlan(board, tank, run, now, why, OrderState::Cancelled, Reason::CasterDead, why);
            continue;
        }
        if (open && open->Bot != tank->GetGUID())
            CloseOrder(board, run, OrderState::Cancelled, Reason::OtherOrder, now);
        if (run.Pull.Walk == WalkPlanState::Asked)
            MakePlan(controller, tank, run, now);
        if (run.Pull.Walk == WalkPlanState::Planned)
            Advance(controller, board, tank, run, now);
    }

    if (board.HasChanges())
        BotOrder::EmitChanges(board, map);
    board.EraseIf([now](Order const& order)
    {
        return order.Kind == OrderKind::PullWalk && !BotOrder::IsOpen(order.State) && BotOrder::Diff(now, order.StateMs) > int64(KEEP_MS);
    });
}

namespace
{
    /// Whether the members' wait point becomes the `Party` stand now (`BotPullApproach::MembersClose`): every living member but the
    /// tagger may go to it, or the stand began. Each goes by its own time (`BotPullChainOrders::MemberWaitOf`).
    bool MembersClose(Player* tank, Run const& run)
    {
        if (run.Pull.WalkCollapseMs)
            return true;
        std::vector<float> memberSec;
        if (Group const* const group = tank->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player const* const member = reference.GetSource(); member && member != tank && member->IsAlive()
                    && member->GetMap() == tank->GetMap() && member->GetGUID() != run.Chain.Tagger)
                    memberSec.push_back(BotPullApproach::SecToStand(member->GetExactDist2d(run.Chain.StandPos), BotPaceOrders::FootSpeed(member)));
        return BotPullApproach::MembersClose(BotPullApproachOrders::PullerStandSec(tank, run), memberSec);
    }

    /// The way the puller brings the pack back: from the gather's last creature it has not drawn (none: from the puller) to the stand.
    float WalkBackYd(Player* tank, Run const& run)
    {
        for (std::size_t i = run.Pull.WalkLegs.size(); i-- > run.Pull.WalkLegIdx;)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target);
                creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
                return creature->GetExactDist2d(run.Chain.StandPos);
        return tank->GetExactDist2d(run.Chain.StandPos);
    }
}

float BotPullApproachOrders::PullerStandSec(Player* tank, Run const& run)
{
    if (run.Pull.WalkRegroup)
        return PullerDrawSec(tank, run);
    BotPullApproach::Point const from = { tank->GetPositionX(), tank->GetPositionY() };
    BotPullApproach::Point const stand = { run.Chain.StandPos.GetPositionX(), run.Chain.StandPos.GetPositionY() };
    return BotPullApproach::StandSec(PullerDrawSec(tank, run), BotPullApproach::DrawSec(from, {}, stand, BotPaceOrders::SteadySpeed(tank)));
}

float BotPullApproachOrders::DrawStandSec(Player* tank, Run const& run, Position& place)
{
    if (run.Pull.Walk == WalkPlanState::None || (run.Pull.WalkLegs.empty() && !run.Pull.WalkRegroup))
        return -1.0f;
    bool const party = run.Pull.WalkGather && run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party;
    if (run.Pull.WalkRegroup)
    {
        place = party ? run.Chain.StandPos : tank->GetPosition();
        return party ? PullerStandSec(tank, run) : 0.0f;
    }
    std::vector<Creature const*> left;
    for (std::size_t i = run.Pull.WalkLegIdx; i < run.Pull.WalkLegs.size(); ++i)
        if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target);
            creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
            left.push_back(creature);
    float seconds = 0.0f;
    if (party)
    {
        place = run.Chain.StandPos;
        seconds = PullerStandSec(tank, run);
    }
    else if (!left.empty())
    {
        // It stands where it has drawn the last one.
        place = left.back()->GetPosition();
        std::vector<BotPullApproach::Point> points;
        for (Creature const* const creature : left)
            points.emplace_back(creature->GetPositionX(), creature->GetPositionY());
        seconds = BotPullApproach::DrawSec({ tank->GetPositionX(), tank->GetPositionY() }, points, points.back(), BotPaceOrders::SteadySpeed(tank));
    }
    // A mount is that much earlier at the first one.
    if (!left.empty() && BotPaceOrders::Rides(tank))
        seconds -= std::max(0.0f, tank->GetExactDist2d(left.front()) - BotPaceRules::FOOT_PULL_YD) * 0.5f / BotPaceOrders::SteadySpeed(tank);
    return std::max(0.0f, seconds);
}

float BotPullApproachOrders::PullerDrawSec(Player* tank, Run const& run)
{
    if (run.Pull.WalkRegroup)
        return BotPullApproach::SecToStand(tank->GetExactDist2d(run.Chain.StandPos), BotPaceOrders::FootSpeed(tank));
    std::vector<BotPullApproach::Point> left;
    for (std::size_t i = run.Pull.WalkLegIdx; i < run.Pull.WalkLegs.size(); ++i)
        if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target);
            creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
            left.emplace_back(creature->GetPositionX(), creature->GetPositionY());
    BotPullApproach::Point const from = { tank->GetPositionX(), tank->GetPositionY() };
    BotPullApproach::Point const stand = { run.Chain.StandPos.GetPositionX(), run.Chain.StandPos.GetPositionY() };
    return BotPullApproach::DrawSec(from, left, stand, BotPaceOrders::SteadySpeed(tank));
}

/// The party goes with the puller while it draws (`FollowPos`). And a `Party` stand's shared wait point: it walks up the tank's trail to its point nearest the stand
/// that is clear, `MEMBERS_WAIT_YD` or more from the stand, far enough behind the tank and out of reach of the drawn creatures
/// and the stand's own pack. The members take the stand on the tank's walk back to it (`Execute`, `MembersClose`).
void BotPullApproachOrders::PartyApproach(Player* bot, Run& run, uint32 now)
{
    if (run.Chain.ChainTrail.empty())
    {
        run.Chain.ChainTrail.emplace_back(run.Chain.ChainStopX, run.Chain.ChainStopY, run.Chain.ChainStopZ);
        run.Chain.ChainWaitIdx = 0;
        run.Chain.ChainWaitMs = 0;
    }
    if (!bot->HasUnitState(UNIT_STATE_JUMPING) && bot->GetExactDist2d(run.Chain.ChainTrail.back()) >= BOT_DUNGEON_CHAIN_TRAIL_STEP_YD)
        run.Chain.ChainTrail.emplace_back(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    // The puller has come to the party's own place on its way: the members stop there.
    if (run.Chain.PartyPlaceYd > 0.0f)
    {
        constexpr float AtPlaceYd = 5.0f;
        float trailYd = 0.0f;
        for (std::size_t i = 1; i < run.Chain.ChainTrail.size(); ++i)
            trailYd += run.Chain.ChainTrail[i].GetExactDist2d(run.Chain.ChainTrail[i - 1]);
        run.Chain.PartyPlaceLeftYd = std::max(0.0f, run.Chain.PartyPlaceYd - trailYd);
        if (run.Chain.PartyPlaceLeftYd <= 0.0f || bot->GetExactDist(run.Chain.PartyPlace) <= AtPlaceYd)
            run.Chain.PartyPlaceYd = run.Chain.PartyPlaceLeftYd = 0.0f;
    }
    // A stand at the puller has its wait point from `BotPullChainOrders::TrailStep`.
    bool const party = run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party;
    uint32& pickedMs = party ? run.Chain.ChainWaitMs : run.Chain.FollowMs;
    if (pickedMs && getMSTimeDiff(pickedMs, now) < BOT_DUNGEON_CHAIN_WAIT_PICK_MS)
        return;
    pickedMs = now ? now : 1;
    bool const atStand = BotPullChainRules::AtStandSpot(run.Chain.ChainWait.GetExactDist2d(run.Chain.StandPos));

    Group* const group = bot->GetGroup();
    // The stand's own pack (the puller's last legs, `StandOwn`): the members keep out of its reach.
    std::vector<Creature const*> ownLeft;
    for (WalkLeg const& leg : run.Pull.WalkLegs)
    {
        if (!leg.StandOwn)
            continue;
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

    // The creatures the puller draws chase it along its trail: the members' point keeps out of their reach, and out of the way of a
    // pack the puller brings back past it.
    float const drawnKeepYd = BotPullApproach::DrawnKeepYd(WalkBackYd(bot, run));
    std::vector<Creature const*> drawn;
    for (ObjectGuid const& guid : run.Pack)
        if (Creature const* const creature = ObjectAccessor::GetCreature(*bot, guid); creature && creature->IsAlive()
            && BotDungeonMgr::FightsParty(creature, group))
            drawn.push_back(creature);
    // The lasting ground areas round the members: a member sent to a point inside one walks in and out of it.
    std::vector<BotPullApproach::Threat> grounds;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member->IsAlive() && member->GetMap() == bot->GetMap())
            for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(member, BotHazard::SEARCH_RANGE))
                if (StandGround(hazard))
                {
                    float x = 0.0f, y = 0.0f;
                    BotHazard::GetCentre(hazard, x, y);
                    grounds.push_back({ x, y, hazard.Radius + member->GetCombatReach() });
                }
    auto const inGround = [&](Position const& point)
    {
        return BotPullApproach::InGround({ point.GetPositionX(), point.GetPositionY() }, grounds);
    };
    auto const keepsFrom = [&](Position const& point, float drawnYd)
    {
        if (inGround(point))
            return false;
        for (Creature const* const creature : ownLeft)
            if (creature->GetExactDist2d(point) < CHAIN_OWN_KEEP_YD)
                return false;
        for (Creature const* const creature : drawn)
            if (creature->GetExactDist2d(point) < drawnYd)
                return false;
        return BotPullChainOrders::PointClear(bot, run, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ());
    };
    auto const keeps = [&](Position const& point) { return keepsFrom(point, drawnKeepYd); };
    // The party goes with the puller, among the creatures that chase it: one that does not go for the puller keeps it off, and one that is not
    // drawn as far as it would notice a member. \a by: the spawn that does, 1 for ground.
    auto const followClear = [&](Position const& point, uint64& by)
    {
        by = 0;
        if (inGround(point))
            by = 1;
        for (Creature const* const creature : ownLeft)
            if (!by && creature->GetExactDist2d(point) < CHAIN_OWN_KEEP_YD)
                by = creature->GetSpawnId();
        for (Creature const* const creature : drawn)
            if (!by && BotPullChainRules::BarsFollow(creature->GetVictim() == bot, creature->GetExactDist2d(point), BotPullApproach::DRAWN_FOLLOW_YD))
                by = creature->GetSpawnId() ? creature->GetSpawnId() : creature->GetEntry();
        if (by)
            return false;
        if (BotPullChainOrders::PointClear(bot, run, point.GetPositionX(), point.GetPositionY(), point.GetPositionZ(), nullptr,
            BotPullChainRules::FOLLOW_MARGIN_LESS_YD, &by))
            return true;
        by = by ? by : 1;
        return false;
    };
    uint64 heldBy = 0;
    if (!run.Chain.FollowSet || !BotPullChainRules::KeepsFollow(bot->GetExactDist2d(run.Chain.FollowPos), bot->isMoving()) || !followClear(run.Chain.FollowPos, heldBy))
    {
        uint32 const count = uint32(run.Chain.ChainTrail.size());
        uint32 const newest = BotPullChainRules::NewestClear(count, run.Chain.FollowSet ? run.Chain.FollowIdx : 0, BotPullChainRules::FOLLOW_BACK_YD,
            [&](uint32 i) { return bot->GetExactDist2d(run.Chain.ChainTrail[i]); }, [&](uint32 i)
            {
                uint64 by = 0;
                bool const clear = followClear(run.Chain.ChainTrail[i], by);
                heldBy = heldBy ? heldBy : by;
                return clear;
            });
        if (newest < count)
        {
            run.Chain.FollowPos = run.Chain.ChainTrail[newest];
            run.Chain.FollowIdx = newest;
            run.Chain.FollowSet = true;
        }
        // One row when something begins to keep the party far behind, one when nothing does any more.
        float const backYd = run.Chain.FollowSet ? bot->GetExactDist2d(run.Chain.FollowPos) : 0.0f;
        uint64 const held = backYd > BotPullChainRules::FOLLOW_KEEP_YD + BotPullChainRules::MEMBER_YD ? heldBy : 0;
        if (held != run.Chain.FollowHeldBy)
        {
            run.Chain.FollowHeldBy = held;
            RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", held ? "follow_held" : "follow_free").UInt("chain", run.Chain.ChainId)
                .UInt("by", uint32(held)).Real("back_yd", backYd).UInt("idx", run.Chain.FollowIdx).UInt("trail", count).Bool("regroup", run.Pull.WalkRegroup).Emit();
        }
    }
    // The shared wait point is of the draw.
    if (!party || run.Pull.WalkRegroup || atStand)
        return;
    // A wait point an area fell on is left for the trail's next clear one, wherever it stands.
    float best = inGround(run.Chain.ChainWait) ? std::numeric_limits<float>::max()
        : run.Chain.ChainWait.GetExactDist2d(run.Chain.StandPos) - BOT_DUNGEON_CHAIN_TRAIL_STEP_YD;
    int32 chosen = -1;
    for (size_t i = run.Chain.ChainWaitIdx + 1; i < run.Chain.ChainTrail.size(); ++i)
    {
        Position const& point = run.Chain.ChainTrail[i];
        float const standYd = point.GetExactDist2d(run.Chain.StandPos);
        if (standYd >= best || standYd < BotPullApproach::MEMBERS_WAIT_YD
            || bot->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_TRAIL_BACK_YD || !keeps(point))
            continue;
        best = standYd;
        chosen = int32(i);
    }
    // Round to the stand: the newest point behind the puller.
    if (chosen < 0)
    {
        float const pullerStandYd = bot->GetExactDist2d(run.Chain.StandPos);
        float nearest = run.Chain.ChainWait.GetExactDist2d(run.Chain.StandPos);
        for (size_t i = 0; i <= run.Chain.ChainWaitIdx && i < run.Chain.ChainTrail.size(); ++i)
            nearest = std::min(nearest, run.Chain.ChainTrail[i].GetExactDist2d(run.Chain.StandPos));
        for (size_t i = run.Chain.ChainTrail.size(); chosen < 0 && i-- > run.Chain.ChainWaitIdx + 1;)
        {
            Position const& point = run.Chain.ChainTrail[i];
            float const standYd = point.GetExactDist2d(run.Chain.StandPos);
            if (!BotPullApproach::WaitFollows(standYd, nearest, pullerStandYd) || bot->GetExactDist2d(point) < BOT_DUNGEON_CHAIN_TRAIL_BACK_YD
                || !keeps(point))
                continue;
            best = standYd;
            chosen = int32(i);
        }
    }
    if (chosen < 0)
        return;
    run.Chain.ChainWait = run.Chain.ChainTrail[chosen];
    run.Chain.ChainWaitIdx = uint32(chosen);
    RunRow("pull", "chain", bot, run.Group, run.InstanceId).Str("result", "party_approach").UInt("chain", run.Chain.ChainId)
        .Real("x", run.Chain.ChainWait.GetPositionX()).Real("y", run.Chain.ChainWait.GetPositionY()).Real("stand_yd", best)
        .Real("tank_yd", bot->GetExactDist2d(run.Chain.ChainWait)).UInt("trail_idx", uint32(chosen))
        .UInt("own_left", uint32(ownLeft.size())).UInt("drawn", uint32(drawn.size())).Real("drawn_keep_yd", drawnKeepYd)
        .Real("seconds", run.Chain.ChainStartMs ? getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0 : 0.0).Emit();
}

bool BotPullApproachOrders::OffPack(Player* bot, float yd)
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup() || bot->GetGroup()->isRaidGroup() || !bot->GetMap()->IsDungeon())
        return false;
    Unit const* const victim = bot->GetVictim();
    if (Creature const* const boss = victim ? victim->ToCreature() : nullptr; boss && BotDungeonDetail::IsEncounterBoss(boss))
        return false;
    Player* tank = nullptr;
    for (GroupReference const& itr : bot->GetGroup()->GetMembers())
        if (Player* const member = itr.GetSource(); member && member->IsInMap(bot) && member->IsAlive() && sBotLfgMgr->IsPartyTank(member))
        {
            tank = member;
            break;
        }
    if (!tank || tank == bot || sBotRotationMgr->IsPartyHealer(bot))
        return false;
    bool const melee = BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee;
    uint32 atTank = 0, atBot = 0, atVictim = 0;
    for (auto const& [guid, reference] : tank->GetCombatManager().GetPvECombatRefs())
    {
        Creature const* const creature = reference->GetOther(tank)->ToCreature();
        if (!creature || !creature->IsAlive() || creature->IsControlledByPlayer() || !bot->IsValidAttackTarget(creature))
            continue;
        if (tank->GetExactDist2d(creature) <= yd)
            ++atTank;
        if (melee && bot->GetExactDist2d(creature) <= yd)
            ++atBot;
        if (victim && victim->GetExactDist2d(creature) <= yd)
            ++atVictim;
    }
    return BotStandOpener::OffPack(atTank, std::max(atBot, atVictim));
}

float BotPullApproachOrders::TauntReach(Player* tank) { return TauntReachYd(tank, std::numeric_limits<float>::max()); }

bool BotPullApproachOrders::PackStacked(Player* bot, float yd, float pct)
{
    if (!bot || !bot->IsInWorld() || !bot->GetGroup())
        return true;
    if (OffPack(bot, yd))
        return false;

    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry)
        return true;

    BotDungeonMgr::Run const& r = *entry;
    if (r.MapId != bot->GetMapId())
        return true;
    bool const gathering = r.Pull.WalkGather && r.Chain.ChainGathering;
    // A carry gather ends as its boss is pulled; its pack closes on the puller after that.
    bool const carried = !gathering && r.Carry.PulledMs && getMSTimeDiff(r.Carry.PulledMs, getMSTime()) < BotStandOpener::CARRY_CLOSE_MS;
    if (!gathering && !carried)
        return true;
    if (gathering && !r.Pull.WalkCollapseMs)
        return false;
    Player* const tank = r.Tank.IsEmpty() ? nullptr : ObjectAccessor::GetPlayer(*bot, r.Tank);
    if (!tank || !tank->IsAlive() || tank->GetMap() != bot->GetMap())
        return true;
    Group const* const group = bot->GetGroup();
    Unit const* const victim = bot->GetVictim();
    if (!BotStandOpener::CleaveReaches(bot != tank && BotAI::ResolveCombatPosture(bot) == BotAI::CombatPosture::Melee,
        bot->GetExactDist2d(tank), victim && bot->IsWithinMeleeRange(victim), yd))
        return false;
    uint32 fighting = 0, nearTank = 0, nearVictim = 0;
    auto const count = [&](ObjectGuid const& guid)
    {
        Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
        if (!creature || !creature->IsAlive() || !BotDungeonMgr::FightsParty(creature, group))
            return;
        ++fighting;
        if (tank->GetExactDist2d(creature) <= yd)
            ++nearTank;
        if (victim && victim->GetExactDist2d(creature) <= yd)
            ++nearVictim;
    };
    if (carried)
    {
        count(r.Carry.Boss);
        for (ObjectGuid const& guid : r.Carry.Carried)
            count(guid);
    }
    else
        for (ObjectGuid const& guid : r.Pack)
            count(guid);
    return BotStandOpener::Stacked(fighting, nearTank, nearVictim, pct);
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
    float const speed = std::max(1.0f, BotPaceOrders::FootSpeed(bot));
    return uint32(bot->GetExactDist2d(r.Chain.StandPos) / speed * 1000.0f);
}

int32 BotPullApproachOrders::StandInMs(Player* bot)
{
    if (sBotDungeonMgr->PullGatherPhase(bot) != 1)
        return -1;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    return entry && entry->Pull.WalkRegroup && entry->Chain.StandKind == BotDungeonMgr::ChainStandKind::Party ? int32(StandWalkMs(bot)) : -1;
}

float BotPullApproachOrders::PackStandSec(Player* tank, Run const& run, float* waitSec /*= nullptr*/)
{
    float const wait = run.Pull.Jail.Wait == BotPullJail::Wait::Cover ? float(BotShelterOrders::CalmInMs(tank)) / 1000.0f : 0.0f;
    if (waitSec)
        *waitSec = wait;
    return wait + std::max(0.0f, PullerDrawSec(tank, run)) * (run.Pull.WalkRegroup ? 1.0f : BotPullApproach::DRAW_TAKES);
}

int32 BotPullApproachOrders::GatherInMs(Player* bot)
{
    if (!sBotDungeonMgr->PullGatherPhase(bot))
        return -1;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    Player* const tank = entry && !entry->Pull.WalkCollapseMs ? ObjectAccessor::GetPlayer(*bot, entry->Tank) : nullptr;
    return tank ? int32(PackStandSec(tank, *entry) * 1000.0f) : -1;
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
    /// Compaction: while a creature coming to the tank stands farther than `BotPullChainRules::COMPACT_NEAR_YD` and out of its own reach, or the coming creatures'
    /// spread round their centroid is above `STAND_COMPACT_SPREAD_YD`, the tank takes a `STAND_STEP_YD` side or back step at
    /// `STAND_STEP_SPEED` every `STAND_STEP_GAP_MS` (the reference Brewmaster: 2.1 yd/s at its stand, 51% of its moving samples
    /// strafing and 44% backing, about 7 yd net in 7 s), within `STAND_DRIFT_YD` of where the stand began, over the stand's first
    /// `STAND_COMPACT_MS`.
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
    /// caster. A walk ends after `STAND_ANCHOR_MAX_MS`. The spot beside an immobile creature is the cheapest safe one at
    /// `STAND_STACK_REACHES_YD` from it, picked again when a ground area covers it; a step that cannot go straight turns up to 67.5
    /// degrees, and with no safe step the tank crosses the ground area on the way while its health is above
    /// `STAND_CROSS_HEALTH_PCT`. A creature not reached is walked to again after `STAND_ANCHOR_RETRY_MS`, as long as it lives.
    constexpr float STAND_ANCHOR_YD = 30.0f;
    constexpr float STAND_ANCHOR_REACH_YD = 2.5f;
    constexpr float STAND_ANCHOR_DRIFT_YD = 4.0f;
    constexpr float STAND_CASTER_MIN_YD = 8.0f;
    constexpr float STAND_CASTER_MAX_YD = 25.0f;
    constexpr float STAND_CASTER_REACH_YD = 5.0f;
    constexpr uint32 STAND_CASTER_STILL_MS = 2000;
    /// A caster with an escort (`BotCasterEscort`) walks in after its next interrupt: the tank goes to it only when it has stood this long.
    constexpr uint32 STAND_CASTER_ESCORTED_MS = 8000;
    /// Two immobile creatures at most twice this apart are held between them, both in the cleave.
    constexpr float STAND_BETWEEN_YD = 7.0f;
    constexpr float STAND_STACK_STEP_YD = 4.0f;
    constexpr float STAND_STACK_SPEED = 5.0f;
    constexpr uint32 STAND_ANCHOR_MAX_MS = 12000;
    constexpr uint32 STAND_ANCHOR_RETRY_MS = 1000;
    constexpr float STAND_STACK_REACHES_YD[] = { STAND_ANCHOR_REACH_YD, 4.0f, 5.5f, 7.0f, 8.5f };
    /// How much farther from a healer that does not see the tank now a step to an immobile creature takes it: the healer runs that in two seconds.
    constexpr float STAND_HEALER_LAG_YD = 14.0f;
    /// The steps out of the ground areas on the way to the stack point: the first that ends out of all of them.
    constexpr float STAND_CROSS_STEPS_YD[] = { 3.0f, 4.5f, 6.0f, 7.5f, 9.0f };
    constexpr float STAND_CROSS_HEALTH_PCT = 60.0f;
    /// A lane tick within this is current.
    constexpr uint32 STAND_LANE_LIVE_MS = 1000;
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
    /// The patrols' walks are read this often, a search that found no clear place is asked again after this, and the tank is at the place it
    /// takes the fight to within this.
    constexpr uint32 PATROL_READ_MS = 1000;
    constexpr uint32 PATROL_NONE_MS = 5000;
    constexpr float PATROL_THERE_YD = 1.5f;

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

    /// Whether \a creature never walks to the party: a totem, a kill-first creature (the guide's summons that cast where
    /// they stand) that is not moving, or \a ender, fought in the area round it. A creature a member's root holds is held, not immobile: it
    /// walks again when it ends.
    bool StandImmobile(Player const* tank, Creature const* creature, ObjectGuid ender)
    {
        return creature->IsTotem() || creature->GetGUID() == ender || (BotInstanceController::IsKillFirst(tank->GetMapId(), creature->GetEntry()) && !creature->isMoving());
    }

    /// The living creatures fighting the party round the tank at its stand: the run's pack and the creatures holding the tank
    /// on their threat list (a summon such as Starvation Effigy is no pack creature), each with its kind: coming to the tank,
    /// standing off (still for `STAND_CASTER_STILL_MS` beyond `STAND_PACK_NEAR_YD`), immobile, or held (stunned, feared).
    std::vector<StandUnit> StandUnits(Player* tank, Run const& run, BotTankOrders::StandStepState& state, uint32 now)
    {
        Group const* const group = tank->GetGroup();
        ObjectGuid const ender = BotShelterOrders::EnderOf(tank->GetMap());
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
            if (StandImmobile(tank, creature, ender))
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

    /// A trash fight outside a gather stand's window that the lane runs in: an immobile kill-first creature within
    /// `STAND_ANCHOR_YD` of the tank, at least one other creature on the tank, no boss, no pull walk, and no creature on another
    /// member beyond `STAND_HOLD_YD` (the tank fetches it first).
    bool AnchorFight(Player* tank, Run const& run, std::vector<StandUnit> const& units)
    {
        if (!tank->IsInCombat() || run.Pull.Walk != WalkPlanState::None || run.Chain.ChainGathering || run.Wipe || run.Ending
            || BotEncounter::ActivePolicy(tank))
            return false;
        bool anchor = false, held = false;
        for (StandUnit const& u : units)
        {
            if (IsEncounterBoss(u.C))
                return false;
            Unit const* const victim = u.C->GetVictim();
            if (u.Kind == StandUnitKind::Immobile)
                anchor = anchor || (!u.C->IsTotem() && u.Yd <= STAND_ANCHOR_YD);
            else if (victim == tank)
                held = true;
            else if (victim && victim->IsPlayer() && u.Yd > STAND_HOLD_YD)
                return false;
        }
        return anchor && held;
    }

    /// Whether the run is in a gather stand's lane window.
    bool StandWindow(Run const& run, uint32 now)
    {
        return run.Chain.StandAtMs && (run.Chain.ChainGathering || run.Chain.ChainFighting)
            && getMSTimeDiff(run.Chain.StandAtMs, now) <= STAND_LANE_MS;
    }

    /// Whether a stack point may be picked on \a guid now (`StandStepState::AnchorRetryMs`).
    bool AnchorOpen(BotTankOrders::StandStepState const& state, ObjectGuid guid, uint32 now)
    {
        auto const it = state.AnchorRetryMs.find(guid);
        return it == state.AnchorRetryMs.end() || (it->second && int32(now - it->second) >= 0);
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
        uint32 Ground = 0, Hazard = 0, Healer = 0, Unengaged = 0, Drift = 0, Floor = 0;
    };

    template <typename Clear>
    bool StandSpotSafe(Player* tank, Clear const& clear, Player const* healer, std::vector<BotHazard::Hazard> const& hazards,
        float x, float y, float& z, StandRefusals* why = nullptr, Creature const* beside = nullptr, float healerLagYd = 0.5f)
    {
        StandRefusals none;
        StandRefusals& out = why ? *why : none;
        // A spot beside a creature the tank walks to in steps is on that creature's floor and in its sight; a step is on the tank's.
        WorldObject const* const from = beside ? static_cast<WorldObject const*>(beside) : tank;
        z = from->GetPositionZ();
        tank->UpdateAllowedPositionZ(x, y, z);
        if (std::fabs(z - from->GetPositionZ()) > 2.5f || !from->IsWithinLOS(x, y, z + 1.0f))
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
        // The healer's reach: within `STAND_HEALER_YD`, or no farther than the tank stands now and \a healerLagYd; in its sight, unless a
        // step with such a lag starts out of it already.
        if (healer && ((healer->GetExactDist2d(x, y) > STAND_HEALER_YD && healer->GetExactDist2d(x, y) > healer->GetExactDist2d(tank) + healerLagYd)
            || (!(healerLagYd > 0.5f && !healer->IsWithinLOSInMap(tank)) && !healer->GetMap()->isInLineOfSight(healer->GetPhaseShift(), healer->GetPositionX(), healer->GetPositionY(),
                healer->GetPositionZ() + 1.5f, x, y, z + 1.5f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))))
        {
            ++out.Healer;
            return false;
        }
        if (!clear(x, y, z))
        {
            ++out.Unengaged;
            return false;
        }
        if (BotFloor::StepRefused(tank, x, y, z))
        {
            ++out.Floor;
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

    /// Whether the fight of \a tank is one that keeps clear of patrols (`BotPatrolRules::MovesFight`).
    bool PatrolLane(Player* tank, Run const& run)
    {
        if (!run.PullRoute.KeyLevel || !tank->IsInCombat() || run.Wipe || run.Ending)
            return false;
        BotPatrolRules::FightView fight;
        fight.Keystone = true;
        fight.Boss = BotEncounter::ActivePolicy(tank) != nullptr;
        fight.Draws = run.Pull.Walk != WalkPlanState::None && !run.Pull.WalkCollapseMs;
        for (auto const& [guid, combat] : tank->GetCombatManager().GetPvECombatRefs())
            if (Creature const* const creature = combat->GetOther(tank)->ToCreature(); creature && creature->IsAlive() && BotDungeonMgr::AnswersFight(creature))
                fight.Fought = true;
        fight.Opens = BotPullerOrders::Opens(tank, run);
        return BotPatrolRules::MovesFight(fight);
    }

    /// Whether a creature the party kills first where it stands fights within the stand's reach of \a tank.
    bool KillsOnTheSpot(Player* tank, Run const& run)
    {
        auto const stands = [&](Creature const* creature)
        {
            return creature && creature->IsAlive() && !creature->isMoving() && BotInstanceController::IsKillFirst(tank->GetMapId(), creature->GetEntry())
                && tank->GetExactDist2d(creature) <= STAND_ANCHOR_YD;
        };
        return std::ranges::any_of(run.Pack, [&](ObjectGuid const& guid)
            { Creature* const creature = ObjectAccessor::GetCreature(*tank, guid); return stands(creature) && BotDungeonMgr::FightsParty(creature, tank->GetGroup()); })
            || std::ranges::any_of(tank->GetThreatManager().GetThreatenedByMeList(), [&](auto const& entry) { return stands(entry.second->GetOwner()); });
    }

    /// Whether the patrols leave the stand lane's step to (\a x, \a y, \a z) open (`BotPatrolRules::StepKeepsClear`).
    bool PatrolKeeps(Player* tank, BotTankOrders::StandStepState const& state, uint32 now, float x, float y, float z, bool leaves)
    {
        if (!state.PatrolMs || getMSTimeDiff(state.PatrolMs, now) > 2 * PATROL_READ_MS)
            return true;
        return BotPatrolRules::StepKeepsClear(state.PatrolSec, BotPatrolOrders::ReachedAt(tank, state.PatrolWatch, x, y, z, nullptr, true), leaves);
    }
}

namespace
{
    /// The tank pulls a creature that stands off (a caster in its spot) to its stand, instead of a walk to it: the one whose cast costs most
    /// (`BotPullApproach::PulledBefore`). The pull is kept while the caster of a grave cast stands beyond its range: the tank walks to that one.
    void PullStandOff(Player* tank, Run const& run, std::vector<StandUnit> const& units, BotTankOrders::StandStepState& state, uint32 now)
    {
        if (tank->IsNonMeleeSpellCast(false) || (state.PullFailedMs && getMSTimeDiff(state.PullFailedMs, now) < STAND_STEP_GAP_MS))
            return;
        // The boss of a carry gather is pulled next: its pack is pulled in beside him (`BotCarryOrders`).
        if (Creature const* const boss = run.Pull.WalkCarryBoss.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, run.Pull.WalkCarryBoss))
        {
            uint32 const inMs = InstanceBotInfo::Of(boss->GetInstanceScript()).GetBossAttackableInMs(boss);
            if (BotCarryRules::KeepsPull(boss->IsAlive() && !boss->IsInCombat(), BossPullable(boss), inMs))
                return;
        }
        StandUnit const* pick = nullptr;
        BotPullApproach::FarCaster picked;
        uint32 spell = 0;
        bool graveBeyond = false;
        for (StandUnit const& u : units)
        {
            if (u.Kind != StandUnitKind::StandOff || u.Yd < STAND_CASTER_MIN_YD || IsEncounterBoss(u.C))
                continue;
            BotPullApproach::FarCaster const caster{ sBotRotationMgr->CasterCost(tank, u.C->GetGUID()), u.Yd };
            if (uint32 const ready = BotTankTools::ReadyPull(tank, u.C); !ready)
                graveBeyond = graveBeyond || (BotPullApproach::GraveCaster(caster.Cost) && u.Yd <= BotPullApproach::FAR_CASTER_YD);
            else if (!pick || BotPullApproach::PulledBefore(caster, picked))
            {
                pick = &u;
                picked = caster;
                spell = ready;
            }
        }
        if (!pick || (graveBeyond && !BotPullApproach::GraveCaster(picked.Cost)))
            return;
        BotAI::FaceForAction(tank, pick->C);
        SpellCastResult const result = tank->CastSpell(pick->C, spell, CastSpellExtraArgs());
        state.PullFailedMs = result == SPELL_CAST_OK ? 0 : (now ? now : 1);
        RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "pull_in" : "pull_in_failed")
            .UInt("chain", run.Chain.ChainId).UInt("entry", pick->C->GetEntry()).Real("creature_yd", pick->Yd).Real("cost", picked.Cost).UInt("spell", spell)
            .UInt("cast_result", uint32(result)).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
    }

    /// The puller of a drawn pack pulls the caster that stands behind it for its cast (`BotPullApproach::PullsTrailing`), the one whose cast costs
    /// most first; the walk goes on.
    void PullTrailing(Player* tank, Run& run, uint32 now)
    {
        if (!run.PullRoute.KeyLevel || !tank->IsInCombat() || tank->IsNonMeleeSpellCast(false)
            || (run.Pull.TrailPullMs && getMSTimeDiff(run.Pull.TrailPullMs, now) < STAND_STEP_GAP_MS))
            return;
        Creature* pick = nullptr;
        BotPullApproach::FarCaster picked;
        uint32 spell = 0;
        for (ObjectGuid const& guid : run.Pack)
        {
            Creature* const creature = ObjectAccessor::GetCreature(*tank, guid);
            if (!creature || !creature->IsAlive() || IsEncounterBoss(creature) || !BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
                continue;
            float const yd = tank->GetExactDist2d(creature);
            BotPullApproach::FarCaster const caster{ sBotRotationMgr->CasterCost(tank, guid), yd };
            if ((pick && !BotPullApproach::PulledBefore(caster, picked)) || !BotPullApproach::PullsTrailing(creature->IsNonMeleeSpellCast(false), yd))
                continue;
            if (uint32 const ready = BotTankTools::ReadyPull(tank, creature))
            {
                pick = creature;
                picked = caster;
                spell = ready;
            }
        }
        if (!pick)
            return;
        run.Pull.TrailPullMs = now ? now : 1;
        BotAI::FaceForAction(tank, pick);
        SpellCastResult const result = tank->CastSpell(pick, spell, CastSpellExtraArgs());
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", result == SPELL_CAST_OK ? "pull_trailing" : "pull_trailing_failed")
            .UInt("chain", run.Chain.ChainId).UInt("entry", pick->GetEntry()).Real("creature_yd", picked.Yd).UInt("spell", spell)
            .UInt("cast_result", uint32(result)).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
    }
}

bool BotPullApproachOrders::ReliefRun(BotInstanceController& controller, Player* tank, Run& run, BotTankOrders::StandStepState& state, uint32 now)
{
    auto const it = controller.TankState().Relief.find(tank->GetGUID());
    if (it == controller.TankState().Relief.end())
        return false;
    BotTankOrders::ReliefState& relief = it->second;
    auto const row = [&](char const* result, auto const& more)
    {
        BotEvent event = RunRow("pull", "stand", tank, run.Group, run.InstanceId);
        event.Str("result", result).UInt("chain", run.Chain.ChainId).Real("x", relief.Spot.GetPositionX()).Real("y", relief.Spot.GetPositionY())
            .Real("spot_yd", tank->GetExactDist2d(relief.Spot)).Real("ahead_pct", relief.AheadPct).Real("tank_hp_pct", tank->GetHealthPct());
        more(event);
        event.Emit();
    };
    // The next gather's walk and its waits have the tank's feet.
    if (BotTankRelief::Draws(run.Pull.WalkGather, run.Chain.ChainGathering, run.Pull.WalkCollapseMs != 0))
    {
        if (relief.Running)
            row("relief_cut", [&](BotEvent& event) { event.UInt("ms", getMSTimeDiff(relief.RunMs, now)).Str("why", "draws"); });
        relief.Running = false;
        relief.AskedMs = 0;
        return false;
    }
    if (relief.Running)
    {
        uint32 const ranMs = getMSTimeDiff(relief.RunMs, now);
        bool const there = tank->GetExactDist2d(relief.Spot) <= BotTankRelief::RUN_THERE_YD;
        bool const moves = tank->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
            && (tank->isMoving() || ranMs < STAND_STEP_START_MS);
        if (!there && moves && ranMs < BotTankRelief::RUN_MAX_MS)
        {
            // The members that wait for the fight go where it goes.
            run.Chain.PatrolSpot = relief.Spot;
            run.Chain.PatrolSpotMs = now ? now : 1;
            state.LaneMs = now ? now : 1;
            state.Gate = "relief";
            return true;
        }
        // Something else took its feet: the run goes on once they are free.
        if (!there && ranMs < BotTankRelief::RUN_MAX_MS && relief.Relaunches < BotTankRelief::RUN_RELAUNCHES && !tank->IsMovementPreventedByCasting()
            && BotAI::MayMoveBot(tank, MoveOwner::Stand, "relief_run")
            && StandLaunchStep(tank, relief.Spot.GetPositionX(), relief.Spot.GetPositionY(), relief.Spot.GetPositionZ(), tank->GetAbsoluteAngle(relief.Spot),
                std::max(tank->GetSpeed(MOVE_RUN), BotPaceOrders::FootSpeed(tank))))
        {
            ++relief.Relaunches;
            state.LaneMs = now ? now : 1;
            state.Gate = "relief";
            return true;
        }
        relief.Running = false;
        // The stand is here now: the lane's other steps stay near it.
        state.Origin = tank->GetPosition();
        state.OriginSet = true;
        state.Stepping = false;
        row(there ? "relief_there" : "relief_cut", [&](BotEvent& event) { event.UInt("ms", ranMs); });
        return false;
    }
    if (!relief.AskedMs || getMSTimeDiff(relief.AskedMs, now) > 500 || tank->IsMovementPreventedByCasting()
        || (relief.NoneMs && getMSTimeDiff(relief.NoneMs, now) < 3000))
        return false;

    float px = 0.0f, py = 0.0f, spread = 0.0f;
    std::vector<StandUnit> const units = StandUnits(tank, run, state, now);
    if (!StandCentroid(units, [](StandUnit const& u) { return u.Yd <= STAND_HOLD_YD; }, px, py, spread))
        return false;
    Player* const healer = StandHealer(tank);
    std::vector<BotTankRelief::Point> ranged;
    for (GroupReference const& reference : tank->GetGroup()->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != tank && member->IsAlive() && member->GetMap() == tank->GetMap()
            && member->GetExactDist2d(px, py) > STAND_PACK_NEAR_YD)
            ranged.push_back({ member->GetPositionX(), member->GetPositionY() });
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
    auto const clear = [&](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f;
        return sBotDungeonMgr->ClearOfUnengaged(tank, run, x, y, z, nearest, margin) && PatrolKeeps(tank, state, now, x, y, z, true);
    };
    BotTankRelief::Point const from{ tank->GetPositionX(), tank->GetPositionY() };
    StandRefusals refused;
    uint32 through = 0, woken = 0, ways = 0;
    for (BotTankRelief::Point const& end : BotTankRelief::RunEnds(from, { px, py }, healer ? BotTankRelief::Point{ healer->GetPositionX(), healer->GetPositionY() } : from))
    {
        if (BotTankRelief::ThroughMembers(from, end, ranged))
        {
            ++through;
            continue;
        }
        float z = 0.0f;
        if (!StandSpotSafe(tank, clear, healer, hazards, end.first, end.second, z, &refused, nullptr, STAND_HEALER_LAG_YD))
            continue;
        // Nothing that waits wakes on the way or from the fight at its end.
        Position spot;
        uint32 tested = 0;
        Creature* blocker = nullptr;
        float blockerMargin = 0.0f;
        if (!ClearStandSpot(tank, run, { Position(end.first, end.second, z) }, spot, tested, blocker, blockerMargin, 0.0f, nullptr, 0.5f, nullptr, true))
        {
            ++woken;
            continue;
        }
        Movement::PointsArray way;
        float wayYd = 0.0f;
        if (BotSteer::WalkedPath(tank, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), way))
            for (std::size_t i = 1; i < way.size(); ++i)
                wayYd += (way[i] - way[i - 1]).length();
        if (way.empty() || wayYd > 1.25f * tank->GetExactDist2d(spot))
        {
            ++ways;
            continue;
        }
        float const speed = std::max(tank->GetSpeed(MOVE_RUN), BotPaceOrders::FootSpeed(tank));
        if (!StandLaunchStep(tank, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), tank->GetAbsoluteAngle(spot), speed))
            return false;
        relief.Spot = spot;
        relief.Running = true;
        relief.RunMs = now ? now : 1;
        relief.Relaunches = 0;
        relief.AskedMs = 0;
        state.PatrolMoves = false;
        state.Stepping = false;
        state.LaneMs = now ? now : 1;
        state.Gate = "relief";
        ++state.Steps;
        row("relief_run", [&](BotEvent& event) { event.Real("speed", speed).UInt("through", through).UInt("woken", woken); });
        return true;
    }
    relief.NoneMs = now ? now : 1;
    row("relief_none", [&](BotEvent& event)
    {
        event.UInt("through", through).UInt("woken", woken).UInt("ways", ways).UInt("ground", refused.Ground).UInt("hazard", refused.Hazard)
            .UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged).UInt("floor", refused.Floor);
    });
    return false;
}

bool BotPullApproachOrders::PatrolStep(BotInstanceController& controller, Player* tank, Run& run, BotTankOrders::StandStepState& state, uint32 now)
{
    if (!state.PatrolMs || getMSTimeDiff(state.PatrolMs, now) >= PATROL_READ_MS)
    {
        state.PatrolMs = now ? now : 1;
        Group const* const group = tank->GetGroup();
        double const leftSec = BotGatherCapacity::KillLeftSec(controller, run.Group, now);
        state.PatrolWatch = BotPatrolOrders::WatchOf(tank, tank->GetPosition(), [&](Creature const* creature)
            {
                return std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end() || BotDungeonMgr::FightsParty(creature, group)
                    || std::find(run.Chain.ChainOrder.begin(), run.Chain.ChainOrder.end(), creature->GetGUID()) != run.Chain.ChainOrder.end();
            }, 0.0f, leftSec);
        float const untilSec = state.PatrolWatch.ToSec;
        state.PatrolWatch.ToSec = BotPatrolRules::LookEnd(state.PatrolWatch.FromSec, untilSec, KillsOnTheSpot(tank, run));
        Creature* patrol = nullptr;
        state.PatrolSec = BotPatrolOrders::ReachedAt(tank, state.PatrolWatch, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(), &patrol, true);
        // One comes within the stay: the tank goes to a place that is clear for the rest of the fight.
        if (state.PatrolSec >= 0.0f)
            state.PatrolWatch.ToSec = untilSec;
        bool const holds = state.PatrolMoves && BotPatrolOrders::ReachedAt(tank, state.PatrolWatch, state.PatrolSpot.GetPositionX(),
            state.PatrolSpot.GetPositionY(), state.PatrolSpot.GetPositionZ(), nullptr, true) < 0.0f;
        if (state.PatrolSec < 0.0f)
            state.PatrolMoves = false;
        else if (!holds && (!state.PatrolNoneMs || getMSTimeDiff(state.PatrolNoneMs, now) >= PATROL_NONE_MS))
        {
            Position spot;
            Creature* blocker = nullptr;
            float blockerMargin = 0.0f;
            uint32 tested = 0;
            // The place the gather was planned at comes first, a nearer one after it: that one was found clear for the whole fight.
            bool const planned = (run.Chain.ChainGathering || run.Chain.ChainFighting) && run.Chain.FightChain && run.Chain.FightChain == run.Chain.ChainId
                && tank->GetExactDist2d(run.Chain.FightPos) <= STAND_MOVE_MAX_YD
                && ClearStandSpot(tank, run, { run.Chain.FightPos }, spot, tested, blocker, blockerMargin, 0.0f, &state.PatrolWatch, STAND_MOVE_STEP_YD, nullptr, true);
            state.PatrolMoves = planned || ClearStandSpot(tank, run, { tank->GetPosition() }, spot, tested, blocker, blockerMargin, STAND_MOVE_STEP_YD,
                &state.PatrolWatch, STAND_PATROL_MAX_YD, nullptr, true);
            std::optional<BotHoldOrders::Choice> hold;
            uint32 const needMs = uint32((state.PatrolWatch.ToSec - state.PatrolSec) * 1000.0f);
            uint32 const boundMs = std::max<uint32>(PATROL_NONE_MS, uint32(state.PatrolSec * 1000.0f));
            bool held = false;
            if (!state.PatrolMoves && patrol)
            {
                held = BotHoldOrders::StandOf(controller, run, patrol, 0) != BotHoldRules::Stand::Over;
                if (!held)
                    hold = BotHoldOrders::Choose(controller, run, patrol, needMs, boundMs, {}, now);
            }
            BotPatrolRules::FightAnswer const answer = BotPatrolRules::AnswerOf(state.PatrolSec, state.PatrolMoves, held || hold);
            if (state.PatrolMoves)
                state.PatrolSpot = spot;
            else
                state.PatrolNoneMs = now ? now : 1;
            if (hold)
                BotHoldOrders::Issue(controller, run, *hold, patrol, needMs, boundMs, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(), "patrol", now);
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", answer == BotPatrolRules::FightAnswer::Moves ? "patrol_moves"
                : answer == BotPatrolRules::FightAnswer::Holds ? "patrol_held" : "patrol_taken").UInt("chain", run.Chain.ChainId)
                .UInt("entry", patrol ? patrol->GetEntry() : 0).UInt("spawn_id", patrol ? uint32(patrol->GetSpawnId()) : 0)
                .Real("patrol_yd", patrol ? tank->GetExactDist2d(patrol) : -1.0f).Real("patrol_sec", state.PatrolSec).Real("until_sec", state.PatrolWatch.ToSec)
                .Bool("planned", planned).Real("from_x", tank->GetPositionX()).Real("from_y", tank->GetPositionY())
                .Real("x", state.PatrolMoves ? spot.GetPositionX() : 0.0f).Real("y", state.PatrolMoves ? spot.GetPositionY() : 0.0f)
                .Real("spot_yd", state.PatrolMoves ? tank->GetExactDist2d(spot) : -1.0f).UInt("tested", tested)
                .UInt("spell", hold ? hold->Spell : 0).Real("tank_hp_pct", tank->GetHealthPct()).Emit();
        }
        else if (!holds)
            state.PatrolMoves = false;
    }
    if (!state.PatrolMoves)
        return false;
    run.Chain.PatrolSpot = state.PatrolSpot;
    run.Chain.PatrolSpotMs = now ? now : 1;
    if (tank->GetExactDist2d(state.PatrolSpot) <= PATROL_THERE_YD)
    {
        state.PatrolMoves = false;
        state.Origin = tank->GetPosition();
        state.OriginSet = true;
        return false;
    }
    state.LaneMs = now ? now : 1;
    // A step in flight runs to its end, the lane's other steps too.
    if (state.Stepping && tank->isMoving() && getMSTimeDiff(state.StepMs, now) < STAND_STEP_MAX_MS
        && tank->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && tank->GetExactDist2d(state.StepSpot) > 0.75f)
    {
        state.Gate = "stepping";
        return true;
    }
    if (tank->IsMovementPreventedByCasting())
    {
        state.Gate = "patrol_busy";
        return true;
    }
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE);
    std::vector<BotHazard::Hazard> const none;
    auto const clear = [&](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f, hereMargin = 0.0f;
        if (sBotDungeonMgr->ClearOfUnengaged(tank, run, x, y, z, nearest, margin))
            return true;
        sBotDungeonMgr->ClearOfUnengaged(tank, run, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ(), nearest, hereMargin);
        return margin >= hereMargin;
    };
    float const facing = tank->GetVictim() ? tank->GetAbsoluteAngle(tank->GetVictim()) : tank->GetOrientation();
    std::vector<BotPullApproach::Point> const steps = BotPullApproach::StackSteps({ tank->GetPositionX(), tank->GetPositionY() },
        { state.PatrolSpot.GetPositionX(), state.PatrolSpot.GetPositionY() }, STAND_STACK_STEP_YD);
    // Out of every hazard first; none: across the ground on the way while the tank is healthy.
    for (std::vector<BotHazard::Hazard> const* const minded : { &hazards, &none })
    {
        if (minded == &none && tank->GetHealthPct() < STAND_CROSS_HEALTH_PCT)
            break;
        for (BotPullApproach::Point const& end : steps)
        {
            float z = 0.0f;
            if (!StandSpotSafe(tank, clear, nullptr, *minded, end.first, end.second, z))
                continue;
            if (!StandLaunchStep(tank, end.first, end.second, z, facing, STAND_GROUND_SPEED))
                return false;
            state.Stepping = true;
            state.StepSpot.Relocate(end.first, end.second, z);
            state.StepMs = now ? now : 1;
            state.StepWhy = "patrol";
            state.Gate = "patrol";
            ++state.Steps;
            return true;
        }
    }
    state.Gate = "patrol_blocked";
    state.PatrolMoves = false;
    state.PatrolNoneMs = now ? now : 1;
    return false;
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
    // the gathered pack (`StandWindow`), and in any trash fight with an immobile kill-first creature (`AnchorFight`).
    if (!tank->IsAlive())
        return false;
    if (DrawsBoss(tank) || BotBossFloorOrders::GoesIn(tank))
    {
        if (auto const kept = controller.TankState().StandStep.find(tank->GetGUID()); kept != controller.TankState().StandStep.end())
            kept->second.Stepping = false;
        return false;
    }
    uint32 const now = getMSTime();
    uint32 const standMs = run.Chain.StandAtMs ? getMSTimeDiff(run.Chain.StandAtMs, now) : 0;
    bool const window = StandWindow(run, now);
    // Outside the window the lane has work only on a map whose guide names kill-first creatures.
    bool const patrols = PatrolLane(tank, run);
    if (auto const kept = controller.TankState().StandStep.find(tank->GetGUID()); kept != controller.TankState().StandStep.end() && kept->second.PatrolMoves
        && !BotPatrolRules::KeepsSpot(true, patrols, tank->GetExactDist2d(kept->second.PatrolSpot), STAND_MOVE_MAX_YD))
    {
        kept->second.PatrolMoves = false;
        kept->second.PatrolMs = 0;
        kept->second.Stepping = false;
        run.Chain.PatrolSpotMs = 0;
    }
    if (!window && !patrols && (!tank->IsInCombat() || controller.KillFirstEntries().empty()))
        return false;
    BotTankOrders::StandStepState& state = controller.TankState().StandStep[tank->GetGUID()];
    if (state.ChainId != run.Chain.ChainId)
        state = BotTankOrders::StandStepState{ run.Chain.ChainId };
    if (tank->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING) || tank->GetVehicle())
    {
        state.Gate = "tank_held";
        return false;
    }
    // The party's shelter from an instance hazard comes before the stack: the tank fights from its place there
    // (`BotDungeonMgr::TankHoldsSpot`) and the pack comes in to it.
    if (float x = 0.0f, y = 0.0f, z = 0.0f; BotShelterOrders::TankSpot(tank, x, y, z))
    {
        state.Gate = "shelter";
        state.Stepping = false;
        return false;
    }
    if (ReliefRun(controller, tank, run, state, now))
        return true;
    if (patrols && PatrolStep(controller, tank, run, state, now))
        return true;
    std::vector<StandUnit> const units = StandUnits(tank, run, state, now);
    if (window)
        PullStandOff(tank, run, units, state, now);
    if (!window && !AnchorFight(tank, run, units))
    {
        state.Gate = run.Chain.StandAtMs && !run.Chain.ChainGathering && !run.Chain.ChainFighting ? "chain_over" : "no_window";
        if (!state.Anchor.IsEmpty())
            state.AnchorRetryMs[state.Anchor] = now ? now : 1;
        state.Anchor = ObjectGuid::Empty;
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

    // The stack point: an immobile creature within reach (`AnchorRetryMs`), else a caster standing off (each picked once).
    Creature* anchor = state.Anchor.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, state.Anchor);
    if (anchor && (!anchor->IsAlive()
        || (getMSTimeDiff(state.AnchorMs, now) >= STAND_ANCHOR_MAX_MS && !(state.AnchorArrived && std::string_view(state.AnchorWhy) == "immobile"))
        || (std::string_view(state.AnchorWhy) == "caster" && tank->GetExactDist2d(anchor) <= STAND_CASTER_REACH_YD)))
    {
        row("stack_end", anchor, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY());
        if (std::string_view(state.AnchorWhy) == "immobile")
            state.AnchorRetryMs[anchor->GetGUID()] = std::max<uint32>(1, now + STAND_ANCHOR_RETRY_MS);
        anchor = nullptr;
        state.Anchor = ObjectGuid::Empty;
    }
    // An immobile creature that comes into reach goes before a caster: that one walks to the tank by itself.
    if (anchor && std::string_view(state.AnchorWhy) == "caster" && std::any_of(units.begin(), units.end(), [&](StandUnit const& u)
        { return u.Kind == StandUnitKind::Immobile && u.Yd <= STAND_ANCHOR_YD && AnchorOpen(state, u.C->GetGUID(), now); }))
    {
        row("stack_end", anchor, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY());
        anchor = nullptr;
        state.Anchor = ObjectGuid::Empty;
    }
    // So does a caster of a grave cast that stands off farther than the tank walks to another: it is left out of every member's reach.
    auto const walkedTo = [&](StandUnit const& u)
    {
        return BotPullApproach::FarCaster{ sBotRotationMgr->CasterCost(tank, u.C->GetGUID()), u.Yd };
    };
    // The boss a pack was carried to is not dragged to that pack's casters.
    Creature const* const carryBoss = run.Carry.Boss.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, run.Carry.Boss);
    bool const bossFights = carryBoss && carryBoss->IsAlive() && BotDungeonMgr::FightsParty(carryBoss, tank->GetGroup());
    auto const opensCaster = [&](StandUnit const& u)
    {
        return u.Kind == StandUnitKind::StandOff && !bossFights && u.Yd >= STAND_CASTER_MIN_YD && u.Yd <= BotPullApproach::CasterWalkYd(walkedTo(u).Cost, STAND_CASTER_MAX_YD)
            && u.C->GetVictim() == tank && AnchorOpen(state, u.C->GetGUID(), now) && tank->IsWithinLOSInMap(u.C);
    };
    if (anchor && window && std::string_view(state.AnchorWhy) == "caster" && !BotPullApproach::GraveCaster(sBotRotationMgr->CasterCost(tank, anchor->GetGUID()))
        && std::any_of(units.begin(), units.end(), [&](StandUnit const& u) { return u.C != anchor && BotPullApproach::GraveCaster(walkedTo(u).Cost) && opensCaster(u); }))
    {
        row("stack_end", anchor, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY());
        anchor = nullptr;
        state.Anchor = ObjectGuid::Empty;
    }
    if (!anchor)
    {
        Creature* pick = nullptr;
        BotPullApproach::FarCaster picked;
        char const* why = "";
        // The creature whose death ends the hazard before every other: it is struck from inside its own area alone.
        ObjectGuid const ender = BotShelterOrders::EnderOf(tank->GetMap());
        for (StandUnit const& u : units)
            if (u.Kind == StandUnitKind::Immobile && u.Yd <= STAND_ANCHOR_YD && AnchorOpen(state, u.C->GetGUID(), now)
                && (!pick || (pick->GetGUID() != ender && (u.C->GetGUID() == ender || u.Yd < tank->GetExactDist2d(pick)))))
            {
                pick = u.C;
                why = "immobile";
            }
        auto const waitsForEscort = [&](ObjectGuid caster)
        {
            auto const still = state.StillSince.find(caster);
            return (still == state.StillSince.end() || getMSTimeDiff(still->second, now) < STAND_CASTER_ESCORTED_MS)
                && controller.TargetLane().HasOpen(caster, BotOrder::TargetRole::Escort);
        };
        if (!pick && window)
            for (StandUnit const& u : units)
                if (opensCaster(u) && !waitsForEscort(u.C->GetGUID()) && (!pick || BotPullApproach::WalkedToBefore(walkedTo(u), picked)))
                {
                    pick = u.C;
                    picked = walkedTo(u);
                    why = "caster";
                }
        if (pick)
        {
            anchor = pick;
            state.Anchor = pick->GetGUID();
            state.AnchorWhy = why;
            state.AnchorMs = now ? now : 1;
            state.AnchorRetryMs[pick->GetGUID()] = 0;
            state.StackNoneMs = 0;
            state.AnchorArrived = false;
            float const reach = std::string_view(why) == "immobile" ? STAND_ANCHOR_REACH_YD : STAND_CASTER_REACH_YD;
            float const toTank = pick->GetAbsoluteAngle(tank);
            state.StackPoint.Relocate(pick->GetPositionX() + std::cos(toTank) * reach, pick->GetPositionY() + std::sin(toTank) * reach,
                pick->GetPositionZ());
            row(std::string_view(why) == "immobile" ? "stack_immobile" : "stack_caster", pick, state.StackPoint.GetPositionX(),
                state.StackPoint.GetPositionY());
        }
    }

    // A second immobile creature the stack point leaves out: the tank holds between the two (asked once per pair).
    if (anchor && std::string_view(state.AnchorWhy) == "immobile")
        for (StandUnit const& u : units)
            if (u.Kind == StandUnitKind::Immobile && u.C != anchor && !u.C->IsTotem() && anchor->GetExactDist2d(u.C) <= 2.0f * STAND_BETWEEN_YD
                && state.StackPoint.GetExactDist2d(u.C) > STAND_PACK_NEAR_YD && state.Between.insert({ anchor->GetGUID(), u.C->GetGUID() }).second)
            {
                state.StackPoint.Relocate((anchor->GetPositionX() + u.C->GetPositionX()) / 2.0f, (anchor->GetPositionY() + u.C->GetPositionY()) / 2.0f,
                    anchor->GetPositionZ());
                state.AnchorArrived = false;
                row("stack_between", u.C, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY());
                break;
            }

    // The pack the tank faces: the coming and held creatures within the hold reach (the stack point's creature when none).
    float cx = 0.0f, cy = 0.0f, spread = 0.0f;
    bool const pack = StandCentroid(units, [](StandUnit const& u)
        { return (u.Kind == StandUnitKind::Coming || u.Kind == StandUnitKind::Held) && u.Yd <= STAND_HOLD_YD; }, cx, cy, spread);
    bool const owns = (pack && window) || anchor;
    // Outside the window the combat hazard escape takes the tank out of ground.
    if (inGround && !window)
    {
        state.Gate = "ground_escape";
        return false;
    }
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
            return (sBotDungeonMgr->ClearOfUnengaged(tank, run, x, y, z, nearest, margin) || (!hereClear && margin >= hereMargin))
                && PatrolKeeps(tank, state, now, x, y, z, true);
        };
        // On its way to an immobile creature it goes on through the ground: the nearest way out is the way it came, and it would walk into the
        // same area again.
        if (anchor && !state.AnchorArrived && std::string_view(state.AnchorWhy) == "immobile" && tank->GetHealthPct() >= STAND_CROSS_HEALTH_PCT)
        {
            std::vector<BotHazard::Hazard> const none;
            float const leftYd = tank->GetExactDist2d(state.StackPoint), toStack = tank->GetAbsoluteAngle(state.StackPoint);
            auto const dry = [&](float x, float y)
            {
                return std::none_of(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
                {
                    float hx = 0.0f, hy = 0.0f;
                    BotHazard::GetCentre(hazard, hx, hy);
                    return StandGround(hazard) && std::hypot(x - hx, y - hy) <= hazard.Radius + tank->GetCombatReach() + 0.5f;
                });
            };
            for (float const stepYd : STAND_CROSS_STEPS_YD)
            {
                float const yd = std::min(stepYd, leftYd);
                float const x = tank->GetPositionX() + std::cos(toStack) * yd, y = tank->GetPositionY() + std::sin(toStack) * yd;
                float z = 0.0f;
                if (dry(x, y) && StandSpotSafe(tank, clear, healer, none, x, y, z, nullptr, nullptr, STAND_HEALER_LAG_YD)
                    && StandLaunchStep(tank, x, y, z, facing, std::max(STAND_GROUND_SPEED, BotPaceOrders::FootSpeed(tank))))
                {
                    state.Stepping = true;
                    state.StepSpot.Relocate(x, y, z);
                    state.StepMs = now ? now : 1;
                    state.StepWhy = "ground_on";
                    state.Gate = "ground_on";
                    ++state.Steps;
                    RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "ground_on").UInt("chain", run.Chain.ChainId)
                        .Real("x", x).Real("y", y).Real("step_yd", yd).Real("goal_yd", state.StackPoint.GetExactDist2d(x, y))
                        .Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", standMs / 1000.0).Emit();
                    return true;
                }
                if (stepYd >= leftYd)
                    break;
            }
        }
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
        float const speed = along < -0.7f ? STAND_GROUND_SPEED : std::max(STAND_GROUND_SPEED, BotPaceOrders::FootSpeed(tank));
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
                .UInt("ground", refused.Ground).UInt("hazard", refused.Hazard).UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged).UInt("floor", refused.Floor)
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
        return (sBotDungeonMgr->ClearOfUnengaged(tank, run, x, y, z, nearest, margin) || (!hereClear && margin >= hereMargin))
            && PatrolKeeps(tank, state, now, x, y, z, false);
    };

    // The summoner the damage dealers strike first, standing in its own cast beside the tank.
    Creature const* castingSummoner = nullptr;
    for (StandUnit const& u : units)
        if (u.C->HasUnitState(UNIT_STATE_CASTING) && BotPullApproachOrders::SummonsKillFirst(u.C) && tank->IsWithinMeleeRange(u.C))
            castingSummoner = u.C;
    auto const leavesSummoner = [&](float x, float y)
    {
        return castingSummoner && BotPullChainRules::StepLeavesSummoner(castingSummoner->GetExactDist2d(tank),
            castingSummoner->GetExactDist2d(x, y), tank->GetMeleeRange(castingSummoner));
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
        // It goes on once the summoner walks again, which then follows the tank to the stack point.
        std::vector<BotPullApproach::Point> const first = BotPullApproach::StackSteps({ tank->GetPositionX(), tank->GetPositionY() },
            { state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY() }, STAND_STACK_STEP_YD);
        if (!first.empty() && leavesSummoner(first.front().first, first.front().second))
        {
            state.Gate = "summoner_casts";
            return true;
        }
        // The healer follows the stack: a step is refused for its reach only where it cannot see the tank now.
        Player const* const stepHealer = healer && healer->GetExactDist2d(tank) <= STAND_HEALER_YD && healer->IsWithinLOSInMap(tank)
            ? nullptr : healer;
        StandRefusals refused;
        bool const immobile = std::string_view(state.AnchorWhy) == "immobile";
        float const lagYd = immobile ? STAND_HEALER_LAG_YD : 0.5f;
        float z = 0.0f;
        bool spotSafe = StandSpotSafe(tank, clear, stepHealer, hazards, state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY(), z,
            &refused, immobile ? anchor : nullptr, lagYd);
        if (!spotSafe && immobile)
            for (BotPullApproach::Point const& spot : BotPullApproach::StackSpots({ tank->GetPositionX(), tank->GetPositionY() },
                { anchor->GetPositionX(), anchor->GetPositionY() }, { std::begin(STAND_STACK_REACHES_YD), std::end(STAND_STACK_REACHES_YD) }))
                if (StandSpotSafe(tank, clear, stepHealer, hazards, spot.first, spot.second, z, &refused, anchor, lagYd))
                {
                    state.StackPoint.Relocate(spot.first, spot.second, z);
                    row("stack_spot", anchor, spot.first, spot.second);
                    spotSafe = true;
                    break;
                }
        auto const launch = [&](BotPullApproach::Point const& end, float endZ, char const* why)
        {
            if (!StandLaunchStep(tank, end.first, end.second, endZ, facing, STAND_STACK_SPEED))
                return false;
            state.Stepping = true;
            state.StepSpot.Relocate(end.first, end.second, endZ);
            state.StepMs = now ? now : 1;
            state.StepWhy = why;
            state.Gate = why;
            state.StackNoneMs = 0;
            state.StackShut.erase(anchor->GetGUID());
            ++state.Steps;
            return true;
        };
        if (spotSafe || !immobile)
        {
            std::vector<BotPullApproach::Point> const steps = BotPullApproach::StackSteps({ tank->GetPositionX(), tank->GetPositionY() },
                { state.StackPoint.GetPositionX(), state.StackPoint.GetPositionY() }, STAND_STACK_STEP_YD);
            for (BotPullApproach::Point const& end : steps)
                if (StandSpotSafe(tank, clear, stepHealer, hazards, end.first, end.second, z, &refused, nullptr, lagYd))
                {
                    if (launch(end, z, "stack"))
                        return true;
                    break;
                }
            // Across the ground on the way, to a spot out of it.
            std::vector<BotHazard::Hazard> const none;
            if (window && spotSafe && !steps.empty() && tank->GetHealthPct() >= STAND_CROSS_HEALTH_PCT
                && StandSpotSafe(tank, clear, stepHealer, none, steps.front().first, steps.front().second, z, nullptr, nullptr, lagYd)
                && launch(steps.front(), z, "stack_cross"))
                return true;
        }
        if (!state.StackNoneMs || getMSTimeDiff(state.StackNoneMs, now) >= STAND_STEP_GAP_MS)
            RunRow("pull", "stand", tank, run.Group, run.InstanceId).Str("result", "stack_blocked").UInt("chain", run.Chain.ChainId)
                .UInt("entry", anchor->GetEntry()).Real("creature_yd", tank->GetExactDist2d(anchor)).Bool("spot_safe", spotSafe)
                .UInt("ground", refused.Ground).UInt("hazard", refused.Hazard).UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged).UInt("floor", refused.Floor)
                .Bool("window", window).Real("tank_hp_pct", tank->GetHealthPct()).Real("seconds", standMs / 1000.0).Emit();
        state.StackNoneMs = now ? now : 1;
        if (immobile)
        {
            state.AnchorRetryMs[anchor->GetGUID()] = std::max<uint32>(1, now + STAND_STEP_GAP_MS);
            state.StackShut.insert(anchor->GetGUID());
        }
        state.Anchor = ObjectGuid::Empty;
        anchor = nullptr;
        if (!window)
        {
            state.Gate = "stack_blocked";
            return false;
        }
    }

    // Compaction: short side or back steps while a coming creature is still away or the pack is loose.
    bool loose = false;
    float sx = 0.0f, sy = 0.0f;
    uint32 stragglers = 0;
    float comingX = 0.0f, comingY = 0.0f, comingSpread = 0.0f;
    bool const coming = StandCentroid(units, [](StandUnit const& u) { return u.Kind == StandUnitKind::Coming; }, comingX, comingY, comingSpread);
    for (StandUnit const& u : units)
        if (u.Kind == StandUnitKind::Coming && BotPullChainRules::Straggles(u.Yd, u.C->IsWithinMeleeRange(tank)))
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
    uint32 comers = 0, far = 0;
    for (StandUnit const& u : units)
        if (u.Kind == StandUnitKind::Coming)
        {
            ++comers;
            far += u.Yd > BotPullChainRules::STRAGGLER_YD ? 1 : 0;
        }
    bool const walksUp = !atAnchor && BotPullChainRules::PackWalksUp(far, comers);
    state.Gate = !loose ? (coming ? "tight" : "no_coming") : walksUp ? "walks_up" : anchor && !atAnchor ? "caster_anchor"
        : !atAnchor && standMs > STAND_COMPACT_MS ? "late" : busy ? "busy"
        : state.StepMs && getMSTimeDiff(state.StepMs, now) < STAND_STEP_GAP_MS ? "gap" : "";
    if (loose && !walksUp && (!anchor || atAnchor) && (atAnchor || standMs <= STAND_COMPACT_MS) && !busy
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
            if (leavesSummoner(x, y))
                continue;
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
            .UInt("ground", refused.Ground).UInt("hazard", refused.Hazard).UInt("healer", refused.Healer).UInt("unengaged", refused.Unengaged).UInt("floor", refused.Floor)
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

namespace
{
    /// The spells \a creature casts: its own list and its SmartAI's casts.
    std::set<uint32> CastsOf(Creature const* creature)
    {
        std::set<uint32> spells;
        for (uint32 const spell : creature->m_spells)
            if (spell)
                spells.insert(spell);
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.action.type == SMART_ACTION_CAST && holder.action.cast.spell)
                spells.insert(holder.action.cast.spell);
        return spells;
    }

    /// Whether \a info roots its target and has a creature summoned on it for as long as the aura lasts.
    bool Imprisons(SpellInfo const* info)
    {
        bool roots = false;
        bool summons = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            roots |= effect.ApplyAuraName == SPELL_AURA_MOD_ROOT || effect.ApplyAuraName == SPELL_AURA_MOD_ROOT_2;
            summons |= effect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON;
        }
        return roots && summons;
    }

    bool SameName(SpellInfo const* a, SpellInfo const* b)
    {
        LocaleConstant const locale = sWorld->GetDefaultDbcLocale();
        char const* const nameA = a->SpellName ? a->SpellName->Str[locale] : nullptr;
        char const* const nameB = b->SpellName ? b->SpellName->Str[locale] : nullptr;
        return a == b || (nameA && nameB && *nameA && std::string_view(nameA) == nameB);
    }

    /// The spells of one mechanic lie within this many ids of each other and share its name.
    constexpr uint32 JAIL_SPELL_IDS = 10;

    /// Whether \a spell summons a kill-first creature of the guide of \a mapId.
    bool SpellSummonsKillFirst(uint32 mapId, uint32 spell)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        return info && std::any_of(info->GetEffects().begin(), info->GetEffects().end(), [mapId](SpellEffectInfo const& effect)
            {
                return effect.IsEffect(SPELL_EFFECT_SUMMON) && effect.MiscValue > 0 && BotInstanceController::IsKillFirst(mapId, uint32(effect.MiscValue));
            });
    }

    /// What `SummonsKillFirst` and `FirstSummonSec` read of a creature entry once.
    struct Summoner
    {
        bool Summons = false;
        float FirstSec = 0.0f;
    };

    Summoner SummonerOf(Creature const* creature)
    {
        static std::mutex lock;
        static std::unordered_map<uint64, Summoner> byEntry;
        uint64 const key = (uint64(creature->GetMapId()) << 32) | creature->GetEntry();
        {
            std::lock_guard<std::mutex> guard(lock);
            if (auto const found = byEntry.find(key); found != byEntry.end())
                return found->second;
        }
        auto const summonsKillFirst = [creature](uint32 spell) { return SpellSummonsKillFirst(creature->GetMapId(), spell); };
        Summoner out;
        for (uint32 const spell : creature->m_spells)
            if (spell && summonsKillFirst(spell))
                out.Summons = true;
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(creature->GetEntry()), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.action.type == SMART_ACTION_CAST && holder.action.cast.spell && summonsKillFirst(holder.action.cast.spell))
            {
                out.Summons = true;
                if (float const sec = holder.GetEventType() == SMART_EVENT_UPDATE_IC ? float(holder.event.minMaxRepeat.min) / 1000.0f : 0.0f;
                    sec > 0.0f && (out.FirstSec <= 0.0f || sec < out.FirstSec))
                    out.FirstSec = sec;
            }
        std::lock_guard<std::mutex> guard(lock);
        byEntry[key] = out;
        return out;
    }
}

/// Whether \a creature summons a kill-first creature of the guide that stands where it is summoned (a SmartAI cast or a
/// creature spell with a summon effect of such an entry, such as Spirit of Hunger's Starvation Effigy). Read once per entry.
bool BotPullApproachOrders::SummonsKillFirst(Creature const* creature)
{
    return SummonerOf(creature).Summons;
}

float BotPullApproachOrders::FirstSummonSec(Creature const* creature)
{
    return SummonerOf(creature).FirstSec;
}

int32 BotPullApproachOrders::NextSummonMs(Creature const* creature)
{
    if (Spell const* const spell = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && SpellSummonsKillFirst(creature->GetMapId(), spell->GetSpellInfo()->Id))
        return 0;
    SmartAI const* const ai = dynamic_cast<SmartAI const*>(creature->AI());
    if (!ai)
        return -1;
    int32 next = -1;
    for (SmartScriptHolder const& holder : const_cast<SmartAI*>(ai)->GetScript()->GetEvents())
        if (holder.GetEventType() == SMART_EVENT_UPDATE_IC && holder.GetActionType() == SMART_ACTION_CAST && holder.action.cast.spell
            && SpellSummonsKillFirst(creature->GetMapId(), holder.action.cast.spell))
            if (int32 const ms = int32(holder.timer); next < 0 || ms < next)
                next = ms;
    return next;
}

bool BotPullApproachOrders::StackHolds(Player* tank)
{
    if (!tank)
        return false;
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry.Member() || !entry || entry->Tank != tank->GetGUID())
        return false;
    auto const& steps = entry.Controller()->TankState().StandStep;
    auto const it = steps.find(tank->GetGUID());
    return it != steps.end() && !it->second.Anchor.IsEmpty() && std::string_view(it->second.AnchorWhy) == "immobile"
        && it->second.LaneMs && getMSTimeDiff(it->second.LaneMs, getMSTime()) < STAND_LANE_LIVE_MS;
}

bool BotPullApproachOrders::TaggerStops(Player* tagger, Run& run, Creature const* next)
{
    // Once the puller walks its pack back (or the stand began) the tagger takes no further pack it cannot bring to the stand
    // shortly after the puller (the reference taggers are at the stand when the pack lands); the creatures it did not tag wait.
    bool const walked = next && run.Chain.TagTarget == next->GetGUID();
    if (!run.Chain.StandAtMs && !(run.Pull.WalkRegroup && next && !walked))
        return false;
    if (Player const* const puller = ObjectAccessor::GetPlayer(*tagger, run.Tank); puller && next)
        if (SpellInfo const* const shot = BotPullChainOrders::RangedTag(tagger))
        {
            float const range = BotPullChainRules::TagRange(shot->GetMaxRange(false, tagger));
            // A tag it is about to cast is cast, also the next one that stands beside the last: its creature is not left out of the gather for
            // the last steps of the walk to it.
            if (BotPullChainRules::TagLands(std::max(0.0f, tagger->GetExactDist2d(next) - range), BotPaceOrders::FootSpeed(tagger)))
                return false;
            if (BotPullChainRules::TagsLate(std::max(0.0f, tagger->GetExactDist2d(next) - range), next->GetExactDist2d(run.Chain.StandPos),
                BotPaceOrders::FootSpeed(tagger), run.Chain.StandAtMs ? 0.0f : puller->GetExactDist2d(run.Chain.StandPos), BotPaceOrders::FootSpeed(puller)))
                return false;
        }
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

bool BotPullApproachOrders::GatherWalksThrough(Player* bot, BotHazard::Hazard const& hazard)
{
    if (!bot || !bot->IsAlive() || !bot->isMoving())
        return false;
    // A lasting ground area, or the area of one still to land at a point, that no creature carries along.
    bool const toLand = hazard.HasPoint && !hazard.Frontal && !hazard.Moving && hazard.LandsAtMs;
    if ((StandGround(hazard) || toLand) && OnReliefRun(bot))
        return BotPullApproach::WalksThrough(hazard.Radius, BotPaceOrders::FootSpeed(bot));
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry.Member() || !entry || entry->MapId != bot->GetMapId() || entry->Wipe || entry->Ending || !entry->Pull.WalkGather)
        return false;
    if (entry->Tank == bot->GetGUID())
        return bot->IsInCombat() && !entry->Chain.StandAtMs && !entry->Pull.WalkCollapseMs && (StandGround(hazard) || toLand)
            && BotPullApproach::WalksThrough(hazard.Radius, BotPaceOrders::FootSpeed(bot));
    // A member on its way to the wait point, which lies outside the area: the escape would turn it back to where it came from.
    if (!entry->Chain.ChainGathering || !(StandGround(hazard) || toLand || (hazard.HasPoint && !hazard.Frontal && !hazard.Moving && hazard.StrikesAtMs)))
        return false;
    BotAI const* const ai = dynamic_cast<BotAI const*>(bot->GetAI());
    Position const wait = BotPullChainOrders::MemberWaitOf(bot, *entry);
    float x = 0.0f, y = 0.0f;
    BotHazard::GetCentre(hazard, x, y);
    // An area that strikes at its time is walked through when the walk under way, wherever it leads, is out of it by then.
    if (hazard.StrikesAtMs)
    {
        if (!bot->movespline->Initialized() || bot->movespline->Finalized())
            return false;
        G3D::Vector3 const legEnd = bot->movespline->FinalDestination();
        float endX = legEnd.x, endY = legEnd.y, endZ = legEnd.z;
        BotSteer::GetWalkTarget(bot->GetGUID(), legEnd, endX, endY, endZ);
        if (!BotHazard::WalksOutOfStrike(BotHazard::ShapeOf(bot, hazard), bot->GetPositionX(), bot->GetPositionY(), endX, endY, BotPaceOrders::FootSpeed(bot)))
            return false;
    }
    return BotPullApproach::MemberWalksThrough(ai && (ai->Escorting() || ai->StrikeWalking()), BotPullChainRules::AtWait(bot->GetExactDist2d(wait)),
        wait.GetExactDist2d(x, y), hazard.Radius, bot->GetCombatReach(), BotPaceOrders::FootSpeed(bot));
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

namespace
{
    std::mutex JailersLock;
    std::set<uint64> Jailers;           // map << 32 | entry, guarded by JailersLock
    std::atomic<uint32> JailersSeen{ 1 };   // raised when `Jailers` gains one

    uint64 JailerKey(Creature const* creature) { return (uint64(creature->GetMapId()) << 32) | creature->GetEntry(); }

    /// The aura with which \a cast imprisons its targets (`Imprisons`), of its own mechanic; null when it does not.
    SpellInfo const* JailSpellOf(SpellInfo const* cast)
    {
        for (uint32 id = cast->Id - std::min(cast->Id, JAIL_SPELL_IDS); id <= cast->Id + JAIL_SPELL_IDS; ++id)
            if (SpellInfo const* const info = id == cast->Id ? cast : sSpellMgr->GetSpellInfo(id, DIFFICULTY_NONE); info && Imprisons(info) && SameName(info, cast))
                return info;
        return nullptr;
    }
}

uint32 BotPullApproachOrders::PrisonEntry(SpellInfo const* cast)
{
    if (SpellInfo const* const jail = JailSpellOf(cast))
        for (SpellEffectInfo const& effect : jail->GetEffects())
            if (effect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON)
                if (SpellInfo const* const call = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    for (SpellEffectInfo const& summon : call->GetEffects())
                        if (summon.IsEffect(SPELL_EFFECT_SUMMON) && summon.MiscValue > 0)
                            return uint32(summon.MiscValue);
    return 0;
}

bool BotPullApproachOrders::Jails(Creature const* creature)
{
    // The answer for an entry changes only when a jailer is seen at work (`NoteJailer`): until then a thread answers from what it asked last.
    struct Asked { uint64 Key = 0; uint32 Seen = 0; bool Jails = false; };
    constinit thread_local std::array<Asked, 128> asked{};
    uint64 const key = JailerKey(creature);
    uint32 const seen = JailersSeen.load(std::memory_order_acquire);
    Asked& last = asked[creature->GetEntry() % asked.size()];
    if (last.Seen == seen && last.Key == key)
        return last.Jails;

    static std::unordered_map<uint64, bool> byEntry;    // guarded by JailersLock
    std::lock_guard<std::mutex> guard(JailersLock);
    bool jails = Jailers.count(key) != 0;
    if (!jails)
    {
        auto const [known, isNew] = byEntry.try_emplace(key, false);
        if (isNew)
            for (uint32 const spell : CastsOf(creature))
                if (SpellInfo const* const cast = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
                    known->second |= JailSpellOf(cast) != nullptr;
        jails = known->second;
    }
    last = { key, seen, jails };
    return jails;
}

Creature* BotPullApproachOrders::JailerOf(Player const* prisoner)
{
    for (AuraType const type : { SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_ROOT_2 })
        for (AuraEffect const* const effect : prisoner->GetAuraEffectsByType(type))
        {
            Unit* const caster = effect->GetCaster();
            Creature* const jailer = caster ? caster->ToCreature() : nullptr;
            if (!jailer || jailer->IsControlledByPlayer())
                continue;
            // The root that summons the prison, not another one the member stands in (a net).
            if (std::any_of(effect->GetSpellInfo()->GetEffects().begin(), effect->GetSpellInfo()->GetEffects().end(), [](SpellEffectInfo const& spellEffect)
                { return spellEffect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON; }))
                return jailer;
        }
    return nullptr;
}

void BotPullApproachOrders::NoteJailer(Player const* prisoner, Creature const* prison)
{
    Creature const* const jailer = JailerOf(prisoner);
    if (!jailer || jailer == prison)
        return;
    std::lock_guard<std::mutex> guard(JailersLock);
    if (Jailers.insert(JailerKey(jailer)).second)
        JailersSeen.fetch_add(1, std::memory_order_release);
}

namespace
{
    /// How far \a info strikes every enemy round its caster, 0 for a spell that does not.
    float StrikeRadiusYd(Creature const* caster, SpellInfo const* info)
    {
        float radius = 0.0f;
        for (SpellEffectInfo const& effect : info->GetEffects())
            if (effect.IsEffect() && effect.IsTargetingArea() && effect.TargetA.GetReferenceType() == TARGET_REFERENCE_TYPE_CASTER)
                for (SpellTargetIndex const index : { SpellTargetIndex::TargetA, SpellTargetIndex::TargetB })
                    radius = std::max(radius, effect.CalcRadius(const_cast<Creature*>(caster), index).Max);
        return radius;
    }

    /// When \a creature ends its next cast of \a info: its script's timer has run out by then, the spell is off its cooldown (the script of another cast
    /// may have set one) and the cast under way is over.
    int32 NextCastEndsMs(Creature const* creature, SmartScriptHolder const& holder, SpellInfo const* info)
    {
        int64 const cooldownMs = duration_cast<Milliseconds>(creature->GetSpellHistory()->GetRemainingCooldown(info)).count();
        int32 startsMs = int32(std::min<int64>(std::max<int64>(holder.timer, cooldownMs), HOUR * IN_MILLISECONDS));
        if (Spell const* const spell = creature->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && spell->getState() == SPELL_STATE_PREPARING)
            startsMs = std::max(startsMs, spell->GetTimer());
        return startsMs + int32(info->CalcCastTime());
    }
}

int32 BotPullApproachOrders::JailerStrikesMs(Creature const* jailer, float* radiusYd, uint32* spellId)
{
    SmartAI const* const ai = dynamic_cast<SmartAI const*>(jailer->AI());
    if (!ai)
        return -1;
    // The strike under way.
    if (Spell const* const spell = jailer->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && spell->getState() == SPELL_STATE_PREPARING
        && !spell->GetSpellInfo()->IsPositive() && !JailSpellOf(spell->GetSpellInfo()))
        if (float const yd = StrikeRadiusYd(jailer, spell->GetSpellInfo()); yd > 0.0f)
        {
            if (radiusYd)
                *radiusYd = yd;
            if (spellId)
                *spellId = spell->GetSpellInfo()->Id;
            return std::max(spell->GetTimer(), 0);
        }
    int32 next = -1;
    for (SmartScriptHolder const& holder : const_cast<SmartAI*>(ai)->GetScript()->GetEvents())
        if (holder.GetEventType() == SMART_EVENT_UPDATE_IC && holder.GetActionType() == SMART_ACTION_CAST)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE); info && !info->IsPositive() && !JailSpellOf(info))
                if (int32 const ms = NextCastEndsMs(jailer, holder, info); next < 0 || ms < next)
                {
                    next = ms;
                    if (radiusYd)
                        *radiusYd = StrikeRadiusYd(jailer, info);
                    if (spellId)
                        *spellId = info->Id;
                }
    return next;
}

float BotPullApproachOrders::JailerStrikeYd(Creature const* jailer, Player const* member)
{
    float const yd = member->GetExactDist2d(jailer);
    uint32 spell = 0;
    int32 const strikesMs = jailer->GetVictim() == member ? JailerStrikesMs(jailer, nullptr, &spell) : -1;
    SpellInfo const* const info = strikesMs >= 0 ? sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE) : nullptr;
    if (!info || jailer->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED))
        return yd;
    // It stands for the cast; a strike under way has no walk left.
    float const walkYd = jailer->GetSpeed(MOVE_RUN) * float(std::max(0, strikesMs - int32(info->CalcCastTime()))) / 1000.0f;
    return std::max(std::min(yd, jailer->GetMeleeRange(member)), yd - walkYd);
}

bool BotPullApproachOrders::OutlivesStrike(Creature const* jailer, Player* member)
{
    float yd = 0.0f;
    uint32 spell = 0;
    if (JailerStrikesMs(jailer, &yd, &spell) < 0 || yd <= 0.0f)
        return false;
    float const leftPct = sBotRotationMgr->HealthLeftPct(const_cast<Creature*>(jailer), spell, member);
    // A strike that takes nothing off a member without a tank's armor is one of unknown damage.
    return BotPullJail::Outlives(leftPct) && (sBotLfgMgr->IsPartyTank(member) || leftPct < member->GetHealthPct());
}

namespace
{
    /// The jailers that fight \a bot's party; none for a raid.
    std::set<Creature*> JailersOf(Player const* bot)
    {
        std::set<Creature*> jailers;
        Group const* const group = bot ? bot->GetGroup() : nullptr;
        if (!group || group->isRaidGroup())
            return jailers;
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->GetMap() == bot->GetMap())
                for (auto const& [guid, combat] : member->GetCombatManager().GetPvECombatRefs())
                    if (Creature* const creature = combat->GetOther(member)->ToCreature(); creature && creature->IsAlive()
                        && BotPullApproachOrders::Jails(creature))
                        jailers.insert(creature);
        return jailers;
    }

    /// Whether a cast of \a jailer that is no prison is under way and strikes round it.
    bool StrikeRuns(Creature const* jailer)
    {
        Spell const* const spell = jailer->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        return spell && spell->getState() == SPELL_STATE_PREPARING && !spell->GetSpellInfo()->IsPositive() && !JailSpellOf(spell->GetSpellInfo())
            && StrikeRadiusYd(jailer, spell->GetSpellInfo()) > 0.0f;
    }
}

bool BotPullApproachOrders::JailerFights(Player* bot)
{
    return !JailersOf(bot).empty();
}

bool BotPullApproachOrders::JailerAhead(Player const* bot)
{
    BotRunRef const run = BotRunRef::OfBot(bot->GetGUID());
    if (!run || run->MapId != bot->GetMapId() || run->Ending)
        return false;
    auto const waits = [](Creature const* creature) { return creature && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat() && Jails(creature); };
    for (std::size_t i = run->Pull.WalkLegIdx; i < run->Pull.WalkLegs.size(); ++i)
        if (waits(ObjectAccessor::GetCreature(*bot, run->Pull.WalkLegs[i].Target))
            || std::any_of(run->Pull.WalkLegs[i].Members.begin(), run->Pull.WalkLegs[i].Members.end(), [&](ObjectGuid const& guid) { return waits(ObjectAccessor::GetCreature(*bot, guid)); }))
            return true;
    BotDungeonRoute::Route const* const route = run->PullRoute.Route.get();
    if (!route)
        return false;
    uint32 ahead = 0;
    for (BotDungeonRoute::Pull const& pull : route->Pulls)
    {
        bool stands = false;
        for (uint64 const spawn : pull.Spawns)
        {
            auto const range = bot->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawn);
            for (auto it = range.first; it != range.second; ++it)
            {
                if (waits(it->second))
                    return true;
                stands = stands || (it->second->IsInWorld() && it->second->IsAlive() && !it->second->IsInCombat());
            }
        }
        if (stands && ++ahead >= JAILER_AHEAD_PULLS)
            return false;
    }
    return false;
}

bool BotPullApproachOrders::JailerHolds(Player* bot)
{
    std::set<Creature*> const jailers = JailersOf(bot);
    return std::any_of(jailers.begin(), jailers.end(), [](Creature const* jailer) { return !BotPullJail::NearlyDead(jailer->GetHealthPct()); });
}

std::optional<BotPullApproachOrders::JailerStrike> BotPullApproachOrders::KeepsClearOf(Player* bot)
{
    std::optional<JailerStrike> first;
    for (Creature* const jailer : JailersOf(bot))
    {
        JailerStrike strike{ jailer };
        strike.StrikeMs = JailerStrikesMs(jailer, &strike.Yd);
        if (strike.Yd > 0.0f && StrikeRuns(jailer) && (!first || strike.StrikeMs < first->StrikeMs))
            first = strike;
    }
    return first;
}

bool BotPullApproachOrders::JailerStrikesRound(Player* bot)
{
    for (Creature const* const jailer : JailersOf(bot))
        if (float yd = 0.0f; JailerStrikesMs(jailer, &yd) >= 0 && yd > 0.0f)
            return true;
    return false;
}

int32 BotPullApproachOrders::PrisonLandsMs(Creature const* jailer)
{
    // A cast of it under way that imprisons.
    if (Spell const* const spell = jailer->GetCurrentSpell(CURRENT_GENERIC_SPELL); spell && JailSpellOf(spell->GetSpellInfo()))
        return std::max(spell->GetTimer(), 0);
    SmartAI const* const ai = dynamic_cast<SmartAI const*>(jailer->AI());
    if (!ai)
        return -1;
    int32 next = -1;
    for (SmartScriptHolder const& holder : const_cast<SmartAI*>(ai)->GetScript()->GetEvents())
        if (holder.GetEventType() == SMART_EVENT_UPDATE_IC && holder.GetActionType() == SMART_ACTION_CAST)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(holder.action.cast.spell, DIFFICULTY_NONE); info && JailSpellOf(info))
                if (int32 const ms = NextCastEndsMs(jailer, holder, info); next < 0 || ms < next)
                    next = ms;
    return next;
}

int32 BotPullApproachOrders::MusterMs(Player const* bot)
{
    int32 next = -1;
    for (Creature const* const jailer : JailersOf(bot))
        if (int32 const ms = PrisonLandsMs(jailer); BotPullJail::Musters(ms, JailerStrikesMs(jailer), StrikeRuns(jailer)) && (next < 0 || ms < next))
            next = ms;
    return next;
}

int32 BotPullApproachOrders::NextPrisonMs(Player const* bot)
{
    int32 next = -1;
    for (Creature const* const jailer : JailersOf(bot))
        if (int32 const ms = PrisonLandsMs(jailer); ms >= 0 && (next < 0 || ms < next))
            next = ms;
    return next;
}

std::optional<BotPullApproachOrders::PrisonStrike> BotPullApproachOrders::StrikeInPrison(Player const* member)
{
    std::optional<PrisonStrike> first;
    for (Creature* const jailer : JailersOf(member))
    {
        int32 const prisonMs = PrisonLandsMs(jailer);
        PrisonStrike strike;
        float yd = 0.0f;
        int32 const strikesMs = JailerStrikesMs(jailer, &yd, &strike.Spell);
        SpellInfo const* const info = strikesMs >= 0 && yd > 0.0f ? sSpellMgr->GetSpellInfo(strike.Spell, DIFFICULTY_NONE) : nullptr;
        if (prisonMs < 0 || !info || (first && uint32(prisonMs) >= first->PrisonMs))
            continue;
        strike.Jailer = jailer;
        strike.PrisonMs = uint32(prisonMs);
        // It casts one after the other.
        strike.StrikeMs = uint32(std::max(strikesMs, prisonMs + int32(info->CalcCastTime())));
        if (strike.StrikeMs - strike.PrisonMs <= uint32(BotPullJail::CLEAR_HOLD_MS))
            first = strike;
    }
    return first;
}

bool BotPullApproachOrders::Imprisoned(Player const* member)
{
    for (AuraType const type : { SPELL_AURA_MOD_ROOT, SPELL_AURA_MOD_ROOT_2 })
        for (AuraEffect const* const effect : member->GetAuraEffectsByType(type))
            if (std::any_of(effect->GetSpellInfo()->GetEffects().begin(), effect->GetSpellInfo()->GetEffects().end(),
                [](SpellEffectInfo const& spellEffect) { return spellEffect.ApplyAuraName == SPELL_AURA_LINKED_SUMMON; }))
                return true;
    return false;
}

bool BotPullApproachOrders::HeldApart(Player const* member)
{
    Group const* const group = member->GetGroup();
    if (!group || group->isRaidGroup() || !Imprisoned(member))
        return false;
    bool reached = true;
    float tankYd = 0.0f;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const other = reference.GetSource(); other && other != member && other->IsInWorld() && other->IsAlive() && other->GetMap() == member->GetMap())
        {
            if (sBotRotationMgr->IsPartyHealer(other))
                reached = other->IsWithinDistInMap(member, sBotRotationMgr->HealRange(other)) && other->IsWithinLOSInMap(member);
            if (sBotLfgMgr->IsPartyTank(other))
                tankYd = other->GetExactDist2d(member);
        }
    return BotHeldMember::Apart(reached, tankYd);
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

bool BotPullApproachOrders::BroughtIn(Player* bot, Unit const* caster)
{
    if (!AtGatherStand(bot))
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    Player const* const tank = ObjectAccessor::GetPlayer(*bot, entry->Tank);
    return tank && tank->IsAlive() && BotPullApproach::BroughtIn(true, !caster->isMoving(), tank->GetExactDist2d(caster));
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

namespace
{
    /// The walk back to the stand ends where a lasting ground area lies on its last `WALK_BACK_GROUND_YD`: the puller would walk
    /// into it and out again, its back to the pack, and never arrive. True on the tick that ends it.
    bool EndWalkBackAtGround(Player* tank, Run const& run, BotOrder::PullWalkFields& walk, uint32 now, bool movementOverridden)
    {
        if (!run.Pull.WalkGather || !run.Pull.WalkRegroup || walk.ArrivedMs || walk.Waypoints.empty())
            return false;
        auto const& end = walk.Waypoints.back();
        float const leftYd = tank->GetExactDist2d(end.X, end.Y);
        if (leftYd > WALK_BACK_GROUND_YD)
            return false;
        std::vector<BotPullApproach::Threat> grounds;
        for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(tank, BotHazard::SEARCH_RANGE))
            if (BotPullApproachOrders::StandGround(hazard))
            {
                float x = 0.0f, y = 0.0f;
                BotHazard::GetCentre(hazard, x, y);
                grounds.push_back({ x, y, hazard.Radius + tank->GetCombatReach() });
            }
        if (!BotPullApproach::EndsAtGround({ tank->GetPositionX(), tank->GetPositionY() }, { end.X, end.Y }, grounds))
            return false;
        walk.ArrivedMs = now ? now : 1;
        walk.Next = uint32(walk.Waypoints.size());
        if (!movementOverridden && tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_walk"))
        {
            tank->GetMotionMaster()->MoveIdle();
            tank->StopMoving();
        }
        RunRow("pull", "chain", tank, run.Group, run.InstanceId).Str("result", "stand_in_ground").UInt("chain", run.Chain.ChainId)
            .Real("left_yd", leftYd).Real("tank_hp_pct", tank->GetHealthPct())
            .Real("seconds", getMSTimeDiff(run.Chain.ChainStartMs, now) / 1000.0).Emit();
        return true;
    }
}

namespace
{
    /// The leg the puller walks is the draw's last before it brings the pack to a `Party` stand: no later leg has a creature
    /// left to draw (the legs of a drawn pack's stragglers stay in the plan after they joined).
    bool LastLeg(Player* tank, Run const& run)
    {
        if (!run.Pull.WalkGather || run.Pull.WalkRegroup
            || run.Chain.StandKind != BotDungeonMgr::ChainStandKind::Party)
            return false;
        for (std::size_t i = run.Pull.WalkLegIdx + 1; i < run.Pull.WalkLegs.size(); ++i)
            if (Creature const* const creature = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target);
                creature && creature->IsAlive() && !BotDungeonMgr::FightsParty(creature, tank->GetGroup()))
                return false;
        return true;
    }
}

namespace
{
    /// Whether the next steps of the \a tank bring it to the first creature of its pull: into the reach of its draw, or into one's notice.
    bool AtFirstDraw(Player* tank, Run const& run, Creature const* target)
    {
        constexpr float SHORT_YD = 6.0f;
        if (std::any_of(run.Pull.WalkLegs.begin(), run.Pull.WalkLegs.end(), [](WalkLeg const& leg) { return leg.Drawn; }))
            return false;
        if (tank->GetExactDist2d(target) <= std::max(BotPullApproachOrders::TauntReach(tank), AggroRadius(target, tank)) + SHORT_YD)
            return true;
        return std::any_of(run.Pack.begin(), run.Pack.end(), [&](ObjectGuid const& guid)
        {
            Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
            return creature && creature->IsAlive() && !creature->IsInCombat() && tank->GetExactDist2d(creature) <= AggroRadius(creature, tank) + SHORT_YD;
        });
    }
}

bool BotPullApproachOrders::Execute(BotInstanceController& controller, Player* tank, Run& run, uint32 now, bool movementOverridden)
{
    if (run.Pull.Walk == WalkPlanState::None)
        return false;
    MotionMaster* const motion = tank->GetMotionMaster();
    auto const hold = [&]
    {
        if (!movementOverridden && tank->isMoving() && !BotPrepOrders::FightsBesidesLeftover(run, tank) && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_walk_hold"))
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
    // stays put while it brings the pack back (a `Tank` stand: the point beside the puller, `BotPullChainOrders::StandAt`).
    if (run.Pull.WalkGather && run.Chain.StandKind == BotDungeonMgr::ChainStandKind::Party)
    {
        // The members walk up the puller's trail toward the stand while it draws (the reference party is 55-65 yd short of
        // its stand mid-gather and at it as the Brewmaster walks the pack back), and take the stand as it comes back to it.
        if (run.Pull.WalkRegroup)
        {
            if (MembersClose(tank, run))
                BotPullChainOrders::PartyWait(tank, run);
            if (!run.Pull.WalkCollapseMs)
                PartyApproach(tank, run, now);
        }
        else
            PartyApproach(tank, run, now);
    }
    else if (run.Pull.WalkGather && !run.Pull.WalkRegroup)
    {
        BotPullChainOrders::TrailStep(tank, run, now);
        PartyApproach(tank, run, now);
    }

    if (run.Pull.WalkGather && !run.Pull.WalkCollapseMs && (run.Pull.WalkLegIdx >= run.Pull.WalkLegs.size() || run.Pull.Jail.Wait == BotPullJail::Wait::Trail))
        PullTrailing(tank, run, now);

    // The stand: the stand lane moves the puller while the pack closes on it (the walk back's order is still open).
    if (run.Pull.WalkGather && run.Pull.WalkRegroup && run.Pull.WalkCollapseMs && !movementOverridden && Stand(controller, tank, run, "walk"))
        return true;
    if (run.Pull.Jail.Wait != BotPullJail::Wait::None)
        return JailStand(tank, run, now, movementOverridden);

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
    if (EndWalkBackAtGround(tank, run, order->Walk, now, movementOverridden))
    {
        if (order->State != OrderState::Fired)
        {
            board.SetState(*order, OrderState::Fired, Reason::None, now);
            changed = true;
        }
        return finish(true);
    }
    // In the air it is not stopped: it would hang between the two floors.
    if (tank->HasUnitState(UNIT_STATE_JUMPING))
        return finish(true);
    // On the walk back to the stand the puller does not stop for a loose creature: the members it attacks stand at the walk's end,
    // and the pack behind a puller that stands short of the stand strikes it. A carry gather's members are at
    // the boss's gate instead: its puller still stops for one.
    bool const walksBack = run.Pull.WalkRegroup && run.Pull.WalkCarryBoss.IsEmpty();
    if (run.Pull.WalkGather && !walksBack && SecureDrawn(tank, run, now, movementOverridden))
        return finish(true);

    if (order->Walk.Hold)
    {
        BotInstanceLog::Else(run.Carry.PeaceWaits ? "use_peace" : "way_blocked");
        hold();
        if (run.Pull.WalkGather)
            if (Creature const* const held = order->Target.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, order->Target))
                GatherRing(tank, run, held->GetPositionX(), held->GetPositionY());
        return finish(true);
    }

    Creature* const target = order->Target.IsEmpty() ? nullptr : ObjectAccessor::GetCreature(*tank, order->Target);
    if (!order->Target.IsEmpty() && (!target || !target->IsAlive()))
        return finish(true);

    if (tank->HasUnitState(UNIT_STATE_CASTING) && BotPaceOrders::Rides(tank))
        BotInstanceLog::Else("summons_mount");

    // A patrol that would come to the party on the way left or at the fight goes by before anything is drawn.
    if (target && !movementOverridden)
    {
        // The leg's bound counts the walk left, not the wait.
        auto const waits = [&](std::vector<Position> const& way)
        {
            Position at = tank->GetPosition();
            float leftYd = 0.0f;
            for (Position const& to : way)
            {
                leftYd += at.GetExactDist2d(to);
                at = to;
            }
            leftYd += at.GetExactDist2d(target);
            order->Walk.BoundMs = getMSTimeDiff(order->IssuedMs, now)
                + std::max(LEG_WALK_MS, uint32(LEG_WALK_SHARE * 1000.0f * leftYd / std::max(1.0f, BotPaceOrders::FootSpeed(tank))));
            order->Walk.MovedIdx = UINT32_MAX;
            hold();
            return finish(true);
        };
        std::vector<Position> ahead;
        for (std::size_t i = order->Walk.Next; i < order->Walk.Waypoints.size(); ++i)
            ahead.emplace_back(order->Walk.Waypoints[i].X, order->Walk.Waypoints[i].Y, order->Walk.Waypoints[i].Z);
        std::vector<Position> taken;
        if (order->State != OrderState::Fired && BotPatrolOrders::DrawHolds(controller, tank, run, ahead, now, taken))
        {
            return waits(ahead);
        }
        // The puller stops short of what it draws first until its healer comes with the mana for the fight.
        if (order->State != OrderState::Fired && !tank->IsInCombat() && !run.Pull.OverlapPull && AtFirstDraw(tank, run, target)
            && BotPrepOrders::RestHolds(controller, tank, run, BotPrepOrders::RestAt::Draw, now))
        {
            run.Pull.PackIdleMs = 0;
            return waits(ahead);
        }
        // Another way to the draw that no patrol comes to: its last point lies beside the pack.
        if (!taken.empty())
        {
            order->Walk.Waypoints.clear();
            for (Position const& to : taken)
                order->Walk.Waypoints.push_back({ to.GetPositionX(), to.GetPositionY(), to.GetPositionZ() });
            order->Walk.Next = 0;
            order->Walk.MovedIdx = UINT32_MAX;
            run.Pull.WalkTimed = true;
            run.Pull.WalkTaken = true;
        }
    }

    if (run.Pull.WalkGather && target && !order->Walk.Open)
    {
        // A later leg's creature the puller already sees within its taunt's reach (and this leg's does not) is drawn from
        // where it stands (`DrawnAhead`); its leg ends when it joins the fight.
        if (!movementOverridden && !target->IsInCombat() && !tank->IsWithinDistInMap(target, LATER_DRAW_SKIP_YD))
            for (std::size_t i = run.Pull.WalkLegIdx + 1; i < run.Pull.WalkLegs.size(); ++i)
                if (Creature* const later = ObjectAccessor::GetCreature(*tank, run.Pull.WalkLegs[i].Target);
                    later && later->IsAlive() && !later->IsInCombat() && !run.Pull.WalkLegs[i].StandOwn && !LegJails(tank, run.Pull.WalkLegs[i])
                    && tank->IsWithinDistInMap(later, LATER_DRAW_YD) && DrawnAhead(tank, run, run.Pull.WalkLegs[i]))
                {
                    Drew const drew = RangedDraw(tank, run, later, run.Pull.WalkLegs[i], now, false);
                    if (drew == Drew::No)
                        continue;
                    run.Pull.WalkLegs[i].Drawn = drew == Drew::Stays;
                    return finish(true);
                }
        // The leg's creature is drawn from range when the puller sees it within its taunt's reach (on the way or at the
        // leg's end); the leg ends when it joins the fight. The puller walks on meanwhile, but not away from a `Party` stand after the last.
        // The pack beside a `Tank` stand's place is drawn from the place.
        if (!movementOverridden && StrikesPassed(tank, run))
            return finish(true);
        if (Drew const drew = !movementOverridden && !target->IsInCombat() && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size()
                && !AwaitsPlace(tank, run, run.Pull.WalkLegs[run.Pull.WalkLegIdx]) && !DrawnBeside(tank, run, run.Pull.WalkLegIdx, target)
            ? RangedDraw(tank, run, target, run.Pull.WalkLegs[run.Pull.WalkLegIdx], now, LastLeg(tank, run)) : Drew::No; drew != Drew::No)
        {
            // After a strike it runs on into the pack, whose other creatures its area strikes meet there.
            if (drew == Drew::Stays)
            {
                run.Pull.WalkLegs[run.Pull.WalkLegIdx].Drawn = true;
                if (!order->Walk.ArrivedMs)
                    order->Walk.ArrivedMs = now ? now : 1;
                order->Walk.Next = uint32(order->Walk.Waypoints.size());
            }
            if (order->State != OrderState::Fired)
            {
                board.SetState(*order, OrderState::Fired, Reason::None, now);
                changed = true;
            }
            return finish(true);
        }
        if (run.Pull.WalkLegIdx < run.Pull.WalkLegs.size() && run.Pull.WalkLegs[run.Pull.WalkLegIdx].Drawn && target->IsInCombat())
        {
            // Drawn: the leg ends on the controller's next step. A chase left over from before the draw goes on only where it wakes nobody.
            // With another pack to draw the puller of a key runs on into the drawn one, whose creatures its area strikes meet there.
            if (!movementOverridden)
            {
                AbstractFollower const* const chase = dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE));
                if (chase && chase->GetTarget() == target)
                    return finish(true);
                if (run.PullRoute.KeyLevel && BotTankTools::HasGatherSweep(tank) && !LastLeg(tank, run) && tank->GetExactDist2d(target) > DRAWN_MEETS_YD
                    && !WayWakes(tank, run, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ())
                    && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_draw"))
                    motion->MoveChase(target);
                else
                    EndWakingChase(tank, run);
            }
            return finish(true);
        }
    }

    // The waypoints first: no attack on the way (the rotation's opener would draw the creature across the walk).
    std::vector<BotPullApproach::Drop> const& drops = BotRouteView::Drops(tank, run);
    auto const dropAhead = [&]() -> BotPullApproach::Drop const*
    {
        return order->Walk.Next < order->Walk.Waypoints.size() ? BotLedgeRules::LandsAt(drops, order->Walk.Waypoints[order->Walk.Next]) : nullptr;
    };
    auto const above = [&](BotPullApproach::Drop const* drop)
    {
        return drop && BotLedgeRules::NextAt(*drop, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ()) != BotLedgeRules::Next::Over;
    };
    while (order->Walk.Next < order->Walk.Waypoints.size() && !above(dropAhead())
        && tank->GetExactDist2d(order->Walk.Waypoints[order->Walk.Next].X, order->Walk.Waypoints[order->Walk.Next].Y)
            <= (order->Walk.MovedIdx == order->Walk.Next && !tank->isMoving() ? WALK_ENDED_YD : WALK_ARRIVE_YD))
        ++order->Walk.Next;
    if (order->Walk.Next < order->Walk.Waypoints.size())
    {
        if (movementOverridden)
            return finish(true);
        BotPullApproach::WalkPoint const& p = order->Walk.Waypoints[order->Walk.Next];
        // Off the edge down to the lower floor.
        if (BotPullApproach::Drop const* const drop = dropAhead(); above(drop))
        {
            if (tank->HasUnitState(UNIT_STATE_JUMPING) || !BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_walk"))
                return finish(true);
            if (tank->IsMounted())
                BotTravelMgr::Dismount(tank);
            if (BotLedgeRules::NextAt(*drop, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ()) == BotLedgeRules::Next::Jump)
                BotRouteView::Jump(tank, run, *drop, "pull");
            else if (!tank->isMoving())
                motion->MovePoint(0, drop->From.X, drop->From.Y, drop->From.Z);
            order->Walk.MovedIdx = UINT32_MAX;
            return finish(true);
        }
        StandArea(tank, run, now);
        // A gather's walk spends the puller's speed and dash abilities and drops its ring on the creatures closing on it:
        // it keeps ahead of the creatures it drew. The walk back to the stand does not: the pack closes there.
        if (run.Pull.WalkGather && !run.Pull.WalkRegroup && GatherRing(tank, run, p.X, p.Y))
            return finish(true);
        bool const nearsDraw = target && !order->Walk.Open && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size()
            && WalksToDraw(tank, run, run.Pull.WalkLegs[run.Pull.WalkLegIdx], target);
        if (run.Pull.WalkGather && !nearsDraw && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_walk") && BotAI::UseGatherWalkAbility(tank, p.X, p.Y, p.Z, run.Pull.WalkRegroup, DrawLeftSec(tank, run), false))
            return finish(true);
        bool const pointing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && tank->isMoving();
        if ((!pointing || order->Walk.MovedIdx != order->Walk.Next) && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_walk"))
        {
            if (!BotPaceOrders::Rides(tank) && (tank->IsMounted() || tank->HasAuraType(SPELL_AURA_MOUNTED)))
                BotTravelMgr::Dismount(tank);
            if (tank->GetVictim() && !tank->IsInCombat())
                tank->AttackStop();
            float x = p.X, y = p.Y, z = p.Z;
            // Lasting ground on the way of a tank that fights nothing is gone round, or waited for at its rim: the escape would lead it out
            // and the walk in again until the ground is gone. The same for one that takes the boss to its fight: that pack lays the ground on its way.
            BotAI* const ai = !tank->IsInCombat() || BringsBoss(run) ? dynamic_cast<BotAI*>(tank->GetAI()) : nullptr;
            // A waypoint the ground covers is passed beside it: that ground has no far side on the way there, so the walk would wait until it is gone.
            if (ai)
            {
                ai->EndOffGround(x, y, z, WALK_OFF_GROUND_YD);
                if (BotGroundWalk::PassesBeside(x != p.X || y != p.Y, tank->GetExactDist2d(x, y), WALK_ENDED_YD))
                {
                    ++order->Walk.Next;
                    return finish(true);
                }
            }
            if (ai && ai->WalkPastGround(x, y, z, "pull_walk", tank->IsInCombat() ? BotAI::GROUND_HOLD_FIGHT_MS : BotAI::GROUND_HOLD_MAX_MS)
                    == BotGroundWalk::GroundLeg::Hold)
            {
                if (tank->isMoving())
                    tank->StopMoving();
                return finish(true);
            }
            motion->MovePoint(0, x, y, z);
            order->Walk.MovedIdx = order->Walk.Next;
        }
        return finish(true);
    }
    if (run.Pull.WalkGather && target && !order->Walk.Open && !target->IsInCombat() && run.Pull.WalkLegIdx < run.Pull.WalkLegs.size()
        && EndsFar(run.Pull.WalkLegs[run.Pull.WalkLegIdx], target, tank) && !WalksOnWithoutTaunt(tank, run, target)
        && !DrawnBeside(tank, run, run.Pull.WalkLegIdx, target))
    {
        if (!order->Walk.ArrivedMs)
            order->Walk.ArrivedMs = now ? now : 1;
        // The way was planned to a point that sees the creature: without sight from where the last waypoint counted as reached, the
        // puller takes the rest of the way.
        if (BotPullApproach::WalkPoint const* const end = order->Walk.Waypoints.empty() ? nullptr : &order->Walk.Waypoints.back();
            end && !movementOverridden && tank->GetExactDist2d(end->X, end->Y) > FAR_END_YD && !tank->IsWithinLOSInMap(target))
        {
            if (!tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_draw"))
                motion->MovePoint(0, end->X, end->Y, end->Z);
            return finish(true);
        }
        if (!movementOverridden && tank->isMoving() && BotAI::MayMoveBot(tank, MoveOwner::Run, "pull_draw"))
        {
            motion->MoveIdle();
            tank->StopMoving();
        }
        return finish(true);
    }
    // The boss is still immune: the puller walks up to it and strikes what follows it meanwhile.
    if (target && BringsBoss(run) && !target->IsInCombat() && target->IsImmuneToPC())
    {
        if (!movementOverridden && BotAI::MayMoveBot(tank, MoveOwner::Run, "boss_draw"))
        {
            if (!tank->IsWithinMeleeRange(target))
                BotSteer::MoveTo(tank, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "boss_wakes");
            else if (tank->isMoving())
            {
                motion->MoveIdle();
                tank->StopMoving();
            }
        }
        return finish(true);
    }

    // A gather leg's walk arrives once the puller stands within its creature's aggro radius: the leg's join bound runs
    // from there, not from the leg's start (the walk to a far pack takes longer than the bound).
    bool const bringsBoss = target && BringsBoss(run);
    if (!order->Walk.ArrivedMs && (((!run.Pull.WalkGather || order->Walk.Open) && !bringsBoss) || !target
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
    // A boss is brought to the party's fight as a gather brings a pack: drawn from range or walked into until it fights.
    if (bringsBoss && !movementOverridden && !target->IsInCombat() && RangedDraw(tank, run, target, run.Pull.WalkLegs[run.Pull.WalkLegIdx], now, true) != Drew::No)
        return finish(true);
    if (order->Walk.Open && !bringsBoss)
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
    // A puller that rides to the creature attacks it once the pace lane has set it on foot.
    bool const rides = BotPaceOrders::Rides(tank);
    if (!rides && (tank->IsMounted() || tank->HasAuraType(SPELL_AURA_MOUNTED)))
        BotTravelMgr::Dismount(tank);
    // Drawn beside it: no strike from range on the way there.
    if (!rides && !movementOverridden && !tank->IsWithinMeleeRange(target) && DrawnBeside(tank, run, run.Pull.WalkLegIdx, target))
    {
        if (tank->GetVictim() == target)
            tank->AttackStop();
        if (BotAI::MayMoveBot(tank, MoveOwner::Run, "chain_gather"))
            BotSteer::MoveTo(tank, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "pull_beside", nullptr, 1.0f);
        return finish(true);
    }
    // A loose creature it takes back from the walk stays its victim meanwhile.
    if (!rides && tank->GetVictim() != target && !(run.Pull.WalkGather && run.Pull.WalkSecureSinceMs))
        tank->Attack(target, true);
    if (movementOverridden)
        return finish(true);
    // A chase stands still while its creature is not the chaser's victim: the rider goes to the creature's place.
    if (BotPaceRules::RidesToPoint(rides, tank->GetVictim() == target))
    {
        if (BotAI::MayMoveBot(tank, MoveOwner::Run, "chain_gather"))
            BotSteer::MoveTo(tank, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "pull_ride", nullptr, RIDE_TARGET_YD);
        return finish(true);
    }
    if (bringsBoss)
    {
        if (BotAI::MayMoveBot(tank, MoveOwner::Run, "boss_draw") && BotAI::UsePullWalkAbility(tank, target))
            return finish(true);
    }
    else if (GatherRing(tank, run, target->GetPositionX(), target->GetPositionY()))
        return finish(true);
    else if (!(run.Pull.WalkLegIdx < run.Pull.WalkLegs.size() && WalksToDraw(tank, run, run.Pull.WalkLegs[run.Pull.WalkLegIdx], target))
        && BotAI::MayMoveBot(tank, MoveOwner::Run, "chain_gather") && (BotAI::UseGatherWalkAbility(tank, target->GetPositionX(),
        target->GetPositionY(), target->GetPositionZ(), run.Pull.WalkRegroup, DrawLeftSec(tank, run), LastLeg(tank, run)) || BotAI::UsePullWalkAbility(tank, target)))
        return finish(true);
    if (BotPullApproach::WalksToPlace(tank->GetVictim() == target))
    {
        if (BotAI::MayMoveBot(tank, MoveOwner::Run, "chain_gather"))
            BotSteer::MoveTo(tank, target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), "pull_takes_back", nullptr, RIDE_TARGET_YD);
        return finish(true);
    }
    bool const chasing = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    AbstractFollower* const chase = chasing ? dynamic_cast<AbstractFollower*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)) : nullptr;
    if ((!chase || chase->GetTarget() != target) && !StandStepping(tank) && BotAI::MayMoveBot(tank, MoveOwner::Run, "chain_gather"))
        motion->MoveChase(target);
    return finish(true);
}

bool BotPullApproachOrders::PetStays(Run const& run, Player const* owner)
{
    return BotPullApproach::PetStaysWithPuller(run.Pull.WalkGather, run.Pull.WalkCollapseMs != 0, owner && owner->GetGUID() == run.Tank);
}

Unit* BotPullApproachOrders::WalkGuard(Player* walker, float x, float y, float z, bool idleOnly)
{
    PathGenerator path(walker);
    if (!path.CalculatePath(x, y, z, false) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_BLANK)))
        return walker;
    Movement::PointsArray const& points = path.GetPath();
    for (auto const& [spawnId, creature] : walker->GetMap()->GetCreatureBySpawnIdStore())
    {
        if (!creature || !creature->IsInWorld() || !creature->IsAlive() || (idleOnly && creature->IsInCombat())
            || !IsFightableHostile(walker, creature))
            continue;
        BotPullApproach::Threat const threat{ creature->GetPositionX(), creature->GetPositionY(),
            AggroRadius(creature, walker) + GUARD_MARGIN_YD, spawnId };
        if (std::hypot(x - threat.X, y - threat.Y) < threat.Radius && std::fabs(creature->GetPositionZ() - z) <= WALK_HEIGHT_YD)
            return creature;
        for (std::size_t i = 0; i + 1 < points.size(); ++i)
            if (std::fabs(creature->GetPositionZ() - points[i].z) <= WALK_HEIGHT_YD
                && BotPullApproach::FirstOnSegment({ points[i].x, points[i].y }, { points[i + 1].x, points[i + 1].y }, { threat }) >= 0)
                return creature;
    }
    return nullptr;
}

Creature* BotPullApproachOrders::RouteGuard(Player* puller, Run& run, float x, float y, float z)
{
    if (!puller)
        return nullptr;
    BotDungeonRoute::Route const* const route = BotPullerOrders::RunRoute(puller, run);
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
