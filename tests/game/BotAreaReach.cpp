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
#include "BotAreaReach.h"
#include <vector>

TEST_CASE("Area reach: an area that strikes at once is not widened as one that lasts", "[botareareach]")
{
    using namespace BotAreaReach;
    // Primal Wrath, 10 yd, and an unpulled Earthwhisper Tender 14 yd away with 1.5 yd reach.
    CHECK(CircleReaches(14.07f, 10.0f, 1.5f, MarginYd(false)));
    CHECK_FALSE(CircleReaches(14.07f, 10.0f, 1.5f, MarginYd(true)));
    CHECK(CircleReaches(12.4f, 10.0f, 1.5f, MarginYd(true)));
    CHECK(CircleReaches(11.4f, 10.0f, 1.5f, 0.0f));
    CHECK_FALSE(CircleReaches(11.6f, 10.0f, 1.5f, 0.0f));
}

TEST_CASE("Area reach: a cone spares what stands behind the caster, whichever way it turns with its target in front", "[botareareach]")
{
    using namespace BotAreaReach;
    CHECK(ConeReaches(110.0f, 0.0f, 9.0f, 1.5f, 1.0f));
    CHECK(ConeReaches(110.0f, 110.0f, 9.0f, 1.5f, 1.0f));
    CHECK(ConeReaches(110.0f, 134.0f, 9.0f, 1.5f, 1.0f));
    CHECK_FALSE(ConeReaches(110.0f, 150.0f, 9.0f, 1.5f, 1.0f));
    CHECK_FALSE(ConeReaches(110.0f, 180.0f, 5.0f, 1.5f, 1.0f));
    // It touches the caster.
    CHECK(ConeReaches(110.0f, 180.0f, 2.4f, 1.5f, 1.0f));
    // No angle in the client data, and a half circle and more that may turn: the whole circle.
    CHECK(ConeReaches(0.0f, 180.0f, 9.0f, 1.5f, 1.0f));
    CHECK(ConeReaches(180.0f, 180.0f, 9.0f, 1.5f, 1.0f));
}

TEST_CASE("Area reach: a member holds its attacks while its proc's strike reaches an unpulled creature, for a bounded time", "[botareareach]")
{
    using namespace BotAreaReach;
    Hold hold;
    CHECK(ProcAttacks(hold, false, 1000));
    // The rotation asks every update.
    for (uint32 now = 2000; now < 2000 + PROC_HOLD_MS; now += 500)
        CHECK_FALSE(ProcAttacks(hold, true, now));
    // A creature that stands there is let go for as long as it stays in the strike.
    for (uint32 now = 2000 + PROC_HOLD_MS; now < 20000; now += 500)
        CHECK(ProcAttacks(hold, true, now));
    // Later another one is a new hold.
    CHECK(ProcAttacks(hold, false, 20000 + PROC_HOLD_GAP_MS));
    CHECK_FALSE(ProcAttacks(hold, true, 20001 + PROC_HOLD_GAP_MS));
    // A patrol that walked on: the member attacks at once.
    CHECK(ProcAttacks(hold, false, 21000 + PROC_HOLD_GAP_MS));
    // One that turns at the edge of the strike is the same hold.
    CHECK_FALSE(ProcAttacks(hold, true, 21500 + PROC_HOLD_GAP_MS));
    CHECK(hold.SinceMs == 20001 + PROC_HOLD_GAP_MS);
}

TEST_CASE("Area reach: a proc's strike waits longer for a patrol that walks by than for a creature that stands", "[botareareach]")
{
    using namespace BotAreaReach;
    Hold hold;
    for (uint32 now = 2000; now < 2000 + PATROL_HOLD_MS; now += 500)
        CHECK_FALSE(ProcAttacks(hold, true, now, false, true));
    // It has gone by: the member attacks. One that never goes is let go at the bound.
    CHECK(ProcAttacks(hold, false, 2000 + PATROL_HOLD_MS));
    Hold stays;
    for (uint32 now = 50000; now < 50000 + PATROL_HOLD_MS; now += 500)
        CHECK_FALSE(ProcAttacks(stays, true, now, false, true));
    CHECK(ProcAttacks(stays, true, 50000 + PATROL_HOLD_MS, false, true));
}

TEST_CASE("Area reach: the tank is held for its proc's strike only when it strikes from afar", "[botareareach]")
{
    using BotAreaReach::HoldsTank;
    CHECK(HoldsTank(true, false, false));
    // A taunt or a pull draws without a strike.
    CHECK_FALSE(HoldsTank(false, false, false));
    // The pack on it, and a creature on a member, are struck at once.
    CHECK_FALSE(HoldsTank(true, true, false));
    CHECK_FALSE(HoldsTank(true, false, true));
}

TEST_CASE("Area reach: a tank's hold lasts as long as the creature stands in the strike", "[botareareach]")
{
    using namespace BotAreaReach;
    Hold hold;
    for (uint32 now = 1000; now < 20000; now += 500)
        CHECK_FALSE(ProcAttacks(hold, true, now, true));
    CHECK(ProcAttacks(hold, false, 20000 + PROC_HOLD_GAP_MS, true));
}

TEST_CASE("Bot area reach: a spell that launches an orb strikes along the whole line", "[botareareach]")
{
    // The orb, and the spell whose talent launches one.
    REQUIRE(BotAreaReach::SendsOrb(true, false, false));
    REQUIRE(BotAreaReach::SendsOrb(false, true, true));
    // Without the talent, and any other spell with it.
    REQUIRE_FALSE(BotAreaReach::SendsOrb(false, true, false));
    REQUIRE_FALSE(BotAreaReach::SendsOrb(false, false, true));
}

TEST_CASE("Area reach: an orb's way is tested to its end", "[botareareach]")
{
    auto const tested = [](float radiusYd, float longYd)
    {
        std::vector<float> yards;
        for (float yd = BotAreaReach::NextOrbYd(0.0f, radiusYd, longYd); yd > 0.0f; yd = BotAreaReach::NextOrbYd(yd, radiusYd, longYd))
            yards.push_back(yd);
        return yards;
    };
    // The way ends a hair before a step: its end is tested all the same.
    CHECK(tested(5.0f, 39.99f) == std::vector<float>{ 5.0f, 10.0f, 15.0f, 20.0f, 25.0f, 30.0f, 35.0f, 39.99f });
    CHECK(tested(5.0f, 40.0f).back() == 40.0f);
    CHECK(tested(5.0f, 40.0f).size() == 8);
    // A wall right behind the target.
    CHECK(tested(5.0f, 3.0f) == std::vector<float>{ 3.0f });
    CHECK(tested(0.0f, 40.0f).empty());
    CHECK(tested(5.0f, 0.0f).empty());
}

TEST_CASE("Area reach: a wave through the target strikes what stands in its line, not beside or behind the caster", "[botareareach]")
{
    using BotAreaReach::LineReaches;
    CHECK(LineReaches(2.5f, 0.0f, 9.0f, 1.0f, 1.0f));
    CHECK(LineReaches(2.5f, 30.0f, 8.9f, 1.0f, 1.0f));          // 4.45 yd beside the line, its body reaches in
    CHECK_FALSE(LineReaches(2.5f, 40.0f, 8.9f, 1.0f, 1.0f));
    CHECK_FALSE(LineReaches(2.5f, 180.0f, 6.0f, 1.0f, 1.0f));   // behind the caster
    CHECK(LineReaches(2.5f, 180.0f, 1.5f, 1.0f, 1.0f));         // against its body
}

TEST_CASE("Area reach: a patrol's walk is looked at for as long as the area strikes", "[botareareach]")
{
    CHECK(BotAreaReach::ProcLookSec(true, 6.0f) == BotAreaReach::PROC_LOOK_SEC);
    CHECK(BotAreaReach::ProcLookSec(false, 0.0f) == BotAreaReach::PROC_LOOK_SEC);
    CHECK(BotAreaReach::ProcLookSec(false, 4.0f) == 4.0f + BotAreaReach::PROC_LOOK_SEC);
    CHECK(BotAreaReach::ProcLookSec(false, 30.0f) == BotAreaReach::LASTING_LOOK_SEC);
}

TEST_CASE("Bot area reach: a healing area that strikes is laid clear of what waits, and the heal that may lay it waits for nobody in need", "[botareareach]")
{
    using namespace BotAreaReach;
    // Healing Rain of 13 yd beside a creature of 6 yd: it reaches 19 yd, and is asked for with a step more.
    float const asked = LyingYd(13.0f);
    CHECK(CircleReaches(18.64f, asked, 6.0f, LASTING_MARGIN_YD));
    CHECK(CircleReaches(20.4f, asked, 6.0f, LASTING_MARGIN_YD));
    CHECK_FALSE(CircleReaches(20.6f, asked, 6.0f, LASTING_MARGIN_YD));
    CHECK(LyingYd(0.0f) == 0.0f);
    CHECK(HealWaits(90.0f));
    CHECK(HealWaits(50.0f));
    CHECK_FALSE(HealWaits(49.0f));
}
