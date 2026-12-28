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

#ifndef TRINITYCORE_BOT_STRIKE_SHARE_H
#define TRINITYCORE_BOT_STRIKE_SHARE_H

#include "Define.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <span>

/// Which of several alike creatures that burn the party until they are dead each damage dealer strikes first: each second of each of them costs the
/// party health, and those of several at once more than as many one after the other, between which the members are healed. The share-out with the
/// least cost is taken. Plain numbers in, no world read: the target planner
/// (`BotTargetPlan`) fills them.
namespace BotStrikeShare
{
    /// More hands or marks than these are not shared out here: the search looks at every share-out.
    inline constexpr std::size_t MOST_HANDS = 4;
    inline constexpr std::size_t MOST_MARKS = 4;
    /// A dealer that turns to another creature strikes it for the first time after this, its walk aside.
    inline constexpr float TURN_SEC = 1.0f;
    /// A second with some of the creatures alive costs their number to this power. At 1 all marks are begun at once and die late together; at 2 the dealers
    /// kill one after the other and the last lives long.
    inline constexpr float AT_ONCE = 1.5f;

    struct Mark
    {
        float Health = 0.0f;
        float X = 0.0f;
        float Y = 0.0f;
    };

    struct Hand
    {
        float PerSec = 0.0f;
        std::array<float, MOST_MARKS> WalkSec{};    // until its strikes reach each mark from where it stands; negative: it is no mark for it
        int On = -1;                                // the mark it strikes already and stays on
        bool Ranged = false;                        // it walks from mark to mark only as far as from where it stands
    };

    struct Choice
    {
        std::array<int, MOST_HANDS> On{ -1, -1, -1, -1 };
        float Cost = std::numeric_limits<float>::max();
    };

    /// What the \a marks cost when the \a hands begin on \a on, and each goes on to the nearest one left when its own is dead.
    inline float CostOf(std::span<Hand const> hands, std::span<Mark const> marks, std::array<int, MOST_HANDS> on, float runYdPerSec)
    {
        std::array<float, MOST_MARKS> left{};
        std::array<bool, MOST_MARKS> lives{};
        std::array<float, MOST_HANDS> strikesAt{};
        for (std::size_t m = 0; m < marks.size(); ++m)
        {
            left[m] = marks[m].Health;
            lives[m] = true;
        }
        for (std::size_t h = 0; h < hands.size(); ++h)
            strikesAt[h] = on[h] < 0 ? 0.0f : std::max(0.0f, hands[h].WalkSec[on[h]]) + (hands[h].On == on[h] ? 0.0f : TURN_SEC);
        float now = 0.0f, sum = 0.0f;
        for (std::size_t dead = 0; dead < marks.size(); ++dead)
        {
            // The mark that dies next by those that strike it and those still on the way to it.
            int next = -1;
            float nextAt = std::numeric_limits<float>::max();
            for (std::size_t m = 0; m < marks.size(); ++m)
            {
                if (!lives[m])
                    continue;
                float at = now, health = left[m];
                for (;;)
                {
                    float perSec = 0.0f, joinsAt = std::numeric_limits<float>::max();
                    for (std::size_t h = 0; h < hands.size(); ++h)
                        if (on[h] == int(m))
                        {
                            if (strikesAt[h] <= at)
                                perSec += hands[h].PerSec;
                            else
                                joinsAt = std::min(joinsAt, strikesAt[h]);
                        }
                    float const deadAt = perSec > 0.0f ? at + health / perSec : std::numeric_limits<float>::max();
                    if (deadAt <= joinsAt)
                    {
                        if (deadAt < nextAt)
                        {
                            next = int(m);
                            nextAt = deadAt;
                        }
                        break;
                    }
                    health -= perSec * (joinsAt - at);
                    at = joinsAt;
                }
            }
            if (next < 0)
                return std::numeric_limits<float>::max();
            for (std::size_t h = 0; h < hands.size(); ++h)
                if (on[h] >= 0 && on[h] != next)
                    left[on[h]] = std::max(0.0f, left[on[h]] - hands[h].PerSec * std::max(0.0f, nextAt - std::max(now, strikesAt[h])));
            lives[next] = false;
            sum += std::pow(float(marks.size() - dead), AT_ONCE) * (nextAt - now);
            now = nextAt;
            for (std::size_t h = 0; h < hands.size(); ++h)
            {
                if (on[h] != next)
                    continue;
                on[h] = -1;
                float best = std::numeric_limits<float>::max();
                for (std::size_t m = 0; m < marks.size(); ++m)
                {
                    if (!lives[m] || hands[h].WalkSec[m] < 0.0f)
                        continue;
                    float const walkSec = hands[h].Ranged ? hands[h].WalkSec[m]
                        : std::hypot(marks[m].X - marks[next].X, marks[m].Y - marks[next].Y) / std::max(1.0f, runYdPerSec);
                    if (walkSec < best)
                    {
                        best = walkSec;
                        on[h] = int(m);
                        strikesAt[h] = now + TURN_SEC + walkSec;
                    }
                }
            }
        }
        return sum;
    }

    /// The share-out with the least cost; a hand that has a mark keeps it. No hand is left without one it can strike.
    inline Choice Share(std::span<Hand const> hands, std::span<Mark const> marks, float runYdPerSec)
    {
        Choice best;
        if (hands.empty() || hands.size() > MOST_HANDS || marks.empty() || marks.size() > MOST_MARKS)
            return best;
        std::array<int, MOST_HANDS> on{ -1, -1, -1, -1 };
        auto const look = [&](auto const& self, std::size_t h) -> void
        {
            if (h == hands.size())
            {
                float const cost = CostOf(hands, marks, on, runYdPerSec);
                if (best.On[0] < 0 || cost < best.Cost)
                {
                    best.On = on;
                    best.Cost = cost;
                }
                return;
            }
            for (std::size_t m = 0; m < marks.size(); ++m)
                if (hands[h].On >= 0 ? hands[h].On == int(m) : hands[h].WalkSec[m] >= 0.0f)
                {
                    on[h] = int(m);
                    self(self, h + 1);
                }
        };
        look(look, 0);
        return best;
    }
}

#endif // TRINITYCORE_BOT_STRIKE_SHARE_H
