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
#include "BotCooldownPlanner.h"
#include "BotResourcePlanner.h"

namespace
{
    constexpr uint32 Now = 100000;
}

TEST_CASE("Fight plan: a use goes out early for a window past the projected end, and is not held for one", "[botdefensive]")
{
    // The Hoardmonger's bellows 40.1 s apart against 42 s of Divine Protection: the last one comes when the fight outlasts its projection.
    constexpr uint32 Wall = 31;
    std::vector<BotDefensivePlan::Defensive> const wall = { { .Spell = Wall, .DurationMs = 8000, .RecoveryMs = 42000, .AgainInMs = 42000, .Share = 0.2f } };
    std::vector<BotDefensivePlan::BurstWindow> raid = { { .StartMs = Now + 5875 }, { .StartMs = Now + 45975 }, { .StartMs = Now + 86095, .PastEnd = true } };
    std::vector<BotDefensivePlan::FightUse> const uses = BotDefensivePlan::PlanFight({}, wall, Now, 500, raid);
    REQUIRE(uses.size() == 3);
    CHECK(uses[0].LeadMs > 1500);
    CHECK(uses[1].LeadMs > 1500);
    CHECK(uses[2].LeadMs >= 500);
    CHECK_FALSE(uses[1].PastEnd);
    CHECK(uses[2].PastEnd);
    // Without it the second use goes out at its usual moment and is not back for a third.
    raid.pop_back();
    CHECK(BotDefensivePlan::PlanFight({}, wall, Now, 500, raid)[1].LeadMs == 1500);

    // It never takes the place of a window the fight reaches, and holds nothing back.
    std::vector<BotDefensivePlan::FightUse> const one = BotDefensivePlan::PlanFight({}, { { .Spell = Wall, .DurationMs = 8000, .RecoveryMs = 60000, .AgainInMs = 60000, .Share = 0.2f } }, Now, 500,
        { { .StartMs = Now + 20000, .Shielded = true }, { .StartMs = Now + 60000, .PastEnd = true } });
    REQUIRE(one.size() == 1);
    CHECK(one[0].StartMs == Now + 20000);
    std::vector<BotDefensivePlan::FightUse> const last = BotDefensivePlan::PlanFight({}, wall, Now, 500, { { .StartMs = Now + 30000, .PastEnd = true } });
    REQUIRE(last.size() == 1);
    CHECK_FALSE(BotDefensivePlan::KeptForFight(Wall, last, Now, 2000));
}

TEST_CASE("The trinket that shields every member goes first while all its barriers still stand in time", "[botdefensive]")
{
    CHECK_FALSE(BotDefensivePlan::PartyShieldGoesFirst(8000));
    CHECK(BotDefensivePlan::PartyShieldGoesFirst(5600));
    CHECK(BotDefensivePlan::PartyShieldGoesFirst(3600));
    // Late, the first barriers still stand; later than that none does.
    CHECK(BotDefensivePlan::PartyShieldGoesFirst(1600));
    CHECK_FALSE(BotDefensivePlan::PartyShieldGoesFirst(1500));
    CHECK_FALSE(BotDefensivePlan::PartyShieldGoesFirst(-200));
}
