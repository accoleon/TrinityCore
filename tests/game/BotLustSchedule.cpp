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

#include "BotLustSchedule.h"

using namespace BotLustSchedule;

namespace
{
    Config const C;

    Party P(uint32 taken = 0, double pace = 1.0)
    {
        Party party;
        party.Damage = 800000.0;
        party.Taken = taken;
        party.Pace = pace;
        return party;
    }

    Pull Pack(uint32 number, uint32 gather, std::size_t creatures, bool forced = false)
    {
        Pull pull;
        pull.Number = number;
        pull.Gather = gather;
        pull.Health.assign(creatures, 26e6);
        pull.WalkYd = 40.0;
        pull.Forced = forced;
        return pull;
    }

    Pull Boss(uint32 entry, double health = 180e6)
    {
        Pull pull;
        pull.Number = entry;
        pull.Health = { health };
        pull.WalkYd = 100.0;
        pull.Boss = true;
        return pull;
    }

    Fight Now(std::size_t creatures, double health = 26e6, bool boss = false)
    {
        std::vector<double> const pack(creatures, health);
        Fight fight;
        fight.Creatures = uint32(creatures);
        fight.Boss = boss;
        fight.Sec = KillSec(pack, P(), C);
        fight.Worth = Worth(pack, P(), boss, false, false, C);
        return fight;
    }
}

TEST_CASE("BotLustSchedule: a fight's worth grows with its creatures and its length", "[BotLustSchedule]")
{
    CHECK(Worth({ 26e6, 26e6, 26e6, 26e6 }, P(), false, false, false, C) > Worth({ 26e6, 26e6 }, P(), false, false, false, C));
    CHECK(Worth({ 1e6, 1e6, 1e6, 1e6 }, P(), false, false, false, C) < Worth({ 26e6, 26e6 }, P(), false, false, false, C));
    CHECK(Worth({ 180e6 }, P(), true, false, false, C) == Catch::Approx(1.0 + C.BossWorth));
    CHECK(KillSec({ 8e6 }, P(), C) == Catch::Approx(10.0));
    CHECK(KillSec({}, P(), C) == 0.0);
}

TEST_CASE("BotLustSchedule: the first gather takes the haste when the next one worth it stands after the exhaustion", "[BotLustSchedule]")
{
    std::vector<Fight> const later = Fights({ Boss(1), Pack(10, 2, 23), Boss(2) }, P(), 100.0, C);
    CHECK(Decide(Now(17), later, 0.0, C).Cast);
}

TEST_CASE("BotLustSchedule: a small pull leaves the haste to a far larger one close ahead", "[BotLustSchedule]")
{
    Fight const now = Now(2);
    std::vector<Fight> const later = Fights({ Pack(2, 5, 18) }, P(), now.Sec, C);
    Decision const held = Decide(now, later, 0.0, C);
    CHECK_FALSE(held.Cast);
    CHECK(held.NextPull == 2);
    CHECK(held.NextInSec > now.Sec);
    CHECK(Decide(now, {}, 0.0, C).Cast);
}

TEST_CASE("BotLustSchedule: a slow party casts now where a fast one holds", "[BotLustSchedule]")
{
    Fight const now = Now(2);
    std::vector<Pull> const ahead{ Pack(2, 0, 1), Pack(3, 0, 1), Pack(4, 5, 7) };
    CHECK_FALSE(Decide(now, Fights(ahead, P(), now.Sec, C), 0.0, C).Cast);
    CHECK(Decide(now, Fights(ahead, P(0, 5.0), now.Sec, C), 0.0, C).Cast);
    CHECK(PaceOf(600.0, 1000.0, 800.0, C) == Catch::Approx(3.0));
    CHECK(PaceOf(10.0, 1000.0, 1000.0, C) == Catch::Approx(1.0));
    CHECK(PaceOf(6000.0, 1000.0, 900.0, C) == Catch::Approx(C.MaxPace));
}

TEST_CASE("BotLustSchedule: an exhausted party never casts and names the fight after it", "[BotLustSchedule]")
{
    std::vector<Fight> const later = Fights({ Pack(2, 0, 4), Boss(1), Boss(2) }, P(), 60.0, C);
    Decision const decision = Decide(Now(17), later, 200.0, C);
    CHECK_FALSE(decision.Cast);
    CHECK(decision.NextInSec >= 200.0);
}

TEST_CASE("BotLustSchedule: a trimmed gather is fought in parts of the size the party takes", "[BotLustSchedule]")
{
    std::vector<Pull> const gather{ Pack(1, 7, 2), Pack(2, 7, 2), Pack(3, 7, 5), Pack(4, 7, 6, true) };
    CHECK(Fights(gather, P(), 0.0, C).size() == 1);
    std::vector<Fight> const parts = Fights(gather, P(4), 0.0, C);
    REQUIRE(parts.size() == 4);
    CHECK(parts.front().Creatures == 4);
    CHECK(parts.back().Creatures == 6);
    CHECK(parts.back().Pull == 4);
}

TEST_CASE("BotLustSchedule: a boss of unknown health lasts and counts as a boss", "[BotLustSchedule]")
{
    std::vector<Fight> const fights = Fights({ Boss(9, 0.0) }, P(), 0.0, C);
    REQUIRE(fights.size() == 1);
    CHECK(fights.front().Sec == Catch::Approx(C.BossFightSec));
    CHECK(fights.front().Worth == Catch::Approx(1.0 + C.BossWorth));
}

TEST_CASE("BotLustSchedule: the potion waits only for a haste it would not be back for", "[BotLustSchedule]")
{
    CHECK(PotionWaits(1.5, 100.0, 5.0, C));
    CHECK_FALSE(PotionWaits(1.5, 301.0, 5.0, C));
    CHECK_FALSE(PotionWaits(5.0, 250.0, 5.0, C));
    CHECK_FALSE(PotionWaits(1.5, -1.0, 0.0, C));
}

TEST_CASE("BotLustSchedule: the haste and the potions are kept for the pull the guide names", "[BotLustSchedule]")
{
    Pull named = Pack(21, 1160, 15);
    named.Named = true;
    std::vector<Fight> const later = Fights({ Pack(12, 0, 6), named, Pack(25, 0, 8) }, P(), 60.0, C);
    REQUIRE(later.size() == 3);
    CHECK_FALSE(later[0].Named);
    CHECK(later[1].Named);
    CHECK(KeptForNamed(false, later, later[1].InSec + 1.0));
    // What is back by then is used now, and the named pull itself takes it.
    CHECK_FALSE(KeptForNamed(false, later, later[1].InSec));
    CHECK_FALSE(KeptForNamed(true, later, C.SatedSec));
    CHECK_FALSE(KeptForNamed(false, { later[0], later[2] }, C.SatedSec));
    // A stand with a part of the named pull's own gather.
    CHECK(NamedAhead(1160, { named }));
    CHECK_FALSE(NamedAhead(1100, { named }));
    CHECK_FALSE(NamedAhead(0, { Pack(1, 0, 3) }));
}

TEST_CASE("BotLustSchedule: the boss the party fights takes a ready haste, not the fights behind it", "[BotLustSchedule]")
{
    // A slow party at a boss of 200 million health, three packs and the next boss behind it.
    Party const party = P(0, 3.0);
    std::vector<Pull> const behind = { Pack(16, 0, 3), Pack(20, 0, 5), Pack(21, 0, 4), Boss(2) };
    Fight const now = Now(1, 200e6, true);
    REQUIRE(now.Worth == Catch::Approx(1.0 + C.BossWorth));
    Decision const cast = Decide(now, Fights(behind, party, now.Sec, C), 0.0, C);
    CHECK(cast.Cast);
    CHECK(cast.NextPull != 1);

    // The same fight with its boss taken for one more creature, and for a boss still ahead: the haste waits for the boss at hand.
    std::vector<Pull> missed = behind;
    missed.insert(missed.begin(), Boss(1, 200e6));
    Fight const creature = Now(1, 200e6, false);
    Decision const held = Decide(creature, Fights(missed, party, creature.Sec, C), 0.0, C);
    CHECK_FALSE(held.Cast);
    CHECK(held.NextPull == 1);
}

TEST_CASE("BotLustSchedule: a major cooldown leaves a fight's last creatures for the next stand", "[BotLustSchedule]")
{
    Config const burst = BurstConfig(C);
    CHECK(burst.LustSec == C.BurstWindowSec);
    auto const worth = [&](std::vector<double> const& health) { return Worth(health, P(), false, false, false, burst); };
    auto const ahead = [&](std::vector<double> const& health, std::vector<Pull> const& pulls)
    {
        return Fights(pulls, P(), KillSec(health, P(), burst), burst);
    };

    // Two creatures nearly dead, nine a walk away: every major waits, the ones that are soon back do not.
    std::vector<double> const dying(2, 4e6);
    std::vector<Fight> const nine = ahead(dying, { Pack(2, 0, 9) });
    REQUIRE(nine.front().InSec < C.BurstLookSec);
    CHECK(BurstWaits(false, false, worth(dying), nine, 90.0, C));
    CHECK(BurstWaits(false, false, worth(dying), nine, 120.0, C));
    CHECK_FALSE(BurstWaits(false, false, worth(dying), nine, 30.0, C));

    // The same two with a minute to live: the stand is too far away to wait for.
    std::vector<double> const fresh(2, 26e6);
    CHECK_FALSE(BurstWaits(false, false, worth(fresh), ahead(fresh, { Pack(2, 0, 9) }), 90.0, C));
    // A pack as large as the next one takes its cooldowns, and so does the last fight of a run.
    std::vector<double> const pack(9, 26e6);
    CHECK_FALSE(BurstWaits(false, false, worth(pack), ahead(pack, { Pack(2, 0, 9) }), 90.0, C));
    CHECK_FALSE(BurstWaits(false, false, worth(dying), {}, 90.0, C));
    // While the puller still draws the pack a long cooldown waits for it to stand, a short one does not.
    CHECK(BurstWaits(true, false, worth(pack), {}, 90.0, C));
    CHECK_FALSE(BurstWaits(true, false, worth(pack), {}, 60.0, C));
    // A better stand behind a small pull counts too, a boss with it.
    CHECK(BurstWaits(false, false, worth(dying), ahead({ 1e6 }, { Boss(1) }), 90.0, C));
}

TEST_CASE("BotLustSchedule: the cooldowns wait for the boss the pack is brought to", "[BotLustSchedule]")
{
    Pull boss = Boss(1);
    std::vector<Fight> const apart = Fights({ boss }, P(), 60.0, C);
    CHECK_FALSE(BurstWaits(false, false, 4.0, apart, 90.0, C));
    boss.Joins = true;
    std::vector<Fight> const joined = Fights({ boss, Pack(2, 0, 4) }, P(), 60.0, C);
    REQUIRE(joined.size() == 2);
    CHECK(joined[0].Joins);
    CHECK_FALSE(joined[1].Joins);
    CHECK(joined[0].InSec == Catch::Approx(apart[0].InSec - 60.0));
    CHECK(BurstWaits(false, false, 4.0, joined, 90.0, C));
    // One that is back before the boss is there is used now.
    CHECK_FALSE(BurstWaits(false, false, 4.0, joined, joined[0].InSec, C));
}

TEST_CASE("BotLustSchedule: a creature that is beaten and lives on is no fight ahead", "[BotLustSchedule]")
{
    CHECK(StillAhead(true, false, false, false));
    // A creature left behind is fought yet, one that waits friendly for its trial too.
    CHECK(StillAhead(true, false, false, true));
    CHECK(StillAhead(true, false, true, false));
    CHECK_FALSE(StillAhead(true, false, true, true));
    CHECK_FALSE(StillAhead(true, true, false, true));
    CHECK_FALSE(StillAhead(false, false, false, false));

    // Counted as a fight, the beaten creature stands between the pack and the boss it is brought to, and nothing is kept for him.
    Config const burst = BurstConfig(C);
    Party const party = P();
    double const pack = Now(5).Worth;
    Pull boss = Boss(1);
    boss.Joins = true;
    CHECK(BurstWaits(false, false, pack, Fights({ boss }, party, 20.0, burst), 90.0, C));
    boss.Joins = false;
    CHECK_FALSE(BurstWaits(false, false, pack, Fights({ Pack(34, 0, 1), boss }, party, 20.0, burst), 90.0, C));
}

TEST_CASE("BotLustSchedule: the cooldowns wait for the rest of the gather the party fights", "[BotLustSchedule]")
{
    Config const burst = BurstConfig(C);
    std::vector<double> const part(5, 26e6);
    std::vector<Pull> const pulls = { Pack(7, 60, 6), Pack(8, 80, 6) };
    Fight const rest = RestOf(60, part, false, false, pulls, P(), burst);
    CHECK(rest.Creatures == 11);
    CHECK(rest.Pull == 7);
    CHECK(rest.InSec < 20.0);
    double const now = Worth(part, P(), false, false, false, burst);
    CHECK(rest.Worth > C.BurstRestGrow * now);
    CHECK(BurstWaits(false, false, now, { rest }, 90.0, C));
    // A weight the fight now has counts for it with its rest too.
    CHECK(RestOf(60, part, true, true, pulls, P(), burst).Worth > C.BurstRestGrow * Worth(part, P(), false, true, true, burst));
    // No pull of the gather is left, and a pull of no gather: nothing to wait for.
    CHECK(RestOf(50, part, false, false, pulls, P(), burst).Creatures == 0);
    CHECK(RestOf(0, part, false, false, pulls, P(), burst).Creatures == 0);
}

TEST_CASE("BotLustSchedule: shorter cooldowns wait only while the gather closes on its stand", "[BotLustSchedule]")
{
    CHECK(BurstWaits(true, true, 1.0, {}, 60.0, C));
    CHECK(BurstWaits(true, true, 1.0, {}, 45.0, C));
    CHECK_FALSE(BurstWaits(true, true, 1.0, {}, 15.0, C));
    CHECK_FALSE(BurstWaits(true, false, 1.0, {}, 45.0, C));
}

TEST_CASE("BotLustSchedule: a gather is waited for from further away and for less than a pull", "[BotLustSchedule]")
{
    Fight gather;
    gather.InSec = 50.0;
    gather.Creatures = 9;
    gather.Worth = 2.7;
    CHECK(BurstWaits(false, false, 0.9, { gather }, 120.0, C));
    CHECK_FALSE(BurstWaits(false, false, 3.4, { gather }, 120.0, C));
    gather.Creatures = 3;
    CHECK_FALSE(BurstWaits(false, false, 0.9, { gather }, 120.0, C));
}

TEST_CASE("BotLustSchedule: what a wipe cost does not move the next stand away", "[BotLustSchedule]")
{
    Config const burst = BurstConfig(C);
    std::vector<double> const dying(2, 4e6);
    double const now = Worth(dying, P(), false, false, false, burst), sec = KillSec(dying, P(), burst);
    CHECK(BurstWaits(false, false, now, Fights({ Pack(2, 0, 9) }, P(), sec, burst), 90.0, C));
    CHECK_FALSE(BurstWaits(false, false, now, Fights({ Pack(2, 0, 9) }, P(0, 5.0), sec, burst), 90.0, C));
}

TEST_CASE("BotLustSchedule: the potion waits for a better fight close ahead", "[BotLustSchedule]")
{
    Fight const now = Now(2);
    // A boss after two creatures, a gather after two; not the far one, nor for a pack no larger.
    CHECK(PotionKept(now.Worth, Fights({ Boss(1) }, P(), now.Sec, C), C));
    CHECK(PotionKept(now.Worth, Fights({ Pack(2, 0, 12) }, P(), now.Sec, C), C));
    CHECK_FALSE(PotionKept(now.Worth, Fights({ Boss(1) }, P(), 200.0, C), C));
    CHECK_FALSE(PotionKept(now.Worth, Fights({ Pack(2, 0, 2) }, P(), now.Sec, C), C));
    CHECK_FALSE(PotionKept(now.Worth, {}, C));
}

TEST_CASE("BotLustSchedule: a boss leaves the haste to a gather behind it", "[BotLustSchedule]")
{
    Config const haste = HasteConfig(C);
    auto const now = [&](std::size_t creatures, double health, bool boss)
    {
        std::vector<double> const pack(creatures, health);
        Fight fight;
        fight.Creatures = uint32(creatures);
        fight.Boss = boss;
        fight.Sec = KillSec(pack, P(), haste);
        fight.Worth = Worth(pack, P(), boss, false, false, haste);
        return fight;
    };
    Fight const boss = now(1, 60e6, true);
    std::vector<Pull> const behind = { Pack(2, 0, 2), Pack(3, 7, 14) };
    CHECK_FALSE(Decide(boss, Fights(behind, P(), boss.Sec, haste), 0.0, haste).Cast);
    // With nothing but small packs behind it the boss takes it, as one whose gather comes after the exhaustion does.
    std::vector<Pull> const small = { Pack(2, 0, 2), Pack(3, 0, 1) };
    CHECK(Decide(boss, Fights(small, P(), boss.Sec, haste), 0.0, haste).Cast);
    CHECK(Decide(boss, Fights(behind, P(), 650.0, haste), 0.0, haste).Cast);
    // Every pack's worth grows by the same exponent, whatever the party's own is.
    Party steep = P();
    steep.AoeExp = 0.45;
    std::vector<double> const pack(8, 200e6);
    CHECK(Worth(pack, steep, false, false, false, haste) == Catch::Approx(Worth(pack, P(), false, false, false, haste)));
}
