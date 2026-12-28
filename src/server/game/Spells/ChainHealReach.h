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

#ifndef TRINITYCORE_CHAIN_HEAL_REACH_H
#define TRINITYCORE_CHAIN_HEAL_REACH_H

#include "SharedDefines.h"
#include "SpellInfo.h"

/// How a chained heal finds its next ally, for the cast itself and for whoever weighs it beforehand.
namespace ChainHealReach
{
    /// The yards a Shaman's Chain Heal (1064, the totem's 458357, the Ancestor's 447433) jumps: "jumps up to $s3 yards to heal the most injured nearby
    /// allies". 0 for every other spell.
    inline float ShamanJumpYd(SpellInfo const* info)
    {
        if (info->SpellFamilyName != SPELLFAMILY_SHAMAN || info->GetEffects().size() <= EFFECT_2)
            return 0.0f;
        SpellEffectInfo const& heal = info->GetEffect(EFFECT_0);
        SpellEffectInfo const& reach = info->GetEffect(EFFECT_2);
        return heal.IsEffect(SPELL_EFFECT_HEAL) && heal.ChainTargets > 1 && reach.IsEffect(SPELL_EFFECT_DUMMY) ? float(reach.CalcValue()) : 0.0f;
    }

    /// The yards any chained heal jumps before its caster's modifiers.
    inline float JumpYd(SpellInfo const* info, bool chainHealTarget)
    {
        if (float const yd = ShamanJumpYd(info); yd > 0.0f)
            return yd;
        return chainHealTarget ? 12.5f : 10.0f;
    }
}

#endif
