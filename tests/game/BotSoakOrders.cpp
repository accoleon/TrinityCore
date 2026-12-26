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
#include "BotGroundWalk.h"
#include "BotOrderBoard.h"
#include "BotSoakPlanner.h"
#include <algorithm>
#include <set>

namespace
{
    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Raid = Guid(900);
    ObjectGuid const Echo = Guid(500);
    ObjectGuid const CastA = Guid(700);
    ObjectGuid const CastB = Guid(701);
    ObjectGuid const Marked = Guid(1);      // the Echo's tank
    constexpr uint32 Now = 100000;
    constexpr uint32 HungeringPyre = 1289855;
    constexpr uint32 EchoOfJawae = 263050;

    struct Fixture
    {
        BotOrder::Board Orders;
        BotSoakPlan::State State;
        BotSoakPlan::Lane Lane{ Orders, State };
        BotSoakPlan::Config Config;
    };

    /// A member \a yd yards east of the circle's centre (0, 0).
    BotSoakPlan::Member MemberAt(uint64 low, float yd, bool tank = false, bool healer = false)
    {
        BotSoakPlan::Member member;
        member.Guid = Guid(low);
        member.Name = "M" + std::to_string(low);
        member.Party = Raid;
        member.Tank = tank;
        member.Healer = healer;
        member.X = yd;
        member.RunSpeed = 7.0f;
        return member;
    }

    BotSoakPlan::Cast Pyre(ObjectGuid castId, int32 remainingMs = 7000)
    {
        BotSoakPlan::Cast cast;
        cast.Party = Raid;
        cast.Caster = Echo;
        cast.CasterEntry = EchoOfJawae;
        cast.CastId = castId;
        cast.Spell = HungeringPyre;
        cast.Marked = Marked;
        cast.Radius = 10.0f;
        cast.RuleSoakers = 15;
        cast.RemainingMs = remainingMs;
        return cast;
    }

    /// A raid of 25: the marked tank at the centre, two other tanks at 30 and 31 yd, healers at 20-24 yd, damage dealers
    /// at 2..34 yd (member 10 + n at 2 + 2n yards).
    BotSoakPlan::Snapshot Raid25(uint32 now = Now)
    {
        BotSoakPlan::Snapshot snapshot;
        snapshot.NowMs = now;
        snapshot.Parties = { Raid };
        snapshot.Members.push_back(MemberAt(1, 0.0f, true));
        snapshot.Members.push_back(MemberAt(2, 30.0f, true));
        snapshot.Members.push_back(MemberAt(3, 31.0f, true));
        for (uint64 n = 0; n < 5; ++n)
            snapshot.Members.push_back(MemberAt(4 + n, 20.0f + float(n), false, true));
        for (uint64 n = 0; n < 17; ++n)
            snapshot.Members.push_back(MemberAt(10 + n, 2.0f + 2.0f * float(n)));
        return snapshot;
    }

    std::vector<BotSoakPlan::Order const*> OpenOrders(BotSoakPlan::Lane const& lane)
    {
        std::vector<BotSoakPlan::Order const*> out;
        for (BotSoakPlan::Order const& order : lane.Orders())
            if (BotSoakPlan::IsOpen(order.State))
                out.push_back(&order);
        return out;
    }

    void Plan(Fixture& f, BotSoakPlan::Snapshot const& snapshot)
    {
        f.Lane.Sweep(snapshot, f.Config);
        f.Lane.Commit(snapshot, BotSoakPlan::PlanSoaks(snapshot, f.Lane, f.Config));
    }
}

TEST_CASE("Soak planner: hits per cast", "[botsoak]")
{
    BotSoakPlan::Config const config;
    BotSoakPlan::Cast const pyre = Pyre(CastA);

    SECTION("a marked circle takes half the living raid, rounded up, at most the rule's soakers plus the marked member")
    {
        REQUIRE(BotSoakPlan::HitsFor(pyre, 25, config) == 13);
        REQUIRE(BotSoakPlan::HitsFor(pyre, 20, config) == 10);
        BotSoakPlan::Cast small = pyre;
        small.RuleSoakers = 9;
        REQUIRE(BotSoakPlan::HitsFor(small, 25, config) == 10);
    }

    SECTION("never fewer than the minimum while that many live")
    {
        REQUIRE(BotSoakPlan::HitsFor(pyre, 12, config) == 8);
        REQUIRE(BotSoakPlan::HitsFor(pyre, 5, config) == 5);
    }

    SECTION("a circle round its caster takes the rule's soakers")
    {
        BotSoakPlan::Cast coil = pyre;
        coil.AtCaster = true;
        coil.Marked.Clear();
        coil.RuleSoakers = 11;
        REQUIRE(BotSoakPlan::HitsFor(coil, 25, config) == 11);
    }
}

TEST_CASE("Soak planner: the soaker choice", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot = Raid25();
    snapshot.Casts.push_back(Pyre(CastA));
    Plan(f, snapshot);

    std::vector<BotSoakPlan::Order const*> const orders = OpenOrders(f.Lane);
    // 13 hits: the marked tank holds still, 12 soakers walk in.
    REQUIRE(orders.size() == 13);
    std::set<ObjectGuid> bots;
    uint32 marked = 0;
    for (BotSoakPlan::Order const* order : orders)
    {
        bots.insert(order->Bot);
        REQUIRE(order->Kind == BotSoakPlan::OrderKind::Soak);
        REQUIRE(order->State == BotSoakPlan::OrderState::Issued);
        REQUIRE(order->Target == Marked);
        REQUIRE(order->Spell == HungeringPyre);
        REQUIRE(order->Soak.Planned == 13);
        if (order->Soak.Marked)
        {
            ++marked;
            REQUIRE(order->Bot == Marked);
        }
    }
    REQUIRE(marked == 1);
    REQUIRE(bots.size() == 13);

    SECTION("the other tanks are not soakers")
    {
        REQUIRE(!bots.contains(Guid(2)));
        REQUIRE(!bots.contains(Guid(3)));
    }

    SECTION("the soakers are the nearest, a tie to the lower guid")
    {
        // Damage dealers at 2..18 yd (members 10..18), then at 20 yd the healer member 4 and the damage dealer member 19,
        // then the healer member 5 at 21 yd: the 12 nearest.
        for (uint64 n = 10; n <= 19; ++n)
            REQUIRE(bots.contains(Guid(n)));
        REQUIRE(bots.contains(Guid(4)));
        REQUIRE(bots.contains(Guid(5)));
        REQUIRE(!bots.contains(Guid(6)));
        REQUIRE(!bots.contains(Guid(20)));
        uint8 lastRank = 0;
        float lastDistance = 0.0f;
        for (BotSoakPlan::Order const* order : orders)
            if (!order->Soak.Marked)
            {
                REQUIRE(order->Soak.Rank == lastRank + 1);
                REQUIRE(order->Soak.DistanceYd >= lastDistance);
                lastRank = order->Soak.Rank;
                lastDistance = order->Soak.DistanceYd;
            }
    }

    SECTION("the next plan of the same cast keeps the orders")
    {
        f.Orders.TakeChanges();
        BotSoakPlan::Snapshot later = snapshot;
        later.NowMs = Now + 100;
        later.Casts[0].RemainingMs = 6900;
        Plan(f, later);
        REQUIRE(OpenOrders(f.Lane).size() == 13);
        REQUIRE(!f.Orders.HasChanges());
    }
}

TEST_CASE("Soak planner: reach", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    snapshot.Members.push_back(MemberAt(1, 0.0f, true));
    snapshot.Members.push_back(MemberAt(2, 45.0f));              // 35 yd to walk in 2.5 s: out of reach
    snapshot.Members.push_back(MemberAt(3, 35.0f, false, true)); // a healer beyond 30 yd
    snapshot.Members.push_back(MemberAt(4, 25.0f));
    BotSoakPlan::Member rooted = MemberAt(5, 15.0f);
    rooted.CanMove = false;
    snapshot.Members.push_back(rooted);
    BotSoakPlan::Member rootedIn = MemberAt(6, 5.0f);
    rootedIn.CanMove = false;
    snapshot.Members.push_back(rootedIn);
    snapshot.Casts.push_back(Pyre(CastA, 4000));
    Plan(f, snapshot);

    std::set<ObjectGuid> bots;
    for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
        bots.insert(order->Bot);
    REQUIRE(bots == std::set<ObjectGuid>{ Guid(1), Guid(4), Guid(6) });
}

TEST_CASE("Soak planner: a human is counted, never ordered", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot = Raid25();
    // Member 10 (2 yd off the centre) is a human: in the circle, it is a hit the plan counts on.
    snapshot.Members[8].Bot = false;
    REQUIRE(snapshot.Members[8].Guid == Guid(10));
    snapshot.Casts.push_back(Pyre(CastA));
    Plan(f, snapshot);
    std::vector<BotSoakPlan::Order const*> const orders = OpenOrders(f.Lane);
    REQUIRE(orders.size() == 12);
    for (BotSoakPlan::Order const* order : orders)
        REQUIRE(order->Bot != Guid(10));
}

TEST_CASE("Soak planner: a tank in the circle is counted, never ordered", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot = Raid25();
    snapshot.Members[1].X = 1.0f;   // member 2, a tank, stands beside the marked tank
    snapshot.Casts.push_back(Pyre(CastA));
    Plan(f, snapshot);
    std::vector<BotSoakPlan::Order const*> const orders = OpenOrders(f.Lane);
    REQUIRE(orders.size() == 12);
    for (BotSoakPlan::Order const* order : orders)
        REQUIRE(order->Bot != Guid(2));
}

TEST_CASE("Soak planner: a replacement late in the cast must reach the circle in the time left", "[botsoak]")
{
    Fixture f;
    f.Config.MinHits = 0;
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    snapshot.Members.push_back(MemberAt(1, 0.0f, true));
    snapshot.Members.push_back(MemberAt(2, 5.0f));
    snapshot.Members.push_back(MemberAt(3, 8.0f));
    snapshot.Members.push_back(MemberAt(4, 18.0f));
    snapshot.Members.push_back(MemberAt(5, 25.0f));
    snapshot.Members.push_back(MemberAt(6, 40.0f));
    snapshot.Casts.push_back(Pyre(CastA));
    Plan(f, snapshot);
    // 6 living: 3 hits, the marked tank and the two nearest.
    std::set<ObjectGuid> first;
    for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
    {
        first.insert(order->Bot);
        REQUIRE(f.Orders.Ack(order->Id, BotSoakPlan::Reason::None, Now + 100));
    }
    REQUIRE(first == std::set<ObjectGuid>{ Guid(1), Guid(2), Guid(3) });

    // 3 s before it lands member 2, still walking, refuses: out of reach. In 1.5 s of run (7 yd/s) a member reaches
    // 10 + 10.5 yd: member 4 at 18 yd does, member 5 at 25 yd (within the first plan's 30 yd) does not.
    auto refuse = [&](ObjectGuid bot, uint32 at)
    {
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            if (order->Bot == bot)
                REQUIRE(f.Orders.Ack(order->Id, BotSoakPlan::Reason::Range, at));
    };
    refuse(Guid(2), Now + 4400);
    BotSoakPlan::Snapshot late = snapshot;
    late.NowMs = Now + 4500;
    late.Casts[0].RemainingMs = 3000;
    Plan(f, late);
    std::set<ObjectGuid> second;
    for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
        second.insert(order->Bot);
    REQUIRE(second == std::set<ObjectGuid>{ Guid(1), Guid(3), Guid(4) });

    // Member 4 refuses too: no member left reaches the circle, and none is ordered.
    for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
        if (order->Bot == Guid(4))
            REQUIRE(f.Orders.Ack(order->Id, BotSoakPlan::Reason::Range, Now + 4550));
    BotSoakPlan::Snapshot later = late;
    later.NowMs = Now + 4600;
    later.Casts[0].RemainingMs = 2900;
    Plan(f, later);
    std::set<ObjectGuid> third;
    for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
        third.insert(order->Bot);
    REQUIRE(third == std::set<ObjectGuid>{ Guid(1), Guid(3) });
}

TEST_CASE("Soak planner: reassignment after a refusal", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot = Raid25();
    snapshot.Casts.push_back(Pyre(CastA));
    Plan(f, snapshot);
    REQUIRE(OpenOrders(f.Lane).size() == 13);

    // Member 12 refuses (stunned); every other bot accepts.
    uint64 refusedId = 0;
    for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
    {
        if (order->Bot == Guid(12))
        {
            refusedId = order->Id;
            REQUIRE(f.Orders.Ack(order->Id, BotSoakPlan::Reason::Stunned, Now + 150));
        }
        else
            REQUIRE(f.Orders.Ack(order->Id, BotSoakPlan::Reason::None, Now + 150));
    }
    REQUIRE(refusedId);

    BotSoakPlan::Snapshot next = snapshot;
    next.NowMs = Now + 200;
    next.Casts[0].RemainingMs = 6800;
    Plan(f, next);

    std::vector<BotSoakPlan::Order const*> const orders = OpenOrders(f.Lane);
    REQUIRE(orders.size() == 13);
    BotSoakPlan::Order const* replacement = nullptr;
    for (BotSoakPlan::Order const* order : orders)
    {
        REQUIRE(order->Bot != Guid(12));
        if (order->Replaces)
            replacement = order;
    }
    REQUIRE(replacement);
    REQUIRE(replacement->Replaces == refusedId);
    REQUIRE(replacement->Attempt == 1);
    REQUIRE(replacement->State == BotSoakPlan::OrderState::Issued);
    // The next nearest member that held no order: at 22 yd the healer member 6 ties the damage dealer member 20.
    REQUIRE(replacement->Bot == Guid(6));

    SECTION("an order not acknowledged in time is refused{unknown} and replaced")
    {
        BotSoakPlan::Snapshot later = next;
        later.NowMs = Now + 200 + f.Config.AckTimeoutMs + 1;
        later.Casts[0].RemainingMs = 6000;
        Plan(f, later);
        BotSoakPlan::Order const* timedOut = f.Lane.Board().Find(replacement->Id);
        REQUIRE(timedOut->State == BotSoakPlan::OrderState::Refused);
        REQUIRE(timedOut->Why == BotSoakPlan::Reason::Unknown);
        bool chained = false;
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            if (order->Replaces == timedOut->Id)
                chained = order->Attempt == 2;
        REQUIRE(chained);
        REQUIRE(OpenOrders(f.Lane).size() == 13);
    }

    SECTION("a dead soaker is refused{dead}; the plan follows the living raid")
    {
        BotSoakPlan::Snapshot later = next;
        later.NowMs = Now + 300;
        for (BotSoakPlan::Member& member : later.Members)
            if (member.Guid == Guid(11) || member.Guid == Guid(15) || member.Guid == Guid(16))
                member.Alive = false;
        Plan(f, later);
        uint32 dead = 0;
        for (BotSoakPlan::Order const& order : f.Lane.Orders())
            if (order.Bot == Guid(11) || order.Bot == Guid(15) || order.Bot == Guid(16))
            {
                REQUIRE(order.State == BotSoakPlan::OrderState::Refused);
                REQUIRE(order.Why == BotSoakPlan::Reason::Dead);
                ++dead;
            }
        REQUIRE(dead == 3);
        // 22 living: 11 hits planned; 10 open orders stay and one replacement takes the next nearest (member 20).
        REQUIRE(BotSoakPlan::HitsFor(later.Casts[0], 22, f.Config) == 11);
        REQUIRE(OpenOrders(f.Lane).size() == 11);
        bool replaced = false;
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            if (order->Replaces && order->Bot == Guid(20))
                replaced = true;
        REQUIRE(replaced);
    }

    SECTION("no new soaker is walked in once the cast lands within the late margin")
    {
        BotSoakPlan::Snapshot late = next;
        late.NowMs = Now + 7000;
        late.Casts[0].RemainingMs = 500;
        REQUIRE(f.Orders.Ack(replacement->Id, BotSoakPlan::Reason::None, Now + 300));
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            if (order->Bot == Guid(13))
                REQUIRE(f.Orders.Ack(order->Id, BotSoakPlan::Reason::Range, Now + 6900));
        Plan(f, late);
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            REQUIRE(order->Bot != Guid(13));
        REQUIRE(OpenOrders(f.Lane).size() == 12);
    }
}

TEST_CASE("Soak planner: outcome from the cast", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot = Raid25();
    snapshot.Casts.push_back(Pyre(CastA));
    Plan(f, snapshot);
    std::vector<ObjectGuid> hit;
    uint64 missedId = 0;
    for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
    {
        REQUIRE(f.Orders.Ack(order->Id, BotSoakPlan::Reason::None, Now + 100));
        REQUIRE(f.Lane.Fire(order->Id, Now + 200));
        if (order->Bot == Guid(14))
            missedId = order->Id;
        else
            hit.push_back(order->Bot);
    }
    hit.push_back(Guid(2));   // a tank standing in the circle with no order

    SECTION("the cast's hit list closes every order: landed or missed")
    {
        BotSoakPlan::LandResult const result = f.Lane.Land(Echo, CastA, hit, Now + 7000);
        REQUIRE(result.Tracked);
        REQUIRE(result.Planned == 13);
        REQUIRE(result.Ordered == 13);
        REQUIRE(result.Landed == 12);
        REQUIRE(result.Missed == 1);
        REQUIRE(result.Unordered == 1);
        REQUIRE(OpenOrders(f.Lane).empty());
        REQUIRE(f.Lane.Board().Find(missedId)->State == BotSoakPlan::OrderState::Missed);
        REQUIRE(!f.Lane.Tracks(Echo, CastA));

        // A later plan does not order the landed cast again, while its caster still shows it for a tick.
        BotSoakPlan::Snapshot after = snapshot;
        after.NowMs = Now + 7050;
        after.Casts[0].RemainingMs = 0;
        Plan(f, after);
        REQUIRE(OpenOrders(f.Lane).empty());
    }

    SECTION("a cast that stops before it lands cancels its orders")
    {
        BotSoakPlan::Snapshot stopped = snapshot;
        stopped.NowMs = Now + 3000;
        stopped.Casts.clear();
        Plan(f, stopped);
        REQUIRE(OpenOrders(f.Lane).empty());
        for (BotSoakPlan::Order const& order : f.Lane.Orders())
        {
            REQUIRE(order.State == BotSoakPlan::OrderState::Cancelled);
            REQUIRE(order.Why == BotSoakPlan::Reason::CastEnded);
        }
    }

    SECTION("a cast that ends with no hit reported expires its orders")
    {
        BotSoakPlan::Snapshot ended = snapshot;
        ended.NowMs = Now + 7000 + f.Config.OutcomeMs + 1;
        ended.Casts.clear();
        Plan(f, ended);
        REQUIRE(OpenOrders(f.Lane).empty());
        for (BotSoakPlan::Order const& order : f.Lane.Orders())
        {
            REQUIRE(order.State == BotSoakPlan::OrderState::Expired);
            REQUIRE(order.Why == BotSoakPlan::Reason::NoOutcome);
        }
    }

    SECTION("a member holds one soak at a time: a second circle orders others")
    {
        BotSoakPlan::Snapshot two = snapshot;
        two.NowMs = Now + 300;
        BotSoakPlan::Cast second = Pyre(CastB);
        second.Caster = Guid(501);
        second.Marked = Guid(2);
        second.X = 1.0f;
        two.Casts[0].RemainingMs = 6700;
        two.Casts.push_back(second);
        Plan(f, two);
        std::set<ObjectGuid> onA, onB;
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            (order->Soak.CastId == CastA ? onA : onB).insert(order->Bot);
        for (ObjectGuid const& bot : onB)
            REQUIRE(!onA.contains(bot));
        REQUIRE(onB.contains(Guid(2)));
    }
}

TEST_CASE("Soak planner: a globule round itself, the fewest stacks of the rule's aura first", "[botsoak]")
{
    // An areatrigger circle: its guid is both the caster and the cast key; one soaker.
    constexpr uint32 EternalVenom = 1290336;
    ObjectGuid const Globule = Guid(800);
    Fixture f;
    BotSoakPlan::Snapshot snapshot = Raid25();
    snapshot.Members[0].X = 40.0f;      // the Raid25 tank that stands at the centre is not in this globule's circle
    BotSoakPlan::Cast globule;
    globule.Party = Raid;
    globule.Caster = Globule;
    globule.CastId = Globule;
    globule.Spell = 1289993;
    globule.Radius = 2.5f;
    globule.RuleSoakers = 1;
    globule.AtCaster = true;
    globule.RemainingMs = 10000;
    // Member 10 (2 yd) carries 4 stacks, member 11 (4 yd) 1 stack, member 12 (6 yd) none listed, the rest 2.
    for (BotSoakPlan::Member& member : snapshot.Members)
        member.AuraStacks.emplace_back(EternalVenom, member.Guid == Guid(10) ? 4u : member.Guid == Guid(11) ? 1u : 2u);
    for (BotSoakPlan::Member& member : snapshot.Members)
        if (member.Guid == Guid(12))
            member.AuraStacks.clear();

    SECTION("without prefer_low the nearest member soaks")
    {
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        REQUIRE(open[0]->Bot == Guid(10));
        REQUIRE(open[0]->Target == Globule);
    }

    SECTION("with prefer_low the member with the fewest stacks soaks, a tie to the nearer")
    {
        globule.PreferLowAura = EternalVenom;
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        REQUIRE(open[0]->Bot == Guid(12));

        // The contact closes the order; a second globule takes the next fewest (member 11), not the first soaker.
        BotSoakPlan::LandResult const result = f.Lane.Land(Globule, Globule, { Guid(12) }, Now + 2000);
        REQUIRE(result.Landed == 1);
        BotSoakPlan::Snapshot next = snapshot;
        next.NowMs = Now + 2100;
        for (BotSoakPlan::Member& member : next.Members)
            if (member.Guid == Guid(12))
                member.AuraStacks = { { EternalVenom, 3u } };
        next.Casts[0].Caster = next.Casts[0].CastId = Guid(801);
        Plan(f, next);
        std::vector<BotSoakPlan::Order const*> const second = OpenOrders(f.Lane);
        REQUIRE(second.size() == 1);
        REQUIRE(second[0]->Bot == Guid(11));
    }

    SECTION("a globule under impacts still landing waits for them while it has time")
    {
        globule.UnderImpact = true;
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).empty());
        BotSoakPlan::Snapshot later = snapshot;
        later.NowMs = Now + 1000;
        later.Casts[0].RemainingMs = 9000;
        later.Casts[0].UnderImpact = false;
        Plan(f, later);
        REQUIRE(OpenOrders(f.Lane).size() == 1);
    }

    SECTION("a globule under impacts gets its soaker once little of it is left")
    {
        globule.UnderImpact = true;
        globule.RemainingMs = int32(f.Config.ImpactHoldMs);
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 1);
    }

    SECTION("a globule nobody touched: its rupture reports no hit and misses the order")
    {
        globule.PreferLowAura = EternalVenom;
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        BotSoakPlan::LandResult const result = f.Lane.Land(Globule, Globule, {}, Now + 10000);
        REQUIRE(result.Tracked);
        REQUIRE(result.Missed == 1);
        REQUIRE(OpenOrders(f.Lane).empty());
    }
}

TEST_CASE("Soak orders neither make a bot busy nor are blocked by other kinds", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot = Raid25();
    snapshot.Casts.push_back(Pyre(CastA));
    Plan(f, snapshot);
    REQUIRE(!BotOrder::BusyForOtherKind(f.Orders, Guid(10), BotOrder::OrderKind::External));
    REQUIRE(!BotOrder::BusyForOtherKind(f.Orders, Guid(10), BotOrder::OrderKind::Dispel));
}

TEST_CASE("Soak planner: a globule soaker is picked by travel time, a tank only as the last resort", "[botsoak]")
{
    constexpr uint32 EternalVenom = 1290336;
    ObjectGuid const Globule = Guid(810);
    Fixture f;
    BotSoakPlan::Cast globule;
    globule.Party = Raid;
    globule.Caster = Globule;
    globule.CastId = Globule;
    globule.Spell = 1289993;
    globule.Radius = 2.5f;
    globule.RuleSoakers = 1;
    globule.AtCaster = true;
    globule.PreferLowAura = EternalVenom;
    globule.RemainingMs = 6000;
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };

    SECTION("a far member with no stacks is not picked over a near one that reaches it with time to spare")
    {
        BotSoakPlan::Member far = MemberAt(2, 25.4f);   // 4.5 s at 7 yd/s reaches 25.4 yd only at full speed
        BotSoakPlan::Member near = MemberAt(3, 12.0f);
        near.AuraStacks = { { EternalVenom, 3u } };
        snapshot.Members = { far, near };
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        REQUIRE(open[0]->Bot == Guid(3));
    }

    SECTION("a member that reaches it only at full speed is still taken when no other can")
    {
        snapshot.Members = { MemberAt(2, 25.4f) };
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        REQUIRE(open[0]->Bot == Guid(2));
    }

    SECTION("a tank outside the circle is not taken while another member can reach it")
    {
        BotSoakPlan::Member tank = MemberAt(2, 6.0f, true);
        tank.AuraStacks = { { EternalVenom, 0u } };
        BotSoakPlan::Member other = MemberAt(3, 15.0f);
        other.AuraStacks = { { EternalVenom, 5u } };
        snapshot.Members = { tank, other };
        for (uint32 id = 20; id < 24; ++id)      // the rest of a raid, out of reach
            snapshot.Members.push_back(MemberAt(id, 90.0f));
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        REQUIRE(open[0]->Bot == Guid(3));
    }

    SECTION("a tank is taken when no other member can reach it")
    {
        snapshot.Members = { MemberAt(2, 6.0f, true), MemberAt(3, 60.0f) };
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        REQUIRE(open[0]->Bot == Guid(2));
    }

    SECTION("a refused order goes at once to the next member that reaches it in the time left")
    {
        BotSoakPlan::Member first = MemberAt(2, 5.0f);
        first.AuraStacks = { { EternalVenom, 0u } };
        BotSoakPlan::Member second = MemberAt(3, 9.0f);
        second.AuraStacks = { { EternalVenom, 1u } };
        BotSoakPlan::Member third = MemberAt(4, 40.0f);
        snapshot.Members = { first, second, third };
        snapshot.Casts.push_back(globule);
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 1);
        BotSoakPlan::Order const* const order = OpenOrders(f.Lane)[0];
        REQUIRE(order->Bot == Guid(2));
        uint64 const refusedId = order->Id;
        f.Orders.Ack(refusedId, BotSoakPlan::Reason::Range, Now + 100);

        BotSoakPlan::Snapshot next = snapshot;
        next.NowMs = Now + 150;
        next.Casts[0].RemainingMs = 5850;
        Plan(f, next);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        REQUIRE(open[0]->Bot == Guid(3));
        REQUIRE(open[0]->Replaces == refusedId);
    }
}

TEST_CASE("Soak planner: a human who walks into the circle stands down the farthest bot still walking in", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot = Raid25();
    snapshot.Casts = { Pyre(CastA) };
    Plan(f, snapshot);
    std::vector<BotSoakPlan::Order const*> const before = OpenOrders(f.Lane);
    REQUIRE(!before.empty());
    std::size_t const planned = before.size();

    // Member 26 (34 yd out, never ordered: the farthest) is made a human and walks into the circle.
    for (BotSoakPlan::Member& member : snapshot.Members)
        if (member.Guid == Guid(26))
        {
            member.Bot = false;
            member.X = 1.0f;
        }
    // The ordered soakers have not reached the circle yet.
    float farthest = 0.0f;
    ObjectGuid farthestBot;
    for (BotSoakPlan::Order const* order : before)
        if (!order->Soak.Marked)
            for (BotSoakPlan::Member& member : snapshot.Members)
                if (member.Guid == order->Bot)
                {
                    member.X = std::max(member.X, 11.0f);
                    if (member.X >= farthest)
                    {
                        farthest = member.X;
                        farthestBot = member.Guid;
                    }
                }
    snapshot.NowMs = Now + 200;
    snapshot.Casts[0].RemainingMs = 6800;
    Plan(f, snapshot);
    std::vector<BotSoakPlan::Order const*> const after = OpenOrders(f.Lane);
    REQUIRE(after.size() == planned - 1);
    bool covered = false;
    for (BotSoakPlan::Order const& order : f.Lane.Orders())
        if (order.State == BotSoakPlan::OrderState::Cancelled && order.Why == BotSoakPlan::Reason::Covered)
        {
            covered = true;
            REQUIRE(order.Bot == farthestBot);
        }
    REQUIRE(covered);
}

TEST_CASE("Soak planner: the tank of a party clears the touch circles it reaches, the others take the rest by stacks and health", "[botsoak]")
{
    constexpr uint32 ToxicSpores = 1234846;
    ObjectGuid const Mushroom = Guid(820);
    Fixture f;
    BotSoakPlan::Cast mushroom;
    mushroom.Party = Raid;
    mushroom.Caster = Mushroom;
    mushroom.CastId = Mushroom;
    mushroom.Spell = 1234740;
    mushroom.Radius = 2.0f;
    mushroom.RuleSoakers = 1;
    mushroom.AtCaster = true;
    mushroom.PreferLowAura = ToxicSpores;
    mushroom.RemainingMs = 12000;
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    snapshot.Members = { MemberAt(2, 9.0f, true), MemberAt(3, 5.0f), MemberAt(4, 6.0f), MemberAt(5, 7.0f), MemberAt(6, 8.0f) };
    auto const soaker = [&]
    {
        snapshot.Casts = { mushroom };
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        return open[0]->Bot;
    };

    SECTION("the tank while the new stack is its eighth")
    {
        snapshot.Members[0].AuraStacks = { { ToxicSpores, 7u } };
        REQUIRE(soaker() == Guid(2));
    }
    SECTION("the nearest member once the tank carries eight")
    {
        snapshot.Members[0].AuraStacks = { { ToxicSpores, 8u } };
        REQUIRE(soaker() == Guid(3));
    }
    SECTION("the tank at half health")
    {
        snapshot.Members[0].HealthPct = 50.0f;
        REQUIRE(soaker() == Guid(2));
    }
    SECTION("the nearest member while the tank is under half health")
    {
        snapshot.Members[0].HealthPct = 49.0f;
        REQUIRE(soaker() == Guid(3));
    }
    SECTION("the tank from across the room")
    {
        snapshot.Members[0] = MemberAt(2, 35.0f, true);
        REQUIRE(soaker() == Guid(2));
    }
    SECTION("the nearest member when the tank comes too late")
    {
        snapshot.Members[0] = MemberAt(2, 35.0f, true);
        mushroom.RemainingMs = 6000;
        REQUIRE(soaker() == Guid(3));
    }
    SECTION("a healthy member with a stack before a hurt one without")
    {
        snapshot.Members[0].Alive = false;
        snapshot.Members[1].HealthPct = 50.0f;
        for (std::size_t i = 2; i < 5; ++i)
            snapshot.Members[i].AuraStacks = { { ToxicSpores, 1u } };
        REQUIRE(soaker() == Guid(4));
    }
    SECTION("a member with fewer stacks before a nearer one")
    {
        snapshot.Members[0].Alive = false;
        snapshot.Members[1].AuraStacks = { { ToxicSpores, 1u } };
        REQUIRE(soaker() == Guid(4));
    }
    SECTION("the healer before a nearer damage dealer, a damage dealer once the healer carries a stack more or is hurt")
    {
        snapshot.Members[0].Alive = false;
        snapshot.Members[4].Healer = true;
        SECTION("both clean") { REQUIRE(soaker() == Guid(6)); }
        SECTION("the healer carries two")
        {
            snapshot.Members[4].AuraStacks = { { ToxicSpores, 2u } };
            REQUIRE(soaker() == Guid(3));
        }
        SECTION("the healer is hurt")
        {
            snapshot.Members[4].HealthPct = 60.0f;
            REQUIRE(soaker() == Guid(3));
        }
    }
    SECTION("two circles on the tank's way: the nearer one now, the other kept for it two seconds, then open to all")
    {
        BotSoakPlan::Cast second = mushroom;
        second.Caster = second.CastId = Guid(821);
        second.X = -10.0f;
        snapshot.Casts = { second, mushroom };
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        REQUIRE(open[0]->Bot == Guid(2));
        REQUIRE(open[0]->Soak.CastId == Mushroom);
        for (BotSoakPlan::Cast& cast : snapshot.Casts)
        {
            cast.AgeMs = 2000;
            cast.RemainingMs = 10000;
        }
        snapshot.NowMs = Now + 500;
        Plan(f, snapshot);
        open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 2);
        REQUIRE(std::count_if(open.begin(), open.end(), [](BotSoakPlan::Order const* order) { return order->Bot == Guid(3) && order->Soak.CastId == Guid(821); }) == 1);
    }
    SECTION("a circle beyond the tank's way goes to another member at once")
    {
        BotSoakPlan::Cast second = mushroom;
        second.Caster = second.CastId = Guid(821);
        second.X = -40.0f;
        second.RemainingMs = 8000;
        snapshot.Casts = { mushroom, second };
        snapshot.Members[1] = MemberAt(3, -20.0f);
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 2);
        REQUIRE(std::any_of(open.begin(), open.end(), [](BotSoakPlan::Order const* order) { return order->Bot == Guid(3) && order->Soak.CastId == Guid(821); }));
    }
    SECTION("the nearest member with no aura rule")
    {
        mushroom.PreferLowAura = 0;
        REQUIRE(soaker() == Guid(3));
    }
}

TEST_CASE("Soak planner: the tank's way through the touch circles leaves none that ends soon", "[botsoak]")
{
    constexpr uint32 ToxicSpores = 1234846;
    auto const circle = [](uint64 low, float x, float y, int32 remainingMs)
    {
        BotSoakPlan::Cast mushroom;
        mushroom.Party = Raid;
        mushroom.Caster = Guid(low);
        mushroom.CastId = Guid(low);
        mushroom.Spell = 1234740;
        mushroom.X = x;
        mushroom.Y = y;
        mushroom.Radius = 2.0f;
        mushroom.RuleSoakers = 1;
        mushroom.AtCaster = true;
        mushroom.Standing = true;
        mushroom.PreferLowAura = ToxicSpores;
        mushroom.RemainingMs = remainingMs;
        mushroom.AgeMs = uint32(12000 - remainingMs);
        return mushroom;
    };
    Fixture f;
    BotSoakPlan::Member tank = MemberAt(2, 0.0f, true);

    // The nearest first while it reaches all of them.
    BotSoakPlan::Cast const near = circle(820, 10.0f, 0.0f, 11000);
    BotSoakPlan::Cast const behind = circle(821, -14.0f, 0.0f, 11000);
    std::vector<BotSoakPlan::TankStep> way = BotSoakPlan::TankCircles(tank, nullptr, { &near, &behind }, f.Config);
    REQUIRE(way.size() == 2);
    CHECK(way[0].Circle == &near);
    // The farther one ends too soon to come second.
    BotSoakPlan::Cast const ending = circle(822, -14.0f, 0.0f, 4500);
    way = BotSoakPlan::TankCircles(tank, nullptr, { &near, &ending }, f.Config);
    REQUIRE(way.size() == 2);
    CHECK(way[0].Circle == &ending);
    CHECK(way[1].Circle == &near);
    // One of the two only: the one that ends sooner.
    BotSoakPlan::Cast const far = circle(823, 22.0f, 0.0f, 8000);
    BotSoakPlan::Cast const sooner = circle(824, -24.0f, 0.0f, 7000);
    way = BotSoakPlan::TankCircles(tank, nullptr, { &far, &sooner }, f.Config);
    REQUIRE(way.size() == 1);
    CHECK(way[0].Circle == &sooner);

    // Everyone else is on its way to a circle of its own; of three the tank reaches two in time, and is sent to one of these.
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    snapshot.Members = { tank };
    snapshot.Members[0].X = 4262.26f;
    snapshot.Members[0].Y = -5246.60f;
    snapshot.Casts = { circle(367, 4276.49f, -5237.14f, 7230), circle(374, 4239.89f, -5257.64f, 11627), circle(375, 4267.37f, -5232.30f, 11627) };
    Plan(f, snapshot);
    std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
    REQUIRE(open.size() == 1);
    CHECK(open[0]->Soak.CastId != Guid(374));
}

TEST_CASE("Soak planner: a touch is weighed by what it leaves a member at the next hit on the whole party", "[botsoak]")
{
    constexpr uint32 Poison = 77;
    /// A member the next hit takes \a lossPct from in \a hitMs, one tick of a stack \a tickPct.
    auto const facing = [](BotSoakPlan::Member member, uint32 hitMs, float lossPct, float tickPct)
    {
        member.Hits = { { hitMs, 8000, lossPct } };
        member.HealPctPerSec = 10.0f;
        member.Touches = { { Poison, 0, 0, tickPct, 2000, 12000 } };
        return member;
    };
    BotSoakPlan::Config const config;

    SECTION("a touch over and healed before the hit takes nothing there, one still ticking takes its ticks")
    {
        BotSoakPlan::Member const member = facing(MemberAt(3, 5.0f), 16000, 150.0f, 10.0f);
        float const without = BotSoakPlan::LowestAtHit(member, Poison, std::nullopt);
        REQUIRE(without == Catch::Approx(30.0f).margin(3.0f));
        REQUIRE(BotSoakPlan::LowestAtHit(member, Poison, 1000) == Catch::Approx(without).margin(0.1f));
        REQUIRE(BotSoakPlan::TouchRisk(member, Poison, 1000, config) == Catch::Approx(0.0f).margin(0.05f));
        REQUIRE(BotSoakPlan::LowestAtHit(member, Poison, 6000) == Catch::Approx(without - 10.0f).margin(1.5f));
        REQUIRE(BotSoakPlan::LowestAtHit(member, Poison, 8000) < BotSoakPlan::LowestAtHit(member, Poison, 6000));
    }
    SECTION("a new stack makes the ones carried last anew")
    {
        BotSoakPlan::Member member = facing(MemberAt(3, 5.0f), 16000, 150.0f, 5.0f);
        float const clean = BotSoakPlan::LowestAtHit(member, Poison, 8000);
        member.Touches[0].Stacks = 2;
        member.Touches[0].LeftMs = 10000;
        REQUIRE(BotSoakPlan::LowestAtHit(member, Poison, 8000) < clean - 5.0f);
        REQUIRE(BotSoakPlan::LowestAtHit(member, Poison, std::nullopt) > clean);
    }
    SECTION("the first stack ticks as it comes on, a further one does not")
    {
        BotSoakPlan::Member member = facing(MemberAt(3, 5.0f), 1000, 100.0f, 10.0f);
        float const later = BotSoakPlan::LowestAtHit(member, Poison, 1000);
        member.Touches[0].InitialTick = true;
        REQUIRE(BotSoakPlan::LowestAtHit(member, Poison, 1000) == Catch::Approx(later - 10.0f).margin(0.1f));
        member.Touches[0].Stacks = 1;
        member.Touches[0].LeftMs = 8000;
        float const carried = BotSoakPlan::LowestAtHit(member, Poison, 1000);
        member.Touches[0].InitialTick = false;
        REQUIRE(BotSoakPlan::LowestAtHit(member, Poison, 1000) == Catch::Approx(carried).margin(0.1f));
    }
    SECTION("carried stacks weigh by what they take at the hits")
    {
        BotSoakPlan::Member member = facing(MemberAt(3, 5.0f), 4000, 150.0f, 10.0f);
        REQUIRE(BotSoakPlan::CarryRisk(member, Poison, config) == 0.0f);
        member.Touches[0].Stacks = 1;
        member.Touches[0].LeftMs = 12000;
        float const one = BotSoakPlan::CarryRisk(member, Poison, config);
        REQUIRE(one > 1.0f);
        member.Touches[0].Stacks = 2;
        REQUIRE(BotSoakPlan::CarryRisk(member, Poison, config) > one);
    }
    SECTION("no risk with no hit known, less with a defensive planned, least for the member with the most left")
    {
        BotSoakPlan::Member member = facing(MemberAt(3, 5.0f), 13000, 180.0f, 10.0f);
        float const bare = BotSoakPlan::TouchRisk(member, Poison, 4000, config);
        REQUIRE(bare > 1.0f);
        member.Hits[0].LossPct = 110.0f;
        REQUIRE(BotSoakPlan::TouchRisk(member, Poison, 4000, config) < bare / 2.0f);
        REQUIRE(BotSoakPlan::TouchRisk(facing(MemberAt(2, 5.0f, true), 13000, 80.0f, 3.0f), Poison, 4000, config) < 0.3f);
        member.Hits.clear();
        REQUIRE(BotSoakPlan::TouchRisk(member, Poison, 4000, config) == 0.0f);
    }
}

TEST_CASE("Soak planner: who touches a small party's circle ahead of a hit on the whole party", "[botsoak]")
{
    constexpr uint32 Poison = 77;
    Fixture f;
    BotSoakPlan::Cast circle;
    circle.Party = Raid;
    circle.Caster = circle.CastId = Guid(820);
    circle.Spell = 5000;
    circle.Radius = 2.0f;
    circle.RuleSoakers = 1;
    circle.AtCaster = true;
    circle.Standing = true;
    circle.PreferLowAura = Poison;
    circle.RemainingMs = 12000;
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    // The tank, the healer nearest the circle, three damage dealers of whom the last keeps the most health.
    snapshot.Members = { MemberAt(2, 20.0f, true), MemberAt(3, 6.0f, false, true), MemberAt(4, 7.0f), MemberAt(5, 8.0f), MemberAt(6, 9.0f) };
    auto const hitIn = [&](uint32 ms)
    {
        float const loss[] = { 80.0f, 190.0f, 180.0f, 180.0f, 100.0f };
        float const tick[] = { 3.0f, 10.0f, 10.0f, 10.0f, 10.0f };
        for (std::size_t i = 0; i < snapshot.Members.size(); ++i)
        {
            snapshot.Members[i].Hits = { { ms, 8000, loss[i] } };
            snapshot.Members[i].HealPctPerSec = 10.0f;
            snapshot.Members[i].Touches = { { Poison, 0, 0, tick[i], 2000, 12000 } };
        }
    };
    auto const soaker = [&]
    {
        snapshot.Casts = { circle };
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        return open[0]->Bot;
    };

    SECTION("the tank for every circle it reaches, whatever the others would lose") { hitIn(18000); REQUIRE(soaker() == Guid(2)); }
    SECTION("the tank once the touch is carried into the hit") { hitIn(10000); REQUIRE(soaker() == Guid(2)); }
    SECTION("the member it costs least walks once the throws are over, not into them")
    {
        for (BotSoakPlan::Member& member : snapshot.Members)
        {
            member.Alive = !member.Tank;
            member.Hits = { { 500, 5000, 110.0f }, { 25000, 8000, 100.0f } };
            member.HealPctPerSec = 10.0f;
            member.Touches = { { Poison, 0, 0, 10.0f, 2000, 12000, true } };
        }
        snapshot.Casts = { circle };
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).empty());
        for (BotSoakPlan::Member& member : snapshot.Members)
            member.Hits = { { 19500, 8000, 100.0f } };
        snapshot.NowMs = Now + 5500;
        circle.RemainingMs = 6500;
        soaker();
    }
    SECTION("while a burst lands nobody but the tank is sent, once it is over the cheapest member is")
    {
        snapshot.Members[0].Alive = false;
        circle.BurstMs = 4000;
        snapshot.Casts = { circle };
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).empty());
        snapshot.NowMs = Now + 4000;
        circle.BurstMs = 0;
        circle.RemainingMs = 8000;
        soaker();
    }
    SECTION("a circle that ends too soon after the burst is touched during it")
    {
        snapshot.Members[0].Alive = false;
        circle.BurstMs = 4000;
        circle.RemainingMs = 6500;
        soaker();
    }
    SECTION("each member takes more than one after the burst while there is time, no circle waits past it")
    {
        BotSoakPlan::Config const config;
        snapshot.Members[0].Alive = false;
        circle.BurstMs = 3000;
        std::vector<BotSoakPlan::Cast> circles(12, circle);
        std::vector<BotSoakPlan::Cast const*> on;
        for (std::size_t n = 0; n < circles.size(); ++n)
        {
            circles[n].Caster = circles[n].CastId = Guid(820 + n);
            on.push_back(&circles[n]);
        }
        // Four members 4 yd and more off its edge: 3000 + 571 / 0.6 + 2500 ms, and 2500 ms for each turn before.
        REQUIRE(BotSoakPlan::BurstHolds(circles[0], on, snapshot.Members, config));
        REQUIRE(BotSoakPlan::BurstHolds(circles[11], on, snapshot.Members, config));
        for (std::size_t i : { 2, 3, 4 })
            snapshot.Members[i].Alive = false;
        REQUIRE(BotSoakPlan::BurstHolds(circles[2], on, snapshot.Members, config));
        REQUIRE_FALSE(BotSoakPlan::BurstHolds(circles[3], on, snapshot.Members, config));
    }
    SECTION("a circle off the tank's way is the others', the tank's while a burst holds them")
    {
        for (BotSoakPlan::Member& member : snapshot.Members)
        {
            member.WorkX = member.X;
            member.WorkYd = member.Tank ? 2.0f : 40.0f;
        }
        SECTION("no burst")
        {
            REQUIRE(soaker() != Guid(2));
        }
        SECTION("a burst")
        {
            circle.BurstMs = 4000;
            REQUIRE(soaker() == Guid(2));
        }
    }
    SECTION("the tank gathers until the last circle on its way, a member with an order until its own")
    {
        hitIn(18000);
        BotSoakPlan::Cast second = circle;
        second.Caster = second.CastId = Guid(821);
        second.X = 10.0f;
        snapshot.Casts = { circle, second };
        std::vector<BotSoakPlan::Gathering> gathering;
        BotSoakPlan::PlanSoaks(snapshot, f.Lane, BotSoakPlan::Config(), &gathering);
        REQUIRE(gathering.size() == 1);
        REQUIRE(gathering[0].Bot == Guid(2));
        REQUIRE(gathering[0].Aura == Poison);
        REQUIRE(gathering[0].UntilMs > Now);
        f.Lane.SetGathering(gathering);
        REQUIRE(f.Lane.Gathers(Guid(2), Poison, Now));
        REQUIRE_FALSE(f.Lane.Gathers(Guid(2), Poison + 1, Now));
        REQUIRE_FALSE(f.Lane.Gathers(Guid(3), Poison, Now));
        REQUIRE_FALSE(f.Lane.Gathers(Guid(2), Poison, gathering[0].UntilMs + 1300));
    }
    SECTION("with no tank the member that keeps the most health")
    {
        hitIn(10000);
        snapshot.Members[0].Alive = false;
        REQUIRE(soaker() == Guid(6));
    }
    SECTION("the last member alive, whatever it costs: no circle is left")
    {
        hitIn(10000);
        for (std::size_t i : { 0, 2, 3, 4 })
            snapshot.Members[i].Alive = false;
        snapshot.Members[1].HealthPct = 20.0f;
        REQUIRE(soaker() == Guid(3));
    }
    SECTION("a circle that would be carried into the hit waits for the tank past two seconds, not past the time another needs")
    {
        snapshot.Members[0] = MemberAt(2, 4.0f, true);
        hitIn(10000);
        BotSoakPlan::Cast second = circle;
        second.Caster = second.CastId = Guid(821);
        second.X = 18.0f;
        snapshot.Casts = { circle, second };
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 1);
        REQUIRE(OpenOrders(f.Lane)[0]->Bot == Guid(2));
        for (BotSoakPlan::Cast& cast : snapshot.Casts)
        {
            cast.AgeMs = 3000;
            cast.RemainingMs = 9000;
        }
        snapshot.NowMs = Now + 500;
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 1);
        for (BotSoakPlan::Cast& cast : snapshot.Casts)
            cast.RemainingMs = 3500;
        snapshot.NowMs = Now + 550;
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 2);
    }
}

TEST_CASE("Soak planner: a member an immunity keeps the aura off takes the circles", "[botsoak]")
{
    constexpr uint32 Poison = 77;
    BotSoakPlan::Config const config;
    Fixture f;
    BotSoakPlan::Cast circle;
    circle.Party = Raid;
    circle.Caster = circle.CastId = Guid(820);
    circle.Spell = 5000;
    circle.Radius = 2.0f;
    circle.RuleSoakers = 1;
    circle.AtCaster = true;
    circle.Standing = true;
    circle.PreferLowAura = Poison;
    circle.RemainingMs = 12000;
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    snapshot.Members = { MemberAt(2, 9.0f, true), MemberAt(3, 6.0f, false, true), MemberAt(4, 9.0f) };
    for (BotSoakPlan::Member& member : snapshot.Members)
    {
        member.HealthPct = 60.0f;
        member.Hits = { { 10000, 8000, 150.0f } };
        member.HealPctPerSec = 10.0f;
        member.Touches = { { Poison, 0, 0, 10.0f, 2000, 12000 } };
    }
    snapshot.Casts = { circle };
    auto const soaker = [&]
    {
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 1);
        return open[0]->Bot;
    };

    SECTION("the immunity counts while it outlasts the walk")
    {
        BotSoakPlan::Member& member = snapshot.Members[2];
        REQUIRE(BotSoakPlan::TouchCost(member, circle, config) > 2.0f);
        REQUIRE(BotSoakPlan::TouchRisk(member, Poison, 1000, config) > 0.0f);
        member.ImmuneMs = 5000;
        REQUIRE(BotSoakPlan::TouchRisk(member, Poison, 1000, config) == 0.0f);
        REQUIRE(BotSoakPlan::TouchCost(member, circle, config) < 1.5f);
        member.ImmuneMs = 500;
        REQUIRE(BotSoakPlan::TouchCost(member, circle, config) > 2.0f);
        REQUIRE(BotSoakPlan::TouchRisk(member, Poison, 1000, config) > 0.0f);
    }
    SECTION("the immune member goes before a nearer one")
    {
        snapshot.Members[0].Alive = false;
        snapshot.Members[2].ImmuneMs = 6000;
        REQUIRE(soaker() == Guid(4));
    }
    SECTION("a tank under half health goes with its shell ready, not without")
    {
        snapshot.Members[0].HealthPct = 40.0f;
        SECTION("ready") { snapshot.Members[0].ShellReady = true; REQUIRE(soaker() == Guid(2)); }
        SECTION("not ready") { REQUIRE(soaker() != Guid(2)); }
    }
}

TEST_CASE("Soak lane: the time to a member's next touch circle", "[botsoak]")
{
    constexpr uint32 Poison = 77;
    Fixture f;
    REQUIRE(f.Lane.NextTouchMs(Guid(2), Raid, Now) == -1);
    f.Lane.SetFields({ { Raid, Poison, 0, Now + 21000 } });
    REQUIRE(f.Lane.NextTouchMs(Guid(2), Raid, Now) == 21000);
    REQUIRE(f.Lane.NextTouchMs(Guid(2), Guid(901), Now) == -1);
    // The circles are about to be made: the first step on one is a walk later.
    REQUIRE(f.Lane.NextTouchMs(Guid(2), Raid, Now + 20800) == 1000);
    REQUIRE(f.Lane.OpenMs(Raid, Poison, Now) == 0);
    // Circles stand, none is this member's yet.
    f.Lane.SetFields({ { Raid, Poison, Now + 4000, Now + 40000 } });
    REQUIRE(f.Lane.NextTouchMs(Guid(2), Raid, Now) == 1000);
    REQUIRE(f.Lane.OpenMs(Raid, Poison, Now) == 4000);
    REQUIRE(f.Lane.OpenMs(Raid, Poison + 1, Now) == 0);
    REQUIRE(f.Lane.OpenMs(Raid, Poison, Now + 5000) == 0);
    // It walks to its first one.
    f.Lane.SetGathering({ { Guid(2), Poison, Now + 3000, Now + 300 } });
    REQUIRE(f.Lane.NextTouchMs(Guid(2), Raid, Now) == 300);
    REQUIRE(f.Lane.NextTouchMs(Guid(2), Raid, Now + 500) == 0);
    REQUIRE(f.Lane.NextTouchMs(Guid(3), Raid, Now) == 1000);
}

TEST_CASE("Soak planner: nobody soaks a circle outside the one the whole party stands in", "[botsoak]")
{
    // Five members 2 yd apart; the boss's circle of 10 yd round (0, 0) takes all of them, a one-soaker circle lies 15 yd off.
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    for (uint64 n = 0; n < 5; ++n)
        snapshot.Members.push_back(MemberAt(1 + n, 9.0f + 2.0f * float(n), n == 0));
    BotSoakPlan::Cast eye;
    eye.Party = Raid;
    eye.Caster = Echo;
    eye.CastId = CastA;
    eye.Spell = 1;
    eye.Radius = 10.0f;
    eye.RuleSoakers = 5;
    eye.AtCaster = true;
    eye.RemainingMs = 4000;
    BotSoakPlan::Cast single = eye;
    single.Caster = Guid(800);
    single.CastId = Guid(800);
    single.Spell = 2;
    single.X = 15.0f;
    single.Radius = 5.0f;
    single.RuleSoakers = 1;
    single.Standing = true;
    single.RemainingMs = 6000;
    auto const onSingle = [](Fixture const& f)
    {
        std::size_t n = 0;
        for (BotSoakPlan::Order const& order : f.Lane.Orders())
            if (order.Spell == 2 && BotSoakPlan::IsOpen(order.State))
                ++n;
        return n;
    };

    SECTION("alone it gets its soaker")
    {
        Fixture f;
        snapshot.Casts = { single };
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 1);
        // The whole party's circle begins: the soaker is called back.
        snapshot.Casts = { single, eye };
        snapshot.NowMs = Now + 100;
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 0);
    }
    SECTION("while the whole party's circle is cast or stands, nobody goes")
    {
        Fixture f;
        snapshot.Casts = { eye, single };
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 0);
        Fixture g;
        snapshot.Casts[0].Standing = true;
        snapshot.Casts[0].RemainingMs = 8000;
        Plan(g, snapshot);
        REQUIRE(onSingle(g) == 0);
    }
    SECTION("a circle that lands in time for the walk back is soaked")
    {
        Fixture f;
        single.RemainingMs = 1500;
        snapshot.Casts = { eye, single };
        snapshot.Casts[0].RemainingMs = 5000;
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 1);
    }
    SECTION("a circle whose soaker stands inside the whole party's is soaked")
    {
        Fixture f;
        single.X = 7.0f;
        snapshot.Casts = { eye, single };
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 1);
        REQUIRE_FALSE(BotSoakPlan::KeptOut(snapshot.Casts[1], snapshot, f.Config));
    }
    SECTION("one member leaves the standing circle as late as its walk allows and comes back to it")
    {
        Fixture f;
        eye.Standing = true;
        eye.RemainingMs = 8000;
        snapshot.Casts = { eye, single };
        for (BotSoakPlan::Member& member : snapshot.Members)
            member.X = 2.0f;
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 0);
        REQUIRE(OpenOrders(f.Lane).size() == 5);
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            f.Orders.Ack(order->Id, BotOrder::Reason::None, snapshot.NowMs);

        std::optional<BotSoakPlan::SideStand> const stand = BotSoakPlan::SideStandOf(snapshot.Casts[1], snapshot, f.Config);
        REQUIRE(stand.has_value());
        REQUIRE(std::abs(stand->X - 11.0f) < 0.01f);
        REQUIRE(std::abs(stand->OutsideYd - 1.0f) < 0.01f);
        uint32 const walk = BotSoakPlan::SideWalkMs(snapshot.Members[0], *stand, f.Config);
        snapshot.NowMs = Now + 4000;
        snapshot.Casts[0].RemainingMs = 4000;
        snapshot.Casts[1].RemainingMs = int32(walk) - 50;
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 1);
        std::vector<BotSoakPlan::Order const*> open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 5);
        auto const side = std::find_if(open.begin(), open.end(), [](BotSoakPlan::Order const* order) { return order->Soak.Side; });
        REQUIRE(side != open.end());
        REQUIRE((*side)->Bot == Guid(1));               // the tank, before a damage dealer
        REQUIRE(std::abs((*side)->Soak.X - stand->X) < 0.01f);

        // The next plans change nothing; when the circle has ended the member is ordered back.
        snapshot.NowMs += 100;
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 1);
        snapshot.Members[0].X = stand->X;
        snapshot.Casts = { snapshot.Casts[0] };
        snapshot.NowMs += 3000;
        snapshot.Casts[0].RemainingMs = 900;
        Plan(f, snapshot);
        snapshot.NowMs += 100;
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 0);
        open = OpenOrders(f.Lane);
        REQUIRE(std::any_of(open.begin(), open.end(), [](BotSoakPlan::Order const* order) { return order->Bot == Guid(1) && order->Spell == 1; }));
    }
    SECTION("where both circles overlap the soaker stands in both at once")
    {
        Fixture f;
        eye.Standing = true;
        eye.RemainingMs = 8000;
        single.X = 12.5f;
        snapshot.Casts = { eye, single };
        std::optional<BotSoakPlan::SideStand> const stand = BotSoakPlan::SideStandOf(snapshot.Casts[1], snapshot, f.Config);
        REQUIRE(stand.has_value());
        REQUIRE(stand->OutsideYd == 0.0f);
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 1);
    }
    SECTION("a circle that ends inside the standing one takes a member off it, whoever holds an order")
    {
        Fixture f;
        eye.Standing = true;
        eye.RemainingMs = 8000;
        snapshot.Casts = { eye };
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 5);
        single.X = 6.0f;
        snapshot.Casts = { eye, single };
        snapshot.NowMs = Now + 100;
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 1);
        REQUIRE(OpenOrders(f.Lane).size() == 5);
    }
    SECTION("a member with an immunity takes the circle further outside than any other goes")
    {
        Fixture f;
        eye.Standing = true;
        eye.RemainingMs = 8000;
        single.X = 26.0f;
        single.RemainingMs = 2500;
        snapshot.Casts = { eye, single };
        BotSoakPlan::Member& healer = snapshot.Members[1];
        healer.Healer = true;
        healer.X = 9.0f;
        healer.SideShell = 642;
        healer.SideShellMs = 8000;
        float const outsideYd = BotSoakPlan::SideStandOf(snapshot.Casts[1], snapshot, f.Config)->OutsideYd;
        REQUIRE_FALSE(BotSoakPlan::KeptOut(snapshot.Casts[1], snapshot, f.Config));
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        auto const side = std::find_if(open.begin(), open.end(), [](BotSoakPlan::Order const* order) { return order->Soak.Side; });
        REQUIRE(side != open.end());
        REQUIRE((*side)->Bot == healer.Guid);
        REQUIRE((*side)->Soak.Shell == 642);
        REQUIRE((*side)->Soak.OutsideYd == outsideYd);
        REQUIRE((*side)->Soak.WholeX == eye.X);
        REQUIRE((*side)->Soak.WholeYd == eye.Radius);
        // It is asked a global cooldown ahead of the walk, not sooner.
        BotSoakPlan::SideStand const stand = *BotSoakPlan::SideStandOf(snapshot.Casts[1], snapshot, f.Config);
        uint32 const walkMs = BotSoakPlan::SideWalkMs(healer, stand, f.Config);
        snapshot.Casts[1].RemainingMs = int32(walkMs + f.Config.ShellLeadMs) + 1;
        Fixture early;
        Plan(early, snapshot);
        REQUIRE(onSingle(early) == 0);
        snapshot.Casts[1].RemainingMs -= 1;
        Fixture due;
        Plan(due, snapshot);
        REQUIRE(onSingle(due) == 1);
        snapshot.Casts[1].RemainingMs = 2500;
        // One that ends on the way there carries nobody.
        healer.SideShellMs = 1200;
        Fixture g;
        Plan(g, snapshot);
        REQUIRE(onSingle(g) == 0);
    }
    SECTION("a stand further outside than any member goes, or members too weak for it, leave the circle")
    {
        Fixture f;
        eye.Standing = true;
        eye.RemainingMs = 8000;
        single.X = 26.0f;
        single.RemainingMs = 2500;
        snapshot.Casts = { eye, single };
        REQUIRE(BotSoakPlan::KeptOut(snapshot.Casts[1], snapshot, f.Config));
        Plan(f, snapshot);
        REQUIRE(onSingle(f) == 0);
        Fixture g;
        snapshot.Casts[1].X = 15.0f;
        snapshot.Casts[1].RemainingMs = 1200;
        for (BotSoakPlan::Member& member : snapshot.Members)
            member.HealthPct = 30.0f;
        Plan(g, snapshot);
        REQUIRE(onSingle(g) == 0);
    }
}

TEST_CASE("Soak planner: a soaker leaves the whole party's circle only under its immunity", "[botsoak]")
{
    BotSoakPlan::Config const config;
    BotSoakPlan::ShellWay way;
    way.ToWaitYd = 3.5f;
    way.OutYd = 18.0f;
    way.OutsideYd = 15.0f;
    way.RunSpeed = 7.0f;
    way.RemainingMs = 5000;
    way.ShellMs = 8000;
    SECTION("it goes out at once when it holds until the soaker is back")
    {
        BotSoakPlan::ShellStep const step = BotSoakPlan::StepOfShell(way, config);
        REQUIRE(step.PressInMs == 0);
        REQUIRE_FALSE(step.GivesUp);
    }
    SECTION("one too short for that waits, at the latest until the soaker leaves")
    {
        way.RemainingMs = 6000;
        way.ShellMs = 8000;
        uint32 const covers = BotSoakPlan::StepOfShell(way, config).PressInMs;
        REQUIRE(covers > 0);
        REQUIRE(covers < 600);
        way.ShellMs = 5000;
        uint32 const leaves = BotSoakPlan::StepOfShell(way, config).PressInMs;
        REQUIRE(leaves > covers);
        REQUIRE(float(way.RemainingMs - int32(leaves)) >= way.OutYd / way.RunSpeed * 1000.0f + float(config.SideSpareMs));
    }
    SECTION("it stays inside when the immunity cannot come in time")
    {
        way.RemainingMs = 3700;
        way.BusyMs = 1000;
        REQUIRE_FALSE(BotSoakPlan::StepOfShell(way, config).GivesUp);
        way.BusyMs = 1300;
        REQUIRE(BotSoakPlan::StepOfShell(way, config).GivesUp);
        way.BusyMs = 0;
        way.Ready = false;
        REQUIRE(BotSoakPlan::StepOfShell(way, config).GivesUp);
    }
    SECTION("it waits inside the edge, on the side of its stand")
    {
        auto const [x, y] = BotSoakPlan::ShellWait(10.0f, 20.0f, 10.0f, 10.0f, 45.0f, config);
        REQUIRE(x == 10.0f);
        REQUIRE(std::abs(y - (30.0f - config.ShellWaitInsetYd)) < 0.01f);
    }
    SECTION("a cast that ends before the immunity goes out is free")
    {
        REQUIRE(BotSoakPlan::HoldsOver(0, 1500, 0));
        REQUIRE(BotSoakPlan::HoldsOver(1499, 1500, 0));
        REQUIRE(BotSoakPlan::HoldsOver(1600, 1500, 2000));
        REQUIRE_FALSE(BotSoakPlan::HoldsOver(1500, 1500, 0));
        REQUIRE_FALSE(BotSoakPlan::HoldsOver(0, 0, 0));
    }
}

TEST_CASE("Soak planner: a circle for the whole party", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    snapshot.Members = { MemberAt(1, 4.0f, true), MemberAt(2, 36.0f, false, true), MemberAt(3, 20.0f), MemberAt(4, 5.0f), MemberAt(5, 13.0f) };
    BotSoakPlan::Cast eye = Pyre(CastA);
    eye.Marked.Clear();
    eye.AtCaster = true;
    eye.RuleSoakers = 5;
    eye.Projected = true;

    REQUIRE(BotSoakPlan::WholeParty(eye, 5));
    BotSoakPlan::Cast few = eye;
    few.RuleSoakers = 2;
    REQUIRE_FALSE(BotSoakPlan::WholeParty(few, 5));

    SECTION("each member is ordered as late as its walk allows, the farthest first")
    {
        uint32 const farWalk = BotSoakPlan::WalkInMs(snapshot.Members[1], eye, f.Config);
        REQUIRE(farWalk > BotSoakPlan::WalkInMs(snapshot.Members[2], eye, f.Config));

        eye.RemainingMs = int32(farWalk + f.Config.WholeSlackMs) + 500;
        snapshot.Casts = { eye };
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).empty());

        snapshot.Casts[0].RemainingMs -= 600;
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 1);
        REQUIRE(OpenOrders(f.Lane)[0]->Bot == Guid(2));
    }

    SECTION("the tank inside is ordered too once the circle counts")
    {
        eye.Projected = false;
        eye.Standing = true;
        snapshot.Casts = { eye };
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(std::any_of(open.begin(), open.end(), [](BotSoakPlan::Order const* order) { return order->Bot == Guid(1); }));
        REQUIRE(open.size() == 5);
    }
}

TEST_CASE("Soak planner: a coming cast keeps its key while its time moves little", "[botsoak]")
{
    Fixture f;
    REQUIRE(f.Lane.ProjectionKey(Echo, HungeringPyre, Now + 8000, CastA) == CastA);
    REQUIRE(f.Lane.ProjectionKey(Echo, HungeringPyre, Now + 9000, CastB) == CastA);
    REQUIRE(f.Lane.ProjectionKey(Echo, HungeringPyre, Now + 40000, CastB) == CastB);
    f.Lane.EndProjection(Echo, HungeringPyre);
    REQUIRE(f.Lane.ProjectionKey(Echo, HungeringPyre, Now + 40000, CastA) == CastA);
}

TEST_CASE("Soak planner: a soaker waits for the circle's end with an area that strikes later", "[botsoak]")
{
    REQUIRE(BotSoakPlan::StrikesPast(1000, 1800, 4.0f, 7.0f));
    REQUIRE_FALSE(BotSoakPlan::StrikesPast(1000, 1500, 4.0f, 7.0f));
    REQUIRE(BotSoakPlan::StrikesPast(1000, 1500, 1.0f, 7.0f));
    REQUIRE_FALSE(BotSoakPlan::StrikesPast(1000, 900, 0.0f, 7.0f));
}

TEST_CASE("Soak planner: a small party's circle goes to the member it keeps least from its work", "[botsoak]")
{
    constexpr uint32 Poison = 77;
    Fixture f;
    /// A member at (x, 0) that fights a boss at (0, 0).
    auto const at = [](uint64 low, float x, bool stands, bool tank = false, bool healer = false)
    {
        BotSoakPlan::Member member = MemberAt(low, x, tank, healer);
        member.WorkYd = stands ? 30.0f : 8.0f;
        member.WorkStands = stands;
        return member;
    };
    auto const circle = [](uint64 low, float x)
    {
        BotSoakPlan::Cast cast;
        cast.Party = Raid;
        cast.Caster = cast.CastId = Guid(low);
        cast.Spell = 5000;
        cast.Radius = 2.0f;
        cast.RuleSoakers = 1;
        cast.AtCaster = true;
        cast.Standing = true;
        cast.PreferLowAura = Poison;
        cast.RemainingMs = 12000;
        cast.X = x;
        return cast;
    };
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    auto const soakerOf = [&](uint64 low)
    {
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            if (order->Soak.CastId == Guid(low))
                return order->Bot;
        return ObjectGuid();
    };

    SECTION("the seconds from work: none in reach, the way out and back outside it, the walk for one that stands to cast")
    {
        BotSoakPlan::Member const melee = at(3, 5.0f, false);
        REQUIRE(BotSoakPlan::AwaySec(melee, circle(820, 9.0f)) == 0.0f);
        REQUIRE(BotSoakPlan::AwaySec(melee, circle(820, 24.0f)) == Catch::Approx(4.0f));
        BotSoakPlan::Member const ranged = at(4, 5.0f, true);
        REQUIRE(BotSoakPlan::AwaySec(ranged, circle(820, 21.0f)) == Catch::Approx(2.0f));
        // Out of reach already, the way back is none of the circle's.
        REQUIRE(BotSoakPlan::AwaySec(at(5, 22.0f, false), circle(820, 9.0f)) == 0.0f);
        REQUIRE(BotSoakPlan::AwaySec(MemberAt(6, 50.0f), circle(820, 9.0f)) == 0.0f);
    }
    SECTION("a far circle goes to the healer, not to the tank or a melee dealer nearer to it")
    {
        snapshot.Members = { at(2, 6.0f, false, true), at(3, 5.0f, false), at(4, 0.0f, true, false, true) };
        snapshot.Casts = { circle(820, 24.0f) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(820) == Guid(4));
    }
    SECTION("a circle in the tank's reach stays the tank's")
    {
        snapshot.Members = { at(2, 6.0f, false, true), at(3, 5.0f, false), at(4, 0.0f, true, false, true) };
        snapshot.Casts = { circle(820, 9.0f) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(820) == Guid(2));
    }
    SECTION("the tank takes a far one when nobody else is free for it")
    {
        snapshot.Members = { at(2, 6.0f, false, true), at(3, 90.0f, false) };
        snapshot.Casts = { circle(820, 24.0f) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(820) == Guid(2));
    }
    SECTION("the healer's next circle waits for it while a melee dealer could still come, then goes to that one")
    {
        snapshot.Members = { at(3, 5.0f, false), at(4, 0.0f, true, false, true) };
        snapshot.Casts = { circle(820, 20.0f) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(820) == Guid(4));
        snapshot.NowMs = Now + 100;
        snapshot.Casts.push_back(circle(821, 26.0f));
        Plan(f, snapshot);
        REQUIRE(soakerOf(821).IsEmpty());
        snapshot.NowMs = Now + 200;
        snapshot.Casts[1].RemainingMs = 5000;
        Plan(f, snapshot);
        REQUIRE(soakerOf(821) == Guid(3));
    }
}

TEST_CASE("Soak planner: a member of the whole party's circle stands out of the ground areas under it", "[botsoak]")
{
    // The storm's eye (8.5 yd of it stood in) round the boss, burning ground right under the boss.
    std::vector<BotSoakPlan::GroundArea> const under{ { 0.0f, 0.0f, 7.0f } };
    auto const dist = [](std::pair<float, float> spot, float x, float y) { return std::hypot(spot.first - x, spot.second - y); };

    // A member in it walks once to the nearest spot of the circle out of it.
    auto const spot = BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, under, {}, { 2.0f, 0.0f }, {});
    REQUIRE(spot.has_value());
    REQUIRE(dist(*spot, 0.0f, 0.0f) > 7.0f);
    REQUIRE(dist(*spot, 0.0f, 0.0f) <= 8.5f);
    REQUIRE(dist(*spot, 2.0f, 0.0f) < 6.0f);
    // On the way the spot is kept, and once it stands clear it stays where it is.
    auto const held = BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, under, {}, { 4.0f, 1.0f }, spot);
    REQUIRE((held == spot));
    std::pair<float, float> const clear{ 0.0f, 7.9f };
    REQUIRE((BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, under, {}, clear, spot) == clear));
    // Pushed past the circle's edge it walks back in, clear of it.
    auto const back = BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, under, {}, { 9.6f, 0.0f }, {});
    REQUIRE(back.has_value());
    REQUIRE(dist(*back, 0.0f, 0.0f) > 7.0f);
    REQUIRE(dist(*back, 0.0f, 0.0f) <= 8.5f);

    // Ground that covers the whole circle: no spot is better, the member stays and casts on.
    std::vector<BotSoakPlan::GroundArea> const everywhere{ { 0.0f, 0.0f, 20.0f } };
    std::pair<float, float> const here{ 3.0f, 2.0f };
    REQUIRE((BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, everywhere, {}, here, {}) == here));
    // Two areas over one: it goes where only the one lies, never out of the circle.
    std::vector<BotSoakPlan::GroundArea> const two{ { 0.0f, 0.0f, 20.0f }, { 3.0f, 0.0f, 5.0f } };
    auto const least = BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, two, {}, { 3.0f, 0.0f }, {});
    REQUIRE(least.has_value());
    REQUIRE(dist(*least, 3.0f, 0.0f) > 5.0f);
    REQUIRE(dist(*least, 0.0f, 0.0f) <= 8.5f);

    // Ground beside the circle asks nothing.
    REQUIRE_FALSE(BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, { { 30.0f, 0.0f, 7.0f } }, {}, { 1.0f, 0.0f }, {}).has_value());
    REQUIRE_FALSE(BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, {}, {}, { 1.0f, 0.0f }, {}).has_value());
}

TEST_CASE("Soak planner: a member of the whole party's circle stands in ground that keeps the storm's pushes off", "[botsoak]")
{
    auto const dist = [](std::pair<float, float> spot, float x, float y) { return std::hypot(spot.first - x, spot.second - y); };
    // A Snowdrift (4 yd) 5 yd from the boss, in the storm's eye.
    std::vector<BotSoakPlan::GroundArea> const drift{ { 5.0f, 0.0f, 4.0f } };

    // A member in it stays where it is and fights on, right at its edge too, and wherever it stood before.
    for (std::pair<float, float> const inside : { std::pair{ 5.0f, 0.0f }, std::pair{ 1.2f, 0.0f }, std::pair{ 5.0f, 3.9f }, std::pair{ 8.4f, 0.5f } })
        REQUIRE((BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, {}, drift, inside, std::pair{ 4.0f, 0.0f }) == inside));

    // One beside it walks to its nearest part, once.
    std::pair<float, float> const beside{ -3.0f, 0.0f };
    auto const spot = BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, {}, drift, beside, {});
    REQUIRE(spot.has_value());
    // Its walk ends up to a yard short of the spot: the spot lies well inside the drift, not on its edge.
    REQUIRE(dist(*spot, 5.0f, 0.0f) <= 2.51f);
    REQUIRE(dist(*spot, beside.first, beside.second) < 6.2f);
    REQUIRE((BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, {}, drift, { -1.0f, 0.5f }, spot) == spot));

    // A drift that lies over the eye's edge is entered inside the eye; a member in it but out of the eye comes in.
    std::vector<BotSoakPlan::GroundArea> const edge{ { 10.0f, 0.0f, 4.0f } };
    auto const in = BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, {}, edge, { 11.0f, 0.0f }, {});
    REQUIRE(in.has_value());
    REQUIRE(dist(*in, 0.0f, 0.0f) <= 8.51f);
    REQUIRE(dist(*in, 10.0f, 0.0f) <= 3.5f);

    // One out of the eye's reach asks nothing.
    REQUIRE_FALSE(BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, {}, { { 13.0f, 0.0f, 4.0f } }, { 1.0f, 0.0f }, {}).has_value());

    // Ground that hurts over half of the drift: the member stands in the other half; over all of it, out of both.
    std::vector<BotSoakPlan::GroundArea> const fire{ { 5.0f, 4.0f, 4.0f } };
    auto const half = BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, fire, drift, { 5.0f, 1.0f }, {});
    REQUIRE(half.has_value());
    REQUIRE(dist(*half, 5.0f, 4.0f) > 4.0f);
    REQUIRE(dist(*half, 5.0f, 0.0f) <= 3.5f);
    auto const none = BotSoakPlan::CircleStand(0.0f, 0.0f, 8.5f, { { 5.0f, 0.0f, 6.0f } }, drift, { 5.0f, 0.0f }, {});
    REQUIRE(none.has_value());
    REQUIRE(dist(*none, 5.0f, 0.0f) > 6.0f);
}

TEST_CASE("Soak planner: beside what strikes at a touch a member stands near the circle's centre", "[botsoak]")
{
    auto const dist = [](std::pair<float, float> spot, float x, float y) { return std::hypot(spot.first - x, spot.second - y); };
    // A touch throws out of the circle and each push carries a member over a yard outwards.
    std::vector<BotSoakPlan::GroundArea> const touch{ { 5.0f, 3.0f, 4.5f } };
    auto const stand = [&](std::pair<float, float> member) { return BotSoakPlan::CircleStandNear(0.0f, 0.0f, 8.5f, 6.4f, touch, {}, member, {}); };
    for (std::pair<float, float> const member : { std::pair{ 4.0f, 3.0f }, std::pair{ -8.3f, 0.0f }, std::pair{ 1.0f, -8.4f }, std::pair{ 9.6f, 0.0f } })
    {
        CAPTURE(member.first, member.second);
        auto const spot = stand(member);
        REQUIRE(spot.has_value());
        CHECK(dist(*spot, 0.0f, 0.0f) <= 6.4f + 0.01f);
        CHECK(dist(*spot, 5.0f, 3.0f) > 4.5f);
        // Once there it stays.
        CHECK((stand(*spot) == spot));
    }
    // With no clear spot near the centre it takes one nearer the edge.
    std::vector<BotSoakPlan::GroundArea> const middle{ { 0.0f, 0.0f, 7.0f } };
    auto const edge = BotSoakPlan::CircleStandNear(0.0f, 0.0f, 8.5f, 6.4f, middle, {}, { 1.0f, 0.0f }, {});
    REQUIRE(edge.has_value());
    CHECK(dist(*edge, 0.0f, 0.0f) > 7.0f);
    CHECK(dist(*edge, 0.0f, 0.0f) <= 8.5f);
}

TEST_CASE("Soak planner: a lone soaker stands in its circle out of a tornado's touch", "[botsoak]")
{
    auto const dist = [](std::pair<float, float> spot, float x, float y) { return std::hypot(spot.first - x, spot.second - y); };
    // A Rimeshatter circle, a tornado 5.9 yd south-east of its centre (it strikes at 4 yd, the area is a yard wider) and the soaker east of both.
    constexpr float CentreX = 4571.8f, CentreY = -5187.0f, TornadoX = 4576.7f, TornadoY = -5190.5f;
    std::vector<BotSoakPlan::GroundArea> const tornado{ { TornadoX, TornadoY, 5.0f } };
    std::pair<float, float> const soaker{ 4580.6f, -5187.0f };
    auto const spot = BotSoakPlan::ClearOfTouch(CentreX, CentreY, 4.5f, tornado, 1.0f, soaker, {});
    REQUIRE(spot.has_value());
    REQUIRE(dist(*spot, CentreX, CentreY) <= 4.51f);
    REQUIRE(dist(*spot, TornadoX, TornadoY) > 5.0f);
    // The way there stays out of the tornado, which the straight way does not.
    std::vector<BotGroundWalk::Disk> const ground{ { TornadoX, TornadoY, 5.0f } };
    BotGroundWalk::Step const leg = BotGroundWalk::NextStep(soaker.first, soaker.second, spot->first, spot->second, ground);
    REQUIRE(leg.InsideYd < 1.0f);
    // In the circle and clear it stays, whatever spot it was walking to.
    std::pair<float, float> const inside{ 4569.0f, -5185.0f };
    REQUIRE((BotSoakPlan::ClearOfTouch(CentreX, CentreY, 4.5f, tornado, 1.0f, inside, spot) == inside));
    REQUIRE((BotSoakPlan::ClearOfTouch(CentreX, CentreY, 4.5f, tornado, 1.0f, { 4577.0f, -5184.0f }, spot) == spot));

    // Nearer, no spot keeps the margin: one just out of the strike is taken.
    std::vector<BotSoakPlan::GroundArea> const near{ { 0.3f, 0.0f, 5.0f } };
    auto const tight = BotSoakPlan::ClearOfTouch(0.0f, 0.0f, 4.5f, near, 1.0f, { 8.0f, 0.0f }, {});
    REQUIRE(tight.has_value());
    REQUIRE(dist(*tight, 0.3f, 0.0f) > 4.5f);
    REQUIRE(dist(*tight, 0.0f, 0.0f) <= 4.51f);
    // Tornadoes on every side leave no such spot, and one out of the circle's reach asks for none: the walk to the centre stays.
    std::vector<BotSoakPlan::GroundArea> const round{ { 3.0f, 0.0f, 5.0f }, { -3.0f, 0.0f, 5.0f }, { 0.0f, 3.0f, 5.0f }, { 0.0f, -3.0f, 5.0f } };
    REQUIRE_FALSE(BotSoakPlan::ClearOfTouch(0.0f, 0.0f, 4.5f, round, 1.0f, { 8.0f, 0.0f }, {}).has_value());
    REQUIRE_FALSE(BotSoakPlan::ClearOfTouch(0.0f, 0.0f, 4.5f, { { 12.0f, 0.0f, 5.0f } }, 1.0f, { 8.0f, 0.0f }, {}).has_value());
    // `Covered` is what refuses a kick whose walk ends in the touch.
    REQUIRE(BotGroundWalk::Covered(4574.0f, -5188.0f, ground));
    REQUIRE_FALSE(BotGroundWalk::Covered(spot->first, spot->second, ground));
}

TEST_CASE("Soak planner: a circle one member stands in goes to the healer, the next one to the tank", "[botsoak]")
{
    Fixture f;
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    // The damage dealers stand nearest.
    snapshot.Members = { MemberAt(1, 8.0f, true), MemberAt(2, 11.0f, false, true), MemberAt(3, 1.0f), MemberAt(4, 6.0f), MemberAt(5, 7.0f) };
    auto const circle = [](uint64 low)
    {
        BotSoakPlan::Cast cast;
        cast.Party = Raid;
        cast.Caster = cast.CastId = Guid(low);
        cast.Spell = 6000;
        cast.Radius = 5.0f;
        cast.RuleSoakers = 1;
        cast.AtCaster = true;
        cast.Standing = true;
        cast.RemainingMs = 6000;
        return cast;
    };
    auto const soakerOf = [&](uint64 low)
    {
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            if (order->Soak.CastId == Guid(low))
                return order->Bot;
        return ObjectGuid();
    };

    SECTION("in turn")
    {
        snapshot.Casts = { circle(820) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(820) == Guid(2));
        snapshot.NowMs += 100;
        snapshot.Casts.push_back(circle(821));
        Plan(f, snapshot);
        REQUIRE(soakerOf(820) == Guid(2));
        REQUIRE(soakerOf(821) == Guid(1));
    }
    SECTION("the tank after the healer's has ended, too, and the healer first again a minute on")
    {
        snapshot.Casts = { circle(820) };
        Plan(f, snapshot);
        for (BotSoakPlan::Order const* order : OpenOrders(f.Lane))
            f.Orders.Ack(order->Id, BotOrder::Reason::None, snapshot.NowMs);
        f.Lane.Land(Guid(820), Guid(820), { Guid(2) }, Now + 6000);
        snapshot.NowMs = Now + 8000;
        snapshot.Casts = { circle(821) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(821) == Guid(1));
        f.Lane.Land(Guid(821), Guid(821), { Guid(1) }, Now + 14000);
        snapshot.NowMs = Now + 66000;
        snapshot.Casts = { circle(822) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(822) == Guid(2));
    }
    SECTION("a healer and a tank too weak leave it to the nearest damage dealer")
    {
        snapshot.Members[0].HealthPct = 40.0f;
        snapshot.Members[1].HealthPct = 40.0f;
        snapshot.Members[2].X = 6.5f;
        snapshot.Casts = { circle(820) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(820) == Guid(4));
    }
    SECTION("the tank does not leave its place for a far one")
    {
        snapshot.Members[0].X = 20.0f;
        snapshot.Members[1].Alive = false;
        snapshot.Members[2].X = 6.5f;
        snapshot.Casts = { circle(820) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(820) == Guid(4));
    }
    SECTION("a raid's circle goes to the nearest")
    {
        for (uint64 n = 6; n < 12; ++n)
            snapshot.Members.push_back(MemberAt(n, 9.0f));
        snapshot.Members[2].X = 6.5f;
        snapshot.Casts = { circle(820) };
        Plan(f, snapshot);
        REQUIRE(soakerOf(820) == Guid(4));
    }
}

TEST_CASE("BotSoakPlanner: the way to a circle costs the tank little while the boss casts", "[bots][soak]")
{
    BotSoakPlan::Config const config;
    BotSoakPlan::Cast circle;
    circle.X = 25.0f;
    circle.Radius = 3.0f;
    BotSoakPlan::Member tank;
    tank.Tank = true;
    tank.WorkYd = 5.0f;
    float const struck = BotSoakPlan::AwayCostOf(tank, circle, config);
    REQUIRE(struck > 2.0f);
    // A boss that casts strikes nobody and does not follow it.
    tank.BossCasts = true;
    REQUIRE(BotSoakPlan::AwayCostOf(tank, circle, config) < 0.2f * struck);
    // For a melee damage dealer nothing changes: its strikes are what it loses.
    tank.Tank = false;
    REQUIRE(BotSoakPlan::AwayCostOf(tank, circle, config) == struck);
}

TEST_CASE("Soak planner: a circle nobody is ordered into has a reason", "[botsoak]")
{
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    for (uint64 i = 1; i <= 5; ++i)
        snapshot.Members.push_back(MemberAt(i, 2.0f, i == 1, i == 2));
    BotSoakPlan::Cast eye;
    eye.Party = Raid;
    eye.Caster = Guid(600);
    eye.CastId = Guid(601);
    eye.Spell = 1;
    eye.Radius = 10.0f;
    eye.RuleSoakers = 5;
    eye.AtCaster = true;
    eye.Standing = true;
    eye.RemainingMs = 8000;
    BotSoakPlan::Cast single = eye;
    single.Caster = Guid(602);
    single.CastId = Guid(603);
    single.Spell = 2;
    single.Radius = 5.0f;
    single.RuleSoakers = 1;
    single.X = 15.0f;
    single.RemainingMs = 6000;

    Fixture f;
    auto const plan = [&]
    {
        std::vector<BotSoakPlan::Unasked> unasked;
        f.Lane.Sweep(snapshot, f.Config);
        std::vector<BotSoakPlan::Order> orders = BotSoakPlan::PlanSoaks(snapshot, f.Lane, f.Config, nullptr, &unasked);
        f.Lane.Commit(snapshot, std::move(orders));
        return f.Lane.NoteUnasked(unasked);
    };
    auto const landed = [&] { return f.Lane.Land(single.Caster, single.CastId, {}, snapshot.NowMs).Unasked; };

    SECTION("its soaker sets out later, told once, and forgotten with the order")
    {
        snapshot.Casts = { eye, single };
        std::vector<BotSoakPlan::Unasked> const fresh = plan();
        REQUIRE(fresh.size() == 1);
        REQUIRE(fresh.front().Why == "waits");
        snapshot.NowMs += 100;
        REQUIRE(plan().empty());
        snapshot.Casts[1].RemainingMs = 2000;
        REQUIRE(plan().empty());
        REQUIRE(landed().empty());
    }
    SECTION("it lies further outside than anybody goes")
    {
        single.X = 30.0f;
        snapshot.Casts = { eye, single };
        REQUIRE(plan().front().Why == "far");
        REQUIRE(landed() == "far");
    }
    SECTION("what keeps each member is named")
    {
        for (BotSoakPlan::Member& member : snapshot.Members)
            member.HealthPct = 30.0f;
        snapshot.Members[4].CanMove = false;
        snapshot.Casts = { eye, single };
        REQUIRE(plan().front().Why == "nobody: M1 health, M2 health, M3 health, M4 health, M5 held");
    }
    SECTION("without the whole party's circle nobody may reach it")
    {
        single.X = 90.0f;
        snapshot.Casts = { single };
        REQUIRE(plan().front().Why == "nobody: M1 walk, M2 walk, M3 walk, M4 walk, M5 walk");
    }
}

TEST_CASE("Soak planner: the next member sets out while the first can still fail", "[botsoak]")
{
    BotSoakPlan::Config const config;
    // The first has 0.6 s to spare after its walk, the next has to go now or never.
    REQUIRE(BotSoakPlan::SecondGoes(5990, 4600, 4300, config));
    // The first is as good as there.
    REQUIRE_FALSE(BotSoakPlan::SecondGoes(5990, 2000, 4300, config));
    // The next can wait, or is too late already.
    REQUIRE_FALSE(BotSoakPlan::SecondGoes(5990, 4600, 2000, config));
    REQUIRE_FALSE(BotSoakPlan::SecondGoes(5990, 4600, 4600, config));

    // A circle for one, 6 s; member 2 walks 23 yd to it, member 3 stands 36 yd off, the tank beside them.
    BotSoakPlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    snapshot.Members = { MemberAt(1, 40.0f, true), MemberAt(2, 23.0f), MemberAt(3, 36.0f) };
    BotSoakPlan::Cast circle;
    circle.Party = Raid;
    circle.Caster = circle.CastId = CastA;
    circle.Spell = 2;
    circle.Radius = 5.0f;
    circle.RuleSoakers = 1;
    circle.AtCaster = true;
    circle.Standing = true;
    circle.RemainingMs = 5990;
    Fixture f;

    SECTION("the first has a long way round: both go, and the one that is there first keeps the circle")
    {
        circle.Ways = { { Guid(2), 29.0f } };
        snapshot.Casts = { circle };
        Plan(f, snapshot);
        std::vector<BotSoakPlan::Order const*> const open = OpenOrders(f.Lane);
        REQUIRE(open.size() == 2);
        REQUIRE(open[0]->Bot == Guid(2));
        REQUIRE_FALSE(open[0]->Soak.Second);
        REQUIRE(open[1]->Bot == Guid(3));
        REQUIRE(open[1]->Soak.Second);
        f.Orders.Ack(open[1]->Id, BotOrder::Reason::None, Now + 50);
        f.Orders.Ack(open[0]->Id, BotOrder::Reason::Range, Now + 50);
        snapshot.NowMs = Now + 100;
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 1);
        REQUIRE(OpenOrders(f.Lane).front()->Bot == Guid(3));
    }
    SECTION("the first arrives: the second is let go")
    {
        circle.Ways = { { Guid(2), 29.0f } };
        snapshot.Casts = { circle };
        Plan(f, snapshot);
        uint64 const first = OpenOrders(f.Lane).front()->Id;
        f.Orders.Ack(first, BotOrder::Reason::None, Now + 50);
        f.Lane.Fire(first, Now + 100);
        snapshot.NowMs = Now + 200;
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 1);
        REQUIRE(OpenOrders(f.Lane).front()->Bot == Guid(2));
    }
    SECTION("a free way with time to spare asks one member")
    {
        snapshot.Members[1].X = 12.0f;
        snapshot.Casts = { circle };
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).size() == 1);
    }
    SECTION("the member with the shorter walk is asked, not the one that stands nearer")
    {
        snapshot.Members[2].X = 26.0f;
        circle.Ways = { { Guid(2), 40.0f } };
        snapshot.Casts = { circle };
        Plan(f, snapshot);
        REQUIRE(OpenOrders(f.Lane).front()->Bot == Guid(3));
    }
}

TEST_CASE("Soak planner: a member of the party's circle at the rim stands on the floor's side", "[botsoak]")
{
    // The circle's centre lies 27 yd from the floor's, whose rim (less the pushes) is at 27.
    std::optional<BotSoakPlan::GroundArea> const floor = BotSoakPlan::GroundArea{ 0.0f, 0.0f, 27.0f };
    auto const spot = BotSoakPlan::CircleStandNear(26.0f, 0.0f, 8.5f, 8.5f, {}, {}, { 31.0f, 0.0f }, {}, floor);
    REQUIRE(spot.has_value());
    CHECK(std::hypot(spot->first, spot->second) <= 27.0f);
    CHECK(std::hypot(spot->first - 26.0f, spot->second) <= 8.5f);
    // Once on the floor it stays, and a circle wholly on it asks nobody to move.
    CHECK((BotSoakPlan::CircleStandNear(26.0f, 0.0f, 8.5f, 8.5f, {}, {}, { 22.0f, 2.0f }, {}, floor) == std::pair{ 22.0f, 2.0f }));
    CHECK_FALSE(BotSoakPlan::CircleStandNear(10.0f, 0.0f, 8.5f, 8.5f, {}, {}, { 15.0f, 0.0f }, {}, floor).has_value());
    // A clear spot off the floor is no better than one in an area on it.
    std::vector<BotSoakPlan::GroundArea> const area{ { 22.0f, 0.0f, 3.0f } };
    auto const dry = BotSoakPlan::CircleStandNear(26.0f, 0.0f, 8.5f, 8.5f, area, {}, { 31.0f, 0.0f }, {}, floor);
    REQUIRE(dry.has_value());
    CHECK(std::hypot(dry->first, dry->second) <= 27.0f);
    CHECK(std::hypot(dry->first - 22.0f, dry->second) > 3.0f);
}
