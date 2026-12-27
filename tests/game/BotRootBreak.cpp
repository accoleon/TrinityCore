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
    REQUIRE(BotRootBreak::Due(true, int32(WALK_MS + BotRootBreak::LastStepMs()), WALK_MS, 10000));
    REQUIRE(BotRootBreak::Due(true, 1000, WALK_MS, 10000));
}

TEST_CASE("Root break: nothing to end or nothing to leave", "[BotRootBreak]")
{
    REQUIRE_FALSE(BotRootBreak::Due(false, 1000, 2000, 10000));
    REQUIRE_FALSE(BotRootBreak::Due(true, -1, 2000, 10000));
    REQUIRE_FALSE(BotRootBreak::Due(true, int32(BotTurn::LengthMs()) - 1, 2000, 10000));
}

TEST_CASE("Root break: a root that ends in time by itself keeps the cooldown", "[BotRootBreak]")
{
    REQUIRE_FALSE(BotRootBreak::Due(true, 2400, 2000, 300));
    REQUIRE(BotRootBreak::Due(true, 2400, 2000, 500));
    REQUIRE(BotRootBreak::Due(true, 2400, 2000, -1));
}

TEST_CASE("Root break: the heal under way gives way to the freeing cast the strike leaves no time for", "[BotRootBreak]")
{
    using BotRootBreak::FinishesHeal;
    // The strike lands 1.2 s from now, the heal has 0.9 s left: after it the member no longer gets out.
    REQUIRE_FALSE(FinishesHeal(930, true, 1188, 1000));
    REQUIRE_FALSE(FinishesHeal(930, true, 1900, 1000));
    REQUIRE(FinishesHeal(930, true, 1930 + int32(BotTurn::LengthMs()), 1000));
    // Outside the strike, with none known, or with one too near to leave the heal is worth more.
    REQUIRE(FinishesHeal(930, false, 1188, 1000));
    REQUIRE(FinishesHeal(930, true, -1, 1000));
    REQUIRE(FinishesHeal(930, true, 400, 1000));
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
    // Under the hazard every root is ended that outlasts the cast to end it.
    REQUIRE(DueForShelter(true, 0, 2000, 5000));
    REQUIRE_FALSE(DueForShelter(true, 0, 2000, 1000));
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

TEST_CASE("Root break: a member the cast does not reach leaves it to another prisoner", "[BotRootBreak]")
{
    // The ranged member stands past the edge of an area no cast crosses: the paladin frees a member it reaches, or itself.
    Release freedom = Freedom(1, true);
    std::erase(freedom.InReach, std::size_t(4));
    std::vector<Answer> const answers = Answers(Held(), { freedom }, 6000);
    REQUIRE(answers.size() == 1);
    CHECK(answers[0].Target != 4);
    CHECK(answers[0].Both);
    freedom.InReach.clear();
    std::vector<Answer> const own = Answers(Held(), { freedom }, 6000);
    REQUIRE(own.size() == 1);
    CHECK(own[0].Target == 1);
    // A refusal for the place of the two is asked again, any other one is not.
    CHECK(BotRootBreak::AsksAgain(SPELL_FAILED_VISION_OBSCURED));
    CHECK(BotRootBreak::AsksAgain(SPELL_FAILED_OUT_OF_RANGE));
    CHECK_FALSE(BotRootBreak::AsksAgain(SPELL_FAILED_NOT_READY));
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

TEST_CASE("Root break: an immunity frees its caster before a strike the party leaves it in", "[BotRootBreak]")
{
    std::vector<Prisoner> members = Held();
    members[0].Held = members[1].Held = members[4].Held = false;
    std::vector<Release> const cloak = { Own(3, 31224, Cost::Immunity) };
    // The party still breaks both prisons in time, and with no strike coming the cooldown is kept.
    REQUIRE(Answers(members, cloak, BotRootBreak::ImmunityMs(members[3]) + 1).empty());
    REQUIRE(Answers(members, cloak, -1).empty());
    REQUIRE(Answers(members, cloak, BotRootBreak::ImmunityMs(members[3])).size() == 1);
    // Out of the strike it waits for its prison to break.
    members[3].InStrike = false;
    REQUIRE(Answers(members, cloak, 2000).empty());
    members[3].InStrike = true;
    // A tank stands in the strike in any case.
    members[3].Tank = true;
    REQUIRE(Answers(members, cloak, 2000).empty());
}

TEST_CASE("Root break: a nearly broken prison is not waited for as the strike lands", "[BotRootBreak]")
{
    std::vector<Prisoner> members = Held();
    members[0].Held = members[1].Held = members[4].Held = false;
    members[3].PrisonPct = 14.0f;
    std::vector<Release> const cloak = { Own(3, 31224, Cost::Immunity) };
    REQUIRE(Answers(members, cloak, BotRootBreak::ImmunityMs(members[3])).empty());
    REQUIRE(Answers(members, cloak, BotRootBreak::LastCastMs(members[3])).size() == 1);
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

TEST_CASE("Root break: slows that leave less than half the run speed hold a member", "[BotRootBreak]")
{
    REQUIRE(BotRootBreak::HeldBySlow(0.01f, true, 15000));
    REQUIRE(BotRootBreak::HeldBySlow(0.49f, true, -1));
    REQUIRE_FALSE(BotRootBreak::HeldBySlow(0.5f, true, 15000));
    REQUIRE_FALSE(BotRootBreak::HeldBySlow(0.01f, false, 0));
    // It is over before a cast pays.
    REQUIRE_FALSE(BotRootBreak::HeldBySlow(0.01f, true, BotRootBreak::SLOW_LEAST_MS));
}

TEST_CASE("Root break: a slowed member is freed by what ends slows, and by no immunity", "[BotRootBreak]")
{
    auto const slowEnder = [](std::size_t caster, uint32 spell, Cost price, bool root)
    {
        Release release = Own(caster, spell, price);
        release.EndsSlow = true;
        release.EndsRoot = root;
        return release;
    };
    std::vector<Prisoner> members(5);
    members[0].Tank = true;
    members[1].Healer = true;
    for (Prisoner& member : members)
        member.Slowed = true;

    SECTION("each its own, a damage cooldown and the immunities stay")
    {
        std::vector<Answer> const answers = Answers(members, { slowEnder(0, 48265, Cost::Free, false), slowEnder(1, 586, Cost::Free, false),
            Own(2, 227847, Cost::Damage), Own(3, 31224, Cost::Immunity), Own(4, 642, Cost::Life) }, 1000);
        REQUIRE(answers.size() == 2);
        REQUIRE(Of(answers, 0)->Spell == 48265);
        REQUIRE(Of(answers, 1)->Spell == 586);
    }
    SECTION("the cast for others goes to a prisoner before a slowed member")
    {
        Release freedom = Freedom(1, false);
        freedom.EndsSlow = true;
        members[1].Slowed = false;
        members[2].Held = true;
        members[2].Melee = true;
        std::vector<Answer> const answers = Answers(members, { freedom }, 8000);
        REQUIRE(answers.size() == 1);
        REQUIRE(answers[0].Target == 2);
    }
    SECTION("a tank changes its form only while nothing strikes it")
    {
        Release const form = slowEnder(0, 768, Cost::Form, true);
        REQUIRE(Answers(members, { form }, -1).size() == 1);
        members[0].Attacked = true;
        REQUIRE(Answers(members, { form }, -1).empty());
        members[0].Attacked = false;
        members[0].Held = true;
        REQUIRE(Answers(members, { form }, -1).empty());
    }
    SECTION("what throws its caster across the ground is for the way to a circle")
    {
        Release const leap = slowEnder(4, 781, Cost::Moves, true);
        REQUIRE(Answers(members, { leap }, -1).empty());
        members[4].Walks = true;
        REQUIRE(Answers(members, { leap }, -1).size() == 1);
    }
    SECTION("what ends slows only is not cast in a prison")
    {
        members[1].Held = true;
        REQUIRE(Answers(members, { slowEnder(1, 586, Cost::Free, false) }, -1).empty());
    }
}

TEST_CASE("Root break: an immunity kept for a circle ahead frees nobody", "[BotRootBreak]")
{
    std::vector<Prisoner> members(5);
    members[1].Held = members[1].InStrike = members[1].Healer = true;
    Release shield = Own(1, 642, Cost::Life);
    REQUIRE(Of(Answers(members, { shield }, 3000), 1));
    shield.Kept = true;
    CHECK(Answers(members, { shield }, 3000).empty());
    // Another way out goes ahead whether it is kept or not.
    std::vector<Answer> const answers = Answers(members, { shield, Freedom(1, false) }, 3000);
    REQUIRE(answers.size() == 1);
    CHECK(answers[0].Spell == 1044);
}

TEST_CASE("BotRootBreak: a deadly dispel takes the global cooldown before the cast that frees a prisoner", "[BotRootBreak]")
{
    using BotRootBreak::DispelFirst;
    // Nothing strikes the prisoner, or late enough that it walks out after the dispel.
    CHECK(DispelFirst(1500, false, 800, 1000));
    CHECK(DispelFirst(1500, true, -1, 1000));
    CHECK(DispelFirst(1500, true, 2500 + int32(BotTurn::LengthMs()), 1000));
    // It would still stand in the strike.
    CHECK_FALSE(DispelFirst(1500, true, 2500, 1000));
}

TEST_CASE("Root break: the caster of a freeing spell walks to the prisoner an area's edge keeps from it", "[BotRootBreak]")
{
    // The healer stands free inside the area, the member at range is held outside it.
    std::vector<Prisoner> members(5);
    members[0].Tank = true;
    members[1].Healer = true;
    members[4].Held = members[4].InStrike = true;
    Release freedom{ 1, 1044, Cost::Free, true, true };
    freedom.InReach = { 0, 2, 3 };
    freedom.OutOfReach = { { 4, 1000 } };
    std::vector<Answer> answers = Answers(members, { freedom }, 5000);
    REQUIRE(answers.size() == 1);
    CHECK(answers[0].Caster == 1);
    CHECK(answers[0].Target == 4);
    CHECK(answers[0].Walks);
    // The walk, the cast and the member's way out fit before the strike.
    CHECK(Answers(members, { freedom }, 1000 + BotRootBreak::LastCastMs(members[3])).size() == 1);
    CHECK(Answers(members, { freedom }, 999 + BotRootBreak::LastCastMs(members[3])).empty());
    // Nobody walks for a prison no strike follows, unless it holds its member outside its shelter and the way is short.
    CHECK(Answers(members, { freedom }, BotRootBreak::CLEAR_MS + 1).empty());
    CHECK(Answers(members, { freedom }, -1).empty());
    members[4].Exposed = true;
    CHECK(Answers(members, { freedom }, -1).size() == 1);
    freedom.OutOfReach[0].WalkMs = BotRootBreak::EXPOSED_WALK_MS + 1;
    CHECK(Answers(members, { freedom }, -1).empty());
    freedom.OutOfReach[0].WalkMs = 1000;
    members[4].Exposed = false;

    // It walks past a prisoner in reach that is worth less, not past one worth more.
    members[3].Held = members[3].InStrike = true;
    members[3].Melee = true;
    CHECK(Of(Answers(members, { freedom }, 5000), 1)->Walks);
    members[3].Healer = true;
    CHECK(Of(Answers(members, { freedom }, 5000), 1)->Target == 3);
    CHECK_FALSE(Of(Answers(members, { freedom }, 5000), 1)->Walks);
    members[3] = {};
    // One with a cast of its own does not need the walk more than another member in reach needs the cast.
    members[2].Held = members[2].InStrike = members[2].Melee = true;
    CHECK(Of(Answers(members, { freedom, Own(4, 227847, Cost::Damage) }, 5000), 1)->Target == 2);
    // A held caster does not walk.
    members[2] = {};
    members[1].Held = members[1].InStrike = true;
    CHECK_FALSE(Of(Answers(members, { freedom }, 5000), 1)->Walks);
}

TEST_CASE("Root break: an own cast with a long recovery is kept for the prison a strike follows", "[BotRootBreak]")
{
    std::vector<Prisoner> members(5);
    members[4].Held = members[4].InStrike = true;
    Release walk = Own(4, 58875, Cost::Free);
    walk.RecoveryMs = 60000;
    CHECK(Answers(members, { walk }, -1).empty());
    CHECK(Answers(members, { walk }, 20000).empty());
    CHECK(Answers(members, { walk }, BotRootBreak::LIFE_MS + 1).empty());
    CHECK(Answers(members, { walk }, BotRootBreak::LIFE_MS).size() == 1);
    // The strike does not reach it.
    members[4].InStrike = false;
    CHECK(Answers(members, { walk }, 3000).empty());
    // It is held outside its shelter.
    members[4].Exposed = true;
    CHECK(Answers(members, { walk }, -1).size() == 1);
    members[4].Exposed = false;
    // The healer does not reach it, or its health is low: the prison itself kills it.
    members[4].Alone = true;
    CHECK(Answers(members, { walk }, -1).size() == 1);
    CHECK(Answers(members, { walk }, 20000).size() == 1);
    members[4].Alone = false;
    members[4].HealthPct = BotRootBreak::LOW_HEALTH_PCT + 1.0f;
    CHECK(Answers(members, { walk }, 20000).empty());
    members[4].HealthPct = BotRootBreak::LOW_HEALTH_PCT;
    CHECK(Answers(members, { walk }, 20000).size() == 1);
    members[4].HealthPct = 100.0f;
    // One that is back for the next prison goes out at once.
    walk.RecoveryMs = 25000;
    CHECK(Answers(members, { walk }, -1).size() == 1);
    // While it waits, a freeing cast of another member goes to one that has none.
    walk.RecoveryMs = 60000;
    members[2].Held = members[2].InStrike = members[4].InStrike = true;
    CHECK(Of(Answers(members, { walk, Freedom(1, false) }, 8000), 1)->Target == 2);
    CHECK_FALSE(Of(Answers(members, { walk, Freedom(1, false) }, 8000), 4));
}
