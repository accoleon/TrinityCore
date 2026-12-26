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
#include "BotAssistRules.h"

using namespace BotAssistRules;

TEST_CASE("BotAssistRules: a creature that attacks nobody is left while another hits a member", "[bots][assist]")
{
    IdleView view;
    CHECK(LeavesIdle(view, true));
    CHECK_FALSE(LeavesIdle(view, false));
    view.HasVictim = true;
    CHECK_FALSE(LeavesIdle(view, true));
}

TEST_CASE("BotAssistRules: a prison around a member is kept before the first hit on it", "[bots][assist]")
{
    IdleView prison;
    prison.KillFirst = true;
    prison.HoldsMember = true;
    CHECK(KilledWhileIdle(prison));
    CHECK_FALSE(LeavesIdle(prison, true));
    // Without a guide line it is an idle summon.
    prison.KillFirst = false;
    CHECK(LeavesIdle(prison, true));
}

TEST_CASE("BotAssistRules: a kill-first creature is kept in combat, not before its pull", "[bots][assist]")
{
    IdleView view;
    view.KillFirst = true;
    CHECK(LeavesIdle(view, true));
    view.InCombat = true;
    CHECK_FALSE(LeavesIdle(view, true));
}

TEST_CASE("BotAssistRules: a priority add and an accepted order's target are kept", "[bots][assist]")
{
    IdleView view;
    view.PriorityAdd = true;
    CHECK_FALSE(LeavesIdle(view, true));
    view.PriorityAdd = false;
    view.Ordered = true;
    CHECK_FALSE(LeavesIdle(view, true));
    CHECK_FALSE(KilledWhileIdle(view));
}

TEST_CASE("BotAssistRules: the threat on a rooted kill-first creature without a swing holds nobody off it", "[bots][assist]")
{
    IdleView view;
    view.HasVictim = true;
    view.KillFirst = true;
    view.InCombat = true;
    CHECK_FALSE(NeedsNoThreat(view));
    view.Harmless = true;
    CHECK(NeedsNoThreat(view));
    view.InCombat = false;
    CHECK_FALSE(NeedsNoThreat(view));
    view.InCombat = true;
    view.KillFirst = false;
    CHECK_FALSE(NeedsNoThreat(view));
}

TEST_CASE("BotAssistRules: a member whose place is held strikes what it reaches from there", "[bots][assist]")
{
    HeldSpotView boss;
    boss.InReach = true;
    boss.Health = 1000;
    HeldSpotView core;
    core.Ordered = true;
    core.Held = true;
    core.Health = 100;
    CHECK(HeldSpotPick({}) == -1);
    CHECK(HeldSpotPick({ core, boss }) == 1);           // the ordered one is out of reach
    core.InReach = true;
    CHECK(HeldSpotPick({ core, boss }) == 0);
    core.Ordered = false;
    CHECK(HeldSpotPick({ boss, core }) == 1);           // no order: the one it strikes
    core.Held = false;
    CHECK(HeldSpotPick({ core, boss }) == 1);           // neither: the most health
    boss.InReach = core.InReach = false;
    CHECK(HeldSpotPick({ core, boss }) == -1);
    core.Held = true;
    CHECK(HeldSpotPick({ core, boss }) == 0);
    // One the guide names goes before the one it strikes, not before the ordered one, and only within reach.
    HeldSpotView named;
    named.Focus = true;
    named.Health = 10;
    CHECK(HeldSpotPick({ core, named }) == 0);
    named.InReach = core.InReach = true;
    CHECK(HeldSpotPick({ core, named }) == 1);
    core.Ordered = true;
    CHECK(HeldSpotPick({ core, named }) == 0);
    // The prison that keeps it in a strike goes before all of them, within reach.
    HeldSpotView prison;
    prison.Frees = true;
    CHECK(HeldSpotPick({ core, named, prison }) == 0);
    prison.InReach = true;
    CHECK(HeldSpotPick({ core, named, prison }) == 2);
    // Of the others the first of the member's strike order, before the one with the most health, not before the one it strikes.
    HeldSpotView gatherer, matriarch;
    gatherer.InReach = matriarch.InReach = true;
    gatherer.Health = 1000;
    matriarch.Health = 100;
    matriarch.Before = 2;
    gatherer.Before = 1;
    CHECK(HeldSpotPick({ gatherer, matriarch }) == 1);
    gatherer.Held = true;
    CHECK(HeldSpotPick({ gatherer, matriarch }) == 0);
}

TEST_CASE("BotAssistRules: a damage dealer waits for the tank's first strike on a pack that ran at the tank", "[bots][assist]")
{
    CHECK(WaitsForTankStrike(true, 3, 3, 0, 3000));
    CHECK(WaitsForTankStrike(true, 2, 3, 2999, 3000));
    CHECK_FALSE(WaitsForTankStrike(true, 3, 3, 3000, 3000));    // the window is over
    CHECK_FALSE(WaitsForTankStrike(true, 0, 3, 0, 3000));       // the tank struck them all
    CHECK_FALSE(WaitsForTankStrike(true, 1, 10, 0, 3000));      // one arrival at a held pack
    CHECK_FALSE(WaitsForTankStrike(false, 3, 3, 0, 3000));      // the target attacks a member
    CHECK_FALSE(WaitsForTankStrike(true, 1, 1, 0, 0));          // no window configured
}

TEST_CASE("BotAssistRules: a target that cannot be struck is left only for another one in reach", "[bots][assist]")
{
    CHECK(SetsAside(false, false, true));
    CHECK_FALSE(SetsAside(false, false, false));
    CHECK_FALSE(SetsAside(true, false, true));
    CHECK_FALSE(SetsAside(false, true, true));
    // A summoner is looked at again sooner.
    CHECK(AsideMs(true) < AsideMs(false));
}

TEST_CASE("BotAssistRules: a creature only flagged for the fight does not answer it", "[bots][assist]")
{
    CHECK_FALSE(AnswersFight(true, false));
    CHECK(AnswersFight(true, true));
    CHECK(AnswersFight(false, false));                  // a totem or trigger has no threat list to read
}

TEST_CASE("BotAssistRules: the combat with a flagged creature ends once nobody strikes at it", "[bots][assist]")
{
    CHECK(EndsFlagged(false, false, FLAGGED_MS));
    CHECK_FALSE(EndsFlagged(false, false, FLAGGED_MS - 1));
    CHECK_FALSE(EndsFlagged(false, true, 10 * FLAGGED_MS));     // the puller walks to it
    CHECK_FALSE(EndsFlagged(true, false, 10 * FLAGGED_MS));
}

TEST_CASE("BotAssistRules: an ordered target is taken and kept by the same test", "[bots][assist]")
{
    for (bool const fought : { false, true })
        for (bool const mayOpen : { false, true })
        {
            HeldView view;
            view.Ordered = true;
            view.Fought = fought;
            view.MayOpen = mayOpen;
            CHECK(TakesOrdered(fought, mayOpen) == KeepsTarget(view));
        }
    HeldView view;
    view.MayOpen = true;
    CHECK_FALSE(KeepsTarget(view));                     // no order names it and nobody fights it
}

TEST_CASE("BotAssistRules: the tank keeps a creature with a member on its threat list", "[bots][assist]")
{
    HeldView view;
    view.Threatened = true;
    CHECK_FALSE(KeepsTarget(view));
    view.Tank = true;
    CHECK(KeepsTarget(view));
}

TEST_CASE("BotAssistRules: a creature of a gathered pack is taken and dropped by the same test", "[bots][assist]")
{
    GatheredView const all{ true, true, false, true, true, true };
    CHECK(GatheredOf(all) == Gathered::Strike);
    for (uint32 bits = 0; bits < 64; ++bits)
    {
        GatheredView const view{ (bits & 1) != 0, (bits & 2) != 0, (bits & 4) != 0, (bits & 8) != 0, (bits & 16) != 0, (bits & 32) != 0 };
        Gathered const state = GatheredOf(view);
        // What a pick takes is never dropped, and what fails the pick's test for the whole time always is.
        CHECK(TakesGathered(state) == KeepsGathered(state, GATHERED_KEEP_MS));
        if (TakesGathered(state))
            CHECK(KeepsGathered(state, 0));
        else
            CHECK(KeepsGathered(state, GATHERED_KEEP_MS - 1) == view.Attackable);
    }
}

TEST_CASE("BotAssistRules: a creature at the edge of reach is held, not taken and dropped each tick", "[bots][assist]")
{
    uint32 failMs = 0;
    uint32 drops = 0;
    bool held = false;
    for (uint32 now = 1; now <= 1000; now += 10)
    {
        Gathered const state = (now / 10) % 2 ? Gathered::OutOfReach : Gathered::Strike;
        failMs = TakesGathered(state) ? 0 : failMs ? failMs : now;
        if (held && !KeepsGathered(state, failMs ? now - failMs : 0))
        {
            held = false;
            ++drops;
        }
        held = held || TakesGathered(state);
    }
    CHECK(held);
    CHECK(drops == 0);
}

TEST_CASE("BotAssistRules: an escape does not take the enemy whose ground it leaves", "[bots][assist]")
{
    CHECK(BotAssistRules::EscapePassesOver(true, true, false));
    CHECK_FALSE(BotAssistRules::EscapePassesOver(true, true, true));    // the enemy it strikes already
    CHECK_FALSE(BotAssistRules::EscapePassesOver(true, false, false));
    CHECK_FALSE(BotAssistRules::EscapePassesOver(false, true, false));
}

TEST_CASE("BotAssistRules: a step out of a danger does not change an ordered target", "[bots][assist]")
{
    CHECK(KeepsOrder(true, true, false, false, 0));
    CHECK_FALSE(KeepsOrder(true, true, false, false, ORDER_KEEP_MS));   // it stays out of reach: it strikes what it reaches
    CHECK_FALSE(KeepsOrder(true, false, false, false, 0));              // on its way to the ordered one it strikes what it passes
    CHECK_FALSE(KeepsOrder(false, true, false, false, 0));
    CHECK_FALSE(KeepsOrder(true, true, false, true, 0));                // its own prison first
}

TEST_CASE("BotAssistRules: tank and healer strike the enemy that would be left at the end", "[bots][assist]")
{
    // The priority enemy at half its health, the one like it untouched.
    CHECK(LeavesForHealthiest(17.0, 34.0));
    CHECK_FALSE(LeavesForHealthiest(34.0, 34.0));
    CHECK_FALSE(LeavesForHealthiest(30.0, 34.0));   // alike enemies do not pull them to and fro
    CHECK(LeavesForHealthiest(0.0, 1.0));           // nothing in reach is struck yet
    CHECK(TankIsFree(false, false));
    CHECK_FALSE(TankIsFree(true, false));           // a creature on another member first
    CHECK_FALSE(TankIsFree(false, true));           // its own is about to leave it
}
