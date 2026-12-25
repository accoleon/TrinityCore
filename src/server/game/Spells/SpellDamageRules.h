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

#ifndef TRINITY_SPELL_DAMAGE_RULES_H
#define TRINITY_SPELL_DAMAGE_RULES_H

#include "Define.h"
#include <algorithm>

// The plain arithmetic of spell scripts, apart from the units it is read from
namespace SpellDamageRules
{
    // pct percent of a cast's damage sum (Lightning Rod)
    constexpr int32 Share(int64 damage, float pct)
    {
        return damage > 0 && pct > 0.0f ? int32(double(damage) * pct / 100.0) : 0;
    }

    // the percent bonus of an area spell that gains pctPerTarget for each target struck beyond the first (Resonance)
    constexpr float BonusBeyondFirstTarget(float pctPerTarget, int64 targets)
    {
        return targets > 1 ? pctPerTarget * float(targets - 1) : 0.0f;
    }

    // Arcane Surge: 1 without mana, fullMultiple (raised by bonusPct percent) at full mana, linear between
    constexpr float ManaSpentMultiplier(float manaPct, float fullMultiple, float bonusPct)
    {
        float const multiple = fullMultiple * (1.0f + bonusPct / 100.0f);
        return 1.0f + std::clamp(manaPct, 0.0f, 100.0f) / 100.0f * (multiple - 1.0f);
    }

    // The multiplier of a spell that strikes the enemies around its target for secondaryPct percent (Tempest)
    constexpr float SecondaryTargetMultiplier(bool primary, float secondaryPct)
    {
        return primary ? 1.0f : std::max(secondaryPct, 0.0f) / 100.0f;
    }

    // Implosion picks maxSelected demons at random among the owner's imps and otherDemons other summons, and only the imps
    // picked explode. rollInt(n) returns a number from 0 to n - 1. Returns the number of imps that explode.
    template <typename RollInt>
    constexpr uint32 ImpsPicked(uint32 imps, uint32 otherDemons, uint32 maxSelected, RollInt&& rollInt)
    {
        uint32 picked = 0;
        for (uint32 i = 0; i < maxSelected && imps > 0; ++i)
        {
            if (uint32(rollInt(imps + otherDemons)) < imps)
            {
                ++picked;
                --imps;
            }
            else
                --otherDemons;
        }
        return picked;
    }
}

#endif
