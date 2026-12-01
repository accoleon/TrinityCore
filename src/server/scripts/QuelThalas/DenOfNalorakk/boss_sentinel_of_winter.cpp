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
#include "GameTime.h"
#include "Log.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "den_of_nalorakk.h"

namespace SentinelOfWinter
{
enum Spells
{
    SPELL_GLACIAL_TORMENT           = 1235548,
    SPELL_GLACIAL_TORMENT_DOT       = 1235549,
    SPELL_RAGING_SQUALL             = 1235623,
    SPELL_RAGING_SQUALL_IMPACT      = 1235635, // damage at the impact point + summons the Raging Squall (244696)
    SPELL_RAGING_SQUALL_HIT         = 1235641,
    SPELL_SHATTERING_FROSTSPIKE     = 1235783,
    SPELL_FROSTSPIKE_IMPACT         = 1235795, // damage + summons a Fractured Shivercore
    SPELL_WINTERS_SHROUD            = 1235829,
    SPELL_SNOWDRIFT                 = 1234314, // creates areatrigger 37676
    SPELL_SNOWDRIFT_AURA            = 1235841,
    SPELL_FROZEN_TEMPEST            = 1235656,
    SPELL_FROZEN_TEMPEST_OUTSIDE    = 1297749
};

enum Creatures
{
    NPC_RAGING_SQUALL               = 244696,
    NPC_FRACTURED_SHIVERCORE        = 244759
};

enum Events
{
    EVENT_GLACIAL_TORMENT = 1,
    EVENT_RAGING_SQUALL,
    EVENT_SHATTERING_FROSTSPIKE,
    EVENT_FROZEN_TEMPEST,
    EVENT_TEMPEST_END
};

// Opening timers from the LittleWigs/DBM timers (7/13/25/50 s). The cadence after that is not sniffed: the same
// sequence repeats after each Frozen Tempest (4 s cast + 8 s aura), so one cycle is 62 s.
constexpr Milliseconds TIMER_GLACIAL_TORMENT       = 7s;
constexpr Milliseconds TIMER_RAGING_SQUALL         = 13s;
constexpr Milliseconds TIMER_SHATTERING_FROSTSPIKE = 25s;
constexpr Milliseconds TIMER_FROZEN_TEMPEST        = 50s;
constexpr Milliseconds TEMPEST_CAST_AND_AURA       = 12s;
constexpr Milliseconds CAST_RETRY                  = 500ms;

constexpr float EYE_RADIUS = 10.0f;         // areatrigger 40573 (37817 on the other difficulties)
constexpr float TEMPEST_KNOCKBACK_XY = 4.0f;
constexpr float TEMPEST_KNOCKBACK_Z  = 2.0f;
}

using namespace SentinelOfWinter;

// 244100 - Sentinel of Winter
struct boss_sentinel_of_winter : public BossAI
{
    boss_sentinel_of_winter(Creature* creature) : BossAI(creature, DATA_SENTINEL_OF_WINTER) { }

    void Reset() override
    {
        _Reset();
        _pendingSpell = 0;
        me->SetControlled(false, UNIT_STATE_ROOT);
    }

    void ScheduleCycle(Milliseconds offset)
    {
        events.ScheduleEvent(EVENT_GLACIAL_TORMENT, offset + TIMER_GLACIAL_TORMENT);
        events.ScheduleEvent(EVENT_RAGING_SQUALL, offset + TIMER_RAGING_SQUALL);
        events.ScheduleEvent(EVENT_SHATTERING_FROSTSPIKE, offset + TIMER_SHATTERING_FROSTSPIKE);
        events.ScheduleEvent(EVENT_FROZEN_TEMPEST, offset + TIMER_FROZEN_TEMPEST);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);
        ScheduleCycle(0s);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FROZEN_TEMPEST_OUTSIDE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GLACIAL_TORMENT_DOT);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FROZEN_TEMPEST_OUTSIDE);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_GLACIAL_TORMENT_DOT);
        instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_SNOWDRIFT_AURA);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    // The boss's state when an event runs or a cast changes state: what can refuse or cancel a cast with
    // SpellInterrupts.InterruptFlags Movement (Spell::prepare CheckMovement, Spell::update's isMoving cancel).
    std::string DescribeState() const
    {
        Spell const* generic = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        Spell const* channel = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        Unit const* victim = me->GetVictim();
        return Trinity::StringFormat("moving {} movegen {} casting {} stunned {} root {} generic {} channel {} victim {} dist {:.1f} health {}/{}",
            me->isMoving() ? 1 : 0, uint32(me->GetMotionMaster()->GetCurrentMovementGeneratorType()),
            me->HasUnitState(UNIT_STATE_CASTING) ? 1 : 0, me->HasUnitState(UNIT_STATE_STUNNED) ? 1 : 0,
            me->HasUnitState(UNIT_STATE_ROOT) ? 1 : 0, generic ? generic->GetSpellInfo()->Id : 0,
            channel ? channel->GetSpellInfo()->Id : 0, victim ? victim->GetName() : std::string("none"),
            victim ? me->GetDistance(victim) : 0.0f, me->GetHealth(), me->GetMaxHealth());
    }

    void LogLine(std::string const& what) const
    {
        TC_LOG_INFO("scripts.nalorakk", "[{}] Sentinel of Winter {} instance {}: {}", GameTime::GetGameTimeMS(), me->GetGUID().ToString(), me->GetInstanceId(), what);
    }

    // A refused cast is not lost: the event runs again after CAST_RETRY. The log line names the SpellCastResult
    // and the boss's state after the attempt; a refused cast leaves that state as it was (a stun gives
    // SPELL_FAILED_PREVENTED_BY_MECHANIC from Spell::CheckCasterAuras). The caller passes DoCastAOE's result so
    // the cast stays in the event's case, where tools/boss-event-compiler reads it.
    bool CastEvent(uint32 eventId, char const* name, uint32 spellId, SpellCastResult result)
    {
        bool const cast = result == SPELL_CAST_OK;
        LogLine(Trinity::StringFormat("event {} spell {} result {}{} | {}", name, spellId, uint32(result),
            cast ? "" : Trinity::StringFormat(" (refused, the event runs again in {} ms)", CAST_RETRY.count()), DescribeState()));
        if (cast && me->HasUnitState(UNIT_STATE_CASTING))
            _pendingSpell = spellId;
        if (!cast)
            events.ScheduleEvent(eventId, CAST_RETRY);
        return cast;
    }

    void OnSpellStart(SpellInfo const* spell) override
    {
        LogLine(Trinity::StringFormat("spell start {} | {}", spell->Id, DescribeState()));
    }

    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id == _pendingSpell)
            _pendingSpell = 0;
        LogLine(Trinity::StringFormat("spell cast {} | {}", spell->Id, DescribeState()));
    }

    void OnSpellFailed(SpellInfo const* spell) override
    {
        if (spell->Id == _pendingSpell)
            _pendingSpell = 0;
        LogLine(Trinity::StringFormat("spell failed {} | {}", spell->Id, DescribeState()));
    }

    void JustSummoned(Creature* summon) override
    {
        BossAI::JustSummoned(summon);
        TC_LOG_DEBUG("spells.cast", "Sentinel of Winter summoned {} (entry {}), level {}, health {}",
            summon->GetName(), summon->GetEntry(), summon->GetLevel(), summon->GetMaxHealth());
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        events.Update(diff);

        // Spell::update cancels a cast without OnSpellFailed (Spell::cancel, not Unit::InterruptSpell): a cast that
        // started and is gone without OnSpellCast was cancelled.
        if (_pendingSpell && !me->HasUnitState(UNIT_STATE_CASTING))
        {
            LogLine(Trinity::StringFormat("spell {} ended without being cast (cancelled) | {}", _pendingSpell, DescribeState()));
            _pendingSpell = 0;
        }

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_GLACIAL_TORMENT:
                    CastEvent(eventId, "Glacial Torment", SPELL_GLACIAL_TORMENT, DoCastAOE(SPELL_GLACIAL_TORMENT));
                    break;
                case EVENT_RAGING_SQUALL:
                    CastEvent(eventId, "Raging Squall", SPELL_RAGING_SQUALL, DoCastAOE(SPELL_RAGING_SQUALL));
                    break;
                case EVENT_SHATTERING_FROSTSPIKE:
                    CastEvent(eventId, "Shattering Frostspike", SPELL_SHATTERING_FROSTSPIKE, DoCastAOE(SPELL_SHATTERING_FROSTSPIKE));
                    break;
                case EVENT_FROZEN_TEMPEST:
                    // The boss holds still at the centre of the eye while the storm lasts; the next cycle starts
                    // from the storm, so a refused Frozen Tempest schedules neither.
                    if (!CastEvent(eventId, "Frozen Tempest", SPELL_FROZEN_TEMPEST, DoCastAOE(SPELL_FROZEN_TEMPEST)))
                        break;
                    me->SetControlled(true, UNIT_STATE_ROOT);
                    events.ScheduleEvent(EVENT_TEMPEST_END, TEMPEST_CAST_AND_AURA);
                    ScheduleCycle(TEMPEST_CAST_AND_AURA);
                    break;
                case EVENT_TEMPEST_END:
                    me->SetControlled(false, UNIT_STATE_ROOT);
                    instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FROZEN_TEMPEST_OUTSIDE);
                    break;
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }

        DoMeleeAttackIfReady();
    }

private:
    uint32 _pendingSpell = 0;
};

// 244696 - Raging Squall: wanders the arena and hits players it touches
struct npc_sentinel_raging_squall : public ScriptedAI
{
    npc_sentinel_raging_squall(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(16);
        me->SetImmuneToAll(true);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->GetMotionMaster()->MoveRandom(25.0f);

        _scheduler.Schedule(500ms, [this](TaskContext task)
        {
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, 4.0f);
            for (Player* player : players)
            {
                uint32& nextHit = _nextHit[player->GetGUID()];
                if (nextHit > GameTime::GetGameTimeMS())
                    continue;
                nextHit = GameTime::GetGameTimeMS() + 4000;
                me->CastSpell(player, SPELL_RAGING_SQUALL_HIT, TRIGGERED_FULL_MASK);
            }
            task.Repeat(500ms);
        });
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    std::unordered_map<ObjectGuid, uint32> _nextHit;
};

// 244759 - Fractured Shivercore: casts Winter's Shroud until killed, leaves a Snowdrift
struct npc_sentinel_fractured_shivercore : public ScriptedAI, public ScriptedCastTimeline
{
    npc_sentinel_fractured_shivercore(Creature* creature) : ScriptedAI(creature) { SetCombatMovement(false); }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _summonerGuid = summoner->GetGUID();
        me->SetFaction(16);
        DoZoneInCombat();
    }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _nextShroudMs = GameTime::GetGameTimeMS() + 1000;
        _scheduler.Schedule(1s, [this](TaskContext task)
        {
            SpellCastResult const result = DoCastAOE(SPELL_WINTERS_SHROUD);
            TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Fractured Shivercore {}: Winter's Shroud {} result {}", GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), uint32(SPELL_WINTERS_SHROUD), uint32(result));
            _nextShroudMs = GameTime::GetGameTimeMS() + 8000;
            task.Repeat(8s);
        });
    }

    // Item 1220: the next Winter's Shroud, for the bot healer's predictor (the cast time is tracked where the
    // private TaskScheduler repeats it).
    void GetUpcomingCasts(std::vector<UpcomingCast>& out) const override
    {
        if (!_nextShroudMs)
            return;
        uint32 const now = GameTime::GetGameTimeMS();
        UpcomingCast cast;
        cast.SpellId = SPELL_WINTERS_SHROUD;
        cast.Due = Milliseconds(_nextShroudMs > now ? _nextShroudMs - now : 0);
        cast.Kind = Target::Aoe;
        out.push_back(cast);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _scheduler.CancelAll();
        _nextShroudMs = 0;
        // The boss is the caster, so the Snowdrift outlives this corpse.
        if (Unit* summoner = ObjectAccessor::GetUnit(*me, _summonerGuid))
            summoner->CastSpell(me->GetPosition(), SPELL_SNOWDRIFT, TRIGGERED_FULL_MASK);
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        _scheduler.Update(diff);
    }

private:
    TaskScheduler _scheduler;
    ObjectGuid _summonerGuid;
    uint32 _nextShroudMs = 0;
};

// 1235548 - Glacial Torment
class spell_sentinel_glacial_torment : public SpellScript
{
    PrepareSpellScript(spell_sentinel_glacial_torment);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GLACIAL_TORMENT_DOT });
    }

    void LogTargets(std::list<WorldObject*>& targets)
    {
        std::string names;
        for (WorldObject const* target : targets)
            names += (names.empty() ? "" : ",") + target->GetName();
        TC_LOG_INFO("scripts.nalorakk", "[{}] Sentinel of Winter {} instance {}: Glacial Torment {} selected {} targets [{}]", GameTime::GetGameTimeMS(),
            GetCaster()->GetGUID().ToString(), GetCaster()->GetInstanceId(), GetSpellInfo()->Id, targets.size(), names);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        SpellCastResult result = GetCaster()->CastSpell(GetHitUnit(), SPELL_GLACIAL_TORMENT_DOT, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        TC_LOG_INFO("scripts.nalorakk", "[{}] Sentinel of Winter {} instance {}: Glacial Torment {} hit {}, damage over time {} result {}", GameTime::GetGameTimeMS(),
            GetCaster()->GetGUID().ToString(), GetCaster()->GetInstanceId(), GetSpellInfo()->Id, GetHitUnit()->GetName(), uint32(SPELL_GLACIAL_TORMENT_DOT), uint32(result));
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sentinel_glacial_torment::LogTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sentinel_glacial_torment::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1235623 - Raging Squall: the impact lands on a random player
class spell_sentinel_raging_squall : public SpellScript
{
    PrepareSpellScript(spell_sentinel_raging_squall);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RAGING_SQUALL_IMPACT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        Unit* target = caster->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
        TC_LOG_INFO("scripts.nalorakk", "[{}] Sentinel of Winter {} instance {}: Raging Squall impact {} at {}", GameTime::GetGameTimeMS(),
            caster->GetGUID().ToString(), caster->GetInstanceId(), uint32(SPELL_RAGING_SQUALL_IMPACT), target ? target->GetName() : std::string("no target"));
        if (target)
            caster->CastSpell(target->GetPosition(), SPELL_RAGING_SQUALL_IMPACT, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sentinel_raging_squall::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1235783 - Shattering Frostspike: effects 0 and 1 are the two icicles, each on a different random player
class spell_sentinel_shattering_frostspike : public SpellScript
{
    PrepareSpellScript(spell_sentinel_shattering_frostspike);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FROSTSPIKE_IMPACT });
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Creature* caster = GetCaster()->ToCreature();
        if (!caster || !caster->IsAIEnabled())
            return;

        Unit* target = caster->AI()->SelectTarget(SelectTargetMethod::Random, 0,
            [this](Unit* unit) { return unit->IsPlayer() && unit->GetGUID() != _firstTarget; });
        if (!target)
            target = caster->AI()->SelectTarget(SelectTargetMethod::Random, 0, 0.0f, true);
        TC_LOG_INFO("scripts.nalorakk", "[{}] Sentinel of Winter {} instance {}: Shattering Frostspike impact {} at {}", GameTime::GetGameTimeMS(),
            caster->GetGUID().ToString(), caster->GetInstanceId(), uint32(SPELL_FROSTSPIKE_IMPACT), target ? target->GetName() : std::string("no target"));
        if (!target)
            return;

        _firstTarget = target->GetGUID();
        caster->CastSpell(target->GetPosition(), SPELL_FROSTSPIKE_IMPACT, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sentinel_shattering_frostspike::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectLaunch += SpellEffectFn(spell_sentinel_shattering_frostspike::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }

private:
    ObjectGuid _firstTarget;
};

// areatrigger 40573 (Normal) / 37817: the eye of the Frozen Tempest. A player outside it takes Frozen Tempest's
// periodic frost damage (1297749); the aura ends on re-entering.
struct at_sentinel_tempest_eye : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer())
            unit->RemoveAurasDueToSpell(SPELL_FROZEN_TEMPEST_OUTSIDE);
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason reason) override
    {
        if (!unit->IsPlayer() || reason == AreaTriggerExitReason::ByExpire)
            return;

        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, SPELL_FROZEN_TEMPEST_OUTSIDE, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }
};

// areatrigger 43142: the storm. Every second it pushes each player inside it away from the boss; a Snowdrift
// holds a player in place.
struct at_sentinel_tempest_storm : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUpdate(uint32 diff) override
    {
        _timer += diff;
        if (_timer < 1000)
            return;
        _timer -= 1000;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        for (ObjectGuid const& guid : at->GetInsideUnits())
        {
            Player* player = ObjectAccessor::GetPlayer(*at, guid);
            if (!player || !player->IsAlive())
                continue;

            float dist = player->GetExactDist2d(caster);
            if (dist > EYE_RADIUS && !player->HasAura(SPELL_FROZEN_TEMPEST_OUTSIDE))
                caster->CastSpell(player, SPELL_FROZEN_TEMPEST_OUTSIDE, CastSpellExtraArgs(TRIGGERED_FULL_MASK));

            bool held = player->HasAura(SPELL_SNOWDRIFT_AURA);
            TC_LOG_DEBUG("spells.cast", "Frozen Tempest tick: {} {:.1f} yd from the boss (eye {} yd), outside aura {}, snowdrift {}, {}",
                player->GetName(), dist, EYE_RADIUS, player->HasAura(SPELL_FROZEN_TEMPEST_OUTSIDE), held, held ? "not pushed" : "pushed");
            if (held)
                continue;

            player->KnockbackFrom(caster->GetPosition(), TEMPEST_KNOCKBACK_XY, TEMPEST_KNOCKBACK_Z);
        }
    }

    void OnRemove() override
    {
        // 1297749 has no duration of its own: it ends with the storm, whichever of the storm's last tick and the
        // boss's EVENT_TEMPEST_END comes later.
        if (InstanceScript* instance = at->GetInstanceScript())
            instance->DoRemoveAurasDueToSpellOnPlayers(SPELL_FROZEN_TEMPEST_OUTSIDE);
    }

private:
    uint32 _timer = 0;
};

// areatrigger 37676 (created by 1234314): Snowdrift. Slows the players inside (1235841).
struct at_sentinel_snowdrift : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        // 1234314 has no duration of its own: the drift lasts while the boss fights.
        at->SetDuration(-1);
        TC_LOG_DEBUG("spells.cast", "Snowdrift (areatrigger 37676) created at {:.1f} {:.1f} {:.1f}", at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
    }

    void OnUpdate(uint32 /*diff*/) override
    {
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsAlive() || !caster->IsInCombat())
            at->Remove();
    }

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer())
        {
            unit->CastSpell(unit, SPELL_SNOWDRIFT_AURA, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            TC_LOG_DEBUG("spells.cast", "Snowdrift: {} entered, aura {} applied {}, speed rate {:.2f}", unit->GetName(), uint32(SPELL_SNOWDRIFT_AURA),
                unit->HasAura(SPELL_SNOWDRIFT_AURA), unit->GetSpeedRate(MOVE_RUN));
        }
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        unit->RemoveAurasDueToSpell(SPELL_SNOWDRIFT_AURA);
        if (unit->IsPlayer())
            TC_LOG_DEBUG("spells.cast", "Snowdrift: {} left, aura removed, speed rate {:.2f}", unit->GetName(), unit->GetSpeedRate(MOVE_RUN));
    }
};

void AddSC_boss_sentinel_of_winter()
{
    RegisterDenOfNalorakkCreatureAI(boss_sentinel_of_winter);
    RegisterCreatureAI(npc_sentinel_raging_squall);
    RegisterCreatureAI(npc_sentinel_fractured_shivercore);

    RegisterSpellScript(spell_sentinel_glacial_torment);
    RegisterSpellScript(spell_sentinel_raging_squall);
    RegisterSpellScript(spell_sentinel_shattering_frostspike);

    RegisterAreaTriggerAI(at_sentinel_tempest_eye);
    RegisterAreaTriggerAI(at_sentinel_tempest_storm);
    RegisterAreaTriggerAI(at_sentinel_snowdrift);
}
