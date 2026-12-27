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

#ifndef TRINITYCORE_BOT_STRIKE_WALK_H
#define TRINITYCORE_BOT_STRIKE_WALK_H

#include "Define.h"
#include <algorithm>

/// The walk of a damage dealer out to the creature its target order names: from the wait point of a gather, the stand or a place in the
/// fight to where it strikes the creature, and back once the order has ended. Plain numbers in, no world read:
/// `BotAI::UpdateOrderedWalk` carries it out, the target planner (`BotTargetPlan`) counts its length.
namespace BotStrikeWalk
{
    /// The yards between two looks at the creature along the way.
    inline constexpr float LOOK_STEP_YD = 2.0f;

    struct View
    {
        bool Ordered = false;           // it holds an accepted order to strike the creature
        bool Strikes = false;           // its strikes reach the creature and it sees it
        bool Held = false;              // its place is at the gather's wait point or stand, which takes it back when it is let go
    };

    enum class Step : uint8
    {
        None,       // its own place and target rules
        Walk,       // towards the creature
        Strike      // it stands and strikes from here
    };

    /// What a dealer does this tick. In reach and sight one whose place is held stays there and strikes; any other fights on by its own rules,
    /// which keep it in reach.
    constexpr Step Next(View const& view)
    {
        if (!view.Ordered)
            return Step::None;
        if (view.Strikes)
            return view.Held ? Step::Strike : Step::None;
        return Step::Walk;
    }

    /// Whether a melee dealer walks to the thick of the pack while its area aura strikes round it (Bladestorm): \a here creatures stand in the
    /// aura's reach, \a there round the best place. It leaves for `STORM_GAIN` more or a pack it reaches none of, and on the way
    /// (\a walking) goes on until it reaches all but one of them.
    inline constexpr int64 STORM_GAIN = 3;
    constexpr bool StormWalks(int64 here, int64 there, bool walking)
    {
        return walking ? there > here + 1 : there >= here + STORM_GAIN || (!here && there > 0);
    }

    /// The yards of a straight walk to a creature \a yd away until the walker, whose strikes reach \a reachYd, reaches and sees it: \a sees tells
    /// whether it does after so many yards. A creature seen from nowhere on the way is walked up to.
    template <typename Sees>
    float WalkYd(float yd, float reachYd, Sees&& sees)
    {
        float const end = std::max(0.0f, yd);
        for (float walked = std::max(0.0f, yd - reachYd); walked < end; walked += LOOK_STEP_YD)
            if (sees(walked))
                return walked;
        return end;
    }
}

#endif // TRINITYCORE_BOT_STRIKE_WALK_H
