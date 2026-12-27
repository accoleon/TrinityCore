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
    constexpr uint32 Now = 100000;
    constexpr uint32 RagingCrosswinds = 1285425;
    constexpr uint32 Blast = 1285616;
    constexpr float AreaYd = 8.0f;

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
        return member;
    }

    /// Sszorak at the origin: two tanks and eight melee round him, ten ranged and five healers on a ring 20-24 yd out.
    BotPositionPlan::Snapshot Raid25(uint32 now = Now)
    {
        BotPositionPlan::Snapshot snapshot;
        snapshot.NowMs = now;
        snapshot.Parties = { Raid };
        snapshot.Members.push_back(MemberAt(1, 3.0f, 0.0f, PositionRole::Tank));
        snapshot.Members.push_back(MemberAt(2, 3.5f, 1.5f, PositionRole::Tank));
        for (uint64 n = 0; n < 8; ++n)
        {
            float const angle = 2.4f + 0.2f * float(n);
            snapshot.Members.push_back(MemberAt(10 + n, std::cos(angle) * 4.0f, std::sin(angle) * 4.0f, PositionRole::Melee));
        }
        for (uint64 n = 0; n < 10; ++n)
        {
            float const angle = 2.2f + 0.2f * float(n);
            snapshot.Members.push_back(MemberAt(20 + n, std::cos(angle) * 22.0f, std::sin(angle) * 22.0f, PositionRole::Ranged));
        }
        for (uint64 n = 0; n < 5; ++n)
        {
            float const angle = 2.5f + 0.3f * float(n);
            snapshot.Members.push_back(MemberAt(40 + n, std::cos(angle) * 24.0f, std::sin(angle) * 24.0f, PositionRole::Healer));
        }
        return snapshot;
    }

    BotPositionPlan::SpreadNeed Crosswinds(uint64 bearer, int32 remainingMs = 8000, bool stack = false)
    {
        BotPositionPlan::SpreadNeed need;
        need.Party = Raid;
        need.Bearer = Guid(bearer);
        need.CastId = Guid(5000 + bearer);
        need.AuraCaster = Guid(500);
        need.AuraCasterEntry = 257347;
        need.Spell = RagingCrosswinds;
        need.AreaSpell = Blast;
        need.AreaYd = AreaYd;
        need.RemainingMs = remainingMs;
        need.Stack = stack;
        need.HasCentre = true;
        return need;
    }

    void Plan(Fixture& f, BotPositionPlan::Snapshot const& snapshot)
    {
        f.Lane.Sweep(snapshot, f.Config);
        f.Lane.Commit(snapshot, BotPositionPlan::PlanSpreads(snapshot, f.Lane, f.Config, f.Usable));
    }

    std::vector<BotOrder::Order const*> Of(Fixture const& f, OrderKind kind)
    {
        std::vector<BotOrder::Order const*> out;
        for (BotOrder::Order const& order : f.Orders.All())
            if (order.Kind == kind)
                out.push_back(&order);
        return out;
    }

    /// Moves member \a low of \a snapshot to (x, y).
    void Move(BotPositionPlan::Snapshot& snapshot, uint64 low, float x, float y)
    {
        for (BotPositionPlan::Member& member : snapshot.Members)
            if (member.Guid == Guid(low))
            {
                member.X = x;
                member.Y = y;
            }
    }

    /// The ten Raging Crosswinds bearers of a wave: four melee, four ranged, two healers.
    std::vector<uint64> const Bearers = { 10, 12, 14, 16, 20, 23, 26, 29, 40, 43 };
}

TEST_CASE("Spread planner: spot choice", "[botspread]")
{
    Fixture f;
    BotPositionPlan::Snapshot snapshot = Raid25();
    for (uint64 const bearer : Bearers)
        snapshot.Spreads.push_back(Crosswinds(bearer));

    SECTION("every bearer gets one spread order, its spot clear of every other member and every other bearer's spot, and reachable")
    {
        Plan(f, snapshot);
        auto const orders = Of(f, OrderKind::Spread);
        REQUIRE(orders.size() == Bearers.size());
        float const hitYd = AreaYd + 2.0f * 1.5f;
        for (BotOrder::Order const* order : orders)
        {
            REQUIRE(order->State == OrderState::Issued);
            REQUIRE(order->Bot == order->Target);
            REQUIRE(order->Position.Role == PositionRole::Spread);
            REQUIRE(order->Position.AreaSpell == Blast);
            REQUIRE(order->Position.DeadlineMs == Now + 8000);
            REQUIRE(order->Position.ClearYd >= f.Config.SpreadClearYd);
            REQUIRE(order->Position.TravelYd <= 7.0f * (8000 - f.Config.SpreadReactionMs) / 1000.0f);
            REQUIRE(std::hypot(order->Position.X, order->Position.Y) <= f.Config.SpreadMaxCentreYd + 0.01f);
            for (BotPositionPlan::Member const& member : snapshot.Members)
            {
                if (std::find(Bearers.begin(), Bearers.end(), member.Guid.GetCounter()) != Bearers.end())
                    continue;
                REQUIRE(std::hypot(member.X - order->Position.X, member.Y - order->Position.Y) >= hitYd + f.Config.SpreadClearYd - 0.01f);
            }
            for (BotOrder::Order const* other : orders)
                if (other != order)
                    REQUIRE(std::hypot(other->Position.X - order->Position.X, other->Position.Y - order->Position.Y)
                        >= hitYd + f.Config.SpreadClearYd - 0.01f);
        }
    }

    SECTION("a bearer already clear of everyone keeps its place")
    {
        snapshot.Spreads.clear();
        Move(snapshot, 29, -30.0f, 25.0f);
        snapshot.Spreads.push_back(Crosswinds(29));
        Plan(f, snapshot);
        auto const orders = Of(f, OrderKind::Spread);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders.front()->Position.X == Catch::Approx(-30.0f));
        REQUIRE(orders.front()->Position.Y == Catch::Approx(25.0f));
        REQUIRE(orders.front()->Position.TravelYd == Catch::Approx(0.0f));
    }

    SECTION("a spot the world calls unusable is passed over")
    {
        f.Usable = [](ObjectGuid, float, float y) { return y >= 0.0f; };
        Plan(f, snapshot);
        for (BotOrder::Order const* order : Of(f, OrderKind::Spread))
            REQUIRE((order->Position.Y >= 0.0f || order->Position.TravelYd == Catch::Approx(0.0f)));
    }

    SECTION("with no clear spot in reach the least-bad one is ordered")
    {
        snapshot.Spreads.clear();
        snapshot.Spreads.push_back(Crosswinds(10, 300 + BotTurn::LengthMs()));
        Plan(f, snapshot);
        auto const orders = Of(f, OrderKind::Spread);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders.front()->Position.ClearYd < f.Config.SpreadClearYd);
        REQUIRE(orders.front()->Position.TravelYd <= 7.0f * 0.3f + 0.01f);
    }

    SECTION("the spots already given stand: the next tick issues nothing new")
    {
        Plan(f, snapshot);
        std::size_t const issued = f.Orders.All().size();
        BotPositionPlan::Snapshot next = Raid25(Now + 100);
        for (uint64 const bearer : Bearers)
            next.Spreads.push_back(Crosswinds(bearer, 7900));
        Plan(f, next);
        REQUIRE(f.Orders.All().size() == issued);
        for (BotOrder::Order const* order : Of(f, OrderKind::Spread))
            REQUIRE(order->State == OrderState::Issued);
    }

    SECTION("a human bearer is not ordered, and its place is kept clear")
    {
        snapshot.Spreads.clear();
        for (BotPositionPlan::Member& member : snapshot.Members)
            if (member.Guid == Guid(20))
                member.Bot = false;
        snapshot.Spreads.push_back(Crosswinds(20));
        snapshot.Spreads.push_back(Crosswinds(23));
        Plan(f, snapshot);
        auto const orders = Of(f, OrderKind::Spread);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders.front()->Bot == Guid(23));
        BotPositionPlan::Member const* human = snapshot.FindMember(Guid(20));
        REQUIRE(std::hypot(human->X - orders.front()->Position.X, human->Y - orders.front()->Position.Y) >= AreaYd + 3.0f);
    }
}

TEST_CASE("Spread planner: refusal and reassignment", "[botspread]")
{
    Fixture f;
    BotPositionPlan::Snapshot snapshot = Raid25();
    snapshot.Spreads.push_back(Crosswinds(10));
    Plan(f, snapshot);
    REQUIRE(Of(f, OrderKind::Spread).size() == 1);
    uint64 const first = Of(f, OrderKind::Spread).front()->Id;
    float const firstX = Of(f, OrderKind::Spread).front()->Position.X;
    float const firstY = Of(f, OrderKind::Spread).front()->Position.Y;

    SECTION("a range refusal is given again to the bearer with another spot")
    {
        REQUIRE(f.Orders.Ack(first, Reason::Range, Now + 50));
        BotPositionPlan::Snapshot later = Raid25(Now + 100);
        later.Spreads.push_back(Crosswinds(10, 7900));
        Plan(f, later);
        auto const orders = Of(f, OrderKind::Spread);
        REQUIRE(orders.size() == 2);
        BotOrder::Order const& again = *orders.back();
        REQUIRE(again.Bot == Guid(10));
        REQUIRE(again.Replaces == first);
        REQUIRE(again.Attempt == 1);
        REQUIRE(std::hypot(again.Position.X - firstX, again.Position.Y - firstY) >= f.Config.RefusedSpotYd);
    }

    SECTION("an unanswered order is refused{unknown} and given again")
    {
        BotPositionPlan::Snapshot later = Raid25(Now + f.Config.AckTimeoutMs + 100);
        later.Spreads.push_back(Crosswinds(10, 7200));
        Plan(f, later);
        auto const orders = Of(f, OrderKind::Spread);
        REQUIRE(orders.front()->State == OrderState::Refused);
        REQUIRE(orders.front()->Why == Reason::Unknown);
        REQUIRE(orders.size() == 2);
        REQUIRE(orders.back()->Replaces == first);
    }

    SECTION("a stunned refusal waits for the bearer to move; a dead bearer's is not given again")
    {
        REQUIRE(f.Orders.Ack(first, Reason::Stunned, Now + 50));
        BotPositionPlan::Snapshot held = Raid25(Now + 100);
        for (BotPositionPlan::Member& member : held.Members)
            if (member.Guid == Guid(10))
                member.CanMove = false;
        held.Spreads.push_back(Crosswinds(10, 7900));
        Plan(f, held);
        REQUIRE(Of(f, OrderKind::Spread).size() == 1);
        BotPositionPlan::Snapshot free = Raid25(Now + 200);
        free.Spreads.push_back(Crosswinds(10, 7800));
        Plan(f, free);
        REQUIRE(Of(f, OrderKind::Spread).size() == 2);

        Fixture g;
        Plan(g, snapshot);
        BotPositionPlan::Snapshot dead = Raid25(Now + 100);
        for (BotPositionPlan::Member& member : dead.Members)
            if (member.Guid == Guid(10))
                member.Alive = false;
        dead.Spreads.push_back(Crosswinds(10, 7900));
        Plan(g, dead);
        auto const orders = Of(g, OrderKind::Spread);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders.front()->State == OrderState::Refused);
        REQUIRE(orders.front()->Why == Reason::Dead);
    }

    SECTION("no new spot once the aura ends within the late window")
    {
        REQUIRE(f.Orders.Ack(first, Reason::Range, Now + 50));
        BotPositionPlan::Snapshot late = Raid25(Now + 100);
        late.Spreads.push_back(Crosswinds(10, int32(f.Config.SpreadLateMs) - 100));
        Plan(f, late);
        REQUIRE(Of(f, OrderKind::Spread).size() == 1);
    }
}

TEST_CASE("Spread planner: outcome", "[botspread]")
{
    Fixture f;
    BotPositionPlan::Snapshot snapshot = Raid25();
    snapshot.Spreads.push_back(Crosswinds(10));
    Plan(f, snapshot);
    BotOrder::Order const& order = *Of(f, OrderKind::Spread).front();
    uint64 const id = order.Id;
    float const spotX = order.Position.X;
    float const spotY = order.Position.Y;
    REQUIRE(f.Orders.Ack(id, Reason::None, Now + 50));
    REQUIRE(f.Lane.Fire(id, Now + 3000));

    SECTION("landed: the bearer stood at its spot when the area landed; the landing's hits are on the order")
    {
        f.Lane.NoteLanding(id, true, spotX + 1.0f, spotY);
        // The sweep at the aura's expiry waits for the outcome delay; the bearer has walked back in by then.
        BotPositionPlan::Snapshot at = Raid25(Now + 8000);
        Move(at, 10, 0.0f, 4.0f);
        Plan(f, at);
        REQUIRE(f.Lane.Find(id)->State == OrderState::Fired);
        BotPositionPlan::Snapshot after = Raid25(Now + 8000 + f.Config.SpreadOutcomeMs);
        Move(after, 10, 0.0f, 4.0f);
        Plan(f, after);
        BotOrder::Order const* closed = f.Lane.Find(id);
        REQUIRE(closed->State == OrderState::Landed);
        REQUIRE(closed->Position.Hits == 1);
        REQUIRE(closed->Position.OtherHits == 0);
    }

    SECTION("missed{range}: the bearer stood away from its spot; the other members the area hit are counted")
    {
        f.Lane.NoteLanding(id, true, 0.0f, 4.0f);
        f.Lane.NoteLanding(id, false, 0.0f, 0.0f);
        f.Lane.NoteLanding(id, false, 0.0f, 0.0f);
        BotPositionPlan::Snapshot after = Raid25(Now + 8000 + f.Config.SpreadOutcomeMs);
        Plan(f, after);
        BotOrder::Order const* closed = f.Lane.Find(id);
        REQUIRE(closed->State == OrderState::Missed);
        REQUIRE(closed->Why == Reason::Range);
        REQUIRE(closed->Position.Hits == 3);
        REQUIRE(closed->Position.OtherHits == 2);
    }

    SECTION("with no landing reported the position at the sweep decides")
    {
        BotPositionPlan::Snapshot after = Raid25(Now + 8000 + f.Config.SpreadOutcomeMs);
        Move(after, 10, spotX, spotY);
        Plan(f, after);
        REQUIRE(f.Lane.Find(id)->State == OrderState::Landed);
        REQUIRE_FALSE(f.Lane.Find(id)->Position.LandSeen);
    }

    SECTION("an aura that ends early cancels the order (need_gone); a fight that ends cancels it (window_closed)")
    {
        BotPositionPlan::Snapshot gone = Raid25(Now + 4000);
        Plan(f, gone);
        REQUIRE(f.Lane.Find(id)->State == OrderState::Cancelled);
        REQUIRE(f.Lane.Find(id)->Why == Reason::NeedGone);

        Fixture g;
        Plan(g, snapshot);
        uint64 const other = Of(g, OrderKind::Spread).front()->Id;
        REQUIRE(g.Orders.Ack(other, Reason::None, Now + 50));
        BotPositionPlan::Snapshot over = Raid25(Now + 4000);
        over.Parties.clear();
        Plan(g, over);
        REQUIRE(g.Lane.Find(other)->State == OrderState::Cancelled);
        REQUIRE(g.Lane.Find(other)->Why == Reason::WindowClosed);
    }

    SECTION("a bearer that dies before the landing is missed{dead}")
    {
        BotPositionPlan::Snapshot dead = Raid25(Now + 5000);
        for (BotPositionPlan::Member& member : dead.Members)
            if (member.Guid == Guid(10))
                member.Alive = false;
        dead.Spreads.push_back(Crosswinds(10, 3000));
        Plan(f, dead);
        REQUIRE(f.Lane.Find(id)->State == OrderState::Missed);
        REQUIRE(f.Lane.Find(id)->Why == Reason::Dead);
    }
}

TEST_CASE("Stack planner: one point, refusal and reassignment, outcome", "[botspread]")
{
    Fixture f;
    BotPositionPlan::Snapshot snapshot = Raid25();
    snapshot.Spreads.push_back(Crosswinds(23, 6000, true));
    f.Config.StackMax = 5;
    Plan(f, snapshot);
    auto const orders = Of(f, OrderKind::Stack);
    BotPositionPlan::Member const* bearer = snapshot.FindMember(Guid(23));

    SECTION("the bearer holds its place and the nearest members that reach it gather on that one point")
    {
        REQUIRE(orders.size() == 6);
        REQUIRE(orders.front()->Bot == Guid(23));
        REQUIRE(orders.front()->Target == Guid(23));
        REQUIRE(orders.front()->Position.TravelYd == Catch::Approx(0.0f));
        std::vector<float> distances;
        for (BotOrder::Order const* order : orders)
        {
            REQUIRE(order->Position.Role == PositionRole::Stack);
            REQUIRE(order->Target == Guid(23));
            REQUIRE(order->Position.X == Catch::Approx(bearer->X));
            REQUIRE(order->Position.Y == Catch::Approx(bearer->Y));
            if (order->Bot != Guid(23))
            {
                BotPositionPlan::Member const* member = snapshot.FindMember(order->Bot);
                REQUIRE(member->Role != PositionRole::Tank);
                distances.push_back(std::hypot(member->X - bearer->X, member->Y - bearer->Y));
            }
        }
        // No member left out stands nearer than the farthest one ordered.
        float const farthest = *std::max_element(distances.begin(), distances.end());
        for (BotPositionPlan::Member const& member : snapshot.Members)
        {
            bool ordered = false;
            for (BotOrder::Order const* order : orders)
                ordered = ordered || order->Bot == member.Guid;
            if (!ordered && member.Role != PositionRole::Tank)
                REQUIRE(std::hypot(member.X - bearer->X, member.Y - bearer->Y) >= farthest - 0.01f);
        }
    }

    SECTION("a refused member's place goes to the next nearest member")
    {
        BotOrder::Order const* refused = orders[1];
        uint64 const refusedId = refused->Id;
        ObjectGuid const refusedBot = refused->Bot;
        REQUIRE(f.Orders.Ack(refusedId, Reason::Range, Now + 50));
        BotPositionPlan::Snapshot later = Raid25(Now + 100);
        later.Spreads.push_back(Crosswinds(23, 5900, true));
        Plan(f, later);
        auto const now = Of(f, OrderKind::Stack);
        REQUIRE(now.size() == 7);
        REQUIRE(now.back()->Replaces == refusedId);
        REQUIRE(now.back()->Attempt == 1);
        REQUIRE(now.back()->Bot != refusedBot);
        // Given once: the next tick issues nothing more.
        BotPositionPlan::Snapshot next = Raid25(Now + 200);
        next.Spreads.push_back(Crosswinds(23, 5800, true));
        Plan(f, next);
        REQUIRE(Of(f, OrderKind::Stack).size() == 7);
    }

    SECTION("outcome: a member the area hit stood inside it; one away from the point missed")
    {
        uint64 const inside = orders[1]->Id;
        uint64 const away = orders[2]->Id;
        for (BotOrder::Order const* order : orders)
            REQUIRE(f.Orders.Ack(order->Id, Reason::None, Now + 50));
        f.Lane.NoteLanding(inside, true, bearer->X + 30.0f, bearer->Y);
        BotPositionPlan::Snapshot after = Raid25(Now + 6000 + f.Config.SpreadOutcomeMs);
        Move(after, orders[2]->Bot.GetCounter(), bearer->X + 20.0f, bearer->Y);
        Plan(f, after);
        REQUIRE(f.Lane.Find(inside)->State == OrderState::Landed);
        REQUIRE(f.Lane.Find(away)->State == OrderState::Missed);
        REQUIRE(f.Lane.Find(away)->Why == Reason::Range);
    }
}

TEST_CASE("Spread planner: drop_edge", "[botspread]")
{
    Fixture f;
    BotPositionPlan::Snapshot snapshot = Raid25();
    constexpr float EdgeYd = 45.0f;
    auto dropEdge = [&](uint64 bearer, int32 elapsedMs)
    {
        BotPositionPlan::SpreadNeed need = Crosswinds(bearer, 12000 - elapsedMs);
        need.DropEdge = true;
        need.ElapsedMs = elapsedMs;
        for (uint32 i = 0; i < 72; ++i)
        {
            float const angle = 2.0f * float(M_PI) * float(i) / 72.0f;
            need.Edge.emplace_back(std::cos(angle) * EdgeYd, std::sin(angle) * EdgeYd);
        }
        return need;
    };
    auto onEdge = [&](BotOrder::Order const* order) { return std::abs(std::hypot(order->Position.X, order->Position.Y) - EdgeYd) < 0.01f; };

    SECTION("at once the bearer walks to the outer edge, past the outer ring round the boss, within its reach")
    {
        snapshot.Spreads.push_back(dropEdge(29, 100));
        Plan(f, snapshot);
        auto const orders = Of(f, OrderKind::Spread);
        REQUIRE(orders.size() == 1);
        REQUIRE(onEdge(orders[0]));
        REQUIRE(EdgeYd > f.Config.SpreadMaxCentreYd);
        REQUIRE(orders[0]->Position.ClearYd >= f.Config.SpreadClearYd);
        REQUIRE(orders[0]->Position.TravelYd <= 7.0f * (12000 - 100 - f.Config.SpreadReactionMs) / 1000.0f);
        // The nearest edge spot to the bearer (22 yd out at 4.0 rad): 23 yd away.
        REQUIRE(orders[0]->Position.TravelYd <= EdgeYd - 22.0f + 1.0f);
    }

    SECTION("the bearers take edge spots clear of each other and of the live drops")
    {
        std::vector<BotPositionPlan::SpreadNeed::Drop> drops;
        // Drops already on the edge nearest the bearers (round 4.0 rad).
        for (float const angle : { 3.9f, 4.0f, 4.1f })
            drops.push_back({ std::cos(angle) * EdgeYd, std::sin(angle) * EdgeYd, 4.0f });
        for (uint64 const bearer : { 26, 29, 43 })
        {
            BotPositionPlan::SpreadNeed need = dropEdge(bearer, 100);
            need.Drops = drops;
            snapshot.Spreads.push_back(need);
        }
        Plan(f, snapshot);
        auto const orders = Of(f, OrderKind::Spread);
        REQUIRE(orders.size() == 3);
        float const hitYd = AreaYd + 2.0f * 1.5f;
        for (BotOrder::Order const* order : orders)
        {
            REQUIRE(onEdge(order));
            for (BotPositionPlan::SpreadNeed::Drop const& drop : drops)
                REQUIRE(std::hypot(order->Position.X - drop.X, order->Position.Y - drop.Y) >= 2.0f * drop.Radius + f.Config.DropGapYd);
            for (BotOrder::Order const* other : orders)
                if (other != order)
                    REQUIRE(std::hypot(other->Position.X - order->Position.X, other->Position.Y - order->Position.Y)
                        >= hitYd + f.Config.SpreadClearYd - 0.01f);
        }
    }

    SECTION("with no edge spot in reach the rings round the boss stand in")
    {
        BotPositionPlan::SpreadNeed need = dropEdge(29, 100);
        need.Edge.clear();
        snapshot.Spreads.push_back(need);
        Plan(f, snapshot);
        auto const orders = Of(f, OrderKind::Spread);
        REQUIRE(orders.size() == 1);
        REQUIRE(std::hypot(orders[0]->Position.X, orders[0]->Position.Y) <= f.Config.SpreadMaxCentreYd + 0.01f);
    }
}

TEST_CASE("Spread planner: drops placed together take the place given to them, once", "[botposition]")
{
    using namespace BotPositionPlan;
    ObjectGuid const party = ObjectGuid::Create<HighGuid::Party>(9);
    ObjectGuid const bearer = ObjectGuid::Create<HighGuid::Player>(91);
    ObjectGuid const cast = ObjectGuid::Create<HighGuid::Player>(92);
    Snapshot snapshot;
    snapshot.NowMs = 10000;
    snapshot.Parties = { party };
    Member member;
    member.Guid = bearer;
    member.Party = party;
    snapshot.Members = { member };
    SpreadNeed need;
    need.Party = party;
    need.Bearer = bearer;
    need.CastId = cast;
    need.AreaYd = 6.5f;
    need.RemainingMs = 3900;
    need.Together = true;
    BotOrder::Board board;
    State state;
    Lane lane(board, state);
    Config const config;
    UsableFn const usable = [](ObjectGuid, float, float) { return true; };

    // Without a place there is no order: the bearer chooses.
    snapshot.Spreads = { need };
    CHECK(PlanSpreads(snapshot, lane, config, usable).empty());

    need.HasPlace = true;
    need.PlaceX = 12.0f;
    need.PlaceY = -5.0f;
    snapshot.Spreads = { need };
    std::vector<Order> orders = PlanSpreads(snapshot, lane, config, usable);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Position.X == 12.0f);
    CHECK(orders[0].Position.Y == -5.0f);
    CHECK(orders[0].Position.ToleranceYd == config.DropToleranceYd);
    lane.Commit(snapshot, std::move(orders));

    // A refused one is not given again.
    Order const* const given = lane.AreaOrderOf(bearer, bearer, cast);
    REQUIRE(given);
    board.Ack(given->Id, Reason::Hazard, snapshot.NowMs + 50);
    CHECK(PlanSpreads(snapshot, lane, config, usable).empty());
}
