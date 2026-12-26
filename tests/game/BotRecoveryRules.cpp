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

TEST_CASE("BotRecoveryRules: a healer heals the living before it raises the dead or drinks", "[bots][recovery]")
{
    REQUIRE(HealsFirst(true, 44.0f, 28.0f));
    REQUIRE_FALSE(HealsFirst(true, 44.0f, 50.0f));
    REQUIRE_FALSE(HealsFirst(true, 9.0f, 28.0f));
    REQUIRE_FALSE(HealsFirst(false, 100.0f, 28.0f));
}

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

TEST_CASE("BotRecoveryRules: a wipe's corpses wait while the pack is at the revival point", "[bots][recovery]")
{
    DeathView view;
    view.Wipe = true;
    view.Carrier = true;
    view.RevivalThreatened = true;
    view.LastDeathMs = 1000;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRevivalClear);
    // The first to die waits for the last, however long it has been dead.
    view.DeadMs = 120000;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRevivalClear);
    // The pack reset or left: all release.
    view.RevivalThreatened = false;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    // The bound from the party's last death.
    view.RevivalThreatened = true;
    view.LastDeathMs = 45000;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    // Nobody left standing without the latch waits the same way.
    view.Wipe = false;
    view.AllDead = true;
    view.LastDeathMs = 0;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRevivalClear);
    // A single death keeps its own rule.
    view.AllDead = false;
    view.Carrier = false;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("BotRecoveryRules: a wipe's corpses wait longer while a member fights on", "[bots][recovery]")
{
    DeathView view;
    view.Wipe = true;
    view.Carrier = true;
    view.Keystone = true;
    view.RevivalThreatened = true;
    view.PartyInCombat = true;
    view.DeadMs = 109666;
    view.LastDeathMs = 45296;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRevivalClear);
    view.LastDeathMs = 179999;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRevivalClear);
    // The fight goes on far from the revival point: a spell that strikes the whole map would kill them there.
    view.RevivalThreatened = false;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRevivalClear);
    // The fight ends, or the last member dies: all release.
    view.PartyInCombat = false;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    view.PartyInCombat = view.AllDead = true;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    view.AllDead = false;
    // The bound.
    view.LastDeathMs = 180000;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    // No living member fights, a creature stands at the point: the shorter bound.
    view.RevivalThreatened = true;
    view.LastDeathMs = 45000;
    view.PartyInCombat = false;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("BotRecoveryRules: a death on the way back from a wipe is no part of it", "[bots][recovery]")
{
    CHECK(CountsAsWipe(true, false, 4, 1));
    CHECK(CountsAsWipe(true, true, 2, 3));
    CHECK_FALSE(CountsAsWipe(true, true, 4, 1));
    CHECK_FALSE(CountsAsWipe(false, false, 4, 1));

    // Four members fight on: the fifth is a corpse of any trash fight, a carrier raises it after, though a creature fights the party.
    DeathView view;
    view.Keystone = view.Carrier = view.PartyInCombat = view.RevivalThreatened = true;
    view.RunBackSec = 31.0f;
    view.DeadMs = view.LastDeathMs = 30000;
    view.Wipe = CountsAsWipe(true, false, 4, 1);
    CHECK(DecideDeath(view) == DeathCall::WaitRevivalClear);
    view.Wipe = CountsAsWipe(true, true, 4, 1);
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.Carrier = false;
    CHECK(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("BotRecoveryRules: what endangers the revival point", "[bots][recovery]")
{
    WipedCreature fights = { true, true, false, false, true };
    REQUIRE(ThreatensRevival(fights, 3.0f, 20.0f));
    REQUIRE(ThreatensRevival(fights, 50.0f, 20.0f));
    REQUIRE(ThreatensRevival(fights, 55.0f, 20.0f));                     // the last members still fight it out of reach of the point
    REQUIRE(ThreatensRevival(fights, 119.0f, 20.0f));
    REQUIRE_FALSE(ThreatensRevival(fights, 248.0f, 20.0f));              // the dead need not wait for a fight that far off
    WipedCreature const chases = { true, true, false, true, false };     // no member near it: only its distance counts
    REQUIRE(ThreatensRevival(chases, 50.0f, 20.0f));
    REQUIRE_FALSE(ThreatensRevival(chases, 51.0f, 20.0f));
    WipedCreature const home = { true, false, true, true, false };       // it walks home past the point
    REQUIRE(ThreatensRevival(home, 10.0f, 20.0f));
    REQUIRE_FALSE(ThreatensRevival(home, 55.0f, 20.0f));
    WipedCreature const reset = { true, false, false, false, false };
    REQUIRE_FALSE(ThreatensRevival(reset, 30.0f, 20.0f));
    REQUIRE(ThreatensRevival(reset, 19.0f, 20.0f));                      // it stands where it would attack
    fights.Alive = false;
    REQUIRE_FALSE(ThreatensRevival(fights, 3.0f, 20.0f));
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
    view.DeadMs = view.LastDeathMs = 180000;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    // Past the bound without a wipe a carrier is still waited for.
    view.Wipe = false;
    view.BattleResReady = false;
    view.Carrier = true;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
}

TEST_CASE("BotRecoveryRules: a keystone trash fight battle-reses a member of any role", "[bots][recovery]")
{
    DeathView view;
    view.Keystone = true;
    view.PartyInCombat = true;
    view.BattleResReady = true;
    view.Charges = 1;
    view.Carrier = true;
    REQUIRE(DecideDeath(view) == DeathCall::WaitBattleRes);
    // No cast came within the wait: the carrier raises it after the fight, and with none left it releases.
    view.DeadMs = 90000;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
    view.Carrier = false;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    view.Carrier = true;
    view.DeadMs = 0;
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

TEST_CASE("BotRecoveryRules: a keystone fight without a battle res releases for a short way back", "[bots][recovery]")
{
    DeathView view;
    view.Keystone = true;
    view.PartyInCombat = true;
    view.Carrier = true;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);       // the way back is not known
    view.RunBackSec = 20.0f;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    view.RunBackSec = 31.0f;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
    view.RunBackSec = 20.0f;
    view.PartyInCombat = false;                             // the fight is over: the carrier raises it
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
    view.PartyInCombat = true;
    view.BattleResReady = true;
    view.Charges = 1;
    REQUIRE(DecideDeath(view) == DeathCall::WaitBattleRes);
    view.Keystone = false;
    REQUIRE(DecideDeath(view) == DeathCall::WaitRes);
}

TEST_CASE("BotRecoveryRules: a keystone fight's corpse nobody raises runs back while the fight goes on", "[bots][recovery]")
{
    DeathView view;
    view.Keystone = true;
    view.PartyInCombat = true;
    view.Carrier = true;
    view.RunBackSec = 74.0f;
    view.DeadMs = 29000;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.DeadMs = 30000;
    view.Carrier = false;
    CHECK(DecideDeath(view) == DeathCall::Release);
    // A charge that came back is waited for a while longer.
    view.BattleResReady = true;
    view.Charges = 1;
    CHECK(DecideDeath(view) == DeathCall::WaitBattleRes);
    view.DeadMs = 45000;
    CHECK(DecideDeath(view) == DeathCall::Release);
    view.RaiserComes = true;
    CHECK(DecideDeath(view) == DeathCall::WaitBattleRes);
    view.RaiserComes = false;
    view.Carrier = true;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    // The fight is about to end, or is over: the carrier raises it.
    view.FightEnds = true;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.FightEnds = false;
    view.PartyInCombat = false;
    view.OutOfCombatMs = 2000;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
}

TEST_CASE("BotRecoveryRules: the wipe latch", "[bots][recovery]")
{
    REQUIRE(!Wiped(5, 2, 2, 3));
    REQUIRE(Wiped(5, 3, 0, 3));
    REQUIRE(Wiped(5, 0, 3, 3));
    REQUIRE(!Wiped(2, 2, 3, 1));        // a party of two never latches
    REQUIRE(!Wiped(5, 5, 5, 0));        // off
    REQUIRE(!Wiped(20, 9, 0, 3));       // a raid: half of it
    REQUIRE(Wiped(20, 10, 0, 3));

    ObjectGuid const first = ObjectGuid::Create<HighGuid::Player>(1);
    ObjectGuid const second = ObjectGuid::Create<HighGuid::Player>(2);
    std::deque<Death> deaths{ { 1000, first }, { 20000, first }, { 31000, second } };
    PruneDeaths(deaths, 31001, 30);
    REQUIRE(deaths.size() == 2);
    PruneDeaths(deaths, 900000, 0);
    REQUIRE(deaths.size() == 2);
    ForgetDeaths(deaths, first);        // raised: only the other member's death counts
    REQUIRE(deaths.size() == 1);
    REQUIRE(deaths.front().Member == second);
    deaths = { { 0xFFFFFF00u, first } };    // the clock wrapped 5.3 s ago
    PruneDeaths(deaths, 5000, 30);
    REQUIRE(deaths.size() == 1);

    REQUIRE(WipeEndOf(599999, 2, 600, 2) == WipeEnd::Recovers);
    REQUIRE(WipeEndOf(600000, 2, 600, 2) == WipeEnd::OutOfTime);
    REQUIRE(WipeEndOf(0, 3, 600, 2) == WipeEnd::OutOfWipes);
    REQUIRE(WipeEndOf(9999999, 99, 0, 0) == WipeEnd::Recovers);
}

TEST_CASE("BotRecoveryRules: the recovery owns a member kept in combat by nothing it fights", "[bots][recovery]")
{
    REQUIRE(OwnsMember(false, false, true, false));
    REQUIRE(!OwnsMember(false, false, true, true));
    REQUIRE(!OwnsMember(true, false, false, false));
    REQUIRE(OwnsMember(true, true, false, true));
}

TEST_CASE("BotRecoveryRules: a run-back waits only for a creature that goes home", "[bots][recovery]")
{
    WipedCreature c{ true, true, false, false, false };
    REQUIRE(!StillResets(c));           // in combat with nobody near, standing
    c.MemberNear = true;
    REQUIRE(StillResets(c));
    c.MemberNear = false;
    c.Moving = true;
    REQUIRE(StillResets(c));
    REQUIRE(StillResets({ true, false, true, false, false }));
    REQUIRE(!StillResets({ true, false, false, true, true }));
    REQUIRE(!StillResets({ false, true, true, true, true }));
}

TEST_CASE("BotRecoveryRules: a run-back does not wait for a creature the map does not update", "[bots][recovery]")
{
    // The party stands at the entrance, 290 yd from the pack's home: the pack stopped on its way there when the dead released.
    WipedCreature c{ true, false, true, true, false };
    c.Updated = MapUpdates(290.0f, 170.0f);
    REQUIRE(!StillResets(c));
    c.Evading = false;
    c.InCombat = true;
    REQUIRE(!StillResets(c));
    // Within the range it walks home, and the wait ends there.
    c.Updated = MapUpdates(141.0f, 170.0f);
    REQUIRE(StillResets(c));
    REQUIRE(MapUpdates(170.0f, 170.0f));
    REQUIRE(MapUpdates(0.0f, 170.0f));
    REQUIRE(!MapUpdates(-1.0f, 170.0f));    // nobody on the map
}

TEST_CASE("BotRecoveryRules: a route gap is a hop only when a link joins it", "[bots][recovery]")
{
    std::vector<LinkEnds> links{ { { 4480.7f, -4912.0f, 13.4f }, { 4349.8f, -4951.1f, 104.9f }, 6.0f, false } };
    REQUIRE(LinkJoins(links, { 4483, -4913, 13 }, { 4345, -4950, 105 }));
    REQUIRE(!LinkJoins(links, { 4345, -4950, 105 }, { 4483, -4913, 13 }));   // one way
    REQUIRE(!LinkJoins(links, { 4330, -4990, 102 }, { 4322, -5010, 102 }));
    links[0].Bidirectional = true;
    REQUIRE(LinkJoins(links, { 4345, -4950, 105 }, { 4483, -4913, 13 }));
}

TEST_CASE("BotRecoveryRules: the regroup stays clear on the way from the release point", "[bots][recovery]")
{
    std::vector<Point> route;
    for (int i = 0; i <= 20; ++i)
        route.push_back({ i * 10.0f, 0, 0 });
    REQUIRE(RouteYards(route, 2, 5, 35.0f) == 30.0f);
    REQUIRE(RouteYards(route, 5, 2, 35.0f) == 30.0f);
    REQUIRE(RouteYards(route, 5, 99, 35.0f) < 0.0f);
    std::size_t blocker = 0;
    REQUIRE(ClearGoal(route, 0, 15, {}, 12.0f, blocker) == 15);
    // A creature left alive before the checkpoint does not hold the party back at the entrance.
    std::vector<Danger> dangers{ { { 50, 5, 0 }, 20.0f }, { { 140, 0, 0 }, 15.0f } };
    REQUIRE(ClearGoal(route, 0, 15, dangers, 12.0f, blocker) == 3);
    REQUIRE(blocker == 0);
    REQUIRE(ClearGoal(route, 9, 15, dangers, 12.0f, blocker) == 12);
    REQUIRE(blocker == 1);
    // On another floor it is no danger, and a checkpoint past the wipe is walked back from.
    dangers[1].At[2] = 40.0f;
    REQUIRE(ClearGoal(route, 9, 15, dangers, 12.0f, blocker) == 15);
    REQUIRE(ClearGoal(route, 20, 5, dangers, 12.0f, blocker) == 7);
    REQUIRE(SafeIndexBefore(route, 10, 30.0f, 0) == 7);
    REQUIRE(SafeIndexBefore(route, 10, 30.0f, 20) == 13);
    REQUIRE(SafeIndexBefore(route, 10, 30.0f, 9) == 9);
}

TEST_CASE("BotRecoveryRules: an attacker that only holds the member in combat is no fight", "[BotRecoveryRules]")
{
    REQUIRE(BotRecoveryRules::AttackerFights(30.0f, false, 50.0f));
    REQUIRE(BotRecoveryRules::AttackerFights(80.0f, true, 50.0f));
    REQUIRE_FALSE(BotRecoveryRules::AttackerFights(80.0f, false, 50.0f));
    REQUIRE_FALSE(BotRecoveryRules::AttackerFights(238.5f, true, 50.0f));
}

TEST_CASE("BotRecoveryRules: a wiped party runs back together once the boss is home", "[BotRecoveryRules]")
{
    using namespace BotRecoveryRules;
    RunBackView view;
    REQUIRE(WaitBeforeRunBack(view) == RunBackWait::None);
    view.Encounter = view.MembersFight = view.MembersDown = view.PackResets = true;
    view.SinceWipeMs = 100000;
    REQUIRE(WaitBeforeRunBack(view) == RunBackWait::EncounterEnds);
    view.SinceWipeMs = 180000;
    REQUIRE(WaitBeforeRunBack(view) == RunBackWait::None);

    view.Encounter = false;
    view.SinceWipeMs = 60000;
    REQUIRE(WaitBeforeRunBack(view) == RunBackWait::PackResets);
    view.PackResets = false;
    REQUIRE(WaitBeforeRunBack(view) == RunBackWait::MembersDown);
    view.SinceWipeMs = 20000;
    REQUIRE(WaitBeforeRunBack(view) == RunBackWait::MembersFight);
    view.MembersFight = view.MembersDown = false;
    REQUIRE(WaitBeforeRunBack(view) == RunBackWait::None);
}

TEST_CASE("BotRecoveryRules: a wiped boss fight holds its corpses together from the last death", "[BotRecoveryRules]")
{
    using namespace BotRecoveryRules;
    DeathView view;
    view.Encounter = true;
    view.Keystone = true;
    view.DeadMs = 223000;
    view.LastDeathMs = 1000;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
    view.Wipe = true;
    REQUIRE(DecideDeath(view) == DeathCall::WaitEncounterEnd);
    view.LastDeathMs = 180000;
    REQUIRE(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("BotRecoveryRules: a fought pull that went home is let go at the resume", "[BotRecoveryRules]")
{
    // Three creatures of the wiped pull stand at home again: it is picked anew, not chased.
    REQUIRE(LetsPullGo(true, 3, 0));
    REQUIRE_FALSE(LetsPullGo(true, 3, 1));
    REQUIRE_FALSE(LetsPullGo(true, 0, 0));
    REQUIRE_FALSE(LetsPullGo(false, 3, 0));
}

TEST_CASE("BotRecoveryRules: a death the plan keeps its charge from runs back, or waits for the fight's near end", "[bots][recovery]")
{
    DeathView view;
    view.Keystone = view.PartyInCombat = view.BattleResReady = view.Carrier = true;
    view.Charges = 1;
    view.RunBackSec = 20.0f;
    CHECK(DecideDeath(view) == DeathCall::WaitBattleRes);
    view.ChargeKept = true;
    CHECK(DecideDeath(view) == DeathCall::Release);
    view.FightEnds = true;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.Encounter = true;
    CHECK(DecideDeath(view) == DeathCall::WaitEncounterEnd);
}

TEST_CASE("BotRecoveryRules: a member that has begun its run-back is not stopped by its own first steps", "[bots][recovery]")
{
    WipedCreature home;
    home.Alive = home.Evading = home.Moving = true;
    auto const holds = [&home](float playerYd, bool released)
    {
        home.Updated = MapUpdates(playerYd, HoldRangeYd(170.0f, released));
        return StillResets(home);
    };
    CHECK(holds(169.9f, false));
    CHECK_FALSE(holds(170.1f, false));
    CHECK_FALSE(holds(169.9f, true));
    CHECK(holds(149.0f, true));
}

TEST_CASE("BotRecoveryRules: a party that is whole again in its fight goes on", "[bots][recovery]")
{
    std::vector<MemberReady> party(5);
    for (MemberReady& member : party)
    {
        member.Alive = true;
        member.DistanceYd = 8.0f;
    }
    CHECK(WholeInFight(false, true, party));
    // A wipe regroups first, and after the fight the party gathers and tops up.
    CHECK_FALSE(WholeInFight(true, true, party));
    CHECK_FALSE(WholeInFight(false, false, party));
    CHECK_FALSE(WholeInFight(false, true, {}));
    SECTION("one is dead") { party[2].Alive = false; CHECK_FALSE(WholeInFight(false, true, party)); }
    SECTION("one runs back from the entrance") { party[2].DistanceYd = 160.0f; CHECK_FALSE(WholeInFight(false, true, party)); }
    SECTION("the raised member is not healed yet") { party[2].HealthPct = 35.0f; CHECK_FALSE(WholeInFight(false, true, party)); }
}

TEST_CASE("BotRecoveryRules: the tank goes to a member that a pack stopped on its way back", "[bots][recovery]")
{
    // The tank waits 164 yd away at the regroup point, the released members fight.
    JoinView view;
    view.TankGoes = true;
    view.FighterYd = 164.0f;
    CHECK(JoinsFight(view));
    view.Joins = true;
    view.FighterYd = 30.0f;
    CHECK(JoinsFight(view));
    // The assist takes the fight over, and a few yards back out of its reach begin no new walk.
    view.FighterYd = 25.0f;
    CHECK_FALSE(JoinsFight(view));
    view.Joins = false;
    view.FighterYd = 30.0f;
    CHECK_FALSE(JoinsFight(view));
}

TEST_CASE("BotRecoveryRules: who does not go to a fight on the way back", "[bots][recovery]")
{
    JoinView const goes{ .TankGoes = true, .FighterYd = 164.0f };
    JoinView view = goes;
    view.FighterYd = -1.0f;
    CHECK_FALSE(JoinsFight(view));
    // Without the tank the others would only die beside the first.
    view = goes;
    view.TankGoes = false;
    CHECK_FALSE(JoinsFight(view));
    view = goes;
    view.Encounter = true;
    CHECK_FALSE(JoinsFight(view));
    view = goes;
    view.RunsBack = true;
    CHECK_FALSE(JoinsFight(view));
    view = goes;
    view.Fights = true;
    CHECK_FALSE(JoinsFight(view));
}

TEST_CASE("BotRecoveryRules: members that stood up after a lost fight go back together", "[bots][recovery]")
{
    // A fight with its tank and healer takes the member back at once.
    CHECK(WaitsForOthers(true, true, true, 0) == RunBackWait::None);
    CHECK(WaitsForOthers(false, true, true, 0) == RunBackWait::MembersFight);
    CHECK(WaitsForOthers(false, true, true, 45000) == RunBackWait::MembersDown);
    CHECK(WaitsForOthers(false, true, false, 0) == RunBackWait::MembersDown);
    CHECK(WaitsForOthers(false, true, false, 90000) == RunBackWait::None);
    CHECK(WaitsForOthers(false, false, false, 0) == RunBackWait::None);
}

TEST_CASE("Recovery rules: a corpse with a long way back waits for a carrier through the fight", "[botrecovery]")
{
    DeathView view;
    view.Keystone = true;
    view.PartyInCombat = true;
    view.Carrier = true;
    view.RunBackSec = 55.0f;
    view.DeadMs = 100000;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.DeadMs = 180000;
    CHECK(DecideDeath(view) == DeathCall::Release);
    // the fight is over: the carrier has its time from there
    view.PartyInCombat = false;
    view.OutOfCombatMs = 5000;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.OutOfCombatMs = 20000;
    CHECK(DecideDeath(view) == DeathCall::Release);
    view.PartyInCombat = true;
    view.DeadMs = 40000;
    view.Carrier = false;
    CHECK(DecideDeath(view) == DeathCall::Release);
    view.Carrier = true;
    view.RunBackSec = 20.0f;
    CHECK(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("Recovery rules: a short way back past a standing creature is no reason to release", "[botrecovery]")
{
    DeathView view;
    view.Keystone = true;
    view.PartyInCombat = true;
    view.Carrier = true;
    view.RunBackSec = 20.0f;
    view.DeadMs = 40000;
    CHECK(DecideDeath(view) == DeathCall::Release);
    view.WayShut = true;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.DeadMs = 180000;
    CHECK(DecideDeath(view) == DeathCall::Release);
    // Nobody is left to raise it.
    view.DeadMs = 40000;
    view.Carrier = false;
    CHECK(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("Recovery rules: after the fight a corpse waits as long as its carrier walks", "[botrecovery]")
{
    DeathView view;
    view.Keystone = true;
    view.Carrier = true;
    view.CarrierYd = 125.0f;
    view.DeadMs = 100000;
    view.OutOfCombatMs = 44000;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.OutOfCombatMs = 45000;
    CHECK(DecideDeath(view) == DeathCall::Release);
    view.CarrierYd = 0.0f;
    view.OutOfCombatMs = 20000;
    CHECK(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("Recovery rules: the party goes to the nearest corpse and stays with it while it lies there", "[botrecovery]")
{
    CHECK(CorpseToRaise({ 80.0f, 12.0f, 30.0f }, 3) == 1);
    CHECK(CorpseToRaise({ 80.0f, 12.0f, 30.0f }, 0) == 0);
    CHECK(CorpseToRaise({}, 0) == 0);
}

TEST_CASE("Recovery rules: a route is shut where a standing creature's reach covers it on the same floor", "[botrecovery]")
{
    std::vector<Point> const route{ { 0, 0, 0 }, { 6, 0, 0 }, { 12, 0, 0 }, { 18, 0, 0 }, { 24, 0, 0 } };
    std::vector<Danger> const beside{ { { 12, 10, 0 }, 11.0f } };
    CHECK(RouteShut(route, 0, 4, beside, 12.0f));
    CHECK(RouteShut(route, 4, 0, beside, 12.0f));
    CHECK_FALSE(RouteShut(route, 0, 1, beside, 12.0f));
    CHECK_FALSE(RouteShut(route, 0, 4, { { { 12, 10, 0 }, 9.0f } }, 12.0f));
    CHECK_FALSE(RouteShut(route, 0, 4, { { { 12, 0, 30 }, 11.0f } }, 12.0f));
    CHECK_FALSE(RouteShut({}, 0, 0, beside, 12.0f));
}

TEST_CASE("Recovery rules: a member alone stands before creatures it cannot get round until its party comes", "[botrecovery]")
{
    CHECK(StandsBefore(true, false, false));
    // The lane's bound has run out, the creatures still stand there.
    CHECK(StandsBefore(false, true, true));
    CHECK_FALSE(StandsBefore(false, true, false));
    // A walk the lane leads round is no stand.
    CHECK_FALSE(StandsBefore(false, false, true));
    CHECK_FALSE(NeedsEscort(ESCORT_AFTER_MS - 1, false));
    CHECK(NeedsEscort(ESCORT_AFTER_MS, false));
    CHECK_FALSE(NeedsEscort(60000, true));
}

TEST_CASE("Recovery rules: a member that dies after the fight has the whole wait, and a cast under way is waited out", "[botrecovery]")
{
    DeathView view;
    view.Keystone = true;
    view.Carrier = true;
    view.OutOfCombatMs = 60000;
    view.DeadMs = 6000;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.DeadMs = 20000;
    CHECK(DecideDeath(view) == DeathCall::Release);
    view.RaiserComes = true;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
    view.Carrier = false;
    CHECK(DecideDeath(view) == DeathCall::Release);
}

TEST_CASE("Recovery rules: a member on its way back comes to its tank, not to where it died", "[botrecovery]")
{
    CHECK(PointsAtTank(false, true, true, 370.0f));
    CHECK_FALSE(PointsAtTank(false, true, false, 5.0f));
    CHECK(PointsAtTank(false, false, false, 5.0f));
    // It stays while the tank is near it, and follows while somebody runs.
    CHECK_FALSE(PointsAtTank(true, true, true, POINT_FOLLOWS_YD));
    CHECK(PointsAtTank(true, true, true, POINT_FOLLOWS_YD + 1.0f));
    CHECK_FALSE(PointsAtTank(true, false, false, 90.0f));
}

TEST_CASE("Recovery rules: a raise under way is waited out when a new fight begins, however short the way back", "[botrecovery]")
{
    DeathView view;
    view.Keystone = true;
    view.PartyInCombat = true;
    view.Carrier = true;
    view.RunBackSec = 25.0f;
    view.DeadMs = 3000;
    CHECK(DecideDeath(view) == DeathCall::Release);
    view.RaiserComes = true;
    CHECK(DecideDeath(view) == DeathCall::WaitRes);
}
