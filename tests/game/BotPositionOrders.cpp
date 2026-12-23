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

#include "tc_catch2.h"
#include "BotOrderBoard.h"
#include "BotPositionPlanner.h"
#include <cmath>

namespace
{
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::PositionRole;
    using BotOrder::Reason;

    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Raid = Guid(900);
    ObjectGuid const Nekzali = Guid(500);
    ObjectGuid const CastA = Guid(700);
    ObjectGuid const Tank = Guid(1);        // the barrage's target, the tank Nek'zali is on
    constexpr uint32 Now = 100000;
    constexpr uint32 PossessionBarrage = 1284103;
    constexpr float Pi = 3.14159265358979323846f;

    struct Fixture
    {
        BotOrder::Board Orders;
        BotPositionPlan::State State;
        BotPositionPlan::Lane Lane{ Orders, State };
        BotPositionPlan::Config Config;
        BotPositionPlan::UsableFn Usable = [](ObjectGuid, float, float) { return true; };
    };

    BotPositionPlan::Member MemberAt(uint64 low, float x, float y, PositionRole role)
    {
        BotPositionPlan::Member member;
        member.Guid = Guid(low);
        member.Name = "M" + std::to_string(low);
        member.Party = Raid;
        member.Role = role;
        member.X = x;
        member.Y = y;
        member.RunSpeed = 7.0f;
        member.MeleeReachYd = 5.0f;
        return member;
    }

    /// Nek'zali's floor: the arena (radius 50) and the no-go disk (radius 8) round her home at the centre, her stand on
    /// the west (bearing pi). The tank at her stand (-17, 0); the other tank, four melee, six ranged and two healers.
    BotPositionPlan::Snapshot Floor(uint32 now = Now)
    {
        BotPositionPlan::Snapshot snapshot;
        snapshot.NowMs = now;
        snapshot.Parties = { Raid };
        snapshot.Members.push_back(MemberAt(1, -17.0f, 0.0f, PositionRole::Tank));
        snapshot.Members.push_back(MemberAt(2, -16.0f, 3.0f, PositionRole::Tank));
        for (uint64 n = 0; n < 4; ++n)
            snapshot.Members.push_back(MemberAt(10 + n, -14.0f, -3.0f + 2.0f * float(n), PositionRole::Melee));
        for (uint64 n = 0; n < 6; ++n)
            snapshot.Members.push_back(MemberAt(20 + n, -26.0f, -12.0f + 4.0f * float(n), PositionRole::Ranged));
        for (uint64 n = 0; n < 2; ++n)
            snapshot.Members.push_back(MemberAt(30 + n, -24.0f, -4.0f + 8.0f * float(n), PositionRole::Healer));
        BotPositionPlan::StandNeed stand;
        stand.Party = Raid;
        stand.Boss = Nekzali;
        stand.BossEntry = 259927;
        stand.BossVictim = Tank;
        stand.BossX = -10.0f;
        stand.BossY = 0.0f;
        stand.BossOrientation = Pi;
        stand.NoGoRadius = 8.0f;
        stand.BossYd = 10.0f;
        stand.Bearing = Pi;
        stand.RangedYd = 26.0f;
        stand.HealerYd = 24.0f;
        stand.RangedArc = 1.22f;
        stand.HealerArc = 0.87f;
        snapshot.Stands.push_back(stand);
        return snapshot;
    }

    BotPositionPlan::WalkOutNeed Barrage(int32 remainingMs = 6000)
    {
        BotPositionPlan::WalkOutNeed need;
        need.Party = Raid;
        need.Caster = Nekzali;
        need.CasterEntry = 259927;
        need.CastId = CastA;
        need.Spell = PossessionBarrage;
        need.Target = Tank;
        need.RuleYd = 30.0f;
        need.RemainingMs = remainingMs;
        need.HasArena = true;
        need.ArenaRadius = 50.0f;
        need.HasNoGo = true;
        need.NoGoRadius = 8.0f;
        need.HasStand = true;
        need.StandBearing = Pi;
        return need;
    }

    void PlanWalkOut(Fixture& f, BotPositionPlan::Snapshot const& snapshot)
    {
        f.Lane.Sweep(snapshot, f.Config);
        f.Lane.Commit(snapshot, BotPositionPlan::PlanWalkOuts(snapshot, f.Lane, f.Config, f.Usable));
    }

    void PlanAll(Fixture& f, BotPositionPlan::Snapshot const& snapshot)
    {
        f.Lane.Sweep(snapshot, f.Config);
        std::vector<BotOrder::Order> orders = BotPositionPlan::PlanWalkOuts(snapshot, f.Lane, f.Config, f.Usable);
        std::vector<BotOrder::Order> stands = BotPositionPlan::PlanStands(snapshot, f.Lane, f.Config);
        std::erase_if(stands, [&orders](BotOrder::Order const& stand)
        {
            return std::any_of(orders.begin(), orders.end(), [&stand](BotOrder::Order const& walkOut) { return walkOut.Bot == stand.Bot; });
        });
        orders.insert(orders.end(), stands.begin(), stands.end());
        f.Lane.Commit(snapshot, std::move(orders));
    }

    std::vector<BotOrder::Order const*> WalkOuts(Fixture const& f)
    {
        std::vector<BotOrder::Order const*> out;
        for (BotOrder::Order const& order : f.Lane.WalkOuts())
            out.push_back(&order);
        return out;
    }

    float MinDistanceToOthers(BotPositionPlan::Snapshot const& snapshot, ObjectGuid self, float x, float y)
    {
        float nearest = 1e9f;
        for (BotPositionPlan::Member const& member : snapshot.Members)
            if (member.Guid != self)
                nearest = std::min(nearest, std::hypot(member.X - x, member.Y - y));
        return nearest;
    }
}

TEST_CASE("Walk-out planner: the choice", "[botposition]")
{
    Fixture f;
    BotPositionPlan::Snapshot snapshot = Floor();
    snapshot.WalkOuts.push_back(Barrage());

    SECTION("the barrage's target is ordered to the arena's edge on the stand's side, the edge spot farthest from the raid it reaches")
    {
        PlanWalkOut(f, snapshot);
        auto const orders = WalkOuts(f);
        REQUIRE(orders.size() == 1);
        BotOrder::Order const& order = *orders.front();
        REQUIRE(order.Bot == Tank);
        REQUIRE(order.Kind == OrderKind::WalkOut);
        REQUIRE(order.State == OrderState::Issued);
        REQUIRE(order.Position.Edge);
        REQUIRE(std::hypot(order.Position.X, order.Position.Y) == Catch::Approx(45.0f).margin(0.01f));
        // On the stand's side of the disk (west), and reachable: 6 s of cast and the grace second at 7 yd/s.
        REQUIRE(order.Position.X < -8.0f);
        REQUIRE(order.Position.TravelYd <= 7.0f * 7.0f);
        REQUIRE(order.Position.DeadlineMs == Now + 6000 + f.Config.WalkOutGraceMs);
        // No other edge spot in reach stands farther from every other member.
        float const chosenClear = MinDistanceToOthers(snapshot, Tank, order.Position.X, order.Position.Y);
        for (uint32 i = 0; i < f.Config.EdgeSpots; ++i)
        {
            float const angle = 2.0f * Pi * float(i) / float(f.Config.EdgeSpots);
            float const x = std::cos(angle) * 45.0f;
            float const y = std::sin(angle) * 45.0f;
            if (x > -8.0f || std::hypot(x + 17.0f, y) > 49.0f)
                continue;
            REQUIRE(MinDistanceToOthers(snapshot, Tank, x, y) <= chosenClear + 0.01f);
        }
    }

    SECTION("a spot the world calls unusable is passed over for the next best")
    {
        f.Usable = [](ObjectGuid, float, float y) { return y > 0.0f; };
        PlanWalkOut(f, snapshot);
        auto const orders = WalkOuts(f);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders.front()->Position.Y > 0.0f);
    }

    SECTION("a human target is not ordered, and an open order is not doubled")
    {
        BotPositionPlan::Snapshot human = snapshot;
        human.Members.front().Bot = false;
        PlanWalkOut(f, human);
        REQUIRE(WalkOuts(f).empty());
        PlanWalkOut(f, snapshot);
        PlanWalkOut(f, snapshot);
        REQUIRE(WalkOuts(f).size() == 1);
    }
}

TEST_CASE("Walk-out planner: refusal, reassignment and outcome", "[botposition]")
{
    Fixture f;
    BotPositionPlan::Snapshot snapshot = Floor();
    snapshot.WalkOuts.push_back(Barrage());
    PlanWalkOut(f, snapshot);
    uint64 const first = WalkOuts(f).front()->Id;
    float const firstX = WalkOuts(f).front()->Position.X;
    float const firstY = WalkOuts(f).front()->Position.Y;

    SECTION("refused for range: the target is ordered again to another spot, the replacement naming the order it replaces")
    {
        REQUIRE(f.Orders.Ack(first, Reason::Range, Now + 100));
        BotPositionPlan::Snapshot later = Floor(Now + 200);
        later.WalkOuts.push_back(Barrage(5800));
        PlanWalkOut(f, later);
        auto const orders = WalkOuts(f);
        REQUIRE(orders.size() == 2);
        BotOrder::Order const& second = *orders.back();
        REQUIRE(second.Bot == Tank);
        REQUIRE(second.Replaces == first);
        REQUIRE(second.Attempt == 1);
        REQUIRE(std::hypot(second.Position.X - firstX, second.Position.Y - firstY) >= f.Config.RefusedSpotYd);
    }

    SECTION("an order left unacknowledged is refused{unknown} and given again")
    {
        BotPositionPlan::Snapshot later = Floor(Now + f.Config.AckTimeoutMs + 100);
        later.WalkOuts.push_back(Barrage(6000 - int32(f.Config.AckTimeoutMs) - 100));
        PlanWalkOut(f, later);
        auto const orders = WalkOuts(f);
        REQUIRE(orders.size() == 2);
        REQUIRE(orders.front()->State == OrderState::Refused);
        REQUIRE(orders.front()->Why == Reason::Unknown);
        REQUIRE(orders.back()->Replaces == first);
    }

    SECTION("refused while stunned: given again only once the target moves again; a dead target's never")
    {
        REQUIRE(f.Orders.Ack(first, Reason::Stunned, Now + 100));
        BotPositionPlan::Snapshot held = Floor(Now + 200);
        held.WalkOuts.push_back(Barrage(5800));
        held.Members.front().CanMove = false;
        PlanWalkOut(f, held);
        REQUIRE(WalkOuts(f).size() == 1);
        BotPositionPlan::Snapshot free = Floor(Now + 300);
        free.WalkOuts.push_back(Barrage(5700));
        PlanWalkOut(f, free);
        REQUIRE(WalkOuts(f).size() == 2);
        REQUIRE(WalkOuts(f).back()->Replaces == first);

        Fixture g;
        PlanWalkOut(g, snapshot);
        uint64 const id = WalkOuts(g).front()->Id;
        REQUIRE(g.Orders.Ack(id, Reason::Dead, Now + 100));
        PlanWalkOut(g, free);
        REQUIRE(WalkOuts(g).size() == 1);
    }

    SECTION("no reassignment once the cast is about to end, nor past the attempts")
    {
        REQUIRE(f.Orders.Ack(first, Reason::Range, Now + 100));
        BotPositionPlan::Snapshot late = Floor(Now + 5500);
        late.WalkOuts.push_back(Barrage(500));
        PlanWalkOut(f, late);
        REQUIRE(WalkOuts(f).size() == 1);
    }

    SECTION("the outcome at the deadline: reached at the spot, missed elsewhere")
    {
        REQUIRE(f.Orders.Ack(first, Reason::None, Now + 100));
        REQUIRE(f.Lane.Fire(first, Now + 4000));
        uint32 const deadline = WalkOuts(f).front()->Position.DeadlineMs;
        // The cast has landed (no need any more); the deadline is the grace second after it.
        BotPositionPlan::Snapshot before = Floor(deadline - 500);
        f.Lane.Sweep(before, f.Config);
        REQUIRE(WalkOuts(f).front()->State == OrderState::Fired);
        BotPositionPlan::Snapshot at = Floor(deadline);
        at.Members.front().X = firstX + 1.0f;
        at.Members.front().Y = firstY;
        f.Lane.Sweep(at, f.Config);
        REQUIRE(WalkOuts(f).front()->State == OrderState::Landed);

        Fixture g;
        PlanWalkOut(g, snapshot);
        uint64 const id = WalkOuts(g).front()->Id;
        REQUIRE(g.Orders.Ack(id, Reason::None, Now + 100));
        g.Lane.Sweep(Floor(deadline), g.Config);
        REQUIRE(WalkOuts(g).front()->State == OrderState::Missed);
        REQUIRE(WalkOuts(g).front()->Why == Reason::Range);
    }

    SECTION("a cast that stops before its end cancels the order")
    {
        REQUIRE(f.Orders.Ack(first, Reason::None, Now + 100));
        f.Lane.Sweep(Floor(Now + 2000), f.Config);
        REQUIRE(WalkOuts(f).front()->State == OrderState::Cancelled);
        REQUIRE(WalkOuts(f).front()->Why == Reason::CastEnded);
    }
}

TEST_CASE("Stand planner: the places", "[botposition]")
{
    Fixture f;
    BotPositionPlan::Snapshot const snapshot = Floor();
    PlanAll(f, snapshot);

    std::vector<BotOrder::Order const*> stands;
    for (BotOrder::Order const& order : f.Lane.Stands())
        stands.push_back(&order);
    REQUIRE(stands.size() == 14);

    SECTION("the tank Nek'zali is on: her stand, BossYd and its reach less a yard on the bearing")
    {
        BotOrder::Order const* const tank = f.Lane.StandOf(Tank);
        REQUIRE(tank);
        REQUIRE(tank->Position.Role == PositionRole::Tank);
        REQUIRE(tank->Position.RadiusYd == Catch::Approx(14.0f));
        REQUIRE(tank->Position.X == Catch::Approx(-14.0f).margin(0.01f));
        REQUIRE(tank->Position.Y == Catch::Approx(0.0f).margin(0.01f));
    }

    SECTION("the other tank stands with the melee, each a turn off her back")
    {
        BotOrder::Order const* const offTank = f.Lane.StandOf(Guid(2));
        REQUIRE(offTank);
        REQUIRE(offTank->Position.Role == PositionRole::Melee);
        REQUIRE(offTank->Position.Of == 5);
        std::vector<float> turns;
        for (BotOrder::Order const* order : stands)
            if (order->Position.Role == PositionRole::Melee)
                turns.push_back(order->Position.Bearing);
        REQUIRE(turns.size() == 5);
        std::sort(turns.begin(), turns.end());
        REQUIRE(std::adjacent_find(turns.begin(), turns.end()) == turns.end());
    }

    SECTION("the ranged and the healers: one slot each across their arc, in guid order")
    {
        BotOrder::Order const* const firstRanged = f.Lane.StandOf(Guid(20));
        BotOrder::Order const* const lastRanged = f.Lane.StandOf(Guid(25));
        REQUIRE(firstRanged->Position.Role == PositionRole::Ranged);
        REQUIRE(firstRanged->Position.Bearing == Catch::Approx(Pi - 1.22f));
        REQUIRE(lastRanged->Position.Bearing == Catch::Approx(Pi + 1.22f));
        REQUIRE(firstRanged->Position.RadiusYd == Catch::Approx(26.0f));
        BotOrder::Order const* const healer = f.Lane.StandOf(Guid(31));
        REQUIRE(healer->Position.Role == PositionRole::Healer);
        REQUIRE(healer->Position.Bearing == Catch::Approx(Pi + 0.87f));
    }

    SECTION("a plan that holds issues nothing more")
    {
        PlanAll(f, Floor(Now + 100));
        std::size_t count = 0;
        for (BotOrder::Order const& order : f.Lane.Stands())
        {
            (void)order;
            ++count;
        }
        REQUIRE(count == 14);
    }
}

TEST_CASE("Stand planner: refusal and reassignment", "[botposition]")
{
    Fixture f;
    PlanAll(f, Floor());
    for (BotOrder::Order const& order : f.Orders.All())
        f.Orders.Ack(order.Id, Reason::None, Now + 50);

    SECTION("a ranged member dies: its order is refused{dead}, the living ranged share the arc again")
    {
        BotPositionPlan::Snapshot later = Floor(Now + 1000);
        for (BotPositionPlan::Member& member : later.Members)
            if (member.Guid == Guid(22))
                member.Alive = false;
        uint64 const oldLast = f.Lane.StandOf(Guid(25))->Id;
        PlanAll(f, later);
        BotOrder::Order const* dead = nullptr;
        for (BotOrder::Order const& order : f.Lane.Stands())
            if (order.Bot == Guid(22))
                dead = &order;
        REQUIRE(dead->State == OrderState::Refused);
        REQUIRE(dead->Why == Reason::Dead);
        BotOrder::Order const* const last = f.Lane.StandOf(Guid(25));
        REQUIRE(last->Id != oldLast);
        REQUIRE(last->Position.Of == 5);
        REQUIRE(last->Position.Slot == 4);
        REQUIRE(f.Orders.Find(oldLast)->State == OrderState::Cancelled);
        REQUIRE(f.Orders.Find(oldLast)->Why == Reason::OtherOrder);
        // The members ahead of the dead one in guid order keep their slot index and get the wider spacing.
        REQUIRE(f.Lane.StandOf(Guid(20))->Position.Bearing == Catch::Approx(Pi - 1.22f));
    }

    SECTION("refused while stunned: given again after the retry time")
    {
        Fixture g;
        PlanAll(g, Floor());
        uint64 const id = g.Lane.StandOf(Guid(20))->Id;
        REQUIRE(g.Orders.Ack(id, Reason::Stunned, Now + 50));
        PlanAll(g, Floor(Now + 1000));
        REQUIRE(g.Lane.StandOf(Guid(20)) == nullptr);
        PlanAll(g, Floor(Now + 50 + g.Config.StandRetryMs + 100));
        BotOrder::Order const* const again = g.Lane.StandOf(Guid(20));
        REQUIRE(again);
        REQUIRE(again->Replaces == id);
        REQUIRE(again->Attempt == 1);
    }

    SECTION("the outcome at the deadline: a ranged member within its tolerance of the slot is reached")
    {
        BotOrder::Order const* const order = f.Lane.StandOf(Guid(20));
        float const x = order->Position.X;
        float const y = order->Position.Y;
        uint32 const deadline = order->Position.DeadlineMs;
        uint64 const id = order->Id;
        BotPositionPlan::Snapshot at = Floor(deadline);
        for (BotPositionPlan::Member& member : at.Members)
            if (member.Guid == Guid(20))
            {
                member.X = x + 3.0f;
                member.Y = y;
            }
        f.Lane.Sweep(at, f.Config);
        REQUIRE(f.Orders.Find(id)->State == OrderState::Landed);
    }

    SECTION("a walk-out takes the tank off its stand; the stand is given again when the walk-out closes")
    {
        uint64 const standId = f.Lane.StandOf(Tank)->Id;
        BotPositionPlan::Snapshot casting = Floor(Now + 1000);
        casting.WalkOuts.push_back(Barrage());
        PlanAll(f, casting);
        REQUIRE(f.Orders.Find(standId)->State == OrderState::Cancelled);
        REQUIRE(f.Lane.StandOf(Tank) == nullptr);
        REQUIRE(f.Lane.OpenWalkOutOf(Tank));
        uint64 const walkOut = f.Lane.OpenWalkOutOf(Tank)->Id;
        REQUIRE(f.Orders.Ack(walkOut, Reason::None, Now + 1100));
        // Still walking out (the cast goes on): no stand.
        BotPositionPlan::Snapshot walking = Floor(Now + 3000);
        walking.WalkOuts.push_back(Barrage(4000));
        PlanAll(f, walking);
        REQUIRE(f.Lane.StandOf(Tank) == nullptr);
        // The deadline passes: the walk-out closes and the tank's stand is given again.
        PlanAll(f, Floor(Now + 1000 + 6000 + f.Config.WalkOutGraceMs));
        REQUIRE_FALSE(f.Lane.OpenWalkOutOf(Tank));
        REQUIRE(f.Lane.StandOf(Tank));
        REQUIRE(f.Lane.StandOf(Tank)->Position.Role == PositionRole::Tank);
    }
}

namespace
{
    constexpr uint32 RagingSquall = 1235623;
    ObjectGuid const Sentinel = Guid(600);

    /// The Sentinel on the south floor, its tank at (4576, -5234); the healer beside them, a caster on the north floor in reach.
    BotPositionPlan::Snapshot SouthFloor(uint32 inMs, uint32 now = Now)
    {
        BotPositionPlan::Snapshot snapshot;
        snapshot.NowMs = now;
        snapshot.Parties = { Raid };
        snapshot.Members.push_back(MemberAt(1, 4576.0f, -5234.0f, PositionRole::Tank));
        snapshot.Members.push_back(MemberAt(2, 4570.0f, -5228.0f, PositionRole::Healer));
        snapshot.Members.push_back(MemberAt(3, 4575.4f, -5188.8f, PositionRole::Ranged));
        snapshot.Members.push_back(MemberAt(4, 4572.0f, -5195.0f, PositionRole::Melee));
        snapshot.Gathers.push_back({ Raid, Sentinel, 244100, RagingSquall, 4576.0f, -5234.0f, 10.0f, inMs });
        return snapshot;
    }

    void PlanGather(Fixture& f, BotPositionPlan::Snapshot const& snapshot)
    {
        f.Lane.Sweep(snapshot, f.Config);
        f.Lane.Commit(snapshot, BotPositionPlan::PlanGathers(snapshot, f.Lane, f.Config, f.Usable));
    }
}

TEST_CASE("Positions planner: a caster out of the gather walks to it in time for the cast", "[botpositions]")
{
    Fixture f;
    // 36.7 yd of walk: five seconds and a quarter, and the spare before it. Nobody is asked earlier.
    PlanGather(f, SouthFloor(9000));
    REQUIRE(f.Lane.StandOf(Guid(3)) == nullptr);

    PlanGather(f, SouthFloor(7500));
    BotOrder::Order const* const order = f.Lane.StandOf(Guid(3));
    REQUIRE(order != nullptr);
    REQUIRE(order->Position.Role == PositionRole::Gather);
    REQUIRE(order->Spell == RagingSquall);
    REQUIRE(order->Position.DeadlineMs == Now + 7500);
    // On its own side of the place, inside the radius, and off the floor it stood on.
    REQUIRE(std::hypot(order->Position.X - 4576.0f, order->Position.Y + 5234.0f) <= 9.0f);
    REQUIRE(order->Position.Y > -5234.0f);
    REQUIRE(std::hypot(order->Position.X - 4575.4f, order->Position.Y + 5188.8f) > 30.0f);
    // The tank, the melee member and the healer inside the radius keep their places.
    for (uint64 const other : { 1, 2, 4 })
        REQUIRE(f.Lane.StandOf(Guid(other)) == nullptr);

    // While it walks it is not asked again.
    uint64 const id = order->Id;
    f.Orders.Ack(id, Reason::None, Now + 50);
    PlanGather(f, SouthFloor(7000, Now + 500));
    REQUIRE(f.Lane.StandOf(Guid(3))->Id == id);

    // Once it stands there, no need is left for it.
    BotPositionPlan::Snapshot there = SouthFloor(1000, Now + 6500);
    there.Members[2].X = f.Lane.StandOf(Guid(3))->Position.X;
    there.Members[2].Y = f.Lane.StandOf(Guid(3))->Position.Y;
    REQUIRE(BotPositionPlan::PlanGathers(there, f.Lane, f.Config, f.Usable).empty());
}

TEST_CASE("Positions planner: a gather takes a usable spot and no member that cannot walk", "[botpositions]")
{
    Fixture f;
    // A tornado lies over the near side of the place: the spot is on another side, out of it.
    f.Usable = [](ObjectGuid, float x, float y) { return std::hypot(x - 4576.0f, y + 5226.0f) > 5.0f; };
    PlanGather(f, SouthFloor(7000));
    BotOrder::Order const* const order = f.Lane.StandOf(Guid(3));
    REQUIRE(order != nullptr);
    REQUIRE(std::hypot(order->Position.X - 4576.0f, order->Position.Y + 5226.0f) > 5.0f);
    REQUIRE(std::hypot(order->Position.X - 4576.0f, order->Position.Y + 5234.0f) <= 10.0f);

    // No spot at all: no order.
    f.Usable = [](ObjectGuid, float, float) { return false; };
    Fixture none;
    none.Usable = f.Usable;
    PlanGather(none, SouthFloor(7000));
    REQUIRE(none.Lane.StandOf(Guid(3)) == nullptr);

    // Stunned, dead or a human: not asked. Refused: asked again a second later.
    for (int which = 0; which < 3; ++which)
    {
        Fixture held;
        BotPositionPlan::Snapshot snapshot = SouthFloor(7000);
        BotPositionPlan::Member& caster = snapshot.Members[2];
        (which == 0 ? caster.CanMove : which == 1 ? caster.Alive : caster.Bot) = false;
        PlanGather(held, snapshot);
        REQUIRE(held.Lane.StandOf(Guid(3)) == nullptr);
    }
    Fixture refused;
    PlanGather(refused, SouthFloor(7000));
    refused.Orders.Ack(refused.Lane.StandOf(Guid(3))->Id, Reason::Stunned, Now + 100);
    PlanGather(refused, SouthFloor(6800, Now + 200));
    REQUIRE(refused.Lane.StandOf(Guid(3)) == nullptr);
    PlanGather(refused, SouthFloor(5800, Now + 1200));
    REQUIRE(refused.Lane.StandOf(Guid(3)) != nullptr);
}
