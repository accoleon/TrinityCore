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

#include "shadowfang_keep.h"
#include "ObjectMgr.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "Player.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "CreatureAIImpl.h"
#include "Map.h"
#include "ObjectAccessor.h"

namespace CommanderSpringvale
{
enum Spells
{
    // Commander Springvale
    SPELL_MALEFIC_STRIKE                    = 93685,
    SPELL_UNHOLY_POWER                      = 93686,
    // 93716 (the summon of the Shield of the Perfidious focus) is not in this client: the encounter summons the focus itself
    SPELL_SHIELD_OF_THE_PERFIDIOUS          = 93693,
    SPELL_DESECRATION_DUMMY                 = 93688,
    SPELL_DESECRATION                       = 93687,
    SPELL_DESECRATION_ARM_AURA              = 67803,
    SPELL_WORD_OF_SHAME                     = 93852,

    // Wailing Guardsman
    SPELL_UNHOLY_EMPOWERMENT                = 93844,
    SPELL_SCREAMS_OF_THE_PAST               = 7074,
    SPELL_MORTAL_STRIKE                     = 91801,

    //Tormented Officer
    SPELL_FORSAKEN_ABILITY                  = 7054,
    SPELL_FORSAKEN_ABILITY_DAMAGE           = 7038,
    SPELL_FORSAKEN_ABILITY_ARMOR            = 7039,
    SPELL_FORSAKEN_ABILITY_HEAL             = 7041,
    SPELL_FORSAKEN_ABILITY_SPEED            = 7042,
    SPELL_FORSAKEN_ABILITY_HEALTH           = 7040,
    SPELL_SHIELD_WALL                       = 91463
};

enum Texts
{
    SAY_AGGRO   = 0,
    SAY_ADDS    = 1,
    SAY_SLAY    = 2,
    SAY_DEATH   = 3
};

enum Events
{
    // Commander Springvale
    EVENT_MALEFIC_STRIKE = 1,
    EVENT_SHIELD_OF_THE_PERFIDIOUS,
    EVENT_DESECRATION,
    EVENT_SUMMON_ADDS,
    EVENT_WORD_OF_SHAME,

    // Wailing Guardsman
    EVENT_UNHOLY_EMPOWERMENT,
    EVENT_SCREAMS_OF_THE_PAST,
    EVENT_MORTAL_STRIKE,

    // Tormented Officer
    EVENT_FORSAKEN_ABILITY
};

enum Actions
{
    ACTION_UNHOLY_POWER = 1
};

// Heroic additional adds
Position const OfficerPos = {-229.681f, 2260.03f, 102.84f, 3.45575f};
Position const GuardsmanPos = {-228.33f, 2254.39f, 102.84f, 3.36848f};

// Encounter spawn positions
Position const SpawnPos[] =
{
    {-235.5069f, 2230.76f, 93.70721f, 0.0f}, // Wailing Guardsman
    {-266.2257f, 2270.207f, 96.51828f, 0.0f} // Tormented Officer
};

struct boss_commander_springvale : public BossAI
{
    boss_commander_springvale(Creature* creature) : BossAI(creature, BOSS_COMMANDER_SPRINGVALE) { }

    void Reset() override
    {
        _Reset();
        if (IsHeroic())
        {
            DoSummon(NPC_WAILING_GUARDSMAN, GuardsmanPos, 4s, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
            DoSummon(NPC_TORMENTED_OFFICER, OfficerPos, 4s, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        Talk(SAY_AGGRO);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me);
        events.ScheduleEvent(EVENT_MALEFIC_STRIKE, 5s);
        events.ScheduleEvent(EVENT_DESECRATION, 9s + 500ms);
        if (IsHeroic())
            events.ScheduleEvent(EVENT_SUMMON_ADDS, 41s);
    }

    void OnSpellCast(SpellInfo const* spell) override { LogBossCast(me, spell); }

    void JustDied(Unit* /*killer*/) override
    {
        Talk(SAY_DEATH);
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WORD_OF_SHAME);
    }

    void KilledUnit(Unit* target) override
    {
        if (target->GetTypeId() == TYPEID_PLAYER)
            Talk(SAY_SLAY);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        _EnterEvadeMode();
        summons.DespawnAll();
        instance->SetBossState(BOSS_COMMANDER_SPRINGVALE, FAIL);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_WORD_OF_SHAME);
        _DespawnAtEvade();
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
        switch (summon->GetEntry())
        {
            case NPC_TORMENTED_OFFICER:
            case NPC_WAILING_GUARDSMAN:
                if (me->IsInCombat())
                    summon->GetMotionMaster()->MovePoint(0, me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), true);
                break;
            case NPC_SHIELD_FOCUS:
                me->StopMoving();
                me->SetFacingToObject(summon);
                DoCast(summon, SPELL_SHIELD_OF_THE_PERFIDIOUS);
                break;
            default:
                break;
        }
    }

    void DoAction(int32 action) override
    {
        switch (action)
        {
            case ACTION_UNHOLY_POWER:
                if (IsHeroic() && urand(0, 1))
                    events.ScheduleEvent(EVENT_WORD_OF_SHAME, 1s);
                else
                    events.ScheduleEvent(EVENT_SHIELD_OF_THE_PERFIDIOUS, 1s);
                break;
            default:
                break;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MALEFIC_STRIKE:
                    if (!me->HasAura(SPELL_SHIELD_OF_THE_PERFIDIOUS))
                        DoCastVictim(SPELL_MALEFIC_STRIKE);
                    events.Repeat(5s, 6s);
                    break;
                case EVENT_SHIELD_OF_THE_PERFIDIOUS:
                {
                    me->RemoveAurasDueToSpell(SPELL_UNHOLY_POWER);
                    // The focus the boss channels into: summoned here, JustSummoned starts the channel
                    Position focusPos = me->GetNearPosition(18.0f, frand(0.0f, 2.0f * float(M_PI)));
                    me->SummonCreature(NPC_SHIELD_FOCUS, focusPos, TEMPSUMMON_TIMED_DESPAWN, 10s);
                    break;
                }
                case EVENT_DESECRATION:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_DESECRATION);
                    events.Repeat(28s);
                    break;
                case EVENT_SUMMON_ADDS:
                    Talk(SAY_ADDS);
                    DoSummon(NPC_WAILING_GUARDSMAN, SpawnPos[0], 4s, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                    DoSummon(NPC_TORMENTED_OFFICER, SpawnPos[1], 4s, TEMPSUMMON_CORPSE_TIMED_DESPAWN);
                    events.Repeat(41s);
                    break;
                case EVENT_WORD_OF_SHAME:
                    me->RemoveAurasDueToSpell(SPELL_UNHOLY_POWER);
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true, true, -int32(SPELL_WORD_OF_SHAME)))
                        DoCast(target, SPELL_WORD_OF_SHAME, true);
                    else
                        events.ScheduleEvent(EVENT_SHIELD_OF_THE_PERFIDIOUS, 1ms);
                    break;
                default:
                    break;
            }
        }
        DoMeleeAttackIfReady();
    }
};

struct npc_wailing_guardsman : public ScriptedAI
{
    npc_wailing_guardsman(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void JustEngagedWith(Unit* who) override
    {
        if (Creature* tormentedOfficer = me->FindNearestCreature(NPC_TORMENTED_OFFICER, 20.0f))
            if (tormentedOfficer->IsAIEnabled())
                tormentedOfficer->AI()->AttackStart(who);
        _events.ScheduleEvent(EVENT_MORTAL_STRIKE, 11s);
        _events.ScheduleEvent(EVENT_SCREAMS_OF_THE_PAST, 14s);
        _events.ScheduleEvent(EVENT_UNHOLY_EMPOWERMENT, 28s, 30s);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_MORTAL_STRIKE:
                    DoCastVictim(SPELL_MORTAL_STRIKE);
                    _events.Repeat(12s);
                    break;
                case EVENT_SCREAMS_OF_THE_PAST:
                    DoCastAOE(SPELL_SCREAMS_OF_THE_PAST);
                    break;
                case EVENT_UNHOLY_EMPOWERMENT:
                    if (Creature* springvale = _instance->GetCreature(BOSS_COMMANDER_SPRINGVALE))
                        DoCast(springvale, SPELL_UNHOLY_EMPOWERMENT);
                    break;
                default:
                    break;
            }
        }
        DoMeleeAttackIfReady();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
};

struct npc_tormented_officer : public ScriptedAI
{
    npc_tormented_officer(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()), _shielded(false) { }

    void JustEngagedWith(Unit* who) override
    {
        if (Creature* wailingGuardsman = me->FindNearestCreature(NPC_WAILING_GUARDSMAN, 20.0f))
            if (wailingGuardsman->IsAIEnabled())
                wailingGuardsman->AI()->AttackStart(who);
        _shielded = false;
        _events.ScheduleEvent(EVENT_UNHOLY_EMPOWERMENT, 28s, 30s);
        _events.ScheduleEvent(EVENT_FORSAKEN_ABILITY, 17s);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (me->HealthBelowPctDamaged(20, damage) && !_shielded)
        {
            DoCast(me, SPELL_SHIELD_WALL);
            _shielded = true;
        }
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _events.Update(diff);

        while (uint32 eventId = _events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_FORSAKEN_ABILITY:
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 50.0f, true))
                        DoCast(target, SPELL_FORSAKEN_ABILITY);
                    break;
                case EVENT_UNHOLY_EMPOWERMENT:
                    if (Creature* springvale = _instance->GetCreature(BOSS_COMMANDER_SPRINGVALE))
                        DoCast(springvale, SPELL_UNHOLY_EMPOWERMENT);
                    break;
                default:
                    break;
            }
        }
        DoMeleeAttackIfReady();
    }

private:
    InstanceScript* _instance;
    EventMap _events;
    bool _shielded;
};

class spell_sfk_forsaken_ability : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo(
        {
            SPELL_FORSAKEN_ABILITY_DAMAGE,
            SPELL_FORSAKEN_ABILITY_ARMOR,
            SPELL_FORSAKEN_ABILITY_SPEED,
            SPELL_FORSAKEN_ABILITY_HEAL,
            SPELL_FORSAKEN_ABILITY_HEALTH
        });
    }

    void OnPeriodic(AuraEffect const* /*aurEff*/)
    {
        Unit* owner = GetTarget();
        switch (urand(0, 4))
        {
            case 0: owner->CastSpell(owner, SPELL_FORSAKEN_ABILITY_DAMAGE, true); break;
            case 1: owner->CastSpell(owner, SPELL_FORSAKEN_ABILITY_ARMOR, true); break;
            case 2: owner->CastSpell(owner, SPELL_FORSAKEN_ABILITY_SPEED, true); break;
            case 3: owner->CastSpell(owner, SPELL_FORSAKEN_ABILITY_HEAL, true); break;
            default: owner->CastSpell(owner, SPELL_FORSAKEN_ABILITY_HEALTH, true); break;
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_sfk_forsaken_ability::OnPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
    }
};

// 93686 - Unholy Power
class spell_sfk_unholy_power : public SpellScript
{
    void HandleStacks()
    {
        if (Creature* target = GetHitCreature())
            if (Aura* aura = target->GetAura(SPELL_UNHOLY_POWER))
                if (aura->GetStackAmount() == 3 && target->IsAIEnabled())
                    target->AI()->DoAction(ACTION_UNHOLY_POWER);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sfk_unholy_power::HandleStacks);
    }
};

// 93844 - Unholy Empowerment
class spell_sfk_unholy_empowerment : public SpellScript
{
    void HandleStacks()
    {
        if (Creature* target = GetHitCreature())
        {
            if (Aura* aura = target->GetAura(SPELL_UNHOLY_POWER))
                if (aura->GetStackAmount() == 3 && target->IsAIEnabled())
                    target->AI()->DoAction(ACTION_UNHOLY_POWER);

            if (InstanceScript* instance = target->GetInstanceScript())
                if (!instance->instance->GetWorldStateValue(WORLD_STATE_ID_TO_THE_GROUND))
                    instance->DoUpdateWorldState(WORLD_STATE_ID_TO_THE_GROUND, 1);
        }
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_sfk_unholy_empowerment::HandleStacks);
    }
};
}

void AddSC_boss_commander_springvale()
{
    using namespace CommanderSpringvale;
    RegisterShadowfangKeepCreatureAI(boss_commander_springvale);
    RegisterShadowfangKeepCreatureAI(npc_wailing_guardsman);
    RegisterShadowfangKeepCreatureAI(npc_tormented_officer);
    RegisterSpellScript(spell_sfk_forsaken_ability);
    RegisterSpellScript(spell_sfk_unholy_power);
    RegisterSpellScript(spell_sfk_unholy_empowerment);
}
