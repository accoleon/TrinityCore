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

#include "BotDungeonMgr.h"
#include "BotTurn.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotInstanceController.h"
#include "BotLfgMgr.h"
#include "BotRotationMgr.h"
#include "BotShelterOrders.h"
#include "BotTankOrders.h"
#include "GameTime.h"
#include "BotAIInternal.h"
#include "BotBoonOrders.h"
#include "BotDefensiveOrders.h"
#include "BotEncounterBoss.h"
#include "BotFloor.h"
#include "BotGroundCross.h"
#include "BotHazardCastAreas.h"
#include "BotFloorRules.h"
#include "BotHealerReach.h"
#include "BotPerf.h"
#include "BotPlaceOrders.h"
#include "BotPaceOrders.h"
#include "BotPullApproach.h"
#include "BotPullApproachOrders.h"
#include "BotSoakOrders.h"

namespace
{
    // A relaxed front-arc escape straight out reaches this far past the arc's clearance edge.
    constexpr float BOT_HAZARD_ARC_EXIT_YD = 1.0f;
    /// How long a stay in a cast area for a member's prison is remembered: longer than any such cast.
    constexpr uint32 PRISON_STAY_MEMORY_MS = 5000;
    // How long an escape spot the steering refused stays out of the pick, and how near another spot must be to count as it.
    constexpr uint32 BOT_HAZARD_BLOCKED_SPOT_MS = 10000;
    constexpr float BOT_HAZARD_BLOCKED_SPOT_YD = 1.5f;
    // For this long after a ground manoeuvre ends, the hazard it left starts a new one only
    // once the bot stands inside the effect's own radius - not at the trigger margin, which another mover
    // (the posture's chase) can cross by half a yard and back on every tick.
    constexpr uint32 BOT_HAZARD_REENTRY_HOLD_MS = 1000;
    // The group members an escape with no victim leans toward: those within this many yards of the bot.
    constexpr float BOT_HAZARD_TOWARD_GROUP_YD = 40.0f;
    // A sweep escape's spot offset per bot: this many radians and yards a step (`BotHazard::SweepQuery::SpreadRad`).
    constexpr float BOT_SWEEP_SPREAD_RAD = 0.07f;
    constexpr float BOT_SWEEP_SPREAD_YD = 3.0f;
    // The farthest an encounter walk crosses a lasting ground area on its straight way out of it rather than escaping back.
    constexpr float BOT_HAZARD_CROSS_MAX_YD = 20.0f;
    // An escape spot inside the area the fight is held in lies this far inside its edge.
    constexpr float BOT_HAZARD_AREA_RIM_YD = 1.0f;
    /// The arc before a creature that strikes another member in which a melee dealer's strikes are parried and its cleave lands.
    constexpr float BOT_HAZARD_FRONT_HALF_ARC = float(M_PI) / 3.0f;

    /// One refusal line per refused source - `escape_too_far` with a victim, `Combat.avoid.hazard what=no_spot`
    /// without one: a bot standing in a mechanic it must not (or cannot) leave says so once per streak.
    /// \a loggedBefore holds the sources refused on the previous tick (already logged), \a refusedNow
    /// collects this tick's; a source that stops being refused and is refused again logs again.
    void LogEscapeRefused(Player* bot, BotHazard::Hazard const& hazard, VictimHold const& hold, uint32 candidates,
        uint32 safe, std::set<std::pair<ObjectGuid, uint32>> const& loggedBefore, std::set<std::pair<ObjectGuid, uint32>>& refusedNow,
        SpotRejects const& rejects, uint32 relaxedSafe)
    {
        if (!hazard.Source)
            return;

        std::pair<ObjectGuid, uint32> const key{ hazard.Source->GetGUID(), hazard.Spot };
        bool const logged = loggedBefore.contains(key) || refusedNow.contains(key);
        refusedNow.insert(key);
        if (logged)
            return;

        std::string const source = BotHazard::GetSourceName(hazard);
        std::string const spell = BotHazard::GetSpellName(hazard.SpellId);

        // No victim to keep: no geometry-safe, reachable spot was found at all.
        if (!hold.Has)
        {
            BotEvent("Combat", "avoid", "hazard").Bot(bot).Str("what", "no_spot").Str("source", source).Str("spell", spell)
                .UInt("aura_spell_id", hazard.AuraSpellId).UInt("aura_trigger_spell_id", hazard.AuraTriggerSpellId).Real("radius", hazard.Radius).UInt("candidates", candidates).UInt("safe", safe).UInt("relaxed_safe", relaxedSafe)
            .UInt("rejected_move", rejects.Move).UInt("rejected_path", rejects.Path).UInt("cut_off", rejects.CutOff).UInt("rejected_long", rejects.Long).UInt("rejected_floor", rejects.Floor)
            .UInt("rejected_los", rejects.Los).UInt("rejected_late", rejects.Late)
            .UInt("rejected_liquid", rejects.Liquid).UInt("rejected_strike", rejects.Strike).Emit();
            return;
        }

        BotEvent("Combat", "spacing", "step_back").Bot(bot).Str("what", "escape_too_far").Str("target", hold.Victim->GetName())
            .UInt("entry", hold.Victim->GetEntry()).Str("source", source).Str("spell", spell).Real("radius", hazard.Radius)
            .Real("limit_yd", hold.Limit).Bool("in_melee", hold.InMelee).Str("chosen", "refused")
            .UInt("candidates", candidates).UInt("safe", safe).UInt("relaxed_safe", relaxedSafe)
            .UInt("rejected_move", rejects.Move).UInt("rejected_path", rejects.Path).UInt("cut_off", rejects.CutOff).UInt("rejected_long", rejects.Long).UInt("rejected_floor", rejects.Floor)
            .UInt("rejected_los", rejects.Los).UInt("rejected_late", rejects.Late).UInt("rejected_liquid", rejects.Liquid).UInt("rejected_strike", rejects.Strike).Bool("point", hazard.HasPoint).Real("bot_z", bot->GetPositionZ())
            .UInt("path_type", rejects.PathType).Real("path_x", rejects.PathX).Real("path_y", rejects.PathY).Real("path_z", rejects.PathZ)
            .Real("path_end_x", rejects.EndX).Real("path_end_y", rejects.EndY).Real("path_end_z", rejects.EndZ).Emit();
    }
}


bool BotAI::InBossEncounter(Player const* bot, Unit const* victim)
{
    if (Creature const* const creature = victim ? victim->ToCreature() : nullptr)
        if (creature->isWorldBoss() || BotDungeonDetail::IsEncounterBoss(creature))
            return true;
    InstanceScript const* const instance = bot->GetInstanceScript();
    return instance && instance->IsEncounterInProgress();
}

bool BotAI::ResolveBossArena(Player const* bot, Unit const* victim, float& x, float& y, float& radius)
{
    // The victim's row, else the row of what the party's tank fights (a healer holds no victim).
    // Few creatures have a row, so that is asked before who the tank is.
    auto const arenaOf = [&](Unit const* boss, Player const* tank)
    {
        Creature const* const creature = boss ? boss->ToCreature() : nullptr;
        if (!creature || !creature->IsAlive() || creature->GetMap() != bot->GetMap())
            return false;
        BotHazard::BossArenaRow const* const row = BotHazard::GetBossArena(creature->GetEntry());
        if (!row || (tank && !sBotLfgMgr->IsPartyTank(tank)) || !InBossEncounter(bot, creature))
            return false;
        if (row->HasCentre)
        {
            x = row->X;
            y = row->Y;
        }
        else
        {
            x = creature->GetHomePosition().GetPositionX();
            y = creature->GetHomePosition().GetPositionY();
        }
        radius = row->Radius;
        return true;
    };
    if (arenaOf(victim, nullptr))
        return true;
    if (Group const* const group = bot->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource())
                if (member->IsInMap(bot) && arenaOf(member->GetVictim(), member))
                    return true;
    return false;
}

namespace
{
    /// Whether the channel \a spell takes its caster half its run speed or more (Eye Beam): moving does not break it, and it holds the caster all
    /// the same.
    bool SlowsItsCaster(SpellInfo const* spell)
    {
        constexpr float HELD_SLOW_PCT = -50.0f;
        return spell->IsChanneled() && std::ranges::any_of(spell->GetEffects(), [](SpellEffectInfo const& effect)
            { return effect.IsAura(SPELL_AURA_MOD_DECREASE_SPEED) && effect.TargetA.GetTarget() == TARGET_UNIT_CASTER && effect.CalcValue() <= HELD_SLOW_PCT; });
    }

    bool SlowedByChannel(Player const* bot)
    {
        Spell const* const channel = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        return channel && channel->getState() == SPELL_STATE_CHANNELING && SlowsItsCaster(channel->GetSpellInfo());
    }
}

bool BotAI::CastHoldsInPlace(Player const* bot, SpellInfo const* spell)
{
    if (bot && spell && SlowsItsCaster(spell))
        return true;
    if (!bot || !spell || bot->CanCastSpellWhileMoving(spell))
        return false;

    return (spell->CalcCastTime() > 0 && spell->InterruptFlags.HasFlag(SpellInterruptFlags::Movement))
        || (spell->IsChanneled() && !spell->IsMoveAllowedChannel());
}

bool BotAI::LeavesOnFoot(Player const* bot)
{
    constexpr uint32 PLACE_WALK_MS = 300;   // the walk is looked at every update
    BotAI const* const ai = bot ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    if (!ai || bot->HasUnitState(UNIT_STATE_ROOT))
        return false;
    // The encounter's walk (a cover, a gather, a stand) breaks a cast as it sets out, and sets out only in the update after its order.
    bool const encounterWalk = ai->_encounterMoveGen && bot->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == ai->_encounterMoveGen;
    return encounterWalk || ai->IsHazardEscaping() || (ai->_placeWalkMs && getMSTimeDiff(ai->_placeWalkMs, getMSTime()) < PLACE_WALK_MS);
}

bool BotAI::UpdateLiquidHazard(uint32 now)
{
    // The master hazard switch (`Bot.Avoid.Hazards`), as the quest and the combat layers read it.
    if (!sBotConfig->Avoid.Hazards)
        return false;
    if (!me->IsAlive() || !me->IsInWorld() || me->IsInFlight() || me->GetVehicle() || me->GetTransport()
        || me->IsBeingTeleported() || me->IsCharmed())
    {
        _liquidActive = false;
        return false;
    }

    constexpr uint32 LIQUID_EPISODE_MAX_MS = 12000;     // an episode still in the liquid by then re-chooses its spot
    constexpr uint32 LIQUID_OUT_HOLD_MS = 1500;         // out of the liquid this long (or at the spot) ends the episode
    constexpr float LIQUID_ARRIVE_YD = 1.5f;
    constexpr uint32 LIQUID_REFUSED_LOG_MS = 5000;

    // Every tick while the unit is in a liquid (IsInWater) or an episode runs, else every LIQUID_PROBE_MS: on a lava
    // surface the core's status flips between IN_WATER and WATER_WALK, so IsInWater alone misses frames.
    constexpr uint32 LIQUID_PROBE_MS = 250;
    BotHazard::LiquidContact contact;
    bool probe = me->IsInWater() || _liquidActive;
    if (!probe && getMSTimeDiff(_liquidProbeMs, now) >= LIQUID_PROBE_MS)
    {
        _liquidProbeMs = now;
        probe = true;
    }
    bool const inLiquid = probe && BotHazard::InHarmfulLiquid(me, contact);

    if (_liquidActive)
    {
        if (!inLiquid)
        {
            if (!_liquidOutMs)
                _liquidOutMs = now ? now : 1;
            bool const arrived = me->GetExactDist2d(_liquidX, _liquidY) <= LIQUID_ARRIVE_YD;
            if (arrived || getMSTimeDiff(_liquidOutMs, now) >= LIQUID_OUT_HOLD_MS)
            {
                _liquidActive = false;
                BotEvent("Hazard", "liquid", "clear").Bot(me).UInt("liquid", _liquidEntry).UInt("spell", _liquidSpell)
                    .Str("outcome", arrived ? "arrived" : "out").UInt("ms", getMSTimeDiff(_liquidStartMs, now))
                    .Real("spot_yd", me->GetExactDist2d(_liquidX, _liquidY)).Bool("combat", me->IsInCombat())
                    .Real("hp_pct", me->GetHealthPct()).Emit();
                return false;
            }
        }
        else
            _liquidOutMs = 0;

        // At the spot and still in the liquid (the spot read dry and is not): the episode ends and a new one chooses again.
        if (inLiquid && me->GetExactDist2d(_liquidX, _liquidY) <= LIQUID_ARRIVE_YD && me->movespline->Finalized())
        {
            BotEvent("Hazard", "liquid", "clear").Bot(me).UInt("liquid", _liquidEntry).UInt("spell", _liquidSpell)
                .Str("outcome", "arrived_in_liquid").UInt("ms", getMSTimeDiff(_liquidStartMs, now))
                .Real("spot_yd", me->GetExactDist2d(_liquidX, _liquidY)).Bool("combat", me->IsInCombat())
                .Real("hp_pct", me->GetHealthPct()).Emit();
            _liquidActive = false;
        }
        else if (inLiquid && getMSTimeDiff(_liquidStartMs, now) >= LIQUID_EPISODE_MAX_MS)
        {
            BotEvent("Hazard", "liquid", "clear").Bot(me).UInt("liquid", _liquidEntry).UInt("spell", _liquidSpell)
                .Str("outcome", "timeout").UInt("ms", getMSTimeDiff(_liquidStartMs, now))
                .Real("spot_yd", me->GetExactDist2d(_liquidX, _liquidY)).Bool("combat", me->IsInCombat())
                .Real("hp_pct", me->GetHealthPct()).Emit();
            _liquidActive = false;      // a new episode below chooses a spot from where the bot is now
        }
        else
        {
            if (me->HasUnitState(UNIT_STATE_CASTING))
                me->InterruptNonMeleeSpells(false);
            BotSteer::MoveTo(me, _liquidX, _liquidY, _liquidZ, "hazard_liquid");
            return true;
        }
    }

    if (!inLiquid)
        return false;

    // Where the bot was going (its running spline's end), so a bot crossing a strip of the liquid leaves it ahead.
    G3D::Vector3 destination;
    bool const hasDestination = !me->movespline->Finalized()
        && me->GetExactDist2d(me->movespline->FinalDestination().x, me->movespline->FinalDestination().y) > 3.0f;
    if (hasDestination)
        destination = me->movespline->FinalDestination();
    // A bot crossing the liquid on its own spline to a dry end (a walk with no dry way, BotTravelMgr's liquid crossing for a
    // bot that cannot fly) is let through: a step-out would turn it back, and the walk would lead it in again. The bot
    // steps out when it stands, casts or fights in the liquid, or when its spline ends in it.
    if (hasDestination && !me->IsInCombat() && !me->HasUnitState(UNIT_STATE_CASTING)
        && !BotHazard::GetLiquidContact(me, destination.x, destination.y, destination.z).Contact)
    {
        if (_liquidCrossSpline != me->movespline->GetId())
        {
            _liquidCrossSpline = me->movespline->GetId();
            BotEvent("Hazard", "liquid", "crossing").Bot(me).UInt("liquid", contact.Entry).UInt("spell", contact.SpellId)
                .Real("level", contact.Level).Real("dst_x", destination.x).Real("dst_y", destination.y).Real("dst_z", destination.z)
                .Real("dst_yd", me->GetExactDist2d(destination.x, destination.y)).UInt("spline_id", me->movespline->GetId())
                .Real("hp_pct", me->GetHealthPct()).Emit();
        }
        return false;
    }
    BotHazard::LiquidExit const exit = BotHazard::FindLiquidExit(me, hasDestination ? &destination : nullptr);
    if (!exit.Found)
    {
        if (!_liquidRefusedMs || getMSTimeDiff(_liquidRefusedMs, now) >= LIQUID_REFUSED_LOG_MS)
        {
            _liquidRefusedMs = now ? now : 1;
            BotEvent("Hazard", "liquid", "refused").Bot(me).UInt("liquid", contact.Entry).UInt("spell", contact.SpellId)
                .Real("level", contact.Level).UInt("tried", exit.Tried).UInt("no_floor", exit.NoFloor)
                .UInt("in_liquid", exit.InLiquid).UInt("no_walk", exit.NoWalk).Bool("combat", me->IsInCombat()).Emit();
        }
        return false;
    }

    _liquidActive = true;
    _liquidStartMs = now ? now : 1;
    _liquidOutMs = 0;
    _liquidEntry = contact.Entry;
    _liquidSpell = contact.SpellId;
    _liquidX = exit.X;
    _liquidY = exit.Y;
    _liquidZ = exit.Z;
    _liquidStartX = me->GetPositionX();
    _liquidStartY = me->GetPositionY();
    _liquidStartZ = me->GetPositionZ();

    uint32 cancelled = 0;
    if (me->HasUnitState(UNIT_STATE_CASTING))
    {
        Spell const* spell = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!spell)
            spell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        cancelled = spell ? spell->GetSpellInfo()->Id : 0u;
        me->InterruptNonMeleeSpells(false);
    }
    bool const chasing = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE;
    if (chasing)
        me->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);

    // The liquid spell's periodic as the core runs it on this bot (its period is the caster's - the bot's own - haste
    // scaled when the spell carries SPELL_ATTR5_SPELL_HASTE_AFFECTS_PERIODIC).
    int32 liquidPeriod = -1;
    if (contact.SpellId)
        if (Aura const* aura = me->GetAura(contact.SpellId))
            for (AuraEffect const* effect : aura->GetAuraEffects())
                if (effect && effect->IsPeriodic())
                    liquidPeriod = effect->GetPeriod();
    BotEvent("Hazard", "liquid", "step_out").Bot(me).UInt("liquid", contact.Entry).UInt("spell", contact.SpellId)
        .Real("level", contact.Level).Real("start_x", _liquidStartX).Real("start_y", _liquidStartY).Real("start_z", _liquidStartZ)
        .Real("spot_x", exit.X).Real("spot_y", exit.Y).Real("spot_z", exit.Z).Real("walk_yd", exit.Walk).UInt("tried", exit.Tried)
        .UInt("in_liquid", exit.InLiquid).UInt("no_walk", exit.NoWalk).Bool("combat", me->IsInCombat())
        .UInt("victim", me->GetVictim() ? me->GetVictim()->GetEntry() : 0u).Bool("chase_dropped", chasing)
        .UInt("cancelled_cast", cancelled).Real("hp_pct", me->GetHealthPct())
        .UInt("goal", uint32(sBotMgr->GetBotGoal(me))).Bool("toward_destination", hasDestination).Int("aura_period_ms", liquidPeriod).Real("mod_casting_speed", me->m_unitData->ModCastingSpeed)
        .Real("mod_haste", me->m_unitData->ModHaste).Emit();
    TC_LOG_INFO("bots", "Bot '{}' steps out of liquid {} (spell {}) at ({:.1f}, {:.1f}, {:.1f}) to ({:.1f}, {:.1f}, {:.1f}), walk {:.1f} yd, combat {}",
        me->GetName(), contact.Entry, contact.SpellId, _liquidStartX, _liquidStartY, _liquidStartZ, exit.X, exit.Y, exit.Z, exit.Walk,
        me->IsInCombat() ? 1 : 0);
    BotSteer::MoveTo(me, _liquidX, _liquidY, _liquidZ, "hazard_liquid");
    return true;
}

bool BotAI::UpdateBreath(uint32 now)
{
    constexpr int32 BREATH_TRIGGER_DIVISOR = 3;         // the episode opens at a third of the breath maximum left
    constexpr uint32 BREATH_EPISODE_MAX_MS = 60000;     // still under water by then: the episode re-chooses its point
    constexpr uint32 BREATH_REISSUE_MS = 1000;          // a stopped move short of the point is re-issued this often
    constexpr float BREATH_ARRIVE_YD = 1.5f;
    constexpr uint32 BREATH_REFUSED_LOG_MS = 5000;
    constexpr uint32 BREATH_HOLD_OFF_MS = 2000;         // after an "arrived" end, before the next episode opens

    MirrorTimer const& timer = me->GetMirrorTimer(MIRROR_TIMER_BREATH);
    auto const clear = [&](char const* outcome)
    {
        BotEvent("Hazard", "breath", "clear").Bot(me).Str("outcome", outcome).UInt("ms", getMSTimeDiff(_breathStartMs, now))
            .Str("how", _breathKind).Bool("surfaced", _breathSurfaced).Int("breath_ms", timer.IsActive() ? timer.GetValue() : -1)
            .Int("max_ms", timer.GetMaxValue()).Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("z", me->GetPositionZ())
            .Real("point_yd", me->GetExactDist(_breathX, _breathY, _breathZ)).Bool("under_water", me->IsUnderWater())
            .Bool("combat", me->IsInCombat()).Real("hp_pct", me->GetHealthPct()).Emit();
        TC_LOG_INFO("bots", "Bot '{}' breath clear: {} after {} ms at ({:.1f}, {:.1f}, {:.1f}), under water {}", me->GetName(), outcome,
            getMSTimeDiff(_breathStartMs, now), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), me->IsUnderWater() ? 1 : 0);
        _breathActive = false;
    };
    if (!me->IsAlive() || !me->IsInWorld() || me->IsInFlight() || me->GetVehicle() || me->GetTransport()
        || me->IsBeingTeleported() || me->IsCharmed())
    {
        if (_breathActive)
            clear("aborted");
        return false;
    }

    auto const issueMove = [&]()
    {
        _breathMoveMs = now ? now : 1;
        if (me->HasUnitState(UNIT_STATE_CASTING))
            me->InterruptNonMeleeSpells(false);
        me->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
        float mx = _breathX, my = _breathY, mz = _breathZ;
        if (!_breathStraight)
            me->GetMotionMaster()->MovePoint(0, mx, my, mz, true);
        else if (BotDoorRows::CutBotPoint(me, mx, my, mz, "breath_move") != 2)
            me->GetMotionMaster()->MovePoint(0, mx, my, mz, false);
        BotSteer::Forget(me->GetGUID());
    };

    if (_breathActive)
    {
        // The core stops the timer once it has regenerated to its maximum.
        if (!timer.IsActive())
        {
            clear("refilled");
            return false;
        }
        bool const atPoint = me->GetExactDist(_breathX, _breathY, _breathZ) <= BREATH_ARRIVE_YD;
        if (!_breathSurfaced && (!me->IsUnderWater() || atPoint) && timer.IsRegenerating())
        {
            _breathSurfaced = true;
            if (me->isMoving())
                me->StopMoving();
            BotEvent("Hazard", "breath", "surfaced").Bot(me).UInt("ms", getMSTimeDiff(_breathStartMs, now)).Str("how", _breathKind)
                .Int("breath_ms", timer.GetValue()).Int("max_ms", timer.GetMaxValue()).Real("x", me->GetPositionX())
                .Real("y", me->GetPositionY()).Real("z", me->GetPositionZ()).Real("point_yd", me->GetExactDist(_breathX, _breathY, _breathZ))
                .Bool("under_water", me->IsUnderWater()).Bool("combat", me->IsInCombat()).Emit();
        }
        if (_breathSurfaced)
        {
            // Hold at the air until the timer is full: no layer below moves the bot or casts it back down.
            if (me->HasUnitState(UNIT_STATE_CASTING))
                me->InterruptNonMeleeSpells(false);
            if (timer.IsRegenerating() || !me->IsUnderWater())
                return true;
            // Pushed back under (a knockback, a current): swim to the point again.
            _breathSurfaced = false;
        }
        if (atPoint && me->movespline->Finalized())
        {
            // At the point and the breath still drains (the point read as air and is not): the episode ends and a
            // new one chooses again from here after a short hold-off.
            clear("arrived");
            _breathHoldOffMs = now ? now : 1;
            return false;
        }
        if (getMSTimeDiff(_breathStartMs, now) >= BREATH_EPISODE_MAX_MS)
            clear("timeout");       // a new episode below chooses a point from where the bot is now
        else
        {
            if (me->movespline->Finalized() && !atPoint && getMSTimeDiff(_breathMoveMs, now) >= BREATH_REISSUE_MS)
                issueMove();
            else if (me->HasUnitState(UNIT_STATE_CASTING))
                me->InterruptNonMeleeSpells(false);
            return true;
        }
    }

    if (!timer.IsActive() || timer.IsRegenerating() || timer.IsPaused() || timer.GetMaxValue() <= 0
        || timer.GetValue() > timer.GetMaxValue() / BREATH_TRIGGER_DIVISOR)
        return false;
    if (_breathHoldOffMs && getMSTimeDiff(_breathHoldOffMs, now) < BREATH_HOLD_OFF_MS)
        return false;
    _breathHoldOffMs = 0;

    BotHazard::SafePoint const point = BotHazard::FindSafePoint(me, BotHazard::SpotHarm::Breath);
    if (!point.Found)
    {
        if (!_breathRefusedMs || getMSTimeDiff(_breathRefusedMs, now) >= BREATH_REFUSED_LOG_MS)
        {
            _breathRefusedMs = now ? now : 1;
            BotEvent("Hazard", "breath", "clear").Bot(me).Str("outcome", "no_point").UInt("ms", 0u).Int("breath_ms", timer.GetValue())
                .Int("max_ms", timer.GetMaxValue()).Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("z", me->GetPositionZ())
                .Real("level", point.Level).UInt("tried", point.Tried).UInt("no_floor", point.NoFloor).UInt("no_sight", point.NoSight)
                .UInt("harmful", point.Harmful).UInt("no_walk", point.NoWalk).Bool("combat", me->IsInCombat()).Emit();
        }
        return false;
    }

    _breathActive = true;
    _breathSurfaced = false;
    _breathStraight = point.Straight;
    _breathKind = point.Kind;
    _breathStartMs = now ? now : 1;
    _breathX = point.X;
    _breathY = point.Y;
    _breathZ = point.Z;
    uint32 cancelled = 0;
    if (me->HasUnitState(UNIT_STATE_CASTING))
    {
        Spell const* spell = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        if (!spell)
            spell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        cancelled = spell ? spell->GetSpellInfo()->Id : 0u;
    }
    BotEvent("Hazard", "breath", "start").Bot(me).Int("breath_ms", timer.GetValue()).Int("max_ms", timer.GetMaxValue())
        .UInt("map", me->GetMapId()).Real("x", me->GetPositionX()).Real("y", me->GetPositionY()).Real("z", me->GetPositionZ())
        .Real("level", point.Level).Str("how", point.Kind).Real("to_x", point.X).Real("to_y", point.Y).Real("to_z", point.Z)
        .Real("distance", me->GetExactDist(point.X, point.Y, point.Z)).UInt("tried", point.Tried)
        .UInt("goal", uint32(sBotMgr->GetBotGoal(me))).Bool("combat", me->IsInCombat()).UInt("cancelled_cast", cancelled)
        .Real("hp_pct", me->GetHealthPct()).Emit();
    TC_LOG_INFO("bots", "Bot '{}' breath low ({} of {} ms) at ({:.1f}, {:.1f}, {:.1f}), surface {:.1f}: swims {} to ({:.1f}, {:.1f}, {:.1f})",
        me->GetName(), timer.GetValue(), timer.GetMaxValue(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), point.Level,
        point.Kind, point.X, point.Y, point.Z);
    issueMove();
    return true;
}

namespace
{
    /// Whether \a bot is a member of a dungeon party other than its tank.
    bool PartyMemberNotTank(Player* bot)
    {
        return !sBotLfgMgr->IsPartyTank(bot) && bot->GetMap()->IsDungeon()
            && bot->GetGroup() && !bot->GetGroup()->isRaidGroup();
    }

    /// The melee reach of \a bot round every living creature it fights.
    std::vector<BotHazard::ReachDisk> PackReach(Player* bot)
    {
        std::vector<BotHazard::ReachDisk> pack;
        for (auto const& [guid, ref] : bot->GetCombatManager().GetPvECombatRefs())
            if (Unit const* const enemy = ref->GetOther(bot); enemy && enemy->IsAlive() && bot->IsValidAttackTarget(enemy))
                pack.push_back({ enemy->GetPositionX(), enemy->GetPositionY(), bot->GetMeleeRange(enemy) - BOT_HAZARD_PACK_REACH_SLACK_YD });
        return pack;
    }
}

void BotAI::NoteRootAndStrikes()
{
    // A strike farther than this from its area's edge is not the bot's.
    constexpr float NearYd = 20.0f;
    if (!me->IsAlive() || !me->IsInWorld() || !me->GetMap()->IsDungeon())
    {
        _seenStrikes.clear();
        _rootHeldMs = 0;
        return;
    }
    int64 const now = GameTime::GetGameTimeMS();
    if (bool const held = BotHazard::EnemyRootLeftMs(me) != 0; held != (_rootHeldMs != 0))
    {
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", held ? "root_held" : "root_ended")
            .Int("held_ms", held ? 0 : now - _rootHeldMs).Emit();
        if (!held)
            _rootEndedMs = now;
        _rootHeldMs = held ? now : 0;
    }
    if (!me->IsInCombat() && _seenStrikes.empty())
        return;
    std::vector<BotHazard::Hazard> const hazards = BotHazard::CollectCastAreas(me, BotHazard::SEARCH_RANGE);
    std::erase_if(_seenStrikes, [&](SeenStrike const& strike)
    {
        if (std::any_of(hazards.begin(), hazards.end(), [&strike](BotHazard::Hazard const& hazard)
            { return BotHazard::IsCastArea(hazard) && hazard.Source->GetGUID() == strike.Source && hazard.SpellId == strike.SpellId; }))
            return false;
        // A cast that ended well before its time was interrupted or its caster died.
        bool const landed = now + 300 >= strike.LandsAtMs;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", landed ? "strike_landed" : "strike_stopped").UInt("spell_id", strike.SpellId)
            .Str("source_guid", strike.Source.ToString())
            .Real("edge_yd", std::hypot(me->GetPositionX() - strike.X, me->GetPositionY() - strike.Y) - strike.Radius - me->GetCombatReach())
            .Bool("held", _rootHeldMs != 0).Int("free_ms", _rootHeldMs || !_rootEndedMs ? -1 : now - _rootEndedMs)
            .Bool("escaping", _hazardAvoidActive).Bool("moving", me->isMoving()).Emit();
        return true;
    });
    for (BotHazard::Hazard const& hazard : hazards)
    {
        if (!BotHazard::IsCastArea(hazard) || BotHazard::GetHazardDistance(me, hazard) > hazard.Radius + NearYd)
            continue;
        auto known = std::find_if(_seenStrikes.begin(), _seenStrikes.end(), [&hazard](SeenStrike const& strike)
            { return strike.Source == hazard.Source->GetGUID() && strike.SpellId == hazard.SpellId; });
        if (known == _seenStrikes.end())
            known = _seenStrikes.insert(known, { hazard.Source->GetGUID(), hazard.SpellId });
        BotHazard::GetCentre(hazard, known->X, known->Y);
        known->LandsAtMs = hazard.CastEndsAtMs;
        known->Radius = hazard.Radius;
    }
}

bool BotAI::UpdateStrikeHold(std::vector<BotHazard::Hazard> const& hazards)
{
    if (!me->IsInCombat() || !me->GetMap()->IsDungeon())
    {
        _strikeHoldSpot = 0;
        return false;
    }
    int64 const now = int64(GameTime::GetGameTimeMS());
    if (_strikeHoldSpot && std::any_of(hazards.begin(), hazards.end(), [this, now](BotHazard::Hazard const& hazard)
        { return hazard.Spot == _strikeHoldSpot && hazard.StrikesAtMs > now; }))
    {
        _strikeHoldUntilMs = getMSTime() + 1000;
        MovementGeneratorType const active = me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        if (active == CHASE_MOTION_TYPE || active == POINT_MOTION_TYPE || active == FOLLOW_MOTION_TYPE)
        {
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "strike_hold_kept").UInt("active_type", uint32(active)).Bool("moving", me->isMoving()).Emit();
            BotSteer::Halt(me);
            _meleeChaseGenerator = nullptr;
        }
        return true;
    }
    _strikeHoldSpot = 0;
    BotHazard::Hazard const* const strike = BotHazard::StrikeAhead(me, hazards);
    if (!strike)
        return false;
    _strikeHoldSpot = strike->Spot;
    _strikeHoldUntilMs = getMSTime() + uint32(strike->StrikesAtMs - now) + 200;
    BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "strike_hold").Str("source", BotHazard::GetSourceName(*strike))
        .UInt("spell_id", strike->SpellId).Real("hazard_x", strike->PointX).Real("hazard_y", strike->PointY).Real("radius", strike->Radius)
        .Real("hazard_yd", BotHazard::GetHazardDistance(me, *strike)).Int("lands_in_ms", int32(strike->StrikesAtMs - now))
        .UInt("active_type", uint32(me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE))).Emit();
    BotSteer::Forget(me->GetGUID());
    BotSteer::Halt(me);
    _meleeChaseGenerator = nullptr;
    return true;
}

BotAI::StuckStrike BotAI::StuckStrikeOf(Player const* player)
{
    constexpr int64 FRESH_MS = 500;
    BotAI const* const ai = dynamic_cast<BotAI const*>(player->GetAI());
    int64 const now = int64(GameTime::GetGameTimeMS());
    return ai && ai->_stuckStrike.SpellId && ai->_stuckStrike.LandsAtMs > now && now - ai->_stuckStrike.SeenMs <= FRESH_MS ? ai->_stuckStrike : StuckStrike();
}

bool BotAI::JumpOutOfStrike(BotHazard::Hazard const& strike, std::vector<BotHazard::EscapeSpot> const& spots, int32 leftMs)
{
    if (!me->GetMap()->IsDungeon() || me->HasUnitState(UNIT_STATE_JUMPING | UNIT_STATE_STUNNED | UNIT_STATE_ROOT))
        return false;
    constexpr float RimYd = 2.0f;
    float const fromX = me->GetPositionX(), fromY = me->GetPositionY(), fromZ = me->GetPositionZ();
    float const runSpeed = me->GetSpeed(MOVE_RUN);
    // On the open floor every walk was refused at a ledge: a player jumps down it and walks on.
    bool const open = BotFloor::GroundAt(me, fromX, fromY, fromZ) == BotFloor::Ground::Open;

    // The steepest yard of the ground on the straight line from (ax, ay, z) to (bx, by); z becomes the ground's height there.
    auto const steepestYard = [this](float ax, float ay, float& z, float bx, float by)
    {
        float steepestYd = 0.0f;
        uint32 const yards = std::max<uint32>(1, uint32(std::ceil(std::hypot(bx - ax, by - ay))));
        for (uint32 yard = 1; yard <= yards && steepestYd <= BotFloorRules::STEP_OUT_STEEP_YD; ++yard)
        {
            float const share = float(yard) / float(yards);
            float const beforeZ = z;
            // The floor is searched downward from the height: it may lie a little above the last yard's.
            z += BotFloorRules::STEP_OUT_STEEP_YD;
            me->UpdateAllowedPositionZ(ax + (bx - ax) * share, ay + (by - ay) * share, z);
            steepestYd = std::max(steepestYd, std::fabs(z - beforeZ));
        }
        return steepestYd;
    };
    auto const spotClear = [this](float x, float y, float z)
    {
        Creature* nearest = nullptr;
        float margin = 0.0f;
        return sBotDungeonMgr->MemberSpotClear(me, x, y, z, nearest, margin);
    };
    auto const jumpClear = [&](float x, float y, float z)
    {
        float const eye = fromZ + RimYd + 1.0f;
        return me->GetMap()->isInLineOfSight(me->GetPhaseShift(), fromX, fromY, eye, x, y, eye, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)
            && me->GetMap()->isInLineOfSight(me->GetPhaseShift(), x, y, eye, x, y, z + 1.0f, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
    };
    auto const jump = [&](float x, float y, float z, float runYd, char const* what)
    {
        me->InterruptNonMeleeSpells(false);
        BotSteer::Forget(me->GetGUID());
        me->GetMotionMaster()->MoveJump(EVENT_JUMP, Position(x, y, z, me->GetOrientation()), BotFloorRules::JUMP_SPEED, RimYd);
        _strikeJumpMs = getMSTime() ? getMSTime() : 1;
        _strikeWalkOn.reset();
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", what).Str("source", BotHazard::GetSourceName(strike)).UInt("spell_id", strike.SpellId)
            .Real("run_yd", runYd).Real("drop_yd", fromZ - z).Int("lands_in_ms", leftMs).Real("to_x", x).Real("to_y", y).Emit();
    };

    for (BotHazard::EscapeSpot const& spot : spots)
    {
        float const runYd = me->GetExactDist2d(spot.X, spot.Y);
        if (open)
        {
            float const share = runYd > 0.0f ? BotFloorRules::LedgeJumpYd(runYd, runSpeed) / runYd : 0.0f;
            float const landX = fromX + (spot.X - fromX) * share, landY = fromY + (spot.Y - fromY) * share;
            float landZ = fromZ;
            me->UpdateAllowedPositionZ(landX, landY, landZ);
            if (!BotFloorRules::LedgeOut(runYd, fromZ - landZ, 0.0f, runSpeed, leftMs) || BotFloor::GroundAt(me, landX, landY, landZ) != BotFloor::Ground::Open)
                continue;
            float z = landZ;
            float const steepestYd = steepestYard(landX, landY, z, spot.X, spot.Y);
            if (!BotFloorRules::LedgeOut(runYd, fromZ - landZ, steepestYd, runSpeed, leftMs) || BotFloor::GroundAt(me, spot.X, spot.Y, z) != BotFloor::Ground::Open
                || !jumpClear(landX, landY, landZ) || !me->GetMap()->isInLineOfSight(me->GetPhaseShift(), landX, landY, landZ + RimYd, spot.X, spot.Y, z + RimYd,
                    LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)
                || !spotClear(landX, landY, landZ) || !spotClear(spot.X, spot.Y, z) || !MayMove(MoveOwner::Hazard, "strike_ledge"))
                continue;
            jump(landX, landY, landZ, runYd, "strike_ledge");
            if (share < 1.0f)
                _strikeWalkOn = Position(spot.X, spot.Y, z);
            return true;
        }
        float z = fromZ;
        if (BotFloorRules::StepsOut(runYd, 0.0f, runSpeed, leftMs))
        {
            float const steepestYd = steepestYard(fromX, fromY, z, spot.X, spot.Y);
            if (BotFloorRules::StepsOut(runYd, steepestYd, runSpeed, leftMs) && BotFloor::GroundAt(me, spot.X, spot.Y, z) == BotFloor::Ground::Open
                && me->IsWithinLOS(spot.X, spot.Y, z + RimYd) && spotClear(spot.X, spot.Y, z) && MayMove(MoveOwner::Hazard, "strike_step"))
            {
                me->InterruptNonMeleeSpells(false);
                BotSteer::Forget(me->GetGUID());
                me->GetMotionMaster()->MovePoint(0, spot.X, spot.Y, z, false);
                _strikeJumpMs = getMSTime() ? getMSTime() : 1;
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "strike_step").Str("source", BotHazard::GetSourceName(strike)).UInt("spell_id", strike.SpellId)
                    .Real("run_yd", runYd).Real("steepest_yd", steepestYd).Int("lands_in_ms", leftMs).Emit();
                return true;
            }
            z = fromZ;
        }
        me->UpdateAllowedPositionZ(spot.X, spot.Y, z);
        if (!BotFloorRules::JumpsOut(runYd, fromZ - z, runSpeed, leftMs) || BotFloor::GroundAt(me, spot.X, spot.Y, z) != BotFloor::Ground::Open
            || !jumpClear(spot.X, spot.Y, z) || !spotClear(spot.X, spot.Y, z) || !MayMove(MoveOwner::Hazard, "strike_jump"))
            continue;
        jump(spot.X, spot.Y, z, runYd, "strike_jump");
        return true;
    }
    return false;
}

/// Whether \a bot, out of combat, walks out of the small lasting ground area it stands in: an escape would turn it back to the near edge, from
/// where its walk leads into the area again.
static bool WalkLeavesArea(Player const* bot, BotHazard::Hazard const& hazard)
{
    if (bot->IsInCombat() || !bot->GetMap()->IsDungeon() || !bot->isMoving() || !bot->movespline->Initialized() || bot->movespline->Finalized()
        || !BotPullApproachOrders::StandGround(hazard) || !BotPullApproach::WalksThrough(hazard.Radius, BotPaceOrders::FootSpeed(bot)))
        return false;
    G3D::Vector3 const legEnd = bot->movespline->FinalDestination();
    float x = 0.0f, y = 0.0f;
    BotHazard::GetCentre(hazard, x, y);
    return std::hypot(legEnd.x - x, legEnd.y - y) > hazard.Radius + bot->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN;
}

bool BotAI::UpdateCombatHazardAvoidance()
{
    BotPerf::Scope const perfScope(BotPerf::Id::HazardAvoid);
    if (_strikeJumpMs)
    {
        constexpr uint32 StartMs = 300;
        constexpr uint32 LongestMs = 4000;
        uint32 const jumpMs = getMSTimeDiff(_strikeJumpMs, getMSTime());
        if (me->IsAlive() && (jumpMs < StartMs || (!me->movespline->Finalized() && jumpMs < LongestMs)))
            return true;
        _strikeJumpMs = 0;
        // Down the ledge: the walk on to the spot the jump was chosen for, over ground tested before it.
        if (Optional<Position> const walkOn = std::exchange(_strikeWalkOn, {}); walkOn && me->IsAlive()
            && !me->HasUnitState(UNIT_STATE_STUNNED | UNIT_STATE_ROOT) && MayMove(MoveOwner::Hazard, "strike_ledge"))
        {
            BotSteer::Forget(me->GetGUID());
            me->GetMotionMaster()->MovePoint(0, *walkOn, false);
            _strikeJumpMs = getMSTime() ? getMSTime() : 1;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "strike_ledge_walk").Real("run_yd", me->GetExactDist2d(*walkOn)).Emit();
            return true;
        }
    }
    // Two gates on purpose: `Bot.Avoid.Hazards` is the quest layer's own switch
    // and stays the master one, `Bot.Avoid.CombatHazards` lets a live operator
    // (or a test's BEFORE/AFTER) turn *only* the combat half off, which is what
    // isolates this change from the pre-existing questing behaviour.
    if (!sBotConfig->Avoid.Hazards
        || !sBotConfig->Avoid.CombatHazards)
        return false;

    if (!me->IsAlive() || !me->IsInWorld())
        return false;

    std::vector<BotHazard::Hazard> hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    // The area effect the member's own shelter consists of is where its shelter order sends it.
    if (ObjectGuid const shelter = BotShelterOrders::ShelterEffect(me); !shelter.IsEmpty())
        std::erase_if(hazards, [shelter](BotHazard::Hazard const& hazard) { return hazard.Source && hazard.Source->GetGUID() == shelter; });

    // Nor is the area of a circle the whole party stands in (a storm's eye), before its order as well as under it.
    if (me->IsInCombat())
        std::erase_if(hazards, [this](BotHazard::Hazard const& hazard)
            { return BotSoakOrders::IsWholePartyCircle(me, hazard.SpellId) || BotSoakOrders::IsWholePartyCircle(me, hazard.TriggerSpellId); });

    // One line per reach-row creature each time this bot starts seeing it as a hazard (first seen, or seen
    // again after a gap - a charge - or casting where it was not), so the log shows every member sees each one.
    {
        uint32 const seenNow = getMSTime();
        for (BotHazard::Hazard const& hazard : hazards)
        {
            if (!hazard.ReachEntry || !hazard.Source)
                continue;
            Creature const* const creature = hazard.Source->ToCreature();
            Spell const* const cast = creature ? creature->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr;
            uint32 const castId = cast ? cast->GetSpellInfo()->Id : 0;
            ReachSeen& seen = _reachSeen[hazard.Source->GetGUID()];
            if (!seen.LastMs || getMSTimeDiff(seen.LastMs, seenNow) > 1000 || seen.CastId != castId)
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "reach_seen").UInt("entry", hazard.ReachEntry)
                    .Str("source_guid", hazard.Source->GetGUID().ToString()).Real("radius", hazard.Radius)
                    .UInt("casting", castId).Bool("first", !seen.LastMs).Real("yd", me->GetExactDist2d(hazard.Source))
                    .Bool("friendly", creature && creature->IsFriendlyTo(me)).Emit();
            seen.LastMs = seenNow;
            seen.CastId = castId;
        }
        if (_reachSeen.size() > 64)
            std::erase_if(_reachSeen, [seenNow](auto const& entry) { return getMSTimeDiff(entry.second.LastMs, seenNow) > 60000; });
    }

    // This tick's candidates: the hazards `Worst` can rank, plus - while a
    // manoeuvre is already under way - the one it is leaving, whose own cause ends
    // it (a front arc the caster is still holding keeps the bot out of it for the
    // whole cast, and a ground effect keeps it out while it stands inside one).
    // An area trigger the bot is not inside is no candidate, only a shape the
    // chosen spot must stay out of.
    //
    // The list is worked through in order of how deeply the bot stands in each:
    // a hazard whose escape the bot must refuse is *dropped*
    // and the next candidate asked, so the tick is not consumed by a mechanic the
    // bot cannot honour.
    std::vector<BotHazard::Hazard> candidates;
    candidates.reserve(hazards.size());
    uint32 const nowMs = getMSTime();
    // Only between episodes: inside one, its own release margin (COMBAT_RELEASE_MARGIN) decides when it ends.
    bool const reentryHold = !_hazardAvoidActive && !_hazardClearedSource.IsEmpty()
        && getMSTimeDiff(_hazardClearedMs, nowMs) < BOT_HAZARD_REENTRY_HOLD_MS;
    // A tank in a tank soak set stands in its impacts (`UpdateTankSoakOrder`): no other effect walks it off.
    bool const soakingSlam = TankSoakHeld();
    // A tank given a home order (`UpdateTankHomeOrder`) waits at the home of a boss its script holds away: a front arc
    // whose reach from its caster ends short of the home spot does not walk it off the way there.
    std::optional<BotOrder::Order> homeOrder;
    if (sBotLfgMgr->IsPartyTank(me))
        if (BotControllerRef const controller = BotControllerRef::OfObject(me))
            homeOrder = BotTankOrders::OpenOf(*controller, me->GetGUID(), BotOrder::TankRole::Home);
    for (BotHazard::Hazard const& hazard : hazards)
    {
        if (soakingSlam)
            break;
        if (homeOrder && hazard.Frontal && hazard.Source
            && hazard.Source->GetExactDist2d(homeOrder->Tank.X, homeOrder->Tank.Y) > hazard.Radius)
            continue;
        // The effect a manoeuvre is leaving stays its cause after the bot stepped over the edge: a moving one while the bot is
        // still in its way, a standing one until the bot is outside radius + COMBAT_RELEASE_MARGIN.
        // The area a creature is casting stays it until the cast has ended: a member that went back to its victim in the
        // middle of the area would stand there when it lands.
        if (!hazard.Source || (!hazard.Inside && !(_hazardAvoidActive && hazard.SameAs(_hazardSource, _hazardSpot)
            && (hazard.Moving || BotHazard::IsCastArea(hazard) || BotHazard::StillThreatens(me, hazard, BotHazard::COMBAT_RELEASE_MARGIN)))))
            continue;

        // Under the whole party's circle the soak chooses where the member stands among the lasting ground areas
        // (`BotSoakPlan::CircleStand`): they bound the spots here and move nobody.
        if (_soakCircle && _soakCircle->StandsGround && !hazard.HasPoint && !hazard.Moving && BotHazard::IsLastingGround(hazard))
            continue;

        // A walk past a creature that strikes at a touch goes on while it stays out of its reach: an escape would turn the bot back between
        // it and the next one.
        if (!_hazardAvoidActive && PassesTouch(hazard))
            continue;

        // The cloud of the target a ranged bot closes on for interference is where its casts land from. An area that target is casting is no cloud.
        if (!hazard.Frontal && !BotHazard::IsCastArea(hazard) && InterferenceCloseKeeps(hazard.Source))
            continue;

        // A scripted impact still in flight is walked out of once it is due (`BotHazard::ImpactLeadMs`), not when it is
        // announced: until then the bot casts on where it stands. One it is already leaving stays the episode's cause.
        if (ResolveCombatPosture(me) != CombatPosture::Melee && BotHazard::ImpactNotDue(me, hazard)
            && !(_hazardAvoidActive && hazard.SameAs(_hazardSource, _hazardSpot)))
            continue;

        // A member in its shelter from an instance hazard walks out of a creature's cast when it must, not when the cast begins.
        if (!_hazardAvoidActive && BotShelterOrders::StaysUnder(me, hazard))
            continue;

        // The ground effect a manoeuvre has just left counts again only from inside its own radius for a
        // moment (BOT_HAZARD_REENTRY_HOLD_MS): it is still a shape below, so no spot is chosen inside it.
        if (reentryHold && !hazard.Frontal && hazard.SameAs(_hazardClearedSource, _hazardClearedSpot)
            && BotHazard::GetHazardDistance(me, hazard) > hazard.Radius)
            continue;

        // The tank's gather walk leaves a small ground area by itself: an escape would turn it back into the pack behind it.
        // A member already leaving the area moves by its escape, not by its walk: the escape goes on to its end.
        if (BotPullApproach::WalkLeavesGround(_hazardAvoidActive && hazard.SameAs(_hazardSource, _hazardSpot), sBotLfgMgr->IsPartyTank(me))
            && BotPullApproachOrders::GatherWalksThrough(me, hazard))
            continue;

        // Out of combat a walk that leads out of a small ground area goes on through it.
        if (!_hazardAvoidActive && WalkLeavesArea(me, hazard))
            continue;

        candidates.push_back(hazard);
    }

    // At a chained gather's stand the stand lane steps the tank out of a lasting ground area itself (toward the stack point,
    // the pack in front): the escape takes no claim while every effect the tank stands in is such ground.
    if (!candidates.empty() && sBotLfgMgr->IsPartyTank(me))
    {
        auto const other = std::find_if(candidates.begin(), candidates.end(), [](BotHazard::Hazard const& hazard)
            { return !BotPullApproachOrders::StandGround(hazard); });
        char const* const refusal = other == candidates.end() ? BotPullApproachOrders::StandGroundRefusal(me) : "other_hazard";
        // One row per change of the answer while the tank stands in an effect.
        if (_standGroundAnswer != refusal)
        {
            _standGroundAnswer = refusal;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "stand_ground").Str("refusal", refusal)
                .UInt("candidates", uint32(candidates.size())).UInt("other_spell", other != candidates.end() ? other->SpellId : 0)
                .Bool("other_unit", other != candidates.end() && other->Source && other->Source->ToUnit())
                .Bool("other_frontal", other != candidates.end() && other->Frontal).Bool("other_moving", other != candidates.end() && other->Moving)
                .Bool("other_point", other != candidates.end() && other->HasPoint).UInt("other_reach", other != candidates.end() ? other->ReachEntry : 0)
                .Bool("other_lands", other != candidates.end() && other->LandsAtMs != 0).Emit();
        }
        if (!*refusal)
            candidates.clear();
    }

    // Every effect in reach is a shape the escape spot must stay out of, in the same
    // distance metric `Worst` measures: the radius plus both combat reaches is what `GetDistance` takes off.
    BotHazard::EscapeQuery query;
    query.BotX = me->GetPositionX();
    query.BotY = me->GetPositionY();
    query.Speed = std::min(query.Speed, me->GetSpeed(MOVE_RUN));
    VictimHold const hold = GetVictimHold(me);
    // An announced impact whose ground the fight leaves (`NotePendingImpactToward`): the escape goes toward its point.
    auto const towardImpact = std::find_if(candidates.begin(), candidates.end(),
        [](BotHazard::Hazard const& hazard) { return hazard.LandsAtMs != 0 && hazard.HasToward; });
    if (towardImpact != candidates.end())
    {
        query.HasToward = true;
        query.TowardImpact = true;
        query.TowardX = towardImpact->TowardX;
        query.TowardY = towardImpact->TowardY;
    }
    // An announced impact with no victim to stay near (none, or one that cannot be attacked now: a boss under the surface):
    // the escape leans toward the centre of the group members within BOT_HAZARD_TOWARD_GROUP_YD, the side the group
    // fights from.
    else if (!hold.Has && me->IsInCombat() && std::any_of(candidates.begin(), candidates.end(),
        [](BotHazard::Hazard const& hazard) { return hazard.LandsAtMs != 0; }))
        if (Group const* const group = me->GetGroup())
        {
            float sumX = 0.0f;
            float sumY = 0.0f;
            uint32 members = 0;
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me) && me->GetExactDist2d(member) <= BOT_HAZARD_TOWARD_GROUP_YD)
                    {
                        sumX += member->GetPositionX();
                        sumY += member->GetPositionY();
                        ++members;
                    }
            if (members >= 2)
            {
                query.HasToward = true;
                query.TowardX = sumX / float(members);
                query.TowardY = sumY / float(members);
            }
        }
    // A boss encounter with a `bot_boss_arena` row keeps every spot (escape, carried drop) inside it.
    query.HasArena = ResolveBossArena(me, hold.Has ? hold.Victim : nullptr, query.ArenaX, query.ArenaY, query.ArenaRadius);
    // In a circle for the whole party its edge is the arena's.
    if (_soakCircle)
    {
        query.HasArena = true;
        query.ArenaX = _soakCircle->X;
        query.ArenaY = _soakCircle->Y;
        query.ArenaRadius = _soakCircle->Radius;
    }
    // Every 5 s in an arena: where the member stands (the run's tally reads the spread and the centre distance).
    if (query.HasArena && getMSTimeDiff(_arenaSampleMs, getMSTime()) >= 5000)
    {
        _arenaSampleMs = getMSTime();
        float nearestMember = -1.0f;
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me))
                        if (float const yd = me->GetExactDist2d(member); nearestMember < 0.0f || yd < nearestMember)
                            nearestMember = yd;
        CombatPosture const posture = ResolveCombatPosture(me);
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "arena_sample")
            .Str("role", sBotLfgMgr->IsPartyTank(me) ? "tank" : sBotRotationMgr->IsPartyHealer(me) ? "healer" : posture == CombatPosture::Melee ? "melee" : "ranged")
            .Real("arena_yd", std::hypot(query.BotX - query.ArenaX, query.BotY - query.ArenaY)).Real("arena_radius", query.ArenaRadius)
            .Real("nearest_member_yd", nearestMember).Real("victim_yd", hold.Has ? me->GetExactDist2d(hold.Victim) : -1.0f).Emit();
    }
    if (hold.Has)
    {
        query.HasVictim = true;
        query.VictimX = hold.Victim->GetPositionX();
        query.VictimY = hold.Victim->GetPositionY();
        query.HoldLimit = hold.Limit;

        // Where `UpdateCombatPosture` keeps this bot, so the spot is not one the posture walks it straight
        // back from: the ranged / healer band's inner edge (`GetDistance` there, a centre distance here), or
        // for a melee damage dealer whose target fights someone else, every side of the target but its front.
        CombatPosture const posture = ResolveCombatPosture(me);
        if (posture != CombatPosture::Melee)
        {
            float const maxRange = PostureReach(me, posture);
            Group const* const group = me->GetGroup();
            bool const band = !group || !me->GetMap()->IsDungeon()
                || BotHealerReach::KeepsBand(group->isRaidGroup());
            if (band && (!InBossEncounter(me, hold.Victim) || KeepsCombatBand(hold.Victim)))
                query.PreferMin = maxRange * BOT_COMBAT_BAND_MIN + me->GetCombatReach() + hold.Victim->GetCombatReach();
        }
        else if (!sBotLfgMgr->IsPartyTank(me) && hold.Victim->GetVictim() && hold.Victim->GetVictim() != me
            && sBotConfig->Combat.MeleeBehind)
        {
            query.HasPreferArc = true;
            query.PreferBearing = hold.Victim->GetOrientation() + float(M_PI);
            query.PreferHalfArc = float(M_PI) - BOT_HAZARD_FRONT_HALF_ARC;
        }
    }
    // A fight held in an area that blocks targeting across its edge goes on inside it: an escape from another effect stays in
    // the area while it has a safe spot there, and the ranged band, which reaches past its edge, does not count.
    if (AreaTrigger const* const area = BotHazard::GetFightArea(me))
    {
        query.HasPreferDisk = true;
        query.PreferDiskX = area->GetPositionX();
        query.PreferDiskY = area->GetPositionY();
        query.PreferDiskRadius = std::max(1.0f, area->GetMaxSearchRadius() - BOT_HAZARD_AREA_RIM_YD);
        query.PreferMin = 0.0f;
    }
    for (BotHazard::Hazard const& hazard : hazards)
    {
        if (!hazard.Source)
            continue;

        // A ground hazard carried by the victim itself (a creature's periodic-trigger aura) is not a shape:
        // every spot that keeps a melee bot on its victim is inside it, and the victim hold already refuses to
        // leave it - as a shape it would refuse every *other* escape too, leaving the bot in the fire. A point hazard
        // the victim cast (a cast_spots spot) lands away from it and stays a shape, and so does the area the victim is
        // casting (a cast row): it is left until the cast has landed, and no spot beside the victim is out of it.
        if (hold.Has && !hazard.Frontal && !hazard.HasPoint && !BotHazard::IsCastArea(hazard) && hazard.Source == hold.Victim)
            continue;

        query.Shapes.push_back(BotHazard::ShapeOf(me, hazard));
    }

    // An encounter's no-go disk is a shape every spot stays out of.
    {
        BotEncounter::NoGo noGo;
        if (BotEncounter::ActiveNoGo(me, noGo))
        {
            BotHazard::EscapeShape shape;
            shape.X = noGo.X;
            shape.Y = noGo.Y;
            shape.Radius = noGo.Radius + me->GetCombatReach();
            query.Shapes.push_back(shape);
        }
    }

    // An aura on the bot that ends in an area spell at the bot (a `bot_hazard_spell_area` aura row) is
    // taken away from every other member before it expires; the effect shapes above are the spot's other bounds. While the party
    // shelters the bearer keeps its place there, and the members in its circle step out of it (`BotHazard::LeavesCircle`).
    BotHazard::CarriedArea carried;
    if (!BotShelterOrders::Seeking(me) && BotHazard::GetCarriedArea(me, carried))
    {
        // An announced strike lands first: the bearer leaves it, and goes to its place again once it has landed there.
        float carriedX = me->GetPositionX(), carriedY = me->GetPositionY();
        GetCarriedSpot(carriedX, carriedY);
        bool const strikeFirst = std::any_of(hazards.begin(), hazards.end(), [&](BotHazard::Hazard const& hazard)
        {
            return BotHazard::StrikesPoint(hazard) && BotHazard::StrikeMovesBearer(me->GetExactDist2d(hazard.PointX, hazard.PointY),
                std::hypot(carriedX - hazard.PointX, carriedY - hazard.PointY), hazard.Radius + me->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN);
        });
        if (strikeFirst)
            _carriedMoving = false;
        else if (UpdateCarriedAreaAvoidance(carried, query))
            return true;
    }
    else if (_carriedActive)
    {
        float nearest = -1.0f;
        if (Group const* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource())
                    if (member != me && member->IsAlive() && member->IsInMap(me))
                    {
                        float const yd = me->GetExactDist2d(member);
                        if (nearest < 0.0f || yd < nearest)
                            nearest = yd;
                    }
        BotEncounter::NoGo noGo;
        bool const hasNoGo = BotEncounter::ActiveNoGo(me, noGo);
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "carried_end").UInt("spell_id", _carriedSpellId)
            .UInt("area_spell_id", _carriedAreaSpellId).Real("nearest_member_yd", nearest).Bool("had_spot", _carriedHasSpot)
            .Real("no_go_yd", hasNoGo ? std::hypot(me->GetPositionX() - noGo.X, me->GetPositionY() - noGo.Y) : -1.0f).Emit();
        _carriedActive = false;
        _carriedHasSpot = false;
        _carriedMoving = false;
        _carriedAuraCast.Clear();
    }

    // A member that takes a dead tank's impact walks into it and fights from there.
    if (soakingSlam && !sBotLfgMgr->IsPartyTank(me) && UpdateTankSoakOrder(me->GetVictim()))
    {
        _blockHolds = !me->isMoving();
        return true;
    }

    // A creature charging a party target (a `bot_hazard_creature_charge` row) is met on its path.
    if (UpdateChargeBlock())
        return true;

    BotHazard::Hazard const* threat = nullptr;
    float x = 0.0f;
    float y = 0.0f;
    float z = me->GetPositionZ();      // the chosen spot's own floor: the bot's height on a slope is another floor every tick
    bool const rooted = me->HasUnitState(UNIT_STATE_ROOT);
    BotHazard::EscapeKind chosenKind = BotHazard::EscapeKind::Refused;
    /// An escape from a cast's front arc whose path is over this share of what the bot runs in the time left is urgent.
    constexpr float CONE_URGENT_SHARE = 0.4f;
    /// The same for a creature's cast area.
    constexpr float CAST_AREA_URGENT_SHARE = 0.75f;
    bool keptSpot = false;             // the spot already ordered stays
    bool sweepUrgent = false;          // the escape is from a sweeping beam that catches the bot at its run speed
    Optional<BotHazard::Hazard> sweepHold;  // a sweep the bot escaped and holds its spot against when nothing else moves it
    uint32 chosenCandidates = 0;
    uint32 chosenSafe = 0;
    float chosenVictimYd = 0.0f;
    bool chosenKeepsPosture = true;
    bool chosenHoldRelaxed = false;
    bool chosenLate = false;
    char const* chosenClose = "";      // a spot at CLOSE_SPOT_CLEARANCE: in reach of the "victim" or of the "pack", or the "order"'s
    char const* ownWhy = "";           // why the spot is the bot's own choice and no order's
    float chosenPathYd = -1.0f;
    int32 castLeftMs = -1;
    float budgetYd = -1.0f;
    bool const bossFight = hold.Has && InBossEncounter(me, hold.Victim);
    std::set<std::pair<ObjectGuid, uint32>> refusedNow;
    std::erase_if(_hazardBlockedSpots, [nowMs](BlockedEscapeSpot const& spot) { return getMSTimeDiff(spot.Ms, nowMs) > BOT_HAZARD_BLOCKED_SPOT_MS; });
    // A spot a wandering creature meets the bot on the way to is no way out either.
    auto const blockedSpot = [this, &hazards](float spotX, float spotY)
    {
        return BotHazard::WalkMeetsWanderer(me, hazards, spotX, spotY) || std::any_of(_hazardBlockedSpots.begin(), _hazardBlockedSpots.end(), [spotX, spotY](BlockedEscapeSpot const& spot)
            { return std::hypot(spot.X - spotX, spot.Y - spotY) < BOT_HAZARD_BLOCKED_SPOT_YD; });
    };
    // Once a path was refused, the spots nothing leads to are passed over at no cost to the count of paths.
    EscapeGround ground(me, ESCAPE_GROUND_YD);
    auto const cutOff = [&ground](SpotRejects& rejects, float spotX, float spotY)
    {
        if (!rejects.Path || !ground.CutOff(spotX, spotY))
            return false;
        ++rejects.Path;
        ++rejects.CutOff;
        return true;
    };

    // An encounter walk (`EncounterMoveTo`) whose end lies out of every ground area and beyond the field the bot stands in
    // crosses it once: when every hazard the bot stands in is a lasting ground area (not a line, an arc, a mover or an
    // impact still to land) and the straight way on to the walk's end leaves them all within BOT_HAZARD_CROSS_MAX_YD, the
    // walk goes on instead of an escape back the way it came, which the walk would undo on its next order.
    // A walk that has waited at the rim of ground with no way round it (`WalkPastGround`) crosses it the same way.
    bool const encounterCross = _encounterMoveGen && _encounterMoveMs && getMSTimeDiff(_encounterMoveMs, getMSTime()) < 3000
        && me->GetMotionMaster()->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE) == _encounterMoveGen;
    if (_groundLeg.CrossMs && me->GetExactDist2d(_groundLeg.CrossX, _groundLeg.CrossY) <= 1.0f)
        _groundLeg.CrossMs = 0;
    bool const walkCross = !encounterCross && _groundLeg.CrossMs && getMSTimeDiff(_groundLeg.CrossMs, getMSTime()) < 3000 && me->isMoving();
    if (!candidates.empty() && (encounterCross || walkCross)
        && std::all_of(candidates.begin(), candidates.end(), [](BotHazard::Hazard const& hazard)
            { return hazard.Source && hazard.Source->ToAreaTrigger() && !hazard.Frontal && !hazard.Moving && hazard.HalfWidth <= 0.0f
                && !hazard.LandsAtMs; }))
    {
        auto const inGround = [&query](float px, float py)
        {
            return std::any_of(query.Shapes.begin(), query.Shapes.end(), [px, py](BotHazard::EscapeShape const& shape)
                { return !shape.Frontal && shape.HalfWidth <= 0.0f && std::hypot(px - shape.X, py - shape.Y) <= shape.Radius; });
        };
        float const endX = encounterCross ? _encounterMoveX : _groundLeg.CrossX;
        float const endY = encounterCross ? _encounterMoveY : _groundLeg.CrossY;
        float const walkYd = std::hypot(endX - me->GetPositionX(), endY - me->GetPositionY());
        if (walkYd > 1.0f && !inGround(endX, endY))
        {
            float exitYd = -1.0f;
            for (float d = 0.5f; d <= std::min(walkYd, BOT_HAZARD_CROSS_MAX_YD); d += 0.5f)
                if (!inGround(me->GetPositionX() + (endX - me->GetPositionX()) * d / walkYd, me->GetPositionY() + (endY - me->GetPositionY()) * d / walkYd))
                {
                    exitYd = d;
                    break;
                }
            // A walk that was stopped or carried off on its way meets ticks it was free of as it set out: it leaves by the nearest edge where that
            // takes less.
            if (float const lossPct = walkCross && exitYd > 0.0f ? BotGroundCross::LossPct(me, endX, endY, nullptr) : 0.0f; lossPct > 0.0f)
            {
                BotHazard::EscapeShape const in = BotHazard::ShapeOf(me, candidates.front());
                float const offX = me->GetPositionX() - in.X, offY = me->GetPositionY() - in.Y, offYd = std::hypot(offX, offY);
                float const outYd = in.Radius + BotHazard::COMBAT_TRIGGER_MARGIN;
                if (offYd > 0.1f && BotGroundCross::LossPct(me, in.X + offX / offYd * outYd, in.Y + offY / offYd * outYd, nullptr) < lossPct)
                {
                    BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cross_dropped").Str("source", BotHazard::GetSourceName(candidates.front()))
                        .UInt("spell_id", candidates.front().SpellId).Real("exit_yd", exitYd).Real("out_yd", outYd - offYd).Real("loss_pct", lossPct).Emit();
                    _groundLeg.CrossMs = 0;
                    exitYd = -1.0f;
                }
            }
            if (exitYd > 0.0f)
            {
                if (!_hazardCrossLogMs || getMSTimeDiff(_hazardCrossLogMs, getMSTime()) >= 1000)
                {
                    _hazardCrossLogMs = getMSTime() ? getMSTime() : 1;
                    BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cross").Str("source", BotHazard::GetSourceName(candidates.front()))
                        .UInt("spell_id", candidates.front().SpellId).Real("exit_yd", exitYd).Real("walk_yd", walkYd)
                        .Real("end_x", endX).Real("end_y", endY).Emit();
                }
                return false;
            }
        }
    }

    // A bot that stands on its spot beside a pool has left it, or needs another spot.
    auto const standAtSpot = [this](BotHazard::Hazard const& hazard)
    {
        return BotHazard::IsStandingPool(hazard)
            ? BotHazard::StandAtSpot(_hazardHasMove && _hazardArrived, me->isMoving(), BotHazard::GetHazardDistance(me, hazard) - hazard.Radius)
            : BotHazard::SpotStand::Walks;
    };

    while (!candidates.empty())
    {
        float clearance = 0.0f;
        BotHazard::Hazard const* candidate = BotHazard::Worst(me, candidates, BotHazard::COMBAT_TRIGGER_MARGIN, clearance);

        // A manoeuvre already under way is ended by its own cause, not by the
        // bot's current position (see above): a ground effect holds it until the bot is outside radius +
        // COMBAT_RELEASE_MARGIN, between the edge it *starts* at (radius + COMBAT_TRIGGER_MARGIN) and the
        // edge a chosen spot honours (radius + COMBAT_SPOT_CLEARANCE) - so a bot on the edge cannot flicker
        // between "clear" and a new episode. A bot that stands on its spot beside a pool has ended it already (`StandAtSpot`).
        if (!candidate && _hazardAvoidActive && !_hazardSource.IsEmpty())
        {
            for (BotHazard::Hazard const& hazard : candidates)
            {
                if (hazard.SameAs(_hazardSource, _hazardSpot) && standAtSpot(hazard) != BotHazard::SpotStand::Ends
                    && (BotHazard::IsCastArea(hazard) || BotHazard::StillThreatens(me, hazard, _hazardSpotClearance > 0.0f ? BotHazard::CLOSE_RELEASE_MARGIN : BotHazard::COMBAT_RELEASE_MARGIN)))
                {
                    candidate = &hazard;
                    break;
                }
            }
        }

        if (!candidate)
            break;

        ObjectGuid const source = candidate->Source->GetGUID();
        uint32 const spot = candidate->Spot;

        // The shelter from an instance hazard is kept however near the pool lies.
        if (_hazardAvoidActive && !rooted && _hazardKind != BotHazard::EscapeKind::Shelter && candidate->SameAs(_hazardSource, _hazardSpot)
            && standAtSpot(*candidate) == BotHazard::SpotStand::Short)
        {
            _hazardBlockedSpots.push_back({ _hazardMoveX, _hazardMoveY, nowMs });
            if (_hazardKind == BotHazard::EscapeKind::Ordered)
                BotPlaceOrders::Refuse(me, _hazardMoveX, _hazardMoveY);
            _hazardHasMove = false;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "spot_short").Str("source", BotHazard::GetSourceName(*candidate))
                .UInt("spell_id", candidate->SpellId).Real("spot_x", _hazardMoveX).Real("spot_y", _hazardMoveY)
                .Real("clear_yd", clearance).UInt("blocked", uint32(_hazardBlockedSpots.size())).Emit();
        }

        // A member ordered into shelter from an instance hazard (`BotShelterOrders`) leaves a ground hazard straight to that
        // order's goal: the controller chose it out of every hazard, so the escape and the shelter walk are one walk.
        // An escape from a strike that is due goes on to its spot: a shelter goal on another side would turn it back through the area.
        bool const strikeWalk = EscapesStrike() && _hazardHasMove && _hazardKind != BotHazard::EscapeKind::Shelter
            && candidate->SameAs(_hazardSource, _hazardSpot);
        if (!candidate->Frontal && !strikeWalk)
        {
            float shelterX = 0.0f;
            float shelterY = 0.0f;
            float shelterZ = 0.0f;
            BotHazard::EscapeQuery shelterQuery;
            shelterQuery.Clearance = BotHazard::COMBAT_RELEASE_MARGIN;
            shelterQuery.Shapes = query.Shapes;
            if (BotShelterOrders::EscapeGoal(me, hold.Has ? hold.Victim : nullptr, shelterX, shelterY, shelterZ)
                && !blockedSpot(shelterX, shelterY) && BotHazard::IsEscapeSpotSafe(shelterQuery, shelterX, shelterY)
                && (rooted || !BotHazard::IsCastArea(*candidate) || BotHazard::OutWhenItLands(BotHazard::ShapeOf(me, *candidate),
                    me->GetPositionX(), me->GetPositionY(), shelterX, shelterY, me->GetSpeed(MOVE_RUN)))
                && EscapeSpotUsable(me, VictimHold(), shelterX, shelterY, shelterZ))
            {
                threat = candidate;
                x = shelterX;
                y = shelterY;
                z = shelterZ;
                chosenKind = BotHazard::EscapeKind::Shelter;
                chosenVictimYd = hold.Has ? std::hypot(x - query.VictimX, y - query.VictimY) : 0.0f;
                chosenKeepsPosture = false;
                chosenHoldRelaxed = true;
                _hazardHoldLimit = std::numeric_limits<float>::max();
                break;
            }
        }

        // The destination already ordered for this very hazard stays while it is still a spot that is out of
        // every shape and keeps the victim: the bot is walking there, and a fresh choice from each new
        // position would re-issue the path every tick.
        // The hold is the one the spot was chosen under: the bot walking towards a spot nearer its victim
        // shrinks the current hold, which would otherwise disown the spot it is walking to and pick another
        // on every tick.
        BotHazard::EscapeQuery keptQuery;
        bool keepSpot = false;
        // A spot chosen under a root was chosen without the time the root left: the freed bot chooses again.
        if (_hazardAvoidActive && _hazardHasMove && _hazardSource == source && _hazardSpot == spot && (rooted || !_hazardMoveRooted))
        {
            keptQuery = query;
            keptQuery.HoldLimit = std::max(query.HoldLimit, _hazardHoldLimit);
            if (_hazardSpotClearance > 0.0f)
                keptQuery.Clearance = std::min(query.Clearance, _hazardSpotClearance - 0.1f);
            keepSpot = BotHazard::IsEscapeSpotSafe(keptQuery, _hazardMoveX, _hazardMoveY) && !blockedSpot(_hazardMoveX, _hazardMoveY)
                && !BotHazard::StepMeetsStrike(me, _hazardMoveX, _hazardMoveY);
            // A charge under way as the spot was chosen ends elsewhere: out of a strike that lands at its moment the way leads from there.
            if (keepSpot && (candidate->Frontal || BotHazard::IsCastArea(*candidate)) && !me->HasUnitState(UNIT_STATE_CHARGING | UNIT_STATE_JUMPING)
                && BotPlacePlan::Strayed(_hazardMoveYd, me->GetExactDist2d(_hazardMoveX, _hazardMoveY)))
            {
                keepSpot = false;
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "spot_strayed").Str("source", BotHazard::GetSourceName(*candidate))
                    .UInt("spell_id", candidate->SpellId).Real("spot_x", _hazardMoveX).Real("spot_y", _hazardMoveY).Real("planned_yd", _hazardMoveYd)
                    .Real("now_yd", me->GetExactDist2d(_hazardMoveX, _hazardMoveY)).Emit();
            }
        }
        keptSpot = keepSpot;
        if (keepSpot)
        {
            threat = candidate;
            x = _hazardMoveX;
            y = _hazardMoveY;
            z = _hazardMoveZ;
            chosenKind = _hazardKind;
            chosenVictimYd = hold.Has ? std::hypot(x - query.VictimX, y - query.VictimY) : 0.0f;
            chosenKeepsPosture = BotHazard::KeepsEscapePosture(keptQuery, x, y);
            break;
        }

        // A sweeping beam (`BotHazard::SweepEscape`): behind it, past its end or past its reach the bot stays; ahead of it
        // the bot stays until the beam comes near, then takes the shortest walk the beam does not catch (behind its start
        // edge, past its end bearing or out of its reach), else crosses to behind it.
        if (candidate->Turn != 0.0f)
        {
            BotHazard::SweepQuery sweep;
            sweep.CasterX = candidate->Source->GetPositionX();
            sweep.CasterY = candidate->Source->GetPositionY();
            sweep.Reach = candidate->Radius + me->GetCombatReach();
            sweep.StartBearing = candidate->SweepStart;
            sweep.Turn = candidate->Turn;
            sweep.RateRad = candidate->SweepRate;
            sweep.TotalRad = candidate->SweepTotal;
            sweep.BeamHalfAngle = candidate->SweepBeamHalf;
            sweep.BeamHalfWidthYd = candidate->SweepBeamHalfWidth > 0.0f ? candidate->SweepBeamHalfWidth + me->GetCombatReach() : 0.0f;
            sweep.ProgressRad = candidate->SweepProgress;
            sweep.StartsInMs = candidate->SweepStartsInMs;
            sweep.BotX = me->GetPositionX();
            sweep.BotY = me->GetPositionY();
            sweep.SpeedYd = me->GetSpeed(MOVE_RUN);
            sweep.Clearance = BotHazard::COMBAT_SPOT_CLEARANCE;
            // Each bot its own offset (five steps by its guid), so a pack that leaves together spreads over its spots.
            uint32 const spreadStep = uint32(me->GetGUID().GetCounter() % 5);
            sweep.SpreadRad = BOT_SWEEP_SPREAD_RAD * float(spreadStep);
            sweep.SpreadYd = BOT_SWEEP_SPREAD_YD * float(int32(spreadStep % 3) - 1);
            BotHazard::SweepEscapeResult const sweepResult = BotHazard::SweepEscape(sweep);
            auto const logSweep = [&](float spotX, float spotY, bool usable)
            {
                uint32 const logNow = getMSTime();
                uint8 const place = uint8(sweepResult.Place) | (sweepResult.Waiting ? 0x10 : 0) | (sweepResult.RunSpeedClear ? 0 : 0x20)
                    | (sweepResult.NearEdge ? 0x40 : 0);
                if (_sweepLogPlace == place && _sweepLogMs && getMSTimeDiff(_sweepLogMs, logNow) < 1000)
                    return;
                _sweepLogMs = logNow ? logNow : 1;
                _sweepLogPlace = place;
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "sweep").UInt("spell_id", candidate->SpellId)
                    .Str("place", BotHazard::GetSweepPlaceName(sweepResult.Place)).Bool("waiting", sweepResult.Waiting)
                    .Bool("run_speed_clear", sweepResult.RunSpeedClear).Bool("near_edge", sweepResult.NearEdge).Real("turn", candidate->Turn)
                    .Real("progress_deg", candidate->SweepProgress * 180.0f / float(M_PI)).Real("catch_s", sweepResult.CatchSec)
                    .Real("spot_x", spotX).Real("spot_y", spotY).Bool("usable", usable).Emit();
            };
            // A bot that escaped the sweep holds where it stands while it is near its edge and no other hazard needs a walk:
            // its own walks (the melee chase round the caster, its stand spot) would take it back into the part still to be
            // swept.
            if (sweepResult.Points.empty() && sweepResult.NearEdge && _hazardAvoidActive && candidate->SameAs(_hazardSource, _hazardSpot))
                sweepHold = *candidate;
            if (sweepResult.Points.empty())
            {
                logSweep(0.0f, 0.0f, true);
                candidates.erase(std::remove_if(candidates.begin(), candidates.end(),
                    [source, spot](BotHazard::Hazard const& hazard) { return hazard.SameAs(source, spot); }),
                    candidates.end());
                continue;
            }
            VictimHold const free;
            float sweepZ = 0.0f;
            // A spot out of the ground areas, reached without crossing one, first.
            std::vector<std::pair<float, float>> sweepPoints;
            BotHazard::NoteTicks(me, query);
            for (bool const groundClear : { true, false })
                for (std::pair<float, float> const& point : sweepResult.Points)
                    if (BotHazard::EscapeWalkOutOfGround(query, point.first, point.second) == groundClear)
                        sweepPoints.push_back(point);
            for (auto const& [spotX, spotY] : sweepPoints)
            {
                if (blockedSpot(spotX, spotY) || !EscapeSpotUsable(me, free, spotX, spotY, sweepZ))
                    continue;
                threat = candidate;
                x = spotX;
                y = spotY;
                z = sweepZ;
                chosenKind = BotHazard::EscapeKind::Ring;
                chosenCandidates = uint32(sweepResult.Points.size());
                chosenSafe = 0;
                chosenKeepsPosture = false;
                chosenHoldRelaxed = true;
                _hazardHoldLimit = std::numeric_limits<float>::max();
                // Caught at run speed: the bot's speed or dash spell carries it out (`UseWalkAbility` urgent).
                sweepUrgent = !sweepResult.RunSpeedClear;
                logSweep(x, y, true);
                break;
            }
            if (threat)
                break;
            logSweep(sweepResult.Points.front().first, sweepResult.Points.front().second, false);
        }

        // Today's point goes first (straight away from a ground effect, sideways out of a front arc), then
        // rings around the victim; the geometry is judged first and only then the world.
        float escapeX = 0.0f;
        float escapeY = 0.0f;
        query.HasPrimary = BotHazard::GetEscapePoint(me, *candidate, BotHazard::MARGIN, BotHazard::BUFFER, escapeX, escapeY);
        query.PrimaryKind = candidate->Frontal ? BotHazard::EscapeKind::Cone : BotHazard::EscapeKind::Straight;
        query.PrimaryX = escapeX;
        query.PrimaryY = escapeY;

        // A front arc cast by a creature that is not turning with this bot (the bot is not its victim) lands when the
        // cast ends: a spot is in time only when the bot runs its path within the cast's remaining time.
        castLeftMs = -1;
        budgetYd = -1.0f;
        if (candidate->Frontal)
            if (Unit* const caster = candidate->Source->ToUnit())
                if (caster->GetVictim() != me)
                    if (Spell const* const castSpell = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                    {
                        castLeftMs = castSpell->GetTimer();
                        budgetYd = BotHazard::EscapeBudgetYd(BotPaceOrders::SpeedOver(me, uint32(std::max(castLeftMs, 0))), castLeftMs, int32(BotTurn::LengthMs()));
                    }
        // An announced impact lands at its time: a spot past it, on the victim's far side, is no escape when the bot would still
        // be running through the impact then.
        if (candidate->LandsAtMs && !candidate->HasToward)
        {
            castLeftMs = int32(std::max<int64>(candidate->LandsAtMs - int64(GameTime::GetGameTimeMS()), 0));
            budgetYd = BotHazard::EscapeBudgetYd(BotPaceOrders::SpeedOver(me, uint32(std::max(castLeftMs, 0))), castLeftMs, int32(BotTurn::LengthMs()));
        }

        // The area of a creature's cast lands when the cast ends. The spot lies the query's clearance past the edge, so the bot is out
        // that much sooner. A rooted bot does not walk yet: its spot is chosen again when the root ends.
        // A circle still to strike a point is the same.
        bool const castArea = (BotHazard::IsCastArea(*candidate) && candidate->CastEndsAtMs) || BotHazard::StrikesSpot(*candidate);
        if (castArea && !rooted)
        {
            castLeftMs = int32(std::max<int64>((BotHazard::StrikesSpot(*candidate) ? candidate->StrikesAtMs : candidate->CastEndsAtMs) - int64(GameTime::GetGameTimeMS()), 0));
            budgetYd = BotHazard::EscapeBudgetYd(BotPaceOrders::SpeedOver(me, uint32(std::max(castLeftMs, 0))), castLeftMs, int32(BotTurn::LengthMs())) + query.Clearance;
        }

        // The controller places the members together; the search below is for a member that has no order in time.
        if (rooted)
            ownWhy = "rooted";
        else if (_soakCircle || soakingSlam)
            ownWhy = "soak";
        else if (candidate->LandsAtMs && candidate->HasToward)
            ownWhy = "toward";
        else if (candidate->Frontal && candidate->Source->ToUnit() && candidate->Source->ToUnit()->GetVictim() == me)
            ownWhy = "own_arc";        // the caster turns with the bot
        else if (hold.Has && hold.Victim->GetVictim() == me && sBotLfgMgr->IsPartyTank(me) && hold.Victim->ToCreature()
            && HoldsItsGround(hold.Victim->ToCreature()))
            ownWhy = "still_boss";     // it does not follow its tank out
        else
        {
            BotPlaceOrders::Answer const ordered = BotPlaceOrders::Ask(me, query, BotPlacePlan::Need::Hazard);
            ownWhy = ordered.Why;
            // A member that stayed for another's prison leaves by the nearest way once the ordered place is too far for the time left.
            bool const stayed = castArea && _hazardStayMs && getMSTimeDiff(_hazardStayMs, nowMs) <= PRISON_STAY_MEMORY_MS && ordered.PathYd > budgetYd
                && (!_hazardAvoidActive || _hazardKind != BotHazard::EscapeKind::Ordered);
            if (ordered.Order && stayed)
                ownWhy = "stayed_for_prison";
            else if (ordered.Order)
            {
                threat = candidate;
                x = ordered.X;
                y = ordered.Y;
                z = ordered.Z;
                chosenKind = BotHazard::EscapeKind::Ordered;
                chosenVictimYd = hold.Has ? std::hypot(x - query.VictimX, y - query.VictimY) : 0.0f;
                chosenKeepsPosture = BotHazard::KeepsEscapePosture(query, x, y);
                chosenHoldRelaxed = true;
                chosenLate = ordered.Late;
                chosenPathYd = ordered.PathYd;
                chosenClose = "order";
                _hazardHoldLimit = std::numeric_limits<float>::max();
                break;
            }
        }

        BotHazard::NoteTicks(me, query);
        BotHazard::EscapeChoice const choice = BotHazard::ChooseEscapeSpot(query);
        SpotRejects rejects;
        uint32 relaxedSafe = 0;
        uint32 queries = 0;
        BotHazard::EscapeSpot const* picked = nullptr;
        float pickedZ = 0.0f;
        float pickedPathYd = 0.0f;
        // The first usable spot that is too far for the cast: taken when no spot is in time.
        bool hasLate = false;
        BotHazard::EscapeSpot lateSpot;
        float latePathYd = 0.0f;
        float lateZ = 0.0f;
        bool lateRelaxed = false;
        // The first late spot by rank; out of a creature's cast area the one with the shortest walk, whatever its rank.
        auto const noteLate = [&](BotHazard::EscapeSpot const& spot, float pathYd, bool relaxed)
        {
            if (hasLate && !(castArea && pathYd < latePathYd))
                return;
            hasLate = true;
            lateSpot = spot;
            latePathYd = pathYd;
            lateZ = pickedZ;
            lateRelaxed = relaxed;
        };
        // Out of a lasting ground area on trash a melee member of a dungeon party other than its tank takes the shortest walk to a spot in reach
        // of its victim or of another creature of the pack, close to the area's edge, unless that is BOT_HAZARD_PACK_REACH_EXTRA_YD longer than
        // the way straight out.
        if (!bossFight && BotHazard::IsLastingGround(*candidate) && ResolveCombatPosture(me) == CombatPosture::Melee && PartyMemberNotTank(me))
        {
            // One that keeps to the summoner its order names has no other creature to strike.
            std::vector<BotHazard::ReachDisk> pack = hold.Ordered ? std::vector<BotHazard::ReachDisk>() : PackReach(me);
            BotHazard::EscapeShape const area = BotHazard::ShapeOf(me, *candidate);
            float const longestYd = std::max(0.0f, area.Radius + BotHazard::CLOSE_SPOT_CLEARANCE - me->GetExactDist2d(area.X, area.Y))
                + BOT_HAZARD_PACK_REACH_EXTRA_YD;
            std::erase_if(pack, [&](BotHazard::ReachDisk const& disk) { return me->GetExactDist2d(disk.X, disk.Y) > longestYd + disk.Radius; });
            uint32 closeQueries = 0;
            for (BotHazard::ReachSpot const& spot : BotHazard::ChooseReachSpots(query, pack))
            {
                if (spot.Spot.Travel > longestYd || blockedSpot(spot.Spot.X, spot.Spot.Y))
                    continue;
                if (closeQueries >= BOT_HAZARD_SPOT_QUERIES * BOT_HAZARD_GATE_REFUSALS_PER_QUERY)
                    break;
                if (cutOff(rejects, spot.Spot.X, spot.Spot.Y))
                    continue;
                uint32 const gateRefused = rejects.Move;
                float spotPathYd = 0.0f;
                bool const usable = EscapeSpotUsable(me, spot.OfVictim ? hold : VictimHold(), spot.Spot.X, spot.Spot.Y, pickedZ, &rejects, &spotPathYd);
                closeQueries += rejects.Move > gateRefused ? 1 : BOT_HAZARD_GATE_REFUSALS_PER_QUERY;
                if (!usable || (budgetYd >= 0.0f && spotPathYd > budgetYd))
                    continue;
                threat = candidate;
                x = spot.Spot.X;
                y = spot.Spot.Y;
                z = pickedZ;
                chosenKind = BotHazard::EscapeKind::Ring;
                chosenVictimYd = spot.Spot.VictimYd;
                chosenKeepsPosture = spot.Spot.KeepsPosture;
                chosenPathYd = spotPathYd;
                chosenClose = spot.OfVictim ? "victim" : "pack";
                _hazardHoldLimit = spot.OfVictim ? query.HoldLimit : std::numeric_limits<float>::max();
                break;
            }
            if (threat)
                break;
        }

        for (BotHazard::EscapeSpot const& spot : choice.Safe)
        {
            if (blockedSpot(spot.X, spot.Y))
                continue;
            if (queries >= BOT_HAZARD_SPOT_QUERIES * BOT_HAZARD_GATE_REFUSALS_PER_QUERY)
                break;
            if (cutOff(rejects, spot.X, spot.Y))
                continue;
            uint32 const gateRefused = rejects.Move;
            float spotPathYd = 0.0f;
            bool const usable = EscapeSpotUsable(me, hold, spot.X, spot.Y, pickedZ, &rejects, &spotPathYd);
            queries += rejects.Move > gateRefused ? 1 : BOT_HAZARD_GATE_REFUSALS_PER_QUERY;
            if (usable)
            {
                if (budgetYd >= 0.0f && spotPathYd > budgetYd)
                {
                    ++rejects.Late;
                    noteLate(spot, spotPathYd, false);
                    continue;
                }
                picked = &spot;
                pickedPathYd = spotPathYd;
                break;
            }
        }
        // No spot in time: the late in-hold spot is the choice (what a bot that cannot make it anywhere does).
        auto const takeLate = [&]() -> bool
        {
            if (threat || !hasLate)
                return false;
            threat = candidate;
            x = lateSpot.X;
            y = lateSpot.Y;
            z = lateZ;
            chosenKind = lateSpot.Kind;
            chosenCandidates = choice.Candidates;
            chosenSafe = uint32(choice.Safe.size());
            chosenVictimYd = lateSpot.VictimYd;
            chosenKeepsPosture = lateSpot.KeepsPosture;
            chosenLate = true;
            chosenHoldRelaxed = lateRelaxed;
            chosenPathYd = latePathYd;
            _hazardHoldLimit = lateRelaxed ? std::numeric_limits<float>::max() : query.HoldLimit;
            return true;
        };

        if (picked)
        {
            threat = candidate;
            x = picked->X;
            y = picked->Y;
            z = pickedZ;
            chosenKind = picked->Kind;
            chosenCandidates = choice.Candidates;
            chosenSafe = uint32(choice.Safe.size());
            chosenVictimYd = picked->VictimYd;
            chosenKeepsPosture = picked->KeepsPosture;
            chosenPathYd = pickedPathYd;
            _hazardHoldLimit = query.HoldLimit;
            break;
        }

        // A hazard a data row names (a creature reach row, a spell-area cast row), and every hazard during a
        // boss encounter (`InBossEncounter`), is a mechanic the fight expects the bot to walk out of, not one it fights
        // inside of: when no spot keeps the victim hold, a ranged bot (or a healer) may go out to its own casting reach
        // of the victim, and a melee bot - the tank included, whose victim follows it - may leave melee. A lasting
        // ground area (an area trigger or a dynamic object, never the victim itself) is the same: it ticks for as long
        // as the bot stands in it, so a melee bot steps out of melee rather than stay in it. Any other hazard keeps the
        // victim hold.
        bool const groundArea = !candidate->Frontal && !candidate->HasPoint && candidate->Source && candidate->Source != hold.Victim
            && (candidate->Source->IsAreaTrigger() || candidate->Source->IsDynObject());
        if ((candidate->IsDataRow() || bossFight || groundArea) && hold.Has)
        {
            CombatPosture const posture = ResolveCombatPosture(me);
            BotHazard::EscapeQuery relaxed = query;
            VictimHold relaxedHold = hold;
            // The tank of a boss that holds its ground keeps its melee reach: the boss does not follow it out and
            // swings its ranged attack at it there. An add that stands still is left for an area that strikes once.
            Creature* const heldBoss = hold.Victim ? hold.Victim->ToCreature() : nullptr;
            bool const keepsStillBoss = posture == CombatPosture::Melee && heldBoss && heldBoss->GetVictim() == me
                && sBotLfgMgr->IsPartyTank(me) && HoldsItsGround(heldBoss) && !(candidate->StrikesAtMs
                    && !heldBoss->isWorldBoss() && !BotDungeonDetail::IsEncounterBoss(heldBoss));
            if (posture == CombatPosture::Melee && !keepsStillBoss)
            {
                relaxed.HasVictim = false;
                relaxed.HasPreferArc = false;
                relaxed.PreferMin = 0.0f;
                relaxedHold.Has = false;
            }
            else if (!keepsStillBoss)
            {
                float const castRange = PostureReach(me, posture);
                relaxed.HoldLimit = std::max(hold.Limit, castRange + me->GetCombatReach() + hold.Victim->GetCombatReach());
                relaxedHold.Limit = relaxed.HoldLimit;
                relaxedHold.InMelee = false;
            }
            // A front arc or cast area that lands before the bot can walk out of it: the hold also reaches to just past its
            // radius, and the step straight out along the caster's bearing to the bot competes with the rings.
            if (budgetYd >= 0.0f && relaxed.HasVictim && !keepsStillBoss)
            {
                float sourceX = 0.0f;
                float sourceY = 0.0f;
                BotHazard::GetCentre(*candidate, sourceX, sourceY);
                float const arcRadius = candidate->Radius + me->GetCombatReach();
                float const exitYd = arcRadius + relaxed.Clearance + BOT_HAZARD_ARC_EXIT_YD;
                float dx = query.BotX - sourceX;
                float dy = query.BotY - sourceY;
                float const distance = std::hypot(dx, dy);
                if (distance < 0.5f)
                {
                    dx = std::cos(candidate->Facing);
                    dy = std::sin(candidate->Facing);
                }
                else
                {
                    dx /= distance;
                    dy /= distance;
                }
                relaxed.HasPrimary = true;
                relaxed.PrimaryKind = BotHazard::EscapeKind::Straight;
                relaxed.PrimaryX = sourceX + dx * exitYd;
                relaxed.PrimaryY = sourceY + dy * exitYd;
                float const victimToCentre = std::hypot(sourceX - relaxed.VictimX, sourceY - relaxed.VictimY);
                relaxed.HoldLimit = std::max(relaxed.HoldLimit, victimToCentre + exitYd + 0.5f);
                relaxedHold.Limit = relaxed.HoldLimit;
            }
            // A point hazard (a cast_spots spot) lands when the cast ends: the shortest step off it wins, not a spot
            // that keeps the posture band, which can be 20 yd away and is not reached in time. The same for a creature's cast area
            // once every spot of the first choice is late.
            if (candidate->HasPoint || (castArea && hasLate))
            {
                relaxed.OwnRings = true;
                relaxed.PreferMin = 0.0f;
                relaxed.HasPreferArc = false;
            }

            BotHazard::EscapeChoice relaxedChoice = BotHazard::ChooseEscapeSpot(relaxed);
            // A damage dealer of a dungeon party that leaves its victim's reach on trash stays with the pack: a spot in melee
            // reach of another creature fighting the party comes before a nearer spot out of every creature's reach.
            if (groundArea && !bossFight && ResolveCombatPosture(me) == CombatPosture::Melee && PartyMemberNotTank(me))
                BotHazard::PreferSpotsInReach(relaxed, relaxedChoice.Safe, PackReach(me), BOT_HAZARD_PACK_REACH_EXTRA_YD);
            // In the open world the victim follows the bot out: among the near spots of the first rank the one on the victim's side
            // has the fight go on soonest.
            if (groundArea && !relaxed.HasVictim && !me->GetMap()->IsDungeon() && !relaxedChoice.Safe.empty())
            {
                std::vector<BotHazard::EscapeSpot>& spots = relaxedChoice.Safe;
                constexpr float NEAR_SPOT_YD = 3.5f;
                std::size_t near = 1;
                while (near < spots.size() && spots[near].Travel >= spots[near - 1].Travel - 0.01f && spots[near].Travel <= spots[0].Travel + NEAR_SPOT_YD)
                    ++near;
                auto const rank = [&query](BotHazard::EscapeSpot const& spot)
                    { return spot.Travel + std::hypot(spot.X - query.VictimX, spot.Y - query.VictimY); };
                std::stable_sort(spots.begin(), spots.begin() + std::ptrdiff_t(near), [&rank](BotHazard::EscapeSpot const& left, BotHazard::EscapeSpot const& right)
                    { return rank(left) < rank(right); });
            }
            // A creature's cast area lands once and hard: at a drop or a wall the nearest spots are refused side by side, and
            // a way out on another side is asked before their neighbours.
            if (BotHazard::IsCastArea(*candidate) || BotHazard::StrikesSpot(*candidate))
                BotHazard::SpreadSpots(relaxedChoice.Safe, BOT_HAZARD_SPOT_SPREAD_YD);
            // A lasting ground area ticks for as long as the bot stands in it: when the best spots are refused (all of them past the
            // same drop), the other sides are asked before the bot stays inside.
            else if (groundArea)
                BotHazard::SpreadSpots(relaxedChoice.Safe, BOT_HAZARD_SPOT_SPREAD_YD, BOT_HAZARD_GROUND_SPOTS_FIRST);
            relaxedSafe = uint32(relaxedChoice.Safe.size());
            uint32 relaxedQueries = 0;
            for (BotHazard::EscapeSpot const& spot : relaxedChoice.Safe)
            {
                // A point hazard (a cast_spots spot) is a short step anywhere off the point, and the nearest ring spots
                // around a victim in a cluttered camp are often unreachable: it asks more of them.
                if (blockedSpot(spot.X, spot.Y))
                    continue;
                if (relaxedQueries >= BOT_HAZARD_SPOT_QUERIES * (candidate->HasPoint ? 4 : 2) * BOT_HAZARD_GATE_REFUSALS_PER_QUERY)
                    break;
                if (cutOff(rejects, spot.X, spot.Y))
                    continue;
                uint32 const gateRefused = rejects.Move;
                float spotPathYd = 0.0f;
                bool const usable = EscapeSpotUsable(me, relaxedHold, spot.X, spot.Y, pickedZ, &rejects, &spotPathYd);
                relaxedQueries += rejects.Move > gateRefused ? 1 : BOT_HAZARD_GATE_REFUSALS_PER_QUERY;
                if (usable)
                {
                    if (budgetYd >= 0.0f && spotPathYd > budgetYd)
                    {
                        ++rejects.Late;
                        if (castArea)
                            noteLate(spot, spotPathYd, true);
                        continue;
                    }
                    chosenPathYd = spotPathYd;
                    threat = candidate;
                    x = spot.X;
                    y = spot.Y;
                    z = pickedZ;
                    chosenKind = spot.Kind;
                    chosenCandidates = relaxedChoice.Candidates;
                    chosenSafe = uint32(relaxedChoice.Safe.size());
                    chosenVictimYd = std::hypot(x - query.VictimX, y - query.VictimY);
                    chosenKeepsPosture = false;
                    chosenHoldRelaxed = true;
                    // The kept-spot test below measures against this limit: a melee bot's relaxed spot has none.
                    _hazardHoldLimit = relaxed.HasVictim ? relaxed.HoldLimit : std::numeric_limits<float>::max();
                    break;
                }
            }
            if (threat)
                break;
            if (takeLate())
                break;
            if (!rooted && (BotHazard::IsCastArea(*candidate) || BotHazard::StrikesSpot(*candidate))
                && JumpOutOfStrike(*candidate, relaxedChoice.Safe, int32(std::max<int64>((BotHazard::StrikesSpot(*candidate) ? candidate->StrikesAtMs
                    : candidate->CastEndsAtMs) - int64(GameTime::GetGameTimeMS()), 0))))
                return true;

            // In a boss encounter a hazard with no fully safe spot is still left, to the spot with the most
            // clearance (the fewest shapes, then the shallowest depth inside them: `BotHazard::ChooseLeastBadSpots`),
            // when that is clearly better than where the bot stands. Trash keeps the refusal below.
            if (bossFight)
            {
                // The other members are no shapes: players have no collision, and members may share the least-bad
                // spot (a soak, stacked healing).
                BotHazard::EscapeQuery const& spread = relaxed;
                float const currentScore = BotHazard::ScoreSpotDepth(spread, query.BotX, query.BotY);
                uint32 leastCandidates = 0;
                std::vector<float> scores;
                std::vector<BotHazard::EscapeSpot> least = BotHazard::ChooseLeastBadSpots(spread, currentScore, leastCandidates, &scores);
                // The spot already picked stays while it is within LEAST_BAD_GAIN of the best one (no flapping between
                // two near-equal spots).
                // Any hazard's pick counts: two overlapping Echoes take turns as the worst candidate.
                if (!least.empty() && !_hazardLeastBadSource.IsEmpty() && getMSTimeDiff(_hazardLeastBadMs, getMSTime()) < 3000)
                {
                    float const keptScore = BotHazard::ScoreSpotDepth(spread, _hazardLeastBadX, _hazardLeastBadY);
                    if (keptScore <= scores.front() + BotHazard::LEAST_BAD_GAIN && keptScore < currentScore - BotHazard::LEAST_BAD_GAIN)
                    {
                        BotHazard::EscapeSpot kept = least.front();
                        kept.X = _hazardLeastBadX;
                        kept.Y = _hazardLeastBadY;
                        kept.Travel = std::hypot(kept.X - query.BotX, kept.Y - query.BotY);
                        least.insert(least.begin(), kept);
                        scores.insert(scores.begin(), keptScore);
                    }
                }
                // In the whole party's circle, and out of the way of a wandering creature, a spot whose straight way touches no creature comes
                // first: a touch throws the member out of the circle, or on into the next creature.
                if ((_soakCircle && _soakCircle->StandsGround) || candidate->Wanders)
                    BotHazard::PreferClearWays(least, scores, [&](BotHazard::EscapeSpot const& spot)
                        { return !BotHazard::WalkMeetsWanderer(me, hazards, spot.X, spot.Y); });
                uint32 leastQueries = 0;
                for (size_t i = 0; i < least.size(); ++i)
                {
                    BotHazard::EscapeSpot const& spot = least[i];
                    if (cutOff(rejects, spot.X, spot.Y))
                        continue;
                    if (leastQueries++ >= BOT_HAZARD_SPOT_QUERIES * 2)
                        break;
                    if (!EscapeSpotUsable(me, relaxedHold, spot.X, spot.Y, pickedZ))
                        continue;
                    threat = candidate;
                    x = spot.X;
                    y = spot.Y;
                    z = pickedZ;
                    chosenKind = spot.Kind;
                    chosenCandidates = leastCandidates;
                    chosenSafe = 0;
                    chosenVictimYd = std::hypot(x - query.VictimX, y - query.VictimY);
                    chosenKeepsPosture = false;
                    chosenHoldRelaxed = true;
                    _hazardHoldLimit = relaxed.HasVictim ? relaxed.HoldLimit : std::numeric_limits<float>::max();
                    bool const moved = std::hypot(_hazardLeastBadX - x, _hazardLeastBadY - y) > 1.5f;
                    _hazardLeastBadMs = getMSTime();
                    if (moved || _hazardLeastBadSource.IsEmpty())
                    {
                        _hazardLeastBadSource = candidate->Source->GetGUID();
                        _hazardLeastBadX = x;
                        _hazardLeastBadY = y;
                        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "least_bad").Str("source", BotHazard::GetSourceName(*candidate))
                            .UInt("spell_id", candidate->SpellId).UInt("reach_entry", candidate->ReachEntry)
                            .UInt("aura_spell_id", candidate->AuraSpellId).UInt("aura_trigger_spell_id", candidate->AuraTriggerSpellId).Real("radius", candidate->Radius)
                            .Real("score_now", currentScore).Real("score_spot", scores[i]).UInt("shapes", uint32(spread.Shapes.size()))
                            .UInt("candidates", leastCandidates).UInt("better", uint32(least.size())).Real("spot_x", x).Real("spot_y", y)
                            .Real("travel_yd", spot.Travel).Real("victim_yd", chosenVictimYd).Emit();
                    }
                    break;
                }
                if (threat)
                    break;
            }
        }

        if (takeLate())
            break;

        // This one cannot be left: drop it and ask the next candidate. What it does to the bot is ahead of it (`StuckStrikeOf`).
        if (BotHazard::StrikesSpot(*candidate) && candidate->Inside)
            _stuckStrike = { source, candidate->SpellId, candidate->StrikesAtMs, int64(GameTime::GetGameTimeMS()) };
        LogEscapeRefused(me, *candidate, hold, choice.Candidates, uint32(choice.Safe.size()), _hazardRefusedLogged, refusedNow,
            rejects, relaxedSafe);
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(),
            [source, spot](BotHazard::Hazard const& hazard) { return hazard.SameAs(source, spot); }),
            candidates.end());
    }

    _hazardRefusedLogged = std::move(refusedNow);

    // No other hazard moves the bot: one that escaped a sweep holds where it stands near the sweep's edge.
    if (!threat && sweepHold)
    {
        threat = &*sweepHold;
        x = me->GetPositionX();
        y = me->GetPositionY();
        chosenKind = BotHazard::EscapeKind::Ring;
        chosenCandidates = 0;
        chosenSafe = 0;
        chosenKeepsPosture = false;
        chosenHoldRelaxed = true;
        _hazardHoldLimit = std::numeric_limits<float>::max();
    }

    if (!threat)
    {
        if (_hazardAvoidActive)
        {
            _hazardAvoidActive = false;
            _hazardUrgentMs = 0;
            _hazardClearedSource = _hazardSource;
            _hazardClearedSpot = _hazardSpot;
            _hazardClearedMs = nowMs;
            _hazardSource.Clear();
            _hazardSpot = 0;
            _hazardHasMove = false;
            _hazardArrived = false;
            _hazardStrikeMs = 0;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "clear").Emit();
            if (_hazardKind == BotHazard::EscapeKind::Ordered)
                BotPlaceOrders::Left(me);
        }
        return UpdatePlaceOrder(query) || UpdateStrikeHold(hazards);
    }
    _strikeHoldSpot = 0;

    // A damage dealer leaves a creature's cast area late while a prison holds another member in it: the walk out is shorter than the
    // cast, and the prisoner cannot leave until its prison is broken. The prison it is ordered to break comes first, then any other.
    if (Spell const* const cast = !_hazardAvoidActive && BotHazard::IsCastArea(*threat) && threat->Source->ToUnit()
        ? threat->Source->ToUnit()->GetCurrentSpell(CURRENT_GENERIC_SPELL) : nullptr)
    {
        float centreX = 0.0f, centreY = 0.0f;
        BotHazard::GetCentre(*threat, centreX, centreY);
        // How long it can stay is the way to the strike's edge: the rest of the walk to its spot lies outside.
        float const outsideYd = BotHazard::ShapeOf(me, *threat).Radius + BotHazard::COMBAT_TRIGGER_MARGIN;
        float const atX = me->GetPositionX() - centreX, atY = me->GetPositionY() - centreY;
        auto const wayOutYd = [&](float toX, float toY, float pathYd)
        {
            float const dx = toX - me->GetPositionX(), dy = toY - me->GetPositionY();
            float const straightYd = std::hypot(dx, dy);
            return straightYd < 0.1f ? pathYd : std::max(0.0f, pathYd - straightYd) + std::min(straightYd, BotHazard::YardsOut(atX, atY, dx / straightYd, dy / straightYd, outsideYd));
        };
        float walkYd = wayOutYd(x, y, std::max(chosenPathYd, me->GetExactDist2d(x, y)));
        // The ordered place gathers the members and may lie on the far side: the straight way over the nearest edge decides then, where that is a spot of the
        // member's own (`stayed_for_prison`).
        if (float const atYd = std::hypot(atX, atY); chosenKind == BotHazard::EscapeKind::Ordered && atYd > 0.1f)
        {
            BotHazard::EscapeQuery own = query;
            own.HasVictim = false;
            float const spotYd = BotHazard::ShapeOf(me, *threat).Radius + query.Clearance + 0.1f;
            float const edgeX = centreX + atX / atYd * spotYd, edgeY = centreY + atY / atYd * spotYd;
            float edgeZ = me->GetPositionZ();
            float edgePathYd = 0.0f;
            if (BotHazard::IsEscapeSpotSafe(own, edgeX, edgeY) && EscapeSpotUsable(me, VictimHold(), edgeX, edgeY, edgeZ, nullptr, &edgePathYd))
                walkYd = std::min(walkYd, wayOutYd(edgeX, edgeY, std::max(edgePathYd, me->GetExactDist2d(edgeX, edgeY))));
        }
        CombatPosture const posture = ResolveCombatPosture(me);
        auto const view = [&](Creature const* prison)
        {
            BotHazard::StandingPrison standing;
            standing.HealthPct = prison->GetHealthPct();
            if (posture == CombatPosture::Melee && !me->IsWithinMeleeRange(prison))
                standing.ToYd = std::max(0.5f, me->GetExactDist2d(prison) - me->GetMeleeRange(prison));
            standing.OutYd = walkYd;
            if (standing.ToYd > 0.0f)
            {
                // It strikes from where its reach begins, on this side of the prison: the straight way out from there, and what the walk from here is longer than its own.
                float const share = std::min(1.0f, standing.ToYd / std::max(me->GetExactDist2d(prison), 0.1f));
                float const strikesX = atX + (prison->GetPositionX() - me->GetPositionX()) * share, strikesY = atY + (prison->GetPositionY() - me->GetPositionY()) * share;
                float const detourYd = std::max(0.0f, walkYd - std::max(0.0f, outsideYd - std::hypot(atX, atY)));
                standing.OutYd = std::max(0.0f, outsideYd - std::hypot(strikesX, strikesY)) + detourYd;
            }
            return standing;
        };
        Creature const* const ordered = OrderedPrison();
        std::vector<BotHazard::StandingPrison> standing;
        if (ordered)
            standing.push_back(view(ordered));
        int32 pick = BotHazard::PrisonToStayFor(standing, cast->GetTimer(), me->GetSpeed(MOVE_RUN));
        if (pick < 0)
        {
            standing.clear();
            for (Creature const* const prison : PrisonsAround(centreX, centreY, threat->Radius))
                standing.push_back(view(prison));
            pick = BotHazard::PrisonToStayFor(standing, cast->GetTimer(), me->GetSpeed(MOVE_RUN));
        }
        if (pick >= 0)
        {
            if (!_hazardStayMs || getMSTimeDiff(_hazardStayMs, nowMs) > PRISON_STAY_MEMORY_MS)
            {
                _hazardStayMs = nowMs ? nowMs : 1;
                BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "stay_for_prison").Str("source", BotHazard::GetSourceName(*threat))
                    .UInt("spell_id", threat->SpellId).Int("cast_left_ms", cast->GetTimer()).Real("path_yd", walkYd)
                    .Real("to_yd", standing[pick].ToYd).Bool("ordered", ordered != nullptr).Emit();
            }
            return false;
        }
    }

    _hazardKind = chosenKind;
    if (*chosenClose)
        _hazardSpotClearance = BotHazard::CLOSE_SPOT_CLEARANCE;
    else if (!keptSpot)
        _hazardSpotClearance = 0.0f;

    // When the effect the bot leaves strikes: until then no chase and no walk of the run replaces the escape (`MoveOwnerRefuses`).
    {
        int32 leftMs = 0;
        if (int64 const strikesAt = threat->LandsAtMs ? threat->LandsAtMs : BotHazard::StrikesSpot(*threat) ? threat->StrikesAtMs
            : BotHazard::IsCastArea(*threat) ? threat->CastEndsAtMs : 0)
            leftMs = int32(strikesAt - int64(GameTime::GetGameTimeMS()));
        else if (Unit* const caster = threat->Frontal ? threat->Source->ToUnit() : nullptr; caster && caster->GetVictim() != me)
            if (Spell const* const cast = caster->GetCurrentSpell(CURRENT_GENERIC_SPELL))
                leftMs = cast->GetTimer();
        _hazardStrikeMs = leftMs > 0 ? std::max<uint32>(nowMs + uint32(leftMs), 1) : 0;

        // A run that is still in the circle as it strikes: what it does to the bot is ahead of it (`StuckStrikeOf`).
        if (BotHazard::StrikesSpot(*threat) && leftMs > 0 && chosenLate)
        {
            float const walkYd = std::max(me->GetExactDist2d(x, y), 0.1f);
            float const outYd = BotHazard::YardsOut(me->GetPositionX() - threat->PointX, me->GetPositionY() - threat->PointY,
                (x - me->GetPositionX()) / walkYd, (y - me->GetPositionY()) / walkYd, threat->Radius + me->GetCombatReach());
            if (BotHazard::EscapeBudgetYd(BotPaceOrders::SpeedOver(me, uint32(leftMs)), leftMs, int32(BotTurn::LengthMs())) < outYd)
                _stuckStrike = { threat->Source->GetGUID(), threat->SpellId, threat->StrikesAtMs, int64(GameTime::GetGameTimeMS()) };
        }
    }

    // A *different* hazard starts a new episode even while the old one is still
    // up: the log names what the bot is actually leaving, not the first thing it
    // ever left.
    if (!_hazardAvoidActive || !threat->SameAs(_hazardSource, _hazardSpot))
    {
        _hazardAvoidActive = true;
        _hazardSource = threat->Source->GetGUID();
        _hazardSpot = threat->Spot;
        _hazardClearedSource.Clear();
        _hazardClearedSpot = 0;
        _hazardHasMove = false;
        _hazardArrived = false;

        std::string const source = BotHazard::GetSourceName(*threat);
        std::string const spell = BotHazard::GetSpellName(threat->SpellId);
        float threatX = 0.0f;
        float threatY = 0.0f;
        BotHazard::GetCentre(*threat, threatX, threatY);
        if (threat->Frontal)
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "front_arc").Str("source", source).Str("spell", spell)
                .Real("arc_deg", threat->HalfAngle * 2.0f * (180.0f / float(M_PI))).Real("radius", threat->Radius)
                .Str("chosen", BotHazard::GetEscapeKindName(chosenKind)).Str("own_why", ownWhy).UInt("candidates", chosenCandidates).UInt("safe", chosenSafe)
                .Real("spot_x", x).Real("spot_y", y).Real("victim_yd", chosenVictimYd).Real("limit_yd", hold.Has ? hold.Limit : 0.0f)
                .Bool("keeps_posture", chosenKeepsPosture).Bool("hold_relaxed", chosenHoldRelaxed).Bool("late", chosenLate)
                .Int("cast_left_ms", castLeftMs).Real("path_yd", chosenPathYd).Real("budget_yd", budgetYd).Emit();
        else
        {
            _lastGroundHazard.Ms = getMSTime() ? getMSTime() : 1;
            _lastGroundHazard.X = threatX;
            _lastGroundHazard.Y = threatY;
            _lastGroundHazard.Radius = threat->Radius;
            _lastGroundHazard.Noted = false;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "ground").Str("source", source).Str("spell", spell)
                .UInt("spell_id", threat->SpellId).UInt("trigger_spell_id", threat->TriggerSpellId).UInt("reach_entry", threat->ReachEntry)
                .UInt("aura_spell_id", threat->AuraSpellId).UInt("aura_trigger_spell_id", threat->AuraTriggerSpellId)
                .Real("radius", threat->Radius).Bool("point", threat->HasPoint).Real("hazard_x", threatX).Real("hazard_y", threatY)
                .Real("hazard_yd", BotHazard::GetHazardDistance(me, *threat)).Str("close", chosenClose)
                .Bool("rooted", rooted).Bool("late", chosenLate).Int("cast_left_ms", castLeftMs).Real("path_yd", chosenPathYd).Real("budget_yd", budgetYd)
                .Str("chosen", BotHazard::GetEscapeKindName(chosenKind)).Str("own_why", ownWhy).UInt("candidates", chosenCandidates).UInt("safe", chosenSafe)
                .Real("spot_x", x).Real("spot_y", y).Real("victim_yd", chosenVictimYd).Real("limit_yd", hold.Has ? hold.Limit : 0.0f)
                .Bool("keeps_posture", chosenKeepsPosture).Bool("hold_relaxed", chosenHoldRelaxed)
                .Str("mover", _mover.Name).UInt("mover_spell", _mover.Spell).Int("mover_ms", _mover.Ms ? int32(getMSTimeDiff(_mover.Ms, nowMs)) : -1)
                .UInt("active_type", uint32(me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
                .Bool("moving", me->isMoving()).Emit();
        }
    }

    // An escape already reached is held, not re-issued. The point generator ends on arrival, so a test on the
    // running generator alone re-issued the leg at the bot's own position on every tick for as long as the threat stayed
    // picked. A spot within the arrival radius of the previous order is the same order (the spot jitters between
    // updates); a bot within the arrival radius of the spot (2D, whatever the spot's height) has arrived
    // and stands. The held spot stays only while IsEscapeSpotSafe passes above; an unsafe one is replaced by a new pick
    // and moved to.
    constexpr float HAZARD_SPOT_ARRIVED_YD = BotHazard::SPOT_ARRIVED_YD;
    // An arc or a cast area that lands before the bot is out at an easy run: the movement spell goes first.
    bool const coneUrgent = threat->Frontal && castLeftMs >= 0 && budgetYd >= 0.0f && chosenPathYd > CONE_URGENT_SHARE * budgetYd;
    bool const areaUrgent = (BotHazard::IsCastArea(*threat) || BotHazard::StrikesSpot(*threat)) && castLeftMs > 0 && budgetYd >= 0.0f && chosenPathYd > CAST_AREA_URGENT_SHARE * budgetYd;
    bool const sameSpot = _hazardHasMove
        && std::hypot(_hazardMoveX - x, _hazardMoveY - y) < HAZARD_SPOT_ARRIVED_YD;
    // Another mover's point walk (a strafe for a cast) is not the escape: the escape's own walk ends at the spot, or at a
    // leg point of the walk to it.
    bool inFlight = sameSpot
        && me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
    // A dash or leap that carries the bot out (`UseWalkAbility`) ends at its own length, past the spot or short of it.
    bool const dashing = !me->GetMap()->IsDungeon() && me->HasUnitState(UNIT_STATE_CHARGING | UNIT_STATE_JUMPING);
    inFlight = inFlight || dashing;
    constexpr uint32 HAZARD_AGAIN_MS = 500;
    if (inFlight && !dashing && (!_hazardAgainMs || getMSTimeDiff(_hazardAgainMs, nowMs) >= HAZARD_AGAIN_MS) && me->IsSplineEnabled() && me->movespline->Initialized() && !me->movespline->Finalized())
    {
        G3D::Vector3 const end = me->movespline->FinalDestination();
        float walkX = end.x;
        float walkY = end.y;
        float walkZ = end.z;
        inFlight = BotHazard::MoveEndsAtSpot(true, end.x, end.y, x, y, HAZARD_SPOT_ARRIVED_YD)
            || (BotSteer::GetWalkTarget(me->GetGUID(), end, walkX, walkY, walkZ)
                && BotHazard::MoveEndsAtSpot(true, walkX, walkY, x, y, HAZARD_SPOT_ARRIVED_YD));
        if (!inFlight)
        {
            _hazardAgainMs = nowMs ? nowMs : 1;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "escape_again").Str("source", BotHazard::GetSourceName(*threat))
                .UInt("spell_id", threat->SpellId).Real("spot_x", x).Real("spot_y", y).Real("move_x", walkX).Real("move_y", walkY).Emit();
            // The steering still holds its walk to this spot: it plans again from here.
            BotSteer::Forget(me->GetGUID());
        }
    }
    BotHazard::EscapeQuery standing;
    standing.Clearance = BotHazard::SPOT_WALK_SHORT_CLEAR_YD;
    standing.Shapes = query.Shapes;
    for (BotHazard::EscapeShape& shape : standing.Shapes)
        shape.Clearance = -1.0f;
    float const spotYd = me->GetExactDist2d(x, y);
    bool const arrivedAtSpot = BotHazard::ArrivedAtSpot(spotYd, me->isMoving(), sameSpot && spotYd <= BotHazard::SPOT_WALK_SHORT_YD
        && BotHazard::IsEscapeSpotSafe(standing, me->GetPositionX(), me->GetPositionY()));

    // A cast that holds the bot in place (PointMovementGenerator.cpp:66/:153 refuse to launch
    // the spline while Unit::IsMovementPreventedByCasting, Unit.cpp:3376) keeps it standing in
    // the hazard until the cast ends. Per blocking spell: let it finish when it is about to land
    // or when it kills the hazard's own source (the escape point still goes out below; the
    // generator waits INTERRUPTED and launches the tick the cast ends), otherwise interrupt only
    // that slot - move-allowed casts and auto-repeat shots are left alone.
    // A bot already standing on its spot moves nowhere, so its cast is not in the way; nor does a rooted one until its root ends.
    bool const slowedByChannel = SlowedByChannel(me);
    if (!arrivedAtSpot && !rooted && (me->IsMovementPreventedByCasting() || slowedByChannel))
    {
        constexpr uint32 RUN_OUT_AHEAD_MS = 3000;       // about as long as a run out of an area takes
        float const runYdS = std::max(slowedByChannel ? BotPaceOrders::SteadySpeed(me) : BotPaceOrders::SpeedOver(me, RUN_OUT_AHEAD_MS), 1.0f);
        constexpr float HAZARD_SOURCE_LOW_HP_PCT = 20.0f;

        // When the hazard strikes the bot next, what that takes, and how long the bot walks until it is out.
        std::optional<BotHazard::GroundTick> const tick = BotHazard::NextGroundTick(me, threat->Source);
        int64 const strikesAtMs = std::max({ threat->StrikesAtMs, threat->CastEndsAtMs, threat->LandsAtMs });
        int32 const strikeMs = tick ? tick->InMs : strikesAtMs ? int32(std::max<int64>(strikesAtMs - int64(GameTime::GetGameTimeMS()), 0)) : -1;
        float const strikePct = tick ? tick->Damage * 100.0f / float(std::max<uint64>(me->GetMaxHealth(), 1)) : -1.0f;
        float centreX = 0.0f, centreY = 0.0f;
        BotHazard::GetCentre(*threat, centreX, centreY);
        float const straightYd = std::max(spotYd, 0.1f);
        float const outYd = threat->Frontal ? straightYd : BotHazard::YardsOut(me->GetPositionX() - centreX, me->GetPositionY() - centreY,
            (x - me->GetPositionX()) / straightYd, (y - me->GetPositionY()) / straightYd,
            threat->Radius + threat->SourceReach() + me->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN);
        int32 const outMs = int32((outYd + std::max(chosenPathYd - spotYd, 0.0f)) / runYdS * 1000.0f);

        // Every area that strikes at a known time where the bot stands, not only the one the escape was chosen for: a circle that ticks can lie over it.
        std::vector<BotHazard::DueStrike> dueStrikes;
        int32 firstStrikeMs = strikeMs;
        // Whether every other area over the bot strikes at a time that is known.
        bool timed = true;
        for (BotHazard::Hazard const& hazard : hazards)
        {
            int64 const dueAtMs = std::max({ hazard.StrikesAtMs, hazard.CastEndsAtMs, hazard.LandsAtMs });
            int64 const dueInMs = dueAtMs - int64(GameTime::GetGameTimeMS());
            if (hazard.Source && hazard.Inside && &hazard != threat && (hazard.Frontal || dueInMs <= 0))
                timed = false;
            if (!hazard.Source || hazard.Frontal || !hazard.Inside || dueInMs <= 0)
                continue;
            float dueX = 0.0f, dueY = 0.0f;
            BotHazard::GetCentre(hazard, dueX, dueY);
            float const dueYd = BotHazard::YardsOut(me->GetPositionX() - dueX, me->GetPositionY() - dueY, (x - me->GetPositionX()) / straightYd,
                (y - me->GetPositionY()) / straightYd, hazard.Radius + hazard.SourceReach() + me->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN);
            if (dueYd <= 0.0f)
                continue;
            dueStrikes.push_back({ int32(dueInMs), int32(dueYd / runYdS * 1000.0f) });
            firstStrikeMs = firstStrikeMs < 0 ? int32(dueInMs) : std::min(firstStrikeMs, int32(dueInMs));
        }

        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = me->GetCurrentSpell(slot);
            if (!spell)
                continue;

            SpellInfo const* const info = spell->GetSpellInfo();
            bool const preparing = spell->getState() == SPELL_STATE_PREPARING
                && info->InterruptFlags.HasFlag(SpellInterruptFlags::Movement);
            bool const slows = slowedByChannel && slot == CURRENT_CHANNELED_SPELL;
            bool const blocks = slows || (!me->CanCastSpellWhileMoving(info)
                && (preparing || (slot == CURRENT_CHANNELED_SPELL
                    && spell->getState() == SPELL_STATE_CHANNELING && !info->IsMoveAllowedChannel())));
            if (!blocks)
                continue;

            int32 const left = spell->GetTimer();
            std::string const source = BotHazard::GetSourceName(*threat);

            char const* why = nullptr;
            float targetHp = -1.0f;
            float const aheadPct = left <= BotHazard::CAST_GRACE_MS ? BotDefensiveOrders::AheadPctOf(me, uint32(std::max(left, 0) + BotHazard::CAST_LEAVE_LAG_MS + outMs)) : 0.0f;
            bool const outInTime = BotHazard::OutOfStrikesAfterCast(left, dueStrikes);
            if (!areaUrgent && outInTime && BotHazard::FinishesCast(left, outMs, strikeMs, me->GetHealthPct(), aheadPct, strikePct, timed))
                why = "grace";
            // A party boon's use (Den of Nalorakk's Burn Incense, 4 s) is finished in the ground and left after: a use
            // broken at a gather's stand is not ordered again there.
            else if (BotBoonOrders::HoldsBot(me))
                why = "boon_use";
            // A channel the caster walks under, however slowly, ends early for a strike it would not be out of in time.
            else if (slows && (!_hazardStrikeMs || left + BotHazard::CAST_LEAVE_LAG_MS + outMs <= int32(_hazardStrikeMs - nowMs)))
                why = "out_in_time";

            if (Unit const* const healed = why || slot != CURRENT_GENERIC_SPELL || !info->IsPositive() ? nullptr : spell->m_targets.GetUnitTarget())
            {
                // An arc, a line and a moving effect strike at a time of their own that nothing here knows.
                int32 const healStrikeMs = firstStrikeMs >= 0 ? firstStrikeMs : threat->Frontal || threat->Moving || threat->ReachEntry ? 0 : -1;
                if (healed->IsAlive() && healed->IsPlayer() && BotHealerReach::FinishesHeal(left, healed->GetHealthPct(), me->GetHealthPct(), healStrikeMs))
                    why = "heal";
            }

            if (Unit* const sourceUnit = threat->Source->ToUnit())
            {
                bool const targeted = spell->m_targets.GetUnitTargetGUID() == sourceUnit->GetGUID()
                    || (slot == CURRENT_CHANNELED_SPELL && me->m_unitData->ChannelObjects.FindIndex(sourceUnit->GetGUID()) >= 0);
                if (targeted)
                {
                    targetHp = sourceUnit->GetHealthPct();
                    if (!why && outInTime && targetHp <= HAZARD_SOURCE_LOW_HP_PCT)
                        why = "source_low_hp";
                }
            }

            if (why)
            {
                if (_hazardCastKey != spell->m_castId)
                {
                    _hazardCastKey = spell->m_castId;
                    BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "finish_cast").UInt("spell", info->Id)
                        .Str("why", why).UInt("left_ms", uint32(std::max(left, 0))).Real("target_hp", targetHp).Int("out_ms", outMs).Int("strike_ms", strikeMs).UInt("due_strikes", uint32(dueStrikes.size())).Int("first_strike_ms", firstStrikeMs)
                        .Real("strike_pct", strikePct).Real("ahead_pct", aheadPct).Real("hp_pct", me->GetHealthPct())
                        .Str("source", source).Emit();
                }
                continue;
            }

            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cancel_cast").UInt("spell", info->Id)
                .UInt("left_ms", uint32(std::max(left, 0))).Int("out_ms", outMs).Int("strike_ms", strikeMs).UInt("due_strikes", uint32(dueStrikes.size()))
                .Int("first_strike_ms", firstStrikeMs).Real("strike_pct", strikePct)
                .Real("ahead_pct", aheadPct).Real("hp_pct", me->GetHealthPct()).Str("source", source).Emit();
            me->InterruptSpell(slot, slot == CURRENT_CHANNELED_SPELL);
        }
    }


    if (arrivedAtSpot && me->isMoving() && me->IsSplineEnabled() && me->movespline->Initialized() && !me->movespline->Finalized())
    {
        G3D::Vector3 const end = me->movespline->FinalDestination();
        float walkX = end.x, walkY = end.y, walkZ = end.z;
        BotSteer::GetWalkTarget(me->GetGUID(), end, walkX, walkY, walkZ);
        if (BotHazard::HaltsAtSpot(true, me->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE,
                BotHazard::MoveEndsAtSpot(true, walkX, walkY, x, y, HAZARD_SPOT_ARRIVED_YD)))
        {
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "halt_at_spot").Str("source", BotHazard::GetSourceName(*threat))
                .UInt("spell_id", threat->SpellId).Real("spot_x", x).Real("spot_y", y).Real("move_x", walkX).Real("move_y", walkY).Emit();
            BotSteer::Forget(me->GetGUID());
            BotSteer::Halt(me);
        }
    }

    _hazardArrived = arrivedAtSpot;
    if (!sameSpot || !keptSpot)
        _hazardMoveYd = std::max(chosenPathYd, spotYd);
    if (!inFlight && !arrivedAtSpot)
    {
        _hazardHasMove = true;
        _hazardMoveX = x;
        _hazardMoveY = y;
        _hazardMoveZ = z;
        _hazardMoveRooted = rooted;
        BotSteer::Issue issue;
        _hazardUrgentMs = coneUrgent || areaUrgent ? (nowMs ? nowMs : 1) : 0;
        UseWalkAbility(x, y, z, sweepUrgent ? "sweep_outrun" : coneUrgent ? "cone_escape" : areaUrgent ? "area_escape" : "hazard_escape",
            sweepUrgent || coneUrgent || areaUrgent);
        if (!me->GetMap()->IsDungeon() && me->HasUnitState(UNIT_STATE_CHARGING | UNIT_STATE_JUMPING))
            return true;
        if (std::optional<BotGroundWalk::Step> const leg = EscapeBetweenTouches(x, y))
        {
            // The leg ends at a corner of the way: the escape sets out again from there.
            z = me->GetPositionZ();
            me->UpdateAllowedPositionZ(leg->X, leg->Y, z);
            BotSteer::MoveTo(me, leg->X, leg->Y, z, "hazard", &issue);
        }
        else
            BotSteer::MoveTo(me, x, y, z, "hazard", &issue);
        // The walk sets out in this update: a point move is launched by the next one, which comes late when the server is held up.
        if (issue.Issued)
            if (MovementGenerator const* const top = me->GetMotionMaster()->GetCurrentMovementGenerator(); top
                && top->GetMovementGeneratorType() == POINT_MOTION_TYPE && top->HasFlag(MOVEMENTGENERATOR_FLAG_INITIALIZATION_PENDING))
                me->GetMotionMaster()->Update(0);
        // The steering found no walk there (an obstacle the path does not see): the next tick picks another spot.
        if (issue.Blocked)
        {
            _hazardBlockedSpots.push_back({ x, y, nowMs });
            if (_hazardKind == BotHazard::EscapeKind::Ordered)
                BotPlaceOrders::Refuse(me, x, y);
            _hazardHasMove = false;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "spot_blocked").Real("spot_x", x).Real("spot_y", y)
                .UInt("blocked", uint32(_hazardBlockedSpots.size())).Emit();
        }
    }
    else if (!sameSpot)
    {
        _hazardHasMove = true;
        _hazardMoveX = x;
        _hazardMoveY = y;
        _hazardMoveZ = z;
        _hazardMoveRooted = rooted;
    }

    return true;
}

Unit* BotAI::MusterLanding(float x, float y) const
{
    // A landing this near the place, on a walk at least this long.
    constexpr float LAND_YD = 8.0f;
    constexpr float WALK_YD = 10.0f;
    Group const* const group = me->GetGroup();
    if (!group || me->GetExactDist2d(x, y) < WALK_YD)
        return nullptr;
    Unit* best = nullptr;
    for (GroupReference const& ref : group->GetMembers())
        if (Player* const member = ref.GetSource(); member && member != me && member->IsAlive() && member->IsInMap(me) && sBotLfgMgr->IsPartyTank(member))
            for (Unit* const attacker : member->getAttackers())
                if (attacker && attacker->IsAlive() && attacker->GetExactDist2d(x, y) <= LAND_YD && me->IsValidAttackTarget(attacker)
                    && (!best || attacker->GetExactDist2d(x, y) < best->GetExactDist2d(x, y)))
                    best = attacker;
    return best;
}

bool BotAI::UpdatePlaceOrder(BotHazard::EscapeQuery const& query)
{
    // A cast this near its end is finished before the walk.
    constexpr int32 PLACE_CAST_GRACE_MS = 1000;

    BotPlaceOrders::Answer const place = BotPlaceOrders::Standing(me, query);
    if (!place.Order)
        return false;
    // One that would die without a heal stays in the healer's reach and leaves a long cast for it.
    bool const reach = place.Need == BotPlacePlan::Need::Reach && !place.Stays;
    // No chase and no kick leads the member off again before the cast it gathers for has landed.
    if (place.Need == BotPlacePlan::Need::Muster)
        _musterMs = getMSTime();
    _placeWalkMs = 0;
    if (me->GetExactDist2d(place.X, place.Y) <= BotHazard::SPOT_ARRIVED_YD)
    {
        BotPlaceOrders::Arrived(me, place.Order);
        if (reach)
            return false;
        // The melee chase would carry the member back into the circle. A throw goes on.
        if (me->isMoving() && !Thrown())
        {
            me->GetMotionMaster()->Remove(CHASE_MOTION_TYPE);
            me->StopMoving();
        }
        return true;
    }
    // A rooted member casts on until the root ends: the walk sets out then.
    if (!me->HasUnitState(UNIT_STATE_ROOT) && (me->IsMovementPreventedByCasting() || SlowedByChannel(me)))
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = me->GetCurrentSpell(slot);
            if (!spell || (me->CanCastSpellWhileMoving(spell->GetSpellInfo()) && !SlowsItsCaster(spell->GetSpellInfo())))
                continue;
            if (reach || spell->GetTimer() <= (place.Need == BotPlacePlan::Need::Near ? place.SpareMs : PLACE_CAST_GRACE_MS))
                return false;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cancel_cast").UInt("spell", spell->GetSpellInfo()->Id)
                .UInt("left_ms", uint32(std::max(spell->GetTimer(), 0))).Str("source", "place").Emit();
            me->InterruptSpell(slot, slot == CURRENT_CHANNELED_SPELL);
        }
    if (!reach)
        _placeWalkMs = std::max<uint32>(getMSTime(), 1);
    if (_placeOrderId != place.Order)
    {
        _placeOrderId = place.Order;
        BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "place").Str("need", BotPlacePlan::NeedName(place.Need))
            .Str("chosen", BotHazard::GetEscapeKindName(BotHazard::EscapeKind::Ordered)).UInt("order_id", uint32(place.Order))
            .Real("spot_x", place.X).Real("spot_y", place.Y).Real("path_yd", place.PathYd).Emit();
    }
    // Beside the healer before a throw no landing at an enemy is asked for: it would end on the near side of the caster.
    if (place.Need == BotPlacePlan::Need::Muster && BotPullApproachOrders::MusterMs(me) >= 0)
        if (Unit* const beside = MusterLanding(place.X, place.Y))
            if (UseWalkAbility(beside->GetPositionX(), beside->GetPositionY(), beside->GetPositionZ(), "muster", false, beside))
                return true;
    BotSteer::Issue issue;
    BotSteer::MoveTo(me, place.X, place.Y, place.Z, "place", &issue);
    // The steering has no leg left for the last of the way: the walk has ended there.
    if (issue.Blocked && BotHazard::ArrivedAtSpot(me->GetExactDist2d(place.X, place.Y), me->isMoving(), true))
    {
        BotPlaceOrders::Arrived(me, place.Order);
        return !reach;
    }
    if (issue.Blocked)
        BotPlaceOrders::Refuse(me, place.X, place.Y);
    return !issue.Blocked;
}
