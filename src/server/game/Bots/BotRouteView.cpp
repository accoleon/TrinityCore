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

#include "BotRouteView.h"
#include "BotDungeonMgrInternal.h"
#include "BotEventLog.h"
#include "BotGateOrders.h"
#include "BotGroupEvent.h"
#include "BotInstanceController.h"
#include "BotLedgeRules.h"
#include "BotPullApproachOrders.h"
#include "BotSteer.h"
#include "Creature.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PathGenerator.h"
#include "Player.h"
#include "Timer.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace
{
    using Run = BotInstanceController::Run;
    using View = Run::RouteViewState;

    constexpr uint32 READ_MS = 500;
    /// A walk that found no free way inside explains a departure for this long.
    constexpr uint32 NO_WAY_MS = 20000;

    View::Place PlaceOf(Run const& run, uint64 spawnId)
    {
        BotDungeonRoute::Pull const* const pull = run.PullRoute.Route ? run.PullRoute.Route->PullOfSpawn(spawnId) : nullptr;
        if (!pull)
            return View::Place::Unplanned;
        return pull->Number == run.PullRoute.LastPull ? View::Place::ThisPull : View::Place::OtherPull;
    }
}

std::vector<View::Stander> const& BotRouteView::Standers(Player* asks, Run& run)
{
    View& view = run.RouteView;
    uint32 const now = getMSTime();
    if (view.ReadMs && getMSTimeDiff(view.ReadMs, now) < READ_MS)
        return view.Standers;
    view.ReadMs = now ? now : 1;
    view.Standers.clear();
    BotCorridorRules::Corridor const* const corridor = CorridorOf(run);
    for (auto const& [spawnId, creature] : asks->GetMap()->GetCreatureBySpawnIdStore())
    {
        if (!creature || !creature->IsInWorld() || !creature->IsAlive())
            continue;
        View::Stander stander;
        stander.Guid = creature->GetGUID();
        stander.Spawn = spawnId;
        stander.In = PlaceOf(run, spawnId);
        if (corridor)
            if (auto const keep = corridor->Avoid.find(spawnId); keep != corridor->Avoid.end())
                stander.KeepYd = keep->second;
        view.Standers.push_back(stander);
    }
    return view.Standers;
}

Creature* BotRouteView::CreatureOf(Player* asks, View::Stander const& stander)
{
    Creature* const creature = ObjectAccessor::GetCreature(*asks, stander.Guid);
    return creature && creature->IsInWorld() && creature->IsAlive() ? creature : nullptr;
}

BotCorridorRules::Corridor const* BotRouteView::CorridorOf(Run& run)
{
    View& view = run.RouteView;
    if (!run.PullRoute.Route)
        return nullptr;
    if (!view.Resolved || view.RouteId != run.PullRoute.RouteId)
    {
        view.Resolved = true;
        view.RouteId = run.PullRoute.RouteId;
        view.Way = sBotDungeonMgr->CorridorOf(run.MapId, view.RouteId);
        view.Whole.clear();
        view.Drops.clear();
        view.DropsReadMs.clear();
    }
    return view.Way.get();
}

std::vector<BotCorridorRules::Stretch> BotRouteView::StretchesTo(Run& run, uint32 pull)
{
    BotCorridorRules::Corridor const* const corridor = CorridorOf(run);
    if (!corridor)
        return {};
    uint32 const last = run.PullRoute.LastPull < BotDungeonRoute::ADDED_NUMBER ? run.PullRoute.LastPull : pull;
    if (!pull || pull >= BotDungeonRoute::ADDED_NUMBER)
        pull = BotCorridorRules::NextPull(*corridor, last);
    return BotCorridorRules::Window(*corridor, BotCorridorRules::PullBefore(*corridor, std::min(last, pull)), std::max(last, pull));
}

std::vector<BotCorridorRules::Stretch> BotRouteView::StretchesCome(Run& run)
{
    BotCorridorRules::Corridor const* const corridor = CorridorOf(run);
    if (!corridor || run.PullRoute.LastPull >= BotDungeonRoute::ADDED_NUMBER)
        return {};
    return BotCorridorRules::Window(*corridor, 0, BotCorridorRules::NextPull(*corridor, run.PullRoute.LastPull));
}

std::vector<BotPullApproach::Drop> const& BotRouteView::Drops(Player* asks, Run& run)
{
    View& view = run.RouteView;
    BotCorridorRules::Corridor const* const corridor = CorridorOf(run);
    uint32 const last = run.PullRoute.LastPull;
    if (!corridor || last >= BotDungeonRoute::ADDED_NUMBER)
        return view.Drops;
    uint32 const now = getMSTime();
    uint32 const upTo = BotCorridorRules::NextPull(*corridor, BotCorridorRules::NextPull(*corridor, last));
    Map* const map = asks->GetMap();
    PhaseShift const& phase = asks->GetPhaseShift();
    auto const floorAt = [&](BotLedgeRules::Point at, float topZ, float bottomZ, BotPullApproach::Floor& floor)
    {
        constexpr float BesideYd = 0.5f;
        BotSteer::PolyHit const hit = BotSteer::NearestPoly(BotSteer::NavQuery(map, phase, at.first, at.second), at.first, at.second, (topZ + bottomZ) / 2.0f,
            { BesideYd }, (topZ - bottomZ) / 2.0f);
        floor = { hit.Z, 0 };
        return hit.Found && hit.Z <= topZ && hit.Z >= bottomZ && std::hypot(hit.X - at.first, hit.Y - at.second) <= BesideYd;
    };
    BotLedgeRules::Ground ground;
    ground.Step = BotPullApproachOrders::FloorStepOf(asks);
    ground.At = floorAt;
    ground.Clear = [&](BotPullApproach::Drop const& drop)
    {
        constexpr float HeadYd = 3.0f;
        float const eye = drop.From.Z + HeadYd;
        return map->isInLineOfSight(phase, drop.From.X, drop.From.Y, eye, drop.To.X, drop.To.Y, eye, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)
            && map->isInLineOfSight(phase, drop.To.X, drop.To.Y, eye, drop.To.X, drop.To.Y, drop.To.Z + 1.0f, LINEOFSIGHT_ALL_CHECKS,
                VMAP::ModelIgnoreFlags::Nothing);
    };
    auto const walkYd = [&](auto const& from, auto const& to)
    {
        PathGenerator path(asks);
        path.CalculatePath(from.X, from.Y, from.Z, to.X, to.Y, to.Z);
        return BotSteer::CompleteWalkYards(path, { to.X, to.Y, to.Z });
    };
    ground.WalkYd = [&](BotPullApproach::Drop const& drop) { return walkYd(drop.From, drop.To); };
    // The walked line before and after the stretch in question.
    std::vector<BotCorridorRules::Stretch> const line = BotCorridorRules::Window(*corridor, 0, upTo);
    BotCorridorRules::Stretch const* asked = nullptr;
    ground.Joined = [&](BotPullApproach::Drop const& drop)
    {
        auto const leads = [&](auto const& from, auto const& to)
        {
            return walkYd(from, to) <= std::hypot(to.X - from.X, to.Y - from.Y) * BotLedgeRules::FAR_TIMES + BotLedgeRules::FAR_YD;
        };
        std::vector<BotCorridorRules::Stretch> walked;
        std::ranges::copy_if(line, std::back_inserter(walked), [](BotCorridorRules::Stretch const& s) { return s.From.X != s.To.X || s.From.Y != s.To.Y; });
        auto const here = std::ranges::find_if(walked, [&](BotCorridorRules::Stretch const& s) { return s.From.X == asked->From.X && s.From.Y == asked->From.Y
            && s.To.X == asked->To.X && s.To.Y == asked->To.Y; });
        if (here == walked.end())
            return true;
        return (here == walked.begin() || leads(std::prev(here)->From, drop.From)) && (std::next(here) == walked.end() || leads(drop.To, std::next(here)->To));
    };
    constexpr uint32 AgainMs = 5000;
    for (auto it = corridor->Pulls.begin(); it != corridor->Pulls.end() && it->first <= upTo; ++it)
    {
        auto const read = view.DropsReadMs.find(it->first);
        if (read != view.DropsReadMs.end() && (!read->second || getMSTimeDiff(read->second, now) < AgainMs))
            continue;
        bool loaded = true;
        for (BotCorridorRules::Stretch const& stretch : it->second)
        {
            if (stretch.From.Z - stretch.To.Z < BotLedgeRules::MIN_DROP_YD)
                continue;
            BotPullApproach::Floor floor;
            if (!floorAt({ stretch.From.X, stretch.From.Y }, stretch.From.Z + BotLedgeRules::MAX_DROP_YD, stretch.From.Z - BotLedgeRules::MAX_DROP_YD, floor)
                && !floorAt({ stretch.To.X, stretch.To.Y }, stretch.To.Z + BotLedgeRules::MAX_DROP_YD, stretch.To.Z - BotLedgeRules::MAX_DROP_YD, floor))
            {
                loaded = false;
                continue;
            }
            BotPullApproach::Drop drop;
            asked = &stretch;
            if (!BotLedgeRules::Find(stretch, ground, drop) || !BotLedgeRules::Add(view.Drops, drop))
                continue;
            float const roundYd = ground.WalkYd(drop);
            BotEvent ev("Group", "route", "ledge");
            ev.Bot(asks).By("framework");
            GroupJoinKey(ev, run.Group, run.InstanceId);
            ev.Str("result", "found").UInt("pull", it->first).Real("from_x", drop.From.X).Real("from_y", drop.From.Y).Real("from_z", drop.From.Z)
                .Real("to_x", drop.To.X).Real("to_y", drop.To.Y).Real("to_z", drop.To.Z).Real("walk_yd", std::isfinite(roundYd) ? roundYd : -1.0f).Emit();
        }
        view.DropsReadMs[it->first] = loaded ? 0 : (now ? now : 1);
    }
    return view.Drops;
}

bool BotRouteView::LeftAlone(Run& run, uint64 spawn)
{
    BotCorridorRules::Corridor const* const corridor = CorridorOf(run);
    return corridor && corridor->Avoid.count(spawn) != 0;
}

bool BotRouteView::Jump(Player* bot, Run const& run, BotPullApproach::Drop const& drop, char const* walk)
{
    constexpr float JumpSpeed = 11.0f;
    constexpr float RiseYd = 1.0f;
    constexpr float SummonYd = 15.0f;
    if (bot->HasUnitState(UNIT_STATE_ROOT | UNIT_STATE_STUNNED | UNIT_STATE_LOST_CONTROL | UNIT_STATE_JUMPING | UNIT_STATE_CHARGING) || bot->IsFalling())
        return false;
    Position const landing(drop.To.X, drop.To.Y, drop.To.Z, bot->GetAbsoluteAngle(drop.To.X, drop.To.Y));
    BotSteer::Forget(bot->GetGUID());
    bot->GetMotionMaster()->MoveJump(EVENT_JUMP, landing, JumpSpeed, RiseYd);
    uint32 summons = 0;
    std::vector<Unit*> const controlled(bot->m_Controlled.begin(), bot->m_Controlled.end());
    for (Unit* const unit : controlled)
    {
        Creature* const summon = unit ? unit->ToCreature() : nullptr;
        if (!summon || !summon->IsAlive() || !summon->IsInMap(bot) || !summon->CanFreeMove() || summon->GetExactDist2d(drop.From.X, drop.From.Y) > SummonYd
            || std::fabs(summon->GetPositionZ() - drop.From.Z) > BotLedgeRules::MIN_DROP_YD || summon->IsTotem())
            continue;
        summon->GetMotionMaster()->MoveJump(EVENT_JUMP, landing, JumpSpeed, RiseYd);
        ++summons;
    }
    BotEvent ev("Group", "route", "ledge");
    ev.Bot(bot).By("framework");
    GroupJoinKey(ev, run.Group, run.InstanceId);
    ev.Str("result", "jump").Str("walk", walk).Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
        .Real("to_x", drop.To.X).Real("to_y", drop.To.Y).Real("to_z", drop.To.Z).UInt("summons", summons).Bool("in_combat", bot->IsInCombat()).Emit();
    return true;
}

void BotRouteView::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    for (ObjectGuid const& groupGuid : controller.RunGroups())
    {
        Run* const run = controller.FindRun(groupGuid);
        BotCorridorRules::Corridor const* const corridor = run ? CorridorOf(*run) : nullptr;
        Player* const tank = corridor ? ObjectAccessor::GetPlayer(map, run->Tank) : nullptr;
        // Past its last pull the corridor says nothing.
        if (!tank || !tank->IsAlive() || corridor->Pulls.empty() || run->PullRoute.LastPull > corridor->Pulls.rbegin()->first)
            continue;
        View& view = run->RouteView;
        if (view.Whole.empty())
            view.Whole = BotCorridorRules::Window(*corridor, 0, corridor->Pulls.rbegin()->first);
        float const outYd = BotCorridorRules::OutsideYd(view.Whole, tank->GetPositionX(), tank->GetPositionY());
        view.Entered = view.Entered || outYd <= 0.0f;
        // The walk from the dungeon's door to the corridor is none out of it.
        if (!view.Entered || view.Left == (outYd > (view.Left ? 0.0f : BotCorridorRules::LEFT_YD)))
            continue;
        view.Left = !view.Left;
        BotCorridorRules::LeaveView why;
        why.Errand = BotGateOrders::WalkOf(controller, *run, tank) != 0;
        why.Regroup = run->Recovery.Active;
        why.Fights = tank->IsInCombat() && (run->Pull.WalkCollapseMs
            || (run->Pull.Walk == Run::PullState::WalkPlanState::None && !run->Chain.ChainGathering));
        why.NoWay = view.NoWayMs && getMSTimeDiff(view.NoWayMs, now) < NO_WAY_MS;
        uint32 const outMs = view.Left ? 0 : getMSTimeDiff(view.LeftMs, now);
        view.LeftMs = now;
        BotEvent ev("Group", "route", "corridor");
        ev.Bot(tank).By("framework");
        GroupJoinKey(ev, run->Group, run->InstanceId);
        ev.Str("result", view.Left ? "left" : "back").Str("reason", view.Left ? BotCorridorRules::LeaveReason(why) : "").Real("out_yd", outYd)
            .UInt("last_pull", run->PullRoute.LastPull).Real("x", tank->GetPositionX()).Real("y", tank->GetPositionY())
            .UInt("ms", outMs).Bool("in_combat", tank->IsInCombat()).Emit();
    }
}
