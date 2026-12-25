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
#include "BotGatherKit.h"
#include "BotHealProjectMath.h"
#include "BotTankRules.h"

using namespace BotTankRules;
using Catch::Approx;

TEST_CASE("Tank tools: the reach of a draw is the tagging ability's range and the creature's reach", "[bottankrules]")
{
    REQUIRE(DrawYd(15.0f) == Approx(17.0f));    // Keg Smash
    REQUIRE(DrawYd(30.0f) == Approx(32.0f));    // Death's Caress
    REQUIRE(DrawYd(0.0f) == Approx(17.0f));     // no gather row
}

TEST_CASE("Tank tools: the Brewmaster's dash and speed pacing is the same as with fixed constants", "[bottankrules]")
{
    // The last leg's length for a Roll of 15 yd with a draw from Keg Smash.
    REQUIRE(BotGatherKit::LongLegYd(true, 20.0f, 15.0f, DrawYd(15.0f)) == Approx(32.0f));
    REQUIRE(BotGatherKit::LongLegYd(false, 20.0f, 15.0f, 0.0f) == Approx(20.0f));
    // Tiger's Lust has no charges: it is kept for the walk back in the draw's last ten seconds.
    REQUIRE(SpeedKeepSec(-1, 10.0f) == Approx(10.0f));
    REQUIRE(BotGatherKit::SpeedPace(true, 3, false, 2, 6.0f, SpeedKeepSec(-1, 10.0f)) == BotGatherKit::Pace::KeepCharge);
    // With two charges banked one is spent on the way.
    REQUIRE(BotGatherKit::SpeedPace(true, 3, false, 2, 6.0f, SpeedKeepSec(2, 10.0f)) == BotGatherKit::Pace::Pack);
    REQUIRE(BotGatherKit::SpeedPace(true, 3, false, 2, 6.0f, SpeedKeepSec(1, 10.0f)) == BotGatherKit::Pace::KeepCharge);
}

TEST_CASE("Tank tools: an own heal belongs to the cast it began within", "[bottankrules]")
{
    OwnHeals heals;
    heals.Heal(500.0, 900);                     // before any cast
    heals.Cast(49998, 1000);
    heals.Heal(180000.0, 1000);
    heals.Heal(2000.0, 1000);                   // the leech of the same strike
    REQUIRE(heals.Read(1050).empty());          // its heals may still come
    REQUIRE(heals.Read(1200).size() == 1);
    REQUIRE(heals.Read(1200)[0].Spell == 49998);
    REQUIRE(heals.Read(1200)[0].Heal == Approx(182000.0));
    heals.Heal(90000.0, 1500);                  // a periodic heal later
    heals.Cast(206930, 2000);                   // no heal: no row
    heals.Cast(49998, 3500);
    heals.Heal(382000.0, 3500);
    std::vector<OwnHeals::Row> const& rows = heals.Read(4000);
    REQUIRE(rows.size() == 1);
    REQUIRE(rows[0].Heal == Approx(282000.0));
    REQUIRE(rows[0].Casts == 2);
}

TEST_CASE("Tank tools: a heal over time is the sum of its cast's ticks", "[bottankrules]")
{
    OwnHeals heals;
    heals.Heal(500.0, 900, 143924);             // never cast: no row
    heals.Cast(22842, 1000);
    heals.Heal(100000.0, 2000, 22842);
    heals.Cast(192081, 2500);                   // another cast between the ticks
    heals.Heal(100000.0, 3000, 22842);
    heals.Heal(100000.0, 4000, 22842);
    REQUIRE(heals.Read(4200).size() == 1);
    REQUIRE(heals.Read(4200)[0].Spell == 22842);
    REQUIRE(heals.Read(4200)[0].Heal == Approx(300000.0));
    heals.Cast(22842, 10000);
    heals.Heal(110000.0, 11000, 22842);         // a running cast never lowers the average
    REQUIRE(heals.Read(11200)[0].Heal == Approx(300000.0));
}

TEST_CASE("Tank tools: a charge spell comes back by its charges", "[bottankrules]")
{
    REQUIRE(EffectiveRecoveryMs(0, 0, 0) == 0);                 // no cooldown, no charges
    REQUIRE(EffectiveRecoveryMs(1000, 30000, 2) == 15000);
    REQUIRE(EffectiveRecoveryMs(1000, 36000, 1) == 36000);
    REQUIRE(EffectiveRecoveryMs(25000, 0, 0) == 25000);
    REQUIRE(CountsAsOwnHeal(30.0f, EffectiveRecoveryMs(1000, 36000, 2)));
}

TEST_CASE("Tank tools: small heals and emergency heals are not the tank's answer", "[bottankrules]")
{
    REQUIRE(CountsAsOwnHeal(11.0f, 0));
    REQUIRE_FALSE(CountsAsOwnHeal(3.0f, 0));
    REQUIRE_FALSE(CountsAsOwnHeal(100.0f, 252000));
}

TEST_CASE("Tank tools: the ready heal raises only the tank's own part and never above the loss", "[bottankrules]")
{
    REQUIRE(HealGainPct(20.0f, 5.0f, 11.0f, 40.0f) == Approx(26.0f));
    REQUIRE(HealGainPct(20.0f, 15.0f, 11.0f, 40.0f) == Approx(20.0f));  // the window holds more
    REQUIRE(HealGainPct(0.0f, 0.0f, 25.0f, 4.0f) == Approx(4.0f));
    REQUIRE(HealGainPct(12.0f, 0.0f, 0.0f, 40.0f) == Approx(12.0f));    // no heal ready
}

TEST_CASE("Tank tools: live shields take the hits before health", "[bottankrules]")
{
    // No shield: the shares alone, as the projection's own sum.
    REQUIRE(LossThroughShieldsPct(30.0f, 0.5f, 10.0f, 0.8f, 0.0f, 0.0f)
        == Approx(BotHealProjectMath::ProjectedLossPct(0.0f, 30.0f, 0.5f, 10.0f, 0.8f, 0.0f)));
    // A Blood Shield takes physical hits only.
    REQUIRE(LossThroughShieldsPct(30.0f, 1.0f, 10.0f, 1.0f, 25.0f, 0.0f) == Approx(15.0f));
    // The share already holds past shields: the larger absorb counts, never both.
    REQUIRE(LossThroughShieldsPct(30.0f, 0.5f, 0.0f, 1.0f, 10.0f, 0.0f) == Approx(15.0f));
    // A shield for every hit goes to the physical ones first.
    REQUIRE(LossThroughShieldsPct(10.0f, 1.0f, 20.0f, 1.0f, 0.0f, 15.0f) == Approx(15.0f));
}

TEST_CASE("Tank rules: an impact is taken in melee reach of the target where the two overlap", "[bottankrules]")
{
    // The target 10.9 yd from the centre, reached from 9.9 yd: a yard towards it.
    auto const step = SoakSpotInReach(0.0f, 0.0f, 2.5f, 10.9f, 0.0f, 9.9f);
    REQUIRE(step.has_value());
    REQUIRE(step->first == Approx(1.0f));
    REQUIRE(step->second == Approx(0.0f));
    // In reach from the centre already, and out of reach from all of it.
    auto const centre = SoakSpotInReach(3.0f, 4.0f, 2.5f, 3.0f, 9.0f, 9.9f);
    REQUIRE(centre.has_value());
    REQUIRE(centre->second == Approx(4.0f));
    REQUIRE_FALSE(SoakSpotInReach(0.0f, 0.0f, 2.5f, 20.0f, 0.0f, 9.9f).has_value());
}

TEST_CASE("Gather walk: a loose creature is taken back from the walk while a cast can turn it", "[bottankrules]")
{
    LooseCreature loose{ 20.0f, 30.0f, true, true, 0 };
    REQUIRE(TakesBack(loose) == TakeBack::Runs);
    // One strike's time goes by with no taunt or pull ready: the puller turns back to it.
    loose.LooseMs = TAKE_BACK_STRIKE_MS;
    REQUIRE(TakesBack(loose) == TakeBack::Runs);
    loose.Ready = false;
    REQUIRE(TakesBack(loose) == TakeBack::Turns);
    // A taunt that stays ready turned nothing (an immune creature).
    loose.Ready = true;
    loose.LooseMs = TAKE_BACK_RUN_MS;
    REQUIRE(TakesBack(loose) == TakeBack::Turns);
}

TEST_CASE("Gather walk: the puller turns back to a loose creature its casts do not reach", "[bottankrules]")
{
    REQUIRE(TakesBack({ 31.0f, 30.0f, true, true, 0 }) == TakeBack::Turns);
    REQUIRE(WalksOnForDraw(0.6f));
    REQUIRE_FALSE(WalksOnForDraw(0.5f));
    // a member in good health brings it along
    REQUIRE(TakesBack({ 31.0f, 30.0f, true, true, 9000, 100.0f }) == TakeBack::Runs);
    REQUIRE(TakesBack({ 31.0f, 30.0f, true, true, 9000, 59.0f }) == TakeBack::Turns);
    REQUIRE(TakesBack({ 20.0f, 30.0f, false, true, 0 }) == TakeBack::Turns);
    // A tank with no taunt.
    REQUIRE(TakesBack({ 5.0f, 0.0f, true, false, 0 }) == TakeBack::Turns);
}

TEST_CASE("Gather: the ground strike opens on three waiting creatures, the ranged strike on fewer", "[bottankrules]")
{
    REQUIRE(DrawsWith({ .InArea = 3, .HasStrike = true, .StrikeReady = true }) == DrawWith::Area);
    REQUIRE(DrawsWith({ .InArea = 2, .HasStrike = true, .StrikeReady = true }) == DrawWith::Strike);
    REQUIRE(DrawsWith({ .InArea = 0, .HasStrike = true, .StrikeReady = true, .FromAfar = true }) == DrawWith::Strike);
    REQUIRE(DrawsWith({ .InArea = 5 }) == DrawWith::Area);
}

TEST_CASE("Gather: the taunt and the pull are kept for loose creatures while the class has a ranged strike", "[bottankrules]")
{
    // The strike is out of range or cools down: the puller runs into the pack.
    REQUIRE(DrawsWith({ .HasStrike = true }) == DrawWith::None);
    // The way ends outside the creature's notice, or the stand is behind the puller.
    REQUIRE(DrawsWith({ .HasStrike = true, .FromAfar = true }) == DrawWith::Tool);
    // A tank with a short tag or none draws with its taunt.
    REQUIRE(DrawsWith({}) == DrawWith::Tool);
    // Beside a creature that stays behind unless it is hit nothing is struck.
    REQUIRE(DrawsWith({ .InArea = 3, .HasStrike = true, .StrikeReady = true, .Apart = true }) == DrawWith::Tool);
    REQUIRE(ReachesLikeTaunt(30.0f, 30.0f));
    REQUIRE_FALSE(ReachesLikeTaunt(15.0f, 30.0f));
    REQUIRE_FALSE(ReachesLikeTaunt(0.0f, 0.0f));
}

TEST_CASE("Gather: the puller runs into the pack it struck, not where a step nearer wakes others", "[bottankrules]")
{
    REQUIRE(RunsIn(DrawWith::Strike, false, true));
    REQUIRE(RunsIn(DrawWith::Area, false, true));
    REQUIRE_FALSE(RunsIn(DrawWith::Strike, true, true));
    REQUIRE_FALSE(RunsIn(DrawWith::Tool, false, true));
    // A tank whose walk has no area strike holds the pack from its strike's range.
    REQUIRE_FALSE(RunsIn(DrawWith::Strike, false, false));
}

TEST_CASE("Gather: the taunt draws where the ranged strike comes back too late", "[bottankrules]")
{
    // Avenger's Shield with 12 s left, 28 yd to the pack.
    REQUIRE(StrikeComesLate(12.0f, 28.0f, 8.4f));
    REQUIRE(DrawsWith({ .HasStrike = true, .StrikeAway = true }) == DrawWith::Tool);
    // A strike that is back on the way keeps the taunt, and a ready one is cast.
    REQUIRE_FALSE(StrikeComesLate(2.0f, 28.0f, 8.4f));
    REQUIRE_FALSE(StrikeComesLate(0.0f, 0.0f, 8.4f));
    REQUIRE(DrawsWith({ .InArea = 3, .HasStrike = true, .StrikeAway = true }) == DrawWith::Area);
}

TEST_CASE("Gather: the ground strike of the draw is back at the stand", "[bottankrules]")
{
    REQUIRE(AreaBackAtStand(15.0f, 14.0f));
    REQUIRE(AreaBackAtStand(15.0f, 11.0f));
    REQUIRE_FALSE(AreaBackAtStand(15.0f, 6.0f));
}

TEST_CASE("Gather: the ground strike is on the stand before a followed puller is", "[bottankrules]")
{
    REQUIRE(AreaAheadOfStand(2.0f, 8));
    REQUIRE_FALSE(AreaAheadOfStand(5.0f, 8));   // the ground would be half gone
    REQUIRE_FALSE(AreaAheadOfStand(0.1f, 8));   // it stands: the rotation's own rule casts it
    REQUIRE_FALSE(AreaAheadOfStand(2.0f, 2));
}
