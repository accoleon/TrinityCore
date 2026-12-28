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
#include "BotSoakOrders.h"
#include "ChallengeModeRun.h"
#include "GameTime.h"
#include "Log.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "den_of_nalorakk.h"
#include "enemy_recast.h"
#include <algorithm>
#include <any>
#include <array>
#include <cmath>
#include <limits>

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
    SPELL_FROZEN_TEMPEST_HIT        = 1235658, // one tick's damage on every player
    SPELL_FROZEN_TEMPEST_OUTSIDE    = 1297749,
    SPELL_RIMESHATTER               = 1263585, // creates areatrigger 40313 (6 s)
    SPELL_RIMESHATTER_HIT           = 1263590, // damage in the circle when it ends
    SPELL_RIME_DETONATION           = 1263597, // damage and root on every player, when the circle ends with nobody in it
    SPELL_BLIZZARDS_WRATH           = 1236289  // periodic damage to a player in the blizzard round the arena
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

// One cycle, from the engage and again 12.5 s after each Frozen Tempest starts casting: 63.1 s in all.
constexpr Milliseconds TIMER_GLACIAL_TORMENT       = 7s;
constexpr Milliseconds TIMER_RAGING_SQUALL         = 13s;
constexpr Milliseconds TIMER_SHATTERING_FROSTSPIKE = 25200ms;
constexpr Milliseconds TIMER_FROZEN_TEMPEST        = 50600ms;
constexpr Milliseconds TEMPEST_CAST_AND_AURA       = 12s;
constexpr Milliseconds TEMPEST_TO_NEXT_CYCLE       = 12500ms;
constexpr Milliseconds CAST_RETRY                  = 500ms;

// The energy bar gains 2.6 a second from the engage and from the end of each Frozen Tempest, which empties it; full after 39 s, it
// stays full until the storm is over.
constexpr int32 ENERGY_MAX                         = 100;
constexpr float ENERGY_PER_SECOND                  = 2.6f;

constexpr float EYE_RADIUS = 10.0f;         // areatrigger 40573 (37817 on the other difficulties)
constexpr float TEMPEST_KNOCKBACK_XY = 4.0f;
constexpr float TEMPEST_KNOCKBACK_Z  = 2.0f;

// The two Fractured Shivercores land 15 yd from the boss at right angles to its facing, 1 s after Shattering Frostspike.
constexpr float FROSTSPIKE_DISTANCE = 15.0f;
constexpr float FROSTSPIKE_RADIUS = 4.0f;          // to the player's own centre
constexpr Milliseconds FROSTSPIKE_DELAY = 1s;
constexpr float FROSTSPIKE_EDGE_SLACK = 1.5f;   // how far past the blizzard's edge an icicle still lands

constexpr float RAGING_SQUALL_TOUCH = 2.5f;     // centre to centre
constexpr float RAGING_SQUALL_DRIFT = 3.0f;     // a Raging Squall mills about its landing spot, at most this far from it

constexpr float RIMESHATTER_RADIUS = 5.0f;      // areatrigger 40313
constexpr float RIMESHATTER_SPREAD = 10.0f;     // from the dead core

constexpr Milliseconds SHROUD_FIRST = 2s;

constexpr float BLIZZARD_REACH = 70.0f;         // players this far from the boss are checked against the edge
constexpr uint32 BLIZZARD_CHECK_MS = 250;

// The inner edge of the blizzard round the arena (Blizzard's Wrath starts past it), clockwise from the west.
constexpr std::array<std::pair<float, float>, 23> BlizzardEdge =
{{
    { 4542.0f, -5203.5f }, { 4545.0f, -5196.0f }, { 4548.0f, -5193.0f }, { 4554.0f, -5190.7f }, { 4557.0f, -5182.5f },
    { 4563.0f, -5179.3f }, { 4570.0f, -5179.0f }, { 4584.0f, -5178.4f }, { 4599.0f, -5178.3f }, { 4602.0f, -5180.4f },
    { 4605.0f, -5183.0f }, { 4611.0f, -5189.4f }, { 4617.0f, -5195.5f }, { 4620.0f, -5205.4f }, { 4614.0f, -5237.0f },
    { 4608.0f, -5244.0f }, { 4590.0f, -5247.7f }, { 4584.0f, -5244.0f }, { 4578.0f, -5238.8f }, { 4566.0f, -5236.8f },
    { 4554.0f, -5228.8f }, { 4548.0f, -5220.0f }, { 4543.0f, -5212.0f }
}};

/// Whether \a pos is on the arena side of the blizzard's edge, or at most \a slackYd past it.
bool IsInArena(Position const& pos, float slackYd = 0.0f)
{
    float const x = pos.GetPositionX();
    float const y = pos.GetPositionY();
    bool inside = false;
    float edgeYd = std::numeric_limits<float>::max();
    for (std::size_t i = 0, j = BlizzardEdge.size() - 1; i < BlizzardEdge.size(); j = i++)
    {
        auto const& [ax, ay] = BlizzardEdge[i];
        auto const& [bx, by] = BlizzardEdge[j];
        if ((ay > y) != (by > y) && x < (bx - ax) * (y - ay) / (by - ay) + ax)
            inside = !inside;
        float const dx = bx - ax;
        float const dy = by - ay;
        float const t = std::clamp(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy), 0.0f, 1.0f);
        edgeYd = std::min(edgeYd, std::hypot(x - (ax + t * dx), y - (ay + t * dy)));
    }
    return inside || edgeYd <= slackYd;
}

/// The point \a distance yards from \a center at \a angle (absolute), on the ground.
Position GroundPoint(WorldObject const* center, Position const& from, float distance, float angle)
{
    Position pos = from;
    pos.m_positionX += distance * std::cos(angle);
    pos.m_positionY += distance * std::sin(angle);
    center->UpdateGroundPositionZ(pos.m_positionX, pos.m_positionY, pos.m_positionZ);
    return pos;
}

/// Ends \a spell on \a unit. An immunity takes off only what an aura does and puts it back on as it ends: the aura itself has to go.
void EndAura(Unit* unit, uint32 spell)
{
    unit->RemoveOwnedAura(spell);
    unit->RemoveAurasDueToSpell(spell);
}

void EndAuraOnPlayers(Map* map, uint32 spell)
{
    map->DoOnPlayers([spell](Player* player) { EndAura(player, spell); });
}
}

using namespace SentinelOfWinter;

// 244100 - Sentinel of Winter
struct boss_sentinel_of_winter : public BossAI, public ScriptedCastTimeline
{
    boss_sentinel_of_winter(Creature* creature) : BossAI(creature, DATA_SENTINEL_OF_WINTER) { }

    void Reset() override
    {
        _Reset();
        _pendingSpell = 0;
        _blizzardTimer = 0;
        _energyMs = 0;
        me->SetPowerType(POWER_ENERGY);
        me->SetMaxPower(POWER_ENERGY, ENERGY_MAX);
        me->SetPower(POWER_ENERGY, 0);
        me->RemoveUnitFlag2(UNIT_FLAG2_REGENERATE_POWER);
        me->SetControlled(false, UNIT_STATE_ROOT);
        me->SetCanMelee(true);
        // It stands until it is hit: players walk up to it and fight beside it without waking it.
        me->SetReactState(REACT_DEFENSIVE);
    }

    // The hits a running Frozen Tempest still deals, for the bot healer's predictor: its aura is on the boss, and the cast that
    // led to it is over.
    void GetUpcomingCasts(std::vector<UpcomingCast>& out) const override
    {
        AuraEffect const* const storm = me->GetAuraEffect(SPELL_FROZEN_TEMPEST, EFFECT_0);
        if (!storm || !storm->GetRemainingTicks())
            return;
        Milliseconds const period(std::max<int32>(1, storm->GetPeriod()));
        UpcomingCast hit;
        hit.SpellId = SPELL_FROZEN_TEMPEST_HIT;
        hit.Kind = Target::Aoe;
        hit.Hits = storm->GetRemainingTicks();
        hit.HitInterval = period;
        hit.FirstHit = std::max(0ms, Milliseconds(storm->GetBase()->GetDuration()) - period * int64(hit.Hits - 1));
        out.push_back(hit);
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
        EndAuraOnPlayers(me->GetMap(), SPELL_FROZEN_TEMPEST_OUTSIDE);
        EndAuraOnPlayers(me->GetMap(), SPELL_GLACIAL_TORMENT_DOT);
        EndAuraOnPlayers(me->GetMap(), SPELL_BLIZZARDS_WRATH);
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
        summons.DespawnAll();
        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        // The storm ends with the boss: its eye would put the outside aura on whoever walks out of it.
        me->RemoveAreaTrigger(SPELL_FROZEN_TEMPEST);
        EndAuraOnPlayers(me->GetMap(), SPELL_FROZEN_TEMPEST_OUTSIDE);
        EndAuraOnPlayers(me->GetMap(), SPELL_GLACIAL_TORMENT_DOT);
        EndAuraOnPlayers(me->GetMap(), SPELL_BLIZZARDS_WRATH);
        EndAuraOnPlayers(me->GetMap(), SPELL_SNOWDRIFT_AURA);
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

    // Blizzard's Wrath is a matter of where a player stands: past the edge it runs, back inside it ends.
    void UpdateBlizzard(uint32 diff)
    {
        _blizzardTimer += diff;
        if (_blizzardTimer < BLIZZARD_CHECK_MS)
            return;
        _blizzardTimer = 0;

        for (MapReference const& ref : me->GetMap()->GetPlayers())
        {
            Player* player = ref.GetSource();
            if (!player || !player->IsInWorld())
                continue;

            bool const outside = player->IsAlive() && !player->IsGameMaster() && player->IsInCombatWith(me)
                && me->GetExactDist2d(player) <= BLIZZARD_REACH && !IsInArena(*player);
            if (outside == player->HasAura(SPELL_BLIZZARDS_WRATH))
                continue;

            if (outside)
                me->CastSpell(player, SPELL_BLIZZARDS_WRATH, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
            else
                EndAura(player, SPELL_BLIZZARDS_WRATH);
            LogLine(Trinity::StringFormat("Blizzard's Wrath {} {} at {:.1f} {:.1f}", outside ? "starts on" : "ends on", player->GetName(),
                player->GetPositionX(), player->GetPositionY()));
        }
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
        UpdateBlizzard(diff);
        _energyMs += diff;
        me->SetPower(POWER_ENERGY, std::min(ENERGY_MAX, int32(float(_energyMs / IN_MILLISECONDS) * ENERGY_PER_SECOND)));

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
                    // The boss holds still at the centre of the eye and does not swing while the storm lasts; the next cycle starts
                    // from the storm, so a refused Frozen Tempest schedules neither.
                    if (!CastEvent(eventId, "Frozen Tempest", SPELL_FROZEN_TEMPEST, DoCastAOE(SPELL_FROZEN_TEMPEST)))
                        break;
                    me->SetControlled(true, UNIT_STATE_ROOT);
                    me->SetCanMelee(false);
                    events.ScheduleEvent(EVENT_TEMPEST_END, TEMPEST_CAST_AND_AURA);
                    ScheduleCycle(TEMPEST_TO_NEXT_CYCLE);
                    break;
                case EVENT_TEMPEST_END:
                    _energyMs = 0;
                    me->SetControlled(false, UNIT_STATE_ROOT);
                    me->SetCanMelee(true);
                    EndAuraOnPlayers(me->GetMap(), SPELL_FROZEN_TEMPEST_OUTSIDE);
                    // The storm clears the floor: the Snowdrifts, and the Rimeshatter circles without their hit.
                    me->RemoveAreaTrigger(SPELL_SNOWDRIFT);
                    me->RemoveAreaTrigger(SPELL_RIMESHATTER);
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
    uint32 _blizzardTimer = 0;
    uint32 _energyMs = 0;           // since the energy bar was last empty
};

// 244696 - Raging Squall: drifts about the spot it landed on for the 90 s of its summon and hits players it touches
struct npc_sentinel_raging_squall : public ScriptedAI
{
    npc_sentinel_raging_squall(Creature* creature) : ScriptedAI(creature) { }

    void IsSummonedBy(WorldObject* /*summoner*/) override
    {
        me->SetReactState(REACT_PASSIVE);
        me->SetFaction(16);
        me->SetImmuneToAll(true);
        me->SetUnitFlag(UNIT_FLAG_UNINTERACTIBLE);
        me->GetMotionMaster()->MoveRandom(RAGING_SQUALL_DRIFT);

        _scheduler.Schedule(500ms, [this](TaskContext task)
        {
            std::list<Player*> players;
            me->GetPlayerListInGrid(players, RAGING_SQUALL_TOUCH);
            for (Player* player : players)
            {
                if (me->GetExactDist2d(player) > RAGING_SQUALL_TOUCH)
                    continue;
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

// areatrigger 40313 (created by 1263585): Rimeshatter. When its 6 s end it hits the players inside; with nobody inside it
// bursts over every player instead (Rime Detonation).
struct at_sentinel_rimeshatter : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    bool HasSource() const { return !_source.IsEmpty(); }

    /// \a source: the dead Fractured Shivercore whose hits the circle deals; \a damageFactor: the keystone's share of its damage while it lived.
    void SetSource(ObjectGuid source, float damageFactor)
    {
        _source = source;
        _damageFactor = damageFactor;
    }

    void OnRemove() override
    {
        // Removed before its time (the Frozen Tempest's end, the fight's end): it lands nothing.
        Unit* caster = at->GetCaster();
        if (!caster || !caster->IsAlive() || !caster->IsInCombat() || int32(at->GetTimeSinceCreated()) + 500 < at->GetTotalDuration())
            return;

        std::vector<ObjectGuid> soakers;
        for (MapReference const& ref : at->GetMap()->GetPlayers())
            if (Player const* player = ref.GetSource())
                if (player->IsInWorld() && player->IsAlive() && player->GetExactDist2d(at) <= RIMESHATTER_RADIUS + player->GetCombatReach())
                    soakers.push_back(player->GetGUID());

        TC_LOG_INFO("scripts.nalorakk", "[{}] Sentinel of Winter {} instance {}: Rimeshatter at {:.1f} {:.1f} ends with {} players inside{}",
            GameTime::GetGameTimeMS(), caster->GetGUID().ToString(), caster->GetInstanceId(), at->GetPositionX(), at->GetPositionY(), soakers.size(),
            soakers.empty() ? ": Rime Detonation 1263597" : "");
        BotSoakOrders::NoteCastLanded(at, at->GetGUID(), SPELL_RIMESHATTER, soakers);
        // The boss deals them where the corpse is gone, with the keystone's share of its own aura.
        Unit* const corpse = ObjectAccessor::GetCreature(*at, _source);
        Unit* const source = corpse ? corpse : caster;
        CastSpellExtraArgs args(TRIGGERED_FULL_MASK);
        if (corpse && !corpse->IsAlive())
            args.SetCustomArg(_damageFactor);
        source->CastSpell(at->GetPosition(), SPELL_RIMESHATTER_HIT, args);
        if (soakers.empty())
            source->CastSpell(at->GetPosition(), SPELL_RIME_DETONATION, args);
    }

private:
    ObjectGuid _source;
    float _damageFactor = 1.0f;
};

// 1263590 - Rimeshatter, 1263597 - Rime Detonation: dealt by the dead Fractured Shivercore, whose Challenger's Might ended with it. The cast
// carries the factor the aura had.
class spell_sentinel_rimeshatter_damage : public SpellScript
{
    PrepareSpellScript(spell_sentinel_rimeshatter_damage);

    void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit* /*victim*/, int32& /*damage*/, int32& /*flatMod*/, float& pctMod)
    {
        if (float const* const factor = std::any_cast<float>(&GetSpell()->m_customArg))
            pctMod *= *factor;
    }

    void Register() override
    {
        CalcDamage += SpellCalcDamageFn(spell_sentinel_rimeshatter_damage::CalculateDamage);
    }
};

// 244759 - Fractured Shivercore: casts Winter's Shroud over and over (enemy_recast.h) until killed; its death leaves a Snowdrift and a
// Rimeshatter circle. It follows its victim while an interrupt keeps it from casting: in the Mythic+ logs both stand where they
// landed until the first interrupt and end beside the boss
struct npc_sentinel_fractured_shivercore : public ScriptedAI, public ScriptedCastTimeline
{
    npc_sentinel_fractured_shivercore(Creature* creature) : ScriptedAI(creature) { SetCombatMovement(false); }

    void IsSummonedBy(WorldObject* summoner) override
    {
        _summonerGuid = summoner->GetGUID();
        _nextShroudMs = GameTime::GetGameTimeMS() + SHROUD_FIRST.count();
        me->SetFaction(16);
        DoZoneInCombat();
    }

    // The next Winter's Shroud, for the bot healer's predictor.
    void GetUpcomingCasts(std::vector<UpcomingCast>& out) const override
    {
        if (!_nextShroudMs || !me->IsAlive())
            return;
        uint32 const now = GameTime::GetGameTimeMS();
        Milliseconds due(_nextShroudMs > now ? _nextShroudMs - now : 0);
        if (Spell const* current = me->GetCurrentSpell(CURRENT_GENERIC_SPELL))
            due = std::max(due, Milliseconds(current->GetRemainingCastTime()));
        due = std::max(due, duration_cast<Milliseconds>(me->GetSpellHistory()->GetRemainingSchoolLockout(SPELL_SCHOOL_MASK_FROST)));
        UpcomingCast cast;
        cast.SpellId = SPELL_WINTERS_SHROUD;
        cast.Due = due;
        cast.Kind = Target::Aoe;
        out.push_back(cast);
    }

    void JustDied(Unit* /*killer*/) override
    {
        _nextShroudMs = 0;
        // The boss creates the Snowdrift and the circle, so both outlive this corpse; the circle's hits come from the corpse.
        Unit* summoner = ObjectAccessor::GetUnit(*me, _summonerGuid);
        if (!summoner || !summoner->IsAlive() || !summoner->IsInCombat())
            return;

        summoner->CastSpell(me->GetPosition(), SPELL_SNOWDRIFT, TRIGGERED_FULL_MASK);

        Position spot = me->GetPosition();
        for (uint32 attempt = 0; attempt < 10; ++attempt)
        {
            Position const candidate = GroundPoint(me, me->GetPosition(), RIMESHATTER_SPREAD * std::sqrt(rand_norm()), frand(0.0f, 2.0f * float(M_PI)));
            if (!IsInArena(candidate))
                continue;
            spot = candidate;
            break;
        }
        SpellCastResult const result = summoner->CastSpell(spot, SPELL_RIMESHATTER, TRIGGERED_FULL_MASK);
        for (AreaTrigger* const circle : summoner->GetAreaTriggers(SPELL_RIMESHATTER))
            if (at_sentinel_rimeshatter* const ai = dynamic_cast<at_sentinel_rimeshatter*>(circle->AI()); ai && !ai->HasSource())
                ai->SetSource(me->GetGUID(), _damageFactor);
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Fractured Shivercore {} died: Rimeshatter {} at {:.1f} {:.1f}, {:.1f} yd from it, result {}",
            GameTime::GetGameTimeMS(), me->GetInstanceId(), me->GetGUID().ToString(), uint32(SPELL_RIMESHATTER), spot.GetPositionX(),
            spot.GetPositionY(), me->GetExactDist2d(spot), uint32(result));
    }

    void UpdateAI(uint32 /*diff*/) override
    {
        _damageFactor = float(ChallengeModeRun::GetDamageFactor(me));
        if (!UpdateVictim() || !_nextShroudMs)
            return;

        uint32 const now = GameTime::GetGameTimeMS();
        if (now < _nextShroudMs)
            return;

        if (!_lastBeginMs)
            _lastBeginMs = now;
        _nextShroudMs = DenOfNalorakkRecast::NextTry(_lastBeginMs, now);
        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        SpellCastResult const result = DoCastAOE(SPELL_WINTERS_SHROUD);
        if (result == SPELL_CAST_OK)
        {
            _lastBeginMs = now;
            _nextShroudMs = DenOfNalorakkRecast::NextTry(now, now);
            if (!IsCombatMovementAllowed())
            {
                SetCombatMovement(true);
                DoStartMovement(me->GetVictim());
            }
        }
        TC_LOG_INFO("scripts.nalorakk", "[{}] i{} Fractured Shivercore {}: Winter's Shroud {} result {}", now, me->GetInstanceId(),
            me->GetGUID().ToString(), uint32(SPELL_WINTERS_SHROUD), uint32(result));
    }

private:
    ObjectGuid _summonerGuid;
    float _damageFactor = 1.0f;     // the keystone's share of its damage while it lives: its death ends the aura that gives it
    uint32 _nextShroudMs = 0;
    uint32 _lastBeginMs = 0;
};

// 1235548 - Glacial Torment
class spell_sentinel_glacial_torment : public SpellScript
{
    PrepareSpellScript(spell_sentinel_glacial_torment);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_GLACIAL_TORMENT_DOT });
    }

    // The creature's current target is never picked while anyone else can be.
    void SelectTargets(std::list<WorldObject*>& targets)
    {
        if (Unit const* victim = GetCaster()->GetVictim(); victim && targets.size() > 1)
            targets.remove_if([victim](WorldObject const* target) { return target == victim; });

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
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sentinel_glacial_torment::SelectTargets, EFFECT_0, TARGET_UNIT_SRC_AREA_ENEMY);
        OnEffectHitTarget += SpellEffectFn(spell_sentinel_glacial_torment::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 1235623 - Raging Squall: one impact lands where each player stood when the cast began
class spell_sentinel_raging_squall : public SpellScript
{
    PrepareSpellScript(spell_sentinel_raging_squall);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_RAGING_SQUALL_IMPACT });
    }

    void OnPrecast() override
    {
        for (ThreatReference const* ref : GetCaster()->GetThreatManager().GetUnsortedThreatList())
            if (Unit const* victim = ref->GetVictim())
                if (victim->IsPlayer() && victim->IsAlive())
                    _spots.push_back(victim->GetPosition());
        if (Creature const* creature = GetCaster()->ToCreature())
            BotHazard::NoteCastSpots(creature, GetSpell(), _spots);
    }

    void HandleDummy(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        TC_LOG_INFO("scripts.nalorakk", "[{}] Sentinel of Winter {} instance {}: Raging Squall {} impacts {}", GameTime::GetGameTimeMS(),
            caster->GetGUID().ToString(), caster->GetInstanceId(), _spots.size(), uint32(SPELL_RAGING_SQUALL_IMPACT));
        for (Position const& spot : _spots)
            caster->CastSpell(spot, SPELL_RAGING_SQUALL_IMPACT, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        _spots.clear();
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sentinel_raging_squall::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
    }

private:
    std::vector<Position> _spots;
};

// 1235783 - Shattering Frostspike: effects 0 and 1 are the two icicles, one on each side of the boss
class spell_sentinel_shattering_frostspike : public SpellScript
{
    PrepareSpellScript(spell_sentinel_shattering_frostspike);

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_FROSTSPIKE_IMPACT });
    }

    void HandleDummy(SpellEffIndex effIndex)
    {
        Unit* caster = GetCaster();
        float const angle = caster->GetOrientation() + (effIndex == EFFECT_0 ? 0.5f : -0.5f) * float(M_PI);
        // A point past the arena is pulled in toward the boss by quarters.
        Position spot = caster->GetPosition();
        for (float share : { 1.0f, 0.75f, 0.5f, 0.25f })
        {
            Position const candidate = GroundPoint(caster, caster->GetPosition(), FROSTSPIKE_DISTANCE * share, angle);
            if (!IsInArena(candidate, FROSTSPIKE_EDGE_SLACK))
                continue;
            spot = candidate;
            break;
        }
        TC_LOG_INFO("scripts.nalorakk", "[{}] Sentinel of Winter {} instance {}: Shattering Frostspike impact {} at {:.1f} {:.1f}, {:.1f} yd from the boss", GameTime::GetGameTimeMS(),
            caster->GetGUID().ToString(), caster->GetInstanceId(), uint32(SPELL_FROSTSPIKE_IMPACT), spot.GetPositionX(), spot.GetPositionY(),
            caster->GetExactDist2d(spot));
        BotHazard::NotePendingImpact(caster, spot.GetPositionX(), spot.GetPositionY(), FROSTSPIKE_RADIUS - DEFAULT_PLAYER_COMBAT_REACH, SPELL_FROSTSPIKE_IMPACT,
            uint32(FROSTSPIKE_DELAY.count()));
        caster->m_Events.AddEventAtOffset([caster, spot]()
        {
            if (caster->IsAlive() && caster->IsInCombat())
                caster->CastSpell(spot, SPELL_FROSTSPIKE_IMPACT, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
        }, FROSTSPIKE_DELAY);
    }

    void Register() override
    {
        OnEffectLaunch += SpellEffectFn(spell_sentinel_shattering_frostspike::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
        OnEffectLaunch += SpellEffectFn(spell_sentinel_shattering_frostspike::HandleDummy, EFFECT_1, SPELL_EFFECT_DUMMY);
    }
};

// 1235795 - Shattering Frostspike (the impact)
class spell_sentinel_frostspike_impact : public SpellScript
{
    PrepareSpellScript(spell_sentinel_frostspike_impact);

    void FilterTargets(std::list<WorldObject*>& targets)
    {
        // The area search adds each member's combat reach to the radius, and more when the boss moves.
        if (WorldLocation const* const dest = GetExplTargetDest())
            targets.remove_if([dest](WorldObject const* target) { return target->GetExactDist2d(*dest) > FROSTSPIKE_RADIUS; });
    }

    void Register() override
    {
        OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_sentinel_frostspike_impact::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
    }
};

/// The Frozen Tempest's areatrigger \a at ends: the bots ordered to stand in the eye are told who stood in it.
void NoteTempestEnd(AreaTrigger* at)
{
    std::vector<ObjectGuid> inEye;
    for (MapReference const& ref : at->GetMap()->GetPlayers())
        if (Player const* player = ref.GetSource())
            if (player->IsInWorld() && player->IsAlive() && player->GetExactDist2d(at) <= EYE_RADIUS)
                inEye.push_back(player->GetGUID());
    BotSoakOrders::NoteCastLanded(at, at->GetGUID(), SPELL_FROZEN_TEMPEST, inEye);
}

// areatrigger 40573 (Normal) / 37817: the eye of the Frozen Tempest. A player outside it takes Frozen Tempest's
// periodic frost damage (1297749); the aura ends on re-entering.
struct at_sentinel_tempest_eye : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnUnitEnter(Unit* unit) override
    {
        if (unit->IsPlayer())
            EndAura(unit, SPELL_FROZEN_TEMPEST_OUTSIDE);
    }

    void OnUnitExit(Unit* unit, AreaTriggerExitReason reason) override
    {
        if (!unit->IsPlayer() || reason == AreaTriggerExitReason::ByExpire)
            return;

        if (Unit* caster = at->GetCaster())
            caster->CastSpell(unit, SPELL_FROZEN_TEMPEST_OUTSIDE, CastSpellExtraArgs(TRIGGERED_FULL_MASK));
    }

    void OnRemove() override
    {
        NoteTempestEnd(at);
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

            // A player the eye's areatrigger holds (a cylinder: by his own position) is inside: the eye takes the aura off
            // only as he enters, so one given to a player it holds already would stay on him to the storm's end.
            float dist = player->GetExactDist2d(caster);
            bool const outside = dist > EYE_RADIUS;
            if (!outside)
                EndAura(player, SPELL_FROZEN_TEMPEST_OUTSIDE);
            else if (!player->HasAura(SPELL_FROZEN_TEMPEST_OUTSIDE))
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
        NoteTempestEnd(at);
        // 1297749 has no duration of its own: it ends with the storm, whichever of the storm's last tick and the
        // boss's EVENT_TEMPEST_END comes later.
        EndAuraOnPlayers(at->GetMap(), SPELL_FROZEN_TEMPEST_OUTSIDE);
    }

private:
    uint32 _timer = 0;
};

// areatrigger 37676 (created by 1234314): Snowdrift. The players inside are slowed and not pushed (1235841).
struct at_sentinel_snowdrift : AreaTriggerAI
{
    using AreaTriggerAI::AreaTriggerAI;

    void OnCreate(Spell const* /*creatingSpell*/) override
    {
        // 1234314 has no duration of its own: the drift lasts until the next Frozen Tempest
        // ends or the fight does.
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
        // Drifts overlap: who leaves one inside another keeps the aura.
        if (Unit const* const caster = at->GetCaster())
            for (AreaTrigger const* const other : caster->GetAreaTriggers(SPELL_SNOWDRIFT))
                if (other != at && !other->IsRemoved() && other->GetInsideUnits().contains(unit->GetGUID()))
                    return;
        EndAura(unit, SPELL_SNOWDRIFT_AURA);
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
    RegisterSpellScript(spell_sentinel_frostspike_impact);
    RegisterSpellScript(spell_sentinel_rimeshatter_damage);

    RegisterAreaTriggerAI(at_sentinel_tempest_eye);
    RegisterAreaTriggerAI(at_sentinel_tempest_storm);
    RegisterAreaTriggerAI(at_sentinel_snowdrift);
    RegisterAreaTriggerAI(at_sentinel_rimeshatter);
}
