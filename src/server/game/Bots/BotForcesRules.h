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

#ifndef TRINITYCORE_BOT_FORCES_RULES_H
#define TRINITYCORE_BOT_FORCES_RULES_H

#include "Define.h"
#include <algorithm>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <queue>
#include <set>
#include <utility>
#include <vector>

/// The decisions of the enemy forces lane (`BotForcesOrders`) on plain values, so they are tested offline: whether what a
/// keystone run has and still plans to kill reaches its need, where a pack off the route costs the party the least time, which
/// packs cover what is missing, and which packs of the route it can leave standing.
namespace BotForcesRules
{
    /// The seconds a fight the party is not projected to live through counts on top of its own.
    constexpr double DEADLY_SEC = 120.0;
    /// A pack is left out of the route only for at least this many seconds.
    constexpr double LEAVE_MIN_SEC = 5.0;
    constexpr double NO_WAY = -1.0;
    /// The surplus the plan keeps while packs are left to fight: a creature or two that is lost or cannot be pulled costs no way back.
    constexpr uint32 RESERVE = 10;

    /// The run's enemy forces: what it has, what it needs, what the living creatures of its planned pulls give and what the
    /// bosses still to come give.
    struct Reading
    {
        uint32 Have = 0;
        uint32 Need = 0;
        uint32 Pulls = 0;
        uint32 Bosses = 0;

        uint32 Planned() const { return Have + Pulls + Bosses; }
        uint32 Short() const { return Have < Need && Planned() < Need ? Need - Planned() : 0; }
        uint32 Surplus() const { return Planned() > Need ? Planned() - Need : 0; }
        /// What the route may give up: the surplus over the reserve.
        uint32 Spare() const { return Surplus() > RESERVE ? Surplus() - RESERVE : 0; }
    };

    /// A place the party still goes to, in its order: a route pull not started yet, or a boss. \a Section: how many bosses of the
    /// route come before it.
    struct Stop
    {
        uint32 Section = 0;
        bool Boss = false;
    };

    /// A pack brought to the fight of \a Stop: the seconds that fight gets longer, and whether the party lives through both.
    struct Join
    {
        std::size_t Stop = 0;
        double AddedSec = 0.0;
        bool Fits = false;
    };

    /// A pack off the plan. \a LostSec: the seconds the party's healing needs for what the pack takes from it. \a Linked: it comes
    /// with the pull of its first join and cannot be fought apart.
    struct Pack
    {
        uint32 Forces = 0;
        uint32 Section = 0;
        double FightSec = 0.0;
        double LostSec = 0.0;
        bool Fits = false;
        bool Linked = false;
        std::vector<Join> Joins;
    };

    /// Where a pack is fought: before the stop \a Before (the stops' count: after them), as part of its fight when \a Joins.
    struct Place
    {
        bool Possible = false;
        bool Far = false;               // a way there is, but longer than one walk
        std::size_t Before = 0;
        bool Joins = false;
        double WaySec = 0.0;
        double FightSec = 0.0;
        double CostSec = std::numeric_limits<double>::infinity();
    };

    /// The yards of the walk between two places: 0 the party, 1.. the stops, then the pack. `NO_WAY` when there is none.
    using Way = std::function<double(std::size_t from, std::size_t to)>;

    /// The yards \a pack adds between \a from and \a to. Where the party goes on from \a from by something else than a walk (a
    /// portal, a door that opens later), the way to the pack and back; `NO_WAY` when it cannot be walked to.
    inline double Detour(Way const& way, std::size_t from, std::size_t pack, std::size_t to)
    {
        double const in = way(from, pack), out = way(pack, to), straight = way(from, to);
        if (in >= 0.0 && out >= 0.0 && straight >= 0.0)
            return std::max(0.0, in + out - straight);
        if (straight < 0.0 && in >= 0.0 && out < 0.0)
            return 2.0 * in;
        if (straight < 0.0 && in < 0.0 && out >= 0.0)
            return 2.0 * out;
        return NO_WAY;
    }

    /// The place \a pack costs the least at: before any stop of its own section or a later one, so never after the last boss while
    /// one is left; the earliest of equals. \a legYd: the longest walk to it.
    inline Place PlaceOf(Pack const& pack, std::vector<Stop> const& stops, Way const& way, double yardsPerSec, double legYd)
    {
        Place best;
        std::size_t const node = stops.size() + 1;
        double const rest = std::max(0.0, pack.LostSec - pack.FightSec);
        auto const consider = [&](std::size_t before, bool joins, double yd, double fightSec)
        {
            double const cost = yd / yardsPerSec + fightSec + rest;
            if (cost < best.CostSec)
                best = { true, false, before, joins, yd / yardsPerSec, fightSec, cost };
        };
        double const alone = pack.FightSec + (pack.Fits ? 0.0 : DEADLY_SEC);
        bool far = false;
        if (stops.empty())
        {
            double const yd = way(0, node);
            if (yd >= 0.0 && yd <= legYd)
                consider(0, false, yd, alone);
            far = yd > legYd;
        }
        for (std::size_t k = 0; k < stops.size(); ++k)
        {
            if (stops[k].Section < pack.Section)
                continue;
            double const yd = Detour(way, k, node, k + 1);
            if (yd < 0.0)
                continue;
            double const in = way(k, node);
            if (in > legYd)
            {
                far = true;
                continue;
            }
            for (Join const& join : pack.Joins)
                if (join.Stop == k && (join.Fits || pack.Linked))
                    consider(k, true, yd, join.AddedSec + (join.Fits ? 0.0 : DEADLY_SEC));
            if (!pack.Linked)
                consider(k, false, yd, alone);
        }
        best.Far = !best.Possible && far;
        return best;
    }

    /// One pack to choose from: what it gives, and the seconds it costs (`Cover`) or saves (`LeaveOut`).
    struct Candidate
    {
        uint32 Forces = 0;
        double Sec = 0.0;
    };

    /// The packs of \a items that together give at least \a need for the fewest seconds, the smaller surplus among equals; empty
    /// when all of them together do not.
    inline std::vector<std::size_t> Cover(std::vector<Candidate> const& items, uint32 need)
    {
        struct Best { double Sec = std::numeric_limits<double>::infinity(); uint32 Forces = 0; std::vector<std::size_t> Picks; };
        std::vector<Best> by(std::size_t(need) + 1);
        by[0].Sec = 0.0;
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            if (!items[i].Forces)
                continue;
            for (std::size_t have = need; have-- > 0;)
            {
                if (by[have].Sec == std::numeric_limits<double>::infinity())
                    continue;
                Best& to = by[std::min<std::size_t>(need, have + items[i].Forces)];
                double const sec = by[have].Sec + items[i].Sec;
                uint32 const forces = by[have].Forces + items[i].Forces;
                if (sec < to.Sec || (sec == to.Sec && forces < to.Forces))
                {
                    std::vector<std::size_t> picks = by[have].Picks;
                    picks.push_back(i);
                    to = { sec, forces, std::move(picks) };
                }
            }
        }
        return need ? by[need].Picks : std::vector<std::size_t>();
    }

    /// The packs of \a items that save the most seconds and together give at most \a surplus.
    inline std::vector<std::size_t> LeaveOut(std::vector<Candidate> const& items, uint32 surplus)
    {
        std::vector<std::pair<double, std::vector<std::size_t>>> by(std::size_t(surplus) + 1);
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            if (!items[i].Forces || items[i].Forces > surplus || items[i].Sec < LEAVE_MIN_SEC)
                continue;
            for (std::size_t room = surplus; room >= items[i].Forces; --room)
                if (double const sec = by[room - items[i].Forces].first + items[i].Sec; sec > by[room].first)
                {
                    std::vector<std::size_t> picks = by[room - items[i].Forces].second;
                    picks.push_back(i);
                    by[room] = { sec, std::move(picks) };
                }
        }
        return by[surplus].second;
    }

    /// The walks between places as a graph: a walk too long for one path is the shortest chain of short ones.
    using Edges = std::map<std::pair<std::size_t, std::size_t>, double>;   // (lower node, higher node) -> yards

    /// The shortest way from \a from to every node of \a nodes over \a edges, by node (`NO_WAY`: none); \a without(node, node) says
    /// an edge is not used.
    inline std::vector<double> Ways(std::size_t nodes, Edges const& edges, std::size_t from,
        std::function<bool(std::size_t, std::size_t)> const& without = nullptr)
    {
        std::vector<std::vector<std::pair<std::size_t, double>>> next(nodes);
        for (auto const& [pair, yd] : edges)
            if (yd >= 0.0 && pair.first < nodes && pair.second < nodes && !(without && without(pair.first, pair.second)))
            {
                next[pair.first].emplace_back(pair.second, yd);
                next[pair.second].emplace_back(pair.first, yd);
            }
        std::vector<double> out(nodes, NO_WAY);
        std::priority_queue<std::pair<double, std::size_t>, std::vector<std::pair<double, std::size_t>>, std::greater<>> open;
        if (from < nodes)
            open.emplace(0.0, from);
        while (!open.empty())
        {
            auto const [yd, node] = open.top();
            open.pop();
            if (out[node] >= 0.0)
                continue;
            out[node] = yd;
            for (auto const& [to, more] : next[node])
                if (out[to] < 0.0)
                    open.emplace(yd + more, to);
        }
        return out;
    }

    /// A creature of a pull taken because it closed a way: the pack it stands in, and whether that pack's fight has begun (it
    /// fights or is dead).
    struct WayCreature
    {
        uint32 Pack = 0;
        bool Begun = false;
    };
    /// The creatures of such a pull that leave it: once one pack's fight has begun, the packs that stand untouched. The way is
    /// judged again without the first pack, and what still closes it is taken again.
    inline std::vector<std::size_t> WayRest(std::vector<WayCreature> const& creatures)
    {
        std::set<uint32> begun;
        for (WayCreature const& creature : creatures)
            if (creature.Begun)
                begun.insert(creature.Pack);
        std::vector<std::size_t> out;
        for (std::size_t i = 0; i < creatures.size() && !begun.empty(); ++i)
            if (!begun.count(creatures[i].Pack))
                out.push_back(i);
        return out;
    }
}

#endif // TRINITYCORE_BOT_FORCES_RULES_H
