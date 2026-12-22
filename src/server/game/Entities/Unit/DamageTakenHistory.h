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

#ifndef TRINITYCORE_DAMAGE_TAKEN_HISTORY_H
#define TRINITYCORE_DAMAGE_TAKEN_HISTORY_H

#include "Define.h"
#include <algorithm>
#include <chrono>
#include <vector>

/// The hits a unit took in the last seconds, for spells that heal by them.
class DamageTakenHistory
{
public:
    using TimePoint = std::chrono::steady_clock::time_point;

    static constexpr std::chrono::seconds MAX_AGE{ 10 };

    /// A hit that took `damage` health and lost `absorbed` to shields. A hit the shields ate whole is not kept.
    void Add(TimePoint now, uint32 damage, uint32 absorbed)
    {
        if (!damage)
            return;

        std::erase_if(_hits, [now](Hit const& hit) { return hit.Time + MAX_AGE < now; });
        _hits.push_back({ .Time = now, .Amount = uint64(damage) + absorbed });
    }

    /// Damage of the hits in the last `window` (at most MAX_AGE), their absorbed part included
    uint64 Sum(TimePoint now, std::chrono::milliseconds window) const
    {
        uint64 sum = 0;
        for (Hit const& hit : _hits)
            if (hit.Time + window >= now)
                sum += hit.Amount;
        return sum;
    }

private:
    struct Hit
    {
        TimePoint Time;
        uint64 Amount;
    };

    std::vector<Hit> _hits;
};

/// Rewind 363534: one tick heals for its share of the damage, never less than the spell power part.
namespace RewindRules
{
    inline double TickHeal(double damageTaken, double pct, uint32 ticks, double spellPowerPart)
    {
        return std::max(ticks ? damageTaken * pct / 100.0 / ticks : 0.0, spellPowerPart);
    }
}

#endif
