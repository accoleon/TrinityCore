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

#ifndef TRINITYCORE_BOT_RUN_TICK_H
#define TRINITYCORE_BOT_RUN_TICK_H

#include "Define.h"
#include "ObjectGuid.h"

/// The once-per-world-tick rules of a dungeon run: the members of one instance tick in turn inside the same map
/// update, so the run's own bookkeeping is done by the first member that reaches it in a world tick and skipped by
/// the rest; and the per-tick view of a bot's run, which answers the bot's own run lookups for as long as the
/// registry's index is unchanged.
namespace BotRunTick
{
    /// The world tick a piece of run-wide bookkeeping last ran in (the game time in ms stamps the tick).
    struct Stamp
    {
        uint32 TickMs = 0;

        /// True for the first claim in the world tick \a tickMs (and it stamps the tick); false for every later
        /// claim of the same tick. A zero game time stamps nothing, so every claim of it is true.
        bool Claim(uint32 tickMs)
        {
            if (tickMs && TickMs == tickMs)
                return false;
            TickMs = tickMs;
            return true;
        }
    };

    /// A member's own fact the run's sync book has not seen yet, so its tick syncs the run even when another member
    /// already did in this world tick: it stands off the run's map, it is not in the book, or it died or came back
    /// since the book last saw it.
    inline bool MemberSyncDue(bool onRunMap, bool inBook, bool bookAlive, bool alive)
    {
        return !onRunMap || !inBook || bookAlive != alive;
    }

    /// The key of a bot's per-tick run view: whose view it is and the registry generation its lookup was made at.
    struct ViewKey
    {
        ObjectGuid Bot;
        uint64 Generation = 0;
        bool Active = false;

        /// The view answers a lookup of \a bot when it is \a bot's and the registry's index has not changed since.
        bool Answers(ObjectGuid bot, uint64 generation) const
        {
            return Active && !bot.IsEmpty() && bot == Bot && generation == Generation;
        }
    };
}

#endif // TRINITYCORE_BOT_RUN_TICK_H
