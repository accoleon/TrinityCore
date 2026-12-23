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

#ifndef TRINITYCORE_BOT_CROSS_RULES_H
#define TRINITYCORE_BOT_CROSS_RULES_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

/// The decisions of the nav-link crossing lane (`BotCrossOrders`) on plain values, so they are tested offline: which mouth a
/// member stands in, whether its walk needs the link, which mouth it walks to, how long an approach and a hop last, and how
/// two navmesh islands are joined by a chain of links.
namespace BotCrossRules
{
    struct Point
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };
    inline float Gap(Point const& a, Point const& b)
    {
        return std::sqrt((a.X - b.X) * (a.X - b.X) + (a.Y - b.Y) * (a.Y - b.Y) + (a.Z - b.Z) * (a.Z - b.Z));
    }
    constexpr float NO_WAY = std::numeric_limits<float>::max();

    /// The pathfinder's answer for one walk.
    struct Walk
    {
        bool Built = false;             // `CalculatePath` returned a path
        bool Normal = false;            // PATHFIND_NORMAL alone: it reaches its target
        bool Incomplete = false;        // it stops short
        bool NoPath = false;
        bool FarFromPoly = false;       // its start or its end lies off the navmesh
        bool FarStart = false;          // its start does
        bool NotUsingPath = false;
        bool OnePolygon = false;        // it never leaves its first polygon
        bool Capped = false;            // cut at the polygon cap: only the first stretch of a long walk
        Point End;
    };

    // ---- the mouth ----------------------------------------------------------------------------------------------------

    /// A bot this far below a swim link's far mouth (the shore) is in the pool's depth, where the link's mouth holds it: never
    /// one that wades at the surface or stands on the shore.
    constexpr float SWIM_BELOW_SHORE_YD = 5.0f;
    constexpr bool SunkBelow(float z, float shoreZ) { return z <= shoreZ - SWIM_BELOW_SHORE_YD; }

    /// One mouth as the bot stands to it.
    struct Mouth
    {
        float DistSq = 0.0f;
        float Radius = 0.0f;
        bool Swim = false;
        bool Sunk = false;              // a swim mouth: the bot is sunk below its shore
        bool Cooling = false;           // the link is on the bot's cooldown
    };
    /// Whether \a mouth is the one the bot stands in: the first that holds it. `swim` mouths overlap (they cover a pool's bed
    /// between them): of those the nearest is taken.
    constexpr bool TakesMouth(bool chosen, bool chosenSwim, float chosenDistSq, Mouth const& mouth)
    {
        if (chosen && !(chosenSwim && mouth.Swim))
            return false;
        if (mouth.Swim && !mouth.Sunk)
            return false;
        if (mouth.DistSq > mouth.Radius * mouth.Radius || (chosen && mouth.DistSq >= chosenDistSq))
            return false;
        return !mouth.Cooling;
    }

    /// The tank stands "in" a use link's mouth for its members within the link's radius plus this (its use_link hold stands on
    /// the radius).
    constexpr float TANK_MOUTH_SLACK_YD = 3.0f;
    /// A member does not use a use link while its run's tank stands in that link's near mouth: the tank's hold decides the hop
    /// and the members follow it across.
    constexpr bool TankHoldsMouth(float tankYd, float radius) { return tankYd <= radius + TANK_MOUTH_SLACK_YD; }

    /// A member does not use a use link ahead of its tank either: \a tankReached, its own walk leads to the tank on this side of the link, and
    /// \a tankComes, the tank is on its way over the link whose far mouth the member stands at (it is waited for there, no link leads the
    /// member back). \a runBack: a recovery's own walk.
    constexpr bool WaitsForTank(bool isTank, bool withTank, bool runBack, bool tankReached, bool tankComes)
    {
        return !isTank && !withTank && !runBack && (tankReached || tankComes);
    }
    /// A member stands at the far mouth of a link within this.
    constexpr float FAR_MOUTH_YD = 40.0f;

    // ---- whether the link is taken ------------------------------------------------------------------------------------

    /// What the bot's own walk to its target says of the link whose mouth it stands in.
    enum class Take : uint8
    {
        No,
        Yes,
        AskFarSide,                     // a use link and no path: only when the far mouth is nearer the target (`FarSideTakes`)
        AskMesh                         // the walk gains ground: only when the mesh does not cross here (`MeshCrosses`) and the
                                        // far side's walk ends nearer the target than the bot's own (`FarSideTakes`)
    };
    /// \a chained: the target lies on another navmesh island and a chain of links joins the two (`ShortestChain`); the link is
    /// then taken when it is the chain's first crossing from this mouth (\a chainHere) and never otherwise: a bot that has just
    /// crossed stands in the far mouth, its walk ends no nearer, and the rules below would take the link back. A swim link is
    /// taken whatever the walk says: the navmesh snaps a target above the pool onto the bed below it. \a startGap and \a endGap:
    /// the target's distance from the bot and from the end of its walk.
    constexpr Take TakeOf(bool swim, bool chained, bool chainHere, Walk const& own, bool useLink, float startGap, float endGap)
    {
        if (swim)
            return Take::Yes;
        if (chained)
            return chainHere ? Take::Yes : Take::No;
        if (!own.Built || own.NoPath || own.FarFromPoly)
            return useLink ? Take::AskFarSide : Take::Yes;
        if (own.Incomplete)
            return endGap >= startGap - 1.0f ? Take::Yes : Take::AskMesh;
        return Take::No;
    }
    /// Whether the navmesh itself walks from the bot to the far mouth: a walk that stops short of it stands where the mesh does
    /// not cross (Shadowfang Keep's loft ramp).
    inline bool MeshCrosses(Walk const& toFar, Point const& far, float radius)
    {
        return toFar.Normal && Gap(toFar.End, far) <= radius;
    }
    /// The far side's walk to the target ends nearer it than \a gap, by more than a yard.
    constexpr bool FarSideTakes(float farGap, float gap) { return farGap < gap - 1.0f; }

    /// A `walk` or `drop` hop walks to its near mouth first (the lip of a ramp, the edge of a drop); a `swim` hop rises to the
    /// surface above it. A use link has no hop of its own.
    constexpr bool ViaMouth(bool useLink, bool walkOrDrop, bool swim, float toNear2d)
    {
        return !useLink && ((walkOrDrop && toNear2d > 0.5f) || swim);
    }

    // ---- the walk to a near mouth -------------------------------------------------------------------------------------

    /// How far (3D) a near mouth may be; a use link's object is where the server's script puts it, so its mouth is approached
    /// from much farther (Den of Nalorakk's snow Ethereal Pyre from the whole dream wing).
    constexpr float APPROACH_YD = 40.0f;
    constexpr float USE_APPROACH_YD = 400.0f;
    /// A walk that stops within this of its target needs no link, and a far side must end this much nearer than it.
    constexpr float APPROACH_SHORT_YD = 5.0f;
    constexpr float APPROACH_GAIN_YD = 2.0f;

    /// What the bot's own walk leaves to the target. \a Capped: the walk is cut at the polygon cap, which does not say it is
    /// short, and only a use link may be the way.
    struct OwnWalk
    {
        bool NeedsLink = false;
        bool Capped = false;
        float Gap = 0.0f;
    };
    constexpr OwnWalk OwnWalkOf(Walk const& own, float botGap, float endGap)
    {
        if (own.Built && own.Normal)
            return {};
        OwnWalk left;
        left.Capped = own.Incomplete && own.Capped;
        // A walk that never leaves the bot's own polygon ends at the target in `End`: the bot's own gap is what it left.
        bool const nowhere = left.Capped || !own.Built || own.NoPath || own.FarFromPoly || (own.Incomplete && own.OnePolygon);
        left.Gap = nowhere ? botGap : endGap;
        left.NeedsLink = left.Gap > APPROACH_SHORT_YD;
        return left;
    }

    /// Whether a near mouth \a toNear away is one to walk to: in the mouth the crossing decides, past the reach the mouth serves
    /// another part of the map.
    constexpr bool InApproachReach(float toNear, float radius, bool useLink)
    {
        return toNear > radius && toNear <= (useLink ? USE_APPROACH_YD : APPROACH_YD);
    }
    /// Past the polygon cap only a use link whose far mouth itself stands nearer the target than the bot is a way.
    constexpr bool CappedAllows(bool capped, bool useLink, float farMouthGap, float ownGap)
    {
        return !capped || (useLink && farMouthGap < ownGap - APPROACH_GAIN_YD);
    }
    /// The far side's walk ends nearer the target than the bot's own walk does, and than the best far side so far.
    constexpr bool FarSideWins(float farGap, float ownGap, bool hasBest, float bestGap)
    {
        return farGap < ownGap - APPROACH_GAIN_YD && !(hasBest && farGap >= bestGap);
    }

    /// The walk to the near mouth: it ends in the mouth, it may be the first stretch of a long walk (the wider corridor search
    /// decides; a use link only), or it is none.
    enum class NearWalk : uint8 { Reaches, AskLong, None };
    constexpr NearWalk NearWalkOf(Walk const& walk, float endGap, float radius, bool useLink)
    {
        if (walk.Normal && endGap <= radius)
            return NearWalk::Reaches;
        return useLink && walk.Incomplete && !walk.NoPath && !walk.NotUsingPath ? NearWalk::AskLong : NearWalk::None;
    }

    /// How long one approach may last: a use link's walk is held by a fight on the way, a walk cut at the polygon cap goes leg
    /// after leg (about 600 yd in the Den of Nalorakk).
    constexpr uint32 APPROACH_MS = 20000;
    constexpr uint32 LINK_APPROACH_MS = 120000;
    constexpr uint32 LONG_APPROACH_MS = 300000;
    constexpr uint32 ApproachMs(bool longWalk, bool useLink, bool chain)
    {
        return longWalk ? LONG_APPROACH_MS : useLink || chain ? LINK_APPROACH_MS : APPROACH_MS;
    }

    /// How near its first target the target of a held approach stays.
    constexpr float APPROACH_TARGET_YD = 2.0f;
    /// Whether the approach a member holds is still for what is asked now.
    struct HeldFor
    {
        bool Same = false;
        bool ChaseChanged = false;      // it is another creature's chase, or a chase took over: the link stays open
    };
    /// The walk to a use link's mouth is held while the target moves (the anchor stands on the far side and walks on), a chain's
    /// for every caller but a chase; a chase's is held for its creature wherever it moves. Any other target may move less than
    /// `APPROACH_TARGET_YD` along each axis (its height can change with where the bot stands).
    constexpr HeldFor HeldForOf(bool useLink, bool chain, bool chaseAsks, bool heldForCreature, bool asksForCreature, bool sameCreature,
        float movedX, float movedY)
    {
        bool const keeps = useLink || (chain && !asksForCreature && !chaseAsks);
        bool const changed = !keeps && !sameCreature;
        bool const near = movedX <= APPROACH_TARGET_YD && movedX >= -APPROACH_TARGET_YD && movedY <= APPROACH_TARGET_YD && movedY >= -APPROACH_TARGET_YD;
        return { !changed && (keeps || (heldForCreature && sameCreature) || near), changed };
    }

    /// More than this of z between two samples about a second apart is a fall or a knockback: no walk climbs or descends that
    /// fast, and a drift from the start's z does not release a long approach.
    constexpr float FALL_YD = 10.0f;
    constexpr bool Fell(bool sampled, float lastZ, float z) { return sampled && (z - lastZ > FALL_YD || lastZ - z > FALL_YD); }

    /// Why a held use or chain approach is released: the link stopped being the way.
    enum class Release : uint8 { None, OwnPathNormal, OwnPathShort, FarNoNearer };
    constexpr Release ReleaseOf(Walk const& own, float endGap, bool chain, float farMouthGap, float botGap)
    {
        if (own.Built && own.Normal)
            return Release::OwnPathNormal;
        if (!own.NoPath && !own.FarFromPoly && !(own.Incomplete && own.OnePolygon) && endGap <= APPROACH_SHORT_YD)
            return Release::OwnPathShort;
        if (!chain && farMouthGap >= botGap)
            return Release::FarNoNearer;
        return Release::None;
    }

    /// The walk to a mouth other than a use link's is given up when it cut its distance by less than `STUCK_GAIN_YD` for
    /// `STUCK_MS` (the steer refuses every leg from a ledge off the navmesh).
    constexpr uint32 STUCK_MS = 6000;
    constexpr float STUCK_GAIN_YD = 1.0f;
    enum class Progress : uint8 { Gained, Waits, Stuck };
    constexpr Progress ProgressOf(bool clockRuns, float toMouth, float bestYd, uint32 sinceMs)
    {
        if (!clockRuns || toMouth < bestYd - STUCK_GAIN_YD)
            return Progress::Gained;
        return sinceMs >= STUCK_MS ? Progress::Stuck : Progress::Waits;
    }

    /// What the end of an approach leaves behind: a changed chase and a chain whose time ran out plan again at once, another
    /// link not reached is not approached again within the crossing's cooldown, a use link and one reached stay open.
    enum class After : uint8 { Open, ProbeNow, Cooldown };
    constexpr After AfterOf(bool chaseChanged, bool chain, bool inMouth, bool useLink)
    {
        return chaseChanged || chain ? After::ProbeNow : !inMouth && !useLink ? After::Cooldown : After::Open;
    }

    // ---- the hop ------------------------------------------------------------------------------------------------------

    /// How long one hop may stay in flight, and how close to the far mouth counts as crossed. A use link's member walks to the
    /// object, uses it and waits out the server's script.
    constexpr uint32 HOP_MS = 12000;
    constexpr uint32 USE_HOP_MS = 45000;
    constexpr float ARRIVE_YD = 3.0f;

    /// A hop yields to a mechanic (a hazard's escape owns the feet) and to a wipe, unless the member's own recovery order took it.
    constexpr bool HopYields(bool movementOverridden, bool wipe, bool ownRecovery) { return movementOverridden || (wipe && !ownRecovery); }

    enum class HopEnd : uint8 { Open, Crossed, TimedOut };
    constexpr HopEnd HopEndOf(float toFar, bool timeUp) { return toFar <= ARRIVE_YD ? HopEnd::Crossed : timeUp ? HopEnd::TimedOut : HopEnd::Open; }

    /// How far past the length of its link a member in a hop may stand from the link's mouths.
    constexpr float ELSEWHERE_YD = 40.0f;
    /// Whether something else took the member away (a teleport, a summon): the walk back to the link would start from another part of
    /// the map. A member that waits for the server's script after the use (\a used) is that script's to move.
    constexpr bool TakenElsewhere(bool used, float toNear, float toFar, float mouthToFar)
    {
        return !used && toNear > mouthToFar + ELSEWHERE_YD && toFar > mouthToFar + ELSEWHERE_YD;
    }

    /// Whether the hop's first leg is walked: a swim hop's at the surface point (\a toNear3d, never on the bed below it), any
    /// other's within half a yard of the near mouth or once the bot stands no farther from the far mouth than the near mouth does.
    constexpr bool FirstLegDone(bool swim, float toNear3d, float toNear2d, float toFar2d, float mouthToFar2d)
    {
        return swim ? toNear3d <= 1.0f : toNear2d <= 0.5f || toFar2d <= mouthToFar2d;
    }

    // ---- the members of the tank that crosses -------------------------------------------------------------------------

    /// How long after the run's tank used a use link its followers on the near side walk to that link, and how far (2D) from it
    /// such a follower is parted.
    constexpr uint32 FOLLOW_MS = 120000;
    constexpr float PARTED_YD = 15.0f;
    enum class Follow : uint8 { None, InMouth, Crossed };
    constexpr Follow FollowOf(bool anchorInMouth, bool tankUsedIt, uint32 usedAgoMs, float toNear2d, float toFar2d, float toAnchor2d)
    {
        if (anchorInMouth)
            return Follow::InMouth;
        return tankUsedIt && usedAgoMs < FOLLOW_MS && toNear2d < toFar2d && toAnchor2d > PARTED_YD ? Follow::Crossed : Follow::None;
    }

    // ---- the stall probe ----------------------------------------------------------------------------------------------

    /// How long a bot may stand within a yard of where it was before the crossing is asked against the target it cannot close
    /// on: past a melee re-position, under any of the run's own hold clocks.
    constexpr uint32 STALL_MS = 4000;
    enum class Stall : uint8 { Moved, Waits, Asks };
    constexpr Stall StallOf(bool clockRuns, float movedSq, uint32 stoodMs)
    {
        if (!clockRuns || movedSq > 1.0f)
            return Stall::Moved;
        return stoodMs < STALL_MS ? Stall::Waits : Stall::Asks;
    }

    // ---- the chain of links between two navmesh islands ---------------------------------------------------------------

    /// One direction of a link whose two mouths lie on two different islands.
    struct Crossing
    {
        Point Near;
        Point Far;
        int32 NearIsland = -1;
        int32 FarIsland = -1;
        bool Cooling = false;           // on the bot's cooldown: no first crossing
    };
    /// The shortest chain of \a crossings from the bot (\a from, on island \a start) to the target (\a to, on island \a goal), as
    /// indexes in order; empty for none. Its length \a total is measured in straight legs through every near and far mouth.
    inline std::vector<std::size_t> ShortestChain(std::vector<Crossing> const& crossings, int32 start, int32 goal, Point const& from,
        Point const& to, float& total)
    {
        std::size_t const count = crossings.size();
        std::size_t const none = count;
        // The length from the bot to each crossing's far mouth.
        std::vector<float> dist(count, NO_WAY);
        std::vector<std::size_t> parent(count, none);
        std::vector<bool> done(count, false);
        for (std::size_t i = 0; i < count; ++i)
            if (crossings[i].NearIsland == start && !crossings[i].Cooling)
                dist[i] = Gap(crossings[i].Near, from) + Gap(crossings[i].Far, crossings[i].Near);
        std::size_t best = none;
        total = NO_WAY;
        for (;;)
        {
            std::size_t u = none;
            for (std::size_t i = 0; i < count; ++i)
                if (!done[i] && dist[i] < NO_WAY && (u == none || dist[i] < dist[u]))
                    u = i;
            if (u == none)
                break;
            done[u] = true;
            Crossing const& at = crossings[u];
            if (at.FarIsland == goal)
            {
                float const length = dist[u] + Gap(to, at.Far);
                if (length < total)
                {
                    total = length;
                    best = u;
                }
                continue;
            }
            for (std::size_t v = 0; v < count; ++v)
            {
                Crossing const& next = crossings[v];
                if (done[v] || next.NearIsland != at.FarIsland || next.FarIsland == start)
                    continue;
                float const length = dist[u] + Gap(next.Near, at.Far) + Gap(next.Far, next.Near);
                if (length < dist[v])
                {
                    dist[v] = length;
                    parent[v] = u;
                }
            }
        }
        std::vector<std::size_t> chain;
        for (std::size_t c = best; c != none; c = parent[c])
            chain.push_back(c);
        std::reverse(chain.begin(), chain.end());
        return chain;
    }
}

#endif // TRINITYCORE_BOT_CROSS_RULES_H
