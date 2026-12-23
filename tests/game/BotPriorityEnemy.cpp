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

TEST_CASE("Priority enemy: the one whose death ends the hazard comes first, a summoner before it", "[botpriority]")
{
    Enemy squall = Gatherer();
    squall.Ends = true;
    REQUIRE(Pick({ Spirit(), Matriarch(), squall, Tender(true) }, 0) == 2);
    REQUIRE(Pick({ Spirit(), squall }, 0) == 1);
    REQUIRE(Pick({ squall }, -1) == 0);
    REQUIRE(Pick({ Spirit(), Gatherer() }, -1) == -1);
    Enemy summoner = Spirit();
    summoner.Summons = true;
    REQUIRE(Pick({ squall, summoner, Matriarch() }, 0) == 1);
    // Two enemies with a summoner among them stay without a priority.
    REQUIRE(Pick({ squall, summoner }, -1) == -1);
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

TEST_CASE("Priority enemy: one that summons kill-first creatures comes before every other", "[botpriority]")
{
    Enemy summoner = Spirit(10e6);
    summoner.Summons = true;
    // Whatever is held, and however little health it has left.
    REQUIRE(Pick({ Matriarch(), Tender(true), summoner, Gatherer() }, 1) == 2);
    // Two of them: the one struck now is kept.
    Enemy other = Spirit();
    other.Summons = true;
    REQUIRE(Pick({ Matriarch(), summoner, other }, 1) == 1);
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
    // The smallest that is enough, those that turn last only when the others are not.
    REQUIRE(Send({ { 50.0, true }, { 100.0, false }, { 80.0, false } }, 40.0) == std::vector<std::size_t>{ 2 });
    REQUIRE(Send({ { 50.0, true }, { 100.0, false }, { 80.0, false } }, 200.0) == std::vector<std::size_t>{ 1, 2, 0 });
    REQUIRE(Send({ { 50.0, true }, { 100.0, false } }, 0.0).empty());
    // A creature's own loss counts in full after six seconds, a dealer's strikes show in it over the seconds after the order.
    REQUIRE(AreaOn(400.0, 200.0, 0.0, 0.5) == 300.0);
    REQUIRE(OwnTrust(0.0) == 0.0);
    REQUIRE(OwnTrust(8.0) == 1.0);
    REQUIRE(Seen(0.0) == 0.0);
    REQUIRE(Seen(4.0) > 0.85);
    REQUIRE(Send({ { 0.0, false }, { 50.0, true } }, 10.0) == std::vector<std::size_t>{ 1 });
    REQUIRE(BotPriorityEnemy::TurnsLast(71));
    REQUIRE(!BotPriorityEnemy::TurnsLast(103));
}

TEST_CASE("Priority enemy: an enemy that heals the others costs what they cost while its heals are dealt again", "[botpriority]")
{
    auto const with = [](Enemy enemy, double maxHealth, double healPerSec = 0.0, double x = 0.0, bool summons = false)
    {
        enemy.MaxHealth = maxHealth;
        enemy.HealPerSec = healPerSec;
        enemy.X = x;
        enemy.Summons = summons;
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
    // One that summons kill-first creatures stays before it.
    CHECK(Pick({ pack[0], with(Spirit(), 40.7e6, 0.0, 0.0, true), striker, gatherer }, -1, 2.0e6) == 1);
}

TEST_CASE("Priority enemy: a kill-first creature is struck past the leash as far as its cast takes maximum health", "[botpriority]")
{
    // Insatiable Hunger reaches 60 yd, the assist's leash is 40.
    REQUIRE(LeashYd(40.0f, 60.0f) == 60.0f);
    REQUIRE(LeashYd(40.0f, 0.0f) == 40.0f);
    REQUIRE(LeashYd(40.0f, 10.0f) == 40.0f);
}

TEST_CASE("Priority enemy: a ward the area damage does not break before it is renewed comes first", "[botpriority]")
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
    REQUIRE(Pick({ avatar, revenant, rumbler(4.9e6, 9.0) }, 0, 0.0, 4.0e5) == 2);
    // The area damage breaks it in time: the target stays.
    REQUIRE(Pick({ avatar, revenant, rumbler(4.9e6, 18.0) }, 0, 0.0, 4.0e5) == 0);
    REQUIRE(Pick({ avatar, revenant, rumbler(1.0e6, 9.0) }, 0, 0.0, 4.0e5) == 0);
    // With two enemies left too; without a ward two have no priority enemy.
    REQUIRE(Pick({ avatar, rumbler(4.9e6, 9.0) }, 0, 0.0, 4.0e5) == 1);
    REQUIRE(Pick({ avatar, rumbler(0.0, 0.0) }, 0, 0.0, 4.0e5) == -1);
    // One that is not renewed ends by itself, and an unknown area damage decides nothing.
    REQUIRE(Pick({ avatar, revenant, rumbler(4.9e6, 0.0) }, 0, 0.0, 4.0e5) == 0);
    REQUIRE(Pick({ avatar, revenant, rumbler(4.9e6, 9.0) }, 0) == 0);
    // Of two the one renewed sooner, and an enemy that summons before both.
    REQUIRE(Pick({ rumbler(4.9e6, 9.0), rumbler(4.9e6, 4.0), avatar }, 0, 0.0, 4.0e5) == 1);
    Enemy summoner = Spirit();
    summoner.Summons = true;
    REQUIRE(Pick({ rumbler(4.9e6, 9.0), summoner, avatar }, 0, 0.0, 4.0e5) == 1);
}
