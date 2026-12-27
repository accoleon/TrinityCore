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
#include "BotHazardMgr.h"
#include <algorithm>
#include <cmath>

using namespace BotHazard;

namespace
{
    EscapeShape Ground(float x, float y, float radius)
    {
        EscapeShape shape;
        shape.X = x;
        shape.Y = y;
        shape.Radius = radius;
        return shape;
    }

    // A ranged bot 2.5 yd from the centre of a 5 yd circle, on the side AWAY from its victim.
    // Victim at the origin, centre at (25, 0), bot at (27.5, 0): today's straight-away point is farther out.
    EscapeQuery RangedBehindFire()
    {
        EscapeQuery query;
        query.BotX = 27.5f;
        query.BotY = 0.0f;
        query.HasVictim = true;
        query.VictimX = 0.0f;
        query.VictimY = 0.0f;
        query.HoldLimit = 27.5f;                 // the distance it already fights at
        query.Shapes.push_back(Ground(25.0f, 0.0f, 5.0f));
        // today's straight-away point: radius + MARGIN + BUFFER from the centre, away from it
        query.HasPrimary = true;
        query.PrimaryKind = EscapeKind::Straight;
        query.PrimaryX = 25.0f + 5.0f + MARGIN + BUFFER;
        query.PrimaryY = 0.0f;
        return query;
    }
}

TEST_CASE("Escape chooser: a ranged bot's spot stays outside its posture band's inner edge", "[bothazard]")
{
    // The live case: the nearest ring spot was 14 yd from the victim, inside the 20 yd band, and the
    // posture's chase walked the bot straight back into the fire.
    EscapeQuery query = RangedBehindFire();
    query.HoldLimit = 21.0f;
    query.BotX = 21.0f;
    query.Shapes.front() = Ground(21.0f, 0.0f, 5.0f);
    query.HasPrimary = false;
    query.PreferMin = 20.0f;

    EscapeChoice const choice = ChooseEscapeSpot(query);
    REQUIRE_FALSE(choice.Safe.empty());
    EscapeSpot const& spot = choice.Safe.front();
    CHECK(spot.KeepsPosture);
    CHECK(spot.VictimYd >= query.PreferMin);
    CHECK(spot.VictimYd <= query.HoldLimit);
    CHECK(std::hypot(spot.X - 21.0f, spot.Y) > 5.0f + COMBAT_SPOT_CLEARANCE);

    // Without the preference the nearest spot is the one the posture would undo.
    query.PreferMin = 0.0f;
    EscapeChoice const plain = ChooseEscapeSpot(query);
    REQUIRE_FALSE(plain.Safe.empty());
    CHECK(plain.Safe.front().VictimYd < 20.0f);
}

TEST_CASE("A front arc hits a member inside the caster's body whatever its bearing", "[BotHazardEscape]")
{
    float const half = float(M_PI) / 4.0f;
    // behind the caster, 1.9 yd from its centre: inside the 2 yd body
    CHECK(FrontArcHits(float(M_PI), half, 1.9f, 2.0f));
    // behind it at melee range: outside the arc
    CHECK_FALSE(FrontArcHits(float(M_PI), half, 4.0f, 2.0f));
    CHECK(FrontArcHits(-half + 0.01f, half, 10.0f, 2.0f));
    CHECK_FALSE(FrontArcHits(half + 0.01f, half, 10.0f, 2.0f));
}

TEST_CASE("The way out of a front arc is square to its side edge and nearer the caster", "[Bots]")
{
    float const half = float(M_PI) / 3.0f;
    // In the middle of a 120 degree arc at 31 yd: 15.5 yd along the edge, not 31 yd out beside it.
    BotHazard::ConeExit exit = BotHazard::NearestConeExit(31.0f, 0.0f, half, 5.0f);
    CHECK(std::fabs(exit.Along - 15.5f) < 0.01f);
    CHECK(exit.Across == 5.0f);
    // Near the edge it is a step aside; close to the caster it keeps clear of its body.
    CHECK(BotHazard::NearestConeExit(10.0f, half, half, 5.0f).Along == 10.0f);
    CHECK(BotHazard::NearestConeExit(6.0f, 0.0f, half, 5.0f).Along == BotHazard::CONE_MIN_DISTANCE);
}

TEST_CASE("Bot hazard escape: a ranged bot beside its victim is offered the short steps round itself", "[BotHazard]")
{
    // Den of Nalorakk: a Shaman on the north edge of a deck, its victim 5 yd south; a spear comes down on each member. North of -4851 is another floor.
    BotHazard::EscapeQuery query;
    query.BotX = 4881.71f;
    query.BotY = -4851.62f;
    query.HasVictim = true;
    query.VictimX = 4880.28f;
    query.VictimY = -4856.41f;
    query.HoldLimit = 44.0f;
    for (auto const& [x, y] : { std::pair(4881.71f, -4851.62f), std::pair(4882.89f, -4856.37f), std::pair(4888.97f, -4855.55f), std::pair(4884.76f, -4856.87f),
        std::pair(4877.88f, -4853.82f) })
    {
        BotHazard::EscapeShape spear;
        spear.X = x;
        spear.Y = y;
        spear.Radius = 2.5f;
        spear.StrikesInSec = 3.0f;
        query.Shapes.push_back(spear);
    }
    auto const search = [&query]
    {
        std::vector<BotHazard::EscapeSpot> spots = BotHazard::ChooseEscapeSpot(query).Safe;
        BotHazard::SpreadSpots(spots, 6.0f);
        return spots;
    };
    auto const nearestOnDeck = [](std::vector<BotHazard::EscapeSpot> const& spots)
    {
        float yd = 1000.0f;
        for (BotHazard::EscapeSpot const& spot : spots)
            if (spot.Y < -4851.7f)
                yd = std::min(yd, spot.Travel);
        return yd;
    };
    auto const firstOnDeck = [](std::vector<BotHazard::EscapeSpot> const& spots)
        { return std::find_if(spots.begin(), spots.end(), [](BotHazard::EscapeSpot const& spot) { return spot.Y < -4851.7f; }) - spots.begin(); };
    std::vector<BotHazard::EscapeSpot> const victims = search();
    query.OwnRings = true;
    std::vector<BotHazard::EscapeSpot> const both = search();
    INFO("round the victim: " << victims.size() << " spots, the first on the deck is number " << firstOnDeck(victims) << ", the nearest " << nearestOnDeck(victims)
        << " yd; with the bot's rings: " << both.size() << ", " << firstOnDeck(both) << ", " << nearestOnDeck(both));
    CHECK(both.size() > victims.size());
    CHECK(nearestOnDeck(both) < nearestOnDeck(victims));
    CHECK(nearestOnDeck(both) <= 9.1f);
}

TEST_CASE("Bot hazard escape: on a rock with one way down the other sides are asked within the budget", "[BotHazard]")
{
    // The bot stands in a pool on top of a rock beside two more. The navmesh of the place gives a short way to these spots alone, all
    // to the north; the spots nearest to the bot lie past the drop on the other sides.
    BotHazard::EscapeQuery query;
    query.BotX = 4148.2f;
    query.BotY = -5155.12f;
    for (auto const& [x, y] : { std::pair(4143.0f, -5157.83f), std::pair(4139.12f, -5155.38f), std::pair(4147.28f, -5155.67f) })
    {
        BotHazard::EscapeShape pool;
        pool.X = x;
        pool.Y = y;
        pool.Radius = 4.0f;
        query.Shapes.push_back(pool);
    }
    std::vector<std::pair<float, float>> const reached = { { 4145.9f, -5146.4f }, { 4151.3f, -5143.5f }, { 4148.2f, -5143.1f },
        { 4145.1f, -5143.5f }, { 4142.2f, -5144.7f }, { 4158.8f, -5144.5f }, { 4155.7f, -5142.1f }, { 4152.1f, -5140.6f },
        { 4148.2f, -5140.1f }, { 4144.3f, -5140.6f }, { 4165.6f, -5150.5f }, { 4163.8f, -5146.1f }, { 4160.9f, -5142.4f },
        { 4157.2f, -5139.5f }, { 4152.9f, -5137.7f }, { 4148.2f, -5137.1f }, { 4143.5f, -5137.7f }, { 4139.2f, -5139.5f } };
    auto const firstUsable = [&reached](std::vector<BotHazard::EscapeSpot> const& spots)
    {
        for (std::size_t i = 0; i < spots.size(); ++i)
            for (auto const& [x, y] : reached)
                if (std::hypot(spots[i].X - x, spots[i].Y - y) < 0.3f)
                    return i;
        return spots.size();
    };
    std::vector<BotHazard::EscapeSpot> spots = BotHazard::ChooseEscapeSpot(query).Safe;
    REQUIRE(firstUsable(spots) >= 12);
    BotHazard::SpreadSpots(spots, 6.0f, 4);
    CHECK(firstUsable(spots) < 12);
}

TEST_CASE("A strike is over when it has landed, not when its time has passed", "[Bots][hazard]")
{
    // The server stood still in the cast: the scan after it reads a timer with the whole pause left, and the cast ends in that update. It was not stopped.
    BotHazard::SpotTiming paused{ 2000, 1000 };
    REQUIRE(paused.See(true, 1000, 1000));
    REQUIRE(paused.See(true, 757, 1243));
    REQUIRE(paused.See(true, 757, 2387));
    REQUIRE(paused.CastEndsAtMs == 3144);
    REQUIRE(paused.See(false, 0, 2420));
    REQUIRE(paused.CastEndsAtMs == 2420);
    REQUIRE(paused.Delay.LateMs == 0);
    // One stopped early in its cast after such a pause strikes nobody.
    BotHazard::SpotTiming stopped{ 2000, 1000 };
    REQUIRE(stopped.See(true, 2000, 1000));
    REQUIRE_FALSE(stopped.See(false, 0, 2300));

    // A pause between the throw and the landing holds the strike up by as much at most: any moment until then.
    REQUIRE(paused.See(false, 0, 3020));
    REQUIRE(paused.Delay.LateMs == 600);
    REQUIRE(BotHazard::SpotsStrikeAtMs(2420, 1000, 3500, 600) == 3501);
    REQUIRE(BotHazard::SpotsStrikeAtMs(2420, 1000, 4219, 600) == 4220);
    REQUIRE(BotHazard::SpotsStrikeAtMs(2420, 1000, 4220, 600) == 0);
    REQUIRE(paused.See(false, 0, 3220));
    REQUIRE(paused.Delay.LateMs == 600);

    // Updates of the usual length hold nothing up, and no pause for more than the bound.
    BotHazard::StrikeDelay delay;
    for (int64 now = 1000; now <= 3000; now += 200)
        delay.See(now);
    REQUIRE(delay.LatestMs(3000) == 3200);
    delay.See(33000);
    REQUIRE(delay.LatestMs(3000) == 3200 + BotHazard::STRIKE_LATE_MAX_MS);

    // Before a late strike no walk goes into its circle, though it is outside at the first moment the strike may come.
    REQUIRE_FALSE(BotHazard::WalkMeetsImpact(0.0f, 0.0f, 5.5f, 0.0f, -7.0f, 0.0f, 0.0f, 0.0f, 7.0f));
    REQUIRE(BotHazard::WalkMeetsLateImpact(0.0f, 0.0f, 5.5f, 0.0f, 0.5f, -7.0f, 0.0f, 0.0f, 0.0f, 7.0f));
    REQUIRE_FALSE(BotHazard::WalkMeetsLateImpact(0.0f, 0.0f, 5.5f, 0.0f, 0.5f, -7.0f, 0.0f, -14.0f, 0.0f, 7.0f));
    REQUIRE(BotHazard::WalkMeetsLateImpact(0.0f, 0.0f, 5.5f, 1.0f, 1.0f, -10.0f, 0.0f, 10.0f, 0.0f, 7.0f));
}

TEST_CASE("Hazards: a charge lands in a strike when the bot walks out beside its victim in time", "[bothazard]")
{
    // Nalorakk throws the party back as Forceful Slam (6 yd) begins on the spot it stood on: where he and the slam are in
    // recorded pulls, and where each throw ends. The charge lands at his edge, inside the slam.
    struct Throw { float BossX, BossY, SlamX, SlamY, FromX, FromY; };
    Throw const recorded[] = {
        { 5009.0f, -4846.6f, 5000.2f, -4841.4f, 4992.5f, -4837.6f },
        { 5002.9f, -4843.0f, 4993.5f, -4837.4f, 4986.2f, -4833.1f },
        { 5002.9f, -4843.0f, 4993.5f, -4837.4f, 4985.5f, -4832.8f },
        { 4996.0f, -4840.4f, 4985.8f, -4836.5f, 4977.9f, -4833.1f },
        { 4989.2f, -4837.8f, 4978.6f, -4833.8f, 4969.9f, -4830.5f },
        { 5006.0f, -4845.7f, 4995.8f, -4841.6f, 4987.2f, -4838.1f },
        { 5006.0f, -4845.7f, 4995.5f, -4845.8f, 4986.9f, -4846.5f },
        { 4998.6f, -4846.5f, 4987.8f, -4847.6f, 4978.5f, -4848.5f },
        { 4991.6f, -4848.4f, 4981.1f, -4851.4f, 4972.9f, -4853.7f },
        { 4989.5f, -4846.2f, 4983.0f, -4837.5f, 4977.5f, -4830.0f },
        { 4989.5f, -4846.2f, 4983.1f, -4837.5f, 4978.4f, -4830.2f },
        { 5009.6f, -4846.9f, 4999.7f, -4844.4f, 4991.5f, -4842.1f },
        { 5009.6f, -4846.9f, 4999.1f, -4843.0f, 4991.2f, -4839.8f },
        { 5009.6f, -4846.9f, 4999.6f, -4842.8f, 4991.0f, -4839.2f },
        { 4995.6f, -4843.8f, 4984.7f, -4843.4f, 4976.1f, -4842.8f } };
    constexpr float BodyYd = 8.07f, OwnYd = 1.5f, ReachYd = 10.4f;
    for (Throw const& at : recorded)
    {
        float const away = std::hypot(at.FromX - at.BossX, at.FromY - at.BossY);
        BotHazard::ChargeWay way{ .FromX = at.FromX, .FromY = at.FromY };
        way.LandX = at.BossX + (at.FromX - at.BossX) * BodyYd / away;
        way.LandY = at.BossY + (at.FromY - at.BossY) * BodyYd / away;
        way.VictimX = at.BossX;
        way.VictimY = at.BossY;
        way.VictimReachYd = ReachYd;
        way.ExtraWalkYd = OwnYd;
        auto const leaves = [&](float strikesInSec, std::vector<BotHazard::EscapeShape> others = {})
        {
            others.push_back({ .X = at.SlamX, .Y = at.SlamY, .Radius = 6.0f + OwnYd, .StrikesInSec = strikesInSec });
            return BotHazard::ChargeLeavesInTime(others, way);
        };
        // The member is on the ground 3.9 s before the slam. With little time left it waits.
        CHECK(leaves(3.9f));
        CHECK_FALSE(leaves(1.5f));
        // An area that covers all of the victim's reach leaves no way out, whether it lasts or strikes.
        CHECK_FALSE(leaves(3.9f, { { .X = at.BossX, .Y = at.BossY, .Radius = 20.0f } }));
        CHECK_FALSE(leaves(3.9f, { { .X = at.BossX, .Y = at.BossY, .Radius = 20.0f, .StrikesInSec = 3.9f } }));
    }
}
