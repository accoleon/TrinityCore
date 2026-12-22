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
    Target Striker(double arrive = 0.0) { return { 24.5e6, 241816, 78e3, 104e3, 1071e3, arrive }; }
    Target Tender(double arrive = 0.0) { return { 24.7e6, 241814, 49.6e3, 1.2e3, 313e3, arrive }; }
    Target Spirit(double arrive = 0.0) { return { 40.8e6, 245855, 163.5e3, 153.7e3, 1268e3, arrive }; }

    std::vector<Body> Party(double tankReach, double otherReach, double tankOwn = 1.0, double otherOwn = 1.0)
    {
        std::vector<Body> bodies = { { true, 1.465e6, 1.465e6, tankReach, tankOwn } };
        for (double const pool : { 1.05e6, 1.10e6, 1.146e6, 1.0e6 })
            bodies.push_back({ false, pool, pool, otherReach / 4.0, otherOwn });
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
        Fight fight = Of(1.03e6, 0.45, 202e3, true);
        fight.DrawSec = draw;
        std::vector<Body> bodies = { { true, 1.464e6, 1.464e6, 0.37 } };
        for (double const pool : { 1.145e6, 0.954e6, 1.0e6, 0.91e6 })
            bodies.push_back({ false, pool, pool, 0.25 });
        Step(fight, all, bodies);
        double deaths = 0.0;
        for (Body const& body : bodies)
            deaths += body.Deaths;
        return DeathChance(deaths);
    }
}

TEST_CASE("BotGatherProjection: the first gather at +24 is nine creatures, and a row's scatter does not change it", "[bots][gather]")
{
    CHECK(FirstGather(9) < MAX_DEATH_CHANCE);
    CHECK(FirstGather(14) > MAX_DEATH_CHANCE);
    // The rows of three waves lay within a fifth of each other; a fifth less leaves room for fourteen.
    for (double const rate : { 0.8, 0.9, 1.1, 1.2 })
    {
        CHECK(FirstGather(9, rate) < MAX_DEATH_CHANCE);
        CHECK((rate < 1.0 || FirstGather(14, rate) > MAX_DEATH_CHANCE));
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

TEST_CASE("BotGatherProjection: what a party has ready takes its part of the chance from the stand on", "[bots][gather]")
{
    auto const deaths = [](double drawSec, double major, double group)
    {
        Fight fight = Of(1.03e6, 0.45, 202e3);
        fight.DrawSec = drawSec;
        fight.Burst = { 0.0, major };
        fight.GroupReady = group;
        std::vector<Body> bodies = Party(0.37, 1.0);
        Target one = Yearling(), two = Yearling();
        SimResult walked;
        Step(fight, { one, two }, bodies, &walked);
        REQUIRE(walked.KillSec < drawSec + SAVES_SEC);
        double sum = 0.0;
        for (Body const& body : bodies)
            sum += body.Deaths;
        return sum;
    };
    double const none = deaths(0.0, 0.0, 0.0);
    CHECK(deaths(0.0, 1.0, 0.0) == Catch::Approx(none * std::exp(-MAJOR_SAVES)));
    CHECK(deaths(0.0, 0.0, 1.0) == Catch::Approx(none * std::exp(-GROUP_SAVES)));
    // The draw's part of the chance stays whole.
    double const drawn = deaths(20.0, 0.0, 0.0) - none;
    CHECK(deaths(20.0, 1.0, 0.0) > none * std::exp(-MAJOR_SAVES) + 0.9 * drawn);
}

TEST_CASE("BotGatherProjection: a member's chance to die a second", "[bots][gather]")
{
    Body other = { false, 1000.0, 1000.0 };
    CHECK(DeathsPerSec(other, 100.0, 1) == Catch::Approx(OTHER_DEATHS * 0.01));
    // The mean of the members: four of them hurt alike are one chance.
    CHECK(4.0 * DeathsPerSec(other, 100.0, 4) == Catch::Approx(DeathsPerSec(other, 100.0, 1)));
    // What it has counts, down to POOL_FLOOR of its maximum: one sample at low health is not an end.
    other.Pool = 800.0;
    CHECK(DeathsPerSec(other, 100.0, 1) == Catch::Approx(OTHER_DEATHS * 0.125 * 0.125));
    other.Pool = 100.0;
    CHECK(DeathsPerSec(other, 100.0, 1) == Catch::Approx(OTHER_DEATHS * 0.01 / (POOL_FLOOR * POOL_FLOOR)));
    Body const tank = { true, 1000.0, 1000.0 };
    CHECK(DeathsPerSec(tank, 200.0, 4) == Catch::Approx(4.0 * DeathsPerSec(tank, 100.0, 4)));
    CHECK(DeathChance(0.0) == 0.0);
    CHECK(DeathChance(1.0e9) == Catch::Approx(1.0));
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
    CHECK(OwnHealing(true, 2.0e6, 1.0e6) == Catch::Approx(2.0 * OwnHealing(true, 1.0e6, 1.0e6)));
    double const one = OwnHealing(false, 1.0e6, 1.0e6), two = OwnHealing(false, 2.0e6, 1.0e6);
    CHECK(two > one);
    CHECK(two < 2.0 * one);
    CHECK(OwnHealing(false, 0.0, 1.0e6) == 0.0);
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

    // Nothing in reach until the pack stands: the draw is part of the time.
    SimResult const drawn = Run({ Fighter(1000.0) }, 13.0);
    REQUIRE(drawn.Killed);
    REQUIRE(drawn.KillSec == Catch::Approx(23.0));
    REQUIRE(drawn.DamageStart == Catch::Approx(100.0));

    // The running fight is killed before the pack arrives, and the fight is not over until it came.
    REQUIRE(Run({ Fighting(500.0), Fighter(500.0, 13.0) }).KillSec == Catch::Approx(18.0));
}

TEST_CASE("BotGatherProjection: a patrol's arrival is measured from the first creature fighting", "[bots][gather]")
{
    // The stand is at 10 s: a patrol arriving at 8 s stands with the pack.
    REQUIRE(Run({ Fighter(500.0), Fighter(500.0, 8.0) }, 10.0).KillSec == Catch::Approx(Run({ Fighter(500.0), Fighter(500.0) }, 10.0).KillSec));
    // One arriving at 30 s comes 20 s after the stand.
    REQUIRE(Run({ Fighter(500.0), Fighter(500.0, 30.0) }, 10.0).KillSec == Catch::Approx(35.0));
}

TEST_CASE("BotGatherProjection: the major cooldowns start at the stand of a pack brought over", "[bots][gather]")
{
    BurstPlan const burst = { 1.0, 1.0 };
    // The running fight dies at the fitted curve's pace before the stand, the pack at the burst's after it.
    REQUIRE(Run({ Fighting(1000.0), Fighter(100.0) }, 20.0, burst).KillSec == Catch::Approx(21.0));
    REQUIRE(Run({ Fighting(900.0) }, 20.0, burst).KillSec == Catch::Approx(9.0));
    REQUIRE(Run({ Fighter(1000.0) }, 10.0, burst).KillSec < 20.0);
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
    // A tank with healing to spare: its chance until the stand is the square of the share.
    auto const deaths = [](bool isDrawn)
    {
        Fight fight = Of(1.0e9, 0.6, 1.0e6);
        fight.DrawSec = 30.0;
        Target target = { 1.0, 1, 100.0, 0.0, 0.0 };
        target.Drawn = isDrawn;
        Target kept = { 1.0, 2, 0.0, 0.0, 0.0 };
        target.ArriveSec = kept.ArriveSec = 0.0;
        std::vector<Body> bodies = { { true, 1000.0, 1000.0, 1.0, 0.0 } };
        if (!isDrawn)
            target.Health = 1.0e12;
        fight.D1 = isDrawn ? 1.0e9 : 1.0;
        fight.Burst.Ready = 0.0;
        SimResult walked;
        Step(fight, { target, kept }, bodies, &walked);
        return bodies[0].Deaths / std::min(walked.KillSec, fight.DrawSec + SIM_HORIZON_SEC);
    };
    CHECK(deaths(false) == Catch::Approx(TANK_DEATHS * 0.01).epsilon(0.15));
    CHECK(deaths(true) == Catch::Approx(TANK_DEATHS * 0.01 * DRAW_TANK_SHARE * DRAW_TANK_SHARE).epsilon(0.3));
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

TEST_CASE("BotGatherProjection: the 17 creatures of route pulls 10-12 are too many at +24, each pull alone is not", "[bots][gather]")
{
    std::vector<std::vector<Target>> const pulls = { { Yearling(), Yearling(), Gatherer(), Casting(), Matriarch() },
        { Yearling(), Yearling(), Yearling(), Yearling(), Matriarch(), Casting(), Gatherer(), Spirit() }, { Gatherer(), Gatherer(), Casting(), Casting() } };
    Fight fight = Of(1.03e6, 0.45, 202e3);
    fight.DrawSec = 16.0;
    fight.Answer = FiveMembers();
    std::vector<Target> all;
    for (std::vector<Target> const& pull : pulls)
    {
        std::vector<Body> bodies = Party(0.37, 1.0);
        CHECK(Step(fight, pull, bodies) == -1);
        all.insert(all.end(), pull.begin(), pull.end());
    }
    std::vector<Body> bodies = Party(0.37, 1.0);
    CHECK(Step(fight, all, bodies) >= 0);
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

TEST_CASE("BotGatherProjection: the party's haste leaves a part of the chance", "[bots][gather]")
{
    auto const deaths = [](bool lust, double health)
    {
        std::vector<Target> targets(8, Gatherer());
        for (Target& target : targets)
            target.Health *= health;
        Fight fight = Of(1.03e6, 0.45, 202e3, lust);
        fight.DrawSec = 1.0;
        std::vector<Body> bodies = { { true, 1.464e6, 1.464e6, 0.37 }, { false, 1.0e6, 1.0e6, 0.25 } };
        Step(fight, targets, bodies);
        return bodies[0].Deaths + bodies[1].Deaths;
    };
    // A fight that ends within the haste has HASTE_DEATHS of it at most (the haste also shortens it).
    CHECK(deaths(true, 0.2) > 0.0);
    CHECK(deaths(true, 0.2) < HASTE_DEATHS * deaths(false, 0.2) * 1.2);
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
    // The first is dead before the second arrives.
    CHECK_FALSE(PartySpikesMeet({ spirit(0.0, 5.0e6), spirit(10.0) }, pool, 1.0e6));
    CHECK_FALSE(PartySpikesMeet({ spirit(10.0), spirit(0.0, 5.0e6) }, pool, 1.0e6));
    CHECK(PartySpikesMeet({ spirit(0.0, 5.0e6), spirit(4.0) }, pool, 1.0e6));
    // At a key where the two together leave a member health, the projection of the healing decides alone.
    CHECK_FALSE(PartySpikesMeet({ spirit(0.0, 40.8e6, 600e3), spirit(0.0, 40.8e6, 600e3) }, pool, 1.0e6));
}
