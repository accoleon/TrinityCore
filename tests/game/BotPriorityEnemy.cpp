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
#include "BotPriorityEnemy.h"

namespace
{
    using namespace BotPriorityEnemy;

    // Rows of `bot_gather_incoming` at level 24, on members of 1.2M health.
    Enemy Of(double health, double tank, double others, bool caster = false, bool overrun = false, double x = 0.0)
    {
        return { health, Harm(tank, others, 1.2e6), caster, overrun, x, 0.0 };
    }
    Enemy Spirit(double health = 40.7e6) { return Of(health, 163490, 153689); }
    Enemy Tender(bool overrun = false) { return Of(24e6, 49563, 0, true, overrun); }
    Enemy Matriarch(double health = 31e6) { return Of(health, 165629, 0); }
    Enemy Gatherer(double x = 0.0) { return Of(27e6, 87965, 17949, false, false, x); }
    Enemy Mystic() { return Of(24.4e6, 28319, 0, true); }
    Enemy Beasttamer() { return Of(25.7e6, 117140, 0); }
    Enemy Saberfang() { return Of(21.7e6, 92960, 0); }
    Enemy Warbringer(double health = 45.9e6) { return Of(health, 178794, 180103); }

    // The damage a second each enemy of a stand takes at +24; the area damage is what the strikes on one leave of it.
    constexpr double PerEnemy = 3.6e5;
    constexpr double Area = 2.5e5;

    /// A Spirit of Hunger and its Starvation Effigy: 3.5M health at +24, Insatiable Hunger takes 15 % of the maximum health for 25 s.
    Enemy Hungry(double health = 40.7e6, double effigyHealth = 3.53e6)
    {
        Enemy enemy = Spirit(health);
        enemy.Summons.push_back({ 25.5, effigyHealth, 0.0, Area, 0.15, 8.0, 6.1, 25.0, 4 });
        return enemy;
    }
    /// A Ruthless Totemcaller and its Magma Totem, which one strike kills.
    Enemy Totemcaller(double health = 27.1e6, double totemHealth = 54e3)
    {
        Enemy enemy = Of(health, 172222, 0);
        enemy.Summons.push_back({ 16.0, totemHealth, Harm(15031, 73094, 1.2e6), Area });
        return enemy;
    }
    int Struck(std::vector<Enemy> const& enemies, int held) { return Pick(enemies, held, PerEnemy * double(enemies.size()), PerEnemy); }
}

TEST_CASE("Priority enemy: what a second of its life costs decides, not its casts or its health alone", "[botpriority]")
{
    REQUIRE(Pick({ Tender(), Spirit(), Matriarch(), Gatherer() }, -1) == 1);
    REQUIRE(Pick({ Tender(true), Spirit(), Matriarch() }, -1) == 1);
    // Still the Spirit at a third of its health.
    REQUIRE(Pick({ Tender(), Spirit(13e6), Matriarch(), Gatherer() }, -1) == 1);
    // Equal harm: the one with the most health, which holds the party at the stand.
    REQUIRE(Pick({ Matriarch(10e6), Matriarch(30e6), Matriarch(20e6) }, -1) == 1);
    // More casts than the party answers: a caster before the plain creatures.
    REQUIRE(Pick({ Matriarch(), Tender(true), Gatherer() }, -1) == 1);
}

TEST_CASE("Priority enemy: the cleave from beside it counts", "[botpriority]")
{
    // Two alike, the first alone at the stack's edge.
    REQUIRE(Pick({ Gatherer(-9.0), Gatherer(0.0), Gatherer(2.0), Gatherer(4.0) }, -1) != 0);
}

TEST_CASE("Priority enemy: the one whose death ends the hazard comes first", "[botpriority]")
{
    Enemy squall = Gatherer();
    squall.Ends = true;
    REQUIRE(Pick({ Spirit(), Matriarch(), squall, Tender(true) }, 0) == 2);
    REQUIRE(Pick({ Spirit(), squall }, 0) == 1);
    REQUIRE(Pick({ squall }, -1) == 0);
    REQUIRE(Pick({ Spirit(), Gatherer() }, -1) == -1);
    // Whatever the others summon.
    REQUIRE(Struck({ Totemcaller(), squall, Matriarch() }, 0) == 1);
    REQUIRE(Struck({ Hungry(), squall }, -1) == 1);
    // Two enemies with a summoner among them stay without a priority.
    REQUIRE(Struck({ Hungry(), Matriarch() }, -1) == -1);
}

TEST_CASE("Priority enemy: held until another is worth far more, none below three enemies", "[botpriority]")
{
    REQUIRE(Pick({ Matriarch(25e6), Matriarch(31e6), Gatherer() }, 0) == 0);
    // Struck down to half the health of one alike it gives way, so that the health of the pack falls together.
    REQUIRE(Pick({ Matriarch(15e6), Matriarch(31e6), Gatherer() }, 0) == 1);
    REQUIRE(Pick({ Matriarch(), Spirit(), Gatherer() }, 0) == 1);
    REQUIRE(Pick({ Matriarch(), Spirit() }, -1) == -1);
    REQUIRE(Pick({}, -1) == -1);
}

TEST_CASE("Priority enemy: two alike ones that outlast the rest fall together", "[botpriority]")
{
    auto const big = [](double pct, double x = 0.0)
    {
        Enemy enemy = Of(35e6 * pct / 100.0, 178794, 180103, false, false, x);
        enemy.MaxHealth = 35e6;
        return enemy;
    };
    auto const pack = [&](Enemy const& first, Enemy const& second)
    {
        std::vector<Enemy> enemies{ first, second };
        for (int i = 0; i < 6; ++i)
        {
            enemies.push_back(Saberfang());
            enemies.back().Health = 0.4 * enemies.back().Health;
            enemies.back().MaxHealth = 21.7e6;
        }
        return enemies;
    };
    // The cleave from beside either is the same, and most of what both are worth in a large pack: the health decides.
    REQUIRE(Pick(pack(big(60), big(65)), 0) == 0);
    REQUIRE(Pick(pack(big(60), big(67)), 0) == 1);
    REQUIRE(Pick(pack(big(60), big(67)), 1) == 1);
    REQUIRE(Pick(pack(big(67), big(60)), 1) == 0);
    // One out of the other's cleave is a walk away, and one that a third outlasts holds nobody at the end.
    REQUIRE(Pick(pack(big(60), big(67, 9.0)), 0) == 0);
    std::vector<Enemy> outlasted = pack(big(60), big(67));
    outlasted.push_back(Spirit());
    REQUIRE(Level(outlasted, 0) == 0);
    // So do two that the guide names, which come before every other enemy.
    auto const named = [&](double first, double second)
    {
        std::vector<Enemy> enemies = pack(big(first), big(second));
        enemies[0].Focus = enemies[1].Focus = 1;
        return enemies;
    };
    REQUIRE(Pick(named(60, 65), 0) == 0);
    REQUIRE(Pick(named(60, 67), 0) == 1);
    REQUIRE(Pick(named(60, 65), 1) == 1);
    REQUIRE(Pick(named(67, 60), 1) == 0);
    // They stay levelled when only the two are left; two of different kinds are each member's own pick.
    REQUIRE(Pick({ big(20), big(25) }, 0) == 0);
    REQUIRE(Pick({ big(20), big(27) }, 0) == 1);
    REQUIRE(Pick({ big(20), big(21) }, -1) == 1);
    REQUIRE(Pick({ big(20), big(40, 9.0) }, 0) == -1);
    REQUIRE(Pick({ big(20), Spirit() }, 0) == -1);
}

TEST_CASE("Priority enemy: one whose summons outlive the area damage comes before every other", "[botpriority]")
{
    // Whatever is held, and however little health it has left.
    REQUIRE(Struck({ Matriarch(), Tender(), Hungry(10e6), Gatherer() }, 0) == 2);
    REQUIRE(Struck({ Matriarch(), Tender(), Hungry(10e6), Gatherer() }, 1) == 2);
    REQUIRE(Struck({ Matriarch(), Tender(true), Hungry(), Gatherer() }, 1) == 2);
    // Two of them: the one struck now is kept.
    REQUIRE(Struck({ Matriarch(), Hungry(35e6), Hungry() }, 1) == 1);
}

TEST_CASE("Priority enemy: one whose summons the area damage kills as they appear is struck in its turn", "[botpriority]")
{
    // The Grizzled Warbringer first, down to a quarter of its health, also from a Totemcaller struck now.
    REQUIRE(Struck({ Totemcaller(), Warbringer(), Totemcaller(), Beasttamer(), Saberfang() }, 0) == 1);
    REQUIRE(Struck({ Totemcaller(), Warbringer(12e6), Totemcaller(), Beasttamer(), Saberfang() }, 0) == 1);
    // Without one the caster.
    REQUIRE(Struck({ Totemcaller(), Mystic(), Totemcaller(), Beasttamer(), Saberfang() }, -1) == 1);
    // The same creature with a summon as tough as an Effigy that strikes the party as hard as a Totem comes first.
    Enemy tough = Totemcaller(27.1e6, 10e6);
    REQUIRE(Struck({ tough, Mystic(), Beasttamer(), Saberfang() }, -1) == 0);
}

TEST_CASE("Priority enemy: what a summon costs", "[botpriority]")
{
    // Dead after 8 s at the earliest: no cast ends in 6 s, one in 11 s, and in part of the lives between.
    CHECK(CastsEnded(6.0, 8.0, 6.0) == 0.0);
    CHECK(CastsEnded(10.5, 8.0, 6.0) == 1.0);
    CHECK((CastsEnded(8.0, 8.0, 6.0) > 0.3 && CastsEnded(8.0, 8.0, 6.0) < 0.7));
    CHECK(CastsEnded(20.0, 8.0, 6.0) > 2.0);
    CHECK(CastsEnded(20.0, 8.0, 0.0) == 0.0);

    std::vector<Enemy> const valley = { Hungry(), Matriarch(), Tender(), Gatherer() };
    std::vector<Enemy> const ridge = { Totemcaller(), Totemcaller(), Mystic(), Warbringer(), Beasttamer() };
    double const party = PerEnemy * 5.0;
    CHECK(SummonCosts(valley, Costs(valley), party)[0] > 2.0 * SUMMONER_COST);
    CHECK(SummonCosts(ridge, Costs(ridge), party)[0] < 0.2 * SUMMONER_COST);
    CHECK(Summoners(valley, party) == std::vector<bool>{ true, false, false, false });
    CHECK(Summoners(ridge, party) == std::vector<bool>{ false, false, false, false, false });
    // The last enemy of a stand is one still.
    CHECK(Summoners({ Hungry() }, 2.0 * PerEnemy) == std::vector<bool>{ true });
    // An Effigy with so little health that the area damage has it dead before its first cast ends costs little.
    std::vector<Enemy> const low = { Hungry(40.7e6, 0.2e6), Matriarch(), Tender(), Gatherer() };
    CHECK_FALSE(Summoners(low, party)[0]);
    // A party whose damage is not known counts no summon.
    CHECK(SummonCosts(valley, Costs(valley), 0.0)[0] == 0.0);
}

TEST_CASE("Priority enemy: the fewest dealers that close a gap", "[botpriority]")
{
    REQUIRE(Missing(4e6, 400e3, 13.0) == 0.0);
    REQUIRE(Missing(4e6, 200e3, 10.0) == 200e3);
    REQUIRE(Fewest({ 90.0, 100.0, 110.0 }, 0.0).empty());
    REQUIRE(Fewest({ 90.0, 100.0, 110.0 }, 95.0) == std::vector<std::size_t>{ 1 });
    REQUIRE(Fewest({ 90.0, 100.0, 110.0 }, 190.0) == std::vector<std::size_t>{ 2, 0 });
    REQUIRE(Fewest({ 90.0, 100.0, 110.0 }, 1000.0).size() == 3);
}

TEST_CASE("Priority enemy: a caster's guard is given farther out than it is taken back", "[botpriority]")
{
    REQUIRE(NeedsOwnGuard(9.0f, false));
    REQUIRE(!NeedsOwnGuard(6.0f, false));
    // The stack shifts by a step: the guard stays.
    REQUIRE(NeedsOwnGuard(6.0f, true));
    REQUIRE(!NeedsOwnGuard(4.0f, true));
}

TEST_CASE("Priority enemy: who is sent to a kill-first creature", "[botpriority]")
{
    using BotPriorityEnemy::Send;
    // The smallest that is enough, those of a later turn only when the ones before them are not.
    REQUIRE(Send({ { 50.0, 2 }, { 100.0, 0 }, { 80.0, 0 } }, 40.0) == std::vector<std::size_t>{ 2 });
    REQUIRE(Send({ { 50.0, 2 }, { 100.0, 0 }, { 80.0, 0 } }, 200.0) == std::vector<std::size_t>{ 1, 2, 0 });
    REQUIRE(Send({ { 50.0, 2 }, { 100.0, 0 } }, 0.0).empty());
    // A creature's own loss counts in full after six seconds, a dealer's strikes show in it over the seconds after the order.
    REQUIRE(AreaOn(400.0, 200.0, 0.0, 0.5) == 300.0);
    REQUIRE(OwnTrust(0.0) == 0.0);
    REQUIRE(OwnTrust(8.0) == 1.0);
    REQUIRE(Seen(0.0) == 0.0);
    REQUIRE(Seen(4.0) > 0.85);
    REQUIRE(Send({ { 0.0, 0 }, { 50.0, 2 } }, 10.0) == std::vector<std::size_t>{ 1 });
    REQUIRE(Send({ { 50.0, BotPriorityEnemy::STORM_TURN }, { 60.0, 1 }, { 80.0, 0 } }, 130.0) == std::vector<std::size_t>{ 2, 1 });
    // A Feral Druid and an Outlaw Rogue first, a Subtlety Rogue and a Havoc Demon Hunter next, one in its storm last.
    REQUIRE(BotPriorityEnemy::TurnOf(103, false) == 0);
    REQUIRE(BotPriorityEnemy::TurnOf(260, false) == 0);
    REQUIRE(BotPriorityEnemy::TurnOf(261, false) < BotPriorityEnemy::TurnOf(71, false));
    REQUIRE(BotPriorityEnemy::TurnOf(71, false) < BotPriorityEnemy::TurnOf(103, true));
}

TEST_CASE("Priority enemy: an enemy that heals the others costs what they cost while its heals are dealt again", "[botpriority]")
{
    auto const with = [](Enemy enemy, double maxHealth, double healPerSec = 0.0, double x = 0.0)
    {
        enemy.MaxHealth = maxHealth;
        enemy.HealPerSec = healPerSec;
        enemy.X = x;
        return enemy;
    };
    // A fifth of everybody's maximum health every 29 seconds.
    constexpr double Heals = 0.2 / 29.0;
    Enemy const striker = with(Of(24.5e6, 78086, 100000), 24.5e6);
    Enemy const gatherer = with(Gatherer(), 27e6);
    std::vector<Enemy> const pack = { with(Tender(), 24e6, Heals), striker, gatherer, gatherer };
    // Without the party's damage the heals are not counted, with it their caster is struck first.
    CHECK(Pick(pack, -1) == 1);
    CHECK(Pick(pack, -1, 2.0e6) == 0);
    // The more damage the party deals the less its heals cost, and twice as many land while the casts overrun it.
    CHECK(HealCost(pack[0], 100e6, 1.0e6, 1.0) > HealCost(pack[0], 100e6, 2.0e6, 1.0));
    Enemy overrun = pack[0];
    overrun.Overrun = true;
    CHECK(HealCost(overrun, 100e6, 1.0e6, 1.0) == 2.0 * HealCost(pack[0], 100e6, 1.0e6, 1.0));
    CHECK(HealCost(striker, 100e6, 1.0e6, 1.0) == 0.0);
    // One whose summons outlive the area damage stays before it.
    CHECK(Pick({ pack[0], with(Hungry(), 40.7e6), striker, gatherer }, -1, 2.0e6) == 1);
}

TEST_CASE("Priority enemy: a kill-first creature is struck past the leash as far as its cast takes maximum health", "[botpriority]")
{
    // Insatiable Hunger reaches 60 yd, the assist's leash is 40.
    REQUIRE(LeashYd(40.0f, 60.0f) == 60.0f);
    REQUIRE(LeashYd(40.0f, 0.0f) == 40.0f);
    REQUIRE(LeashYd(40.0f, 10.0f) == 40.0f);
}

TEST_CASE("Priority enemy: of two enemies a ward the area damage does not break before it is renewed comes first", "[botpriority]")
{
    // Terra Rumbler with Rumbling Ward beside an Avatar of Determination and a Glacial Revenant, 9 s before the next ward.
    auto const rumbler = [](double left, double renewSec)
    {
        Enemy enemy = Of(24.5e6, 101000, 154000);
        enemy.Ward = left;
        enemy.WardRenewSec = renewSec;
        return enemy;
    };
    Enemy const avatar = Of(54.4e6, 199000, 75000), revenant = Of(25.8e6, 99000, 61000);
    REQUIRE(Pick({ avatar, revenant, rumbler(0.0, 0.0) }, 0, 0.0, 4.0e5) == 0);
    // In a pack what a second of its life costs decides, whatever stands on it.
    REQUIRE(Pick({ avatar, revenant, rumbler(4.9e6, 9.0) }, -1, 0.0, 4.0e5) == 0);
    // The area damage breaks it in time: the target stays.
    REQUIRE(Pick({ avatar, revenant, rumbler(4.9e6, 18.0) }, 0, 0.0, 4.0e5) == 0);
    REQUIRE(Pick({ avatar, revenant, rumbler(1.0e6, 9.0) }, 0, 0.0, 4.0e5) == 0);
    // With two enemies left the ward goes first; without one two have no priority enemy.
    REQUIRE(Pick({ avatar, rumbler(4.9e6, 9.0) }, 0, 0.0, 4.0e5) == 1);
    REQUIRE(Pick({ avatar, rumbler(0.0, 0.0) }, 0, 0.0, 4.0e5) == -1);
    // One that is not renewed ends by itself, and an unknown area damage decides nothing.
    REQUIRE(Pick({ avatar, revenant, rumbler(4.9e6, 0.0) }, 0, 0.0, 4.0e5) == 0);
    REQUIRE(Pick({ avatar, revenant, rumbler(4.9e6, 9.0) }, 0) == 0);
    // Of two the one renewed sooner.
    REQUIRE(Pick({ rumbler(4.9e6, 9.0), rumbler(4.9e6, 4.0) }, 0, 0.0, 4.0e5) == 1);
}

TEST_CASE("Priority enemy: one that the deaths of others enrage is struck to its death before them", "[botpriority]")
{
    auto const stand = [](double matriarch, double rage)
    {
        std::vector<Enemy> enemies = { Matriarch(matriarch), Mystic(), Gatherer() };
        enemies.front().Rage = rage;
        for (int i = 0; i < 4; ++i)
            enemies.push_back(Of(6.5e6, 37504, 0));     // Curious Yearlings: half of its damage more for each that dies
        return enemies;
    };
    // Half dead, another is worth more than a Matriarch that nothing enrages; with four Yearlings alive the Matriarch stays the target.
    CHECK(Pick(stand(10e6, 0.0), -1) != 0);
    CHECK(Pick(stand(10e6, 2.0), -1) == 0);
    CHECK(Pick(stand(10e6, 2.0), 1) == 0);
    // One after the other: the one struck now, else the one nearer its death.
    std::vector<Enemy> two = stand(20e6, 2.0);
    two.push_back(two.front());
    two.back().Health = 12e6;
    CHECK(Pick(two, -1) == int(two.size()) - 1);
    CHECK(Pick(two, 0) == 0);
    // A Spirit of Hunger goes before both.
    two.push_back(Hungry());
    CHECK(Struck(two, 0) == int(two.size()) - 1);
}

TEST_CASE("Priority enemy: one the guide names is struck until it is dead", "[botpriority]")
{
    // An Avatar of Determination nearly dead beside two Terra Rumblers at full health.
    auto const stand = [](double avatar, int focus)
    {
        std::vector<Enemy> enemies = { Of(avatar, 150000, 0), Of(24.4e6, 90000, 60000), Of(24.4e6, 90000, 60000) };
        enemies.front().Focus = focus;
        return enemies;
    };
    CHECK(Struck(stand(3e6, -1), 0) != 0);
    CHECK(Struck(stand(3e6, 0), 0) == 0);
    CHECK(Struck(stand(3e6, 0), 1) == 0);           // it joins: the dealers turn to it
    // Beside a single other enemy, and alone.
    CHECK(Pick({ Of(3e6, 1, 0), Of(24e6, 1, 0) }, -1) == -1);
    std::vector<Enemy> two = stand(3e6, 0);
    two.pop_back();
    CHECK(Pick(two, 1) == 0);
    two.pop_back();
    CHECK(Pick(two, -1) == 0);
    // Before one that the deaths of others enrage; after one that ends the hazard, and after a summoner.
    std::vector<Enemy> many = stand(20e6, 0);
    many[1].Rage = 2.0;
    CHECK(Struck(many, 1) == 0);
    many[2].Ends = true;
    CHECK(Struck(many, 0) == 2);
    many[2].Ends = false;
    many.push_back(Hungry());
    CHECK(Struck(many, 0) != 0);
}

TEST_CASE("Priority enemy: of several the guide names the first by its place, of alike ones the held", "[botpriority]")
{
    std::vector<Enemy> enemies = { Of(20e6, 1, 0), Of(10e6, 1, 0), Of(5e6, 1, 0), Of(1e6, 1, 0) };
    CHECK(FocusPick(enemies, 0) == -1);
    enemies[0].Focus = enemies[1].Focus = 0;
    enemies[2].Focus = 1;
    CHECK(FocusPick(enemies, -1) == 1);             // the less health
    CHECK(FocusPick(enemies, 0) == 0);
    CHECK(FocusPick(enemies, 1) == 1);
    CHECK(FocusPick(enemies, 2) == 1);              // a later place gives way
}

TEST_CASE("Priority enemy: a summoner is struck from its coming into the dealers' reach until it is dead", "[botpriority]")
{
    // At the stand: near a dealer or the tank, and once taken wherever it goes.
    CHECK(StruckNow(false, false, false, 10.0f, 30.0f));
    CHECK(StruckNow(false, false, false, 30.0f, 10.0f));
    CHECK_FALSE(StruckNow(false, false, false, 30.0f, 30.0f));
    CHECK(StruckNow(true, false, false, 30.0f, 30.0f));
    // While the tank draws the gather, only once the tank has struck it.
    CHECK_FALSE(StruckNow(false, true, false, 5.0f, 5.0f));
    CHECK(StruckNow(false, true, true, 5.0f, 5.0f));
    CHECK_FALSE(StruckNow(false, true, true, 30.0f, 30.0f));
    // Two dealers turn to its creature at most, and one stays on it where there is another.
    CHECK(MostTurning(3) == 2);
    CHECK(MostTurning(2) == 1);
    CHECK(MostTurning(1) == 1);
    CHECK(MostTurning(0) == 0);
    // It takes the creature along when it is surely dead before that one's cast ends.
    CHECK(GoesWithSummoner(5.0f, 6.0f));
    CHECK_FALSE(GoesWithSummoner(5.5f, 6.0f));
    CHECK_FALSE(GoesWithSummoner(-1.0f, 6.0f));
}

TEST_CASE("BotPriorityEnemy: an enemy that ends the hazard, is named or raged leaves the members no strike order of their own", "[bots]")
{
    std::vector<Enemy> stand{ Gatherer(), Tender(), Matriarch() };
    CHECK_FALSE(HasFirst(stand));
    stand[2].Rage = RAGE_FIRST;         // its Yearlings live still
    CHECK_FALSE(HasFirst(stand));
    stand[2].Enraged = RAGE_FIRST;
    CHECK(HasFirst(stand));
    stand[2].Rage = stand[2].Enraged = 0.0;
    stand[0].Focus = 0;
    CHECK(HasFirst(stand));
    stand[0].Focus = -1;
    stand[1].Ends = true;
    CHECK(HasFirst(stand));
}
