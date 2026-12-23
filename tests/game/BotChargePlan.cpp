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

#include "BotChargePlan.h"
#include <algorithm>
#include <cmath>
#include <map>

using namespace BotChargePlan;

namespace
{
    ObjectGuid GuidOf(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    BotHazard::CreatureChargeRow const& Row()
    {
        static BotHazard::CreatureChargeRow const row = []
        {
            BotHazard::CreatureChargeRow r;
            r.InterceptRange = 3.5f;
            r.TargetReach = 4.0f;
            return r;
        }();
        return row;
    }

    /// Runners at 14 yd/s toward (0, 0), one a second, from \a bearings (degrees) 22 yd out; the first \a running of them run.
    std::vector<Runner> RunnersAt(std::vector<float> const& bearings, uint32 running)
    {
        std::vector<Runner> runners;
        for (uint32 i = 0; i < bearings.size(); ++i)
        {
            Runner runner;
            runner.Guid = GuidOf(100 + i);
            runner.Row = &Row();
            runner.X = std::cos(bearings[i] * float(M_PI) / 180.0f) * 22.0f;
            runner.Y = std::sin(bearings[i] * float(M_PI) / 180.0f) * 22.0f;
            runner.Speed = 14.0f;
            runner.Reach = 3.5f;
            runner.Running = i < running;
            runner.StartsInSec = i < running ? 0.0f : float(i - running) + 0.5f;
            runners.push_back(runner);
        }
        return runners;
    }

    Member MemberAt(uint64 low, float x, float y, float health, float loss)
    {
        Member member;
        member.Guid = GuidOf(low);
        member.X = x;
        member.Y = y;
        member.Speed = 7.0f;
        member.Health = health;
        member.HitLoss = loss;
        return member;
    }

    /// The tank beside the target and four others behind it.
    std::vector<Member> Party(float tankHealth, float tankLoss, float loss)
    {
        std::vector<Member> party{ MemberAt(1, 1.0f, 0.0f, tankHealth, tankLoss) };
        party.front().First = true;
        for (uint64 i = 0; i < 4; ++i)
            party.push_back(MemberAt(2 + i, -4.0f, float(i) * 2.0f - 3.0f, 1.0f, loss));
        return party;
    }

    std::map<ObjectGuid, uint32> CountOf(Plan const& plan)
    {
        std::map<ObjectGuid, uint32> count;
        for (Share const& share : plan.Shares)
            ++count[share.Member];
        return count;
    }

    Order const* OrderOf(Plan const& plan, uint64 low)
    {
        auto const order = std::find_if(plan.Orders.begin(), plan.Orders.end(), [low](Order const& o) { return o.Member == GuidOf(low); });
        return order == plan.Orders.end() ? nullptr : &*order;
    }

    std::vector<float> const FIELD = { 0, 40, -30, 70, 20, -60, 90, 10, 50, -20, 30, 80 };
}

TEST_CASE("Charge plan: the tank beside the target takes every one its health bears", "[botchargeplan]")
{
    Plan const plan = PlanCharges(RunnersAt(FIELD, 1), Party(1.0f, 0.04f, 0.4f), {});
    REQUIRE(plan.Shares.size() == FIELD.size());
    CHECK(CountOf(plan)[GuidOf(1)] == FIELD.size());
    Order const* const tank = OrderOf(plan, 1);
    REQUIRE(tank);
    CHECK(tank->What == Duty::Take);
    CHECK_FALSE(tank->Late);
    CHECK(tank->TargetYd <= Row().TargetReach);
}

TEST_CASE("Charge plan: what the tank cannot bear is spread over the others, each on a path of its own", "[botchargeplan]")
{
    Plan const plan = PlanCharges(RunnersAt(FIELD, 1), Party(1.0f, 0.15f, 0.4f), {});
    REQUIRE(plan.Shares.size() == FIELD.size());
    std::map<ObjectGuid, uint32> count = CountOf(plan);
    CHECK(count[GuidOf(1)] >= 4);
    for (uint64 i = 2; i <= 5; ++i)
    {
        CHECK(count[GuidOf(i)] >= 1);
        CHECK(count[GuidOf(i)] <= 2);
    }
}

TEST_CASE("Charge plan: a member that would die takes none while another can", "[botchargeplan]")
{
    std::vector<Member> party = Party(0.4f, 0.2f, 0.4f);
    party[1].Health = 0.3f;
    party[2].Health = 0.3f;
    Plan const plan = PlanCharges(RunnersAt({ 0, 40 }, 1), party, {});
    REQUIRE(plan.Shares.size() == 2);
    std::map<ObjectGuid, uint32> const count = CountOf(plan);
    CHECK_FALSE(count.contains(GuidOf(2)));
    CHECK_FALSE(count.contains(GuidOf(3)));
}

TEST_CASE("Charge plan: none is let through when nobody bears it", "[botchargeplan]")
{
    std::vector<Member> party = Party(0.1f, 0.2f, 0.4f);
    for (Member& member : party)
        member.Health = 0.1f;
    CHECK(PlanCharges(RunnersAt({ 0, 40, 80 }, 1), party, {}).Shares.size() == 3);
}

TEST_CASE("Charge plan: the member hit last comes after one as healthy", "[botchargeplan]")
{
    std::vector<Member> party = Party(0.2f, 0.2f, 0.3f);
    for (uint32 i : { 1u, 2u, 3u })
        party[i].SinceHitSec = 1.0f;
    Plan const plan = PlanCharges(RunnersAt({ 180 }, 0), party, {});
    REQUIRE(plan.Shares.size() == 1);
    CHECK(plan.Shares.front().Member == GuidOf(5));
}

TEST_CASE("Charge plan: the others leave the paths the tank takes, and a taker stands outside the tank", "[botchargeplan]")
{
    std::vector<Runner> const runners = RunnersAt({ 0, 20 }, 1);
    std::vector<Member> party = Party(1.0f, 0.1f, 0.4f);
    party[1].X = 9.0f;
    party[1].Y = 1.0f;
    Plan const plan = PlanCharges(runners, party, {});
    Order const* const inWay = OrderOf(plan, 2);
    Order const* const tank = OrderOf(plan, 1);
    REQUIRE(inWay);
    REQUIRE(tank);
    CHECK(inWay->What == Duty::Clear);
    CHECK(inWay->InWay);
    for (Runner const& runner : runners)
    {
        float const mine = ReachedAfterYd(runner, inWay->X, inWay->Y, 0.0f);
        CHECK((mine < 0.0f || mine > ReachedAfterYd(runner, tank->X, tank->Y, 0.0f)));
    }

    // The tank too low: the taker's spot is reached before the tank's stand.
    std::vector<Member> low = Party(0.3f, 0.2f, 0.4f);
    low[3].X = 5.0f;
    Plan const relieved = PlanCharges(RunnersAt({ 0 }, 1), low, {});
    REQUIRE(relieved.Shares.size() == 1);
    CHECK(relieved.Shares.front().Member != GuidOf(1));
    for (Order const& order : relieved.Orders)
        if (order.Member == relieved.Shares.front().Member)
        {
            CHECK(order.What == Duty::Take);
            CHECK_FALSE(order.Late);
            CHECK(order.TargetYd > OrderOf(relieved, 1)->TargetYd);
        }
}

TEST_CASE("Charge plan: a taker keeps its runner while it bears it", "[botchargeplan]")
{
    std::vector<Runner> runners = RunnersAt({ 0 }, 1);
    std::vector<Member> party = Party(0.4f, 0.2f, 0.4f);
    party[1].Health = 0.9f;
    party[1].X = party[2].X = 6.0f;
    runners.front().Taker = GuidOf(2);
    Plan const plan = PlanCharges(runners, party, {});
    REQUIRE(plan.Shares.size() == 1);
    CHECK(plan.Shares.front().Member == GuidOf(2));
}

TEST_CASE("Charge plan: a member out of the paths stays where the plan before had it", "[botchargeplan]")
{
    std::vector<Runner> const runners = RunnersAt({ 0, 20, 40 }, 1);
    std::vector<Member> party = Party(1.0f, 0.05f, 0.4f);
    party[1].X = 9.0f;
    party[1].Y = 1.0f;
    Plan const old = PlanCharges(runners, party, {});
    Order const* const before = OrderOf(old, 2);
    REQUIRE(before);
    float const x = before->X;
    float const y = before->Y;
    party[1].HasSpot = true;
    party[1].SpotX = x;
    party[1].SpotY = y;
    party[1].X += (x - party[1].X) * 0.5f;
    party[1].Y += (y - party[1].Y) * 0.5f;
    Plan const plan = PlanCharges(runners, party, {});
    Order const* const after = OrderOf(plan, 2);
    REQUIRE(after);
    CHECK(std::hypot(after->X - x, after->Y - y) < 0.1f);
}

TEST_CASE("Charge plan: a member leaving one path does not walk into a runner on another", "[botchargeplan]")
{
    // Zul'jarra at (4987.3, -4856.3). One Echo runs from the north-east and is 0.5 s from the tank, the next starts from beside the member
    // that has just taken one: the far side of the target is free, and the way there leads through the first one's path.
    constexpr float TargetX = 4987.33f, TargetY = -4856.3f;
    std::vector<std::pair<float, float>> const starts = { { 4997.86f, -4847.3f }, { 5000.9f, -4862.7f }, { 4998.2f, -4828.3f }, { 5006.8f, -4828.3f },
        { 4970.5f, -4858.0f }, { 5011.5f, -4844.0f } };
    std::vector<uint64> const takers = { 1, 1, 4, 5, 3, 1 };
    std::vector<Runner> runners(starts.size());
    for (uint32 i = 0; i < runners.size(); ++i)
    {
        runners[i].Guid = GuidOf(100 + i);
        runners[i].Row = &Row();
        runners[i].X = starts[i].first;
        runners[i].Y = starts[i].second;
        runners[i].TargetX = TargetX;
        runners[i].TargetY = TargetY;
        runners[i].Speed = 14.0f;
        runners[i].Reach = 3.5f;
        runners[i].Taker = GuidOf(takers[i]);
        runners[i].Running = !i;
        runners[i].StartsInSec = i ? float(i) - 0.3f : 0.0f;
    }
    std::vector<Member> party{ MemberAt(1, 4986.75f, -4857.2f, 1.0f, 0.18f), MemberAt(2, 4996.7f, -4860.6f, 0.75f, 0.25f),
        MemberAt(3, 4982.4f, -4851.5f, 1.0f, 0.49f), MemberAt(4, 4977.6f, -4845.2f, 1.0f, 0.34f), MemberAt(5, 4984.0f, -4855.0f, 0.77f, 0.26f) };
    party[0].First = true;
    party[1].Relieves = party[3].Relieves = party[4].Relieves = true;
    party[1].SinceHitSec = 0.2f;
    // Nalorakk stands beyond the target: the spots in reach of him are on the far side.
    party[1].HasFoe = true;
    party[1].FoeX = 4986.3f;
    party[1].FoeY = -4852.5f;
    party[1].FoeYd = 6.5f;
    Plan const plan = PlanCharges(runners, party, {});
    Order const* const order = OrderOf(plan, 2);
    REQUIRE(order);
    REQUIRE(order->What == Duty::Clear);
    INFO("walks to " << order->X << ", " << order->Y);
    // Where it is when the first Echo passes, its walk begun at once or a moment later.
    float const yd = std::hypot(order->X - 4996.7f, order->Y + 4860.6f);
    for (float const walked : { 0.0f, 1.5f, 3.0f, 4.5f })
    {
        float const part = yd > 0.0f ? std::min(walked / yd, 1.0f) : 0.0f;
        CHECK(ReachedAfterYd(runners[0], 4996.7f + (order->X - 4996.7f) * part, -4860.6f + (order->Y + 4860.6f) * part, 0.0f) < 0.0f);
    }
}

TEST_CASE("Charge plan: a runner whose path crosses a taker's spot is the taker's too", "[botchargeplan]")
{
    // No tank: the member takes the first one on a spot the second one passes within its reach a moment later.
    std::vector<Runner> runners = RunnersAt({ 0, 8 }, 2);
    std::vector<Member> const party{ MemberAt(2, 9.0f, 0.5f, 1.0f, 0.4f), MemberAt(3, -8.0f, 0.0f, 0.95f, 0.4f) };
    Plan const plan = PlanCharges(runners, party, {});
    REQUIRE(plan.Shares.size() == 2);
    CHECK(CountOf(plan)[GuidOf(2)] == 2);
    CHECK(std::fabs(plan.Shares.back().HealthAfter - 0.2f) < 0.001f);
    REQUIRE(OrderOf(plan, 2));
    CHECK(OrderOf(plan, 2)->Shares == 2);
}

TEST_CASE("Charge plan: a member that two crossing runners would kill leaves them to one that lives", "[botchargeplan]")
{
    std::vector<Runner> const runners = RunnersAt({ 0, 8 }, 2);
    std::vector<Member> const party{ MemberAt(2, 9.0f, 0.5f, 0.7f, 0.4f), MemberAt(3, 9.0f, -0.5f, 0.95f, 0.4f) };
    Plan const plan = PlanCharges(runners, party, {});
    CHECK(CountOf(plan)[GuidOf(3)] == 2);
    CHECK(CountOf(plan)[GuidOf(2)] == 0);
}

TEST_CASE("Charge plan: a still runner changes its taker only for one better by a margin", "[botchargeplan]")
{
    std::vector<Runner> runners = RunnersAt({ 0 }, 0);
    runners[0].StartsInSec = 3.0f;
    std::vector<Member> party{ MemberAt(2, 8.0f, 3.0f, 0.90f, 0.4f), MemberAt(3, 8.0f, -3.0f, 0.95f, 0.4f) };
    CHECK(CountOf(PlanCharges(runners, party, {}))[GuidOf(3)] == 1);
    runners[0].Taker = GuidOf(2);
    CHECK(CountOf(PlanCharges(runners, party, {}))[GuidOf(2)] == 1);
    party[0].Health = 0.8f;
    CHECK(CountOf(PlanCharges(runners, party, {}))[GuidOf(3)] == 1);
}

TEST_CASE("Charge plan: the tank takes a still runner back from another only with health to spare", "[botchargeplan]")
{
    std::vector<Runner> runners = RunnersAt({ 0 }, 0);
    runners[0].StartsInSec = 3.0f;
    std::vector<Member> party = Party(FIRST_KEEPS + 0.15f + CHANGE_TAKER + 0.05f, 0.15f, 0.4f);
    party[1].X = 8.0f;
    CHECK(CountOf(PlanCharges(runners, party, {}))[GuidOf(1)] == 1);
    runners[0].Taker = GuidOf(2);
    CHECK(CountOf(PlanCharges(runners, party, {}))[GuidOf(2)] == 1);
    party[0].Health = FIRST_KEEPS + 0.30f + CHANGE_TAKER + 0.01f;
    CHECK(CountOf(PlanCharges(runners, party, {}))[GuidOf(1)] == 1);
}

TEST_CASE("Charge plan: a member that waits keeps waiting where one coming only once would send it out of the paths", "[botchargeplan]")
{
    // The tank takes the first; the member's own follows on the same way three seconds later, and the first passes before the member is there.
    std::vector<Runner> runners = RunnersAt({ 0, 4 }, 0);
    runners[0].StartsInSec = 0.1f;
    runners[1].StartsInSec = 3.5f;
    std::vector<Member> party{ MemberAt(1, 1.0f, 0.0f, FIRST_KEEPS + 0.2f, 0.15f), MemberAt(2, 9.0f, 16.0f, 1.0f, 0.4f) };
    party[0].First = true;
    REQUIRE(OrderOf(PlanCharges(runners, party, {}), 2));
    CHECK(OrderOf(PlanCharges(runners, party, {}), 2)->Shares == 1);
    CHECK(OrderOf(PlanCharges(runners, party, {}), 2)->What == Duty::Clear);
    party[1].Waits = true;
    CHECK(OrderOf(PlanCharges(runners, party, {}), 2)->What == Duty::Wait);
}

TEST_CASE("Charge plan: a damage dealer in good health steps out of the paths in reach of its foe", "[botchargeplan]")
{
    std::vector<Runner> runners = RunnersAt({ 0, 20, -20, 10 }, 0);
    std::vector<Member> party{ MemberAt(1, 1.0f, 0.0f, 1.0f, 0.04f), MemberAt(2, 3.6f, 6.0f, 1.0f, 0.4f) };
    party[0].First = true;
    party[1].HasFoe = true;
    party[1].FoeX = 6.0f;
    party[1].FoeYd = 9.0f;
    auto const foeYd = [&]
    {
        Plan const plan = PlanCharges(runners, party, {});
        Order const* const order = OrderOf(plan, 2);
        REQUIRE(order);
        CHECK(order->What == Duty::Clear);
        return std::hypot(order->X - party[1].FoeX, order->Y - party[1].FoeY);
    };
    CHECK(foeYd() <= party[1].FoeYd);
    // One the hit would leave weak takes the nearest free spot.
    party[1].Health = 0.8f;
    CHECK(foeYd() > party[1].FoeYd);
}

TEST_CASE("Charge plan: each damage dealer in good health takes one ahead of the tank", "[botchargeplan]")
{
    std::vector<Member> party = Party(1.0f, 0.05f, 0.3f);
    for (uint32 i : { 1u, 2u, 3u })
        party[i].Relieves = true;
    std::vector<Runner> runners = RunnersAt(FIELD, 0);
    for (Runner& runner : runners)
        runner.StartsInSec += 3.0f;
    Plan const plan = PlanCharges(runners, party, {});
    REQUIRE(plan.Shares.size() == FIELD.size());
    std::map<ObjectGuid, uint32> count = CountOf(plan);
    for (uint64 i : { 2, 3, 4 })
        CHECK(count[GuidOf(i)] == 1);
    CHECK(count[GuidOf(5)] == 0);           // the healer does not
    CHECK(count[GuidOf(1)] == FIELD.size() - 3);

    // The plan after it leaves every runner with its taker.
    for (Runner& runner : runners)
        for (Share const& share : plan.Shares)
            if (share.Runner == runner.Guid)
                runner.Taker = share.Member;
    Plan const next = PlanCharges(runners, party, {});
    REQUIRE(next.Shares.size() == plan.Shares.size());
    for (std::size_t i = 0; i < next.Shares.size(); ++i)
        CHECK(next.Shares[i].Member == plan.Shares[i].Member);
}

TEST_CASE("Charge plan: a damage dealer the hit leaves weak, or one hit a moment ago, leaves them to the tank", "[botchargeplan]")
{
    std::vector<Runner> runners = RunnersAt({ 0 }, 0);
    runners[0].StartsInSec = 1.5f;
    std::vector<Member> party = Party(1.0f, 0.05f, 0.3f);
    party[1].Relieves = true;
    party[1].X = 6.0f;
    CHECK(CountOf(PlanCharges(runners, party, {}))[GuidOf(2)] == 1);
    party[1].SinceHitSec = 1.0f;
    CHECK(CountOf(PlanCharges(runners, party, {}))[GuidOf(1)] == 1);
    party[1].SinceHitSec = 20.0f;
    party[1].HitLoss = 0.45f;
    CHECK(CountOf(PlanCharges(runners, party, {}))[GuidOf(1)] == 1);
}

TEST_CASE("Charge plan: over a whole field the tank keeps the most, the damage dealers take one or two each", "[botchargeplan]")
{
    // Every quarter second a new plan, each runner hits its taker at once as it starts, the healing gives the others 5% a second.
    std::vector<Member> party = Party(1.0f, 0.05f, 0.3f);
    for (uint32 i : { 1u, 2u, 3u })
        party[i].Relieves = true;
    std::vector<Runner> runners = RunnersAt(FIELD, 0);
    std::map<ObjectGuid, uint32> hits;
    for (float now = -4.0f; !runners.empty(); now += 0.25f)
    {
        for (uint32 i = 0; i < runners.size(); ++i)
            runners[i].StartsInSec = std::max(-now, 0.0f) * float(hits.empty()) + float(i) + 0.1f;
        Plan const plan = PlanCharges(runners, party, {});
        for (Runner& runner : runners)
            for (Share const& share : plan.Shares)
                if (share.Runner == runner.Guid)
                    runner.Taker = share.Member;
        for (Order const& order : plan.Orders)
            for (Member& member : party)
                if (member.Guid == order.Member)
                {
                    float const yd = std::hypot(order.X - member.X, order.Y - member.Y);
                    float const share = yd > 0.0f ? std::min(1.75f / yd, 1.0f) : 0.0f;
                    member.X += (order.X - member.X) * share;
                    member.Y += (order.Y - member.Y) * share;
                    member.Waits = order.What == Duty::Wait;
                }
        for (Member& member : party)
        {
            member.SinceHitSec += 0.25f;
            member.Health = std::min(member.Health + 0.0125f, 1.0f);
        }
        if (now >= 0.0f && std::fabs(now - std::round(now)) < 0.01f)
        {
            auto const taker = std::find_if(party.begin(), party.end(), [&](Member const& member) { return member.Guid == runners.front().Taker; });
            REQUIRE(taker != party.end());
            ++hits[taker->Guid];
            taker->Health -= taker->HitLoss;
            taker->SinceHitSec = 0.0f;
            runners.erase(runners.begin());
        }
    }
    for (uint64 i : { 2, 3, 4 })
    {
        CHECK(hits[GuidOf(i)] >= 1);
        CHECK(hits[GuidOf(i)] <= 2);
    }
    CHECK(hits[GuidOf(1)] >= FIELD.size() / 2);
}
