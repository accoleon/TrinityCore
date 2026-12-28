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

// The run's pull route (`bot_dungeon_route_pull`, the guide's `route` lines): the route's packs are pulled in route
// order and every other spawn is walked past.

#include "BotCarryOrders.h"
#include "BotAI.h"
#include "BotCrossOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotEncounterBoss.h"
#include "BotForcesOrders.h"
#include "BotGuideMgr.h"
#include "BotInstanceController.h"
#include "BotInstanceLog.h"
#include "BotPassageOrders.h"
#include "BotPullerOrders.h"
#include "ChallengeModeRun.h"
#include <algorithm>

namespace
{
    /// A pending route pull is walked to when one of its creatures, or one of a later pull, stands within this of the puller.
    constexpr float BOT_DUNGEON_ROUTE_RANGE_YD = 200.0f;
    /// The pending route pulls one pick looks at, and the ones it asks `PickNextPack` about.
    constexpr std::size_t BOT_DUNGEON_ROUTE_LOOKAHEAD = 4;
    constexpr uint32 BOT_DUNGEON_ROUTE_TRIES = 2;
    /// The margin past the nearest creature of the pull that the head search covers.
    constexpr float BOT_DUNGEON_ROUTE_SEARCH_MARGIN_YD = 8.0f;
}

BotDungeonRoute::Route const* BotPullerOrders::RunRoute(Player* bot, Run& run)
{
    Map* const map = bot->GetMap();
    if (!map || map->GetId() != run.MapId)
        return run.PullRoute.Route.get();

    InstanceMap const* const instance = map->ToInstanceMap();
    ChallengeModeRun const* const challenge = instance ? instance->GetChallengeModeRun() : nullptr;
    run.PullRoute.KeyLevel = challenge ? challenge->GetLevel() : 0;
    uint32 const difficulty = BotDungeonRoute::RunDifficulty(challenge != nullptr, uint32(map->GetDifficultyID()));
    if (difficulty == run.PullRoute.Difficulty)
        return run.PullRoute.Route.get();

    uint32 const routeId = BotInstanceController::RouteOfGroup(bot->GetGroup(), run.MapId, difficulty);
    std::shared_ptr<BotDungeonRoute::Route const> route = sBotDungeonMgr->RouteOf(run.MapId, difficulty, routeId);
    if (route && !run.CarryAllowed)
        route = std::make_shared<BotDungeonRoute::Route const>(BotDungeonRoute::WithoutCarry(*route));
    run.PullRoute.Difficulty = difficulty;
    run.PullRoute.RouteId = routeId;
    run.PullRoute.Route = route;
    run.PullRoute.Guide = route;
    run.PullRoute.LastPull = 0;
    run.PullRoute.LastHead = ObjectGuid::Empty;
    run.PullRoute.WalkedPast.clear();
    std::string const routeName = BotInstanceController::RouteName(run.MapId, difficulty, routeId);
    if (BotInstanceLog* const log = map->GetBotInstanceLog(); log && challenge)
        log->KeystoneRoute(routeName);
    RunRow("pull", "route", bot, run.Group, run.InstanceId).Str("result", route ? "active" : "none").UInt("difficulty", difficulty).UInt("route", routeId)
        .Str("route_name", routeName).Bool("given", !BotInstanceController::RouteGivenTo(run.Group).empty())
        .UInt("pulls", route ? route->Pulls.size() : 0).UInt("spawns", route ? route->Spawns.size() : 0)
        .Bool("carry", run.CarryAllowed).Emit();
    return run.PullRoute.Route.get();
}

bool BotPullerOrders::RouteWalksPast(Player* bot, Run& run, Creature* creature)
{
    BotDungeonRoute::Route const* const route = RunRoute(bot, run);
    if (!route || !creature)
        return false;

    bool fighting = false;
    if (creature->IsInCombat())
        if (Group* const group = bot->GetGroup())
            for (GroupReference const& reference : group->GetMembers())
                if (Player* const member = reference.GetSource(); member && creature->IsInCombatWith(member))
                {
                    fighting = true;
                    break;
                }

    // The carry lane's decision (`BotCarryOrders`): a carried pull, a creature beside it and a pull deferred behind the
    // carry wait, walked past, until the carry boss can be pulled (the carry gather takes the carried pulls then).
    bool const carryWaits = !fighting && !IsEncounterBoss(creature) && BotCarryOrders::Waits(run, creature);
    if (!carryWaits && !BotDungeonRoute::WalksPast(route, creature->GetSpawnId(), IsEncounterBoss(creature), fighting))
        return false;

    if (run.PullRoute.WalkedPast.insert(creature->GetGUID()).second)
        RunRow("pull", "route_skip", bot, run.Group, run.InstanceId).UInt("entry", creature->GetEntry()).Str("name", creature->GetName())
            .UInt("spawn_id", creature->GetSpawnId()).Real("yd", bot->GetExactDist(creature))
            .Real("x", creature->GetPositionX()).Real("y", creature->GetPositionY()).Emit();
    return true;
}

std::vector<std::size_t> BotPullerOrders::PendingRoutePulls(BotInstanceController& controller, Player* bot, Run& run, BotDungeonRoute::Route const& route,
    std::vector<std::vector<Creature*>>& creatures, bool waiting /*= false*/)
{
    Party& party = PartyOf(controller, run);
    Map* const map = bot->GetMap();
    // A route pull's guide kill is reached when the guide step the run acts on has come to that kill's order; a boss the
    // guide does not name holds nothing back.
    BotGuideStep const* const current = sBotDungeonMgr->CurrentGuideStep(run);
    uint32 const currentOrder = current ? current->Order : run.Walk.GuideOrder;
    auto const reached = [&run, currentOrder](uint32 boss)
    {
        for (BotGuideStep const& step : run.Guide->Steps)
            if (step.Action == BotGuideAction::Kill && step.NpcId == boss)
                return step.Order <= currentOrder;
        return true;
    };
    // The creatures of a spawn the puller may still pull: alive, hostile, not given up on.
    auto const pullable = [&](uint64 spawn) -> Creature*
    {
        auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
        for (auto it = range.first; it != range.second; ++it)
        {
            Creature* const creature = it->second;
            if (creature && creature->IsInWorld() && creature->IsAlive() && (!waiting || !creature->IsInCombat()) && IsFightableHostile(bot, creature)
                && !BotAI::HoldsUnreachable(bot, creature->GetGUID()) && !party.PullSkip.count(creature->GetGUID())
                && !run.Pull.Leftover.count(creature->GetGUID()) && !RouteWalksPast(bot, run, creature))
                return creature;
        }
        return nullptr;
    };

    std::vector<std::size_t> pending = BotDungeonRoute::Pending(route, reached,
        [&pullable](uint64 spawn) { return pullable(spawn) != nullptr; }, BOT_DUNGEON_ROUTE_LOOKAHEAD);
    // The pull the controller chose to bring to the fight is asked first (`BotPrepOrders::UpdateLeftover`).
    if (run.Pull.OverlapPull)
        std::stable_partition(pending.begin(), pending.end(),
            [&](std::size_t index) { return route.Pulls[index].Number == run.Pull.OverlapPull; });
    creatures.clear();
    for (std::size_t const index : pending)
    {
        std::vector<Creature*>& pull = creatures.emplace_back();
        for (uint64 const spawn : route.Pulls[index].Spawns)
            if (Creature* const creature = pullable(spawn))
                pull.push_back(creature);
    }
    return pending;
}

Creature* BotPullerOrders::PickRoutePull(BotInstanceController& controller, Player* bot, Run& run, PullDensity const& density, std::vector<ObjectGuid>& outPack,
    uint32& densityRefused)
{
    BotDungeonRoute::Route const* const route = RunRoute(bot, run);
    if (!route || !run.Guide)
        return nullptr;

    std::vector<std::vector<Creature*>> creatures;
    std::vector<std::size_t> pending = PendingRoutePulls(controller, bot, run, *route, creatures,
        /*waiting=*/run.Pull.OverlapPull != 0);
    BotPassageOrders::Cut(controller, bot, run, *route, pending);

    PullDensity ordered = density;
    ordered.MaxNearby = BotDungeonPackMath::RouteMaxNearby(run.PullRoute.KeyLevel, density.MaxNearby);
    std::vector<BotDungeonRoute::Waiting> waits;
    for (std::size_t k = 0; k < pending.size(); ++k)
    {
        float nearest = std::numeric_limits<float>::max();
        for (Creature const* const creature : creatures[k])
            nearest = std::min(nearest, bot->GetExactDist2d(creature));
        waits.push_back({ nearest, route->Pulls[pending[k]].Added });
    }
    for (std::size_t const k : BotDungeonRoute::PullsToTry(waits, BOT_DUNGEON_ROUTE_RANGE_YD, BotForcesOrders::ADDED_RANGE_YD, BOT_DUNGEON_ROUTE_TRIES))
    {
        BotDungeonRoute::Pull const& pull = route->Pulls[pending[k]];
        float const nearest = waits[k].Yd;
        Creature* const target = PickNextPack(controller, bot, run, ordered, outPack, nearest + BOT_DUNGEON_ROUTE_SEARCH_MARGIN_YD,
            /*onTheWay=*/false, &densityRefused, /*engagedOnly=*/false, &pull.Spawns);
        if (target)
        {
            // The pick repeats every tick until the pull commits (the party and patrol holds): one row per head.
            if (run.PullRoute.LastHead != target->GetGUID())
                RunRow("pull", "route_pull", bot, run.Group, run.InstanceId).UInt("route_pull", pull.Number)
                    .UInt("previous", run.PullRoute.LastPull).UInt("boss", pull.BossEntry).UInt("entry", target->GetEntry())
                    .Str("name", target->GetName()).UInt("spawn_id", target->GetSpawnId()).Real("yd", bot->GetExactDist(target))
                    .UInt("pack", outPack.size()).Bool("added", pull.Added).Emit();
            run.PullRoute.LastPull = pull.Place();
            run.PullRoute.LastHead = target->GetGUID();
            return target;
        }
        if (BotCrossOrders::IsCrossing(bot) || densityRefused)
            return nullptr;
    }
    return nullptr;
}
