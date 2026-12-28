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
#include "BotHazardMgr.h"
#include "CombatManager.h"
#include "Creature.h"
#include "CreatureAIImpl.h"
#include "InstanceScript.h"
#include "GameTime.h"
#include "Log.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuras.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "StringFormat.h"
#include "Containers.h"
#include "Map.h"
#include "TemporarySummon.h"
#include "den_of_nalorakk.h"
#include "nalorakk_mythic_cycle.h"
#include <cmath>
#include <limits>

namespace
{
enum NalorakkSpells : uint32
{
    SPELL_ECHOING_MAUL              = 1242860, // 4 s cast, dummy with no target: at cast start MARKS_PER_CAST players are marked
    SPELL_ECHOING_MAUL_MARK         = 1242869, // 4 s dummy aura; on expiry an Echo of Nalorakk drops at the bearer and 1242887 lands there
    SPELL_ECHOING_MAUL_DAMAGE       = 1242887, // 8 yd area damage around the dest
    SPELL_ECHO_ECHOING_MAUL         = 1242976, // the Echo's own 4 s cast (dummy on self) -> 1242887 around the Echo
    SPELL_FURY_OF_THE_WAR_GOD       = 1243002, // self aura while the Echoes charge
    SPELL_FURY_CHARGE               = 1243011, // charge to Zul'jarra, triggers 1243025 on arrival
    SPELL_FURY_IMPACT               = 1243025, // dummy on Zul'jarra
    SPELL_CONCUSSIVE_SHOCK          = 1243063,
    SPELL_CONCUSSIVE_SHOCK_STUN     = 1243018, // Zul'jarra on herself: stunned, with the shock's look, while Fury runs
    SPELL_ECHO_SPAWN_FX             = 1242896, // the Echo's translucent green look
    SPELL_ECHO_CHARGING_FX          = 1243664, // the Echo's translucent red look with the pool under it
    SPELL_ECHOING_FURY              = 1243408,
    SPELL_DEMORALIZING_SCREAM       = 1262253,
    SPELL_SPECTRAL_SLASH            = 1255577,
    SPELL_FORCEFUL_ROAR             = 1255385,

    // Mythic and Mythic Keystone only (NalorakkMythicCycle)
    SPELL_ONSLAUGHT_START           = 1243569, // instant: effect 0 (dummy) on Zul'jarra, who leaps behind the tank
    SPELL_OVERWHELMING_ONSLAUGHT    = 1297792, // 7 s cast on Zul'jarra; a 3 s aura ticking 1297793 every second
    SPELL_ONSLAUGHT_DAMAGE          = 1297793, // physical damage to every player within 100 yd, effect mechanic 33
    SPELL_ONSLAUGHT_KNOCKBACK       = 1297794, // the final hit: knock back every player within 100 yd
    SPELL_ONSLAUGHT_STUN            = 1297796, // the final hit: Zul'jarra stunned 5 s (nearby entry)
    SPELL_DEFENSIVE_STANCE          = 1261776, // Zul'jarra's barrier while Onslaught runs (10.1 s)
    SPELL_DEFENSIVE_STANCE_BEHIND   = 1261781, // on a player behind the barrier: -80% damage taken from mechanic 33
    SPELL_FORCEFUL_SLAM             = 1297797, // 5 s cast at Zul'jarra's position, 6 yd: with no player hit she screams
    SPELL_FORCEFUL_SLAM_RING        = 1297861  // areatrigger 43160 for the 5 s of the cast: the ring round the impact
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
// The Normal timeline as retail video shows it (docs/reference/nalorakk-echo-mechanics.md, video B 27:37-29:32): the
// energy bar is full at Fury of the War God, empty when its channel ends and refills over ENERGY_REFILL (48 s, Fury to
// Fury about 57 s with a 9 s channel). Echoing Maul at 12 energy (about 6 s after the channel), Forceful Roar at 48
// (between the Mauls), the second Maul at 83 (34 s after the first), Fury at 100 (8 s after the second Maul).
constexpr Milliseconds ENERGY_TICK  = 480ms; // 1 energy per tick: 100 energy = 48 s
constexpr int32 ENERGY_MAUL_1       = 12;
constexpr int32 ENERGY_ROAR         = 48;
constexpr int32 ENERGY_MAUL_2       = 83;
// How Fury of the War God sends the settled Echoes: the first one FirstActivation after the headbutt lands, one every Gap,
// each charging at ChargeSpeedRate times a player's base run; the channel ends Tail after the last one has resolved.
struct FuryPace
{
    Milliseconds AuraDelay;         // 1243002 comes this long after the headbutt (1243011) starts
    Milliseconds FirstActivation;
    Milliseconds Gap;
    Milliseconds Tail;
    float ChargeSpeedRate;
};
// Normal (video B 28:23.0-28:25.5).
constexpr FuryPace FURY_PACE_NORMAL = { 0ms, 0ms, 500ms, 0ms, 1.0f };
// Mythic and Mythic Keystone, from logged runs: about 10 s with 6 Echoes and 16 s with 12.
constexpr FuryPace FURY_PACE_MYTHIC = { 1s, 3s, 1s, 700ms, 2.0f };
// The channel lasts until the last activated Echo has resolved, at most this much per Echo and the first one's wait.
constexpr Milliseconds FURY_CAP_PER_ECHO = 2s;
// A Mythic cycle step that cannot start this long after its time is skipped.
constexpr Milliseconds MYTHIC_STEP_GIVE_UP = 5s;

enum NalorakkTexts : uint8
{
    SAY_TRIAL_PASSED                = 0, // 296841 (yell)
    SAY_DEFEATED                    = 1  // 296883
};

enum NalorakkEvents : uint32
{
    EVENT_ENERGY = 1,
    EVENT_ECHOING_MAUL,
    EVENT_FORCEFUL_ROAR,
    EVENT_END_FURY,
    EVENT_FURY_CHECK,
    EVENT_FURY_ROUSE,
    EVENT_FURY_ACTIVATE,
    EVENT_FURY_AURA
};

enum ZuljarraBarrier : uint8
{
    ACTION_ZULJARRA_BARRIER = 1,    // she raises Defensive Stance where she stands
    POINT_BARRIER           = 1     // the leap behind the tank
};

enum EchoStates : uint8
{
    ECHO_IDLE = 0,
    ECHO_CHARGING,
    ECHO_STOPPED
};

constexpr float ECHO_INTERCEPT_RANGE = 3.5f;
constexpr float ECHO_REACH_RANGE     = 4.0f;
// Spectral Slash strikes a player who comes within this many yards of a settled Echo's centre, or who still stands there
// ECHO_SLASH_FIRST after it settled, and knocks the player away from it.
constexpr float ECHO_SLASH_CENTRE_YD = 3.0f;
constexpr Milliseconds ECHO_SLASH_FIRST = 2100ms; // after the Echo stops
constexpr Milliseconds ECHO_SLASH_POLL  = 100ms;  // how often a stopped Echo looks for a player touching it
constexpr float ECHO_SLASH_KNOCK_XY  = 10.0f;     // the logged flight: 10 yd/s for about a second
constexpr float ECHO_SLASH_KNOCK_Z   = 9.6f;
constexpr float ROAR_PUSH_FORCE      = -5.0f;
// Zul'jarra lands this far behind the tank, on the line from Nalorakk through the tank (Method: "Zul'jarra will jump
// behind you and put up a shield that the entire group needs to stand behind").
constexpr float BARRIER_BEHIND_TANK  = 4.0f;
constexpr float BARRIER_MAX_TANK_RANGE = 30.0f;
// Nalorakk's combat reach: players strike him in melee from as far as 10.9 yd, which is this, their own 1.5 yd and 4/3 yd. The
// display's 2 yd at his scale of 3 gives 6. The Echoes share the display, so the reach is his alone.
constexpr float NALORAKK_COMBAT_REACH = 8.07f;
constexpr float BARRIER_DAMAGE_SHARE = 0.2f;    // what 1261781 leaves of an Onslaught hit
constexpr Milliseconds BARRIER_COVER_POLL = 250ms; // how often 1261781 follows the players in and out of the barrier
}

// 246409 - Zul'jarra
// Concussive Shock must not kill her: the Echoes only make her scream.
// At the hub pyre she speaks as a player reaches it (85403 -> 85404); in Nalorakk's arena a player's arrival starts the
// trial (85315, instance_den_of_nalorakk.cpp).
struct npc_nalorakk_zuljarra : public ScriptedAI
{
    npc_nalorakk_zuljarra(Creature* creature) : ScriptedAI(creature) { }

    static constexpr float HubPyreRange = 15.0f;
    // From the first member within 50 yd to Nanea's first attack the logged runs take 12 s or more, her intro lines 10.2 s;
    // from 30 yd some take less than the lines do.
    static constexpr float ArenaArrivalRange = 50.0f;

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

    void DoAction(int32 action) override
    {
        if (action == ACTION_ZULJARRA_BARRIER)
            TurnToRaise();
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type == EFFECT_MOTION_TYPE && id == POINT_BARRIER)
            TurnToRaise();
    }

    void UpdateAI(uint32 diff) override
    {
        InstanceScript* const instance = me->GetInstanceScript();
        Creature* const nalorakk = instance && (_turnLeft > 0ms || me->HasAura(SPELL_DEFENSIVE_STANCE)) ? instance->GetCreature(DATA_NALORAKK) : nullptr;
        if (!nalorakk || !nalorakk->IsInCombat())
        {
            if (_guarding)
                me->SetTarget(ObjectGuid::Empty);
            _guarding = false;
            _turnLeft = 0ms;
            return;
        }
        FaceNalorakk(nalorakk);
        if (_turnLeft <= 0ms)
            return;
        _turnLeft -= Milliseconds(diff);
        if (_turnLeft > 0ms)
            return;
        _turnLeft = 0ms;
        DoCastSelf(SPELL_DEFENSIVE_STANCE, TRIGGERED_FULL_MASK);
        // The channel's spell focus holds her target on herself.
        me->DoNotReacquireSpellFocusTarget();
        me->SetTarget(nalorakk->GetGUID());
    }

private:
    // The shield's model keeps the direction she has in the client when the channel begins, and the client turns her over
    // some tenths of a second: she faces Nalorakk first and raises Defensive Stance BarrierTurn later.
    void TurnToRaise()
    {
        _guarding = false;
        _turnLeft = BarrierTurn;
    }

    // Turning interrupts Defensive Stance (ChannelInterruptFlags 0x1018): her orientation is set before the facing spline
    // launches, so the spline ends at the angle she already has and does not count as a turn.
    void FaceNalorakk(Creature const* nalorakk)
    {
        if (!_guarding)
            me->SetTarget(nalorakk->GetGUID());
        me->SetInFront(nalorakk);
        float const facing = me->GetOrientation();
        if (_guarding && std::fabs(std::remainder(facing - _sentFacing, 2.0f * float(M_PI))) < BarrierFacingStep)
            return;
        _guarding = true;
        _sentFacing = facing;
        Movement::MoveSplineInit init(me);
        init.MoveTo(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), false);
        init.SetFacing(facing);
        init.Launch();
    }

    static constexpr Milliseconds BarrierTurn = 700ms;
    static constexpr float BarrierFacingStep = 0.1f; // radians Nalorakk's direction changes before the clients are told

    Milliseconds _turnLeft = 0ms;   // until she raises Defensive Stance
    bool _guarding = false;         // she has Nalorakk as her target
    float _sentFacing = 0.0f;       // the facing the clients were last sent
};

// 247301 - Echo of Nalorakk
struct npc_nalorakk_echo : public ScriptedAI
{
    npc_nalorakk_echo(Creature* creature) : ScriptedAI(creature) { }

    void JustAppeared() override
    {
        me->SetReactState(REACT_PASSIVE);
        // Players cannot attack an Echo: no logged run holds a hit on one.
        me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
        // Nor select one: it shows no name and no nameplate.
        me->SetUninteractible(true);
        SetChargingLook(false);
    }

    // Green while it stands, red from the moment Fury of the War God rouses it until it is back at its drop point.
    void SetChargingLook(bool charging)
    {
        uint32 const look = charging ? SPELL_ECHO_CHARGING_FX : SPELL_ECHO_SPAWN_FX;
        me->RemoveAurasDueToSpell(charging ? SPELL_ECHO_SPAWN_FX : SPELL_ECHO_CHARGING_FX);
        if (!me->HasAura(look))
            DoCastSelf(look, TRIGGERED_FULL_MASK);
    }

    // The next Echo to charge turns red before it sets off.
    void Rouse()
    {
        if (_state == ECHO_STOPPED && _furies < ECHO_FURIES)
            SetChargingLook(true);
    }

    // Fury of the War God ended before a roused Echo set off.
    void Calm()
    {
        if (_state == ECHO_STOPPED && _furies < ECHO_FURIES)
            SetChargingLook(false);
    }

    void StartCharge(Creature* zuljarra, float speedRate)
    {
        _zuljarra = zuljarra->GetGUID();
        _state = ECHO_CHARGING;
        ++_furies;
        SetChargingLook(true);
        me->SetSpeedRate(MOVE_RUN, speedRate);
        me->GetMotionMaster()->MovePoint(1, zuljarra->GetPosition(), false);
    }

    bool IsSettled() const { return _state == ECHO_STOPPED; }
    bool IsCharging() const { return _state == ECHO_CHARGING; }
    uint32 GetFuries() const { return _furies; }

    // A marked player's expiry drops the Echo where the player stood: it stays there, and that spot is its drop
    // point, where it goes back to after each charge.
    void Settle()
    {
        _drop = me->GetPosition();
        Stop();
    }

    // The charge ended (blocked by a player, Zul'jarra reached, or the channel ended): after its last charge the
    // Echo vanishes; else it goes back to its drop point at once and is settled there again (retail: red at
    // Zul'jarra, green at the drop point within 0.25 s, video B 28:27.5 -> 28:31).
    void Resolve(char const* why)
    {
        if (_state != ECHO_CHARGING)
            return;
        if (_furies >= ECHO_FURIES)
        {
            Stop();
            return;
        }
        float const fromX = me->GetPositionX();
        float const fromY = me->GetPositionY();
        me->StopMoving();
        me->GetMotionMaster()->Clear();
        me->NearTeleportTo(_drop);
        SetChargingLook(false);
        Stop();
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {} returns to its drop point ({:.1f}, {:.1f}) from ({:.1f}, {:.1f}) after {} ({:.1f} yd), furies {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), _drop.GetPositionX(), _drop.GetPositionY(), fromX, fromY, why, _drop.GetExactDist2d(fromX, fromY), _furies);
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
        _slashTimer = ECHO_SLASH_FIRST;
        _touching.clear();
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
                TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {}: Echoing Fury {} on {} (max health {})", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), uint32(SPELL_ECHOING_FURY), player->GetName(), player->GetMaxHealth());
                // The damage is Nalorakk's: a debuff that lessens what he deals lessens it.
                me->CastSpell(player, SPELL_ECHOING_FURY, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(NalorakkGuid()));
                Resolve("Echoing Fury");
                return;
            }

            if (Creature* zuljarra = ObjectAccessor::GetCreature(*me, _zuljarra))
            {
                if (me->GetExactDist2d(zuljarra) <= ECHO_REACH_RANGE)
                {
                    TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {} reached Zul'jarra: Demoralizing Scream {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), uint32(SPELL_DEMORALIZING_SCREAM));
                    // Zul'jarra is friendly and carries no keystone scaling: the scream deals its damage as Nalorakk's.
                    zuljarra->CastSpell(zuljarra, SPELL_DEMORALIZING_SCREAM, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(NalorakkGuid()));
                    Resolve("Demoralizing Scream");
                    return;
                }
                if (!me->isMoving())
                    me->GetMotionMaster()->MovePoint(1, zuljarra->GetPosition(), false);
            }
            return;
        }

        if (_state != ECHO_STOPPED)
            return;

        // A settled Echo slashes at the players touching it, its own Echoing Maul cast included; not while Fury of the War
        // God runs, and it arms again afterwards.
        if (TempSummon const* summon = me->ToTempSummon())
            if (Unit const* nalorakk = summon->GetSummonerUnit(); nalorakk && nalorakk->HasAura(SPELL_FURY_OF_THE_WAR_GOD))
            {
                _slashTimer = ECHO_SLASH_FIRST;
                _touching.clear();
                return;
            }
        if (_slashTimer > Milliseconds(diff))
        {
            _slashTimer -= Milliseconds(diff);
            return;
        }
        _slashTimer = ECHO_SLASH_POLL;
        GuidSet touching;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            float const yd = me->GetExactDist2d(player);
            if (!player->IsAlive() || player->IsGameMaster() || yd > ECHO_SLASH_CENTRE_YD)
                continue;
            touching.insert(player->GetGUID());
            if (_touching.contains(player->GetGUID()))
                continue;
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echo of Nalorakk {}: Spectral Slash {} on {} at {:.1f} yd", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), uint32(SPELL_SPECTRAL_SLASH), player->GetName(), yd);
            DoCast(player, SPELL_SPECTRAL_SLASH, TRIGGERED_FULL_MASK);
            player->KnockbackFrom(me->GetPosition(), ECHO_SLASH_KNOCK_XY, ECHO_SLASH_KNOCK_Z);
        }
        _touching = std::move(touching);
    }

private:
    ObjectGuid NalorakkGuid() const
    {
        TempSummon const* const summon = me->ToTempSummon();
        return summon ? summon->GetSummonerGUID() : ObjectGuid::Empty;
    }

    EchoStates _state = ECHO_IDLE;
    ObjectGuid _zuljarra;
    uint32 _scanTimer = 0;
    uint32 _furies = 0;
    Milliseconds _slashTimer = ECHO_SLASH_FIRST;
    GuidSet _touching;              // the players in slash reach at the last look: each entry is struck once
    Position _drop;
};

// 246404 - Nalorakk
struct boss_nalorakk_loa_of_war : public BossAI, public ScriptedCastTimeline
{
    boss_nalorakk_loa_of_war(Creature* creature) : BossAI(creature, DATA_NALORAKK) { }

    void Reset() override
    {
        _Reset();
        me->SetCombatReach(NALORAKK_COMBAT_REACH);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, MAX_ENERGY);
        me->SetPower(POWER_ENERGY, 0);
        ReleaseHold();

        // Defeated, he stays standing and friendly; until Loa Speaker Nanea's trial is passed he cannot be engaged.
        if (instance->GetBossState(DATA_NALORAKK) == DONE)
            SetDefeatedLook();
        else
            me->SetImmuneToPC(instance->GetData(DATA_NALORAKK_TRIAL) != TRIAL_PASSED);
    }

    void SetDefeatedLook()
    {
        _defeated = true;
        ReleaseHold();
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
        UpdateBarrier(true);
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
        LogPlayerCombat("at the defeat");
        me->m_Events.AddEventAtOffset([this]() { LogPlayerCombat("2 s after the defeat"); }, 2s);
        me->m_Events.AddEventAtOffset([this]() { LogPlayerCombat("5 s after the defeat"); }, 5s);
    }

    // Every player on the map, whether in combat and each combat reference's other unit (what .debug combat prints).
    void LogPlayerCombat(char const* when)
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            CombatManager const& combat = player->GetCombatManager();
            std::string refs;
            auto describe = [&](char const* kind, CombatReference const* combatRef)
            {
                Unit const* other = combatRef->GetOther(player);
                refs += Trinity::StringFormat("{}[{}] {} entry {} {} alive {} suppressed {}", refs.empty() ? "" : "; ", kind, other->GetName(),
                    other->GetEntry(), other->GetGUID().ToString(), other->IsAlive() ? 1 : 0, combatRef->IsSuppressedFor(player) ? 1 : 0);
            };
            for (auto const& [guid, pvpRef] : combat.GetPvPCombatRefs())
                describe("PvP", pvpRef);
            for (auto const& [guid, pveRef] : combat.GetPvECombatRefs())
                describe("PvE", pveRef);
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk combat {}: {} in combat {} (manager {}), {} PvP + {} PvE references: {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), when,
                player->GetName(), player->IsInCombat() ? 1 : 0, combat.HasCombat() ? 1 : 0, uint32(combat.GetPvPCombatRefs().size()), uint32(combat.GetPvECombatRefs().size()), refs.empty() ? "none" : refs);
        }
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
        _cycleStep = 0;
        _furyActive = false;
        // Mythic (23) and Mythic Keystone (8) run the retail 65 s cycle; Normal runs the energy timeline.
        _mythic = me->GetMap()->IsMythic() || me->GetMap()->IsMythicPlus();
        _sincePull = 0ms;
        _mythicNext = 0;
        if (_mythic)
        {
            me->SetPower(POWER_ENERGY, 0);
            _energyFrom = NalorakkMythicCycle::EnergyFirstFill;
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Mythic cycle (difficulty {}), energy {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(me->GetMap()->GetDifficultyID()), me->GetPower(POWER_ENERGY));
            return;
        }
        me->SetPower(POWER_ENERGY, 0);
        events.ScheduleEvent(EVENT_ENERGY, ENERGY_TICK);
    }

    // The Mythic cycle: the energy bar fills beside it, and the next step starts at its time once no cast holds Nalorakk
    // (a late step starts late; the steps after it keep the cycle's times). A step that cannot start within
    // MYTHIC_STEP_GIVE_UP of its time is skipped.
    void MythicTick()
    {
        using namespace NalorakkMythicCycle;
        if (!_furyActive)
            me->SetPower(POWER_ENERGY, EnergyAt(_sincePull - _energyFrom, MAX_ENERGY));
        // The third Echoing Maul on waits for the end of a Fury with 12 Echoes; the steps after it keep the cycle's times.
        if (_furyActive || me->HasUnitState(UNIT_STATE_CASTING))
            return;
        Milliseconds const due = DueAt(_mythicNext);
        if (_sincePull < due)
            return;

        Cast const what = CastAt(_mythicNext);
        bool started = false;
        switch (what)
        {
            case Cast::EchoingMaul:
                started = CastEchoingMaul();
                break;
            case Cast::OverwhelmingOnslaught:
                started = StartOnslaught();
                break;
            case Cast::ForcefulSlam:
                started = CastForcefulSlam();
                break;
            case Cast::FuryOfTheWarGod:
                if (!_furyActive)
                {
                    me->SetPower(POWER_ENERGY, MAX_ENERGY);
                    StartFury();
                }
                started = _furyActive;
                break;
        }
        Milliseconds const late = _sincePull - due;
        if (started || late >= MYTHIC_STEP_GIVE_UP)
        {
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Mythic cycle step {} ({}) {} at +{} ms (due +{} ms, late {} ms)", GameTime::GetGameTimeMS(), me->GetInstanceId(), _mythicNext, uint32(what), started ? "starts" : "skipped", _sincePull.count(), due.count(), late.count());
            ++_mythicNext;
        }
    }

    // Overwhelming Onslaught: 1243569 sends Zul'jarra behind the tank (PlaceBarrier), then the 7 s cast on her.
    bool StartOnslaught()
    {
        Creature* zuljarra = GetZuljarra();
        if (!zuljarra || !me->GetVictim())
            return false;
        _barrierRaised = false;
        _barrierSentMs = 0;
        me->CastSpell(me, SPELL_ONSLAUGHT_START, TRIGGERED_FULL_MASK);
        SpellCastResult result = me->CastSpell(zuljarra, SPELL_OVERWHELMING_ONSLAUGHT, CastSpellExtraArgs());
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Overwhelming Onslaught {} on Zul'jarra result {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_OVERWHELMING_ONSLAUGHT), uint32(result));
        return result == SPELL_CAST_OK;
    }

    // 1243569 effect 0 reached Zul'jarra: she leaps BARRIER_BEHIND_TANK behind the tank and raises Defensive Stance.
    void PlaceBarrier(Creature* zuljarra)
    {
        Unit* tank = me->GetVictim();
        if (!tank)
            return;
        _barrierZuljarra = zuljarra->GetGUID();
        _barrierRaised = false;
        _barrierSentMs = std::max<uint32>(GameTime::GetGameTimeMS(), 1);
        // A victim out of the arena (a wiped party running back) gets no leap: she raises the barrier where she stands.
        if (me->GetExactDist2d(tank) > BARRIER_MAX_TANK_RANGE)
        {
            zuljarra->AI()->DoAction(ACTION_ZULJARRA_BARRIER);
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: {} is {:.1f} yd away: Zul'jarra stays at ({:.1f}, {:.1f}) for Defensive Stance {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), tank->GetName(), me->GetExactDist2d(tank), zuljarra->GetPositionX(), zuljarra->GetPositionY(), uint32(SPELL_DEFENSIVE_STANCE));
            return;
        }
        float const angle = me->GetAbsoluteAngle(tank);
        float const dist = me->GetExactDist2d(tank) + BARRIER_BEHIND_TANK;
        Position dest(me->GetPositionX() + std::cos(angle) * dist, me->GetPositionY() + std::sin(angle) * dist, tank->GetPositionZ(), Position::NormalizeOrientation(angle + float(M_PI)));
        float z = dest.GetPositionZ();
        zuljarra->UpdateAllowedPositionZ(dest.GetPositionX(), dest.GetPositionY(), z);
        // A gap in the floor behind the tank gives another surface's height: Forceful Slam at her place would then miss a
        // tank who stands on it, and Nalorakk's next casts would not reach her.
        // The floor is read at Nalorakk's feet: the tank may be in the air, thrown by an Echo's touch.
        dest.m_positionZ = NalorakkMythicCycle::BarrierLandingZ(me->GetPositionZ(), z);
        zuljarra->RemoveAurasDueToSpell(SPELL_CONCUSSIVE_SHOCK_STUN);
        zuljarra->GetMotionMaster()->Clear();
        // Defensive Stance is a channel her movement interrupts (ChannelInterruptFlags 0x1018): she raises it once she has landed.
        zuljarra->GetMotionMaster()->MoveJump(POINT_BARRIER, dest, 20.0f, {}, {}, dest.GetOrientation());
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Zul'jarra leaps behind {} to ({:.1f}, {:.1f}, {:.1f}; ground {:.1f}) from ({:.1f}, {:.1f}), Defensive Stance {} on landing", GameTime::GetGameTimeMS(), me->GetInstanceId(), tank->GetName(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), z, zuljarra->GetPositionX(), zuljarra->GetPositionY(), uint32(SPELL_DEFENSIVE_STANCE));
    }

    static bool IsBehindBarrier(Unit const* nalorakk, Unit const* zuljarra, Unit const* player)
    {
        return NalorakkMythicCycle::IsCovered(nalorakk->GetPositionX(), nalorakk->GetPositionY(), zuljarra->GetPositionX(), zuljarra->GetPositionY(),
            player->GetPositionX(), player->GetPositionY());
    }

    // Before each Onslaught hit: the players behind Zul'jarra's barrier carry 1261781, the others lose it; \a last
    // takes it from everyone after the final hit.
    void UpdateBarrier(bool last)
    {
        Creature* zuljarra = ObjectAccessor::GetCreature(*me, _barrierZuljarra);
        // Defensive Stance outlasts the last hit by a tenth of a second: a world update that takes seconds ends it ahead of the hits it
        // was raised for, so once a hit found it up it holds to the last one.
        _barrierRaised = _barrierRaised || (zuljarra && zuljarra->HasAura(SPELL_DEFENSIVE_STANCE));
        bool const raised = zuljarra && _barrierRaised && !last;
        if (last)
            _barrierRaised = false;
        std::string const behind = CoverPlayers(raised ? zuljarra : nullptr);
        if (!last)
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Defensive Stance {}: behind the barrier: {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), raised ? "up" : "down", behind.empty() ? "none" : behind);
    }

    // 1261781 to the players behind \a zuljarra's barrier, off the others; off everyone without her.
    std::string CoverPlayers(Creature* zuljarra)
    {
        _covering = zuljarra != nullptr;
        std::string behind;
        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (zuljarra && player->IsAlive() && IsBehindBarrier(me, zuljarra, player))
            {
                // The barrier covers whoever stands behind it: a cast on a player she cannot see (Prowl, Stealth) would fail.
                if (!player->HasAura(SPELL_DEFENSIVE_STANCE_BEHIND))
                    zuljarra->AddAura(SPELL_DEFENSIVE_STANCE_BEHIND, player);
                behind += Trinity::StringFormat("{}{}{}", behind.empty() ? "" : ", ", player->GetName(), player->HasAura(SPELL_DEFENSIVE_STANCE_BEHIND) ? "" : " (not covered)");
            }
            else
                player->RemoveAurasDueToSpell(SPELL_DEFENSIVE_STANCE_BEHIND);
        }
        return behind;
    }

    // Between the hits 1261781 follows the players who walk behind the raised barrier or out of it.
    void FollowBarrier(uint32 diff)
    {
        _coverTimer += Milliseconds(diff);
        if (_coverTimer < BARRIER_COVER_POLL)
            return;
        _coverTimer = 0ms;
        Creature* const zuljarra = ObjectAccessor::GetCreature(*me, _barrierZuljarra);
        if (zuljarra && zuljarra->HasAura(SPELL_DEFENSIVE_STANCE))
            CoverPlayers(zuljarra);
        else if (_covering && !_barrierRaised)
            CoverPlayers(nullptr);
    }

    // The aura's tick: Nalorakk's hit (1297793) on every player; the final tick knocks them back and stuns Zul'jarra.
    void OnslaughtTick(Unit* zuljarra, AuraEffect const* aurEff)
    {
        bool const lastHit = aurEff->GetTickNumber() >= aurEff->GetTotalTicks();
        UpdateBarrier(false);
        me->CastSpell(me, SPELL_ONSLAUGHT_DAMAGE, CastSpellExtraArgs(aurEff));
        if (!lastHit)
            return;
        UpdateBarrier(true);
        me->CastSpell(me, SPELL_ONSLAUGHT_KNOCKBACK, CastSpellExtraArgs(aurEff));
        me->CastSpell(zuljarra, SPELL_ONSLAUGHT_STUN, CastSpellExtraArgs(aurEff));
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Overwhelming Onslaught final hit: knockback {}, Zul'jarra stunned {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_ONSLAUGHT_KNOCKBACK), zuljarra->HasAura(SPELL_ONSLAUGHT_STUN) ? 1 : 0);
    }

    // Forceful Slam lands where Zul'jarra stands.
    bool CastForcefulSlam()
    {
        Creature* zuljarra = GetZuljarra();
        if (!zuljarra)
            return false;
        SpellCastResult result = me->CastSpell(zuljarra->GetPosition(), SPELL_FORCEFUL_SLAM, CastSpellExtraArgs());
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Forceful Slam {} at Zul'jarra ({:.1f}, {:.1f}) result {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_FORCEFUL_SLAM), zuljarra->GetPositionX(), zuljarra->GetPositionY(), uint32(result));
        if (result == SPELL_CAST_OK)
            me->CastSpell(zuljarra->GetPosition(), SPELL_FORCEFUL_SLAM_RING, TRIGGERED_FULL_MASK);
        // The impact is announced for the tank, who soaks it (the bots' tank soak).
        if (result == SPELL_CAST_OK)
            if (Spell const* const slam = me->GetCurrentSpell(CURRENT_GENERIC_SPELL); slam && slam->GetSpellInfo()->Id == SPELL_FORCEFUL_SLAM)
                BotHazard::NotePendingImpact(me, zuljarra->GetPositionX(), zuljarra->GetPositionY(), BotHazard::GetAreaSpellRadius(SPELL_FORCEFUL_SLAM, me),
                    SPELL_FORCEFUL_SLAM, uint32(std::max(slam->GetCastTime(), 0)), me->GetVictim() ? me->GetVictim()->GetGUID() : ObjectGuid::Empty);
        return result == SPELL_CAST_OK;
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        if (_defeated)
            return;

        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: evades ({} Echoes despawn)", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(summons.size()));
        LogPlayerCombat("at the evade");
        EndFury("evade");
        UpdateBarrier(true);
        // Overwhelming Onslaught moved her: back to her spawn point for the next pull.
        if (Creature* zuljarra = GetZuljarra(); zuljarra && !zuljarra->IsInDist2d(&zuljarra->GetHomePosition(), 1.0f))
        {
            zuljarra->RemoveAurasDueToSpell(SPELL_ONSLAUGHT_STUN);
            zuljarra->RemoveAurasDueToSpell(SPELL_DEFENSIVE_STANCE);
            zuljarra->GetMotionMaster()->Clear();
            zuljarra->NearTeleportTo(zuljarra->GetHomePosition());
        }
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        // The Echoes are manual-despawn summons: Nalorakk's despawn below leaves them, and the respawned Nalorakk's
        // Reset clears only its own (empty) summon list, so a wipe left them standing for the next pull (round 1:
        // instances 1 and 4 pulled the leftover Echoes as trash and wedged in false combat).
        summons.DespawnAll();
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        EndFury();
        UpdateBarrier(true);
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    // One energy tick: the bar refills (not while Fury of the War God channels) and each step of the cycle runs at its
    // energy mark once no cast holds Nalorakk (a step whose mark passed during a cast runs at the next free tick).
    void EnergyTick()
    {
        if (_furyActive)
            return;
        me->SetPower(POWER_ENERGY, std::min(me->GetPower(POWER_ENERGY) + 1, MAX_ENERGY));
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        int32 const energy = me->GetPower(POWER_ENERGY);
        if (_cycleStep == 0 && energy >= ENERGY_MAUL_1)
        {
            if (CastEchoingMaul())
                _cycleStep = 1;
        }
        else if (_cycleStep == 1 && energy >= ENERGY_ROAR)
        {
            SpellCastResult result = DoCastSelf(SPELL_FORCEFUL_ROAR);
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Forceful Roar {} result {} energy {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_FORCEFUL_ROAR), uint32(result), energy);
            _cycleStep = 2;
        }
        else if (_cycleStep == 2 && energy >= ENERGY_MAUL_2)
        {
            if (CastEchoingMaul())
                _cycleStep = 3;
        }
        else if (energy >= MAX_ENERGY)
            StartFury();
    }

    // The energy-gated casts still to come this cycle, for the bot healer's predictor. A cast of the
    // step at its mark runs at the first EVENT_ENERGY tick that brings the energy to the mark (EnergyTick adds 1
    // before it tests), one step per tick; nothing while Fury channels (no tick refills the bar) and Fury itself
    // is not listed (a self aura, no damage).
    void GetUpcomingCasts(std::vector<UpcomingCast>& out) const override
    {
        if (_defeated)
            return;
        if (_mythic)
        {
            GetMythicUpcomingCasts(out);
            return;
        }
        if (_furyActive)
            return;
        Milliseconds tickIn = 0ms;
        bool found = false;
        for (EventMap::PendingEvent const& pending : events.GetPendingEvents())
            if (pending.Id == EVENT_ENERGY)
            {
                tickIn = pending.Due;
                found = true;
                break;
            }
        if (!found)
            return;
        // Echoing Maul is a dummy: 1242887 deals its damage where the marks expire, on MARKS_PER_CAST random players
        // (MarkPlayers), as the 4 s cast ends.
        struct Step { uint32 Cycle; int32 Mark; uint32 Spell; Target Kind; uint32 Hit; };
        static constexpr std::array<Step, 3> steps = {{
            { 0, ENERGY_MAUL_1, SPELL_ECHOING_MAUL, Target::Random, SPELL_ECHOING_MAUL_DAMAGE },
            { 1, ENERGY_ROAR, SPELL_FORCEFUL_ROAR, Target::Self, 0 },
            { 2, ENERGY_MAUL_2, SPELL_ECHOING_MAUL, Target::Random, SPELL_ECHOING_MAUL_DAMAGE }
        }};
        AddMarkHits(out);
        int32 const energy = me->GetPower(POWER_ENERGY);
        Milliseconds previous = -ENERGY_TICK;
        for (Step const& step : steps)
        {
            if (step.Cycle < uint32(_cycleStep))
                continue;
            Milliseconds due = tickIn + ENERGY_TICK * std::max<int32>(0, step.Mark - energy - 1);
            due = std::max(due, previous + ENERGY_TICK);
            previous = due;
            UpcomingCast cast;
            cast.SpellId = step.Spell;
            cast.Due = due;
            cast.Kind = step.Kind;
            cast.HitSpellId = step.Hit;
            out.push_back(cast);
        }
    }

    // The marks out now: each bearer takes 1242887 where it stands as its own mark expires.
    void AddMarkHits(std::vector<UpcomingCast>& out) const
    {
        for (MapReference const& ref : me->GetMap()->GetPlayers())
            if (Player const* const player = ref.GetSource())
                if (Aura const* const mark = player->GetAura(SPELL_ECHOING_MAUL_MARK, me->GetGUID()))
                {
                    UpcomingCast hit;
                    hit.SpellId = SPELL_ECHOING_MAUL_DAMAGE;
                    hit.Due = Milliseconds(std::max<int32>(0, mark->GetDuration()));
                    hit.Unit = player->GetGUID();
                    out.push_back(hit);
                }
    }

    // What the running Onslaught's hits leave to the players behind Zul'jarra: their full damage once no barrier can stand.
    float OnslaughtShare(Creature const* zuljarra) const
    {
        bool const raised = _barrierRaised || (zuljarra && zuljarra->HasAura(SPELL_DEFENSIVE_STANCE));
        return NalorakkMythicCycle::BarrierComes(raised, _barrierSentMs != 0, Milliseconds(GameTime::GetGameTimeMS() - _barrierSentMs))
            ? BARRIER_DAMAGE_SHARE : 1.0f;
    }

    // Overwhelming Onslaught in progress, the cast or its aura: its bar names Zul'jarra only, and its hits reach every player.
    void AddOnslaughtHits(std::vector<UpcomingCast>& out) const
    {
        using namespace NalorakkMythicCycle;
        UpcomingCast hit;
        hit.SpellId = SPELL_ONSLAUGHT_DAMAGE;
        hit.Kind = Target::Aoe;
        hit.HitInterval = OnslaughtHitInterval;
        Creature const* const zuljarra = ObjectAccessor::GetCreature(*me, _barrierZuljarra);
        hit.DamageShare = OnslaughtShare(zuljarra);
        Spell const* const current = me->FindCurrentSpellBySpellId(SPELL_OVERWHELMING_ONSLAUGHT);
        if (current && current->getState() == SPELL_STATE_PREPARING)
        {
            hit.Due = Milliseconds(std::max<int32>(0, current->GetTimer()));
            hit.FirstHit = OnslaughtHitInterval;
            hit.Hits = OnslaughtHits;
            out.push_back(hit);
            return;
        }
        Aura const* const aura = zuljarra ? zuljarra->GetAura(SPELL_OVERWHELMING_ONSLAUGHT) : nullptr;
        if (!aura)
            return;
        HitsLeft const left = OnslaughtHitsLeft(Milliseconds(aura->GetDuration()));
        if (!left.Count)
            return;
        hit.Hits = left.Count;
        hit.FirstHit = left.Next;
        out.push_back(hit);
    }

    // The Mythic cycle's next casts within one cycle: Echoing Maul's hit lands on random players, Overwhelming
    // Onslaught's (1297793, 7 s after its cast starts) on every player, Forceful Slam on the tank who soaks it.
    void GetMythicUpcomingCasts(std::vector<UpcomingCast>& out) const
    {
        using namespace NalorakkMythicCycle;
        AddMarkHits(out);
        AddOnslaughtHits(out);
        for (uint32 index = _mythicNext; index < _mythicNext + StepsPerCycle; ++index)
        {
            UpcomingCast cast;
            cast.Due = std::max(0ms, DueAt(index) - _sincePull);
            cast.Every = Period;
            switch (CastAt(index))
            {
                case Cast::EchoingMaul:
                    cast.SpellId = SPELL_ECHOING_MAUL;
                    cast.Kind = Target::Random;
                    cast.HitSpellId = SPELL_ECHOING_MAUL_DAMAGE;
                    cast.Targets = MARKS_PER_CAST;
                    break;
                case Cast::OverwhelmingOnslaught:
                    cast.SpellId = SPELL_OVERWHELMING_ONSLAUGHT;
                    cast.Kind = Target::Aoe;
                    cast.HitSpellId = SPELL_ONSLAUGHT_DAMAGE;
                    cast.Hits = OnslaughtHits;
                    cast.FirstHit = OnslaughtHitInterval;
                    cast.HitInterval = OnslaughtHitInterval;
                    cast.DamageShare = BARRIER_DAMAGE_SHARE;
                    cast.CoverComesWithCast = true;
                    break;
                case Cast::ForcefulSlam:
                    cast.SpellId = SPELL_FORCEFUL_SLAM;
                    cast.Kind = Target::Victim;
                    break;
                case Cast::FuryOfTheWarGod:
                    continue; // a self aura, no damage
            }
            out.push_back(cast);
        }
    }

    Creature* GetZuljarra() const
    {
        return me->FindNearestCreature(NPC_ZULJARRA, 150.0f, true);
    }

    // Mythic and Mythic Keystone: while Overwhelming Onslaught's hits land and while Fury of the War God runs,
    // Nalorakk stands still and does not swing; his swing timer starts again at the end.
    bool MustHold() const
    {
        if (!_mythic || _defeated)
            return false;
        if (_furyActive)
            return true;
        Creature const* const zuljarra = ObjectAccessor::GetCreature(*me, _barrierZuljarra);
        return zuljarra && zuljarra->HasAura(SPELL_OVERWHELMING_ONSLAUGHT);
    }

    void UpdateHold()
    {
        bool const hold = MustHold();
        if (hold == _holding)
            return;
        if (!hold)
        {
            ReleaseHold();
            me->resetAttackTimer();
            return;
        }
        _holding = true;
        me->SetCanMelee(false);
        me->SetControlled(true, UNIT_STATE_ROOT);
    }

    void ReleaseHold()
    {
        if (!_holding)
            return;
        _holding = false;
        me->SetCanMelee(true);
        me->SetControlled(false, UNIT_STATE_ROOT);
    }

    FuryPace const& Pace() const
    {
        return _mythic ? FURY_PACE_MYTHIC : FURY_PACE_NORMAL;
    }

    void StartFury()
    {
        Creature* zuljarra = GetZuljarra();
        if (!zuljarra)
        {
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Fury of the War God ready but Zul'jarra ({}) is not within 150 yd", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(NPC_ZULJARRA));
            return;
        }

        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Fury of the War God {} at 100 energy, Zul'jarra {} at ({:.1f}, {:.1f}), {} ms after the last Fury ended", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_FURY_OF_THE_WAR_GOD), zuljarra->GetGUID().ToString(), zuljarra->GetPositionX(), zuljarra->GetPositionY(), _lastFuryEndMs ? GameTime::GetGameTimeMS() - _lastFuryEndMs : 0);
        // The bar stays full while the channel runs; it empties when the channel ends (EndFury).
        _furyActive = true;
        _furyStartMs = GameTime::GetGameTimeMS();
        _furyQueue.clear();
        _furyActivated = 0;
        if (Pace().AuraDelay > 0ms)
            events.ScheduleEvent(EVENT_FURY_AURA, Pace().AuraDelay);
        else
            DoCastSelf(SPELL_FURY_OF_THE_WAR_GOD, TRIGGERED_FULL_MASK);
        // The charge's destination is Zul'jarra (spell_condition); the charge movement is suppressed
        // (spell_nalorakk_fury_charge) and its arrival trigger 1243025 calls FuryImpact.
        me->CastSpell(zuljarra, SPELL_FURY_CHARGE, TRIGGERED_FULL_MASK);
        // FuryImpact sets the channel's cap from the Echo count; this one holds if the arrival never comes.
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
        zuljarra->CastSpell(zuljarra, SPELL_CONCUSSIVE_SHOCK_STUN, TRIGGERED_FULL_MASK);

        // The Echoes the marks dropped charge her, one at a time (oldest first, FuryPace); Fury
        // summons none of its own.
        _furyQueue.clear();
        _furyActivated = 0;
        _furyZuljarra = zuljarra->GetGUID();
        for (ObjectGuid const& guid : summons)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid))
                if (echo->GetEntry() == NPC_ECHO_OF_NALORAKK && echo->IsAlive())
                    if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                        if (echoAI->IsSettled() && echoAI->GetFuries() < ECHO_FURIES)
                            _furyQueue.push_back(guid);
        _furyCount = uint32(_furyQueue.size());
        Milliseconds const first = std::max(0ms, Pace().AuraDelay + Pace().FirstActivation - Milliseconds(GameTime::GetGameTimeMS() - _furyStartMs));
        Milliseconds const cap = first + FURY_CAP_PER_ECHO * std::max<uint32>(_furyCount, 1);
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Fury of the War God sends {} Echoes of Nalorakk at Zul'jarra, one every {} ms, channel cap {} ms", GameTime::GetGameTimeMS(), me->GetInstanceId(), _furyCount, uint32(Pace().Gap.count()), uint32(cap.count()));
        events.RescheduleEvent(EVENT_END_FURY, cap);
        if (first >= Pace().Gap)
            events.ScheduleEvent(EVENT_FURY_ROUSE, first - Pace().Gap);
        events.ScheduleEvent(EVENT_FURY_ACTIVATE, first);
        events.ScheduleEvent(EVENT_FURY_CHECK, first + 500ms);
    }

    // The next queued Echo turns to charging.
    void ActivateNextEcho()
    {
        Creature* zuljarra = ObjectAccessor::GetCreature(*me, _furyZuljarra);
        while (!_furyQueue.empty() && zuljarra)
        {
            ObjectGuid const guid = _furyQueue.front();
            _furyQueue.erase(_furyQueue.begin());
            Creature* echo = ObjectAccessor::GetCreature(*me, guid);
            npc_nalorakk_echo* echoAI = echo && echo->IsAlive() ? CAST_AI(npc_nalorakk_echo, echo->AI()) : nullptr;
            if (!echoAI || !echoAI->IsSettled())
                continue;
            echoAI->StartCharge(zuljarra, Pace().ChargeSpeedRate);
            ++_furyActivated;
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Echo of Nalorakk {} activated {} of {} at +{} ms, charges Zul'jarra from ({:.1f}, {:.1f}) {:.1f} yd fury {} (level {}, health {})", GameTime::GetGameTimeMS(), me->GetInstanceId(), echo->GetGUID().ToString(), _furyActivated, _furyCount, GameTime::GetGameTimeMS() - _furyStartMs, echo->GetPositionX(), echo->GetPositionY(), echo->GetExactDist2d(zuljarra), echoAI->GetFuries(), uint32(echo->GetLevel()), echo->GetMaxHealth());
            break;
        }
        if (!_furyQueue.empty())
        {
            RouseNextEcho();
            events.ScheduleEvent(EVENT_FURY_ACTIVATE, Pace().Gap);
        }
    }

    void RouseNextEcho()
    {
        if (_furyQueue.empty())
            return;
        if (Creature* echo = ObjectAccessor::GetCreature(*me, _furyQueue.front()))
            if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                echoAI->Rouse();
    }

    bool AnyEchoCharging() const
    {
        for (ObjectGuid const& guid : summons)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid))
                if (echo->GetEntry() == NPC_ECHO_OF_NALORAKK && echo->IsAlive())
                    if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                        if (echoAI->IsCharging())
                            return true;
        return false;
    }

    void EndFury(char const* why = "encounter end")
    {
        events.CancelEvent(EVENT_END_FURY);
        events.CancelEvent(EVENT_FURY_CHECK);
        events.CancelEvent(EVENT_FURY_ROUSE);
        events.CancelEvent(EVENT_FURY_ACTIVATE);
        events.CancelEvent(EVENT_FURY_AURA);
        if (_furyActive)
        {
            // An Echo still running when the channel ends resolves as a charge does (back to its drop point).
            uint32 stillCharging = 0;
            for (ObjectGuid const& guid : summons)
                if (Creature* echo = ObjectAccessor::GetCreature(*me, guid))
                    if (echo->GetEntry() == NPC_ECHO_OF_NALORAKK && echo->IsAlive())
                        if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                        {
                            if (echoAI->IsCharging())
                            {
                                ++stillCharging;
                                echoAI->Resolve("the channel's end");
                            }
                            else
                                echoAI->Calm();
                        }
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Fury of the War God channel ends ({}) after {} ms: {} of {} Echoes activated, {} not activated, {} still charging",
                GameTime::GetGameTimeMS(), me->GetInstanceId(), why, GameTime::GetGameTimeMS() - _furyStartMs, _furyActivated, _furyCount, uint32(_furyQueue.size()), stillCharging);
            _furyActive = false;
            _furyQueue.clear();
            _lastFuryEndMs = GameTime::GetGameTimeMS();
            // The bar empties with the channel and fills again from 0.
            me->SetPower(POWER_ENERGY, 0);
            _energyFrom = _sincePull;
            _cycleStep = 0;
        }
        me->RemoveAurasDueToSpell(SPELL_FURY_OF_THE_WAR_GOD);
        if (Creature* zuljarra = GetZuljarra())
        {
            if (zuljarra->HasUnitFlag(UNIT_FLAG_STUNNED))
                TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Fury of the War God ends, Zul'jarra recovers (health {}/{})", GameTime::GetGameTimeMS(), me->GetInstanceId(), zuljarra->GetHealth(), zuljarra->GetMaxHealth());
            zuljarra->RemoveAurasDueToSpell(SPELL_CONCUSSIVE_SHOCK_STUN);
        }
    }

    bool CastEchoingMaul()
    {
        Unit* tank = me->GetVictim();
        if (!tank)
            return false;

        // The dummy names no target; the cast is aimed at the victim so Nalorakk keeps facing the tank. The marks land
        // as the cast starts (retail: the mark circles show at cast start, video A 14:13).
        SpellCastResult result = DoCast(tank, SPELL_ECHOING_MAUL);
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Echoing Maul {} on {} result {} energy {} echoes {} ({} ms after the last Fury ended)", GameTime::GetGameTimeMS(), me->GetInstanceId(), uint32(SPELL_ECHOING_MAUL), tank->GetName(), uint32(result), me->GetPower(POWER_ENERGY), summons.size(), _lastFuryEndMs ? GameTime::GetGameTimeMS() - _lastFuryEndMs : 0);
        if (result != SPELL_CAST_OK)
            return false;
        MarkPlayers(me->GetCurrentSpell(CURRENT_GENERIC_SPELL));
        for (ObjectGuid const& guid : summons)
            if (Creature* echo = ObjectAccessor::GetCreature(*me, guid))
                if (echo->GetEntry() == NPC_ECHO_OF_NALORAKK && echo->IsAlive())
                    if (npc_nalorakk_echo* echoAI = CAST_AI(npc_nalorakk_echo, echo->AI()))
                        echoAI->CastEchoingMaul();
        return true;
    }

    // 1242860 started: MARKS_PER_CAST random players on the threat list take 1242869, the current victim left out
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
        if (_mythic && !_defeated)
        {
            _sincePull += Milliseconds(diff);
            MythicTick();
            UpdateHold();
            FollowBarrier(diff);
        }

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENERGY:
                    events.Repeat(ENERGY_TICK);
                    EnergyTick();
                    break;
                case EVENT_END_FURY:
                    EndFury("last Echo resolved or the cap");
                    break;
                case EVENT_FURY_ROUSE:
                    RouseNextEcho();
                    break;
                case EVENT_FURY_ACTIVATE:
                    ActivateNextEcho();
                    break;
                case EVENT_FURY_AURA:
                    DoCastSelf(SPELL_FURY_OF_THE_WAR_GOD, TRIGGERED_FULL_MASK);
                    break;
                case EVENT_FURY_CHECK:
                    if (!_furyQueue.empty() || AnyEchoCharging())
                        events.Repeat(100ms);
                    else if (Pace().Tail > 0ms)
                    {
                        events.CancelEvent(EVENT_FURY_CHECK);
                        events.RescheduleEvent(EVENT_END_FURY, Pace().Tail);
                    }
                    else
                        EndFury("last Echo resolved");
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
    bool _furyActive = false;
    bool _barrierRaised = false;       // Defensive Stance was up at a hit of the running Onslaught
    bool _covering = false;            // players may carry 1261781
    Milliseconds _coverTimer = 0ms;
    bool _mythic = false;
    bool _holding = false;             // rooted and not swinging (UpdateHold)
    Milliseconds _sincePull = 0ms;      // Mythic: the fight's time, the cycle's clock
    Milliseconds _energyFrom = 0ms;     // Mythic: the fight's time the energy bar fills from
    uint32 _mythicNext = 0;            // Mythic: the next NalorakkMythicCycle step
    uint32 _barrierSentMs = 0;         // Zul'jarra was sent to raise it for the running Onslaught (0: not)
    ObjectGuid _barrierZuljarra;
    uint32 _cycleStep = 0;             // 0: first Maul due, 1: Forceful Roar due, 2: second Maul due, 3: Fury due
    std::vector<ObjectGuid> _furyQueue; // the Echoes this Fury still activates, in order
    ObjectGuid _furyZuljarra;
    uint32 _furyCount = 0;
    uint32 _furyActivated = 0;
    int64 _furyStartMs = 0;
    int64 _lastFuryEndMs = 0;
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
        // The dummy effect names no target: the marks (1242869) landed when the cast started
        // (boss_nalorakk_loa_of_war::CastEchoingMaul).
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Nalorakk: Echoing Maul {} cast completes", GameTime::GetGameTimeMS(), GetCaster()->GetInstanceId(), uint32(SPELL_ECHOING_MAUL));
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
    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The area search adds each member's combat reach to the radius.
        WorldLocation const* dest = GetExplTargetDest();
        if (dest)
            targets.remove_if([dest](WorldObject const* target) { return !NalorakkMythicCycle::MaulStrikes(target->GetExactDist2d(*dest)); });
        std::string names;
        for (WorldObject const* target : targets)
            names += Trinity::StringFormat("{}{}", names.empty() ? "" : ", ", target->GetName());
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Echoing Maul {} by {} at ({:.1f}, {:.1f}) hits {}: {}", GameTime::GetGameTimeMS(), GetCaster()->GetInstanceId(), uint32(SPELL_ECHOING_MAUL_DAMAGE), GetCaster()->GetName(),
            dest ? dest->GetPositionX() : 0.0f, dest ? dest->GetPositionY() : 0.0f, uint32(targets.size()), names);
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nalorakk_echoing_maul_damage::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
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

// 1243569 - Overwhelming Onslaught (effect 0 on Zul'jarra)
class spell_nalorakk_onslaught_start : public SpellScript
{
    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        Creature* zuljarra = GetHitCreature();
        if (!caster || !zuljarra || zuljarra->GetEntry() != NPC_ZULJARRA)
            return;
        if (boss_nalorakk_loa_of_war* ai = CAST_AI(boss_nalorakk_loa_of_war, caster->AI()))
            ai->PlaceBarrier(zuljarra);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nalorakk_onslaught_start::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1297792 - Overwhelming Onslaught (the aura on Zul'jarra)
// The periodic trigger would be cast by Zul'jarra, the aura's target; the hits are Nalorakk's (1297793 around him).
class spell_nalorakk_overwhelming_onslaught : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_ONSLAUGHT_DAMAGE, SPELL_ONSLAUGHT_KNOCKBACK, SPELL_ONSLAUGHT_STUN, SPELL_DEFENSIVE_STANCE_BEHIND });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();
        Creature* caster = GetCaster() ? GetCaster()->ToCreature() : nullptr;
        if (!caster)
            return;
        if (boss_nalorakk_loa_of_war* ai = CAST_AI(boss_nalorakk_loa_of_war, caster->AI()))
            ai->OnslaughtTick(GetTarget(), aurEff);
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_nalorakk_overwhelming_onslaught::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 1261776 - Defensive Stance
// Effect 0 summons a Path Helper (1270826, no summon properties) and does not run. Effect 1's areatrigger 40192 is the dome
// behind her and only shows; boss_nalorakk_loa_of_war::CoverPlayers gives 1261781 to the players behind her.
class spell_nalorakk_defensive_stance : public SpellScript
{
    void PreventTrigger(SpellEffIndex effIndex)
    {
        PreventHitDefaultEffect(effIndex);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_nalorakk_defensive_stance::PreventTrigger, EFFECT_0, SPELL_EFFECT_TRIGGER_SPELL);
    }
};

class spell_nalorakk_defensive_stance_aura : public AuraScript
{
    void LogBarrier(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Zul'jarra Defensive Stance {} {} (duration {} ms, remove mode {})", GameTime::GetGameTimeMS(), GetTarget()->GetInstanceId(), uint32(SPELL_DEFENSIVE_STANCE),
            GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_NONE ? "applied" : "removed", GetDuration(), uint32(GetTargetApplication()->GetRemoveMode()));
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_nalorakk_defensive_stance_aura::LogBarrier, EFFECT_1, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_nalorakk_defensive_stance_aura::LogBarrier, EFFECT_1, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1297796 - Stunned (Zul'jarra, the Onslaught's final hit): effect 1 names no areatrigger.
class spell_nalorakk_onslaught_stun : public AuraScript
{
    void PreventAreaTrigger(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
    {
        PreventDefaultAction();
    }

    void Register() override
    {
        OnEffectApply += AuraEffectApplyFn(spell_nalorakk_onslaught_stun::PreventAreaTrigger, EFFECT_1, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
        OnEffectRemove += AuraEffectRemoveFn(spell_nalorakk_onslaught_stun::PreventAreaTrigger, EFFECT_1, SPELL_AURA_AREA_TRIGGER, AURA_EFFECT_HANDLE_REAL);
    }
};

// 1297797 - Forceful Slam: with no player within 6 yd of the impact, Zul'jarra takes it and screams (1262253).
class spell_nalorakk_forceful_slam : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_DEMORALIZING_SCREAM });
    }

    void CheckSoak(std::list<WorldObject*>& targets)
    {
        Unit* caster = GetCaster();
        WorldLocation const* dest = GetExplTargetDest();
        std::string names;
        for (WorldObject const* target : targets)
            names += Trinity::StringFormat("{}{}", names.empty() ? "" : ", ", target->GetName());
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Forceful Slam {} at ({:.1f}, {:.1f}) hits {}: {}", GameTime::GetGameTimeMS(), caster->GetInstanceId(), uint32(SPELL_FORCEFUL_SLAM),
            dest ? dest->GetPositionX() : 0.0f, dest ? dest->GetPositionY() : 0.0f, uint32(targets.size()), names.empty() ? "none" : names);
        if (!targets.empty())
            return;
        if (Creature* zuljarra = caster->FindNearestCreature(NPC_ZULJARRA, 150.0f, true))
        {
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Forceful Slam unsoaked: Zul'jarra Demoralizing Scream {}", GameTime::GetGameTimeMS(), caster->GetInstanceId(), uint32(SPELL_DEMORALIZING_SCREAM));
            // Zul'jarra is friendly and carries no keystone scaling: the scream deals its damage as Nalorakk's.
            zuljarra->CastSpell(zuljarra, SPELL_DEMORALIZING_SCREAM, CastSpellExtraArgs(TRIGGERED_FULL_MASK).SetOriginalCaster(caster->GetGUID()));
        }
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_nalorakk_forceful_slam::CheckSoak, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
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
    RegisterSpellScript(spell_nalorakk_onslaught_start);
    RegisterSpellScript(spell_nalorakk_overwhelming_onslaught);
    RegisterSpellAndAuraScriptPair(spell_nalorakk_defensive_stance, spell_nalorakk_defensive_stance_aura);
    RegisterSpellScript(spell_nalorakk_onslaught_stun);
    RegisterSpellScript(spell_nalorakk_forceful_slam);
    RegisterAreaTriggerAI(at_nalorakk_forceful_roar);
}
