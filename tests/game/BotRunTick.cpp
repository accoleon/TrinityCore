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
