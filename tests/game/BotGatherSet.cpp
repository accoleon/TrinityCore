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
#include "BotGatherSet.h"

using namespace BotGatherSet;

namespace
{
    /// Packs worth \a worth whose danger adds up to at most \a limit; \a linked come together.
    struct Hall
    {
        std::vector<double> Worth;
        std::vector<double> Danger;
        double Limit = 1.0;
        Packs Linked = {};
        std::size_t Asked = 0;
        std::set<std::size_t> InTheWay = {};      // the tank cannot walk past these

        Question Ask()
        {
            Question question;
            question.Worth = Worth;
            question.Close = [this](Packs const& packs)
            {
                Packs out = packs;
                for (std::size_t const pack : Linked)
                    if (packs.count(pack))
                        out.insert(Linked.begin(), Linked.end());
                return out;
            };
            question.Walkable = [this](Packs const& packs)
            {
                for (std::size_t const pack : InTheWay)
                    if (!packs.count(pack) && *packs.rbegin() > pack)
                        return false;
                return true;
            };
            question.Fits = [this](Packs const& packs)
            {
                ++Asked;
                double danger = 0.0;
                for (std::size_t const pack : packs)
                    danger += Danger[pack];
                return danger <= Limit;
            };
            return question;
        }
    };
}

TEST_CASE("BotGatherSet: the dangerous pack is left for its own pull", "[bots][gather]")
{
    Hall hall{ { 3, 1, 4, 5 }, { 0.2, 0.9, 0.2, 0.3 } };
    // The route's order stops at the second pack; without it all the others fit.
    CHECK(Best(hall.Ask(), { 0 }, { 0 }, { 0, 1 }) == Packs{ 0, 2, 3 });
    // The pack that broke the limit is not the dangerous one: an earlier one is left out.
    CHECK(Best(hall.Ask(), { 0 }, { 0, 1 }, { 0, 1, 2 }) == Packs{ 0, 2, 3 });
}

TEST_CASE("BotGatherSet: the route's order stays when no set is worth more", "[bots][gather]")
{
    Hall hall{ { 3, 4, 2 }, { 0.4, 0.5, 0.6 } };
    CHECK(Best(hall.Ask(), { 0 }, { 0, 1 }, { 0, 1, 2 }) == Packs{ 0, 1 });
    // The head's pack is taken in any case.
    Hall head{ { 1, 5, 5 }, { 0.9, 0.5, 0.5 } };
    CHECK(Best(head.Ask(), { 0 }, { 0 }, { 0, 1 }) == Packs{ 0 });
}

TEST_CASE("BotGatherSet: packs that assist each other come or stay together", "[bots][gather]")
{
    Hall hall{ { 3, 1, 4, 5 }, { 0.2, 0.9, 0.2, 0.3 }, 1.0, { 1, 2 } };
    CHECK(Best(hall.Ask(), { 0 }, { 0 }, { 0, 1, 2 }) == Packs{ 0, 3 });
}

TEST_CASE("BotGatherSet: nothing is taken past a pack the tank's way leads through", "[bots][gather]")
{
    Hall hall{ { 3, 1, 4, 5 }, { 0.2, 0.9, 0.2, 0.3 } };
    hall.InTheWay = { 1 };
    CHECK(Best(hall.Ask(), { 0 }, { 0 }, { 0, 1 }) == Packs{ 0 });
    CHECK(hall.Asked == 0);
}

TEST_CASE("BotGatherSet: a long route asks a bounded number of fights", "[bots][gather]")
{
    Hall hall{ std::vector<double>(40, 1.0), std::vector<double>(40, 0.2) };
    Packs const best = Best(hall.Ask(), { 0 }, { 0, 1, 2, 3, 4 }, { 0, 1, 2, 3, 4, 5 });
    CHECK(best.size() == 5);
    CHECK(hall.Asked <= MAX_ASKED);
}

TEST_CASE("BotGatherSet: a pack left out behind the stand costs the walk back to it", "[bots][gather]")
{
    // The whole gather is a little too much. The third pack has the least health, but the last one is the one the party walks to anyway.
    Hall hall{ { 8, 5, 3, 4, 4 }, { 0.2, 0.2, 0.25, 0.2, 0.2 } };
    Question question = hall.Ask();
    CHECK(Best(question, { 0 }, { 0, 1, 2, 3 }, { 0, 1, 2, 3, 4 }) == Packs{ 0, 1, 3, 4 });
    question.WalkBack = { 6, 6, 6, 6, 6 };
    CHECK(Best(question, { 0 }, { 0, 1, 2, 3 }, { 0, 1, 2, 3, 4 }) == Packs{ 0, 1, 2, 3 });
    // A pack much worth is still taken past a small one a few steps back.
    question.WalkBack = { 1, 1, 1, 1, 1 };
    question.Worth[4] = 9;
    CHECK(Best(question, { 0 }, { 0, 1, 2, 3 }, { 0, 1, 2, 3, 4 }) == Packs{ 0, 1, 3, 4 });
}

TEST_CASE("BotGatherSet: the packs of a pull rank along the walk, not from where the puller decides", "[bots][gather]")
{
    using BotGatherSet::InWalkOrder;
    using BotGatherSet::Place;
    // The snow field's last pull: the patrolling Avatar, three Frostfangs, two Frigid Maulers.
    std::vector<std::vector<Place>> const packs{ { { 4478.2f, -5497.8f } }, { { 4475.8f, -5519.9f }, { 4481.1f, -5523.3f }, { 4478.2f, -5521.6f } },
        { { 4500.8f, -5537.2f }, { 4504.2f, -5540.9f } } };
    // From the pack before it the Frostfangs come first, though the Avatar is nearer to the puller in the valley.
    Place at{ 4439.7f, -5520.3f };
    REQUIRE(InWalkOrder(packs, at) == std::vector<std::size_t>{ 1, 0, 2 });
    REQUIRE(at == Place{ 4500.8f, -5537.2f });
    Place valley{ 4231.0f, -5454.0f };
    REQUIRE(InWalkOrder(packs, valley).front() == 0);
    // Without packs the walk stays where it is.
    Place none{ 1.0f, 2.0f };
    REQUIRE(InWalkOrder({}, none).empty());
    REQUIRE(none == Place{ 1.0f, 2.0f });
}
