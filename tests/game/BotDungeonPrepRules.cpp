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
#include "BotDungeonPrepRules.h"
#include <limits>
#include <set>
#include <string>

using Catch::Approx;

using namespace BotDungeonPrepRules;

TEST_CASE("BotDungeonPrepRules: a dry healer short on mana is not held for", "[bots][dungeonprep]")
{
    // The key-start case: 44% mana, 95% health, no drink, not drinking.
    REQUIRE(HealerRegainsNoMana(44.0f, 95.0f, false, 0));
    // A drink in the bags or one up: the hold gives the mana back.
    REQUIRE_FALSE(HealerRegainsNoMana(44.0f, 95.0f, false, 20));
    REQUIRE_FALSE(HealerRegainsNoMana(44.0f, 95.0f, true, 0));
    // Health is the shortfall: the healer heals itself in the hold.
    REQUIRE_FALSE(HealerRegainsNoMana(80.0f, 40.0f, false, 0));
}

TEST_CASE("BotDungeonPrepRules: the keystone waits for a healer to drink to full", "[bots][dungeonprep]")
{
    REQUIRE(KeystoneWaitsForDrink(true, 70.0f, 100.0f, true, 19));
    REQUIRE_FALSE(KeystoneWaitsForDrink(true, 100.0f, 100.0f, true, 19));
    REQUIRE(KeystoneWaitsForDrink(false, 44.0f, 95.0f, false, 20));
    // Nothing to drink: the key goes in.
    REQUIRE_FALSE(KeystoneWaitsForDrink(false, 44.0f, 95.0f, false, 0));
    REQUIRE_FALSE(KeystoneWaitsForDrink(false, 95.0f, 100.0f, true, 20));
    // Full mana, not ready for its health (a staged bot at 21% health): a drink gives nothing.
    REQUIRE_FALSE(KeystoneWaitsForDrink(false, 100.0f, 21.0f, false, 20));
    REQUIRE_FALSE(KeystoneWaitsForDrink(false, 60.0f, 21.0f, false, 20));
}

TEST_CASE("BotDungeonPrepRules: a short stack of drinks is topped up once", "[bots][dungeonprep]")
{
    REQUIRE(DrinksToSupply(0, 5, 20) == 20);
    REQUIRE(DrinksToSupply(3, 5, 20) == 17);
    REQUIRE(DrinksToSupply(5, 5, 20) == 0);
    REQUIRE(DrinksToSupply(40, 5, 20) == 0);
}

TEST_CASE("BotDungeonPrepRules: the keystone waits for buffs, then consumables, then full health and mana", "[bots][dungeonprep]")
{
    // A missing party buff comes first, whatever else is missing.
    REQUIRE(KeystonePrepStage(1, 2, false, 50.0f, 40.0f) == KeystonePrep::Buffs);
    // Buffed: a carried flask without its aura, or a dish being eaten before its Well Fed tick.
    REQUIRE(KeystonePrepStage(0, 1, false, 100.0f, 100.0f) == KeystonePrep::Consumables);
    REQUIRE(KeystonePrepStage(0, 0, true, 100.0f, 100.0f) == KeystonePrep::Consumables);
    // Buffed and fed: health or mana short of full.
    REQUIRE(KeystonePrepStage(0, 0, false, 80.0f, 100.0f) == KeystonePrep::Resources);
    REQUIRE(KeystonePrepStage(0, 0, false, 100.0f, 60.0f) == KeystonePrep::Resources);
    REQUIRE(KeystonePrepStage(0, 0, false, 99.5f, 100.0f) == KeystonePrep::Ready);
    REQUIRE(std::string(KeystonePrepName(KeystonePrep::Consumables)) == "consumables");
}

TEST_CASE("BotDungeonPrepRules: consumables wait until the party is buffed", "[bots][dungeonprep]")
{
    REQUIRE_FALSE(KeystoneConsumablesOpen(KeystonePrep::Buffs));
    REQUIRE(KeystoneConsumablesOpen(KeystonePrep::Consumables));
    REQUIRE(KeystoneConsumablesOpen(KeystonePrep::Ready));
}

TEST_CASE("BotDungeonPrepRules: a gathered member drinks to full mana first, then eats to full health", "[bots][dungeonprep]")
{
    // Short of both: the drink first.
    REQUIRE(KeystoneTopUpOf(true, 60.0f, false, 20, 80.0f, false, 20) == KeystoneTopUp::Drink);
    // Already drinking: the health is topped up beside it.
    REQUIRE(KeystoneTopUpOf(true, 60.0f, true, 20, 80.0f, false, 20) == KeystoneTopUp::Eat);
    // No drink carried: food for the health; no mana bar: the mana counts as full.
    REQUIRE(KeystoneTopUpOf(true, 60.0f, false, 0, 80.0f, false, 20) == KeystoneTopUp::Eat);
    REQUIRE(KeystoneTopUpOf(false, 0.0f, false, 20, 80.0f, false, 20) == KeystoneTopUp::Eat);
    // Full, eating, or nothing to use: none.
    REQUIRE(KeystoneTopUpOf(true, 99.0f, false, 20, 99.0f, false, 20) == KeystoneTopUp::None);
    REQUIRE(KeystoneTopUpOf(true, 100.0f, false, 20, 80.0f, true, 20) == KeystoneTopUp::None);
    REQUIRE(KeystoneTopUpOf(true, 60.0f, false, 0, 80.0f, false, 0) == KeystoneTopUp::None);
}

TEST_CASE("BotDungeonPrepRules: a boon's user meets the use first, then stands nearest", "[bots][dungeonprep]")
{
    // The first candidate is the user.
    REQUIRE(BoonUserBetter(false, 30.0f, false, false, 0.0f));
    // A member that meets the use beats a nearer one that must take the form.
    REQUIRE(BoonUserBetter(true, 30.0f, true, false, 5.0f));
    REQUIRE_FALSE(BoonUserBetter(false, 5.0f, true, true, 30.0f));
    // Among equals the nearer.
    REQUIRE(BoonUserBetter(false, 5.0f, true, false, 30.0f));
    REQUIRE_FALSE(BoonUserBetter(true, 30.0f, true, true, 5.0f));
}

TEST_CASE("BotDungeonPrepRules: a bounded hold holds until its bound, once something is pending", "[bots][dungeonprep]")
{
    REQUIRE(BoundedHold(false, 0, 30000) == Hold::None);
    REQUIRE(BoundedHold(false, 40000, 30000) == Hold::None);
    // The bound configured to 0 turns the hold off: it is not spent either (no `waited` row).
    REQUIRE(BoundedHold(true, 0, 0) == Hold::None);
    REQUIRE(BoundedHold(true, 0, 30000) == Hold::Holds);
    REQUIRE(BoundedHold(true, 29999, 30000) == Hold::Holds);
    REQUIRE(BoundedHold(true, 30000, 30000) == Hold::Spent);
}

TEST_CASE("BotDungeonPrepRules: a take walks, uses, waits for the item and gives up", "[bots][dungeonprep]")
{
    REQUIRE(TakeStepOf(false, 19999, 0, 0, 20000, 4000) == TakeStep::Walk);
    REQUIRE(TakeStepOf(false, 20000, 0, 0, 20000, 4000) == TakeStep::WalkTimedOut);
    REQUIRE(TakeStepOf(true, 0, 0, 0, 20000, 4000) == TakeStep::Wait);
    REQUIRE(TakeStepOf(true, 3999, 2, 2, 20000, 4000) == TakeStep::Wait);
    REQUIRE(TakeStepOf(true, 4000, 2, 2, 20000, 4000) == TakeStep::NoItem);
    // The item in the bags counts even past the wait.
    REQUIRE(TakeStepOf(true, 5000, 3, 2, 20000, 4000) == TakeStep::Took);
}

TEST_CASE("BotDungeonPrepRules: a party waits for each healer, a raid for more than half of them", "[bots][dungeonprep]")
{
    REQUIRE_FALSE(HealersKeepWaiting(false, 0, 1));
    REQUIRE(HealersKeepWaiting(false, 1, 1));
    REQUIRE_FALSE(HealersKeepWaiting(true, 0, 0));
    REQUIRE_FALSE(HealersKeepWaiting(true, 2, 5));
    REQUIRE_FALSE(HealersKeepWaiting(true, 2, 4));
    REQUIRE(HealersKeepWaiting(true, 3, 5));
}

TEST_CASE("BotDungeonPrepRules: the gather hold's clock and bounds", "[bots][dungeonprep]")
{
    // A hold not asked for longer than the gap is a new one; a clock that holds nothing has nothing to lapse.
    REQUIRE_FALSE(HoldLapsed(true, 5000, 5000));
    REQUIRE(HoldLapsed(true, 5001, 5000));
    REQUIRE_FALSE(HoldLapsed(false, 60000, 5000));

    // A walk between shelters has the shorter bound; no configured bound stays none.
    REQUIRE(GatherBoundMs(45000, false, 10000) == 45000);
    REQUIRE(GatherBoundMs(45000, true, 10000) == 10000);
    REQUIRE(GatherBoundMs(8000, true, 10000) == 8000);
    REQUIRE(GatherBoundMs(0, true, 10000) == 0);

    // The `use` link hold goes on for a member still walking, up to its hard bound.
    REQUIRE(LinkHoldExtends(1, 45000, 300000));
    REQUIRE_FALSE(LinkHoldExtends(0, 45000, 300000));
    REQUIRE_FALSE(LinkHoldExtends(3, 300000, 300000));
}

TEST_CASE("BotDungeonPrepRules: the human leash waits, announces, and leaves only a player that never moved", "[bots][dungeonprep]")
{
    REQUIRE(LeashStepOf(300000, 299999, false, false, 60000, 0) == LeashStep::Hold);
    REQUIRE(LeashStepOf(300000, 300000, false, true, 60000, 0) == LeashStep::Announce);
    REQUIRE(LeashStepOf(300000, 310000, true, false, 60000, 10000) == LeashStep::Hold);
    // One step voids the give-up, also on the tick the grace ends.
    REQUIRE(LeashStepOf(300000, 360000, true, true, 60000, 60000) == LeashStep::Void);
    REQUIRE(LeashStepOf(300000, 360000, true, false, 60000, 60000) == LeashStep::Leave);
    REQUIRE(LeashStepOf(300000, 300100, true, false, 0, 100) == LeashStep::Leave);
    // No wait configured: it holds for ever.
    REQUIRE(LeashStepOf(0, 4000000, false, false, 60000, 0) == LeashStep::Hold);
}

TEST_CASE("BotDungeonPrepRules: a keystone run does not stand to loot once nobody fights", "[bots][dungeonprep]")
{
    static_assert(LootStandMs(true, false, 4000) == 0);
    // The between-pulls holds are asked out of combat: a fight still on keeps the stand.
    static_assert(LootStandMs(true, true, 4000) == 4000);
    static_assert(LootStandMs(false, false, 4000) == 4000);
}

TEST_CASE("BotDungeonPrepRules: the puller leaves what is left of a dying pack", "[bots][dungeonprep]")
{
    Leftover left;
    left.Creatures = 2;
    left.DeathSec = 3.5;
    left.TankPct = 85.0f;
    left.LowestPct = 75.0f;
    REQUIRE(LeavesLeftover(left, 4.0f));
    REQUIRE_FALSE(LeavesLeftover(left, 0.0f));
    REQUIRE_FALSE(LeavesLeftover(left, 3.0f));

    auto const refused = [&left](auto change)
    {
        Leftover other = left;
        change(other);
        return !LeavesLeftover(other, 4.0f);
    };
    REQUIRE(refused([](Leftover& l) { l.Creatures = 0; }));
    REQUIRE(refused([](Leftover& l) { l.NotFighting = 1; }));
    REQUIRE(refused([](Leftover& l) { l.Boss = true; }));
    REQUIRE(refused([](Leftover& l) { l.DeathSec = -1.0; }));
    REQUIRE(refused([](Leftover& l) { l.Dead = true; }));
    REQUIRE(refused([](Leftover& l) { l.TankPct = 69.0f; }));
    REQUIRE(refused([](Leftover& l) { l.LowestPct = 59.0f; }));
    REQUIRE(refused([](Leftover& l) { l.HealersReady = false; }));
}

TEST_CASE("BotDungeonPrepRules: the next pull is asked for beside a fight the tank holds", "[bots][dungeonprep]")
{
    Leftover left;
    left.Creatures = 3;
    left.DeathSec = 40.0;
    left.TankPct = 85.0f;
    left.LowestPct = 75.0f;
    REQUIRE_FALSE(LeavesLeftover(left, 4.0f));
    REQUIRE(AsksOverlap(left, OVERLAP_FIGHT_MS));
    REQUIRE(OverlapBars(left, OVERLAP_FIGHT_MS).empty());
    REQUIRE_FALSE(AsksOverlap(left, OVERLAP_FIGHT_MS - 1));
    REQUIRE(OverlapBars(left, OVERLAP_FIGHT_MS - 1) == "fought_short");

    auto const refused = [&left](auto change)
    {
        Leftover other = left;
        change(other);
        REQUIRE(AsksOverlap(other, 60000) == OverlapBars(other, 60000).empty());
        return !AsksOverlap(other, 60000);
    };
    REQUIRE(refused([](Leftover& l) { l.OffTank = 1; }));
    REQUIRE(refused([](Leftover& l) { l.RealPlayer = true; }));
    REQUIRE(refused([](Leftover& l) { l.Overrun = true; }));
    REQUIRE(refused([](Leftover& l) { l.Boss = true; }));
    REQUIRE(refused([](Leftover& l) { l.Dead = true; }));
    REQUIRE(refused([](Leftover& l) { l.LowestPct = 59.0f; }));
    REQUIRE(refused([](Leftover& l) { l.TankPct = 69.0f; }));
    // A healer under its line for a party out of combat does not keep the next pull away: its mana is asked for the fight.
    REQUIRE_FALSE(refused([](Leftover& l) { l.HealersReady = false; }));
    left.OffTank = 2;
    left.Dead = true;
    REQUIRE(OverlapBars(left, 0) == "dead,off_tank,fought_short");
    left.OffTank = 0;
    left.Dead = false;
    // Neither does a creature of the pack nobody has drawn: it waits like the next pull's.
    REQUIRE_FALSE(refused([](Leftover& l) { l.NotFighting = 1; }));
    // The time the last creature lives does not matter: the projection answers for it.
    REQUIRE_FALSE(refused([](Leftover& l) { l.DeathSec = -1.0; }));
}

TEST_CASE("BotDungeonPrepRules: a fight nobody planned that cost a member brings no further pull", "[bots][dungeonprep]")
{
    // A pack that joined does not keep the next pull by itself, and neither does a death in a fight of the pull's own creatures.
    REQUIRE_FALSE(Overruns(5, 0));
    REQUIRE_FALSE(Overruns(0, 1));
    REQUIRE(Overruns(5, 1));
    Leftover left;
    left.Creatures = 11;
    left.LowestPct = 70.6f;
    REQUIRE(AsksOverlap(left, 60000));
    left.Overrun = true;
    REQUIRE_FALSE(AsksOverlap(left, 60000));
    REQUIRE(OverlapBars(left, 60000) == "overrun");
}

TEST_CASE("BotDungeonPrepRules: only a creature the puller can take off a member keeps it", "[bots][dungeonprep]")
{
    REQUIRE(OffTank(true, false, false));
    REQUIRE_FALSE(OffTank(true, true, false));
    // One in combat with the party that attacks nobody, and one that never leaves its place whoever it attacks.
    REQUIRE_FALSE(OffTank(false, false, false));
    REQUIRE_FALSE(OffTank(true, false, true));
    REQUIRE_FALSE(OffTank(true, false, false, true));
}

TEST_CASE("BotDungeonPrepRules: the creatures of the pack nobody has drawn are let go as the puller leaves the fight", "[bots][dungeonprep]")
{
    std::vector<uint32> const pack{ 1, 2, 3, 4 };
    std::set<uint32> const fight{ 2, 4, 9 };
    REQUIRE(LetGoWith(pack, fight) == std::vector<uint32>{ 1, 3 });
    REQUIRE(LetGoWith(pack, std::set<uint32>{ 1, 2, 3, 4 }).empty());
    REQUIRE(LetGoWith(std::vector<uint32>{}, fight).empty());
}

TEST_CASE("BotDungeonPrepRules: the healers' mana and the creatures bound a fight of two packs", "[bots][dungeonprep]")
{
    REQUIRE(HealerLasts(60.0f, 80.0));
    REQUIRE_FALSE(HealerLasts(50.0f, 80.0));
    REQUIRE_FALSE(HealerLasts(24.0f, 0.0));
    // A kill that is not projected is not lasted.
    REQUIRE_FALSE(HealerLasts(100.0f, -1.0));

    // Each creature that lives counts whole, whatever its health.
    REQUIRE(OverlapSizeHolds(2, 20));
    REQUIRE_FALSE(OverlapSizeHolds(3, 20));
}

TEST_CASE("BotDungeonPrepRules: the seconds the fought creatures still live decide whether the puller leaves them", "[bots][dungeonprep]")
{
    double const never = std::numeric_limits<double>::infinity();
    auto const pack = [](std::size_t count, double sec) { return std::vector<Fought>(count, Fought{ sec, 100000.0 }); };
    auto const holds = [](std::vector<Fought> const& fought, double arriveSec, float yd) { return FoughtHolds(FoughtSec(fought), fought.size(), arriveSec, yd); };
    // Dead within 5 s of the arrival at a pack that is a walk away, within 10 s of it near by.
    CHECK(holds(pack(12, 16.0), 12.0, 100.0f));
    CHECK_FALSE(holds(pack(12, 18.0), 12.0, 100.0f));
    CHECK(holds(pack(11, 13.5), 4.0, 30.0f));
    CHECK_FALSE(holds(pack(11, 13.5), 4.0, 60.0f));
    // Just drawn, at nine tenths of their health: they wait, near by too.
    CHECK_FALSE(holds(pack(8, 90.0), 12.0, 90.0f));
    CHECK_FALSE(holds(pack(8, 90.0), 3.0, 30.0f));
    // One healthy straggler among nearly dead ones goes, one that nobody strikes too.
    std::vector<Fought> straggler = pack(9, 6.0);
    straggler.push_back({ 60.0, 120000.0 });
    CHECK(FoughtSec(straggler) == Approx(6.0));
    CHECK(holds(straggler, 12.0, 90.0f));
    straggler.back().DeathSec = never;
    CHECK(holds(straggler, 12.0, 90.0f));
    // A few that carry most of the damage are no stragglers.
    CHECK_FALSE(holds({ { 5.0, 10000.0 }, { 5.0, 10000.0 }, { 60.0, 200000.0 }, { 60.0, 200000.0 } }, 12.0, 90.0f));
    // One or two are no fight to wait for; nothing fought is none.
    CHECK(holds(pack(2, 90.0), 12.0, 90.0f));
    CHECK(holds({}, 12.0, 90.0f));
}

TEST_CASE("BotDungeonPrepRules: a pull does not wait for creatures that are dead before it stands", "[bots][dungeonprep]")
{
    REQUIRE(MayEndFirst(4, false, true));
    REQUIRE(MayEndFirst(4, true, false));
    REQUIRE_FALSE(MayEndFirst(4, true, true));
    REQUIRE_FALSE(MayEndFirst(2, false, false));
}

TEST_CASE("BotDungeonPrepRules: measured overlaps, their projected deaths against the arrival", "[bots][dungeonprep]")
{
    struct Case { double Projected; double Arrive; std::size_t Living; float Yd; };
    // Packs that were dead within seconds of the tank's arrival, in reference runs and in keys.
    for (Case const& one : { Case{ 8.0, 5.5, 4, 77.0f }, Case{ 12.0, 14.0, 4, 123.0f }, Case{ 14.0, 13.0, 8, 91.0f }, Case{ 10.0, 15.7, 7, 110.0f } })
        CHECK(FoughtHolds(one.Projected, one.Living, one.Arrive, one.Yd));
    // Packs that lived on beside the next one for half a minute and more.
    for (Case const& one : { Case{ 43.0, 13.4, 13, 94.0f }, Case{ 42.0, 12.3, 9, 86.0f }, Case{ 30.0, 13.9, 12, 97.0f }, Case{ 27.0, 12.4, 13, 87.0f }, Case{ 42.0, 15.9, 13, 111.0f },
        Case{ 23.0, 16.7, 12, 117.0f }, Case{ 24.0, 13.4, 12, 94.0f } })
        CHECK_FALSE(FoughtHolds(one.Projected, one.Living, one.Arrive, one.Yd));
}

TEST_CASE("BotDungeonPrepRules: a healer that lasts the next pull does not hold it", "[bots][dungeonprep]")
{
    REQUIRE(HealerPullsOn(true, false, 92.0f, 100.0f));
    REQUIRE(HealerPullsOn(true, false, 70.0f, 80.0f));
    REQUIRE_FALSE(HealerPullsOn(true, false, 60.0f, 100.0f));
    REQUIRE_FALSE(HealerPullsOn(true, false, 92.0f, 79.0f));
    // Held for its health alone it goes on as soon as that is back, its mana lasting as it did when the hold began.
    REQUIRE_FALSE(HealerPullsOn(true, false, 89.0f, 67.0f));
    REQUIRE(HealerPullsOn(true, false, 89.0f, 84.0f));
    // One that began to drink drinks to its `ready` line, and outside a keystone run that line decides alone.
    REQUIRE_FALSE(HealerPullsOn(true, true, 92.0f, 100.0f));
    REQUIRE_FALSE(HealerPullsOn(false, false, 92.0f, 100.0f));
}

TEST_CASE("BotDungeonPrepRules: a pull brought to a fight joins it, or the fight is the party's again", "[bots][dungeonprep]")
{
    REQUIRE(OverlapOf(false, false, false, false, false, 3999, 4000, 45000) == Overlap::Goes);
    REQUIRE(OverlapOf(false, false, false, false, false, 4000, 4000, 45000) == Overlap::NoPull);
    REQUIRE(OverlapOf(true, true, true, false, false, 20000, 4000, 45000) == Overlap::Goes);
    REQUIRE(OverlapOf(true, false, false, false, false, 20000, 4000, 45000) == Overlap::Goes);
    REQUIRE(OverlapOf(true, false, true, false, false, 100, 4000, 45000) == Overlap::Joined);
    REQUIRE(OverlapOf(true, true, true, false, false, 45000, 4000, 45000) == Overlap::Long);
    // A boss: its walk goes on past the pick's time; ended without the boss's fight, the creatures left are the fight again.
    REQUIRE(OverlapOf(true, true, false, true, false, 20000, 4000, 45000) == Overlap::Goes);
    REQUIRE(OverlapOf(true, false, true, true, false, 20000, 4000, 45000) == Overlap::Joined);
    REQUIRE(OverlapOf(true, false, false, true, false, 20000, 4000, 45000) == Overlap::NoPull);
    // Its choice does not run out with the pick's time, but at a health limit; a walk under way ends itself.
    REQUIRE(OverlapOf(false, false, false, true, false, 20000, 4000, 45000) == Overlap::Goes);
    REQUIRE(OverlapOf(false, false, false, true, true, 100, 4000, 45000) == Overlap::NoPull);
    REQUIRE(OverlapOf(true, true, false, true, true, 100, 4000, 45000) == Overlap::Goes);
    REQUIRE(OverlapOf(false, false, false, true, false, 45000, 4000, 45000) == Overlap::Long);
}

TEST_CASE("BotDungeonPrepRules: a member beside the puller is with it without sight", "[bots][dungeonprep]")
{
    static_assert(WithPuller(0.0f, 12.0f, false));
    static_assert(WithPuller(2.0f, 12.0f, false));
    static_assert(!WithPuller(2.5f, 12.0f, false));
    // Lasting ground lies on the member's stop beside the puller: the walk goes on while the member sees the puller near.
    static_assert(WalksFromGround(true, true, 15.0f));
    static_assert(!WalksFromGround(false, true, 15.0f));
    static_assert(!WalksFromGround(true, false, 15.0f));
    static_assert(!WalksFromGround(true, true, FROM_GROUND_YARDS + 0.5f));
    static_assert(WithPuller(11.0f, 12.0f, true));
    static_assert(!WithPuller(13.0f, 12.0f, true));
}

TEST_CASE("BotDungeonPrepRules: a creature's health loss is smoothed over its samples", "[bots][dungeonprep]")
{
    double rate = SmoothedRate(0.0, true, 500.0, 500);
    REQUIRE(rate == Approx(1000.0));
    // One sample without damage does not read as a creature nobody hits, several do.
    rate = SmoothedRate(rate, false, 0.0, 500);
    REQUIRE(rate == Approx(700.0));
    for (int i = 0; i < 10; ++i)
        rate = SmoothedRate(rate, false, 0.0, 500);
    REQUIRE(rate < 30.0);
    REQUIRE(SmoothedRate(100.0, true, 50.0, 0) == Approx(0.0));
}

TEST_CASE("BotDungeonPrepRules: a boon's user leaves so that its cast ends as the puller arrives", "[bots][prep]")
{
    // The user beside the puller: it leaves once the walk left is the cast's and the form's (5.5 s at 7 yd/s).
    REQUIRE(BotDungeonPrepRules::BoonUserLeaves(38.0f, 0.0f, 5500, 7.0f, 8.0f));
    REQUIRE_FALSE(BotDungeonPrepRules::BoonUserLeaves(39.0f, 0.0f, 5500, 7.0f, 8.0f));
    // A user as far off as the puller leaves at once.
    REQUIRE(BotDungeonPrepRules::BoonUserLeaves(120.0f, 120.0f, 4000, 7.0f, 8.0f));
    // The puller stands by the spawn.
    REQUIRE(BotDungeonPrepRules::BoonUserLeaves(8.0f, 0.0f, 0, 7.0f, 8.0f));
}

TEST_CASE("BotDungeonPrepRules: a gather's stand boon is used as soon as the user's walk is clear", "[bots][dungeonprep]")
{
    // The members wait 80 yards off the stand: nothing before the pack by the spawn is drawn, then at once.
    REQUIRE_FALSE(BotDungeonPrepRules::BoonStandLatches(false, 80.0f, 35.0f, false));
    REQUIRE(BotDungeonPrepRules::BoonStandLatches(false, 80.0f, 35.0f, true));
    // The members wait by the stand, or the pack collapses on it.
    REQUIRE(BotDungeonPrepRules::BoonStandLatches(false, 35.0f, 35.0f, false));
    REQUIRE(BotDungeonPrepRules::BoonStandLatches(true, 80.0f, 35.0f, false));
}

TEST_CASE("BotDungeonPrepRules: a gather's boon is used from the stand or from the wait point beside it", "[bots][dungeonprep]")
{
    using BotDungeonPrepRules::BoonAnchor;
    REQUIRE(BotDungeonPrepRules::BoonAnchorOf(28.0f, 90.0f, 40.0f) == BoonAnchor::Stand);
    REQUIRE(BotDungeonPrepRules::BoonAnchorOf(28.0f, 10.0f, 40.0f) == BoonAnchor::Stand);
    // The stand lies 59 yards on, the members wait 27 yards from the spawn.
    REQUIRE(BotDungeonPrepRules::BoonAnchorOf(59.0f, 27.0f, 40.0f) == BoonAnchor::Wait);
    REQUIRE(BotDungeonPrepRules::BoonAnchorOf(59.0f, 41.0f, 40.0f) == BoonAnchor::None);
}

TEST_CASE("BotDungeonPrepRules: a boon's use broken by a hit ends at once", "[bots][dungeonprep]")
{
    REQUIRE_FALSE(BotDungeonPrepRules::BoonUseBroken(2600, 4000, true));
    REQUIRE(BotDungeonPrepRules::BoonUseBroken(2600, 4000, false));
    // The cast's end, and a use without a cast.
    REQUIRE_FALSE(BotDungeonPrepRules::BoonUseBroken(3600, 4000, false));
    REQUIRE_FALSE(BotDungeonPrepRules::BoonUseBroken(0, 0, false));
}

TEST_CASE("BotDungeonPrepRules: a stand's boon not begun when the fight there begins ends", "[bots][dungeonprep]")
{
    using BotDungeonPrepRules::StandBoonEnds;
    using BotDungeonPrepRules::StandBoonInFight;
    REQUIRE(StandBoonEnds(true, true, false, false));
    // The gather still runs, the cast has begun, and a use between pulls.
    REQUIRE_FALSE(StandBoonEnds(true, false, false, false));
    REQUIRE_FALSE(StandBoonEnds(true, true, true, false));
    REQUIRE_FALSE(StandBoonEnds(false, true, false, false));
    // A member near the spawn that nothing attacks goes on with it.
    REQUIRE_FALSE(StandBoonEnds(true, true, false, StandBoonInFight(28.0f, false)));
    REQUIRE(StandBoonEnds(true, true, false, StandBoonInFight(28.0f, true)));
    REQUIRE(StandBoonEnds(true, true, false, StandBoonInFight(45.0f, false)));
}

TEST_CASE("BotDungeonPrepRules: a boon's cast begins where no hit lands in it", "[bots][dungeonprep]")
{
    using BotDungeonPrepRules::BoonCast;
    using BotDungeonPrepRules::BoonCastOf;
    REQUIRE(BoonCastOf(-1, 0, 4000, 2500) == BoonCast::Go);
    REQUIRE(BoonCastOf(4500, 0, 4000, 2500) == BoonCast::Go);
    // A hit soon is waited for at the spawn, a later one in the fight.
    REQUIRE(BoonCastOf(1000, 0, 4000, 2500) == BoonCast::Stand);
    REQUIRE(BoonCastOf(3500, 0, 4000, 2500) == BoonCast::Fight);
    // The walk and the form come first: a hit that lands before the cast begins breaks nothing.
    REQUIRE(BoonCastOf(2000, 5000, 4000, 2500) == BoonCast::Go);
    REQUIRE(BoonCastOf(6000, 5000, 4000, 2500) == BoonCast::Fight);
}

TEST_CASE("BotDungeonPrepRules: all the waits for a member far behind share one bound", "[bots][dungeonprep]")
{
    using BotDungeonPrepRules::FarWaitSpent;
    REQUIRE_FALSE(FarWaitSpent(0, 45000));
    REQUIRE_FALSE(FarWaitSpent(44000, 45000));
    REQUIRE(FarWaitSpent(45000, 45000));
    // No bound: the party waits.
    REQUIRE_FALSE(FarWaitSpent(90000, 0));
}

TEST_CASE("BotDungeonPrepRules: the party pulls on while one damage dealer runs to it", "[bots][dungeonprep]")
{
    using BotDungeonPrepRules::PullsWithout;
    // 182 yd at 7 yd a second.
    REQUIRE(PullsWithout(true, 1, false, 26000));
    REQUIRE_FALSE(PullsWithout(false, 1, false, 26000));
    REQUIRE_FALSE(PullsWithout(true, 2, false, 26000));
    REQUIRE_FALSE(PullsWithout(true, 1, true, 26000));
    REQUIRE_FALSE(PullsWithout(true, 1, false, 47000));
}

TEST_CASE("BotDungeonPrepRules: a member uses a boon it passes while the gather is drawn", "[bots][dungeonprep]")
{
    using namespace BotDungeonPrepRules;
    REQUIRE(BoonOnTheWay(true, true, 12.0f, false, false));
    // The first incense lies 41 to 55 yd from the members while the puller draws the first gather.
    REQUIRE_FALSE(BoonOnTheWay(true, true, 55.0f, false, false));
    // A use that came to nothing is tried again from beside the spawn only.
    REQUIRE(BoonOnTheWay(true, true, 4.0f, false, true));
    REQUIRE_FALSE(BoonOnTheWay(true, true, 29.0f, false, true));
    // Not from farther off, with a creature on it, once the pack stands, or on a run without a route.
    REQUIRE_FALSE(BoonOnTheWay(true, true, 75.0f, false, false));
    REQUIRE_FALSE(BoonOnTheWay(true, true, 4.0f, true, false));
    REQUIRE_FALSE(BoonOnTheWay(true, false, 4.0f, false, false));
    REQUIRE_FALSE(BoonOnTheWay(false, true, 4.0f, false, false));

    REQUIRE_FALSE(PassingBoonEnds(true, false, false, 3000, 1000));
    REQUIRE(PassingBoonEnds(true, false, true, 3000, 1000));
    REQUIRE(PassingBoonEnds(true, false, false, PASS_MS + 1000, 1000));
    REQUIRE_FALSE(PassingBoonEnds(true, false, false, PASS_MS + 1000, 7000));
    REQUIRE_FALSE(PassingBoonEnds(true, true, true, PASS_MS + 9000, 1000));
    REQUIRE_FALSE(PassingBoonEnds(false, false, true, PASS_MS + 9000, 1000));
}

TEST_CASE("BotDungeonPrepRules: a speed ability is kept for the longer walk after a boon", "[bots][dungeonprep]")
{
    using namespace BotDungeonPrepRules;
    // 11 yd to the incense, 125 yd from it to the stand, a minute of cooldown.
    REQUIRE(SpeedKeptForWayOn(11.0f, 125.0f, 8.0f, 5000, 60000));
    // The walk to the boon is the longer one, or the ability is ready again for the walk after it.
    REQUIRE_FALSE(SpeedKeptForWayOn(90.0f, 40.0f, 8.0f, 5000, 60000));
    REQUIRE_FALSE(SpeedKeptForWayOn(90.0f, 125.0f, 8.0f, 5000, 0));
    REQUIRE_FALSE(SpeedKeptForWayOn(0.0f, 0.0f, 8.0f, 5000, 60000));
    // 85 yd to the incense and a way on that is ridden but for its last 40 yd: the ability is for the way there.
    REQUIRE_FALSE(SpeedKeptForWayOn(85.0f, 40.0f, 8.0f, 5000, 60000));
}

TEST_CASE("BotDungeonPrepRules: a boon away from the puller is fetched by one member", "[bots][dungeonprep]")
{
    REQUIRE(BoonFetchedAlone(true, true, 215.0f, 40.0f));
    // The party walks by a near spawn, a run without a route walks to it, and so does a party with no other user.
    REQUIRE_FALSE(BoonFetchedAlone(true, true, 28.0f, 40.0f));
    REQUIRE_FALSE(BoonFetchedAlone(false, true, 215.0f, 40.0f));
    REQUIRE_FALSE(BoonFetchedAlone(true, false, 215.0f, 40.0f));
    // With no other user the route's party leaves a far one and uses it where it passes it.
    REQUIRE(BoonLeftOnRoute(true, false, 170.0f, FETCH_YARDS));
    REQUIRE_FALSE(BoonLeftOnRoute(true, false, 28.0f, FETCH_YARDS));
    REQUIRE_FALSE(BoonLeftOnRoute(true, true, 170.0f, FETCH_YARDS));
    REQUIRE_FALSE(BoonLeftOnRoute(false, false, 170.0f, FETCH_YARDS));
    // One behind the party is left: the walk there and back takes the member out of the next gather.
    REQUIRE(BoonWorthFetch(93.0f));
    REQUIRE_FALSE(BoonWorthFetch(113.0f));
    REQUIRE_FALSE(BoonWorthFetch(440.0f));
    // The one that fetches it is back before the next gather stands.
    REQUIRE(BoonBackForGather(60.0f, 60.0f, 7.0f, 30.0));
    REQUIRE_FALSE(BoonBackForGather(60.0f, 150.0f, 7.0f, 30.0));
    REQUIRE(BoonBackForGather(90.0f, 90.0f, 7.0f, -1.0));

    // Away while its order is open, wherever it stands; then until it is back or the return time is over.
    REQUIRE(FetcherAway(true, 5.0f, 40.0f, 0, 90000));
    REQUIRE(FetcherAway(false, 300.0f, 40.0f, 20000, 90000));
    REQUIRE_FALSE(FetcherAway(false, 35.0f, 40.0f, 20000, 90000));
    REQUIRE_FALSE(FetcherAway(false, 300.0f, 40.0f, 90000, 90000));

    // A keyed run's pull waits for it unless it is beside the puller; the walk and a run without a key do not.
    REQUIRE(PullWaitsForFetcher(true, true, 160.0f, 40.0f, false));
    REQUIRE_FALSE(PullWaitsForFetcher(true, true, 35.0f, 40.0f, false));
    REQUIRE_FALSE(PullWaitsForFetcher(true, false, 160.0f, 40.0f, false));
    REQUIRE_FALSE(PullWaitsForFetcher(false, true, 160.0f, 40.0f, false));
    // Nor for one that is ahead of the puller on the way to the pull.
    REQUIRE_FALSE(PullWaitsForFetcher(true, true, 160.0f, 40.0f, true));
    REQUIRE(AheadToPull(true, false, 90.0f, 228.0f, 30.0f));
    REQUIRE_FALSE(AheadToPull(true, false, 240.0f, 228.0f, 30.0f));     // behind it
    REQUIRE_FALSE(AheadToPull(true, false, 20.0f, 228.0f, 30.0f));      // beside the pack, alone
    REQUIRE_FALSE(AheadToPull(false, false, 90.0f, 228.0f, 30.0f));     // the healer goes with the tank
    REQUIRE_FALSE(AheadToPull(true, true, 90.0f, 228.0f, 30.0f));       // it fights
    // The pack carried into the boss whose gate the member is away for is drawn without it.
    REQUIRE(DrawnWithoutFetcher(true, false, true));
    REQUIRE_FALSE(DrawnWithoutFetcher(false, false, true));     // the healer
    REQUIRE_FALSE(DrawnWithoutFetcher(true, true, true));       // it fights
    REQUIRE_FALSE(DrawnWithoutFetcher(true, false, false));     // any other pull
}

TEST_CASE("BotDungeonPrepRules: a waypoint is behind a puller nearer the next one than the leg is long", "[bots][dungeonprep]")
{
    REQUIRE(WaypointBehind(60.0f, 66.0f, 100.0f));
    // Before the waypoint the next one is farther than the leg.
    REQUIRE_FALSE(WaypointBehind(130.0f, 130.0f, 100.0f));
    // Near as the crow flies, but the walk leads round a wall.
    REQUIRE_FALSE(WaypointBehind(60.0f, 180.0f, 100.0f));

    // Asked on the first tick of a path and after a pause of the walk, not on every tick of it.
    REQUIRE(AsksWaypointBehind(true, false));
    REQUIRE(AsksWaypointBehind(false, true));
    REQUIRE_FALSE(AsksWaypointBehind(false, false));
}

TEST_CASE("BotDungeonPrepRules: whether the next route pull may come to a fight", "[bots][dungeonprep]")
{
    REQUIRE_FALSE(ComesBeside(NextPull(), 80.0f));
    NextPull next;
    next.Living = true;
    next.Yd = 40.0f;
    REQUIRE(ComesBeside(next, 80.0f));
    next.PatrolMeets = true;
    REQUIRE_FALSE(ComesBeside(next, 80.0f));
    next.PatrolMeets = false;
    next.Yd = 81.0f;
    REQUIRE_FALSE(ComesBeside(next, 80.0f));
    next.Yd = 60.0f;
    // A boss the tank holds beside the fight comes like a pack.
    next.Boss = true;
    REQUIRE_FALSE(ComesBeside(next, 80.0f));
    next.BossHolds = true;
    REQUIRE(ComesBeside(next, 80.0f));
    next.Carried = true;
    REQUIRE_FALSE(ComesBeside(next, 80.0f));
    next.Carried = false;
    // One creature the guide keeps a lust for is fought at its own place; a gather with a lust comes like any other.
    next.LustAlone = KeepsLustAlone(1, true);
    REQUIRE_FALSE(ComesBeside(next, 80.0f));
    next.LustAlone = KeepsLustAlone(5, true) || KeepsLustAlone(1, false);
    REQUIRE(ComesBeside(next, 80.0f));
    // The puller's own way round what it must not wake is measured too.
    REQUIRE(FetchHolds(0.0f, 80.0f, 10));
    REQUIRE(FetchHolds(80.0f, 80.0f, 10));
    REQUIRE_FALSE(FetchHolds(120.0f, 80.0f, 10));
    REQUIRE_FALSE(FetchHolds(120.0f, 80.0f, FOUGHT_FEW + 1));
    // The last few creatures come along with the tank, however long its way.
    REQUIRE(FetchHolds(120.0f, 80.0f, FOUGHT_FEW));
}

TEST_CASE("BotDungeonPrepRules: how long the last creatures may live on before a boss that starts by a script", "[bots][dungeonprep]")
{
    REQUIRE(WalkOnSec(4.0f, 0.0f) == 4.0f);
    REQUIRE(WalkOnSec(4.0f, 5.0f) == 4.0f);
    REQUIRE(WalkOnSec(4.0f, 10.2f) > 8.6f);
    REQUIRE(WalkOnSec(4.0f, 10.2f) < 8.8f);
    REQUIRE(WalkOnSec(0.0f, 10.2f) == 0.0f);
    // Loa Speaker Nanea, 111 yd ahead, attacks 10.2 s after a member is within 50 yd of her place. The last creatures of the pull before live up to
    // twice as long as the damage they take as the puller leaves says: they are dead by then.
    float const attacksSec = (111.0f - 50.0f) / 7.0f + 10.2f;
    REQUIRE(2.0f * WalkOnSec(4.0f, 10.2f) < attacksSec);
    Leftover last;
    last.Creatures = 2;
    last.DeathSec = 8.0;
    last.HealersReady = true;
    REQUIRE_FALSE(LeavesLeftover(last, WalkOnSec(4.0f, 0.0f)));
    REQUIRE(LeavesLeftover(last, WalkOnSec(4.0f, 10.2f)));
    last.DeathSec = 9.0;
    REQUIRE_FALSE(LeavesLeftover(last, WalkOnSec(4.0f, 10.2f)));
}

TEST_CASE("BotDungeonPrepRules: the pack that comes with a pull", "[bots][dungeonprep]")
{
    // Linked one by one within 10 yd; a formation member comes from any distance; what stands apart stays.
    std::vector<Waiting> const waiting{ { 0.0f, 0.0f, 0 }, { 60.0f, 0.0f, 7 }, { 9.0f, 0.0f, 0 }, { 18.0f, 0.0f, 7 }, { 30.0f, 0.0f, 0 }, { 60.0f, 9.0f, 0 } };
    REQUIRE(ComesWith(waiting, 0, 10.0f) == std::vector<std::size_t>{ 0, 2, 3, 1, 5 });
    REQUIRE(ComesWith(waiting, 4, 10.0f) == std::vector<std::size_t>{ 4 });
    REQUIRE(ComesWith(waiting, 6, 10.0f).empty());
    // Two creatures without a formation are not one.
    REQUIRE(ComesWith({ { 0.0f, 0.0f, 0 }, { 50.0f, 0.0f, 0 } }, 0, 10.0f).size() == 1);
}

TEST_CASE("BotDungeonPrepRules: two packs become one", "[bots][dungeonprep]")
{
    std::vector<int> const pack{ 1, 2, 3 };
    std::set<int> const before{ 3, 4, 5, 6 };
    // The dead stay out, one the new pack already holds is not doubled.
    REQUIRE(JoinsPack(pack, before, [](int guid) { return guid != 5; }) == std::vector<int>{ 4, 6 });
    REQUIRE(JoinsPack(pack, before, [](int) { return false; }).empty());
    REQUIRE(JoinsPack(std::vector<int>(), before, [](int) { return true; }).size() == 4);
}

TEST_CASE("The gather of a route given to the party is taken whole by a complete party", "[BotDungeonPrepRules]")
{
    using BotDungeonPrepRules::GivenGatherWhole;
    REQUIRE(GivenGatherWhole(true, 5, 5));
    // A member dead or away as it starts: the projection decides.
    REQUIRE_FALSE(GivenGatherWhole(true, 5, 4));
    REQUIRE_FALSE(GivenGatherWhole(false, 5, 5));
}

TEST_CASE("BotDungeonPrepRules: what is left of a fight splits no given gather", "[bots][dungeonprep]")
{
    // Nothing fought beside it: all of it.
    REQUIRE(GatherTakeOf(true, false, false) == GatherTake::Whole);
    REQUIRE(GatherTakeOf(true, false, true) == GatherTake::Whole);
    // Asked for beside a fight: all of it or nothing. The pull that begins there takes all of it.
    REQUIRE(GatherTakeOf(true, true, false) == GatherTake::WholeOrNone);
    REQUIRE(GatherTakeOf(true, true, true) == GatherTake::Whole);
    // A party of its own route, or one that is not complete, takes what the projection says.
    REQUIRE(GatherTakeOf(false, false, true) == GatherTake::Steps);
    REQUIRE(GatherTakeOf(false, true, false) == GatherTake::Steps);
}

TEST_CASE("A healer rests behind a passage, not before it", "[BotDungeonPrepRules]")
{
    using BotDungeonPrepRules::HealerRestsHere;
    REQUIRE(HealerRestsHere(false, false));
    REQUIRE_FALSE(HealerRestsHere(false, true));
    REQUIRE_FALSE(HealerRestsHere(true, false));
}

TEST_CASE("A gather stops at the run's bound of creatures", "[BotDungeonPrepRules]")
{
    using BotDungeonPrepRules::GatherSizeHolds;
    REQUIRE(GatherSizeHolds(0.0f, 40, 0));
    REQUIRE(GatherSizeHolds(0.0f, 11, 11));
    REQUIRE_FALSE(GatherSizeHolds(0.0f, 12, 11));
    REQUIRE(GatherSizeHolds(6 * 0.5f, 8, 11));
    REQUIRE_FALSE(GatherSizeHolds(3.5f, 8, 11));
}

TEST_CASE("BotDungeonPrepRules: the start area's edge on the way out", "[bots][keystone]")
{
    std::vector<BotDungeonPrepRules::Point2> const way = { { 4411.0f, -4920.0f }, { 4481.0f, -4912.0f } };
    BotDungeonPrepRules::Point2 const edge = BotDungeonPrepRules::EdgeOnWay(way, { 4417.0f, -4919.0f }, 44.0f);
    REQUIRE(std::hypot(edge.X - 4417.0f, edge.Y + 4919.0f) >= 44.0f);
    REQUIRE(std::hypot(edge.X - 4417.0f, edge.Y + 4919.0f) < 49.0f);
    REQUIRE(BotDungeonPrepRules::EdgeOnWay(way, { 4417.0f, -4919.0f }, 200.0f).X == 4481.0f);
    REQUIRE(BotDungeonPrepRules::EdgeOnWay({}, { 1.0f, 2.0f }, 44.0f).X == 1.0f);
}

TEST_CASE("Prep rules: healers below their ready line begin a boss beside a fight with the mana for it", "[botprep]")
{
    using namespace BotDungeonPrepRules;
    // nothing known of the boss: the fixed line
    CHECK(BossManaNeed({}) == BOSS_HEALER_MANA_PCT);
    CHECK(HealerTakesBoss(85.0f, {}));
    CHECK_FALSE(HealerTakesBoss(84.0f, {}));
    CHECK(BossManaNeed({ 7.3, 0.0, 0.0 }) == BOSS_HEALER_MANA_PCT);
    // The Hoardmonger at +20 with 27 s of its pack left: about 60 percent
    BossDemand const hoard20{ 7.3, 187.0, 27.0 };
    CHECK(BossManaNeed(hoard20) > 55.0f);
    CHECK(BossManaNeed(hoard20) < 65.0f);
    CHECK(HealerTakesBoss(66.0f, hoard20));
    // at +24 the fight costs more than any reserve leaves: the fixed line is the most that is asked
    CHECK(BossManaNeed({ 10.7, 255.0, 0.0 }) == BOSS_HEALER_MANA_PCT);
    CHECK_FALSE(HealerTakesBoss(78.0f, { 10.7, 255.0, 0.0 }));
    // a boss healed on the mana that comes back
    CHECK(HealerTakesBoss(50.0f, { 5.8, 215.0, 0.0 }));
    CHECK_FALSE(HealerTakesBoss(40.0f, { 5.8, 215.0, 0.0 }));
}

TEST_CASE("Prep rules: the mana a boss costs a second covers the measured fights", "[botprep]")
{
    using namespace BotDungeonPrepRules;
    // the boss's damage a second in percent of the party's health, and the most mana the healer was below its first strike's, a second
    struct { double Load, ManaPctS; } const fights[] = {
        { 10.7, 0.27 }, { 10.7, 0.29 }, { 10.7, 0.29 }, { 10.7, 0.24 }, { 10.7, 0.37 }, { 10.7, 0.21 }, { 7.3, 0.07 }, { 7.3, 0.07 }, { 7.3, 0.13 },
        { 7.3, 0.13 }, { 5.8, 0.04 }, { 5.8, 0.03 }, { 5.1, 0.09 }, { 5.1, 0.08 }, { 5.1, 0.05 }, { 4.0, 0.06 }, { 4.0, 0.05 },
        { 10.1, 0.26 }, { 7.8, 0.16 }, { 7.1, 0.09 }, { 5.5, 0.04 } };
    for (auto const& fight : fights)
        CHECK(BossManaPctS(fight.Load) >= fight.ManaPctS);
}

TEST_CASE("Prep rules: the last creatures of a fight are walked away from towards a pull too far to be brought to it", "[botprep]")
{
    // A walk of 150 yd: the last three may live on for FAR_WALK_ON_S, more creatures keep the puller.
    CHECK(FarWalkOnSec(4.0f, 21.4f, 3) == FAR_WALK_ON_S);
    CHECK(FarWalkOnSec(4.0f, 21.4f, 4) == 4.0f);
    CHECK(FarWalkOnSec(4.0f, 6.0f, 2) == 6.0f);
    CHECK(FarWalkOnSec(4.0f, 2.0f, 2) == 4.0f);
    CHECK(FarWalkOnSec(12.0f, 21.4f, 2) == 12.0f);
    CHECK(FarWalkOnSec(0.0f, 21.4f, 2) == 0.0f);
    Leftover left;
    left.Creatures = 2;
    left.DeathSec = 7.0;
    CHECK_FALSE(LeavesLeftover(left, 4.0f));
    CHECK(LeavesLeftover(left, FarWalkOnSec(4.0f, 21.4f, left.Creatures)));
    left.TankPct = LEFTOVER_TANK_PCT - 1.0f;
    CHECK_FALSE(LeavesLeftover(left, FarWalkOnSec(4.0f, 21.4f, left.Creatures)));
}

TEST_CASE("Prep rules: every state in which the next pull is not asked about has its name", "[botprep]")
{
    auto const why = [](auto change)
    {
        AskView view;
        view.Keystone = view.Guided = view.Tank = view.Pack = true;
        change(view);
        return std::string(NotAsked(view));
    };
    CHECK(why([](AskView&) {}).empty());
    CHECK(why([](AskView& v) { v.Keystone = false; }) == "no_keystone");
    CHECK(why([](AskView& v) { v.Guided = false; }) == "no_guide");
    CHECK(why([](AskView& v) { v.Ends = true; }) == "run_ends");
    CHECK(why([](AskView& v) { v.Enters = true; }) == "entry");
    CHECK(why([](AskView& v) { v.Tank = false; }) == "no_tank");
    CHECK(why([](AskView& v) { v.Recovers = v.Gathers = true; }) == "recovery");
    CHECK(why([](AskView& v) { v.Gathers = v.Walks = true; }) == "gathers");
    CHECK(why([](AskView& v) { v.Walks = true; v.Pack = false; }) == "walks_to_pull");
    CHECK(why([](AskView& v) { v.Pack = false; }) == "no_pack");
    CHECK(why([](AskView& v) { v.Cleared = true; }) == "pack_dead");
}

TEST_CASE("Prep rules: a rider leaves the fight with its mount", "[botprep]")
{
    std::set<int> const fight{ 1, 2 };
    auto const riders = [](int guid) { return guid == 2 ? std::vector<int>{ 7 } : std::vector<int>{}; };
    CHECK(WithRiders(fight, riders) == std::set<int>{ 1, 2, 7 });
    CHECK(WithRiders(std::set<int>{ 1 }, riders) == std::set<int>{ 1 });
    // The pack the puller leaves holds nothing back once the rider goes with the mount.
    CHECK(LetGoWith(std::vector<int>{ 1, 2, 7 }, WithRiders(fight, riders)).empty());
    CHECK(LetGoWith(std::vector<int>{ 1, 2, 7, 9 }, WithRiders(fight, riders)) == std::vector<int>{ 9 });
}

TEST_CASE("Prep rules: the puller goes on without the damage dealers that finish the fight it leaves", "[botprep]")
{
    CHECK(FinishesLeftover(true, true, true, false, 29.0f));
    CHECK(FinishesLeftover(true, true, true, false, FINISHES_YD));
    CHECK_FALSE(FinishesLeftover(true, true, true, false, FINISHES_YD + 1.0f));
    // No fight is left, the healer, one that has nothing to finish, one with another creature on it.
    CHECK_FALSE(FinishesLeftover(false, true, true, false, 14.0f));
    CHECK_FALSE(FinishesLeftover(true, false, true, false, 14.0f));
    CHECK_FALSE(FinishesLeftover(true, true, false, false, 14.0f));
    CHECK_FALSE(FinishesLeftover(true, true, true, true, 14.0f));
}

TEST_CASE("Boon: no member walks to one while the tank draws or the party fights", "[botdungeonpreprules]")
{
    using BotDungeonPrepRules::BoonWayOpen;
    REQUIRE(BoonWayOpen(false, 60.0f));
    REQUIRE_FALSE(BoonWayOpen(true, 58.0f));
    REQUIRE(BoonWayOpen(true, 12.0f));
}

TEST_CASE("Boon: a member that set out between two pulls goes on while the tank draws the next gather", "[botdungeonpreprules]")
{
    using BotDungeonPrepRules::FetchGoesOn;
    REQUIRE(FetchGoesOn(true, true, false, false));
    REQUIRE_FALSE(FetchGoesOn(false, true, false, false));
    REQUIRE_FALSE(FetchGoesOn(true, false, false, false));
    REQUIRE_FALSE(FetchGoesOn(true, true, true, false));
    REQUIRE_FALSE(FetchGoesOn(true, true, false, true));
}

TEST_CASE("BotDungeonPrepRules: a pack carried into its boss is drawn whatever is left of the fight", "[bots][dungeonprep]")
{
    // Six creatures at full health, the next pack a few seconds away.
    REQUIRE_FALSE(FoughtHolds(153.0, 6, 2.5, 60.0f));
    CHECK_FALSE(LeavesFought(false, 153.0, 6, 2.5, 60.0f));
    CHECK(LeavesFought(true, 153.0, 6, 2.5, 60.0f));
    // Any other pack follows the health left.
    CHECK(LeavesFought(false, 8.0, 4, 5.5, 77.0f));
}
