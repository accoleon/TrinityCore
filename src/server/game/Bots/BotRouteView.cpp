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
#include "Creature.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "Timer.h"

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
