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
#include "BotRootBreak.h"

namespace
{
    constexpr uint32 BearForm = 5487, Freedom = 1044;

    BotRootBreak::Prisoner HeldTank()
    {
        BotRootBreak::Prisoner tank;
        tank.Held = tank.Tank = tank.Attacked = tank.InStrike = true;
        tank.LeaveMs = 1500;
        return tank;
    }

    BotRootBreak::Release FormOf(std::size_t caster, bool sheds)
    {
        BotRootBreak::Release form;
        form.Caster = caster;
        form.Spell = BearForm;
        form.ShedsArmor = sheds;
        return form;
    }
}

TEST_CASE("BotRootBreak: a tank enters its form again at once only while no guard of its own ends with it", "[BotRootBreak]")
{
    std::vector<BotRootBreak::Prisoner> const party = { HeldTank() };
    REQUIRE(BotRootBreak::Answers(party, { FormOf(0, false) }, 7700).size() == 1);
    REQUIRE(BotRootBreak::Answers(party, { FormOf(0, true) }, 7700).empty());
    REQUIRE(BotRootBreak::Answers(party, { FormOf(0, true) }, -1).empty());
}

TEST_CASE("BotRootBreak: a tank gives its guard up at the last step before a strike that kills it", "[BotRootBreak]")
{
    BotRootBreak::Prisoner tank = HeldTank();
    int32 const last = BotRootBreak::TankMovesMs(tank);
    REQUIRE(BotRootBreak::Answers({ tank }, { FormOf(0, true) }, last).size() == 1);
    REQUIRE(BotRootBreak::Answers({ tank }, { FormOf(0, true) }, last + 1).empty());
    tank.Outlives = true;
    REQUIRE(BotRootBreak::Answers({ tank }, { FormOf(0, true) }, last).empty());
}

TEST_CASE("BotRootBreak: a tank that keeps its guard is freed by another before a member with a cast of its own", "[BotRootBreak]")
{
    BotRootBreak::Prisoner tank = HeldTank();
    tank.Outlives = true;
    BotRootBreak::Prisoner druid;
    druid.Held = druid.InStrike = true;
    BotRootBreak::Prisoner paladin;
    BotRootBreak::Release freedom;
    freedom.Caster = 2;
    freedom.Spell = Freedom;
    freedom.ForAlly = true;
    freedom.InReach = { 0, 1 };
    std::vector<BotRootBreak::Answer> const answers = BotRootBreak::Answers({ tank, druid, paladin }, { FormOf(0, true), FormOf(1, false), freedom }, 7700);
    REQUIRE(answers.size() == 2);
    REQUIRE(answers[0].Caster == 1);
    REQUIRE(answers[1].Caster == 2);
    REQUIRE(answers[1].Target == 0);
}
