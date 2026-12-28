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
#include "BotPullApproachOrders.h"
#include "BotAI.h"
#include "BotConfig.h"
#include "BotEncounter.h"
#include "BotEventLog.h"
#include "BotGroundWalk.h"
#include "BotHazardMgr.h"
#include "BotLfgMgr.h"
#include "BotPullJail.h"
#include "BotAIInternal.h"
#include "BotRotationMgr.h"
#include "BotThrowLanding.h"
#include "BotHealerReach.h"
#include "BotMeleeSpot.h"
#include "BotDispelPlanner.h"
#include "BotInstanceController.h"
#include "GameTime.h"

namespace
{

    // How close a ranged damage dealer stands to a target behind a targeting-interference cloud
    // (`BotAI::UpdateInterferenceClose`): a cloud is centred on the unit that carries it, so a few
    // yards off that unit's combat reach is inside it.
    constexpr float BOT_INTERFERENCE_CLOSE_YARDS = 3.0f;

    // The party healer's tank-anchored spot (`BotAI::UpdateHealerSpot`). The spot is re-picked when
    // the anchor walked more than this far from where it stood at the pick (a tank holding a mob still
    // shuffles a yard or two; a tank that drags the pack to a new corner is a new fight geometry) ...
    constexpr float BOT_HEALER_SPOT_ANCHOR_MOVE_YARDS = 6.0f;
    // ... never more often than this, and never while a cast or channel is in progress.
    constexpr uint32 BOT_HEALER_SPOT_REPICK_MS = 1000;
    // The healer is "at" its spot within this distance (the point move's own arrival slack and a tank's push).
    constexpr float BOT_HEALER_SPOT_ARRIVED_YARDS = 2.0f;
    // Candidate bearings per ring, and how many of the best-scored candidates get a real path (the
    // `PathGenerator` call is the expensive part of a pick).
    constexpr uint32 BOT_HEALER_SPOT_BEARINGS = 16;
    // How far a ring candidate may lie off its ring and a path candidate off its path point (random, drawn
    // once per pick).
    constexpr float BOT_SPOT_RING_JITTER_YD = 0.75f;
    constexpr float BOT_SPOT_PATH_JITTER_YD = 0.75f;
    constexpr uint32 BOT_HEALER_SPOT_PATHS = 8;
    // A mob "in melee of the healer" for the re-pick and the score: its reach plus this margin.
    constexpr float BOT_HEALER_SPOT_MELEE_MARGIN = 3.0f;

    // How often an in-instance damage dealer in combat re-tests its line of sight to the party
    // healer, the tank and its victim (`BotAI::TrackPartySight`); a `Combat.spacing.party_sight` row is
    // written on a change only.
    constexpr uint32 BOT_PARTY_SIGHT_MS = 500;

    /// A stand kept out of a jailer's strike lies this far outside its area, a new one twice as far: the tank's steps carry the jailer along.
    constexpr float BOT_STAND_STRIKE_MARGIN_YD = 1.5f;

    // An in-instance ranged damage dealer or party healer in a group stands where it is while it sees
    // and reaches the units it has to (`BotAI::UpdateStandSpot`). Its stand is tested this often ...
    constexpr uint32 BOT_STAND_TEST_MS = 500;
    // ... a miss has to last this long before the bot moves (a mob running in, a member stepping past a pillar) ...
    constexpr uint32 BOT_STAND_MISS_GRACE_MS = 1500;
    // ... a pick that found no point waits this long before the next one ...
    constexpr uint32 BOT_STAND_NONE_RETRY_MS = 3000;
    // A raid healer's stand counts this many of the most hurt members (`BotAI::UpdateStandSpot`).
    constexpr size_t BOT_RAID_STAND_SOFT_NEEDS = 5;
    // ... the healer's "members it heals" are the members below this health ...
    constexpr float BOT_STAND_HURT_PCT = 90.0f;
    // ... a point is rejected within a resting creature's aggro radius (`Creature::GetAttackDistance`) plus this ...
    constexpr float BOT_STAND_RESTING_MARGIN_YARDS = 5.0f;
    // ... the resting creatures are searched this far around the bot (the far ring plus the widest aggro radius) ...
    constexpr float BOT_STAND_RESTING_SEARCH_YARDS = 90.0f;
    // ... and the points of a path are sampled this far apart.
    constexpr float BOT_STAND_PATH_STEP_YARDS = 2.0f;

    // A melee damage dealer re-picks its angle only after a miss lasting `BOT_STAND_MISS_GRACE_MS`, and a
    // pick that found no angle seeing the healer is not re-run for this long.
    constexpr uint32 BOT_MELEE_SPOT_NONE_RETRY_MS = 5000;
    /// How far (yd, horizontal) \a info throws a unit away from its caster: the largest of its knock-back effects that hit an area
    /// around the caster (`Spell::EffectKnockBack`: speed xy = misc value / 10, speed z = the effect value / 10, a ballistic
    /// flight); 0 for a spell with none.
    float RadialKnockYd(SpellInfo const* info)
    {
        return RadialKnockOf(info).LevelYd();
    }

    /// How far (yd, horizontal) the knockback a creature casts around itself throws a unit standing at its melee reach:
    /// the largest of its SmartAI casts' and creature spells'. 0 for a creature with none. Read once per creature entry.
    float RadialKnockYd(Creature const* creature)
    {
        static std::mutex lock;
        static std::unordered_map<uint32, float> byEntry;
        uint32 const entry = creature->GetEntry();
        {
            std::lock_guard<std::mutex> guard(lock);
            if (auto const found = byEntry.find(entry); found != byEntry.end())
                return found->second;
        }
        std::set<uint32> spells;
        for (uint32 const spell : creature->m_spells)
            if (spell)
                spells.insert(spell);
        for (SmartScriptHolder const& holder : sSmartScriptMgr->GetScript(int32(entry), SMART_SCRIPT_TYPE_CREATURE))
            if (holder.action.type == SMART_ACTION_CAST && holder.action.cast.spell)
                spells.insert(holder.action.cast.spell);
        float knockYd = 0.0f;
        for (uint32 const spell : spells)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE))
                knockYd = std::max(knockYd, RadialKnockYd(info));
        std::lock_guard<std::mutex> guard(lock);
        byEntry[entry] = knockYd;
        return knockYd;
    }
}


void BotAI::ResolvePartySightRoles(Player*& healer, Player*& tank) const
{
    healer = nullptr;
    tank = nullptr;
    Group* const group = me->GetGroup();
    if (!group)
        return;
    // The party's tank (`BotLfgMgr::IsPartyTank`) and healer (the member `ResolveCombatPosture` puts in the healer
    // posture), alive and on the bot's map; the first of each.
    for (GroupReference const& reference : group->GetMembers())
        if (Player* member = reference.GetSource())
            if (member != me && member->IsAlive() && member->IsInMap(me))
            {
                if (!tank && sBotLfgMgr->IsPartyTank(member))
                    tank = member;
                else if (!healer && HoldsHealerPosture(member))
                    healer = member;
            }
}

void BotAI::TrackPartySight(uint32 now)
{
    if (!sBotEventLog->Enabled())
        return;

    // A damage dealer (not the tank, not the healer) in combat in an instance, in a group.
    bool eligible = me->IsAlive() && me->IsInCombat() && me->GetGroup() && me->GetMap()->IsDungeon();
    if (eligible && !_partySight.Active)
        eligible = !sBotLfgMgr->IsPartyTank(me) && !HoldsHealerPosture(me);
    if (eligible && _partySight.Active && now < _partySight.NextMs)
        return;

    char const* what = nullptr;
    if (!eligible)
    {
        if (!_partySight.Active)
            return;
        what = "end";
    }
    _partySight.NextMs = now + BOT_PARTY_SIGHT_MS;

    Player* healer = nullptr;
    Player* tank = nullptr;
    ResolvePartySightRoles(healer, tank);
    Unit* const victim = me->GetVictim();
    Map const* const map = me->GetMap();
    float const x = me->GetPositionX(), y = me->GetPositionY(), z = me->GetPositionZ();
    float const ez = BotSteer::EyeZ(map, me->GetPhaseShift(), x, y, z, me->GetCollisionHeight());
    int32 const healerLos = healer ? (BotEyesMeet(map, me->GetPhaseShift(), x, y, ez, healer) ? 1 : 0) : 0;
    int32 const tankLos = tank ? (BotEyesMeet(map, me->GetPhaseShift(), x, y, ez, tank) ? 1 : 0) : 0;
    int32 const victimLos = victim ? (BotEyesMeet(map, me->GetPhaseShift(), x, y, ez, victim) ? 1 : 0) : 0;

    if (!what)
    {
        if (!_partySight.Active)
            what = "start";
        else if (healerLos != _partySight.HealerLos || tankLos != _partySight.TankLos || victimLos != _partySight.VictimLos)
            what = "change";
        else
            return;
    }

    BotEvent("Combat", "spacing", "party_sight").Bot(me).Str("what", what)
        .Str("healer", healer ? healer->GetName() : std::string("none")).UInt("healer_los", uint32(healerLos))
        .Real("healer_yd", healer ? me->GetExactDist(healer) : 0.0f)
        .Str("tank", tank ? tank->GetName() : std::string("none")).UInt("tank_los", uint32(tankLos))
        .Real("tank_yd", tank ? me->GetExactDist(tank) : 0.0f)
        .Str("victim", victim ? victim->GetName() : std::string("none")).UInt("victim_los", uint32(victimLos))
        .Real("victim_yd", victim ? me->GetExactDist(victim) : 0.0f)
        .Real("x", x).Real("y", y).Real("z", z).Emit();

    _partySight.Active = eligible;
    _partySight.HealerLos = healerLos;
    _partySight.TankLos = tankLos;
    _partySight.VictimLos = victimLos;
}

bool BotAI::TakeBandLineOfSight(Unit* target, float maxRange)
{
    _nextBandLosMs = getMSTime() + BOT_COMBAT_BAND_RETRY_MS;

    PathGenerator path(me);
    if (!path.CalculatePath(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), false)
        || (path.GetPathType() & PATHFIND_NOPATH))
        return false;

    // Walk the path from the bot in 1 yd steps; the first point inside the band's far edge that the
    // target sees is the stand. The target's own spot always sees itself, so a path that reaches it
    // ends with a stand.
    Movement::PointsArray const& points = path.GetPath();
    G3D::Vector3 stand;
    bool found = false;
    for (size_t i = 1; i < points.size() && !found; ++i)
    {
        G3D::Vector3 const from = points[i - 1];
        G3D::Vector3 const to = points[i];
        float const length = (to - from).length();
        uint32 const steps = std::max<uint32>(1, uint32(std::ceil(length)));
        for (uint32 step = 1; step <= steps; ++step)
        {
            G3D::Vector3 const at = from + (to - from) * (float(step) / float(steps));
            if (target->GetExactDist(at.x, at.y, at.z) > maxRange)
                continue;
            if (target->IsWithinLOS(at.x, at.y, at.z))
            {
                stand = at;
                found = true;
                break;
            }
        }
    }
    if (!found)
        return false;

    float const standRange = target->GetExactDist(stand.x, stand.y, stand.z);
    // One yard inside the stand, so the band's own too-close test does not fire on arrival.
    _bandLosMinRange = std::max(0.0f, standRange - 1.0f);
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "take_line_of_sight").Str("target", target->GetName())
        .UInt("entry", target->GetEntry()).Real("from_yd", me->GetDistance(target)).Real("stand_yd", standRange)
        .Real("walk_yd", me->GetExactDist(stand.x, stand.y, stand.z)).Emit();
    {
        float dx = stand.x, dy = stand.y, dz = stand.z;
        BotEncounter::DetourFor(me, dx, dy, dz);
        if (MayMove(MoveOwner::Stand, "interference_stand"))
            me->GetMotionMaster()->MovePoint(0, dx, dy, dz);
    }
    return true;
}

bool BotAI::InterferenceRefusesCasts(Unit const* target, uint32& auraId) const
{
    // The same four loops as `Spell::CheckCast` for a non-melee spell without SPELL_ATTR2_IGNORE_LINE_OF_SIGHT.
    auraId = 0;
    if (!target || target == me)
        return false;
    // `Spell::CheckCast` asks `IsFriendlyTo` of the aura's caster; an aura whose caster is gone is no friend here.
    auto hostileCaster = [this](AuraEffect const* effect)
    {
        Unit const* const caster = effect->GetCaster();
        return !caster || !me->IsFriendlyTo(caster);
    };
    for (AuraEffect const* effect : me->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ENEMY_TARGETING))
        if (hostileCaster(effect) && !target->HasAura(effect->GetId(), effect->GetCasterGUID()))
            return auraId = effect->GetId(), true;
    for (AuraEffect const* effect : target->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ENEMY_TARGETING))
        if (hostileCaster(effect) && !me->HasAura(effect->GetId(), effect->GetCasterGUID()))
            return auraId = effect->GetId(), true;
    for (AuraEffect const* effect : me->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ALL_TARGETING))
        if (!target->HasAura(effect->GetId(), effect->GetCasterGUID()))
            return auraId = effect->GetId(), true;
    for (AuraEffect const* effect : target->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ALL_TARGETING))
        if (!me->HasAura(effect->GetId(), effect->GetCasterGUID()))
            return auraId = effect->GetId(), true;
    return false;
}

bool BotAI::InterferencePresent(Unit const* target) const
{
    for (Unit const* unit : { static_cast<Unit const*>(me), target })
    {
        if (!unit)
            continue;
        if (!unit->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ALL_TARGETING).empty())
            return true;
        for (AuraEffect const* effect : unit->GetAuraEffectsByType(SPELL_AURA_INTERFERE_ENEMY_TARGETING))
        {
            Unit const* const caster = effect->GetCaster();
            if (!caster || !me->IsFriendlyTo(caster))
                return true;
        }
    }
    return false;
}

void BotAI::ReleaseInterferenceClose(char const* reason, Unit const* target)
{
    if (_interferenceTarget.IsEmpty())
        return;
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "interference_release").Str("reason", reason)
        .Str("target", target ? target->GetName() : std::string("none")).UInt("entry", target ? target->GetEntry() : 0)
        .UInt("aura_id", _interferenceAuraId).Real("distance", target ? me->GetDistance(target) : -1.0f).Emit();
    _interferenceTarget.Clear();
    _interferenceAuraId = 0;
    _nextInterferenceMoveMs = 0;
}

namespace
{
    /// Whether \a source is \a caster or an area trigger of it.
    bool ComesFrom(WorldObject const* source, ObjectGuid caster)
    {
        if (caster.IsEmpty() || !source)
            return false;
        AreaTrigger const* const areaTrigger = source->ToAreaTrigger();
        return source->GetGUID() == caster || (areaTrigger && areaTrigger->GetCasterGuid() == caster);
    }
}

bool BotAI::InterferenceCloseKeeps(WorldObject const* source) const
{
    return ComesFrom(source, _interferenceTarget) || ComesFrom(source, _crossingSource);
}

uint32 BotAI::InterferenceBetween(Unit const* target, ObjectGuid& source) const
{
    source.Clear();
    uint32 auraId = 0;
    if (!InterferenceRefusesCasts(target, auraId))
        return 0;
    for (Unit const* unit : { static_cast<Unit const*>(me), target })
        for (AuraType const type : { SPELL_AURA_INTERFERE_ENEMY_TARGETING, SPELL_AURA_INTERFERE_ALL_TARGETING })
            for (AuraEffect const* effect : unit->GetAuraEffectsByType(type))
                if (effect->GetId() == auraId && !(unit == me ? target : me)->HasAura(auraId, effect->GetCasterGUID()))
                    source = effect->GetCasterGUID();
    return auraId;
}

bool BotAI::CanCross(Unit const* other, ObjectGuid source, ObjectGuid striker /*= ObjectGuid::Empty*/) const
{
    if (!me->IsAlive() || !other || me->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_CONFUSED | UNIT_STATE_FLEEING)
        || me->HasAuraType(SPELL_AURA_MOD_ROOT) || me->HasAuraType(SPELL_AURA_MOD_ROOT_2))
        return false;
    switch (MoveOwnerLive())
    {
        case MoveOwner::Liquid:
        case MoveOwner::Breath:
        case MoveOwner::Soak:
        case MoveOwner::Intercept:
        case MoveOwner::Arena:
        case MoveOwner::WalkOut:
        case MoveOwner::Cover:
        case MoveOwner::Way:
        case MoveOwner::Ride:
            return false;
        default:
            break;
    }
    constexpr uint32 AheadMs = 1000;
    constexpr float StepYd = 5.0f;
    std::vector<BotHazard::Hazard> hazards = BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE);
    std::erase_if(hazards, [&](BotHazard::Hazard const& hazard)
    {
        return hazard.Source == me || (!hazard.Frontal && ComesFrom(hazard.Source, source)) || (BotHazard::IsCastArea(hazard) && ComesFrom(hazard.Source, striker))
            || BotHazard::ImpactNotDue(me, hazard);
    });
    float const angle = me->GetAbsoluteAngle(other);
    // A strike round its caster that the walk itself leads out of before it lands.
    std::erase_if(hazards, [&](BotHazard::Hazard const& hazard)
    {
        if (hazard.Frontal || !hazard.CastEndsAtMs || !BotHazard::IsCastArea(hazard))
            return false;
        float x = 0.0f, y = 0.0f;
        BotHazard::GetCentre(hazard, x, y);
        float const radius = hazard.Radius + hazard.SourceReach() + me->GetCombatReach() + BotHazard::COMBAT_TRIGGER_MARGIN;
        float const exitYd = BotDispelPlan::ExitYd(x - me->GetPositionX(), y - me->GetPositionY(), std::cos(angle), std::sin(angle), radius);
        return exitYd > 0.0f && exitYd < me->GetExactDist2d(other) && BotDispelPlan::LeavesInTime(exitYd, me->GetSpeed(MOVE_RUN), hazard.CastEndsAtMs - int64(GameTime::GetGameTimeMS()));
    });
    if (std::ranges::any_of(hazards, [](BotHazard::Hazard const& hazard) { return hazard.Inside; }))
        return false;
    float const yd = std::min(StepYd, me->GetExactDist2d(other));
    return !EncounterSpotHazardAhead(me, hazards, nullptr, me->GetPositionX() + std::cos(angle) * yd, me->GetPositionY() + std::sin(angle) * yd, AheadMs);
}

bool BotAI::WalksToHeal(Player const* bot)
{
    BotAI const* const ai = bot ? dynamic_cast<BotAI const*>(bot->GetAI()) : nullptr;
    return ai && !ai->_crossingToward.IsEmpty() && ai->MoveOwnerLive() == MoveOwner::Stand;
}

bool BotAI::UpdateDispelCrossing()
{
    BotDispelPlan::Crossing crossing;
    if (me->IsAlive() && me->IsInCombat())
        if (BotControllerRef const controller = BotControllerRef::OfObject(me))
            if (BotDispelPlan::Crossing const* const ordered = controller->DispelLane().CrossingOf(me->GetGUID()))
                crossing = *ordered;
    bool const asked = !crossing.Bearer.IsEmpty();
    Unit* const other = asked ? ObjectAccessor::GetUnit(*me, crossing.Toward()) : nullptr;
    bool const goes = other && other->IsAlive() && CanCross(other, crossing.Source, crossing.Striker);
    uint32 const now = getMSTime();
    if (!goes)
    {
        if (!_crossingToward.IsEmpty())
        {
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "crossing_end").Str("why", asked ? "held" : "need_gone")
                .UInt("ms", getMSTimeDiff(_crossingSinceMs, now)).Emit();
            _crossingSource.Clear();
            _crossingToward.Clear();
            ReleaseMove(MoveOwner::Stand);
        }
        return false;
    }
    ObjectGuid source;
    uint32 const bar = InterferenceBetween(other, source);
    if (_crossingToward.IsEmpty())
    {
        _crossingSinceMs = now;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "crossing").Str("toward", other->GetName()).Bool("bearer", crossing.BearerWalks).Bool("heals", crossing.Heals).Bool("reaches", crossing.Reaches).Bool("frees", crossing.Frees)
            .UInt("aura", crossing.Aura).UInt("bar_aura", crossing.BarAura).Bool("inside", me->HasAura(crossing.BarAura, crossing.Source))
            .Real("yd", me->GetExactDist2d(other)).Emit();
    }
    _crossingSource = crossing.Source;
    _crossingToward = other->GetGUID();
    bool const farOff = crossing.Reaches && (!me->IsWithinDistInMap(other, BotHealerReach::KeepYd(sBotRotationMgr->HealRange(me))) || !me->IsWithinLOSInMap(other));
    // The escape gives the feet up: what it leaves is the cloud itself, or its place apart from the others.
    ReleaseMove(MoveOwner::Hazard, "crossing");
    ClaimMove(MoveOwner::Stand, "UpdateDispelCrossing", now + MOVE_CLAIM_HOLD_MS);
    if (bar || farOff)
        EncounterMoveTo(other->GetPositionX(), other->GetPositionY(), other->GetPositionZ(), "dispel_crossing", false);
    else if (me->isMoving() && MayMove(MoveOwner::Stand, "dispel_crossing"))
    {
        me->GetMotionMaster()->MoveIdle();
        me->StopMoving();
    }
    return true;
}

bool BotAI::UpdateInterferenceClose(Unit* target)
{
    if (!_interferenceTarget.IsEmpty() && _interferenceTarget != target->GetGUID())
        ReleaseInterferenceClose("target_changed", ObjectAccessor::GetUnit(*me, _interferenceTarget));

    uint32 auraId = 0;
    bool const refused = InterferenceRefusesCasts(target, auraId);
    if (_interferenceTarget.IsEmpty())
    {
        if (!refused)
            return false;
        _interferenceTarget = target->GetGUID();
        _interferenceAuraId = auraId;
        _nextInterferenceMoveMs = 0;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "interference_close").Str("target", target->GetName())
            .UInt("entry", target->GetEntry()).UInt("aura_id", auraId).Real("distance", me->GetDistance(target))
            .Bool("bot_has_aura", me->HasAura(auraId)).Bool("target_has_aura", target->HasAura(auraId)).Emit();
    }
    else if (!refused && !InterferencePresent(target))
    {
        ReleaseInterferenceClose("aura_gone", target);
        return false;
    }

    // A player's cast is broken by its own movement, so a close is not issued over a cast in progress;
    // the installed chase is not re-issued while it holds this target (`MoveChase` restarts the generator).
    MotionMaster* const motion = me->GetMotionMaster();
    AbstractFollower const* const chase = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE
        ? dynamic_cast<AbstractFollower const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE))
        : nullptr;
    bool const chasingTarget = chase && chase->GetTarget() == target;
    float const range = me->GetDistance(target);
    uint32 const now = getMSTime();
    bool const stuck = range > BOT_INTERFERENCE_CLOSE_YARDS + CONTACT_DISTANCE && me->IsStopped();
    if (!_faceHold.Active && !me->HasUnitState(UNIT_STATE_CASTING) && now >= _nextInterferenceMoveMs
        && (!chasingTarget || stuck))
    {
        if (MayMove(MoveOwner::Assist, "interference_close") && !BotSteer::SteerBeyondHorizon(me, target, "chase"))
            motion->MoveChase(target, ChaseRange(0.0f, BOT_INTERFERENCE_CLOSE_YARDS));
        _nextInterferenceMoveMs = now + BOT_COMBAT_BAND_RETRY_MS;
    }
    return true;
}

Player* BotAI::ResolveHealerSpotAnchor(Unit* target, char const*& role) const
{
    Group* const group = me->GetGroup();
    if (!group)
        return nullptr;

    // The party's tank (`BotLfgMgr::IsPartyTank`, the role `ResolveCombatPosture` puts in melee), alive and
    // on the healer's map.
    for (GroupReference const& reference : group->GetMembers())
        if (Player* member = reference.GetSource())
            if (member != me && member->IsAlive() && member->IsInMap(me) && sBotLfgMgr->IsPartyTank(member))
            {
                role = "tank";
                return member;
            }

    // No live tank: the member the enemy is attacking is the one that needs the heals.
    if (Unit* const victim = target->GetVictim())
        if (Player* const member = victim->ToPlayer())
            if (member != me && member->IsAlive() && member->IsInMap(me) && member->GetGroup() == group)
            {
                role = "victim";
                return member;
            }

    return nullptr;
}

bool BotAI::PickHealerSpot(Player* anchor, char const* role, Unit* target, char const* reason)
{
    float const healRange = sBotRotationMgr->HealRange(me);
    float const ring = std::clamp(sBotConfig->Heal.SpotDistance, 5.0f, healRange - 3.0f);
    BotSpotPicker picker(me);

    // The enemy whose front the spot keeps out of and whose sight lets damage rows fill the gaps: the anchor's
    // victim, else the healer's own target.
    Unit* enemy = anchor->GetVictim();
    if (!enemy || !enemy->IsAlive())
        enemy = target;

    Group* const group = me->GetGroup();
    std::vector<Player*> members;
    if (group)
        for (GroupReference const& reference : group->GetMembers())
            if (Player* member = reference.GetSource())
                if (member != me && member->IsAlive() && member->IsInMap(me))
                    members.push_back(member);

    // Line of sight between the healer standing at (x, y, z) and \a unit, at both units' eye heights and
    // in both directions (a model's back faces can hide a ray one way only); M2s ignored as spells do.
    auto sees = [&](Unit const* unit, float x, float y, float z) { return picker.Sees(unit, x, y, z); };

    std::vector<Unit*> threats;
    for (Unit* attacker : me->getAttackers())
        if (attacker->IsAlive())
            threats.push_back(attacker);
    if (enemy && enemy->IsAlive() && std::find(threats.begin(), threats.end(), enemy) == threats.end())
        threats.push_back(enemy);
    auto meleeOn = [&](float x, float y, float z)
    {
        uint32 n = 0;
        for (Unit* threat : threats)
            if (threat->GetVictim() == me
                && threat->GetExactDist(x, y, z) <= threat->GetCombatReach() + me->GetCombatReach() + BOT_HEALER_SPOT_MELEE_MARGIN)
                ++n;
        return n;
    };

    struct Candidate
    {
        float X, Y, Z;
        bool Frontal;
        uint32 MembersSeen;
        uint32 RingOff;
        bool EnemySeen;
        uint32 Melee;
        float Straight;
        float Walk;
        bool Current;
    };
    std::vector<Candidate> candidates;

    uint32 crowded = 0;
    auto consider = [&](float x, float y, float z, bool current)
    {
        if (anchor->GetExactDist(x, y, z) > healRange || !sees(anchor, x, y, z) || picker.InTeleportTrigger(x, y, z))
            return;
        // Not on another member nor on the spot another member picked.
        if (SpotCrowded(me, x, y, BOT_STOP_SPREAD_YD, current))
        {
            ++crowded;
            return;
        }
        Candidate c{ x, y, z, false, 0, 0, false, 0, me->GetExactDist(x, y, z), current ? 0.0f : -1.0f, current };
        Position const at(x, y, z);
        c.Frontal = enemy && enemy != anchor && enemy->HasInArc(float(2.0 * M_PI / 3.0), &at);
        for (Player* member : members)
            if (member->GetExactDist(x, y, z) <= healRange && sees(member, x, y, z))
                ++c.MembersSeen;
        // Whole yards off the configured ring: the 10 and 20 yd rings are fallbacks for when the ring loses sight.
        c.RingOff = uint32(std::lround(std::fabs(anchor->GetExactDist(x, y, z) - ring)));
        c.EnemySeen = enemy && enemy->GetExactDist(x, y, z) <= healRange && sees(enemy, x, y, z);
        c.Melee = meleeOn(x, y, z);
        candidates.push_back(c);
    };

    // Where the healer stands now is a candidate too (walk 0): a spot as good as any other is kept.
    if (me->GetExactDist(anchor) >= 5.0f)
        consider(me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(), true);

    uint32 rings = 0;
    for (float radius : { ring, ring - 5.0f, ring + 5.0f })
    {
        if (radius < 5.0f || radius > healRange - 3.0f)
            continue;
        ++rings;
        // The ring's bearings turned by a random phase drawn once per pick, and each point a random distance
        // off the ring, so two members picking round one anchor do not land on one fixed bearing's point.
        float const phase = frand(0.0f, float(2.0 * M_PI) / float(BOT_HEALER_SPOT_BEARINGS));
        for (uint32 i = 0; i < BOT_HEALER_SPOT_BEARINGS; ++i)
        {
            float const angle = phase + float(i) * float(2.0 * M_PI) / float(BOT_HEALER_SPOT_BEARINGS);
            float x, y, z;
            if (!picker.Ground(anchor->GetPositionX(), anchor->GetPositionY(), anchor->GetPositionZ(),
                    radius + frand(-BOT_SPOT_RING_JITTER_YD, BOT_SPOT_RING_JITTER_YD), angle, x, y, z))
                continue;
            consider(x, y, z, false);
        }
    }

    // Out of the enemy's front first, then: more members seen, the smaller distance off the configured ring
    // (Bot.Heal.SpotDistance; the rings either side only win when the ring loses sight or members), the enemy
    // seen (damage rows fill the gaps), the shorter walk, no mob in melee. Walk is the straight line until a
    // path is calculated.
    auto better = [](Candidate const& a, Candidate const& b)
    {
        if (a.Frontal != b.Frontal)
            return !a.Frontal;
        if (a.MembersSeen != b.MembersSeen)
            return a.MembersSeen > b.MembersSeen;
        if (a.RingOff != b.RingOff)
            return a.RingOff < b.RingOff;
        if (a.EnemySeen != b.EnemySeen)
            return a.EnemySeen;
        // Whole yards, so walks within the same yard tie on a transitive key (`std::sort` needs a strict weak
        // ordering; a "within 1 yd" tolerance is not one).
        int32 const wa = int32(a.Walk >= 0.0f ? a.Walk : a.Straight);
        int32 const wb = int32(b.Walk >= 0.0f ? b.Walk : b.Straight);
        if (wa != wb)
            return wa < wb;
        return a.Melee < b.Melee;
    };

    // The best few get a real path: reachable on the navmesh, ending at the point, bounded in length and
    // not crossing a teleport trigger.
    Candidate const* pick = nullptr;
    std::vector<Candidate> pathed;
    uint32 tried = 0;
    picker.Pick(candidates, pathed, better, BOT_HEALER_SPOT_PATHS, tried);
    if (!pathed.empty())
        pick = &pathed.front();

    _nextHealerSpotMs = getMSTime() + BOT_HEALER_SPOT_REPICK_MS;
    if (!pick)
    {
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "healer_spot_none").Str("anchor", anchor->GetName())
            .Str("anchor_role", role).Str("reason", reason).UInt("candidates", uint32(candidates.size())).UInt("pathed", tried).Emit();
        _healerSpotValid = false;
        return false;
    }

    _healerSpotAnchor = anchor->GetGUID();
    _healerSpotAnchorPos = anchor->GetPosition();
    _healerSpot.Relocate(pick->X, pick->Y, pick->Z);
    _healerSpotValid = true;
    ClaimSpot(pick->X, pick->Y);
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "healer_spot").Str("anchor", anchor->GetName())
        .Str("anchor_role", role).Str("reason", reason).Real("tank_yd", anchor->GetExactDist(pick->X, pick->Y, pick->Z))
        .UInt("members_los", pick->MembersSeen).UInt("members", uint32(members.size()))
        .Str("enemy", enemy ? enemy->GetName() : std::string("none")).UInt("enemy_los", pick->EnemySeen ? 1 : 0)
        .UInt("frontal", pick->Frontal ? 1 : 0).UInt("melee", pick->Melee).Real("walk_yd", pick->Walk)
        .UInt("kept", pick->Current ? 1 : 0).UInt("candidates", uint32(candidates.size())).UInt("rings", rings).UInt("crowded", crowded)
        .Real("x", pick->X).Real("y", pick->Y).Real("z", pick->Z).Emit();
    return true;
}

bool BotAI::UpdateHealerSpot(Unit* target)
{
    char const* role = "";
    Player* const anchor = ResolveHealerSpotAnchor(target, role);
    if (!anchor)
    {
        _healerSpotValid = false;
        return false;
    }

    MotionMaster* const motion = me->GetMotionMaster();
    uint32 const now = getMSTime();
    // A cast or channel in progress is never moved (a player's own movement breaks it,
    // SPELL_FAILED_INTERRUPTED): neither a re-pick nor a walk starts until it ends.
    bool const casting = _faceHold.Active || me->HasUnitState(UNIT_STATE_CASTING) || me->IsNonMeleeSpellCast(false, false, true);

    if (!casting && now >= _nextHealerSpotMs)
    {
        char const* reason = nullptr;
        if (!_healerSpotValid)
            reason = "new";
        else if (_healerSpotAnchor != anchor->GetGUID())
            reason = "anchor_changed";
        else if (anchor->GetExactDist(_healerSpotAnchorPos) > BOT_HEALER_SPOT_ANCHOR_MOVE_YARDS)
            reason = "anchor_moved";
        else if (!me->GetMap()->isInLineOfSight(me->GetPhaseShift(), _healerSpot.GetPositionX(), _healerSpot.GetPositionY(),
                     _healerSpot.GetPositionZ() + me->GetCollisionHeight(), anchor->GetPositionX(), anchor->GetPositionY(),
                     anchor->GetPositionZ() + anchor->GetCollisionHeight(), LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2))
            reason = "lost_sight";
        else
            for (Unit* attacker : me->getAttackers())
                if (attacker->IsAlive() && attacker->GetVictim() == me
                    && me->GetExactDist(attacker) <= attacker->GetCombatReach() + me->GetCombatReach() + BOT_HEALER_SPOT_MELEE_MARGIN)
                {
                    reason = "melee";
                    break;
                }

        if (reason && !PickHealerSpot(anchor, role, target, reason))
            return false;
    }

    if (!_healerSpotValid)
        return false;

    // Walk to the spot, or stand on it. A move this branch installed is left alone while it runs; a chase
    // another path installed (the engage's stand-off) is replaced, and none starts during a cast.
    MovementGenerator const* const active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    bool const ownMove = active && static_cast<void const*>(active) == _healerSpotMove
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && !me->movespline->Finalized();
    float const off = me->GetExactDist(_healerSpot);
    if (casting || ownMove)
        return true;
    if (off > BOT_HEALER_SPOT_ARRIVED_YARDS)
    {
        if (!MayMove(MoveOwner::Stand, "healer_spot"))
            return true;
        motion->MovePoint(0, _healerSpot);
        _healerSpotMove = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    }
    else if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        motion->Remove(CHASE_MOTION_TYPE);
        me->StopMoving();
    }
    return true;
}

bool BotAI::ResolveDpsSight(Unit* target, Player*& healer, Player*& tank, Position& healerAt, float& healerEye) const
{
    healer = nullptr;
    tank = nullptr;
    // In an instance, in a group, on a target another party member holds (a target on this bot is the band's
    // business: it walks the bot out of melee), with a live healer.
    if (!me->GetMap()->IsDungeon() || !me->GetGroup() || !target || !target->IsAlive())
        return false;
    Unit* const holder = target->GetVictim();
    if (!holder || holder == me)
        return false;
    ResolvePartySightRoles(healer, tank);
    // A melee healer is the party's healer itself; the member its melee spot has to see first is the
    // tank, the one it heals most (`PickMeleeDpsAngle` adds the rest of the party).
    if (IsMeleeHealer(me))
    {
        if (!tank)
            return false;
        healer = tank;
        healerAt = tank->GetPosition();
        healerEye = tank->GetCollisionHeight();
        return true;
    }
    if (!healer)
        return false;
    // A healer bot with a spot is tested where that spot is, not where it walks on the way to it: the damage
    // dealer's spot does not chase a healer mid-walk (and the two pickers do not answer each other's moves).
    healerAt = healer->GetPosition();
    if (BotAI const* const ai = dynamic_cast<BotAI const*>(healer->GetAI()))
        if (ai->_healerSpotValid)
            healerAt = ai->_healerSpot;
    healerEye = healer->GetCollisionHeight();
    return true;
}

void BotAI::NoteDpsSpotContext(Unit* target, Player* tank, Position const& healerAt)
{
    _dpsSpot.Has = true;
    _dpsSpot.Victim = target->GetGUID();
    _dpsSpot.VictimPos = target->GetPosition();
    _dpsSpot.HealerPos = healerAt;
    if (tank)
        _dpsSpot.TankPos = tank->GetPosition();
    _dpsSpot.NextMs = getMSTime() + BOT_HEALER_SPOT_REPICK_MS;
}

bool BotAI::MovesForMechanic(Player const* member)
{
    BotAI const* const ai = dynamic_cast<BotAI const*>(member->GetAI());
    if (!ai)
        return false;
    switch (ai->MoveOwnerLive())
    {
        case MoveOwner::Liquid:
        case MoveOwner::Breath:
        case MoveOwner::Soak:
        case MoveOwner::Intercept:
        case MoveOwner::WalkOut:
        case MoveOwner::Hazard:
        case MoveOwner::Kick:
            return true;
        default:
            return false;
    }
}

bool BotAI::UpdateThrowStand(Unit* target, CombatPosture posture)
{
    // A raid stands too close together for each member to choose its own flight.
    constexpr uint32 RaidMembers = 10;
    if (!me->GetMap()->IsDungeon() || !me->IsInCombat())
        return false;
    if (Group const* const group = me->GetGroup(); group && group->GetMembersCount() >= RaidMembers)
        return false;
    Creature* boss = nullptr;
    BotEncounter::ActivePolicy(me, &boss);
    Unit* caster = nullptr;
    Spell const* cast = nullptr;
    float knockYd = 0.0f;
    for (Unit* const unit : { target, static_cast<Unit*>(boss) })
    {
        if (!unit || !unit->IsAlive() || !unit->IsCreature())
            continue;
        Spell const* const spell = unit->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (!spell || spell->getState() != SPELL_STATE_PREPARING)
            continue;
        if (knockYd = RadialKnockYd(spell->GetSpellInfo()); knockYd > 0.0f)
        {
            caster = unit;
            cast = spell;
            break;
        }
    }
    if (!cast)
    {
        _throwStand = ThrowStand();
        return false;
    }
    if (_throwStand.Cast != cast->m_castId)
    {
        // A heal in progress is finished first.
        if (me->IsMovementPreventedByCasting())
            return false;
        _throwStand = ThrowStand();
        _throwStand.Cast = cast->m_castId;
        std::vector<BotGroundWalk::Disk> ground = LastingGround(caster);
        // The creatures the party does not fight yet are ground no flight should end in.
        std::vector<RestingReach> const resting = RestingReaches(me);
        for (RestingReach const& one : resting)
            ground.push_back({ one.X, one.Y, one.Radius });
        RadialKnock const speeds = RadialKnockOf(cast->GetSpellInfo());
        BotGroundWalk::Throw const knock{ caster->GetPositionX(), caster->GetPositionY(), knockYd };
        float const hereYd = me->GetExactDist2d(caster);
        float const meleeYd = me->GetMeleeRange(caster) - 0.5f;
        bool const melee = posture == CombatPosture::Melee;
        // A ranged member keeps its range; a melee one stays in reach.
        float const minYd = melee ? std::min(2.0f, meleeYd) : std::max(2.0f, std::min(hereYd, meleeYd) - 3.0f);
        float const maxYd = melee ? meleeYd : hereYd + 5.0f;
        BotGroundWalk::ThrowConfig config;
        constexpr float ReactYd = 1.5f;
        config.MaxWalkYd = std::min(config.MaxWalkYd, me->GetSpeed(MOVE_RUN) * float(std::max(cast->GetRemainingCastTime(), 0)) / 1000.0f - ReactYd);
        std::vector<BotGroundWalk::ThrowSpot> spots = BotGroundWalk::ThrowSpots(knock, me->GetPositionX(), me->GetPositionY(), minYd, maxYd, ground, {}, config);
        // Over a floor that falls away the throw carries farther than over level ground: from here it ends where a creature nobody fights notices the member.
        auto const thrown = [&](std::vector<RestingReach> const& reaches, float x, float y)
            { return ThrownToResting(me, reaches, speeds, caster->GetPositionX(), caster->GetPositionY(), x, y); };
        // The rings a priest takes along reach farther than it is noticed: they too are to land clear, where a place allows it.
        float const ringYd = BotThrowLanding::RingYd(me);
        std::vector<RestingReach> const ringed = ringYd > 0.0f ? RestingReaches(me, ringYd) : resting;
        bool const thrownFar = spots.empty() && thrown(ringed, me->GetPositionX(), me->GetPositionY());
        if (thrownFar)
        {
            constexpr int32 Bearings = 24;
            float const ringYd = std::clamp(hereYd, minYd, maxYd);
            for (int32 step = 0; step < Bearings; ++step)
            {
                float const angle = caster->GetAbsoluteAngle(me) + float(step) * 2.0f * float(M_PI) / float(Bearings);
                float const x = caster->GetPositionX() + ringYd * std::cos(angle), y = caster->GetPositionY() + ringYd * std::sin(angle);
                float const walkYd = me->GetExactDist2d(x, y);
                if (walkYd <= config.MaxWalkYd && BotGroundWalk::ThrowLowYards(knock, x, y, ground) <= 0.0f
                    && !thrown(resting, x, y))
                    spots.push_back({ x, y, 0.0f, walkYd });
            }
            std::sort(spots.begin(), spots.end(), [](auto const& a, auto const& b) { return a.Cost < b.Cost; });
        }
        if (ringYd > 0.0f)
        {
            auto const kept = std::stable_partition(spots.begin(), spots.end(), [&](auto const& spot) { return !thrown(ringed, spot.X, spot.Y); });
            // Nobody notices it from here, and no other place is clear of the rings: it stays.
            if (thrownFar && kept == spots.begin() && !thrown(resting, me->GetPositionX(), me->GetPositionY()))
                spots.clear();
        }
        VictimHold const free;
        constexpr std::size_t MaxPaths = 6;
        for (std::size_t i = 0; i < std::min(spots.size(), MaxPaths) && !_throwStand.Has; ++i)
        {
            float z = me->GetPositionZ();
            if (thrown(resting, spots[i].X, spots[i].Y)
                || !EscapeSpotUsable(me, free, spots[i].X, spots[i].Y, z))
                continue;
            _throwStand.Has = true;
            _throwStand.X = spots[i].X;
            _throwStand.Y = spots[i].Y;
        }
        float const low = BotGroundWalk::ThrowLowYards(knock, me->GetPositionX(), me->GetPositionY(), ground);
        if (low > 0.0f || thrownFar)
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", _throwStand.Has ? "throw_stand" : "throw_stand_none").Str("target", caster->GetName())
                .UInt("entry", caster->GetEntry()).UInt("spell", cast->GetSpellInfo()->Id).Real("knock_yd", knockYd).Real("ground_yd", low).Bool("thrown_far", thrownFar)
                .UInt("spots", uint32(spots.size())).Real("spot_x", _throwStand.X).Real("spot_y", _throwStand.Y)
                .Real("walk_yd", _throwStand.Has ? me->GetExactDist2d(_throwStand.X, _throwStand.Y) : 0.0f).Emit();
    }
    if (!_throwStand.Has || !MayMove(MoveOwner::Stand, "throw_stand"))
        return false;
    if (me->GetExactDist2d(_throwStand.X, _throwStand.Y) > 0.7f)
    {
        float z = me->GetPositionZ();
        me->UpdateAllowedPositionZ(_throwStand.X, _throwStand.Y, z);
        EncounterMoveTo(_throwStand.X, _throwStand.Y, z, "throw_stand", false);
    }
    else if (!me->isMoving())
        FaceForAction(me, target);
    return true;
}


bool BotAI::UpdateStandSpot(Unit* target, CombatPosture posture)
{
    // In an instance, in a group, on a living target; elsewhere the healer's tank-anchored spot and the band run.
    if (!me->GetMap()->IsDungeon() || !me->GetGroup() || !target || !target->IsAlive())
    {
        _stand = StandSpot();
        return false;
    }
    // The healer's tank-anchored spot is not held in here: a damage dealer reads the healer where it stands
    // (`ResolveDpsSight`), and the spot would otherwise be re-taken the tick this rule lets go.
    _healerSpotValid = false;

    // A straight walk off a navmesh island runs to its end before the encounter's arc stand paths the bot again: that
    // path, from the island, ends where the bot stands.
    if (_stand.IslandExit && _stand.Move)
    {
        MotionMaster* const motion = me->GetMotionMaster();
        if (static_cast<void const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)) == _stand.Move
            && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && !me->movespline->Finalized())
            return true;
        _stand.IslandExit = false;
    }

    // An encounter's arc round its no-go disk is the stand while it reaches the target.
    if (UpdateEncounterRoleStand(target, posture))
    {
        _stand = StandSpot();
        return true;
    }
    if (UpdateConeBossStand(posture))
    {
        _stand = StandSpot();
        return true;
    }
    BotEncounter::NoGo noGo;
    bool const noGoOn = BotEncounter::ActiveNoGo(me, noGo);

    MotionMaster* const motion = me->GetMotionMaster();
    uint32 const now = getMSTime();

    // A walk this rule installed runs to its end (compared by identity, like the healer spot's).
    MovementGenerator const* const active = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    // A point move left idle (a cast stopped it, another layer re-launched its spline and it ended) is not a walk.
    if (_stand.Move && active && static_cast<void const*>(active) == _stand.Move
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE && !me->movespline->Finalized())
        return true;
    // How the last walk ended: at its spot, or cut short by another movement layer, a cast or a root.
    if (_stand.Move)
    {
        bool const replaced = !active || static_cast<void const*>(active) != _stand.Move;
        float const leftYd = std::hypot(me->GetPositionX() - _stand.MoveX, me->GetPositionY() - _stand.MoveY);
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "stand_walk_end").Str("target", target->GetName())
            .Bool("replaced", replaced).UInt("active_type", uint32(motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE)))
            .Bool("finalized", me->movespline->Finalized()).Bool("launched", _stand.Launched).Bool("for_victim", _stand.ForVictim)
            .Real("left_yd", leftYd).UInt("walked_ms", getMSTimeDiff(_stand.MoveStartMs, getMSTime()))
            .Bool("rooted", me->HasUnitState(UNIT_STATE_ROOT) || me->HasAuraType(SPELL_AURA_MOD_ROOT) || me->HasAuraType(SPELL_AURA_MOD_ROOT_2))
            .Bool("casting", me->HasUnitState(UNIT_STATE_CASTING)).Bool("face_hold", _faceHold.Active)
            .Real("victim_yd", me->GetExactDist(target)).UInt("legs", _stand.Legs).Emit();
        // A walk back into the victim's reach that ended short of its spot with nothing else moving the bot (the detour
        // round the encounter's no-go disk ends each leg at a rim waypoint) goes on to the spot at once, not after the
        // stand's next miss and pick.
        MovementGeneratorType const activeType = motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE);
        constexpr uint8 StandWalkMaxLegs = 8;
        if (_stand.ForVictim && leftYd > 2.0f && _stand.Legs < StandWalkMaxLegs
            && (activeType == IDLE_MOTION_TYPE || activeType == MAX_MOTION_TYPE)
            && !me->HasUnitState(UNIT_STATE_CASTING | UNIT_STATE_ROOT | UNIT_STATE_STUNNED) && !_faceHold.Active
            && !me->IsNonMeleeSpellCast(false, false, true))
        {
            float dx = _stand.MoveX, dy = _stand.MoveY, dz = _stand.MoveZ;
            StandWalkDest(me, dx, dy, dz);
            if (MayMove(MoveOwner::Stand, "stand_spot"))
                motion->MovePoint(0, dx, dy, dz);
            _stand.Move = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
            _stand.MoveStartMs = getMSTime();
            _stand.IslandExit = false;
            ++_stand.Legs;
            return true;
        }
    }
    _stand.Move = nullptr;
    _stand.ForVictim = false;
    _stand.IslandExit = false;
    _stand.Legs = 0;

    // It stands where it is: neither the follow (which walks it after the tank into the pack) nor a chase another
    // layer installed (the band's, the engage's) carries it on.
    if (motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == CHASE_MOTION_TYPE)
    {
        motion->Remove(CHASE_MOTION_TYPE);
        me->StopMoving();
    }
    StopFollow();

    if (now < _stand.NextTestMs)
        return true;
    _stand.NextTestMs = now + BOT_STAND_TEST_MS;

    // The units the stand has to see and reach. A damage dealer: its victim, at the rotation's longest spell range,
    // and the party healer, at the healer's heal reach. The healer: the tank (or the member the target attacks) and
    // every other member it is about to heal (below `BOT_STAND_HURT_PCT`), at its own heal reach (`HealRange`).
    bool const healerPosture = posture == CombatPosture::Healer;
    Player* healer = nullptr;
    Player* tank = nullptr;
    ResolvePartySightRoles(healer, tank);
    float const healRange = sBotRotationMgr->HealRange(healerPosture || !healer ? me : healer);
    char const* anchorRole = "tank";
    Player* anchor = nullptr;
    float spellRange = healRange;
    struct Need
    {
        Unit* U;
        float Range;
        char const* Name;
        float LeaveYd = 0.0f;       // the stand held is kept this far (0: `Range`)
    };
    std::vector<Need> needs;
    // A jailer's strike under way: the stand lies outside its area, and may be further from the tank for it.
    std::optional<BotPullApproachOrders::JailerStrike> const strike = BotPullApproachOrders::KeepsClearOf(me);
    float const strikeYd = strike ? strike->Yd + me->GetCombatReach() + BOT_STAND_STRIKE_MARGIN_YD : 0.0f;
    // A raid healer's hurt members are counted, not required: in a raid-wide damage fight nearly every member is hurt,
    // and no spot sees and reaches twenty of them at once. The stand needs the anchor; among the spots that hold it,
    // the one that misses the fewest of the most hurt members wins.
    bool const raidHealer = healerPosture && me->GetGroup()->isRaidGroup();
    std::vector<Need> softNeeds;
    std::vector<Player*> kept;
    if (healerPosture)
    {
        anchor = ResolveHealerSpotAnchor(target, anchorRole);
        // At a chained gather's stand the healer stands by the stack (`BotPullApproachOrders::StandHealerReach`): its
        // ground heals cover the pack and the members round it.
        bool const strikesRound = anchor == tank && BotPullApproachOrders::JailerStrikesRound(me);
        float const stackYd = anchor != tank ? healRange : strikesRound ? (strike ? BotHealerReach::DEALER_LEAVE_YD : BotHealerReach::JAIL_STACK_YD)
            : BotPullApproachOrders::JailerFights(me) ? BotPullApproachOrders::JailHealerReach()
            : BotPullApproachOrders::AtGatherStand(me) ? BotPullApproachOrders::StandHealerReach() : healRange;
        if (anchor)
            needs.push_back({ anchor, std::min(healRange, stackYd), anchorRole, strikesRound ? std::min(healRange, strike ? BotHealerReach::DEALER_LEAVE_YD : BotHealerReach::JAIL_LEAVE_YD)
                : BotHealerReach::StackLeaveYd(std::min(healRange, stackYd), healRange, anchor == tank && BotPullApproachOrders::AtGatherStand(me)
                    && !BotPullApproachOrders::JailerFights(me)) });
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* member = reference.GetSource())
                    if (member != me && member != anchor && member->IsAlive() && member->IsInMap(me)
                        && member->GetHealthPct() < BOT_STAND_HURT_PCT)
                        (raidHealer ? softNeeds : needs).push_back({ member, healRange, "member" });
        // A party's healer also keeps the members that are not hurt in reach (`BotHealerReach`): a stand at the edge of its
        // reach loses a member that steps away as the hit lands. A miss of theirs moves it only when `needs` hold.
        if (!raidHealer)
            if (Group* const group = me->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource())
                        if (member != me && member->IsAlive() && member->IsInMap(me) && member->IsInCombat())
                            kept.push_back(member);
        if (softNeeds.size() > BOT_RAID_STAND_SOFT_NEEDS)
        {
            std::partial_sort(softNeeds.begin(), softNeeds.begin() + BOT_RAID_STAND_SOFT_NEEDS, softNeeds.end(),
                [](Need const& a, Need const& b) { return a.U->GetHealthPct() < b.U->GetHealthPct(); });
            softNeeds.resize(BOT_RAID_STAND_SOFT_NEEDS);
        }
    }
    else
    {
        spellRange = PostureReach(me, CombatPosture::Ranged);
        needs.push_back({ target, spellRange, "victim" });
        // A walking add of the encounter rises across the hall from the raid: a stand that also keeps the healer in
        // reach has no point in the add's casting reach, and its dealer would cast at it only once it is at the
        // boss's home. Its barrier is broken in seconds and the dealer goes back to the boss.
        if (healer && !BotEncounter::IsWalkingSpreadAdd(target))
            needs.push_back({ healer, healRange, "healer" });
        if (tank && tank->IsAlive() && !me->GetGroup()->isRaidGroup() && !InBossEncounter(me, target))
        {
            if (!strike && BotPullApproachOrders::JailerStrikesRound(me))
                needs.push_back({ tank, BotHealerReach::JAIL_STACK_YD, "tank", BotHealerReach::JAIL_LEAVE_YD });
            else if (strike || BotPullApproachOrders::AtGatherStand(me))
                needs.push_back({ tank, strike ? BotHealerReach::DEALER_LEAVE_YD : BotHealerReach::DEALER_STACK_YD, "tank", BotHealerReach::DEALER_LEAVE_YD });
        }
    }

    // In a boss encounter the stand is a spot in the bot's own band of the target - its heal reach for the
    // healer, its casting reach for a damage dealer, in a raid no nearer than BOT_COMBAT_BAND_MIN of it. Members stand together
    // (players have no collision; soaks and stacked healing need it): only the exact point of another member or its
    // claimed spot (BOT_STOP_SPREAD_YD) is refused. Trash keeps the ordinary stand.
    bool const bossFight = InBossEncounter(me, target);
    // ... and inside the boss's `bot_boss_arena` row when it has one.
    float arenaX = 0.0f, arenaY = 0.0f, arenaRadius = 0.0f;
    bool const hasArena = bossFight && ResolveBossArena(me, target, arenaX, arenaY, arenaRadius);
    float const bandMax = healerPosture ? healRange : spellRange;
    // A walking add of the encounter (a Restless Amani under its barrier) walks at the raid to reach the boss's home: a
    // band around it would send its dealers walking away from it, out of every cast, for the whole walk.
    // A party keeps no inner edge (`BotHealerReach::KeepsBand`).
    float const bandMin = bossFight && KeepsCombatBand(target) && !BotEncounter::IsWalkingSpreadAdd(target)
        && BotHealerReach::KeepsBand(me->GetGroup()->isRaidGroup())
        ? bandMax * BOT_COMBAT_BAND_MIN : 0.0f;
    float const spread = BOT_STOP_SPREAD_YD;
    // The stand's distance to a boss at its first tick on it and 30 s later (the run's tally reads both).
    if (bossFight)
    {
        if (_bossSampleVictim != target->GetGUID())
        {
            _bossSampleVictim = target->GetGUID();
            _bossSampleStartMs = now;
            _bossSampleStage = 0;
        }
        uint32 const since = getMSTimeDiff(_bossSampleStartMs, now);
        if (_bossSampleStage == 0 || (_bossSampleStage == 1 && since >= 30000))
        {
            float nearestMember = -1.0f;
            if (Group* const group = me->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource())
                        if (member != me && member->IsAlive() && member->IsInMap(me))
                            if (float const yd = me->GetExactDist2d(member); nearestMember < 0.0f || yd < nearestMember)
                                nearestMember = yd;
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "boss_stand_sample").Str("posture", healerPosture ? "healer" : "ranged")
                .UInt("entry", target->GetEntry()).UInt("at_s", _bossSampleStage ? 30 : 0).Real("victim_yd", me->GetExactDist2d(target))
                .Real("band_min", bandMin).Real("band_max", bandMax).Real("spread", spread).Real("nearest_member_yd", nearestMember)
                .Bool("arena", hasArena).Real("arena_yd", hasArena ? std::hypot(me->GetPositionX() - arenaX, me->GetPositionY() - arenaY) : 0.0f)
                .Real("arena_radius", arenaRadius).Emit();
            ++_bossSampleStage;
        }
    }

    BotSpotPicker picker(me);
    Unit* lostUnit = nullptr;
    char const* lost = "";
    // In an encounter with a no-go disk the floor fills with lasting areas (a Latent Cultist's): a stand in one is a miss.
    std::vector<BotHazard::Hazard> const standHazards = noGoOn ? BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE)
        : std::vector<BotHazard::Hazard>();
    // What a stand at (x, y, z) misses - "out_of_range" or "lost_sight" of the unit it names in `lost` - or nullptr.
    // \a margin is taken off every range (a candidate point keeps it, so a step of the unit does not undo the move).
    bool bandOn = true;
    // Only the stand it holds is kept out to a need's `LeaveYd`.
    bool heldStand = false;
    auto misses = [&](float x, float y, float z, float margin) -> char const*
    {
        if (noGoOn && BotEncounter::InsideNoGo(noGo, x, y, me->GetCombatReach() + 1.0f))
        {
            lostUnit = target;
            lost = "no_go";
            return "inside_no_go";
        }
        if (noGoOn && EncounterSpotInHazard(me, standHazards, noGo.Rule, x, y))
        {
            lostUnit = target;
            lost = "hazard";
            return "in_hazard";
        }
        if (strike && strike->From->GetExactDist2d(x, y) < strikeYd + (margin > 0.0f ? BOT_STAND_STRIKE_MARGIN_YD : 0.0f))
        {
            lostUnit = strike->From;
            lost = "strike";
            return "in_strike";
        }
        if (bandOn && bandMin > 0.0f && target->GetExactDist2d(x, y) < bandMin - (margin > 0.0f ? 0.0f : 1.0f))
        {
            lostUnit = target;
            lost = "band";
            return "inside_band";
        }
        if (hasArena && std::hypot(x - arenaX, y - arenaY) > arenaRadius + (margin > 0.0f ? 0.0f : 1.0f))
        {
            lostUnit = target;
            lost = "arena";
            return "outside_arena";
        }
        for (Need const& need : needs)
        {
            float const range = heldStand && need.LeaveYd > 0.0f ? need.LeaveYd : need.Range - margin;
            char const* miss = need.U->GetExactDist(x, y, z) > range ? "out_of_range"
                : !picker.Sees(need.U, x, y, z) ? "lost_sight" : nullptr;
            if (miss)
            {
                lostUnit = need.U;
                lost = need.Name;
                return miss;
            }
        }
        return nullptr;
    };

    // The raid healer's count: the members of `softNeeds` a stand at (x, y, z) misses (out of reach or out of sight).
    auto softMisses = [&](float x, float y, float z, float margin, Unit** first) -> uint32
    {
        uint32 n = 0;
        for (Need const& need : softNeeds)
            if (need.U->GetExactDist(x, y, z) > need.Range - margin || !picker.Sees(need.U, x, y, z))
            {
                if (first && !n)
                    *first = need.U;
                ++n;
            }
        return n;
    };

    float const meX = me->GetPositionX(), meY = me->GetPositionY(), meZ = me->GetPositionZ();
    heldStand = true;
    char const* reason = misses(meX, meY, meZ, 0.0f);
    heldStand = false;
    // A stand on another member's exact point (the higher guid of two moves) or on another member's picked spot is a miss.
    if (!reason && SpotCrowded(me, meX, meY, spread, true))
    {
        reason = "crowded";
        lost = "crowded";
        lostUnit = nullptr;
    }
    // The raid healer's own stand: what it misses with the band off (the score a new spot has to beat), and a miss of a
    // counted member is a miss too.
    uint32 currentSoft = 0;
    bool currentRelaxedHolds = false;
    if (raidHealer)
    {
        Unit* firstSoft = nullptr;
        currentSoft = softMisses(meX, meY, meZ, 0.0f, &firstSoft);
        char const* const savedLost = lost;
        Unit* const savedUnit = lostUnit;
        bandOn = false;
        currentRelaxedHolds = !misses(meX, meY, meZ, 0.0f) && !SpotCrowded(me, meX, meY, spread, true);
        bandOn = true;
        lost = savedLost;
        lostUnit = savedUnit;
        if (!reason && currentSoft)
        {
            reason = "lost_sight";
            lost = "member";
            lostUnit = firstSoft;
        }
        // Holding the anchor and every counted member, the stand is kept even inside the band.
        if (reason && currentRelaxedHolds && !currentSoft)
            reason = nullptr;
    }
    // The stand holds everything required: a member that is not hurt, at the edge of the reach or out of sight, is the miss.
    bool keepMiss = false;
    if (!reason && !kept.empty())
    {
        std::vector<BotHealerReach::Member> members;
        members.reserve(kept.size());
        for (Player* const member : kept)
        {
            BotHealerReach::Member entry;
            entry.Yd = member->GetExactDist(meX, meY, meZ);
            entry.Sees = picker.Sees(member, meX, meY, meZ);
            entry.HealthPct = member->GetHealthPct();
            entry.Passing = MovesForMechanic(member);
            members.push_back(entry);
        }
        if (int32 const missed = BotHealerReach::Missed(members, healRange); missed >= 0)
        {
            keepMiss = true;
            reason = members[missed].Sees ? "reach_margin" : "lost_sight";
            lost = "kept";
            lostUnit = kept[missed];
            for (std::size_t i = 0; i < kept.size(); ++i)
                if (BotHealerReach::Counts(members[i]))
                    needs.push_back({ kept[i], BotHealerReach::KeepYd(healRange), "kept" });
        }
    }
    if (!reason)
    {
        _stand.MissSinceMs = 0;
        return true;
    }
    if (!_stand.MissSinceMs)
        _stand.MissSinceMs = now;
    // The miss has to last (a mob running in, a member passing a pillar), and no walk starts during a cast or a
    // facing hold (a player's own movement breaks the cast). Auto Shot is not such a cast: it stays the current
    // autorepeat spell for the whole fight, out of range too, and a walk does not cancel it.
    // A boss encounter's band or arena miss is a mechanic to meet - it does not wait for a cast.
    bool const bossMiss = bossFight && (reason == std::string_view("inside_band")
        || reason == std::string_view("outside_arena"));
    // A bot on a navmesh island (a ledge a straight spline carried it onto: no walk from its stand reaches the target,
    // the encounter's boss nor the two nearest members) steps off at once: the miss does not pass on its own and the
    // cast does not wait. The test is kept for a second while the bot stays within a yard.
    bool islandMiss = false;
    if (bossFight && now >= _stand.NextPickMs)
    {
        if (!_stand.IslandTestMs || getMSTimeDiff(_stand.IslandTestMs, now) >= 1000
            || std::hypot(meX - _stand.IslandTestX, meY - _stand.IslandTestY) > 1.0f)
        {
            _stand.IslandTestMs = now ? now : 1;
            _stand.IslandTestX = meX;
            _stand.IslandTestY = meY;
            _stand.OnIsland = true;
            std::vector<Unit*> refs{ target, noGoOn ? static_cast<Unit*>(noGo.Boss) : nullptr };
            std::vector<std::pair<float, Player*>> members;
            if (Group* const group = me->GetGroup())
                for (GroupReference const& reference : group->GetMembers())
                    if (Player* const member = reference.GetSource())
                        if (member != me && member->IsAlive() && member->IsInMap(me) && me->GetExactDist2d(member) < 40.0f)
                            members.push_back({ me->GetExactDist2d(member), member });
            std::sort(members.begin(), members.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
            for (size_t i = 0; i < members.size() && i < 2; ++i)
                refs.push_back(members[i].second);
            uint32 tested = 0;
            for (Unit* const ref : refs)
            {
                if (!ref || !ref->IsInMap(me))
                    continue;
                ++tested;
                PathGenerator back(me);
                if (back.CalculatePath(meX, meY, meZ, ref->GetPositionX(), ref->GetPositionY(), ref->GetPositionZ(), false)
                    && !(back.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_NOT_USING_PATH)))
                {
                    _stand.OnIsland = false;
                    break;
                }
            }
            if (!tested)
                _stand.OnIsland = false;
        }
        islandMiss = _stand.OnIsland;
    }
    // The way out of a strike's area does not wait for the miss to last, and for a cast only while that leaves the time to walk.
    bool const strikeMiss = strike && reason == std::string_view("in_strike") && !me->HasUnitState(UNIT_STATE_ROOT);
    bool const strikeUrgent = strikeMiss && BotPullJail::LeavesNow(strike->PrisonMs, strike->StrikeMs,
        strikeYd + BOT_STAND_STRIKE_MARGIN_YD - me->GetExactDist2d(strike->From), me->GetSpeed(MOVE_RUN));
    if (!islandMiss && ((!strikeMiss && getMSTimeDiff(_stand.MissSinceMs, now) < BOT_STAND_MISS_GRACE_MS) || now < _stand.NextPickMs
        || (!bossMiss && !strikeUrgent && (_faceHold.Active || me->HasUnitState(UNIT_STATE_CASTING) || me->IsNonMeleeSpellCast(false, false, true)))))
        return true;
    if (islandMiss && (me->HasUnitState(UNIT_STATE_CASTING) || me->IsNonMeleeSpellCast(false, false, true)))
        me->InterruptNonMeleeSpells(false);
    Unit* const lostNow = lostUnit;
    char const* const lostName = lost;

    // The resting creatures around: alive, hostile to the bot, out of combat (so not in the party's fight), and
    // able to aggro. A point inside one's aggro radius (`Creature::GetAttackDistance`) plus a margin is rejected.
    struct RestingCheck
    {
        Player* Bot;

        bool operator()(Unit* unit) const
        {
            Creature* const creature = unit ? unit->ToCreature() : nullptr;
            return creature && creature->IsAlive() && !creature->IsInCombat() && !creature->HasReactState(REACT_PASSIVE)
                && creature->IsHostileTo(Bot) && Bot->IsValidAttackTarget(creature);
        }
    } check{ me };
    std::vector<Unit*> found;
    Trinity::UnitListSearcher searcher(me->GetPhaseShift(), found, check);
    Cell::VisitAllObjects(me->GetPositionX(), me->GetPositionY(), me->GetMap(), searcher, BOT_STAND_RESTING_SEARCH_YARDS);
    struct Resting
    {
        Creature* C;
        float Radius;
        bool AroundMe;
    };
    std::vector<Resting> resting;
    for (Unit* unit : found)
    {
        Creature* const creature = unit->ToCreature();
        float const radius = creature->GetAttackDistance(me) + BOT_STAND_RESTING_MARGIN_YARDS;
        resting.push_back({ creature, radius, creature->GetExactDist(me) <= radius });
    }
    std::set<ObjectGuid> restingNear;
    // A point near a resting creature; \a walk skips the creatures the bot already stands near (every step of a walk
    // away from one starts inside its radius).
    auto nearResting = [&](float x, float y, float z, bool walk)
    {
        bool near = false;
        for (Resting const& r : resting)
            if ((!walk || !r.AroundMe) && r.C->GetExactDist(x, y, z) <= r.Radius)
            {
                restingNear.insert(r.C->GetGUID());
                near = true;
            }
        return near;
    };

    struct Candidate
    {
        float X, Y, Z;
        float Straight;
        float Walk;
        bool Current;
        char const* From;
        uint32 Soft = 0;
    };
    std::vector<Candidate> candidates;
    // A raid healer's second tier: the points that hold the anchor with the band off.
    std::vector<Candidate> relaxed;
    uint32 considered = 0;
    uint32 restingRejected = 0;
    uint32 crowdedRejected = 0;
    // The reaches and cast areas of the creatures a data row names (an Echo of Nalorakk): no new spot lies in one. The stand
    // the bot already has is left to the hazard escape.
    BotHazard::EscapeQuery rowShapes;
    rowShapes.Clearance = BotHazard::COMBAT_SPOT_CLEARANCE;
    uint32 rowShapeRejected = 0;
    if (sBotConfig->Avoid.Hazards && sBotConfig->Avoid.CombatHazards)
        for (BotHazard::Hazard const& hazard : BotHazard::CollectShared(me, BotHazard::SEARCH_RANGE))
        {
            if (!hazard.IsDataRow() || hazard.Frontal || !hazard.Source || hazard.Source == target)
                continue;
            BotHazard::EscapeShape shape;
            BotHazard::GetCentre(hazard, shape.X, shape.Y);
            shape.Radius = hazard.Radius + me->GetCombatReach() + hazard.SourceReach();
            rowShapes.Shapes.push_back(shape);
        }
    auto consider = [&](float x, float y, float z, char const* from)
    {
        ++considered;
        if (BotHazard::ScoreSpotDepth(rowShapes, x, y) > 0.0f)
        {
            ++rowShapeRejected;
            return;
        }
        // Not on another member's exact point nor on the spot another member picked.
        bool const crowded = SpotCrowded(me, x, y, spread);
        if (crowded)
            ++crowdedRejected;
        bool const strict = !crowded && !misses(x, y, z, BOT_ENGAGE_RANGE_MARGIN);
        bool loose = false;
        if (raidHealer && !strict && !crowded)
        {
            bandOn = false;
            loose = !misses(x, y, z, BOT_ENGAGE_RANGE_MARGIN);
            bandOn = true;
        }
        if ((!strict && !loose) || picker.InTeleportTrigger(x, y, z))
            return;
        // A spot in a liquid that hurts the bot: the liquid step-out takes it back out at once.
        if (!me->IsImmuneToEnvironmentalDamage() && SpotInHarmfulLiquid(x, y, z))
            return;
        if (nearResting(x, y, z, false))
        {
            ++restingRejected;
            return;
        }
        Candidate c{ x, y, z, me->GetExactDist(x, y, z), -1.0f, false, from };
        if (raidHealer)
            c.Soft = softMisses(x, y, z, BOT_ENGAGE_RANGE_MARGIN, nullptr);
        (strict ? candidates : relaxed).push_back(c);
    };
    // Each ring's bearings are turned by a random phase drawn once per pick and each point lies a random
    // distance off the ring; a path point is moved by a random offset. Two members picking at once round one victim or
    // along one walk no longer take the same fixed point.
    auto ring = [&](Unit const* centre, float radius, char const* from)
    {
        float const phase = frand(0.0f, float(2.0 * M_PI) / float(BOT_HEALER_SPOT_BEARINGS));
        for (uint32 i = 0; i < BOT_HEALER_SPOT_BEARINGS; ++i)
        {
            float const angle = phase + float(i) * float(2.0 * M_PI) / float(BOT_HEALER_SPOT_BEARINGS);
            float x, y, z;
            if (picker.Ground(centre->GetPositionX(), centre->GetPositionY(), centre->GetPositionZ(),
                    radius + frand(-BOT_SPOT_RING_JITTER_YD, BOT_SPOT_RING_JITTER_YD), angle, x, y, z))
                consider(x, y, z, from);
        }
    };
    auto considerJittered = [&](G3D::Vector3 const& p, char const* from)
    {
        float x, y, z;
        if (picker.Ground(p.x, p.y, p.z, frand(0.0f, BOT_SPOT_PATH_JITTER_YD), frand(0.0f, float(2.0 * M_PI)), x, y, z)
            && std::fabs(z - p.z) <= 1.5f)
            consider(x, y, z, from);
        else
            consider(p.x, p.y, p.z, from);
    };
    // The points of the walk to \a to, every `BOT_STAND_PATH_STEP_YARDS`.
    // Returns whether the walk is complete (reaches \a to); an incomplete walk ends where the navmesh search stopped.
    auto pathPoints = [&](Unit const* to, std::vector<G3D::Vector3>& out)
    {
        out.clear();
        PathGenerator path(me);
        if (!path.CalculatePath(to->GetPositionX(), to->GetPositionY(), to->GetPositionZ(), false)
            || (path.GetPathType() & (PATHFIND_NOPATH | PATHFIND_SHORTCUT | PATHFIND_NOT_USING_PATH)))
            return false;
        Movement::PointsArray const& points = path.GetPath();
        for (size_t i = 1; i < points.size(); ++i)
        {
            G3D::Vector3 const from = points[i - 1];
            G3D::Vector3 const to2 = points[i];
            uint32 const steps = std::max<uint32>(1, uint32(std::ceil((to2 - from).length() / BOT_STAND_PATH_STEP_YARDS)));
            for (uint32 step = 1; step <= steps; ++step)
                out.push_back(from + (to2 - from) * (float(step) / float(steps)));
        }
        return !(path.GetPathType() & PATHFIND_INCOMPLETE);
    };

    // Rings round the bot itself (the short walks), round the victim inside the spell's reach (a damage dealer) or
    // round the tank at `Bot.Heal.SpotDistance` (the healer), and the walk towards the unit it lost and the tank.
    Unit* const towardTank = tank ? static_cast<Unit*>(tank) : anchor ? static_cast<Unit*>(anchor)
        : healer ? static_cast<Unit*>(healer) : lostNow;
    std::vector<G3D::Vector3> walk;
    auto gather = [&]()
    {
        for (float radius : { 4.0f, 8.0f, 12.0f })
            ring(me, radius, "near");
        if (strike)
            ring(strike->From, strikeYd + BOT_STAND_STRIKE_MARGIN_YD + 2.0f * BOT_SPOT_RING_JITTER_YD, "strike_edge");
        if (bossFight)
            for (float const fraction : { 0.3f, 0.7f })
                ring(target, bandMin + (bandMax - bandMin) * fraction, "boss_band");
        if (!healerPosture)
        {
            for (float radius = spellRange - BOT_ENGAGE_RANGE_MARGIN; radius >= 8.0f; radius -= 6.0f)
                ring(target, radius, "victim_ring");
        }
        else if (anchor)
        {
            float const spot = std::clamp(sBotConfig->Heal.SpotDistance, 5.0f, healRange - 3.0f);
            for (float radius : { spot, spot - 5.0f, spot + 5.0f })
                if (radius >= 5.0f && radius <= healRange - 3.0f)
                    ring(anchor, radius, "tank_ring");
        }
        if (lostNow)
        {
            pathPoints(lostNow, walk);
            for (G3D::Vector3 const& p : walk)
                considerJittered(p, "path_lost");
        }
        if (towardTank && towardTank != lostNow)
        {
            pathPoints(towardTank, walk);
            for (G3D::Vector3 const& p : walk)
                considerJittered(p, "path_tank");
        }
    };
    gather();

    // The shortest walk (whole yards: a strict weak ordering); its real path must not cross a resting creature's
    // aggro radius either.
    auto better = [](Candidate const& a, Candidate const& b)
    {
        if (a.Soft != b.Soft)
            return a.Soft < b.Soft;
        int32 const wa = int32(a.Walk >= 0.0f ? a.Walk : a.Straight);
        int32 const wb = int32(b.Walk >= 0.0f ? b.Walk : b.Straight);
        return wa < wb;
    };
    // A raid healer whose own stand holds the anchor only takes a spot that misses fewer counted members.
    if (raidHealer && currentRelaxedHolds)
    {
        auto notBetter = [&](Candidate const& c) { return c.Soft >= currentSoft; };
        candidates.erase(std::remove_if(candidates.begin(), candidates.end(), notBetter), candidates.end());
        relaxed.erase(std::remove_if(relaxed.begin(), relaxed.end(), notBetter), relaxed.end());
    }
    uint32 restingWalkRejected = 0;
    picker.StepBlocked = [&](float x, float y, float z)
    {
        if (!nearResting(x, y, z, true))
            return false;
        ++restingWalkRejected;
        return true;
    };
    // A spot leads back: the walk from it to the tank (or the anchor, the healer, the lost unit), to the target or to
    // the encounter's boss is complete. A spot on a navmesh island that the bot reaches but cannot leave fails this
    // test; the first pathed spot that passes (the sorted order) is the pick. The target and the boss count beside the
    // tank: a tank that chased an add up onto ground the navmesh does not join to the floor would fail every spot on
    // the floor.
    std::vector<Unit*> backRefs;
    for (Unit* const ref : { towardTank, target, noGoOn ? static_cast<Unit*>(noGo.Boss) : nullptr })
        if (ref && ref->IsInMap(me) && std::find(backRefs.begin(), backRefs.end(), ref) == backRefs.end())
            backRefs.push_back(ref);
    auto leadsBack = [&](float x, float y, float z)
    {
        if (backRefs.empty())
            return true;
        for (Unit* const ref : backRefs)
        {
            PathGenerator back(me);
            if (back.CalculatePath(x, y, z, ref->GetPositionX(), ref->GetPositionY(), ref->GetPositionZ(), false)
                && !(back.GetPathType() & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE | PATHFIND_NOT_USING_PATH)))
                return true;
        }
        return false;
    };
    uint32 islandRejected = 0;
    uint32 tried = 0;
    Candidate pick{ 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, false, "" };
    bool picked = false;
    bool fallback = false;
    auto choose = [&](std::vector<Candidate>& list)
    {
        std::vector<Candidate> pathed;
        uint32 triedHere = 0;
        picker.Pick(list, pathed, better, BOT_HEALER_SPOT_PATHS, triedHere);
        tried += triedHere;
        for (Candidate const& c : pathed)
        {
            if (!leadsBack(c.X, c.Y, c.Z))
            {
                ++islandRejected;
                continue;
            }
            pick = c;
            picked = true;
            return;
        }
    };
    choose(candidates);
    // A raid healer with no spot in its band takes the best spot that holds the anchor nearer the boss.
    bool relaxedPick = false;
    if (!picked && raidHealer)
    {
        choose(relaxed);
        relaxedPick = picked;
    }
    // A damage dealer with no spot that holds both its victim and the party healer (a marked add across the room from
    // the healer) takes a spot that holds the victim alone, before any walk towards the tank.
    bool healerDropped = false;
    if (!picked && !healerPosture && needs.size() > 1)
    {
        needs.resize(1);
        healerDropped = true;
        candidates.clear();
        relaxed.clear();
        gather();
        choose(candidates);
    }
    picker.StepBlocked = nullptr;
    // No spot keeps every member that is not hurt in reach: the stand holds what it has to, so the bot stays.
    if (!picked && keepMiss)
    {
        _stand.NextPickMs = now + BOT_STAND_NONE_RETRY_MS;
        return true;
    }
    // The tank stands in the area of the strike it keeps out of: with no spot outside in reach it stays, and looks again soon.
    if (!picked && strike)
    {
        _stand.NextPickMs = now + 2 * BOT_STAND_TEST_MS;
        return true;
    }
    // A raid healer's walk towards the tank tests no band; one whose stand already holds the anchor stays.
    bandOn = !raidHealer;
    if (!picked && towardTank && !(raidHealer && currentRelaxedHolds))
    {
        // No point passes: the nearest point of the complete walk towards the tank that sees and reaches everything,
        // the resting creatures not tested; with none, the walk's end. An incomplete walk gives no pick.
        bool const complete = pathPoints(towardTank, walk);
        if (!complete)
            walk.clear();
        for (G3D::Vector3 const& p : walk)
            if (!misses(p.x, p.y, p.z, 0.0f) && !picker.InTeleportTrigger(p.x, p.y, p.z)
                && (me->IsImmuneToEnvironmentalDamage() || !SpotInHarmfulLiquid(p.x, p.y, p.z)))
            {
                pick = { p.x, p.y, p.z, me->GetExactDist(p.x, p.y, p.z), me->GetExactDist(p.x, p.y, p.z), false, "tank_line" };
                picked = true;
                break;
            }
        if (!picked && !walk.empty() && me->GetExactDist(walk.back().x, walk.back().y, walk.back().z) > 3.0f)
        {
            G3D::Vector3 const& p = walk.back();
            pick = { p.x, p.y, p.z, me->GetExactDist(p.x, p.y, p.z), me->GetExactDist(p.x, p.y, p.z), false, "tank_line_end" };
            picked = true;
        }
        fallback = picked;
    }
    // The bot itself on a navmesh island (a ledge a straight spline carried it onto): no walk from where it stands
    // reaches a point, nor leads to the tank, the target or the boss. It steps straight off the island, without a path,
    // to the nearest point that holds, leads back, lies no higher than the bot and is in its sight (over the island's
    // lip: the line is also tested a few yards higher, where only a wall blocks it). With no such point it walks to the
    // island's edge, the end of its path towards the tank, the target or the boss, and steps off from there.
    bool islandExit = false;
    bool const botIsland = !picked && !leadsBack(meX, meY, meZ);
    if (botIsland)
    {
        constexpr float IslandExitYd = 25.0f;
        constexpr uint32 IslandExitTries = 10;
        constexpr float IslandLipYd = 4.0f;
        std::vector<Candidate const*> nearest;
        for (Candidate const& c : candidates)
            if (c.Straight <= IslandExitYd && c.Z <= meZ + 1.0f)
                nearest.push_back(&c);
        std::sort(nearest.begin(), nearest.end(), [](Candidate const* a, Candidate const* b) { return a->Straight < b->Straight; });
        uint32 exitTries = 0;
        for (Candidate const* c : nearest)
        {
            if (exitTries >= IslandExitTries)
                break;
            float const eye = me->GetCollisionHeight();
            if (!me->GetMap()->isInLineOfSight(me->GetPhaseShift(), meX, meY, meZ + eye, c->X, c->Y, c->Z + eye,
                    LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2)
                && !me->GetMap()->isInLineOfSight(me->GetPhaseShift(), meX, meY, meZ + eye + IslandLipYd, c->X, c->Y,
                    c->Z + eye + IslandLipYd, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::M2))
                continue;
            ++exitTries;
            if (!leadsBack(c->X, c->Y, c->Z))
                continue;
            pick = *c;
            pick.From = "island_exit";
            picked = true;
            islandExit = true;
            break;
        }
        for (Unit* const ref : backRefs)
        {
            if (picked)
                break;
            PathGenerator edge(me);
            edge.CalculatePath(ref->GetPositionX(), ref->GetPositionY(), ref->GetPositionZ(), false);
            Movement::PointsArray const& points = edge.GetPath();
            if (!(edge.GetPathType() & PATHFIND_INCOMPLETE) || points.empty())
                continue;
            G3D::Vector3 const& end = points.back();
            float const endYd = me->GetExactDist(end.x, end.y, end.z);
            if (endYd <= 3.0f)
                continue;
            pick = { end.x, end.y, end.z, endYd, edge.GetPathLength(), false, "island_edge" };
            picked = true;
        }
    }

    char const* const what = healerPosture ? (picked ? "healer_spot" : "healer_spot_none") : (picked ? "dps_spot" : "dps_spot_none");
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", what).Str("posture", healerPosture ? "healer" : "ranged")
        .Str("rule", "stand").Str("reason", reason).Str("lost", lostName).Bool("boss", bossFight).Real("band_min", bandMin)
        .Real("spread", spread)
        .Str("lost_unit", lostNow ? lostNow->GetName() : std::string("none"))
        .Str("victim", target->GetName()).Real("victim_yd", picked ? target->GetExactDist(pick.X, pick.Y, pick.Z) : me->GetExactDist(target))
        .Real("victim_x", target->GetPositionX()).Real("victim_y", target->GetPositionY())
        .Real("victim_z", target->GetPositionZ()).Real("victim_height", target->GetCollisionHeight())
        .Real("spell_range", needs.empty() ? 0.0f : needs.front().Range)
        .Str("healer", healer ? healer->GetName() : std::string("none"))
        .Str("tank", tank ? tank->GetName() : std::string("none"))
        .Real("tank_yd", picked && tank ? tank->GetExactDist(pick.X, pick.Y, pick.Z) : 0.0f)
        .UInt("needs", uint32(needs.size())).Bool("healer_dropped", healerDropped).Bool("bot_island", botIsland).Str("from", pick.From).UInt("fallback", fallback ? 1 : 0).UInt("kept", 0)
        .UInt("soft_needs", uint32(softNeeds.size())).UInt("soft_missed", picked ? pick.Soft : currentSoft)
        .UInt("current_soft_missed", currentSoft).UInt("relaxed", uint32(relaxed.size())).UInt("relaxed_pick", relaxedPick ? 1 : 0)
        .Real("walk_yd", picked ? (pick.Walk >= 0.0f ? pick.Walk : pick.Straight) : 0.0f)
        .UInt("candidates", considered).UInt("passed", uint32(candidates.size())).UInt("pathed", tried).UInt("island_rejected", islandRejected)
        .UInt("resting_rejected", restingRejected).UInt("row_area_rejected", rowShapeRejected).UInt("resting_walk_rejected", restingWalkRejected).UInt("crowded", crowdedRejected)
        .UInt("resting", uint32(restingNear.size())).UInt("resting_around", uint32(resting.size()))
        .Real("x", picked ? pick.X : me->GetPositionX()).Real("y", picked ? pick.Y : me->GetPositionY())
        .Real("z", picked ? pick.Z : me->GetPositionZ()).Emit();

    if (!picked)
    {
        _stand.NextPickMs = now + BOT_STAND_NONE_RETRY_MS;
        // A walking add no spot reaches (it walks on ground the navmesh does not join to the bot's) is given back: the
        // dealer leaves it for `BOT_STAND_GIVEN_BACK_MS` and takes the next add or the boss (`EncounterSpreadPick`).
        if (!healerPosture && BotEncounter::IsWalkingSpreadAdd(target))
        {
            for (auto itr = _standGivenBack.begin(); itr != _standGivenBack.end();)
                itr = getMSTimeDiff(itr->second, now) >= BOT_STAND_GIVEN_BACK_MS ? _standGivenBack.erase(itr) : std::next(itr);
            _standGivenBack[target->GetGUID()] = now ? now : 1;
            BotEvent("Combat", "target", "stand_given_back").Bot(me).Str("unit", target->GetName()).UInt("entry", target->GetEntry())
                .Str("reason", reason).Real("distance", me->GetExactDist(target)).Real("dz", me->GetPositionZ() - target->GetPositionZ())
                .Emit();
            if (_assistTarget == target->GetGUID())
                StopPartyAssist("no stand reaches the walking add: it is given back to the dealers that reach it");
            me->AttackStop();
        }
        return true;
    }
    // The stand (the fallback walks above test no resting creature) keeps out of un-engaged aggro radii;
    // a refused one is not walked to and the bot stands.
    if (!sBotDungeonMgr->MemberMoveAllowed(me, pick.X, pick.Y, pick.Z, healerPosture ? "healer_spot" : "ranged_spot"))
    {
        _stand.NextPickMs = now + BOT_STAND_NONE_RETRY_MS;
        return true;
    }
    _stand.NextPickMs = now + BOT_HEALER_SPOT_REPICK_MS;
    _stand.MissSinceMs = 0;
    ClaimSpot(pick.X, pick.Y);
    if (!MayMove(MoveOwner::Stand, "stand_pick"))
        return true;
    // The hazard rule's cast cut (cancel unless 500 ms or less is left) for a boss encounter's band walk, and for one out of a strike with no time left.
    if ((bossMiss || strikeUrgent) && me->IsMovementPreventedByCasting())
        for (CurrentSpellTypes const slot : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
        {
            Spell* const spell = me->GetCurrentSpell(slot);
            if (!spell || me->CanCastSpellWhileMoving(spell->GetSpellInfo()) || spell->GetTimer() <= 500)
                continue;
            BotEvent("Combat", "avoid", "hazard").Bot(me).Str("what", "cancel_cast").UInt("spell", spell->GetSpellInfo()->Id)
                .UInt("left_ms", uint32(std::max(spell->GetTimer(), 0))).Str("source", bossMiss ? "boss_band" : "strike").Emit();
            me->InterruptSpell(slot, slot == CURRENT_CHANNELED_SPELL);
        }
    if (islandExit)
        motion->MovePoint(0, pick.X, pick.Y, pick.Z, false);
    else
    {
        float dx = pick.X, dy = pick.Y, dz = pick.Z;
        StandWalkDest(me, dx, dy, dz);
        motion->MovePoint(0, dx, dy, dz);
    }
    _stand.Move = motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE);
    _stand.MoveStartMs = now;
    _stand.MoveX = pick.X;
    _stand.MoveY = pick.Y;
    _stand.MoveZ = pick.Z;
    _stand.Legs = 0;
    _stand.ForVictim = (!healerPosture && lostNow == target) || strikeMiss;
    _stand.IslandExit = islandExit;
    _stand.Launched = !me->movespline->Finalized();
    return true;
}

bool BotAI::IsStandWalking() const
{
    if (!_stand.Move || !_stand.ForVictim)
        return false;
    // The walk's point move is the active one: its spline is launched at the motion master's next update, so a cast
    // started in the tick the walk was installed would stop it before its first step.
    MotionMaster const* const motion = me->GetMotionMaster();
    return static_cast<void const*>(motion->GetCurrentMovementGenerator(MOTION_SLOT_ACTIVE)) == _stand.Move
        && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE;
}

void BotAI::TurnToPack(Unit* target, float& angle, float& tolerance)
{
    constexpr uint32 PackSpotMs = 1000;
    if (!me->GetMap()->IsDungeon() || IsMeleeHealer(me))
        return;
    uint32 const now = getMSTime();
    if (_packSpot.Target != target->GetGUID())
    {
        _packSpot = PackSpot();
        _packSpot.Target = target->GetGUID();
    }
    if (now >= _packSpot.NextMs)
    {
        _packSpot.NextMs = now + PackSpotMs;
        BotMeleeSpot::Ring const ring{ { target->GetPositionX(), target->GetPositionY() }, target->GetOrientation(),
            target->GetCombatReach() + me->GetCombatReach() + CONTACT_DISTANCE };
        float const searchYd = BotMeleeSpot::STRIKE_YD + ring.ReachYd;
        std::list<Unit*> units;
        Trinity::AnyUnfriendlyUnitInObjectRangeCheck check(target, me, searchYd);
        Trinity::UnitListSearcher searcher(target, units, check);
        Cell::VisitAllObjects(target, searcher, searchYd);
        std::vector<BotMeleeSpot::Point> creatures;
        for (Unit* const unit : units)
            if (unit->IsAlive() && unit->IsInCombat() && me->IsValidAttackTarget(unit))
                creatures.push_back({ unit->GetPositionX(), unit->GetPositionY() });
        BotSpotPicker picker(me);
        std::optional<float> const held = _packSpot.Angle;
        _packSpot.Angle = BotMeleeSpot::PackAngle(ring, creatures, angle, held, target->GetRelativeAngle(me), [&](float spot)
        {
            float x, y, z;
            if (!picker.MeleeGround(target, ring.ReachYd, Position::NormalizeOrientation(target->GetOrientation() + spot), x, y, z)
                || !picker.Sees(target, x, y, z) || picker.InTeleportTrigger(x, y, z))
                return false;
            if (me->IsImmuneToEnvironmentalDamage())
                return true;
            BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(me, x, y, z);
            return !(liquid.Contact && liquid.Harmful);
        });
        if (_packSpot.Angle && (!held || std::fabs(*held - *_packSpot.Angle) > 0.01f))
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "pack_spot").Str("target", target->GetName()).UInt("entry", target->GetEntry())
                .UInt("creatures", uint32(creatures.size())).UInt("reached_before", BotMeleeSpot::Struck(ring, held.value_or(angle), creatures))
                .UInt("reached", BotMeleeSpot::Struck(ring, *_packSpot.Angle, creatures)).Real("angle_deg", *_packSpot.Angle * (180.0f / float(M_PI))).Emit();
    }
    if (_packSpot.Angle)
    {
        angle = *_packSpot.Angle;
        tolerance = BOT_DPS_MELEE_SIDE_TOLERANCE;
    }
}

void BotAI::PickMeleeDpsAngle(Unit* target, float& angle, float& tolerance)
{
    angle = float(M_PI);
    tolerance = BOT_MELEE_BEHIND_TOLERANCE;

    Player* healer = nullptr;
    Player* tank = nullptr;
    Position healerAt;
    float healerEye = 0.0f;
    if (!ResolveDpsSight(target, healer, tank, healerAt, healerEye))
    {
        _dpsSpot = DpsSpot();
        return;
    }
    // A new victim starts behind it with no pick; the place is kept while the victim,
    // the healer or the tank moves.
    if (!_dpsSpot.Has || _dpsSpot.Victim != target->GetGUID())
    {
        _dpsSpot = DpsSpot();
        _dpsSpot.Has = true;
        _dpsSpot.Victim = target->GetGUID();
    }

    // It re-picks only when, at melee reach, it has lost sight of its victim or of the healer (the tank, for
    // a melee healer) for `BOT_STAND_MISS_GRACE_MS`; the chase itself keeps the reach.
    uint32 const now = getMSTime();
    bool const casting = _faceHold.Active || me->HasUnitState(UNIT_STATE_CASTING) || me->IsNonMeleeSpellCast(false);
    char const* reason = nullptr;
    char const* lost = "";
    if (!casting && now >= _dpsSpot.NextMs && me->IsWithinMeleeRange(target))
    {
        float const ez = BotSteer::EyeZ(me->GetMap(), me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(),
            me->GetCollisionHeight());
        if (!BotEyesMeet(me->GetMap(), me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), ez, target))
            lost = "victim";
        else if (!BotEyesMeetAt(me->GetMap(), me->GetPhaseShift(), me->GetPositionX(), me->GetPositionY(), ez,
                     healerAt.GetPositionX(), healerAt.GetPositionY(),
                     BotSteer::EyeZ(me->GetMap(), me->GetPhaseShift(), healerAt.GetPositionX(), healerAt.GetPositionY(),
                         healerAt.GetPositionZ(), healerEye)))
            lost = IsMeleeHealer(me) ? "tank" : "healer";
        if (!*lost)
            _dpsSpot.MissSinceMs = 0;
        else if (!_dpsSpot.MissSinceMs)
            _dpsSpot.MissSinceMs = now;
        else if (getMSTimeDiff(_dpsSpot.MissSinceMs, now) >= BOT_STAND_MISS_GRACE_MS)
            reason = "lost_sight";
    }
    // A bot standing at its spot in a liquid that hurts it (the spot behind a boss that wades at a pool's rim) picks
    // again: the spots in such a liquid are left out below.
    BotHazard::LiquidContact liquidHere;
    if (!reason && now >= _dpsSpot.NextMs && !me->IsImmuneToEnvironmentalDamage() && BotHazard::InHarmfulLiquid(me, liquidHere))
    {
        reason = "in_liquid";
        _dpsSpot.NextMs = now + 1000;
    }
    // A victim that knocks back every unit around itself is judged once per victim before the first knock: the spot is
    // one whose throw lands on the victim's floor and walks back.
    Creature const* const victimCreature = target->ToCreature();
    float const knockYd = victimCreature ? RadialKnockYd(victimCreature) : 0.0f;
    if (!reason && knockYd > 0.0f && !_dpsSpot.KnockJudged)
        reason = "knock_landing";
    if (!reason)
    {
        // The held pick, or behind until one is made for this victim.
        angle = _dpsSpot.Angle;
        tolerance = _dpsSpot.Tolerance;
        return;
    }
    _dpsSpot.MissSinceMs = 0;

    BotSpotPicker picker(me);
    NoteDpsSpotContext(target, tank, healerAt);

    // The spots at melee reach around the victim, relative to its facing, in the order they are preferred.
    float const reach = std::max(0.5f, target->GetCombatReach() + me->GetCombatReach() * 0.5f);
    struct Spot
    {
        float Angle, Tolerance;
    };
    // The front diagonals are tried only against a victim's knockback, after every spot behind and beside it.
    Spot const spots[] = {
        { float(M_PI), BOT_MELEE_BEHIND_TOLERANCE },
        { float(M_PI) * 0.75f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.25f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { float(M_PI) * 0.5f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.5f, BOT_DPS_MELEE_SIDE_TOLERANCE },
        { float(M_PI) * 0.25f, BOT_DPS_MELEE_SIDE_TOLERANCE }, { float(M_PI) * 1.75f, BOT_DPS_MELEE_SIDE_TOLERANCE },
    };
    constexpr int32 SpotsBehindAndBeside = 5;
    _dpsSpot.KnockJudged = true;
    // Where the victim's knockback throws a unit standing at (x, y, z): away from the victim by `knockYd`. The throw is
    // kept when it lands within KnockLandStepYd of the victim's floor, out of a harmful liquid, and the landing walks back
    // to the spot (one navmesh island, a path no longer than three throws).
    constexpr float KnockLandStepYd = 4.0f;
    uint32 knockRefused = 0;
    auto knockLands = [&](float x, float y, float z)
    {
        float const dx = x - target->GetPositionX(), dy = y - target->GetPositionY();
        float const len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.1f)
            return false;
        float const lx = x + dx / len * knockYd, ly = y + dy / len * knockYd;
        if (SpotOffTargetFloor(me, target, lx, ly, KnockLandStepYd))
            return false;
        float lz = target->GetPositionZ() + 9.0f;
        me->UpdateAllowedPositionZ(lx, ly, lz);
        if (!me->IsImmuneToEnvironmentalDamage())
            if (BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(me, lx, ly, lz); liquid.Contact && liquid.Harmful)
                return false;
        PathGenerator back(me);
        back.CalculatePath(lx, ly, lz, x, y, z, false);
        return back.GetPathType() == PATHFIND_NORMAL && back.GetPathLength() <= knockYd * 3.0f;
    };
    float const healRange = sBotRotationMgr->HealRange(me);

    // A melee healer's spot also has to see the rest of the party it heals (every living member on
    // its map other than itself and the tank, within heal range of the spot).
    bool const meleeHealer = IsMeleeHealer(me);
    std::vector<Player*> party;
    if (meleeHealer)
        if (Group* const group = me->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* member = reference.GetSource())
                    if (member != me && member != tank && member->IsAlive() && member->IsInMap(me))
                        party.push_back(member);
    auto partySeen = [&](float x, float y, float z)
    {
        uint32 n = 0;
        for (Player* member : party)
            if (member->GetExactDist(x, y, z) <= healRange && picker.Sees(member, x, y, z))
                ++n;
        return n;
    };

    int32 healerPick = -1, tankPick = -1;
    float px = 0.0f, py = 0.0f, pz = 0.0f, tx = 0.0f, ty = 0.0f, tz = 0.0f;
    uint32 considered = 0;
    // A spot up the slope or ledge beside the victim is taken only when no spot round it is on its floor (the first pass
    // leaves it out).
    constexpr float DpsSpotFloorStepYd = 1.5f;
    // Against a knockback the passes that judge the throw come first; the last two take any spot (the throw is then
    // the follow layer's to recover from).
    uint32 const firstPass = knockYd > 0.0f ? 0 : 2;
    bool knockKept = false;
    for (uint32 pass = firstPass; pass < 4 && healerPick < 0 && tankPick < 0; ++pass)
        for (int32 i = 0; i < (pass < 2 ? int32(std::size(spots)) : SpotsBehindAndBeside) && healerPick < 0; ++i)
        {
            bool const judgeKnock = pass < 2;
            float x, y, z;
            float const bearing = Position::NormalizeOrientation(target->GetOrientation() + spots[i].Angle);
            // On the victim's floor, or on a floor above it within melee reach (`BotSpotPicker::MeleeGround`).
            if (!picker.MeleeGround(target, reach, bearing, x, y, z) || !picker.Sees(target, x, y, z) || picker.InTeleportTrigger(x, y, z)
                || (pass % 2 == 0 && SpotOffTargetFloor(me, target, x, y, DpsSpotFloorStepYd)))
                continue;
            if (!me->IsImmuneToEnvironmentalDamage())
                if (BotHazard::LiquidContact const liquid = BotHazard::GetLiquidContact(me, x, y, z); liquid.Contact && liquid.Harmful)
                    continue;
            if (judgeKnock && !knockLands(x, y, z))
            {
                ++knockRefused;
                continue;
            }
            knockKept = judgeKnock;
            ++considered;
            if (healerAt.GetExactDist(x, y, z) <= healRange && picker.SeesPoint(healerAt, healerEye, x, y, z)
                && (!meleeHealer || partySeen(x, y, z) == party.size()))
            {
                healerPick = i;
                px = x, py = y, pz = z;
            }
            else if (tankPick < 0 && tank && picker.Sees(tank, x, y, z))
            {
                tankPick = i;
                tx = x, ty = y, tz = z;
            }
        }

    int32 const pick = healerPick >= 0 ? healerPick : tankPick;
    _dpsSpot.HealerSeen = healerPick >= 0;
    // No angle sees the healer on this geometry - not re-run every second.
    if (healerPick < 0)
        _dpsSpot.NextMs = now + BOT_MELEE_SPOT_NONE_RETRY_MS;
    if (meleeHealer)
    {
        // The melee healer's own posture rows. `HealerSeen` here means the spot sees the tank and the whole
        // party (the `lost_sight` re-pick then watches the tank, `healerAt`).
        if (pick < 0)
        {
            _dpsSpot.Valid = false;
            _dpsSpot.Angle = float(M_PI);
            _dpsSpot.Tolerance = BOT_MELEE_BEHIND_TOLERANCE;
            BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "healer_spot_none").Str("posture", "melee").Str("lost", lost)
                .Str("reason", reason).Str("victim", target->GetName()).Str("anchor", healer->GetName()).Str("anchor_role", "tank")
                .UInt("candidates", considered).UInt("members", uint32(party.size())).Emit();
            return;
        }
        float const x = healerPick >= 0 ? px : tx, y = healerPick >= 0 ? py : ty, z = healerPick >= 0 ? pz : tz;
        _dpsSpot.Valid = true;
        _dpsSpot.Angle = spots[pick].Angle;
        _dpsSpot.Tolerance = spots[pick].Tolerance;
        _dpsSpot.Spot.Relocate(x, y, z);
        angle = _dpsSpot.Angle;
        tolerance = _dpsSpot.Tolerance;
        Unit* const victimOf = target->GetVictim();
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "healer_spot").Str("posture", "melee").Str("reason", reason).Str("lost", lost)
            .Str("anchor", healer->GetName()).Str("anchor_role", "tank").Real("tank_yd", healer->GetExactDist(x, y, z))
            .UInt("tank_los", picker.Sees(healer, x, y, z) ? 1 : 0)
            .UInt("members_los", partySeen(x, y, z)).UInt("members", uint32(party.size()))
            .Str("victim", target->GetName()).Str("victim_of", victimOf ? victimOf->GetName() : std::string("none"))
            .UInt("on_tank_victim", healer->GetVictim() == target ? 1 : 0).Real("victim_yd", target->GetExactDist(x, y, z))
            .Real("angle_deg", spots[pick].Angle * (180.0f / float(M_PI))).UInt("frontal", 0)
            .UInt("kept", ChaseAngle(spots[pick].Angle, spots[pick].Tolerance).IsAngleOkay(target->GetRelativeAngle(me)) ? 1 : 0)
            .Real("walk_yd", me->GetExactDist(x, y, z)).UInt("candidates", considered)
            .Real("x", x).Real("y", y).Real("z", z).Emit();
        return;
    }
    if (pick < 0)
    {
        _dpsSpot.Valid = false;
        _dpsSpot.Angle = float(M_PI);
        _dpsSpot.Tolerance = BOT_MELEE_BEHIND_TOLERANCE;
        BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "dps_spot_none").Str("posture", "melee").Str("lost", lost)
            .Str("reason", reason).Str("victim", target->GetName()).Str("healer", healer->GetName())
            .Real("victim_x", target->GetPositionX()).Real("victim_y", target->GetPositionY())
            .Real("victim_z", target->GetPositionZ()).Real("victim_height", target->GetCollisionHeight())
            .Str("tank", tank ? tank->GetName() : std::string("none")).UInt("candidates", considered).Emit();
        return;
    }

    _dpsSpot.Valid = true;
    _dpsSpot.Angle = spots[pick].Angle;
    _dpsSpot.Tolerance = spots[pick].Tolerance;
    float const x = healerPick >= 0 ? px : tx, y = healerPick >= 0 ? py : ty, z = healerPick >= 0 ? pz : tz;
    _dpsSpot.Spot.Relocate(x, y, z);
    angle = _dpsSpot.Angle;
    tolerance = _dpsSpot.Tolerance;
    BotEvent("Combat", "spacing", "posture").Bot(me).Str("what", "dps_spot").Str("posture", "melee").Str("reason", reason).Str("lost", lost)
        .Str("victim", target->GetName()).UInt("victim_los", 1).Real("victim_yd", target->GetExactDist(x, y, z))
        .Str("healer", healer->GetName()).UInt("healer_los", healerPick >= 0 ? 1 : 0)
        .Real("healer_yd", healerAt.GetExactDist(x, y, z))
        .Str("tank", tank ? tank->GetName() : std::string("none")).UInt("tank_los", tank && picker.Sees(tank, x, y, z) ? 1 : 0)
        .Real("angle_deg", spots[pick].Angle * (180.0f / float(M_PI))).UInt("kept", ChaseAngle(spots[pick].Angle, spots[pick].Tolerance)
            .IsAngleOkay(target->GetRelativeAngle(me)) ? 1 : 0).Real("walk_yd", me->GetExactDist(x, y, z))
        .UInt("candidates", considered).Real("x", x).Real("y", y).Real("z", z)
        .Real("knock_yd", knockYd).UInt("knock_refused", knockRefused).Bool("knock_kept", knockKept).Emit();
}
