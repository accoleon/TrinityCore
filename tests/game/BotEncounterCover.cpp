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
#include "BotEncounter.h"
#include "BotEncounterCover.h"
#include "ScriptedCreature.h"
#include <cmath>

namespace
{
    // The covering creature at the origin, the caster 10 yd west of it: "behind" is east (bearing 0).
    constexpr float CoverX = 0.0f;
    constexpr float CoverY = 0.0f;
    constexpr float CasterX = -10.0f;
    constexpr float CasterY = 0.0f;
    float const Arc35 = 35.0f * float(M_PI) / 180.0f;
    float const Arc60 = 60.0f * float(M_PI) / 180.0f;

    // The script's own test of a barrier (a 60 degree half arc, 20 yd from the cover).
    bool BehindBarrier(float x, float y)
    {
        return BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, x, y, 0.0f, 20.0f, Arc60);
    }
}

TEST_CASE("BotEncounter cover: one member stands on the line away from the caster", "[bots][encounter][cover]")
{
    float x = 0.0f, y = 0.0f;
    BotEncounter::CoverSpot(CoverX, CoverY, CasterX, CasterY, 2.0f, 0.0f, 0, 1, x, y);
    REQUIRE(x == Catch::Approx(2.0f).margin(1e-4));
    REQUIRE(y == Catch::Approx(0.0f).margin(1e-4));
}

TEST_CASE("BotEncounter cover: the members spread evenly over the arc, every spot behind the barrier", "[bots][encounter][cover]")
{
    uint32 const count = 4;
    float firstY = 0.0f, lastY = 0.0f;
    for (uint32 i = 0; i < count; ++i)
    {
        float x = 0.0f, y = 0.0f;
        BotEncounter::CoverSpot(CoverX, CoverY, CasterX, CasterY, 7.0f, Arc35, i, count, x, y);
        REQUIRE(std::hypot(x, y) == Catch::Approx(7.0f).margin(1e-3));
        REQUIRE(x > 0.0f);
        REQUIRE(BehindBarrier(x, y));
        REQUIRE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, x, y, 1.0f, 10.0f, Arc35 + 1e-3f));
        if (i == 0)
            firstY = y;
        lastY = y;
    }
    // The outer slots sit on the arc's two edges, one each side of the line.
    REQUIRE(firstY == Catch::Approx(-7.0f * std::sin(Arc35)).margin(1e-3));
    REQUIRE(lastY == Catch::Approx(7.0f * std::sin(Arc35)).margin(1e-3));
}

TEST_CASE("BotEncounter cover: the spots turn with the caster", "[bots][encounter][cover]")
{
    // The caster north of the cover: behind is south.
    float x = 0.0f, y = 0.0f;
    BotEncounter::CoverSpot(CoverX, CoverY, 0.0f, 12.0f, 5.0f, Arc35, 0, 1, x, y);
    REQUIRE(x == Catch::Approx(0.0f).margin(1e-4));
    REQUIRE(y == Catch::Approx(-5.0f).margin(1e-4));
    // A slot index past the count stands on the last slot.
    float lx = 0.0f, ly = 0.0f, ox = 0.0f, oy = 0.0f;
    BotEncounter::CoverSpot(CoverX, CoverY, CasterX, CasterY, 7.0f, Arc35, 2, 3, lx, ly);
    BotEncounter::CoverSpot(CoverX, CoverY, CasterX, CasterY, 7.0f, Arc35, 9, 3, ox, oy);
    REQUIRE(ox == Catch::Approx(lx).margin(1e-4));
    REQUIRE(oy == Catch::Approx(ly).margin(1e-4));
}

TEST_CASE("BotEncounter cover: in front of the cover, beside it or too far is not in cover", "[bots][encounter][cover]")
{
    // Between the caster and the cover (where the tank stood before the barrier).
    REQUIRE_FALSE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, -4.0f, 0.0f, 1.0f, 10.0f, Arc35));
    REQUIRE_FALSE(BehindBarrier(-4.0f, 0.0f));
    // Square beside it.
    REQUIRE_FALSE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, 0.0f, 6.0f, 1.0f, 10.0f, Arc35));
    // Behind, past the stand slack.
    REQUIRE_FALSE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, 12.0f, 0.0f, 1.0f, 10.0f, Arc35));
    // On top of the cover.
    REQUIRE_FALSE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, 0.5f, 0.0f, 1.0f, 10.0f, Arc35));
    // Across the bearing's wrap (the caster east, behind is west at +-180 degrees).
    REQUIRE(BotEncounter::InCover(CoverX, CoverY, 10.0f, 0.0f, -6.0f, 0.5f, 1.0f, 10.0f, Arc35));
    REQUIRE(BotEncounter::InCover(CoverX, CoverY, 10.0f, 0.0f, -6.0f, -0.5f, 1.0f, 10.0f, Arc35));
}

TEST_CASE("BotEncounter cover: an announced cast opens the window within the lead time and holds through the cast", "[bots][encounter][cover]")
{
    REQUIRE(BotEncounter::CoverWindowOpens(2500, 3000));
    REQUIRE(BotEncounter::CoverWindowOpens(3000, 3000));
    REQUIRE_FALSE(BotEncounter::CoverWindowOpens(3001, 3000));
    // Announced 3 s ahead of a 7 s cast: open for 3 + 7 + 1.5 s.
    uint32 const end = BotEncounter::CoverWindowEnd(10000, 3000, 7000, 1500);
    REQUIRE(end == 21500);
    REQUIRE(BotEncounter::CoverWindowHolds(10000, end));
    REQUIRE(BotEncounter::CoverWindowHolds(20999, end));
    REQUIRE_FALSE(BotEncounter::CoverWindowHolds(21500, end));
    // No window recorded.
    REQUIRE_FALSE(BotEncounter::CoverWindowHolds(5000, 0));
    // Across the clock's wrap.
    uint32 const wrapEnd = BotEncounter::CoverWindowEnd(0xFFFFF000u, 3000, 7000, 1500);
    REQUIRE(BotEncounter::CoverWindowHolds(0xFFFFF000u, wrapEnd));
    REQUIRE(BotEncounter::CoverWindowHolds(2000, wrapEnd));
    REQUIRE_FALSE(BotEncounter::CoverWindowHolds(9000, wrapEnd));
}

TEST_CASE("BotEncounter cover: a cover that comes with the cast opens no window ahead of it", "[bots][encounter][cover]")
{
    using Cast = ScriptedCastTimeline::UpcomingCast;
    Cast standing;
    standing.SpellId = 7;
    standing.Due = 9000ms;
    Cast sooner = standing;
    sooner.Due = 2000ms;
    Cast leaping = standing;
    leaping.Due = 1000ms;
    leaping.CoverComesWithCast = true;
    uint32 due = 0;
    REQUIRE(BotEncounter::AnnouncedCover(std::vector<Cast>{ standing, sooner }, 7, due));
    REQUIRE(due == 2000);
    REQUIRE_FALSE(BotEncounter::AnnouncedCover(std::vector<Cast>{ leaping }, 7, due));
    REQUIRE_FALSE(BotEncounter::AnnouncedCover(std::vector<Cast>{ standing }, 8, due));
    REQUIRE(BotEncounter::AnnouncedCover(std::vector<Cast>{ leaping, standing }, 7, due));
    REQUIRE(due == 9000);
}

TEST_CASE("BotEncounter cover: the first hit is the end of the cast bar, and now once the cast channels", "[bots][encounter][cover]")
{
    REQUIRE(BotEncounter::CoverHitIn(true, 6200) == 6200);
    REQUIRE(BotEncounter::CoverHitIn(true, -4) == 0);
    REQUIRE(BotEncounter::CoverHitIn(false, 2900) == 0);
}

TEST_CASE("BotEncounter cover: a stand before the cover keeps the members in melee reach of the caster", "[bots][encounter][cover]")
{
    using namespace BotEncounter;
    // The caster at the origin, the cover 10 yd east, the stand 1.5 yd before it.
    float x = 0.0f;
    float y = 0.0f;
    for (uint32 index : { 0u, 3u })
    {
        CoverSpot(10.0f, 0.0f, 0.0f, 0.0f, -1.5f, 0.6f, index, 4, x, y);
        REQUIRE(x == Catch::Approx(8.5f));
        REQUIRE(y == Catch::Approx(0.0f).margin(0.001f));
    }
    REQUIRE(CoverFront(7.0f) == 0.0f);
    float const front = CoverFront(-1.5f);
    REQUIRE(front == Catch::Approx(2.5f));
    auto const held = [&](float px, float py) { return InCover(10.0f, 0.0f, 0.0f, 0.0f, px, py, 1.0f, -1.5f + front + 3.0f, 0.6f, front); };
    REQUIRE(held(8.6f, 0.0f));
    REQUIRE(held(10.0f, 1.0f));
    REQUIRE_FALSE(held(8.0f, 0.0f));
    REQUIRE_FALSE(held(8.6f, 2.0f));
    REQUIRE_FALSE(held(12.0f, 0.0f));
    // A cover on top of the caster has no line.
    REQUIRE_FALSE(InCover(1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 4.0f, 0.6f, front));
}

TEST_CASE("BotEncounter cover: the tank leaves room for the cover inside melee reach", "[bots][encounter][cover]")
{
    // The cover 4 yd past the tank and the members 1.5 yd before it stand 8.4 yd from a boss reached from 10.9 yd.
    REQUIRE(BotEncounter::CoverTankYd(10.9f, 5.0f) == Catch::Approx(5.9f));
    REQUIRE(BotEncounter::CoverTankYd(5.0f, 5.0f) == 2.0f);
}

TEST_CASE("BotEncounter cover: the tank turns to the nearest bearing whose lane is clear", "[bots][encounter][cover]")
{
    using namespace BotEncounter;
    // The boss at the origin, the tank 6 yd east, a creature with a 5 yd reach 18 yd out on the same line.
    std::vector<CoverReach> const reaches = { { 18.0f, 0.0f, 5.0f } };
    auto const clear = [&](float bearing) { return LaneClear(0.0f, 0.0f, bearing, 6.0f, 22.0f, reaches); };
    REQUIRE_FALSE(clear(0.0f));
    REQUIRE_FALSE(clear(0.2f));
    REQUIRE(clear(0.3f));
    REQUIRE(clear(float(M_PI)));
    REQUIRE(LaneClear(0.0f, 0.0f, 0.0f, 6.0f, 12.0f, reaches));
    REQUIRE(std::fabs(CoverBearing(0.0f, 0.0f, 0.7f, clear)) == Catch::Approx(0.3f));
    // Already clear: it stays.
    REQUIRE(CoverBearing(0.5f, 0.0f, 0.7f, clear) == Catch::Approx(0.5f));
    // Outside the side it holds the boss from: the nearest bearing inside.
    REQUIRE(CoverBearing(2.0f, 0.0f, 0.7f, clear) == Catch::Approx(0.7f));
    // None clear within the tolerance.
    REQUIRE(CoverBearing(0.1f, 0.0f, 0.2f, clear) == Catch::Approx(0.1f));
}

TEST_CASE("BotEncounter::AddArenaLimit lets a member reach an add at the arena's rim", "[BotEncounterCover]")
{
    using BotEncounter::AddArenaLimit;
    CHECK(AddArenaLimit(29.0f, 10.0f, 1.5f, 1.5f) == 29.0f);                    // well inside
    CHECK(AddArenaLimit(29.0f, 28.0f, 1.5f, 1.5f) == Catch::Approx(33.0f));     // round an add inside the rim
    CHECK(AddArenaLimit(29.0f, 28.0f, 6.0f, 1.5f) == Catch::Approx(35.0f));     // ... at most 6 yd past the rim
    CHECK(AddArenaLimit(29.0f, 36.0f, 1.5f, 1.5f) == Catch::Approx(34.5f));     // the near side of one past the rim
    CHECK(AddArenaLimit(29.0f, 29.5f, 1.5f, 1.5f) == 29.0f);
    CHECK(AddArenaLimit(29.0f, 40.0f, 1.5f, 1.5f) == 29.0f);                    // too far out to follow
}

TEST_CASE("BotEncounter cover: the side the tank holds the boss from", "[BotEncounter]")
{
    // Out on the floor it is the centre's side, wherever the tank stands.
    REQUIRE(BotEncounter::CoverSide(20.0f, 0.0f, 0.0f, 0.0f, 26.0f, 0.0f) == Catch::Approx(float(M_PI)));
    REQUIRE(BotEncounter::CoverSide(0.0f, -20.0f, 0.0f, 0.0f, 5.0f, -20.0f) == Catch::Approx(float(M_PI) / 2.0f));
    // Near the centre it is the tank's.
    REQUIRE(BotEncounter::CoverSide(3.0f, 0.0f, 0.0f, 0.0f, 9.0f, 0.0f) == Catch::Approx(0.0f).margin(0.001));
    // The guide's spots lead west over the floor: the side is west on both halves of it. A spot for a cast is not part of the walk.
    std::vector<BotTankAt::Rule> const rules = { { 1, 18.0f, 0.0f, 100.0f, 50.0f }, { 1, 0.0f, 30.0f, 100.0f, 0.0f, 99, 5000 }, { 2, 0.0f, 9.0f },
        { 1, -10.0f, 0.0f, 50.0f, 0.0f } };
    auto const walk = BotEncounter::CoverWalk(rules, 1);
    REQUIRE(walk.size() == 2);
    REQUIRE(std::fabs(BotEncounter::CoverSide(20.0f, 0.0f, 0.0f, 0.0f, 26.0f, 0.0f, walk)) == Catch::Approx(float(M_PI)));
    REQUIRE(std::fabs(BotEncounter::CoverSide(-12.0f, 0.0f, 0.0f, 0.0f, -6.0f, 0.0f, walk)) == Catch::Approx(float(M_PI)));
}

TEST_CASE("BotEncounter cover: a drop lies past where the boss will stand", "[BotEncounter]")
{
    float const west = float(M_PI);
    // The tank's spot 18 yd east of the boss: the boss comes to stand 6 yd past it.
    BotTankAt::Rule const ahead{ 1, 18.0f, 0.0f };
    REQUIRE(BotEncounter::DropBeyondYd(0.0f, 0.0f, west, &ahead, 6.0f) == Catch::Approx(24.0f));
    // The boss stands past its spot already, or there is none: beside the boss is enough.
    REQUIRE(BotEncounter::DropBeyondYd(30.0f, 0.0f, west, &ahead, 6.0f) == 0.0f);
    REQUIRE(BotEncounter::DropBeyondYd(0.0f, 0.0f, west, nullptr, 6.0f) == 0.0f);
}

TEST_CASE("BotEncounter cover: a tank with a blocked lane turns past the edge of what blocks it", "[BotEncounter]")
{
    // Blocked within 0.1 rad of 0, with room to spare from 0.4 on.
    auto const clear = [](float bearing, float marginYd) { return std::fabs(std::remainder(bearing, 2.0f * float(M_PI))) > 0.1f + 0.15f * marginYd; };
    REQUIRE(std::fabs(BotEncounter::CoverHoldBearing(0.0f, 0.0f, 0.7f, float(M_PI), 2.0f, clear)) == Catch::Approx(0.5f).margin(0.11f));
    // A clear lane inside the side is kept, without the margin.
    REQUIRE(BotEncounter::CoverHoldBearing(0.2f, 0.0f, 0.7f, float(M_PI), 2.0f, clear) == Catch::Approx(0.2f));
    // No margin to be had inside the side: a clear lane there comes before a wide turn.
    REQUIRE(std::fabs(BotEncounter::CoverHoldBearing(0.0f, 0.0f, 0.3f, float(M_PI), 2.0f, clear)) == Catch::Approx(0.2f).margin(0.02f));
    // Nothing clear inside the side: the nearest clear lane outside it, with room to spare.
    REQUIRE(std::fabs(BotEncounter::CoverHoldBearing(0.0f, 0.0f, 0.05f, float(M_PI), 2.0f, clear)) == Catch::Approx(0.5f).margin(0.11f));
}

TEST_CASE("BotEncounter cover: the cover's place is read once its leap has begun", "[BotEncounter]")
{
    REQUIRE_FALSE(BotEncounter::CoverSettled(true, 7000, 7000));
    REQUIRE_FALSE(BotEncounter::CoverSettled(true, 6750, 7000));
    REQUIRE(BotEncounter::CoverSettled(true, 6700, 7000));
    REQUIRE(BotEncounter::CoverSettled(false, 2000, 7000));
    REQUIRE(BotEncounter::CoverSettled(true, 200, 200));
}

TEST_CASE("BotEncounter cover: the tank holds the boss where the lane is widest", "[BotEncounter]")
{
    BotEncounter::CoverStand stand;
    // The boss at the origin, its tank 6 yd along x, the floor 40 yd round the origin.
    auto const choose = [&stand](float bossX, float leadYd, float enoughYd, std::vector<BotEncounter::CoverReach> const& reaches)
    {
        return BotEncounter::ChooseCoverStand(bossX, 0.0f, bossX + 6.0f, 0.0f, 6.0f, 11.0f, 20.0f, leadYd, 0.0f, 0.0f, 40.0f, enoughYd, reaches, stand);
    };
    // Nothing near the lane the tank holds: it stays.
    std::vector<BotEncounter::CoverReach> const behind = { { -10.0f, 0.0f, 4.5f }, { -8.0f, 9.0f, 4.5f } };
    REQUIRE(choose(0.0f, 8.0f, 5.0f, behind));
    REQUIRE(stand.BossX == Catch::Approx(0.0f));
    REQUIRE(stand.Bearing == Catch::Approx(0.0f));
    // A drop on the lane: another bearing with room.
    std::vector<BotEncounter::CoverReach> const ahead = { { 14.0f, 0.0f, 4.5f } };
    REQUIRE(choose(0.0f, 8.0f, 5.0f, ahead));
    REQUIRE(stand.ClearYd >= 4.0f);
    // Drops at both sides of the boss: every lane from its place begins between them, a few yards on along the lane is past them.
    std::vector<BotEncounter::CoverReach> const beside = { { 0.0f, 6.0f, 4.5f }, { 0.0f, -6.0f, 4.5f } };
    REQUIRE(BotEncounter::LaneClearYd(0.0f, 0.0f, 0.0f, 20.0f, beside) <= 1.51f);
    REQUIRE(choose(0.0f, 8.0f, 9.0f, beside));
    REQUIRE(std::hypot(stand.BossX, stand.BossY) == Catch::Approx(8.0f));
    REQUIRE(stand.ClearYd > 4.0f);
    // ... led along the lane it is then thrown down.
    REQUIRE(std::atan2(stand.BossY, stand.BossX) == Catch::Approx(std::remainder(stand.Bearing, 2.0f * float(M_PI))).margin(0.01f));
    // A stand the tank has to walk through a reach for is left for one it does not.
    std::vector<BotEncounter::CoverReach> const way = { { 16.0f, 0.0f, 3.0f }, { 3.0f, 8.0f, 3.0f } };
    REQUIRE(choose(0.0f, 0.0f, 5.0f, way));
    REQUIRE(std::remainder(stand.Bearing, 2.0f * float(M_PI)) < 0.0f);
    // The lane ends on the floor, or there is none.
    REQUIRE(choose(30.0f, 8.0f, 5.0f, behind));
    REQUIRE(std::hypot(stand.BossX + std::cos(stand.Bearing) * 20.0f, stand.BossY + std::sin(stand.Bearing) * 20.0f) <= 40.01f);
    REQUIRE_FALSE(choose(90.0f, 8.0f, 5.0f, behind));
}

TEST_CASE("BotEncounter cover: the tank leads the boss on along the lane, then steps in", "[BotEncounter]")
{
    BotEncounter::CoverStand const stand{ 8.0f, 0.0f, 0.0f, 5.0f };
    float x = 0.0f;
    float y = 0.0f;
    BotEncounter::CoverStandSpot(stand, 0.0f, 0.0f, 6.0f, 11.0f, 2.0f, x, y);
    REQUIRE(x == Catch::Approx(19.0f));
    REQUIRE(y == Catch::Approx(0.0f).margin(0.01f));
    BotEncounter::CoverStandSpot(stand, 7.0f, 1.0f, 6.0f, 11.0f, 2.0f, x, y);
    REQUIRE(x == Catch::Approx(13.0f));
    REQUIRE(y == Catch::Approx(1.0f).margin(0.01f));
    // It leaves a casting boss in time to be there as the cast ends, no sooner.
    REQUIRE_FALSE(BotEncounter::CoverLeadStarts(14.0f, 7.0f, 4000));
    REQUIRE(BotEncounter::CoverLeadStarts(14.0f, 7.0f, 2400));
}

TEST_CASE("BotEncounter cover: the throw's flight keeps off a still creature's reach", "[BotEncounter]")
{
    // The caster at the origin, the cover 13 yd along x, the protection from 2.5 yd before it.
    std::vector<BotEncounter::CoverReach> const reaches = { { 20.0f, 0.5f, 3.0f } };
    REQUIRE(BotEncounter::ThrowClearYd(0.0f, 0.0f, 11.5f, 0.0f, 11.0f, reaches) < 0.0f);
    float x = 0.0f;
    float y = 0.0f;
    REQUIRE(BotEncounter::CoverThrowSpot(13.0f, 0.0f, 0.0f, 0.0f, 2.5f, 8.0f, 0.61f, 100.0f, 11.0f, 0.5f, 11.5f, 0.0f, reaches, x, y));
    REQUIRE(BotEncounter::ThrowClearYd(0.0f, 0.0f, x, y, 11.0f, reaches) >= 0.5f);
    REQUIRE(BotEncounter::InCover(13.0f, 0.0f, 0.0f, 0.0f, x, y, 1.0f, 8.0f, 0.61f, 2.5f));
    REQUIRE(y < 0.0f);
    // The member there is sent nowhere else.
    float againX = 0.0f;
    float againY = 0.0f;
    REQUIRE(BotEncounter::CoverThrowSpot(13.0f, 0.0f, 0.0f, 0.0f, 2.5f, 8.0f, 0.61f, 100.0f, 11.0f, 0.5f, x, y, reaches, againX, againY));
    REQUIRE(std::hypot(againX - x, againY - y) < 0.3f);
    // A row of reaches across the way leaves none.
    std::vector<BotEncounter::CoverReach> const row = { { 20.0f, -12.0f, 5.0f }, { 20.0f, -4.0f, 5.0f }, { 20.0f, 4.0f, 5.0f }, { 20.0f, 12.0f, 5.0f } };
    REQUIRE_FALSE(BotEncounter::CoverThrowSpot(13.0f, 0.0f, 0.0f, 0.0f, 2.5f, 4.0f, 0.61f, 100.0f, 11.0f, 0.5f, 11.5f, 0.0f, row, x, y));
}
