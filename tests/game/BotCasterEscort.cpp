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
#include "BotCasterEscort.h"

TEST_CASE("Caster escort: a standing caster away from the tank has escorts until it is in the stack", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(Straggles(false, 20.0f, true));
    // It walks by itself, or stands in the tank's reach.
    CHECK_FALSE(Straggles(false, 20.0f, false));
    CHECK_FALSE(Straggles(false, 11.0f, true));
    // Its escort stays with it while it walks, up to the stack.
    CHECK(Straggles(true, 20.0f, false));
    CHECK(Straggles(true, 8.0f, true));
    CHECK_FALSE(Straggles(true, 5.0f, true));
}

TEST_CASE("Caster escort: a member goes with its interrupt ready and leaves with it spent", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(Escorts(13.0f) == 1);
    CHECK(Escorts(55.0f) == 1);
    CHECK(Escorts(65.0f) == 2);
    CHECK(InterruptServes(false, 0, 0));
    CHECK(InterruptServes(false, 5000, 4000));
    CHECK_FALSE(InterruptServes(false, 7000, 4000));
    CHECK(InterruptServes(true, 3000, 0));
    CHECK_FALSE(InterruptServes(true, 15000, 0));
    // One sent for the interrupt it has on arrival is kept while it walks.
    CHECK(InterruptServes(false, 9900, 8000));
    CHECK(InterruptServes(true, 9900, 8000));
    CHECK(MaxAway(3) == 2);
    CHECK(MaxAway(2) == 1);
    CHECK(MaxAway(1) == 1);
    // While the party strikes a summoner one dealer is away at most.
    CHECK(MaxAway(3, true) == 1);
    CHECK(MaxAway(1, true) == 1);
    // While the tank draws a gather nobody walks out among the creatures it runs from.
    CHECK(MaxWalkYd(false) == MAX_WALK_YD);
    CHECK(MaxWalkYd(true) < 25.0f);
}

TEST_CASE("Caster escort: the way out passes no unpulled creature", "[botescort]")
{
    using namespace BotCasterEscort;
    std::vector<Disk> const disks = { { 20.0f, 5.0f, 10.0f } };
    CHECK_FALSE(WayClear(0.0f, 0.0f, 40.0f, 0.0f, disks));
    CHECK(WayClear(0.0f, 0.0f, 40.0f, -30.0f, disks));
    CHECK_FALSE(WayClear(0.0f, 0.0f, 20.0f, 0.0f, disks));
    // Standing in one already, the way out of it is clear and the way through it is not.
    CHECK(WayClear(20.0f, 0.0f, 20.0f, -40.0f, disks));
    CHECK_FALSE(WayClear(20.0f, 0.0f, 20.0f, 40.0f, disks));
    CHECK(WayClear(0.0f, 0.0f, 0.0f, 0.0f, disks));
}

TEST_CASE("Caster escort: only the ground up to where the interrupt reaches has to be clear", "[botescort]")
{
    using namespace BotCasterEscort;
    // An unpulled creature 20 yd behind the caster.
    std::vector<Disk> const behind = { { 60.0f, 0.0f, 26.0f } };
    CHECK_FALSE(WayClear(0.0f, 0.0f, 40.0f, 0.0f, behind));
    CHECK(KickWayClear(0.0f, 0.0f, 40.0f, 0.0f, KickWalkYd(37.0f, 30.0f), behind));
    CHECK_FALSE(KickWayClear(0.0f, 0.0f, 40.0f, 0.0f, KickWalkYd(37.0f, 0.0f), behind));
    // One on the way stops both; a member that has not to walk is stopped by none.
    CHECK_FALSE(KickWayClear(0.0f, 0.0f, 40.0f, 0.0f, 13.0f, { { 10.0f, 0.0f, 5.0f } }));
    CHECK(KickWayClear(0.0f, 0.0f, 40.0f, 0.0f, 0.0f, behind));
    CHECK(KickWayClear(0.0f, 0.0f, 0.0f, 0.0f, 5.0f, behind));
}

TEST_CASE("Caster escort: a caster on its escort is led to the tank between its casts", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(Next(true, false) == Step::Lead);
    CHECK(Next(true, true) == Step::Reach);
    CHECK(Next(false, false) == Step::Reach);
}

TEST_CASE("Caster escort: the walk of an interrupt ends where its range begins", "[botescort]")
{
    using namespace BotCasterEscort;
    CHECK(KickWalkYd(25.0f, 0.0f) == 25.0f);
    CHECK(KickWalkYd(25.0f, 5.0f) == 25.0f);
    CHECK(KickWalkYd(25.0f, 30.0f) == 0.0f);
    CHECK(KickWalkYd(40.0f, 30.0f) == 13.0f);
    CHECK(KickWalkYd(-2.0f, 0.0f) == 0.0f);
}
