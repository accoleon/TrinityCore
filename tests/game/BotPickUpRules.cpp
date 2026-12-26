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

#include "BotPickUpRules.h"
#include "ExtraAttackRules.h"

using BotPickUpRules::Before;
using BotPickUpRules::Loose;

TEST_CASE("Pick up: a creature about to swing comes before one on its way to the healer", "[botpickup]")
{
    Loose const swings{ .OnHealer = false, .VictimGapYd = 0.0f, .SwingShare = 0.2f, .TankYd = 25.0f };
    Loose const far{ .OnHealer = true, .VictimGapYd = 24.0f, .SwingShare = 0.2f, .TankYd = 6.0f };
    CHECK(Before(swings, far));
    CHECK_FALSE(Before(far, swings));
}

TEST_CASE("Pick up: of two that swing, the one that nearly kills, then the healer's, then the nearest", "[botpickup]")
{
    Loose heavy{ .OnHealer = false, .VictimGapYd = 1.0f, .SwingShare = 0.9f, .TankYd = 28.0f };
    Loose healer{ .OnHealer = true, .VictimGapYd = 0.0f, .SwingShare = 0.2f, .TankYd = 20.0f };
    Loose nearest{ .OnHealer = false, .VictimGapYd = 0.0f, .SwingShare = 0.2f, .TankYd = 5.0f };
    CHECK(Before(heavy, healer));
    CHECK(Before(healer, nearest));
    nearest.OnHealer = true;
    CHECK(Before(nearest, healer));
    // A heavy one that is still far off does not count as heavy.
    heavy.VictimGapYd = 30.0f;
    CHECK(Before(healer, heavy));
    CHECK_FALSE(Before(healer, healer));
}

TEST_CASE("Extra attacks: a kept swing falls away once its target is out of reach", "[extraattack]")
{
    using ExtraAttackRules::Lands;
    CHECK(Lands(true, true, true));
    CHECK_FALSE(Lands(true, true, false));
    CHECK_FALSE(Lands(false, true, true));
    CHECK_FALSE(Lands(true, false, true));
}

TEST_CASE("Loose creatures: a stop for the one the tank does not answer, once, never a held one", "[botpickup]")
{
    using BotPickUpRules::Answer;
    using BotPickUpRules::NeedsStop;
    Loose const comes{ .VictimGapYd = 10.0f, .TankYd = 25.0f };
    CHECK(NeedsStop(comes, { .TankLives = true }));
    CHECK_FALSE(NeedsStop(comes, { .TankLives = true, .Taunted = true }));
    CHECK_FALSE(NeedsStop(comes, { .TankLives = true, .Held = true }));
    CHECK_FALSE(NeedsStop(comes, { .TankLives = true, .Ordered = true }));
    CHECK_FALSE(NeedsStop(comes, { .TankLives = true, .Moves = false }));
    // Beside the tank its strikes answer; with no tank nothing does.
    Loose const beside{ .VictimGapYd = 2.0f, .TankYd = 5.0f };
    CHECK_FALSE(NeedsStop(beside, { .TankLives = true }));
    CHECK(NeedsStop(beside, {}));
    CHECK_FALSE(NeedsStop({ .VictimGapYd = 40.0f, .TankYd = 25.0f }, { .TankLives = true }));
}

TEST_CASE("Loose creatures: which ability of whom", "[botpickup]")
{
    using BotPickUpRules::Stop;
    using BotPickUpRules::StopBefore;
    CHECK(StopBefore({ .Covers = 3, .Area = true }, { .Covers = 1 }));
    CHECK(StopBefore({ .Covers = 1, .RecoveryMs = 60000 }, { .Covers = 1, .Area = true, .RecoveryMs = 30000 }));
    CHECK(StopBefore({ .Covers = 1, .RecoveryMs = 60000 }, { .Covers = 1, .Healer = true, .RecoveryMs = 30000 }));
    CHECK(StopBefore({ .Covers = 1, .RecoveryMs = 20000 }, { .Covers = 1, .RecoveryMs = 60000 }));
    CHECK(StopBefore({ .Covers = 1, .DelayMs = 0 }, { .Covers = 1, .DelayMs = 2100 }));
}

TEST_CASE("Pick up: a creature that swings heavily comes before a nearer one that only casts", "[botpickup]")
{
    // The tank's own victim, a caster in its melee reach, against a beast that beats a damage dealer.
    Loose const caster{ .OnHealer = false, .VictimGapYd = 0.0f, .SwingShare = 0.0f, .TankYd = 0.6f };
    Loose const beast{ .OnHealer = false, .VictimGapYd = 0.0f, .SwingShare = 0.5f, .TankYd = 7.0f };
    CHECK(Before(beast, caster));
    CHECK_FALSE(Before(caster, beast));
    // Of two that hit alike the tank's own victim keeps its taunt.
    Loose const same{ .OnHealer = false, .VictimGapYd = 0.0f, .SwingShare = 0.0f, .TankYd = 7.0f };
    CHECK_FALSE(Before(same, caster));
}

TEST_CASE("Pick up: the taunt goes to the creature whose blow kills, not to the harmless one nearer the tank", "[botpickup]")
{
    // A Frostfang on the Elemental Shaman beside the tank, and a Territorial Matriarch about to reach the Arms Warrior.
    Loose const frostfang{ .VictimGapYd = 0.0f, .SwingShare = 0.27f, .TankYd = 6.0f };
    Loose const matriarch{ .VictimGapYd = 4.0f, .SwingShare = 2.7f, .TankYd = 25.0f };
    CHECK(Before(matriarch, frostfang));
    CHECK_FALSE(Before(frostfang, matriarch));
    // One that shoots in place of a swing has no gap to close.
    Loose const beasttamer{ .VictimGapYd = -10.0f, .SwingShare = 0.8f, .TankYd = 27.0f };
    CHECK(Before(beasttamer, frostfang));
}

TEST_CASE("Loose creatures: a deadly one beside the tank is stopped too", "[botpickup]")
{
    using BotPickUpRules::NeedsStop;
    CHECK(NeedsStop({ .VictimGapYd = 2.0f, .SwingShare = 1.0f, .TankYd = 5.0f }, { .TankLives = true }));
    CHECK_FALSE(NeedsStop({ .VictimGapYd = 2.0f, .SwingShare = 1.0f, .TankYd = 5.0f }, { .TankLives = true, .Taunted = true }));
    CHECK_FALSE(NeedsStop({ .VictimGapYd = 2.0f, .SwingShare = 0.5f, .TankYd = 5.0f }, { .TankLives = true }));
}

TEST_CASE("Pick up: the ranged strike goes to a creature that shoots, then to the nearest", "[botpickup]")
{
    using BotPickUpRules::StrikesFirst;
    CHECK(StrikesFirst({ .Shoots = true, .TankYd = 25.0f }, { .Shoots = false, .TankYd = 10.0f }));
    CHECK_FALSE(StrikesFirst({ .Shoots = false, .TankYd = 10.0f }, { .Shoots = true, .TankYd = 25.0f }));
    CHECK(StrikesFirst({ .Shoots = true, .TankYd = 12.0f }, { .Shoots = true, .TankYd = 25.0f }));
    CHECK_FALSE(StrikesFirst({ .Shoots = false, .TankYd = 12.0f }, { .Shoots = false, .TankYd = 12.0f }));
}

TEST_CASE("Loose creatures: the prison round a member is not loose, whoever strikes it", "[botpickup]")
{
    using BotPickUpRules::IsLoose;
    CHECK(IsLoose(true, false, false));
    CHECK_FALSE(IsLoose(true, false, true));
    CHECK_FALSE(IsLoose(true, true, false));
    CHECK_FALSE(IsLoose(false, false, false));
}

TEST_CASE("Loose creatures: the tank and a member with a cast of its own to make are not asked for a stop", "[botpickup]")
{
    // the tank, brings a member back, holds a creature
    using BotPickUpRules::FreeForStop;
    CHECK(FreeForStop(false, false, false));
    CHECK_FALSE(FreeForStop(true, false, false));
    CHECK_FALSE(FreeForStop(false, true, false));
    CHECK_FALSE(FreeForStop(false, false, true));
}

TEST_CASE("BotPickUpRules: a stop that sends a creature running is none for one that fights from its place", "[BotPickUpRules]")
{
    using BotPickUpRules::StopFits;
    CHECK_FALSE(StopFits(true, true));
    CHECK(StopFits(true, false));
    CHECK(StopFits(false, true));
    CHECK(StopFits(false, false));
}

TEST_CASE("Pick-up: blows of one instant fell a member", "[botpickuprules]")
{
    auto const at = [](float share, float gapYd) { BotPickUpRules::Loose loose; loose.SwingShare = share; loose.VictimGapYd = gapYd; return loose; };
    BotPickUpRules::Instant instant;
    instant.Add(at(0.54f, 0.0f));
    CHECK_FALSE(instant.Fells());
    // Half a second away; the third comes two seconds later.
    instant.Add(at(0.3f, 3.5f));
    instant.Add(at(0.6f, 14.0f));
    CHECK_FALSE(instant.Fells());
    instant.Add(at(0.2f, 0.0f));
    CHECK(instant.Fells());
    // One blow alone is the forecast's.
    BotPickUpRules::Instant alone;
    alone.Add(at(1.4f, 0.0f));
    CHECK_FALSE(alone.Fells());
}
