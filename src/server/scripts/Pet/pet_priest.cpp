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

/*
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "npc_pet_pri_".
 */

#include "ScriptMgr.h"
#include "BotDungeonMgr.h"
#include "Creature.h"
#include "PassiveAI.h"
#include "PetAI.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"

enum PriestSpells
{
    SPELL_PRIEST_ATONEMENT                  = 81749,
    SPELL_PRIEST_ATONEMENT_PASSIVE          = 195178,
    SPELL_PRIEST_DIVINE_IMAGE_SPELL_CHECK   = 405216,
    SPELL_PRIEST_INVOKE_THE_NAARU           = 196687,
    SPELL_PRIEST_LIGHTWELL_CHARGES          = 59907,
    SPELL_PRIEST_VOID_LASHER_MIND_SEAR      = 394976,
    SPELL_PRIEST_VOID_SPIKE                 = 373279,
    SPELL_PRIEST_VOID_TENDRIL_MIND_FLAY     = 193473
};

// 198236 - Divine Image
struct npc_pet_pri_divine_image : public PassiveAI
{
    npc_pet_pri_divine_image(Creature* creature) : PassiveAI(creature) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        me->CastSpell(me, SPELL_PRIEST_INVOKE_THE_NAARU);

        if (me->ToTempSummon()->IsGuardian() && summoner->IsUnit())
            static_cast<Guardian*>(me)->SetBonusDamage(summoner->ToUnit()->SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY));
    }

    void OnDespawn() override
    {
        if (Unit* owner = me->GetOwner())
            owner->RemoveAura(SPELL_PRIEST_DIVINE_IMAGE_SPELL_CHECK);
    }
};

// 189820 - Lightwell
struct npc_pet_pri_lightwell : public PassiveAI
{
    npc_pet_pri_lightwell(Creature* creature) : PassiveAI(creature)
    {
        DoCast(me, SPELL_PRIEST_LIGHTWELL_CHARGES, false);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (!me->IsAlive())
            return;

        me->CombatStop(true);
        EngagementOver();
        me->ResetPlayerDamageReq();
    }
};

// 19668 - Shadowfiend
// 62982 - Mindbender
struct npc_pet_pri_shadowfiend_mindbender : public PetAI
{
    npc_pet_pri_shadowfiend_mindbender(Creature* creature) : PetAI(creature) { }

    void IsSummonedBy(WorldObject* summonerWO) override
    {
        Unit* summoner = summonerWO->ToUnit();
        if (!summoner)
            return;

        if (summoner->HasAura(SPELL_PRIEST_ATONEMENT))
            DoCastSelf(SPELL_PRIEST_ATONEMENT_PASSIVE, TRIGGERED_FULL_MASK);
    }
};

// A summon of an Idol talent: for its duration it casts one spell at its priest's target, or its own, with the priest's spell power.
struct npc_pet_pri_idol_summon : public ScriptedAI
{
    npc_pet_pri_idol_summon(Creature* creature, uint32 spell, bool walks) : ScriptedAI(creature), _spell(spell), _walks(walks) { }

    void IsSummonedBy(WorldObject* summoner) override
    {
        if (me->ToTempSummon() && me->ToTempSummon()->IsGuardian() && summoner->IsUnit())
            static_cast<Guardian*>(me)->SetBonusDamage(summoner->ToUnit()->SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_SHADOW));
        me->SetReactState(REACT_PASSIVE);
    }

    Unit* CastTarget() const
    {
        Unit* owner = me->GetOwner();
        Unit* target = owner ? owner->GetVictim() : nullptr;
        if ((!target || !me->IsValidAttackTarget(target)) && owner)
            if (Player* player = owner->ToPlayer())
                target = ObjectAccessor::GetUnit(*player, player->GetTarget());
        if (!target || !me->IsValidAttackTarget(target))
            target = me->GetVictim();
        return target && me->IsValidAttackTarget(target) ? target : nullptr;
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        if (_walks && GoesAfterOwner())
            return;
        if (Unit* target = CastTarget())
        {
            if (!me->IsWithinDistInMap(target, 40.0f) || !me->IsWithinLOSInMap(target))
            {
                if (_walks)
                    me->GetMotionMaster()->MoveChase(target, 30.0f);
                return;
            }
            // A bot's summon in a dungeon run strikes no area that reaches a creature not fighting the party.
            if (!sBotDungeonMgr->PetAreaAllowed(me, sSpellMgr->GetSpellInfo(_spell, me->GetMap()->GetDifficultyID()), target))
                return;
            me->StopMoving();
            me->SetFacingToObject(target);
            // It casts with its priest's spell haste.
            if (Unit* owner = me->GetOwner())
                me->SetModCastingSpeed(owner->m_unitData->ModCastingSpeed);
            me->CastSpell(target, _spell, false);
        }
    }

private:
    // One that walks goes with its priest: left behind, it is noticed by creatures the party has passed.
    bool GoesAfterOwner()
    {
        constexpr float LeftBehindRange = 12.0f;
        constexpr float BesideRange = 5.0f;
        Unit* owner = me->GetOwner();
        if (!owner || !owner->IsAlive() || me->GetMap() != owner->GetMap())
            return false;
        bool const follows = me->GetMotionMaster()->GetCurrentMovementGeneratorType() == FOLLOW_MOTION_TYPE;
        if (me->IsWithinDist(owner, follows ? BesideRange : LeftBehindRange))
            return false;
        if (!follows)
            me->GetMotionMaster()->MoveFollow(owner, 2.0f);
        return true;
    }

    uint32 _spell;
    bool _walks;
};

// 189988 - Thing from Beyond (Idol of Yogg-Saron 373273)
struct npc_pet_pri_thing_from_beyond : public npc_pet_pri_idol_summon
{
    npc_pet_pri_thing_from_beyond(Creature* creature) : npc_pet_pri_idol_summon(creature, SPELL_PRIEST_VOID_SPIKE, true) { }
};

// 192337 - Void Tendril (Idol of C'Thun 377355)
struct npc_pet_pri_void_tendril : public npc_pet_pri_idol_summon
{
    npc_pet_pri_void_tendril(Creature* creature) : npc_pet_pri_idol_summon(creature, SPELL_PRIEST_VOID_TENDRIL_MIND_FLAY, false) { }
};

// 198757 - Void Lasher (Idol of C'Thun 377357)
struct npc_pet_pri_void_lasher : public npc_pet_pri_idol_summon
{
    npc_pet_pri_void_lasher(Creature* creature) : npc_pet_pri_idol_summon(creature, SPELL_PRIEST_VOID_LASHER_MIND_SEAR, false) { }
};

void AddSC_priest_pet_scripts()
{
    RegisterCreatureAI(npc_pet_pri_divine_image);
    RegisterCreatureAI(npc_pet_pri_lightwell);
    RegisterCreatureAI(npc_pet_pri_shadowfiend_mindbender);
    RegisterCreatureAI(npc_pet_pri_thing_from_beyond);
    RegisterCreatureAI(npc_pet_pri_void_lasher);
    RegisterCreatureAI(npc_pet_pri_void_tendril);
}
