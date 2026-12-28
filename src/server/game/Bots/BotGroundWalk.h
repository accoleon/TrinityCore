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

#ifndef TRINITYCORE_BOT_GROUND_WALK_H
#define TRINITYCORE_BOT_GROUND_WALK_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>

/// A walk that has to be made now (to a soak circle) through ground covered with lasting harmful areas: which point to walk to
/// next so that it crosses as little of them as a short way round allows. Plain geometry, no world reads.
namespace BotGroundWalk
{
    /// One area as the walker's own position sees it: inside when its distance to the centre is at most \a Radius.
    struct Disk
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        float Slack = 0.0f;             // the outer yards of Radius that hurt nobody: a way with no other choice may lead through them
    };

    struct Config
    {
        float CellYd = 1.0f;            // the grid the way is searched on
        float MarginYd = 8.0f;          // how far past the straight line's box the way may lead
        float InsideCostYd = 8.0f;      // what a yard inside an area counts for beside a yard outside
        float MaxWalkYd = 60.0f;        // a longer walk goes straight
        Disk Bound;                     // the circle the way keeps to (no radius: none)
        float OutsideCostYd = 8.0f;     // what a yard outside it counts for beside a yard inside
    };

    /// A way in a boss fight keeps to the fight's floor, this far inside its rim: a member on a way past it is walked back in at the rim
    /// (`BotAI::UpdateEncounterArena`), sets out again and never arrives. A yard off the floor counts for more than one inside an area.
    constexpr float FLOOR_RIM_YD = 1.0f;
    constexpr float OFF_FLOOR_COST_YD = 24.0f;

    /// The way of a tank out of the areas round it to a far spot may lead this far round, on a coarser grid.
    constexpr float TANK_WAY_MARGIN_YD = 20.0f;
    constexpr float TANK_WAY_CELL_YD = 1.5f;
    constexpr Config TankWay(Config floor)
    {
        floor.MarginYd = TANK_WAY_MARGIN_YD;
        floor.CellYd = TANK_WAY_CELL_YD;
        return floor;
    }

    /// Ground farther along a walk's path than this is met on a later leg.
    constexpr float LOOK_YD = 20.0f;

    /// Whether a way of \a yd is planned on the straight line between its ends (`WalkRound`). Over a longer one the navmesh path may lead
    /// round a ledge or a wall: a leg toward the straight line and one along the path would undo each other.
    constexpr bool PlansStraight(float yd)
    {
        return yd <= LOOK_YD;
    }

    struct Step
    {
        float X = 0.0f;                 // the point to walk to now (the end itself when the way there is as good as any)
        float Y = 0.0f;
        bool Around = false;            // the point is not the end
        float InsideYd = 0.0f;          // yards inside an area on the whole way chosen
        float StraightInsideYd = 0.0f;  // ... and on the straight line
        float WayYd = 0.0f;             // the whole way's length
    };

    /// The stretches of the straight line from (\a ax, \a ay) to (\a bx, \a by) inside any of \a disks, first to last: yards from its
    /// beginning, those that overlap as one.
    std::vector<std::pair<float, float>> InsideStretches(float ax, float ay, float bx, float by, std::vector<Disk> const& disks);

    /// The yards of the straight line from (\a ax, \a ay) to (\a bx, \a by) that lie inside any of \a disks.
    float InsideYards(float ax, float ay, float bx, float by, std::vector<Disk> const& disks);

    /// Whether a way from (\a fromX, \a fromY) to (\a toX, \a toY) keeps out of the reach of a creature that stands (\a reach): neither end lies in it,
    /// and it is near enough to lie beside the way.
    inline bool KeepsOut(Disk const& reach, float fromX, float fromY, float toX, float toY)
    {
        float const fromYd = std::hypot(reach.X - fromX, reach.Y - fromY);
        return fromYd > reach.Radius && fromYd <= reach.Radius + LOOK_YD && std::hypot(reach.X - toX, reach.Y - toY) > reach.Radius;
    }

    /// Whether (\a x, \a y) lies in one of \a disks.
    bool Covered(float x, float y, std::vector<Disk> const& disks);

    /// The next leg of the way from (\a fromX, \a fromY) to (\a toX, \a toY) with the lowest cost: its length, each yard inside
    /// an area counted `InsideCostYd` more and each yard outside `Config::Bound` `OutsideCostYd` more. An end inside an area is still reached.
    Step NextStep(float fromX, float fromY, float toX, float toY, std::vector<Disk> const& disks, Config const& config = {});

    /// Whether a member that strikes its target from where it stands keeps that place although a better one waits elsewhere: the best way
    /// there leads \a touchYd through the reach of creatures that strike at a touch.
    constexpr float TOUCH_LEAST_YD = 0.5f;
    constexpr bool KeepsPlace(bool inReach, bool tank, float touchYd) { return inReach && !tank && touchYd > TOUCH_LEAST_YD; }

    /// The next leg of a walk that goes round the areas at a distance: `NextStep` with every area widened by the first of \a marginsYd
    /// that gives a way clear of them, the widest first, then through the areas' `Disk::Slack`; with none it is the last one's. A walk
    /// longer than `Config::MaxWalkYd` is planned to a point on it out of every area.
    Step WalkRound(float fromX, float fromY, float toX, float toY, std::vector<Disk> const& disks, std::vector<float> const& marginsYd,
        Config const& config = {});

    /// The next leg of a way to (\a toX, \a toY) that stays out of every area widened by one of \a marginsYd, the widest that has such a way
    /// first, then one through the areas' `Disk::Slack`; none when every way meets one. The whole way is weighed: of areas side by side, a choice at the first one alone leads to and
    /// fro before a gap it does not see. A leg is `LEG_LEAST_YD` or longer, a shorter one is no walk.
    constexpr float LEG_LEAST_YD = 1.0f;

    /// The areas as a way between them with no other choice sees them: \a disks without their `Disk::Slack`, one that has none widened by
    /// \a marginYd. The gaps left are narrow: they are searched on a grid of SLACK_CELL_YD.
    constexpr float SLACK_CELL_YD = 0.5f;
    std::vector<Disk> WithoutSlack(std::vector<Disk> disks, float marginYd);
    /// \a rim, the edges a walk keeps out of, for a walker at (\a x, \a y): one that already stands between the edge and its \a ground (the same
    /// areas in the same order) starts a way round it from there, at most half a yard nearer and never in the ground.
    std::vector<Disk> FromWithinRim(std::vector<Disk> rim, std::vector<Disk> const& ground, float x, float y);
    bool HasSlack(std::vector<Disk> const& disks);

    /// Whether the walked \a path (its corners, the walker first) passes beside \a touch: no nearer to its centre than the radius without
    /// `Disk::Slack`, and it ends out of the whole radius.
    bool PassesBesideTouch(std::vector<std::pair<float, float>> const& path, Disk const& touch);

    std::optional<Step> ClearWay(float fromX, float fromY, float toX, float toY, std::vector<Disk> const& disks, std::vector<float> const& marginsYd,
        Config const& config = {});

    /// Where a walked path meets the areas.
    struct PathMeets
    {
        bool Meets = false;             // the path enters an area within the look-ahead
        bool HasExit = false;           // ... and leaves it again to (X, Y), out of every area by the clearance
        float X = 0.0f;
        float Y = 0.0f;
        float MeetsYd = 0.0f;           // the yards of path before it
    };

    /// The first area the walked \a path (its corners, the walker first) enters within \a lookYd, and the first point behind it that lies
    /// \a clearYd out of every area. A path that ends inside an area has no exit.
    PathMeets FirstGround(std::vector<std::pair<float, float>> const& path, std::vector<Disk> const& disks, float lookYd, float clearYd);

    /// Whether the walked \a path (its corners, the walker first) stays out of every area: the way to a point may lead round a wall into one
    /// that the straight line to it misses.
    bool PathClear(std::vector<std::pair<float, float>> const& path, std::vector<Disk> const& disks);

    /// Whether a leg to (\a x, \a y) leads back to where an earlier leg of the same walk began (\a starts): the ways round from the two places
    /// lead over each other, and the walker would go to and fro between them. It is no way round then.
    constexpr float LEADS_BACK_YD = 1.0f;
    inline bool LeadsBack(std::vector<std::pair<float, float>> const& starts, float x, float y)
    {
        for (auto const& [fromX, fromY] : starts)
            if (std::hypot(x - fromX, y - fromY) < LEADS_BACK_YD)
                return true;
        return false;
    }

    /// The place outside every one of \a disks nearest to (\a x, \a y), within \a maxYd of it, the one nearer to the walker at
    /// (\a fromX, \a fromY) among equals: where a walk ends whose own end lies in lasting ground. None: all of it is covered.
    std::optional<std::pair<float, float>> DryPlace(float x, float y, float fromX, float fromY, std::vector<Disk> const& disks, float maxYd);

    /// Whether a waypoint a walk goes round by counts as passed from beside it: lasting ground covers it (\a covered, the walk goes to the dry
    /// place beside it instead) and the walker is within \a endedYd of that place.
    constexpr bool PassesBeside(bool covered, float dryYd, float endedYd) { return covered && dryYd <= endedYd; }

    /// What a walk does about lasting ground on its way.
    enum class GroundLeg : uint8
    {
        Clear,      // nothing in the way: to its end
        Round,      // to the leg's point, round the ground
        Hold,       // no way round: it waits at the rim
        Cross       // it has waited long enough: straight through, once
    };

    /// The choice at ground on the way: \a hasRound a leg round it, \a heldMs how long the walk has waited at a rim, \a holdMaxMs the
    /// longest wait, \a crossable whether the ground ends within reach on the way.
    constexpr GroundLeg AtGround(bool hasRound, uint32 heldMs, uint32 holdMaxMs, bool crossable)
    {
        return hasRound ? GroundLeg::Round : heldMs < holdMaxMs || !crossable ? GroundLeg::Hold : GroundLeg::Cross;
    }

    /// The yards of lasting ground a walk crosses: the ground begins \a meetsYd and ends \a exitYd from the walker, who may stand far before it.
    constexpr float CrossYards(float meetsYd, float exitYd) { return exitYd > meetsYd ? exitYd - meetsYd : 0.0f; }

    /// Whether a walk that waits at a rim gives the feet back: it has waited its longest and the ground does not end within reach on its way.
    constexpr bool GivesUp(GroundLeg leg, uint32 heldMs, uint32 holdMaxMs)
    {
        return leg == GroundLeg::Hold && heldMs >= holdMaxMs;
    }

    /// What a member asks its movement abilities for while it moves.
    enum class FlightAsk : uint8
    {
        Walk,       // it walks: toward the walk's end
        Return,     // it is thrown: back to its victim
        Nothing     // it is thrown and stays with the throw
    };

    /// A thrown member's spline ends where it lands, away from its victim, so an ability toward that end carries it off. A melee dealer
    /// goes back to a victim that fights unless it is leaving an area or holds a soak's circle (\a elsewhere); any other lands first.
    constexpr FlightAsk AskInFlight(bool thrown, bool meleeDealer, bool victimFights, bool elsewhere)
    {
        return !thrown ? FlightAsk::Walk : meleeDealer && victimFights && !elsewhere ? FlightAsk::Return : FlightAsk::Nothing;
    }

    /// A knockback about to land: every unit is thrown \a Yd straight away from (\a X, \a Y).
    struct Throw
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Yd = 0.0f;
    };

    struct ThrowConfig
    {
        float LowYd = 3.0f;             // the first and the last yards of the flight, where the thrown unit is near the ground
        float LowCostYd = 8.0f;         // what a yard inside an area counts for there, in yards of walk
        float HighCostYd = 1.0f;        // ... and in the flight between them
        float MaxWalkYd = 9.0f;
    };

    struct ThrowSpot
    {
        float X = 0.0f;
        float Y = 0.0f;
        float LowYd = 0.0f;             // the yards inside an area at the flight's ends from there
        float Cost = 0.0f;
    };

    /// How far a knockback of \a speedXY and \a speedZ (yd/s) carries over a floor that lies \a floorAt(yards flown) above the ground it starts
    /// from (below it: negative): past a ledge the flight goes on until it meets the lower floor.
    template <typename Floor>
    float FlightYd(float speedXY, float speedZ, float gravity, Floor&& floorAt)
    {
        constexpr float StepSec = 0.1f;
        constexpr float LongestSec = 6.0f;
        float yd = 0.0f;
        for (float sec = StepSec; speedXY > 0.0f && sec <= LongestSec; sec += StepSec)
        {
            float const before = sec - StepSec;
            float const highBefore = speedZ * before - gravity * before * before / 2.0f;
            float const high = speedZ * sec - gravity * sec * sec / 2.0f;
            yd = speedXY * sec;
            if (float const floor = floorAt(yd); high <= floor)
            {
                // It meets the floor within this step.
                if (highBefore > high)
                    yd = speedXY * (before + StepSec * std::clamp((highBefore - floor) / (highBefore - high), 0.0f, 1.0f));
                break;
            }
        }
        return yd;
    }

    /// The yards inside an area over the first and last `LowYd` of the flight from (\a x, \a y).
    float ThrowLowYards(Throw const& knock, float x, float y, std::vector<Disk> const& disks, ThrowConfig const& config = {});

    /// The spots between \a minYd and \a maxYd from the knockback's centre whose flight meets less lasting ground than the one from
    /// (\a fromX, \a fromY), the cheapest first: the walk there, the ground it crosses and the flight's. Empty when the flight from
    /// here is clear at its ends.
    std::vector<ThrowSpot> ThrowSpots(Throw const& knock, float fromX, float fromY, float minYd, float maxYd,
        std::vector<Disk> const& disks, Config const& walk = {}, ThrowConfig const& config = {});
}

#endif // TRINITYCORE_BOT_GROUND_WALK_H
