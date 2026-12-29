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

#include "BotWayOrders.h"
#include "BotBurstOrders.h"
#include "BotDefensiveOrders.h"
#include "BotDefensiveValue.h"
#include "BotDungeonMgrInternal.h"
#include "BotEventLog.h"
#include "BotGateOrders.h"
#include "BotGroundWalk.h"
#include "BotGroupEvent.h"
#include "BotInstanceController.h"
#include "BotLedgeRules.h"
#include "BotPassageOrders.h"
#include "BotPerf.h"
#include "BotPlacePlan.h"
#include "BotPrepOrders.h"
#include "BotPullChainOrders.h"
#include "BotPullApproachOrders.h"
#include "BotPullChainRules.h"
#include "BotRecoveryOrders.h"
#include "BotRotationMgr.h"
#include "BotRouteView.h"
#include "BotShelterOrders.h"
#include "BotSteer.h"
#include "BotWayRules.h"
#include "ChaseMovementGenerator.h"
#include "Creature.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Spell.h"
#include "SpellDefines.h"
#include "Group.h"
#include "CombatManager.h"
#include "Timer.h"
#include "WorldSession.h"
#include <algorithm>
#include <cmath>
#include <tuple>

namespace
{
    using Run = BotInstanceController::Run;
    using Member = Run::WayMember;
    using BotWayRules::Body;
    using BotWayRules::Meeting;

    /// How often the run's creatures are read, a member's walk is tested, and a standing member looks for a way again.
    constexpr uint32 READ_MS = 500;
    constexpr uint32 TEST_MS = 200;
    constexpr uint32 HOLD_TEST_MS = 400;
    /// The creatures read lie within this of the member that asks.
    constexpr float READ_YD = 150.0f;
    /// The walk of a patrol is read this far ahead: a member's look of `LOOK_YD` begun after the longest wait asked for (`CLEARS_MAX_SEC`).
    constexpr float PATROL_SEC = 26.0f;
    constexpr float CLEARS_MAX_SEC = 20.0f;
    /// The stretch of it the places of the party count.
    constexpr float SLEEPER_SEC = 15.0f;
    /// A patrol's stretch is laid out for the places of the party in steps of this.
    constexpr float SLEEPER_STEP_YD = 5.0f;
    /// A waypoint is passed within this.
    constexpr float REACHED_YD = 2.0f;
    /// A walk to a waypoint longer than this many times the straight line leads somewhere else.
    constexpr float DETOUR_STRETCH = 1.6f;
    constexpr float DETOUR_SLACK_YD = 4.0f;
    /// The look for a way over a ledge again after this long, and the longest jump over one.
    constexpr uint32 LEDGE_FIND_MS = 1500;
    constexpr uint32 JUMP_MAX_MS = 5000;
    /// One stay of the lane at most, the way round and the waits in it.
    constexpr uint32 OWN_MAX_MS = 15000;

    bool Attacked(Player const* bot)
    {
        return std::any_of(bot->getAttackers().begin(), bot->getAttackers().end(), [&](Unit const* unit)
            { return unit && unit->ToCreature() && unit->IsAlive() && unit->GetVictim() == bot; });
    }

    /// The unit \a bot's chase leads to, null when it walks to a point.
    Unit* ChaseTarget(Player const* bot)
    {
        MovementGenerator const* const active = bot->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
        if (!active || active->GetMovementGeneratorType() != CHASE_MOTION_TYPE)
            return nullptr;
        return static_cast<ChaseMovementGenerator const*>(active)->GetTarget();
    }

    /// Whether the puller \a tank of \a run stands between two pulls: nothing fights it, no walk of a pull is planned, and no creature of the
    /// pack it chose is alive.
    bool RestsTank(Player* tank, BotRunRef const& run)
    {
        return !tank->IsInCombat() && !Attacked(tank) && run->Pull.Walk == Run::PullState::WalkPlanState::None && !run->Chain.ChainGathering
            && !run->Chain.ChainFighting && std::ranges::none_of(run->Pack, [&](ObjectGuid const& guid)
                { Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid); return creature && creature->IsAlive(); });
    }

    /// Whether the puller of \a run waits on the way of a gather for its members or its pack. A hazard's wait has a place of its own.
    bool WaitsOnDraw(Run const& run)
    {
        using BotPullJail::Wait;
        Wait const wait = run.Pull.Jail.Wait;
        return run.Pull.WalkGather && !run.Pull.WalkCollapseMs && wait != Wait::None && wait != Wait::Cover && wait != Wait::Hazard;
    }

    /// Whether the lane leads the puller \a tank of \a run now (`BotWayRules::LeadsPuller`).
    bool LeadsTank(Player* tank, BotRunRef const& run)
    {
        auto const led = run->Way.Members.find(tank->GetGUID());
        ObjectGuid const chased = led != run->Way.Members.end() && led->second.SinceMs ? led->second.Target : ObjectGuid::Empty;
        Unit const* const target = chased.IsEmpty() ? ChaseTarget(tank) : ObjectAccessor::GetUnit(*tank, chased);
        BotWayRules::PullerView view;
        view.Planned = run->Pull.Walk != Run::PullState::WalkPlanState::None || run->Chain.ChainGathering;
        view.Attacked = Attacked(tank);
        view.Chases = target && target->ToCreature() && target->IsAlive() && !target->IsInCombat();
        view.ToGate = BotGateOrders::WalkOf(*run.Controller(), *run, tank) != 0;
        view.Rests = RestsTank(tank, run);
        view.Recovers = BotRecoveryOrders::Owns(tank);
        view.Waits = WaitsOnDraw(*run);
        return BotWayRules::LeadsPuller(view);
    }

    /// The run whose member \a bot is walked by the lane: a living member of a keystone run beside its living tank, not the
    /// member ordered to tag a creature; the tank itself on the walks it is led on.
    BotRunRef RunFor(Player* bot)
    {
        if (!bot || !bot->IsAlive() || !bot->IsInWorld() || !bot->GetMap()->IsDungeon())
            return {};
        BotRunRef entry = BotRunRef::OfBot(bot->GetGUID());
        if (!entry.Member() || !entry || entry->MapId != bot->GetMapId() || !entry->PullRoute.KeyLevel || entry->Wipe || entry->Ending
            || entry->Tank.IsEmpty())
            return {};
        if (entry->Tank == bot->GetGUID())
        {
            if (LeadsTank(bot, entry))
                return entry;
            entry->Way.Members.erase(bot->GetGUID());
            return {};
        }
        Player const* const tank = ObjectAccessor::GetPlayer(*bot, entry->Tank);
        if (!tank || !tank->IsAlive() || BotPullChainOrders::Tagging(bot))
            return {};
        // The passage lane walks its members along the passage; the way to its start is led like any other.
        if (BotPassageOrders::HoldsBot(bot) && !BotPassageOrders::GathersAt(*entry.Controller(), *entry, bot))
            return {};
        return entry;
    }

    /// Where \a creature will be in the next \a sec seconds; one point when it stands.
    BotWayRules::Track PlacesOf(Creature* creature, float sec)
    {
        BotWayRules::Track places;
        if (uint32 const path = BotDungeonDetail::PatrolPathOf(creature))
            places = BotDungeonDetail::PatrolTrackOf(creature, path, sec);
        // A formation's track is its leader's: the creature keeps its place beside it.
        if (places.empty())
            places.push_back({ creature->GetPositionX(), creature->GetPositionY(), 0.0f, creature->GetPositionZ() });
        else
        {
            float const dx = creature->GetPositionX() - places[0].X, dy = creature->GetPositionY() - places[0].Y;
            for (BotPatrolRules::TrackPoint& at : places)
            {
                at.X += dx;
                at.Y += dy;
            }
        }
        return places;
    }

    /// The creatures nobody has pulled round \a bot, read once per `READ_MS` for the run.
    std::vector<Body> const& Bodies(Player* bot, Run& run, uint32 now)
    {
        Run::WayState& way = run.Way;
        if (way.ReadMs && getMSTimeDiff(way.ReadMs, now) < READ_MS && bot->GetExactDist2d(way.ReadX, way.ReadY) < READ_YD / 3.0f)
            return way.Bodies;
        way.ReadMs = now ? now : 1;
        way.ReadX = bot->GetPositionX();
        way.ReadY = bot->GetPositionY();
        way.Bodies.clear();
        bool const corridor = BotRouteView::CorridorOf(run) != nullptr;
        for (Run::RouteViewState::Stander const& stander : BotRouteView::Standers(bot, run))
        {
            uint64 const spawnId = stander.Spawn;
            Creature* const creature = BotRouteView::CreatureOf(bot, stander);
            if (!creature || creature->IsInCombat() || bot->GetExactDist2d(creature) > READ_YD
                || !creature->HasReactState(REACT_AGGRESSIVE) || creature->IsCivilian() || creature->IsNeutralToAll()
                || !BotDungeonDetail::WaitsHostile(bot, creature, BotWayRules::LEAVES_BEFORE_MS))
                continue;
            Body body;
            body.Id = spawnId;
            body.Places = PlacesOf(creature, PATROL_SEC);
            body.ReachYd = BotDungeonDetail::AggroRadius(creature, bot);
            body.Radius = body.ReachYd + body.Margin();
            body.Unplanned = corridor && stander.In == Run::RouteViewState::Place::Unplanned;
            // Nobody wants the fight with such a creature: a wider berth than round one the party comes for.
            if (body.Unplanned && !body.Walks())
                body.Radius += BotCorridorRules::UNPLANNED_MARGIN_YD;
            body.Kept = !body.Walks() && stander.KeepYd > body.Radius;
            body.KeepYd = body.Kept ? stander.KeepYd : body.Radius;
            way.Bodies.push_back(std::move(body));
        }
        return way.Bodies;
    }

    /// \a bodies for a member that goes with the puller of a draw: where the puller passed by unnoticed the member does (`BotWayRules::PassedRadius`),
    /// round a creature on no pull at the wider berth first (`BotWayRules::FollowedRadius`).
    std::vector<Body> PassedBodies(std::vector<Body> bodies, std::vector<Position> const& trail, bool narrow)
    {
        for (Body& body : bodies)
        {
            if (body.Walks())
                continue;
            float passedYd = std::numeric_limits<float>::max();
            // The trail's first point is the gather's stop, where the puller need not have stood.
            for (std::size_t i = 1; i < trail.size(); ++i)
                passedYd = std::min(passedYd, trail[i].GetExactDist2d(body.Places[0].X, body.Places[0].Y));
            body.Radius = body.Unplanned ? BotWayRules::FollowedRadius(body.Radius, BotCorridorRules::UNPLANNED_MARGIN_YD, body.Margin(), passedYd, narrow)
                : BotWayRules::PassedRadius(body.Radius, body.Radius - body.Margin(), passedYd);
        }
        return bodies;
    }

    Creature* CreatureOf(Player* bot, uint64 spawnId)
    {
        auto const range = bot->GetMap()->GetCreatureBySpawnIdStore().equal_range(spawnId);
        for (auto it = range.first; it != range.second; ++it)
            if (Creature* const creature = it->second; creature && creature->IsInWorld() && creature->IsAlive())
                return creature;
        return nullptr;
    }

    /// Whether a place of a walk counts: the creature is still out of combat, not let go, and sees the member there. On the way the guide's corridor marks
    /// (\a marked) a patrol counts by its own reach, without the margin: nobody is turned back from that way for less.
    auto CountsFor(Player* bot, Member const& member, uint32 now, std::vector<BotCorridorRules::Stretch> const& marked = {})
    {
        return [bot, &member, now, marked](Body const& body, BotPatrolRules::TrackPoint const& at, BotWayRules::Step const& step)
        {
            if (std::find(member.LetGo.begin(), member.LetGo.end(), body.Id) != member.LetGo.end() && getMSTimeDiff(member.LetGoMs, now) < BotWayRules::LET_GO_MS)
                return false;
            if (body.Walks() && !marked.empty() && std::hypot(at.X - step.X, at.Y - step.Y) > body.ReachYd + BotWayRules::PASSED_YD
                && BotCorridorRules::OutsideYd(marked, step.X, step.Y) <= BotCorridorRules::SLACK_YD)
                return false;
            Creature const* const creature = CreatureOf(bot, body.Id);
            return creature && !creature->IsInCombat() && bot->GetMap()->isInLineOfSight(bot->GetPhaseShift(), at.X, at.Y, at.Z + 2.0f,
                step.X, step.Y, step.Z + 2.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
        };
    }

    float SpeedOf(Player const* bot)
    {
        return std::max(7.0f, bot->GetSpeed(MOVE_RUN));
    }

    /// What is left of \a bot's running spline.
    std::vector<BotWayRules::Step> SplineLeft(Player const* bot)
    {
        std::vector<BotWayRules::Step> way{ { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() } };
        auto const& points = bot->movespline->GetPathPoints();
        for (std::size_t i = std::size_t(std::max(0, bot->movespline->currentPathIdx())) + 1; i < points.size(); ++i)
            way.push_back({ points[i].x, points[i].y, points[i].z });
        return way;
    }

    /// \a bot's walk to (\a x, \a y, \a z) as `BotSteer` would lead it.
    std::vector<BotWayRules::Step> WalkTo(Player* bot, float x, float y, float z)
    {
        std::vector<BotWayRules::Step> way{ { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() } };
        Movement::PointsArray points;
        if (BotSteer::WalkedPath(bot, x, y, z, points))
            for (G3D::Vector3 const& p : points)
                way.push_back({ p.x, p.y, p.z });
        else
            way.push_back({ x, y, z });
        return way;
    }

    void Row(Player* bot, Run const& run, Member& member, char const* result, Body const* body, Meeting const* meeting)
    {
        // One row per answer about one creature: a way round is walked in many points.
        uint64 const id = body ? body->Id : 0;
        if (member.LogResult == result && member.LogBody == id)
            return;
        member.LogResult = result;
        member.LogBody = id;
        BotEvent ev("Group", "way", "round");
        ev.Bot(bot).By("framework");
        GroupJoinKey(ev, run.Group, run.InstanceId);
        Creature const* const creature = body ? CreatureOf(bot, id) : nullptr;
        ev.Str("result", result).Str("walk", member.Walk).UInt("spawn_id", uint32(id)).UInt("entry", creature ? creature->GetEntry() : 0)
            .Bool("patrol", body && body->Walks()).Real("radius_yd", body ? body->Radius : 0.0f).Real("at_yd", meeting ? meeting->AtYd : 0.0f)
            .Real("creature_yd", creature ? bot->GetExactDist2d(creature) : -1.0f).Real("goal_x", member.GoalX).Real("goal_y", member.GoalY)
            .Real("way_x", member.WayX).Real("way_y", member.WayY).Bool("in_combat", bot->IsInCombat())
            .UInt("ms", getMSTimeDiff(member.SinceMs, getMSTime())).Emit();
    }

    /// The lane gives the bot's feet back; the layer that walked it issues its walk again.
    bool Release(Player* bot, Run const& run, Member& member, char const* result, Body const* body = nullptr)
    {
        Row(bot, run, member, result, body, nullptr);
        std::vector<uint64> letGo = std::move(member.LetGo);
        uint32 const letGoMs = member.LetGoMs, backMs = member.BackMs, outMs = member.OutMs, narrowMs = member.NarrowMs;
        uint32 const ledgeMs = member.LedgeMs, keptMs = member.KeptMs;
        BotWayRules::ShutClock const shut = member.Shut;
        member = Member();
        member.KeptMs = keptMs;
        member.LedgeMs = ledgeMs;
        member.NarrowMs = narrowMs;
        member.Shut = shut;
        member.BackMs = backMs;
        member.OutMs = outMs;
        member.LetGo = std::move(letGo);
        member.LetGoMs = letGoMs;
        BotSteer::Forget(bot->GetGUID());
        return false;
    }

    /// Whether \a member passes the creatures on no pull at the nearer berth now.
    bool PassesNarrow(Member const& member, uint32 now)
    {
        return member.NarrowMs && getMSTimeDiff(member.NarrowMs, now) < BotWayRules::NARROW_MS;
    }

    void Stand(Player* bot)
    {
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != IDLE_MOTION_TYPE)
            bot->GetMotionMaster()->MoveIdle();
        if (bot->isMoving())
            bot->StopMoving();
    }

    /// The tank's walk, a point every few yards.
    void NoteWalked(Run::WayState& way, Player const* tank)
    {
        if (tank->HasUnitState(UNIT_STATE_JUMPING))
            return;
        if (!way.Walked.empty() && tank->GetExactDist2d(way.Walked.back()[0], way.Walked.back()[1]) < BotWayRules::WALKED_STEP_YD)
            return;
        way.Walked.push_back({ tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ() });
        if (way.Walked.size() > BotWayRules::WALKED_POINTS)
        {
            way.Walked.pop_front();
            ++way.WalkedFirst;
        }
    }

    /// Whether \a bot can walk to (\a x, \a y) now without meeting anything, \a lessYd off each radius; its height in \a z.
    bool WalksClear(Player* bot, std::vector<Body> const& bodies, Member const& member, uint32 now, float x, float y, float& z, float lessYd,
        float lookYd = BotWayRules::LOOK_YD)
    {
        z = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, z + 5.0f, true, 20.0f);
        if (!std::isfinite(z) || z <= INVALID_HEIGHT)
            return false;
        PathGenerator path(bot);
        float const maxYd = bot->GetExactDist2d(x, y) * DETOUR_STRETCH + DETOUR_SLACK_YD;
        if (!path.MayReachWithin(x, y, z, maxYd))
            return false;
        path.CalculatePath(x, y, z, false);
        if (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE))
            return false;
        std::vector<BotWayRules::Step> way;
        for (G3D::Vector3 const& p : path.GetPath())
            way.push_back({ p.x, p.y, p.z });
        return BotWayRules::LengthOf(way) <= maxYd
            && BotWayRules::FirstMeeting(way, SpeedOf(bot), bodies, CountsFor(bot, member, now), lessYd, lookYd).Body < 0;
    }

    /// Whether the walk from \a from on to the goal of \a member stays clear of \a blocker over \a lookYd.
    template <typename Counts>
    bool LeadsPast(Player* bot, BotWayRules::Step const& from, Member const& member, Body const& blocker, Counts&& counts, float lookYd)
    {
        PathGenerator path(bot);
        path.CalculatePath(from.X, from.Y, from.Z, member.GoalX, member.GoalY, member.GoalZ, false);
        std::vector<BotWayRules::Step> way;
        for (G3D::Vector3 const& p : path.GetPath())
            way.push_back({ p.x, p.y, p.z });
        return BotWayRules::FirstMeeting(way, SpeedOf(bot), { blocker }, counts, 0.0f, lookYd).Body < 0;
    }

    /// Leads \a bot out of the reach of a creature that waits and is no part of the pull (`BotWayRules::LeavesReach`): it neither stands,
    /// rests nor sets out there. True while it walks out.
    bool WalksOut(BotInstanceController& controller, Player* bot, Run& run, Member& member, std::vector<Body> const& unpulled, uint32 now, bool walking, bool sent)
    {
        if (member.Out)
        {
            if (walking && !Attacked(bot) && bot->GetExactDist2d(member.WayX, member.WayY) > REACHED_YD * 0.5f && getMSTimeDiff(member.SinceMs, now) < OWN_MAX_MS)
                return true;
            return Release(bot, run, member, "out");
        }
        if (member.OutMs && getMSTimeDiff(member.OutMs, now) < BotWayRules::OUT_AGAIN_MS)
            return false;
        auto const counts = CountsFor(bot, member, now);
        BotWayRules::Step const here{ bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() };
        int32 const in = BotWayRules::InReachOf(unpulled, here, [&](Body const& body, BotPatrolRules::TrackPoint const& at, BotWayRules::Step const& step)
        {
            // The pack the run pulls, and the boss a countdown runs for, are walked up to.
            Creature const* const creature = CreatureOf(bot, body.Id);
            return creature && std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) == run.Pack.end()
                && !BotPrepOrders::PrePullNames(controller, run, creature->GetGUID()) && counts(body, at, step);
        });
        bool const walksInto = in >= 0 && walking && BotWayRules::FirstMeeting(SplineLeft(bot), SpeedOf(bot), unpulled, counts).Body >= 0;
        if (!BotWayRules::LeavesReach(in >= 0, bot->IsInCombat() || Attacked(bot), sent || BotShelterOrders::EntersNow(bot), !walking, walksInto))
            return false;
        for (BotWayRules::Step const& end : BotWayRules::WaysOut(unpulled, here))
            if (float z = end.Z; WalksClear(bot, unpulled, member, now, end.X, end.Y, z, 0.5f))
            {
                uint32 const narrowMs = member.NarrowMs;
                member = Member();
                member.NarrowMs = narrowMs;
                member.SinceMs = member.OutMs = now ? now : 1;
                member.Out = true;
                member.Walk = walking ? "point" : "stand";
                member.GoalX = member.WayX = end.X;
                member.GoalY = member.WayY = end.Y;
                member.GoalZ = z;
                BotSteer::MoveTo(bot, end.X, end.Y, z, "way_out");
                member.SplineId = bot->movespline->GetId();
                Row(bot, run, member, "way_out", &unpulled[in], nullptr);
                return true;
            }
        return false;
    }
}

namespace
{
    /// Leads \a bot to its walk's goal along the corridor, round every one of \a bodies that stands. False when no way inside is free.
    bool AlongCorridor(Player* bot, Run& run, Member& member, std::vector<Body> const& bodies, uint32 now, bool overLedge = false)
    {
        std::vector<BotPullApproach::Threat> stand;
        for (Body const& body : bodies)
            if (float const yd = bot->GetExactDist2d(body.Places[0].X, body.Places[0].Y); !body.Walks()
                && std::min(std::fabs(body.Places[0].Z - bot->GetPositionZ()), std::fabs(body.Places[0].Z - member.GoalZ)) <= BotWayRules::FLOOR_YD)
                stand.push_back({ body.Places[0].X, body.Places[0].Y, std::min(body.Radius, std::max(0.0f, yd - 0.1f)), body.Id });
        BotPullApproach::RoundWay round = BotPullApproachOrders::CorridorRound(bot, run, { member.GoalX, member.GoalY, member.GoalZ }, stand);
        std::vector<BotPullApproach::Drop> const& drops = BotRouteView::Drops(bot, run);
        auto const lands = [&](BotPullApproach::WalkPoint const& point) { return BotLedgeRules::LandsAt(drops, point) != nullptr; };
        if (!round.Found || (overLedge && std::ranges::none_of(round.Waypoints, lands)))
            return false;
        while (!round.Waypoints.empty() && !lands(round.Waypoints.front()) && bot->GetExactDist2d(round.Waypoints.front().X, round.Waypoints.front().Y) <= REACHED_YD)
            round.Waypoints.erase(round.Waypoints.begin());
        if (round.Waypoints.empty())
            return false;
        BotPullApproach::WalkPoint const next = round.Waypoints.front();
        if (!member.SinceMs)
            member.SinceMs = now ? now : 1;
        member.FloorMs = now ? now : 1;
        member.HoldMs = 0;
        member.WayX = next.X;
        member.WayY = next.Y;
        member.LessYd = 0.5f;
        member.Holds = false;
        // It stands at the edge already: the landing is next.
        if (lands(next))
        {
            member.Floor = round.Waypoints;
            member.WayX = bot->GetPositionX();
            member.WayY = bot->GetPositionY();
        }
        else
        {
            member.Floor.assign(round.Waypoints.begin() + 1, round.Waypoints.end());
            BotSteer::MoveTo(bot, next.X, next.Y, next.Z, "way_corridor");
        }
        member.SplineId = bot->movespline->GetId();
        return true;
    }

    /// Whether the way \a bot is led on holds a jump still to come.
    bool LedOverLedge(Player* bot, Run& run, Member const& member)
    {
        std::vector<BotPullApproach::Drop> const& drops = BotRouteView::Drops(bot, run);
        return std::ranges::any_of(member.Floor, [&](BotPullApproach::WalkPoint const& point) { return BotLedgeRules::LandsAt(drops, point) != nullptr; });
    }

    /// Leads \a bot over a ledge of the corridor where its walk under way takes the floor's own far longer way down, or one past creatures nobody
    /// has pulled. False where it goes on as it walks.
    bool OverLedge(Player* bot, Run& run, Member& member, std::vector<Body> const& bodies, uint64 errand, uint32 now)
    {
        std::vector<BotPullApproach::Drop> const& drops = BotRouteView::Drops(bot, run);
        if (drops.empty() || (member.LedgeMs && getMSTimeDiff(member.LedgeMs, now) < LEDGE_FIND_MS))
            return false;
        // One that is led already walks to a point of the lane: its goal is the walk's it was led from.
        bool const led = member.SinceMs != 0;
        std::vector<BotWayRules::Step> const way = SplineLeft(bot);
        Unit const* const chased = led ? nullptr : ChaseTarget(bot);
        if (!led && way.empty())
            return false;
        BotPullApproach::WalkPoint goal{ member.GoalX, member.GoalY, member.GoalZ };
        if (!led)
        {
            goal = { way.back().X, way.back().Y, way.back().Z };
            if (!chased)
                BotSteer::GetWalkTarget(bot->GetGUID(), bot->movespline->FinalDestination(), goal.X, goal.Y, goal.Z);
        }
        // Near none of them its own way is not worth a look.
        if (std::ranges::none_of(drops, [&](BotPullApproach::Drop const& drop)
            { return BotLedgeRules::Leads(drop, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), goal, true); }))
            return false;
        member.LedgeMs = now ? now : 1;
        PathGenerator path(bot);
        path.CalculatePath(goal.X, goal.Y, goal.Z, false);
        float const ownYd = BotSteer::CompleteWalkYards(path, { goal.X, goal.Y, goal.Z });
        std::vector<BotWayRules::Step> own;
        for (G3D::Vector3 const& p : path.GetPath())
            own.push_back({ p.x, p.y, p.z });
        bool const shut = BotWayRules::FirstMeeting(own, SpeedOf(bot), bodies, CountsFor(bot, member, now), 0.0f, BotWayRules::WALKED_LOOK_YD).Body >= 0;
        if (std::ranges::none_of(drops, [&](BotPullApproach::Drop const& drop)
            {
                return BotLedgeRules::Leads(drop, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ(), goal, shut)
                    && BotLedgeRules::Takes(BotLedgeRules::OverYd(drop, bot->GetPositionX(), bot->GetPositionY(), goal), ownYd, shut);
            }))
            return false;
        if (!led)
        {
            member.Errand = errand;
            member.Target = chased ? chased->GetGUID() : ObjectGuid::Empty;
            member.Walk = chased ? "chase" : "point";
            std::tie(member.GoalX, member.GoalY, member.GoalZ) = std::tie(goal.X, goal.Y, goal.Z);
        }
        if (!AlongCorridor(bot, run, member, bodies, now, true))
            return false;
        Row(bot, run, member, "ledge", nullptr, nullptr);
        return true;
    }

    /// Between two pulls and on an errand the puller's walk is led along the corridor: its walk under way leaves it, and there is a way inside.
    bool LeadsAlongCorridor(Player* bot, Run& run, Member& member, std::vector<Body> const& bodies, uint64 errand, uint32 now)
    {
        Run::RouteViewState& view = run.RouteView;
        std::vector<BotCorridorRules::Stretch> const stretches = BotRouteView::StretchesTo(run, 0);
        if (stretches.empty() || (view.LedMs && getMSTimeDiff(view.LedMs, now) < BotWayRules::FLOOR_FIND_MS))
            return false;
        std::vector<BotWayRules::Step> const way = SplineLeft(bot);
        BotWayRules::Step goal = way.back();
        BotSteer::GetWalkTarget(bot->GetGUID(), bot->movespline->FinalDestination(), goal.X, goal.Y, goal.Z);
        float const lookYd = std::min(BotWayRules::LengthOf(way), BotWayRules::LOOK_YD);
        bool leaves = false;
        for (float yd = BotWayRules::STEP_YD; yd < lookYd && !leaves; yd += BotWayRules::STEP_YD)
        {
            BotWayRules::Step const at = BotWayRules::AlongWay(way, yd);
            leaves = std::hypot(at.X - goal.X, at.Y - goal.Y) > BotCorridorRules::END_YD
                && BotCorridorRules::OutsideYd(stretches, at.X, at.Y) > BotCorridorRules::LEFT_YD;
        }
        if (!leaves)
            return false;
        view.LedMs = now ? now : 1;
        member.Errand = errand;
        member.Target = ObjectGuid::Empty;
        member.Walk = "point";
        std::tie(member.GoalX, member.GoalY, member.GoalZ) = std::tie(goal.X, goal.Y, goal.Z);
        if (!AlongCorridor(bot, run, member, bodies, now))
        {
            view.NoWayMs = now ? now : 1;
            return false;
        }
        Row(bot, run, member, "corridor", nullptr, nullptr);
        return true;
    }
}

bool BotWayOrders::WaitsForMembers(Player* tank, Run& run)
{
    uint32 const now = getMSTime();
    Run::RouteViewState& view = run.RouteView;
    bool const held = HeldByPatrol(tank, run);
    if (!held)
    {
        view.MembersMs = 0;
        return false;
    }
    if (!view.MembersMs)
        view.MembersMs = now ? now : 1;
    bool const healerAway = std::ranges::any_of(run.Way.Members, [&](auto const& entry)
    {
        Player* const healer = entry.second.SinceMs || entry.second.BackMs ? ObjectAccessor::GetPlayer(*tank, entry.first) : nullptr;
        return healer && healer->IsAlive() && sBotRotationMgr->IsPartyHealer(healer) && healer->GetExactDist(tank) > sBotRotationMgr->HealRange(healer);
    });
    return BotCorridorRules::WaitsForMembers(held, tank->IsInCombat(), getMSTimeDiff(view.MembersMs, now), healerAway);
}

namespace
{
    /// Whether \a member of \a tank's party waits for a patrol on its way, or stepped back from one a moment ago.
    bool HeldMember(Player* tank, Run const& run, ObjectGuid guid, Member const& member, bool healerOnly)
    {
        Player const* const living = guid == run.Tank ? nullptr : ObjectAccessor::GetPlayer(*tank, guid);
        return living && living->IsAlive() && !member.Errand && ((member.BackMs && getMSTimeDiff(member.BackMs, getMSTime()) < BotWayRules::BACK_MS)
            || (member.SinceMs && member.Holds && member.ByPatrol)) && (!healerOnly || sBotRotationMgr->IsPartyHealer(living));
    }
}

bool BotWayOrders::HeldByPatrol(Player* tank, Run const& run)
{
    return std::ranges::any_of(run.Way.Members, [&](auto const& entry) { return HeldMember(tank, run, entry.first, entry.second, false); });
}

bool BotWayOrders::HealerHeld(Player* tank, Run const& run)
{
    return std::ranges::any_of(run.Way.Members, [&](auto const& entry) { return HeldMember(tank, run, entry.first, entry.second, true); });
}

bool BotWayOrders::Leads(Run const& run, ObjectGuid member)
{
    auto const led = run.Way.Members.find(member);
    return led != run.Way.Members.end() && led->second.SinceMs != 0;
}

bool BotWayOrders::InPocket(Player* bot)
{
    BotRunRef const entry = RunFor(bot);
    if (!entry)
        return false;
    auto const led = entry->Way.Members.find(bot->GetGUID());
    return led != entry->Way.Members.end() && led->second.SinceMs && led->second.Holds && led->second.Pocket && !led->second.Errand;
}

bool BotWayOrders::Owns(Player* bot)
{
    BotRunRef const entry = RunFor(bot);
    if (!entry)
        return false;
    Run& run = *entry;
    uint32 const now = getMSTime();
    if (Player const* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank))
        NoteWalked(run.Way, tank);
    Member& member = run.Way.Members[bot->GetGUID()];
    bool const own = member.SinceMs != 0;
    // Over the edge the lane keeps the member's feet until it has landed; the walk it was led from is issued again there.
    if (member.JumpMs)
    {
        if (bot->HasUnitState(UNIT_STATE_JUMPING) && getMSTimeDiff(member.JumpMs, now) < JUMP_MAX_MS)
            return true;
        return Release(bot, run, member, "landed");
    }
    // Under a passage's concealment the creatures beside the way do not notice the member: it keeps to the way.
    if (BotPassageOrders::CastUncovers(bot))
        return own ? Release(bot, run, member, "concealed") : false;
    if (bot->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING | UNIT_STATE_JUMPING | UNIT_STATE_CHARGING)
        || bot->IsFalling() || bot->GetTransport() || bot->GetVehicle())
        return own ? Release(bot, run, member, "moved") : false;
    // An errand given, changed or withdrawn (`BotGateOrders`) makes the goal of the walk the lane leads another one.
    bool const puller = run.Tank == bot->GetGUID();
    bool const waitsOnDraw = puller && WaitsOnDraw(run);
    uint64 const errand = puller ? BotGateOrders::WalkOf(*entry.Controller(), run, bot) : BotGateOrders::ErrandOf(*entry.Controller(), run, bot);
    if (own && errand != member.Errand)
        return Release(bot, run, member, "errand");
    // A walk led round creatures before the instance hazard came near gives way to the shelter.
    if (own && member.Target.IsEmpty() && BotShelterOrders::LeadsPast(bot, member.GoalX, member.GoalY))
        return Release(bot, run, member, "shelter");

    std::vector<Position> const* const followed = puller ? nullptr : BotPullChainOrders::FollowedTrail(bot->GetGUID(), run);
    bool const walking = bot->movespline->Initialized() && !bot->movespline->Finalized() && !bot->movespline->isParabolic();
    if ((!own || member.Out || member.Holds) && getMSTimeDiff(member.OutTestMs, now) >= TEST_MS)
    {
        member.OutTestMs = now;
        std::vector<Body> const& round = Bodies(bot, run, now);
        if (WalksOut(*entry.Controller(), bot, run, member, followed ? PassedBodies(round, *followed, PassesNarrow(member, now))
            : PassesNarrow(member, now) ? BotWayRules::Narrowed(round, BotCorridorRules::UNPLANNED_MARGIN_YD) : round, now, walking, errand != 0))
            return true;
        if (own && !member.SinceMs)
            return false;
    }
    else if (member.Out)
        return true;
    // Between two pulls the puller is led out of such a reach alone.
    if (puller && !LeadsTank(bot, entry))
        return own ? Release(bot, run, member, "rests") : false;
    if (!own)
    {
        if (!walking || (member.SplineId == bot->movespline->GetId() && getMSTimeDiff(member.TestMs, now) < TEST_MS))
            return false;
    }
    else if (getMSTimeDiff(member.TestMs, now) < (walking ? TEST_MS : HOLD_TEST_MS) && (walking || member.Holds))
        return true;
    member.TestMs = now ? now : 1;
    member.SplineId = bot->movespline->GetId();

    BotPerf::Scope const scope(BotPerf::Id::MemberWay);
    std::vector<Body> const& unpulled = Bodies(bot, run, now);
    // The puller walks to its pull on purpose: the pack, the creature it chases and the formation that comes with it are no obstacle.
    std::vector<Body> others;
    if (puller)
    {
        Unit* const goal = own ? ObjectAccessor::GetUnit(*bot, member.Target) : ChaseTarget(bot);
        Creature* const chased = goal ? goal->ToCreature() : nullptr;
        std::copy_if(unpulled.begin(), unpulled.end(), std::back_inserter(others), [&](Body const& body)
        {
            Creature* const creature = CreatureOf(bot, body.Id);
            return creature && creature != chased && !(chased && chased->GetFormation() && creature->GetFormation() == chased->GetFormation())
                && std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) == run.Pack.end();
        });
        // Nor is a creature that stands round the place an errand leads to, which the choice of that place counted: the walk still goes round
        // the others. Between two pulls it is led round what stands; a patrol is the pull's to wait for.
        if (errand && !goal)
        {
            BotWayRules::Step to{ member.GoalX, member.GoalY, member.GoalZ };
            if (!own)
            {
                G3D::Vector3 const end = bot->movespline->FinalDestination();
                to = { end.x, end.y, end.z };
                BotSteer::GetWalkTarget(bot->GetGUID(), end, to.X, to.Y, to.Z);
            }
            std::erase_if(others, [&](Body const& body)
                { return !body.Walks() && std::hypot(body.Places[0].X - to.X, body.Places[0].Y - to.Y) < body.Radius; });
        }
        else if (!errand && !goal && !waitsOnDraw)
            std::erase_if(others, [](Body const& body) { return body.Walks(); });
        // The yards kept hold for a walk past; one that leads nearer than that is led round the creature's own reach.
        BotWayRules::Step end{ member.GoalX, member.GoalY, member.GoalZ };
        if (goal)
            end = { goal->GetPositionX(), goal->GetPositionY(), goal->GetPositionZ() };
        else if (!own)
        {
            G3D::Vector3 const last = bot->movespline->FinalDestination();
            end = { last.x, last.y, last.z };
            BotSteer::GetWalkTarget(bot->GetGUID(), last, end.X, end.Y, end.Z);
        }
        bool const keeps = BotWayRules::KeepsYards(member.KeptMs != 0, getMSTimeDiff(member.KeptMs, now));
        for (Body& body : others)
        {
            body.Kept = body.Kept && keeps && std::hypot(body.Places[0].X - end.X, body.Places[0].Y - end.Y) >= body.KeepYd;
            if (body.Kept)
                body.Radius = body.KeepYd;
        }
        if (!errand && !goal && !waitsOnDraw && WaitsForMembers(bot, run))
        {
            Stand(bot);
            return true;
        }
        if (!own && !goal && !waitsOnDraw && LeadsAlongCorridor(bot, run, member, others, errand, now))
            return true;
    }
    bool const narrow = !puller && PassesNarrow(member, now);
    if (followed)
        others = PassedBodies(unpulled, *followed, narrow);
    else if (narrow)
        others = BotWayRules::Narrowed(unpulled, BotCorridorRules::UNPLANNED_MARGIN_YD);
    if (narrow && BotWayRules::PassesClose(member.Shut.ForMs(now)))
        for (Body& body : others)
            if (body.Unplanned && !body.Walks())
                body.Radius = std::min(body.Radius, body.ReachYd + BotWayRules::PASSED_YD);
    std::vector<Body> const& bodies = puller || followed || narrow ? others : unpulled;
    // One led round a creature on the upper floor goes over the edge as soon as that is a way.
    if ((!own || !LedOverLedge(bot, run, member)) && OverLedge(bot, run, member, bodies, errand, now))
        return true;
    if (bodies.empty())
        return own ? Release(bot, run, member, "clear") : false;
    auto const counts = CountsFor(bot, member, now, puller ? std::vector<BotCorridorRules::Stretch>() : BotRouteView::StretchesTo(run, 0));
    float const speed = SpeedOf(bot);

    std::vector<BotWayRules::Step> way;
    if (!own)
    {
        way = SplineLeft(bot);
        if (BotWayRules::FirstMeeting(way, speed, bodies, counts).Body < 0)
            return false;
        Unit const* const chased = ChaseTarget(bot);
        member.Errand = errand;
        // A steered walk is given in legs: its goal is where it leads, not the end of the leg under way.
        std::tie(member.GoalX, member.GoalY, member.GoalZ) = std::tie(way.back().X, way.back().Y, way.back().Z);
        if (!chased)
            BotSteer::GetWalkTarget(bot->GetGUID(), bot->movespline->FinalDestination(), member.GoalX, member.GoalY, member.GoalZ);
        member.Target = chased ? chased->GetGUID() : ObjectGuid::Empty;
        member.Walk = chased ? "chase" : "point";
    }
    else
    {
        if (!member.Target.IsEmpty())
        {
            Unit const* const chased = ObjectAccessor::GetUnit(*bot, member.Target);
            if (!chased || !chased->IsAlive())
                return Release(bot, run, member, "target_gone");
            member.GoalX = chased->GetPositionX();
            member.GoalY = chased->GetPositionY();
            member.GoalZ = chased->GetPositionZ();
        }
        // On its way to a waypoint that stays clear.
        if (!member.Holds && walking && bot->GetExactDist2d(member.WayX, member.WayY) > REACHED_YD
            && BotWayRules::FirstMeeting(SplineLeft(bot), speed, bodies, counts, member.LessYd).Body < 0)
            return true;
        // The next point of the way over the floor: it leads away from the goal first, so the walk there is not looked at before its end.
        while (!member.Floor.empty() && getMSTimeDiff(member.FloorMs, now) < BotWayRules::WALKED_MAX_MS)
        {
            BotPullApproach::WalkPoint const next = member.Floor.front();
            if (BotPullApproach::Drop const* const drop = BotLedgeRules::LandsAt(BotRouteView::Drops(bot, run), next))
            {
                BotLedgeRules::Next const step = BotLedgeRules::NextAt(*drop, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
                if (step == BotLedgeRules::Next::Jump && BotRouteView::Jump(bot, run, *drop, member.Walk))
                {
                    member.JumpMs = now ? now : 1;
                    return true;
                }
                if (step != BotLedgeRules::Next::Over)
                    break;
            }
            member.Floor.erase(member.Floor.begin());
            if (bot->GetExactDist2d(next.X, next.Y) <= REACHED_YD)
                continue;
            float z = next.Z;
            if (!WalksClear(bot, bodies, member, now, next.X, next.Y, z, 0.5f))
                break;
            member.WayX = next.X;
            member.WayY = next.Y;
            member.LessYd = 0.5f;
            BotSteer::MoveTo(bot, next.X, next.Y, z, "way_floor");
            member.SplineId = bot->movespline->GetId();
            return true;
        }
        member.Floor.clear();
        if (getMSTimeDiff(member.SinceMs, now) >= (member.FloorMs || member.WalkedAt || member.HoldMs ? BotWayRules::WALKED_MAX_MS : OWN_MAX_MS))
        {
            if (puller && std::any_of(bodies.begin(), bodies.end(), [](Body const& body) { return body.Kept; }))
                member.KeptMs = now ? now : 1;
            return Release(bot, run, member, "too_long");
        }
    }
    // The next point of the puller's trail lies in the reach of a creature that stands: it goes on to the trail's first one past it.
    bool past = false;
    if (followed && member.Target.IsEmpty() && !member.WalkedAt && !errand)
    {
        std::vector<BotWayRules::Step> trail;
        for (std::size_t i = 0; i < followed->size() && i <= run.Chain.FollowIdx; ++i)
            trail.push_back({ (*followed)[i].GetPositionX(), (*followed)[i].GetPositionY(), (*followed)[i].GetPositionZ() });
        if (int32 const next = BotWayRules::PastReach(trail, { member.GoalX, member.GoalY, member.GoalZ }, bodies, counts); next >= 0)
        {
            std::tie(member.GoalX, member.GoalY, member.GoalZ) = std::tie(trail[next].X, trail[next].Y, trail[next].Z);
            past = true;
        }
    }
    // The whole walk from here: what it meets, each where it is met.
    if (own || past)
        way = WalkTo(bot, member.GoalX, member.GoalY, member.GoalZ);
    // Up the tank's walk the whole way must be clear: a way that ends before the same creatures leads it there again.
    float const lookYd = member.WalkedAt ? BotWayRules::WALKED_LOOK_YD : BotWayRules::LOOK_YD;
    Meeting const first = BotWayRules::FirstMeeting(way, speed, bodies, counts, 0.0f, lookYd);
    auto const attacked = [&] { return Attacked(bot); };
    // The healer weighs each member that fights out of its reach, the tank among them.
    bool needed = false;
    if (Group* const group = puller || !sBotRotationMgr->IsPartyHealer(bot) ? nullptr : bot->GetGroup(); group && first.Body >= 0 && bodies[first.Body].Walks())
    {
        float const healYd = sBotRotationMgr->HealRange(bot);
        float clearsSec = -1.0f;
        for (GroupReference const& reference : group->GetMembers())
        {
            Player* const member = reference.GetSource();
            if (needed || !member || member == bot || !member->IsAlive() || member->GetMap() != bot->GetMap() || !Attacked(member))
                continue;
            float const memberYd = bot->GetExactDist(member);
            if (memberYd <= healYd)
                continue;
            if (clearsSec < 0.0f)
                if (clearsSec = BotWayRules::ClearsSec(way, speed, bodies, counts, CLEARS_MAX_SEC); clearsSec < 0.0f)
                    clearsSec = CLEARS_MAX_SEC;
            needed = BotWayRules::PassesPatrol(true, true, memberYd, healYd, member->GetHealthPct(),
                BotWayRules::LastsSec(member->GetHealthPct(), BotDefensiveOrders::LostPctOf(member), BotDefensiveValue::LOST_MS / 1000.0f),
                clearsSec + (memberYd - healYd) / speed);
        }
    }
    // A member that waits is away from the pack its tank fights: it walks round the patrol instead.
    if (own && !needed && (first.Body < 0 || bodies[first.Body].Walks()) && !attacked() && !BotBurstOrders::PackStands(*entry.Controller(), run.Group)
        && BotWayRules::WaitsForPatrol(member.BackMs != 0, getMSTimeDiff(member.BackMs, now), bodies,
            { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() }, { member.GoalX, member.GoalY, member.GoalZ }))
    {
        if (!member.HoldMs)
            member.HoldMs = now ? now : 1;
        member.Holds = true;
        member.ByPatrol = true;
        member.WayX = bot->GetPositionX();
        member.WayY = bot->GetPositionY();
        Stand(bot);
        Row(bot, run, member, "patrol_ahead", first.Body < 0 ? nullptr : &bodies[first.Body], first.Body < 0 ? nullptr : &first);
        return true;
    }
    if (first.Body < 0 && past)
    {
        if (!own)
            member.SinceMs = now ? now : 1;
        member.WayX = member.GoalX;
        member.WayY = member.GoalY;
        member.LessYd = 0.0f;
        member.Holds = false;
        member.HoldMs = 0;
        BotSteer::MoveTo(bot, member.GoalX, member.GoalY, member.GoalZ, "way_past");
        member.SplineId = bot->movespline->GetId();
        Row(bot, run, member, "past", nullptr, nullptr);
        return true;
    }
    if (first.Body < 0)
        return Release(bot, run, member, "clear");
    std::vector<Body> rest = bodies;
    std::vector<BotPullApproach::Threat> met, beside;
    for (Meeting next = first; next.Body >= 0; next = BotWayRules::FirstMeeting(way, speed, rest, counts, 0.0f, lookYd))
    {
        met.push_back({ next.Place.X, next.Place.Y, rest[next.Body].Radius, rest[next.Body].Id });
        rest.erase(rest.begin() + next.Body);
    }
    for (Body const& body : rest)
        if (!body.Walks() && std::fabs(body.Places[0].Z - bot->GetPositionZ()) <= BotWayRules::FLOOR_YD)
            beside.push_back({ body.Places[0].X, body.Places[0].Y, body.Radius, body.Id });
    Body const& blocker = bodies[first.Body];

    // The end of the walk lies in reach of a creature that stands there: a chase's stand is the melee gate's to choose, and a
    // shelter from a hazard about to start is entered.
    bool const into = std::any_of(met.begin(), met.end(), [&](BotPullApproach::Threat const& t)
        { return std::hypot(way.back().X - t.X, way.back().Y - t.Y) < t.Radius; });
    if (into && (!member.Target.IsEmpty() || BotShelterOrders::EntersNow(bot)))
        return own ? Release(bot, run, member, "into", &blocker) : false;
    if (!own)
        member.SinceMs = now ? now : 1;

    auto const walk = [&](char const* result, float x, float y, float z, float lessYd)
    {
        member.WayX = x;
        member.WayY = y;
        member.Holds = false;
        member.HoldMs = 0;
        member.LessYd = lessYd;
        BotSteer::MoveTo(bot, x, y, z, "way_round");
        member.SplineId = bot->movespline->GetId();
        Row(bot, run, member, result, &blocker, &first);
        return true;
    };
    auto const goesOn = [&](float x, float y, float z)
    {
        return needed || BotWayRules::GoesOn(member.BackMs != 0, getMSTimeDiff(member.BackMs, now), bodies, { x, y, z });
    };
    std::vector<BotPullApproach::Point> const rounds = member.WalkedAt ? std::vector<BotPullApproach::Point>()
        : BotWayRules::RoundPoints(way, met, beside, REACHED_YD);
    for (BotPullApproach::Point const& p : rounds)
        if (float z = bot->GetPositionZ(); !BotWayRules::LeadsBack(member.Left, p) && WalksClear(bot, bodies, member, now, p.first, p.second, z, 0.5f)
            && goesOn(p.first, p.second, z))
        {
            member.Left.emplace_back(bot->GetPositionX(), bot->GetPositionY());
            return walk("round", p.first, p.second, z, 0.5f);
        }
    // The tank walked its trail and woke nothing: the newest point of it the member reaches, nearer the walk's end than here.
    uint32 tried = 0;
    float const hereYd = bot->GetExactDist2d(member.GoalX, member.GoalY);
    for (auto it = run.Trail.rbegin(); it != run.Trail.rend() && tried < 4; ++it)
    {
        float const yd = bot->GetExactDist2d((*it)[0], (*it)[1]);
        if (yd <= REACHED_YD || yd > 40.0f || std::hypot((*it)[0] - member.GoalX, (*it)[1] - member.GoalY) > hereYd - REACHED_YD)
            continue;
        ++tried;
        if (float z = (*it)[2]; WalksClear(bot, bodies, member, now, (*it)[0], (*it)[1], z, BotWayRules::MARGIN_YD) && goesOn((*it)[0], (*it)[1], z)
            && LeadsPast(bot, { (*it)[0], (*it)[1], z }, member, blocker, counts, BotWayRules::TrailLookYd(yd, first.AtYd)))
            return walk("trail", (*it)[0], (*it)[1], z, BotWayRules::MARGIN_YD);
    }
    // Nor does the tank's trail lead past it at the wider berth: the walk is issued again and looked at with the nearer one.
    if (!puller && !narrow && blocker.Unplanned && !blocker.Walks() && first.AtYd <= BotWayRules::HOLD_YD)
    {
        member.NarrowMs = now ? now : 1;
        return Release(bot, run, member, "narrow", &blocker);
    }
    // An errand's walk that only touches the edge of the nearer berth goes on: the creature notices the member nearer than that.
    if (errand && narrow && !into && !member.WalkedAt && !blocker.Walks() && !BotWayRules::LeadsBack(member.Left, { member.GoalX, member.GoalY })
        && BotWayRules::FirstMeeting(way, speed, bodies, counts, BotWayRules::GRAZE_YD, lookYd).Body < 0)
        return walk("graze", member.GoalX, member.GoalY, member.GoalZ, BotWayRules::GRAZE_YD);
    // The way over the floor round every creature that stands: it leads out of a pocket no single point leads out of.
    if (!into && !member.WalkedAt && !blocker.Walks() && (puller || first.AtYd <= BotWayRules::HOLD_YD)
        && (!member.FloorMs || getMSTimeDiff(member.FloorMs, now) >= (member.Pocket ? BotWayRules::FLOOR_POCKET_MS : BotWayRules::FLOOR_FIND_MS)))
    {
        member.FloorMs = now ? now : 1;
        BotPullApproach::Point const from{ bot->GetPositionX(), bot->GetPositionY() };
        std::vector<BotPullApproach::Threat> stand;
        for (Body const& body : bodies)
            if (float const yd = std::hypot(body.Places[0].X - from.first, body.Places[0].Y - from.second); !body.Walks()
                && std::fabs(body.Places[0].Z - bot->GetPositionZ()) <= BotWayRules::FLOOR_YD
                && std::find(member.LetGo.begin(), member.LetGo.end(), body.Id) == member.LetGo.end())
                stand.push_back({ body.Places[0].X, body.Places[0].Y, std::min(body.Radius, std::max(0.0f, yd - 0.1f)), body.Id });
        BotPullApproach::RoundWay round = BotPullApproachOrders::FloorRound(bot, { member.GoalX, member.GoalY }, stand);
        member.Pocket = !round.Found;
        while (!round.Waypoints.empty() && bot->GetExactDist2d(round.Waypoints.front().X, round.Waypoints.front().Y) <= REACHED_YD)
            round.Waypoints.erase(round.Waypoints.begin());
        if (round.Found && !round.Waypoints.empty())
            if (float z = round.Waypoints.front().Z; WalksClear(bot, bodies, member, now, round.Waypoints.front().X, round.Waypoints.front().Y, z, 0.5f))
            {
                member.Floor.assign(round.Waypoints.begin() + 1, round.Waypoints.end());
                member.Left.push_back(from);
                return walk("floor", round.Waypoints.front().X, round.Waypoints.front().Y, z, 0.5f);
            }
    }
    // The way the party came: along the corridor round every creature that stands.
    // An errand's place beside such a creature is walked to: its choice counted that.
    bool const mayPass = (into && errand) || BotCorridorRules::MayWalkThrough(blocker.Unplanned, puller, blocker.Kept);
    if (!mayPass && !blocker.Walks() && getMSTimeDiff(member.CorridorMs, now) >= BotWayRules::FLOOR_FIND_MS)
    {
        member.CorridorMs = now ? now : 1;
        if (AlongCorridor(bot, run, member, bodies, now))
        {
            Row(bot, run, member, "corridor", &blocker, &first);
            return true;
        }
    }
    auto const letGo = [&]
    {
        // Every creature on the way: one of a pair let go alone, the other holds it again.
        member.LetGo.clear();
        for (BotPullApproach::Threat const& t : met)
            member.LetGo.push_back(t.Id);
        member.LetGoMs = now ? now : 1;
        member.Shut = BotWayRules::ShutClock();
        return Release(bot, run, member, "gave_up", &blocker);
    };
    // The puller waits for no creature that stands: the choice of its pull and of its spawn counted what the walk wakes.
    if (puller && !blocker.Walks() && mayPass)
        return letGo();
    if (needed && blocker.Walks())
        return letGo();
    // Back to the tank's walk and up it, the newest point reached first: off it the member may stand where every way on is closed.
    // A patrol walks by; a creature that stands does not, whatever the member waits.
    if (member.WalkedAt || (!blocker.Walks() && member.HoldMs && getMSTimeDiff(member.HoldMs, now) >= BotWayRules::WALKED_AFTER_MS
        && getMSTimeDiff(member.WalkedMs, now) >= BotWayRules::WALKED_FIND_MS))
    {
        member.WalkedMs = now;
        Player const* const tank = ObjectAccessor::GetPlayer(*bot, run.Tank);
        std::size_t const from = member.WalkedAt >= run.Way.WalkedFirst ? std::size_t(member.WalkedAt + 1 - run.Way.WalkedFirst) : 0;
        for (std::size_t const i : BotWayRules::WalkedPicks(run.Way.Walked, { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() }, from))
        {
            std::array<float, 3> const at = run.Way.Walked[i];
            if (bot->GetExactDist2d(at[0], at[1]) <= REACHED_YD
                || (tank && tank->IsInCombat() && tank->GetExactDist2d(at[0], at[1]) < BotPullChainRules::TRAIL_BACK_YD))
                continue;
            if (float z = at[2]; WalksClear(bot, bodies, member, now, at[0], at[1], z, BotWayRules::MARGIN_YD, BotWayRules::WALKED_LOOK_YD))
            {
                member.WalkedAt = run.Way.WalkedFirst + i;
                return walk("walked", at[0], at[1], z, BotWayRules::MARGIN_YD);
            }
        }
        // Beside the tank's newest point, or cut off from every one: the walk it was led round is issued again.
        if (member.WalkedAt)
            return Release(bot, run, member, "walked_end", &blocker);
    }
    // Shot at on its way back from a use, out of every healer's reach, it does not wait for a patrol: the creature that shoots need not have it for its victim.
    if (!puller && first.AtYd <= BotWayRules::HOLD_YD && blocker.Walks() && BotWayRules::LeavesAlone(true, run.Gates.Away.count(bot->GetGUID()) != 0, Beset(bot), OutOfHeal(bot), bot->GetHealthPct()))
        return letGo();
    // A drawn creature is on it: standing here it has no answer, the walk goes on (`BotPullChainOrders::ToPuller`).
    // The puller that waits on its way has what attacks it come to it, and stands.
    if (!waitsOnDraw && attacked() && BotWayRules::AttackedGoesOn(blocker.Walks(), mayPass, first.AtYd, member.HoldMs ? getMSTimeDiff(member.HoldMs, now) : 0))
    {
        if (own)
            return Release(bot, run, member, "attacked", &blocker);
        member.SinceMs = 0;
        return false;
    }
    // No way round: it walks on while the creature is far, and stands before it.
    if (first.AtYd > BotWayRules::HOLD_YD)
    {
        if (own)
            return Release(bot, run, member, "walks_on", &blocker);
        member.SinceMs = 0;
        return false;
    }
    if (!member.HoldMs)
        member.HoldMs = now ? now : 1;
    // Walked back up the tank's walk and stopped before the same creature again, it still waits for the first time.
    if (!blocker.Walks())
        member.Shut.Note(now, bot->GetPositionX(), bot->GetPositionY());
    uint32 const heldMs = getMSTimeDiff(blocker.Walks() ? member.HoldMs : member.Shut.SinceMs, now);
    if (((mayPass || blocker.Walks()) && heldMs >= BotWayRules::HoldMaxMs(blocker.Walks(), member.Pocket))
        || (!puller && !blocker.Walks() && BotWayRules::BreaksOut(heldMs)))
        return letGo();
    // A patrol that walks on into the place the member stands at: it steps back to one that stays free, the nearest first.
    if (BotWayRules::PatrolReaches(bodies, { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() }, BotWayRules::STAND_FREE_SEC))
    {
        constexpr uint32 Bearings = 8;
        float const away = std::atan2(bot->GetPositionY() - first.Place.Y, bot->GetPositionX() - first.Place.X);
        float const hereYd = BotWayRules::PatrolClearance(bodies, { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() }, BotWayRules::STAND_FREE_SEC);
        float bestYd = hereYd;
        BotWayRules::Step best;
        auto const back = [&](float x, float y, float z)
        {
            uint32 const holdMs = member.HoldMs;
            walk("back", x, y, z, 0.5f);
            member.HoldMs = holdMs;
            member.BackMs = now ? now : 1;
            return true;
        };
        for (float const yd : { 6.0f, 12.0f, 18.0f })
            for (uint32 b = 0; b < Bearings; ++b)
            {
                // Straight away from the meeting first, then to either side in turn.
                float const angle = away + float(M_PI) * 2.0f / float(Bearings) * float((b + 1) / 2) * (b % 2 ? 1.0f : -1.0f);
                float const x = bot->GetPositionX() + yd * std::cos(angle);
                float const y = bot->GetPositionY() + yd * std::sin(angle);
                float z = bot->GetPositionZ();
                if (!WalksClear(bot, bodies, member, now, x, y, z, 0.5f))
                    continue;
                float const clearYd = BotWayRules::PatrolClearance(bodies, { x, y, z }, BotWayRules::STAND_FREE_SEC);
                if (clearYd >= 0.0f)
                    return back(x, y, z);
                if (clearYd > bestYd)
                {
                    bestYd = clearYd;
                    best = { x, y, z };
                }
            }
        // No place is free of it: the one it passes farthest from.
        if (BotWayRules::StepsBack(hereYd, bestYd))
            return back(best.X, best.Y, best.Z);
    }
    member.Holds = true;
    member.ByPatrol = blocker.Walks();
    member.WayX = bot->GetPositionX();
    member.WayY = bot->GetPositionY();
    Stand(bot);
    Row(bot, run, member, !blocker.Walks() && member.Pocket ? "hold_pocket" : "hold", &blocker, &first);
    return true;
}

namespace
{
    /// The keystone run \a bot is a member of.
    BotRunRef KeyRunOf(Player* bot)
    {
        if (!bot || !bot->IsInWorld() || !bot->GetMap()->IsDungeon())
            return {};
        BotRunRef entry = BotRunRef::OfBot(bot->GetGUID());
        if (!entry.Member() || !entry || entry->MapId != bot->GetMapId() || !entry->PullRoute.KeyLevel)
            return {};
        return entry;
    }
}

Creature* BotWayOrders::Wakes(Player* bot, float x, float y, float z)
{
    BotRunRef const entry = KeyRunOf(bot);
    if (!entry || entry->Wipe || entry->Ending || entry->Tank.IsEmpty())
        return nullptr;
    uint32 const now = getMSTime();
    std::vector<Body> bodies = Bodies(bot, *entry, now);
    bool const puller = entry->Tank == bot->GetGUID();
    std::erase_if(bodies, [&](Body const& body)
    {
        Creature const* const creature = CreatureOf(bot, body.Id);
        return !creature || !BotWayRules::MindsLeap(puller, std::find(entry->Pack.begin(), entry->Pack.end(), creature->GetGUID()) != entry->Pack.end());
    });
    Member const none;
    // A leap or a charge covers the way faster than a run.
    Meeting const meeting = BotWayRules::FirstMeeting({ { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() }, { x, y, z } },
        3.0f * SpeedOf(bot), bodies, CountsFor(bot, none, now));
    return meeting.Body < 0 ? nullptr : CreatureOf(bot, bodies[meeting.Body].Id);
}

void BotWayOrders::AddStandingReach(Player* bot, float x, float y, std::vector<BotGroundWalk::Disk>& disks)
{
    BotRunRef const entry = RunFor(bot);
    if (!entry || entry->Tank == bot->GetGUID())
        return;
    // The nearer berth, which the lane allows a member where the wider one has no way.
    for (Body const& body : BotWayRules::Narrowed(Bodies(bot, *entry, getMSTime()), BotCorridorRules::UNPLANNED_MARGIN_YD))
    {
        if (body.Walks() || std::fabs(body.Places[0].Z - bot->GetPositionZ()) > BotWayRules::FLOOR_YD)
            continue;
        // One that was drawn since the bodies were read bars no way.
        if (Creature const* const creature = CreatureOf(bot, body.Id); !creature || creature->IsInCombat())
            continue;
        BotGroundWalk::Disk const reach{ body.Places[0].X, body.Places[0].Y, body.Radius };
        if (BotGroundWalk::KeepsOut(reach, bot->GetPositionX(), bot->GetPositionY(), x, y))
            disks.push_back(reach);
    }
}

namespace
{
    /// The bot that owns \a summon, null for any other creature.
    Player* BotOwnerOf(Unit* summon)
    {
        if (!summon || summon->IsPlayer() || !summon->IsInWorld() || !summon->GetMap()->IsDungeon())
            return nullptr;
        Player* const owner = summon->GetCharmerOrOwnerPlayerOrPlayerItself();
        return owner && owner->IsInMap(summon) && owner->GetSession() && owner->GetSession()->IsBotSession() ? owner : nullptr;
    }
}

std::vector<BotPlacePlan::Sleeper> BotWayOrders::SleepersOf(Player* bot)
{
    std::vector<BotPlacePlan::Sleeper> sleepers;
    if (BotRunRef const entry = KeyRunOf(bot))
        for (Body const& body : Bodies(bot, *entry, getMSTime()))
        {
            Creature const* const creature = CreatureOf(bot, body.Id);
            if (!creature || creature->IsInCombat() || std::fabs(creature->GetPositionZ() - bot->GetPositionZ()) > 2.0f * BotWayRules::FLOOR_YD)
                continue;
            for (BotPatrolRules::TrackPoint const& at : BotPatrolRules::Spread(BotPatrolRules::FirstSeconds(body.Places, SLEEPER_SEC), SLEEPER_STEP_YD))
                sleepers.push_back({ at.X, at.Y, body.Radius, body.Walks() });
        }
    return sleepers;
}

Creature* BotWayOrders::WalkMeets(Player* bot, float x, float y, float z)
{
    BotRunRef const entry = KeyRunOf(bot);
    if (!entry)
        return nullptr;
    uint32 const now = getMSTime();
    std::vector<Body> const& bodies = Bodies(bot, *entry, now);
    Member const none;
    Meeting const meeting = BotWayRules::FirstMeeting(WalkTo(bot, x, y, z), SpeedOf(bot), bodies, CountsFor(bot, none, now));
    return meeting.Body < 0 ? nullptr : CreatureOf(bot, bodies[meeting.Body].Id);
}

Creature* BotWayOrders::StandingMeets(Player* bot, float x, float y, float z)
{
    BotRunRef const entry = KeyRunOf(bot);
    if (!entry)
        return nullptr;
    uint32 const now = getMSTime();
    std::vector<Body> bodies = BotWayRules::Narrowed(Bodies(bot, *entry, now), BotCorridorRules::UNPLANNED_MARGIN_YD);
    std::erase_if(bodies, [](Body const& body) { return body.Walks(); });
    Member const none;
    Meeting const meeting = BotWayRules::FirstMeeting(WalkTo(bot, x, y, z), SpeedOf(bot), bodies, CountsFor(bot, none, now));
    return meeting.Body < 0 ? nullptr : CreatureOf(bot, bodies[meeting.Body].Id);
}

bool BotWayOrders::HeldByStanding(Run const& run, ObjectGuid member)
{
    auto const led = run.Way.Members.find(member);
    return led != run.Way.Members.end() && led->second.SinceMs && led->second.Holds && !led->second.ByPatrol;
}

bool BotWayOrders::LeadsSummon(Unit* summon, Unit* owner, Movement::PointsArray& way)
{
    Player* const bot = BotOwnerOf(summon);
    if (!bot || owner != bot || way.size() < 2)
        return true;
    BotRunRef const entry = KeyRunOf(bot);
    if (!entry)
        return true;
    uint32 const now = getMSTime();
    std::vector<Body> const& bodies = Bodies(bot, *entry, now);
    Member const none;
    float const speed = std::max(7.0f, summon->GetSpeed(MOVE_RUN));
    auto const clear = [&](Movement::PointsArray const& points, std::vector<Body> const& round)
    {
        std::vector<BotWayRules::Step> steps;
        for (G3D::Vector3 const& p : points)
            steps.push_back({ p.x, p.y, p.z });
        return BotWayRules::FirstMeeting(steps, speed, round, CountsFor(bot, none, now), 0.0f, BotWayRules::WALKED_LOOK_YD).Body < 0;
    };
    if (clear(way, bodies))
        return true;
    // Where the tank walked by unnoticed its party's summons do.
    std::deque<std::array<float, 3>> const& walked = entry->Way.Walked;
    std::vector<Position> trail{ bot->GetPosition() };
    for (std::array<float, 3> const& p : walked)
        trail.emplace_back(p[0], p[1], p[2]);
    std::vector<Body> const passed = PassedBodies(bodies, trail, false);
    BotWayRules::Step const to{ way.back().x, way.back().y, way.back().z };
    for (std::size_t const pick : BotWayRules::WalkedPicks(walked, { summon->GetPositionX(), summon->GetPositionY(), summon->GetPositionZ() }, 0))
    {
        PathGenerator path(summon);
        if (!path.CalculatePath(walked[pick][0], walked[pick][1], walked[pick][2], false) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)))
            continue;
        Movement::PointsArray points = path.GetPath();
        for (std::size_t const at : BotWayRules::WalkedBetween(walked, pick, to))
            points.emplace_back(walked[at][0], walked[at][1], walked[at][2]);
        points.push_back(way.back());
        if (!clear(points, passed))
            continue;
        way = std::move(points);
        return true;
    }
    return false;
}

bool BotWayOrders::SummonWakes(Unit* summon, Unit const* target)
{
    Player* const bot = BotOwnerOf(summon);
    BotRunRef const entry = KeyRunOf(bot);
    if (!entry || !target)
        return false;
    uint32 const now = getMSTime();
    std::vector<Body> const& bodies = Bodies(bot, *entry, now);
    Member const none;
    return BotWayRules::FirstMeeting({ { summon->GetPositionX(), summon->GetPositionY(), summon->GetPositionZ() },
        { target->GetPositionX(), target->GetPositionY(), target->GetPositionZ() } }, std::max(7.0f, summon->GetSpeed(MOVE_RUN)), bodies,
        CountsFor(bot, none, now)).Body >= 0;
}

bool BotWayOrders::SummonsFit(Player* bot, Unit const* target, float targetYd, BotWayRules::Called const& called)
{
    /// How long a patrol's walk past the summons counts.
    constexpr float STAY_SEC = 8.0f;
    if (!bot || !target || !target->IsAlive() || !bot->IsInMap(target) || bot->GetDistance(target) > targetYd)
        return false;
    BotRunRef const entry = KeyRunOf(bot);
    if (!entry)
        return true;
    std::vector<Body> bodies = Bodies(bot, *entry, getMSTime());
    std::erase_if(bodies, [bot](Body const& body) { Creature const* const creature = CreatureOf(bot, body.Id); return !creature || creature->IsInCombat(); });
    return !BotWayRules::CalledWake(bodies, { bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ() },
        { target->GetPositionX(), target->GetPositionY(), target->GetPositionZ() }, called, STAY_SEC);
}

bool BotWayOrders::PatrolComes(Player* bot, float x, float y, float z, float fromSec, float toSec)
{
    BotRunRef const entry = KeyRunOf(bot);
    if (!entry)
        return false;
    std::vector<Body> bodies = Bodies(bot, *entry, getMSTime());
    std::erase_if(bodies, [&](Body& body)
    {
        Creature* const creature = body.Walks() ? CreatureOf(bot, body.Id) : nullptr;
        if (!creature || creature->IsInCombat())
            return true;
        body.Places = PlacesOf(creature, toSec);
        return false;
    });
    return BotWayRules::PatrolComes(bodies, { x, y, z }, fromSec, toSec);
}

bool BotWayOrders::Beset(Player const* bot)
{
    for (auto const& [guid, combat] : bot->GetCombatManager().GetPvECombatRefs())
    {
        Creature const* const creature = combat->GetOther(bot)->ToCreature();
        if (!creature || !creature->IsAlive())
            continue;
        if (creature->GetVictim() == bot && !creature->IsSessile())
            return true;
        for (CurrentSpellTypes const type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
            if (Spell const* const spell = creature->GetCurrentSpell(type); spell && spell->m_targets.GetUnitTarget() == bot)
                return true;
    }
    return false;
}

bool BotWayOrders::OutOfHeal(Player const* bot)
{
    Group const* const group = bot->GetGroup();
    if (!group)
        return true;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && member != bot && member->IsInWorld() && member->GetMap() == bot->GetMap() && member->IsAlive()
            && sBotRotationMgr->IsPartyHealer(member) && member->GetExactDist(bot) <= sBotRotationMgr->HealRange(member))
            return false;
    return true;
}

float BotWayOrders::SummonedReach(uint32 entry)
{
    float reach = 0.0f;
    if (CreatureTemplate const* const unit = sObjectMgr->GetCreatureTemplate(entry))
        for (CreatureModel const& model : unit->Models)
            if (CreatureModelInfo const* const info = sObjectMgr->GetCreatureModelInfo(model.CreatureDisplayID))
                reach = std::max(reach, info->combat_reach * std::max(1.0f, model.DisplayScale));
    return reach > 0.0f ? reach : DEFAULT_PLAYER_COMBAT_REACH;
}

bool BotWayOrders::StandsUnnoticed(Player* bot, float x, float y, float z, float sec, float reachYd)
{
    BotRunRef const entry = KeyRunOf(bot);
    if (!entry)
        return true;
    std::vector<Body> bodies = Bodies(bot, *entry, getMSTime());
    std::erase_if(bodies, [&](Body& body)
    {
        Creature* const creature = CreatureOf(bot, body.Id);
        if (!creature || creature->IsInCombat())
            return true;
        if (body.Walks())
            body.Places = PlacesOf(creature, sec);
        // What it does not see it does not notice; a patrol sees the place from somewhere on its walk.
        return !body.Walks() && !bot->GetMap()->isInLineOfSight(bot->GetPhaseShift(), body.Places[0].X, body.Places[0].Y, body.Places[0].Z + 2.0f, x, y, z + 2.0f,
            LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
    });
    return !BotWayRules::SummonsWake(bodies, { x, y, z }, BotWayRules::PUT_DOWN_YD + BotWayRules::NOTICE_SLACK_YD
        + reachYd - bot->GetCombatReach(), sec);
}

std::vector<BotWayRules::Body> BotWayOrders::Unpulled(Player* tank, BotDungeonMgr::Run& run, uint32 now)
{
    std::vector<Body> bodies = Bodies(tank, run, now);
    std::erase_if(bodies, [&](Body& body)
    {
        Creature const* const creature = CreatureOf(tank, body.Id);
        if (!creature || creature->IsInCombat() || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end())
            return true;
        body.ReachYd = creature->GetCombatReach();
        return false;
    });
    return bodies;
}

std::vector<BotWayRules::Step> BotWayOrders::WalkLeft(Player const* bot)
{
    return bot->movespline->Finalized() ? std::vector<BotWayRules::Step>{} : SplineLeft(bot);
}
