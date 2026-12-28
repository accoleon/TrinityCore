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

#ifndef TRINITYCORE_BOT_CAST_TIMING_H
#define TRINITYCORE_BOT_CAST_TIMING_H

#include "Define.h"
#include <algorithm>
#include <cmath>

/// Whether a cast is worth its time, on plain values: a target that dies before the cast lands, and a cast that a kick would cut short.
namespace BotCastTiming
{
    /// When a button is ready: with the spell a talent put in its place, both have to be back, since the server keeps a cooldown on either.
    constexpr uint32 ReadyInMs(uint32 buttonMs, bool replaced, uint32 castMs) { return replaced ? std::max(buttonMs, castMs) : buttonMs; }

    /// Whether a target left because the bot stood out of its sight stays none for it, \a sinceMs after it was left: until the bot sees it again, and
    /// for a moment at least, so that one step does not turn it to and fro.
    constexpr uint32 SIGHT_LEAST_MS = 1000;
    constexpr bool SightBars(uint32 sinceMs, uint32 forgetMs, bool sees) { return sinceMs < forgetMs && !(sees && sinceMs >= SIGHT_LEAST_MS); }

    /// The health a creature loses: a sum that halves every `LOSS_HALF_LIFE_MS`, and since when it is watched.
    constexpr uint32 LOSS_HALF_LIFE_MS = 3000;
    /// A creature first struck this recently has no pace yet.
    constexpr uint32 LOSS_WATCHED_MS = 1000;
    struct Loss
    {
        double Sum = 0.0;
        uint32 SinceMs = 0;
        uint32 AtMs = 0;

        double SumAt(uint32 now) const { return Sum * std::exp2(-double(now - AtMs) / double(LOSS_HALF_LIFE_MS)); }

        void Note(double amount, uint32 now)
        {
            // Long unhurt: a new fight.
            if (!SinceMs || now - AtMs > 10 * LOSS_HALF_LIFE_MS)
                *this = { 0.0, now ? now : 1, now };
            Sum = SumAt(now) + amount;
            AtMs = now;
        }

        /// The health lost a second; 0 while it has not been watched for `LOSS_WATCHED_MS`.
        double PerSec(uint32 now) const
        {
            if (!SinceMs || now - SinceMs < LOSS_WATCHED_MS)
                return 0.0;
            double const watched = 1.0 - std::exp2(-double(now - SinceMs) / double(LOSS_HALF_LIFE_MS));
            return SumAt(now) * std::log(2.0) * 1000.0 / double(LOSS_HALF_LIFE_MS) / watched;
        }
    };

    /// The pace at which a creature dies is an estimate, and the party strikes the weakest harder as it falls: one that lives little longer than
    /// the cast counts as dead before it lands.
    constexpr double DIES_MARGIN = 1.3;
    /// Whether a creature with \a health that loses \a lossPerSec dies before a cast begun now lands in \a landsMs.
    constexpr bool DiesBefore(double health, double lossPerSec, uint32 landsMs)
    {
        return lossPerSec > 0.0 && health / lossPerSec * 1000.0 < double(landsMs) * DIES_MARGIN;
    }

    /// The least time a target has to live for a cooldown back after \a cooldownMs that works on it for \a worksMs: with less, the share of its work
    /// the target's death cuts off is more than the share of the cooldown the wait for that death costs.
    constexpr uint32 LeastLifeMs(uint32 worksMs, uint32 cooldownMs)
    {
        return worksMs && cooldownMs ? uint32(uint64(worksMs) * cooldownMs / (uint64(worksMs) + cooldownMs)) : 0;
    }

    /// The enemy's cast is still kicked with this much of it left after the bot's own cast has ended: with less the planner gives the kick to another
    /// member (`BotKickPlan::Config::StallMs`).
    constexpr int64 KICK_SPARE_MS = 1000;
    /// Whether a kick waits for the bot's own cast: it ends early enough for the kick to stop the enemy's cast after it. A channel takes effect
    /// all the while, so it is kicked at once.
    constexpr bool KickWaits(int64 ownLeftMs, bool enemyChannels, int64 enemyLeftMs)
    {
        return ownLeftMs > 0 && !enemyChannels && ownLeftMs + KICK_SPARE_MS <= enemyLeftMs;
    }
}

#endif // TRINITYCORE_BOT_CAST_TIMING_H
