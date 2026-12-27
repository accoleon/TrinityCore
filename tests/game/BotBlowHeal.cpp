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

#include "BotBlowHeal.h"
#include "BotHealProjectMath.h"
#include <limits>
#include <string>

using namespace BotBlowHeal;

namespace
{
    Config const CONFIG;
}

TEST_CASE("BotBlowHeal: what a member misses before a blow", "[BotBlowHeal]")
{
    // 716k of 1100k with poison under way, a blow of 848k.
    Standing standing = StandingOf({ 716.0f, 1100.0f, 0.0f, 848.0f, 100.0f, 0.0f }, CONFIG);
    REQUIRE(standing.Before == 616.0f);
    REQUIRE(standing.Short == Catch::Approx(881.0f - 616.0f));
    REQUIRE(!standing.Beyond);

    // Absorbs take the poison first, then the blow.
    standing = StandingOf({ 716.0f, 1100.0f, 300.0f, 848.0f, 100.0f, 0.0f }, CONFIG);
    REQUIRE(standing.Before == 716.0f);
    REQUIRE(standing.Need == Catch::Approx(681.0f));
    REQUIRE(standing.Short == 0.0f);

    // Healing fills no more than the maximum health.
    standing = StandingOf({ 1000.0f, 1100.0f, 0.0f, 1200.0f, 0.0f, 500.0f }, CONFIG);
    REQUIRE(standing.Beyond);
    REQUIRE(standing.Before == 1100.0f);
    REQUIRE(standing.Short == 0.0f);
}

TEST_CASE("BotBlowHeal: the hit of the damage under way that takes the last health", "[BotBlowHeal]")
{
    std::vector<Beat> const ticks = { { 1000, 16.0f }, { 2000, 16.0f }, { 3000, 16.0f }, { 5000, 16.0f }, { 6000, 16.0f } };
    REQUIRE(DrainedBy(14.0f, 100.0f, 0.0f, ticks, CONFIG) == 0);
    REQUIRE(DrainedBy(40.0f, 100.0f, 0.0f, ticks, CONFIG) == 2);
    REQUIRE(DrainedBy(40.0f, 100.0f, 10.0f, ticks, CONFIG) == 3);
    REQUIRE(DrainedBy(70.0f, 100.0f, 0.0f, ticks, CONFIG) == 4);
    REQUIRE(DrainedBy(30.0f, 100.0f, 0.0f, { { 1000, 16.0f }, { CONFIG.DrainMs + 1, 16.0f } }, CONFIG) == std::nullopt);      // past the time looked at
    REQUIRE(DrainedBy(30.0f, 100.0f, 0.0f, { { 500, -20.0f }, { 1000, 45.0f } }, CONFIG) == std::nullopt);
}

TEST_CASE("BotBlowHeal: the heal picked before a blow", "[BotBlowHeal]")
{
    std::vector<float> const shorts = { 260.0f, 100.0f };
    std::vector<Heal> const heals = { { 1, 0, 2000, { 300.0f, 0.0f } }, { 2, 0, 0, { 120.0f, 0.0f } }, { 3, 1, 0, { 0.0f, 120.0f } } };
    REQUIRE(Pick(shorts, heals, 5000, CONFIG) == 0);        // both save one: 260 in 2 s before 100 in 1 s
    REQUIRE(Pick(shorts, heals, 2100, CONFIG) == 2);        // the long one no longer lands
    REQUIRE(Pick({ 260.0f, 0.0f }, heals, 1000, CONFIG) == 1);
    REQUIRE(!Pick({ 0.0f, 0.0f }, heals, 5000, CONFIG));
    REQUIRE(!Pick(shorts, heals, 100, CONFIG));

    // The healer comes before another member as short as it.
    std::vector<Heal> const same = { { 1, 0, 0, { 300.0f, 0.0f } }, { 1, 1, 0, { 0.0f, 300.0f } } };
    REQUIRE(Pick({ 260.0f, 260.0f }, same, 2000, CONFIG) == 0);
    REQUIRE(Pick({ 260.0f, 260.0f }, same, 2000, CONFIG, 1) == 1);
    REQUIRE(Pick({ 900.0f, 900.0f }, same, 2000, CONFIG, 1) == 1);
}

TEST_CASE("BotBlowHeal: a bleed's rest is healed from its first tick on", "[BotBlowHeal]")
{
    // Eleven ticks of 16: the sixth kills a member nobody heals.
    std::vector<Beat> bleed;
    for (uint32 k = 1; k <= 10; ++k)
        bleed.push_back({ k * 1000, 16.0f });
    REQUIRE(DrainedBy(84.0f, 100.0f, 0.0f, bleed, CONFIG) == 5);
    REQUIRE(StandingOf({ 84.0f, 100.0f, 0.0f, 16.0f, 80.0f, 0.0f }, CONFIG).Short == Catch::Approx(15.0f));
    // A heal takes in what is missing by the time it lands.
    REQUIRE(TakenIn(40.0f, 84.0f, 100.0f, 16.0f, 0) == Catch::Approx(16.0f));
    REQUIRE(TakenIn(40.0f, 84.0f, 100.0f, 16.0f, 1000) == Catch::Approx(32.0f));
    REQUIRE(TakenIn(20.0f, 50.0f, 100.0f, 16.0f, 1000) == 20.0f);

    // A heal on a member that has nothing missing waits, unless the blow is near and it fills some.
    REQUIRE(Wasted(0.0f, 40.0f, 1000, CONFIG));
    REQUIRE(Wasted(10.0f, 40.0f, 5000, CONFIG));
    REQUIRE(!Wasted(10.0f, 40.0f, 1500, CONFIG));
    REQUIRE(!Wasted(20.0f, 40.0f, 5000, CONFIG));

    // The member that dies first comes first, with those that die about then.
    REQUIRE(FirstOf({ 7000, 1500, 3900 }, CONFIG) == std::vector<bool>{ false, true, true });
    REQUIRE(FirstOf({}, CONFIG).empty());
}

TEST_CASE("BotBlowHeal: a cast nobody needs is dropped only when it costs the heal", "[BotBlowHeal]")
{
    std::vector<float> const shorts = { 260.0f };
    REQUIRE(DropsCast(shorts, { 0.0f }, 1500, 1500, 2500, CONFIG));
    REQUIRE(!DropsCast(shorts, { 0.0f }, 500, 1500, 2500, CONFIG));      // another heal still fits after it
    REQUIRE(!DropsCast(shorts, { 50.0f }, 1500, 1500, 2500, CONFIG));    // it helps
    REQUIRE(!DropsCast(shorts, { 0.0f }, 1500, 1500, 1000, CONFIG));     // nothing lands in time
    REQUIRE(!DropsCast({ 0.0f }, { 0.0f }, 1500, 1500, 2500, CONFIG));
}

// Health in percent; the beats are ms from the strike of a Hearty Bellow, its ticks with those of Toxic Spores.
TEST_CASE("BotBlowHeal: the ticks after a strike are ordered healed until the last health", "[BotBlowHeal]")
{
    // 75 taken, 40 back at once, then ticks of 13 to 16 and spores of 16: gone after 3 s.
    std::vector<Beat> const spored = { { 220, 16.0f }, { 1000, 13.0f }, { 2000, 13.0f }, { 2220, 16.0f }, { 3000, 15.0f } };
    REQUIRE(DrainedBy(65.0f, 100.0f, 0.0f, spored, CONFIG) == 4);
    // 87 taken, 79 left with the heals of that second: the fifth tick kills.
    std::vector<Beat> const ticks = { { 1000, 16.0f }, { 2000, 11.0f }, { 2000, 16.0f }, { 3000, 16.0f }, { 4000, 16.0f }, { 5000, 15.0f } };
    REQUIRE(DrainedBy(79.0f, 100.0f, 0.0f, ticks, CONFIG) == 5);
    // 95 taken, 13 left: the first tick kills, within reach of an instant heal only.
    std::vector<Beat> const first = { { 1000, 14.0f }, { 2000, 14.0f } };
    REQUIRE(DrainedBy(13.0f, 100.0f, 0.0f, first, CONFIG) == 0);
    std::vector<Heal> const heals = { { 1, 0, 1200, { 30.0f } }, { 2, 0, 0, { 9.0f } } };
    REQUIRE(Pick({ 4.0f }, heals, 1000, CONFIG) == 1);
}

TEST_CASE("BotBlowHeal: a blow's whole train against the healing that lands between its ticks", "[BotBlowHeal]")
{
    std::vector<Beat> after;
    for (uint32 k = 1; k <= 9; ++k)
        after.push_back({ k * 1000, 15.0f });
    REQUIRE(TrainOf(50.0f, {}, { 5.0f, 1000 }) == 50.0f);
    REQUIRE(TrainOf(50.0f, after, { 0.0f, 0 }) == Catch::Approx(185.0f));
    REQUIRE(TrainOf(50.0f, after, { 10.0f, 1000 }) == Catch::Approx(50.0f + 9 * 15.0f - 80.0f));
    // Healing that outruns the ticks from its first moment on: only the strike and the tick before it count.
    REQUIRE(TrainOf(50.0f, after, { 20.0f, 1000 }) == Catch::Approx(65.0f));

    // Strike and ticks beyond the healing: the member is not saved by healing alone.
    REQUIRE(StandingOf({ 100.0f, 100.0f, 0.0f, TrainOf(88.0f, after, { 5.0f, 1000 }), 0.0f, 0.0f }, CONFIG).Beyond);
    REQUIRE(!StandingOf({ 100.0f, 100.0f, 0.0f, TrainOf(50.0f, after, { 13.0f, 1000 }), 0.0f, 0.0f }, CONFIG).Beyond);
    // A member short by less than what it keeps to spare takes no heal.
    REQUIRE(StandingOf({ 98.0f, 100.0f, 0.0f, 150.0f, 0.0f, 0.0f }, CONFIG).Short == 0.0f);
    REQUIRE(StandingOf({ 90.0f, 100.0f, 0.0f, 150.0f, 0.0f, 0.0f }, CONFIG).Short == Catch::Approx(10.0f));
}

TEST_CASE("BotBlowHeal: a death is sure only against the healing under way and the next heal", "[BotBlowHeal]")
{
    std::vector<Beat> const hit = { { 1500, 60.0f } };
    REQUIRE(DiesSoon(57.0f, 100.0f, 0.0f, hit, std::nullopt, CONFIG));
    REQUIRE(!DiesSoon(57.0f, 100.0f, 5.0f, hit, std::nullopt, CONFIG));
    REQUIRE(!DiesSoon(57.0f, 100.0f, 0.0f, { { 1500, 60.0f }, { 500, -10.0f } }, std::nullopt, CONFIG));    // a heal on its way
    REQUIRE(!DiesSoon(57.0f, 100.0f, 0.0f, hit, Beat{ 1200, 20.0f }, CONFIG));
    REQUIRE(DiesSoon(57.0f, 100.0f, 0.0f, hit, Beat{ 1800, 20.0f }, CONFIG));                               // it lands after the hit
    REQUIRE(!DiesSoon(57.0f, 100.0f, 0.0f, { { 2500, 60.0f } }, std::nullopt, CONFIG));                     // too far ahead
    REQUIRE(!DiesSoon(57.0f, 100.0f, 0.0f, {}, std::nullopt, CONFIG));
}

TEST_CASE("BotBlowHeal: an ordered dispel goes before a heal that gives less than the aura takes", "[BotBlowHeal]")
{
    // The heal gives 100 of the 150 missing: an aura that takes more goes first, one that takes less waits.
    Heal const heal{ 19750, 0, 1500, { 100.0f, 0.0f } };
    CHECK(DispelFirst(240.0f, heal, { 150.0f, 0.0f }, { 5000, 9000 }, {}, CONFIG));
    CHECK_FALSE(DispelFirst(80.0f, heal, { 150.0f, 0.0f }, { 5000, 9000 }, {}, CONFIG));
    // What it gives beyond the missing health counts nothing.
    CHECK(DispelFirst(80.0f, heal, { 60.0f, 0.0f }, { 5000, 9000 }, {}, CONFIG));
    // It saves a member from a blow that leaves no time for both; with time for both, or saving nobody, the dispel goes first.
    CHECK_FALSE(DispelFirst(240.0f, heal, { 90.0f, 0.0f }, { 2000, 9000 }, {}, CONFIG));
    CHECK(DispelFirst(240.0f, heal, { 90.0f, 0.0f }, { 3000, 9000 }, {}, CONFIG));
    CHECK(DispelFirst(240.0f, heal, { 150.0f, 0.0f }, { 2000, 9000 }, {}, CONFIG));
    CHECK(DispelFirst(240.0f, heal, { 90.0f, 0.0f }, { 1000, 9000 }, {}, CONFIG));
}

TEST_CASE("BotBlowHeal: what an aura's own ticks take from its bearer is no reason to heal it before the dispel", "[BotBlowHeal]")
{
    // The heal would save the bearer from the aura's ticks alone, and leaves no time for the dispel first: the dispel saves it too.
    Heal const heal{ 19750, 0, 1500, { 100.0f, 0.0f } };
    CHECK_FALSE(DispelFirst(240.0f, heal, { 90.0f, 0.0f }, { 2000, 9000 }, {}, CONFIG));
    CHECK(DispelFirst(240.0f, heal, { 90.0f, 0.0f }, { 2000, 9000 }, { 90.0f, 0.0f }, CONFIG));
    CHECK(DispelFirst(240.0f, heal, { 90.0f, 0.0f }, { 2000, 9000 }, { 120.0f, 0.0f }, CONFIG));
    // Something else takes a part of it: the heal still comes first.
    CHECK_FALSE(DispelFirst(240.0f, heal, { 90.0f, 0.0f }, { 2000, 9000 }, { 60.0f, 0.0f }, CONFIG));
    // Another member's shortfall is not the aura's.
    Heal const other{ 19750, 1, 1500, { 0.0f, 100.0f } };
    CHECK_FALSE(DispelFirst(240.0f, other, { 90.0f, 90.0f }, { 2000, 2000 }, { 90.0f, 0.0f }, CONFIG));
}

TEST_CASE("BotBlowHeal: a cast that keeps nobody alive is broken for a deadly dispel", "[BotBlowHeal]")
{
    CHECK(DispelBreaksCast(1400, false));
    CHECK_FALSE(DispelBreaksCast(1400, true));
    CHECK_FALSE(DispelBreaksCast(400, false));      // it ends in a moment
}

TEST_CASE("BotBlowHeal: the dispel of an aura that kills its bearer goes before the heal on the falling tank", "[BotBlowHeal]")
{
    // The tank dies in 5.8 s, the aura takes more than twice the bearer's health.
    CHECK(DeadlyDispelFirst(231.0f, 60.0f, { 5782, 1101 }, CONFIG));
    CHECK(DeadlyDispelFirst(60.0f, 60.0f, { 5782, 1101 }, CONFIG));
    // The bearer lives through the aura, or nothing is ordered.
    CHECK_FALSE(DeadlyDispelFirst(59.0f, 60.0f, { 5782, 1101 }, CONFIG));
    CHECK_FALSE(DeadlyDispelFirst(0.0f, 0.0f, { 5782, 1101 }, CONFIG));
    // The tank would not live until the heal after the dispel.
    CHECK_FALSE(DeadlyDispelFirst(231.0f, 60.0f, { 2200, 1101 }, CONFIG));
}

TEST_CASE("BotBlowHeal: the member a heal to full goes to", "[BotBlowHeal]")
{
    Falling const tank{ 40.0f, true, true, false, true }, mage{ 10.0f, true, false, false, false }, healer{ 15.0f, true, false, true, false };
    CHECK(FullHealOn({ mage, tank }) == 1);                                     // the tank before a lower member
    CHECK(FullHealOn({ mage, healer }) == 0);                                   // else the lowest
    CHECK(!FullHealOn({ { 30.0f, false, true, false, true } }));                // low, but the next heal turns it
    CHECK(!FullHealOn({ { FULL_HEAL_PCT + 1.0f, true, true, false, true } }));  // half the heal would go over
    // A threatened tank keeps it from the others, not from the healer.
    Falling const threatened{ 70.0f, false, true, false, true };
    CHECK(!FullHealOn({ mage, threatened }));
    CHECK(FullHealOn({ mage, threatened, healer }) == 2);
    CHECK(!FullHealOn({}));
}

TEST_CASE("BotBlowHeal: why a low member gets no heal to full", "[BotBlowHeal]")
{
    FullHealFacts const free;
    CHECK(NoFullHeal(free) == nullptr);
    auto const why = [&](auto&& change) { FullHealFacts facts = free; change(facts); return std::string(NoFullHeal(facts)); };
    CHECK(why([](FullHealFacts& facts) { facts.Ready = false; }) == "recovers");
    CHECK(why([](FullHealFacts& facts) { facts.Bars = true; }) == "barred");
    CHECK(why([](FullHealFacts& facts) { facts.Acts = false; }) == "cannot_act");
    CHECK(why([](FullHealFacts& facts) { facts.Reach = false; }) == "out_of_reach");
    CHECK(why([](FullHealFacts& facts) { facts.Sight = false; }) == "no_sight");
    CHECK(why([](FullHealFacts& facts) { facts.Targets = false; }) == "parted");
    CHECK(why([](FullHealFacts& facts) { facts.Free = false; }) == "held");
    CHECK(why([](FullHealFacts& facts) { facts.TankFirst = true; }) == "tank_threatened");
    CHECK(why([](FullHealFacts& facts) { facts.Dies = false; }) == "lives");
    // One that has not recovered is named first: nothing else matters then.
    CHECK(why([](FullHealFacts& facts) { facts.Ready = facts.Dies = facts.Reach = false; }) == "recovers");
}

TEST_CASE("BotBlowHeal: a heal that lands after the member's own ticks have killed it is not picked", "[BotBlowHeal]")
{
    // A member at 4 percent, a tick of 19 in 530 ms, the blow in 2940: the larger heal takes 1293 ms, the small one none.
    std::vector<Beat> const ticks = { { 530, 19.0f }, { 1530, 19.0f } };
    std::optional<std::size_t> const last = DrainedBy(4.0f, 100.0f, 0.0f, ticks, CONFIG);
    REQUIRE(last == 0);
    std::vector<Heal> const heals = { { 1, 0, 1293, { 30.0f }, false, 30.0f }, { 2, 0, 0, { 18.0f }, false, 18.0f } };
    CHECK(Pick({ 90.0f }, heals, 2940, CONFIG) == 0);
    CHECK(Pick({ 90.0f }, heals, ticks[*last].Ms, CONFIG) == 1);
}

TEST_CASE("BotBlowHeal: the health of a falling member runs out by its loss and its healing", "[BotBlowHeal]")
{
    CHECK(RunsOutMs(96.0f, 28.0f, 12.0f) == 6000);
    CHECK(RunsOutMs(48.0f, 28.0f, 12.0f) == 3000);
    CHECK(RunsOutMs(48.0f, 12.0f, 12.0f) == std::numeric_limits<uint32>::max());
    CHECK(RunsOutMs(0.0f, 20.0f, 0.0f) == 0);
}

TEST_CASE("BotBlowHeal: the next heal goes on the falling tank unless another member dies by it", "[BotBlowHeal]")
{
    // The other lives until its own heal after the tank's: the tank has the time between.
    CHECK(TankFirst({ 6000, 1300 }, { { 4000, 1200 } }, CONFIG));
    CHECK(TankFirst({ 2000, 1300 }, { { 4000, 1200 } }, CONFIG));
    // Now it does not, and the tank lives until the heal after it.
    CHECK_FALSE(TankFirst({ 6000, 1300 }, { { 2600, 1200 } }, CONFIG));
    // One of the two dies: the party lives by its tank, when a heal still reaches it.
    CHECK(TankFirst({ 2500, 1300 }, { { 2600, 1200 } }, CONFIG));
    CHECK_FALSE(TankFirst({ 1400, 1300 }, { { 2600, 1200 } }, CONFIG));
    // Each of the others needs its own cast: two that die together leave the tank no time, one after the other they do.
    CHECK_FALSE(TankFirst({ 9000, 1300 }, { { 3000, 1200 }, { 3000, 1200 } }, CONFIG));
    CHECK(TankFirst({ 9000, 1300 }, { { 5000, 1200 }, { 3000, 1200 } }, CONFIG));
    CHECK(TankFirst({ 6000, 1300 }, {}, CONFIG));
    CHECK(HealsAll(0, { { 3000, 1200 }, { 1400, 1200 } }, CONFIG));
    CHECK_FALSE(HealsAll(1000, { { 3000, 1200 }, { 1400, 1200 } }, CONFIG));
}

TEST_CASE("Blow heal: a cast on a member at full health waits for its first loss", "[botblowheal]")
{
    REQUIRE(WaitsForLoss(100.0f, 100.0f, 1400, 5500, CONFIG));
    REQUIRE(!WaitsForLoss(99.0f, 100.0f, 1400, 5500, CONFIG));
    // a cast begun a second later would land after the blow
    REQUIRE(!WaitsForLoss(100.0f, 100.0f, 1400, 2500, CONFIG));
    REQUIRE(!WaitsForLoss(100.0f, 100.0f, 0, 5500, CONFIG));
}

TEST_CASE("BotBlowHeal: the heal under way on the falling tank is kept over a later blow", "[BotBlowHeal]")
{
    // Without the rule the cast is dropped: it gives nothing of what the other member misses, and that heal fits only when begun now.
    REQUIRE(DropsCast({ 300.0f }, { 0.0f }, 1490, 1500, 2600, CONFIG));
    CHECK(TankHealStands(1490, 2600));
    CHECK_FALSE(TankHealStands(1490, 1200));                                    // the blow comes first
}

TEST_CASE("BotBlowHeal: a low member that loses its last health at the rate of the last seconds falls", "[BotBlowHeal]")
{
    // 25 percent left, 70 lost over three seconds: dead in 1.07 s.
    CHECK(FallsByLoss(25.0f, 70.0f, 3000));
    CHECK_FALSE(FallsByLoss(25.0f, 40.0f, 3000));                               // 1.9 s: the next heal lands before
    CHECK_FALSE(FallsByLoss(FALLS_PCT + 1.0f, 100.0f, 3000));                   // not low yet
    CHECK_FALSE(FallsByLoss(5.0f, 0.0f, 3000));                                 // low, and nothing strikes it
    CHECK_FALSE(FallsByLoss(5.0f, 10.0f, 0));
}

TEST_CASE("BotBlowHeal: an ordered external breaks the healer's cast only when the member does not live to its end", "[BotBlowHeal]")
{
    CHECK(ExternalBreaksCast(1200, 1000, false));
    CHECK(ExternalBreaksCast(1200, 1200 + PRESS_SPARE_MS, false));
    CHECK_FALSE(ExternalBreaksCast(1200, 2500, false));                         // the cast ends in time
    CHECK_FALSE(ExternalBreaksCast(1200, 1000, true));                          // it keeps another alive
}

TEST_CASE("BotBlowHeal: what the party's plan keeps goes for a member that dies without it", "[BotBlowHeal]")
{
    // The auras on it take all it has, or a healer below what it needs.
    CHECK(DiesWithout(false, 60.0f, 0.0f, 0.0f));
    CHECK_FALSE(DiesWithout(false, 60.0f, 20.0f, 0.0f));
    CHECK(DiesWithout(false, 60.0f, 20.0f, 25.0f));
    CHECK_FALSE(DiesWithout(false, 20.0f, 19.5f, 25.0f));                       // low, and nothing on it takes more
    CHECK(DiesWithout(true, 100.0f, 100.0f, 0.0f));

    CHECK(KeepsForPlan(false, false, false));
    CHECK_FALSE(KeepsForPlan(false, true, false));
    CHECK_FALSE(KeepsForPlan(true, false, false));
    CHECK(KeepsForPlan(true, true, true));                                      // another answer covers it
}

TEST_CASE("BotBlowHeal: the healer's immunity goes before the heal to full that bars it", "[BotBlowHeal]")
{
    CHECK(ImmunityFirst(true, false, true, true));
    CHECK_FALSE(ImmunityFirst(false, false, true, true));   // the heal is for another member
    CHECK_FALSE(ImmunityFirst(true, true, true, true));     // a tank keeps its creatures
    CHECK_FALSE(ImmunityFirst(true, false, false, true));
    CHECK_FALSE(ImmunityFirst(true, false, true, false));

    CHECK(WaitsForImmunity(true, false, 230, true, 540));
    CHECK_FALSE(WaitsForImmunity(true, false, 400, true, 540));     // the blow comes before the cast
    CHECK_FALSE(WaitsForImmunity(true, false, 230, true, 0));       // nobody knows when it dies
    CHECK_FALSE(WaitsForImmunity(true, false, 0, true, 540));       // no global cooldown runs
    CHECK_FALSE(WaitsForImmunity(false, false, 230, true, 540));
    CHECK_FALSE(WaitsForImmunity(true, true, 230, true, 540));
    CHECK_FALSE(WaitsForImmunity(true, false, 230, false, 540));    // the heal bars no immunity
}

TEST_CASE("BotBlowHeal: a heal with a cooldown is kept for a strike it would miss", "[BotBlowHeal]")
{
    REQUIRE(KeepsForStrike(6000, 0, 40000, 45000, CONFIG));
    REQUIRE(!KeepsForStrike(0, 0, 40000, 45000, CONFIG));       // none ahead
    REQUIRE(!KeepsForStrike(20000, 0, 40000, 45000, CONFIG));   // too far ahead
    REQUIRE(!KeepsForStrike(6000, 1, 40000, 45000, CONFIG));    // another charge is left for it
    REQUIRE(!KeepsForStrike(6000, 0, 5000, 45000, CONFIG));     // the next one is back by then
    REQUIRE(!KeepsForStrike(3000, 0, 7000, 7000, CONFIG));      // a short one is cast all the time

    // A circle a member is out of before the cast ends is no strike on it; one over the whole room is.
    REQUIRE(WalksOut(BotHealProjectMath::CircleLeaveMs(5.0f, 8.0f, 7.0f), 3000));
    REQUIRE(!WalksOut(BotHealProjectMath::CircleLeaveMs(10.0f, 100.0f, 7.0f), 3000));
    REQUIRE(!WalksOut(0, 3000));

    // The strike alone leaves the first standing; what follows it is healed afterwards.
    REQUIRE(!FallsTo({ 87.0f, 100.0f, 0.0f, 160.0f, 0.0f, 0.0f }, 60.0f));
    REQUIRE(FallsTo({ 50.0f, 100.0f, 5.0f, 160.0f, 0.0f, 0.0f }, 60.0f));
    REQUIRE(!FallsTo({ 50.0f, 100.0f, 5.0f, 160.0f, 0.0f, 20.0f }, 60.0f));
    REQUIRE(FallsTo({ 87.0f, 100.0f, 0.0f, 160.0f, 30.0f, 0.0f }, 60.0f));

    std::vector<Heal> heals = { { 1, 0, 0, { 300.0f }, true }, { 2, 0, 1300, { 150.0f } } };
    REQUIRE(Pick({ 100.0f }, heals, 3000, CONFIG) == 1);        // the other one brings it over too
    REQUIRE(Pick({ 200.0f }, heals, 3000, CONFIG) == 0);        // only the kept one does
    REQUIRE(Pick({ 100.0f }, heals, 1000, CONFIG) == 0);        // the other one lands too late
    REQUIRE(Pick({ 400.0f }, heals, 3000, CONFIG) == 1);        // neither does
    REQUIRE(!Pick({ 400.0f }, heals, 1000, CONFIG));

    REQUIRE(!SpendsOnTank({ { 1300, 150.0f } }, 100.0f, 4000, CONFIG));
    REQUIRE(SpendsOnTank({ { 1300, 120.0f } }, 100.0f, 4000, CONFIG));
    REQUIRE(SpendsOnTank({ { 1300, 150.0f } }, 100.0f, 1400, CONFIG));
    REQUIRE(SpendsOnTank({}, 100.0f, 4000, CONFIG));
}

TEST_CASE("BotBlowHeal: a member that stands low takes the heal that restores the most", "[BotBlowHeal]")
{
    // Both bring it over at once: the small one listed first gives way.
    std::vector<Heal> const heals = { { 1, 0, 0, { 170.0f } }, { 2, 0, 0, { 410.0f } } };
    REQUIRE(Pick({ 100.0f }, heals, 3000, CONFIG) == 0);
    std::vector<Heal> const low = { { 1, 0, 0, { 170.0f }, false, 170.0f }, { 2, 0, 0, { 410.0f }, false, 410.0f } };
    REQUIRE(Pick({ 100.0f }, low, 3000, CONFIG) == 1);
    // The healer itself comes first.
    std::vector<Heal> const two = { { 2, 0, 0, { 410.0f, 0.0f }, false, 410.0f }, { 2, 1, 0, { 0.0f, 410.0f }, false, 410.0f } };
    REQUIRE(Pick({ 100.0f, 100.0f }, two, 3000, CONFIG, 1) == 1);
}
