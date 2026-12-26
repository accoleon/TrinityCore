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
#include "BotFloorRules.h"

using Catch::Approx;

using namespace BotFloorRules;

namespace
{
    Ends On(bool same, float run, float rise)
    {
        Ends ends;
        ends.StartOnMesh = ends.EndOnMesh = true;
        ends.SamePart = same;
        ends.RunYd = run;
        ends.RiseYd = rise;
        return ends;
    }
}

TEST_CASE("BotFloorRules: a small step ends on the part it leaves", "[BotFloorRules]")
{
    REQUIRE(JudgeStep(On(true, 3.0f, 0.4f)) == Step::Allowed);
    REQUIRE(JudgeStep(On(true, 3.0f, 3.5f)) == Step::Allowed);
    REQUIRE(JudgeStep(On(true, 2.0f, 6.0f)) == Step::Climb);
    REQUIRE(JudgeStep(On(true, 2.0f, -6.0f)) == Step::Climb);

    // Off the edge of the floor, up toward a ledge.
    Ends off = On(false, 2.2f, 2.4f);
    off.EndOnMesh = false;
    REQUIRE(JudgeStep(off) == Step::OffMesh);

    // Onto the ledge itself, from the floor and from the unmeshed ground between.
    Ends ledge = On(false, 2.5f, 1.1f);
    ledge.EndClosed = true;
    REQUIRE(JudgeStep(ledge) == Step::OtherPart);
    ledge.StartOnMesh = false;
    REQUIRE(JudgeStep(ledge) == Step::OtherPart);
}

TEST_CASE("BotFloorRules: a step that leaves a ledge or unmeshed ground is allowed", "[BotFloorRules]")
{
    Ends down = On(false, 4.0f, -13.0f);
    down.StartClosed = true;
    REQUIRE(JudgeStep(down) == Step::Allowed);
    down.StartClosed = false;
    REQUIRE(JudgeStep(down) == Step::Climb);
    down.StartOnMesh = false;
    REQUIRE(JudgeStep(down) == Step::Allowed);
    down.EndOnMesh = false;
    REQUIRE(JudgeStep(down) == Step::Allowed);
}

TEST_CASE("BotFloorRules: a floor exit follows its target onto a level piece only", "[BotFloorRules]")
{
    REQUIRE(ExitOntoPart(false, false, 9.0f));
    REQUIRE(ExitOntoPart(true, false, 0.8f));
    REQUIRE(ExitOntoPart(true, true, 9.0f));
    REQUIRE_FALSE(ExitOntoPart(true, false, 7.0f));
}

TEST_CASE("BotFloorRules: how a stranded member leaves", "[BotFloorRules]")
{
    REQUIRE(JumpReachYd(0.0f, 7.0f) == Catch::Approx(5.78f).margin(0.05f));
    REQUIRE(JumpReachYd(13.0f, 7.0f) > 11.0f);
    REQUIRE(JumpReachYd(-3.0f, 7.0f) == 0.0f);

    Stranded at;
    at.OnMesh = true;
    at.HasFloor = true;
    at.Clear = true;
    at.RunYd = 9.0f;
    at.DropYd = 9.0f;
    at.SinceMs = LEAVE_CLOSED_MS - 1;
    REQUIRE(LeaveHow(at, 7.0f) == Leave::Stay);
    at.SinceMs = LEAVE_CLOSED_MS;
    REQUIRE(LeaveHow(at, 7.0f) == Leave::Jump);
    at.RunYd = 18.0f;
    REQUIRE(LeaveHow(at, 7.0f) == Leave::Teleport);
    at.RunYd = 9.0f;
    at.Clear = false;
    REQUIRE(LeaveHow(at, 7.0f) == Leave::Teleport);
    at.Clear = true;
    at.DropYd = 30.0f;
    REQUIRE(LeaveHow(at, 7.0f) == Leave::Teleport);

    at.OnMesh = false;
    REQUIRE(LeaveHow(at, 7.0f) == Leave::Stay);
    at.SinceMs = LEAVE_OFF_MESH_MS;
    REQUIRE(LeaveHow(at, 7.0f) == Leave::Teleport);

    Stranded stays = at;
    stays.FightsHere = true;
    REQUIRE(LeaveHow(stays, 7.0f) == Leave::Stay);
    stays = at;
    stays.AtLink = true;
    REQUIRE(LeaveHow(stays, 7.0f) == Leave::Stay);
    stays = at;
    stays.HasFloor = false;
    REQUIRE(LeaveHow(stays, 7.0f) == Leave::Stay);
}

TEST_CASE("Floor: a jump down out of a strike", "[BotFloorRules]")
{
    CHECK(BotFloorRules::JumpsOut(6.0f, 4.0f, 7.0f, 2500));
    CHECK(BotFloorRules::JumpsOut(6.0f, 4.0f, 7.0f, -1));
    CHECK_FALSE(BotFloorRules::JumpsOut(6.0f, 4.0f, 7.0f, 500));       // it lands too late
    CHECK_FALSE(BotFloorRules::JumpsOut(6.0f, 0.2f, 7.0f, 2500));      // no way down
    CHECK_FALSE(BotFloorRules::JumpsOut(6.0f, 30.0f, 7.0f, 2500));     // too deep
    CHECK_FALSE(BotFloorRules::JumpsOut(25.0f, 4.0f, 7.0f, 9000));     // too far
}

TEST_CASE("Floor: a straight walk off a level closed part out of a strike", "[BotFloorRules]")
{
    CHECK(StepsOut(8.0f, 1.1f, 7.0f, 2500));
    CHECK(StepsOut(8.0f, 0.0f, 7.0f, -1));
    CHECK_FALSE(StepsOut(8.0f, 1.1f, 7.0f, 900));       // it lands before the member is there
    CHECK_FALSE(StepsOut(8.0f, 2.4f, 7.0f, 2500));      // a ledge on the way
    CHECK_FALSE(StepsOut(20.0f, 0.0f, 7.0f, 9000));     // too far for a walk without a path
}
