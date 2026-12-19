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
#include "ClientGuidSet.h"
#include <algorithm>
#include <random>
#include <unordered_set>

namespace
{
    ObjectGuid GuidOf(uint32 n)
    {
        return ObjectGuid::Create<HighGuid::Creature>(0, 1000 + n % 7, n);
    }

    std::vector<ObjectGuid> Sorted(std::vector<ObjectGuid> v)
    {
        std::sort(v.begin(), v.end());
        return v;
    }
}

// The VisibleNotifier pass as it ran on a copy of the client set: visited GUIDs leave the copy, what stays in the copy
// at the end is out of range. The mark scheme must give the same out-of-range GUIDs and the same final set.
TEST_CASE("ClientGuidSet: a marked pass erases what a copied pass erased", "[visibility]")
{
    std::mt19937 rng(1869);
    for (int round = 0; round < 300; ++round)
    {
        GuidUnorderedSet reference;
        ClientGuidSet marked;
        uint32 const universe = 400;
        std::uniform_int_distribution<uint32> guidOf(0, universe - 1);
        std::uniform_int_distribution<int> percent(0, 99);

        for (int pass = 0; pass < 5; ++pass)
        {
            // between passes: other code inserts and erases (forced visibility updates, destroy for nearby players)
            for (int k = 0; k < 40; ++k)
            {
                ObjectGuid guid = GuidOf(guidOf(rng));
                if (percent(rng) < 60)
                {
                    reference.insert(guid);
                    marked.insert(guid);
                }
                else
                {
                    REQUIRE(reference.erase(guid) == marked.erase(guid));
                }
            }

            GuidUnorderedSet copy = reference;
            uint32 visitPass = marked.BeginVisit();
            // the grid walk visits objects in range: some were at the client, some become visible, some leave
            for (int k = 0; k < 250; ++k)
            {
                ObjectGuid guid = GuidOf(guidOf(rng));
                copy.erase(guid);
                marked.MarkVisited(guid, visitPass);
                bool atClient = reference.contains(guid);
                REQUIRE(atClient == marked.contains(guid));
                int roll = percent(rng);
                if (atClient && roll < 20)
                {
                    reference.erase(guid);
                    marked.erase(guid);
                }
                else if (!atClient && roll < 50)
                {
                    reference.insert(guid);
                    marked.insert(guid);
                }
            }

            // transports: a passenger at the client that the walk did not reach is visited here
            ObjectGuid passenger = GuidOf(guidOf(rng));
            REQUIRE((copy.erase(passenger) > 0) == marked.TakeUnvisited(passenger, visitPass));

            std::vector<ObjectGuid> expectedOut(copy.begin(), copy.end());
            for (ObjectGuid const& guid : expectedOut)
                reference.erase(guid);
            std::vector<ObjectGuid> out = marked.EraseUnvisited(visitPass);
            REQUIRE(Sorted(out) == Sorted(expectedOut));

            std::vector<ObjectGuid> finalReference(reference.begin(), reference.end());
            std::vector<ObjectGuid> finalMarked(marked.begin(), marked.end());
            REQUIRE(Sorted(finalMarked) == Sorted(finalReference));
            REQUIRE(marked.size() == reference.size());
        }
    }
}

TEST_CASE("ClientGuidSet: an entry inserted during a pass is kept, one inserted before it is not", "[visibility]")
{
    ClientGuidSet set;
    set.insert(GuidOf(1));
    uint32 pass = set.BeginVisit();
    set.insert(GuidOf(2));
    CHECK_FALSE(set.insert(GuidOf(1)));   // an existing entry keeps its generation
    std::vector<ObjectGuid> out = set.EraseUnvisited(pass);
    REQUIRE(out.size() == 1);
    CHECK(out[0] == GuidOf(1));
    CHECK(set.contains(GuidOf(2)));
    CHECK_FALSE(set.contains(GuidOf(1)));
}

TEST_CASE("ClientGuidSet: a nested pass does not make the outer pass drop what the nested one visited", "[visibility]")
{
    ClientGuidSet set;
    set.insert(GuidOf(1));
    set.insert(GuidOf(2));
    uint32 outer = set.BeginVisit();
    uint32 nested = set.BeginVisit();
    set.MarkVisited(GuidOf(1), nested);
    set.MarkVisited(GuidOf(2), nested);
    CHECK(set.EraseUnvisited(nested).empty());
    set.MarkVisited(GuidOf(1), outer);   // keeps the higher generation
    CHECK(set.EraseUnvisited(outer).empty());
    CHECK(set.size() == 2);
}
