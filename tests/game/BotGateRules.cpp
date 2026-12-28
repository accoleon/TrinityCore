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
#include "BotGateRules.h"
#include "BotTravelMgr.h"

using namespace BotGateRules;

namespace
{
    /// \a sites with every way clear for \a helpers.
    std::vector<Site> Open(std::vector<Site> sites, std::size_t helpers)
    {
        for (Site& site : sites)
            site.Clear.assign(helpers, true);
        return sites;
    }
}

TEST_CASE("BotGateRules: an errand needs a clear way and a short detour", "[bots][gate]")
{
    std::vector<Helper> const one = { { 0, 0, 0 } };
    std::vector<Site> sites = Open({ { 10, 0, Part::Gathers, {} }, { 60, 0, Part::Gathers, {} } }, 1);
    sites[0].Clear[0] = false;
    std::vector<Errand> const errands = ShareOut(one, sites, 100, 0, 6, 6, 0);
    REQUIRE(errands.size() == 1);
    REQUIRE(errands[0].Site == 1);
    REQUIRE(ShareOut(one, { { 60, 0, Part::Gathers, { false } } }, 100, 0, 6, 6, 0).empty());

    // The +24 reference's Berry Bush lies 18 yd off the way from the arrival to the first gather; the next one does not.
    Site const berries{ 4297.0f, -4982.3f, Part::Gathers, { true } };
    Site const far{ 4166.2f, -4972.0f, Part::Gathers, { true } };
    std::vector<Helper> const arrival = { { 4349.8f, -4951.1f, 0 } };
    REQUIRE(ShareOut(arrival, { berries }, 4303.0f, -5033.0f, 6, 0, 40).size() == 1);
    REQUIRE(ShareOut(arrival, { far }, 4303.0f, -5033.0f, 6, 0, 40).empty());
    REQUIRE(ShareOut(arrival, { far }, 4303.0f, -5033.0f, 6, 0, 0).size() == 1);
}

TEST_CASE("BotGateRules: the spawns on the way to the rally point come first", "[bots][gate]")
{
    // The end of the second gather, the urns the rally point: the two Barrels of Apples beside the party, then the spawns
    // towards the urns; the Berry Bushes behind the party are left when five are wanted.
    std::vector<Site> const sites = Open({ { 4297.0f, -4982.3f, Part::Gathers, {} }, { 4166.2f, -4972.0f, Part::Gathers, {} },
        { 4309.0f, -5178.6f, Part::Gathers, {} }, { 4115.5f, -5127.0f, Part::Gathers, {} }, { 4124.0f, -5115.1f, Part::Gathers, {} },
        { 4219.1f, -5087.8f, Part::Gathers, {} }, { 4248.1f, -5169.5f, Part::Gathers, {} } }, 5);
    std::vector<Helper> const party(5, Helper{ 4130.0f, -5120.0f, 0 });
    std::vector<bool> taken(sites.size());
    for (Errand const& errand : ShareOut(party, sites, 4251.0f, -5217.6f, 5, 0, 0))
        taken[errand.Site] = true;
    REQUIRE(taken == std::vector<bool>{ false, false, true, true, true, true, true });
}

TEST_CASE("BotGateRules: a guarded spawn has the longer way, but not from a gather that is drawn", "[bots][gate]")
{
    REQUIRE(DetourBound(false, true, false, 40.0f, 120.0f, 90.0f) == 120.0f);
    REQUIRE(DetourBound(false, false, false, 40.0f, 120.0f, 90.0f) == 40.0f);
    REQUIRE(DetourBound(true, true, false, 40.0f, 120.0f, 90.0f) == 40.0f);
    REQUIRE(DetourBound(true, false, false, 40.0f, 120.0f, 90.0f) == 40.0f);

    // At the pyre nothing is drawn yet and the rally point is the puller: the way to a guarded bush and back is taken.
    Site bush{ 4297.0f, -4982.3f, Part::Gathers, { true } };
    bush.MaxDetourYd = DetourBound(false, false, false, 40.0f, 120.0f, 90.0f);
    REQUIRE(ShareOut({ { 4341.0f, -4941.0f } }, { bush }, 4339.5f, -4942.7f, 6, 0, 40.0f).empty());
    bush.MaxDetourYd = DetourBound(false, true, false, 40.0f, 120.0f, 90.0f);
    REQUIRE(ShareOut({ { 4341.0f, -4941.0f } }, { bush }, 4339.5f, -4942.7f, 6, 0, 40.0f).size() == 1);

    // From the first gather's stand nobody walks the 51 yd to the bush; a member still on its way from the pyre takes it.
    bush.MaxDetourYd = DetourBound(true, true, false, 40.0f, 120.0f, 90.0f);
    REQUIRE(ShareOut({ { 4303.0f, -5033.0f } }, { bush }, 4303.0f, -5033.0f, 6, 0, 40.0f).empty());
    REQUIRE(ShareOut({ { 4341.0f, -4941.0f } }, { bush }, 4303.0f, -5033.0f, 6, 0, 40.0f).size() == 1);
}

TEST_CASE("BotTravelMgr: a hop uses its own object, not the like one beside the bot", "[bots][gate][travel]")
{
    using Mgr = BotTravelMgr;
    std::size_t const none = 1;
    // Beside the used Barrel of Apples 11000453, sent to 11000492 194 yd away: the search round the bot finds only the used one.
    std::vector<Mgr::HopObject> const beside = { { 11000453, 195.7f } };
    REQUIRE(Mgr::PickHopObject(beside, 11000492, 188.0f, 100.0f, false) == none);
    REQUIRE(Mgr::PickHopObject(beside, 0, 188.0f, 100.0f, false) == none);
    // At the two barrels each click has its own.
    std::vector<Mgr::HopObject> const pair = { { 11000469, 14.6f }, { 11000492, 0.0f } };
    REQUIRE(Mgr::PickHopObject(pair, 11000492, 5.0f, 100.0f, true) == 1);
    REQUIRE(Mgr::PickHopObject(pair, 11000469, 5.0f, 100.0f, true) == 0);
    REQUIRE(Mgr::PickHopObject(pair, 0, 5.0f, 100.0f, true) == 1);
    // An unnamed object 69 yd off its source, the bot between them: one nearer the source may be out of the search's reach.
    std::vector<Mgr::HopObject> const portals = { { 7, 69.0f } };
    REQUIRE(Mgr::PickHopObject(portals, 0, 90.0f, 100.0f, false) == none);
    REQUIRE(Mgr::PickHopObject(portals, 0, 30.0f, 100.0f, false) == 0);
    REQUIRE(Mgr::PickHopObject(portals, 0, 45.0f, 100.0f, true) == 0);
    REQUIRE(Mgr::PickHopObject({}, 0, 0.0f, 100.0f, true) == 0);
}

TEST_CASE("BotGateRules: a spawn is due where the party fought last until a place ahead is nearer", "[bots][gate]")
{
    struct Place { float X, Y; };
    Place const first{ 4334.0f, -5149.0f }, second{ 4165.0f, -5157.0f };
    // The barrels of the first stand, and the barrel and the salmon of the second.
    REQUIRE(DueHere(4348.3f, -5170.3f, first, { second }));
    REQUIRE(DueHere(4309.0f, -5178.6f, first, { second }));
    REQUIRE_FALSE(DueHere(4115.5f, -5127.0f, first, { second }));
    REQUIRE_FALSE(DueHere(4219.1f, -5087.8f, first, { second }));
    REQUIRE(DueHere(4115.5f, -5127.0f, second, std::vector<Place>()));

    // It keeps the way it has between two pulls while the next gather is drawn.
    REQUIRE(DetourBound(true, false, false, 40.0f, 120.0f, 90.0f, true) == 90.0f);
    REQUIRE(DetourBound(true, false, false, 40.0f, 120.0f, 90.0f, false) == 40.0f);
}

TEST_CASE("BotGateRules: a spawn beside a creature nobody pulls is clicked from the far side, out of its reach", "[bots][gate]")
{
    // The Salmon Pool beside a Spirit of Hunger: 15 yd to the south the Spirit does not notice the member, elsewhere round the pool it does.
    std::vector<BotDungeonRoute::Threat> const spirit{ { 4249.0f, -5166.0f, 17.5f, 1 } };
    std::vector<std::pair<float, float>> const places = StandsApart(4248.1f, -5169.5f, 15.0f, spirit);
    REQUIRE_FALSE(places.empty());
    REQUIRE(places.size() < 12);
    REQUIRE(std::abs(places.front().first - 4246.0f) < 3.0f);
    REQUIRE(places.front().second < -5183.0f);
    for (auto const& [x, y] : places)
        REQUIRE(std::hypot(x - 4249.0f, y + 5166.0f) > 17.5f);
    // A click that reaches 7 yd has no such place, and a spawn no creature reaches needs none.
    REQUIRE(StandsApart(4248.1f, -5169.5f, 7.0f, spirit).empty());
    REQUIRE(StandsApart(4219.1f, -5087.8f, 15.0f, spirit).empty());
    REQUIRE(StandsApart(4219.1f, -5087.8f, 15.0f, {}).empty());
}

TEST_CASE("Gate rules: an opened pack is not struck while the gate lacks what only peace gives", "[botgate]")
{
    using BotGateRules::WantsPeace;
    CHECK(WantsPeace(1, 1, 0));         // the last offering is a Salmon Pool's
    CHECK_FALSE(WantsPeace(1, 1, 1));   // a Barrel of Apples gives it in the fight
    CHECK(WantsPeace(2, 1, 1));
    CHECK_FALSE(WantsPeace(1, 0, 0));   // no pool is left to wait for
    CHECK_FALSE(WantsPeace(0, 2, 0));   // every use wanted is given
}

TEST_CASE("Gate rules: a member gathers by the way the floor leads while the gate leads", "[botgate]")
{
    CHECK(GathersOverFloor(true, false, Part::Gathers, true));
    CHECK(GathersOverFloor(true, false, Part::Gathers, false));
    CHECK(GathersOverFloor(true, true, Part::Gathers, true));
    CHECK_FALSE(GathersOverFloor(true, true, Part::Gathers, false));
    CHECK_FALSE(GathersOverFloor(false, false, Part::Gathers, true));
    CHECK_FALSE(GathersOverFloor(true, false, Part::Spends, false));
}
