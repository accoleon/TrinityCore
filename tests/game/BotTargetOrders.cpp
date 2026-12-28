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
#include "BotOrderBoard.h"
#include "BotPriorityEnemy.h"
#include "BotCasterEscort.h"
#include "BotTargetPlanner.h"
#include <algorithm>
#include <array>
#include "BotOutputModel.h"
#include <string>

namespace
{
    using namespace BotTargetPlan;

    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Raid = Guid(900);
    constexpr uint32 Now = 100000;

    struct Fixture
    {
        BotOrder::Board Orders;
        State LaneState;
        Lane TheLane{ Orders, LaneState };
        Config Cfg = []
        {
            Config config;
            config.Margin = 1.3f;
            return config;
        }();

        std::vector<Order> PlanAndCommit(Snapshot const& snapshot)
        {
            TheLane.Sweep(snapshot, Cfg);
            std::vector<Order> plan = Plan(snapshot, TheLane, Cfg);
            TheLane.Commit(snapshot, plan, Cfg);
            return plan;
        }

        Order const* OpenOf(ObjectGuid bot) const { return TheLane.OpenOrderOf(bot); }
    };

    Enemy MakeEnemy(ObjectGuid guid, uint32 entry, UnitKind kind, int32 rank, uint64 health, bool noDamage = false, float eta = 0.0f)
    {
        Enemy enemy;
        enemy.Guid = guid;
        enemy.Entry = entry;
        enemy.Name = "unit";
        enemy.Kind = kind;
        enemy.Rank = rank;
        enemy.SpawnOrder = guid.GetCounter();
        enemy.Health = health;
        enemy.MaxHealth = health;
        enemy.NoDamage = noDamage;
        enemy.EtaSec = eta;
        // The kill-first creatures of Den of Nalorakk;
        enemy.KillFirst = kind == UnitKind::Priority && (entry == 245567 || entry == 272074 || entry == 248666 || entry == 246591 || entry == 244759);
        return enemy;
    }

    Dealer MakeDealer(uint64 low, bool ranged, float rate, std::vector<ObjectGuid> const& reach, float yd = 20.0f)
    {
        Dealer dealer;
        dealer.Bot = Guid(low);
        dealer.Name = "dealer" + std::to_string(low);
        dealer.Ranged = ranged;
        dealer.RatePerSec = rate;
        for (ObjectGuid const& enemy : reach)
            dealer.Reaches.push_back({ enemy, yd + float(low) * 0.1f, true });
        return dealer;
    }

    Snapshot Fight(std::vector<Enemy> enemies, std::vector<Dealer> dealers, uint32 now = Now)
    {
        Snapshot snapshot;
        snapshot.NowMs = now;
        Party party;
        party.Guid = Raid;
        party.Encounter = 3470;
        party.Enemies = std::move(enemies);
        party.Dealers = std::move(dealers);
        snapshot.Parties.push_back(std::move(party));
        return snapshot;
    }

    std::size_t CountOn(std::vector<Order> const& plan, ObjectGuid target, BotOrder::TargetRole role)
    {
        std::size_t n = 0;
        for (Order const& order : plan)
            if (order.Target == target && order.Pick.Role == role)
                ++n;
        return n;
    }
}

namespace
{
    ObjectGuid const Vexhul = Guid(510);
    ObjectGuid const Ithraz = Guid(511);

    Enemy MakeTwin(ObjectGuid guid, uint32 entry, uint64 health, float x, float y)
    {
        Enemy enemy = MakeEnemy(guid, entry, UnitKind::Boss, 0, health);
        enemy.MaxHealth = 1000000;
        enemy.X = x;
        enemy.Y = y;
        enemy.CombatReach = 28.0f;
        return enemy;
    }
}

TEST_CASE("Target planner: two bosses within reach of one another share the dealers by health left", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 10; ++i)
        dealers.push_back(MakeDealer(i, i % 2 == 0, 100.0f, { Vexhul, Ithraz }));
    // The Twin Fangs: centres 32 yd apart, each body 28 yd.
    std::vector<Order> const plan = f.PlanAndCommit(Fight({ MakeTwin(Vexhul, 257361, 1000000, 691.6f, -16.2f),
        MakeTwin(Ithraz, 257368, 1000000, 691.3f, 15.9f) }, dealers));
    REQUIRE(CountOn(plan, Vexhul, BotOrder::TargetRole::Focus) == 5);
    REQUIRE(CountOn(plan, Ithraz, BotOrder::TargetRole::Focus) == 5);

    // Ithraz falls behind to 60% of Vexhul's health left: the dealers move until each boss's rate matches its share
    // (Vexhul 10/16 of the rate, about 6 of the 10), and the rest keep their boss and their order.
    std::vector<Order> const later = f.PlanAndCommit(Fight({ MakeTwin(Vexhul, 257361, 1000000, 691.6f, -16.2f),
        MakeTwin(Ithraz, 257368, 600000, 691.3f, 15.9f) }, dealers, Now + 500));
    REQUIRE(CountOn(later, Vexhul, BotOrder::TargetRole::Focus) == 6);
    REQUIRE(CountOn(later, Ithraz, BotOrder::TargetRole::Focus) == 4);
    std::size_t kept = 0;
    for (Order const& order : later)
        if (order.Id != 0)
            ++kept;
    REQUIRE(kept == 9);

    // Within the tolerance nobody moves.
    std::vector<Order> const steady = f.PlanAndCommit(Fight({ MakeTwin(Vexhul, 257361, 950000, 691.6f, -16.2f),
        MakeTwin(Ithraz, 257368, 600000, 691.3f, 15.9f) }, dealers, Now + 1000));
    for (Order const& order : steady)
        REQUIRE(order.Id != 0);
}

TEST_CASE("Target planner: on trash the dealers kill the first kill-first creature, the tank keeps the pack, the healers heal", "[bottarget]")
{
    // Route pull 5 of Den of Nalorakk: two Starvation Effigies (kill_first rank 0) and a Volatile Totem (rank 1) fight
    // the party; the tank holds the Spirit of Hunger (not in the snapshot: only kill-first creatures are).
    ObjectGuid const Effigy1 = Guid(801);
    ObjectGuid const Effigy2 = Guid(802);
    ObjectGuid const Totem = Guid(799);
    ObjectGuid const Spirit = Guid(810);
    Fixture f;
    std::vector<Dealer> dealers;
    dealers.push_back(MakeDealer(1, false, 100.0f, { Effigy1, Effigy2, Totem }));
    dealers.push_back(MakeDealer(2, false, 120.0f, { Effigy1, Effigy2, Totem }));
    dealers.push_back(MakeDealer(5, true, 90.0f, { Effigy1, Effigy2, Totem }));
    Dealer healer = MakeDealer(3, true, 0.0f, { Effigy1, Effigy2, Totem });
    healer.Role = MemberRole::Healer;
    Dealer tank = MakeDealer(4, false, 50.0f, { Effigy1, Effigy2, Totem });
    tank.Role = MemberRole::Tank;
    tank.Tanking = Spirit;
    dealers.push_back(healer);
    dealers.push_back(tank);
    Snapshot snapshot = Fight({ MakeEnemy(Effigy2, 245567, UnitKind::Priority, 0, 300000), MakeEnemy(Totem, 272074, UnitKind::Priority, 1, 50000),
        MakeEnemy(Effigy1, 245567, UnitKind::Priority, 0, 300000) }, dealers);
    snapshot.Parties[0].Encounter = 0;
    snapshot.Parties[0].Trash = true;
    std::vector<Order> const plan = f.PlanAndCommit(snapshot);
    // The lowest rank, then the one summoned first: Effigy1, by every damage dealer, melee and ranged alike.
    REQUIRE(CountOn(plan, Effigy1, BotOrder::TargetRole::Focus) == 3);
    REQUIRE(CountOn(plan, Effigy2, BotOrder::TargetRole::Focus) == 0);
    REQUIRE(CountOn(plan, Totem, BotOrder::TargetRole::Focus) == 0);
    for (Order const& order : plan)
        REQUIRE((order.Bot != healer.Bot && order.Bot != tank.Bot));

    // Effigy1 dead: the next order goes to Effigy2. A tank that holds nothing takes it too.
    Fixture g;
    tank.Tanking = ObjectGuid::Empty;
    dealers[4] = tank;
    Snapshot next = Fight({ MakeEnemy(Effigy2, 245567, UnitKind::Priority, 0, 300000), MakeEnemy(Totem, 272074, UnitKind::Priority, 1, 50000) }, dealers);
    next.Parties[0].Trash = true;
    std::vector<Order> const nextPlan = g.PlanAndCommit(next);
    REQUIRE(CountOn(nextPlan, Effigy2, BotOrder::TargetRole::Focus) == 4);
    for (Order const& order : nextPlan)
        REQUIRE(order.Bot != healer.Bot);

    // No kill-first creature left: the party drops out of the snapshot and its orders close.
    Snapshot empty;
    empty.NowMs = Now + 1000;
    g.PlanAndCommit(empty);
    REQUIRE(g.OpenOf(dealers[0].Bot) == nullptr);
}

TEST_CASE("Target planner: creatures that burn the party are shared out by what their lives cost", "[bottarget]")
{
    // Three dealers beside the first of three alike creatures.
    auto const strikersOf = [](float secondX, float thirdX)
    {
        std::vector<Enemy> enemies;
        for (auto const& [low, x] : { std::pair{ 901, 0.0f }, std::pair{ 902, secondX }, std::pair{ 903, thirdX } })
        {
            enemies.push_back(MakeEnemy(Guid(low), 272074, UnitKind::Priority, 0, 450000));
            enemies.back().X = x;
        }
        std::vector<Dealer> dealers;
        for (uint64 const low : { 1, 2, 3 })
        {
            dealers.push_back(MakeDealer(low, false, 110000.0f, {}));
            for (Enemy const& enemy : enemies)
                dealers.back().Reaches.push_back({ enemy.Guid, std::abs(enemy.X), enemy.X <= 5.0f, -1.0f, std::max(0.0f, std::abs(enemy.X) - 5.0f) });
        }
        Fixture f;
        Snapshot snapshot = Fight(enemies, dealers);
        snapshot.Parties[0].Encounter = 0;
        snapshot.Parties[0].Trash = true;
        std::vector<Order> const orders = f.PlanAndCommit(snapshot);
        std::array<std::size_t, 3> on{};
        for (std::size_t i = 0; i < on.size(); ++i)
            on[i] = CountOn(orders, enemies[i].Guid, BotOrder::TargetRole::Focus);
        return on;
    };

    // Side by side they die one after the other to all three. A walk apart, not every dealer stays: another is under way before the first is dead.
    std::array<std::size_t, 3> const together = strikersOf(3.0f, 5.0f);
    CHECK(*std::max_element(together.begin(), together.end()) == 3);
    std::array<std::size_t, 3> const apart = strikersOf(28.0f, 45.0f);
    CHECK(apart[0] >= 1);
    CHECK(apart[0] < 3);
    CHECK(apart[0] + apart[1] + apart[2] == 3);
}

TEST_CASE("Target planner: the prisons a strike kills in are broken before the one of a tank that outlives it", "[bottarget]")
{
    ObjectGuid const tank = Guid(601), healer = Guid(602), dealer = Guid(603);
    // Prisons in the area of their jailer's next strike.
    auto const prison = [](ObjectGuid guid, bool tankHeld, bool healerHeld, bool outlives, uint64 leftPct)
    {
        Enemy enemy = MakeEnemy(guid, 246591, UnitKind::Priority, 0, leftPct);
        enemy.MaxHealth = 100;
        enemy.Prison = true;
        enemy.Among = PrisonRank(tankHeld, healerHeld, 0, false, false, true, outlives, float(leftPct));
        return enemy;
    };
    auto const struckBy = [&](bool outlives, uint64 healerLeft, uint64 dealerLeft)
    {
        Fixture f;
        // The tank's prison is the nearest, and the first summoned.
        std::vector<Dealer> dealers;
        for (uint64 low : { 1, 2 })
        {
            Dealer one = MakeDealer(low, false, 100.0f, {});
            one.Reaches = { { tank, 1.0f, true }, { healer, 3.0f, true }, { dealer, 4.0f, true } };
            dealers.push_back(one);
        }
        std::vector<Order> const plan = f.PlanAndCommit(Fight({ prison(tank, true, false, outlives, 100), prison(healer, false, true, false, healerLeft),
            prison(dealer, false, false, false, dealerLeft) }, dealers));
        for (ObjectGuid const& target : { tank, healer, dealer })
            if (CountOn(plan, target, BotOrder::TargetRole::Focus) == dealers.size())
                return target;
        return ObjectGuid::Empty;
    };
    CHECK(struckBy(true, 100, 100) == healer);
    CHECK(struckBy(true, 90, 25) == dealer);
    CHECK(struckBy(true, 30, 60) == healer);
    CHECK(struckBy(false, 90, 5) == tank);
}

TEST_CASE("Target planner: the dealers divide the prisons so that every one is open before the strike", "[bottarget]")
{
    ObjectGuid const beside = Guid(601), healer = Guid(602);
    auto const prison = [](ObjectGuid guid, MemberRole holds, uint64 left, float dueSec)
    {
        Enemy enemy = MakeEnemy(guid, 246591, UnitKind::Priority, 0, left);
        enemy.MaxHealth = 1000;
        enemy.Prison = true;
        enemy.Holds = holds;
        enemy.DueSec = dueSec;
        enemy.Among = PrisonRank(false, holds == MemberRole::Healer, 0, false, false, true, false, float(left) / 10.0f);
        return enemy;
    };
    // The first is held and reaches one prison, the second reaches both.
    Dealer held = MakeDealer(1, false, 100.0f, {});
    held.Reaches = { { beside, 1.0f, true } };
    Dealer loose = MakeDealer(2, false, 100.0f, {});
    loose.Reaches = { { beside, 1.0f, true }, { healer, 4.0f, true } };
    auto const targetOf = [&](float dueSec, uint64 besideLeft, uint64 healerLeft, float heldRate = 100.0f)
    {
        Fixture f;
        held.RatePerSec = heldRate;
        f.PlanAndCommit(Fight({ prison(beside, MemberRole::Dealer, besideLeft, dueSec), prison(healer, MemberRole::Healer, healerLeft, dueSec) }, { held, loose }));
        REQUIRE(f.OpenOf(held.Bot));
        CHECK(f.OpenOf(held.Bot)->Target == beside);
        REQUIRE(f.OpenOf(loose.Bot));
        return f.OpenOf(loose.Bot)->Target;
    };
    // The held dealer breaks its prison in time alone.
    CHECK(targetOf(6.0f, 500, 900) == healer);
    // It does not, and the loose one helps it: the healer's comes after it.
    CHECK(targetOf(12.0f, 1300, 1400) == beside);
    // Only one of the two is still broken before the strike.
    CHECK(targetOf(3.0f, 200, 300, 50.0f) == healer);
}

TEST_CASE("Target planner: a dealer leaves a prison no strike kills in for one it reaches where the strike does", "[bottarget]")
{
    ObjectGuid const tank = Guid(601), dealer = Guid(603);
    auto const prison = [](ObjectGuid guid, bool tankHeld, uint64 leftPct)
    {
        Enemy enemy = MakeEnemy(guid, 246591, UnitKind::Priority, 0, leftPct);
        enemy.MaxHealth = 100;
        enemy.Prison = true;
        enemy.Among = PrisonRank(tankHeld, false, 0, false, false, true, tankHeld, float(leftPct));
        return enemy;
    };
    Fixture f;
    Dealer one = MakeDealer(1, false, 100.0f, {});
    // Held itself, it reaches the tank's prison alone.
    one.Reaches = { { tank, 1.0f, true } };
    f.PlanAndCommit(Fight({ prison(tank, true, 100), prison(dealer, false, 100) }, { one }));
    REQUIRE(f.OpenOf(one.Bot));
    CHECK(f.OpenOf(one.Bot)->Target == tank);
    one.Reaches.push_back({ dealer, 4.0f, true });
    f.PlanAndCommit(Fight({ prison(tank, true, 80), prison(dealer, false, 100) }, { one }));
    REQUIRE(f.OpenOf(one.Bot));
    CHECK(f.OpenOf(one.Bot)->Target == dealer);
    // The one it breaks out of the strike it stays on.
    f.PlanAndCommit(Fight({ prison(tank, true, 10), prison(dealer, false, 90) }, { one }));
    REQUIRE(f.OpenOf(one.Bot));
    CHECK(f.OpenOf(one.Bot)->Target == dealer);
}
