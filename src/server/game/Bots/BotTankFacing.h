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

#ifndef TRINITYCORE_BOT_TANK_FACING_H
#define TRINITYCORE_BOT_TANK_FACING_H

#include <cmath>
#include <vector>

/// A tank's facing toward its pack as a free function of bearings (radians, absolute): a player dodges, parries and
/// blocks only an attacker inside its front half (`Unit::RollMeleeOutcomeAgainst`, `HasInArc(pi)`), so the tank turns as
/// far as its swing arc lets it toward the attackers in melee reach that stand outside that half. BotAIFacing.cpp calls
/// it; tests/game/BotTankFacing.cpp checks it offline.
namespace BotTankFacing
{
    /// \a a - \a b folded into (-pi, pi].
    inline float AngleDiff(float a, float b)
    {
        constexpr float Pi = 3.14159265358979323846f;
        float d = std::fmod(a - b, 2.0f * Pi);
        if (d <= -Pi)
            d += 2.0f * Pi;
        else if (d > Pi)
            d -= 2.0f * Pi;
        return d;
    }

    /// How many of \a attackers lie inside the front half of facing \a orientation.
    inline unsigned InFront(float orientation, std::vector<float> const& attackers)
    {
        constexpr float HalfPi = 1.57079632679489661923f;
        unsigned count = 0;
        for (float const bearing : attackers)
            if (std::fabs(AngleDiff(bearing, orientation)) < HalfPi)
                ++count;
        return count;
    }

    /// The facing within \a maxOffset of \a targetBearing (the swing arc the target must stay in, less a margin) that puts
    /// the most of \a attackers in front, the one nearest the target's bearing among equals; \a targetBearing itself when
    /// no turn puts more in front. Offsets are tried in steps of \a step.
    inline float PackFacing(float targetBearing, std::vector<float> const& attackers, float maxOffset, float step = 0.0436f)
    {
        unsigned best = InFront(targetBearing, attackers);
        float bestOffset = 0.0f;
        if (best == attackers.size() || step <= 0.0f)
            return targetBearing;
        for (float magnitude = step; magnitude <= maxOffset + 1e-4f; magnitude += step)
            for (float const sign : { 1.0f, -1.0f })
            {
                unsigned const count = InFront(targetBearing + sign * magnitude, attackers);
                if (count > best)
                {
                    best = count;
                    bestOffset = sign * magnitude;
                }
            }
        return targetBearing + bestOffset;
    }
}

#endif // TRINITYCORE_BOT_TANK_FACING_H
