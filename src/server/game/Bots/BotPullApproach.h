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

#ifndef TRINITYCORE_BOT_PULL_APPROACH_H
#define TRINITYCORE_BOT_PULL_APPROACH_H

#include "Define.h"
#include <utility>
#include <vector>

/// The controller's pull walk planner: the order a chained pull's creatures are drawn in, and the walk of the puller to
/// each of them, kept out of the aggro radius of every creature the pull does not take (a spawn off the run's pull route,
/// a pack the route pulls later). A straight walk that enters such a radius goes round it by rim waypoints; a walk with no
/// way round is named. Pure geometry on plain numbers (x, y on the floor): `BotPullApproachOrders` reads the world into it
/// and issues the walks to the puller.
namespace BotPullApproach
{
    /// A creature the approach must not wake: where it stands and its aggro radius with the walk's margin.
    struct Threat
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
        uint64 Id = 0;
    };

    using Point = std::pair<float, float>;

    /// A waypoint of a planned walk, with its floor height.
    struct WalkPoint
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };

    /// A creature a chained pull draws: where it stands and its group (the route pull it belongs to; 0 when the run has
    /// no route).
    struct Stop
    {
        float X = 0.0f;
        float Y = 0.0f;
        uint32 Group = 0;
        uint64 Link = 0;    // creatures of one group sharing a nonzero link aggro together (a formation whose members assist each other)
    };

    /// The order the puller standing at \a from draws \a stops in (indexes into \a stops): group by group in ascending
    /// group order, each group's creatures nearest first from where the walk stands (the previous creature drawn).
    TC_GAME_API std::vector<uint32> GatherOrder(Point from, std::vector<Stop> const& stops);

    /// The packs a chained pull draws, in the order the puller standing at \a from draws them (indexes into \a stops): a
    /// pack is the stops of one group joined by a chain of neighbours within \a linkYd of each other (a creature drawn calls
    /// those within its assistance radius) or sharing a nonzero link. Packs go group by group in ascending group order, each
    /// group's nearest pack first from where the walk stands (the previous pack's nearest member); a pack's members nearest
    /// first from there.
    TC_GAME_API std::vector<std::vector<uint32>> GatherPacks(Point from, std::vector<Stop> const& stops, float linkYd);

    /// The index of the first threat (in walk order) whose disk the walk from \a from through \a points enters, or -1.
    TC_GAME_API int32 FirstOnWalk(Point from, std::vector<Point> const& points, std::vector<Threat> const& threats);

    /// The index into \a threats of the first threat (nearest \a from along the segment) whose disk the segment from \a from
    /// to \a to enters, or -1. A disk that already holds \a from is not counted (the walker is inside it already).
    /// \a along receives the distance from \a from to the segment's nearest point to that threat.
    TC_GAME_API int32 FirstOnSegment(Point from, Point to, std::vector<Threat> const& threats, float* along = nullptr);

    /// One way round.
    struct Plan
    {
        std::vector<Point> Waypoints;   // walked in order before the approach to the destination (empty: the straight walk is clear)
        float Length = 0.0f;            // the walk from the start through the waypoints to the destination
        bool Blocked = false;           // no way round: a threat's disk holds the destination or a waypoint, or the walk winds too long
        int32 Blocker = -1;             // the threat that blocks it (index into the threats)
        int32 Side = 0;                 // +1 counter-clockwise round the first threat, -1 clockwise, 0 straight
    };

    /// The ways from \a from to \a to round \a threats: the straight walk when no disk is on it, else one plan per side of the
    /// first threat (each later threat on the way is gone round on its shorter side), the shorter unblocked plan first. Each
    /// waypoint is a rim point of the threat's disk every 30 degrees, a yard outside it. At most \a maxWaypoints per plan.
    TC_GAME_API std::vector<Plan> Plans(Point from, Point to, std::vector<Threat> const& threats, uint32 maxWaypoints = 12);
}

#endif // TRINITYCORE_BOT_PULL_APPROACH_H
