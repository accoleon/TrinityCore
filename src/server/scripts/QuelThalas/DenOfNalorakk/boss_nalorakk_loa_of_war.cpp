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
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "StringFormat.h"
#include "Containers.h"
#include "Map.h"
#include "TemporarySummon.h"
#include "den_of_nalorakk.h"
#include <limits>

namespace
{
enum NalorakkSpells : uint32
{
    SPELL_ECHOING_MAUL              = 1242860, // 4 s cast, dummy with no target: on completion marks MARKS_PER_CAST players
    SPELL_ECHOING_MAUL_MARK         = 1242869, // 4 s dummy aura; on expiry an Echo of Nalorakk drops at the bearer and 1242887 lands there
    SPELL_ECHOING_MAUL_DAMAGE       = 1242887, // 8 yd area damage around the dest
    SPELL_ECHO_ECHOING_MAUL         = 1242976, // the Echo's own 4 s cast (dummy on self) -> 1242887 around the Echo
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

    // The Method guide's mark count (Mythic+); the decided Normal count is the same.
    MARKS_PER_CAST                  = 3,
    // An Echo charges at most this many Furies of the War God: "Each Echo remains for one additional Fury of the War
    // God, then vanishes" (1243002's description) - it vanishes when its second charge ends.
    ECHO_FURIES                     = 2,
    // The current victim is left out of the marks while at least this many players are alive.
    MARK_SPARE_VICTIM_ALIVE         = 4
};

constexpr int32 MAX_ENERGY          = 100;

enum NalorakkTexts : uint8
{
    SAY_TRIAL_PASSED                = 0, // 296841 (yell)
    SAY_DEFEATED                    = 1  // 296883
};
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
        ++_furies;
        me->SetSpeedRate(MOVE_RUN, 1.5f);
        me->GetMotionMaster()->MovePoint(1, zuljarra->GetPosition(), false);
    }

    bool IsSettled() const { return _state == ECHO_STOPPED; }
    uint32 GetFuries() const { return _furies; }

    // A marked player's expiry drops the Echo where the player stood: it stays there.
    void Settle()
    {
        Stop();
    }

    // Whenever Nalorakk casts Echoing Maul, every settled Echo casts its own (1242976): on completion 1242887 lands
    // around the Echo itself (spell_nalorakk_echo_echoing_maul).
    void CastEchoingMaul()
    {
        if (_state != ECHO_STOPPED || me->HasUnitState(UNIT_STATE_CASTING))
            return;
        SpellCastResult result = DoCastSelf(SPELL_ECHO_ECHOING_MAUL);
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {}: Echoing Maul {} at ({:.1f}, {:.1f}) result {} furies {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), uint32(SPELL_ECHO_ECHOING_MAUL), me->GetPositionX(), me->GetPositionY(), uint32(result), _furies);
    }

    void Stop()
    {
        _state = ECHO_STOPPED;
        me->StopMoving();
        me->GetMotionMaster()->Clear();
        _slashTimer = 8s;
        // The end of its last charge: the Echo vanishes.
        if (_furies >= ECHO_FURIES)
        {
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {} vanishes after {} Furies of the War God", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), _furies);
            me->DespawnOrUnsummon(1s);
        }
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
                TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {}: Echoing Fury {} on {} (max health {})", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), uint32(SPELL_ECHOING_FURY), player->GetName(), player->GetMaxHealth());
                DoCast(player, SPELL_ECHOING_FURY, TRIGGERED_FULL_MASK);
                return;
            }

            if (Creature* zuljarra = ObjectAccessor::GetCreature(*me, _zuljarra))
            {
                if (me->GetExactDist2d(zuljarra) <= ECHO_REACH_RANGE)
                {
                    Stop();
                    TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {} reached Zul'jarra: Demoralizing Scream {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), uint32(SPELL_DEMORALIZING_SCREAM));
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
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {}: Spectral Slash {} on {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), uint32(SPELL_SPECTRAL_SLASH), player->GetName());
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
    uint32 _furies = 0;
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

        Talk(SAY_TRIAL_PASSED);
        me->SetImmuneToPC(false);
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: Nalorakk {} is attackable (immune to players {})", me->GetGUID().ToString(), me->IsImmuneToPC() ? 1 : 0);
    }

    // At 1% health Nalorakk is defeated, not killed (docs/reference/den-of-nalorakk.md, Completion): he turns friendly,
    // the encounter is DONE (DungeonEncounter 3209, the journal's last boss: LFGMgr finishes the finder run on it) and
    // the Chest of Proven Valor appears (spawn group on Nalorakk DONE).
    void Defeat()
    {
        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: i{} Nalorakk defeated at {}/{} health", me->GetInstanceId(), me->GetHealth(), me->GetMaxHealth());
        EndFury();
        events.Reset();
        summons.DespawnAll();
        me->InterruptNonMeleeSpells(true);
        me->RemoveAllAuras();
        SetDefeatedLook();
        me->AttackStop();
        me->CombatStop(true);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        Talk(SAY_DEFEATED);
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
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: engaged by {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), who ? who->GetName() : "none");
        me->SetPower(POWER_ENERGY, 0);
        events.ScheduleEvent(EVENT_ENERGY, 1s);
        ScheduleCycle();
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (_defeated)
            return;

        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: evades ({} Echoes despawn)", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(summons.size()));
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
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Fury of the War God ready but Zul'jarra ({}) is not within 150 yd", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(NPC_ZULJARRA));
            return;
        }

        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Fury of the War God {} at 100 energy, Zul'jarra {} at ({:.1f}, {:.1f})", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_FURY_OF_THE_WAR_GOD), zuljarra->GetGUID().ToString(), zuljarra->GetPositionX(), zuljarra->GetPositionY());
        me->SetPower(POWER_ENERGY, 0);
        DoCastSelf(SPELL_FURY_OF_THE_WAR_GOD, TRIGGERED_FULL_MASK);
        // The charge's destination is Zul'jarra (spell_condition); the charge movement is suppressed
        // (spell_nalorakk_fury_charge) and its arrival trigger 1243025 calls FuryImpact.
        me->CastSpell(zuljarra, SPELL_FURY_CHARGE, TRIGGERED_FULL_MASK);
        ScheduleCycle();
        // The Fury aura lasts while the Echoes charge: it ends when the last Echo has stopped (500 ms checks from the
        // charge's arrival, FuryImpact, which lands 0.9-1.2 s after this - a check 1 s from here ended the Fury before
        // the Echoes were sent), 12 s at the latest.
        events.ScheduleEvent(EVENT_END_FURY, 12s);
    }

    // Nalorakk headbutts Zul'jarra into Concussive Shock, the previous Echoes vanish and new ones charge her.
    void FuryImpact(Unit* target)
    {
        // The charge's arrival trigger also lands on Nalorakk himself (its target A is the caster): only Zul'jarra counts.
        Creature* zuljarra = target ? target->ToCreature() : nullptr;
        if (!zuljarra || zuljarra->GetEntry() != NPC_ZULJARRA)
            return;

        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Concussive Shock {} on Zul'jarra {} spawn {} level {} (health {}/{})", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_CONCUSSIVE_SHOCK), zuljarra->GetGUID().ToString(), zuljarra->GetSpawnId(), uint32(zuljarra->GetLevel()), zuljarra->GetHealth(), zuljarra->GetMaxHealth());
        DoCast(zuljarra, SPELL_CONCUSSIVE_SHOCK, TRIGGERED_FULL_MASK);
        zuljarra->SetUnitFlag(UNIT_FLAG_STUNNED);

        // The Echoes the marks dropped charge her; Fury summons none of its own.
        uint32 sent = 0;
        for (ObjectGuid const& guid : summons)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid))
                if (echo->GetEntry() == NPC_ECHO_OF_NALORAKK && echo->IsAlive())
                    if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                        if (echoAI->IsSettled() && echoAI->GetFuries() < ECHO_FURIES)
                        {
                            echoAI->StartCharge(zuljarra);
                            ++sent;
                            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Echo of Nalorakk {} charges Zul'jarra from ({:.1f}, {:.1f}) fury {} (level {}, health {})", GameTime::GetGameTimeMS(), me->GetInstanceId(), echo->GetGUID().ToString(), echo->GetPositionX(), echo->GetPositionY(), echoAI->GetFuries(), uint32(echo->GetLevel()), echo->GetMaxHealth());
                        }
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Fury of the War God sends {} Echoes of Nalorakk at Zul'jarra", GameTime::GetGameTimeMS(), me->GetInstanceId(), sent);
        events.ScheduleEvent(EVENT_FURY_CHECK, 500ms);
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
                TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Fury of the War God ends, Zul'jarra recovers (health {}/{})", GameTime::GetGameTimeMS(), me->GetInstanceId(), zuljarra->GetHealth(), zuljarra->GetMaxHealth());
            zuljarra->RemoveUnitFlag(UNIT_FLAG_STUNNED);
        }
    }

    void CastEchoingMaul()
    {
        Unit* tank = me->GetVictim();
        if (!tank)
            return;

        // The dummy names no target; the cast is aimed at the victim so Nalorakk keeps facing the tank. The marks are
        // chosen when it completes (MarkPlayers).
        SpellCastResult result = DoCast(tank, SPELL_ECHOING_MAUL);
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Echoing Maul {} on {} result {} energy {} echoes {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_ECHOING_MAUL), tank->GetName(), uint32(result), me->GetPower(POWER_ENERGY), summons.size());
        for (ObjectGuid const& guid : summons)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid))
                if (echo->GetEntry() == NPC_ECHO_OF_NALORAKK && echo->IsAlive())
                    if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                        echoAI->CastEchoingMaul();
    }

    // 1242860 completed: MARKS_PER_CAST random players on the threat list take 1242869, the current victim left out
    // while at least MARK_SPARE_VICTIM_ALIVE players are alive (the tank holds Nalorakk; with fewer alive every player
    // is a candidate). The mark is credited to the Echoing Maul cast, so its expiry damage is too.
    void MarkPlayers(Spell const* maul)
    {
        if (_defeated)
            return;

        // Every player on the threat list (the count is a cap: 0 would select none).
        std::list<Unit*> alive;
        SelectTargetList(alive, std::numeric_limits<uint32>::max(), SelectTargetMethod::Random, 0, 100.0f, true);
        Unit* victim = me->GetVictim();
        bool const spareVictim = alive.size() >= MARK_SPARE_VICTIM_ALIVE;
        std::list<Unit*> candidates;
        for (Unit* unit : alive)
            if (unit->IsAlive() && (!spareVictim || unit != victim))
                candidates.push_back(unit);
        Trinity::Containers::RandomResize(candidates, MARKS_PER_CAST);

        std::string marked;
        for (Unit* unit : candidates)
        {
            SpellCastResult result = me->CastSpell(unit, SPELL_ECHOING_MAUL_MARK, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(maul));
            marked += Trinity::StringFormat("{}{} ({:.1f}, {:.1f}) result {}", marked.empty() ? "" : ", ", unit->GetName(), unit->GetPositionX(), unit->GetPositionY(), uint32(result));
        }
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Echoing Maul marks {} of {} players (victim {} spared {}): {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(candidates.size()), uint32(alive.size()), victim ? victim->GetName() : "none", spareVictim ? 1 : 0, marked);
    }

    // A mark expired on \a bearer: 1242887 lands at its position, credited to the mark's cast (its root is the Echoing
    // Maul cast), and an Echo of Nalorakk is left there. 1242869's EffectMiscValue names 1242953, the Echo's summon, whose
    // destination is in front of its caster; Nalorakk summons the Echo at the bearer directly, so it is his summon
    // (Fury of the War God sends it, the encounter despawns it).
    void DropEcho(Unit* bearer, ObjectGuid markCastId)
    {
        if (_defeated || !me->IsAlive() || !me->IsEngaged())
            return;

        Position const pos = bearer->GetPosition();
        Player const* nearest = nullptr;
        float nearestYd = 0.0f;
        uint32 within = 0;
        float const radius = sSpellMgr->AssertSpellInfo(SPELL_ECHOING_MAUL_DAMAGE, me->GetMap()->GetDifficultyID())->GetEffect(EFFECT_0).CalcRadius(me, SpellTargetIndex::TargetB).Max;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player const* player = ref.GetSource();
            if (player == bearer || !player->IsAlive())
                continue;
            float const yd = player->GetExactDist2d(pos);
            if (!nearest || yd < nearestYd)
            {
                nearest = player;
                nearestYd = yd;
            }
            if (yd <= radius + player->GetCombatReach())
                ++within;
        }

        SpellCastResult result = me->CastSpell(pos, SPELL_ECHOING_MAUL_DAMAGE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCastId(markCastId));
        Creature* echo = me->SummonCreature(NPC_ECHO_OF_NALORAKK, pos, TEMPSUMMON_MANUAL_DESPAWN);
        if (echo)
            if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                echoAI->Settle();
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Echoing Maul mark expires on {} at ({:.1f}, {:.1f}): nearest other player {} at {:.1f} yd, {} within {:.0f} yd, area damage {} result {}, Echo of Nalorakk {}",
            GameTime::GetGameTimeMS(), me->GetInstanceId(), bearer->GetName(), pos.GetPositionX(), pos.GetPositionY(), nearest ? nearest->GetName() : "none", nearestYd, within, radius,
            uint32(SPELL_ECHOING_MAUL_DAMAGE), uint32(result), echo ? echo->GetGUID().ToString() : "not summoned");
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
                        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Forceful Roar {} result {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_FORCEFUL_ROAR), uint32(result));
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
        return ValidateSpellInfo({ SPELL_ECHOING_MAUL_MARK, SPELL_ECHOING_MAUL_DAMAGE });
    }

    void HandleAfterCast()
    {
        // The dummy effect names no target: on completion Nalorakk marks the players (1242869).
        Creature* caster = GetCaster()->ToCreature();
        if (!caster)
            return;
        if (boss_nalorakk_loa_of_war* ai = CAST_AI(boss_nalorakk_loa_of_war, caster->AI()))
            ai->MarkPlayers(GetSpell());
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_nalorakk_echoing_maul::HandleAfterCast);
    }
};

// 1242869 - Echoing Maul (the mark)
class spell_nalorakk_echoing_maul_mark : public AuraScript
{
    void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        Unit* bearer = GetTarget();
        AuraRemoveMode const removeMode = GetTargetApplication()->GetRemoveMode();
        if (removeMode != AURA_REMOVE_BY_EXPIRE)
        {
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Echoing Maul mark removed from {} at ({:.1f}, {:.1f}) remove mode {}: no Echo", GameTime::GetGameTimeMS(), bearer->GetInstanceId(), bearer->GetName(), bearer->GetPositionX(), bearer->GetPositionY(), uint32(removeMode));
            return;
        }

        Creature* caster = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (!caster)
            return;
        if (boss_nalorakk_loa_of_war* ai = CAST_AI(boss_nalorakk_loa_of_war, caster->AI()))
            ai->DropEcho(bearer, GetAura()->GetCastId());
    }

    void Register() override
    {
        AfterEffectRemove += AuraEffectRemoveFn(spell_nalorakk_echoing_maul_mark::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1242976 - Echoing Maul (cast by an Echo of Nalorakk)
class spell_nalorakk_echo_echoing_maul : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ECHOING_MAUL_DAMAGE });
    }

    void HandleAfterCast()
    {
        // The 8 yd area lands around the Echo itself, credited to this cast.
        Unit* caster = GetCaster();
        SpellCastResult result = caster->CastSpell(caster->GetPosition(), SPELL_ECHOING_MAUL_DAMAGE,
            CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetTriggeringSpell(GetSpell()));
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {}: Echoing Maul lands at ({:.1f}, {:.1f}), area damage {} result {}", GameTime::GetGameTimeMS(), caster->GetInstanceId(), caster->GetGUID().ToString(), caster->GetPositionX(), caster->GetPositionY(), uint32(SPELL_ECHOING_MAUL_DAMAGE), uint32(result));
    }

    void Register() override
    {
        AfterCast += SpellCastFn(spell_nalorakk_echo_echoing_maul::HandleAfterCast);
    }
};

// 1242887 - Echoing Maul (the area damage): logs who it hits.
class spell_nalorakk_echoing_maul_damage : public SpellScript
{
    void LogTargets(std::list<WorldObject*>& targets)
    {
        std::string names;
        for (WorldObject const* target : targets)
            names += Trinity::StringFormat("{}{}", names.empty() ? "" : ", ", target->GetName());
        WorldLocation const* dest = GetExplTargetDest();
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echoing Maul {} by {} at ({:.1f}, {:.1f}) hits {}: {}", GameTime::GetGameTimeMS(), GetCaster()->GetInstanceId(), uint32(SPELL_ECHOING_MAUL_DAMAGE), GetCaster()->GetName(),
            dest ? dest->GetPositionX() : 0.0f, dest ? dest->GetPositionY() : 0.0f, uint32(targets.size()), names);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nalorakk_echoing_maul_damage::LogTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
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

        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Forceful Roar pushes {}", GameTime::GetGameTimeMS(), unit->GetInstanceId(), unit->GetName());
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
    RegisterSpellScript(spell_nalorakk_echoing_maul_mark);
    RegisterSpellScript(spell_nalorakk_echo_echoing_maul);
    RegisterSpellScript(spell_nalorakk_echoing_maul_damage);
    RegisterSpellScript(spell_nalorakk_fury_charge);
    RegisterSpellScript(spell_nalorakk_fury_impact);
    RegisterAreaTriggerAI(at_nalorakk_forceful_roar);
}
