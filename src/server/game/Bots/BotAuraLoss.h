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

#ifndef TRINITYCORE_BOT_AURA_LOSS_H
#define TRINITYCORE_BOT_AURA_LOSS_H

#include "BotTakenCurve.h"
#include "Define.h"
#include <algorithm>
#include <utility>
#include <vector>

/// What the enemy periodic damage already on a member takes until it ends: a known loss, longer than the survival timeline's
/// horizon. An aura the dispel plan expects to remove (`BotDispelPlan::Need::RemovedMs`) ticks until then, every other one for its
/// whole time. The member's defensive rows (`aura_loss_pct`, `aura_lowest_pct`), the hold on its last defensive and the order of
/// the dispels read it. Pure rules, no world access; times are milliseconds from now.
namespace BotAuraLoss
{
    struct Ticks
    {
        float Amount = 0.0f;            // one tick, before the member's passing damage taken auras
        uint32 FirstMs = 0;
        uint32 PeriodMs = 0;
        uint32 Count = 0;               // whole ticks to the aura's end
        float LastShare = 0.0f;         // the partial tick as the aura runs out (0: none)
        uint32 LastMs = 0;
        uint32 RemovedMs = 0;           // the expected dispel (0: nobody removes it)
        BotTakenCurve Taken{};          // the share of a tick the passing auras standing when it lands leave
    };

    /// The ticks of \a aura that land, as (ms, damage).
    inline void Landing(Ticks const& aura, std::vector<std::pair<uint32, float>>& out)
    {
        for (uint32 i = 0; i < aura.Count; ++i)
            if (uint32 const at = aura.FirstMs + i * aura.PeriodMs; !aura.RemovedMs || at < aura.RemovedMs)
                out.emplace_back(at, aura.Amount * aura.Taken.At(at));
        if (aura.LastShare > 0.0f && (!aura.RemovedMs || aura.LastMs < aura.RemovedMs))
            out.emplace_back(aura.LastMs, aura.Amount * aura.LastShare * aura.Taken.At(aura.LastMs));
    }

    inline float Loss(std::vector<Ticks> const& auras)
    {
        std::vector<std::pair<uint32, float>> hits;
        for (Ticks const& aura : auras)
            Landing(aura, hits);
        float sum = 0.0f;
        for (auto const& [at, amount] : hits)
            sum += amount;
        return sum;
    }

    /// The lowest health (negative: dead by that much) of a member at \a health of \a maxHealth, healed \a healPerSec, while \a auras tick.
    inline float Lowest(std::vector<Ticks> const& auras, float health, float maxHealth, float healPerSec)
    {
        std::vector<std::pair<uint32, float>> hits;
        for (Ticks const& aura : auras)
            Landing(aura, hits);
        std::sort(hits.begin(), hits.end());
        float lowest = health;
        uint32 at = 0;
        for (auto const& [ms, amount] : hits)
        {
            health = std::min(maxHealth, health + healPerSec * float(ms - at) / 1000.0f) - amount;
            at = ms;
            lowest = std::min(lowest, health);
        }
        return lowest;
    }
}

#endif // TRINITYCORE_BOT_AURA_LOSS_H
