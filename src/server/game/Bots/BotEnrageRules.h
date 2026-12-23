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

#ifndef TRINITYCORE_BOT_ENRAGE_RULES_H
#define TRINITYCORE_BOT_ENRAGE_RULES_H

#include "Define.h"
#include <algorithm>
#include <cstddef>
#include <vector>

/// When a party takes a stacking enrage off an enemy, free of units: the offline tests, the projected fights of
/// `BotGatherProjection` and the live plan (`BotRotationMgr::EnrageTarget`) run the same code.
///
/// A removal takes every stack off and comes back after its cooldown, and creatures that die beside the enraged one add stacks to it. One
/// spent on the first stack leaves all the later ones standing until the next: the removal waits for the deaths that are near.
namespace BotEnrageRules
{
    /// The enrage a creature gives when it dies: \a Bonus of the bearer's damage a stack, to creatures of \a Entries (empty: every one) within \a RadiusYd.
    struct DeathEnrage
    {
        uint32 Spell = 0;
        double Bonus = 0.0;
        double RadiusYd = 0.0;
        std::vector<uint32> Entries;

        bool Strengthens(uint32 entry) const { return Entries.empty() || std::find(Entries.begin(), Entries.end(), entry) != Entries.end(); }
    };

    /// An enemy that an enrage strengthens.
    struct Bearer
    {
        double Stacks = 0.0;                // now
        double LifeSec = 0.0;               // until it dies
        std::vector<double> ComingSec;      // until each death that adds a stack, in any order
        double Worth = 1.0;                 // the damage a second one stack adds
        double Bonus = 0.0;                 // the share of its own damage one stack adds
    };

    /// A member's spell that takes an enrage off.
    struct Remover
    {
        double ReadySec = 0.0;
        double CooldownSec = 0.0;
        uint32 Order = 0;                   // the lower one goes first: what its global cooldown costs the party
        std::vector<std::size_t> Reach;     // the bearers it reaches now
    };

    constexpr std::size_t NOBODY = std::size_t(-1);

    /// The stacks times seconds \a bearer fights with when a removal comes \a afterSec from now and the next one \a againSec after it.
    inline double StackSeconds(Bearer const& bearer, double afterSec, double againSec)
    {
        double const end = std::min(afterSec + againSec, bearer.LifeSec);
        double sum = bearer.Stacks * std::min(afterSec, bearer.LifeSec);
        for (double const at : bearer.ComingSec)
            sum += at <= afterSec ? std::min(afterSec, bearer.LifeSec) - std::min(at, bearer.LifeSec) : std::max(0.0, end - at);
        return sum;
    }

    /// Whether the removal is worth more now than after any of the deaths to come.
    inline bool Due(Bearer const& bearer, double againSec)
    {
        if (bearer.Stacks <= 0.0)
            return false;
        double const now = StackSeconds(bearer, 0.0, againSec);
        return std::none_of(bearer.ComingSec.begin(), bearer.ComingSec.end(), [&](double at)
        {
            return at < bearer.LifeSec && StackSeconds(bearer, at, againSec) < now;
        });
    }

    /// Which bearer each of \a removers takes the enrage off now (NOBODY: none). The bearers with the most to lose are served first, each by
    /// the ready remover in reach with the lowest order. With more ready removers than bearers the next removal is there at once.
    inline std::vector<std::size_t> Assign(std::vector<Bearer> const& bearers, std::vector<Remover> const& removers)
    {
        std::vector<std::size_t> out(removers.size(), NOBODY);
        std::vector<std::size_t> order;
        for (std::size_t i = 0; i < bearers.size(); ++i)
            if (bearers[i].Stacks > 0.0)
                order.push_back(i);
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b)
        {
            return bearers[a].Worth * bearers[a].Stacks > bearers[b].Worth * bearers[b].Stacks;
        });
        std::size_t left = std::size_t(std::count_if(bearers.begin(), bearers.end(), [](Bearer const& b) { return b.Stacks > 0.0 || !b.ComingSec.empty(); }));
        for (std::size_t const i : order)
        {
            std::size_t best = NOBODY, ready = 0;
            double again = 1e9;
            for (std::size_t r = 0; r < removers.size(); ++r)
            {
                if (removers[r].ReadySec > 0.0 || out[r] != NOBODY)
                {
                    again = std::min(again, removers[r].ReadySec > 0.0 ? removers[r].ReadySec : removers[r].CooldownSec);
                    continue;
                }
                ++ready;
                again = std::min(again, removers[r].CooldownSec);
                if (std::find(removers[r].Reach.begin(), removers[r].Reach.end(), i) != removers[r].Reach.end()
                    && (best == NOBODY || removers[r].Order < removers[best].Order))
                    best = r;
            }
            if (best != NOBODY && Due(bearers[i], ready > left ? 0.0 : again))
            {
                out[best] = i;
                --left;
            }
        }
        return out;
    }

    /// Seconds until the stacks of the \a bearers that live add \a surge of one creature's damage or more together (1.0: as if one more
    /// creature struck): 0 while they do, below 0 when no death to come brings it. The time a removal gives back is not counted: it takes
    /// one bearer's stacks after they stand.
    inline double SurgeSec(std::vector<Bearer> const& bearers, double surge)
    {
        auto const added = [&](double at)
        {
            double sum = 0.0;
            for (Bearer const& bearer : bearers)
                if (at <= 0.0 || at < bearer.LifeSec)
                    sum += bearer.Bonus * (bearer.Stacks + double(std::count_if(bearer.ComingSec.begin(), bearer.ComingSec.end(),
                        [&](double coming) { return coming <= at; })));
            return sum;
        };
        if (surge <= 0.0 || bearers.empty())
            return -1.0;
        if (added(0.0) >= surge)
            return 0.0;
        double first = -1.0;
        for (Bearer const& bearer : bearers)
            for (double const at : bearer.ComingSec)
                if ((first < 0.0 || at < first) && added(at) >= surge)
                    first = at;
        return first;
    }

    /// Whether a remover's spell is kept from a stop order: the enemies an enrage strengthens or will are as
    /// many as the \a ready removers or more.
    inline bool Kept(std::vector<Bearer> const& bearers, std::size_t ready)
    {
        std::size_t const needed = std::size_t(std::count_if(bearers.begin(), bearers.end(), [](Bearer const& b) { return b.Stacks > 0.0 || !b.ComingSec.empty(); }));
        return needed > 0 && ready <= needed;
    }
}

#endif // TRINITYCORE_BOT_ENRAGE_RULES_H
