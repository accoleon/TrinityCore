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

    /// The aim of a targeted area ability among \a points: the \a aim the caster fights (points.size(): none) while it is within
    /// \a range and another's circle holds no more than `AIM_KEEP` enemies more, else `BestCluster`. Such an ability strikes its
    /// own target harder than the rest: Keg Smash's hit on it is 2.3 to 3.5 times the others' in stored Mythic Keystone runs.
    constexpr std::size_t AIM_KEEP = 2;
    /// With \a ordered the caster is sent to kill \a aim: its own circle is the only one, however few enemies stand in it, and none while it is
    /// past \a range.
    inline std::size_t AimCluster(std::vector<Point> const& points, float radius, float range, std::size_t aim, std::size_t& count, bool ordered = false)
    {
        std::size_t const best = BestCluster(points, radius, range, count);
        if (ordered && aim < points.size())
        {
            count = 0;
            if (points[aim].Dist > range || !points[aim].Counts)
                return points.size();
            for (Point const& other : points)
                if (other.Counts && std::hypot(other.X - points[aim].X, other.Y - points[aim].Y) <= radius)
                    ++count;
            return aim;
        }
        if (best >= points.size() || aim >= points.size() || aim == best || points[aim].Dist > range || !points[aim].Counts)
            return best;
        std::size_t held = 0;
        for (Point const& other : points)
            if (other.Counts && std::hypot(other.X - points[aim].X, other.Y - points[aim].Y) <= radius)
                ++held;
        if (count > held + AIM_KEEP)
            return best;
        count = held;
        return aim;
    }

    struct LinkSpot
    {
        float X = 0.0f;
        float Y = 0.0f;
        std::size_t Count = 0;      // the members its circle holds; 0: no spot
    };

    /// The spot for a ground effect that shares its members' health: the \a radius circle round one of \a points, or round the
    /// middle of two, that holds points[\a must] and the most of them (ties: the nearer to \a must). The centre lies within
    /// \a range of \a caster. The circle is taken \a marginYd smaller, for a step the members make as it lands.
    inline LinkSpot BestLink(std::vector<Point> const& points, std::size_t must, Point const& caster, float radius, float range, float marginYd = 1.0f)
    {
        LinkSpot best;
        if (must >= points.size())
            return best;
        float const reach = radius - marginYd;
        float bestYd = 0.0f;
        for (std::size_t i = 0; i < points.size(); ++i)
            for (std::size_t k = i; k < points.size(); ++k)
            {
                float const x = (points[i].X + points[k].X) * 0.5f;
                float const y = (points[i].Y + points[k].Y) * 0.5f;
                float const mustYd = std::hypot(points[must].X - x, points[must].Y - y);
                if (mustYd > reach || std::hypot(caster.X - x, caster.Y - y) > range)
                    continue;
                std::size_t n = 0;
                for (Point const& other : points)
                    if (std::hypot(other.X - x, other.Y - y) <= reach)
                        ++n;
                if (n > best.Count || (n == best.Count && mustYd < bestYd))
                {
                    best = { x, y, n };
                    bestYd = mustYd;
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

    /// The leg a dash of \a dashYd is long enough for: \a longLegYd with another pack to walk on to, else the dash and
    /// \a drawYd more, so that the walk's last pack is still drawn from range and the puller turns back short of it.
    constexpr float LongLegYd(bool lastLeg, float longLegYd, float dashYd, float drawYd)
    {
        return lastLeg && dashYd + drawYd > longLegYd ? dashYd + drawYd : longLegYd;
    }

    /// A speed spell on the gather walk: with creatures drawn (\a drawn) once \a pack of them attack the tank within the
    /// pack distance (\a packMin or more), or on the walk back; never on the walk to the first pack. With \a drawLeftSec, the
    /// draw still ahead, under \a keepSec it waits for the walk back. A leg of \a legYd as long as LONG_RUN_YD to the next pack is worth it with
    /// a single creature drawn: that pack is met sooner, and the walk back is shorter than the leg.
    constexpr float LONG_RUN_YD = 35.0f;
    inline Pace SpeedPace(bool drawn, unsigned pack, bool regroup, unsigned packMin = 2, float drawLeftSec = 60.0f, float keepSec = 10.0f, float legYd = 0.0f)
    {
        if (!drawn)
            return Pace::Hold;
        if (regroup)
            return Pace::Regroup;
        if (pack < packMin)
            return legYd >= LONG_RUN_YD ? Pace::LongLeg : Pace::Hold;
        return drawLeftSec < keepSec ? Pace::KeepCharge : Pace::Pack;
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
