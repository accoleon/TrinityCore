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
#include "BotInstanceController.h"
#include "BotRunTick.h"

using namespace BotRunTick;

namespace
{
    ObjectGuid Bot(uint64 counter)
    {
        return ObjectGuid::Create<HighGuid::Player>(counter);
    }
}

TEST_CASE("BotRunTick stamp: the first claim of a world tick runs, the rest of the tick skips", "[BotRunTick]")
{
    Stamp stamp;
    CHECK(stamp.Claim(1000));         // the first member of tick 1000
    CHECK_FALSE(stamp.Claim(1000));   // the second member of the same tick
    CHECK_FALSE(stamp.Claim(1000));   // and the fifth
    CHECK(stamp.Claim(1017));         // the next world tick
    CHECK_FALSE(stamp.Claim(1017));
    CHECK(stamp.Claim(1000));         // a different tick value is a new tick, whatever its order
    CHECK(stamp.TickMs == 1000);
}

TEST_CASE("BotRunTick stamp: a zero game time stamps nothing", "[BotRunTick]")
{
    Stamp stamp;
    CHECK(stamp.Claim(0));
    CHECK(stamp.Claim(0));
    CHECK(stamp.Claim(5));
    CHECK_FALSE(stamp.Claim(5));
}

TEST_CASE("BotRunTick stamp: one stamp per piece of bookkeeping", "[BotRunTick]")
{
    // The sync book, the completion and the pack are claimed apart: a member that returned before the pack
    // (a crossing, a wipe) leaves the pack to the next member of the same tick.
    Stamp sync;
    Stamp pack;
    CHECK(sync.Claim(40));       // member A syncs, then returns on its crossing
    CHECK_FALSE(sync.Claim(40)); // member B skips the sync ...
    CHECK(pack.Claim(40));       // ... and is the first to reach the pack
    CHECK_FALSE(pack.Claim(40));
}

TEST_CASE("BotRunTick member sync: a member's own unseen fact syncs the run again", "[BotRunTick]")
{
    // onRunMap, inBook, bookAlive, alive
    CHECK_FALSE(MemberSyncDue(true, true, true, true));     // nothing new: the tick's first sync stands
    CHECK_FALSE(MemberSyncDue(true, true, false, false));   // still dead: already booked
    CHECK(MemberSyncDue(true, true, true, false));          // died since the book saw it
    CHECK(MemberSyncDue(true, true, false, true));          // came back
    CHECK(MemberSyncDue(true, false, false, true));         // joined: not in the book yet
    CHECK(MemberSyncDue(false, true, true, true));          // off the run's map
}

TEST_CASE("BotRunTick view key: answers its own bot at its own generation only", "[BotRunTick]")
{
    ViewKey key;
    CHECK_FALSE(key.Answers(Bot(1), 0));   // no open view
    key.Bot = Bot(1);
    key.Generation = 7;
    key.Active = true;
    CHECK(key.Answers(Bot(1), 7));
    CHECK_FALSE(key.Answers(Bot(2), 7));            // another member's lookup goes to the registry
    CHECK_FALSE(key.Answers(Bot(1), 8));            // the index changed (a join, a leave, a controller made or removed)
    CHECK_FALSE(key.Answers(ObjectGuid::Empty, 7));
}

TEST_CASE("BotInstanceRegistry generation: every index change bumps it, a read does not", "[BotRunTick]")
{
    BotInstanceRegistry registry;
    uint64 generation = 0;
    CHECK(registry.FindForBot(Bot(1), generation) == nullptr);
    CHECK(generation == registry.Generation());

    uint64 const start = registry.Generation();
    CHECK(registry.FindForBot(Bot(1)) == nullptr);
    CHECK(registry.CountBot(Bot(1)) == 0);
    CHECK(registry.Generation() == start);   // lookups change nothing

    registry.IndexBot(Bot(1), 42);
    uint64 const indexed = registry.Generation();
    CHECK(indexed != start);

    uint64 read = 0;
    CHECK(registry.FindForBot(Bot(1), read) == nullptr);   // indexed to an instance with no controller
    CHECK(read == indexed);

    registry.UnindexBot(Bot(1), 41);   // not the bot's instance: nothing changes
    CHECK(registry.Generation() == indexed);

    registry.UnindexBot(Bot(1), 42);
    CHECK(registry.Generation() != indexed);
    CHECK(registry.CountBot(Bot(1)) == 0);

    // A view taken before the change no longer answers after it.
    ViewKey key{ Bot(1), indexed, true };
    CHECK_FALSE(key.Answers(Bot(1), registry.Generation()));
}

TEST_CASE("BotInstanceRegistry generation: only a real index change bumps it", "[BotRunTick]")
{
    BotInstanceRegistry registry;
    registry.IndexBot(Bot(1), 42);
    uint64 const indexed = registry.Generation();
    ViewKey key{ Bot(1), indexed, true };

    registry.IndexBot(Bot(1), 42);   // same instance again: nothing changed
    CHECK(registry.Generation() == indexed);
    CHECK(key.Answers(Bot(1), registry.Generation()));

    registry.IndexBot(Bot(1), 43);   // moved to another instance
    uint64 const moved = registry.Generation();
    CHECK(moved != indexed);
    CHECK_FALSE(key.Answers(Bot(1), moved));

    registry.UnindexBot(Bot(2), 43);   // a bot that was never indexed
    CHECK(registry.Generation() == moved);

    registry.GetOrCreate(43, 1);
    uint64 const created = registry.Generation();
    CHECK(created != moved);
    registry.GetOrCreate(43, 1);       // already there
    CHECK(registry.Generation() == created);
}
