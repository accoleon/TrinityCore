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

#ifndef TRINITYCORE_BOT_MELEE_SPOT_H
#define TRINITYCORE_BOT_MELEE_SPOT_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

/// Where round its target a melee damage dealer stands so that the attacks that strike round itself reach the pack as well.
namespace BotMeleeSpot
{
    /// The reach of the attacks round the member (Shuriken Storm, Black Powder, Secret Technique).
    constexpr float STRIKE_YD = 10.0f;
    /// Creatures more that a turn round the target has to reach.
    constexpr uint32 TURN_GAIN = 2;
    /// The nearest a spot lies to the target's front, and the step between two spots.
    constexpr float OFF_FRONT_RAD = 3.14159265f / 3.0f;
    constexpr float STEP_RAD = 3.14159265f / 9.0f;

    struct Point
    {
        float X = 0.0f;
        float Y = 0.0f;
    };

    struct Ring
    {
        Point Target;
        float Facing = 0.0f;        // the target's
        float ReachYd = 0.0f;       // the member's distance to it
    };

    inline Point At(Ring const& ring, float angle)
    {
        return { ring.Target.X + std::cos(ring.Facing + angle) * ring.ReachYd, ring.Target.Y + std::sin(ring.Facing + angle) * ring.ReachYd };
    }

    inline uint32 Struck(Ring const& ring, float angle, std::vector<Point> const& creatures)
    {
        Point const spot = At(ring, angle);
        return uint32(std::count_if(creatures.begin(), creatures.end(),
            [&](Point const& one) { return std::hypot(one.X - spot.X, one.Y - spot.Y) <= STRIKE_YD; }));
    }

    /// The angle off the target's facing where the member's own area attacks reach the most of \a creatures; nothing while \a preferred
    /// reaches nearly as many. \a held, the angle turned to before, stays while no other reaches `TURN_GAIN` more. Of angles that reach
    /// as many the one farthest off the target's front is taken, and of two sides the one \a now, the member's own angle, is on.
    /// \a stands: whether the member can stand there.
    template<typename Stands>
    std::optional<float> PackAngle(Ring const& ring, std::vector<Point> const& creatures, float preferred, std::optional<float> held, float now, Stands const& stands)
    {
        constexpr float FULL_RAD = 2.0f * 3.14159265f;
        uint32 const atPreferred = Struck(ring, preferred, creatures);
        uint32 const atHeld = held ? Struck(ring, *held, creatures) : 0;
        struct Spot { float Angle; uint32 Reached; float OffFront; float Walk; };
        std::vector<Spot> spots;
        for (float angle = OFF_FRONT_RAD; angle <= FULL_RAD - OFF_FRONT_RAD + 0.01f; angle += STEP_RAD)
        {
            float const turn = std::fabs(std::remainder(angle - now, FULL_RAD));
            spots.push_back({ angle, Struck(ring, angle, creatures), std::min(angle, FULL_RAD - angle), turn });
        }
        std::sort(spots.begin(), spots.end(), [](Spot const& left, Spot const& right)
        {
            if (left.Reached != right.Reached)
                return left.Reached > right.Reached;
            if (std::fabs(left.OffFront - right.OffFront) > 0.01f)
                return left.OffFront > right.OffFront;
            return left.Walk < right.Walk;
        });
        bool const keepsHeld = held && atHeld > atPreferred;
        uint32 const floor = keepsHeld ? atHeld : atPreferred;
        for (Spot const& spot : spots)
        {
            if (spot.Reached < floor + TURN_GAIN)
                break;
            if (stands(spot.Angle))
                return spot.Angle;
        }
        return keepsHeld ? held : std::nullopt;
    }
}

#endif // TRINITYCORE_BOT_MELEE_SPOT_H
