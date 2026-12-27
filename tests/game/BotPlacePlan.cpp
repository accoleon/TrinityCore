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
#include "BotPlacePlan.h"
#include <algorithm>
#include <cmath>

using namespace BotPlacePlan;

namespace
{
    Config const Rules;

    /// A walk to every point is open.
    bool Open(std::size_t, float, float, float&) { return true; }

    Member At(Role part, float x, float y)
    {
        Member member;
        member.Part = part;
        member.X = x;
        member.Y = y;
        return member;
    }

    /// The pack at the origin, the tank on its far side, the melee behind it, the ranged member and the healer 15 and 18 yd off.
    Party Fight()
    {
        Party party;
        party.Members = { At(Role::Tank, 3.0f, 0.0f), At(Role::Healer, -15.0f, 0.0f), At(Role::Melee, -4.0f, 0.0f), At(Role::Melee, -3.0f, 2.0f),
            At(Role::Ranged, -18.0f, 3.0f) };
        for (Member& member : party.Members)
        {
            bool const melee = member.Part == Role::Tank || member.Part == Role::Melee;
            member.HasVictim = member.Part != Role::Healer;
            member.VictimReachYd = melee ? 6.0f : 40.0f;
        }
        return party;
    }

    Danger Ground(float x, float y, float radius, float strikesInSec = -1.0f)
    {
        Danger danger;
        danger.Shape.X = x;
        danger.Shape.Y = y;
        danger.Shape.Radius = radius;
        danger.Shape.StrikesInSec = strikesInSec;
        return danger;
    }

    Place const* Of(std::vector<Place> const& places, std::size_t member)
    {
        auto const found = std::find_if(places.begin(), places.end(), [member](Place const& place) { return place.Member == member; });
        return found != places.end() ? &*found : nullptr;
    }

    float Between(Place const& place, float x, float y) { return std::hypot(place.X - x, place.Y - y); }
}

TEST_CASE("Places: a member takes the straight way out of a strike", "[botplace]")
{
    // 11.1 yd to the edge with its clearance: the rings round the member lie at 9 and 12 yd.
    Party party;
    party.Members = { At(Role::Ranged, 4.0f, 1.5f) };
    party.Members[0].CombatReach = 1.5f;
    party.Dangers = { Ground(0.0f, 0.0f, 12.0f, 4.0f) };
    std::vector<Place> const places = Assign(party, Config(), Open);
    REQUIRE(places.size() == 1);
    float const straightYd = 12.0f + 1.5f + Config().ClearYd - std::hypot(4.0f, 1.5f);
    CHECK(places[0].WalkYd < straightYd + 0.3f);
    CHECK(Between(places[0], 0.0f, 0.0f) > 12.0f + 1.5f + Config().ClearYd);
}

TEST_CASE("Places: a party that stands well stays", "[botplace]")
{
    Party party = Fight();
    CHECK(Assign(party, Rules, Open).empty());
    party.Dangers.push_back(Ground(30.0f, 30.0f, 5.0f));
    CHECK(Assign(party, Rules, Open).empty());
}

TEST_CASE("Places: only the members in the danger move, out of it, the melee still at the pack", "[botplace]")
{
    Party party = Fight();
    party.Dangers.push_back(Ground(-5.0f, 0.0f, 3.0f));
    std::vector<Place> const places = Assign(party, Rules, Open);
    CHECK_FALSE(Of(places, 0));
    CHECK_FALSE(Of(places, 1));
    CHECK_FALSE(Of(places, 4));
    for (std::size_t const melee : { 2, 3 })
    {
        Place const* const place = Of(places, melee);
        REQUIRE(place);
        CHECK(place->Why == Need::Hazard);
        CHECK(Between(*place, -5.0f, 0.0f) > 3.0f + 1.5f + BotHazard::COMBAT_TRIGGER_MARGIN);
        CHECK(Between(*place, 0.0f, 0.0f) <= 6.0f);
    }
}

TEST_CASE("Places: a danger that does not count for a member moves it nowhere, and no place inside it is given", "[botplace]")
{
    Party party = Fight();
    party.Dangers.push_back(Ground(-18.0f, 3.0f, 4.0f));
    party.Dangers.back().Due = 0;
    CHECK(Assign(party, Rules, Open).empty());
    // The healer has to leave another area beside it.
    party.Dangers.push_back(Ground(-12.0f, 0.0f, 3.0f));
    std::vector<Place> const places = Assign(party, Rules, Open);
    Place const* const healer = Of(places, 1);
    REQUIRE(healer);
    CHECK(Between(*healer, -18.0f, 3.0f) > 4.0f + 1.5f);
    CHECK(Between(*healer, -12.0f, 0.0f) > 3.0f + 1.5f);
}

TEST_CASE("Places: the walk ends before the strike, on the nearer side", "[botplace]")
{
    Party party = Fight();
    // 12 yd round the pack in 2 s: a member at 7 yd/s covers 12.6 yd. The melee stand 4 yd from its centre, 9.5 yd from its edge.
    party.Dangers.push_back(Ground(0.0f, 0.0f, 12.0f, 2.0f));
    std::vector<Place> const places = Assign(party, Rules, Open);
    for (std::size_t const melee : { 2, 3 })
    {
        Place const* const place = Of(places, melee);
        REQUIRE(place);
        CHECK_FALSE(place->Late);
        CHECK(place->DueSec == 2.0f);
        CHECK(Between(*place, 0.0f, 0.0f) > 13.5f);
        // Toward the healer, not away from it.
        CHECK(Between(*place, -15.0f, 0.0f) < Rules.HealSlackYd);
    }
    // With no time left every way is late, and the member still goes out.
    party.Dangers.back().Shape.StrikesInSec = 0.5f;
    std::vector<Place> const late = Assign(party, Rules, Open);
    REQUIRE(Of(late, 2));
    CHECK(Of(late, 2)->Late);
}

TEST_CASE("Places: a walk to a clear place does not pass a circle in its last second", "[botplace]")
{
    // The member stands in lasting ground; a circle beside it strikes in 1.2 s and a sprinter would be through it by then.
    Party party;
    party.Members = { At(Role::Ranged, 0.0f, 0.0f) };
    party.Members[0].Speed = 12.0f;
    party.Dangers = { Ground(0.0f, 0.0f, 2.0f), Ground(6.0f, 0.0f, 3.0f, 1.2f) };
    std::vector<Place> const places = Assign(party, Rules, Open);
    REQUIRE(places.size() == 1);
    CHECK_FALSE(BotHazard::WalkMeetsLateImpact(6.0f, 0.0f, 3.0f, 1.2f, 1.2f, 0.0f, 0.0f, places[0].X, places[0].Y, 12.0f));
}

TEST_CASE("Places: the bearer of a circle leaves the others, and they stay", "[botplace]")
{
    Party party = Fight();
    party.Members[2].CarriedYd = 4.0f;
    std::vector<Place> const places = Assign(party, Rules, Open);
    REQUIRE(places.size() == 1);
    CHECK(places.front().Member == 2);
    CHECK(places.front().Why == Need::Carried);
    for (std::size_t other = 0; other < party.Members.size(); ++other)
        if (other != 2)
            CHECK(Between(places.front(), party.Members[other].X, party.Members[other].Y) > 5.5f);
}

TEST_CASE("Places: the others leave the circle of a bearer that cannot move", "[botplace]")
{
    Party party = Fight();
    party.Members[2].CarriedYd = 4.0f;
    party.Members[2].CanMove = false;
    std::vector<Place> const places = Assign(party, Rules, Open);
    CHECK_FALSE(Of(places, 2));
    Place const* const melee = Of(places, 3);
    REQUIRE(melee);
    CHECK(melee->Why == Need::Apart);
    CHECK(Between(*melee, -4.0f, 0.0f) > 5.5f);
    CHECK(Between(*melee, 0.0f, 0.0f) <= 6.0f);
}

TEST_CASE("Places: two bearers go to places apart from each other", "[botplace]")
{
    Party party = Fight();
    party.Members[2].CarriedYd = 4.0f;
    party.Members[3].CarriedYd = 4.0f;
    std::vector<Place> const places = Assign(party, Rules, Open);
    std::vector<std::pair<float, float>> at;
    for (std::size_t i = 0; i < party.Members.size(); ++i)
        at.emplace_back(Of(places, i) ? Of(places, i)->X : party.Members[i].X, Of(places, i) ? Of(places, i)->Y : party.Members[i].Y);
    for (std::size_t const bearer : { 2, 3 })
        for (std::size_t other = 0; other < at.size(); ++other)
            if (other != bearer)
                CHECK(std::hypot(at[bearer].first - at[other].first, at[bearer].second - at[other].second) > 5.5f);
}

TEST_CASE("Places: a ranged member out of the healer's reach comes back into it and keeps its target", "[botplace]")
{
    Party party = Fight();
    party.Members[4].X = -30.0f;
    party.Members[4].Y = 40.0f;
    party.Members[4].OutOfReach = true;
    std::vector<Place> const places = Assign(party, Rules, Open);
    REQUIRE(places.size() == 1);
    CHECK(places.front().Why == Need::Reach);
    CHECK(Between(places.front(), -15.0f, 0.0f) < party.HealYd);
    CHECK(Between(places.front(), 0.0f, 0.0f) <= 40.0f);
}

TEST_CASE("Places: a refused place and one no walk leads to are passed over", "[botplace]")
{
    Party party = Fight();
    party.Dangers.push_back(Ground(-5.0f, 0.0f, 3.0f));
    std::vector<Place> const first = Assign(party, Rules, Open);
    REQUIRE(Of(first, 2));
    party.Members[2].Refused.emplace_back(Of(first, 2)->X, Of(first, 2)->Y);
    std::vector<Place> const second = Assign(party, Rules, Open);
    REQUIRE(Of(second, 2));
    CHECK(Between(*Of(second, 2), Of(first, 2)->X, Of(first, 2)->Y) >= Rules.RefusedYd);
    std::vector<Place> const north = Assign(party, Rules, [](std::size_t, float, float y, float&) { return y < 0.0f; });
    if (Place const* const place = Of(north, 2))
        CHECK(place->Y < 0.0f);
    CHECK(Assign(party, Rules, [](std::size_t, float, float, float&) { return false; }).empty());
}

TEST_CASE("Places: a member at the edge of a deck gets a place on the deck, past the many places over the edge", "[botplace]")
{
    // The deck lies south of the member; every place north of it, the nearest among them, is a floor below. The others' strikes lie on its south side.
    Party party = Fight();
    party.Members[4].X = 0.0f;
    party.Members[4].Y = 0.0f;
    party.Dangers = { Ground(0.0f, 0.0f, 2.5f, 3.0f), Ground(3.0f, -5.5f, 2.5f, 3.0f), Ground(-1.0f, -6.0f, 2.5f, 3.0f), Ground(-5.0f, -3.5f, 2.5f, 3.0f) };
    auto const onDeck = [](std::size_t member, float, float y, float&) { return member != 4 || y <= 0.0f; };
    CHECK_FALSE(Of(Assign(party, Rules, onDeck), 4));       // the count of queries ends over the edge
    std::vector<Place> const places = Assign(party, Rules, onDeck, [](std::size_t member, float, float y) { return member == 4 && y > 0.0f; });
    REQUIRE(Of(places, 4));
    CHECK(Of(places, 4)->Y <= 0.0f);
    CHECK_FALSE(Of(places, 4)->Late);
    // Where nothing leads anywhere there is no place, and the queries do not grow.
    uint32 asked = 0;
    CHECK_FALSE(Of(Assign(party, Rules, [&asked](std::size_t member, float, float, float&) { asked += member == 4; return false; },
        [](std::size_t, float, float) { return true; }), 4));
    CHECK(asked == 1);
}

TEST_CASE("Places: a member another order owns stays, and one on its way to a good place gets no other", "[botplace]")
{
    Party party = Fight();
    party.Dangers.push_back(Ground(-5.0f, 0.0f, 3.0f));
    party.Members[2].Ordered = false;
    party.Members[3].HasGoal = true;
    party.Members[3].GoalX = 0.0f;
    party.Members[3].GoalY = 5.0f;
    CHECK(Assign(party, Rules, Open).empty());
}

TEST_CASE("Places: a member on its way somewhere leaves the danger along that way", "[botplace]")
{
    Party party = Fight();
    party.Members.resize(2);
    Member& healer = party.Members[1];
    party.Dangers.push_back(Ground(healer.X, healer.Y, 2.5f));
    healer.HasWay = true;
    for (float const wayY : { 30.0f, -30.0f })
    {
        healer.WayX = healer.X;
        healer.WayY = wayY;
        std::vector<Place> const places = Assign(party, Rules, Open);
        REQUIRE(Of(places, 1));
        CHECK((Of(places, 1)->Y > 0.0f) == (wayY > 0.0f));
    }
}

TEST_CASE("Places: a walk back into the healer's reach ends in it and is a real walk", "[botplace]")
{
    Party party = Fight();
    // Just out of sight, well within the distance: no two-yard step is given again and again.
    party.Members[4].X = -20.0f;
    party.Members[4].Y = 30.0f;
    party.Members[4].OutOfReach = true;
    for (Place const& place : Assign(party, Rules, Open))
        CHECK(place.WalkYd >= Rules.ReachStepYd);
    // Nothing usable in reach: no order rather than one that ends out of it.
    party.Members[4].Y = 90.0f;
    for (Place const& place : Assign(party, Rules, [&party](std::size_t, float x, float y, float&)
        { return std::hypot(x + 15.0f, y) > party.HealYd; }))
        CHECK(place.Member != 4);
}

TEST_CASE("Places: a dealer that keeps its target gets a place in its reach before one at another creature", "[botplace]")
{
    // The first melee dealer stands in a danger 4 yd from its target, another creature right behind it.
    Party party = Fight();
    party.Members[2].Pack.push_back({ -13.0f, 0.0f, 6.0f });
    party.Dangers.push_back(Ground(-3.0f, 0.0f, 4.0f));
    party.Members[2].X = -7.5f;
    std::vector<Place> places = Assign(party, Rules, Open);
    Place const* place = Of(places, 2);
    REQUIRE(place);
    CHECK(Between(*place, 0.0f, 0.0f) > 6.0f);
    party.Members[2].KeepsVictim = true;
    places = Assign(party, Rules, Open);
    place = Of(places, 2);
    REQUIRE(place);
    CHECK(Between(*place, 0.0f, 0.0f) <= 6.0f);
}

TEST_CASE("Places: a member at the edge of a strike waits there and does not run through it to its target", "[botplace]")
{
    Party party = Fight();
    // The party stands behind the area with the member's target, the member in front of it, a step outside.
    Member& member = party.Members[2];
    member.X = 40.0f;
    member.Y = 0.0f;
    member.Speed = 7.0f;
    party.Dangers.push_back(Ground(26.0f, 0.0f, 12.0f, 1.2f));
    std::vector<Place> const places = Assign(party, Rules, Open);
    Place const* const place = Of(places, 2);
    REQUIRE(place);
    // Where the walk has brought it when the area strikes lies outside, and it is on its own side.
    CHECK(place->X > 26.0f);
    CHECK(Between(*place, 26.0f, 0.0f) > 12.0f);
    CHECK(Between(*place, 40.0f, 0.0f) < 8.0f);
}

TEST_CASE("Places: no place lies where a creature nobody has pulled notices the member, and no walk leads past one", "[botplace]")
{
    Party party = Fight();
    party.Dangers.push_back(Ground(-18.0f, 3.0f, 4.0f));
    // It sleeps behind the ranged member.
    party.Sleepers.push_back({ -36.0f, 3.0f, 14.0f });
    std::vector<Place> const places = Assign(party, Rules, Open);
    Place const* const ranged = Of(places, 4);
    REQUIRE(ranged);
    CHECK_FALSE(OnSleeper(party, ranged->X, ranged->Y));
    CHECK_FALSE(CrossesSleeper(party, -18.0f, 3.0f, ranged->X, ranged->Y));
    // Ground of a patrol is no place either, but a walk over it is asked of the world.
    party.Sleepers = { { 0.0f, 0.0f, 5.0f, true } };
    CHECK(OnSleeper(party, 1.0f, 0.0f));
    CHECK_FALSE(CrossesSleeper(party, -20.0f, 0.0f, 20.0f, 0.0f));
    party.Sleepers[0].Walks = false;
    CHECK(CrossesSleeper(party, -20.0f, 0.0f, 20.0f, 0.0f));
    // A member noticed already may walk off it, not nearer.
    CHECK_FALSE(CrossesSleeper(party, -3.0f, 0.0f, -20.0f, 0.0f));
    CHECK(CrossesSleeper(party, -3.0f, 0.0f, 20.0f, 0.0f));
}

TEST_CASE("Places: a member far out of the healer's reach goes on toward its target", "[botplace]")
{
    CHECK(ReachWalkYd(112.0f, 38.0f, Rules) == 0.0f);
    CHECK(ReachWalkYd(44.0f, 38.0f, Rules) == 18.0f);
    CHECK(ReachWalkYd(30.0f, 38.0f, Rules) == Rules.ReachPastYd);     // it lost the sight of it
    CHECK(ReachWalkYd(67.0f, 38.0f, Rules) == Rules.ReachWalkMaxYd);
    // A member that dies without a heal walks farther for one.
    CHECK(ReachWalkYd(80.0f, 38.0f, Rules) == 0.0f);
    CHECK(ReachWalkYd(80.0f, 38.0f, Rules, true) == Rules.DyingWalkMaxYd);
    CHECK(ReachWalkYd(112.0f, 38.0f, Rules, true) == 0.0f);
    Party party = Fight();
    party.Members[4].X = -127.0f;
    party.Members[4].OutOfReach = true;
    CHECK_FALSE(Of(Assign(party, Rules, Open), 4));
    // A step whose walk leads round a long way is none.
    party.Members[4].X = -57.0f;
    REQUIRE(Of(Assign(party, Rules, Open), 4));
    CHECK_FALSE(Of(Assign(party, Rules, [](std::size_t, float, float, float& pathYd) { pathYd = 80.0f; return true; }), 4));
}

TEST_CASE("Places: the tank steps out of a danger toward the place of its gather", "[botplace]")
{
    // It stands 3 yd east of the pack, the danger on both.
    Party party = Fight();
    party.Dangers.push_back(Ground(3.0f, 0.0f, 4.0f));
    party.Members[0].HasHome = true;
    for (float const side : { -20.0f, 20.0f })
    {
        party.Members[0].HomeX = 3.0f;
        party.Members[0].HomeY = side;
        std::vector<Place> const places = Assign(party, Rules, Open);
        Place const* const tank = Of(places, 0);
        REQUIRE(tank);
        CHECK(tank->Y * side > 0.0f);
    }
}

TEST_CASE("Places: the party gathers on its tank before a cast holds everyone", "[botplace]")
{
    Party party = Fight();
    // Not near yet: the healer 18 yd and the ranged member 21 yd from the tank stay.
    party.MusterInSec = 6.0f;
    CHECK(Assign(party, Rules, Open).empty());

    party.MusterInSec = 3.0f;
    std::vector<Place> const places = Assign(party, Rules, Open);
    CHECK_FALSE(Of(places, 0));
    std::vector<std::pair<float, float>> at{ { 3.0f, 0.0f } };
    for (std::size_t member = 1; member < party.Members.size(); ++member)
    {
        Place const* const place = Of(places, member);
        REQUIRE(place);
        CHECK(place->Why == Need::Muster);
        CHECK(Between(*place, 3.0f, 0.0f) <= Rules.MusterYd);
        for (std::pair<float, float> const& other : at)
            CHECK(Between(*place, other.first, other.second) <= 2.0f * Rules.MusterYd);
        at.emplace_back(place->X, place->Y);
    }

    // A melee member's place keeps its target in reach.
    CHECK(Between(*Of(places, 2), 0.0f, 0.0f) <= party.Members[2].VictimReachYd);
}

TEST_CASE("Places: a danger outranks the gathering for a holding cast", "[botplace]")
{
    Party party = Fight();
    party.MusterInSec = 2.0f;
    // Lasting ground covers all but one side of the tank: no place lies in it, and each is as near the tank as it allows.
    party.Dangers.push_back(Ground(-2.0f, 0.0f, 5.0f));
    party.Dangers.back().Threatens = EVERYONE & ~1;
    party.Dangers.back().Due = party.Dangers.back().Threatens;
    for (Place const& place : Assign(party, Rules, Open))
        CHECK(Between(place, -2.0f, 0.0f) > 5.0f);

    // A member far from the fight, one that is held and one whose movement another order owns are left out.
    party = Fight();
    party.MusterInSec = 2.0f;
    party.Members[4].X = -60.0f;
    party.Members[3].CanMove = false;
    party.Members[1].Ordered = false;
    std::vector<Place> const places = Assign(party, Rules, Open);
    CHECK_FALSE(Of(places, 4));
    CHECK_FALSE(Of(places, 3));
    CHECK_FALSE(Of(places, 1));
    CHECK(Of(places, 2));
}

TEST_CASE("Places: the party stands on the healer's side of a caster that throws everyone away", "[botplace]")
{
    Party party = Fight();
    party.Members[1] = At(Role::Healer, -8.0f, 0.0f);
    party.Members[4] = At(Role::Ranged, 4.0f, -18.0f);
    party.Members[4].HasVictim = true;
    party.Members[4].VictimReachYd = 40.0f;
    party.Members[0].HasHome = true;
    party.Members[0].HomeX = 3.0f;
    CHECK(Assign(party, Rules, Open).empty());      // no throw is cast

    party.Thrown = { 0.0f, 0.0f, 20.7f, 3.0f };
    CHECK(LandedApartYd(party.Thrown, 3.0f, 0.0f, -8.0f, 0.0f) > 52.0f);
    CHECK(LandedApartYd(party.Thrown, -5.0f, 0.0f, -8.0f, 0.0f) < 3.1f);
    std::vector<Place> const places = Assign(party, Rules, Open);
    CHECK_FALSE(Of(places, 1));     // the healer stays
    CHECK_FALSE(Of(places, 2));     // on its side already
    CHECK_FALSE(Of(places, 3));
    for (std::size_t const member : { 0, 4 })
    {
        Place const* const place = Of(places, member);
        REQUIRE(place);
        CHECK(place->Why == Need::Muster);
        CHECK(LandedApartYd(party.Thrown, place->X, place->Y, -8.0f, 0.0f) <= Rules.ThrowApartYd);
        CHECK(place->WalkYd <= 3.0f * party.Members[member].Speed);
        CHECK(Between(*place, 0.0f, 0.0f) >= Rules.ThrowCentreYd);
    }
    // The tank keeps its target in reach.
    CHECK(Between(*Of(places, 0), 0.0f, 0.0f) <= party.Members[0].VictimReachYd);

    // One on its way to a circle goes on there; without a healer nobody gathers.
    party.Members[4].Sent = true;
    CHECK_FALSE(Of(Assign(party, Rules, Open), 4));
    party.Members.erase(party.Members.begin() + 1);
    CHECK(Assign(party, Rules, Open).empty());
}

TEST_CASE("Places: before an arc that may go at anyone each member stands where it can walk out of it", "[botplace]")
{
    Arc const arc = { 0.0f, 0.0f, float(M_PI) / 3.0f, 4.0f, 3.0f };
    float const nearYd = ArcNearYd(arc, 7.0f, Rules);
    // From its middle line at that distance the walk past the edge and the time to see it take the cast's four seconds.
    CHECK(std::fabs((nearYd * std::sin(arc.HalfRad) + Rules.ClearYd) / 7.0f + Rules.ArcSpareSec - arc.CastSec) < 0.01f);
    CHECK(ArcNearYd({ 0.0f, 0.0f, float(M_PI), 4.0f, 3.0f }, 7.0f, Rules) < nearYd);
    CHECK(ArcNearYd({ 0.0f, 0.0f, float(M_PI) / 3.0f, 1.0f, 3.0f }, 7.0f, Rules) == 0.0f);

    Party party = Fight();
    party.Members[1] = At(Role::Healer, -33.0f, 4.0f);
    CHECK(Assign(party, Rules, Open).empty());      // no arc comes

    party.Coming = arc;
    std::vector<Place> places = Assign(party, Rules, Open);
    REQUIRE(places.size() == 1);
    REQUIRE(Of(places, 1));
    CHECK(places[0].Why == Need::Near);
    CHECK(Between(places[0], 0.0f, 0.0f) <= nearYd);
    CHECK(places[0].WalkYd <= std::hypot(33.0f, 4.0f) - nearYd + 2.0f);

    // Two yards too far: the walk begins when it has to, not before.
    party.Members[1] = At(Role::Healer, -nearYd - 2.0f, 0.0f);
    CHECK(Assign(party, Rules, Open).empty());
    party.Coming.BeginSec = 2.6f;
    CHECK(Of(Assign(party, Rules, Open), 1));

    // One on its way to a circle goes on there, and the tank walks to the caster by itself.
    party.Members[1].Sent = true;
    party.Members[0] = At(Role::Tank, 30.0f, 0.0f);
    CHECK(Assign(party, Rules, Open).empty());
}

TEST_CASE("Places: a bearer keeps to its healer's side of a cloud no cast crosses", "[botplace]")
{
    Party party;
    party.Clouds.push_back({ 0.0f, 0.0f, 10.0f });
    CHECK(Clouded(party, 0.0f, 7.0f, 0.0f, 12.0f));
    CHECK_FALSE(Clouded(party, 0.0f, 7.0f, 0.0f, -7.0f));
    CHECK_FALSE(Clouded(party, 0.0f, 17.0f, 0.0f, -17.0f));

    // All stand in the cloud's north, the bearer among them: the short way out leads over its edge.
    party.Members = { At(Role::Tank, 0.0f, 7.0f), At(Role::Healer, 1.0f, 6.0f), At(Role::Ranged, 0.5f, 7.5f) };
    party.Members[2].CarriedYd = 4.0f;
    std::vector<Place> const places = Assign(party, Rules, Open);
    Place const* const bearer = Of(places, 2);
    REQUIRE(bearer);
    CHECK(bearer->Why == Need::Carried);
    CHECK(Between(*bearer, 1.0f, 6.0f) > 4.0f);
    CHECK_FALSE(Clouded(party, bearer->X, bearer->Y, 1.0f, 6.0f));
    party.Clouds.clear();
    std::vector<Place> const open = Assign(party, Rules, Open);
    REQUIRE(Of(open, 2));
    CHECK(Between(*Of(open, 2), 0.0f, 0.0f) > 10.0f);
}

TEST_CASE("Places: a healer outside the cloud its tank stands in steps over the edge", "[botplace]")
{
    Party party;
    party.Clouds.push_back({ 0.0f, 0.0f, 10.0f });
    party.Members = { At(Role::Tank, 0.0f, 7.0f), At(Role::Healer, 0.0f, 13.0f), At(Role::Ranged, 1.0f, 5.0f) };
    CHECK_FALSE(Of(Assign(party, Rules, Open), 1));
    party.Members[1].OutOfReach = true;
    std::vector<Place> const places = Assign(party, Rules, Open);
    Place const* const healer = Of(places, 1);
    REQUIRE(healer);
    CHECK(healer->Why == Need::Reach);
    CHECK_FALSE(Clouded(party, healer->X, healer->Y, 0.0f, 7.0f));
    // On the same side it stays.
    party.Members[1].Y = 9.0f;
    CHECK_FALSE(Of(Assign(party, Rules, Open), 1));
}

TEST_CASE("BotPlacePlan: a member on an errand is not called back into the healer's reach", "[bots][placeplan]")
{
    CHECK(CountsUnreached(Role::Ranged, false, true, false));
    CHECK_FALSE(CountsUnreached(Role::Ranged, false, true, true));
    CHECK_FALSE(CountsUnreached(Role::Ranged, false, false, false));
    CHECK_FALSE(CountsUnreached(Role::Melee, false, true, false));
    // One that dies without a heal goes whatever it strikes or does; the tank has its pack.
    CHECK(CountsUnreached(Role::Melee, false, true, false, true));
    CHECK(CountsUnreached(Role::Ranged, false, true, true, true));
    CHECK_FALSE(CountsUnreached(Role::Melee, false, false, false, true));
    CHECK_FALSE(CountsUnreached(Role::Tank, false, true, false, true));
    // The healer follows the tank it does not reach.
    CHECK(CountsUnreached(Role::Healer, true, false, true));
}

TEST_CASE("Place plan: a place is planned anew for a member that has gone off since", "[BotPlacePlan]")
{
    CHECK_FALSE(BotPlacePlan::Strayed(9.0f, 9.0f));
    CHECK_FALSE(BotPlacePlan::Strayed(9.0f, 3.0f));     // on its way
    CHECK(BotPlacePlan::Strayed(2.0f, 11.6f));          // across the area from where it was planned
}
