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

#include <algorithm>
#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "BotSoakOrders.h"
#include "InstanceScript.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "den_of_nalorakk.h"
#include "GameTime.h"
#include "Log.h"

enum HoardmongerSpells
{
    SPELL_SPOILED_SUPPLIES          = 1234233,
    SPELL_SPOILED_SUPPLIES_THROW    = 1234734,
    SPELL_ROTTEN_MUSHROOM           = 1234740,
    SPELL_PUTRID_BURST              = 1245593,
    SPELL_TOXIC_SPORES              = 1234846,
    SPELL_RAVENOUS_BELLOW           = 1234681,
    SPELL_EARTHSHATTER_SLAM         = 1234021,
    SPELL_RESOURCEFUL_MEASURES      = 1235072,
    SPELL_BONESPIKE_SLAM            = 1235129,
    SPELL_BONESPIKE                 = 1235192,
    SPELL_BONESPIKED                = 1235405,
    SPELL_HEARTY_BELLOW             = 1235125,
    SPELL_OVERFLOWING_SUPPLIES      = 1235105
};

enum HoardmongerCreatures
{
    NPC_BONE_PILE                   = 244036,
    NPC_MEAT_PILE                   = 244041,
    NPC_MUSHROOM_PILE               = 244061,
    NPC_PATH_HELPER                 = 257117
};

enum HoardmongerEvents
{
    EVENT_ENERGY_TICK = 1,
    EVENT_RAVENOUS_BELLOW,
    EVENT_EARTHSHATTER_SLAM
};

enum HoardmongerMisc
{
    POINT_PILE                      = 1,
    POINT_SLAM_SPOT                 = 2,
    ENERGY_MAX                = 100
};

// Where the boss stands for each Resourceful Measures cast and for every Earthshatter / Bonespike Slam: the same points in
// every Mythic+ Warcraft Logs fight (+2 to +24, the boss's x/y at the cast), whatever the party's position.
static constexpr Position BonePileSpot     = { 4261.8f, -5261.9f, 109.2f };
static constexpr Position MeatPileSpot     = { 4263.7f, -5218.5f, 109.4f };
static constexpr Position MushroomPileSpot = { 4217.9f, -5235.4f, 108.9f };
static constexpr Position SlamSpot         = { 4246.5f, -5240.9f, 109.1f };

// The leap to a pile or to the slam spot lands in about a second whatever its length (18-41 yd in 0.8-1.1 s in the logs).
static constexpr Milliseconds LeapMinTime = 400ms;
static constexpr Milliseconds LeapMaxTime = 1100ms;
static constexpr float LeapMsPerYard = 33.0f;
// A leap shorter than this is no move: the cast starts where the boss stands.
static constexpr float LeapMinDistance = 3.0f;
// After a landing the boss waits at the spot for its target to come into melee reach (the logs keep it on the spot while
// the tank walks over); it follows only if the target has not come after this long.
static constexpr Milliseconds LandingHoldMax = 6s;
// The boss's position is logged this often while engaged (the move cadence reading).
static constexpr Milliseconds PositionTraceInterval = 2s;

// Health percentages at which Resourceful Measures is cast (DB2 spell 1309912 points 90/70/40).
static constexpr std::array<float, 3> MeasuresHealthPct = { 90.0f, 70.0f, 40.0f };

// Cadence from the Mythic+ Warcraft Logs fights (docs/reference/den-of-nalorakk-behavior.md): the bellow, the slam and
// Spoiled Supplies each repeat every 40 s (median 40.1 s), the length of one energy cycle (0 -> 100 energy in 40 s,
// Spoiled Supplies at 100); the bellow's cast starts at 6.5 s, the slam's at 17.9 s.
static constexpr Milliseconds BellowOpening = 6s;
static constexpr Milliseconds SlamOpening = 18s;
static constexpr Milliseconds AbilityRepeat = 40s;
static constexpr Milliseconds EnergyStep = 400ms;
// The bar fills with time, casts and pile walks included (the Mythic+ repeat is 40.0-40.5 s); the pull starts it at 28,
// so the first Spoiled Supplies comes 28.8 s in (Mythic+ logs: 27.9/29.2/30.4 s, min/median/p90).
static constexpr uint32 EnergyOpening = 28;

// 241812 - The Hoardmonger
struct boss_the_hoardmonger : public BossAI, public ScriptedCastTimeline
{
    boss_the_hoardmonger(Creature* creature) : BossAI(creature, DATA_THE_HOARDMONGER) { }

    void Reset() override
    {
        _Reset();
        // The spawn is immune to players until the six offerings are gathered (instance_den_of_nalorakk.cpp,
        // 'Offerings Acquired: x/6').
        // The Hoardmonger sleeps until the six Food Offering urns are eaten (DATA_URNS_DONE, persistent): a reset after that
        // leaves him awake and attackable.
        bool const awake = instance->GetData(DATA_URNS_DONE) != 0;
        me->SetImmuneToPC(!awake);
        if (awake)
            WakeVisuals();
        else if (instance->GetData(DATA_OFFERINGS_COUNT) >= OFFERINGS_REQUIRED)
            me->m_Events.AddEventAtOffset([boss = me]()
            {
                if (InstanceScript* script = boss->GetInstanceScript())
                    script->SetData(DATA_URNS_ARM, 1);
            }, 1s);
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, ENERGY_MAX);
        me->SetPower(POWER_ENERGY, 0);
        _energy = 0;
        _energyMs = 0;
        _suppliesDue = false;
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        _measuresCrossed = 0;
        _measuresStarted = 0;
        _movingToPile = false;
        _atPile = false;
        _slamLeap = false;
        _slamLanded = false;
        _holdMs = 0;
        _traceMs = 0;
        _usedPiles.clear();
        _bellowSpell = SPELL_RAVENOUS_BELLOW;
        _slamSpell = SPELL_EARTHSHATTER_SLAM;
    }

    // The sleep look: the Zzz aura and the animation kit of the template addon.
    void WakeVisuals()
    {
        me->RemoveAurasDueToSpell(SPELL_SLEEP_ZZZ_HOARDMONGER);
        me->SetAIAnimKitId(0);
    }

    // The urns are eaten: he gets up, roars (an attack in that window is refused: he is still immune), then is attackable.
    void DoAction(int32 action) override
    {
        if (action != ACTION_HOARDMONGER_WAKE || instance->GetData(DATA_URNS_DONE))
            return;

        TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: The Hoardmonger {} wakes: sleep aura and pose dropped", me->GetGUID().ToString());
        WakeVisuals();
        me->m_Events.AddEventAtOffset([boss = me]()
        {
            boss->HandleEmoteCommand(EMOTE_ONESHOT_ROAR);
            TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: The Hoardmonger {} roars", boss->GetGUID().ToString());
            boss->m_Events.AddEventAtOffset([boss]()
            {
                boss->SetImmuneToPC(false);
                if (InstanceScript* script = boss->GetInstanceScript())
                    script->SetData(DATA_URNS_DONE, 1);
                TC_LOG_INFO("scripts.nalorakk", "Den of Nalorakk: The Hoardmonger {} is attackable (immune to players {})", boss->GetGUID().ToString(),
                    boss->IsImmuneToPC() ? 1 : 0);
            }, 2s);
        }, 1500ms);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        _energy = EnergyOpening;
        _energyMs = 0;
        _suppliesDue = false;
        me->SetPower(POWER_ENERGY, _energy);
        events.ScheduleEvent(EVENT_RAVENOUS_BELLOW, BellowOpening);
        events.ScheduleEvent(EVENT_EARTHSHATTER_SLAM, SlamOpening);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
    {
        while (_measuresCrossed < MeasuresHealthPct.size() && me->HealthBelowPctDamaged(MeasuresHealthPct[_measuresCrossed], damage))
            ++_measuresCrossed;
    }

    void JustSummoned(Creature* summon) override
    {
        summons.Summon(summon);
    }

    void MovementInform(uint32 type, uint32 id) override
    {
        if (type != EFFECT_MOTION_TYPE && type != POINT_MOTION_TYPE)
            return;
        if (id == POINT_PILE)
            ArriveAtPile();
        else if (id == POINT_SLAM_SPOT)
            _slamLanded = true;
    }

    // A leap of about a second to a fixed spot (a pile, the slam spot), with its INFO line.
    Position LeapTo(uint32 pointId, Position const& spot, char const* what)
    {
        Position dest = spot;
        float z = spot.GetPositionZ() + 2.0f;
        me->UpdateGroundPositionZ(dest.GetPositionX(), dest.GetPositionY(), z);
        dest.m_positionZ = z;
        float const distance = me->GetExactDist2d(dest);
        Milliseconds const time = std::clamp(Milliseconds(int64(distance * LeapMsPerYard)), LeapMinTime, LeapMaxTime);
        TC_LOG_INFO("scripts.nalorakk", "[{}] The Hoardmonger {} instance {}: leaps to {} {:.1f} yd from ({:.1f}, {:.1f}) in {} ms",
            GameTime::GetGameTimeMS(), me->GetGUID().ToString(), me->GetInstanceId(), what, distance, me->GetPositionX(), me->GetPositionY(),
            time.count());
        me->GetMotionMaster()->Clear();
        me->GetMotionMaster()->MoveJump(pointId, dest, time);
        return dest;
    }

    // After a landing: stay on the spot until the target is in melee reach, or chase it after LandingHoldMax.
    void HoldAfterLanding()
    {
        _holdMs = uint32(LandingHoldMax.count());
        me->GetMotionMaster()->Clear();
        me->StopMoving();
        if (Unit* victim = me->GetVictim())
            me->Attack(victim, true);
    }

    void UpdateHold(uint32 diff)
    {
        if (!_holdMs)
            return;
        Unit* victim = me->GetVictim();
        bool const inReach = victim && me->IsWithinMeleeRange(victim);
        if (inReach || diff >= _holdMs || !victim)
        {
            _holdMs = 0;
            if (victim)
                AttackStart(victim);
            return;
        }
        _holdMs -= diff;
    }

    void TracePosition(uint32 diff)
    {
        _traceMs += diff;
        if (_traceMs < uint32(PositionTraceInterval.count()))
            return;
        _traceMs = 0;
        Unit const* victim = me->GetVictim();
        TC_LOG_INFO("scripts.nalorakk", "[{}] The Hoardmonger {} instance {}: at ({:.1f}, {:.1f}) health {:.1f}% victim {} {:.1f} yd",
            GameTime::GetGameTimeMS(), me->GetGUID().ToString(), me->GetInstanceId(), me->GetPositionX(), me->GetPositionY(), me->GetHealthPct(),
            victim ? victim->GetName() : std::string("none"), victim ? me->GetExactDist2d(victim) : 0.0f);
    }

    // The cast waits until the boss stands still: a 1 s cast fails while the boss still moves.
    void ArriveAtPile()
    {
        if (!_movingToPile || _atPile)
            return;

        _atPile = true;
        me->GetMotionMaster()->Clear();
        me->StopMoving();
    }

    // Spoiled Supplies comes when the _energy count reaches ENERGY_MAX: (ENERGY_MAX - _energy) EnergySteps less the
    // part of the current step already run; a full bar waits only for the cast in progress.
    void GetUpcomingCasts(std::vector<UpcomingCast>& out) const override
    {
        if (!me->IsEngaged())
            return;
        UpcomingCast cast;
        cast.SpellId = SPELL_SPOILED_SUPPLIES;
        int32 const dueMs = _suppliesDue ? 0 : int32(EnergyStep.count()) * int32(ENERGY_MAX - _energy) - int32(_energyMs);
        cast.Due = Milliseconds(std::max<int32>(0, dueMs));
        cast.Kind = Target::Self;
        out.push_back(cast);
    }

    // A refused cast (a stun) is tried again on the next update; only the cast that starts is logged.
    void CastSpoiledSupplies()
    {
        SpellCastResult const result = DoCastSelf(SPELL_SPOILED_SUPPLIES);
        if (result != SPELL_CAST_OK)
            return;
        LogEventCast("Spoiled Supplies", SPELL_SPOILED_SUPPLIES, result);
        _suppliesDue = false;
        _energy = 0;
        me->SetPower(POWER_ENERGY, 0);
    }

    // The energy count advances with time, whatever the boss is doing.
    void UpdateEnergy(uint32 diff)
    {
        if (_suppliesDue)
            return;
        _energyMs += diff;
        while (_energyMs >= uint32(EnergyStep.count()) && !_suppliesDue)
        {
            _energyMs -= uint32(EnergyStep.count());
            if (++_energy >= ENERGY_MAX)
            {
                _energy = ENERGY_MAX;
                _energyMs = 0;
                _suppliesDue = true;
            }
        }
        me->SetPower(POWER_ENERGY, _energy);
    }

    // Each ability event's SpellCastResult with the boss's stun state, at INFO on scripts.nalorakk.
    void LogEventCast(char const* name, uint32 spellId, SpellCastResult result) const
    {
        TC_LOG_INFO("scripts.nalorakk", "[{}] The Hoardmonger {} instance {}: event {} spell {} result {} | stunned {} casting {}",
            GameTime::GetGameTimeMS(), me->GetGUID().ToString(), me->GetInstanceId(), name, spellId, uint32(result),
            me->HasUnitState(UNIT_STATE_STUNNED) ? 1 : 0, me->HasUnitState(UNIT_STATE_CASTING) ? 1 : 0);
    }

    void CastResourcefulMeasures()
    {
        SpellCastResult result = DoCastSelf(SPELL_RESOURCEFUL_MEASURES);
        TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger casts Resourceful Measures (1235072) at pile {} ({}% health): result {}", _lastPileEntry, me->GetHealthPct(), uint32(result));
        if (result == SPELL_CAST_OK)
        {
            _movingToPile = false;
            _atPile = false;
            return;
        }

        // A refused cast is tried again on the next update, and applied by hand after three refusals.
        if (++_castTries >= 3)
        {
            _movingToPile = false;
            _atPile = false;
            ApplyEmpowerment();
        }
    }

    // Resourceful Measures finished casting.
    void OnSpellCast(SpellInfo const* spell) override
    {
        if (spell->Id == SPELL_RESOURCEFUL_MEASURES)
            ApplyEmpowerment();
    }

    // Resourceful Measures is interruptible (SpellInterrupts InterruptFlags 41): a kicked cast gives no empowerment, and
    // the boss, whose movement stopped at the pile, goes back to its target.
    void OnSpellFailed(SpellInfo const* spell) override
    {
        if (spell->Id != SPELL_RESOURCEFUL_MEASURES)
            return;

        TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger's Resourceful Measures at pile {} was interrupted", _lastPileEntry);
        HoldAfterLanding();
    }

    // On Normal the newest pile replaces the previous empowerment; on Mythic and Mythic Keystone (Resourceful Measures'
    // text, $?DIFF8|?DIFF23) every empowerment gathered is kept.
    void ApplyEmpowerment()
    {
        if (!me->GetMap()->IsMythic() && !me->GetMap()->IsMythicPlus())
        {
            me->RemoveAurasDueToSpell(SPELL_OVERFLOWING_SUPPLIES);
            _bellowSpell = SPELL_RAVENOUS_BELLOW;
            _slamSpell = SPELL_EARTHSHATTER_SLAM;
        }

        switch (_lastPileEntry)
        {
            case NPC_BONE_PILE:
                _slamSpell = SPELL_BONESPIKE_SLAM;
                break;
            case NPC_MEAT_PILE:
                _bellowSpell = SPELL_HEARTY_BELLOW;
                break;
            case NPC_MUSHROOM_PILE:
                DoCastSelf(SPELL_OVERFLOWING_SUPPLIES, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
                break;
            default:
                break;
        }

        TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger is empowered by pile {}: bellow {}, slam {}", _lastPileEntry, _bellowSpell, _slamSpell);

        // The empowered ability keeps its 40 s cycle (the logs' empowered slam and bellow come on the cycle, not after the pile).
        HoldAfterLanding();
    }

    bool StartResourcefulMeasures()
    {
        Creature* best = nullptr;
        for (uint32 entry : { NPC_BONE_PILE, NPC_MEAT_PILE, NPC_MUSHROOM_PILE })
        {
            if (_usedPiles.contains(entry))
                continue;
            Creature* pile = me->FindNearestCreature(entry, 300.0f);
            if (pile && (!best || me->GetExactDist(pile) < me->GetExactDist(best)))
                best = pile;
        }
        ++_measuresStarted;
        if (!best)
            return false;

        TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger walks to pile {} ({} yd) at {}% health", best->GetEntry(), me->GetExactDist(best), me->GetHealthPct());
        _usedPiles.insert(best->GetEntry());
        _lastPileEntry = best->GetEntry();
        _movingToPile = true;
        _atPile = false;
        _castTries = 0;
        _moveTimer = 0;
        switch (best->GetEntry())
        {
            case NPC_BONE_PILE: _pilePos = BonePileSpot; break;
            case NPC_MEAT_PILE: _pilePos = MeatPileSpot; break;
            default: _pilePos = MushroomPileSpot; break;
        }
        _holdMs = 0;
        _pilePos = LeapTo(POINT_PILE, _pilePos, best->GetEntry() == NPC_BONE_PILE ? "the Bone Pile" : best->GetEntry() == NPC_MEAT_PILE ? "the Meat Pile" : "the Mushroom Pile");
        return true;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        UpdateEnergy(diff);
        TracePosition(diff);

        // Spoiled Supplies is instant: a full bar casts it whenever no other cast runs, a walk to a pile included.
        if (_suppliesDue && !me->HasUnitState(UNIT_STATE_CASTING))
            CastSpoiledSupplies();

        if (_movingToPile)
        {
            // A leap that does not land still ends in the cast after 20 s.
            _moveTimer += diff;
            if (!_atPile && (me->GetExactDist2d(_pilePos) < LeapMinDistance || _moveTimer > 20000))
                ArriveAtPile();
            else if (_atPile && !me->isMoving() && !me->HasUnitState(UNIT_STATE_CASTING))
                CastResourcefulMeasures();
            return;
        }

        // The slam is cast from the slam spot: the leap lands first.
        if (_slamLeap)
        {
            _moveTimer += diff;
            if (!_slamLanded && _moveTimer <= 5000)
                return;
            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
            _slamLeap = false;
            CastSlam();
            return;
        }

        UpdateHold(diff);
        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        if (_measuresStarted < _measuresCrossed && StartResourcefulMeasures())
            return;

        switch (events.ExecuteEvent())
        {
            case EVENT_RAVENOUS_BELLOW:
                TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger casts {} ({})", _bellowSpell == SPELL_RAVENOUS_BELLOW ? "Ravenous Bellow" : "Hearty Bellow", _bellowSpell);
                LogEventCast("Bellow", _bellowSpell, DoCastSelf(_bellowSpell));
                events.Repeat(AbilityRepeat);
                break;
            case EVENT_EARTHSHATTER_SLAM:
                events.Repeat(AbilityRepeat);
                if (me->GetExactDist2d(SlamSpot) > LeapMinDistance)
                {
                    _slamLeap = true;
                    _slamLanded = false;
                    _moveTimer = 0;
                    _holdMs = 0;
                    LeapTo(POINT_SLAM_SPOT, SlamSpot, "the slam spot");
                    return;
                }
                CastSlam();
                return;
            default:
                break;
        }

        DoMeleeAttackIfReady();
    }

    void CastSlam()
    {
        HoldAfterLanding();
        TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger casts {} ({})", _slamSpell == SPELL_EARTHSHATTER_SLAM ? "Earthshatter Slam" : "Bonespike Slam", _slamSpell);
        LogEventCast("Slam", _slamSpell, DoCastVictim(_slamSpell));
    }

private:
    uint32 _energy = 0;
    uint32 _energyMs = 0;
    bool _suppliesDue = false;
    uint32 _measuresCrossed = 0;
    uint32 _measuresStarted = 0;
    bool _movingToPile = false;
    bool _atPile = false;
    uint32 _castTries = 0;
    uint32 _moveTimer = 0;
    bool _slamLeap = false;
    bool _slamLanded = false;
    uint32 _holdMs = 0;
    uint32 _traceMs = 0;
    Position _pilePos;
    uint32 _lastPileEntry = 0;
    std::set<uint32> _usedPiles;
    uint32 _bellowSpell = SPELL_RAVENOUS_BELLOW;
    uint32 _slamSpell = SPELL_EARTHSHATTER_SLAM;
};

// 1234233 - Spoiled Supplies
// The periodic-trigger effect names no spell: each of the six ticks (1100 ms) throws Spoiled Supplies at random players, two on
// an odd tick and one on an even tick (nine hits a channel, the Mythic+ logs' 1.3-1.5, 2.0-2.4, 3.5-3.7, 3.9-4.5, 5.7-5.9 and
// 6.1-7.1 s after the cast), and a Rotten Mushroom at a spot near a random player on every tick, two with Overflowing Supplies
// (the logs' Toxic Spores applications: 6 a channel, 12 once the Mushroom Pile empowered the boss).
class spell_hoardmonger_spoiled_supplies : public AuraScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SPOILED_SUPPLIES_THROW, SPELL_ROTTEN_MUSHROOM, SPELL_OVERFLOWING_SUPPLIES });
    }

    void HandlePeriodic(AuraEffect const* aurEff)
    {
        PreventDefaultAction();

        Creature* boss = GetTarget()->ToCreature();
        if (!boss || !boss->IsAIEnabled())
            return;

        bool const oddTick = aurEff->GetTickNumber() & 1;
        std::list<Unit*> targets;
        boss->AI()->SelectTargetList(targets, oddTick ? 2 : 1, SelectTargetMethod::Random, 0, 100.0f, true, true);
        if (targets.empty())
            return;

        for (Unit* const target : targets)
            boss->CastSpell(target, SPELL_SPOILED_SUPPLIES_THROW, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });

        uint32 const mushrooms = boss->HasAura(SPELL_OVERFLOWING_SUPPLIES) ? 2 : 1;
        for (uint32 i = 0; i < mushrooms; ++i)
        {
            // The mushroom lands 6-12 yd from a random player, not under it: a player has to walk onto it.
            Unit* spot = boss->AI()->SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true, true);
            if (spot)
            {
                float angle = frand(0.0f, 2.0f * float(M_PI));
                float distance = frand(6.0f, 12.0f);
                float x = spot->GetPositionX() + distance * std::cos(angle);
                float y = spot->GetPositionY() + distance * std::sin(angle);
                float z = spot->GetPositionZ();
                boss->UpdateGroundPositionZ(x, y, z);
                boss->CastSpell(Position(x, y, z), SPELL_ROTTEN_MUSHROOM, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .TriggeringAura = aurEff
                });
            }
        }
    }

    void Register() override
    {
        OnEffectPeriodic += AuraEffectPeriodicFn(spell_hoardmonger_spoiled_supplies::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
    }
};

// 1245593 - Putrid Burst: every player the burst reaches gets Toxic Spores (dummy effect).
class spell_hoardmonger_putrid_burst : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TOXIC_SPORES });
    }

    void HandleSpores(SpellEffIndex /*effIndex*/) const
    {
        if (Unit* target = GetHitUnit())
            GetCaster()->CastSpell(target, SPELL_TOXIC_SPORES, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringSpell = GetSpell()
            });
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_hoardmonger_putrid_burst::HandleSpores, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 1235129 - Bonespike Slam: the dummy effect plants Bonespike areatriggers along the cone.
class spell_hoardmonger_bonespike_slam : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BONESPIKE });
    }

    void HandleSpikes(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        TC_LOG_DEBUG("spells.cast.hoardmonger", "Bonespike Slam plants Bonespike areatriggers (1235192) along the cone");
        for (float distance : { 5.0f, 8.0f, 12.0f, 16.0f, 20.0f, 26.0f })
        {
            for (float angle : { -0.35f, 0.0f, 0.35f })
            {
                Position pos = caster->GetPosition();
                pos.RelocateOffset(Position(distance * std::cos(angle), distance * std::sin(angle), 0.0f, 0.0f));
                caster->CastSpell(pos, SPELL_BONESPIKE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .TriggeringSpell = GetSpell()
                });
            }
        }
    }

    void Register() override
    {
        OnEffectHit += SpellEffectFn(spell_hoardmonger_bonespike_slam::HandleSpikes, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 37715 - Rotten Mushroom: a player stepping on it gets Toxic Spores and destroys it; one nobody touches bursts when its
// 12 s duration ends (Putrid Burst).
struct at_hoardmonger_rotten_mushroom : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (_consumed || !unit->IsPlayer() || !unit->IsAlive())
            return;

        Unit* caster = at->GetCaster();
        if (!caster)
            return;

        _consumed = true;
        TC_LOG_INFO("scripts.nalorakk", "[{}] The Hoardmonger {} instance {}: Rotten Mushroom {} stepped on by {} after {} ms: Toxic Spores (1234846)",
            GameTime::GetGameTimeMS(), caster->GetGUID().ToString(), caster->GetInstanceId(), at->GetGUID().GetCounter(), unit->GetName(),
            at->GetTimeSinceCreated());
        caster->CastSpell(unit, SPELL_TOXIC_SPORES, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
        BotSoakOrders::NoteCastLanded(at, at->GetGUID(), SPELL_ROTTEN_MUSHROOM, { unit->GetGUID() });
        DespawnHelper();
        at->Remove();
    }

    void OnRemove() override
    {
        if (_consumed)
            return;

        _consumed = true;
        DespawnHelper();
        // A mushroom removed with the fight over (the boss dead or evading) does not burst.
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsAlive() || !caster->IsInCombat())
            return;

        TC_LOG_INFO("scripts.nalorakk", "[{}] The Hoardmonger {} instance {}: Rotten Mushroom {} at ({:.1f}, {:.1f}) untouched for {} ms bursts: Putrid Burst (1245593)",
            GameTime::GetGameTimeMS(), caster->GetGUID().ToString(), caster->GetInstanceId(), at->GetGUID().GetCounter(), at->GetPositionX(),
            at->GetPositionY(), at->GetTimeSinceCreated());
        BotSoakOrders::NoteCastLanded(at, at->GetGUID(), SPELL_ROTTEN_MUSHROOM, {});
        caster->CastSpell(at->GetPosition(), SPELL_PUTRID_BURST, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

private:
    void DespawnHelper() const
    {
        if (Creature* helper = at->FindNearestCreature(NPC_PATH_HELPER, 1.5f))
            helper->DespawnOrUnsummon();
    }

    bool _consumed = false;
};

// 37759 - Bonespike: a unit standing in it gets Bonespiked.
struct at_hoardmonger_bonespike : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (!unit->IsPlayer())
            return;

        Unit* caster = at->GetCaster();
        if (!caster || unit->HasAura(SPELL_BONESPIKED))
            return;

        TC_LOG_DEBUG("spells.cast.hoardmonger", "Bonespike entered by {}: Bonespiked (1235405)", unit->GetName());
        caster->CastSpell(unit, SPELL_BONESPIKED, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
    }

    // Bonespiked has no duration: it lasts while the unit stays in the spike.
    void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
    {
        if (unit->HasAura(SPELL_BONESPIKED))
            unit->RemoveAurasDueToSpell(SPELL_BONESPIKED);
    }
};

void AddSC_boss_the_hoardmonger()
{
    RegisterDenOfNalorakkCreatureAI(boss_the_hoardmonger);

    RegisterSpellScript(spell_hoardmonger_spoiled_supplies);
    RegisterSpellScript(spell_hoardmonger_putrid_burst);
    RegisterSpellScript(spell_hoardmonger_bonespike_slam);
    RegisterAreaTriggerAI(at_hoardmonger_rotten_mushroom);
    RegisterAreaTriggerAI(at_hoardmonger_bonespike);
}
