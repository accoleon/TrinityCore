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

#include "BotRootBreak.h"

TEST_CASE("Root break: a cooldown waits until the walk out has to begin", "[BotRootBreak]")
{
    constexpr uint32 WALK_MS = 2000;
    REQUIRE_FALSE(BotRootBreak::Due(true, 4000, WALK_MS, 10000));
    REQUIRE(BotRootBreak::Due(true, int32(WALK_MS + BotRootBreak::REACTION_MS), WALK_MS, 10000));
    REQUIRE(BotRootBreak::Due(true, 1000, WALK_MS, 10000));
}

TEST_CASE("Root break: nothing to end or nothing to leave", "[BotRootBreak]")
{
    REQUIRE_FALSE(BotRootBreak::Due(false, 1000, 2000, 10000));
    REQUIRE_FALSE(BotRootBreak::Due(true, -1, 2000, 10000));
    REQUIRE_FALSE(BotRootBreak::Due(true, BotRootBreak::TOO_LATE_MS - 1, 2000, 10000));
}

TEST_CASE("Root break: a root that ends in time by itself keeps the cooldown", "[BotRootBreak]")
{
    REQUIRE_FALSE(BotRootBreak::Due(true, 2400, 2000, 300));
    REQUIRE(BotRootBreak::Due(true, 2400, 2000, 500));
    REQUIRE(BotRootBreak::Due(true, 2400, 2000, -1));
}

TEST_CASE("Root break: a member rooted outside its shelter", "[BotRootBreak]")
{
    using BotRootBreak::DueForShelter;
    // Eight seconds before the hazard the party still breaks the prison itself.
    REQUIRE_FALSE(DueForShelter(false, 8000, 2000, 10000));
    // The walk has to begin.
    REQUIRE(DueForShelter(false, 3500, 2000, 10000));
    REQUIRE(DueForShelter(false, 3500, 2000, -1));
    // The root ends in time by itself.
    REQUIRE_FALSE(DueForShelter(false, 3500, 2000, 400));
    // Under the hazard every root but the last moment of one is ended.
    REQUIRE(DueForShelter(true, 0, 2000, 5000));
    REQUIRE_FALSE(DueForShelter(true, 0, 2000, 1500));
}

namespace
{
    using BotRootBreak::Answer;
    using BotRootBreak::Answers;
    using BotRootBreak::Cost;
    using BotRootBreak::Prisoner;
    using BotRootBreak::Release;

    // Tank, healer, two melee, one at range, all held and in the strike.
    std::vector<Prisoner> Held()
    {
        std::vector<Prisoner> members(5);
        for (Prisoner& member : members)
            member.Held = member.InStrike = true;
        members[0].Tank = members[0].Melee = true;
        members[1].Healer = true;
        members[2].Melee = members[3].Melee = true;
        return members;
    }

    Release Own(std::size_t caster, uint32 spell, Cost price) { return { caster, spell, price }; }
    Release Freedom(std::size_t caster, bool both)
    {
        Release release{ caster, 1044, Cost::Free, true, both };
        for (std::size_t i = 0; i < 5; ++i)
            if (i != caster)
                release.InReach.push_back(i);
        return release;
    }

    Answer const* Of(std::vector<Answer> const& answers, std::size_t caster)
    {
        for (Answer const& answer : answers)
            if (answer.Caster == caster)
                return &answer;
        return nullptr;
    }
}

TEST_CASE("Root break: the cast that frees two goes to a member with none of its own", "[BotRootBreak]")
{
    std::vector<Answer> const answers = Answers(Held(), { Own(2, 227847, Cost::Damage), Freedom(1, true) }, 8000);
    REQUIRE(answers.size() == 2);
    REQUIRE(answers[0].Spell == 1044);
    REQUIRE(answers[0].Target == 4);
    REQUIRE(answers[0].Both);
    REQUIRE(Of(answers, 2)->Target == 2);
}

TEST_CASE("Root break: a paladin without the talent frees a member at range before itself", "[BotRootBreak]")
{
    std::vector<Prisoner> members = Held();
    REQUIRE(Of(Answers(members, { Freedom(1, false) }, 8000), 1)->Target == 1);
    members[1].Held = false;
    REQUIRE(Of(Answers(members, { Freedom(1, true) }, 8000), 1)->Target == 4);
    REQUIRE_FALSE(Of(Answers(members, { Freedom(1, true) }, 8000), 1)->Both);
    // The tank only when it is the last one held.
    for (std::size_t i = 1; i < 5; ++i)
        members[i].Held = false;
    REQUIRE(Of(Answers(members, { Freedom(1, true) }, 8000), 1)->Target == 0);
}

TEST_CASE("Root break: one cast for each prisoner and each caster", "[BotRootBreak]")
{
    std::vector<Answer> answers = Answers(Held(), { Own(2, 100, Cost::Free), Own(2, 227847, Cost::Damage) }, 8000);
    REQUIRE(answers.size() == 1);
    REQUIRE(answers[0].Spell == 227847);
    std::vector<Prisoner> members = Held();
    members[2].Freed = true;
    REQUIRE(Answers(members, { Own(2, 227847, Cost::Damage) }, 8000).empty());
    members = Held();
    members[2].PrisonPct = 15.0f;
    REQUIRE(Answers(members, { Own(2, 227847, Cost::Damage) }, 8000).empty());
}

TEST_CASE("Root break: an immunity is for the prisons the damage dealers do not break", "[BotRootBreak]")
{
    std::vector<Prisoner> members = Held();
    REQUIRE(Answers(members, { Own(3, 31224, Cost::Immunity) }, 8000).size() == 1);
    members[0].Held = members[4].Held = false;
    REQUIRE(Answers(members, { Own(3, 31224, Cost::Immunity) }, 8000).size() == 1);
    members[1].Held = false;
    REQUIRE(Answers(members, { Own(3, 31224, Cost::Immunity) }, 8000).empty());
}

TEST_CASE("Root break: what saves a life waits for the strike", "[BotRootBreak]")
{
    std::vector<Prisoner> members = Held();
    REQUIRE(Answers(members, { Own(1, 642, Cost::Life) }, 8000).empty());
    REQUIRE(Answers(members, { Own(1, 642, Cost::Life) }, -1).empty());
    REQUIRE(Answers(members, { Own(1, 642, Cost::Life) }, 4000).size() == 1);
    members[1].InStrike = false;
    REQUIRE(Answers(members, { Own(1, 642, Cost::Life) }, 4000).empty());
}

TEST_CASE("Root break: a tank keeps its form and its ground", "[BotRootBreak]")
{
    REQUIRE(Answers(Held(), { Own(0, 768, Cost::Form), Own(0, 1953, Cost::Moves) }, 4000).empty());
    REQUIRE(Answers(Held(), { Own(1, 768, Cost::Form) }, 8000).size() == 1);
}

TEST_CASE("Root break: a damage cooldown is kept for a prison about to land", "[BotRootBreak]")
{
    REQUIRE(BotRootBreak::KeepsForPrison(false, 5000));
    REQUIRE_FALSE(BotRootBreak::KeepsForPrison(true, 5000));
    REQUIRE_FALSE(BotRootBreak::KeepsForPrison(false, 12000));
    REQUIRE_FALSE(BotRootBreak::KeepsForPrison(false, -1));
}
