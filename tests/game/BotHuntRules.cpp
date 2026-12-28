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

#include "BotHuntRules.h"

using namespace BotHuntRules;

TEST_CASE("BotHunt: the health a pull costs grows with every creature that joins", "[BotHunt]")
{
    Fighter const one{ 10.0f, 0.02f, 1.0f };
    CHECK(LossShare({ one }) == Catch::Approx(0.2f));
    // The second is hit after the first: it hits for twenty seconds.
    CHECK(LossShare({ one, one }) == Catch::Approx(0.6f));
    CHECK(LossShare({ one, one, one }) == Catch::Approx(1.2f));
    // One that joins half the time costs less than one that always does.
    CHECK(LossShare({ one, { 10.0f, 0.02f, 0.5f } }) < 0.6f);
    CHECK(LossShare({}) == 0.0f);
}

TEST_CASE("BotHunt: a patrol counts when its track passes the spot in time", "[BotHunt]")
{
    std::vector<BotPatrolRules::TrackPoint> const track{ { 0.0f, 0.0f, 0.0f }, { 100.0f, 0.0f, 40.0f } };
    CHECK(TrackComesWithin(track, 50.0f, 15.0f, 20.0f, 40.0f));
    CHECK_FALSE(TrackComesWithin(track, 50.0f, 25.0f, 20.0f, 40.0f));
    CHECK_FALSE(TrackComesWithin(track, 80.0f, 0.0f, 20.0f, 10.0f));
    CHECK_FALSE(TrackComesWithin({}, 0.0f, 0.0f, 20.0f, 10.0f));
}

TEST_CASE("BotHunt: the safest creature is hunted, the nearest among equally safe ones", "[BotHunt]")
{
    std::vector<Choice> choices{ { 0.6f, false, 2.0f }, { 0.2f, false, 20.0f }, { 0.25f, false, 9.0f }, { 0.1f, true, 1.0f } };
    CHECK(Pick(choices, 0.7f, 0.1f, false) == 2);
    choices[2].Skipped = true;
    CHECK(Pick(choices, 0.7f, 0.1f, false) == 1);
    CHECK(Pick(choices, 0.15f, 0.1f, false) == NONE);
    CHECK(Pick(choices, 0.15f, 0.1f, true) == 1);
    choices[1].Killer = true;
    CHECK(Pick(choices, 0.15f, 0.1f, true) == 0);
    CHECK(Pick({ { 0.2f, false, 5.0f, false, true } }, 0.7f, 0.1f, true) == NONE);
    CHECK(Pick({ { 0.2f, false, 5.0f, false, true } }, 0.7f, 0.1f, true, true) == 0);
}

TEST_CASE("BotHunt: a spot is left when its danger rises", "[BotHunt]")
{
    CHECK(DangerRose(0.2f, false, 0.6f, false, 0.7f, 0.1f));
    CHECK(DangerRose(0.2f, false, 0.2f, true, 0.7f, 0.1f));
    CHECK_FALSE(DangerRose(0.2f, false, 0.25f, false, 0.7f, 0.1f));
    CHECK_FALSE(DangerRose(0.05f, false, 0.2f, false, 0.7f, 0.1f));
}
