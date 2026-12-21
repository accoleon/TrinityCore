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

#ifndef TRINITYCORE_BOT_GATHER_KIT_H
#define TRINITYCORE_BOT_GATHER_KIT_H

#include <cmath>
#include <cstddef>
#include <vector>

/// The free functions behind a tank's gather kit: the enemy cluster a targeted area spell is aimed at
/// (`enemy_cluster` in the rotation DSL) and the pacing of the gather walk's dashes and speed spells
/// (BotAIEncounterWalk.cpp). tests/game/BotGatherKit.cpp checks them offline.
namespace BotGatherKit
{
    struct Point
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Dist = 0.0f;   // from the caster
        bool Counts = true;  // counted in a circle (a centre candidate either way)
    };

    /// Among \a points within \a range of the caster, the one whose \a radius circle holds the most of \a points that count
    /// (itself included when it counts; ties: the nearer to the caster). \a count receives that circle's count (0 with none in range). Returns
    /// the index, or points.size() with none in range.
    inline std::size_t BestCluster(std::vector<Point> const& points, float radius, float range, std::size_t& count)
    {
        count = 0;
        std::size_t best = points.size();
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            if (points[i].Dist > range)
                continue;
            std::size_t n = 0;
            for (Point const& other : points)
                if (other.Counts && std::hypot(other.X - points[i].X, other.Y - points[i].Y) <= radius)
                    ++n;
            if (n > count || (n == count && best < points.size() && points[i].Dist < points[best].Dist))
            {
                best = i;
                count = n;
            }
        }
        return best;
    }

    enum class Pace
    {
        Hold,       // not now
        Heels,      // a creature attacking the tank is about to swing
        LongLeg,    // the leg ahead is long and the last dash is old enough
        Pack,       // the drawn pack runs behind the tank
        Regroup,    // the walk back to the stand
        KeepCharge, // the last charge waits for the walk back
    };

    /// A dash (Roll, Chi Torpedo) on the gather walk with creatures drawn: \a heels attackers within the heels distance,
    /// \a legYd the leg left, \a sinceDashMs since the last gather dash (0: none yet), \a charges banked, \a regroup the
    /// walk back. Dashes are at least \a spacingMs apart, a creature at the heels included; \a keepForRegroup charges wait
    /// for the walk back.
    inline Pace DashPace(unsigned heels, float legYd, unsigned sinceDashMs, int charges, bool regroup,
        float longLegYd = 20.0f, unsigned spacingMs = 3000, int keepForRegroup = 0)
    {
        if (!regroup && charges >= 0 && charges <= keepForRegroup)
            return Pace::KeepCharge;
        if (sinceDashMs && sinceDashMs < spacingMs)
            return Pace::Hold;
        if (heels)
            return Pace::Heels;
        if (legYd >= longLegYd)
            return Pace::LongLeg;
        return Pace::Hold;
    }

    /// A speed spell on the gather walk: with creatures drawn (\a drawn) once \a pack of them attack the tank within the
    /// pack distance (\a packMin or more), or on the walk back; never on the walk to the first pack.
    inline Pace SpeedPace(bool drawn, unsigned pack, bool regroup, unsigned packMin = 2)
    {
        if (!drawn)
            return Pace::Hold;
        if (regroup)
            return Pace::Regroup;
        return pack >= packMin ? Pace::Pack : Pace::Hold;
    }

    inline char const* PaceName(Pace pace)
    {
        switch (pace)
        {
            case Pace::Heels:      return "heels";
            case Pace::LongLeg:    return "long_leg";
            case Pace::Pack:       return "pack";
            case Pace::Regroup:    return "regroup";
            case Pace::KeepCharge: return "kept_for_regroup";
            default:               return "gather_pace";
        }
    }
}

#endif // TRINITYCORE_BOT_GATHER_KIT_H
