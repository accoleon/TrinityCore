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

#include "BotForcesOrders.h"
#include "BotAI.h"
#include "BotBoonOrders.h"
#include "BotCarryOrders.h"
#include "BotConfig.h"
#include "BotDungeonMgrInternal.h"
#include "BotDungeonPrepRules.h"
#include "BotEncounterBoss.h"
#include "BotGateOrders.h"
#include "BotGatherCapacity.h"
#include "BotGuideMgr.h"
#include "BotGuideWalkOrders.h"
#include "BotInstanceController.h"
#include "BotOrderEmit.h"
#include "BotPassageOrders.h"
#include "BotPullChainOrders.h"
#include "BotPullerOrders.h"
#include "BotWakeGate.h"
#include "ChallengeModeRun.h"
#include "Creature.h"
#include "CreatureGroups.h"
#include "GameObject.h"
#include "Group.h"
#include "InstanceScenario.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "PathGenerator.h"
#include "Player.h"
#include "StringFormat.h"
#include "World.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <set>

using namespace BotDungeonDetail;

namespace
{
    using ForcesItem = BotForcesRules::Candidate;
    using BotForcesRules::Join;
    using BotForcesRules::Pack;
    using BotForcesRules::Place;
    using BotForcesRules::Stop;
    using BotOrder::Order;
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    // A shortage or surplus is acted on once it stood this long: a kill's credit and its corpse are one tick apart.
    constexpr uint32 STANDS_MS = 3000;
    // A shortage no pack covers is looked at again after this long.
    constexpr uint32 PLAN_AGAIN_MS = 15000;
    // The puller's route pick reaches this far: a pull the route has left farther behind is not gone back for by itself.
    constexpr float BEHIND_YD = 200.0f;
    // A pack this near a route pull is asked for as part of its fight.
    constexpr double JOIN_YD = 60.0;
    // What a pack left standing keeps clear of the walks, and of the stands, gates and boons.
    constexpr float KEEP_YD = 20.0f;
    constexpr float STAND_YD = 30.0f;
    constexpr double LEAVE_DETOUR_YD = 10.0;
    // The walks between the places: each to its nearest ones, a path the navmesh search finds in one piece.
    constexpr std::size_t WALK_NEIGHBOURS = 6;
    constexpr float WALK_MAX_YD = 160.0f;
    constexpr uint32 WALKS_A_TICK = 40;
    constexpr float SPOT_YD = 10.0f;
    constexpr uint64 GUIDE_KEY = uint64(1) << 56;

    bool Eligible(Player* tank, Creature* creature)
    {
        return creature && creature->IsInWorld() && creature->IsAlive() && creature->GetSpawnId() && !creature->IsCritter()
            && !creature->IsControlledByPlayer() && IsFightableHostile(tank, creature);
    }

    Creature* LivingOf(Map* map, uint64 spawn)
    {
        auto const range = map->GetCreatureBySpawnIdStore().equal_range(spawn);
        for (auto it = range.first; it != range.second; ++it)
            if (it->second && it->second->IsInWorld() && it->second->IsAlive())
                return it->second;
        return nullptr;
    }

    BotForcesOrders::Walk MeasureWalk(Player* tank, BotForcesOrders::Spot const& a, BotForcesOrders::Spot const& b)
    {
        BotForcesOrders::Walk walk;
        PathGenerator path(tank);
        path.CalculatePath(a.X, a.Y, a.Z, b.X, b.Y, b.Z);
        if ((path.GetPathType() & PATHFIND_NORMAL) && !(path.GetPathType() & ~(PATHFIND_NORMAL | PATHFIND_FARFROMPOLY)))
        {
            walk.Yd = path.GetPathLength();
            for (G3D::Vector3 const& point : path.GetPath())
                walk.Points.emplace_back(point.x, point.y);
        }
        return walk;
    }

    float YardsTo(std::vector<std::pair<float, float>> const& points, float x, float y)
    {
        float best = std::numeric_limits<float>::max();
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            auto const [ax, ay] = points[i ? i - 1 : 0];
            float const dx = points[i].first - ax, dy = points[i].second - ay;
            float const len2 = dx * dx + dy * dy;
            float const t = len2 > 0.0f ? std::clamp(((x - ax) * dx + (y - ay) * dy) / len2, 0.0f, 1.0f) : 0.0f;
            best = std::min(best, std::hypot(ax + t * dx - x, ay + t * dy - y));
        }
        return best;
    }
}

/// What the lane sees of one run this tick.
struct BotForcesOrders::Survey
{
    struct PullView
    {
        BotDungeonRoute::Pull const* Of = nullptr;
        uint32 Section = 0;
        std::vector<Creature*> Living;
        bool Started = false;           // one of it fights the party or is of the pack the puller is on
        bool Carried = false;
    };

    BotForcesRules::Reading Now;
    std::vector<uint32> Sections;       // the route's bosses, in its order
    std::vector<PullView> Pulls;        // the run's route
    std::set<uint64> Planned;           // the living spawns the plan counts on
    std::string GivenUp;
    std::size_t Killed = 0;

    uint32 SectionOf(uint32 boss) const
    {
        return uint32(std::find(Sections.begin(), Sections.end(), boss) - Sections.begin());
    }
    /// The places the party still goes to, in order, and what each is: its view, none for a boss.
    std::vector<Stop> Stops(Run const& run, std::vector<PullView const*>& of) const
    {
        std::vector<Stop> stops;
        for (uint32 s = 0; s < Sections.size(); ++s)
        {
            bool const killed = run.Walk.GuideKilled.count(Sections[s]) != 0;
            for (PullView const& pull : Pulls)
                if (pull.Section == s && !pull.Started && !pull.Carried && !pull.Living.empty())
                {
                    stops.push_back({ s, false });
                    of.push_back(&pull);
                }
            if (!killed && Sections[s])
            {
                stops.push_back({ s, true });
                of.push_back(nullptr);
            }
        }
        return stops;
    }
};

BotForcesRules::Reading const* BotForcesOrders::ReadingOf(BotInstanceController& controller, ObjectGuid group)
{
    auto const it = controller.ForcesState().Parties.find(group);
    return it == controller.ForcesState().Parties.end() || !it->second.Read ? nullptr : &it->second.Last;
}

void BotForcesOrders::Plan(BotInstanceController& controller, InstanceMap* map)
{
    uint32 const now = getMSTime();
    for (ObjectGuid const& group : controller.RunGroups())
    {
        Run* const run = controller.FindRun(group);
        Player* const tank = run && run->MapId == map->GetId() ? ObjectAccessor::GetPlayer(map, run->Tank) : nullptr;
        if (tank && tank->IsInWorld() && run->Guide)
            PlanRun(controller, map, *run, tank, now);
    }
    BotOrder::Board& board = controller.OrderBoard();
    for (Order& order : board.Of(OrderKind::Forces))
        if (BotOrder::IsOpen(order.State) && !controller.FindRun(order.Party))
            board.SetState(order, OrderState::Cancelled, Reason::WindowClosed, now);
    BotOrder::EmitChanges(board, map);
}

BotForcesOrders::Survey BotForcesOrders::Look(BotInstanceController& controller, Party& party, Run& run, Player* tank, InstanceMap* map)
{
    Survey out;
    Group const* const group = tank->GetGroup();
    BotDungeonRoute::Route const& route = *run.PullRoute.Route;
    auto const value = [&party](uint32 entry) { auto const it = party.Values.find(entry); return it == party.Values.end() ? 0 : it->second; };
    auto const puller = controller.PullerState().Parties.find(run.Group);
    auto const skipped = [&](Creature const* creature)
    {
        return puller != controller.PullerState().Parties.end() && puller->second.PullSkip.count(creature->GetGUID()) != 0;
    };
    for (BotDungeonRoute::Pull const& pull : run.PullRoute.Guide->Pulls)
        if (std::find(out.Sections.begin(), out.Sections.end(), pull.BossEntry) == out.Sections.end())
            out.Sections.push_back(pull.BossEntry);
    out.Killed = run.Walk.GuideKilled.size();
    std::set<uint32> counted;
    for (BotDungeonRoute::Pull const& pull : route.Pulls)
    {
        Survey::PullView view;
        view.Of = &pull;
        view.Section = out.SectionOf(pull.BossEntry);
        uint32 const into = BotDungeonRoute::CarriedInto(pull, run.PullRoute.KeyLevel);
        view.Carried = into && !run.Carry.Done.count(into);
        float nearest = std::numeric_limits<float>::max();
        std::vector<Creature*> living;
        for (uint64 const spawn : pull.Spawns)
        {
            if (Creature* const creature = LivingOf(map, spawn))
            {
                // One that is beaten, not killed, turns friendly. One a member controls is friendly until the control ends.
                if (creature->IsCharmed() || !creature->IsFriendlyTo(tank))
                {
                    living.push_back(creature);
                    nearest = std::min(nearest, tank->GetExactDist2d(creature));
                }
                continue;
            }
            // Not loaded yet: it waits there unless it has died.
            CreatureData const* const data = sObjectMgr->GetCreatureData(spawn);
            if (data && !map->IsGridLoaded(data->spawnPoint) && !map->GetCreatureRespawnTime(spawn))
            {
                out.Now.Pulls += value(data->id);
                out.Planned.insert(spawn);
            }
        }
        bool const behind = pull.Place() < run.PullRoute.LastPull && !pull.Added && nearest > BEHIND_YD;
        for (Creature* const creature : living)
        {
            counted.insert(creature->GetEntry());
            bool const fights = creature->IsCharmed() || BotWakeGate::FightsParty(creature, group)
                || std::find(run.Pack.begin(), run.Pack.end(), creature->GetGUID()) != run.Pack.end();
            char const* why = fights ? nullptr : behind ? "behind" : skipped(creature) ? "skipped"
                : BotAI::HoldsUnreachable(tank, creature->GetGUID()) ? "unreachable" : nullptr;
            if (why)
            {
                out.GivenUp += Trinity::StringFormat("{}{}:{}", out.GivenUp.empty() ? "" : " ", creature->GetSpawnId(), why);
                continue;
            }
            view.Started = view.Started || fights;
            view.Living.push_back(creature);
            out.Now.Pulls += value(creature->GetEntry());
            out.Planned.insert(creature->GetSpawnId());
        }
        out.Pulls.push_back(std::move(view));
    }
    // A boss that is on a route pull is counted there.
    std::set<uint32> bosses;
    for (BotGuideStep const& step : run.Guide->Steps)
        if (step.Action == BotGuideAction::Kill && step.NpcId && !run.Walk.GuideKilled.count(step.NpcId) && !counted.count(step.NpcId)
            && bosses.insert(step.NpcId).second)
            out.Now.Bosses += value(step.NpcId);
    return out;
}

BotForcesOrders::Party& BotForcesOrders::PartyFor(BotInstanceController& controller, Run& run)
{
    auto const [at, fresh] = controller.ForcesState().Parties.try_emplace(run.Group);
    if (fresh)
    {
        // A run that moved here from another instance starts from its guide's route.
        at->second.NextNumber = BotDungeonRoute::ADDED_NUMBER;
        run.PullRoute.Route = run.PullRoute.Guide;
    }
    return at->second;
}

namespace
{
    float LinkYards() { return std::max(10.0f, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS)); }

    /// The formation of \a creature whose members assist each other (its leader's spawn id), 0 when none.
    uint64 AssistLeaderOf(Creature const* creature)
    {
        FormationInfo const* const formation = sFormationMgr->GetFormationInfo(creature->GetSpawnId());
        return formation && (formation->GroupAI & FLAG_MEMBERS_ASSIST_MEMBER) == FLAG_MEMBERS_ASSIST_MEMBER ? formation->LeaderSpawnId : 0;
    }

    /// Per creature the pack it stands in: those within the assistance radius of each other or of one assisting formation share it.
    std::vector<uint32> PacksOf(std::vector<Creature*> const& creatures)
    {
        std::vector<uint32> packs(creatures.size());
        for (uint32 i = 0; i < packs.size(); ++i)
            packs[i] = i;
        for (std::size_t i = 0; i < creatures.size(); ++i)
            for (std::size_t k = i + 1; k < creatures.size(); ++k)
                if (packs[i] != packs[k] && (creatures[i]->GetExactDist(creatures[k]) <= LinkYards()
                    || (AssistLeaderOf(creatures[i]) && AssistLeaderOf(creatures[i]) == AssistLeaderOf(creatures[k]))))
                    std::replace(packs.begin(), packs.end(), uint32(packs[k]), uint32(packs[i]));
        return packs;
    }
}

void BotForcesOrders::DropWayRest(BotInstanceController& controller, Run& run, Player* tank)
{
    auto const itr = controller.ForcesState().Parties.find(run.Group);
    if (itr == controller.ForcesState().Parties.end())
        return;
    Party& party = itr->second;
    Group* const group = tank->GetGroup();
    std::vector<uint64> dropped;
    for (Fetch& fetch : party.Fetches)
    {
        if (!fetch.OfWay || fetch.Packs.size() != fetch.Spawns.size())
            continue;
        std::vector<BotForcesRules::WayCreature> creatures;
        for (std::size_t i = 0; i < fetch.Spawns.size(); ++i)
        {
            Creature const* const creature = LivingOf(tank->GetMap(), fetch.Spawns[i]);
            creatures.push_back({ fetch.Packs[i], !creature || creature->IsInCombat() || BotWakeGate::FightsParty(creature, group) });
        }
        std::vector<std::size_t> const rest = BotForcesRules::WayRest(creatures);
        // The one the puller walks to now is drawn.
        if (run.Pull.WalkLegIdx < run.Pull.WalkLegs.size() && std::any_of(rest.begin(), rest.end(), [&](std::size_t i)
            { return run.Pull.WalkLegs[run.Pull.WalkLegIdx].Spawn == fetch.Spawns[i]; }))
            continue;
        for (auto i = rest.rbegin(); i != rest.rend(); ++i)
        {
            dropped.push_back(fetch.Spawns[*i]);
            fetch.Spawns.erase(fetch.Spawns.begin() + *i);
            fetch.Packs.erase(fetch.Packs.begin() + *i);
        }
    }
    if (dropped.empty())
        return;
    Apply(party, run);
    auto const isDropped = [&](ObjectGuid const& guid)
    {
        Creature const* const creature = ObjectAccessor::GetCreature(*tank, guid);
        return creature && std::find(dropped.begin(), dropped.end(), creature->GetSpawnId()) != dropped.end();
    };
    for (ObjectGuid const& guid : std::vector<ObjectGuid>(run.Pack))
        if (isDropped(guid))
        {
            run.PackAlive.erase(guid);
            run.Pull.PackHealth.erase(guid);
        }
    std::erase_if(run.Pack, isDropped);
    std::erase_if(run.Chain.ChainOrder, isDropped);
    for (std::size_t i = run.Pull.WalkLegs.size(); i-- > run.Pull.WalkLegIdx + 1;)
        if (isDropped(run.Pull.WalkLegs[i].Target))
            run.Pull.WalkLegs.erase(run.Pull.WalkLegs.begin() + i);
    std::string spawns;
    for (uint64 const spawn : dropped)
        spawns += Trinity::StringFormat("{}{}", spawns.empty() ? "" : ",", spawn);
    RunRow("forces", "plan", tank, run.Group, run.InstanceId).Str("result", "way_rest_left").Str("chosen", spawns).Emit();
}

bool BotForcesOrders::PackOfWay(BotInstanceController& controller, Run& run, Player* tank, std::vector<Creature*> const& blockers,
    Creature const* target, std::vector<Creature*>& pack, char const*& why)
{
    why = "";
    auto const& skip = controller.PullerState().Parties[run.Group].PullSkip;
    float const linkYd = LinkYards();
    pack = blockers;
    for (std::size_t i = 0; i < pack.size(); ++i)
    {
        Creature* const from = pack[i];
        if (!from->GetSpawnId() || IsEncounterBoss(from) || BotCarryOrders::Waits(run, from))
            why = IsEncounterBoss(from) ? "boss" : from->GetSpawnId() ? "carry_waits" : "no_spawn";
        else if (skip.count(from->GetGUID()) || BotAI::HoldsUnreachable(tank, from->GetGUID()))
            why = "given_up";
        if (*why)
            return false;
        uint64 const leader = AssistLeaderOf(from);
        for (auto const& [spawn, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
            if (creature && creature != target && creature->IsInWorld() && creature->IsAlive() && !creature->IsInCombat()
                && creature->HasReactState(REACT_AGGRESSIVE) && std::find(pack.begin(), pack.end(), creature) == pack.end()
                && (creature->GetExactDist(from) <= linkYd || (leader && AssistLeaderOf(creature) == leader)) && IsFightableHostile(tank, creature))
                pack.push_back(creature);
    }
    return true;
}

BotForcesOrders::WayTake BotForcesOrders::TakeWay(BotInstanceController& controller, Run& run, Player* tank, std::vector<Creature*> const& blockers,
    Creature* target, bool judge, uint32& taken, bool& fits, char const*& why)
{
    taken = 0;
    fits = false;
    why = "";
    if (!run.PullRoute.Guide || !run.PullRoute.Route || blockers.empty() || !target)
    {
        why = "no_route";
        return WayTake::Refused;
    }
    Party& party = PartyFor(controller, run);
    for (Fetch const& fetch : party.Fetches)
        for (Creature const* const blocker : blockers)
            if (fetch.OfWay && std::find(fetch.Spawns.begin(), fetch.Spawns.end(), blocker->GetSpawnId()) != fetch.Spawns.end())
                return WayTake::Planned;

    std::vector<Creature*> pack;
    if (!PackOfWay(controller, run, tank, blockers, target, pack, why))
        return WayTake::Refused;
    taken = uint32(pack.size());
    double killSec = 0.0;
    fits = BotGatherCapacity::FitsBeside(controller, tank, run, {}, pack, killSec);
    if (judge)
        return WayTake::Taken;

    Fetch fetch;
    fetch.Number = ++party.NextNumber;
    fetch.OfWay = true;
    fetch.Packs = PacksOf(pack);
    for (Creature const* const creature : pack)
    {
        fetch.Spawns.push_back(creature->GetSpawnId());
        party.LeftOut.erase(creature->GetSpawnId());
        run.PullRoute.WalkedPast.erase(creature->GetGUID());
    }
    // It comes right before the target's pull; a target that is itself such a pull, or one of the forces lane's, is found among
    // the lane's own, and the new one goes before it.
    auto at = party.Fetches.end();
    if (BotDungeonRoute::Pull const* const pull = run.PullRoute.Route->PullOfSpawn(target->GetSpawnId()))
    {
        fetch.Boss = pull->BossEntry;
        fetch.Before = pull->Number;
        if (pull->Added)
        {
            at = std::find_if(party.Fetches.begin(), party.Fetches.end(), [&](Fetch const& other) { return other.Number == pull->Number; });
            fetch.Before = at == party.Fetches.end() ? 0 : at->Before;
        }
    }
    else
        fetch.Boss = target->GetEntry();
    party.Fetches.insert(at, std::move(fetch));
    Apply(party, run);
    return WayTake::Taken;
}

void BotForcesOrders::PlanRun(BotInstanceController& controller, InstanceMap* map, Run& run, Player* tank, uint32 now)
{
    BotPullerOrders::RunRoute(tank, run);
    DropWayRest(controller, run, tank);
    InstanceScenario* const scenario = map->GetInstanceScenario();
    uint64 have = 0, need = 0;
    if (!sBotConfig->Dungeon.KeystoneForces || !run.PullRoute.KeyLevel || !run.PullRoute.Guide || !scenario)
        return;
    Party& party = PartyFor(controller, run);
    // The whole route is loaded from the start, a grid a tick: a creature that is not there is missed while packs are still ahead.
    for (uint64 const spawn : run.PullRoute.Guide->Spawns)
        if (CreatureData const* const data = sObjectMgr->GetCreatureData(spawn); data && !map->IsGridLoaded(data->spawnPoint))
        {
            map->LoadGrid(data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY());
            break;
        }
    party.Values.clear();
    if (!scenario->GetProgressBar(have, need, &party.Values) || !need)
        return;

    Survey survey = Look(controller, party, run, tank, map);
    survey.Now.Have = uint32(have);
    survey.Now.Need = uint32(need);
    BotForcesRules::Reading const& reading = survey.Now;
    if (!party.Read || party.Last.Planned() != reading.Planned() || party.Last.Need != reading.Need)
        RunRow("forces", "reading", tank, run.Group, run.InstanceId).UInt("have", reading.Have).UInt("need", reading.Need).UInt("pulls", reading.Pulls)
            .UInt("bosses", reading.Bosses).UInt("planned", reading.Planned()).UInt("short", reading.Short()).UInt("surplus", reading.Surplus())
            .UInt("route_pull", run.PullRoute.LastPull).UInt("added", party.Fetches.size()).UInt("left_out", party.LeftOut.size())
            .Str("given_up", survey.GivenUp).Emit();
    party.Last = reading;
    party.Read = true;
    CloseOrders(controller, party, run, map, survey, now);

    bool const over = sBotConfig->Dungeon.ForcesLeaveOut && reading.Spare();
    if ((!reading.Short() && !over) || run.Wipe || run.Ending || run.Recovery.Active || !tank->IsAlive())
    {
        party.OffMs = 0;
        return;
    }
    if (!party.OffMs)
        party.OffMs = now ? now : 1;
    // A boss's death changes what the party can walk to: the shortage is looked at again at once.
    if (getMSTimeDiff(party.OffMs, now) < STANDS_MS
        || (party.PlannedMs && party.WalksKilled == survey.Killed && party.ToMeasure.empty() && getMSTimeDiff(party.PlannedMs, now) < PLAN_AGAIN_MS))
        return;
    if (!Measure(party, survey, run, tank))
        return;
    party.PlannedMs = now ? now : 1;
    if (reading.Short())
        Add(controller, party, survey, run, tank, now);
    else
        Leave(controller, party, survey, run, tank, now);
}

void BotForcesOrders::CloseOrders(BotInstanceController& controller, Party& party, Run& run, InstanceMap* map, Survey const& survey, uint32 now)
{
    BotOrder::Board& board = controller.OrderBoard();
    uint32 surplus = survey.Now.Have >= survey.Now.Need ? std::numeric_limits<uint32>::max() : survey.Now.Surplus();
    bool changed = false;
    for (auto it = party.Fetches.end(); it != party.Fetches.begin();)
    {
        --it;
        Survey::PullView const* view = nullptr;
        for (Survey::PullView const& pull : survey.Pulls)
            if (pull.Of->Number == (it->Into ? it->Into : it->Number))
                view = &pull;
        uint32 living = 0, given = 0;
        bool fights = false;
        for (uint64 const spawn : it->Spawns)
            if (Creature const* const creature = LivingOf(map, spawn))
            {
                ++living;
                fights = fights || (view && view->Started);
                if (survey.Planned.count(spawn))
                    if (auto const value = party.Values.find(creature->GetEntry()); value != party.Values.end())
                        given += value->second;
            }
        Order* const order = board.Find(it->OrderId);
        if (order && order->State == OrderState::Accepted && fights)
            board.SetState(*order, OrderState::Fired, Reason::None, now);
        bool const needless = !it->OfWay && living && !fights && given && surplus >= given;
        if (living && !needless)
            continue;
        if (needless && surplus != std::numeric_limits<uint32>::max())
            surplus -= given;
        if (order && BotOrder::IsOpen(order->State))
            board.SetState(*order, living ? OrderState::Cancelled : OrderState::Landed, living ? Reason::NeedGone : Reason::None, now);
        // A dead pack keeps its place in the route: the pull's number stays known. One no longer needed is walked past again.
        if (needless)
        {
            it = party.Fetches.erase(it);
            changed = true;
        }
    }
    if (changed)
        Apply(party, run);
}

void BotForcesOrders::Apply(Party const& party, Run& run)
{
    std::vector<BotDungeonRoute::Addition> additions;
    for (Fetch const& fetch : party.Fetches)
        additions.push_back({ fetch.Number, fetch.Into, fetch.Before, fetch.Boss, fetch.Spawns });
    run.PullRoute.Route = additions.empty() && party.LeftOut.empty() ? run.PullRoute.Guide
        : std::make_shared<BotDungeonRoute::Route const>(BotDungeonRoute::Compose(*run.PullRoute.Guide, additions, party.LeftOut, run.PullRoute.KeyLevel));
}

/// Measures the walks between the places, a few a tick; true once all are known.
bool BotForcesOrders::Measure(Party& party, Survey const& survey, Run& run, Player* tank)
{
    Map* const map = tank->GetMap();
    std::vector<Spot> spots;
    auto const add = [&spots](uint64 key, float x, float y, float z, bool always)
    {
        if (always || std::none_of(spots.begin(), spots.end(), [&](Spot const& spot)
            { return std::hypot(spot.X - x, spot.Y - y) <= SPOT_YD && std::fabs(spot.Z - z) <= SPOT_YD; }))
            spots.push_back({ key, x, y, z });
    };
    for (BotGuideStep const& step : run.Guide->Steps)
        if (float z = 0.0f; step.HasCoordinate() && step.MapId == run.MapId && BotGuideWalkOrders::GuideStepZ(tank, run, step, z))
            add(GUIDE_KEY + step.Order, step.X, step.Y, z, step.Action == BotGuideAction::Kill);
    for (BotDungeonRoute::Pull const& pull : run.PullRoute.Guide->Pulls)
        for (uint64 const spawn : pull.Spawns)
            if (CreatureData const* const data = sObjectMgr->GetCreatureData(spawn))
                add(spawn, data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY(), data->spawnPoint.GetPositionZ(), false);
    std::set<uint64> const onRoute(run.PullRoute.Guide->Spawns.begin(), run.PullRoute.Guide->Spawns.end());
    for (auto const& [spawn, creature] : map->GetCreatureBySpawnIdStore())
        if (!onRoute.count(spawn) && Eligible(tank, creature) && party.Values.count(creature->GetEntry()))
        {
            Position const& home = creature->GetHomePosition();
            add(spawn, home.GetPositionX(), home.GetPositionY(), home.GetPositionZ(), false);
        }

    if (party.WalksKilled != survey.Killed || party.WalksSpots != spots.size() || party.Spots.empty())
    {
        party.WalksKilled = survey.Killed;
        party.WalksSpots = spots.size();
        party.Spots = std::move(spots);
        party.Walks.clear();
        party.ToMeasure.clear();
        std::set<std::pair<std::size_t, std::size_t>> pairs;
        for (std::size_t i = 0; i < party.Spots.size(); ++i)
        {
            std::vector<std::pair<float, std::size_t>> near;
            for (std::size_t k = 0; k < party.Spots.size(); ++k)
                if (float const yd = std::hypot(party.Spots[k].X - party.Spots[i].X, party.Spots[k].Y - party.Spots[i].Y, party.Spots[k].Z - party.Spots[i].Z);
                    k != i && yd <= WALK_MAX_YD)
                    near.emplace_back(yd, k);
            std::sort(near.begin(), near.end());
            near.resize(std::min(near.size(), WALK_NEIGHBOURS));
            for (auto const& [yd, k] : near)
                pairs.insert(std::minmax(i, k));
        }
        // Places that stand close together are each other's nearest: every such cluster is joined to the others by its shortest gap.
        std::vector<std::size_t> cluster(party.Spots.size());
        for (std::size_t i = 0; i < cluster.size(); ++i)
            cluster[i] = i;
        auto const join = [&cluster](std::size_t a, std::size_t b)
        {
            std::replace(cluster.begin(), cluster.end(), std::size_t(cluster[b]), std::size_t(cluster[a]));
        };
        for (auto const& [a, b] : pairs)
            join(a, b);
        std::map<std::pair<std::size_t, std::size_t>, std::pair<float, std::pair<std::size_t, std::size_t>>> gaps;
        for (std::size_t i = 0; i < party.Spots.size(); ++i)
            for (std::size_t k = i + 1; k < party.Spots.size(); ++k)
                if (float const yd = std::hypot(party.Spots[k].X - party.Spots[i].X, party.Spots[k].Y - party.Spots[i].Y, party.Spots[k].Z - party.Spots[i].Z);
                    cluster[i] != cluster[k] && yd <= WALK_MAX_YD)
                {
                    auto const [at, fresh] = gaps.try_emplace(std::minmax(cluster[i], cluster[k]), yd, std::pair(i, k));
                    if (!fresh && yd < at->second.first)
                        at->second = { yd, { i, k } };
                }
        for (auto const& [clusters, gap] : gaps)
            pairs.insert(gap.second);
        party.ToMeasure.assign(pairs.begin(), pairs.end());
    }
    for (uint32 n = 0; n < WALKS_A_TICK && !party.ToMeasure.empty(); ++n)
    {
        auto const pair = party.ToMeasure.back();
        party.ToMeasure.pop_back();
        party.Walks[pair] = MeasureWalk(tank, party.Spots[pair.first], party.Spots[pair.second]);
    }
    return party.ToMeasure.empty();
}

namespace
{
    using Party = BotForcesOrders::Party;

    std::size_t SpotNear(Party const& party, float x, float y, float z)
    {
        std::size_t best = 0;
        float bestYd = std::numeric_limits<float>::max();
        for (std::size_t i = 0; i < party.Spots.size(); ++i)
            if (float const yd = std::hypot(party.Spots[i].X - x, party.Spots[i].Y - y, party.Spots[i].Z - z); yd < bestYd)
            {
                best = i;
                bestYd = yd;
            }
        return best;
    }
    std::size_t SpotOf(Party const& party, Creature const* creature)
    {
        Position const& home = creature->GetHomePosition();
        return SpotNear(party, home.GetPositionX(), home.GetPositionY(), home.GetPositionZ());
    }
    std::size_t SpotOfBoss(Party const& party, BotForcesOrders::Run const& run, uint32 boss)
    {
        for (BotGuideStep const& step : run.Guide->Steps)
            if (step.Action == BotGuideAction::Kill && step.NpcId == boss)
                for (std::size_t i = 0; i < party.Spots.size(); ++i)
                    if (party.Spots[i].Key == GUIDE_KEY + step.Order)
                        return i;
        return party.Spots.size();
    }

    /// The walks as edges, with the \a tank's place as the last node.
    BotForcesRules::Edges EdgesFrom(Party const& party, Player* tank)
    {
        BotForcesRules::Edges edges;
        for (auto const& [pair, walk] : party.Walks)
            edges[pair] = walk.Yd;
        std::vector<std::pair<float, std::size_t>> near;
        for (std::size_t i = 0; i < party.Spots.size(); ++i)
            near.emplace_back(std::hypot(party.Spots[i].X - tank->GetPositionX(), party.Spots[i].Y - tank->GetPositionY(), party.Spots[i].Z - tank->GetPositionZ()), i);
        std::sort(near.begin(), near.end());
        near.resize(std::min(near.size(), WALK_NEIGHBOURS));
        BotForcesOrders::Spot const here{ 0, tank->GetPositionX(), tank->GetPositionY(), tank->GetPositionZ() };
        for (auto const& [yd, i] : near)
            if (yd <= WALK_MAX_YD)
                edges[{ i, party.Spots.size() }] = MeasureWalk(tank, here, party.Spots[i]).Yd;
        return edges;
    }

    /// The living hostile creatures out of combat, and the packs a pull splits them into (`BotDungeonPrepRules::ComesWith`).
    std::vector<std::vector<Creature*>> PacksOf(Player* tank)
    {
        std::vector<Creature*> waiting;
        std::vector<BotDungeonPrepRules::Waiting> spots;
        for (auto const& [spawn, creature] : tank->GetMap()->GetCreatureBySpawnIdStore())
            if (Eligible(tank, creature) && !creature->IsInCombat())
            {
                waiting.push_back(creature);
                spots.push_back({ creature->GetPositionX(), creature->GetPositionY(), reinterpret_cast<std::uintptr_t>(creature->GetFormation()) });
            }
        float const linkYd = std::max(10.0f, sWorld->getFloatConfig(CONFIG_CREATURE_FAMILY_ASSISTANCE_RADIUS));
        std::vector<std::vector<Creature*>> packs;
        std::vector<bool> taken(waiting.size());
        for (std::size_t i = 0; i < waiting.size(); ++i)
        {
            if (taken[i])
                continue;
            std::vector<Creature*>& pack = packs.emplace_back();
            for (std::size_t const k : BotDungeonPrepRules::ComesWith(spots, i, linkYd))
            {
                taken[k] = true;
                pack.push_back(waiting[k]);
            }
        }
        return packs;
    }

    uint32 ForcesOf(Party const& party, std::vector<Creature*> const& pack)
    {
        uint32 sum = 0;
        for (Creature const* const creature : pack)
            if (auto const it = party.Values.find(creature->GetEntry()); it != party.Values.end())
                sum += it->second;
        return sum;
    }
}

void BotForcesOrders::Add(BotInstanceController& controller, Party& party, Survey const& survey, Run& run, Player* tank, uint32 now)
{
    uint32 const missing = survey.Now.Short();
    std::vector<Survey::PullView const*> of;
    std::vector<Stop> const stops = survey.Stops(run, of);

    // The nodes of the rules' way: the party, the stops, the pack.
    BotForcesRules::Edges const edges = EdgesFrom(party, tank);
    std::size_t const nodes = party.Spots.size() + 1;
    std::vector<std::size_t> spotOf{ party.Spots.size() };
    for (std::size_t k = 0; k < stops.size(); ++k)
        spotOf.push_back(of[k] ? SpotOf(party, of[k]->Living.front()) : SpotOfBoss(party, run, survey.Sections[stops[k].Section]));
    std::vector<std::vector<double>> ways;
    for (std::size_t const spot : spotOf)
        ways.push_back(BotForcesRules::Ways(nodes, edges, spot));

    // The part of the route a pack is on: its nearest guide pull's.
    auto const sectionOf = [&](std::vector<double> const& from) -> std::optional<uint32>
    {
        std::optional<uint32> section;
        double best = std::numeric_limits<double>::infinity();
        for (BotDungeonRoute::Pull const& pull : run.PullRoute.Guide->Pulls)
            for (uint64 const spawn : pull.Spawns)
                if (CreatureData const* const data = sObjectMgr->GetCreatureData(spawn))
                    if (double const yd = from[SpotNear(party, data->spawnPoint.GetPositionX(), data->spawnPoint.GetPositionY(), data->spawnPoint.GetPositionZ())];
                        yd >= 0.0 && yd < best)
                    {
                        best = yd;
                        section = survey.SectionOf(pull.BossEntry);
                    }
        return section;
    };

    struct Choice { std::vector<Creature*> Creatures; uint32 Forces = 0; Place At; };
    std::vector<Choice> choices;
    std::string refused;
    auto const refuse = [&refused](std::vector<Creature*> const& pack, uint32 forces, std::string const& why)
    {
        refused += Trinity::StringFormat("{}{}x{}:{}:{}", refused.empty() ? "" : " ", pack.front()->GetSpawnId(), pack.size(), forces, why);
    };
    double partyHealth = 0.0;
    for (GroupReference const& reference : tank->GetGroup()->GetMembers())
        if (Player const* const member = reference.GetSource(); member && member->GetMap() == tank->GetMap())
            partyHealth += double(member->GetMaxHealth());
    double const speed = std::max(1.0f, tank->GetSpeed(MOVE_RUN));
    auto const& standing = tank->GetMap()->GetCreatureBySpawnIdStore();
    bool const carryWaits = std::any_of(standing.begin(), standing.end(), [&](auto const& of)
        { return of.second && of.second->IsInWorld() && of.second->IsAlive() && BotCarryOrders::Waits(run, of.second); });

    for (std::vector<Creature*> const& pack : PacksOf(tank))
    {
        std::vector<Creature*> own;
        std::optional<std::size_t> linked;
        bool planned = false;
        for (Creature* const creature : pack)
        {
            if (!survey.Planned.count(creature->GetSpawnId()))
            {
                own.push_back(creature);
                continue;
            }
            planned = true;
            for (std::size_t k = 0; k < stops.size(); ++k)
                if (of[k] && std::find(of[k]->Living.begin(), of[k]->Living.end(), creature) != of[k]->Living.end())
                    linked = k;
        }
        uint32 const forces = ForcesOf(party, own);
        if (!forces)
            continue;
        if (std::any_of(pack.begin(), pack.end(), [](Creature* creature) { return IsEncounterBoss(creature); }))
        {
            refuse(own, forces, "boss");
            continue;
        }
        if (std::any_of(own.begin(), own.end(), [&](Creature const* creature) { return BotAI::HoldsUnreachable(tank, creature->GetGUID()); }))
        {
            refuse(own, forces, "unreachable");
            continue;
        }
        // The route's passage goes past them. One still ahead is given up for them, and they are fought before the pull it leads to.
        // Behind the party they are gone back for once no creature waits on the way to be carried into a boss.
        std::optional<std::size_t> beforeStop;
        if (std::any_of(own.begin(), own.end(), [&](Creature const* creature) { return BotPassageOrders::LeadsPast(run, creature); }))
        {
            uint32 beforePull = 0;
            if (!BotPassageOrders::GiveUp(controller, tank, run, own, true, beforePull))
            {
                refuse(own, forces, "passage");
                continue;
            }
            if (beforePull)
            {
                for (std::size_t k = 0; k < stops.size() && !beforeStop; ++k)
                    if (of[k] && !of[k]->Of->Added && of[k]->Of->Number == beforePull)
                        beforeStop = k;
                if (!beforeStop)
                {
                    refuse(own, forces, "passage");
                    continue;
                }
            }
            else if (carryWaits)
            {
                refuse(own, forces, "behind_carry");
                continue;
            }
        }
        if ((planned && !linked) || std::any_of(own.begin(), own.end(), [&](Creature const* creature) { return BotCarryOrders::Waits(run, creature); }))
        {
            refuse(own, forces, "beside_carried");
            continue;
        }
        std::vector<double> const from = BotForcesRules::Ways(nodes, edges, SpotOf(party, own.front()));
        std::optional<uint32> const section = sectionOf(from);
        BotForcesRules::Way const way = [&](std::size_t a, std::size_t b) -> double
        {
            if (b == stops.size() + 1)
                return from[spotOf[a]];
            if (a == stops.size() + 1)
                return from[spotOf[b]];
            return spotOf[b] < nodes ? ways[a][spotOf[b]] : BotForcesRules::NO_WAY;
        };
        Pack rule;
        rule.Forces = forces;
        rule.Section = section.value_or(0);
        rule.Linked = linked.has_value();
        if (!section || !BotForcesRules::PlaceOf(rule, stops, way, speed, ADDED_RANGE_YD).Possible)
            if (!linked)
            {
                refuse(own, forces, section && BotForcesRules::PlaceOf(rule, stops, way, speed, ADDED_RANGE_YD).Far ? "far" : "no_way");
                continue;
            }

        double killSec = 0.0, lost = 0.0;
        rule.Fits = BotGatherCapacity::FitsBeside(controller, tank, run, {}, own, killSec);
        rule.FightSec = std::max(0.0, killSec);
        for (Creature const* const creature : own)
            lost += BotGatherCapacity::PullCost(controller, tank, run, creature);
        double const heal = controller.GatherCapacity().Parties[run.Group].Fit.PartyHeal;
        rule.LostSec = heal > 0.0 ? lost * partyHealth / heal : 0.0;
        for (std::size_t k = 0; k < stops.size(); ++k)
        {
            if (!of[k] || beforeStop || (linked ? *linked != k : way(k + 1, stops.size() + 1) < 0.0 || way(k + 1, stops.size() + 1) > JOIN_YD))
                continue;
            double hostSec = 0.0, bothSec = 0.0;
            std::vector<Creature*> both(of[k]->Living);
            both.insert(both.end(), own.begin(), own.end());
            BotGatherCapacity::FitsBeside(controller, tank, run, {}, of[k]->Living, hostSec);
            bool const fits = BotGatherCapacity::FitsBeside(controller, tank, run, {}, both, bothSec);
            rule.Joins.push_back({ k, std::max(0.0, bothSec - hostSec), fits });
        }
        Place place = BotForcesRules::PlaceOf(rule, stops, way, speed, ADDED_RANGE_YD);
        if (place.Possible && beforeStop)
            place.Before = *beforeStop;
        if (!place.Possible)
            refuse(own, forces, "no_way");
        else
            choices.push_back({ std::move(own), forces, place });
    }

    std::vector<ForcesItem> items;
    for (Choice const& choice : choices)
        items.push_back({ choice.Forces, choice.At.CostSec });
    std::vector<std::size_t> const picks = BotForcesRules::Cover(items, missing);
    BotOrder::Board& board = controller.OrderBoard();
    std::string chosen;
    for (std::size_t i = 0; i < choices.size(); ++i)
    {
        Choice const& choice = choices[i];
        if (std::find(picks.begin(), picks.end(), i) == picks.end())
        {
            refuse(choice.Creatures, choice.Forces, Trinity::StringFormat("{:.0f}s", choice.At.CostSec));
            continue;
        }
        if (uint32 beforePull = 0; std::any_of(choice.Creatures.begin(), choice.Creatures.end(), [&](Creature const* creature) { return BotPassageOrders::LeadsPast(run, creature); }))
            BotPassageOrders::GiveUp(controller, tank, run, choice.Creatures, false, beforePull);
        Survey::PullView const* const stop = choice.At.Before < stops.size() ? of[choice.At.Before] : nullptr;
        Fetch fetch;
        fetch.Number = ++party.NextNumber;
        fetch.Boss = stop ? stop->Of->BossEntry : choice.At.Before < stops.size() ? survey.Sections[stops[choice.At.Before].Section] : survey.Sections.back();
        fetch.Forces = choice.Forces;
        for (Creature const* const creature : choice.Creatures)
        {
            fetch.Spawns.push_back(creature->GetSpawnId());
            party.LeftOut.erase(creature->GetSpawnId());
            run.PullRoute.WalkedPast.erase(creature->GetGUID());
        }
        // The pull it is brought to or comes before may itself be one the lane added: it takes that one's place.
        uint32 const number = stop ? stop->Of->Number : 0;
        if (stop && choice.At.Joins && !stop->Of->Added)
            fetch.Into = number;
        else if (stop && !stop->Of->Added)
            fetch.Before = number;
        else if (stop)
            for (Fetch const& other : party.Fetches)
                if (other.Number == number)
                    fetch.Before = other.Before;

        Order order;
        order.Kind = OrderKind::Forces;
        order.Bot = tank->GetGUID();
        order.BotName = tank->GetName();
        order.Party = run.Group;
        order.Target = choice.Creatures.front()->GetGUID();
        order.TargetEntry = choice.Creatures.front()->GetEntry();
        order.Forces = { fetch.Number, fetch.Into, fetch.Before, fetch.Boss, choice.Forces, uint32(choice.Creatures.size()), missing,
            float(choice.At.WaySec), float(choice.At.FightSec) };
        Order& issued = board.Issue(std::move(order), now);
        fetch.OrderId = issued.Id;
        board.SetState(issued, OrderState::Accepted, Reason::None, now);
        chosen += Trinity::StringFormat("{}{}x{}:{}:{}{}:way{:.0f}s:fight{:.0f}s:cost{:.0f}s", chosen.empty() ? "" : " ", fetch.Spawns.front(), fetch.Spawns.size(),
            fetch.Forces, fetch.Into ? "into" : fetch.Before ? "before" : "last", fetch.Into ? fetch.Into : fetch.Before ? fetch.Before : fetch.Boss,
            choice.At.WaySec, choice.At.FightSec, choice.At.CostSec);
        party.Fetches.push_back(std::move(fetch));
    }
    if (!picks.empty())
        Apply(party, run);
    if (!picks.empty() || party.Refused != refused)
        RunRow("forces", "plan", tank, run.Group, run.InstanceId).Str("result", picks.empty() ? "not_covered" : "added").UInt("missing", missing)
            .UInt("have", survey.Now.Have).UInt("need", survey.Now.Need).UInt("planned", survey.Now.Planned()).UInt("route_pull", run.PullRoute.LastPull)
            .UInt("stops", stops.size()).UInt("walks", party.Walks.size()).Str("chosen", chosen).Str("refused", refused)
            .Str("given_up", survey.GivenUp).Real("x", tank->GetPositionX()).Real("y", tank->GetPositionY()).Emit();
    party.Refused = std::move(refused);
    party.NothingLeft = picks.empty() && stops.empty();
}

bool BotForcesOrders::GoesOn(BotInstanceController& controller, Run const& run, Player* bot)
{
    auto const itr = controller.ForcesState().Parties.find(run.Group);
    InstanceMap* const map = bot->GetMap()->ToInstanceMap();
    ChallengeModeRun const* const challenge = map ? map->GetChallengeModeRun() : nullptr;
    if (!challenge || itr == controller.ForcesState().Parties.end() || !itr->second.Read)
        return false;
    Party& party = itr->second;
    if (party.Last.Have >= party.Last.Need || challenge->GetElapsedMs() >= challenge->GetTimeLimitMs() || (party.Last.Short() && party.NothingLeft))
        return false;
    if (!party.WentOn)
    {
        party.WentOn = true;
        RunRow("forces", "plan", bot, run.Group, run.InstanceId).Str("result", "goes_on").UInt("have", party.Last.Have).UInt("need", party.Last.Need)
            .UInt("planned", party.Last.Planned()).UInt("missing", party.Last.Short()).UInt("elapsed_ms", challenge->GetElapsedMs())
            .UInt("limit_ms", challenge->GetTimeLimitMs()).Emit();
    }
    return true;
}

void BotForcesOrders::Leave(BotInstanceController& controller, Party& party, Survey const& survey, Run& run, Player* tank, uint32 /*now*/)
{
    // An added pack that is no longer needed goes first (`CloseOrders`).
    if (std::any_of(party.Fetches.begin(), party.Fetches.end(), [&](Fetch const& fetch) { return std::any_of(fetch.Spawns.begin(), fetch.Spawns.end(),
        [&](uint64 spawn) { return survey.Planned.count(spawn) != 0; }); }))
        return;
    uint32 const surplus = survey.Now.Spare();
    Map* const map = tank->GetMap();
    std::vector<Survey::PullView const*> of;
    std::vector<Stop> const stops = survey.Stops(run, of);
    BotForcesRules::Edges const edges = EdgesFrom(party, tank);
    std::size_t const nodes = party.Spots.size() + 1;

    // What a pack left standing keeps clear of: the spots of the gates and boons and of the gathers' stands.
    std::vector<std::pair<float, float>> clear;
    std::set<std::pair<uint8, uint32>> uses;
    for (BotGateOrders::Gate const& gate : BotGateOrders::GatesOf(run.MapId))
        for (BotGateOrders::GateUse const& use : gate.Uses)
            uses.emplace(use.UseType, use.Entry);
    for (BotDungeonBoon const& boon : BotBoonOrders::CopyDungeonBoons(run.MapId))
        uses.emplace(boon.UseType, boon.Entry);
    for (auto const& [spawn, creature] : map->GetCreatureBySpawnIdStore())
        if (creature && uses.count({ uint8(2), creature->GetEntry() }))
            clear.emplace_back(creature->GetPositionX(), creature->GetPositionY());
    for (auto const& [spawn, object] : map->GetGameObjectBySpawnIdStore())
        if (object && uses.count({ uint8(1), object->GetEntry() }))
            clear.emplace_back(object->GetPositionX(), object->GetPositionY());
    std::set<uint32> chains;
    for (uint64 const spawn : survey.Planned)
        if (uint32 const chain = BotPullChainOrders::PullChainOf(run.MapId, run.PullRoute.RouteId, spawn); chain && chains.insert(chain).second)
            if (BotPullChainOrders::ChainStand const stand = BotPullChainOrders::ChainStandOf(run.MapId, chain); stand.Place())
                clear.emplace_back(stand.Pos.GetPositionX(), stand.Pos.GetPositionY());

    struct Choice { std::vector<Creature*> Creatures; double Sec = 0.0; };
    std::vector<Choice> choices;
    std::string refused;
    for (std::vector<Creature*> const& pack : PacksOf(tank))
    {
        uint32 const forces = ForcesOf(party, pack);
        if (!forces || forces > surplus || std::none_of(pack.begin(), pack.end(), [&](Creature const* creature) { return survey.Planned.count(creature->GetSpawnId()) != 0; }))
            continue;
        auto const why = [&]() -> char const*
        {
            std::optional<uint32> section;
            for (Creature* const creature : pack)
            {
                std::size_t k = 0;
                while (k < stops.size() && (!of[k] || std::find(of[k]->Living.begin(), of[k]->Living.end(), creature) == of[k]->Living.end()))
                    ++k;
                // Linked to a creature off the plan, of a pull under way or carried.
                if (k == stops.size())
                    return "linked";
                section = stops[k].Section;
                // The passage lane walks the party past creatures before this pull: without the pull it would walk there unconcealed.
                if (BotPassageOrders::OpenBefore(controller, tank, run, of[k]->Of->Number))
                    return "passage";
                if (IsEncounterBoss(creature))
                    return "boss";
                if (PatrolPathOf(creature))
                    return "patrol";
                if (BotInstanceController::KeystoneLustPull(run.MapId, run.PullRoute.RouteId, creature->GetSpawnId()))
                    return "lust";
                for (auto const& [x, y] : clear)
                    if (creature->GetExactDist2d(x, y) < STAND_YD)
                        return "spot";
                if (tank->GetExactDist2d(creature) < STAND_YD)
                    return "party";
            }
            auto const reaches = [&](std::vector<std::pair<float, float>> const& points)
            {
                return std::any_of(pack.begin(), pack.end(), [&](Creature const* creature)
                    { return YardsTo(points, creature->GetPositionX(), creature->GetPositionY()) < KEEP_YD; });
            };
            // The walks between the other places of its part of the route, from where the party stands or the part before ends.
            std::vector<std::size_t> places{ party.Spots.size() };
            for (std::size_t k = 0; k < stops.size() && stops[k].Section <= *section; ++k)
            {
                if (stops[k].Section < *section)
                {
                    places.back() = of[k] ? SpotOf(party, of[k]->Living.back()) : SpotOfBoss(party, run, survey.Sections[stops[k].Section]);
                    continue;
                }
                if (!of[k])
                {
                    places.push_back(SpotOfBoss(party, run, survey.Sections[stops[k].Section]));
                    continue;
                }
                for (Creature const* const creature : of[k]->Living)
                    if (std::find(pack.begin(), pack.end(), creature) == pack.end())
                    {
                        if (std::any_of(pack.begin(), pack.end(), [&](Creature const* other) { return other->GetExactDist2d(creature) < KEEP_YD; }))
                            return "beside";
                        if (std::size_t const spot = SpotOf(party, creature); spot != places.back())
                            places.push_back(spot);
                    }
            }
            std::set<std::pair<std::size_t, std::size_t>> blocked;
            for (auto const& [pair, walk] : party.Walks)
                if (reaches(walk.Points))
                    blocked.insert(pair);
            for (std::size_t i = 1; i < places.size(); ++i)
            {
                if (places[i] >= nodes || places[i - 1] >= nodes)
                    return "way";
                double const plain = BotForcesRules::Ways(nodes, edges, places[i - 1])[places[i]];
                if (plain < 0.0)
                    continue;       // a portal, or a door that opens later
                double const round = BotForcesRules::Ways(nodes, edges, places[i - 1],
                    [&](std::size_t a, std::size_t b) { return blocked.count({ a, b }) != 0; })[places[i]];
                if (round < 0.0 || round > plain + LEAVE_DETOUR_YD)
                    return "way";
            }
            return nullptr;
        }();
        double killSec = 0.0;
        if (!why)
            BotGatherCapacity::FitsBeside(controller, tank, run, {}, pack, killSec);
        if (why)
            refused += Trinity::StringFormat("{}{}x{}:{}:{}", refused.empty() ? "" : " ", pack.front()->GetSpawnId(), pack.size(), forces, why);
        else
            choices.push_back({ pack, killSec });
    }
    std::vector<ForcesItem> items;
    for (Choice const& choice : choices)
        items.push_back({ ForcesOf(party, choice.Creatures), choice.Sec });
    std::string chosen;
    std::vector<std::size_t> const picks = BotForcesRules::LeaveOut(items, surplus);
    for (std::size_t i = 0; i < choices.size(); ++i)
    {
        std::string const text = Trinity::StringFormat("{}x{}:{}:{:.0f}s", choices[i].Creatures.front()->GetSpawnId(), choices[i].Creatures.size(), items[i].Forces, items[i].Sec);
        bool const picked = std::find(picks.begin(), picks.end(), i) != picks.end();
        std::string& list = picked ? chosen : refused;
        list += (list.empty() ? "" : " ") + text;
        if (picked)
            for (Creature const* const creature : choices[i].Creatures)
                party.LeftOut.insert(creature->GetSpawnId());
    }
    if (!picks.empty())
        Apply(party, run);
    if (!picks.empty() || party.Refused != refused)
        RunRow("forces", "plan", tank, run.Group, run.InstanceId).Str("result", picks.empty() ? "kept" : "left_out").UInt("surplus", surplus)
            .UInt("have", survey.Now.Have).UInt("need", survey.Now.Need).UInt("planned", survey.Now.Planned()).UInt("route_pull", run.PullRoute.LastPull)
            .UInt("stops", stops.size()).UInt("walks", party.Walks.size()).Str("chosen", chosen).Str("refused", refused)
            .Real("x", tank->GetPositionX()).Real("y", tank->GetPositionY()).Emit();
    party.Refused = std::move(refused);
}
