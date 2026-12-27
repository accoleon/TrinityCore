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

#include "MotionMaster.h"
#include "MovementGenerator.h"
#include "Player.h"
#include "BotAI.h"
#include "tc_catch2.h"
#include "BotGateRules.h"
#include "BotTravelMgr.h"

using namespace BotGateRules;

TEST_CASE("BotGateRules: a gate is given up, reached or short", "[bots][gate]")
{
    REQUIRE(StandOf(false, 0, 1) == Stand::Short);
    REQUIRE(StandOf(false, 1, 1) == Stand::Reached);
    REQUIRE(StandOf(false, 2, 1) == Stand::Reached);
    // A gate given up writes no done row when its world state is reached later.
    REQUIRE(StandOf(true, 1, 1) == Stand::GivenUp);
}

TEST_CASE("BotGateRules: a gap between two evaluations moves the clocks and drops an old choice", "[bots][gate]")
{
    auto const gap = [](uint32 ms, bool chosen, bool settled) { return GapStepOf(ms, 2000, 15000, chosen, settled); };
    REQUIRE_FALSE(gap(1999, true, true).Shift);
    REQUIRE(gap(2000, true, true).Shift);
    REQUIRE_FALSE(gap(14999, true, true).Repick);
    REQUIRE(gap(15000, true, true).Repick);
    // No choice to drop, or the last use still settles.
    REQUIRE_FALSE(gap(15000, false, true).Repick);
    REQUIRE_FALSE(gap(15000, true, false).Repick);
    REQUIRE(gap(15000, true, false).Shift);
}

TEST_CASE("BotGateRules: the stall clock restarts on a gain and gives the spawn up at its bound", "[bots][gate]")
{
    REQUIRE(StallOf(false, true, 50.0f, 20.0f, 200000, 120000) == Stall::Restart);
    REQUIRE(StallOf(true, false, 50.0f, 20.0f, 200000, 120000) == Stall::Restart);
    REQUIRE(StallOf(true, true, 18.9f, 20.0f, 119999, 120000) == Stall::Restart);
    // Less than a yard is no gain.
    REQUIRE(StallOf(true, true, 19.0f, 20.0f, 119999, 120000) == Stall::Waits);
    REQUIRE(StallOf(true, true, 19.0f, 20.0f, 120000, 120000) == Stall::GiveUp);
}

TEST_CASE("BotGateRules: the nearest member uses the spawn, the puller a held one last", "[bots][gate]")
{
    std::vector<Candidate> const party = { { 2.0f, true, false }, { 5.0f, false, false }, { 4.0f, false, false }, { 4.0f, false, false } };
    REQUIRE(PickUser(party, false) == 0);
    REQUIRE(PickUser(party, true) == 2);
    REQUIRE(PickUser({}, false) == 0);
    REQUIRE(PickUser({}, true) == 0);

    // A member on its way: the next free member is asked, and with none the puller waits for the walker.
    REQUIRE(PickUser({ { 2.0f, true, false }, { 4.0f, false, true }, { 9.0f, false, false } }, true) == 2);
    REQUIRE(PickUser({ { 2.0f, true, false }, { 4.0f, false, true } }, true) == 2);
    // Nobody else can: the puller takes it, unless it walks to it already.
    REQUIRE(PickUser({ { 2.0f, true, false } }, true) == 0);
    REQUIRE(PickUser({ { 2.0f, true, true } }, true) == 1);
    // A click is one member's: who walked to an earlier held use does not matter.
    REQUIRE(PickUser({ { 2.0f, true, false }, { 1.0f, false, true } }, false) == 1);
}

TEST_CASE("BotGateRules: a spawn is given up on a lasting refusal or its last try", "[bots][gate]")
{
    REQUIRE_FALSE(GivesUpSpawn(false, 4, 5));
    REQUIRE(GivesUpSpawn(false, 5, 5));
    REQUIRE(GivesUpSpawn(true, 1, 5));
}

TEST_CASE("BotGateRules: an executed use lands on its effect and is missed without one", "[bots][gate]")
{
    REQUIRE(UseEndOf(false, false, 3499, 3500) == UseEnd::Open);
    REQUIRE(UseEndOf(true, false, 500, 3500) == UseEnd::Landed);
    REQUIRE(UseEndOf(false, false, 3500, 3500) == UseEnd::Missed);
    // A held use stays open for its channel.
    REQUIRE(UseEndOf(true, true, 60000, 3500) == UseEnd::Open);
}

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

TEST_CASE("BotGateRules: no more spawns are given out than the gate needs", "[bots][gate]")
{
    REQUIRE(SpawnsWanted(Part::Gathers, 0, 6, 0, 0) == 6);
    REQUIRE(SpawnsWanted(Part::Gathers, 2, 6, 0, 3) == 1);
    REQUIRE(SpawnsWanted(Part::Gathers, 2, 6, 0, 4) == 0);
    REQUIRE(SpawnsWanted(Part::Gathers, 6, 6, 0, 1) == 0);
    // A spending use needs something gathered and not spent.
    REQUIRE(SpawnsWanted(Part::Spends, 0, 6, 0, 0) == 0);
    REQUIRE(SpawnsWanted(Part::Spends, 4, 6, 1, 1) == 2);
    REQUIRE(SpawnsWanted(Part::Spends, 6, 6, 6, 0) == 0);
    REQUIRE(SpawnsWanted(Part::Spends, 9, 6, 0, 0) == 6);
    // A use without a stage is the puller's alone.
    REQUIRE(SpawnsWanted(Part::Any, 0, 0, 0, 0) == 1);
}

TEST_CASE("BotGateRules: the puller's own use that has not begun does not take its spawn", "[bots][gate]")
{
    CHECK_FALSE(TakesSpawn(false, false));
    CHECK(TakesSpawn(false, true));
    CHECK(TakesSpawn(true, false));
    // A refused use of the last spawn that is wanted leaves it wanted.
    CHECK(SpawnsWanted(Part::Gathers, 5, 6, 0, TakesSpawn(false, false) ? 1 : 0) == 1);
    CHECK(RefusalRow(false, 0, 10000));
    CHECK_FALSE(RefusalRow(true, 500, 10000));
    CHECK(RefusalRow(true, 10000, 10000));
}

TEST_CASE("BotGateRules: who may hold a use of its own", "[bots][gate]")
{
    MemberState free;
    REQUIRE(LossOf(free) == Loss::None);
    MemberState state = free;
    state.RealPlayer = true;
    REQUIRE(LossOf(state) == Loss::NotOrdered);
    state = free;
    state.Alive = false;
    REQUIRE(LossOf(state) == Loss::Dead);
    state = free;
    state.Fighting = true;
    REQUIRE(LossOf(state) == Loss::Fighting);
    state = free;
    state.Controlled = true;
    REQUIRE(LossOf(state) == Loss::Controlled);
    state = free;
    state.Busy = true;
    REQUIRE(LossOf(state) == Loss::Busy);
}

TEST_CASE("BotGateRules: two members never get the same spawn, the healer comes last", "[bots][gate]")
{
    std::vector<Helper> const party = { { 0, 0, 2 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 1 } };
    std::vector<Site> const sites = Open({ { 10, 0, Part::Gathers, {} }, { 20, 0, Part::Gathers, {} }, { 30, 0, Part::Gathers, {} } }, 4);
    std::vector<Errand> const errands = ShareOut(party, sites, 100, 0, 6, 0, 0);
    REQUIRE(errands.size() == 3);
    std::vector<int> helpers(4), taken(3);
    for (Errand const& errand : errands)
    {
        ++helpers[errand.Helper];
        ++taken[errand.Site];
    }
    REQUIRE(taken == std::vector<int>{ 1, 1, 1 });
    REQUIRE(helpers == std::vector<int>{ 0, 1, 1, 1 });
    // Two are enough: two go.
    REQUIRE(ShareOut(party, sites, 100, 0, 2, 0, 0).size() == 2);
    REQUIRE(ShareOut(party, sites, 100, 0, 0, 6, 0).empty());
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

TEST_CASE("BotGateRules: an errand's bound follows its walk", "[bots][gate]")
{
    REQUIRE(ErrandBoundMs(70.0f, 7.0f, 15000) == 35000);
    REQUIRE(ErrandBoundMs(0.0f, 0.0f, 15000) == 15000);
}

TEST_CASE("BotGateRules: the gate leads the walk once no pull of the route is left before its boss", "[bots][gate]")
{
    REQUIRE(GateLeads(true, 0));
    REQUIRE_FALSE(GateLeads(true, 1));
    REQUIRE_FALSE(GateLeads(false, 0));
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

TEST_CASE("BotGateRules: between two pulls a spawn passed by is fetched over a longer way", "[bots][gate]")
{
    REQUIRE(DetourBound(false, false, true, 40.0f, 120.0f, 90.0f) == 90.0f);
    REQUIRE(DetourBound(false, true, true, 40.0f, 120.0f, 90.0f) == 120.0f);
    // The member is due at the stand of a gather that is drawn.
    REQUIRE(DetourBound(true, false, true, 40.0f, 120.0f, 90.0f) == 40.0f);

    // A party that stands 43 yd from a spawn: the way there and back.
    Site barrel{ 43.0f, 0.0f, Part::Gathers, { true } };
    barrel.MaxDetourYd = DetourBound(false, false, true, 40.0f, 120.0f, 90.0f);
    REQUIRE(ShareOut({ { 0.0f, 0.0f } }, { barrel }, 0.0f, 0.0f, 1, 0, 40.0f).size() == 1);
    barrel.X = 60.0f;
    REQUIRE(ShareOut({ { 0.0f, 0.0f } }, { barrel }, 0.0f, 0.0f, 1, 0, 40.0f).empty());
}

TEST_CASE("BotGateRules: while a gather is drawn no member goes to a spawn beyond the healer's reach of the puller's way", "[bots][gate]")
{
    REQUIRE(InDrawReach(36.0f, false));
    REQUIRE_FALSE(InDrawReach(46.0f, false));
    // The spawns of the place the party leaves are fetched all the same.
    REQUIRE(InDrawReach(66.0f, true));
}

TEST_CASE("BotGateRules: the puller leaves its spawn to a member that is there sooner", "[bots][gate]")
{
    REQUIRE(LeavesToMember(60.0f, 10.0f, 16.0f));
    REQUIRE(LeavesToMember(26.0f, 10.0f, 16.0f));
    REQUIRE_FALSE(LeavesToMember(25.0f, 10.0f, 16.0f));
    REQUIRE_FALSE(LeavesToMember(10.0f, 60.0f, 16.0f));
}

TEST_CASE("BotGateRules: a member on its way to a use turns back when its party fights the route's pull", "[bots][gate]")
{
    // Drawn: a spawn beside the way to the stand is still used, one 172 yd off it is not.
    REQUIRE_FALSE(TurnsBack(true, false, 12.0f, 40.0f, 60.0f, 8.0f));
    REQUIRE_FALSE(TurnsBack(true, true, 12.0f, 40.0f, 60.0f, 8.0f));
    REQUIRE(TurnsBack(true, false, 172.0f, 40.0f, 200.0f, 8.0f));
    // Fought: only a member at its spawn finishes.
    REQUIRE(TurnsBack(false, true, 12.0f, 40.0f, 60.0f, 8.0f));
    REQUIRE_FALSE(TurnsBack(false, true, 172.0f, 40.0f, 6.0f, 8.0f));
    // Neither: the errand goes on.
    REQUIRE_FALSE(TurnsBack(false, false, 172.0f, 40.0f, 200.0f, 8.0f));
}

TEST_CASE("BotGateRules: the carried pack is gathered once the uses left need it drawn", "[bots][gate]")
{
    REQUIRE_FALSE(GathersPack(2, 1, 1));    // a clear spawn is used first
    REQUIRE_FALSE(GathersPack(2, 0, 1));    // the pack covers one of the two still wanted: the other needs its own fight
    REQUIRE(GathersPack(1, 0, 1));
    REQUIRE(GathersPack(2, 0, 2));
    REQUIRE(GathersPack(0, 1, 0));          // only the spending uses are left
    REQUIRE_FALSE(GathersPack(1, 0, 0));
}

TEST_CASE("BotGateRules: the puller gathers before it spends and leaves the carried pack's spawn to its gather", "[bots][gate]")
{
    uint8 const gather = PickRank(Part::Gathers, Wakes::Nothing), fight = PickRank(Part::Gathers, Wakes::OffRoute),
        spend = PickRank(Part::Spends, Wakes::Nothing), carried = PickRank(Part::Gathers, Wakes::Carried);
    REQUIRE(gather == fight);
    REQUIRE(fight < spend);
    REQUIRE(spend < carried);
    REQUIRE(PickRank(Part::Any, Wakes::Nothing) < PickRank(Part::Any, Wakes::OffRoute));

    // An urn, the barrel in the carried pack, the pool beside a creature off the route.
    REQUIRE(LowestRanked({ spend, carried, fight }) == std::vector<std::size_t>{ 2 });
    REQUIRE(LowestRanked({ spend, carried, spend }) == std::vector<std::size_t>{ 0, 2 });
    REQUIRE(LowestRanked({ carried, carried }) == std::vector<std::size_t>{ 0, 1 });
    REQUIRE(LowestRanked({}).empty());
}

TEST_CASE("BotGateRules: the quickest trip wins over the free spawn far away", "[bots][gate]")
{
    // A barrel 48 yd away behind three guards, a bush 200 yd away with two fights on its way, a bush as far with none.
    Trip const barrel{ 100.0f, 45.0 }, farFought{ 440.0f, 80.0 }, farFree{ 300.0f, 0.0 };
    REQUIRE(Quickest({ farFought, barrel }, 7.0) == 1);
    REQUIRE(Quickest({ barrel, farFree }, 7.0) == 1);
    REQUIRE(Quickest({ barrel, barrel }, 7.0) == 0);
    REQUIRE(Quickest({}, 7.0) == 0);
}

TEST_CASE("BotGateRules: creatures near one another are one fight", "[bots][gate]")
{
    struct Place { float X, Y; };
    std::vector<Place> const places{ { 0, 0 }, { 100, 0 }, { 24, 0 }, { 12, 0 } };
    REQUIRE(Fights(places, 15.0f) == std::vector<std::vector<std::size_t>>{ { 0, 3, 2 }, { 1 } });
    REQUIRE(Fights(std::vector<Place>{}, 15.0f).empty());
}

TEST_CASE("BotGateRules: the spending uses wait for a fight the gathering ones need", "[bots][gate]")
{
    REQUIRE(FightAhead(4, 2, 1));           // two barrels are free, the carried pack frees one, one more is guarded
    REQUIRE_FALSE(FightAhead(2, 1, 1));
    REQUIRE_FALSE(FightAhead(0, 0, 0));
    REQUIRE(FightAhead(1, 0, 0));
}

TEST_CASE("BotGateRules: a member nothing attacks is free while the puller holds the carried pack", "[bots][gate]")
{
    REQUIRE(FreeInFight(false, false, false));
    REQUIRE_FALSE(FreeInFight(true, false, false));
    REQUIRE(FreeInFight(true, true, false));
    REQUIRE_FALSE(FreeInFight(true, true, true));
    // A sessile caster that turns to a member on its way stays behind; one that runs after it is fought first.
    REQUIRE_FALSE(HoldsUser(true, true));
    REQUIRE(HoldsUser(true, false));
    REQUIRE_FALSE(HoldsUser(false, false));
}

TEST_CASE("BotGateRules: a spawn given up is open again later, each time later", "[bots][gate]")
{
    REQUIRE(AsideMs(1, 30000, 180000) == 30000);
    REQUIRE(AsideMs(2, 30000, 180000) == 60000);
    REQUIRE(AsideMs(6, 30000, 180000) == 180000);
    REQUIRE(AsideMs(4000000000u, 30000, 180000) == 180000);
}

TEST_CASE("BotGateRules: a gate fails only when no unused spawn is left", "[bots][gate]")
{
    REQUIRE(OutOf(60000, 60000, 0) == Out::Waits);
    REQUIRE(OutOf(60000, 60000, 3) == Out::Waits);
    REQUIRE(OutOf(60001, 60000, 2) == Out::Again);      // two barrels given up, nobody used them
    REQUIRE(OutOf(60001, 60000, 0) == Out::Fails);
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

TEST_CASE("BotGateRules: threats with a shorter reach", "[bots][gate]")
{
    struct Reach { float Radius; };
    std::vector<Reach> const shorter = Without(std::vector<Reach>{ { 25.0f }, { 3.0f } }, 5.0f);
    REQUIRE(shorter[0].Radius == 20.0f);
    REQUIRE(shorter[1].Radius == 0.0f);
}

TEST_CASE("BotGateRules: a use that calls a creature waits for a fight it fits", "[bots][gate]")
{
    REQUIRE(CallsNow(false, false, false));
    REQUIRE(CallsNow(true, false, true));
    REQUIRE_FALSE(CallsNow(true, false, false));
    REQUIRE(CallsNow(true, true, false));
    REQUIRE(CalledArriveSec(35.0, 3.0, 35.0, 7.0) == 13.0);
    REQUIRE(CalledArriveSec(0.0, 3.0, 0.0, 0.0) == 3.0);
}

TEST_CASE("BotGateRules: a guard is held before the use, else fought when the party lives through it", "[bots][gate]")
{
    // No guard up, or its control stands: the use.
    REQUIRE(GuardStepOf(false, false, true, false, false) == GuardStep::Use);
    REQUIRE(GuardStepOf(true, true, false, false, false) == GuardStep::Use);
    REQUIRE(GuardStepOf(true, false, true, false, false) == GuardStep::Hold);
    // Nobody can hold it: as a use that calls a creature.
    REQUIRE(GuardStepOf(true, false, false, false, true) == GuardStep::Fight);
    REQUIRE(GuardStepOf(true, false, false, true, false) == GuardStep::Fight);
    REQUIRE(GuardStepOf(true, false, false, false, false) == GuardStep::Wait);
    // Beside the bush: the use and the way out; from 21 yd off, the walk too.
    REQUIRE(GuardHoldMs(0.0f, 7.0f, 3000, 5000) == 8000);
    REQUIRE(GuardHoldMs(21.0f, 7.0f, 3000, 5000) == 11000);
}

TEST_CASE("A soaker's claim refuses every chase and move of the run, a kick excepted", "[Bots]")
{
    for (MoveOwner asker : { MoveOwner::Run, MoveOwner::Assist, MoveOwner::FaceHold, MoveOwner::Stand, MoveOwner::Follow, MoveOwner::Hazard })
        CHECK(MoveOwnerRefuses(MoveOwner::Soak, asker));
    CHECK_FALSE(MoveOwnerRefuses(MoveOwner::Soak, MoveOwner::Kick));
    CHECK_FALSE(MoveOwnerRefuses(MoveOwner::Soak, MoveOwner::Liquid));
    CHECK_FALSE(MoveOwnerRefuses(MoveOwner::Arena, MoveOwner::Run));
    CHECK_FALSE(MoveOwnerRefuses(MoveOwner::Hazard, MoveOwner::Assist));
}

TEST_CASE("The walk to a caster to kick is not turned back by the run's own moves", "[Bots]")
{
    CHECK(MoveOwnerRefuses(MoveOwner::Kick, MoveOwner::Run));
    CHECK(MoveOwnerRefuses(MoveOwner::Kick, MoveOwner::Assist));
    CHECK_FALSE(MoveOwnerRefuses(MoveOwner::Kick, MoveOwner::Hazard));
    CHECK_FALSE(MoveOwnerRefuses(MoveOwner::Kick, MoveOwner::Way));
}

TEST_CASE("BotGateRules: of two trips that take about as long the one that wakes less wins", "[bots][gate]")
{
    // The spawn beside a creature off the route and the one a few yards farther that wakes less.
    Trip const beside{ 113.0f, 46.0, 118 }, farther{ 144.0f, 48.0, 43 };
    REQUIRE(Quickest({ beside, farther }, 7.0) == 1);
    REQUIRE(Quickest({ farther, beside }, 7.0) == 0);
    // Clearly longer, it does not.
    REQUIRE(Quickest({ beside, Trip{ 144.0f, 48.0 + TRIP_EVEN_SEC, 0 } }, 7.0) == 0);
    // The same cost: the quicker.
    REQUIRE(Quickest({ Trip{ 144.0f, 48.0, 43 }, Trip{ 113.0f, 46.0, 43 } }, 7.0) == 1);
}

TEST_CASE("BotGateRules: a member gets to a spawn straight or round one point beside the way", "[bots][gate]")
{
    std::vector<BotDungeonRoute::Threat> const beside = { { 50.0f, 0.0f, 15.0f, 1 } };
    REQUIRE(ClearWay(0.0f, 0.0f, 100.0f, 0.0f, {}, 0.0f));
    REQUIRE_FALSE(ClearWay(0.0f, 0.0f, 100.0f, 0.0f, beside, 0.0f));
    REQUIRE(ClearWay(0.0f, 0.0f, 100.0f, 0.0f, beside, 40.0f));
    // The creature reaches the spawn itself, and one that closes both sides.
    REQUIRE_FALSE(ClearWay(0.0f, 0.0f, 100.0f, 0.0f, { { 96.0f, 0.0f, 15.0f, 1 } }, 40.0f));
    REQUIRE_FALSE(ClearWay(0.0f, 0.0f, 100.0f, 0.0f, { { 50.0f, 0.0f, 15.0f, 1 }, { 50.0f, 25.0f, 15.0f, 1 }, { 50.0f, -25.0f, 15.0f, 1 } }, 40.0f));
}

TEST_CASE("BotGateRules: the fight the walk to a spawn woke leaves the uses going", "[bots][gate]")
{
    REQUIRE(WalkFight(false, true, true, false, 0));
    // The choice is dropped in the fight, which stays the walk's until it ends.
    REQUIRE(WalkFight(true, true, false, false, 0));
    REQUIRE_FALSE(WalkFight(true, false, false, false, 0));
    // A pull of the route and a gather's draw are none.
    REQUIRE_FALSE(WalkFight(false, true, false, false, 0));
    REQUIRE_FALSE(WalkFight(false, true, true, false, 1));
    REQUIRE_FALSE(WalkFight(false, true, true, true, 0));
    REQUIRE(FreeInFight(true, true, false));
    REQUIRE_FALSE(FreeInFight(true, true, true));
}

TEST_CASE("BotGateRules: the members choose their spawns before the puller", "[bots][gate]")
{
    REQUIRE_FALSE(MembersFirst(true, false, 10000, 500));
    // They were asked a moment ago, as members of the route's walk: they are asked again as the gate leads.
    REQUIRE(MembersFirst(false, false, 100, 500));
    REQUIRE_FALSE(MembersFirst(false, true, 100, 500));
    REQUIRE(MembersFirst(false, true, 500, 500));
}

TEST_CASE("BotGateRules::ShareOut sends a member to spend only when nothing is left for it to gather", "[BotGateRules]")
{
    // The urn is on the way, the bush is not.
    std::vector<Site> const sites{ { 10, 0, Part::Spends, { true, true } }, { 60, 40, Part::Gathers, { true, true } } };
    std::vector<Errand> const errands = ShareOut({ { 0, 0 }, { 5, 0 } }, sites, 100, 0, 6, 6, 0);
    REQUIRE(errands.size() == 2);
    REQUIRE(errands[0].Site == 1);
    REQUIRE(errands[1].Site == 0);
    // The bush is not its to reach: it spends.
    REQUIRE(ShareOut({ { 0, 0 } }, { { 10, 0, Part::Spends, { true } }, { 60, 40, Part::Gathers, { false } } }, 100, 0, 6, 6, 0).size() == 1);
}

TEST_CASE("BotGateRules::LeavesFight: no fight for a spawn the gate does not need", "[BotGateRules]")
{
    REQUIRE(LeavesFight(45.0, 2, 2));
    REQUIRE_FALSE(LeavesFight(45.0, 1, 2));
    REQUIRE_FALSE(LeavesFight(0.0, 5, 1));
    REQUIRE_FALSE(LeavesFight(45.0, 0, 0));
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

TEST_CASE("BotGateRules: in the last seconds of a fight a member leaves for a spawn", "[bots][gate]")
{
    REQUIRE(FightEnds(false, true, 8.0f));
    REQUIRE_FALSE(FightEnds(false, true, 9.0f));
    REQUIRE(FightEnds(true, true, 15.0f));
    REQUIRE_FALSE(FightEnds(true, true, 17.0f));
    REQUIRE_FALSE(FightEnds(true, false, 1.0f));
    REQUIRE_FALSE(FightEnds(false, true, -1.0f));

    // It is there no sooner than the fight is over.
    REQUIRE(LeavesFightEnd(8.0f, 90.0f, 7.0f));
    REQUIRE_FALSE(LeavesFightEnd(8.0f, 25.0f, 7.0f));
    REQUIRE(LeavesFightEnd(4.0f, 25.0f, 7.0f));

    // Far from the puller it goes only at the very end: the fight outlasts its estimate.
    REQUIRE(NearFight(7.0f, 40.0f));
    REQUIRE_FALSE(NearFight(7.0f, 139.0f));
    REQUIRE(NearFight(2.0f, 139.0f));
    // One sent there comes back when the fight goes on, unless it is most of the way; one nearby does not.
    REQUIRE(ComesBack(12.0f, 30.0f, 139.0f));
    REQUIRE_FALSE(ComesBack(6.0f, 30.0f, 139.0f));
    REQUIRE_FALSE(ComesBack(12.0f, 90.0f, 139.0f));
    REQUIRE_FALSE(ComesBack(12.0f, 30.0f, 35.0f));

    // One at a time, the longest way first; everybody at the very end.
    std::vector<Helper> const helpers{ { 0, 0 }, { 0, 0 } };
    std::vector<Site> const sites{ { 25, 0, Part::Gathers, { true, true } }, { 90, 0, Part::Gathers, { true, true } } };
    std::vector<Errand> const errands{ { 0, 0, 50 }, { 1, 1, 180 } };
    std::vector<Errand> const one = AtFightEnd(errands, helpers, sites, 5.0f, false);
    REQUIRE(one.size() == 1);
    REQUIRE(one[0].Site == 1);
    REQUIRE(AtFightEnd(errands, helpers, sites, 5.0f, true).empty());
    REQUIRE(AtFightEnd(errands, helpers, sites, 2.0f, true).size() == 2);
}

TEST_CASE("BotGateRules: a spending spawn is left to the member that uses the one beside it", "[bots][gate]")
{
    // It has 60 yd to its own urn and 13 more to this one; the free member comes from the pool 134 yd away, or from 80.
    REQUIRE(LeftToUser(134.0f, 73.0f, 7.0f));
    REQUIRE_FALSE(LeftToUser(80.0f, 73.0f, 7.0f));
    REQUIRE_FALSE(LeftToUser(13.0f, 13.0f, 7.0f));
}

TEST_CASE("Movement owner: while a strike is due on a place, the escape out of it outranks the pull walk, the chase, the kick, the stand and the follow", "[botgates]")
{
    for (MoveOwner const asker : { MoveOwner::Run, MoveOwner::Assist, MoveOwner::Kick, MoveOwner::FaceHold, MoveOwner::Stand, MoveOwner::Follow,
        MoveOwner::Way, MoveOwner::TankSwap })
        CHECK(MoveOwnerRefuses(MoveOwner::Hazard, asker, false, true));
    // What is deadlier, or has a place of its own for the member, still moves it.
    for (MoveOwner const asker : { MoveOwner::Liquid, MoveOwner::Breath, MoveOwner::Soak, MoveOwner::Intercept, MoveOwner::Arena, MoveOwner::WalkOut })
        CHECK_FALSE(MoveOwnerRefuses(MoveOwner::Hazard, asker, false, true));
    // Out of ground that only ticks, and once the strike has landed, the chase and the run go on.
    for (MoveOwner const asker : { MoveOwner::Run, MoveOwner::Assist, MoveOwner::Kick })
        CHECK_FALSE(MoveOwnerRefuses(MoveOwner::Hazard, asker, false, false));
    // The rule is the escape's: no other owner takes it over.
    CHECK_FALSE(MoveOwnerRefuses(MoveOwner::Arena, MoveOwner::Assist, false, true));
}

TEST_CASE("BotGateRules: a spawn a creature off the route stands at is no quicker trip than a free one farther off", "[bots][gate]")
{
    // The projected fights are the same 42 s; the one at the guarded spawn is fought by a party on its errands.
    std::vector<Trip> const trips{ { 65.0f, TripFightSec(42.0, Wakes::OffRoute), 66 }, { 278.0f, TripFightSec(42.0, Wakes::Nothing), 68 } };
    CHECK(Quickest(trips, 8.4) == 1);
    // With a much longer fight on the way to the other one the guard is taken on.
    std::vector<Trip> const far{ { 154.0f, TripFightSec(67.0, Wakes::OffRoute), 186 }, { 545.0f, TripFightSec(316.0, Wakes::Nothing), 184 } };
    CHECK(Quickest(far, 8.4) == 0);
}

TEST_CASE("Gate rules: the healer has no errand from which it does not reach the puller", "[botgate]")
{
    CHECK_FALSE(ErrandInReach(true, 157.0f, 40.0f));
    CHECK(ErrandInReach(true, 40.0f, 40.0f));
    CHECK(ErrandInReach(false, 157.0f, 40.0f));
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

TEST_CASE("BotGateRules::ShareOut gives a spawn clicked from a place apart only when no free one is left", "[bots][gate]")
{
    Site apart{ 10, 0, Part::Gathers, { true, true } };
    apart.Apart = true;
    std::vector<Site> const sites{ apart, { 60, 40, Part::Gathers, { true, true } }, { 90, 0, Part::Spends, { true, true } } };
    std::vector<Helper> const two{ { 0, 0, 0 }, { 5, 0, 0 } };
    // One is wanted: the free one, though its way is longer; the other member spends.
    std::vector<Errand> const one = ShareOut(two, sites, 100, 0, 1, 6, 0);
    REQUIRE(one.size() == 2);
    REQUIRE(one[0].Site == 1);
    REQUIRE(one[1].Site == 2);
    // Two are wanted: both, and nobody spends yet.
    std::vector<Errand> const both = ShareOut(two, sites, 100, 0, 2, 6, 0);
    REQUIRE(both.size() == 2);
    REQUIRE(both[0].Site == 1);
    REQUIRE(both[1].Site == 0);
}

TEST_CASE("BotGateRules::LeavesFight: the spawns the carried pack's gather frees count beside a clear one", "[bots][gate]")
{
    REQUIRE(LeavesFight(45.0, 1, 2, 1));
    REQUIRE_FALSE(LeavesFight(45.0, 1, 3, 1));
    // Without a clear one the pack's gather is asked by itself, and the party that does not live through it needs the fight.
    REQUIRE_FALSE(LeavesFight(45.0, 0, 1, 1));
}

TEST_CASE("BotGateRules: a use counts at the end of its cast or channel, and one broken off is free again", "[bots][gate]")
{
    REQUIRE(ReckonedUseMs(3000, 0) == 3000);
    REQUIRE(ReckonedUseMs(0, 22000) == 11000);
    // Open while the member casts, whatever the time.
    REQUIRE(UseEndOf(false, true, 20000, 3500, true) == UseEnd::Open);
    REQUIRE(UseEndOf(true, false, 12000, 3500, true) == UseEnd::Landed);
    // The cast was seen and is over without an effect: missed at once. One never seen waits for the settle time.
    REQUIRE(UseEndOf(false, false, 1000, 3500, true) == UseEnd::Missed);
    REQUIRE(UseEndOf(false, false, 1000, 3500, false) == UseEnd::Open);
}

TEST_CASE("BotGateRules: the use's length counts in the share of the spawns", "[bots][gate]")
{
    // The long use lies nearer: the quick one is quicker all the same.
    Site slow{ 20.0f, 0.0f, Part::Gathers, { true, true } };
    slow.UseYd = 77.0f;
    Site quick{ 40.0f, 10.0f, Part::Gathers, { true, true } };
    quick.UseYd = 21.0f;
    std::vector<Errand> const one = ShareOut({ { 0.0f, 0.0f } }, { slow, quick }, 50.0f, 0.0f, 1, 0, 0.0f);
    REQUIRE(one.size() == 1);
    REQUIRE(one[0].Site == 1);
    // With both wanted each has its member.
    REQUIRE(ShareOut({ { 0.0f, 0.0f }, { 5.0f, 0.0f } }, { slow, quick }, 50.0f, 0.0f, 2, 0, 0.0f).size() == 2);
}

TEST_CASE("BotGateRules: a member that is beset out of every healer's reach has no errand", "[bots][gate]")
{
    MemberState member;
    REQUIRE(LossOf(member) == Loss::None);
    member.Beset = true;
    REQUIRE(LossOf(member) == Loss::Beset);
    member.Alive = false;
    REQUIRE(LossOf(member) == Loss::Dead);
}

TEST_CASE("BotGateRules: no errand to a spawn the drawn creatures come past", "[bots][gate]")
{
    std::vector<BotPatrolRules::TrackPoint> const way{ { 0.0f, 0.0f }, { 50.0f, 0.0f }, { 50.0f, 60.0f } };
    REQUIRE(DrawnPast(way, 25.0f, 10.0f));
    REQUIRE(DrawnPast(way, 60.0f, 40.0f));
    REQUIRE_FALSE(DrawnPast(way, 20.0f, 30.0f));
    REQUIRE_FALSE(DrawnPast({}, 0.0f, 0.0f));
}

TEST_CASE("BotGateRules: a use refused in combat is for a member out of the lasting fight, clicked inside its own range", "[bots][gate]")
{
    REQUIRE(PeaceFor(false, true, true));
    REQUIRE(PeaceFor(true, false, true));
    REQUIRE(PeaceFor(true, true, false));
    REQUIRE_FALSE(PeaceFor(true, true, true));
    REQUIRE(ClickWithin(5.0f, 8.0f, 0.5f) == 4.5f);
    REQUIRE(ClickWithin(10.0f, 8.0f, 0.5f) == 8.0f);
    REQUIRE(ClickWithin(0.0f, 8.0f, 0.5f) == 8.0f);
}

TEST_CASE("BotGateRules: what needs peace is given first while the other spawns are not enough", "[bots][gate]")
{
    Site pool{ 60.0f, 0.0f, Part::Gathers, { true } };
    pool.Peace = true;
    pool.UseYd = 77.0f;
    Site const barrel{ 10.0f, 0.0f, Part::Gathers, { true } };
    REQUIRE(ShareOut({ { 0.0f, 0.0f } }, { barrel, pool }, 100.0f, 0.0f, 2, 0, 0.0f)[0].Site == 1);
    REQUIRE(ShareOut({ { 0.0f, 0.0f } }, { barrel, pool }, 100.0f, 0.0f, 1, 0, 0.0f)[0].Site == 0);
}

TEST_CASE("BotGateRules: beside lasting ground a member clicks no farther off than the click's own range", "[bots][gate]")
{
    REQUIRE(CoveredReach(7.9f, 5.0f) == 5.0f);
    REQUIRE(CoveredReach(7.9f, 10.0f) == 7.9f);
    REQUIRE(CoveredReach(7.9f, 0.0f) == 7.9f);
}

TEST_CASE("BotGateRules: the healer spends while the puller holds the carried pack and nobody needs it", "[bots][gate]")
{
    REQUIRE(HealerSpends(true, false, 90.0f, false));
    REQUIRE_FALSE(HealerSpends(true, false, 60.0f, false));
    REQUIRE(HealerSpends(true, false, 60.0f, true));        // on its way already
    REQUIRE_FALSE(HealerSpends(true, false, 40.0f, true));
    REQUIRE_FALSE(HealerSpends(true, true, 100.0f, false)); // the pack is still drawn
    REQUIRE_FALSE(HealerSpends(false, false, 100.0f, false));
}

TEST_CASE("BotGateRules: a use that needs peace has a reserve where a pack would keep it from being repeated", "[bots][gate]")
{
    REQUIRE(Reserve(0, 1, 0) == 1);
    REQUIRE(Reserve(0, 1, 1) == 0);     // another spawn is usable in combat
    REQUIRE(Reserve(0, 2, 0) == 0);     // the reserve is on its way
    REQUIRE(Reserve(1, 1, 0) == 0);     // one is still to be given anyway
    REQUIRE(Reserve(0, 0, 0) == 0);

    REQUIRE(LeavesPack(true, false, false));
    REQUIRE_FALSE(LeavesPack(true, true, false));   // drawn already
    REQUIRE_FALSE(LeavesPack(true, false, true));
    REQUIRE_FALSE(LeavesPack(false, false, false));
}

TEST_CASE("Gate rules: the carried pack is drawn so that its first blow comes after a use beside it that a blow breaks", "[botgaterules]")
{
    // 70 yd of walk at 7 yd/s and the longest channel, then the channel alone
    REQUIRE(PeaceLeftMs(70.0f, 7.0f, 22000, 0) == 28000);
    REQUIRE(PeaceLeftMs(0.0f, 7.0f, 22000, 5000) == 13000);
    REQUIRE(PeaceLeftMs(0.0f, 7.0f, 22000, 20000) == 0);
    REQUIRE(PeaceLeftMs(0.0f, 7.0f, 3000, 1000) == 2000);

    REQUIRE(PeaceWalkYd({ { 0.0f, 0.0f } }, 30.0f, 40.0f) == 50.0f);                    // it stands: the straight way
    REQUIRE(PeaceWalkYd({ { 0.0f, 0.0f }, { 30.0f, 40.0f } }, 30.0f, 50.0f) == 60.0f);
    REQUIRE(PeaceWalkYd({ { 0.0f, 0.0f }, { -90.0f, 0.0f } }, 10.0f, 0.0f) == 190.0f);  // led back from a patrol

    REQUIRE_FALSE(HoldsForPeace(0, 0, false, 0));               // no such use
    REQUIRE(HoldsForPeace(15000, 4000, false, 0));
    REQUIRE_FALSE(HoldsForPeace(10000, 4000, false, 0));        // the first blow comes as it ends
    REQUIRE_FALSE(HoldsForPeace(12000, 4000, true, 0));         // the puller is on its way: no turning back for two seconds
    REQUIRE(HoldsForPeace(15000, 4000, true, 0));
    REQUIRE(HoldsForPeace(15000, 4000, false, PEACE_HOLD_MS - 1));
    REQUIRE_FALSE(HoldsForPeace(15000, 4000, false, PEACE_HOLD_MS));
}

TEST_CASE("BotGateRules: the last creatures of the pack before keep no member from a use that needs peace", "[bots][gate]")
{
    REQUIRE(PeaceFor(true, true, FightLasts(true, false)));         // the next pack is drawn, the member fights what is left of the last
    REQUIRE_FALSE(PeaceFor(true, true, FightLasts(true, true)));    // the drawn pack holds it
    REQUIRE(PeaceFor(true, true, FightLasts(false, true)));

    REQUIRE_FALSE(PullerUses(true, 3, 5000));   // a damage dealer goes
    REQUIRE(PullerUses(true, 3, PULLER_WAITS_MS));
    REQUIRE(PullerUses(true, 0, 0));
    REQUIRE(PullerUses(false, 3, 0));
}

TEST_CASE("Bots: a member on a gate errand leaves its party's fight alone", "[BotGateRules]")
{
    // A spawn a creature kept a member from is given to nobody while that fight lasts, and to a free member after it.
    CHECK(BotGateRules::GivenInWalkFight(true, false));
    CHECK_FALSE(BotGateRules::GivenInWalkFight(true, true));
    CHECK(BotGateRules::GivenInWalkFight(false, true));

    CHECK_FALSE(BotGateRules::AttacksOnErrand(true, 60.0f, false));
    CHECK(BotGateRules::AttacksOnErrand(true, 60.0f, true));
    CHECK(BotGateRules::AttacksOnErrand(true, 20.0f, false));
    CHECK(BotGateRules::AttacksOnErrand(false, 60.0f, false));
}

TEST_CASE("Bots: a member that harmful effects take the health of stays in the healer's reach", "[BotGateRules]")
{
    using BotGateRules::FitForErrand;
    using BotGateRules::StaysForHeal;
    CHECK(FitForErrand(100.0f, 0.0f, 80.0f, 40.0f));
    CHECK_FALSE(FitForErrand(69.0f, 0.0f, 10.0f, 40.0f));
    // A bleed of ten ticks: a spawn beside the healer is used under it, one out of its reach is not.
    CHECK(FitForErrand(90.0f, 150.0f, 30.0f, 40.0f));
    CHECK_FALSE(FitForErrand(90.0f, 150.0f, 45.0f, 40.0f));
    CHECK(StaysForHeal(150.0f, 45.0f, 40.0f));
    // Its last tick keeps nobody.
    CHECK_FALSE(StaysForHeal(15.0f, 45.0f, 40.0f));
}
