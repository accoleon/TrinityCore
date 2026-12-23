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

#ifndef TRINITYCORE_SHAMAN_HEAL_RULES_H
#define TRINITYCORE_SHAMAN_HEAL_RULES_H

#include <algorithm>
#include <cstdint>

/// The parts of the Restoration Shaman's scripted healing that need no world.
namespace ShamanHealRules
{
    /// Resurgence 16196: the percent of maximum mana a critical direct heal refunds (its description variables in
    /// SpellDescriptionVariables.db2). 0 for a spell that refunds nothing.
    inline float ResurgenceManaPct(uint32_t spellId)
    {
        switch (spellId)
        {
            case 77472: return 0.8f;    // Healing Wave
            case 61295: return 0.48f;   // Riptide
            case 1064:  return 0.2f;    // Chain Heal
            default:    return 0.0f;
        }
    }

    inline constexpr uint32_t UnleashLife = 73685;

    /// Call of the Ancestors 443450: the heal an Ancestor casts when the shaman casts `spellId`, 0 for none.
    inline uint32_t AncestorHeal(uint32_t spellId)
    {
        switch (spellId)
        {
            case 61295:         // Riptide
            case UnleashLife:
                return 447415;  // Healing Surge
            case 77472:         // Healing Wave
                return 1223391; // Healing Wave
            case 1064:          // Chain Heal
            case 73920:         // Healing Rain
            case 5394:          // Healing Stream Totem
            case 1267068:       // Stormstream Totem
            case 108280:        // Healing Tide Totem
                return 447433;  // Chain Heal
            default:
                return 0;
        }
    }

    /// Hydrobubble 444490: what is left of the absorb after one more step of its even decay.
    inline double DecayedAbsorb(double left, double step)
    {
        return std::max(left - step, 0.0);
    }

    /// Nature's Guardian 30884: the percent of maximum health it heals, `healPct` raised by the `morePct` percent of its second effect.
    constexpr double NaturesGuardianPct(double healPct, double morePct)
    {
        return healPct * (1.0 + morePct / 100.0);
    }
}

#endif
