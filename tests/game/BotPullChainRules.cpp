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

#include "BotPullChainRules.h"
#include <cmath>
#include <utility>
#include <vector>

using namespace BotPullChainRules;

namespace
{
    Phase const Drawing{ true, false, false, false };
    Phase const Fought{ false, true, false, false };
    Phase const Wiped{ true, true, true, false };
    Phase const Ended{ true, true, false, true };

    uint32 Pick(std::vector<float> const& yards, std::vector<bool> const& clear, uint32 first, float back)
    {
        return NewestClear(uint32(yards.size()), first, back, [&](uint32 i) { return yards[i]; }, [&](uint32 i) { return bool(clear[i]); });
    }

    uint32 Next(std::vector<float> const& yards, uint32 wait, float waitYd = 0.0f, float endToWaitYd = 0.0f)
    {
        return NextTrailPoint(uint32(yards.size()), wait, waitYd, endToWaitYd, [&](uint32 i) { return yards[i]; });
    }
}

TEST_CASE("BotPullChainRules: a chain draws, then is fought, and is over with a wipe or the run's end", "[bots][pullchain]")
{
    REQUIRE(Draws(Drawing));
    REQUIRE_FALSE(Draws(Fought));
    REQUIRE(Lasts(Drawing));
    REQUIRE(Lasts(Fought));
    for (Phase const& phase : { Wiped, Ended, Phase{} })
    {
        REQUIRE_FALSE(Draws(phase));
        REQUIRE_FALSE(Lasts(phase));
    }
    REQUIRE(FightsAfter(Drawing, true));
    REQUIRE_FALSE(FightsAfter(Drawing, false));
    REQUIRE_FALSE(FightsAfter(Wiped, true));
    REQUIRE(Focuses(Fought, false, false));
    REQUIRE_FALSE(Focuses(Fought, true, false));
    REQUIRE_FALSE(Focuses(Fought, false, true));
    REQUIRE(Stacks(Drawing, 1));
    REQUIRE(Stacks(Fought, 1));
    REQUIRE_FALSE(Stacks(Drawing, 0));
    REQUIRE_FALSE(Stacks(Wiped, 1));
}

TEST_CASE("BotPullChainRules: the gather's bound counts from its first fight, the walk there has its own", "[bots][pullchain]")
{
    // The walk to the first creature, and the draw after it.
    REQUIRE_FALSE(GatherSpent({ false, false, 59999, 0 }));
    REQUIRE(GatherSpent({ false, false, 60000, 0 }));
    REQUIRE_FALSE(GatherSpent({ false, true, 71000, 44999 }));
    REQUIRE(GatherSpent({ false, true, 71000, 45000 }));
    // A carry gather counts from its start.
    REQUIRE_FALSE(GatherSpent({ true, true, 89999, 80000 }));
    REQUIRE(GatherSpent({ true, true, 90000, 10000 }));
    REQUIRE_FALSE(GatherSpent({ false, true, 71000, 45000 }, 1));
}

TEST_CASE("BotPullChainRules: the walk to a gather's first creature does not spend its bound on a patrol or in a shelter", "[bots][pullchain]")
{
    // A tick that stands counts as a wait, one that walks does not, and the draw's own bound runs from its first fight.
    REQUIRE(WalkWaited(0, 500, true, false) == 500);
    REQUIRE(WalkWaited(500, 500, false, false) == 500);
    REQUIRE(WalkWaited(500, 500, true, true) == 500);
    // 16 s in a shelter and 24 s for a patrol of 60 s: 20 s of the walk are spent.
    uint32 const waited = WalkWaited(WalkWaited(0, 16000, true, false), 24000, true, false);
    REQUIRE_FALSE(GatherSpent({ false, false, 60000 - waited, 0 }));
    // The waits themselves are bounded.
    REQUIRE(WalkWaited(59900, 500, true, false) == WALK_WAIT_MAX_MS);
    REQUIRE(WalkWaited(WALK_WAIT_MAX_MS, 500, true, false) == WALK_WAIT_MAX_MS);
}

TEST_CASE("BotPullChainRules: the gather moves the members within its bound, never the tank", "[bots][pullchain]")
{
    GatherClock const late{ false, true, 75000, 49999 }, over{ false, true, 75000, 50000 };
    REQUIRE(OwnsMember(Drawing, false, false, late, false));
    REQUIRE_FALSE(OwnsMember(Drawing, false, false, over, false));
    // While the puller brings the pack to the stand they stay the gather's.
    REQUIRE(OwnsMember(Drawing, false, false, over, true));
    REQUIRE_FALSE(OwnsMember(Drawing, false, false, { false, true, 110000, 75000 }, true));
    REQUIRE(OwnsMember(Drawing, false, false, { true, true, 94999, 0 }, false));
    REQUIRE_FALSE(OwnsMember(Drawing, false, false, { true, true, 95000, 0 }, false));
    REQUIRE_FALSE(OwnsMember(Drawing, true, false, {}, false));
    REQUIRE_FALSE(OwnsMember(Drawing, false, true, {}, false));
    REQUIRE_FALSE(OwnsMember(Fought, false, false, {}, false));
}

TEST_CASE("BotPullChainRules: a trail that comes by the same place again is not walked round once more", "[bots][pullchain]")
{
    // The member stands 1 yd from the trail's first point; the trail went 30 yd off and came by 5 yd from it again.
    std::vector<float> const loop = { 1.0f, 4.0f, 15.0f, 30.0f, 15.0f, 5.0f, 9.0f, 18.0f };
    REQUIRE(TrailFrom(7, [&](uint32 i) { return loop[i]; }) == 5);
    REQUIRE(Next(loop, 7) == 6);
    // Only up to the wait point.
    REQUIRE(Next(loop, 3) == 2);
    // With no point a step away, the nearest.
    REQUIRE(TrailFrom(2, [&](uint32 i) { return std::vector<float>{ 40.0f, 30.0f, 35.0f }[i]; }) == 1);
}

TEST_CASE("BotPullChainRules: a creature that reaches the tank with its swing is no straggler, however large", "[bots][pullchain]")
{
    CHECK_FALSE(Straggles(COMPACT_NEAR_YD, false));
    CHECK(Straggles(6.2f, false));
    CHECK_FALSE(Straggles(6.2f, true));
    CHECK_FALSE(Straggles(STRAGGLER_YD + 1.0f, false));
}

TEST_CASE("BotPullChainRules: the compacting steps wait while the pack still walks up", "[bots][pullchain]")
{
    CHECK(PackWalksUp(7, 15));
    CHECK(PackWalksUp(4, 15));
    // The last ones are not waited for.
    CHECK_FALSE(PackWalksUp(3, 15));
    CHECK_FALSE(PackWalksUp(0, 0));
}

TEST_CASE("BotPullChainRules: the tank does not step away from a summoner that stands in its own cast", "[bots][pullchain]")
{
    // From its side to a stack point ten yards off.
    CHECK(StepLeavesSummoner(3.0f, 6.0f, 5.3f));
    // Round it, inside the reach.
    CHECK_FALSE(StepLeavesSummoner(3.0f, 5.0f, 5.3f));
    // Already out of reach: the walk goes on.
    CHECK_FALSE(StepLeavesSummoner(7.0f, 9.0f, 5.3f));
}

TEST_CASE("BotPullChainRules: the members do not wait for the draw inside the pack", "[bots][pullchain]")
{
    // Every point the tank walked lies across a patrol's path: the hold spot is the head's own place, the tank 139 yd off.
    REQUIRE_FALSE(StopsAtHoldSpot(0.0f, 139.0f));
    // The nearest free point round the head.
    REQUIRE_FALSE(StopsAtHoldSpot(5.0f, 98.0f));
    // A point of the tank's trail out of the pack's notice, and one no nearer the pack than the tank stands.
    REQUIRE(StopsAtHoldSpot(STOP_CLEAR_YD, 60.0f));
    REQUIRE(StopsAtHoldSpot(22.0f, 22.0f));
    REQUIRE(StopsAtHoldSpot(24.0f, 15.0f));
}

TEST_CASE("BotPullChainRules: the wait point is kept near the tank and looked at twice a second", "[bots][pullchain]")
{
    REQUIRE(WaitsAtStop(false, true));
    REQUIRE_FALSE(WaitsAtStop(false, false));
    REQUIRE_FALSE(WaitsAtStop(true, true));
    REQUIRE(AddsTrailPoint(3.0f));
    REQUIRE_FALSE(AddsTrailPoint(2.9f));
    // A dash of 16 yd over open floor is filled, a step is not, nor a leap over what the walk goes round.
    REQUIRE(FillsTrail(16.0f, 17.0f));
    REQUIRE_FALSE(FillsTrail(4.0f, 4.0f));
    REQUIRE_FALSE(FillsTrail(16.0f, 40.0f));
    REQUIRE(PicksWait(0, 0));
    REQUIRE_FALSE(PicksWait(1, 499));
    REQUIRE(PicksWait(1, 500));
    REQUIRE(WaitInReach(24.0f));
    REQUIRE_FALSE(WaitInReach(24.5f));
    // A puller that walks on is followed sooner than one that stands and draws.
    REQUIRE(KeepsWait(24.0f, false));
    REQUIRE(KeepsWait(15.0f, true));
    REQUIRE_FALSE(KeepsWait(16.0f, true));
    REQUIRE(WAIT_WALK_YD >= TRAIL_BACK_YD);
    // The next step begins before the last one ends, never one that goes no farther.
    REQUIRE(BeginsStep(false, 0.0f, 1.0f));
    REQUIRE_FALSE(BeginsStep(true, 6.0f, 14.0f));
    REQUIRE(BeginsStep(true, 3.5f, 9.0f));
    REQUIRE_FALSE(BeginsStep(true, 3.5f, 3.5f));
    // the walk back to the puller, 75 yd from the boss floor the member stands 14 yd from
    REQUIRE(LeadsOff(75.0f, 75.0f, 14.0f));
    // the walk to the step itself, and one that brings the member nearer
    REQUIRE_FALSE(LeadsOff(0.5f, 40.0f, 30.0f));
    REQUIRE_FALSE(LeadsOff(20.0f, 20.0f, 60.0f));
}

TEST_CASE("BotPullChainRules: the wait point is the newest trail point far enough back that stands clear", "[bots][pullchain]")
{
    std::vector<float> const yards = { 30.0f, 21.0f, 13.0f, 9.0f, 0.0f };
    REQUIRE(Pick(yards, { true, true, true, true, true }, 0, 12.0f) == 2);
    REQUIRE(Pick(yards, { true, true, true, true, true }, 0, 8.0f) == 3);
    REQUIRE(Pick(yards, { true, true, false, false, true }, 0, 8.0f) == 1);
    REQUIRE(Pick(yards, { true, true, false, true, true }, 2, 12.0f) == 5);
    REQUIRE(Pick(yards, { true, true, true, true, true }, 7, 12.0f) == 5);
    REQUIRE(Pick({}, {}, 0, 12.0f) == 0);
}

TEST_CASE("BotPullChainRules: a member walks the trail from the point nearest it, a step at a time", "[bots][pullchain]")
{
    // It stands at the trail's start and waits at the fifth point: the first point 8 yd off.
    REQUIRE(Next({ 0.0f, 3.0f, 6.0f, 9.0f, 12.0f, 15.0f }, 4) == 3);
    // Far from the trail: the nearest point first.
    REQUIRE(Next({ 40.0f, 30.0f, 35.0f }, 2) == 1);
    // The wait point is not passed; with it in reach the member walks to the wait point itself.
    REQUIRE(Next({ 0.0f, 3.0f, 6.0f, 9.0f }, 2) == 4);
    REQUIRE(Next({ 20.0f, 10.0f }, 9) == 1);
    REQUIRE(Next({}, 0) == 0);
}

TEST_CASE("BotPullChainRules: at the wait point a member stands, and only a chase or a follow is ended", "[bots][pullchain]")
{
    REQUIRE(WaitMoveOf(6.1f, true) == WaitMove::Walk);
    REQUIRE(WaitMoveOf(6.0f, true) == WaitMove::Settle);
    REQUIRE(WaitMoveOf(6.0f, false) == WaitMove::Stand);
    REQUIRE(FightPlaces(false, 25.0f));
    REQUIRE_FALSE(FightPlaces(false, 40.0f));
    REQUIRE(FightPlaces(true, 6.0f));
    REQUIRE_FALSE(FightPlaces(true, 6.1f));
    REQUIRE(InMembersFight(26.0f));
    REQUIRE_FALSE(InMembersFight(26.1f));
    REQUIRE(TagsAway(Drawing, true, 6.1f));
    REQUIRE_FALSE(TagsAway(Drawing, true, 6.0f));
    REQUIRE_FALSE(TagsAway(Drawing, false, 20.0f));
}

TEST_CASE("BotPullChainRules: an attacked tagger hands the next packs back unless it tags from range in good health", "[bots][pullchain]")
{
    REQUIRE(TagCallOf(false, true, true, false, 100.0f, 0) == TagCall::Handback);
    REQUIRE(TagCallOf(false, true, true, true, 49.9f, 0) == TagCall::Handback);
    REQUIRE(TagCallOf(false, true, true, true, 50.0f, 0) == TagCall::Start);
    REQUIRE(TagCallOf(false, true, false, false, 10.0f, 0) == TagCall::Start);
    // Its first tag creature is never handed back.
    REQUIRE(TagCallOf(false, false, true, false, 10.0f, 99999) == TagCall::Start);
    REQUIRE(TagCallOf(true, true, true, false, 10.0f, 14999) == TagCall::GoOn);
    REQUIRE(TagCallOf(true, true, false, true, 100.0f, 15000) == TagCall::GiveUp);
    REQUIRE(TagRange(20.0f) == 16.0f);
    REQUIRE(TagRange(6.0f) == 5.0f);
    REQUIRE(WalksToTag(false, false));
    REQUIRE(WalksToTag(true, true));
    REQUIRE_FALSE(WalksToTag(true, false));
}

TEST_CASE("BotPullChainRules: the pack at the gather's end is what fights the party", "[bots][pullchain]")
{
    REQUIRE(LeavesPack(true, false));
    REQUIRE_FALSE(LeavesPack(true, true));
    REQUIRE_FALSE(LeavesPack(false, false));
    REQUIRE(JoinsPack(false, true, false));
    REQUIRE_FALSE(JoinsPack(true, true, false));
    REQUIRE_FALSE(JoinsPack(false, false, false));
    REQUIRE_FALSE(JoinsPack(false, true, true));
}

TEST_CASE("BotPullChainRules: a gather let go before its first fight is gathered again", "[bots][pullchain]")
{
    REQUIRE(GathersAgain(true, false));
    // One the party fought, or that ends with its pack still the run's, is not.
    REQUIRE_FALSE(GathersAgain(true, true));
    REQUIRE_FALSE(GathersAgain(false, false));
}

TEST_CASE("BotPullChainRules: an order ends with its part of the chain", "[bots][pullchain]")
{
    REQUIRE(EndOf(Order::Tag, Drawing, true, 0, true, true, false) == OrderEnd::Open);
    REQUIRE(EndOf(Order::Tag, Drawing, true, 0, false, true, false) == OrderEnd::Done);
    REQUIRE(EndOf(Order::Tag, Drawing, true, 0, false, false, false) == OrderEnd::Over);
    REQUIRE(EndOf(Order::Wait, Drawing, true, 0, false, false, false) == OrderEnd::Open);
    REQUIRE(EndOf(Order::Wait, Fought, true, 0, false, false, true) == OrderEnd::Done);
    REQUIRE(EndOf(Order::Wait, Fought, true, 0, false, false, false) == OrderEnd::Over);
    REQUIRE(EndOf(Order::Wait, Drawing, false, 0, false, false, true) == OrderEnd::Over);
    REQUIRE(EndOf(Order::Stack, Fought, true, 1, false, false, false) == OrderEnd::Open);
    REQUIRE(EndOf(Order::Stack, Phase{}, true, 1, false, false, false) == OrderEnd::Done);
    REQUIRE(EndOf(Order::Stack, Wiped, true, 1, false, false, false) == OrderEnd::Over);
}

TEST_CASE("BotPullChainRules: the tags of a moved stand and the tag begun after the puller turned back", "[bots][pullchain]")
{
    REQUIRE(KeepsTags(10.0f));          // the +24 first gather's stand, trimmed: (4303, -5033) to (4313, -5033)
    REQUIRE_FALSE(KeepsTags(88.0f));    // the stand moved to the Spirit of Hunger
    // 25 yd to the shot, 45 yd from the pack to the stand, both sped up; the puller has 30 yd left
    REQUIRE(TagsLate(25.0f, 45.0f, 11.9f, 30.0f, 11.9f));
    REQUIRE_FALSE(TagsLate(45.0f, 55.0f, 7.0f, 30.0f, 11.9f));
    REQUIRE_FALSE(TagsLate(25.0f, 45.0f, 7.0f, 0.0f, 7.0f));    // the stand began
    REQUIRE(TagWaits(60.0f, 19.0f));            // the creature would chase the puller for the draw's rest
    REQUIRE_FALSE(TagWaits(60.0f, 12.0f));
    REQUIRE_FALSE(TagWaits(17.0f, 6.0f));
    REQUIRE_FALSE(TagWaits(0.0f, 0.0f));
    REQUIRE(TagLands(10.0f, 7.0f));
    REQUIRE_FALSE(TagLands(25.0f, 7.0f));
}

TEST_CASE("BotPullChainRules: a member past the trail's end walks on to a stand's spot off the trail", "[bots][pullchain]")
{
    // The trail's end lies 47 yards from the spot. A member turned aside by a pool 27 yards from the spot is past it.
    REQUIRE(Next({ 55.0f, 40.0f, 22.0f }, 2, 27.0f, 47.0f) == 3);
    // Before the end it still walks up the trail, and the last point is the way when the member is behind it.
    REQUIRE(Next({ 12.0f, 30.0f, 48.0f }, 2, 95.0f, 47.0f) == 0);
    REQUIRE(Next({ 40.0f, 25.0f, 12.0f }, 2, 59.0f, 47.0f) == 2);
    // A wait point on the trail keeps the trail's order.
    REQUIRE(Next({ 40.0f, 25.0f, 12.0f }, 2, 12.0f, 0.0f) == 2);
}

TEST_CASE("BotPullChainRules: a member that left the trail for the stand does not turn back to it", "[bots][pullchain]")
{
    // 11 yd past the trail's last point, 27 yd from the stand that lies 38 yd off that point.
    REQUIRE(Next({ 30.0f, 20.0f, 11.0f }, 2, 27.0f, 38.0f) == 3);
    // Still behind it: up the trail.
    REQUIRE(Next({ 3.0f, 12.0f, 24.0f }, 2, 60.0f, 38.0f) == 1);
}

TEST_CASE("BotPullChainRules: a member on its way to the stand does not go back to the wait point", "[bots][pullchain]")
{
    REQUIRE(StaysAhead(40.0f, 70.0f));
    // One about the wait point, or behind it, walks to it.
    REQUIRE_FALSE(StaysAhead(66.0f, 70.0f));
    REQUIRE_FALSE(StaysAhead(90.0f, 70.0f));
}

TEST_CASE("BotPullChainRules: a member's walk to the stand counts the trail's way round", "[bots][pullchain]")
{
    // The tank's trail along three sides of a 40 yd square; the stand at its end.
    std::vector<std::pair<float, float>> const trail = { { 0.0f, 0.0f }, { 0.0f, 40.0f }, { 40.0f, 40.0f }, { 40.0f, 0.0f } };
    auto const walk = [&](float x, float y)
    {
        auto const yd = [&](uint32 i, float ax, float ay) { return std::hypot(trail[i].first - ax, trail[i].second - ay); };
        return TrailWalkYd(uint32(trail.size()), std::hypot(40.0f - x, 0.0f - y), [&](uint32 i) { return yd(i, x, y); },
            [&](uint32 i) { return yd(i, 40.0f, 0.0f); }, [&](uint32 i) { return yd(i, trail[i + 1].first, trail[i + 1].second); });
    };
    REQUIRE(walk(0.0f, 0.0f) == 120.0f);
    REQUIRE(walk(0.0f, 40.0f) == 80.0f);
    // At the trail's end, or with no trail: straight.
    REQUIRE(walk(40.0f, 10.0f) == 10.0f);
    REQUIRE(TrailWalkYd(0, 25.0f, [](uint32) { return 0.0f; }, [](uint32) { return 0.0f; }, [](uint32) { return 0.0f; }) == 25.0f);
}

TEST_CASE("BotPullChainRules: a member leaves the trail for its own way to the stand when that is clear and shorter", "[bots][pullchain]")
{
    REQUIRE(TakesOwnWay(true, 60.0f, 136.0f));
    REQUIRE_FALSE(TakesOwnWay(false, 60.0f, 136.0f));
    REQUIRE_FALSE(TakesOwnWay(true, 140.0f, 136.0f));
    REQUIRE_FALSE(TakesOwnWay(true, -1.0f, 136.0f));
}

TEST_CASE("BotPullChainRules: without a clear way or a trail that leads nearer the member does not leave for the stand", "[bots][pullchain]")
{
    // The puller walks off to one side before it turns to the stand: no point of its trail is nearer the stand than the member yet.
    std::vector<std::pair<float, float>> trail{ { 121.0f, 79.0f }, { 119.0f, 89.0f }, { 111.0f, 104.0f }, { 83.0f, 119.0f } };
    std::pair<float, float> const member{ 116.0f, 76.0f };
    auto const leads = [&]
    {
        return TrailLeads(uint32(trail.size()), std::hypot(member.first, member.second),
            [&](uint32 i) { return std::hypot(trail[i].first - member.first, trail[i].second - member.second); },
            [&](uint32 i) { return std::hypot(trail[i].first, trail[i].second); });
    };
    REQUIRE_FALSE(leads());
    REQUIRE_FALSE(HasWay(-1.0f, false, 138.0f));
    trail.push_back({ 55.0f, 77.0f });
    REQUIRE(leads());
    REQUIRE(HasWay(-1.0f, true, 138.0f));
    REQUIRE(HasWay(150.0f, false, 138.0f));
    REQUIRE(HasWay(-1.0f, false, OWN_WAY_STAND_YD));
    REQUIRE_FALSE(TrailLeads(0, 25.0f, [](uint32) { return 0.0f; }, [](uint32) { return 0.0f; }));
    // Its own way may then be longer than the straight line, within a bound; beside a trail that leads it must be the shorter one.
    REQUIRE(OwnWayMaxYd(false, 138.0f, 138.0f) > 200.0f);
    REQUIRE(OwnWayMaxYd(true, 160.0f, 138.0f) == 160.0f);
}

TEST_CASE("BotPullChainRules: a member a drawn creature goes for goes to the puller", "[bots][pullchain]")
{
    REQUIRE(GoesToPuller(false, true, 30.0f));
    REQUIRE_FALSE(GoesToPuller(false, true, PULLER_BESIDE_YD));
    REQUIRE_FALSE(GoesToPuller(false, false, 30.0f));
    // At the stand one creature within the taunt's reach is the puller's; one beyond it, or a second one, sends the member there.
    REQUIRE_FALSE(GoesToHeldPuller(1, 20.0f, 18.0f));
    REQUIRE(GoesToHeldPuller(1, 40.0f, 18.0f));
    REQUIRE(GoesToHeldPuller(2, 20.0f, 18.0f));
    REQUIRE_FALSE(GoesToHeldPuller(3, 40.0f, PULLER_BESIDE_YD));
    REQUIRE_FALSE(GoesToHeldPuller(0, 0.0f, 30.0f));
    REQUIRE_FALSE(GoesToPuller(true, true, 30.0f));
    // A leg at a time, to beside the puller, and never into an undrawn creature's reach.
    REQUIRE(PullerLegYd(45.0f, [](float) { return true; }) == PULLER_WAY_LEG_YD);
    REQUIRE(PullerLegYd(16.0f, [](float) { return true; }) == 12.0f);
    REQUIRE(PullerLegYd(45.0f, [](float yd) { return yd < 10.0f; }) == 8.0f);
    REQUIRE(PullerLegYd(45.0f, [](float) { return false; }) == 0.0f);
}

TEST_CASE("BotPullChainRules: a member lets a creature that runs to the tank come to the stand before it charges it", "[bots][pullchain]")
{
    REQUIRE(ChargeWaits(true, true, 17.0f, 17.0f));            // on its way, far from the tank
    REQUIRE_FALSE(ChargeWaits(true, true, 6.0f, 6.0f));       // it is at the stand
    REQUIRE_FALSE(ChargeWaits(false, true, 17.0f, 17.0f));     // it stands out there and will not come
    REQUIRE_FALSE(ChargeWaits(true, false, 17.0f, 17.0f));     // it runs at a member: that one is stopped, not waited for
    REQUIRE_FALSE(ChargeWaits(true, true, 12.0f, 30.0f));   // a member left behind lands near the stand
    REQUIRE(ChargeWaits(true, true, 12.0f, 18.0f));         // hardly nearer than it stands
    REQUIRE(ChargeWaits(true, true, 20.0f, 40.0f));         // still far out
}

TEST_CASE("BotPullChainRules: a member's next trail point is one that lasting ground leaves free", "[bots][pullchain]")
{
    using BotPullChainRules::DryTrailPoint;
    auto const covers = [](uint32 from, uint32 to) { return [=](uint32 i) { return i >= from && i <= to; }; };
    CHECK(DryTrailPoint(4, 9, covers(20, 30)) == 4);
    CHECK(DryTrailPoint(4, 9, covers(3, 6)) == 7);
    CHECK(DryTrailPoint(4, 9, covers(6, 7)) == 4);
    CHECK(DryTrailPoint(4, 9, covers(4, 9)) == 4);    // all of them: the walk crosses after its hold
    STATIC_REQUIRE(BotPullChainRules::GROUND_HOLD_MS < 5000);
}

TEST_CASE("Pull chain: a member with the draw does not wait at the rim of ground", "[botpullchain]")
{
    CHECK(LeavesShortWay(true, true, true));
    CHECK_FALSE(LeavesShortWay(true, true, false));     // the trail is covered as well
    CHECK_FALSE(LeavesShortWay(true, false, true));
    CHECK_FALSE(LeavesShortWay(false, true, true));
    CHECK(GroundHoldMs(false, true, 100.0f) == 0);
    CHECK(GroundHoldMs(false, true, GROUND_CROSS_HP_PCT) == 0);
    CHECK(GroundHoldMs(false, true, GROUND_CROSS_HP_PCT - 1.0f) == GROUND_HOLD_MS);
    CHECK(GroundHoldMs(false, false, 100.0f) == GROUND_HOLD_MS);
    CHECK(GroundHoldMs(true, false, 10.0f) == 0);    // the healer goes with the draw at any health
}

TEST_CASE("Pull chain: a damage dealer goes ahead to the place of the stand", "[botpullchain]")
{
    CHECK(GoesAhead(false, true, 9.0f, 5.0f, 35.0f, 24.0f));
    CHECK_FALSE(GoesAhead(false, true, 10.0f, 5.0f, 35.0f, 24.0f));     // it would stand there alone for longer: it goes with the puller
    CHECK_FALSE(GoesAhead(false, true, 27.0f, 25.0f, 175.0f, 24.0f));   // far from the place it goes with the puller while that is as fast
    CHECK(GoesAhead(false, true, 24.0f, 25.0f, 175.0f, 24.0f));         // the puller is there before it: the short way brings it there soonest
    CHECK(GoesAhead(true, true, 25.0f, 10.0f, 70.0f, 24.0f));           // one that left for it goes on
    CHECK_FALSE(GoesAhead(false, true, 10.0f, 10.0f, 70.0f, 8.0f));     // an undrawn creature a step ahead: it does not leave the puller's trail
    CHECK(GoesAhead(true, true, 10.0f, 10.0f, 70.0f, 0.0f));            // once on its way it waits there for the draw
    CHECK_FALSE(GoesAhead(true, false, 10.0f, 10.0f, 70.0f, 24.0f));    // a creature on the way that is drawn too late, or not at all
    CHECK(GoesAhead(false, true, 3.0f, 1.0f, 6.0f, 6.0f));              // the way left is shorter than that, and clear
    CHECK_FALSE(GoesAhead(true, true, 10.0f, 0.0f, -1.0f, 0.0f));
    CHECK(DrawnInTime(8.0f, 11.0f));
    CHECK(DrawnInTime(8.0f, 6.0f));
    CHECK_FALSE(DrawnInTime(30.0f, 6.0f));

    CHECK(AheadLegYd(150.0f, 24.0f, AheadStopYd(false)) == 24.0f);
    CHECK(AheadLegYd(150.0f, 16.0f, AheadStopYd(false)) == 16.0f);
    CHECK(AheadLegYd(30.0f, 24.0f, AheadStopYd(false)) == 30.0f - AHEAD_RANGED_YD);
    CHECK(AheadLegYd(12.0f, 24.0f, AheadStopYd(false)) == 0.0f);
    CHECK(AheadLegYd(12.0f, 24.0f, AheadStopYd(true)) == 12.0f - AHEAD_MELEE_YD);
}

TEST_CASE("Pull chain: the party goes with the puller", "[botpullchain]")
{
    REQUIRE(KeepsFollow(11.0f, true));
    REQUIRE_FALSE(KeepsFollow(11.5f, true));
    REQUIRE(KeepsFollow(15.0f, false));
    // A creature that runs after the puller passes the members, one loose among them does not.
    REQUIRE_FALSE(BarsFollow(true, 1.0f, 12.0f));
    REQUIRE(BarsFollow(false, 11.0f, 12.0f));
    REQUIRE_FALSE(BarsFollow(false, 12.0f, 12.0f));
    // While it draws, wherever the stand lies; on the walk to the stand only behind it.
    REQUIRE(GoesWithPuller(true, false, false, 200.0f, 180.0f));
    REQUIRE(GoesWithPuller(true, true, false, 180.0f, 200.0f));
    REQUIRE_FALSE(GoesWithPuller(true, true, false, 60.0f, 20.0f));
    REQUIRE_FALSE(GoesWithPuller(true, true, true, 0.0f, 20.0f));
    REQUIRE_FALSE(GoesWithPuller(false, false, false, 180.0f, 200.0f));
    // A bend of the trail is cut off where that saves a walk.
    REQUIRE(LooksForShortWay(40.0f, 25.0f));
    REQUIRE_FALSE(LooksForShortWay(28.0f, 25.0f));
    REQUIRE_FALSE(LooksForShortWay(11.0f, 2.0f));
    // A trail whose begin lies nearer the stand than the member's own point is not walked back.
    REQUIRE(TrailTo(80, 28, 60) == 79);
    REQUIRE(TrailTo(80, 79, 60) == 79);
    REQUIRE(TrailTo(80, 60, 60) == 60);
    REQUIRE(TrailTo(0, 0, 0) == 0);
}

TEST_CASE("Pull chain: a member behind the puller walks up to its point", "[botpullchain]")
{
    REQUIRE(WaitMoveOf(5.0f, false) == WaitMove::Stand);
    REQUIRE(WaitMoveOf(5.0f, false, true) == WaitMove::Walk);
    REQUIRE(WaitMoveOf(1.5f, false, true) == WaitMove::Stand);
}

TEST_CASE("BotPullChainRules: a step of the way that lies in lasting ground is left for the stand", "[bots][chain]")
{
    using BotPullChainRules::StraightToStand;
    CHECK(StraightToStand(true, true, true, false));
    CHECK_FALSE(StraightToStand(true, true, false, false));     // the step is free
    CHECK_FALSE(StraightToStand(true, true, true, true));       // so is the stand no better
    CHECK_FALSE(StraightToStand(false, true, true, false));     // it waits behind the puller
    CHECK_FALSE(StraightToStand(true, false, true, false));
}

TEST_CASE("Pull chain: a member with a ready interrupt stays near a caster the puller left behind", "[botpullchain]")
{
    using namespace BotPullChainRules;
    REQUIRE(KeptNear(3000, 40.0f));
    REQUIRE(KeptNear(0, CASTER_BEHIND_YD));
    REQUIRE_FALSE(KeptNear(-1, 40.0f));
    REQUIRE_FALSE(KeptNear(CASTER_DUE_MS + 1, 40.0f));
    REQUIRE_FALSE(KeptNear(3000, 10.0f));
    REQUIRE(KeptNearYd(5.0f) == 11.0f);
    REQUIRE(KeptNearYd(30.0f) == 26.0f);

    Stayer near, far, healer;
    near.Ready = far.Ready = healer.Ready = true;
    near.WalkYd = 5.0f;
    far.WalkYd = 20.0f;
    healer.Healer = true;
    REQUIRE(StayerOf({ healer, far, near }, 40.0f) == 2);
    // The one that stays goes on staying.
    far.Was = true;
    REQUIRE(StayerOf({ healer, far, near }, 40.0f) == 1);
    // Not out of the healer's reach, with a creature on it, or without its interrupt.
    far.HealerYd = 45.0f;
    REQUIRE(StayerOf({ healer, far, near }, 40.0f) == 2);
    near.Attacked = true;
    REQUIRE(StayerOf({ healer, far, near }, 40.0f) == 3);
    near.Attacked = false;
    near.Ready = false;
    REQUIRE(StayerOf({ healer, far, near }, 40.0f) == 3);
    REQUIRE(StayerOf({}, 40.0f) == 0);
}
