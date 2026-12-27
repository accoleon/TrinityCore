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

#ifndef TRINITYCORE_BOT_DEFENSIVE_AURA_H
#define TRINITYCORE_BOT_DEFENSIVE_AURA_H

#include "Define.h"

/// The aura that protects after a defensive's cast, where a script applies one under another id than the spell's.
namespace BotDefensiveAura
{
    inline constexpr uint32 Of(uint32 spell)
    {
        switch (spell)
        {
            case 115203: return 120954;     // Fortifying Brew
            case 61336: return 50322;       // Survival Instincts
            case 97462: return 97463;       // Rallying Cry
            case 49028: return 81256;       // Dancing Rune Weapon
            default: return spell;
        }
    }

    /// Whether an aura or a heal of \a landed is what an ordered \a spell does: the spell itself, or the aura its script applies.
    inline constexpr bool Answers(uint32 spell, uint32 landed) { return spell && (landed == spell || landed == Of(spell)); }

    /// What the absorb of \a spell takes at most, percent of its caster's maximum health, where its script sets the amount; 0 for a spell not listed.
    inline constexpr float AbsorbPct(uint32 spell)
    {
        switch (spell)
        {
            case 48707: return 30.0f;       // Anti-Magic Shell
            case 108416: return 40.0f;      // Dark Pact
            case 11426:                     // Ice Barrier
            case 235313:                    // Blazing Barrier
            case 235450: return 20.0f;      // Prismatic Barrier
            default: return 0.0f;
        }
    }

    /// A defensive that keeps its caster's health and place while its aura stands: the button, the aura, and the spell the button is then, which
    /// ends the aura and gives both back.
    struct HealthReturn
    {
        uint32 Button = 0;
        uint32 Aura = 0;
        uint32 Back = 0;
    };
    inline constexpr HealthReturn HEALTH_RETURNS[] =
    {
        { 342245, 342246, 342247 }      // Alter Time
    };
    inline constexpr bool ReturnsHealth(uint32 spell)
    {
        for (HealthReturn const& one : HEALTH_RETURNS)
            if (one.Button == spell)
                return true;
        return false;
    }

    /// The aura that gives its caster more health beside a defensive that takes nothing off a hit, and the talent it comes with.
    struct HealthAura
    {
        uint32 Aura = 0;
        uint32 Talent = 0;
    };
    inline constexpr HealthAura HealthOf(uint32 spell)
    {
        switch (spell)
        {
            case 198103: return { 381755, 1279819 };    // Earth Elemental, Primordial Bond
            default: return { };
        }
    }
}

#endif
