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
    Enemy Matriarch(double health = 31e6) { return Of(health, 165629, 0); }
    Enemy Gatherer(double x = 0.0) { return Of(27e6, 87965, 17949, false, false, x); }
    Enemy Mystic() { return Of(24.4e6, 28319, 0, true); }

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
    int Struck(std::vector<Enemy> const& enemies, int held) { return Pick(enemies, held, PerEnemy * double(enemies.size())); }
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

TEST_CASE("Priority enemy: one the guide names goes first for the members without a strike order and suspends nobody's own", "[botpriority]")
{
    std::vector<Enemy> enemies = { Matriarch(), Mystic(), Gatherer() };
    enemies[1].Focus = 0;
    CHECK(Pick(enemies, -1) == 1);
    CHECK_FALSE(HasFirst(enemies));
    enemies[2].Ends = true;
    CHECK(HasFirst(enemies));
}
