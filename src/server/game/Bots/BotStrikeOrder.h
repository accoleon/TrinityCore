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

#ifndef TRINITYCORE_BOT_STRIKE_ORDER_H
#define TRINITYCORE_BOT_STRIKE_ORDER_H

#include "Define.h"
#include "ObjectGuid.h"
#include <cstddef>
#include <functional>
#include <memory>
#include <vector>

/// The strike plan of a dungeon route (`bot_dungeon_strike`): the kinds of creature each damage dealer strikes in turn at a gather, and how
/// long it stays on each, read from the log the route was read from. The members of a logged party turn seldom and not together: one strikes
/// a Gatherer for half a minute while another is on a Tender, and both turn to the Matriarch from there.
///
/// The plan orders the creatures no other rule puts first: an enemy whose death ends a hazard and one the deaths of others enrage
/// come before it (`BotPriorityEnemy::HasFirst`), and its time stands still meanwhile. So does a summoner that no member's plan
/// is at (`IsAt`); otherwise the members whose plan is at it strike it, and the others stay on theirs. One the guide names (`focus`) does not.
namespace BotStrikeOrder
{
    struct Step
    {
        uint32 Entry = 0;
        uint32 LastsMs = 0;
        bool ToDeath = false;           // the member turned as its creature died: it stays on it past that time, `OVERTIME` times as long at most
    };

    /// The order of one specialization at the gather that holds the route pulls \a First to \a Last.
    struct Order
    {
        uint32 First = 0;
        uint32 Last = 0;
        std::vector<Step> Steps;
    };

    /// Where a member is in its order.
    struct Progress
    {
        uint32 First = 0;               // the order's
        std::size_t At = 0;             // its step
        uint32 SpentMs = 0;             // on it
        uint32 SeenMs = 0;              // the last plan that looked at it
        ObjectGuid On;                  // the creature it strikes by the order (empty: none)
        std::vector<uint32> Ahead;      // the entries of its step and of those after it
    };

    /// A member that fought nothing for this long begins its order anew: the party wiped, or left the gather.
    constexpr uint32 GAP_MS = 6000;

    /// So does one that strikes a creature which shields itself again and again, or one whose death the next pull waits for (`Advance`'s \a kept):
    /// every shield it lives to put up is as much more to deal, and the players of the logs turn from it when it is as good as dead.
    constexpr uint32 OVERTIME = 2;

    /// Moves \a progress to \a order at \a nowMs, anew at another gather or after `GAP_MS`; the ms since the last plan.
    inline uint32 Begin(Order const& order, Progress& progress, uint32 nowMs)
    {
        uint32 const elapsedMs = nowMs - progress.SeenMs;
        bool const goesOn = progress.SeenMs && progress.First == order.First && elapsedMs <= GAP_MS;
        if (!goesOn)
        {
            progress = Progress();
            progress.First = order.First;
        }
        progress.SeenMs = nowMs ? nowMs : 1;
        return goesOn ? elapsedMs : 0;
    }

    /// The member strikes a creature of \a entry whatever its order says: the steps up to the last one on that kind are behind it.
    inline void Past(Order const& order, Progress& progress, uint32 entry)
    {
        for (std::size_t i = order.Steps.size(); i-- > progress.At;)
            if (order.Steps[i].Entry == entry)
            {
                progress.At = i + 1;
                progress.SpentMs = 0;
                return;
            }
    }

    /// The kind the member strikes now, 0 for none: that of its step, for as long as the step lasts and longer while no kind of a later step
    /// \a lives. While none of that kind is \a near, the next kind that is. \a elapsedMs passed on the creature it strikes since the last plan, and that
    /// one is alive (\a onLives) and is \a kept past the step's time.
    inline uint32 Advance(Order const& order, Progress& progress, uint32 elapsedMs, bool onLives, std::function<bool(uint32)> const& lives,
        std::function<bool(uint32)> const& near, bool kept = false)
    {
        std::vector<Step> const& steps = order.Steps;
        if (progress.At >= steps.size())
            return 0;
        progress.SpentMs += elapsedMs;
        Step const& now = steps[progress.At];
        if (progress.SpentMs >= now.LastsMs * ((now.ToDeath || kept) && onLives ? OVERTIME : 1) || !lives(now.Entry))
            for (std::size_t i = progress.At + 1; i < steps.size(); ++i)
                if (lives(steps[i].Entry))
                {
                    progress.At = i;
                    progress.SpentMs = 0;
                    break;
                }
        for (std::size_t i = progress.At; i < steps.size(); ++i)
            if (near(steps[i].Entry))
                return steps[i].Entry;
        return 0;
    }

    /// Whether the step \a progress is at is on \a entry.
    inline bool IsAt(Order const& order, Progress const& progress, uint32 entry)
    {
        return progress.At < order.Steps.size() && order.Steps[progress.At].Entry == entry;
    }

    /// The entries of the steps from where \a progress is on.
    inline std::vector<uint32> Ahead(Order const& order, Progress const& progress)
    {
        std::vector<uint32> entries;
        for (std::size_t i = progress.At; i < order.Steps.size(); ++i)
            entries.push_back(order.Steps[i].Entry);
        return entries;
    }

    /// (Re)load `characters.bot_dungeon_strike`; at world init and by `.bots navlinks reload`. Swapped whole.
    TC_GAME_API void Load(bool reload = false);
    /// The order of \a spec at the gather that holds pull \a pull of route \a route on map \a mapId; null: none.
    TC_GAME_API std::shared_ptr<Order const> Find(uint32 mapId, uint32 route, uint32 spec, uint32 pull);
}

#endif // TRINITYCORE_BOT_STRIKE_ORDER_H
