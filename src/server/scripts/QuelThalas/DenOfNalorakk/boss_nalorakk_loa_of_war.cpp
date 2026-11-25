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

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Creature.h"
#include "CreatureAIImpl.h"
#include "InstanceScript.h"
#include "GameTime.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellScript.h"
#include "TemporarySummon.h"
#include "den_of_nalorakk.h"

namespace
{
enum NalorakkSpells : uint32
{
    SPELL_ECHOING_MAUL              = 1242860, // 4 s cast on the tank, dummy -> 1242887 at the tank's position
    SPELL_ECHOING_MAUL_DAMAGE       = 1242887, // 8 yd area damage around the dest
    SPELL_FURY_OF_THE_WAR_GOD       = 1243002, // self aura while the Echoes charge
    SPELL_FURY_CHARGE               = 1243011, // charge to Zul'jarra, triggers 1243025 on arrival
    SPELL_FURY_IMPACT               = 1243025, // dummy on Zul'jarra
    SPELL_CONCUSSIVE_SHOCK          = 1243063,
    SPELL_ECHOING_FURY              = 1243408,
    SPELL_DEMORALIZING_SCREAM       = 1262253,
    SPELL_SPECTRAL_SLASH            = 1255577,
    SPELL_FORCEFUL_ROAR             = 1255385
};

enum NalorakkMisc : uint32
{
    NPC_ECHO_OF_NALORAKK            = 247301,
    NPC_ZULJARRA                    = 246409,

    ECHOES_PER_FURY                 = 2
};

constexpr int32 MAX_ENERGY          = 100;
constexpr uint32 FACTION_FRIENDLY   = 35;
constexpr int32 ENERGY_PER_SECOND   = 4; // 100 energy = 25 s, the Fury of the War God opening timer

enum NalorakkEvents : uint32
{
    EVENT_ENERGY = 1,
    EVENT_ECHOING_MAUL,
    EVENT_FORCEFUL_ROAR,
    EVENT_END_FURY,
    EVENT_FURY_CHECK
};

enum EchoStates : uint8
{
    ECHO_IDLE = 0,
    ECHO_CHARGING,
    ECHO_STOPPED
};

constexpr float ECHO_INTERCEPT_RANGE = 3.5f;
constexpr float ECHO_REACH_RANGE     = 4.0f;
constexpr float ECHO_SLASH_RANGE     = 10.0f;
constexpr float ROAR_PUSH_FORCE      = -5.0f;
}

// 246409 - Zul'jarra
// Concussive Shock must not kill her: the Echoes only make her scream.
// At the hub pyre she speaks as a player reaches it (85403 -> 85404); in Nalorakk's arena a player's arrival starts the
// trial (85315, instance_den_of_nalorakk.cpp).
struct npc_nalorakk_zuljarra : public ScriptedAI
{
    npc_nalorakk_zuljarra(Creature* creature) : ScriptedAI(creature) { }

    static constexpr float HubPyreRange = 15.0f;
    static constexpr float ArenaArrivalRange = 30.0f;

    void MoveInLineOfSight(Unit* who) override
    {
        Player* player = who->ToPlayer();
        InstanceScript* instance = me->GetInstanceScript();
        if (!player || !instance)
            return;

        if (me->GetPositionZ() >= 0.0f)
        {
            if (!instance->GetData(DATA_ZULJARRA_HUB_INTRO) && me->IsWithinDist(player, HubPyreRange))
            {
                instance->SetData(DATA_ZULJARRA_HUB_INTRO, 1);
                StartDenOfNalorakkConversation(CONVERSATION_ZULJARRA_HUB_PYRE, me, me->GetPosition(), { me });
            }
            return;
        }

        if (instance->GetData(DATA_NALORAKK_TRIAL) == TRIAL_NOT_STARTED && instance->GetBossState(DATA_NALORAKK) != DONE
            && me->IsWithinDist(player, ArenaArrivalRange))
            instance->SetData(DATA_NALORAKK_TRIAL, TRIAL_INTRO);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (damage >= me->GetHealth())
            damage = me->GetHealth() - 1;
    }

    void UpdateAI(uint32 /*diff*/) override { }
};

// 247301 - Echo of Nalorakk
struct npc_nalorakk_echo : public ScriptedAI
{
    npc_nalorakk_echo(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
    }

    void StartCharge(Creature* zuljarra)
    {
        _zuljarra = zuljarra->GetGUID();
        _state = ECHO_CHARGING;
        me->SetSpeedRate(MOVE_RUN, 1.5f);
        me->GetMotionMaster()->MovePoint(1, zuljarra->GetPosition(), false);
    }

    bool IsSettled() const { return _state == ECHO_STOPPED; }

    // The Echo casts Echoing Maul on the tank whenever Nalorakk does.
    void CastEchoingMaul(Unit* tank)
    {
        if (_state != ECHO_STOPPED || me->HasUnitState(UNIT_STATE_CASTING))
            return;
        me->SetFacingToObject(tank);
        TC_LOG_INFO("scripts.nalorakk", "[{}] Echo of Nalorakk {}: Echoing Maul {} on {}", GameTime::GetGameTimeMS(), me->GetGUID().ToString(), uint32(SPELL_ECHOING_MAUL), tank->GetName());
        DoCast(tank, SPELL_ECHOING_MAUL);
    }

    void Stop()
    {
        _state = ECHO_STOPPED;
        me->StopMoving();
        me->GetMotionMaster()->Clear();
        _slashTimer = 8s;
    }

    void UpdateAI(uint32 diff) override
    {
        if (_state == ECHO_CHARGING)
        {
            _scanTimer += diff;
            if (_scanTimer < 150)
                return;
            _scanTimer = 0;

            // The first player in the path takes Echoing Fury.
            if (Player* player = me->SelectNearestPlayer(ECHO_INTERCEPT_RANGE))
            {
                Stop();
                TC_LOG_INFO("scripts.nalorakk", "[{}] Echo of Nalorakk {}: Echoing Fury {} on {} (max health {})", GameTime::GetGameTimeMS(), me->GetGUID().ToString(), uint32(SPELL_ECHOING_FURY), player->GetName(), player->GetMaxHealth());
                DoCast(player, SPELL_ECHOING_FURY, TRIGGERED_FULL_MASK);
                return;
            }

            if (Creature* zuljarra = ObjectAccessor::GetCreature(*me, _zuljarra))
            {
                if (me->GetExactDist2d(zuljarra) <= ECHO_REACH_RANGE)
                {
                    Stop();
                    TC_LOG_INFO("scripts.nalorakk", "[{}] Echo of Nalorakk {} reached Zul'jarra: Demoralizing Scream {}", GameTime::GetGameTimeMS(), me->GetGUID().ToString(), uint32(SPELL_DEMORALIZING_SCREAM));
                    zuljarra->CastSpell(zuljarra, SPELL_DEMORALIZING_SCREAM, TRIGGERED_FULL_MASK);
                    return;
                }
                if (!me->isMoving())
                    me->GetMotionMaster()->MovePoint(1, zuljarra->GetPosition(), false);
            }
            return;
        }

        if (_state != ECHO_STOPPED)
            return;

        // An Echo left alive slashes at the players near it.
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        if (_slashTimer > Milliseconds(diff))
        {
            _slashTimer -= Milliseconds(diff);
            return;
        }
        if (Player* player = me->SelectNearestPlayer(ECHO_SLASH_RANGE))
        {
            TC_LOG_INFO("scripts.nalorakk", "[{}] Echo of Nalorakk {}: Spectral Slash {} on {}", GameTime::GetGameTimeMS(), me->GetGUID().ToString(), uint32(SPELL_SPECTRAL_SLASH), player->GetName());
            DoCast(player, SPELL_SPECTRAL_SLASH, TRIGGERED_FULL_MASK);
            _slashTimer = 12s; // the dot lasts 12 s and stacks
        }
        else
            _slashTimer = 1s;
    }

private:
    EchoStates _state = ECHO_IDLE;
    ObjectGuid _zuljarra;
    uint32 _scanTimer = 0;
    Milliseconds _slashTimer = 5s;
};

// 246404 - Nalorakk
struct boss_nalorakk_loa_of_war : public BossAI
{
    boss_nalorakk_loa_of_war(Creature* creature) : BossAI(creature, DATA_NALORAKK) { }

    void Reset() override
    {
        _Reset();
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, MAX_ENERGY);
        me->SetPower(POWER_ENERGY, 0);

        // Defeated, he stays standing and friendly; until Loa Speaker Nanea's trial is passed he cannot be engaged.
        if (instance->GetBossState(DATA_NALORAKK) == DONE)
            SetDefeatedLook();
        else
            me->SetImmuneToPC(instance->GetData(DATA_NALORAKK_TRIAL) != TRIAL_PASSED);
    }

    void SetDefeatedLook()
    {
        _defeated = true;
        me->SetFaction(FACTION_FRIENDLY);
        me->SetImmuneToAll(true);
        me->SetReactState(REACT_PASSIVE);
    }

    void DoAction(int32 action) override
    {
        if (action != ACTION_NALORAKK_TRIAL_PASSED || _defeated)
            return;

        StartDenOfNalorakkConversation(CONVERSATION_NALORAKK_TRIAL, me, me->GetPosition(), { me });
        me->SetImmuneToPC(false);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Nalorakk {} is attackable (immune to players {})", me->GetGUID().ToString(), me->IsImmuneToPC() ? 1 : 0);
    }

    // At 1% health Nalorakk is defeated, not killed (docs/reference/den-of-nalorakk.md, Completion): he turns friendly,
    // the encounter is DONE (DungeonEncounter 3209, the journal's last boss: LFGMgr finishes the finder run on it) and
    // the Chest of Proven Valor appears (spawn group on Nalorakk DONE).
    void Defeat()
    {
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Nalorakk defeated at {}/{} health", me->GetHealth(), me->GetMaxHealth());
        EndFury();
        events.Reset();
        summons.DespawnAll();
        me->InterruptNonMeleeSpells(true);
        me->RemoveAllAuras();
        SetDefeatedLook();
        me->AttackStop();
        me->CombatStop(true);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        StartDenOfNalorakkConversation(CONVERSATION_NALORAKK_DEFEATED, me, me->GetPosition(), { me });
        instance->SetBossState(DATA_NALORAKK, DONE);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Nalorakk faction {} immune to players {}, encounter 3209 state {}",
            me->GetFaction(), me->IsImmuneToPC() ? 1 : 0, uint32(instance->GetBossState(DATA_NALORAKK)));
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        if (_defeated)
        {
            damage = 0;
            return;
        }

        uint64 floor = std::max<uint64>(me->CountPctFromMaxHealth(1), 1);
        if (me->GetHealth() <= floor + damage)
        {
            damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
            me->m_Events.AddEventAtOffset([this]() { if (!_defeated) Defeat(); }, 0ms);
        }
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        me->SetPower(POWER_ENERGY, 0);
        events.ScheduleEvent(EVENT_ENERGY, 1s);
        ScheduleCycle();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (_defeated)
            return;

        EndFury();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        EndFury();
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    // One 25 s cycle: Echoing Maul at 5 s and 10 s, Forceful Roar at 17 s, Fury of the War God at 100 energy (25 s).
    void ScheduleCycle()
    {
        events.CancelEvent(EVENT_ECHOING_MAUL);
        events.CancelEvent(EVENT_FORCEFUL_ROAR);
        events.ScheduleEvent(EVENT_ECHOING_MAUL, 5s);
        events.ScheduleEvent(EVENT_ECHOING_MAUL, 10s);
        events.ScheduleEvent(EVENT_FORCEFUL_ROAR, 17s);
    }

    Creature* GetZuljarra() const
    {
        return me->FindNearestCreature(NPC_ZULJARRA, 150.0f, true);
    }

    void StartFury()
    {
        Creature* zuljarra = GetZuljarra();
        if (!zuljarra)
        {
            TC_LOG_INFO("scripts.nalorakk", "[{}] Nalorakk: Fury of the War God ready but Zul'jarra ({}) is not within 150 yd", GameTime::GetGameTimeMS(), uint32(NPC_ZULJARRA));
            return;
        }

        TC_LOG_INFO("scripts.nalorakk", "[{}] Nalorakk: Fury of the War God {} at 100 energy, Zul'jarra {} at ({:.1f}, {:.1f})", GameTime::GetGameTimeMS(), uint32(SPELL_FURY_OF_THE_WAR_GOD), zuljarra->GetGUID().ToString(), zuljarra->GetPositionX(), zuljarra->GetPositionY());
        me->SetPower(POWER_ENERGY, 0);
        DoCastSelf(SPELL_FURY_OF_THE_WAR_GOD, TRIGGERED_FULL_MASK);
        // The charge's destination is Zul'jarra (spell_condition); the charge movement is suppressed
        // (spell_nalorakk_fury_charge) and its arrival trigger 1243025 calls FuryImpact.
        me->CastSpell(zuljarra, SPELL_FURY_CHARGE, TRIGGERED_FULL_MASK);
        ScheduleCycle();
        // The Fury aura is channelled: it ends when the last Echo has stopped (500 ms checks), 12 s at the latest.
        events.ScheduleEvent(EVENT_END_FURY, 12s);
        events.ScheduleEvent(EVENT_FURY_CHECK, 1s);
    }

    // Nalorakk headbutts Zul'jarra into Concussive Shock, the previous Echoes vanish and new ones charge her.
    void FuryImpact(Unit* target)
    {
        // The charge's arrival trigger also lands on Nalorakk himself (its target A is the caster): only Zul'jarra counts.
        Creature* zuljarra = target ? target->ToCreature() : nullptr;
        if (!zuljarra || zuljarra->GetEntry() != NPC_ZULJARRA)
            return;

        TC_LOG_INFO("scripts.nalorakk", "[{}] Nalorakk: Concussive Shock {} on Zul'jarra {} spawn {} level {} (health {}/{})", GameTime::GetGameTimeMS(), uint32(SPELL_CONCUSSIVE_SHOCK), zuljarra->GetGUID().ToString(), zuljarra->GetSpawnId(), uint32(zuljarra->GetLevel()), zuljarra->GetHealth(), zuljarra->GetMaxHealth());
        DoCast(zuljarra, SPELL_CONCUSSIVE_SHOCK, TRIGGERED_FULL_MASK);
        zuljarra->SetUnitFlag(UNIT_FLAG_STUNNED);

        summons.DespawnEntry(NPC_ECHO_OF_NALORAKK);

        float angle = me->GetAbsoluteAngle(zuljarra);
        for (uint32 i = 0; i < ECHOES_PER_FURY; ++i)
        {
            float lateral = (float(i) - float(ECHOES_PER_FURY - 1) / 2.0f) * 8.0f;
            float x = me->GetPositionX() + 5.0f * std::cos(angle) + lateral * std::cos(angle + float(M_PI) / 2.0f);
            float y = me->GetPositionY() + 5.0f * std::sin(angle) + lateral * std::sin(angle + float(M_PI) / 2.0f);
            if (Creature* echo = me->SummonCreature(NPC_ECHO_OF_NALORAKK, x, y, me->GetPositionZ(), angle, TEMPSUMMON_MANUAL_DESPAWN))
                if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                {
                echoAI->StartCharge(zuljarra);
                TC_LOG_INFO("scripts.nalorakk", "[{}] Nalorakk: Echo of Nalorakk {} charges Zul'jarra (level {}, health {})", GameTime::GetGameTimeMS(), echo->GetGUID().ToString(), uint32(echo->GetLevel()), echo->GetMaxHealth());
            }
        }
    }

    bool AnyEchoCharging() const
    {
        for (ObjectGuid const& guid : summons)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid))
                if (echo->GetEntry() == NPC_ECHO_OF_NALORAKK)
                    if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                        if (!echoAI->IsSettled())
                            return true;
        return false;
    }

    void EndFury()
    {
        events.CancelEvent(EVENT_END_FURY);
        events.CancelEvent(EVENT_FURY_CHECK);
        me->RemoveAurasDueToSpell(SPELL_FURY_OF_THE_WAR_GOD);
        if (Creature* zuljarra = GetZuljarra())
        {
            if (zuljarra->HasUnitFlag(UNIT_FLAG_STUNNED))
                TC_LOG_INFO("scripts.nalorakk", "[{}] Nalorakk: Fury of the War God ends, Zul'jarra recovers (health {}/{})", GameTime::GetGameTimeMS(), zuljarra->GetHealth(), zuljarra->GetMaxHealth());
            zuljarra->RemoveUnitFlag(UNIT_FLAG_STUNNED);
        }
    }

    void CastEchoingMaul()
    {
        Unit* tank = me->GetVictim();
        if (!tank)
            return;

        SpellCastResult result = DoCast(tank, SPELL_ECHOING_MAUL);
        TC_LOG_INFO("scripts.nalorakk", "[{}] Nalorakk: Echoing Maul {} on {} result {} energy {} echoes {}", GameTime::GetGameTimeMS(), uint32(SPELL_ECHOING_MAUL), tank->GetName(), uint32(result), me->GetPower(POWER_ENERGY), summons.size());
        for (ObjectGuid const& guid : summons)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid))
                if (echo->GetEntry() == NPC_ECHO_OF_NALORAKK)
                    if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                        echoAI->CastEchoingMaul(tank);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENERGY:
                    events.Repeat(1s);
                    me->SetPower(POWER_ENERGY, std::min(me->GetPower(POWER_ENERGY) + ENERGY_PER_SECOND, MAX_ENERGY));
                    if (me->GetPower(POWER_ENERGY) >= MAX_ENERGY && !me->HasUnitState(UNIT_STATE_CASTING))
                        StartFury();
                    break;
                case EVENT_ECHOING_MAUL:
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                        events.Repeat(500ms);
                    else
                        CastEchoingMaul();
                    break;
                case EVENT_FORCEFUL_ROAR:
                    if (me->HasUnitState(UNIT_STATE_CASTING))
                        events.Repeat(500ms);
                    else
                    {
                        SpellCastResult result = DoCastSelf(SPELL_FORCEFUL_ROAR);
                        TC_LOG_INFO("scripts.nalorakk", "[{}] Nalorakk: Forceful Roar {} result {}", GameTime::GetGameTimeMS(), uint32(SPELL_FORCEFUL_ROAR), uint32(result));
                    }
                    break;
                case EVENT_END_FURY:
                    EndFury();
                    break;
                case EVENT_FURY_CHECK:
                    if (AnyEchoCharging())
                        events.Repeat(500ms);
                    else
                        EndFury();
                    break;
                default:
                    break;
            }
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        DoMeleeAttackIfReady();
    }

private:
    bool _defeated = false;
};

// 1242860 - Echoing Maul
class spell_nalorakk_echoing_maul : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ECHOING_MAUL_DAMAGE });
    }

    void HandleAfterCast()
    {
        // The dummy effect names no target, so the cast carries none: Echoing Maul marks the tank, which is
        // the victim of Nalorakk (and of the boss that summoned an Echo). The 8 yd area damage lands on it.
        Unit* caster = GetCaster();
        Unit* target = caster->GetVictim();
        if (!target)
            if (TempSummon* summon = caster->ToTempSummon())
                if (Unit* summoner = summon->GetSummonerUnit())
                    target = summoner->GetVictim();
        if (!target)
            return;

        // The area damage is credited to this Echoing Maul cast (its m_originalCastId), so the bot heal
        // predictor learns Echoing Maul's per-cast damage.
        SpellCastResult result = caster->CastSpell(target->GetPosition(), SPELL_ECHOING_MAUL_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        TC_LOG_INFO("scripts.nalorakk", "[{}] {} {}: Echoing Maul lands on {}, area damage {} result {}", GameTime::GetGameTimeMS(), caster->GetName(), caster->GetGUID().ToString(), target->GetName(), uint32(SPELL_ECHOING_MAUL_DAMAGE), uint32(result));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_nalorakk_echoing_maul::HandleAfterCast);
    }
};

// 1243011 - Fury of the War God
class spell_nalorakk_fury_charge : public SpellScript
{
    void SuppressCharge(SpellEffIndex effIndex)
    {
        // Nalorakk stays on the tank; the arrival trigger (1243025) still fires on Zul'jarra.
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectLaunchTarget += SpellEffectFn(spell_nalorakk_fury_charge::SuppressCharge, EFFECT_0, SPELL_EFFECT_CHARGE);
    }
};

// 1243025 - Fury of the War Gods
class spell_nalorakk_fury_impact : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster)
            return;

        if (boss_nalorakk_loa_of_war* ai = CAST_AI(boss_nalorakk_loa_of_war, caster->AI()))
            ai->FuryImpact(GetHitUnit());
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nalorakk_fury_impact::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 39693 - Forceful Roar (created by 1255385 effect 0)
struct at_nalorakk_forceful_roar : AreaTriggerAI
{
    at_nalorakk_forceful_roar(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        TC_LOG_INFO("scripts.nalorakk", "[{}] Forceful Roar pushes {}", GameTime::GetGameTimeMS(), unit->GetName());
        unit->ApplyMovementForce(at->GetGUID(), at->GetPosition(), ROAR_PUSH_FORCE, MovementForceType::Gravity);
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        if (!unit->IsPlayer())
            return;

        unit->RemoveMovementForce(at->GetGUID());
    }

    void OnRemove() override
    {
        for (ObjectGuid const& guid : at->GetInsideUnits())
            if (Unit* unit = ObjectAccessor::GetUnit(*at, guid))
                unit->RemoveMovementForce(at->GetGUID());
    }
};

void AddSC_boss_nalorakk_loa_of_war()
{
    RegisterDenOfNalorakkCreatureAI(boss_nalorakk_loa_of_war);
    RegisterCreatureAI(npc_nalorakk_zuljarra);
    RegisterCreatureAI(npc_nalorakk_echo);
    RegisterSpellScript(spell_nalorakk_echoing_maul);
    RegisterSpellScript(spell_nalorakk_fury_charge);
    RegisterSpellScript(spell_nalorakk_fury_impact);
    RegisterAreaTriggerAI(at_nalorakk_forceful_roar);
}
