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

#include "BotShelterPlan.h"
#include "BotPullApproach.h"
#include <cmath>
#include <limits>
#include <tuple>

namespace
{
    using namespace BotShelterPlan;
    using BotHazard::EscapeShape;

    constexpr float WALK_STEP_YD = 0.5f;        // a walk is tested against the hazards this often
    constexpr float DEEPER_YD = 0.25f;          // a walk out of a hazard goes no deeper into it than this
    /// The disk a way round goes round: past the walk's clearance by more than the graze `BotPullApproach::Plans` lets
    /// through, inside the release edge an escaped member stands at.
    constexpr float ROUND_CLEARANCE_YD = 1.4f;
    constexpr std::size_t SPOT_TRIES = 6;       // the spots of one shelter a walk is asked for
    constexpr std::size_t ROUND_TRIES = 2;      // of them, the ones a way round is asked for

    float Dist(Point a, Point b)
    {
        return std::hypot(a.first - b.first, a.second - b.second);
    }

    bool ClearOf(EscapeShape const& shape, Point at, float clearanceYd)
    {
        BotHazard::EscapeQuery query;
        query.Clearance = clearanceYd;
        query.Shapes.push_back(shape);
        return BotHazard::IsEscapeSpotSafe(query, at.first, at.second);
    }

    /// The way from the member to \a spot: straight there, or by the first waypoint of a way round the hazards on it.
    bool WayTo(View const& view, std::vector<EscapeShape> const& shapes, Point spot, int32 side, bool round, Goal& goal)
    {
        std::vector<Point> points;
        float yd = 0.0f;
        if (!view.Path(view.Bot, spot, points, yd))
            return false;
        goal.Spot = spot;
        goal.PathYd = yd;
        goal.HasLeg = false;
        goal.Side = 0;
        if (WalkClear(shapes, points))
            return true;
        if (!round)
            return false;

        std::vector<BotPullApproach::Threat> disks;
        for (EscapeShape const& shape : shapes)
            if (!shape.Frontal)
                disks.push_back({ shape.X, shape.Y, shape.Radius + ROUND_CLEARANCE_YD, 0 });
        std::vector<BotPullApproach::Plan> plans = BotPullApproach::Plans(view.Bot, spot, disks);
        // The side already taken stays: from halfway round the two sides are nearly as long.
        std::stable_partition(plans.begin(), plans.end(), [side](BotPullApproach::Plan const& plan) { return plan.Side == side; });
        for (BotPullApproach::Plan const& plan : plans)
        {
            if (plan.Blocked || plan.Waypoints.empty())
                continue;
            std::vector<Point> stops = plan.Waypoints;
            stops.push_back(spot);
            Point at = view.Bot;
            float length = 0.0f;
            bool walked = true;
            for (Point const& stop : stops)
            {
                points.clear();
                walked = view.Path(at, stop, points, yd) && WalkClear(shapes, points);
                if (!walked)
                    break;
                length += yd;
                at = stop;
            }
            if (!walked)
                continue;
            // A waypoint the member stands at is passed.
            std::size_t next = 0;
            while (next + 1 < stops.size() && Dist(view.Bot, stops[next]) <= LEG_REACHED_YD)
                ++next;
            if (next)
            {
                points.clear();
                if (!view.Path(view.Bot, stops[next], points, yd) || !WalkClear(shapes, points))
                    next = 0;
            }
            goal.PathYd = length;
            goal.HasLeg = next + 1 < stops.size();
            goal.Leg = stops[next];
            goal.Side = plan.Side;
            return true;
        }
        return false;
    }

    /// \a idle: the reaches of idle creatures kept out of besides the hazards.
    bool GoalIn(View const& view, int32 index, Point prefer, float maxYd, std::vector<EscapeShape> const& idle, Goal& goal)
    {
        std::vector<EscapeShape> shapes = ShapesFor(view, index);
        shapes.insert(shapes.end(), idle.begin(), idle.end());
        std::vector<Point> const spots = SpotsIn(view.Shelters[index], shapes, prefer);
        for (std::size_t i = 0; i < spots.size() && i < SPOT_TRIES; ++i)
            if (WayTo(view, shapes, spots[i], 0, i < ROUND_TRIES, goal) && goal.PathYd <= maxYd)
            {
                goal.Index = index;
                return true;
            }
        return false;
    }

    /// When \a shape is over: a cast that ends in an area, or an area a member carries; below 0: it stays.
    float OverInSec(EscapeShape const& shape) { return shape.StrikesInSec >= 0.0f ? shape.StrikesInSec : shape.PassesInSec; }

    /// Whether only running casts that end in an area and areas other members carry cover shelter \a index, and the member that lets them pass
    /// outside stands in it before the instance hazard begins, or no later than in shelter \a other, \a otherYd away. A little later still counts where the other one lies
    /// out of heal reach (`LeavesForTanks`): a few seconds of the hazard cost less than the whole of it apart.
    bool StrikePasses(View const& view, int32 index, Point prefer, std::vector<EscapeShape> const& idle, int32 other, float otherYd)
    {
        View after = view;
        float strikeSec = -1.0f;
        std::erase_if(after.Shapes, [&strikeSec](EscapeShape const& shape)
        {
            strikeSec = std::max(strikeSec, OverInSec(shape));
            return OverInSec(shape) >= 0.0f;
        });
        Goal back;
        if (strikeSec < 0.0f || !GoalIn(after, index, prefer, std::numeric_limits<float>::max(), idle, back))
            return false;
        float const speed = std::max(view.SpeedYd, 1.0f);
        // The way back starts at the strike's edge, not where the member stands inside it. One outside walks up to that edge meanwhile (`WaitPlace`).
        float backYd = back.PathYd;
        float nearYd = 0.0f;
        for (EscapeShape const& shape : view.Shapes)
            if (OverInSec(shape) >= 0.0f && !shape.Frontal)
                backYd = std::max(backYd, shape.Radius - Dist(back.Spot, { shape.X, shape.Y }));
        if (std::optional<Point> const place = WaitPlace(view, index))
            nearYd = std::min(backYd, Dist(view.Bot, *place));
        float const backSec = std::max(backYd / speed, strikeSec + (backYd - nearYd) / speed);
        bool const apart = LeavesForTanks(Dist({ view.Shelters[index].X, view.Shelters[index].Y }, { view.Shelters[other].X, view.Shelters[other].Y }));
        if (!apart)
            return backSec <= std::max(view.HazardInSec, otherYd / speed);
        return backSec <= std::max(view.HazardInSec + float(GATHER_LATE_MS) / 1000.0f, otherYd / speed)
            || JoinsParty(uint32(backSec * 1000.0f), uint32(otherYd / speed * 1000.0f), uint32(view.HazardInSec * 1000.0f), view.HealthPct);
    }
}

namespace BotShelterPlan
{
    bool LeavesForTanks(float apartYd) { return apartYd < 0.0f || apartYd > HEAL_APART_YD; }

    std::optional<uint32> ClearsInMs(View const& view, int32 index)
    {
        BotShelterEllipse const& e = view.Shelters[index];
        Point const centre{ e.X, e.Y };
        std::vector<EscapeShape> shapes = ShapesFor(view, index);
        if (shapes.empty() || !SpotsIn(e, shapes, centre).empty())
            return 0;
        float sec = 0.0f;
        for (EscapeShape const& shape : shapes)
            if (OverInSec(shape) >= 0.0f)
            {
                float const backYd = shape.Frontal ? 0.0f : std::max(0.0f, shape.Radius - Dist(centre, { shape.X, shape.Y }));
                sec = std::max(sec, OverInSec(shape) + backYd / std::max(view.SpeedYd, 1.0f));
            }
        std::erase_if(shapes, [](EscapeShape const& shape) { return OverInSec(shape) >= 0.0f; });
        if (!shapes.empty() && SpotsIn(e, shapes, centre).empty())
            return std::nullopt;
        return uint32(sec * 1000.0f);
    }

    int32 SharedShelter(std::vector<SharedOption> const& options, int32 keep, uint32 untilHazardMs)
    {
        auto const lateMs = [untilHazardMs](SharedOption const& option)
        {
            uint32 const walkMs = std::max({ option.TankMs, option.HealerMs, option.ClearMs });
            return walkMs > untilHazardMs ? walkMs - untilHazardMs : 0;
        };
        SharedOption const* best = nullptr;
        for (SharedOption const& option : options)
        {
            if (option.Draws > 1 || !InSharedTime(option.TankMs, untilHazardMs) || !InSharedTime(option.HealerMs, untilHazardMs)
                || !InSharedTime(option.ClearMs, untilHazardMs))
                continue;
            if (option.Index == keep)
                return keep;
            if (!best || std::make_tuple(option.Apart, option.Draws, lateMs(option), option.TankMs)
                < std::make_tuple(best->Apart, best->Draws, lateMs(*best), best->TankMs))
                best = &option;
        }
        return best ? best->Index : -1;
    }

    std::vector<EscapeShape> ShapesFor(View const& view, int32 index)
    {
        std::vector<EscapeShape> shapes = view.Shapes;
        for (ShelterEffect const& effect : view.Effects)
            if (effect.Index != index)
                shapes.push_back(effect.Shape);
        return shapes;
    }

    bool Clear(std::vector<EscapeShape> const& shapes, Point at, float clearanceYd)
    {
        return std::all_of(shapes.begin(), shapes.end(), [&](EscapeShape const& shape) { return ClearOf(shape, at, clearanceYd); });
    }

    bool WalkClear(std::vector<EscapeShape> const& shapes, std::vector<Point> const& points)
    {
        if (points.empty())
            return false;
        for (EscapeShape const& shape : shapes)
        {
            bool leaving = !ClearOf(shape, points.front(), WALK_CLEARANCE_YD);
            float nearest = Dist(points.front(), { shape.X, shape.Y });
            for (std::size_t i = 0; i + 1 < points.size(); ++i)
            {
                float const length = Dist(points[i], points[i + 1]);
                uint32 const steps = std::max<uint32>(1, uint32(std::ceil(length / WALK_STEP_YD)));
                for (uint32 step = 1; step <= steps; ++step)
                {
                    float const t = float(step) / float(steps);
                    Point const at{ points[i].first + t * (points[i + 1].first - points[i].first),
                        points[i].second + t * (points[i + 1].second - points[i].second) };
                    if (ClearOf(shape, at, WALK_CLEARANCE_YD))
                    {
                        leaving = false;
                        continue;
                    }
                    if (!leaving)
                        return false;
                    float const yd = Dist(at, { shape.X, shape.Y });
                    if (!shape.Frontal && yd < nearest - DEEPER_YD)
                        return false;
                    nearest = std::max(nearest, yd);
                }
            }
            // The walk ends inside.
            if (leaving)
                return false;
        }
        return true;
    }

    Point MemberSpot(BotShelterEllipse const& e, Point centre, uint32 slot)
    {
        constexpr float StepYd = 0.25f;
        float const angle = float(slot % RING_SLOTS) * float(2.0 * M_PI) / float(RING_SLOTS);
        auto const at = [&](float yd) { return Point{ centre.first + yd * std::cos(angle), centre.second + yd * std::sin(angle) }; };
        float yd = RING_YD;
        for (; yd > 0.0f; yd -= StepYd)
            if (InEllipse(e, at(yd).first, at(yd).second, MEMBER_RIM_YD))
                return at(yd);
        return centre;
    }

    std::optional<Point> StrikeSpot(BotShelterEllipse const& e, std::vector<EscapeShape> const& shapes, Point spot, Point target,
        float reachYd)
    {
        constexpr float StepYd = 0.5f;
        float const withinYd = std::max(0.5f, reachYd - STRIKE_SPARE_YD);
        if (Dist(spot, target) <= withinYd)
            return spot;
        for (Point const& from : { spot, Point{ e.X, e.Y } })
        {
            float const yd = Dist(from, target);
            for (float walked = 0.0f; walked < yd; walked += StepYd)
            {
                Point const at{ from.first + (target.first - from.first) * walked / yd, from.second + (target.second - from.second) * walked / yd };
                if (Dist(at, target) <= withinYd && InEllipse(e, at.first, at.second, MEMBER_RIM_YD) && Clear(shapes, at, SPOT_CLEARANCE_YD))
                    return at;
            }
        }
        // A hazard lies on both straight ways: the nearest other place inside that reaches it.
        for (Point const& at : SpotsIn(e, shapes, spot))
            if (Dist(at, target) <= withinYd && InEllipse(e, at.first, at.second, MEMBER_RIM_YD))
                return at;
        return std::nullopt;
    }

    uint32 Draws(IdleReach const& idle, Point at, std::vector<Point> const& points)
    {
        auto const draws = [&](std::vector<EscapeShape> const& reach) { return !Clear(reach, at, WALK_CLEARANCE_YD) || !WalkClear(reach, points); };
        return draws(idle.Left) ? 2 : draws(idle.Later) ? 1 : 0;
    }

    std::vector<Point> SpotsIn(BotShelterEllipse const& e, std::vector<EscapeShape> const& shapes, Point prefer)
    {
        constexpr uint32 Angles = 24;
        std::vector<Point> spots;
        auto const consider = [&](Point at)
        {
            if (InEllipse(e, at.first, at.second, SPOT_RIM_YD) && Clear(shapes, at, SPOT_CLEARANCE_YD))
                spots.push_back(at);
        };
        consider(prefer);
        consider({ e.X, e.Y });
        for (float const share : { 0.33f, 0.66f, 0.98f })
            for (uint32 i = 0; i < Angles; ++i)
            {
                float const angle = float(i) * float(2.0 * M_PI) / float(Angles);
                consider({ e.X + share * std::max(0.5f, e.RadiusX - SPOT_RIM_YD) * std::cos(angle),
                    e.Y + share * std::max(0.5f, e.RadiusY - SPOT_RIM_YD) * std::sin(angle) });
            }
        std::stable_sort(spots.begin(), spots.end(), [prefer](Point a, Point b) { return Dist(a, prefer) < Dist(b, prefer); });
        return spots;
    }

    Goal Choose(View const& view, int32 first, Point prefer)
    {
        constexpr float Any = std::numeric_limits<float>::max();
        Goal goal;
        if (first < 0 || std::size_t(first) >= view.Shelters.size())
            return Goal();
        // The other ellipses of the same shelter, then the other shelters the member reaches before the instance hazard
        // ends, each nearest first.
        std::vector<std::tuple<bool, float, int32>> others;
        for (std::size_t i = 0; i < view.Shelters.size(); ++i)
        {
            BotShelterEllipse const& e = view.Shelters[i];
            float const yd = Dist(view.Bot, { e.X, e.Y });
            bool const same = e.Order == view.Shelters[first].Order;
            if (int32(i) != first && (same || yd - std::max(e.RadiusX, e.RadiusY) <= view.ReachYd))
                others.emplace_back(!same, yd, int32(i));
        }
        std::sort(others.begin(), others.end());

        // A spot that draws no idle creature comes first, then one that draws a creature the run fights later. One that draws a
        // creature the run leaves standing is none: the hazard costs less than that fight.
        std::vector<std::vector<EscapeShape>> keptOut;
        if (!view.Idle.Later.empty())
        {
            keptOut.push_back(view.Idle.Left);
            keptOut.back().insert(keptOut.back().end(), view.Idle.Later.begin(), view.Idle.Later.end());
        }
        keptOut.push_back(view.Idle.Left);
        for (std::vector<EscapeShape> const& idle : keptOut)
        {
            if (GoalIn(view, first, prefer, Any, idle, goal))
                return goal;
            for (auto const& [other, yd, index] : others)
            {
                BotShelterEllipse const& e = view.Shelters[index];
                if (GoalIn(view, index, { e.X, e.Y }, other ? view.ReachYd : Any, idle, goal))
                    return other && StrikePasses(view, first, prefer, idle, index, goal.PathYd) ? Goal() : goal;
            }
        }
        return Goal();
    }

    std::optional<Point> WaitPlace(View const& view, int32 index)
    {
        if (index < 0 || std::size_t(index) >= view.Shelters.size())
            return std::nullopt;
        std::vector<EscapeShape> const hazards = ShapesFor(view, index);
        std::vector<EscapeShape> idle = view.Idle.Left;
        idle.insert(idle.end(), view.Idle.Later.begin(), view.Idle.Later.end());
        auto const clear = [&](Point at) { return Clear(hazards, at, SPOT_CLEARANCE_YD) && Clear(idle, at, WALK_CLEARANCE_YD); };
        std::vector<Point> points;
        float yd = 0.0f;
        if (!clear(view.Bot) || !view.Path(view.Bot, { view.Shelters[index].X, view.Shelters[index].Y }, points, yd))
            return std::nullopt;
        std::optional<Point> last;
        for (std::size_t i = 0; i + 1 < points.size(); ++i)
        {
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil(Dist(points[i], points[i + 1]) / WALK_STEP_YD)));
            for (uint32 step = 1; step <= steps; ++step)
            {
                float const t = float(step) / float(steps);
                Point const at{ points[i].first + t * (points[i + 1].first - points[i].first), points[i].second + t * (points[i + 1].second - points[i].second) };
                if (!clear(at))
                    return last;
                last = at;
            }
        }
        return last;
    }

    bool Keep(View const& view, Goal& goal)
    {
        std::vector<EscapeShape> shapes = ShapesFor(view, goal.Index);
        // An area a member carries is over before one still on its way comes to it.
        std::erase_if(shapes, [&view](EscapeShape const& shape)
            { return shape.PassesInSec >= 0.0f && Dist(view.Bot, { shape.X, shape.Y }) - shape.Radius >= shape.PassesInSec * std::max(view.SpeedYd, 1.0f); });
        if (shapes.empty())
        {
            goal.HasLeg = false;
            return true;
        }
        if (!Clear(shapes, goal.Spot, KEEP_CLEARANCE_YD))
            return false;
        if (Dist(view.Bot, goal.Spot) <= LEG_REACHED_YD)
        {
            goal.HasLeg = false;
            return true;
        }
        std::vector<Point> points;
        float yd = 0.0f;
        if (view.Path(view.Bot, goal.Spot, points, yd) && WalkClear(shapes, points))
        {
            goal.HasLeg = false;
            return true;
        }
        points.clear();
        if (goal.HasLeg && Dist(view.Bot, goal.Leg) > LEG_REACHED_YD && view.Path(view.Bot, goal.Leg, points, yd)
            && WalkClear(shapes, points))
            return true;
        return WayTo(view, shapes, goal.Spot, goal.Side, true, goal);
    }
}
