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

#include "ListUtils.h"

#include <forward_list>
#include <iterator>
#include <vector>

using namespace Trinity::Containers::Lists;

TEST_CASE("VisitPresent visits what a list held and still holds", "[ListUtils]")
{
    std::vector<int> visited;

    SECTION("an empty list has no visit")
    {
        VisitPresent(std::forward_list<int>(), [&](int value) { visited.push_back(value); });
        CHECK(visited.empty());
    }

    SECTION("a visit that removes two neighbours, as an aura with two effects of a type does")
    {
        std::forward_list<int> list = { 1, 2, 3 };
        VisitPresent(list, [&](int value)
        {
            visited.push_back(value);
            if (value == 1)
            {
                RemoveUnique(list, 1);
                RemoveUnique(list, 2);
            }
        });
        CHECK(visited == std::vector<int>{ 1, 3 });
        CHECK(list == std::forward_list<int>{ 3 });
    }

    SECTION("a visit that removes every value")
    {
        std::forward_list<int> list = { 1, 2, 3 };
        VisitPresent(list, [&](int value) { visited.push_back(value); list.clear(); });
        CHECK(visited == std::vector<int>{ 1 });
    }

    SECTION("a removal that adds another value each time ends")
    {
        std::forward_list<int> list = { 1, 2 };
        int next = 10;
        VisitPresent(list, [&](int value)
        {
            visited.push_back(value);
            RemoveUnique(list, value);
            list.push_front(next++);
        });
        CHECK(visited == std::vector<int>{ 1, 2 });
        CHECK(std::distance(list.begin(), list.end()) == 2);
    }
}
