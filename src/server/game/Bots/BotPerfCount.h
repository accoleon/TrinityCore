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

#ifndef TRINITY_BOTPERFCOUNT_H
#define TRINITY_BOTPERFCOUNT_H

#include "BotPerf.h"

namespace BotPerf
{
    /// Counts one call of \a Counted and its `acted`, with no duration, for a body shorter than the two clock readings of a `Scope`.
    /// A thread adds its calls to the shared timer in lots: the calls of all map threads would pull its cache line from one to another.
    /// The rest of a lot shows in a later window.
    template <Id Counted>
    void CountShort(bool acted = false)
    {
        constexpr uint32_t Lot = 256;
        if (!IsEnabled())
            return;
        thread_local uint32_t calls = 0;
        thread_local uint32_t acts = 0;
        acts += acted ? 1 : 0;
        if (++calls < Lot)
            return;
        Timer& timer = g_timers[static_cast<std::size_t>(Counted)];
        timer.Calls.fetch_add(calls, std::memory_order_relaxed);
        timer.Hist[0].fetch_add(calls, std::memory_order_relaxed);
        timer.Acted.fetch_add(acts, std::memory_order_relaxed);
        calls = acts = 0;
    }
}

#endif
