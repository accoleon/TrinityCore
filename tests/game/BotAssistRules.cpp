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
