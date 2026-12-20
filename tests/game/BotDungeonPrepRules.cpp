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
#include "BotDungeonPrepRules.h"
#include <string>

using namespace BotDungeonPrepRules;

TEST_CASE("BotDungeonPrepRules: a dry healer short on mana is not held for", "[bots][dungeonprep]")
{
    // The key-start case: 44% mana, 95% health, no drink, not drinking.
    REQUIRE(HealerRegainsNoMana(44.0f, 95.0f, false, 0));
    // A drink in the bags or one up: the hold gives the mana back.
    REQUIRE_FALSE(HealerRegainsNoMana(44.0f, 95.0f, false, 20));
    REQUIRE_FALSE(HealerRegainsNoMana(44.0f, 95.0f, true, 0));
    // Health is the shortfall: the healer heals itself in the hold.
    REQUIRE_FALSE(HealerRegainsNoMana(80.0f, 40.0f, false, 0));
}

TEST_CASE("BotDungeonPrepRules: the keystone waits for a healer to drink to full", "[bots][dungeonprep]")
{
    REQUIRE(KeystoneWaitsForDrink(true, 70.0f, 100.0f, true, 19));
    REQUIRE_FALSE(KeystoneWaitsForDrink(true, 100.0f, 100.0f, true, 19));
    REQUIRE(KeystoneWaitsForDrink(false, 44.0f, 95.0f, false, 20));
    // Nothing to drink: the key goes in.
    REQUIRE_FALSE(KeystoneWaitsForDrink(false, 44.0f, 95.0f, false, 0));
    REQUIRE_FALSE(KeystoneWaitsForDrink(false, 95.0f, 100.0f, true, 20));
    // Full mana, not ready for its health (a staged bot at 21% health): a drink gives nothing.
    REQUIRE_FALSE(KeystoneWaitsForDrink(false, 100.0f, 21.0f, false, 20));
    REQUIRE_FALSE(KeystoneWaitsForDrink(false, 60.0f, 21.0f, false, 20));
}

TEST_CASE("BotDungeonPrepRules: a short stack of drinks is topped up once", "[bots][dungeonprep]")
{
    REQUIRE(DrinksToSupply(0, 5, 20) == 20);
    REQUIRE(DrinksToSupply(3, 5, 20) == 17);
    REQUIRE(DrinksToSupply(5, 5, 20) == 0);
    REQUIRE(DrinksToSupply(40, 5, 20) == 0);
}

TEST_CASE("BotDungeonPrepRules: the keystone waits for buffs, then consumables, then full health and mana", "[bots][dungeonprep]")
{
    // A missing party buff comes first, whatever else is missing.
    REQUIRE(KeystonePrepStage(1, 2, false, 50.0f, 40.0f) == KeystonePrep::Buffs);
    // Buffed: a carried flask without its aura, or a dish being eaten before its Well Fed tick.
    REQUIRE(KeystonePrepStage(0, 1, false, 100.0f, 100.0f) == KeystonePrep::Consumables);
    REQUIRE(KeystonePrepStage(0, 0, true, 100.0f, 100.0f) == KeystonePrep::Consumables);
    // Buffed and fed: health or mana short of full.
    REQUIRE(KeystonePrepStage(0, 0, false, 80.0f, 100.0f) == KeystonePrep::Resources);
    REQUIRE(KeystonePrepStage(0, 0, false, 100.0f, 60.0f) == KeystonePrep::Resources);
    REQUIRE(KeystonePrepStage(0, 0, false, 99.5f, 100.0f) == KeystonePrep::Ready);
    REQUIRE(std::string(KeystonePrepName(KeystonePrep::Consumables)) == "consumables");
}

TEST_CASE("BotDungeonPrepRules: consumables wait until the party is buffed", "[bots][dungeonprep]")
{
    REQUIRE_FALSE(KeystoneConsumablesOpen(KeystonePrep::Buffs));
    REQUIRE(KeystoneConsumablesOpen(KeystonePrep::Consumables));
    REQUIRE(KeystoneConsumablesOpen(KeystonePrep::Ready));
}

TEST_CASE("BotDungeonPrepRules: a gathered member drinks to full mana first, then eats to full health", "[bots][dungeonprep]")
{
    // Short of both: the drink first.
    REQUIRE(KeystoneTopUpOf(true, 60.0f, false, 20, 80.0f, false, 20) == KeystoneTopUp::Drink);
    // Already drinking: the health is topped up beside it.
    REQUIRE(KeystoneTopUpOf(true, 60.0f, true, 20, 80.0f, false, 20) == KeystoneTopUp::Eat);
    // No drink carried: food for the health; no mana bar: the mana counts as full.
    REQUIRE(KeystoneTopUpOf(true, 60.0f, false, 0, 80.0f, false, 20) == KeystoneTopUp::Eat);
    REQUIRE(KeystoneTopUpOf(false, 0.0f, false, 20, 80.0f, false, 20) == KeystoneTopUp::Eat);
    // Full, eating, or nothing to use: none.
    REQUIRE(KeystoneTopUpOf(true, 99.0f, false, 20, 99.0f, false, 20) == KeystoneTopUp::None);
    REQUIRE(KeystoneTopUpOf(true, 100.0f, false, 20, 80.0f, true, 20) == KeystoneTopUp::None);
    REQUIRE(KeystoneTopUpOf(true, 60.0f, false, 0, 80.0f, false, 0) == KeystoneTopUp::None);
}

TEST_CASE("BotDungeonPrepRules: a boon's user meets the use first, then stands nearest", "[bots][dungeonprep]")
{
    // The first candidate is the user.
    REQUIRE(BoonUserBetter(false, 30.0f, false, false, 0.0f));
    // A member that meets the use beats a nearer one that must take the form.
    REQUIRE(BoonUserBetter(true, 30.0f, true, false, 5.0f));
    REQUIRE_FALSE(BoonUserBetter(false, 5.0f, true, true, 30.0f));
    // Among equals the nearer.
    REQUIRE(BoonUserBetter(false, 5.0f, true, false, 30.0f));
    REQUIRE_FALSE(BoonUserBetter(true, 30.0f, true, true, 5.0f));
}
