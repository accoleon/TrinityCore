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
}

TEST_CASE("BotEncounter cover: a member that fights in melee reach leaves it for a throw that meets no reach", "[BotEncounter]")
{
    // Nalorakk at (4998.6, -4848.8), Zul'jarra at (4992.3, -4858.7): the throw off the melee stands ends in the Echo at (4990.1, -4861.5).
    constexpr float CasterX = 4998.6f, CasterY = -4848.8f, CoverX = 4992.3f, CoverY = -4858.7f;
    std::vector<BotEncounter::CoverReach> const reaches = { { 4990.1f, -4861.5f, 3.0f }, { 4988.6f, -4868.0f, 3.0f } };
    BotEncounter::CoverThrowLimit const melee{ 4.0f, 10.4f }, far{ 8.0f, 100.0f };
    float x = 0.0f;
    float y = 0.0f;
    auto const within = [&](std::vector<BotEncounter::CoverThrowLimit> const& limits, std::vector<BotEncounter::CoverReach> const& of)
    {
        return BotEncounter::CoverThrowWithin(limits, CoverX, CoverY, CasterX, CasterY, 2.5f, 0.61f, 11.0f, 0.5f, 4993.5f, -4857.0f, of, x, y);
    };
    REQUIRE_FALSE(within({ melee }, reaches).has_value());
    std::optional<BotEncounter::CoverThrowLimit> const limit = within({ melee, far }, reaches);
    REQUIRE(limit.has_value());
    REQUIRE(limit->DeepYd == far.DeepYd);
    REQUIRE(BotEncounter::ThrowClearYd(CasterX, CasterY, x, y, 11.0f, reaches) >= 0.5f);
    REQUIRE(BotEncounter::InCover(CoverX, CoverY, CasterX, CasterY, x, y, 1.0f, far.DeepYd, 0.61f, 2.5f));
    // With one in melee reach it stays there.
    std::optional<BotEncounter::CoverThrowLimit> const near = within({ melee, far }, { { 5012.0f, -4860.0f, 3.0f } });
    REQUIRE(near.has_value());
    REQUIRE(near->DeepYd == melee.DeepYd);
    REQUIRE(std::hypot(x - CasterX, y - CasterY) <= melee.CasterYd);
}

TEST_CASE("BotEncounter cover: the covered spot lies off every touch, not only the throw from it", "[BotEncounter]")
{
    // The cover landed among three Echoes: the nearest spot with a clear throw is one the member would have to leave at once.
    constexpr float CasterX = 4991.5f, CasterY = -4849.5f, CoverX = 4984.0f, CoverY = -4858.6f;
    std::vector<BotEncounter::CoverReach> const reaches = { { 4981.79f, -4855.02f, 3.0f }, { 4990.13f, -4859.59f, 3.0f }, { 4982.7f, -4863.4f, 3.0f } };
    std::vector<BotEncounter::CoverThrowLimit> const limits = { { 4.0f, 14.0f }, { 8.0f, 100.0f } };
    auto const nearestYd = [&](float x, float y)
    {
        float yd = 100.0f;
        for (BotEncounter::CoverReach const& reach : reaches)
            yd = std::min(yd, std::hypot(x - reach.X, y - reach.Y) - reach.Radius);
        return yd;
    };
    float x = 0.0f, y = 0.0f;
    // The throw goes 1 yd here, so that only the place itself decides.
    REQUIRE(BotEncounter::CoverThrowWithin(limits, CoverX, CoverY, CasterX, CasterY, 2.5f, 0.61f, 1.0f, 0.5f, 4981.0f, -4857.0f, reaches, x, y, 1.0f).has_value());
    CHECK(nearestYd(x, y) >= 1.0f);
    // Where no spot is that far off, one that is clear at all is taken.
    REQUIRE(BotEncounter::CoverThrowWithin(limits, CoverX, CoverY, CasterX, CasterY, 2.5f, 0.61f, 1.0f, 0.5f, 4981.0f, -4857.0f, reaches, x, y, 50.0f).has_value());
    CHECK(nearestYd(x, y) >= 0.5f);
}

TEST_CASE("BotEncounter cover: a member beside a clear slot has arrived only where its own throw is clear", "[BotEncounter]")
{
    // The slot's throw passes the Echo, the one from a yard beside it meets it.
    std::vector<BotEncounter::CoverReach> const reaches = { { 4980.17f, -4859.56f, 3.0f } };
    bool const slotClear = BotEncounter::ThrowClearYd(4992.1f, -4847.73f, 4988.02f, -4854.96f, 11.0f, reaches) >= 0.5f;
    bool const flightClear = BotEncounter::ThrowClearYd(4992.1f, -4847.73f, 4987.03f, -4854.83f, 11.0f, reaches) >= 0.5f;
    REQUIRE(slotClear);
    REQUIRE_FALSE(flightClear);
    REQUIRE(BotEncounter::CoverArrivedYd(flightClear, slotClear, 1.5f, 0.3f) == 0.3f);
    REQUIRE(BotEncounter::CoverArrivedYd(true, true, 1.5f, 0.3f) == 1.5f);
    REQUIRE(BotEncounter::CoverArrivedYd(false, false, 1.5f, 0.3f) == 1.5f);
}

namespace
{
    // Nalorakk's fight: his reach, his floor, the guide's spots, the spawn he is pulled at.
    constexpr float MeleeYd = 10.9f;
    constexpr float FloorX = 4992.0f;
    constexpr float FloorY = -4850.0f;
    constexpr float LaneYd = 20.0f;
    std::vector<BotTankAt::Rule> const NalorakkSpots = { { 1, 5006.5f, -4835.0f, 100.0f, 78.0f }, { 1, 4996.5f, -4843.0f, 78.0f, 62.0f },
        { 1, 4991.5f, -4849.5f, 62.0f, 45.0f }, { 1, 4985.5f, -4854.0f, 45.0f, 25.0f }, { 1, 4980.5f, -4857.0f, 25.0f, 0.0f } };

    struct Walker
    {
        float X;
        float Y;
        void Toward(float x, float y, float yd)
        {
            float const left = std::hypot(x - X, y - Y);
            if (left <= yd)
            {
                X = x;
                Y = y;
                return;
            }
            X += (x - X) / left * yd;
            Y += (y - Y) / left * yd;
        }
    };
}

TEST_CASE("BotEncounter cover: a walk to the guide's place begins with time for it and ends for the covered cast", "[BotEncounter]")
{
    BotEncounter::CoverLead lead{ 12.0f, 18.0f, 5.0f, 0.0f, 7.0f, 8.0f, 0.0f };
    float const sec = BotEncounter::CoverLeadSec(lead);
    REQUIRE(sec > 3.0f);
    REQUIRE(sec < 4.0f);
    REQUIRE(BotEncounter::CoverWalks(false, false, lead, 4.0f));
    REQUIRE_FALSE(BotEncounter::CoverWalks(false, false, lead, 3.0f));
    REQUIRE_FALSE(BotEncounter::CoverWalks(false, true, lead, 60.0f));
    // The boss's cast comes first; the tank's own way runs beside it.
    lead.BossWaitSec = 3.0f;
    REQUIRE(BotEncounter::CoverLeadSec(lead) == Catch::Approx(BotTurn::LengthSec() + 3.0f + 1.5f + 5.0f / 7.0f));
    // Under way it goes on past the time it was begun with, until the tank has to step in.
    REQUIRE(BotEncounter::CoverWalks(true, false, lead, 2.0f));
    REQUIRE_FALSE(BotEncounter::CoverWalks(true, false, lead, 0.9f));
    REQUIRE_FALSE(BotEncounter::CoverWalks(true, false, lead, 0.0f));
    // The way round the boss to the side it holds it from counts as well.
    lead.TurnYd = 11.0f;
    REQUIRE_FALSE(BotEncounter::CoverWalks(true, false, lead, 1.8f));
    REQUIRE(BotEncounter::CoverWalks(true, false, lead, 2.0f));
    lead.TurnYd = 0.0f;
    // Near its place the boss is there: no second walk for a yard or two.
    lead.BossYd = 3.0f;
    REQUIRE_FALSE(BotEncounter::CoverWalks(false, false, lead, 60.0f));
    REQUIRE(BotEncounter::CoverWalks(true, false, lead, 60.0f));
    lead.BossYd = 1.9f;
    REQUIRE_FALSE(BotEncounter::CoverWalks(true, false, lead, 60.0f));
}

TEST_CASE("BotEncounter cover: at the guide's place the tank stands on its spot, or turns to the nearest clear lane", "[BotEncounter]")
{
    using namespace BotEncounter;
    float const west = float(M_PI);
    auto const [placeX, placeY] = CoverPlace(10.0f, 0.0f, west, 6.0f);
    REQUIRE(placeX == Catch::Approx(16.0f));
    CoverStand stand;
    REQUIRE(CoverStandAt(placeX, placeY, west, 6.0f, 20.0f, 0.0f, 0.0f, 40.0f, 2.0f, {}, stand));
    stand.Straight = true;
    float x = 0.0f;
    float y = 0.0f;
    // The boss 10 yd north of its place: the tank past the place on the boss's way, then on the guide's spot.
    CoverStandSpot(stand, 16.0f, 10.0f, 6.0f, 11.0f, CoverLedYd, x, y);
    REQUIRE(x == Catch::Approx(16.0f).margin(0.01f));
    REQUIRE(y == Catch::Approx(-11.0f).margin(0.01f));
    CoverStandSpot(stand, 16.0f, 0.0f, 6.0f, 11.0f, CoverLedYd, x, y);
    REQUIRE(x == Catch::Approx(10.0f).margin(0.01f));
    REQUIRE(y == Catch::Approx(0.0f).margin(0.01f));
    // One in the lane turns it, no farther than it has to; a ring of them leaves none.
    std::vector<CoverReach> const inLane = { { 2.0f, 0.0f, 3.0f } };
    REQUIRE(CoverStandAt(placeX, placeY, west, 6.0f, 20.0f, 0.0f, 0.0f, 40.0f, 2.0f, inLane, stand));
    REQUIRE(CoverLaneRoom(placeX, placeY, stand.Bearing, 6.0f, 20.0f, inLane) >= 2.0f);
    REQUIRE(std::fabs(std::remainder(stand.Bearing - west, 2.0f * float(M_PI))) < 0.6f);
    std::vector<CoverReach> ring;
    for (uint32 i = 0; i < 12; ++i)
        ring.push_back({ placeX + 10.0f * std::cos(float(i) * 0.5236f), placeY + 10.0f * std::sin(float(i) * 0.5236f), 3.0f });
    REQUIRE_FALSE(CoverStandAt(placeX, placeY, west, 6.0f, 20.0f, 0.0f, 0.0f, 40.0f, 2.0f, ring, stand));
}

TEST_CASE("BotEncounter cover: the tank leads the boss past its place beside a still creature's reach, not through it", "[BotEncounter]")
{
    using namespace BotEncounter;
    struct Lead { float PlaceX, PlaceY, BossX, BossY, TankX, TankY; std::vector<CoverReach> Reaches; };
    // Two walks of Nalorakk between his Echoes, each with the straight spot or the way to it inside an Echo's reach.
    for (Lead const& lead : { Lead{ 4985.0f, -4853.2f, 4992.6f, -4848.0f, 4983.1f, -4851.1f,
                                  { { 4978.4f, -4859.8f, 3.0f }, { 4987.7f, -4862.3f, 3.0f }, { 4998.0f, -4861.6f, 3.0f }, { 4974.3f, -4844.3f, 3.0f } } },
                              Lead{ 4996.0f, -4845.7f, 4998.5f, -4841.6f, 5000.8f, -4843.1f,
                                  { { 4989.6f, -4851.9f, 3.0f }, { 5000.2f, -4853.5f, 3.0f }, { 4990.3f, -4840.4f, 3.0f } } } })
    {
        auto const wayClear = [&lead](std::pair<float, float> const& to)
        {
            return LaneClearYd(lead.TankX, lead.TankY, std::atan2(to.second - lead.TankY, to.first - lead.TankX),
                std::hypot(to.first - lead.TankX, to.second - lead.TankY), lead.Reaches);
        };
        REQUIRE(wayClear(CoverPullSpot(lead.PlaceX, lead.PlaceY, lead.BossX, lead.BossY, 10.9f)) < 0.0f);
        auto const clear = CoverPullSpotClear(lead.PlaceX, lead.PlaceY, lead.BossX, lead.BossY, 10.9f, lead.TankX, lead.TankY, lead.Reaches);
        REQUIRE(clear.has_value());
        auto const spot = *clear;
        CHECK(wayClear(spot) >= 0.0f);
        CHECK(std::hypot(spot.first - lead.PlaceX, spot.second - lead.PlaceY) == Catch::Approx(10.9f).margin(0.01f));
    }
    // A free floor keeps the boss's way; with no clear spot there is none.
    auto const straight = CoverPullSpot(0.0f, 0.0f, -10.0f, 0.0f, 11.0f);
    CHECK((CoverPullSpotClear(0.0f, 0.0f, -10.0f, 0.0f, 11.0f, 5.0f, 0.0f, {}) == straight));
    CHECK_FALSE(CoverPullSpotClear(0.0f, 0.0f, -10.0f, 0.0f, 11.0f, 5.0f, 0.0f, { { 11.0f, 0.0f, 12.0f } }).has_value());
}

TEST_CASE("BotEncounter cover: Nalorakk is led along the wall and back over the floor as in the logged kills", "[BotEncounter]")
{
    using namespace BotEncounter;
    // His median place by health band in the logged kills that take him to the north-east wall, and a kill of 230 s.
    struct Band { float From; float To; float X; float Y; };
    std::vector<Band> const logged = { { 97.0f, 78.0f, 5011.0f, -4831.0f }, { 74.0f, 62.0f, 5001.0f, -4839.0f }, { 58.0f, 45.0f, 4996.0f, -4846.0f },
        { 41.0f, 25.0f, 4990.0f, -4850.0f }, { 21.0f, 0.0f, 4985.0f, -4853.0f } };
    constexpr float KillSec = 230.0f;
    constexpr float Tick = 0.1f;
    constexpr float TankSpeed = 7.0f;
    constexpr float BossSpeed = 8.0f;
    float const standYd = CoverTankYd(MeleeYd, CoverLeapRoomYd);
    float const side = CoverSide(0.0f, 0.0f, FloorX, FloorY, 0.0f, 0.0f, CoverWalk(NalorakkSpots, 1));
    Walker boss{ 5016.0f, -4846.0f };
    Walker tank{ 4996.0f, -4851.0f };
    bool walks = false;
    uint32 begun = 0;
    float onslaughtOffYd = 0.0f;
    std::vector<CoverReach> echoes;
    for (float t = 0.0f; t < KillSec; t += Tick)
    {
        // The Mythic cycle: Maul 5 (4 s), Onslaught 13 (7 s and 3 s of hits), Slam 23 (5 s), the same from 30, Fury 54 to 70.
        float const c = std::fmod(t, 65.0f);
        bool const late = t >= 65.0f && c < 5.0f;
        auto const within = [&](float from, float sec) { return c >= from && c < from + sec; };
        float castLeft = 0.0f;
        for (float const maul : { 5.0f, 30.0f })
            if (within(maul, 4.0f))
                castLeft = maul + 4.0f - c;
        bool const onslaught = within(13.0f, 10.0f) || within(38.0f, 10.0f);
        bool const slam = within(23.0f, 5.0f) || within(48.0f, 5.0f);
        bool const fury = c >= 54.0f || late;
        float const due = onslaught ? 0.0f : c < 13.0f ? 13.0f - c : c < 38.0f ? 38.0f - c : 78.0f - c;
        for (float const maul : { 9.0f, 34.0f })
            if (within(maul, Tick * 0.99f))
                for (float const turn : { -0.7f, 0.0f, 0.7f })
                    echoes.push_back({ boss.X - std::cos(side + turn) * 14.0f, boss.Y - std::sin(side + turn) * 14.0f, 3.0f });

        float const healthPct = 100.0f - 99.0f * t / KillSec;
        BotTankAt::Rule const* const rule = BotTankAt::Pick(NalorakkSpots, 1, healthPct, {});
        REQUIRE(rule);
        auto const [placeX, placeY] = CoverPlace(rule->X, rule->Y, side, standYd);
        auto const [pullX, pullY] = CoverPullSpot(placeX, placeY, boss.X, boss.Y, MeleeYd);
        CoverLead lead{ std::hypot(placeX - boss.X, placeY - boss.Y), std::hypot(pullX - tank.X, pullY - tank.Y), MeleeYd - standYd, 0.0f, TankSpeed, BossSpeed, castLeft };
        float const holdX = (walks ? boss.X : placeX) + std::cos(side) * standYd;
        float const holdY = (walks ? boss.Y : placeY) + std::sin(side) * standYd;
        lead.TurnYd = walks ? std::hypot(tank.X - holdX, tank.Y - holdY) : std::hypot(pullX - holdX, pullY - holdY);
        bool const now = CoverWalks(walks, onslaught || fury, lead, due);
        begun += now && !walks;
        walks = now;
        CoverStand stand;
        REQUIRE(CoverStandAt(walks ? placeX : boss.X, walks ? placeY : boss.Y, side, standYd, LaneYd, FloorX, FloorY, 40.0f, 2.0f, echoes, stand));
        // What the walk leaves behind never turns the tank from the guide's side.
        CHECK(std::fabs(stand.Bearing - side) < 0.01f);
        stand.Straight = walks;
        float x = 0.0f;
        float y = 0.0f;
        CoverStandSpot(stand, boss.X, boss.Y, standYd, MeleeYd, CoverLedYd, x, y);
        if (castLeft > 0.0f && !CoverLeadStarts(std::hypot(x - tank.X, y - tank.Y), TankSpeed, uint32(castLeft * 1000.0f)))
        {
            stand.BossX = boss.X;
            stand.BossY = boss.Y;
            CoverStandSpot(stand, boss.X, boss.Y, standYd, MeleeYd, CoverLedYd, x, y);
        }
        if (!onslaught && !slam && !fury)
            tank.Toward(x, y, TankSpeed * Tick);
        // He follows a tank out of his reach until it is well inside it.
        static bool chases = false;
        float const apart = std::hypot(tank.X - boss.X, tank.Y - boss.Y);
        chases = !onslaught && !slam && !fury && castLeft <= 0.0f && apart > (chases ? 10.1f : MeleeYd);
        if (chases)
            boss.Toward(tank.X, tank.Y, std::min(BossSpeed * Tick, apart - 10.0f));
        if (within(13.0f, Tick * 0.99f) || within(38.0f, Tick * 0.99f))
            onslaughtOffYd = std::max(onslaughtOffYd, std::fabs(std::hypot(tank.X - boss.X, tank.Y - boss.Y) - standYd));
        for (Band const& band : logged)
            if (t > 6.0f && healthPct <= band.From && healthPct > band.To && !walks && !slam && !onslaught)
            {
                INFO("t " << t << " health " << healthPct << " boss " << boss.X << ' ' << boss.Y);
                CHECK(std::hypot(boss.X - band.X, boss.Y - band.Y) < 9.0f);
            }
    }
    // One walk for each of the guide's spots, one of them cut short by the Fury and taken up after it, and none under way as the covered
    // cast starts.
    CHECK(begun >= NalorakkSpots.size());
    CHECK(begun <= NalorakkSpots.size() + 1);
    CHECK(onslaughtOffYd < 1.5f);
    CHECK(std::hypot(boss.X - 4985.0f, boss.Y + 4853.0f) < 4.0f);
}

TEST_CASE("BotEncounter cover: at each of the guide's places a lane is clear of the Echoes as they lay in two logged kills", "[BotEncounter]")
{
    using namespace BotEncounter;
    // Each Echoing Maul: his health, and where the three marked players stood as their marks ended.
    struct Maul { float HealthPct; std::vector<std::pair<float, float>> Echoes; };
    std::vector<std::vector<Maul>> const kills = {
        { { 99, { { 4984, -4819 }, { 5016, -4826 }, { 5003, -4821 } } }, { 82, { { 4994, -4826 }, { 4967, -4821 }, { 5012, -4835 } } },
            { 70, { { 4977, -4820 }, { 5009, -4845 }, { 5003, -4831 } } }, { 64, { { 5000, -4840 }, { 4956, -4823 }, { 4985, -4830 } } },
            { 42, { { 4967, -4824 }, { 5004, -4866 }, { 5003, -4852 } } }, { 32, { { 4957, -4834 }, { 4991, -4839 }, { 4994, -4865 } } },
            { 20, { { 4962, -4847 }, { 4982, -4863 }, { 4991, -4856 } } } },
        { { 99, { { 5014, -4819 }, { 4982, -4823 }, { 5021, -4827 } } }, { 86, { { 4974, -4821 }, { 5002, -4824 }, { 5015, -4837 } } },
            { 70, { { 4998, -4835 }, { 4965, -4822 }, { 5008, -4845 } } }, { 61, { { 4985, -4835 }, { 4956, -4831 }, { 5017, -4846 } } },
            { 41, { { 5002, -4854 }, { 5007, -4835 }, { 4991, -4865 } } }, { 31, { { 4995, -4845 }, { 4982, -4844 }, { 4973, -4821 } } },
            { 19, { { 4981, -4867 }, { 4985, -4819 }, { 4960, -4859 } } } } };
    constexpr float EchoReach = 3.0f;       // a player's centre this near an Echo's is struck
    float const standYd = CoverTankYd(MeleeYd, CoverLeapRoomYd);
    float const side = CoverSide(0.0f, 0.0f, FloorX, FloorY, 0.0f, 0.0f, CoverWalk(NalorakkSpots, 1));
    for (std::vector<Maul> const& kill : kills)
        for (std::size_t i = 0; i < kill.size(); ++i)
        {
            // Two Mauls a cycle; an Echo is gone after its second Fury.
            std::vector<CoverReach> echoes;
            for (std::size_t j = i / 2 ? (i / 2 - 1) * 2 : 0; j <= i; ++j)
                for (auto const& [x, y] : kill[j].Echoes)
                    echoes.push_back({ x, y, EchoReach });
            BotTankAt::Rule const* const rule = BotTankAt::Pick(NalorakkSpots, 1, kill[i].HealthPct - 2.0f, {});
            REQUIRE(rule);
            auto const [placeX, placeY] = CoverPlace(rule->X, rule->Y, side, standYd);
            CoverStand stand;
            INFO("Maul " << i << " at " << kill[i].HealthPct);
            CHECK(CoverStandAt(placeX, placeY, side, standYd, LaneYd, FloorX, FloorY, 40.0f, 2.0f, echoes, stand));
            CHECK(std::fabs(std::remainder(stand.Bearing - side, 2.0f * float(M_PI))) < 1.0f);
        }
}

TEST_CASE("BotEncounter cover: with the covered cast close the tank takes a stand it reaches, its landing off every Echo", "[BotEncounter]")
{
    using namespace BotEncounter;
    constexpr float LandsYd = 4.0f;     // the cover behind the tank
    constexpr float SlashYd = 3.0f;
    struct Moment { float BossX, BossY, TankX, TankY, DueSec; std::vector<std::pair<float, float>> Echoes; };
    // Two parties between Nalorakk's Echoes a moment before Overwhelming Onslaught, the tank at the end of a walk with the boss.
    for (Moment const& moment : { Moment{ 4995.9f, -4845.9f, 4986.0f, -4850.3f, 1.3f, { { 4977.9f, -4853.6f }, { 4998.2f, -4855.6f }, { 5007.8f, -4855.6f },
                                      { 4990.3f, -4847.7f }, { 5019.8f, -4818.4f }, { 5023.7f, -4843.7f }, { 4984.4f, -4839.7f }, { 5019.5f, -4828.2f },
                                      { 5009.9f, -4820.5f }, { 4993.9f, -4863.5f }, { 5017.7f, -4836.9f }, { 5015.6f, -4847.7f } } },
                                  Moment{ 4996.8f, -4844.4f, 4989.8f, -4852.4f, 1.7f, { { 5007.9f, -4849.6f }, { 5023.6f, -4844.0f }, { 5017.6f, -4851.7f },
                                      { 4997.8f, -4851.6f }, { 4996.4f, -4820.3f }, { 5019.8f, -4818.4f }, { 4984.5f, -4844.0f }, { 5007.9f, -4820.4f },
                                      { 5021.6f, -4828.1f }, { 4984.1f, -4853.6f }, { 5018.4f, -4836.5f }, { 5012.5f, -4828.1f } } } })
    {
        std::vector<CoverReach> reaches;
        for (auto const& [x, y] : moment.Echoes)
            reaches.push_back({ x, y, SlashYd });
        float const standYd = CoverTankYd(MeleeYd, CoverLeapRoomYd);
        auto const wayOf = [&](CoverStand const& stand, float& x, float& y)
        {
            CoverStandSpot(stand, moment.BossX, moment.BossY, standYd, MeleeYd, CoverLedYd, x, y);
            return std::hypot(x - moment.TankX, y - moment.TankY);
        };
        float const runYd = CoverRunYd(moment.DueSec, 7.0f);
        CoverStand stand;
        float x = 0.0f, y = 0.0f;
        REQUIRE(ChooseCoverStand(moment.BossX, moment.BossY, moment.TankX, moment.TankY, standYd, MeleeYd, LaneYd, 8.0f, FloorX, FloorY, 40.0f, 9.0f,
            reaches, stand, runYd));
        CHECK(wayOf(stand, x, y) <= runYd);
        float const landX = x + std::cos(stand.Bearing) * LandsYd;
        float const landY = y + std::sin(stand.Bearing) * LandsYd;
        INFO("stand " << x << ' ' << y << " lands " << landX << ' ' << landY << " clear " << stand.ClearYd);
        for (auto const& [echoX, echoY] : moment.Echoes)
            CHECK(std::hypot(landX - echoX, landY - echoY) > SlashYd);
    }
    // Without time for any the nearest one.
    CoverStand stand;
    REQUIRE(ChooseCoverStand(0.0f, 0.0f, 6.0f, 0.0f, 6.0f, 11.0f, 20.0f, 8.0f, 0.0f, 0.0f, 40.0f, 9.0f, { { 14.0f, 0.0f, 3.0f } }, stand, 0.0f));
    CHECK(std::fabs(stand.Bearing) < 0.01f);
}
