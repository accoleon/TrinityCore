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
#include "SpellAuras.h"

TEST_CASE("Aura::IsIdleUpdate takes only updates with nothing to do", "[aura]")
{
    // a permanent aura (duration -1) with no periodic effect, between target map refreshes
    CHECK(Aura::IsIdleUpdate(-1, 0, false, 500, 10));
    CHECK(Aura::IsIdleUpdate(-1, 0, false, 11, 10));
    // an expired aura (duration 0): Aura::Update does nothing for it either
    CHECK(Aura::IsIdleUpdate(0, 0, false, 500, 10));

    // the target map refresh is due: the full update runs it (UpdateOwner refreshes at interval <= diff)
    CHECK_FALSE(Aura::IsIdleUpdate(-1, 0, false, 10, 10));
    CHECK_FALSE(Aura::IsIdleUpdate(-1, 0, false, 0, 10));
    CHECK_FALSE(Aura::IsIdleUpdate(-1, 0, false, -5, 10));
    // a running duration counts down
    CHECK_FALSE(Aura::IsIdleUpdate(1, 0, false, 500, 10));
    CHECK_FALSE(Aura::IsIdleUpdate(30000, 0, false, 500, 10));
    // any periodic effect ticks (effect 0 and the last effect index)
    CHECK_FALSE(Aura::IsIdleUpdate(-1, 1u, false, 500, 10));
    CHECK_FALSE(Aura::IsIdleUpdate(-1, 1u << 31, false, 500, 10));
    // removed applications are freed by the full update
    CHECK_FALSE(Aura::IsIdleUpdate(-1, 0, true, 500, 10));
}

TEST_CASE("Aura::IsIdleUpdate is a compile-time predicate", "[aura]")
{
    static_assert(Aura::IsIdleUpdate(-1, 0, false, 500, 10));
    static_assert(!Aura::IsIdleUpdate(-1, 0, false, 500, 500));
    SUCCEED();
}

TEST_CASE("Aura::IsCountdownUpdate takes only updates in which no timer runs out", "[aura]")
{
    CHECK(Aura::IsCountdownUpdate(30000, 0, false, 10));
    CHECK(Aura::IsCountdownUpdate(11, 11, false, 10));

    // the duration ends in this update, has ended, or there is none
    CHECK_FALSE(Aura::IsCountdownUpdate(10, 0, false, 10));
    CHECK_FALSE(Aura::IsCountdownUpdate(0, 0, false, 10));
    CHECK_FALSE(Aura::IsCountdownUpdate(-1, 0, false, 10));
    // the cost per second is due
    CHECK_FALSE(Aura::IsCountdownUpdate(30000, 10, false, 10));
    CHECK_FALSE(Aura::IsCountdownUpdate(30000, -5, false, 10));
    // stacks drop by clock time
    CHECK_FALSE(Aura::IsCountdownUpdate(30000, 0, true, 10));
}
