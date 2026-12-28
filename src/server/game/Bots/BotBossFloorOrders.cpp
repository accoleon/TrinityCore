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

#include "BotBossFloorOrders.h"
#include "BotAI.h"
#include "BotAreaReach.h"
#include "BotCarryRules.h"
#include "BotDungeonMgrInternal.h"
#include "BotEncounter.h"
#include "BotEncounterBoss.h"
#include "BotInstanceController.h"
#include "BotPaceOrders.h"
#include "BotSteer.h"
#include "BotTankTools.h"
#include "BotWayOrders.h"
#include "Creature.h"
#include "GameObject.h"
#include "Group.h"
#include "InstanceScript.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Timer.h"
#include <cmath>
#include <functional>
#include <string>

namespace
{
    namespace Rules = BotBossFloorRules;
    using Run = BotBossFloorOrders::Run;

    /// The members hold their place this long after the puller last asked for the boss.
    constexpr uint32 KEEP_MS = 3000;
    /// The place is this much farther from a waiting creature than a clear spot is: the members stand about it.
    constexpr float ABOUT_YD = 4.0f;
    /// The place lies on the boss's own level.
    constexpr float LEVEL_YD = 6.0f;

    Rules::Floor FloorOf(BotEncounter::ArenaRule const& arena) { return { { arena.X, arena.Y }, arena.Radius }; }
    /// The floor \a boss is fought on: its hurting arena's, or the ground round it (\a arena is null).
    Rules::Floor FloorOf(Creature const* boss, BotEncounter::ArenaRule const* arena)
    {
        return arena ? FloorOf(*arena) : Rules::Floor{ { boss->GetPositionX(), boss->GetPositionY() }, Rules::ROUND_YD };
    }

    /// The seconds from the boss's first moment in the fight to the first strike on a player outside its floor.
    float StrikeSec(uint32 spell, Map const* map)
    {
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, map->GetDifficultyID());
        uint32 firstMs = 0;
        if (info)
            for (SpellEffectInfo const& effect : info->GetEffects())
                if (effect.ApplyAuraPeriod && (!firstMs || effect.ApplyAuraPeriod < firstMs))
                    firstMs = effect.ApplyAuraPeriod;
        return float(firstMs) / 1000.0f;
    }

    /// `Rules::KeepYd` for the members of the \a tank's party and \a boss, which may be one no player can attack yet.
    float BossKeepYd(Player const* tank, Creature const* boss)
    {
        /// The cooldowns' phoenix (Invocation: Arcane Phoenix) appears up to this far from its mage.
        constexpr uint32 TALENT_ARCANE_PHOENIX = 448658, NPC_ARCANE_PHOENIX = 223453;
        constexpr float PHOENIX_BESIDE_YD = 3.0f;
        float const noticeYd = BotDungeonDetail::AggroRadius(boss, tank);
        float strikeYd = 0.0f, calledYd = 0.0f;
        if (Group const* const group = tank->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player const* const member = reference.GetSource(); member && member->IsInWorld() && member->IsAlive() && member->GetMap() == tank->GetMap())
                {
                    if (float const yd = BotDungeonMgr::HealingAreaStrikeYd(member); yd > 0.0f)
                        strikeYd = std::max(strikeYd, yd + boss->GetCombatReach() + BotAreaReach::LYING_MARGIN_YD);
                    if (member->HasAura(TALENT_ARCANE_PHOENIX))
                        calledYd = noticeYd + PHOENIX_BESIDE_YD + BotWayOrders::SummonedReach(NPC_ARCANE_PHOENIX) - tank->GetCombatReach();
                }
        return Rules::KeepYd(noticeYd, strikeYd, calledYd);
    }

    /// Whether the puller asks for the \a boss of the floor's state, walks to it, or its opener is on the way.
    bool BeginsBoss(Run const& run, Creature const* boss)
    {
        Run::CarryState::FloorState const& state = run.Carry.Floor;
        return run.Pull.OverlapBoss == state.Boss || (state.AskedMs && getMSTimeDiff(state.AskedMs, getMSTime()) < KEEP_MS)
            || BotBossFloorOrders::Begun(run, boss);
    }
}

bool BotBossFloorOrders::Find(Player* tank, Run const& run, Creature const* boss, Rules::Floor const& floor, Position const& stand,
    std::vector<ObjectGuid> const& own, Position& place)
{
    Map* const map = tank->GetMap();
    Rules::Point const from{ stand.GetPositionX(), stand.GetPositionY() };
    for (Rules::Point const& at : Rules::KeptFirst(Rules::Places(floor, from), from, { boss->GetPositionX(), boss->GetPositionY() }, BossKeepYd(tank, boss)))
    {
        float const z = map->GetHeight(tank->GetPhaseShift(), at.X, at.Y, boss->GetPositionZ() + 3.0f, true, 10.0f);
        if (z <= INVALID_HEIGHT || std::fabs(z - boss->GetPositionZ()) > LEVEL_YD)
            continue;
        Creature* nearest = nullptr;
        float margin = 0.0f;
        Movement::PointsArray way;
        if (sBotDungeonMgr->ClearOfUnengaged(tank, run, at.X, at.Y, z, nearest, margin, ABOUT_YD, false, 0.0f, &own)
            && BotSteer::WalkedPath(tank, at.X, at.Y, z, way))
        {
            place.Relocate(at.X, at.Y, z);
            return true;
        }
    }
    return false;
}

void BotBossFloorOrders::Plan(Player* tank, Run& run, Creature const* boss, Position const& stand, std::vector<ObjectGuid> const& own)
{
    Run::CarryState::FloorState& state = run.Carry.Floor;
    state = {};
    BotEncounter::ArenaRule const* const arena = BotEncounter::HurtingArena(boss);
    state.Boss = boss->GetGUID();
    state.Hurts = arena != nullptr;
    state.HasPlace = Find(tank, run, boss, FloorOf(boss, arena), stand, own, state.Place);
    RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", state.HasPlace ? "floor_place" : "floor_none").UInt("boss", boss->GetEntry())
        .UInt("spell", arena ? arena->HarmSpell : 0).Real("x", state.Place.GetPositionX()).Real("y", state.Place.GetPositionY())
        .Real("stand_yd", state.HasPlace ? stand.GetExactDist2d(state.Place) : -1.0f)
        .Real("boss_yd", state.HasPlace ? boss->GetExactDist2d(state.Place) : -1.0f).Emit();
}

void BotBossFloorOrders::Release(Run& run)
{
    // A wait that ran out keeps the boss from being asked for again at once.
    if (run.Carry.Floor.SpentMs)
        run.Carry.Floor.Takes = false;
    else
        run.Carry.Floor = {};
}

Rules::Answer BotBossFloorOrders::Ask(Player* tank, Run& run, Creature const* boss, uint32 now)
{
    Run::CarryState::FloorState& state = run.Carry.Floor;
    BotEncounter::ArenaRule const* const arena = BotEncounter::HurtingArena(boss);
    if (state.Boss == boss->GetGUID() && state.SpentMs && getMSTimeDiff(state.SpentMs, now) < Rules::AGAIN_MS)
        return Rules::Answer::Refused;
    // A new wait: the gather in progress planned its place already.
    if (state.Boss != boss->GetGUID() || state.SpentMs || !state.AskedMs || getMSTimeDiff(state.AskedMs, now) >= KEEP_MS)
    {
        if (state.Boss != boss->GetGUID() || run.Pull.WalkCarryBoss != boss->GetGUID())
            Plan(tank, run, boss, tank->GetPosition(), {});
        state.SinceMs = now ? now : 1;
    }
    state.AskedMs = now ? now : 1;

    Rules::Floor const floor = FloorOf(boss, arena);
    float const beginSec = Rules::BeginSec(tank->GetDistance(boss), BotTankTools::GatherTag(tank).RangeYd, BotPaceOrders::FootSpeed(tank));
    float const strikeSec = arena ? StrikeSec(arena->HarmSpell, tank->GetMap()) : 0.0f;
    uint32 late = 0;
    float farYd = 0.0f;
    std::string far;
    if (Group const* const group = tank->GetGroup())
        for (GroupReference const& reference : group->GetMembers())
        {
            Player const* const member = reference.GetSource();
            if (!member || member == tank || !member->IsInWorld() || !member->IsAlive() || member->GetMap() != tank->GetMap())
                continue;
            float const outYd = Rules::OutYd(floor, { member->GetPositionX(), member->GetPositionY() });
            late += Rules::InTime(outYd, BotPaceOrders::FootSpeed(member), beginSec, strikeSec) ? 0 : 1;
            if (outYd > farYd)
            {
                farYd = outYd;
                far = member->GetName();
            }
        }
    uint32 const waitedMs = getMSTimeDiff(state.SinceMs, now);
    Rules::Answer const answer = Rules::AnswerOf(arena != nullptr, state.HasPlace, late, waitedMs);
    char const* const result = answer == Rules::Answer::Begins ? "floor_ready" : answer == Rules::Answer::Waits ? "floor_waits" : "floor_spent";
    if (state.HasPlace && state.Named != result)
        RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", result).UInt("boss", boss->GetEntry()).UInt("late", late)
            .Str("far", far).Real("out_yd", farYd).Real("begin_sec", beginSec).Real("strike_sec", strikeSec).Real("waited_s", waitedMs / 1000.0)
            .Real("boss_yd", tank->GetExactDist2d(boss)).Emit();
    state.Named = result;
    if (answer == Rules::Answer::Refused)
    {
        state.SpentMs = now ? now : 1;
        state.AskedMs = 0;
    }
    return answer;
}

/// Whether a door that shuts as \a boss is pulled shuts between \a from and him. \a passed: whether one at that many yards from him does not count.
static bool DoorPartsAt(Creature const* boss, BotCarryRules::Point const& from, std::function<bool(float)> const& passed = {})
{
    InstanceScript const* const script = boss->GetInstanceScript();
    Optional<uint32> const id = script ? script->GetEncounterBossIdOfCreatureEntry(boss->GetEntry()) : Optional<uint32>();
    GuidSet const* const doors = id ? script->GetDoorsShutInProgress(*id) : nullptr;
    if (!doors)
        return false;
    auto const point = [](WorldObject const* at) { return BotCarryRules::Point{ at->GetPositionX(), at->GetPositionY(), at->GetPositionZ() }; };
    return std::any_of(doors->begin(), doors->end(), [&](ObjectGuid const& guid)
    {
        GameObject const* const door = boss->GetMap()->GetGameObject(guid);
        return door && BotCarryRules::DoorShutsBetween(from, point(boss), point(door)) && !(passed && passed(boss->GetExactDist2d(door)));
    });
}

bool BotBossFloorOrders::DoorParts(Creature const* boss, WorldObject const* object)
{
    return DoorPartsAt(boss, { object->GetPositionX(), object->GetPositionY(), object->GetPositionZ() });
}

bool BotBossFloorOrders::DoorPartsFrom(Creature const* boss, Position const& place)
{
    return DoorPartsAt(boss, { place.GetPositionX(), place.GetPositionY(), place.GetPositionZ() });
}

bool BotBossFloorOrders::LeavesOutside(Creature const* boss, Player const* tank, Unit const* one)
{
    BotCarryRules::Point const from{ one->GetPositionX(), one->GetPositionY(), one->GetPositionZ() };
    Creature const* const creature = one->ToCreature();
    // A shut door stops no creature's chase: one that comes for the tank walks through it, a caster too once the tank is out of its sight.
    if (creature && creature->GetVictim() == tank && !creature->IsSessile())
        return false;
    if (one != tank)
        return DoorPartsAt(boss, from);
    float const tankYd = boss->GetExactDist2d(tank);
    return DoorPartsAt(boss, from, [tankYd](float doorYd) { return BotCarryRules::InsideByPull(tankYd, tankYd, doorYd); });
}

bool BotBossFloorOrders::ShutsOut(Creature const* boss, Player const* member)
{
    if (DoorParts(boss, member))
        return true;
    if (!member->movespline->Initialized() || member->movespline->Finalized())
        return false;
    G3D::Vector3 const end = member->movespline->FinalDestination();
    return DoorPartsAt(boss, { end.x, end.y, end.z });
}

bool BotBossFloorOrders::StepsOut(Player* bot, float x, float y, float z)
{
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->MapId != bot->GetMapId() || entry->Wipe || entry->Ending || entry->Carry.Floor.Boss.IsEmpty())
        return false;
    Creature const* const boss = ObjectAccessor::GetCreature(*bot, entry->Carry.Floor.Boss);
    return boss && boss->IsAlive() && !boss->IsInCombat() && BeginsBoss(*entry, boss) && DoorPartsAt(boss, { x, y, z });
}

bool BotBossFloorOrders::LeavesPull(Player* bot, float x, float y, float z)
{
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->MapId != bot->GetMapId() || entry->Wipe || entry->Ending)
        return false;
    for (ObjectGuid const& guid : entry->Pack)
    {
        Creature const* const boss = ObjectAccessor::GetCreature(*bot, guid);
        if (boss && boss->IsAlive() && BotDungeonDetail::IsEncounterBoss(boss) && DoorPartsAt(boss, { x, y, z })
            && !(boss->IsInCombat() && DoorParts(boss, bot)))
            return true;
    }
    return false;
}

Rules::Answer BotBossFloorOrders::AskDoor(Player* tank, Run& run, Creature const* boss, uint32 now)
{
    Group const* const group = tank->GetGroup();
    if (!group || BotEncounter::HurtingArena(boss))
        return Rules::Answer::Begins;
    uint32 outside = 0;
    std::string far;
    for (GroupReference const& reference : group->GetMembers())
        if (Player const* const member = reference.GetSource(); member && member != tank && member->IsInWorld() && member->IsAlive()
            && member->GetMap() == boss->GetMap() && ShutsOut(boss, member))
        {
            ++outside;
            far = member->GetName();
        }
    Run::CarryState::FloorState& state = run.Carry.Floor;
    bool const own = state.Boss == boss->GetGUID();
    if (!outside && !own)
        return Rules::Answer::Begins;
    if (own && outside && state.SpentMs && getMSTimeDiff(state.SpentMs, now) < Rules::AGAIN_MS)
        return Rules::Answer::Refused;
    if (!own || state.SpentMs || !state.AskedMs || getMSTimeDiff(state.AskedMs, now) >= KEEP_MS)
    {
        state = {};
        state.Boss = boss->GetGUID();
        state.HasPlace = true;
        state.Place = tank->GetPosition();
        state.SinceMs = now ? now : 1;
    }
    state.AskedMs = now ? now : 1;
    uint32 const waitedMs = getMSTimeDiff(state.SinceMs, now);
    Rules::Answer const answer = Rules::AnswerOf(true, true, outside, waitedMs, Rules::DOOR_WAIT_MS);
    char const* const result = answer == Rules::Answer::Begins ? "door_ready" : answer == Rules::Answer::Waits ? "door_waits" : "door_spent";
    if (state.Named != result)
        RunRow("pull", "carry", tank, run.Group, run.InstanceId).Str("result", result).UInt("boss", boss->GetEntry()).UInt("late", outside)
            .Str("far", far).Real("waited_s", waitedMs / 1000.0).Real("boss_yd", tank->GetExactDist2d(boss)).Emit();
    state.Named = result;
    if (answer == Rules::Answer::Refused)
    {
        state.SpentMs = now ? now : 1;
        state.AskedMs = 0;
    }
    return answer;
}

Position const* BotBossFloorOrders::GatherPlace(Run const& run)
{
    Run::CarryState::FloorState const& state = run.Carry.Floor;
    return state.Hurts && run.Pull.WalkGather && !run.Pull.WalkCarryBoss.IsEmpty() && run.Pull.WalkCarryBoss == state.Boss && state.HasPlace && !state.SpentMs
        ? &state.Place : nullptr;
}

bool BotBossFloorOrders::FightsOnFloor(Run const& run, Creature const* creature)
{
    if (!creature || !GatherPlace(run))
        return true;
    Creature const* const boss = ObjectAccessor::GetCreature(*creature, run.Carry.Floor.Boss);
    BotEncounter::ArenaRule const* const arena = BotEncounter::HurtingArena(boss);
    return !arena || Rules::OutYd(FloorOf(*arena), { creature->GetPositionX(), creature->GetPositionY() }) <= 0.0f;
}

bool BotBossFloorOrders::Holds(Player* bot, Run const& run, Position& place)
{
    Run::CarryState::FloorState const& state = run.Carry.Floor;
    if (state.Boss.IsEmpty() || !state.HasPlace || run.Wipe || run.Ending || run.Tank == bot->GetGUID())
        return false;
    Creature const* const boss = ObjectAccessor::GetCreature(*bot, state.Boss);
    if (!boss || !boss->IsAlive() || boss->IsInCombat() || !BeginsBoss(run, boss))
        return false;
    // To the ground round a boss without a floor the members go with the puller: while it waits on its way and fights, they fight beside it.
    if (Player* const tank = !state.Hurts ? ObjectAccessor::GetPlayer(*bot, run.Tank) : nullptr; tank && tank->IsInCombat())
        if (BotAI const* const ai = dynamic_cast<BotAI const*>(tank->GetAI()); ai && ai->WaitsAtGround(getMSTime()))
            return false;
    place = state.Place;
    return true;
}

void BotBossFloorOrders::Begin(Run& run, ObjectGuid boss, uint32 now)
{
    if (!boss.IsEmpty() && run.Carry.Floor.Boss == boss)
        run.Carry.Floor.BegunMs = now ? now : 1;
}

bool BotBossFloorOrders::Begun(Run const& run, Creature const* boss)
{
    Run::CarryState::FloorState const& state = run.Carry.Floor;
    return boss && state.Boss == boss->GetGUID()
        && Rules::Begun(state.BegunMs ? int(getMSTimeDiff(state.BegunMs, getMSTime())) : -1, boss->IsInCombat());
}

bool BotBossFloorOrders::GoesIn(Player* tank)
{
    BotRunRef const entry = BotRunRef::OfBot(tank->GetGUID());
    if (!entry || entry->Tank != tank->GetGUID() || entry->MapId != tank->GetMapId() || entry->Wipe || entry->Ending)
        return false;
    Run::CarryState::FloorState const& state = entry->Carry.Floor;
    if (!state.HasPlace || !state.BegunMs || !tank->IsAlive())
        return false;
    Creature const* const boss = ObjectAccessor::GetCreature(*tank, state.Boss);
    if (!boss || !boss->IsAlive() || !Begun(*entry, boss) || !BotEncounter::HurtingArena(boss))
        return false;
    constexpr float ArrivedYd = 2.0f;
    MotionMaster* const motion = tank->GetMotionMaster();
    bool const walks = tank->isMoving() && motion->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) == POINT_MOTION_TYPE
        && !tank->movespline->Finalized()
        && std::hypot(tank->movespline->FinalDestination().x - state.Place.GetPositionX(), tank->movespline->FinalDestination().y - state.Place.GetPositionY()) <= ArrivedYd;
    if (!walks && tank->GetExactDist2d(state.Place) > ArrivedYd && BotAI::MayMoveBot(tank, MoveOwner::Run, "boss_floor"))
        motion->MovePoint(0, state.Place.GetPositionX(), state.Place.GetPositionY(), state.Place.GetPositionZ(), true);
    return true;
}

bool BotBossFloorOrders::OutOfFloor(Player* bot, Unit const* target)
{
    Creature const* const creature = target ? target->ToCreature() : nullptr;
    if (!creature || BotDungeonDetail::IsEncounterBoss(creature) || BotEncounter::IsPriorityAddInCombat(creature))
        return false;
    BotRunRef const entry = BotRunRef::OfBot(bot->GetGUID());
    if (!entry || entry->Tank == bot->GetGUID() || entry->MapId != bot->GetMapId() || entry->Wipe || entry->Ending)
        return false;
    Run::CarryState::FloorState const& state = entry->Carry.Floor;
    if (state.Boss.IsEmpty() || !state.HasPlace)
        return false;
    Creature const* const boss = ObjectAccessor::GetCreature(*bot, state.Boss);
    if (!boss || !boss->IsAlive() || (!boss->IsInCombat() && !BeginsBoss(*entry, boss)))
        return false;
    BotEncounter::ArenaRule const* const arena = BotEncounter::HurtingArena(boss);
    if (!arena && !Rules::OpensRound(boss->IsInCombat(), state.BegunMs ? int(getMSTimeDiff(state.BegunMs, getMSTime())) : -1))
        return false;
    // One that stands and casts does not come after the party: it is struck and interrupted where it stands.
    if (!arena && boss->IsInCombat() && !creature->isMoving() && (creature->HasUnitState(UNIT_STATE_CASTING) || !creature->CanMelee()))
        return false;
    return !Rules::StruckFromFloor(Rules::OutYd(FloorOf(boss, arena), { creature->GetPositionX(), creature->GetPositionY() }), bot->GetMeleeRange(creature));
}
