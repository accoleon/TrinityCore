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
#include "BotGatherKit.h"
#include "BotTankFacing.h"
#include <cmath>

using BotGatherKit::Pace;

namespace
{
    constexpr float Deg = 3.14159265358979323846f / 180.0f;

    BotGatherKit::Point At(float x, float y)
    {
        return { x, y, std::hypot(x, y) };
    }
}

TEST_CASE("Gather kit: the cluster pick takes the creature with the most others round it", "[botgatherkit]")
{
    // One creature alone at 5 yd, a pack of four round (12, 0), one pack straggler at (20, 1).
    std::vector<BotGatherKit::Point> const points = { At(0.0f, -5.0f), At(12.0f, 0.0f), At(14.0f, 2.0f), At(10.0f, 1.0f),
        At(13.0f, -2.0f), At(20.0f, 1.0f) };
    std::size_t count = 0;
    std::size_t const best = BotGatherKit::BestCluster(points, 8.0f, 15.0f, count);
    // (13, -2) is the only circle that also holds the straggler (7.6 yd): five, against four for the other pack members.
    REQUIRE(best == 4);
    REQUIRE(count == 5);
}

TEST_CASE("Gather kit: the cluster pick skips creatures out of range and breaks ties by distance", "[botgatherkit]")
{
    std::vector<BotGatherKit::Point> const points = { At(30.0f, 0.0f), At(10.0f, 0.0f), At(6.0f, 0.0f) };
    std::size_t count = 0;
    REQUIRE(BotGatherKit::BestCluster(points, 8.0f, 15.0f, count) == 2);
    REQUIRE(count == 2);
    std::vector<BotGatherKit::Point> const far = { At(30.0f, 0.0f) };
    REQUIRE(BotGatherKit::BestCluster(far, 8.0f, 15.0f, count) == far.size());
    REQUIRE(count == 0);
}

TEST_CASE("Gather kit: the untagged cluster counts only the creatures not yet hit", "[botgatherkit]")
{
    // Three tagged creatures round (5, 0), two untagged round (12, 6) with one tagged beside them.
    std::vector<BotGatherKit::Point> points = { At(5.0f, 0.0f), At(6.0f, 1.0f), At(4.0f, -1.0f), At(12.0f, 6.0f),
        At(13.0f, 7.0f), At(11.0f, 5.0f) };
    points[0].Counts = points[1].Counts = points[2].Counts = points[5].Counts = false;
    std::size_t count = 0;
    std::size_t const best = BotGatherKit::BestCluster(points, 3.0f, 15.0f, count);
    REQUIRE(count == 2);
    REQUIRE((best == 3 || best == 4 || best == 5));
    REQUIRE(best == 5);   // the nearest centre whose circle holds both
}

TEST_CASE("Gather kit: a targeted area ability stays on the enemy the caster fights", "[botgatherkit]")
{
    std::vector<BotGatherKit::Point> points = { At(12.0f, 0.0f), At(0.0f, 0.0f), At(13.0f, 0.0f), At(5.0f, 0.0f), At(14.0f, 0.0f), At(15.0f, 0.0f) };
    std::size_t count = 0;
    // The circle round (12, 0) holds five, the one round the victim (0, 0) two: three more is worth leaving it.
    REQUIRE(BotGatherKit::AimCluster(points, 8.0f, 15.0f, 1, count) == 0);
    REQUIRE(count == 5);
    points.pop_back();
    // Two more is not.
    REQUIRE(BotGatherKit::AimCluster(points, 8.0f, 15.0f, 1, count) == 1);
    REQUIRE(count == 2);
    // No victim, or one out of range: the cluster.
    REQUIRE(BotGatherKit::AimCluster(points, 8.0f, 15.0f, points.size(), count) == 3);
    points[1] = At(-16.0f, 0.0f);
    REQUIRE(BotGatherKit::AimCluster(points, 8.0f, 15.0f, 1, count) == 0);
    // Ordered on it, the caster aims at it alone however many stand elsewhere, and at nothing while it is out of range.
    REQUIRE(BotGatherKit::AimCluster(points, 8.0f, 15.0f, 1, count, true) == points.size());
    REQUIRE(count == 0);
    points[1] = At(-9.0f, 0.0f);
    REQUIRE(BotGatherKit::AimCluster(points, 8.0f, 15.0f, 1, count, true) == 1);
    REQUIRE(count == 1);
    REQUIRE(BotGatherKit::AimCluster(points, 8.0f, 15.0f, points.size(), count, true) == 0);
}

TEST_CASE("Gather kit: a dash waits for the heels or a long leg, spaced, and keeps a charge only when asked", "[botgatherkit]")
{
    REQUIRE(BotGatherKit::DashPace(1, 5.0f, 0, 2, false) == Pace::Heels);
    REQUIRE(BotGatherKit::DashPace(1, 5.0f, 500, 2, false) == Pace::Hold);   // the heels wait for the spacing too
    REQUIRE(BotGatherKit::DashPace(1, 5.0f, 3500, 1, false) == Pace::Heels);  // the last charge is spent
    REQUIRE(BotGatherKit::DashPace(0, 25.0f, 0, 2, false) == Pace::LongLeg);
    REQUIRE(BotGatherKit::DashPace(0, 25.0f, 1500, 2, false) == Pace::Hold);
    REQUIRE(BotGatherKit::DashPace(0, 25.0f, 3500, 2, false) == Pace::LongLeg);
    REQUIRE(BotGatherKit::DashPace(0, 12.0f, 9000, 3, false) == Pace::Hold);
    REQUIRE(BotGatherKit::DashPace(2, 25.0f, 0, 1, false, 20.0f, 3000, 1) == Pace::KeepCharge);
    REQUIRE(BotGatherKit::DashPace(2, 25.0f, 0, 1, true, 20.0f, 3000, 1) == Pace::Heels);
    // A spell with no charges (-1) is never kept.
    REQUIRE(BotGatherKit::DashPace(1, 5.0f, 0, -1, false, 20.0f, 3000, 1) == Pace::Heels);
}

TEST_CASE("Gather kit: a speed spell waits for the drawn pack or the walk back", "[botgatherkit]")
{
    REQUIRE(BotGatherKit::SpeedPace(false, 0, false) == Pace::Hold);
    REQUIRE(BotGatherKit::SpeedPace(false, 3, true) == Pace::Hold);
    REQUIRE(BotGatherKit::SpeedPace(true, 1, false) == Pace::Hold);
    REQUIRE(BotGatherKit::SpeedPace(true, 2, false) == Pace::Pack);
    REQUIRE(BotGatherKit::SpeedPace(true, 0, true) == Pace::Regroup);
}

TEST_CASE("Gather kit: the front count of enemies_in_front leaves the pack behind a walking tank out", "[botgatherkit]")
{
    // A tank facing 0 with three creatures 4-6 yd behind it and one ahead: one struck by an 8 yd, 90 degree cone.
    BotPackFacing::Shape const cone{ 45.0f * Deg, 0.0f, 8.0f, 1.0f };
    std::vector<BotPackFacing::Enemy> const behind = { { 180.0f * Deg, 4.0f, 1.0f, true }, { 170.0f * Deg, 5.0f, 1.0f, true },
        { -165.0f * Deg, 6.0f, 1.0f, false }, { 10.0f * Deg, 5.0f, 1.0f, false } };
    REQUIRE(BotPackFacing::Struck(0.0f, behind, cone) == 1);
    // The pack converged in front; one past the cone's radius is left out.
    std::vector<BotPackFacing::Enemy> const front = { { 0.0f, 4.0f, 1.0f, true }, { 20.0f * Deg, 5.0f, 1.0f, true },
        { -30.0f * Deg, 6.0f, 1.0f, false }, { 5.0f * Deg, 12.0f, 1.0f, false } };
    REQUIRE(BotPackFacing::Struck(0.0f, front, cone) == 3);
}

TEST_CASE("BotGatherKit: the speed spell of a draw that ends soon waits for the walk back", "[bots][gather]")
{
    REQUIRE(BotGatherKit::SpeedPace(true, 3, false, 2, 5.0f, 10.0f) == BotGatherKit::Pace::KeepCharge);
    REQUIRE(BotGatherKit::SpeedPace(true, 3, false, 2, 20.0f, 10.0f) == BotGatherKit::Pace::Pack);
    REQUIRE(BotGatherKit::SpeedPace(true, 1, false, 2, 20.0f, 10.0f) == BotGatherKit::Pace::Hold);
    REQUIRE(BotGatherKit::SpeedPace(true, 0, true, 2, 0.0f, 10.0f) == BotGatherKit::Pace::Regroup);
}

TEST_CASE("BotGatherKit: no dash into the pack the walk turns back at", "[bots][gather]")
{
    float const last = BotGatherKit::LongLegYd(true, 20.0f, 15.0f, 17.0f);
    REQUIRE(BotGatherKit::LongLegYd(false, 20.0f, 15.0f, 17.0f) == 20.0f);
    REQUIRE(last == 32.0f);
    REQUIRE(BotGatherKit::DashPace(0, 22.0f, 0, 1, false, last) == BotGatherKit::Pace::Hold);
    REQUIRE(BotGatherKit::DashPace(0, 35.0f, 0, 1, false, last) == BotGatherKit::Pace::LongLeg);
    REQUIRE(BotGatherKit::DashPace(1, 22.0f, 0, 1, false, last) == BotGatherKit::Pace::Heels);
}

TEST_CASE("BotGatherKit: a health link lands between the lowest member and the others", "[bots][gather]")
{
    using BotGatherKit::BestLink;
    BotGatherKit::Point const caster{ 0.0f, 0.0f };
    // The healer (lowest) stands 14 yd from the tank and two melee members: round any of them the circle misses the other side.
    std::vector<BotGatherKit::Point> const stand = { { 0.0f, 0.0f }, { 14.0f, 0.0f }, { 15.0f, 1.0f }, { 14.0f, 2.0f } };
    BotGatherKit::LinkSpot const link = BestLink(stand, 0, caster, 10.0f, 40.0f);
    REQUIRE(link.Count == 4);
    REQUIRE(std::hypot(link.X, link.Y) <= 9.0f);
    // The lowest member is always inside, the larger group elsewhere is not chosen.
    std::vector<BotGatherKit::Point> const apart = { { 0.0f, 0.0f }, { 5.0f, 0.0f }, { 35.0f, 0.0f }, { 36.0f, 0.0f }, { 37.0f, 0.0f } };
    REQUIRE(BestLink(apart, 0, caster, 10.0f, 40.0f).Count == 2);
    REQUIRE(BestLink(apart, 3, caster, 10.0f, 40.0f).Count == 3);
    // Out of the caster's range, or nobody near: one member at most.
    REQUIRE(BestLink(apart, 3, caster, 10.0f, 20.0f).Count == 0);
    REQUIRE(BestLink({ { 0.0f, 0.0f }, { 30.0f, 0.0f } }, 0, caster, 10.0f, 40.0f).Count == 1);
    REQUIRE(BestLink({}, 0, caster, 10.0f, 40.0f).Count == 0);
}

TEST_CASE("BotGatherKit: a speed spell on a long leg with one creature drawn", "[bots][gather]")
{
    REQUIRE(BotGatherKit::SpeedPace(true, 1, false, 2, 9.0f, 10.0f, 60.0f) == BotGatherKit::Pace::LongLeg);
    REQUIRE(BotGatherKit::SpeedPace(true, 0, false, 2, 9.0f, 10.0f, 60.0f) == BotGatherKit::Pace::LongLeg);
    REQUIRE(BotGatherKit::SpeedPace(true, 1, false, 2, 9.0f, 10.0f, 20.0f) == BotGatherKit::Pace::Hold);
    // Nothing drawn: the walk between two pulls has its own rule.
    REQUIRE(BotGatherKit::SpeedPace(false, 0, false, 2, 9.0f, 10.0f, 60.0f) == BotGatherKit::Pace::Hold);
    // The pack about the tank keeps the rule of its own.
    REQUIRE(BotGatherKit::SpeedPace(true, 3, false, 2, 5.0f, 10.0f, 60.0f) == BotGatherKit::Pace::KeepCharge);
}
