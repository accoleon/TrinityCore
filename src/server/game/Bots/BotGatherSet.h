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

#ifndef TRINITYCORE_BOT_GATHER_SET_H
#define TRINITYCORE_BOT_GATHER_SET_H

#include "Define.h"
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <set>
#include <utility>
#include <vector>

/// Which packs of a route's gather are taken together when not all of them can be. The packs are numbered in route order. The prefix of the
/// route's order up to the first one too many is one answer; without a dangerous pack in the middle a larger set may fit.
namespace BotGatherSet
{
    using Packs = std::set<std::size_t>;

    // Each asked set is one projection of a fight.
    constexpr std::size_t MAX_ASKED = 8;

    using Place = std::pair<float, float>;
    /// The packs of one pull (each the places of its creatures) in the order a walk from \a at takes them: the nearest first, then the nearest to
    /// that one. \a at is where the walk stands after the last. Ranked from the puller, which decides far off, a pack behind another would come first.
    inline std::vector<std::size_t> InWalkOrder(std::vector<std::vector<Place>> const& packs, Place& at)
    {
        std::vector<std::size_t> order;
        std::vector<bool> walked(packs.size(), false);
        while (order.size() < packs.size())
        {
            std::size_t next = packs.size();
            float least = std::numeric_limits<float>::max();
            Place there = at;
            for (std::size_t i = 0; i < packs.size(); ++i)
                for (Place const& place : packs[i])
                    if (float const yd = std::hypot(place.first - at.first, place.second - at.second); !walked[i] && yd < least)
                    {
                        least = yd;
                        next = i;
                        there = place;
                    }
            if (next == packs.size())
                break;
            walked[next] = true;
            order.push_back(next);
            at = there;
        }
        return order;
    }

    struct Question
    {
        std::vector<double> Worth;                          // per pack: the health its creatures have, the time the gather saves by it
        std::vector<double> WalkBack;                       // per pack, in the same measure: the way back to it from the stand when a pack behind it is taken (empty: none)
        std::function<Packs(Packs const&)> Close;           // the packs that come with these: a creature of theirs assists one
        std::function<bool(Packs const&)> Walkable;         // the tank's way from pack to pack leads past the ones left out
        std::function<bool(Packs const&)> Fits;             // the party takes the fight
    };

    inline double WorthOf(Question const& question, Packs const& packs)
    {
        double worth = 0.0;
        for (std::size_t const pack : packs)
            worth += question.Worth[pack];
        // A pack left out behind the last one taken is fetched later: the party walks back to it.
        if (!packs.empty())
            for (std::size_t pack = 0; pack < *packs.rbegin() && pack < question.WalkBack.size(); ++pack)
                if (!packs.count(pack))
                    worth -= question.WalkBack[pack];
        return worth;
    }

    /// The set worth most of \a prefix (it fits), \a refused (the next larger one, which does not) without one of its packs, and either with
    /// packs behind them. \a base: the packs that are taken in any case.
    inline Packs Best(Question const& question, Packs const& base, Packs const& prefix, Packs const& refused)
    {
        std::size_t asked = 0;
        auto const fits = [&](Packs const& packs)
        {
            if (asked >= MAX_ASKED || !question.Walkable(packs))
                return false;
            ++asked;
            return question.Fits(packs);
        };
        Packs best = prefix;
        for (std::size_t const out : refused)
        {
            if (base.count(out))
                continue;
            Packs packs = refused;
            packs.erase(out);
            if (WorthOf(question, packs) > WorthOf(question, best) && question.Close(packs) == packs && fits(packs))
                best = std::move(packs);
        }
        for (std::size_t next = 0; next < question.Worth.size(); ++next)
        {
            if (best.count(next) || refused.count(next))
                continue;
            Packs packs = best;
            packs.insert(next);
            packs = question.Close(packs);
            bool returns = false;
            for (std::size_t const pack : packs)
                returns = returns || (refused.count(pack) && !best.count(pack));
            if (!returns && WorthOf(question, packs) > WorthOf(question, best) && fits(packs))
                best = std::move(packs);
        }
        return best;
    }
}

#endif // TRINITYCORE_BOT_GATHER_SET_H
