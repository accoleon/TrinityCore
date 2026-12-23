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

#include "ScriptMgr.h"
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Creature.h"
#include "PreyHuntMgr.h"
#include "SmartAI.h"
#include "SpellInfo.h"
#include "SpellScript.h"

enum PreyTargetSpells
{
    // Shaman
    SPELL_EARTHGRAB_TOTEM_SUMMON            = 1254819,
    SPELL_TOTEMIC_CALL_INCAPACITATOR        = 1254934,
    SPELL_TOTEMIC_CALL_EARTHGRAB            = 1254948,

    // Hunter
    SPELL_EXPLOSIVE_SCATTERSHOT_MISSILE     = 1255171,

    // Paladin
    SPELL_IMPENDING_JUSTICE_MISSILE         = 1255468,

    // Tinker
    SPELL_MISSILE_BARRAGE_MISSILE           = 1253009,

    SPELL_NULL_MAGIC_MISSILE                = 1253229,

    // Berserker
    SPELL_WHIRLING_AXE_DAMAGE               = 1251805,
    SPELL_CYCLONE_AXE                       = 1251953,
    SPELL_CYCLONE_AXE_DAMAGE                = 1251982,

    // Druid
    SPELL_ASTRAL_IMPACT_MISSILE             = 1257220,

    // Void
    SPELL_GRAVITY_WELL_AREA                 = 1255855,

    // Death knight
    SPELL_FATAL_GRASP_PULL                  = 1256210
};

// The combat of a Prey target. Its abilities, their timers and its texts are smart_scripts and creature_text
// rows of the creature; this class ends its ground effects with the fight and hands the damage an ambusher takes to
// the hunt, which lets it flee at half its health. An ambusher outside a hunt fights to the death.
struct npc_prey_target : public SmartAI
{
    static constexpr uint32 NPC_FIRST_AMBUSHER = 247334;
    static constexpr uint32 NPC_LAST_AMBUSHER = 247363;

    explicit npc_prey_target(Creature* creature) : SmartAI(creature) { }

    void UpdateAI(uint32 diff) override
    {
        // the fleeing ambusher and the wounded prey (immune) use no abilities
        if (_flees || me->IsImmuneToAll())
            return;

        SmartAI::UpdateAI(diff);
    }

    void JustDied(Unit* killer) override
    {
        me->RemoveAllAreaTriggers();
        SmartAI::JustDied(killer);
    }

    void EnterEvadeMode(EvadeReason why) override
    {
        me->RemoveAllAreaTriggers();
        SmartAI::EnterEvadeMode(why);
    }

    void DamageTaken(Unit* doneBy, uint32& damage, DamageEffectType damageType, SpellInfo const* spellInfo) override
    {
        SmartAI::DamageTaken(doneBy, damage, damageType, spellInfo);

        // every hit: the hunt also takes away the damage dealt to an ambusher that already flees
        if (me->GetEntry() >= NPC_FIRST_AMBUSHER && me->GetEntry() <= NPC_LAST_AMBUSHER && sPreyHuntMgr->OnAmbusherDamaged(me, damage))
            _flees = true;
    }

private:
    bool _flees = false;
};

// 1254818 - Earthgrab Totem, 1255170 - Explosive Scattershot, 1255466 - Impending Justice, 1253008 - Missile Barrage,
// 1255851 - Gravity Well, 1256204 - Fatal Grasp, 1253228 - Null-Magic Missiles, 1257216 - Astral Impact, 1254933 - Totemic Call
// The cast only picks its targets; the spell given here is what lands on each of them.
class spell_prey_cast_on_picked_target : public SpellScript
{
public:
    explicit spell_prey_cast_on_picked_target(uint32 spellId) : _spellId(spellId) { }

private:
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ _spellId });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/) const
    {
        GetCaster()->CastSpell(GetHitUnit(), _spellId, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_prey_cast_on_picked_target::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

    uint32 _spellId;
};

// 1251801 - Whirling Axe (areatrigger 39364), 1251953 - Cyclone Axe (areatrigger 39371): the axe flies to the target's spot and spins there until it expires
struct at_prey_whirling_axe : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    static constexpr float SPEED = 14.0f;

    void OnCreate(Spell const* creatingSpell) override
    {
        Unit const* target = creatingSpell->m_targets.GetUnitTarget();
        if (!target)
            return;

        std::array<G3D::Vector3, 4> points;
        points[0] = points[1] = G3D::Vector3(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
        points[2] = points[3] = G3D::Vector3(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ());
        if ((points[3] - points[0]).length() > 1.0f)
            at->InitSplines(points, SPEED, false);
    }

    void OnUnitEnter(Unit* unit) override
    {
        Unit* caster = at->GetCaster();
        if (caster && caster->IsValidAttackTarget(unit))
            caster->CastSpell(unit, at->GetSpellId() == SPELL_CYCLONE_AXE ? SPELL_CYCLONE_AXE_DAMAGE : SPELL_WHIRLING_AXE_DAMAGE, TRIGGERED_FULL_MASK);
    }
};

void AddSC_quel_thalas_prey_targets()
{
    RegisterCreatureAI(npc_prey_target);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_earthgrab_totem", SPELL_EARTHGRAB_TOTEM_SUMMON);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_explosive_scattershot", SPELL_EXPLOSIVE_SCATTERSHOT_MISSILE);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_impending_justice", SPELL_IMPENDING_JUSTICE_MISSILE);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_missile_barrage", SPELL_MISSILE_BARRAGE_MISSILE);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_gravity_well", SPELL_GRAVITY_WELL_AREA);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_fatal_grasp", SPELL_FATAL_GRASP_PULL);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_null_magic_missiles", SPELL_NULL_MAGIC_MISSILE);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_astral_impact", SPELL_ASTRAL_IMPACT_MISSILE);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_totemic_call_earthgrab", SPELL_TOTEMIC_CALL_EARTHGRAB);
    RegisterSpellScriptWithArgs(spell_prey_cast_on_picked_target, "spell_prey_totemic_call_incapacitator", SPELL_TOTEMIC_CALL_INCAPACITATOR);
    RegisterAreaTriggerAI(at_prey_whirling_axe);
}
