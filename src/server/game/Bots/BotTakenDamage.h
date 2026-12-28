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

#ifndef TRINITYCORE_BOT_TAKEN_DAMAGE_H
#define TRINITYCORE_BOT_TAKEN_DAMAGE_H

#include "BotTakenCurve.h"
#include "Unit.h"
#include <limits>

/// `BotTakenRule` on live units. Which auras bear on a hit is the core's own answer: `Unit::SpellTakenAuraMultiplier`,
/// `Unit::MeleeTakenAuraMultiplier` and `Unit::AOEAvoidanceAuraMultiplier`, the ones a landing hit goes through, asked with a
/// filter. Armor, block, Versatility and the Avoidance stat are not auras of these kinds: they stay in the kept amount.
namespace BotTakenDamage
{
    /// What decides which auras bear on a hit.
    struct HitKind
    {
        SpellInfo const* Info = nullptr;            // null: a melee swing
        DamageEffectType Type = DIRECT_DAMAGE;
        bool Weapon = false;                        // a weapon damage effect: the melee formula
        bool Area = false;                          // area avoidance applies
    };

    /// \a info's own hit (`SPELL_DIRECT_DAMAGE`) or its periodic tick (`DOT`); a null \a info is a melee swing.
    HitKind KindOf(SpellInfo const* info, DamageEffectType type);
    /// The kind of the damage a cast of \a info deals over its time: its periodic trigger's hit, its ticks, else its hit.
    HitKind CastKindOf(SpellInfo const* info);

    /// Whether \a effect is what its bearer always has: a passive aura. A stance or another aura without an end is a passing one
    /// that stands at any time asked for, so a stance taken for one window counts in that window only.
    bool IsInnate(AuraEffect const* effect);

    /// The share of a hit of \a caster landing on \a member now that the member's passing auras leave.
    double ShareNow(Unit const* member, Unit const* caster, HitKind const& kind);
    /// The same over the time from now, worked out for the time from \a fromMs to \a toMs alone.
    BotTakenCurve CurveOf(Unit const* member, Unit const* caster, HitKind const& kind, uint32 fromMs = 0, uint32 toMs = std::numeric_limits<uint32>::max());

    /// The spells of \a member's passing damage taken auras: a protection whose aura is here is in the curves already.
    std::vector<uint32> PassingAuras(Unit const* member);
}

#endif
