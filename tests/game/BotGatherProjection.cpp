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
#include "BotGatherProjection.h"

using namespace BotGatherProjection;

namespace
{
    // The Den of Nalorakk's creatures at +24: health, entry, damage a second on the tank and on the others, spike.
    Target Gatherer(double arrive = 0.0) { return { 27.3e6, 241813, 88e3, 18e3, 418e3, arrive }; }
    Target Matriarch(double arrive = 0.0) { return { 31.3e6, 241808, 165.6e3, 0.0, 0.0, arrive }; }
    Target Yearling(double arrive = 0.0) { return { 6.5e6, 241809, 37.5e3, 0.0, 0.0, arrive }; }
    Target Striker(double arrive = 0.0) { return { 24.5e6, 241816, 78e3, 55e3, 1071e3, arrive }; }
    Target Tender(double arrive = 0.0) { return { 24.7e6, 241814, 49.6e3, 1.2e3, 313e3, arrive }; }
    Target Spirit(double arrive = 0.0) { return { 40.8e6, 245855, 163.5e3, 153.7e3, 1268e3, arrive }; }

    // The rows of `bot_gather_tank` and what a group's own recorded gathers give: raw share, reach, healing of the rows' damage, of the
    // party's, of its health, spread.
    constexpr TankKit BLOOD = { 0.55, 0.22, 0.28, 0.020, 0.0, 1.15 };
    constexpr TankKit BLOOD_LOG = { 0.66, 0.26, 0.32, 0.025, 0.0, 1.24 };
    constexpr TankKit BREWMASTER = { 1.60, 0.33, 0.30, 0.041, 0.0, 0.58 };
    constexpr TankKit GUARDIAN = { 0.40, 0.16, 0.09, 0.0, 0.041, 1.35 };

    /// The chance of a death in \a fight for a tank of \a kit and four others who lose \a reach of the rows' damage with \a spread.
    double Chance(Fight const& fight, std::vector<Target> targets, TankKit const& kit, double tankPool, double reach, double spread, double otherPool, double* tank = nullptr)
    {
        std::vector<Body> bodies = { { true, tankPool, tankPool, kit.Reach, 1.0, kit } };
        TankKit member;
        member.Spread = spread;
        for (int i = 0; i < 4; ++i)
            bodies.push_back({ false, otherPool, otherPool, reach / 4.0, 1.0, member });
        Step(fight, std::move(targets), bodies);
        double deaths = 0.0;
        for (Body const& body : bodies)
            deaths += body.Deaths;
        if (tank)
            *tank = DeathChance(bodies[0].Deaths);
        return DeathChance(deaths);
    }

    std::vector<Body> Party(double tankReach, double otherReach, double tankOwn = 1.0, double otherOwn = 1.0)
    {
        std::vector<Body> bodies = { { true, 1.465e6, 1.465e6, tankReach, tankOwn, BREWMASTER } };
        TankKit member;
        member.Spread = 1.0;
        for (double const pool : { 1.05e6, 1.10e6, 1.146e6, 1.0e6 })
            bodies.push_back({ false, pool, pool, otherReach / 4.0, otherOwn, member });
        return bodies;
    }

    Fight Of(double d1, double exp, double heal, bool lust = false)
    {
        Fight fight;
        fight.DrawSec = 12.0;
        fight.D1 = d1;
        fight.AoeExp = exp;
        fight.Lust = lust;
        fight.Burst = { BURST_GAIN, lust ? 1.0 : 0.67 };
        fight.Heal = fight.AfterOom = heal;
        return fight;
    }
}

namespace
{
    /// The first gather of a bot party at +24, its first \a count creatures in the order they are drawn, as the server projects it; the damage of
    /// every creature times \a rate.
    double FirstGather(std::size_t count, double rate = 1.0, double keyRate = 1.0)
    {
        std::vector<Target> all = { Gatherer(), Gatherer(), Gatherer(8.8), Gatherer(8.8), Gatherer(14.6), Striker(15.1), Matriarch(23), Yearling(23),
            Yearling(23), Matriarch(34), Striker(34), Striker(34), Yearling(34), Yearling(34), Gatherer(43.6), Spirit(51.5), Tender(59.5) };
        all.resize(count);
        double draw = 13.0;
        for (Target& target : all)
        {
            target.Health *= keyRate;
            target.Tank *= rate * keyRate;
            target.Other *= rate * keyRate;
            draw = std::max(draw, target.ArriveSec + 4.0);
        }
        Fight fight = Of(1.03e6, 0.45, 283e3, true);
        fight.DrawSec = draw;
        return Chance(fight, all, BREWMASTER, 1.464e6, 0.70, 1.0, 1.0e6);
    }
}

TEST_CASE("BotGatherProjection: a Brewmaster's first gather at +24 is part of the hall, and a row's scatter does not change it", "[bots][gather]")
{
    CHECK(FirstGather(14) < MAX_DEATH_CHANCE);
    CHECK(FirstGather(17) > MAX_DEATH_CHANCE);
    // At +20 the party takes it whole.
    CHECK(FirstGather(17, 1.0, 0.683) < MAX_DEATH_CHANCE);
    // Recorded rates of one entry lie within a fifth of each other.
    for (double const rate : { 0.8, 0.9, 1.1, 1.2 })
    {
        CHECK(FirstGather(9, rate) < MAX_DEATH_CHANCE);
        CHECK((rate < 1.0 || FirstGather(17, rate) > MAX_DEATH_CHANCE));
    }
    // 1.4 percent, which cut the gather from 9 to 4 creatures while one sample of one member decided, moves the chance by about as much.
    CHECK(FirstGather(9, 1.014) - FirstGather(9) < 0.01);
    CHECK(FirstGather(9, 1.014) > FirstGather(9));
}

TEST_CASE("BotGatherProjection: a dealer out of the gather takes its damage with it", "[bots][gather]")
{
    REQUIRE(BotGatherProjection::PresentDamage(0) == 1.0);
    REQUIRE(BotGatherProjection::PresentDamage(1) == 0.75);
    REQUIRE(BotGatherProjection::PresentDamage(2) == 0.5);
    REQUIRE(BotGatherProjection::PresentDamage(9) == 0.25);
}

TEST_CASE("BotGatherProjection: a dealer on an errand is missing until it is back, not for the whole fight", "[bots][gather]")
{
    CHECK(BotGatherProjection::ReturnSec(70.0, false, 100.0, 90.0) == 10.0);
    CHECK(BotGatherProjection::ReturnSec(0.0, false, 100.0, 90.0) == 0.0);
    CHECK(BotGatherProjection::ReturnSec(70.0, true, 105.0, 90.0) == 40.0);
    CHECK(BotGatherProjection::ReturnSec(7000.0, false, 100.0, 90.0) == 90.0);

    BotGatherProjection::Fight fight;
    fight.D1 = 1.0;
    fight.AoeExp = 0.6;
    fight.DrawSec = 10.0;
    double const all = BotGatherProjection::Pace(fight, 8, 30.0), early = BotGatherProjection::Pace(fight, 8, 5.0);
    fight.Away = 1;
    fight.AwaySec = 20.0;
    CHECK(std::abs(BotGatherProjection::Pace(fight, 8, 5.0) - early * 0.75) < 1e-9);
    CHECK(std::abs(BotGatherProjection::Pace(fight, 8, 30.0) - all) < 1e-9);
}

TEST_CASE("BotGatherProjection: the chance of a death rises with the gather and with the key level", "[bots][gather]")
{
    double before = 0.0;
    for (std::size_t const count : { 2, 4, 6, 9, 14, 17 })
    {
        double const chance = FirstGather(count);
        CHECK(chance > before);
        before = chance;
    }
    // +10 against +24: the whole hall is within the limit.
    CHECK(FirstGather(17, 1.0, 0.263) < MAX_DEATH_CHANCE);
}

TEST_CASE("BotGatherProjection: the mean square of what a loss is beyond its healing", "[bots][gather]")
{
    CHECK(BeyondSquared(3.0, 0.0) == 9.0);
    CHECK(BeyondSquared(-3.0, 0.0) == 0.0);
    CHECK(BeyondSquared(0.0, 2.0) == Catch::Approx(2.0));
    // Far above 0 it is the whole square, far below nothing.
    CHECK(BeyondSquared(100.0, 2.0) == Catch::Approx(10004.0));
    CHECK(BeyondSquared(-100.0, 2.0) < 1.0e-6);
}

TEST_CASE("BotGatherProjection: creatures nearly dead are gone when the tank arrives", "[bots][gather]")
{
    // Three with a second's health each and two whole ones, struck evenly for 100 a second together.
    CHECK(LivingAt({ 20, 1000, 20, 1000, 20 }, 100.0, 0.0, 0.5) == 5);
    CHECK(LivingAt({ 20, 1000, 20, 1000, 20 }, 100.0, 0.0, 1.5) == 2);
    CHECK(LivingAt({ 20, 20 }, 100.0, 0.0, 10.0) == 0);
    CHECK(LivingAt({ 20, 20 }, 0.0, 0.0, 10.0) == 2);
    CHECK(LivingAt({ }, 100.0, 0.5, 10.0) == 0);
}

TEST_CASE("BotGatherProjection: more of a heavy fight reaches a tank's health", "[bots][gather]")
{
    TankKit kit;
    kit.Raw = 0.5;
    kit.Reach = 0.2;
    // Without a slope the reach is the same at any damage.
    CHECK(kit.ReachAt(1.0e6, 1.0e6) == 1.0);
    kit.ReachSlope = 3.0;
    CHECK(kit.ReachAt(0.0, 1.0e6) == Catch::Approx(REACH_FLOOR));
    CHECK(kit.ReachAt(2.0e5, 1.0e6) == Catch::Approx(REACH_FLOOR + 0.3));
    CHECK(kit.ReachAt(1.0e7, 1.0e6) == Catch::Approx(REACH_TOP));
    CHECK(kit.ReachAt(1.0e5, 0.0) == 1.0);

    // Twice the creatures are more than twice the danger of the tank: their loss grows with the share that reaches it.
    auto const danger = [&](std::size_t creatures, double slope)
    {
        Fight fight;
        fight.D1 = 1.0e5;
        fight.Heal = 1.0e6;
        fight.UntilSec = 10.0;
        TankKit own = kit;
        own.ReachSlope = slope;
        own.Spread = 1.0;
        std::vector<Body> bodies = { { true, 1.0e6, 1.0e6, own.Reach, 1.0, own } };
        std::vector<Target> targets(creatures);
        for (Target& target : targets)
        {
            target.Health = 1.0e9;
            target.Tank = 5.0e4;
            target.Drawn = false;
        }
        Step(fight, targets, bodies);
        return bodies[0].Deaths;
    };
    CHECK(danger(8, 0.0) == Catch::Approx(2.0 * danger(4, 0.0)).epsilon(0.05));
    CHECK(danger(8, 3.0) > 2.5 * danger(4, 3.0));
}

TEST_CASE("BotGatherProjection: a member's chance to die a second", "[bots][gather]")
{
    Body other = { false, 1000.0, 1000.0 };
    CHECK(DeathsPerSec(other, 100.0, 0.0, 0.0, 1) == Catch::Approx(OTHER_DEATHS * 0.01));
    // Healing answers the loss; more than the loss is overhealing, and the scatter stays.
    CHECK(DeathsPerSec(other, 100.0, 100.0, 0.0, 1) == 0.0);
    CHECK(DeathsPerSec(other, 100.0, 100.0, 50.0, 1) == Catch::Approx(OTHER_DEATHS * 0.5 * 0.0025));
    CHECK(DeathsPerSec(other, 100.0, 300.0, 50.0, 1) == Catch::Approx(DeathsPerSec(other, 100.0, 100.0, 50.0, 1)));
    // The mean of the members: four of them hurt alike are one chance.
    CHECK(4.0 * DeathsPerSec(other, 100.0, 0.0, 0.0, 4) == Catch::Approx(DeathsPerSec(other, 100.0, 0.0, 0.0, 1)));
    // What it has counts, down to POOL_FLOOR of its maximum: one sample at low health is not an end.
    other.Pool = 800.0;
    CHECK(DeathsPerSec(other, 100.0, 0.0, 0.0, 1) == Catch::Approx(OTHER_DEATHS * 0.125 * 0.125));
    other.Pool = 100.0;
    CHECK(DeathsPerSec(other, 100.0, 0.0, 0.0, 1) == Catch::Approx(OTHER_DEATHS * 0.01 / (POOL_FLOOR * POOL_FLOOR)));
    CHECK(DeathChance(0.0) == 0.0);
    CHECK(DeathChance(1.0e9) == Catch::Approx(1.0));
}

TEST_CASE("BotGatherProjection: creatures' blows scatter on their own", "[bots][gather]")
{
    // Nine creatures against one that hits for as much as they do: the same loss, all of it answered, a ninth of the chance.
    auto const chance = [](std::size_t count, double rate)
    {
        std::vector<Target> targets(count);
        for (Target& target : targets)
        {
            target.Health = 1.0e15;
            target.Tank = rate;
            target.Drawn = false;
        }
        Fight fight = Of(1.0, 0.0, 1.0e9);
        std::vector<Body> bodies = { { true, 1.0e6, 1.0e6, 1.0, 1.0, { 1.0, 1.0, 0.0, 0.0, 0.0, 0.9 } } };
        Step(fight, targets, bodies);
        return bodies[0].Deaths;
    };
    CHECK(chance(1, 9.0e4) == Catch::Approx(9.0 * chance(9, 1.0e4)));
}

TEST_CASE("BotGatherProjection: the tank draws the next pack from its ability's range", "[bots][gather]")
{
    CHECK(WalkSec(70.0, 30.0, 8.0) == Catch::Approx(5.0));
    CHECK(WalkSec(20.0, 30.0, 8.0) == 0.0);
}

TEST_CASE("BotGatherProjection: a tank's own healing by its kit", "[bots][gather]")
{
    CHECK(BLOOD.Healing(1.0e6, 2.0e6, 1.5e6) == Catch::Approx(320e3));
    CHECK(GUARDIAN.Healing(1.0e6, 2.0e6, 1.0e6) == Catch::Approx(131e3));
}

TEST_CASE("BotGatherProjection: a Guardian's absorb and healing lower its part of a gather's chance", "[bots][gather]")
{
    std::vector<Target> const all = { Gatherer(0), Gatherer(0.8), Gatherer(6.1), Striker(6.5), Matriarch(11.6), Yearling(12.2), Yearling(12.5), Striker(13.1),
        Striker(13.1), Gatherer(19.5), Tender(19.8), Gatherer(19.8), Gatherer(21.7), Gatherer(22.1), Tender(22.1) };
    auto const tankChance = [&](TankKit const& kit)
    {
        Fight fight = Of(1.23e6, 0.52, 283e3, true);
        fight.DrawSec = 26.1;
        double tank = 0.0;
        Chance(fight, all, kit, 1.75e6, 0.64, 1.14, 1.07e6, &tank);
        return tank;
    };
    // The armor of a few Ironfur alone, with no absorb and next to no healing of its own, against all three.
    CHECK(tankChance({ 0.66, 0.66, 0.0, 0.0, 0.0067, 0.9 }) > 0.5);
    CHECK(tankChance(GUARDIAN) < MAX_DEATH_CHANCE);
}

namespace
{
    /// A gather of a logged Blood group at +24 as its log gives it: the rates of the creatures on that group, its curve, its healing, its health.
    double Logged(std::vector<Target> targets, bool lust, double ready, double* tank = nullptr)
    {
        Fight fight = Of(1.23e6, 0.52, 283e3, lust);
        fight.DrawSec = 4.0;
        for (Target const& target : targets)
            fight.DrawSec = std::max(fight.DrawSec, target.ArriveSec + 4.0);
        fight.Burst = { BURST_GAIN, ready };
        return Chance(fight, std::move(targets), BLOOD_LOG, 1.75e6, 0.76, 1.14, 1.07e6, tank);
    }
    Target LogGatherer(double arrive) { return { 27.3e6, 241813, 68e3, 19e3, 418e3, arrive }; }
    Target LogMatriarch(double arrive) { return { 31.3e6, 241808, 107e3, 0.0, 0.0, arrive }; }
    Target LogYearling(double arrive) { return { 6.5e6, 241809, 30e3, 0.0, 0.0, arrive }; }
    Target LogStriker(double arrive) { return { 24.5e6, 241816, 70e3, 61e3, 1071e3, arrive }; }
    Target LogTender(double arrive) { return { 24.7e6, 241814, 41e3, 4e3, 313e3, arrive }; }
    Target LogSpirit(double arrive) { return { 40.8e6, 245855, 135e3, 144e3, 1268e3, arrive }; }

    std::vector<Target> LogFirst()
    {
        return { LogGatherer(0), LogGatherer(0.8), LogGatherer(6.1), LogStriker(6.5), LogMatriarch(11.6), LogYearling(12.2), LogYearling(12.5), LogStriker(13.1),
            LogStriker(13.1), LogGatherer(19.5), LogTender(19.8), LogGatherer(19.8), LogGatherer(21.7), LogGatherer(22.1), LogTender(22.1) };
    }
}

TEST_CASE("BotGatherProjection: a logged group's gathers are taken with its own numbers", "[bots][gather]")
{
    CHECK(Logged(LogFirst(), true, 1.0) < MAX_DEATH_CHANCE);
    CHECK(Logged({ LogMatriarch(0), LogYearling(0.9), LogYearling(0.9), LogYearling(1.1), LogYearling(1.1), LogSpirit(6.2), LogGatherer(6.2), LogTender(6.2),
        LogGatherer(7.4) }, false, 1.0) < MAX_DEATH_CHANCE);
    CHECK(Logged({ LogGatherer(0), LogMatriarch(2.1), LogYearling(5.5), LogYearling(5.5), LogYearling(5.5), LogYearling(5.5), LogGatherer(20.9), LogGatherer(20.9),
        LogGatherer(21.9), LogTender(21.9), LogGatherer(22.8), LogTender(24.8), LogGatherer(25.7), LogStriker(25.7), LogStriker(26.3) }, false, 1.0) < MAX_DEATH_CHANCE);
}

TEST_CASE("BotGatherProjection: one group's rows do not answer for another", "[bots][gather]")
{
    // The same fifteen creatures at +24 for our party of the same classes, with its own rows, damage and health: refused, as its recorded first
    // gathers of nine to twelve lost a member. The Tenders' casts are answered by four interrupts.
    std::vector<Target> all = { Gatherer(0), Gatherer(0.8), Gatherer(6.1), Striker(6.5), Matriarch(11.6), Yearling(12.2), Yearling(12.5), Striker(13.1),
        Striker(13.1), Gatherer(19.5), Tender(19.8), Gatherer(19.8), Gatherer(21.7), Gatherer(22.1), Tender(22.1) };
    Fight fight = Of(1.03e6, 0.45, 262e3, true);
    fight.DrawSec = 26.1;
    for (Target& target : all)
        if (target.Entry == 241814)
            target.Casts = { { 1.5, 3.6, 2.5, 110e3, 110e3, 0.0 }, { 9.5, 31.0, 3.5, 0.0, 0.0, 0.2 } };
    fight.Answer.Interrupts = { { 15, 0, false }, { 15, 0, false }, { 15, 0, false }, { 12, 0, false } };
    double blood = 0.0, brewmaster = 0.0;
    CHECK(Chance(fight, all, BLOOD, 1.45e6, 0.64, 1.22, 1.0e6, &blood) > MAX_DEATH_CHANCE);
    Chance(fight, all, BREWMASTER, 1.45e6, 0.64, 1.22, 1.0e6, &brewmaster);
    // Stagger spreads the blows out, so the Brewmaster's part of the chance is the smaller one.
    CHECK(brewmaster < blood);
}

TEST_CASE("BotGatherProjection: a party's first two pulls at +24 are one gather", "[bots][gather]")
{
    auto const chance = [](std::vector<Target> targets, double spread, double* tank = nullptr)
    {
        Fight fight = Of(1.03e6, 0.45, 262e3, true);
        fight.DrawSec = 13.0;
        return Chance(fight, std::move(targets), BLOOD, 1.45e6, 0.64, spread, 1.0e6, tank);
    };
    std::vector<Target> const two = { Gatherer(0), Gatherer(0), Gatherer(3), Striker(3) };
    // With a patrolling Spirit of Hunger that walks into the fight for certain as well.
    std::vector<Target> visited = two;
    visited.push_back(Spirit(27));
    CHECK(chance(two, 1.22) < 0.5 * MAX_DEATH_CHANCE);
    CHECK(chance(visited, 1.22) < MAX_DEATH_CHANCE);
    // While the healing answers the mean loss, the others' chances go with the square of the scatter.
    auto const others = [&](double spread)
    {
        double tank = 0.0;
        double const all = chance(two, spread, &tank);
        return std::log(1.0 - tank) - std::log(1.0 - all);
    };
    CHECK(others(1.6) == Catch::Approx(4.0 * others(0.8)));
}

TEST_CASE("BotGatherProjection: a pack the tank still walks to beside a fight adds less to its chance", "[bots][gather]")
{
    auto const chance = [](double arrive)
    {
        Fight fight = Of(1.03e6, 0.45, 262e3);
        fight.DrawSec = 13.0;
        Target left = Gatherer();
        left.Health *= 0.3;
        left.Drawn = false;
        return Chance(fight, { left, left, Gatherer(arrive), Striker(arrive) }, BLOOD, 1.45e6, 0.64, 1.22, 1.0e6);
    };
    CHECK(chance(6.0) < chance(0.0));
}

TEST_CASE("BotGatherProjection: a gather brought to a fight is planned with the fight's creatures first", "[bots][gather]")
{
    int a = 0, b = 0, c = 0;
    std::vector<int*> const none, fighting{ &a, &b }, next{ &c, &b };
    // A creature of both stays in its first place; the brought pack is last, where the fight is asked for first.
    CHECK(PlanOrder(fighting, next) == std::vector<int*>{ &a, &b, &c });
    CHECK(PlanOrder(none, next) == next);
    CHECK(PlanOrder(fighting, none) == fighting);
}

TEST_CASE("BotGatherProjection: a party that cannot be healed through a fight does not live through it", "[bots][gather]")
{
    // The tank loses a fiftieth of its health a second: with healing a small chance, without any a certain end once a second pool is spent.
    auto const step = [](double heal)
    {
        Target target = { 1.0e9, 1, 20.0 };
        target.Drawn = false;
        Fight fight = Of(1.0e6, 0.6, heal);
        fight.DrawSec = 0.0;
        std::vector<Body> bodies = { { true, 1000.0, 1000.0, 1.0, 0.0 } };
        int const first = Step(fight, { target }, bodies);
        return std::make_pair(first, bodies[0].Survival);
    };
    CHECK(step(20.0).first == -1);
    CHECK(step(0.0).first == 0);
    CHECK(step(0.0).second == Catch::Approx(100.0).margin(2.0));
}

TEST_CASE("BotGatherProjection: a fight moves an entry's rate by a tenth at most", "[bots][gather]")
{
    CHECK(LearnRate(1000.0, 1000.0, 1000.0, 50.0) == Catch::Approx(1000.0));
    // However long the fight and however little stands behind the row.
    CHECK(LearnRate(1000.0, 10.0, 3000.0, 5000.0) == Catch::Approx(1200.0));
    CHECK(LearnRate(1000.0, 10.0, 0.0, 5000.0) == Catch::Approx(900.0));
    // A short fight counts by its seconds.
    CHECK(LearnRate(1000.0, 990.0, 2000.0, 10.0) == Catch::Approx(1010.0));
    // Fights that scatter by a factor of two settle at their mean, and no fight moves the rate by more than a tenth of the difference.
    double value = 1000.0;
    for (int i = 0; i < 400; ++i)
        value = LearnRate(value, 1000.0, i % 2 ? 1333.0 : 667.0, 300.0);
    CHECK(value == Catch::Approx(1000.0).epsilon(0.05));
}

TEST_CASE("BotGatherProjection: own healing follows the party's damage", "[bots][gather]")
{
    double const one = OwnHealing(1.0e6, 1.0e6), two = OwnHealing(2.0e6, 1.0e6);
    CHECK(two > one);
    CHECK(two < 2.0 * one);
    CHECK(OwnHealing(0.0, 1.0e6) == 0.0);
}

TEST_CASE("BotGatherProjection: the strikes go to the creature whose spike takes a whole pool, then to the largest", "[bots][gather]")
{
    CHECK(StruckBefore({ 10.0, 1, 0, 0, 1337.0 }, { 40.0, 2, 0, 0, 996.0 }, 1000.0));
    CHECK_FALSE(StruckBefore({ 10.0, 1, 0, 0, 996.0 }, { 40.0, 2, 0, 0, 517.0 }, 1000.0));
    CHECK(StruckBefore({ 41.0, 1, 0, 0, 996.0 }, { 40.0, 2, 0, 0, 517.0 }, 1000.0));
    CHECK(LethalSpike(Party(0.35, 1.1)) == Catch::Approx(1.0e6));
    // Two creatures whose spikes take a whole pool die one after the other, not together.
    Target first, second;
    first.Health = 1000.0;
    second.Health = 990.0;
    first.Spike = second.Spike = 1000.0;
    Fight fight;
    fight.D1 = 10.0;
    double firstEnds = 0.0, secondEnds = 0.0;
    Walk(fight, { first, second }, 1000.0, [&](double t, std::vector<Target> const& all, std::size_t, std::size_t, double, CastClock const&)
    {
        if (all[0].Health > 0.0)
            firstEnds = t;
        if (all[1].Health > 0.0)
            secondEnds = t;
    });
    CHECK(secondEnds > firstEnds + 20.0);
}

TEST_CASE("BotGatherProjection: major cooldowns count in full at the stand and at their mean share after it", "[bots][gather]")
{
    BurstPlan const ready = { 1.0, 1.0 }, none = { 1.0, 0.0 };
    CHECK(ready.At(0.0) == Catch::Approx(2.0 / 1.34));
    CHECK(none.At(0.0) == Catch::Approx(1.0 / 1.34));
    CHECK(ready.At(BURST_SEC) == Catch::Approx(1.0));
    CHECK(none.At(BURST_SEC) == Catch::Approx(1.0));
    // No second burst while the mean share counts, and the fitted curve before the stand.
    CHECK(ready.At(BURST_SEC / BURST_MEAN + 1.0) == Catch::Approx(1.0));
    CHECK(ready.At(-0.5) == Catch::Approx(1.0));
    // Kept for the boss that joins 9 s after the stand: the pack is fought without them until then, and they run in full from there.
    BurstPlan const held = { 1.0, 1.0, {}, 0, 9.0 };
    CHECK(held.At(0.0) == Catch::Approx(1.0 / 1.34));
    CHECK(held.At(8.9) == Catch::Approx(1.0 / 1.34));
    CHECK(held.At(9.0) == Catch::Approx(2.0 / 1.34));
    CHECK(held.At(28.9) == Catch::Approx(2.0 / 1.34));
    CHECK(held.At(29.0) == Catch::Approx(1.0));
}

TEST_CASE("BotGatherProjection: a measured second teaches the curve without the haste and the cooldowns that ran in it", "[bots][gather]")
{
    BurstPlan const plan = { 0.5, 1.0 };
    // At the cooldowns' mean share and without the haste a second is the curve's own.
    CHECK(OverCurve(plan, 0.0, BURST_MEAN) == Catch::Approx(1.0));
    CHECK(OverCurve(plan, 0.0, 0.0) == Catch::Approx(1.0 / (1.0 + 0.5 * BURST_MEAN)));
    // What a second at the stand is divided by is what the projection multiplies it with.
    Fight fight = Of(1.0, 0.45, 0.0, true);
    fight.Burst = plan;
    CHECK(Pace(fight, 8, 1.0) / AoeFactor(8.0, 0.45) == Catch::Approx(OverCurve(plan, 1.0, 1.0)));
}

TEST_CASE("BotGatherProjection: an easy fight does not teach a healing limit", "[bots][gather]")
{
    HealingSeen easy;
    for (int i = 0; i < 60; ++i)
        easy.Add(60e3, 60e3, 95.0);
    CHECK(easy.Limit() < 0.0);
    CHECK(easy.Teaches(245e3) < 0.0);
    // More than the model holds is a proof at any health.
    CHECK(easy.Teaches(50e3) == Catch::Approx(60e3));

    // The need unanswered while the members were hurt: the limit, also below what the model holds.
    HealingSeen shortOf;
    for (int i = 0; i < 60; ++i)
        shortOf.Add(200e3, 320e3, 60.0);
    CHECK(shortOf.Teaches(245e3) == Catch::Approx(200e3));

    // A burst answered late at high health is not a limit, and neither is a window shorter than HEAL_WINDOW.
    HealingSeen late;
    for (int i = 0; i < 40; ++i)
        late.Add(200e3, 320e3, 90.0);
    CHECK(late.Teaches(245e3) < 0.0);
    HealingSeen brief;
    for (std::size_t i = 0; i + 1 < HealingSeen::HEAL_WINDOW; ++i)
        brief.Add(200e3, 320e3, 60.0);
    CHECK(brief.Teaches(245e3) < 0.0);
}

namespace
{
    // One creature of \a health, in the fight \a arriveSec after the first creature fights; `fighting`: the party is on it already.
    Target Fighter(double health, double arriveSec = 0.0)
    {
        Target target;
        target.Health = health;
        target.ArriveSec = arriveSec;
        return target;
    }

    Target Fighting(double health)
    {
        Target target = Fighter(health);
        target.Drawn = false;
        return target;
    }

    SimResult Run(std::vector<Target> const& targets, double drawSec = 0.0, BurstPlan const& burst = {})
    {
        Fight fight;
        fight.DrawSec = drawSec;
        fight.D1 = 100.0;
        fight.AoeExp = 1.0;
        fight.Burst = burst;
        return Simulate(fight, targets);
    }
}

TEST_CASE("BotGatherProjection: what a creature summons joins the fight while it lives", "[bots][gather]")
{
    auto const summoner = [](double health) { Target target = Fighter(health); target.Summons = { { 2, 5.0, 25.0, 300.0 } }; return target; };
    // Dead before its first summon.
    SimResult const quick = Run({ summoner(400.0) });
    CHECK(quick.Summoned == 0);
    CHECK(quick.KillSec == Catch::Approx(4.0));
    // One summon: its health is added to the fight's; the second would come after the end.
    Fight even;
    even.D1 = 100.0;
    SimResult const one = Simulate(even, { summoner(1000.0) });
    REQUIRE(one.Killed);
    CHECK(one.Summoned == 1);
    CHECK(one.KillSec == Catch::Approx(13.0).margin(1.0));
    // It keeps coming on its timer, counted from the summoner's own arrival, and stops with the summoner.
    Target late = summoner(1.0e5);
    late.ArriveSec = 30.0;
    std::size_t before = 0, after = 0;
    Fight fight;
    fight.D1 = 1.0;
    fight.AoeExp = 1.0;
    Walk(fight, { late }, 0.0, [&](double t, std::vector<Target> const& all, std::size_t, std::size_t, double, CastClock const&)
    {
        if (t < 35.0)
            before = all.size();
        else if (t < 85.0)
            after = all.size();
    });
    CHECK(before == 1);
    CHECK(after == 3);
}

TEST_CASE("BotGatherProjection: a cast that imprisons every member summons a prison on each", "[bots][gather]")
{
    Fight fight;
    fight.D1 = 100.0;
    auto const jailer = [](uint32 count) { Target target = Fighter(1000.0); target.Summons = { { 2, 5.0, 25.0, 100.0, count } }; return target; };
    SimResult const one = Simulate(fight, { jailer(1) });
    SimResult const five = Simulate(fight, { jailer(5) });
    REQUIRE(five.Killed);
    CHECK(one.Summoned == 1);
    CHECK(five.Summoned == 5);
    // The four other prisons' health is damage the pack does not take.
    CHECK(five.KillSec == Catch::Approx(one.KillSec + 4.0).margin(1.0));
}

TEST_CASE("BotGatherProjection: a creature counts in the kill time only from its arrival", "[bots][gather]")
{
    REQUIRE(Run({ Fighter(1000.0) }).KillSec == Catch::Approx(10.0));

    // Nothing in reach until the pack stands: the draw is part of the time, and only the draw's share of the damage falls in it.
    SimResult const drawn = Run({ Fighter(1000.0) }, 13.0);
    REQUIRE(drawn.Killed);
    REQUIRE(drawn.KillSec == Catch::Approx(23.0 - 13.0 * DRAW_DAMAGE_SHARE).margin(SIM_STEP_SEC));
    REQUIRE(drawn.DamageStart == Catch::Approx(100.0));

    // The running fight is killed before the pack arrives, and the fight is not over until it came.
    REQUIRE(Run({ Fighting(500.0), Fighter(500.0, 13.0) }).KillSec == Catch::Approx(18.0));
}

TEST_CASE("BotGatherProjection: a patrol's arrival is measured from the first creature fighting", "[bots][gather]")
{
    // The stand is at 10 s: a patrol arriving at 8 s stands with the pack, struck on the way for 2 s and not for 10.
    double const early = Run({ Fighter(500.0), Fighter(500.0) }, 10.0).KillSec, late = Run({ Fighter(500.0), Fighter(500.0, 8.0) }, 10.0).KillSec;
    REQUIRE(late > early);
    REQUIRE(late <= early + 8.0 * DRAW_DAMAGE_SHARE);
    // One arriving at 30 s comes 20 s after the stand.
    REQUIRE(Run({ Fighter(500.0), Fighter(500.0, 30.0) }, 10.0).KillSec == Catch::Approx(35.0));
}

TEST_CASE("BotGatherProjection: the major cooldowns start at the stand of a pack brought over", "[bots][gather]")
{
    BurstPlan const burst = { 1.0, 1.0 };
    // The running fight dies at the fitted curve's pace before the stand, the pack at the draw's share until it and at the burst's after it.
    double const brought = Run({ Fighting(1000.0), Fighter(1000.0) }, 20.0, burst).KillSec;
    REQUIRE(brought > 20.0);
    REQUIRE(brought < 20.0 + 1000.0 / 100.0);
    REQUIRE(Run({ Fighting(900.0) }, 20.0, burst).KillSec == Catch::Approx(9.0));
    REQUIRE(Run({ Fighter(1000.0) }, 10.0, burst).KillSec < 20.0);
}

TEST_CASE("BotGatherProjection: the party strikes the drawn creatures at a share before they stand", "[bots][gather]")
{
    // Alone: the share of what the curve gives on all of them.
    REQUIRE(Run({ Fighter(100.0), Fighter(100.0) }, 100.0).KillSec == Catch::Approx(200.0 / (200.0 * DRAW_DAMAGE_SHARE)).margin(1.0));
    // Beside a fight: only what the curve gives on all beyond those in reach.
    Fight fight;
    fight.D1 = 100.0;
    fight.AoeExp = 0.5;
    CHECK(DrawPace(fight, 4, 0) == Catch::Approx(DRAW_DAMAGE_SHARE * AoeFactor(4.0, 0.5)));
    CHECK(DrawPace(fight, 4, 1) == Catch::Approx(DRAW_DAMAGE_SHARE * (AoeFactor(4.0, 0.5) - AoeFactor(1.0, 0.5))));
    CHECK(DrawPace(fight, 4, 4) == Catch::Approx(0.0));
}

TEST_CASE("BotGatherProjection: major cooldowns and a haste that run already count until they end", "[bots][gather]")
{
    // Two of three dealers' run for 10 s and 4 s yet; the third's is ready at the stand.
    BurstPlan plan = { 1.0, 1.0 / 3.0, { 10.0, 4.0 }, 3 };
    CHECK(plan.Runs(0.0) == Catch::Approx(2.0 / 3.0));
    CHECK(plan.Runs(5.0) == Catch::Approx(1.0 / 3.0));
    CHECK(plan.Runs(10.0) == Catch::Approx(0.0));
    CHECK(plan.At(-20.0, 0.0) == Catch::Approx((1.0 + 2.0 / 3.0) / (1.0 + BURST_MEAN)));
    // At the stand the ready one joins those that still run; without a second given nothing runs.
    CHECK(plan.At(0.0, 5.0) == Catch::Approx((1.0 + 2.0 / 3.0) / (1.0 + BURST_MEAN)));
    CHECK(plan.At(0.0) == Catch::Approx((1.0 + 1.0 / 3.0) / (1.0 + BURST_MEAN)));

    Fight fight;
    fight.DrawSec = 20.0;
    fight.D1 = 100.0;
    fight.AoeExp = 1.0;
    double const plain = Pace(fight, 1, -20.0);
    fight.LustLeftSec = 8.0;
    CHECK(Pace(fight, 1, -20.0) == Catch::Approx(plain * (1.0 + LUST_BONUS)));
    CHECK(Pace(fight, 1, -12.0) == Catch::Approx(plain));
}

TEST_CASE("BotGatherProjection: one pack stands once the tank is there, several no sooner than the party's draws of several", "[bots][gather]")
{
    CHECK(DrawSecOf(1, 6.0, 4.0, 18.0) == Catch::Approx(10.0));
    CHECK(DrawSecOf(3, 6.0, 4.0, 18.0) == Catch::Approx(18.0));
    CHECK(DrawSecOf(3, 20.0, 4.0, 18.0) == Catch::Approx(24.0));
}

TEST_CASE("BotGatherProjection: a creature that never arrives leaves the fight unkilled", "[bots][gather]")
{
    REQUIRE_FALSE(Run({ Fighter(100.0), Fighter(100.0, SIM_HORIZON_SEC + 1.0) }).Killed);
}

TEST_CASE("BotGatherProjection: Simulate and Step walk one clock", "[bots][gather]")
{
    std::vector<Target> const drawn = { Spirit(), Striker(3.0), Matriarch(5.0), Gatherer(40.0) };
    std::vector<Target> beside = drawn;
    for (Target target : { Tender(), Gatherer() })
    {
        target.Drawn = false;
        target.Health *= 0.4;
        beside.push_back(target);
    }
    for (std::vector<Target> const& targets : { drawn, beside })
    {
        Fight fight = Of(0.8e6, 0.61, 245e3, true);
        std::vector<Body> bodies = Party(0.35, 1.1);
        SimResult const kill = Simulate(fight, targets, LethalSpike(bodies));
        REQUIRE(kill.Killed);
        SimResult walked;
        Step(fight, targets, bodies, &walked);
        CHECK(walked.Killed);
        CHECK(walked.KillSec == Catch::Approx(kill.KillSec));
        CHECK(walked.DamageStart == Catch::Approx(kill.DamageStart));
    }
}

TEST_CASE("BotGatherProjection: only the brought creatures hit the tank at the draw's share", "[bots][gather]")
{
    // A tank whose loss is answered: its chance is that of the scatter, and until the stand the square of the share.
    auto const deaths = [](bool isDrawn, double share = DRAW_TANK_SHARE)
    {
        Fight fight = Of(1.0e9, 0.6, 1.0e6);
        fight.DrawSec = 30.0;
        Target target = { 1.0, 1, 100.0, 0.0, 0.0 };
        target.Drawn = isDrawn;
        Target kept = { 1.0, 2, 0.0, 0.0, 0.0 };
        target.ArriveSec = kept.ArriveSec = 0.0;
        std::vector<Body> bodies = { { true, 1000.0, 1000.0, 1.0, 1.0, { 1.0, 1.0, 0.0, 0.0, 0.0, 1.0 } } };
        bodies[0].Kit.DrawShare = share;
        if (!isDrawn)
            target.Health = 1.0e12;
        fight.D1 = isDrawn ? 1.0e9 : 1.0;
        fight.Burst.Ready = 0.0;
        SimResult walked;
        Step(fight, { target, kept }, bodies, &walked);
        return bodies[0].Deaths / std::min(walked.KillSec, fight.DrawSec + SIM_HORIZON_SEC);
    };
    CHECK(deaths(false) == Catch::Approx(TANK_DEATHS * 0.5 * 0.01).epsilon(0.15));
    CHECK(deaths(true) == Catch::Approx(TANK_DEATHS * 0.5 * 0.01 * DRAW_TANK_SHARE * DRAW_TANK_SHARE).epsilon(0.3));
    // A tank that defers its damage pays less of it on the walk.
    CHECK(deaths(true, DRAW_DEFERRED_SHARE) == Catch::Approx(TANK_DEATHS * 0.5 * 0.01 * DRAW_DEFERRED_SHARE * DRAW_DEFERRED_SHARE).epsilon(0.3));
}

TEST_CASE("BotGatherProjection: a pack brought to a running fight starts from the health the members have", "[bots][gather]")
{
    std::vector<Target> targets = { Matriarch(), Gatherer(), Tender(), Striker() };
    targets.back().Drawn = false;
    auto const chance = [&](double share)
    {
        std::vector<Body> bodies = Party(0.35, 1.1);
        for (Body& body : bodies)
            body.Pool *= share;
        Step(Of(0.8e6, 0.61, 245e3), targets, bodies);
        double deaths = 0.0;
        for (Body const& body : bodies)
            deaths += body.Deaths;
        return DeathChance(deaths);
    };
    CHECK(chance(1.0) < MAX_DEATH_CHANCE);
    CHECK(chance(0.6) > chance(1.0));
}

namespace
{
    CastAnswer FiveMembers()
    {
        CastAnswer answer;
        answer.Interrupts = { { 15.0 }, { 15.0 }, { 15.0 }, { 15.0 }, { 12.0, 0.0, true } };
        answer.Stops = { { 60.0, 0.0, 3.0, true, true, true }, { 45.0, 0.0, 4.0, false, false, true }, { 30.0, 0.0, 4.0 }, { 30.0, 0.0, 4.6 } };
        return answer;
    }

    /// An Earthwhisper Tender: Earth Bolt on one random member, Healing Breeze on every ally.
    Target Casting(double health = 24.7e6)
    {
        Target target = Tender();
        target.Health = health;
        target.MaxHealth = 24.7e6;
        target.Casts = { { 1.5, 3.6, 2.5, 110e3, 110e3 }, { 9.5, 31.0, 3.5, 0.0, 0.0, 0.2 } };
        return target;
    }

    /// \a casters living through \a seconds against \a answer.
    CastCount Count(std::size_t casters, CastAnswer const& answer, double seconds = 90.0, double standSec = 0.0)
    {
        std::vector<Target> targets(casters, Casting());
        for (std::size_t i = 0; i < casters; ++i)
            targets[i].ArriveSec = double(i) * 0.7;
        CastClock clock(answer, standSec);
        for (double t = 0.0; t < seconds; t += SIM_STEP_SEC)
            clock.Step(t, SIM_STEP_SEC, targets);
        return clock.Count();
    }
}

TEST_CASE("BotGatherProjection: with more casters than interrupts the finished casts grow faster than the casters", "[bots][gather]")
{
    double const one = Count(1, FiveMembers()).Finished, two = Count(2, FiveMembers()).Finished, four = Count(4, FiveMembers()).Finished;
    CHECK(one < 2.0);
    CHECK(two < 5.0);
    CHECK(four > 4.0 * two);
    // Every begun cast ends one way; those a member could answer still finish at CAST_MISS.
    CastCount const count = Count(1, FiveMembers());
    CHECK(count.Finished == Catch::Approx(CAST_MISS * (count.Interrupted + count.Stopped)));
    // Nobody to answer: every cast finishes.
    CastCount const none = Count(1, {});
    CHECK(none.Interrupted + none.Stopped == 0.0);
    CHECK(none.Begun - none.Finished <= 1.0);
}

TEST_CASE("BotGatherProjection: interrupts on cooldown and stops from the stand answer later", "[bots][gather]")
{
    CastAnswer late;
    late.Interrupts = { { 15.0, 40.0 } };
    CHECK(Count(1, late, 40.0).Interrupted == 0.0);
    CHECK(Count(1, late, 50.0).Interrupted == 1.0);
    CastAnswer stop;
    stop.Stops = { { 10.0, 0.0, 3.0, false, true, true } };
    CHECK(Count(1, stop, 20.0, 30.0).Stopped == 0.0);
    CHECK(Count(1, stop, 45.0, 30.0).Stopped > 0.0);
}

TEST_CASE("BotGatherProjection: controls of one category diminish to none", "[bots][gather]")
{
    CastAnswer answer;
    answer.Stops = { { 1.0, 0.0, 4.0, false, true, false } };
    // Stuns within 18 s of each other: the fourth is refused until the category resets.
    CHECK(Count(1, answer, 25.0).Stopped == 3.0);
    CHECK(Count(1, answer, 90.0).Stopped > 3.0);
}

TEST_CASE("BotGatherProjection: an area stop takes every open cast", "[bots][gather]")
{
    CastAnswer area;
    area.Stops = { { 60.0, 0.0, 3.0, true } };
    CHECK(Count(3, area, 6.0).Stopped >= 2.0);
}

TEST_CASE("BotGatherProjection: finished heals lengthen the kill, up to the creatures' maximum health", "[bots][gather]")
{
    Fight fight = Of(0.8e6, 0.61, 245e3);
    std::vector<Target> targets = { Casting(), Casting(), Casting(), Casting(), Gatherer(), Gatherer() };
    fight.Answer = FiveMembers();
    SimResult const answered = Simulate(fight, targets);
    fight.Answer = {};
    SimResult const open = Simulate(fight, targets);
    CHECK(open.Casts.Healed > answered.Casts.Healed);
    CHECK(open.KillSec > answered.KillSec);
    // A finished heal gives its share to every creature in the fight, and no more than it misses.
    std::vector<Target> hurt = { Casting(12.0e6), Gatherer(), Gatherer() };
    hurt[1].MaxHealth = hurt[2].MaxHealth = Gatherer().Health;
    hurt[1].Health = 0.5 * hurt[1].MaxHealth;
    hurt[2].Health = 0.9 * hurt[2].MaxHealth;
    double const before = hurt[1].Health;
    CastClock heals({}, 0.0);
    for (double t = 0.0; heals.Count().Healed == 0.0 && t < 30.0; t += SIM_STEP_SEC)
        heals.Step(t, SIM_STEP_SEC, hurt);
    CHECK(hurt[1].Health - before == Catch::Approx(0.2 * hurt[1].MaxHealth));
    CHECK(hurt[2].Health == Catch::Approx(hurt[2].MaxHealth));
    // At full health nothing is given back.
    std::vector<Target> full(1, Casting());
    CastClock clock({}, 0.0);
    for (double t = 0.0; t < 30.0; t += SIM_STEP_SEC)
        clock.Step(t, SIM_STEP_SEC, full);
    CHECK(clock.Count().Healed == 0.0);
    CHECK(full[0].Health == Catch::Approx(24.7e6));
}

TEST_CASE("BotGatherProjection: finished casts add to the chance of a death and their control takes the party's damage", "[bots][gather]")
{
    std::vector<Target> targets = { Casting(), Casting(), Casting(), Casting() };
    Fight fight = Of(0.8e6, 0.61, 245e3);
    std::vector<Body> casts = Party(0.35, 1.1);
    Step(fight, targets, casts);
    for (Target& target : targets)
        target.Casts.clear();
    std::vector<Body> none = Party(0.35, 1.1);
    Step(fight, targets, none);
    CHECK(casts[1].Deaths > 2.0 * none[1].Deaths);

    Target control = Casting();
    control.Casts = { { 0.0, 10.0, 2.0, 0.0, 0.0, 0.0, 3.0 } };
    Target calm = control;
    calm.Casts.clear();
    CHECK(Simulate(fight, { control }).KillSec > Simulate(fight, { calm }).KillSec);
}

TEST_CASE("BotGatherProjection: casters are struck first while they overrun the party", "[bots][gather]")
{
    CHECK_FALSE(Overruns(1, {}));
    CHECK_FALSE(Overruns(2, FiveMembers()));
    CHECK(Overruns(4, FiveMembers()));
    CHECK(StruckBefore(Casting(1e6), Gatherer(), 0.0, true));
    CHECK_FALSE(StruckBefore(Casting(1e6), Gatherer(), 0.0, false));
    // A spike that takes a whole pool still comes first.
    CHECK(StruckBefore(Spirit(), Casting(), 1.0e6, true));
}

TEST_CASE("BotGatherProjection: the 17 creatures of route pulls 10-12 are too many at +24, each pull alone has less than half their chance", "[bots][gather]")
{
    std::vector<std::vector<Target>> const pulls = { { Yearling(), Yearling(), Gatherer(), Casting(), Matriarch() },
        { Yearling(), Yearling(), Yearling(), Yearling(), Matriarch(), Casting(), Gatherer(), Spirit() }, { Gatherer(), Gatherer(), Casting(), Casting() } };
    Fight fight = Of(1.03e6, 0.45, 202e3);
    fight.DrawSec = 16.0;
    fight.Answer = FiveMembers();
    auto const chance = [&fight](std::vector<Target> const& targets)
    {
        std::vector<Body> bodies = Party(0.37, 1.0);
        Step(fight, targets, bodies);
        double deaths = 0.0;
        for (Body const& body : bodies)
            deaths += body.Deaths;
        return DeathChance(deaths);
    };
    std::vector<Target> all;
    for (std::vector<Target> const& pull : pulls)
        all.insert(all.end(), pull.begin(), pull.end());
    CHECK(chance(all) > MAX_DEATH_CHANCE);
    for (std::vector<Target> const& pull : pulls)
        CHECK(chance(pull) < 0.5 * chance(all));
    // Without a Spirit a pull is far from the limit.
    CHECK(chance(pulls.front()) < 0.5 * MAX_DEATH_CHANCE);
    CHECK(chance(pulls.back()) < 0.5 * MAX_DEATH_CHANCE);
}

TEST_CASE("A fight is placed by its creatures, and nothing is asked without a next creature", "[BotGatherProjection]")
{
    struct Stood { int At; int GetPosition() const { return At; } };
    Stood fought{ 1 }, waiting{ 2 };
    std::vector<Stood*> const none, fighting{ &fought }, next{ &waiting };
    int const carried = 3;

    CHECK_FALSE(FightPlace<int>(none, none, nullptr));
    CHECK_FALSE(FightPlace<int>(none, none, &carried));
    CHECK_FALSE(FightPlace<int>(fighting, none, nullptr));
    CHECK(FightPlace<int>(fighting, next, &carried) == 1);
    CHECK(FightPlace<int>(none, next, &carried) == 3);
    CHECK(FightPlace<int>(none, next, nullptr) == 2);
}

TEST_CASE("BotGatherProjection: the party's haste shortens the fight and its chance", "[bots][gather]")
{
    auto const deaths = [](bool lust, double health)
    {
        std::vector<Target> targets(8, Gatherer());
        for (Target& target : targets)
            target.Health *= health;
        Fight fight = Of(1.03e6, 0.45, 202e3, lust);
        fight.DrawSec = 1.0;
        std::vector<Body> bodies = { { true, 1.464e6, 1.464e6, 0.33, 1.0, BREWMASTER }, { false, 1.0e6, 1.0e6, 0.25 } };
        Step(fight, targets, bodies);
        return bodies[0].Deaths + bodies[1].Deaths;
    };
    CHECK(deaths(true, 0.2) > 0.0);
    CHECK(deaths(true, 0.2) < deaths(false, 0.2));
}

TEST_CASE("BotGatherProjection: a creature that may come counts with its chance", "[bots][gather]")
{
    auto const chance = [](std::vector<bool> const& comes)
    {
        double sum = 0.1;
        for (bool const in : comes)
            sum += in ? 0.2 : 0.0;
        return sum;
    };
    CHECK(ExpectedChance({}, chance) == Catch::Approx(0.1));
    CHECK(ExpectedChance({ { 1.0, 0 } }, chance) == Catch::Approx(0.3));
    CHECK(ExpectedChance({ { 0.6, 0 } }, chance) == Catch::Approx(0.22));
    CHECK(ExpectedChance({ { 0.6, 0 }, { 1.0, 1 } }, chance) == Catch::Approx(0.42));
    CHECK(ExpectedChance({ { 0.02, 0 } }, chance) == Catch::Approx(0.1));
    // Past JOIN_BRANCHES the most certain ones count whole or not at all, and the sum of the others stays exact.
    CHECK(ExpectedChance({ { 0.5, 0 }, { 0.9, 1 }, { 0.5, 2 }, { 0.5, 3 }, { 0.1, 4 } }, chance) == Catch::Approx(0.6));
}

TEST_CASE("BotGatherProjection: packs whose deaths enrage their strongest creature join by twos at +24 and by threes at +20", "[bots][gather][enrage]")
{
    TankKit kit = BLOOD;
    kit.ReachSlope = 3.0;
    // \a packs of a Matriarch and two Yearlings, whose deaths give every Matriarch half her damage more: the chance that the tank dies.
    auto const chance = [&](int packs, double scale, bool enrages)
    {
        std::vector<Target> targets;
        for (int pack = 0; pack < packs; ++pack)
        {
            Target young = Yearling(4.0 * pack);
            if (enrages)
                young.Enrages.push_back({ 1238053, 0.5, 45.0, { 241808 } });
            targets.insert(targets.end(), { Matriarch(4.0 * pack), young, young });
        }
        for (Target& target : targets)
        {
            target.Health *= scale;
            target.Tank *= scale;
        }
        Fight fight = Of(0.81e6, 0.62, 300e3);
        fight.Burst = { 0.0, 0.0 };
        fight.Removers = { { 0.0, 30.0, 0, {} } };
        double tank = 0.0;
        Chance(fight, targets, kit, 1.75e6, 0.75, 1.22, 1.0e6, &tank);
        return tank;
    };
    double const twenty = 1.0 / (1.1 * 1.1 * 1.1 * 1.1);
    INFO("+24: " << chance(2, 1.0, true) << " " << chance(3, 1.0, true) << " " << chance(3, 1.0, false) << ", +20: " << chance(3, twenty, true));
    CHECK(chance(2, 1.0, true) < OVERLAP_MAX_DEATH_CHANCE);
    CHECK(chance(3, 1.0, true) > OVERLAP_MAX_DEATH_CHANCE);
    CHECK(chance(3, 1.0, false) < OVERLAP_MAX_DEATH_CHANCE);
    CHECK(chance(3, twenty, true) < OVERLAP_MAX_DEATH_CHANCE);
}

TEST_CASE("BotGatherProjection: a pull brought to a fight is judged by a lower chance of a death than the party's own gather", "[bots][gather]")
{
    CHECK(OVERLAP_MAX_DEATH_CHANCE < MAX_DEATH_CHANCE);
    // Twelve creatures at a rate whose chance lies between the two bounds: the party lives with it alone, not beside a fight.
    auto const weakest = [](double rate, double bound, double& chance)
    {
        std::vector<Target> targets(12, Gatherer());
        for (Target& target : targets)
            target.Tank *= rate;
        std::vector<Body> bodies = Party(0.65, 0.5);
        Fight fight = Of(0.8e6, 0.61, 245e3);
        fight.MaxChance = bound;
        int const first = Step(fight, targets, bodies);
        double deaths = 0.0;
        for (Body const& body : bodies)
            deaths += body.Deaths;
        chance = DeathChance(deaths);
        return first;
    };
    bool between = false;
    for (double rate = 0.05; rate < 3.0 && !between; rate += 0.01)
    {
        double chance = 0.0;
        int const alone = weakest(rate, MAX_DEATH_CHANCE, chance);
        between = chance > OVERLAP_MAX_DEATH_CHANCE && chance < MAX_DEATH_CHANCE;
        if (between)
        {
            CHECK(alone < 0);
            CHECK(weakest(rate, OVERLAP_MAX_DEATH_CHANCE, chance) >= 0);
        }
    }
    CHECK(between);
}

TEST_CASE("BotGatherProjection: two creatures whose casts strike every member do not meet", "[bots][gather]")
{
    auto const spirit = [](double arrive, double health = 40.8e6, double spike = 1268e3)
    {
        Target target = Spirit(arrive);
        target.Health = health;
        target.Spike = target.PartySpike = spike;
        return target;
    };
    double const pool = LethalSpike(Party(0.6, 0.4));
    CHECK(pool == Catch::Approx(1.0e6));
    // One is a fight of its own, with whatever else hits single members.
    CHECK_FALSE(PartySpikesMeet({ spirit(0.0), Striker(), Striker(), Gatherer() }, pool, 1.0e6));
    CHECK(PartySpikesMeet({ spirit(0.0), Gatherer(), spirit(10.0) }, pool, 1.0e6));
    // The order of the creatures in the set does not count, only who is there first.
    CHECK(PartySpikesMeet({ spirit(10.0), spirit(0.0) }, pool, 1.0e6));
    // Two of one pack meet however they are pulled; one of another pack does not have to.
    auto const packed = [&](double arrive, uint32 pack) { Target target = spirit(arrive); target.Pack = pack; return target; };
    CHECK_FALSE(PartySpikesMeet({ packed(0.0, 3), packed(0.0, 3) }, pool, 1.0e6));
    CHECK(PartySpikesMeet({ packed(0.0, 3), packed(0.0, 3), packed(10.0, 4) }, pool, 1.0e6));
    CHECK(PartySpikesMeet({ packed(0.0, 3), packed(10.0, 4) }, pool, 1.0e6));
    // The first is dead before the second arrives.
    CHECK_FALSE(PartySpikesMeet({ spirit(0.0, 5.0e6), spirit(10.0) }, pool, 1.0e6));
    CHECK_FALSE(PartySpikesMeet({ spirit(10.0), spirit(0.0, 5.0e6) }, pool, 1.0e6));
    CHECK(PartySpikesMeet({ spirit(0.0, 5.0e6), spirit(4.0) }, pool, 1.0e6));
    // At a key where the two together leave a member health, the projection of the healing decides alone.
    CHECK_FALSE(PartySpikesMeet({ spirit(0.0, 40.8e6, 600e3), spirit(0.0, 40.8e6, 600e3) }, pool, 1.0e6));
}

TEST_CASE("BotGatherProjection: a boss beside a pack is weighed by what the pack adds", "[bots][gather]")
{
    // The Hoardmonger's rates at +24 and a pull carried into it.
    auto const boss = [](double arrive) { Target t{ 198.2e6, 241812, 311.6e3, 310.6e3, 3105.6e3, arrive }; t.Drawn = false; t.Stays = true; return t; };
    auto const pack = [] { std::vector<Target> all = { Matriarch(), Yearling(), Yearling() }; for (Target& t : all) t.Drawn = false; return all; };
    Fight fight;
    fight.D1 = 750e3;
    fight.AoeExp = 0.62;
    fight.Heal = fight.AfterOom = 260e3;
    auto const deaths = [](Fight const& of, std::vector<Target> targets, double& tank, SimResult& walked)
    {
        TankKit member;
        member.Spread = 1.0;
        std::vector<Body> bodies = { { true, 1.8e6, 1.8e6, BLOOD.Reach, 1.0, BLOOD } };
        for (int i = 0; i < 4; ++i)
            bodies.push_back({ false, 1.0e6, 1.0e6, 0.25, 1.0, member });
        Step(of, std::move(targets), bodies, &walked);
        double sum = 0.0;
        for (Body const& body : bodies)
            sum += body.Deaths;
        tank = bodies[0].Deaths;
        return sum;
    };
    double tank = 0.0, bossTank = 0.0;
    SimResult both, alone, only;
    std::vector<Target> together = pack();
    together.push_back(boss(6.0));
    double const with = deaths(fight, together, tank, both);
    // The boss lives on: the fight looked at ends with the pack, and not before the pack alone would be dead.
    REQUIRE(both.Killed);
    only = Simulate(fight, pack());
    CHECK(both.KillSec >= only.KillSec);
    CHECK(both.KillSec < Simulate(fight, { [&] { Target t = boss(0.0); t.Stays = false; return t; }() }).KillSec);

    Fight window = fight;
    window.UntilSec = both.KillSec;
    // A creature that stays is no fight of its own; the window ends one that is.
    Target counted = boss(6.0);
    CHECK(Simulate(window, { counted }).KillSec == 0.0);
    counted.Stays = false;
    double const without = deaths(window, { counted }, bossTank, alone);
    CHECK(alone.KillSec == Catch::Approx(both.KillSec).margin(0.5));
    CHECK(tank > bossTank);

    CHECK(AddedChance(0.5, 0.5) == 0.0);
    CHECK(AddedChance(0.4, 0.6) == 0.0);
    CHECK(AddedChance(1.0, 0.5) == Catch::Approx(1.0 - std::exp(-0.5)));
    CHECK(BossTakesPack(with, tank, without, OVERLAP_MAX_DEATH_CHANCE) == (AddedChance(with, without) <= OVERLAP_MAX_DEATH_CHANCE && DeathChance(tank) <= OVERLAP_MAX_DEATH_CHANCE));
    // What the pack adds, the tank's own part whatever the boss alone would do, and a boss that is death by itself.
    CHECK(BossTakesPack(1.2, 0.1, 1.0, 0.32));
    CHECK_FALSE(BossTakesPack(1.5, 0.1, 1.0, 0.32));
    CHECK_FALSE(BossTakesPack(1.2, 0.5, 1.0, 0.32));
    CHECK_FALSE(BossTakesPack(std::numeric_limits<double>::infinity(), 0.1, std::numeric_limits<double>::infinity(), 0.32));
}

TEST_CASE("BotGatherProjection: packs that are fought either way are taken together while that adds next to nothing", "[bots][gather]")
{
    CHECK(DeathsOf(0.0) == 0.0);
    CHECK(DeathChance(DeathsOf(0.3)) == Catch::Approx(0.3));
    CHECK(std::isinf(DeathsOf(1.0)));
    double const limit = OVERLAP_MAX_DEATH_CHANCE;
    auto const takes = [&](double with, double tank, double fought, double later, double scale)
    {
        return TakesTogether(DeathsOf(with), DeathsOf(tank), DeathsOf(fought) + DeathsOf(later), DeathsOf(std::max(fought, later)), limit * scale, scale);
    };
    // The danger is one pack's own: over the limit together, and no less on its own.
    CHECK(takes(0.33, 0.04, 0.32, 0.0, 1.0));
    // The one fight adds it.
    CHECK_FALSE(takes(0.33, 0.04, 0.15, 0.0, 1.0));
    // The tank's own part.
    CHECK_FALSE(takes(0.33, 0.21, 0.33, 0.0, 1.0));
    // Two fights the party comes through do not become one past the bound of the whole.
    CHECK_FALSE(takes(0.40, 0.04, 0.24, 0.24, 1.0));
    // A pack that passes that bound alone is fought past it either way.
    CHECK(takes(0.60, 0.04, 0.08, 0.58, 1.0));
    CHECK(takes(0.60, 0.04, 0.58, 0.08, 1.0));
    CHECK_FALSE(takes(0.70, 0.04, 0.08, 0.58, 1.0));
    CHECK_FALSE(takes(0.60, 0.21, 0.08, 0.58, 1.0));
    // Packs that are death apart are not taken together either.
    CHECK_FALSE(takes(1.0, 0.04, 1.0, 0.0, 1.0));
    // A wipe narrows what the one fight may add and the bound of the whole.
    CHECK(takes(0.345, 0.04, 0.315, 0.0, 1.0));
    CHECK_FALSE(takes(0.345, 0.04, 0.315, 0.0, 0.8));
    CHECK(takes(0.30, 0.04, 0.15, 0.17, 1.0));
    CHECK_FALSE(takes(0.30, 0.04, 0.15, 0.17, 0.8));
}

TEST_CASE("BotGatherProjection: a gather past the limit is taken for a pack that passes it alone", "[bots][gather]")
{
    double const limit = MAX_DEATH_CHANCE;
    auto const takes = [&](double with, double tank, double one, double two)
    {
        return GathersPastLimit(DeathsOf(with), DeathsOf(tank), DeathsOf(one) + DeathsOf(two), DeathsOf(std::max(one, two)), limit, 1.0);
    };
    CHECK(takes(0.30, 0.05, 0.29, 0.02));
    CHECK(takes(0.45, 0.05, 0.42, 0.02));
    // Each of the packs holds the limit: the gather is cut, whatever they add up to.
    CHECK_FALSE(takes(0.30, 0.05, 0.20, 0.20));
    // The gather adds a danger of its own, to the party or to the tank.
    CHECK_FALSE(takes(0.45, 0.05, 0.29, 0.02));
    CHECK_FALSE(takes(0.30, 0.26, 0.29, 0.02));
}

TEST_CASE("BotGatherProjection: a pack is taken beside a boss when the seconds saved are worth the danger added", "[bots][gather]")
{
    // The pack adds 0.22, the boss is as dangerous alone; the tank's part is mostly the boss's.
    CHECK(WorthBesideBoss(0.85, 0.32, 0.60, 0.20, 40.0));
    CHECK_FALSE(WorthBesideBoss(0.85, 0.32, 0.60, 0.20, 10.0));
    CHECK_FALSE(WorthBesideBoss(0.85, 0.52, 0.60, 0.05, 40.0));
    CHECK_FALSE(WorthBesideBoss(std::numeric_limits<double>::infinity(), 0.1, 0.60, 0.05, 300.0));

    // What the boss loses while the pack is fought beside it.
    Fight fight;
    fight.D1 = 100.0;
    fight.AoeExp = 1.0;
    Target pack, boss;
    pack.Health = 1000.0;
    pack.Drawn = false;
    boss = pack;
    boss.Health = 100000.0;
    boss.Stays = true;
    SimResult const both = Simulate(fight, { pack, boss });
    CHECK(both.Killed);
    CHECK(both.StaysDamage > 0.0);
    CHECK(both.StaysDamage < 100000.0);
    CHECK(Simulate(fight, { pack }).StaysDamage == 0.0);
}

TEST_CASE("BotGatherProjection: packs are one fight when the seconds saved are worth the danger added", "[bots][gather]")
{
    auto const worth = [](double with, double tank, double apart, double withSec, double apartSec, double scale = 1.0)
    {
        return WorthTogether(DeathsOf(with), DeathsOf(tank), DeathsOf(apart), 0.0, withSec, apartSec, scale);
    };
    // 75 seconds saved for a chance of about 0.29 more.
    CHECK(worth(0.50, 0.10, 0.30, 70.0, 145.0));
    // The same danger for ten seconds is not worth it, nor for a fight that takes longer.
    CHECK_FALSE(worth(0.50, 0.10, 0.30, 70.0, 80.0));
    CHECK_FALSE(worth(0.50, 0.10, 0.30, 90.0, 80.0));
    // The tank's own part and the whole have their bounds.
    CHECK(worth(0.50, 0.30, 0.30, 70.0, 145.0));
    CHECK_FALSE(worth(0.50, 0.36, 0.30, 70.0, 145.0));
    CHECK_FALSE(worth(0.65, 0.10, 0.60, 70.0, 145.0));
    CHECK_FALSE(worth(1.0, 0.10, 0.30, 70.0, 300.0));
    // The tank's part costs a wipe: the same danger saves enough for the others' part alone, and when the packs apart hold as much of it.
    CHECK(worth(0.53, 0.02, 0.30, 70.0, 95.0));
    CHECK_FALSE(worth(0.53, 0.30, 0.30, 70.0, 95.0));
    CHECK(WorthTogether(DeathsOf(0.53), DeathsOf(0.30), DeathsOf(0.30), DeathsOf(0.28), 70.0, 95.0, 1.0));
    // A wipe makes the party more careful.
    CHECK_FALSE(worth(0.50, 0.10, 0.30, 70.0, 145.0, 0.7));
}

TEST_CASE("BotGatherProjection: the seconds of a stand teach the curve until another creature joins", "[bots][gather]")
{
    // On their way to the tank, then on it, then with a caster that stays behind, then with fewer alive.
    CHECK_FALSE(ShowsStand(false, false, 5, 5));
    CHECK(ShowsStand(false, true, 5, 5));
    CHECK(ShowsStand(true, false, 5, 5));
    CHECK(ShowsStand(true, false, 2, 5));
    // Another joins: its way is a draw until it stands on the tank too.
    CHECK_FALSE(ShowsStand(true, false, 6, 5));
    CHECK_FALSE(ShowsStand(false, false, 6, 6));
    CHECK(ShowsStand(true, true, 6, 5));
    CHECK_FALSE(ShowsStand(true, true, 0, 1));
}

TEST_CASE("BotGatherProjection: the creature that drains the members beside the tank is struck until it is dead", "[bots][gather]")
{
    double const lethal = 1.0e6;
    Target drain, large;
    drain.Health = drain.MaxHealth = 100.0;
    large.Health = large.MaxHealth = 400.0;
    drain.Other = DRAIN_FIRST_SHARE * lethal;
    large.Other = drain.Other - 1.0;
    CHECK(StruckFirst(drain, lethal));
    CHECK_FALSE(StruckFirst(large, lethal));
    CHECK_FALSE(StruckFirst(drain, 0.0));
    CHECK(StruckBefore(drain, large, lethal));
    CHECK_FALSE(StruckBefore(large, drain, lethal));
    // A boss's harm is no reason to leave its pack for it.
    drain.Boss = true;
    CHECK_FALSE(StruckFirst(drain, lethal));
    drain.Boss = false;

    Fight fight;
    fight.D1 = 10.0;
    double drainEnds = 0.0, largeEnds = 0.0;
    Walk(fight, { large, drain }, lethal, [&](double t, std::vector<Target> const& all, std::size_t, std::size_t, double, CastClock const&)
    {
        if (all[0].Health > 0.0)
            largeEnds = t;
        if (all[1].Health > 0.0)
            drainEnds = t;
    });
    CHECK(drainEnds < largeEnds / 2.0);
}

TEST_CASE("BotGatherProjection: a boss's blows scatter less than a pack's on the members beside the tank", "[bots][gather]")
{
    Fight fight;
    fight.D1 = 1.0e6;
    fight.AoeExp = 0.6;
    fight.Heal = fight.AfterOom = 300e3;
    auto const deaths = [](Fight const& of, bool boss, double other, double& tank)
    {
        TankKit member;
        member.Spread = 1.2;
        std::vector<Body> bodies = { { true, 1.8e6, 1.8e6, BLOOD.Reach, 1.0, BLOOD } };
        for (int i = 0; i < 4; ++i)
            bodies.push_back({ false, 1.0e6, 1.0e6, 0.16, 1.0, member });
        Target target{ 150.0e6, 1, 200.0e3, other, 0.0, 0.0 };
        target.Drawn = false;
        target.Boss = boss;
        Step(of, { target }, bodies);
        tank = bodies[0].Deaths;
        double sum = 0.0;
        for (std::size_t i = 1; i < bodies.size(); ++i)
            sum += bodies[i].Deaths;
        return sum;
    };
    double tankOfBoss = 0.0, tankOfPack = 0.0;
    double const boss = deaths(fight, true, 200e3, tankOfBoss), pack = deaths(fight, false, 200e3, tankOfPack);
    // While the healing answers the mean loss only the scatter is left, and the chance follows its square. The tank's part is the same.
    CHECK(boss == Catch::Approx(pack * BOSS_SCATTER * BOSS_SCATTER).epsilon(0.02));
    CHECK(tankOfBoss == Catch::Approx(tankOfPack));
    // A loss the healing does not answer counts whole, whoever deals it.
    fight.Heal = fight.AfterOom = 0.0;
    fight.UntilSec = 5.0;
    double const unhealed = deaths(fight, true, 2.0e6, tankOfBoss);
    CHECK(std::isfinite(unhealed));
    CHECK(unhealed > 2.0 * BOSS_SCATTER * BOSS_SCATTER * deaths(fight, false, 2.0e6, tankOfPack));
}

TEST_CASE("BotGatherProjection: a creature whose blows vary little costs the others less than one of the same mean that varies as any", "[bots][gather]")
{
    Fight fight;
    fight.D1 = 1.0e6;
    fight.AoeExp = 0.6;
    fight.Heal = fight.AfterOom = 300e3;
    auto const deaths = [&](double scatter)
    {
        TankKit member;
        member.Spread = 1.2;
        std::vector<Body> bodies = { { true, 1.8e6, 1.8e6, BLOOD.Reach, 1.0, BLOOD } };
        for (uint32 i = 0; i < 4; ++i)
            bodies.push_back({ false, 1.0e6, 1.0e6, 0.16, 1.0, member });
        Target target{ 150.0e6, 1, 0.0, 200.0e3, 0.0, 0.0 };
        target.Drawn = false;
        target.Scatter = scatter;
        Step(fight, { target }, bodies);
        double sum = 0.0;
        for (std::size_t i = 1; i < bodies.size(); ++i)
            sum += bodies[i].Deaths;
        return sum;
    };
    CHECK(Target{}.Scatter == 1.0);
    CHECK(deaths(0.35) == Catch::Approx(deaths(1.0) * 0.35 * 0.35).epsilon(0.02));
}

TEST_CASE("BotGatherProjection: a creature's shield is dealt away before its health", "[bots][gather]")
{
    Target target = Gatherer();
    target.Shields = { { 5.0, 18.0, 60.0, 5e6 } };
    target.RaiseShields(4.0);
    CHECK(target.Absorb == 0.0);
    target.RaiseShields(5.0);
    CHECK(target.Absorb == 5e6);
    double const health = target.Health;
    CHECK(target.Strike(3e6) == 3e6);
    CHECK(target.Health == health);
    CHECK(target.Strike(3e6) == 2e6);
    CHECK(target.Health == health - 1e6);
    // The next one takes the place of what is left; one that holds shorter than the repeat ends.
    target.RaiseShields(23.0);
    CHECK(target.Absorb == 5e6);
    Target brief = Gatherer();
    brief.Shields = { { 0.0, 0.0, 10.0, 5e6 } };
    brief.RaiseShields(0.0);
    brief.RaiseShields(9.0);
    CHECK(brief.Absorb == 5e6);
    brief.RaiseShields(10.0);
    CHECK(brief.Absorb == 0.0);
}

TEST_CASE("BotGatherProjection: maximum health an aura gives ends with the aura", "[bots][gather]")
{
    // A tank of 1 million with 300,000 more for a while: its health goes by the same amount, not below 1.
    Body flat = { true, 1.3e6, 1.3e6 };
    flat.Raises = { { 8.0, 3.0e5, false } };
    EndRaises(flat, 7.5);
    CHECK(flat.MaxPool == 1.3e6);
    EndRaises(flat, 8.0);
    CHECK(flat.MaxPool == Catch::Approx(1.0e6));
    CHECK(flat.Pool == Catch::Approx(1.0e6));
    // It ends once.
    EndRaises(flat, 9.0);
    CHECK(flat.MaxPool == Catch::Approx(1.0e6));
    Body low = { true, 2.0e5, 1.3e6 };
    low.Raises = { { 8.0, 3.0e5, false } };
    EndRaises(low, 8.0);
    CHECK(low.Pool == 1.0);
    // A raise in percent leaves the share of the health as it is.
    Body scaled = { true, 6.5e5, 1.3e6 };
    scaled.Raises = { { 8.0, 3.0e5, true } };
    EndRaises(scaled, 8.0);
    CHECK(scaled.MaxPool == Catch::Approx(1.0e6));
    CHECK(scaled.Pool == Catch::Approx(5.0e5));
}

TEST_CASE("BotGatherProjection: a tank's raised maximum does not make a long gather safe", "[bots][gather]")
{
    // Vampiric Blood runs when the tank chooses its next gather and is over soon after the stand.
    auto const danger = [](double maximum, std::vector<HealthRaise> raises)
    {
        TankKit kit = BLOOD;
        kit.ReachSlope = 3.0;
        std::vector<Body> bodies = { { true, maximum, maximum, kit.Reach, 1.0, kit } };
        bodies[0].Raises = std::move(raises);
        std::vector<Target> targets;
        for (int i = 0; i < 9; ++i)
        {
            targets.push_back(Gatherer());
            targets.back().Drawn = false;
        }
        Fight fight = Of(0.76e6, 0.66, 320e3);
        fight.DrawSec = 0.0;
        Step(fight, targets, bodies);
        return DeathChance(bodies[0].Deaths);
    };
    double const lasting = danger(1.77e6, {}), raised = danger(2.35e6, {}), ends = danger(2.35e6, { { 6.0, 5.8e5, false } });
    CHECK(raised < 0.75 * lasting);
    CHECK(ends > raised);
    CHECK(ends > 0.8 * lasting);
}

TEST_CASE("BotGatherProjection: a party on its way to the next pack leaves the creatures of its fight alive longer", "[bots][gather]")
{
    std::vector<Target> targets;
    for (int i = 0; i < 9; ++i)
    {
        targets.push_back(Gatherer());
        targets.back().Drawn = false;
    }
    Fight fight = Of(0.76e6, 0.66, 320e3);
    fight.DrawSec = 0.0;
    double const stands = Simulate(fight, targets).KillSec;
    fight.Follows = true;
    fight.WalkSec = 12.0;
    fight.DrawSec = 20.0;
    SimResult const walks = Simulate(fight, targets);
    // What it does not deal on the walk and beside the draw is dealt after the stand.
    double const lost = 6.0 * (1.0 - BESIDE_LEAVE_PACE) + 6.0 * (1.0 - BESIDE_WALK_PACE) + 8.0 * (1.0 - BESIDE_DRAW_PACE);
    CHECK(walks.KillSec == Catch::Approx(stands + lost).margin(2.5));
    // The second each of them dies at is the second they all do: they lose health alike.
    REQUIRE(walks.DeadSec.size() == targets.size());
    for (double const sec : walks.DeadSec)
        CHECK(sec == Catch::Approx(walks.KillSec).margin(1.0));
    // The ones at the last of their health are dead before the party is there.
    for (Target& target : targets)
        target.Health *= 0.1;
    CHECK(Simulate(fight, targets).KillSec < fight.WalkSec);
}
