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
