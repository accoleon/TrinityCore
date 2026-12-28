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


#include "BotOfferingOrders.h"
#include "BotAggroMap.h"
#include "BotCarryOrders.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonRoute.h"
#include "BotGateOrders.h"
#include "BotGateRules.h"
#include "BotGatherCapacity.h"
#include "BotInstanceController.h"
#include "BotWayRules.h"
#include "Creature.h"
#include "Map.h"
#include "PathGenerator.h"
#include "Player.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <sstream>

using namespace BotDungeonDetail;

namespace
{
    // Creatures this near one another come to the same fight.
    constexpr float FIGHT_LINK_YD = 15.0f;
    // A fight the party is not projected to live through is worth any longer way.
    constexpr double UNFIT_FIGHT_SEC = 600.0;
    // How much longer the puller's way round a creature may be than the straight one.
    constexpr float TRIP_ROUND_YD = 40.0f;

    /// A walk of the puller's trip: its navmesh path, the straight line where there is none in one piece.
    struct Leg
    {
        float Yd = 0.0f;
        std::vector<std::pair<float, float>> Points;

        bool Meets(BotDungeonRoute::Threat const& threat) const
        {
            for (std::size_t i = 1; i < Points.size(); ++i)
                if (BotDungeonRoute::ApproachCost(Points[i - 1].first, Points[i - 1].second, Points[i].first, Points[i].second, { threat }))
                    return true;
            return false;
        }
    };
    Leg LegOf(Player* puller, Position const& a, Position const& b)
    {
        PathGenerator path(puller);
        path.CalculatePath(a.GetPositionX(), a.GetPositionY(), a.GetPositionZ(), b.GetPositionX(), b.GetPositionY(), b.GetPositionZ());
        Leg leg;
        if ((path.GetPathType() & PATHFIND_NORMAL) && !(path.GetPathType() & ~(PATHFIND_NORMAL | PATHFIND_FARFROMPOLY)))
        {
            leg.Yd = path.GetPathLength();
            for (G3D::Vector3 const& point : path.GetPath())
                leg.Points.emplace_back(point.x, point.y);
        }
        if (leg.Points.size() < 2)
        {
            leg.Yd = a.GetExactDist(b);
            leg.Points = { { a.GetPositionX(), a.GetPositionY() }, { b.GetPositionX(), b.GetPositionY() } };
        }
        return leg;
    }
}

double BotOfferingOrders::FightSec(BotInstanceController& controller, Player* puller, BotDungeonMgr::Run const& run,
    std::vector<BotDungeonRoute::Threat> const& threats, std::vector<Creature*> const& creatures, std::vector<std::size_t> const& on,
    std::map<std::vector<std::size_t>, double>& known)
{
    std::vector<BotDungeonRoute::Threat> places;
    for (std::size_t const i : on)
        places.push_back(threats[i]);
    double sec = 0.0;
    for (std::vector<std::size_t> const& fight : BotGateRules::Fights(places, FIGHT_LINK_YD))
    {
        std::vector<std::size_t> key;
        for (std::size_t const k : fight)
            key.push_back(on[k]);
        std::sort(key.begin(), key.end());
        auto const [at, fresh] = known.try_emplace(key, 0.0);
        if (fresh)
        {
            std::vector<Creature*> pack;
            for (std::size_t const i : key)
                pack.push_back(creatures[i]);
            double killSec = 0.0;
            at->second = BotGatherCapacity::FitsBeside(controller, puller, run, {}, pack, killSec) ? killSec : UNFIT_FIGHT_SEC;
        }
        sec += at->second;
    }
    return sec;
}

std::vector<BotDungeonRoute::Threat> BotOfferingOrders::Threats(Player* puller, BotDungeonMgr::Run const& run,
    BotDungeonRoute::Route const* route, bool costs, std::set<ObjectGuid> const& without, std::vector<Creature*>* creatures)
{
    // Percent of the party's health, so a creature's cost is a whole number of at least 1.
    constexpr double COST_SCALE = 100.0;
    constexpr uint32 UNWANTED_FIGHT = 2;

    BotControllerRef const controller = BotControllerRef::OfObject(puller);
    std::vector<BotDungeonRoute::Threat> threats;
    for (auto const& [spawnId, creature] : puller->GetMap()->GetCreatureBySpawnIdStore())
    {
        if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || creature->IsCritter()
            || without.count(creature->GetGUID()) || !IsFightableHostile(puller, creature))
            continue;
        double const cost = costs && controller ? BotGatherCapacity::PullCost(*controller, puller, run, creature) : 0.0;
        bool const unwanted = route && (!route->Holds(spawnId) || BotCarryOrders::IntoOf(run, creature));
        threats.push_back({ creature->GetPositionX(), creature->GetPositionY(), AggroRadius(creature, puller) + BotWayRules::MARGIN_YD,
            std::max<uint32>(1, uint32(std::lround(cost * COST_SCALE))) * (unwanted ? UNWANTED_FIGHT : 1) });
        if (creatures)
            creatures->push_back(creature);
    }
    return threats;
}

std::vector<BotGateRules::Wakes> BotOfferingOrders::WakesOf(Player* puller, BotDungeonMgr::Run const& run, BotDungeonRoute::Route const* route,
    std::vector<BotDungeonMgr::Run::GateState::GateSpawn const*> const& spawns)
{
    std::vector<BotGateRules::Wakes> wakes(spawns.size(), BotGateRules::Wakes::Nothing);
    if (!route)
        return wakes;
    for (auto const& [spawnId, creature] : puller->GetMap()->GetCreatureBySpawnIdStore())
    {
        if (!creature || !creature->IsInWorld() || !creature->IsAlive() || creature->IsInCombat() || creature->IsCritter())
            continue;
        BotGateRules::Wakes const kind = BotCarryOrders::IntoOf(run, creature) ? BotGateRules::Wakes::Carried
            : !route->Holds(spawnId) ? BotGateRules::Wakes::OffRoute : BotGateRules::Wakes::Nothing;
        if (kind == BotGateRules::Wakes::Nothing || !IsFightableHostile(puller, creature))
            continue;
        for (std::size_t i = 0; i < spawns.size(); ++i)
            if (creature->GetExactDist2d(spawns[i]->X, spawns[i]->Y) <= AggroRadius(creature, puller))
                wakes[i] = std::max(wakes[i], kind);
    }
    return wakes;
}

BotOfferingOrders::Choice BotOfferingOrders::Pick(Player* puller, BotDungeonMgr::Run const& run, BotDungeonRoute::Route const* route,
    std::vector<BotDungeonMgr::Run::GateState::GateSpawn const*> const& open, std::vector<BotGateRules::Part> const& parts,
    std::optional<Position> const& spendsAt)
{
    std::vector<Creature*> creatures;
    std::vector<BotDungeonRoute::Threat> const threats = Threats(puller, run, route, true, {}, &creatures);
    float const x = puller->GetPositionX(), y = puller->GetPositionY();
    std::vector<std::pair<float, float>> targets;
    Choice choice;
    choice.Threats = threats.size();
    std::ostringstream costs;
    for (std::size_t i = 0; i < open.size(); ++i)
    {
        targets.emplace_back(open[i]->X, open[i]->Y);
        float const yd = std::hypot(open[i]->X - x, open[i]->Y - y);
        if (yd < std::hypot(open[choice.Nearest]->X - x, open[choice.Nearest]->Y - y))
            choice.Nearest = i;
        costs << (i ? " " : "") << (open[i]->Key & 0xFFFFFFFFFFFFFFull) << ':'
            << BotDungeonRoute::ApproachCost(x, y, open[i]->X, open[i]->Y, threats) << ':' << uint32(yd);
    }
    choice.Costs = costs.str();
    std::vector<BotGateRules::Wakes> const wakes = WakesOf(puller, run, route, open);
    std::vector<uint8> ranks;
    for (std::size_t i = 0; i < open.size(); ++i)
        ranks.push_back(BotGateRules::PickRank(parts[i], wakes[i]));
    std::vector<std::size_t> const from = BotGateRules::LowestRanked(ranks);
    std::vector<std::pair<float, float>> choices;
    for (std::size_t const i : from)
        choices.push_back(targets[i]);
    BotControllerRef const controller = BotControllerRef::OfObject(puller);
    if (controller && spendsAt && from.size() > 1 && std::all_of(from.begin(), from.end(), [&](std::size_t i) { return parts[i] == BotGateRules::Part::Gathers; }))
    {
        std::map<std::vector<std::size_t>, double> known;
        // No fight of a trip: the pack carried into the boss, which is drawn next either way, and a patrol, which walks on.
        std::vector<bool> passed;
        std::vector<BotDungeonRoute::Threat> strange;
        for (std::size_t i = 0; i < threats.size(); ++i)
        {
            passed.push_back(BotCarryOrders::IntoOf(run, creatures[i]) != 0 || BotAggroMap::IsPatrol(creatures[i]));
            if (!passed.back())
                strange.push_back(threats[i]);
        }
        // The puller's walk goes round what stands beside the way (`BotCarryOrders::WaypointRound`).
        auto const goesRound = [&strange](Position const& a, Position const& b)
        {
            return BotGateRules::ClearWay(a.GetPositionX(), a.GetPositionY(), b.GetPositionX(), b.GetPositionY(), strange, TRIP_ROUND_YD);
        };
        std::vector<BotGateRules::Trip> trips;
        std::ostringstream text;
        for (std::size_t const spawn : from)
        {
            Position const at(open[spawn]->X, open[spawn]->Y, open[spawn]->Z);
            Leg const there = LegOf(puller, puller->GetPosition(), at), back = LegOf(puller, at, *spendsAt);
            std::vector<std::size_t> on;
            BotGateRules::Trip trip;
            bool const thereRound = goesRound(puller->GetPosition(), at), backRound = goesRound(at, *spendsAt);
            for (std::size_t i = 0; i < threats.size(); ++i)
            {
                if (passed[i])
                    continue;
                bool const met = !thereRound && there.Meets(threats[i]);
                if (met)
                    trip.Cost += threats[i].Weight;
                if (met || (!backRound && back.Meets(threats[i])))
                    on.push_back(i);
            }
            trip.Yd = there.Yd + back.Yd;
            trip.FightSec = BotGateRules::TripFightSec(FightSec(*controller, puller, run, threats, creatures, on, known), wakes[spawn]);
            text << (trips.empty() ? "" : " ") << (open[from[trips.size()]]->Key & 0xFFFFFFFFFFFFFFull) << ':' << uint32(trip.Yd) << ':'
                << uint32(std::lround(trip.FightSec));
            trips.push_back(trip);
        }
        choice.Trips = text.str();
        std::size_t const best = BotGateRules::Quickest(trips, puller->GetSpeed(MOVE_RUN));
        choice.Index = from[best];
        choice.FightSec = trips[best].FightSec;
        choice.Cost = BotDungeonRoute::ApproachCost(x, y, open[choice.Index]->X, open[choice.Index]->Y, threats);
    }
    else
        choice.Index = from[BotDungeonRoute::PickApproach(x, y, choices, threats, &choice.Cost)];
    choice.NearestCost = BotDungeonRoute::ApproachCost(x, y, open[choice.Nearest]->X, open[choice.Nearest]->Y, threats);
    return choice;
}
