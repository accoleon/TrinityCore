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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef TRINITYCORE_BOT_HIT_SHARE_H
#define TRINITYCORE_BOT_HIT_SHARE_H

#include "Define.h"
#include <algorithm>

/// What a single blow or hit takes of a planned amount.
namespace BotHealProjectMath
{
    /// What a swing due in \a ms takes of the average one of a stream whose average counts the avoided ones (\a landedShare of them land): a
    /// victim that cannot dodge, parry or block from \a fromMs until \a helplessMs takes every swing of that time whole.
    inline float SwingShare(float landedShare, uint32 fromMs, uint32 helplessMs, uint32 ms)
    {
        return ms >= fromMs && ms < helplessMs && landedShare > 0.0f ? 1.0f / landedShare : 1.0f;
    }

    /// The \a k-th of a cast's \a hits, which deal \a total together: a first hit of \a strike (0: every hit is the same), then
    /// equal shares of what is left.
    inline float HitOfCast(float total, float strike, uint32 hits, uint32 k)
    {
        if (hits < 2 || strike <= 0.0f)
            return total / float(std::max<uint32>(1, hits));
        float const first = std::min(strike, total);
        return k ? (total - first) / float(hits - 1) : first;
    }
}

#endif
