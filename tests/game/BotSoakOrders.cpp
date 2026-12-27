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
#include "BotGroundWalk.h"
#include "BotOrderBoard.h"
#include "BotSoakPlanner.h"

TEST_CASE("Soak planner: a lone soaker stands in its circle out of a tornado's touch", "[botsoak]")
{
    auto const dist = [](std::pair<float, float> spot, float x, float y) { return std::hypot(spot.first - x, spot.second - y); };
    // A Rimeshatter circle, a tornado 5.9 yd south-east of its centre (it strikes at 4 yd, the area is a yard wider) and the soaker east of both.
    constexpr float CentreX = 4571.8f, CentreY = -5187.0f, TornadoX = 4576.7f, TornadoY = -5190.5f;
    std::vector<BotSoakPlan::GroundArea> const tornado{ { TornadoX, TornadoY, 5.0f } };
    std::pair<float, float> const soaker{ 4580.6f, -5187.0f };
    auto const spot = BotSoakPlan::ClearOfTouch(CentreX, CentreY, 4.5f, tornado, 1.0f, soaker, {});
    REQUIRE(spot.has_value());
    REQUIRE(dist(*spot, CentreX, CentreY) <= 4.51f);
    REQUIRE(dist(*spot, TornadoX, TornadoY) > 5.0f);
    // The way there stays out of the tornado, which the straight way does not.
    std::vector<BotGroundWalk::Disk> const ground{ { TornadoX, TornadoY, 5.0f } };
    BotGroundWalk::Step const leg = BotGroundWalk::NextStep(soaker.first, soaker.second, spot->first, spot->second, ground);
    REQUIRE(leg.InsideYd < 1.0f);
    // In the circle and clear it stays, whatever spot it was walking to.
    std::pair<float, float> const inside{ 4569.0f, -5185.0f };
    REQUIRE((BotSoakPlan::ClearOfTouch(CentreX, CentreY, 4.5f, tornado, 1.0f, inside, spot) == inside));
    REQUIRE((BotSoakPlan::ClearOfTouch(CentreX, CentreY, 4.5f, tornado, 1.0f, { 4577.0f, -5184.0f }, spot) == spot));

    // Nearer, no spot keeps the margin: one just out of the strike is taken.
    std::vector<BotSoakPlan::GroundArea> const near{ { 0.3f, 0.0f, 5.0f } };
    auto const tight = BotSoakPlan::ClearOfTouch(0.0f, 0.0f, 4.5f, near, 1.0f, { 8.0f, 0.0f }, {});
    REQUIRE(tight.has_value());
    REQUIRE(dist(*tight, 0.3f, 0.0f) > 4.5f);
    REQUIRE(dist(*tight, 0.0f, 0.0f) <= 4.51f);
    // Tornadoes on every side leave no such spot, and one out of the circle's reach asks for none: the walk to the centre stays.
    std::vector<BotSoakPlan::GroundArea> const round{ { 3.0f, 0.0f, 5.0f }, { -3.0f, 0.0f, 5.0f }, { 0.0f, 3.0f, 5.0f }, { 0.0f, -3.0f, 5.0f } };
    REQUIRE_FALSE(BotSoakPlan::ClearOfTouch(0.0f, 0.0f, 4.5f, round, 1.0f, { 8.0f, 0.0f }, {}).has_value());
    REQUIRE_FALSE(BotSoakPlan::ClearOfTouch(0.0f, 0.0f, 4.5f, { { 12.0f, 0.0f, 5.0f } }, 1.0f, { 8.0f, 0.0f }, {}).has_value());
    // `Covered` is what refuses a kick whose walk ends in the touch.
    REQUIRE(BotGroundWalk::Covered(4574.0f, -5188.0f, ground));
    REQUIRE_FALSE(BotGroundWalk::Covered(spot->first, spot->second, ground));
}
