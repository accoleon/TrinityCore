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
