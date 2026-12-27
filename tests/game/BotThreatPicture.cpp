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

#include "BotThreatPicture.h"

using namespace BotThreatPicture;

TEST_CASE("Threat picture: a creature turns at 110 percent in its reach and at 130 beyond it", "[botthreatpicture]")
{
    Foe foe{ .VictimThreat = 100.0f, .TankThreat = 100.0f, .Health = 100000.0f, .OnTank = true };
    CHECK(Judge(foe, { .Mine = 50.0f, .Adds = 59.0f, .Melee = true }) == Verdict::Room);
    CHECK(Judge(foe, { .Mine = 50.0f, .Adds = 61.0f, .Melee = true }) == Verdict::Turns);
    CHECK(Judge(foe, { .Mine = 50.0f, .Adds = 79.0f }) == Verdict::Room);
    CHECK(Judge(foe, { .Mine = 50.0f, .Adds = 81.0f }) == Verdict::Turns);
    // The warrior's proc against one tick of the tank's area.
    foe.VictimThreat = 56000.0f;
    foe.Health = 3.4e7f;
    CHECK(Judge(foe, { .Adds = 89000.0f, .Melee = true }) == Verdict::Turns);
}

TEST_CASE("Threat picture: what the tank adds until the cast lands counts by half", "[botthreatpicture]")
{
    Foe foe{ .VictimThreat = 100.0f, .TankPerSec = 100.0f, .Health = 100000.0f, .OnTank = true };
    CHECK(Room(foe, { .LandSec = 2.0f }) == Catch::Approx(260.0f));
    foe.TauntMs = 4000;
    CHECK(Room(foe, { .LandSec = 2.0f }) == Catch::Approx(390.0f));
    foe.OnTank = false;
    CHECK(Room(foe, { .LandSec = 2.0f }) == Catch::Approx(130.0f));
}

TEST_CASE("Threat picture: a creature nobody has struck turns on any strike", "[botthreatpicture]")
{
    Foe const foe{ .Health = 100000.0f, .OnTank = true };
    CHECK(Judge(foe, { .Adds = 1.0f }) == Verdict::Turns);
    // The tank does not come to it.
    CHECK(Judge(foe, { .Adds = 1.0f, .LeftMs = TANK_IDLE_MS }) == Verdict::Idle);
    CHECK(Judge(foe, { .Adds = 1.0f, .LeftMs = TANK_IDLE_MS - 1 }) == Verdict::Turns);
}

TEST_CASE("Threat picture: who needs no lead", "[botthreatpicture]")
{
    Strike const strike{ .Adds = 500.0f };
    CHECK(Judge({ .Health = 400.0f, .OnTank = true }, strike) == Verdict::Dies);
    CHECK(Judge({ .Health = 900.0f, .LossPerSec = 300.0f, .OnTank = true }, strike) == Verdict::Dies);
    CHECK(Judge({ .Health = 9000.0f, .HeldMs = 3000, .OnTank = true }, strike) == Verdict::Held);
    CHECK(Judge({ .Health = 9000.0f, .HeldMs = 1000, .OnTank = true }, strike) == Verdict::Turns);
    CHECK(Judge({ .Health = 9000.0f, .OnTank = true, .Harmless = true }, strike) == Verdict::Harmless);
    CHECK(Judge({ .Health = 9000.0f, .OnTank = true, .Fixed = true }, strike) == Verdict::Fixed);
    CHECK(Judge({ .Health = 9000.0f, .OnTank = true }, { .Adds = 500.0f, .Own = true }) == Verdict::Own);
    // One that swings at another member is relieved of it, one still on its way turns.
    CHECK(Judge({ .Health = 9000.0f, .OnMember = true, .Strikes = true }, strike) == Verdict::Relieves);
    CHECK(Judge({ .Health = 9000.0f, .OnMember = true }, strike) == Verdict::Turns);
}

TEST_CASE("Threat picture: light blows and one priority target are borne", "[botthreatpicture]")
{
    CHECK(Bears(0.04f, 3, false));
    CHECK_FALSE(Bears(0.2f, 1, false));
    CHECK(Bears(0.3f, 1, true));
    CHECK_FALSE(Bears(0.4f, 1, true));
    CHECK_FALSE(Bears(0.3f, 2, true));
}

TEST_CASE("Threat picture: the tank strikes the priority target, then where most damage waits", "[botthreatpicture]")
{
    CHECK(StrikesFirst({ true, 1.0f, 30.0f }, { false, 900.0f, 5.0f }));
    CHECK(StrikesFirst({ false, 900.0f, 30.0f }, { false, 100.0f, 5.0f }));
    CHECK(StrikesFirst({ false, 0.0f, 5.0f }, { false, 0.0f, 6.0f }));
    CHECK_FALSE(StrikesFirst({ false, 0.0f, 6.0f }, { false, 0.0f, 5.0f }));
}

TEST_CASE("Threat picture: a proc of every other cast is counted", "[botthreatpicture]")
{
    Learned learned;
    for (int i = 0; i < 40; ++i)
        learned.Note(i % 2 ? 90.0f : 0.0f);
    CHECK(learned.Next() > 80.0f);
    Learned steady;
    for (int i = 0; i < 40; ++i)
        steady.Note(50.0f);
    CHECK(steady.Next() < 60.0f);
}

TEST_CASE("Threat picture: threat is read by creature and member", "[botthreatpicture]")
{
    Picture picture;
    picture.Members.resize(3);
    picture.Foes.resize(2);
    picture.Threats = { 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f };
    CHECK(picture.ThreatOf(picture.Foes[1], picture.Members[2]) == 6.0f);
    CHECK(picture.ThreatOf(picture.Foes[0], picture.Members[1]) == 2.0f);
}
