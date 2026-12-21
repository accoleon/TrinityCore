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
#include "BotRecoveryRules.h"

using namespace BotRecoveryRules;

TEST_CASE("BotRecoveryRules: a wipe releases every corpse", "[bots][recovery]")
{
    DeathView view;
    view.Carrier = true;
    view.Wipe = true;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    view.Wipe = false;
    view.AllDead = true;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("BotRecoveryRules: a boss fight waits for a ready battle res with a charge", "[bots][recovery]")
{
    DeathView view;
    view.Encounter = true;
    view.PartyInCombat = true;
    view.BattleResReady = true;
    view.Charges = 1;
    view.Carrier = true;
    REQUIRE(DecideDeath(view) == DeathCall::WaitBattleRes);
    // No charge: the corpse waits for the encounter's end, with or without a carrier.
    view.Charges = 0;
    REQUIRE(DecideDeath(view) == DeathCall::WaitEncounterEnd);
    view.Carrier = false;
    view.BattleResReady = false;
    REQUIRE(DecideDeath(view) == DeathCall::WaitEncounterEnd);
}

TEST_CASE("BotRecoveryRules: a wiped boss fight keeps its corpses until the encounter ends", "[bots][recovery]")
{
    DeathView view;
    view.Encounter = true;
    view.Wipe = true;
    view.PartyInCombat = true;
    view.BattleResReady = true;
    view.Charges = 1;
    view.DeadMs = 5000;
    // A member still fights: no battle resurrection into the wiped fight, and no release to the entrance (the boss's
    // combat pulse would engage the member standing up there).
    REQUIRE(DecideDeath(view) == DeathCall::WaitEncounterEnd);
    // Everyone dead and the boss not reset yet: still a corpse.
    view.AllDead = true;
    view.PartyInCombat = false;
    REQUIRE(DecideDeath(view) == DeathCall::WaitEncounterEnd);
    // The boss reset: the encounter is over and everyone releases together.
    view.Encounter = false;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    // A last member that outlives the bound: the corpses release.
    view.Encounter = true;
    view.AllDead = false;
    view.DeadMs = 180000;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    // Past the bound without a wipe a carrier is still waited for.
    view.Wipe = false;
    view.BattleResReady = false;
    view.Carrier = true;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
}

TEST_CASE("BotRecoveryRules: a keystone trash fight battle-reses its tank or healer", "[bots][recovery]")
{
    DeathView view;
    view.Keystone = true;
    view.TankOrHealer = true;
    view.PartyInCombat = true;
    view.BattleResReady = true;
    view.Charges = 1;
    view.Carrier = true;
    REQUIRE(DecideDeath(view) == DeathCall::WaitBattleRes);
    // A damage dealer waits for the resurrection after the fight.
    view.TankOrHealer = false;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
    view.TankOrHealer = true;
    // The fight over: the normal resurrection, the charge kept.
    view.PartyInCombat = false;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
    view.PartyInCombat = true;
    // No charge, or no keystone run: the carrier after the fight.
    view.Charges = 0;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
    view.Charges = 1;
    view.Keystone = false;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
}

TEST_CASE("BotRecoveryRules: a trash death waits for the carrier, bounded", "[bots][recovery]")
{
    DeathView view;
    view.Carrier = true;
    view.PartyInCombat = true;
    view.DeadMs = 30000;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
    // The fight ended 5 s ago: the carrier raises it now.
    view.PartyInCombat = false;
    view.OutOfCombatMs = 5000;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
    // 20 s past the fight with no resurrection: the corpse runs back.
    view.OutOfCombatMs = 20000;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    // A fight that lasts past the bound from the death.
    view.PartyInCombat = true;
    view.OutOfCombatMs = 0;
    view.DeadMs = 90000;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    view.DeadMs = 1000;
    view.Carrier = false;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("BotRecoveryRules: the cleared route keeps a point every step", "[bots][recovery]")
{
    std::vector<Point> route;
    REQUIRE(RouteAppend(route, 0, 0, 0, 8.0f, 4));
    REQUIRE_FALSE(RouteAppend(route, 5, 0, 0, 8.0f, 4));   // under the step
    REQUIRE(RouteAppend(route, 10, 0, 0, 8.0f, 4));
    // A link crossing or a fast walk between two ticks is still the route walked.
    REQUIRE(RouteAppend(route, 60, 0, 0, 8.0f, 4));
    REQUIRE(RouteAppend(route, 70, 0, 0, 8.0f, 4));
    REQUIRE_FALSE(RouteAppend(route, 80, 0, 0, 8.0f, 4));  // the cap
    REQUIRE(route.size() == 4);
    REQUIRE(NearestIndex(route, 59, 1, 0) == 2);
    REQUIRE(NearestIndex({}, 0, 0, 0) == 0);
}

TEST_CASE("BotRecoveryRules: the run-back walks the route leg by leg", "[bots][recovery]")
{
    // An L-shaped route: east 30 yd, then north 30 yd (a wall cuts the straight line).
    std::vector<Point> route = { { 0, 0, 0 }, { 10, 0, 0 }, { 20, 0, 0 }, { 30, 0, 0 }, { 30, 10, 0 }, { 30, 20, 0 }, { 30, 30, 0 } };
    // At the entrance: the first waypoint is the next corner along, not the goal.
    REQUIRE(RunBackNext(route, 0, 6, 0, 0, 0, 4.0f) == 1);
    REQUIRE(RunBackNext(route, 1, 6, 9, 0, 0, 4.0f) == 2);
    // Standing on the corner (3): the turn north.
    REQUIRE(RunBackNext(route, 3, 6, 30, 0, 0, 4.0f) == 4);
    // A waypoint the member's own path passed a few yards off: the nearer point along is the waypoint.
    REQUIRE(RunBackNext(route, 2, 6, 30, 0, 0, 4.0f) == 4);
    REQUIRE(RunBackNext(route, 1, 6, 19, 5, 0, 4.0f) == 2);
    // Ahead by more than twice the arrive range is not reaching a point.
    REQUIRE(RunBackNext(route, 1, 6, 40, 15, 0, 4.0f) == 1);
    REQUIRE(RunBackNext(route, 5, 6, 30, 20, 0, 4.0f) == 6);
    // Walking back down the route works the same way.
    REQUIRE(RunBackNext(route, 6, 2, 30, 30, 0, 4.0f) == 5);
    REQUIRE(RunBackNext({}, 0, 3, 0, 0, 0, 4.0f) == 3);
}

TEST_CASE("BotRecoveryRules: a run-back walks to a hop's near side and takes the link there", "[bots][recovery]")
{
    // East along the hub to a pyre at (24, 0), then the leader's teleport to (200, 100, 90) and on north.
    std::vector<Point> route = { { 0, 0, 0 }, { 6, 0, 0 }, { 12, 0, 0 }, { 18, 0, 0 }, { 24, 0, 0 },
        { 200, 100, 90 }, { 200, 106, 90 }, { 200, 112, 90 }, { 200, 118, 90 } };
    REQUIRE(RouteHop(route, 4, 5));
    REQUIRE_FALSE(RouteHop(route, 3, 4));
    // The walk's point stops before the hop.
    REQUIRE(RunBackAhead(route, 1, 8, 4) == 4);
    REQUIRE(RunBackAhead(route, 3, 8, 4) == 4);
    REQUIRE(RunBackAhead(route, 5, 8, 4) == 8);
    // The waypoint does not jump over the hop by nearness, only by reaching its near side.
    REQUIRE(RunBackNext(route, 3, 8, 17, 0, 0, 5.0f) == 4);
    REQUIRE(RunBackNext(route, 4, 8, 24, 1, 0, 5.0f) == 5);
    // Waypoint 5 across the hop, the member still at the pyre: the hop is pending from 4.
    REQUIRE(PendingHopFrom(route, 5, 24, 1, 0) == 4);
    // Across: nothing pending.
    REQUIRE(PendingHopFrom(route, 5, 200, 101, 90) == route.size());
    REQUIRE(PendingHopFrom(route, 3, 18, 0, 0) == route.size());
    // Back down the route (goal 0): the hop is crossed from its far side the same way.
    REQUIRE(RunBackAhead(route, 7, 0, 4) == 5);
    REQUIRE(RunBackNext(route, 5, 0, 200, 101, 90, 5.0f) == 4);
    REQUIRE(PendingHopFrom(route, 4, 200, 101, 90) == 5);
    // A member that crossed the link on its own (a follow's crossing) with its waypoint still on the near side: the
    // waypoint moves across with it, never back to the near side.
    REQUIRE(RunBackNext(route, 2, 8, 200, 101, 90, 5.0f) == 7);
    REQUIRE(RunBackNext(route, 1, 8, 201, 99, 90, 5.0f) == 6);
    REQUIRE(PendingHopFrom(route, RunBackNext(route, 2, 8, 200, 101, 90, 5.0f), 200, 101, 90) == route.size());
}

TEST_CASE("BotRecoveryRules: a run-back cuts the loop where the leader's walk came back", "[bots][recovery]")
{
    // East, a detour north to an object and back, then on east.
    std::vector<Point> route = { { 0, 0, 0 }, { 6, 0, 0 }, { 12, 0, 0 }, { 12, 6, 0 }, { 12, 12, 0 }, { 12, 18, 0 },
        { 12, 12, 0 }, { 12, 6, 0 }, { 12.5f, 0.5f, 0 }, { 18, 0, 0 }, { 24, 0, 0 } };
    // At the detour's foot the waypoint is past the detour.
    REQUIRE(RunBackNext(route, 2, 10, 12, 0, 0, 4.0f) == 9);
    // A spot the walk passed at another height is not the same spot.
    std::vector<Point> bridge = { { 0, 0, 0 }, { 6, 0, 0 }, { 12, 0, 0 }, { 12, 6, 3 }, { 12, 12, 6 }, { 6, 12, 9 },
        { 0, 6, 12 }, { 6, 0, 15 }, { 12, 0, 18 } };
    REQUIRE(RunBackNext(bridge, 1, 8, 6, 0, 0, 4.0f) == 2);
}

TEST_CASE("BotRecoveryRules: a wipe regroups a stretch of route before the pull", "[bots][recovery]")
{
    std::vector<Point> route;
    for (int i = 0; i < 20; ++i)
        route.push_back({ float(i * 10), 0, 0 });
    REQUIRE(SafeIndexBefore(route, 15, 30.0f) == 12);
    REQUIRE(SafeIndexBefore(route, 2, 30.0f) == 0);
    REQUIRE(SafeIndexBefore(route, 99, 0.0f) == 19);
    REQUIRE(SafeIndexBefore({}, 5, 30.0f) == 0);
}

TEST_CASE("BotRecoveryRules: the party resumes once gathered, rebuffed and topped up", "[bots][recovery]")
{
    MemberReady ok;
    ok.Alive = true;
    std::vector<MemberReady> party(5, ok);
    party[4].Healer = true;
    REQUIRE(ResumeState(party, 0) == Resume::Go);

    // A member still running back.
    party[1].DistanceYd = 120.0f;
    REQUIRE(ResumeState(party, 0) == Resume::Gather);
    party[1].DistanceYd = 3.0f;
    party[2].Alive = false;
    REQUIRE(ResumeState(party, 0) == Resume::Gather);
    party[2].Alive = true;

    // Everyone there: a missing buff, low health or a dry healer is waited for, bounded.
    party[0].BuffsMissing = 1;
    REQUIRE(ResumeState(party, 1000) == Resume::TopUp);
    party[0].BuffsMissing = 0;
    party[4].ManaPct = 40.0f;
    REQUIRE(ResumeState(party, 1000) == Resume::TopUp);
    REQUIRE(ResumeState(party, 25000) == Resume::Go);
    party[4].ManaPct = 100.0f;
    party[3].HealthPct = 50.0f;
    REQUIRE(ResumeState(party, 1000) == Resume::TopUp);
    party[3].HealthPct = 100.0f;

    // A patrol on the regroup: fight it first.
    party[2].InCombat = true;
    REQUIRE(ResumeState(party, 0) == Resume::Wait);
}
