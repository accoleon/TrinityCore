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
#include "PathGenerator.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "den_of_nalorakk.h"
#include "enemy_recast.h"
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
    SPELL_RESOURCEFUL_MEASURES_TOKENS = 1309912, // its points are the health marks
    SPELL_RESOURCEFUL_MEASURES_MEAT = 1235072,
    SPELL_RESOURCEFUL_MEASURES_BONE = 1235075,
    SPELL_RESOURCEFUL_MEASURES_MUSHROOM = 1235076,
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
    EVENT_RAVENOUS_BELLOW = 2,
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
// How far off a player the slam goes at may stand (the range of its spell).
static constexpr float SlamRange = 50.0f;
// After a landing the boss waits at the spot for its target to come into melee reach (the logs keep it on the spot while
// the tank walks over); it follows only if the target has not come after this long.
static constexpr Milliseconds LandingHoldMax = 6s;
// The boss's position is logged this often while engaged (the move cadence reading).
static constexpr Milliseconds PositionTraceInterval = 2s;

// Health percentages at which Resourceful Measures is cast (DB2 spell 1309912 points 90/70/40).
static constexpr std::array<float, 3> MeasuresHealthPct = { 90.0f, 70.0f, 40.0f };

// One cycle from the Mythic+ Warcraft Logs fights: Spoiled Supplies starts it, the bellow's cast begins 15.8 s and the slam's cast
// 27.5 s after it, the next Spoiled Supplies comes at 40.1 s. An ability that waits (a cast, a pile) comes late and leaves the cycle
// where it is; Spoiled Supplies that waits starts the next cycle late, and the bellow and the slam move with it. The pull starts
// inside a cycle: the first bellow begins 6 s and the first Spoiled Supplies comes 30.3 s in. The energy bar stays empty all fight.
static constexpr Milliseconds CycleLength = 40100ms;
static constexpr Milliseconds CycleOpening = 9800ms;
static constexpr Milliseconds BellowAt = 15800ms;
static constexpr Milliseconds SlamAt = 27500ms;
// An ability that comes due while a cast, a leap or a pile holds the boss is looked at again this long after, as often as it takes: in
// the logs a held Spoiled Supplies, bellow or slam comes one to four of these steps after its place in the cycle.
static constexpr Milliseconds RetryStep = Milliseconds(DenOfNalorakkRecast::STEP_MS);
// The boss looks for a crossed health mark as often, and at once when a cast ends. The pile's cast begins MeasuresLead after the look
// that found it, the leap included; he stands and does not strike from the look on.
static constexpr Milliseconds MeasuresLead = 1300ms;
// No pile until this long after Spoiled Supplies: a mark crossed before then has its pile's cast 12.25 s after the Supplies.
static constexpr Milliseconds MeasuresAfterSupplies = 10950ms;
// After Resourceful Measures the boss begins nothing for this long: the next cast begins 3.55 s after the pile's cast began, at the
// earliest. The leap to the slam spot may start in the last LeapInRecovery of it, the first swing comes in the last SwingInRecovery.
static constexpr Milliseconds MeasuresRecovery = 2550ms;
static constexpr Milliseconds LeapInRecovery = 900ms;
static constexpr Milliseconds SwingInRecovery = 150ms;

// Spoiled Supplies ticks six times, 1100 ms apart; the first, third and fifth tick each throw at three different players
// (the Mythic+ logs: up to three hits 1.1, 3.3 and 5.5 s after the cast, never two of a wave on one player).
static constexpr Milliseconds SuppliesTick = 1100ms;
static constexpr uint32 SuppliesTicks = 6;
static constexpr uint32 SuppliesWaveTargets = 3;
// The boss stays where it cast Spoiled Supplies for 10 s, past the channel's end, wherever its target walks (its positions in the
// Mythic+ logs). It strikes nobody for the first SuppliesNoSwing of them, a target in reach or not.
static constexpr Milliseconds SuppliesStand = 10s;
static constexpr Milliseconds SuppliesNoSwing = 9710ms;
static constexpr bool IsSuppliesWaveTick(uint32 tick) { return tick % 2 == 1; }

// The Rotten Mushrooms fall anywhere in the room, evenly over a disk round its middle (the slam spot), wherever the party and the
// boss stand: in the logs a touch lies 7, 18 and 29 yd from it (10, 50 and 90 percent of them) and as far from it with the boss 21 yd off.
static constexpr float MushroomRoomRadius = 31.0f;
static constexpr uint32 MushroomSpotTries = 6;

// Bonespike Slam's spikes stand all over the slam's 120 degree cone, about 5.5 yd apart and out to 34 yd: every Bonespiked hit in the
// logs lies in it. They stand on rings, each spike moved by up to BonespikeJitter along the ring and across it.
static constexpr float BonespikeHalfCone = float(M_PI) / 3.0f;
static constexpr float BonespikeFirstRing = 3.5f;
static constexpr float BonespikeSpacing = 5.5f;
static constexpr uint32 BonespikeRings = 6;
static constexpr float BonespikeJitter = 1.6f;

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
        _cycleMs = 0;
        _recoveryMs = 0;
        _suppliesWaitMs = 0;
        _pileLookMs = 0;
        _leapWaitMs = 0;
        me->SetCanMelee(true);
        _swings = Swings::Held;
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        _measuresCrossed = 0;
        _measuresStarted = 0;
        _movingToPile = false;
        _atPile = false;
        _slamLeap = false;
        _slamLanded = false;
        _holdMs = 0;
        _standMs = 0;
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
            }, HoardmongerRoarTime);
        }, HoardmongerRiseTime);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        _cycleMs = uint32(CycleOpening.count());
        _recoveryMs = 0;
        events.ScheduleEvent(EVENT_RAVENOUS_BELLOW, BellowAt - CycleOpening);
        events.ScheduleEvent(EVENT_EARTHSHATTER_SLAM, SlamAt - LeapMaxTime - CycleOpening);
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

    // How long the leap from here to \a spot takes.
    Milliseconds LeapTime(Position const& spot) const
    {
        return std::clamp(Milliseconds(int64(me->GetExactDist2d(spot) * LeapMsPerYard)), LeapMinTime, LeapMaxTime);
    }

    // A leap of about a second to a fixed spot (a pile, the slam spot), with its INFO line.
    Position LeapTo(uint32 pointId, Position const& spot, char const* what)
    {
        Position dest = spot;
        float z = spot.GetPositionZ() + 2.0f;
        me->UpdateGroundPositionZ(dest.GetPositionX(), dest.GetPositionY(), z);
        dest.m_positionZ = z;
        float const distance = me->GetExactDist2d(dest);
        Milliseconds const time = LeapTime(dest);
        TC_LOG_INFO("scripts.nalorakk", "[{}] The Hoardmonger {} instance {}: leaps to {} {:.1f} yd from ({:.1f}, {:.1f}) in {} ms",
            GameTime::GetGameTimeMS(), me->GetGUID().ToString(), me->GetInstanceId(), what, distance, me->GetPositionX(), me->GetPositionY(),
            time.count());
        _standMs = 0;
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
            // AttackStart starts no movement at a target already attacked (HoldAfterLanding attacks it).
            _holdMs = 0;
            if (victim)
                me->StartDefaultCombatMovement(victim);
            return;
        }
        _holdMs -= diff;
    }

    // After Spoiled Supplies: no chase until the stand is over, or a leap ended it.
    void UpdateStand(uint32 diff)
    {
        if (!_standMs)
            return;
        if (diff < _standMs)
        {
            _standMs -= diff;
            return;
        }
        _standMs = 0;
        if (Unit* victim = me->GetVictim())
            me->StartDefaultCombatMovement(victim);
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

    // The time from now to \a at of the next cycle; the next Spoiled Supplies sets it again.
    Milliseconds UntilNextCycle(Milliseconds at) const { return at + CycleLength - Milliseconds(_cycleMs); }

    // Whether nothing can begin now: a cast, a leap to the slam spot or a pile, with the leap to it and the pause after it down to
    // \a recoveryLeft of its end.
    bool IsBusy(Milliseconds recoveryLeft = 0ms) const
    {
        return _movingToPile || _slamLeap || _recoveryMs > uint32(recoveryLeft.count()) || me->HasUnitState(UNIT_STATE_CASTING);
    }

    uint32 GetEventSpell(uint32 eventId) const override { return eventId == EVENT_RAVENOUS_BELLOW ? _bellowSpell : 0; }

    // Spoiled Supplies comes at the end of the cycle; past it, it waits only for the cast in progress or a pile. Its damage is
    // the throws': each wave still to come is declared, of the channel running and of the next cast.
    void GetUpcomingCasts(std::vector<UpcomingCast>& out) const override
    {
        if (!me->IsEngaged())
            return;
        UpcomingCast cast;
        cast.SpellId = SPELL_SPOILED_SUPPLIES;
        cast.Due = std::max({ CycleLength - Milliseconds(_cycleMs), Milliseconds(_recoveryMs), Milliseconds(_suppliesWaitMs) });
        cast.Kind = Target::Self;
        out.push_back(cast);

        // The slam's event starts the leap to the slam spot; the cast begins when the leap's time is over.
        if (_slamLeap || events.HasEventScheduled(EVENT_EARTHSHATTER_SLAM))
        {
            UpcomingCast slam;
            slam.SpellId = _slamSpell;
            slam.Due = LeapMaxTime + (_slamLeap ? -Milliseconds(_moveTimer) : events.GetTimeUntilEvent(EVENT_EARTHSHATTER_SLAM));
            slam.Due = std::max<Milliseconds>(0ms, slam.Due);
            slam.Kind = Target::Random;
            slam.From = SlamSpot;
            out.push_back(slam);
        }

        // A crossed health mark's pile that he has not turned to yet: he takes the one nearest to him then. Its own spell is not known before.
        if (_measuresStarted < _measuresCrossed)
        {
            UpcomingCast pile;
            pile.SpellId = SPELL_RESOURCEFUL_MEASURES_TOKENS;
            pile.Due = MeasuresLead + std::max({ MeasuresAfterSupplies - Milliseconds(_cycleMs), Milliseconds(_recoveryMs), 0ms });
            pile.Kind = Target::Self;
            out.push_back(pile);
        }

        auto const declareWaves = [&out](uint32 ticksDone, Milliseconds nextTick)
        {
            for (uint32 tick = ticksDone + 1; tick <= SuppliesTicks; ++tick, nextTick += SuppliesTick)
            {
                if (!IsSuppliesWaveTick(tick))
                    continue;
                UpcomingCast wave;
                wave.SpellId = SPELL_SPOILED_SUPPLIES_THROW;
                wave.Due = std::max<Milliseconds>(0ms, nextTick);
                wave.Kind = Target::Random;
                wave.Targets = SuppliesWaveTargets;
                wave.Every = CycleLength;
                wave.DuringCasts = true;
                out.push_back(wave);
            }
        };
        declareWaves(0, cast.Due + SuppliesTick);
        if (AuraEffect const* running = me->GetAuraEffect(SPELL_SPOILED_SUPPLIES, EFFECT_0))
            declareWaves(running->GetTickNumber(), Milliseconds(running->GetPeriod() - running->GetPeriodicTimer()));
    }

    void UpdateSpoiledSupplies(uint32 diff)
    {
        if (_cycleMs < uint32(CycleLength.count()))
            return;
        _suppliesWaitMs -= std::min(_suppliesWaitMs, diff);
        if (_suppliesWaitMs)
            return;
        if (IsBusy())
            _suppliesWaitMs = uint32(RetryStep.count());
        else
            CastSpoiledSupplies();
    }

    // A refused cast (a stun) is tried again on the next update; only the cast that starts is logged.
    void CastSpoiledSupplies()
    {
        SpellCastResult const result = DoCastSelf(SPELL_SPOILED_SUPPLIES);
        if (result != SPELL_CAST_OK)
            return;
        LogEventCast("Spoiled Supplies", SPELL_SPOILED_SUPPLIES, result);
        _cycleMs = 0;
        _holdMs = 0;
        _standMs = uint32(SuppliesStand.count());
        me->GetMotionMaster()->Clear();
        me->StopMoving();
        events.RescheduleEvent(EVENT_RAVENOUS_BELLOW, BellowAt);
        events.RescheduleEvent(EVENT_EARTHSHATTER_SLAM, SlamAt - LeapMaxTime);
    }

    // The cycle advances with time, whatever the boss is doing, up to its length.
    void UpdateCycle(uint32 diff)
    {
        _cycleMs = std::min<uint32>(_cycleMs + diff, uint32(CycleLength.count()));
        _recoveryMs -= std::min(_recoveryMs, diff);
    }

    // Each ability event's SpellCastResult with the boss's stun state, at INFO on scripts.nalorakk.
    void LogEventCast(char const* name, uint32 spellId, SpellCastResult result) const
    {
        TC_LOG_INFO("scripts.nalorakk", "[{}] The Hoardmonger {} instance {}: event {} spell {} result {} | stunned {} casting {}",
            GameTime::GetGameTimeMS(), me->GetGUID().ToString(), me->GetInstanceId(), name, spellId, uint32(result),
            me->HasUnitState(UNIT_STATE_STUNNED) ? 1 : 0, me->HasUnitState(UNIT_STATE_CASTING) ? 1 : 0);
    }

    // Each pile has a Resourceful Measures of its own; the three do the same.
    static constexpr uint32 MeasuresSpell(uint32 pileEntry)
    {
        switch (pileEntry)
        {
            case NPC_BONE_PILE: return SPELL_RESOURCEFUL_MEASURES_BONE;
            case NPC_MUSHROOM_PILE: return SPELL_RESOURCEFUL_MEASURES_MUSHROOM;
            default: return SPELL_RESOURCEFUL_MEASURES_MEAT;
        }
    }

    static constexpr bool IsMeasuresSpell(uint32 spellId)
    {
        return spellId == SPELL_RESOURCEFUL_MEASURES_MEAT || spellId == SPELL_RESOURCEFUL_MEASURES_BONE || spellId == SPELL_RESOURCEFUL_MEASURES_MUSHROOM;
    }

    void CastResourcefulMeasures()
    {
        uint32 const spellId = MeasuresSpell(_lastPileEntry);
        SpellCastResult result = DoCastSelf(spellId);
        TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger casts Resourceful Measures ({}) at pile {} ({}% health): result {}", spellId, _lastPileEntry, me->GetHealthPct(), uint32(result));
        LogEventCast("Resourceful Measures", spellId, result);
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
        if (IsMeasuresSpell(spell->Id))
            ApplyEmpowerment();
    }

    // Resourceful Measures is interruptible (SpellInterrupts InterruptFlags 41): a kicked cast gives no empowerment, and
    // the boss, whose movement stopped at the pile, goes back to its target.
    void OnSpellFailed(SpellInfo const* spell) override
    {
        if (!IsMeasuresSpell(spell->Id))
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

        // The empowered ability keeps its place in the cycle (the logs' empowered slam and bellow come on the cycle, not after the pile).
        _recoveryMs = uint32(MeasuresRecovery.count());
        HoldAfterLanding();
    }

    void StartResourcefulMeasures()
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
            return;

        TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger turns to pile {} ({} yd) at {}% health", best->GetEntry(), me->GetExactDist(best), me->GetHealthPct());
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
        _standMs = 0;
        _leapWaitMs = uint32((MeasuresLead - LeapTime(_pilePos)).count());
        me->GetMotionMaster()->Clear();
        me->StopMoving();
    }

    // The look for a crossed health mark.
    void UpdatePileLook(uint32 diff)
    {
        // A held look comes at once when its hold ends.
        if (IsBusy() || _cycleMs < uint32(MeasuresAfterSupplies.count()))
        {
            _pileLookMs = 0;
            return;
        }
        _pileLookMs -= std::min(_pileLookMs, diff);
        if (_pileLookMs)
            return;
        _pileLookMs = uint32(RetryStep.count());
        if (_measuresStarted < _measuresCrossed)
            StartResourcefulMeasures();
    }

    // The way to the pile: the wait before the leap, the leap, the cast on landing.
    void UpdatePile(uint32 diff)
    {
        if (_leapWaitMs)
        {
            _leapWaitMs -= std::min(_leapWaitMs, diff);
            if (!_leapWaitMs)
                _pilePos = LeapTo(POINT_PILE, _pilePos, _lastPileEntry == NPC_BONE_PILE ? "the Bone Pile" : _lastPileEntry == NPC_MEAT_PILE ? "the Meat Pile" : "the Mushroom Pile");
            return;
        }
        // A leap that does not land still ends in the cast after 20 s.
        _moveTimer += diff;
        if (!_atPile && (me->GetExactDist2d(_pilePos) < LeapMinDistance || _moveTimer > 20000))
            ArriveAtPile();
        else if (_atPile && !me->isMoving() && !me->HasUnitState(UNIT_STATE_CASTING))
            CastResourcefulMeasures();
    }

    // The slam is cast from the slam spot at its moment in the cycle: he fights on until the leap that lands him there in time.
    void UpdateSlamLeap(uint32 diff)
    {
        _moveTimer += diff;
        if (_leapWaitMs)
        {
            _leapWaitMs -= std::min(_leapWaitMs, diff);
            if (!_leapWaitMs && me->GetExactDist2d(SlamSpot) <= LeapMinDistance)
                _slamLanded = true;
            else if (!_leapWaitMs)
            {
                _holdMs = 0;
                LeapTo(POINT_SLAM_SPOT, SlamSpot, "the slam spot");
            }
            return;
        }
        if (_moveTimer < uint32(LeapMaxTime.count()) || (!_slamLanded && _moveTimer <= 5000))
            return;
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;
        _slamLeap = false;
        CastSlam();
    }

    // The bellow and the slam, each at its place in the cycle.
    void UpdateAbilities()
    {
        while (uint32 eventId = events.ExecuteEvent())
        {
            if (IsBusy(eventId == EVENT_EARTHSHATTER_SLAM ? LeapInRecovery : 0ms))
            {
                events.ScheduleEvent(eventId, RetryStep);
                continue;
            }
            switch (eventId)
            {
                case EVENT_RAVENOUS_BELLOW:
                    TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger casts {} ({})", _bellowSpell == SPELL_RAVENOUS_BELLOW ? "Ravenous Bellow" : "Hearty Bellow", _bellowSpell);
                    LogEventCast("Bellow", _bellowSpell, DoCastSelf(_bellowSpell));
                    events.ScheduleEvent(EVENT_RAVENOUS_BELLOW, UntilNextCycle(BellowAt));
                    break;
                case EVENT_EARTHSHATTER_SLAM:
                    events.ScheduleEvent(EVENT_EARTHSHATTER_SLAM, UntilNextCycle(SlamAt - LeapMaxTime));
                    _slamLeap = true;
                    _slamLanded = false;
                    _moveTimer = 0;
                    _leapWaitMs = std::max<uint32>(1, uint32((LeapMaxTime - LeapTime(SlamSpot)).count()));
                    break;
                default:
                    break;
            }
        }
    }

    // His hands swing half a swing apart. After a bellow, a slam or the Supplies' channel the off hand strikes first, half a swing after
    // its end; after a hold (Spoiled Supplies, a pile) the main hand strikes at once.
    void UpdateSwings()
    {
        if (me->HasUnitState(UNIT_STATE_CASTING))
        {
            _swings = Swings::AfterCast;
            return;
        }
        bool const held = _movingToPile || _recoveryMs > uint32(SwingInRecovery.count()) || _cycleMs < uint32(SuppliesNoSwing.count());
        if (held)
        {
            if (_swings != Swings::Held)
                me->SetCanMelee(false);
            _swings = Swings::Held;
            return;
        }
        if (_swings == Swings::Running)
            return;
        me->SetCanMelee(true);
        me->resetAttackTimer(BASE_ATTACK);
        me->setAttackTimer(OFF_ATTACK, me->getAttackTimer(BASE_ATTACK) / 2);
        if (_swings == Swings::Held)
            me->setAttackTimer(BASE_ATTACK, 0);
        _swings = Swings::Running;
    }

    void UpdateAI(uint32 diff) override
    {
        if (!UpdateVictim())
            return;

        UpdateCycle(diff);
        events.Update(diff);
        TracePosition(diff);

        UpdatePileLook(diff);
        UpdateSpoiledSupplies(diff);
        UpdateAbilities();
        UpdateSwings();

        if (_movingToPile)
            UpdatePile(diff);
        else if (_slamLeap)
            UpdateSlamLeap(diff);
        else
        {
            UpdateHold(diff);
            UpdateStand(diff);
        }
    }

    // The slam goes at a random player other than his target (the Mythic+ logs: at any of the four others, never at the tank), and the
    // direction taken as the cast begins is the one it strikes in, wherever that player walks.
    void CastSlam()
    {
        HoldAfterLanding();
        Unit* aim = SelectTarget(SelectTargetMethod::Random, 0, [this](Unit const* unit)
            { return unit->IsPlayer() && unit != me->GetVictim() && me->IsWithinCombatRange(unit, SlamRange) && me->IsWithinLOSInMap(unit); });
        if (!aim)
            aim = me->GetVictim();
        // The spell takes no unit target and drops the one it is cast at, so the cast does not turn him. This turn is over at once: a boss
        // still turning counts as moving, which ends a cast.
        if (aim)
        {
            me->SetFacingToPoint(aim->GetPosition());
            me->SetInFront(aim);
        }
        TC_LOG_DEBUG("spells.cast.hoardmonger", "The Hoardmonger casts {} ({})", _slamSpell == SPELL_EARTHSHATTER_SLAM ? "Earthshatter Slam" : "Bonespike Slam", _slamSpell);
        LogEventCast("Slam", _slamSpell, DoCast(aim, _slamSpell));
    }

private:
    enum class Swings : uint8
    {
        Running,
        AfterCast,
        Held
    };

    uint32 _cycleMs = 0;            // since the last Spoiled Supplies
    uint32 _recoveryMs = 0;         // of the pause after a pile
    uint32 _suppliesWaitMs = 0;     // until a held Spoiled Supplies is looked at again
    uint32 _pileLookMs = 0;         // until the next look for a crossed health mark
    uint32 _leapWaitMs = 0;         // until the leap to a pile or to the slam spot starts
    Swings _swings = Swings::Held;
    uint32 _measuresCrossed = 0;
    uint32 _measuresStarted = 0;
    bool _movingToPile = false;
    bool _atPile = false;
    uint32 _castTries = 0;
    uint32 _moveTimer = 0;
    bool _slamLeap = false;
    bool _slamLanded = false;
    uint32 _holdMs = 0;
    uint32 _standMs = 0;            // left of the stand after Spoiled Supplies
    uint32 _traceMs = 0;
    Position _pilePos;
    uint32 _lastPileEntry = 0;
    std::set<uint32> _usedPiles;
    uint32 _bellowSpell = SPELL_RAVENOUS_BELLOW;
    uint32 _slamSpell = SPELL_EARTHSHATTER_SLAM;
};

// 1234233 - Spoiled Supplies
// The periodic-trigger effect names no spell: every other of the six ticks (1100 ms) throws Spoiled Supplies at three different
// random players (nine hits a channel; a throw flies at 20 yd/s, so the far players of a wave are hit after the near ones),
// and every tick throws a Rotten Mushroom at a random spot of the room, two with Overflowing Supplies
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

        std::list<Unit*> targets;
        if (IsSuppliesWaveTick(aurEff->GetTickNumber()))
            boss->AI()->SelectTargetList(targets, SuppliesWaveTargets, SelectTargetMethod::Random, 0, 100.0f, true, true);

        for (Unit* const target : targets)
            boss->CastSpell(target, SPELL_SPOILED_SUPPLIES_THROW, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });

        uint32 const mushrooms = boss->HasAura(SPELL_OVERFLOWING_SUPPLIES) ? 2 : 1;
        for (uint32 i = 0; i < mushrooms; ++i)
        {
            Position spot;
            if (!FindMushroomSpot(boss, spot))
                continue;
            boss->CastSpell(spot, SPELL_ROTTEN_MUSHROOM, CastSpellExtraArgsInit{
                .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                .TriggeringAura = aurEff
            });
        }
    }

    // A spot of the room a player can walk to; false when none of the draws is one.
    static bool FindMushroomSpot(Creature* boss, Position& spot)
    {
        for (uint32 i = 0; i < MushroomSpotTries; ++i)
        {
            float const angle = frand(0.0f, 2.0f * float(M_PI));
            float const distance = MushroomRoomRadius * std::sqrt(frand(0.0f, 1.0f));
            float const x = SlamSpot.GetPositionX() + distance * std::cos(angle);
            float const y = SlamSpot.GetPositionY() + distance * std::sin(angle);
            float z = SlamSpot.GetPositionZ() + 2.0f;
            boss->UpdateGroundPositionZ(x, y, z);
            PathGenerator path(boss);
            if (!path.CalculatePath(x, y, z) || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_FARFROMPOLY)))
                continue;
            spot.Relocate(x, y, z);
            return true;
        }
        return false;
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

// 1235129 - Bonespike Slam: the dummy effect plants Bonespike areatriggers all over the cone.
class spell_hoardmonger_bonespike_slam : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_BONESPIKE });
    }

    void HandleSpikes(SpellEffIndex /*effIndex*/) const
    {
        Unit* caster = GetCaster();
        uint32 planted = 0;
        for (uint32 ring = 0; ring < BonespikeRings; ++ring)
        {
            float const ringRadius = BonespikeFirstRing + BonespikeSpacing * float(ring);
            uint32 const spikes = std::max<uint32>(1, uint32(std::lround(2.0f * BonespikeHalfCone * ringRadius / BonespikeSpacing)));
            for (uint32 i = 0; i < spikes; ++i)
            {
                float const distance = ringRadius + frand(-BonespikeJitter, BonespikeJitter);
                float const angle = std::clamp(BonespikeHalfCone * (2.0f * (float(i) + 0.5f) / float(spikes) - 1.0f)
                    + frand(-BonespikeJitter, BonespikeJitter) / ringRadius, -BonespikeHalfCone, BonespikeHalfCone);
                Position pos = caster->GetPosition();
                pos.RelocateOffset(Position(distance * std::cos(angle), distance * std::sin(angle), 0.0f, 0.0f));
                pos.m_positionZ += 2.0f;
                caster->UpdateGroundPositionZ(pos.GetPositionX(), pos.GetPositionY(), pos.m_positionZ);
                caster->CastSpell(pos, SPELL_BONESPIKE, CastSpellExtraArgsInit{
                    .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
                    .TriggeringSpell = GetSpell()
                });
                ++planted;
            }
        }
        TC_LOG_DEBUG("spells.cast.hoardmonger", "Bonespike Slam plants {} Bonespike areatriggers (1235192) in the cone", planted);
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
        unit->RemoveOwnedAura(SPELL_BONESPIKED);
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
