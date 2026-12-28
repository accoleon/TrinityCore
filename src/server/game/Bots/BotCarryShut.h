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

#ifndef TRINITYCORE_BOT_CARRY_SHUT_H
#define TRINITYCORE_BOT_CARRY_SHUT_H

#include "Define.h"

/// How long the carry has been shut, as a run keeps it.
namespace BotCarryRules
{
    /// How long the puller's walk has no way round the waiting creatures before they wait no more: the walk leads to what opens
    /// the boss's gate, so neither would end the other. Two answers farther apart than `SHUT_GAP_MS` are two walks.
    constexpr unsigned SHUT_MS = 3000;

    constexpr unsigned SHUT_GAP_MS = 3000;

    struct Shut
    {
        unsigned SinceMs = 0;           // the first of the answers in a row (0: none)
        unsigned LastMs = 0;

        void Note(unsigned nowMs)
        {
            if (!SinceMs || nowMs - LastMs > SHUT_GAP_MS)
                SinceMs = nowMs ? nowMs : 1;
            LastMs = nowMs;
        }
        bool Ends(unsigned nowMs) const { return SinceMs && nowMs - LastMs <= SHUT_GAP_MS && nowMs - SinceMs >= SHUT_MS; }
    };
}

#endif
