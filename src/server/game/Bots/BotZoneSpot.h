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

#ifndef TRINITYCORE_BOT_ZONE_SPOT_H
#define TRINITYCORE_BOT_ZONE_SPOT_H

#include "Define.h"
#include <cmath>
#include <optional>
#include <vector>

/// Where a protective area that is placed on the ground (Anti-Magic Zone) goes: the spot that covers the party's members best.
namespace BotZoneSpot
{
    struct Spot
    {
        float X = 0.0f;
        float Y = 0.0f;
    };

    /// One living member and what covering it is worth.
    struct Member
    {
        Spot At;
        float Worth = 1.0f;
    };

    /// The healer keeps the others alive; the tank outlives a hit that is dealt to the party.
    inline constexpr float HealerWorth = 1.75f;
    inline constexpr float TankWorth = 0.5f;
    /// A member this far inside the edge stays covered through a short step.
    inline constexpr float EdgeYd = 1.0f;

    inline float Yards(Spot const& a, Spot const& b) { return std::hypot(a.X - b.X, a.Y - b.Y); }

    /// The spots worth trying: each member's own and the middle of every two that one area can hold.
    inline std::vector<Spot> Candidates(std::vector<Member> const& members, float radiusYd)
    {
        std::vector<Spot> out;
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            out.push_back(members[i].At);
            for (std::size_t j = i + 1; j < members.size(); ++j)
                if (Yards(members[i].At, members[j].At) <= 2.0f * (radiusYd - EdgeYd))
                    out.push_back({ (members[i].At.X + members[j].At.X) / 2.0f, (members[i].At.Y + members[j].At.Y) / 2.0f });
        }
        return out;
    }

    /// The one of \a spots (its index) whose area of \a radiusYd covers the most worth, of equal ones the one nearest to those it covers.
    inline std::optional<std::size_t> Best(std::vector<Spot> const& spots, std::vector<Member> const& members, float radiusYd)
    {
        std::optional<std::size_t> best;
        float bestWorth = 0.0f, bestYards = 0.0f;
        for (std::size_t i = 0; i < spots.size(); ++i)
        {
            float worth = 0.0f, yards = 0.0f;
            for (Member const& member : members)
                if (float const yd = Yards(spots[i], member.At); yd <= radiusYd - EdgeYd)
                {
                    worth += member.Worth;
                    yards += yd;
                }
            if (worth > bestWorth + 0.001f || (best && worth > bestWorth - 0.001f && yards < bestYards - 0.001f))
            {
                best = i;
                bestWorth = worth;
                bestYards = yards;
            }
        }
        return best;
    }
}

#endif // TRINITYCORE_BOT_ZONE_SPOT_H
