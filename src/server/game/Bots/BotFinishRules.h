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

#ifndef TRINITYCORE_BOT_FINISH_RULES_H
#define TRINITYCORE_BOT_FINISH_RULES_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

/// The end of the last creatures of a fight as the next one comes to it. The damage dealers strike the creature with the most health of a stack and the
/// area damage the pack at the tank: a creature nearly dead is the last in both, and strikes on. A few members end it first.
namespace BotFinish
{
    /// A creature the free members together end within this long is ended now.
    constexpr double END_SEC = 12.0;
    /// So many members stay on it as end it in this long, the strongest first.
    constexpr double STRUCK_SEC = 4.0;
    /// One the area damage ends by itself this soon gets nobody.
    constexpr double ALONE_SEC = 2.0;
    /// From the puller's arrival at a pack until that stands at the party.
    constexpr double DRAG_SEC = 5.0;

    struct Left
    {
        double Health = 0.0;            // its shields included
        double HarmPerSec = 0.0;        // `BotPriorityEnemy::Harm`
        double AreaPerSec = 0.0;        // the area damage it takes where it stands
    };

    struct Hand
    {
        double PerSec = 0.0;            // the damage a second of its strikes on one creature
        std::vector<bool> Reaches;      // of each creature left, whether it can strike it
        int On = -1;                    // the one it ends now
        std::vector<bool> Bound = {};   // of each creature left, whether the member's marks are on another one (`BotTargetMarks`); empty: on none
    };

    /// Which of \a left each of \a hands ends, -1 for none: first the one that hits hardest for the health it has left, so that one nearly dead does not
    /// live on beside a hard hitter that takes long; of two alike the one with less health. A member that ends one
    /// already is asked first, so nobody changes over while it lives, and one whose marks are on another creature last.
    inline std::vector<int> Plan(std::vector<Left> const& left, std::vector<Hand> const& hands)
    {
        std::vector<int> ends(hands.size(), -1);
        std::vector<std::size_t> order;
        for (std::size_t at = 0; at < left.size(); ++at)
            if (left[at].Health > 0.0)
                order.push_back(at);
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b)
        {
            double const harmA = left[a].HarmPerSec * left[b].Health, harmB = left[b].HarmPerSec * left[a].Health;
            return harmA != harmB ? harmA > harmB : left[a].Health < left[b].Health;
        });
        for (std::size_t const at : order)
        {
            Left const& creature = left[at];
            if (creature.AreaPerSec * ALONE_SEC >= creature.Health)
                continue;
            std::vector<std::size_t> free;
            double perSec = creature.AreaPerSec;
            for (std::size_t i = 0; i < hands.size(); ++i)
                if (ends[i] < 0 && hands[i].PerSec > 0.0 && at < hands[i].Reaches.size() && hands[i].Reaches[at])
                {
                    free.push_back(i);
                    perSec += hands[i].PerSec;
                }
            if (free.empty() || perSec * END_SEC < creature.Health)
                continue;
            std::stable_sort(free.begin(), free.end(), [&](std::size_t a, std::size_t b)
            {
                bool const onA = hands[a].On == int(at), onB = hands[b].On == int(at);
                bool const boundA = at < hands[a].Bound.size() && hands[a].Bound[at], boundB = at < hands[b].Bound.size() && hands[b].Bound[at];
                return onA != onB ? onA : boundA != boundB ? boundB : hands[a].PerSec > hands[b].PerSec;
            });
            perSec = creature.AreaPerSec;
            for (std::size_t const i : free)
            {
                if (perSec * STRUCK_SEC >= creature.Health)
                    break;
                ends[i] = int(at);
                perSec += hands[i].PerSec;
            }
        }
        return ends;
    }

    /// The seconds until creatures of \a healths are dead at the damage of those who stay with them: \a perSec on one creature, on n of them
    /// n^\a aoeExp times that, shared alike. Infinite when nobody stays.
    inline double EndSec(std::vector<double> healths, double perSec, double aoeExp)
    {
        std::sort(healths.begin(), healths.end());
        double sec = 0.0, dealt = 0.0;
        for (std::size_t i = 0; i < healths.size(); ++i)
        {
            if (healths[i] <= dealt)
                continue;
            if (perSec <= 0.0)
                return std::numeric_limits<double>::infinity();
            double const living = double(healths.size() - i);
            sec += (healths[i] - dealt) * living / (perSec * std::pow(living, aoeExp));
            dealt = healths[i];
        }
        return sec;
    }

    /// Whether a pack is fetched beside creatures dead in \a endSec, the puller at that pack after \a arriveSec: they are dead before it stands at the party.
    constexpr bool EndsBeforePack(double endSec, double arriveSec) { return endSec <= arriveSec + DRAG_SEC; }

    /// Whether the puller leaves a fight for the next pack while one creature lives on: the others are dead in \a othersSec, before it is out of the dealers' reach. The one
    /// left follows the puller it fights, or stands and casts, which needs no tank.
    constexpr double LAST_ONE_SEC = 4.0;
    constexpr bool LeavesLastOne(double othersSec) { return othersSec <= LAST_ONE_SEC; }

    /// Whether a boss waits for the end of a fight: \a others creatures live that no plan brings to it, and none of the pack that the route carries into it
    /// (\a carried) fights. Beside that pack they are part of the boss's pull.
    constexpr bool BossWaits(unsigned carried, unsigned others) { return others && !carried; }

    /// How long the puller counts as having waited at the boss for the members' combat: not at all while he \a waits for the end of a fight, for at most
    /// SETTLE_LONG_MS. A creature that nobody ends by then does not keep the party there.
    constexpr uint32 SETTLE_LONG_MS = 30000;
    constexpr uint32 SettledMs(uint32 ms, bool waits) { return waits && ms < SETTLE_LONG_MS ? 0 : ms; }
}

#endif // TRINITYCORE_BOT_FINISH_RULES_H
