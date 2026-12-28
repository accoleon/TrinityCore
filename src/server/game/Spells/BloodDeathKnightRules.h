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


#ifndef TRINITYCORE_BLOOD_DEATH_KNIGHT_RULES_H
#define TRINITYCORE_BLOOD_DEATH_KNIGHT_RULES_H

#include "GuardianStatRules.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numeric>

/// Amounts of Blood Death Knight effects, on plain values.
namespace BloodDeathKnightRules
{
    /// Blood Shield from one Death Strike heal: the mastery percent of the heal without \a notCounted, the product of the bonuses that raise the
    /// heal only (Hemostasis, and bonuses to healing received such as Sanguine Ground's and Vampiric Blood's), as the logged shields show.
    inline double BloodShield(double heal, double masteryPct, double notCounted)
    {
        return notCounted > 0.0 ? heal / notCounted * masteryPct / 100.0 : 0.0;
    }

    /// The damage Death Strike heals a percent of: what each of the last seconds counted, never below none. A second counts less than nothing
    /// while a hit the Blood Shield absorbed is not in it yet.
    template <std::size_t Seconds>
    inline double DeathStrikeDamage(std::array<std::int64_t, Seconds> const& perSecond)
    {
        return double(std::max<std::int64_t>(std::accumulate(perSecond.begin(), perSecond.end(), std::int64_t(0)), 0));
    }

    /// The part of \a damage a unit at \a health takes below \a limitPct percent of \a maxHealth.
    inline double DamageBelow(double damage, double health, double maxHealth, double limitPct)
    {
        return std::clamp(damage - (health - maxHealth * limitPct / 100.0), 0.0, damage);
    }

    /// The most a Blood Shield can hold.
    inline double CapShield(double shield, double maxHealth, double capPct)
    {
        return std::min(shield, maxHealth * capPct / 100.0);
    }

    /// Umbilicus Eternus: \a factor times the Blood Plague damage dealt during Vampiric Blood. The client data names no limit; the logged
    /// shields end at 1.2 times maximum health before the bonuses to absorbs received.
    constexpr double UMBILICUS_MAX_HEALTH = 1.2;
    inline double UmbilicusShield(double plagueDamage, double factor, double maxHealth)
    {
        return std::min(plagueDamage * factor, maxHealth * UMBILICUS_MAX_HEALTH);
    }

    /// Inevitable: the bonus grows with the target's missing health and is full with 65 percent missing (SimulationCraft).
    inline double InevitablePct(double targetHealthPct, double maxBonusPct)
    {
        return std::clamp((100.0 - targetHealthPct) / 65.0, 0.0, 1.0) * maxBonusPct;
    }

    /// Red Thirst: cooldown removed by a Runic Power cost, which is stored times ten.
    inline int RedThirstMs(int costTimesTen, int msPerStep, int powerPerStep)
    {
        return powerPerStep > 0 ? costTimesTen * msPerStep / (powerPerStep * 10) : 0;
    }

    /// Rune of Sanguination on Death Strike: more damage per percent of health the target misses, up to 80 percent missing. Unholy Bond's
    /// percent raises a quarter of the slope, and the whole strike on top. The client data has no number; the form is SimulationCraft's, and
    /// its slope is the one that brings logged strikes of one cast on targets of different health to the same damage.
    inline double SanguinationFactor(double targetHealthPct, double unholyBondPct)
    {
        double const bond = 1.0 + unholyBondPct / 100.0;
        return (1.0 + (1.0 + 0.25 * bond) * std::clamp(100.0 - targetHealthPct, 0.0, 80.0) / 100.0) * bond;
    }

    /// What a Dancing Rune Weapon deals of the death knight's hit: it has a third of the owner's attack power. The weapon carries no runeforge:
    /// \a runeforgeFactor is what the owner's hit has from it. Each Transfusion stack on the weapon adds its percent.
    inline double RuneWeaponShare(double runeforgeFactor, int transfusionStacks, double transfusionPct)
    {
        return GuardianStatRules::RUNE_WEAPON_ATTACK_POWER / runeforgeFactor * (1.0 + transfusionStacks * transfusionPct / 100.0);
    }

    /// Undoes the chain's repeated \a amplitude on the additional enemy number \a index (from 0): the first already has it once.
    inline float ChainUndo(float amplitude, int index)
    {
        return amplitude > 0.0f ? std::pow(amplitude, float(-index)) : 1.0f;
    }

    /// Enemies a rune weapon's Vampiric Strike hits beside its target: the most the logs show. The client data has the radius, not a limit.
    constexpr unsigned int VAMPIRIC_STRIKE_WEAPON_EXTRA_TARGETS = 8;

    /// What Purgatory takes of a fatal hit of \a damage at \a health: the part beyond the health, so that one point is left. Shroud of Purgatory
    /// asks for as much healing.
    constexpr unsigned int PurgatoryTakes(unsigned int damage, unsigned long long health)
    {
        return damage < health ? 0 : damage - static_cast<unsigned int>(health ? health - 1 : 0);
    }

    /// A critical hit's damage before its critical bonus; \a critFactor is critical over normal damage.
    inline double WithoutCrit(double criticalDamage, double critFactor)
    {
        return critFactor > 1.0 ? criticalDamage / critFactor : criticalDamage;
    }
}

#endif // TRINITYCORE_BLOOD_DEATH_KNIGHT_RULES_H
