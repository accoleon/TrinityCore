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

#include "BotTakenDamage.h"
#include "Player.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "BotRotationMgrInternal.h"

namespace BotTakenDamage
{
    namespace
    {
        bool IsWeaponEffect(SpellEffectInfo const& effect)
        {
            return effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE) || effect.IsEffect(SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL)
                || effect.IsEffect(SPELL_EFFECT_NORMALIZED_WEAPON_DMG) || effect.IsEffect(SPELL_EFFECT_WEAPON_PERCENT_DAMAGE);
        }

        bool IsTickEffect(SpellEffectInfo const& effect)
        {
            return effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE) || effect.IsAura(SPELL_AURA_PERIODIC_LEECH)
                || effect.IsAura(SPELL_AURA_PERIODIC_DAMAGE_PERCENT) || effect.IsAura(SPELL_AURA_PERIODIC_WEAPON_PERCENT_DAMAGE);
        }

        BotTakenRule::Timing TimingOf(AuraEffect const* effect)
        {
            BotTakenRule::Timing timing;
            timing.Innate = IsInnate(effect);
            timing.LeftMs = effect->GetBase()->IsPermanent() ? -1 : std::max<int32>(0, effect->GetBase()->GetDuration());
            return timing;
        }

        float Total(Unit const* member, Unit const* caster, HitKind const& kind, Unit::AuraEffectFilter const& filter)
        {
            float total = !kind.Info || kind.Weapon
                ? member->MeleeTakenAuraMultiplier(caster, BASE_ATTACK, kind.Type, kind.Info, caster->GetMeleeDamageSchoolMask(), filter)
                : member->SpellTakenAuraMultiplier(caster, kind.Info, kind.Type, filter);
            // A hit's area avoidance is applied whatever the spell ignores, a tick's is not.
            if (kind.Info && kind.Area && (kind.Type != DOT || !kind.Info->HasAttribute(SPELL_ATTR4_IGNORE_DAMAGE_TAKEN_MODIFIERS)))
                total *= member->AOEAvoidanceAuraMultiplier(kind.Info->GetSchoolMask(),
                    !caster->IsControlledByPlayer() || kind.Info->HasAttribute(SPELL_ATTR7_TREAT_AS_NPC_AOE), filter);
            return total;
        }
    }

    HitKind KindOf(SpellInfo const* info, DamageEffectType type)
    {
        HitKind kind;
        kind.Info = info;
        kind.Type = info ? type : DIRECT_DAMAGE;
        if (!info)
            return kind;
        kind.Area = info->HasAttribute(SPELL_ATTR5_TREAT_AS_AREA_EFFECT) || info->HasAttribute(SPELL_ATTR7_TREAT_AS_NPC_AOE);
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (type == DOT ? !IsTickEffect(effect) : !BotRotationDetail::IsHitDamageEffect(effect))
                continue;
            kind.Weapon = kind.Weapon || (type == DOT ? effect.IsAura(SPELL_AURA_PERIODIC_WEAPON_PERCENT_DAMAGE) : IsWeaponEffect(effect));
            kind.Area = kind.Area || effect.IsTargetingArea() || effect.IsAreaAuraEffect() || effect.IsEffect(SPELL_EFFECT_PERSISTENT_AREA_AURA);
        }
        return kind;
    }

    HitKind CastKindOf(SpellInfo const* info)
    {
        bool ticks = false;
        for (SpellEffectInfo const& effect : info->GetEffects())
        {
            if (SpellInfo const* const hit = BotRotationDetail::PeriodicTriggerHit(effect))
                return KindOf(hit, SPELL_DIRECT_DAMAGE);
            ticks = ticks || IsTickEffect(effect);
        }
        return KindOf(info, ticks ? DOT : SPELL_DIRECT_DAMAGE);
    }

    bool IsInnate(AuraEffect const* effect)
    {
        return effect->GetSpellInfo()->IsPassive();
    }

    double ShareNow(Unit const* member, Unit const* caster, HitKind const& kind)
    {
        double const innate = Total(member, caster, kind, IsInnate);
        return innate > 0.0 ? double(Total(member, caster, kind, nullptr)) / innate : 1.0;
    }

    BotTakenCurve CurveOf(Unit const* member, Unit const* caster, HitKind const& kind, uint32 fromMs, uint32 toMs)
    {
        // The auras the core asks the filter about are the ones that bear on this hit.
        std::vector<BotTakenRule::Timing> auras;
        Total(member, caster, kind, [&](AuraEffect const* effect)
        {
            auras.push_back(TimingOf(effect));
            return true;
        });
        return BotTakenCurve::Build(auras, [&](auto const& stands) -> double
        {
            return Total(member, caster, kind, [&](AuraEffect const* effect) { return stands(TimingOf(effect)); });
        }, fromMs, toMs);
    }

    std::vector<uint32> PassingAuras(Unit const* member)
    {
        std::vector<uint32> spells;
        for (AuraType type : { SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN, SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE, SPELL_AURA_MOD_CREATURE_AOE_DAMAGE_AVOIDANCE })
            for (AuraEffect const* const effect : member->GetAuraEffectsByType(type))
                if (!IsInnate(effect))
                    spells.push_back(effect->GetId());
        return spells;
    }
}
