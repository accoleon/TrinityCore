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
#include "AuraClock.h"

using Trinity::AuraClock;

namespace
{
    void Look(AuraClock& clock, std::initializer_list<uint32> moments)
    {
        clock.BeginLook();
        for (uint32 moment : moments)
            clock.AddMoment(moment);
        clock.EndUpdate();
    }
}

TEST_CASE("AuraClock asks for a look in the update that reaches the first moment", "[aura]")
{
    TimePoint const now = TimePoint() + Seconds(100);
    AuraClock clock;
    clock.BeginUpdate(10);
    // nothing has been looked at yet
    CHECK(clock.IsLookDue(now));
    Look(clock, { 500, 40, 3000 });

    uint32 updates = 0;
    do
    {
        clock.BeginUpdate(10);
        ++updates;
        if (clock.IsLookDue(now))
            break;
        clock.EndUpdate();
    } while (updates < 100);
    CHECK(updates == 3);
    CHECK(clock.HasReached(40));
    CHECK_FALSE(clock.HasReached(41));
}

TEST_CASE("AuraClock shows readers the moment before the running update", "[aura]")
{
    AuraClock clock;
    clock.BeginUpdate(10);
    clock.EndUpdate();
    clock.BeginUpdate(50);
    CHECK(clock.GetNow() == 10);
    CHECK(clock.GetEnd() == 60);
    CHECK(clock.GetElapsedSince(4) == 6);
    // an aura already counted to the end of the running update has no time left to count
    CHECK(clock.GetElapsedSince(clock.GetEnd()) == 0);
    clock.EndUpdate();
    CHECK(clock.GetElapsedSince(4) == 56);
}

TEST_CASE("AuraClock looks again after a change, also after one made during a look", "[aura]")
{
    TimePoint const now = TimePoint() + Seconds(100);
    AuraClock clock;
    clock.BeginUpdate(10);
    clock.BeginLook();
    clock.MarkChanged();
    clock.EndUpdate();
    clock.BeginUpdate(10);
    CHECK(clock.IsLookDue(now));
    Look(clock, {});
    clock.BeginUpdate(10);
    CHECK_FALSE(clock.IsLookDue(now));
}

TEST_CASE("AuraClock stays due after a look when an aura has to go", "[aura]")
{
    TimePoint const now = TimePoint() + Seconds(100);
    AuraClock clock;
    clock.BeginUpdate(10);
    clock.BeginLook();
    clock.AddMoment(clock.GetEnd() + 1);
    CHECK_FALSE(clock.IsLookDue(now));
    // an aura that ran out asks for the moment of the update itself
    clock.AddMoment(clock.GetEnd());
    CHECK(clock.IsLookDue(now));

    clock.BeginLook();
    clock.AddMoment(clock.GetEnd() + 500);
    CHECK_FALSE(clock.IsLookDue(now));
    // an aura looked at before ends through the work of another one
    clock.MarkChanged();
    CHECK(clock.IsLookDue(now));
}

TEST_CASE("AuraClock asks for a look when stacks drop by game time", "[aura]")
{
    TimePoint const now = TimePoint() + Seconds(100);
    AuraClock clock;
    clock.BeginLook();
    clock.AddStackDrop(now + Seconds(2));
    clock.AddStackDrop(now + Seconds(1));
    clock.EndUpdate();
    clock.BeginUpdate(10);
    CHECK_FALSE(clock.IsLookDue(now + Milliseconds(999)));
    CHECK(clock.IsLookDue(now + Seconds(1)));
}

TEST_CASE("AuraClock runs over the end of its counter", "[aura]")
{
    TimePoint const now = TimePoint() + Seconds(100);
    AuraClock clock;
    for (int i = 0; i < 4; ++i)
    {
        clock.BeginUpdate(i < 3 ? AuraClock::MAX_WAIT : AuraClock::MAX_WAIT - 20);
        clock.EndUpdate();
    }
    REQUIRE(clock.GetNow() == uint32(-20));
    clock.BeginUpdate(10);
    Look(clock, { clock.GetEnd() + 30 });
    clock.BeginUpdate(20);
    CHECK_FALSE(clock.IsLookDue(now));
    clock.EndUpdate();
    CHECK(clock.GetElapsedSince(uint32(-10)) == 20);
    clock.BeginUpdate(10);
    CHECK(clock.IsLookDue(now));
}

TEST_CASE("AuraClock puts repeated work of one unit on one beat", "[aura]")
{
    STATIC_CHECK(AuraClock::GetWaitForBeat(0, 0, 500) == 500);
    STATIC_CHECK(AuraClock::GetWaitForBeat(1, 0, 500) == 499);
    STATIC_CHECK(AuraClock::GetWaitForBeat(499, 0, 500) == 1);
    for (uint32 phase : { 0u, 37u, 499u, 123456u })
        for (uint32 moment = 0; moment < 1500; moment += 7)
        {
            uint32 const wait = AuraClock::GetWaitForBeat(moment, phase, 500);
            CHECK(wait >= 1);
            CHECK(wait <= 500);
            CHECK((moment + wait + phase) % 500 == 0);
        }
}
