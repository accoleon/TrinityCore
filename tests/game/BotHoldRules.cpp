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
#include "BotHoldRules.h"

using namespace BotHoldRules;

namespace
{
    Quarry const Calm{};
    Purpose const Berries{ 11000, 20000 };

    Candidate Sap(float yd)
    {
        Candidate of;
        of.CalmMember = of.CalmTarget = true;
        of.HoldMs = 60000;
        of.Yd = yd;
        of.RangeYd = 9.0f;
        return of;
    }

    Candidate Imprison(float yd)
    {
        Candidate of;
        of.HoldMs = 60000;
        of.Yd = yd;
        of.RangeYd = 19.0f;
        return of;
    }
}

TEST_CASE("BotHoldRules: diminishing returns halve a control and end it at the third level", "[bots][hold]")
{
    REQUIRE(DiminishedMs(60000, 0) == 60000);
    REQUIRE(DiminishedMs(60000, 1) == 30000);
    REQUIRE(DiminishedMs(60000, 2) == 15000);
    REQUIRE(DiminishedMs(60000, 3) == 0);
}

TEST_CASE("BotHoldRules: a control stands after the walk into range or the cooldown, and the cast", "[bots][hold]")
{
    Candidate of = Imprison(54.0f);
    REQUIRE(LandsMs(of) == 5000);
    of.ReadyMs = 3000;
    REQUIRE(LandsMs(of) == 5000);
    of.ReadyMs = 8000;
    of.CastMs = 1500;
    REQUIRE(LandsMs(of) == 9500);
    REQUIRE(LandsMs(Imprison(5.0f)) == 0);
}

TEST_CASE("BotHoldRules: Sap needs its rogue and its target out of combat, Imprison neither", "[bots][hold]")
{
    Quarry const fights{ true, false };
    REQUIRE(MissOf(Sap(30.0f), Calm, Berries) == Miss::None);
    REQUIRE(MissOf(Sap(30.0f), fights, Berries) == Miss::Combat);
    REQUIRE(MissOf(Imprison(30.0f), fights, Berries) == Miss::None);
    Candidate busy = Sap(30.0f);
    busy.MemberFights = true;
    REQUIRE(MissOf(busy, Calm, Berries) == Miss::Combat);
    Candidate seen = Sap(30.0f);
    seen.CanHide = false;
    REQUIRE(MissOf(seen, Calm, Berries) == Miss::Hidden);
}

TEST_CASE("BotHoldRules: what rules a member or an ability out", "[bots][hold]")
{
    Candidate of = Imprison(30.0f);
    of.TypeFits = false;
    REQUIRE(MissOf(of, Calm, Berries) == Miss::Type);
    of = Imprison(30.0f);
    of.Immune = true;
    REQUIRE(MissOf(of, Calm, Berries) == Miss::Immune);
    of = Imprison(30.0f);
    of.HoldMs = DiminishedMs(60000, 3);
    REQUIRE(MissOf(of, Calm, Berries) == Miss::Immune);
    of.HoldMs = 10999;
    REQUIRE(MissOf(of, Calm, Berries) == Miss::Short);
    of = Imprison(30.0f);
    of.ReadyMs = 20001;
    REQUIRE(MissOf(of, Calm, Berries) == Miss::Late);
    of = Imprison(30.0f);
    of.RealPlayer = true;
    REQUIRE(MissOf(of, Calm, Berries) == Miss::NotOrdered);
    of = Imprison(30.0f);
    of.Alive = false;
    REQUIRE(MissOf(of, Calm, Berries) == Miss::Dead);
    // A periodic damage effect on the creature ends any of them at its next tick.
    REQUIRE(MissOf(Imprison(30.0f), Quarry{ false, true }, Berries) == Miss::Burning);
}

TEST_CASE("BotHoldRules: the damage dealer that stands first holds, then the healer, the puller last", "[bots][hold]")
{
    Candidate healer = Imprison(5.0f);
    healer.Healer = true;
    Candidate puller = Imprison(0.0f);
    puller.Puller = true;
    REQUIRE(Pick({ puller, healer, Sap(60.0f), Sap(40.0f) }, Calm, Berries) == 3);
    REQUIRE(Pick({ puller, healer }, Calm, Berries) == 1);
    REQUIRE(Pick({ puller }, Calm, Berries) == 0);
    REQUIRE(Pick({}, Calm, Berries) == 0);
    // Nobody can: the size, for the fight instead.
    REQUIRE(Pick({ Sap(10.0f) }, Quarry{ true, false }, Berries) == 1);
    // One that starts no fight with the creature, a little later; not one much later.
    REQUIRE(Pick({ Imprison(20.0f), Sap(20.0f) }, Calm, Berries) == 1);
    REQUIRE(Pick({ Imprison(20.0f), Sap(60.0f) }, Calm, Berries) == 0);
    // At the same time, the longer control.
    Candidate brief = Imprison(20.0f);
    brief.HoldMs = 30000;
    REQUIRE(Pick({ brief, Imprison(22.0f) }, Calm, Berries) == 1);
    REQUIRE(Pick({ brief, Imprison(40.0f) }, Calm, Berries) == 0);
}

TEST_CASE("BotHoldRules: an area spares the held creature only outside its reach", "[bots][hold]")
{
    REQUIRE(AreaSpares(12.0f, 8.0f, 1.5f, 2.0f));
    REQUIRE_FALSE(AreaSpares(11.5f, 8.0f, 1.5f, 2.0f));
}

TEST_CASE("BotHoldRules: a control stands while its aura outlasts what is left to do", "[bots][hold]")
{
    REQUIRE(StandOf(true, false, 0, 5000) == Stand::Coming);
    REQUIRE(StandOf(true, true, 60000, 5000) == Stand::Held);
    REQUIRE(StandOf(false, true, 5000, 5000) == Stand::Held);
    REQUIRE(StandOf(false, true, 4999, 5000) == Stand::Over);
    REQUIRE(StandOf(false, false, 0, 5000) == Stand::Over);
}

TEST_CASE("BotHoldRules: amid the party's area damage only a control that makes its target immune is taken", "[bots][hold]")
{
    Candidate banish = Imprison(20.0f);
    banish.Shields = true;
    Purpose const amid{ 10000, 5000, true };
    REQUIRE(MissOf(Imprison(20.0f), Calm, amid) == Miss::Burning);
    REQUIRE(MissOf(banish, Calm, amid) == Miss::None);
    // Its own periodic damage does not end it either.
    REQUIRE(MissOf(banish, { true, true }, amid) == Miss::None);
    REQUIRE(Pick({ Imprison(5.0f), banish }, Calm, amid) == 1);
}

TEST_CASE("BotHoldRules: of a boss's adds apart from each other the one far from the boss is held", "[bots][hold]")
{
    Add const near{ 0.0f, 0.0f, 4.0f };
    Add far{ 0.0f, 15.0f, 15.0f };
    REQUIRE(AddToHold({ near, far }) == 1);
    REQUIRE(AddToHold({ far, near }) == 0);
    // Alone, beside each other, on the move, nearly dead or held already: none.
    REQUIRE(AddToHold({}) == 0);
    REQUIRE(AddToHold({ far }) == 1);
    REQUIRE(AddToHold({ near, { 0.0f, 6.0f, 9.0f } }) == 2);
    far.Stands = false;
    REQUIRE(AddToHold({ near, far }) == 2);
    far.Stands = true;
    far.HealthPct = 40.0f;
    REQUIRE(AddToHold({ near, far }) == 2);
    far.HealthPct = 100.0f;
    far.Done = true;
    REQUIRE(AddToHold({ near, far }) == 2);
    REQUIRE(AddToHold({ far, near, near }) == 3);
}
