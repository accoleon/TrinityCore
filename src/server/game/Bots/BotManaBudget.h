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

#ifndef TRINITYCORE_BOT_MANA_BUDGET_H
#define TRINITYCORE_BOT_MANA_BUDGET_H

#include "Define.h"
#include <algorithm>

/// The arithmetic of the rotation gate `mana_budget_pct`: a healer's mana against what the rest of the fight costs it.
namespace BotManaBudget
{
    constexpr int64 Unlimited = 999;            // nothing is spent, or nothing is measured yet
    constexpr double BossPriorSec = 180.0;      // a boss kill's length before its rate is measured, at full health
    constexpr uint32 BossSettleMs = 6000;       // a boss's loss rate counts once it was watched this long

    /// What is left of a boss fight, in seconds: the boss's \a health at the rate it \a lost health over \a watchedMs, and the
    /// share of `BossPriorSec` its \a healthPct stands for until that rate is known.
    inline double BossLeftSec(double health, double healthPct, double lost, uint32 watchedMs)
    {
        if (watchedMs >= BossSettleMs && lost > 0.0)
            return health / (lost * 1000.0 / watchedMs);
        return BossPriorSec * healthPct / 100.0;
    }

    /// The \a mana now and what comes in over \a leftSec at \a gainPerSec (and \a extraGain once), in percent of what
    /// \a spendPerSec takes over that time.
    inline int64 Pct(double mana, double gainPerSec, double extraGain, double spendPerSec, double leftSec)
    {
        double const need = spendPerSec * leftSec;
        return need <= 1.0 ? Unlimited : std::min<int64>(Unlimited, int64(100.0 * (mana + gainPerSec * leftSec + extraGain) / need));
    }
}

#endif // TRINITYCORE_BOT_MANA_BUDGET_H
