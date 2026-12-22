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

#ifndef TRINITYCORE_BOT_CARRY_RULES_H
#define TRINITYCORE_BOT_CARRY_RULES_H

#include <cmath>
#include <cstddef>
#include <vector>

/// Pure rules of the carry lane (`BotCarryOrders`).
namespace BotCarryRules
{
    /// The most damage a second a tank is brought into with a carried pack and its boss, a share of its maximum health: what lands
    /// before Stagger and absorbs, every creature alive (the rates of `bot_gather_incoming`). Above it the tank lives only with
    /// more healing than the healer gives a tank low on health in the recorded pulls.
    constexpr double TANK_LOAD_SHARE = 0.5;

    /// The most damage a second a creature beside a boss lands on the other members, a share of what it lands on the tank: one
    /// that hits the whole party (a Terra Rumbler's Rumbling Ward) adds to the boss's own hits on them until it dies.
    constexpr double OTHERS_SHARE = 0.5;
    constexpr bool HitsTankOnly(double tankPerSec, double othersPerSec)
    {
        return othersPerSec <= tankPerSec * OTHERS_SHARE;
    }

    /// The share of a tank's maximum health that lands on it a second with the pack and the boss alive.
    constexpr double TankLoad(double packPerSec, double bossPerSec, double tankHealth)
    {
        return tankHealth > 0.0 ? (packPerSec + bossPerSec) / tankHealth : 0.0;
    }

    /// Whether the tank holds the pack and the boss together. A pack that adds nothing to the boss's own load always fits.
    constexpr bool TankHolds(double packPerSec, double bossPerSec, double tankHealth)
    {
        return packPerSec <= 0.0 || (tankHealth > 0.0 && TankLoad(packPerSec, bossPerSec, tankHealth) <= TANK_LOAD_SHARE);
    }

    /// How long the puller of a carry gather strikes the pack it drew before it goes for the next one: while \a unstruck creatures of
    /// it have no damage from it, at most this long.
    constexpr unsigned STRIKE_MS = 4000;
    constexpr bool StrikesOn(unsigned unstruck, unsigned sinceJoinedMs)
    {
        return unstruck && sinceJoinedMs < STRIKE_MS;
    }
    /// The same for a gather that is fought where it is drawn to: until the tank has threat on each of the \a untouched creatures of
    /// the pack it walked to, at most the seconds a pack taunted from 30 yd takes into Keg Smash's 15 yd, and only while the tank's
    /// health lets it draw (\a drawsOn). While creatures of it go for a member behind the puller (\a onMembers) it stays longer, whatever
    /// its health: walking on it leaves them to that member.
    constexpr unsigned GATHER_STRIKE_MS = 2500;
    constexpr unsigned GATHER_MEMBER_MS = 5000;
    constexpr bool GatherStrikesOn(unsigned untouched, unsigned onMembers, unsigned sinceJoinedMs, bool drawsOn)
    {
        return (untouched && drawsOn && sinceJoinedMs < GATHER_STRIKE_MS) || (onMembers && sinceJoinedMs < GATHER_MEMBER_MS);
    }

    /// How long the puller's walk has no way round the waiting creatures before they wait no more: the walk leads to what opens
    /// the boss's gate, so neither would end the other. Two answers farther apart than `SHUT_GAP_MS` are two walks.
    constexpr unsigned SHUT_MS = 3000;
    constexpr unsigned SHUT_GAP_MS = 3000;
    struct Shut
    {
        unsigned SinceMs = 0;           // the first of the answers in a row (0: none)
        unsigned LastMs = 0;

        void Note(unsigned nowMs)
        {
            if (!SinceMs || nowMs - LastMs > SHUT_GAP_MS)
                SinceMs = nowMs ? nowMs : 1;
            LastMs = nowMs;
        }
        bool Ends(unsigned nowMs) const { return SinceMs && nowMs - LastMs <= SHUT_GAP_MS && nowMs - SinceMs >= SHUT_MS; }
    };

    /// The walk left to the boss from where its pack is fought until the boss can be pulled (the Mythic+ logs: 40 to 52 yd, the
    /// damage dealers strike the pack there while a member spends the gate's last uses).
    constexpr float STAND_YD = 45.0f;

    struct Point
    {
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };

    /// The point \a yd of walk before the end of \a way; its start when it is shorter.
    inline Point PointBefore(std::vector<Point> const& way, float yd)
    {
        for (std::size_t i = way.size(); i-- > 1;)
        {
            Point const& a = way[i - 1];
            Point const& b = way[i];
            float const length = std::hypot(b.X - a.X, b.Y - a.Y);
            if (length >= yd && length > 0.0f)
            {
                float const f = yd / length;
                return { b.X + (a.X - b.X) * f, b.Y + (a.Y - b.Y) * f, b.Z + (a.Z - b.Z) * f };
            }
            yd -= length;
        }
        return way.empty() ? Point() : way.front();
    }

    /// Whether a member out of the fight goes round every creature nobody has pulled yet on its walk: one more than \a loneYd from the living
    /// tank (\a tankYd, negative without one or for the tank itself), every member of a wiped party, whose walk along the tank's
    /// way cuts its corners into the packs it passed, and the puller on its way to an object (\a ownWay).
    constexpr bool GoesRoundAll(bool ownWay, float tankYd, float loneYd)
    {
        return ownWay || tankYd > loneYd;
    }
}

#endif // TRINITYCORE_BOT_CARRY_RULES_H
