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

#ifndef TRINITYCORE_BOT_LURE_RULES_H
#define TRINITYCORE_BOT_LURE_RULES_H

#include "BotPassageRules.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

/// The decisions on plain values of a member that draws a creature to a place beside a passage's way (`by lure ... at X Y Z`): it taunts the
/// creature from there, faces it while the others run past, and leaps after them.
namespace BotLureRules
{
    using BotPassageRules::Point;

    /// How far behind the last of the others a member that runs keeps: an area heal of theirs that reaches it makes the creature hostile to
    /// its caster, and the member's own drop no longer sends the creature back.
    constexpr float TRAIL_YD = 20.0f;

    /// Whether the member leaves its place now: the last of the others has no more of the way left (\a othersLeftYd) than the member needs to
    /// its end (\a ownYd), a leap of \a leapYd yards counted as the second it takes; without one it comes `TRAIL_YD` behind them. All of them
    /// run \a speed yards a second.
    constexpr bool Leaves(float othersLeftYd, float ownYd, float leapYd, float speed)
    {
        float const leaps = std::min(leapYd, ownYd);
        return othersLeftYd <= ownYd - leaps + (leaps > 0.0f ? BotPassageRules::LEAP_SEC * speed : -TRAIL_YD);
    }

    /// The point of \a way that a member at (\a x, \a y) beside it runs to first: of those \a seen accepts the one on the shortest way to its end;
    /// \a next when it accepts none.
    template <typename Seen>
    std::size_t JoinOf(std::vector<Point> const& way, std::size_t next, float x, float y, Seen&& seen)
    {
        std::size_t best = next;
        float bestYd = 0.0f;
        for (std::size_t i = next; i < way.size(); ++i)
        {
            float const yd = std::hypot(way[i].X - x, way[i].Y - y) + BotPassageRules::LengthOf(way) - BotPassageRules::YardsTo(way, i);
            if ((!bestYd || yd < bestYd) && seen(way[i]))
            {
                best = i;
                bestYd = yd;
            }
        }
        return best;
    }

    struct Landing
    {
        Point To;
        std::size_t Next = 0;           // the point of the way it walks to from there
        float Yd = 0.0f;                // the leap; 0: no place
    };

    /// Where a leap of at most \a leapYd yards from (\a x, \a y) comes farthest along \a way, of the places \a seen accepts.
    template <typename Seen>
    Landing LandingOf(std::vector<Point> const& way, float x, float y, float leapYd, Seen&& seen)
    {
        constexpr float STEP_YD = 2.0f;
        for (std::size_t i = way.size(); i-- > 1;)
        {
            Point const& from = way[i - 1];
            Point const& to = way[i];
            float const yd = std::hypot(to.X - from.X, to.Y - from.Y);
            for (float left = yd; left >= 0.0f; left -= STEP_YD)
            {
                float const share = yd > 0.0f ? left / yd : 0.0f;
                Point at = to;
                at.X = from.X + share * (to.X - from.X);
                at.Y = from.Y + share * (to.Y - from.Y);
                at.Z = from.Z + share * (to.Z - from.Z);
                float const leap = std::hypot(at.X - x, at.Y - y);
                if (leap >= BotPassageRules::LEAP_LEAST_YD && leap <= leapYd && seen(at))
                    return { at, i, leap };
            }
        }
        return {};
    }
}

#endif // TRINITYCORE_BOT_LURE_RULES_H
