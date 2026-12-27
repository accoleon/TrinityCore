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
#include "BotHealProjectMath.h"
#include "BotTimeline.h"

using namespace BotHealProjectMath;
using Catch::Approx;

TEST_CASE("A creature inside its reach arrives at once; one walking in after its run, plus the victim's walk to its stand", "[BotHealProjectMath]")
{
    CHECK(ArrivalMs(4.0f, 5.0f, 7.0f, 3000) == 0);
    CHECK(ArrivalMs(5.0f, 5.0f, 7.0f, 0) == 0);
    // 14 yd of gap at 7 yd/s is 2 s
    CHECK(ArrivalMs(19.0f, 5.0f, 7.0f, 0) == 2000);
    // the tank still walks 1.5 s to its stand: the pack chasing it reaches it after that too
    CHECK(ArrivalMs(19.0f, 5.0f, 7.0f, 1500) == 3500);
    CHECK(ArrivalMs(19.0f, 5.0f, 0.0f, 0) == NEVER_MS);
}

TEST_CASE("Swings inside the look-ahead: the swing rate in reach, the time left after the arrival walking in", "[BotHealProjectMath]")
{
    // in reach: at least one swing, then look-ahead / attack time
    CHECK(SwingsWithin(2500, 0, 2000, false) == Approx(1.25f));
    CHECK(SwingsWithin(2500, 2400, 4000, false) == Approx(1.0f));
    CHECK(SwingsWithin(2500, 2600, 2000, false) == Approx(0.0f));
    // walking in: (look-ahead - arrival) / attack time
    CHECK(SwingsWithin(6000, 2000, 2000, true) == Approx(2.0f));
    CHECK(SwingsWithin(2500, 2500, 2000, true) == Approx(0.0f));
    CHECK(SwingsWithin(2500, NEVER_MS, 2000, true) == Approx(0.0f));
}

TEST_CASE("Periodic ticks left inside the look-ahead stop at the aura's end", "[BotHealProjectMath]")
{
    // next tick in 500 ms, every 1 s, 10 s left: 500, 1500 inside 2.4 s; 2500 too inside 2.5 s
    CHECK(PeriodicTicksWithin(500, 1000, 10000, 2400) == 2);
    CHECK(PeriodicTicksWithin(500, 1000, 10000, 2500) == 3);
    // the aura ends at 1.2 s: only the 500 ms tick
    CHECK(PeriodicTicksWithin(500, 1000, 1200, 2500) == 1);
    // a permanent aura (Stagger's pool ticks every 500 ms)
    CHECK(PeriodicTicksWithin(0, 500, -1, 2500) == 5);
    CHECK(PeriodicTicksWithin(100, 0, 5000, 2500) == 0);
    // a ground effect's aura (no duration of its own) counts its next tick only
    CHECK(PeriodicTicksWithin(500, 1000, -1, 2500, true) == 1);
    CHECK(PeriodicTicksWithin(3000, 1000, -1, 2500, true) == 0);
}

TEST_CASE("Stagger ticks after a Purifying Brew count the pool it leaves", "[BotHealProjectMath]")
{
    // half of a pool of 10000 (above the 8% of 10000 maximum health): half left
    CHECK(PurifyLeft(10000.0, 50.0, 8.0, 10000.0) == Approx(0.5f));
    // a small pool: the 8% minimum (800) clears 800 of 1000
    CHECK(PurifyLeft(1000.0, 50.0, 8.0, 10000.0) == Approx(0.2f));
    // the minimum past the pool clears it all
    CHECK(PurifyLeft(500.0, 50.0, 8.0, 10000.0) == Approx(0.0f));
    CHECK(PurifyLeft(0.0, 50.0, 8.0, 10000.0) == Approx(1.0f));
    // Stagger ticks every 500 ms, next in 200 ms: 200, 700, 1200, 1700, 2200; purified at 600 ms leaves half of the last four
    CHECK(PeriodicTicksScaled(200, 500, -1, 2500, 600, 0.5f) == Approx(3.0f));
    // purified at once: every tick at the share left
    CHECK(PeriodicTicksScaled(200, 500, -1, 2500, 0, 0.5f) == Approx(2.5f));
    // no brew ready: the plain count
    CHECK(PeriodicTicksScaled(200, 500, -1, 2500, 0, 1.0f) == Approx(float(PeriodicTicksWithin(200, 500, -1, 2500))));
}

TEST_CASE("The health share is the first of the school kind's window, its history, then both kinds, that holds enough", "[BotHealProjectMath]")
{
    std::pair<double, double> const thin[] = { { 30.0, 20.0 }, { 0.0, 0.0 } };
    CHECK(FirstShare(thin, 100.0) == Approx(1.0f));
    std::pair<double, double> const window[] = { { 200.0, 800.0 }, { 500.0, 500.0 } };
    CHECK(FirstShare(window, 100.0) == Approx(0.2f));
    // a thin window falls to the history
    std::pair<double, double> const history[] = { { 10.0, 40.0 }, { 300.0, 700.0 }, { 900.0, 100.0 } };
    CHECK(FirstShare(history, 100.0) == Approx(0.3f));
    std::pair<double, double> const absorbedAll[] = { { 0.0, 1000.0 } };
    CHECK(FirstShare(absorbedAll, 100.0) == Approx(0.0f));
}

TEST_CASE("The projected loss is the larger of the rate and the events on the health scale", "[BotHealProjectMath]")
{
    // the tank of a stacked pack: 200% physical at a 20% share, 40% magic at 35%, 8% of Stagger ticks due -> 62%, above the 56% rate
    CHECK(ProjectedLossPct(56.0f, 200.0f, 0.2f, 40.0f, 0.35f, 8.0f) == Approx(62.0f));
    // a member with nothing due keeps its rate
    CHECK(ProjectedLossPct(20.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f) == Approx(20.0f));
    // a share out of range is clamped
    CHECK(ProjectedLossPct(0.0f, 50.0f, 1.5f, 0.0f, 1.0f, 0.0f) == Approx(50.0f));
}

TEST_CASE("A cast at several different random members lands on each with its share of the members in range", "[BotHealProjectMath]")
{
    // three different members of five: each expects three fifths of a hit; one target: a fifth
    CHECK(RandomTargetShare(3, 5) == Approx(0.6f));
    CHECK(RandomTargetShare(1, 5) == Approx(0.2f));
    // no member is hit twice by one cast: with two left alive both are hit once
    CHECK(RandomTargetShare(3, 2) == Approx(1.0f));
    CHECK(RandomTargetShare(0, 4) == Approx(0.25f));
    CHECK(RandomTargetShare(3, 0) == Approx(0.0f));
}

TEST_CASE("A cast that strikes before it ticks deals its strike first", "[BotHealProjectMath]")
{
    // a strike of 90 and ten ticks of 15
    CHECK(HitOfCast(240.0f, 90.0f, 11, 0) == Approx(90.0f));
    CHECK(HitOfCast(240.0f, 90.0f, 11, 1) == Approx(15.0f));
    CHECK(HitOfCast(240.0f, 90.0f, 11, 10) == Approx(15.0f));
    // no strike: equal hits
    CHECK(HitOfCast(240.0f, 0.0f, 4, 0) == Approx(60.0f));
    CHECK(HitOfCast(240.0f, 0.0f, 4, 3) == Approx(60.0f));
    // one hit is the whole cast, and a strike never deals more than it
    CHECK(HitOfCast(240.0f, 90.0f, 1, 0) == Approx(240.0f));
    CHECK(HitOfCast(80.0f, 90.0f, 3, 0) == Approx(80.0f));
    CHECK(HitOfCast(80.0f, 90.0f, 3, 1) == Approx(0.0f));
}

TEST_CASE("A heal goes to the member that misses the most, the role settling a near tie", "[BotHealProjectMath]")
{
    // a damage dealer projected at 20 percent comes before a tank at 45
    CHECK(HealUrgency(20.0f, 60.0f, 0.0f) > HealUrgency(45.0f, 60.0f, HEAL_TANK_POINTS));
    // alike, the tank and the healer come first
    CHECK(HealUrgency(45.0f, 60.0f, HEAL_TANK_POINTS) > HealUrgency(45.0f, 60.0f, 0.0f));
    CHECK(HealUrgency(45.0f, 60.0f, HEAL_HEALER_POINTS) > HealUrgency(45.0f, 60.0f, 0.0f));
    // both projected dead: the one at 28 percent before the healer at 88
    CHECK(HealUrgency(0.0f, 28.0f, 0.0f) > HealUrgency(0.0f, 88.0f, HEAL_HEALER_POINTS));
}

TEST_CASE("A heal that is larger on some members goes to one of them while nobody else is in danger", "[BotHealProjectMath]")
{
    float const dealer = HealUrgency(70.0f, 75.0f, 0.0f);
    // a little less hurt: yes; much less hurt: no
    CHECK(TakesBonusMember(dealer, 70.0f, 75.0f, HealUrgency(80.0f, 82.0f, 0.0f)));
    CHECK_FALSE(TakesBonusMember(dealer, 70.0f, 75.0f, HealUrgency(89.0f, 95.0f, 0.0f)));
    // the other is in danger, by its health now or the projected one
    CHECK_FALSE(TakesBonusMember(HealUrgency(45.0f, 60.0f, 0.0f), 45.0f, 60.0f, HealUrgency(50.0f, 60.0f, 0.0f)));
    CHECK_FALSE(TakesBonusMember(HealUrgency(60.0f, 45.0f, 0.0f), 60.0f, 45.0f, HealUrgency(60.0f, 55.0f, 0.0f)));
}

TEST_CASE("A heal that only restores health is cast on missing health", "[BotHealProjectMath]")
{
    // an instant heal at full health restores nothing, however much the member is projected to lose
    CHECK_FALSE(HealLandsWithRoom(100.0f, 40.0f, 0, 2500));
    CHECK_FALSE(HealLandsWithRoom(98.0f, 0.0f, 1500, 2500));
    // nearly full and not in danger: no; in danger: yes
    CHECK_FALSE(HealLandsWithRoom(95.0f, 70.0f, 0, 2500));
    CHECK(HealLandsWithRoom(95.0f, 45.0f, 0, 2500));
    CHECK(HealLandsWithRoom(90.0f, 85.0f, 0, 2500));
    CHECK(HealLandsWithRoom(60.0f, 80.0f, 0, 2500));
    // a cast lands on the health lost by then: 95 less 0.8 of the 25 points
    CHECK(HealLandsWithRoom(95.0f, 70.0f, 2000, 2500));
    CHECK_FALSE(HealLandsWithRoom(97.0f, 92.0f, 2000, 2500));
    // health that rises meanwhile does not count against the heal, a look-ahead of nothing reads the health now
    CHECK_FALSE(HealLandsWithRoom(95.0f, 100.0f, 2000, 2500));
    CHECK_FALSE(HealLandsWithRoom(95.0f, 70.0f, 2000, 0));
}

TEST_CASE("A hit at random members kills the member it takes whole", "[BotHealProjectMath]")
{
    CHECK(NextHitKills(43.0f, 60.0f));
    CHECK(NextHitKills(60.0f, 60.0f));
    CHECK_FALSE(NextHitKills(80.0f, 60.0f));
    CHECK_FALSE(NextHitKills(0.0f, 0.0f));
}

TEST_CASE("A member that a hit nothing answers would kill is healed up before it lands", "[BotHealProjectMath]")
{
    // the hurt one goes before a member projected at 60, the more hurt one first, a member about to fall before both
    CHECK(RankedBeforeOpenHit(66.0f, 90.0f, 5000) < 60.0f);
    CHECK(RankedBeforeOpenHit(44.0f, 90.0f, 5000) < RankedBeforeOpenHit(66.0f, 90.0f, 5000));
    CHECK(RankedBeforeOpenHit(66.0f, 20.0f, 5000) == 20.0f);
    // high enough already, too far ahead, landed
    CHECK(RankedBeforeOpenHit(95.0f, 90.0f, 5000) == 90.0f);
    CHECK(RankedBeforeOpenHit(66.0f, 90.0f, 9000) == 90.0f);
    CHECK(RankedBeforeOpenHit(66.0f, 90.0f, 0) == 90.0f);
}

TEST_CASE("A cone strikes the units inside its angle", "[BotHealProjectMath]")
{
    float const deg = 3.14159265f / 180.0f;
    CHECK(BotHealProjectMath::InCone(120.0f * deg, 0.0f));
    CHECK(BotHealProjectMath::InCone(120.0f * deg, 59.0f * deg));
    CHECK(BotHealProjectMath::InCone(120.0f * deg, -59.0f * deg));
    CHECK_FALSE(BotHealProjectMath::InCone(120.0f * deg, 61.0f * deg));
    CHECK_FALSE(BotHealProjectMath::InCone(120.0f * deg, 180.0f * deg));
    CHECK(BotHealProjectMath::InCone(120.0f * deg, 350.0f * deg));       // ten degrees off, the long way round
    CHECK_FALSE(BotHealProjectMath::InCone(120.0f * deg, -200.0f * deg));
    CHECK(BotHealProjectMath::InCone(0.0f, 180.0f * deg));               // no angle: the radius alone decides
}

TEST_CASE("The hits certain to land count whole, the others by how such forecasts scored", "[BotHealProjectMath]")
{
    CHECK(ScaledHitsPct(70.0f, 70.0f, 0.2f) == Catch::Approx(70.0f));
    CHECK(ScaledHitsPct(70.0f, 0.0f, 0.2f) == Catch::Approx(14.0f));
    CHECK(ScaledHitsPct(80.0f, 60.0f, 1.5f) == Catch::Approx(90.0f));
    // the shields a tank holds may leave less than the certain part
    CHECK(ScaledHitsPct(30.0f, 60.0f, 0.2f) == Catch::Approx(30.0f));
}

TEST_CASE("A chained cast strikes the members its jumps reach", "[BotHealProjectMath]")
{
    using BotHealProjectMath::ChainJumpShare;
    using BotHealProjectMath::ChainUnit;
    // A member that a grave hit may jump to counts on it once nobody holds the cast.
    CHECK(BotHealProjectMath::StruckShare(0.5f, true, 0.95f) == 1.0f);
    CHECK(BotHealProjectMath::StruckShare(0.5f, false, 0.95f) == 0.5f);
    CHECK(BotHealProjectMath::StruckShare(0.5f, true, 0.4f) == 0.5f);
    CHECK(BotHealProjectMath::StruckShare(0.0f, true, 0.95f) == 0.0f);
    std::vector<ChainUnit> const near = { { 3.0f, 0.0f }, { 0.0f, 5.0f } };
    // Two jumps for two members in reach: both are struck in full.
    CHECK(ChainJumpShare({ 0.0f, 0.0f }, near, 0, 2, 10.0f) == 1.0f);
    CHECK(ChainJumpShare({ 0.0f, 0.0f }, near, 1, 2, 10.0f) == 1.0f);
    // One jump for the two of them.
    CHECK(ChainJumpShare({ 0.0f, 0.0f }, near, 0, 1, 10.0f) == 0.5f);
    // The second jump starts at the member the first one struck; out of that reach nobody is.
    std::vector<ChainUnit> const line = { { 8.0f, 0.0f }, { 16.0f, 0.0f }, { 40.0f, 0.0f } };
    CHECK(ChainJumpShare({ 0.0f, 0.0f }, line, 1, 2, 10.0f) == 1.0f);
    CHECK(ChainJumpShare({ 0.0f, 0.0f }, line, 2, 2, 10.0f) == 0.0f);
    CHECK(ChainJumpShare({ 0.0f, 0.0f }, {}, 0, 2, 10.0f) == 0.0f);
    // From the first one alone, the second member stands too far off.
    CHECK(ChainJumpShare({ 0.0f, 0.0f }, line, 1, 2, 10.0f, true) == 0.0f);
    CHECK(ChainJumpShare({ 0.0f, 0.0f }, line, 0, 2, 10.0f, true) == 1.0f);
    // A jump is measured between the edges of the two, and in height as well.
    ChainUnit const player{ 0.0f, 0.0f, 0.0f, 1.5f };
    CHECK(ChainJumpShare(player, { { 11.4f, 0.0f, 0.0f, 1.5f } }, 0, 2, 10.0f) == 1.0f);
    CHECK(ChainJumpShare(player, { { 13.1f, 0.0f, 0.0f, 1.5f } }, 0, 2, 10.0f) == 0.0f);
    CHECK(ChainJumpShare(player, { { 11.4f, 0.0f, 8.0f, 1.5f } }, 0, 2, 10.0f) == 0.0f);
}

TEST_CASE("Between two hits of one cast a member is healed, beside what it was healed for before the first", "[BotHealProjectMath]")
{
    CHECK(HealBetweenHits(1000000.0f, 1000, 0.0f) == Approx(80000.0f));
    CHECK(HealBetweenHits(1000000.0f, 1000, 30.0f) == Approx(50000.0f));
    CHECK(HealBetweenHits(1000000.0f, 1000, 200.0f) == Approx(0.0f));
    CHECK(HealBetweenHits(1000000.0f, 5000, 0.0f) == Approx(0.0f));

    // three hits of 35 % a second apart on a member behind a shield of 15 %: it keeps 26 %, and with no shield 11 %
    CHECK(AfterWindow(1000000.0f, 1000000.0f, 0.0f, 1500, 150000.0f, 1050000.0f, 2000) == Approx(260000.0f));
    CHECK(AfterWindow(1000000.0f, 1000000.0f, 0.0f, 1500, 0.0f, 1050000.0f, 2000) == Approx(110000.0f));
    // one hit of 115 % kills through the same shield, and a window that lasts is no quick row of hits
    CHECK(AfterWindow(1000000.0f, 1000000.0f, 0.0f, 1500, 100000.0f, 1150000.0f, 0) < 0.0f);
    CHECK(AfterWindow(1000000.0f, 1000000.0f, 0.0f, 1500, 0.0f, 1050000.0f, 8000) < 0.0f);
    // hurt when it begins, healed until then
    CHECK(AfterWindow(500000.0f, 1000000.0f, 100000.0f, 2000, 0.0f, 300000.0f, 0) == Approx(400000.0f));
}

TEST_CASE("The hardest roll of a hit on a member: the shared mean with nothing of its own, then what it takes itself", "[BotHealProjectMath]")
{
    CHECK(HardestRoll(500.0f, { }) == Approx(575.0f));
    // one hit of its own counts a third
    CHECK(HardestRoll(500.0f, { 560.0f }) == Approx(520.0f * 1.15f));
    // a member that takes more than the others is read higher, one that takes less lower
    CHECK(HardestRoll(500.0f, { 580.0f, 600.0f, 620.0f, 600.0f }) > 640.0f);
    CHECK(HardestRoll(500.0f, { 430.0f, 440.0f, 450.0f, 440.0f }) < 540.0f);
    // never under what it has taken
    CHECK(HardestRoll(500.0f, { 700.0f }) == Approx(700.0f));
}

TEST_CASE("Heal projection: a creature's swings end when it is projected dead", "[bothealproject]")
{
    // 400 left at 100 a second.
    CHECK(LifetimeMs(400.0f, 500.0f, 5000) == 4000);
    // One hit a moment ago is no rate, and one that loses nothing lives on.
    CHECK(LifetimeMs(400.0f, 500.0f, 1000) == UINT32_MAX);
    CHECK(LifetimeMs(400.0f, 0.0f, 5000) == UINT32_MAX);

    BotTimeline::Entry entry;
    CHECK(entry.SwingWindowMs(500, 8000) == 8000);
    entry.EndMs = 4000;
    CHECK(entry.SwingWindowMs(500, 8000) == 3500);
    CHECK(entry.SwingWindowMs(500, 2000) == 2000);
    CHECK(entry.SwingWindowMs(4500, 2000) == 0);
}

TEST_CASE("Heal projection: a second weapon swings between the first one's swings", "[bothealproject]")
{
    CHECK(SwingEveryMs(2000, 0) == 2000);
    CHECK(SwingEveryMs(2000, 2000) == 1000);
    CHECK(SwingEveryMs(0, 0) == 1);
}

TEST_CASE("Heal projection: a circle reaches the edge of a member's body", "[bothealproject]")
{
    CHECK(InCircle(7.4f, 6.5f, 1.5f));
    CHECK_FALSE(InCircle(8.1f, 6.5f, 1.5f));
}

TEST_CASE("Heal projection: a carried aura lands its area as it ends, or at each tick", "[bothealproject]")
{
    CHECK(LandingsWithin(4000, 0, 0, 6000) == std::vector<uint32>{ 4000 });
    CHECK(LandingsWithin(8000, 0, 0, 6000).empty());
    CHECK(LandingsWithin(2500, 1000, 400, 6000) == std::vector<uint32>{ 400, 1400, 2400 });
    CHECK(LandingsWithin(8000, 1000, 500, 2000) == std::vector<uint32>{ 500, 1500 });
}

TEST_CASE("Heal projection: a victim that cannot avoid takes every swing whole until it can again", "[bothealproject]")
{
    // Four of ten swings land: the stream's average swing is 0.4 of a landed one.
    CHECK(SwingShare(0.4f, 0, 0) == Approx(1.0f));
    CHECK(SwingShare(0.4f, 3000, 2999) == Approx(2.5f));
    CHECK(SwingShare(0.4f, 3000, 3000) == Approx(1.0f));
    CHECK(SwingShare(1.0f, 3000, 0) == Approx(1.0f));
    CHECK(SwingShare(0.0f, 3000, 0) == Approx(1.0f));

    BotTimeline::Target target;
    target.HitUnreduced = 40.0f;
    target.LandedShare = 0.4f;
    CHECK(target.SwingAt(0) == Approx(40.0f));
    CHECK(target.SwingMean(500, 2000, 2.0f) == Approx(40.0f));
    target.HelplessMs = 3000;
    CHECK(target.SwingAt(0) == Approx(100.0f));
    CHECK(target.SwingMean(500, 2000, 2.0f) == Approx(100.0f));
    CHECK(target.SwingMean(2000, 2000, 2.0f) == Approx(70.0f));       // the second comes after the stun
    CHECK(target.SwingMean(2000, 2000, 1.25f) == Approx(88.0f));
}

TEST_CASE("Heal projection: a redirect hands its caster damage until the caster would fall below the redirect's end", "[bothealproject]")
{
    CHECK(HandedLeft(100.0f, 100.0f, 20.0f, 0.0f, 20.0f) == Approx(20.0f));
    CHECK(HandedLeft(100.0f, 100.0f, 20.0f, 60.0f, 20.0f) == Approx(20.0f));
    CHECK(HandedLeft(100.0f, 100.0f, 20.0f, 70.0f, 20.0f) == Approx(0.0f));
    CHECK(HandedLeft(35.0f, 100.0f, 20.0f, 0.0f, 20.0f) == Approx(0.0f));
}

TEST_CASE("Heal projection: a creature that burns the party strikes until the damage ordered on it has it dead", "[bothealproject]")
{
    // Nobody is ordered on it: it lives on.
    CHECK(OrderedDeathMs(400000.0f, 0.0f, 0) == UINT32_MAX);
    // One dealer in reach, and two that begin a second from now.
    CHECK(OrderedDeathMs(400000.0f, 100000.0f, 0) == 4000);
    CHECK(OrderedDeathMs(400000.0f, 200000.0f, 1000) == 3000);

    // Every 2.5 s, the first now due in 2.5 s, over the next 6 s.
    CHECK(StrikesWithin(2500, 2500, UINT32_MAX, 6000) == 2);
    CHECK(StrikesWithin(100, 2500, UINT32_MAX, 6000) == 3);
    CHECK(StrikesWithin(2500, 2500, 4000, 6000) == 1);      // dead before the second
    CHECK(StrikesWithin(2500, 2500, 2500, 6000) == 0);      // dead before the first
    CHECK(StrikesWithin(7000, 8000, UINT32_MAX, 6000) == 0);
    CHECK(StrikesWithin(1000, 0, UINT32_MAX, 6000) == 0);
}
