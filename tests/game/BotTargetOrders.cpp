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
#include "BotOutputModel.h"
#include <cmath>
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
    ObjectGuid const Nekzali = Guid(500);
    ObjectGuid const Echo1 = Guid(601);
    ObjectGuid const Echo2 = Guid(602);
    ObjectGuid const Amani1 = Guid(701);
    ObjectGuid const Amani2 = Guid(702);
    constexpr uint32 Now = 100000;

    struct Fixture
    {
        BotOrder::Board Orders;
        State LaneState;
        Lane TheLane{ Orders, LaneState };
        Config Cfg = []
        {
            Config config;
            config.ReactionSec = 3.0f;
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

TEST_CASE("Target planner: the boss is the focus with no add", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 4; ++i)
        dealers.push_back(MakeDealer(i, true, 100.0f, { Nekzali }));
    std::vector<Order> const plan = f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000) }, dealers));
    REQUIRE(plan.size() == 4);
    REQUIRE(CountOn(plan, Nekzali, BotOrder::TargetRole::Focus) == 4);
    for (Order const& order : f.TheLane.Orders())
        REQUIRE(order.State == OrderState::Issued);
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

TEST_CASE("Target planner: bosses far apart keep the first boss as the focus while their health order changes", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 4; ++i)
        dealers.push_back(MakeDealer(i, true, 100.0f, { Vexhul, Ithraz }));
    auto const fight = [&](uint64 firstHealth, uint64 secondHealth, uint32 now)
    {
        Enemy first = MakeTwin(Vexhul, 1, firstHealth, 0.0f, 0.0f);
        Enemy second = MakeTwin(Ithraz, 2, secondHealth, 100.0f, 0.0f);
        first.CombatReach = 2.0f;
        second.CombatReach = 2.0f;
        return Fight({ first, second }, dealers, now);
    };
    std::vector<Order> const plan = f.PlanAndCommit(fight(800000, 900000, Now));
    REQUIRE(CountOn(plan, Vexhul, BotOrder::TargetRole::Focus) == 4);
    std::vector<Order> const later = f.PlanAndCommit(fight(950000, 600000, Now + 500));
    REQUIRE(CountOn(later, Vexhul, BotOrder::TargetRole::Focus) == 4);
    REQUIRE(CountOn(later, Ithraz, BotOrder::TargetRole::Focus) == 0);
}

TEST_CASE("Target planner: a priority add away from the bosses is the ranged dealers' focus, the melee stay on the bosses", "[bottarget]")
{
    ObjectGuid const Spawn = Guid(520);
    auto const spawn = [&]()
    {
        Enemy enemy = MakeEnemy(Spawn, 264023, UnitKind::Priority, 0, 200000);
        enemy.X = 636.4f;
        enemy.Y = 0.3f;
        enemy.CombatReach = 1.5f;
        return enemy;
    };
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 10; ++i)
        dealers.push_back(MakeDealer(i, i % 2 == 0, 100.0f, { Vexhul, Ithraz, Spawn }));
    // The Twin Fangs: a Spawn of Vexhul rises 28 yd off the twins' bodies.
    {
        Fixture f;
        std::vector<Order> const plan = f.PlanAndCommit(Fight({ MakeTwin(Vexhul, 257361, 1000000, 691.6f, -16.2f),
            MakeTwin(Ithraz, 257368, 1000000, 691.3f, 15.9f), spawn() }, dealers));
        REQUIRE(CountOn(plan, Spawn, BotOrder::TargetRole::Focus) == 5);
        REQUIRE(CountOn(plan, Vexhul, BotOrder::TargetRole::Focus) + CountOn(plan, Ithraz, BotOrder::TargetRole::Focus) == 5);
        for (Order const& order : plan)
            REQUIRE((order.Target == Spawn) == (order.Bot.GetCounter() % 2 == 0));
    }
    // The same add shielding the boss (an Echo of Jawae's tether) is every dealer's focus.
    {
        Fixture f;
        Snapshot snapshot = Fight({ MakeTwin(Vexhul, 257361, 1000000, 691.6f, -16.2f),
            MakeTwin(Ithraz, 257368, 1000000, 691.3f, 15.9f), spawn() }, dealers);
        snapshot.Parties.front().AddShield = true;
        REQUIRE(CountOn(f.PlanAndCommit(snapshot), Spawn, BotOrder::TargetRole::Focus) == 10);
    }
    // A party with no ranged dealer that can take the add: the melee dealers walk to it.
    {
        std::vector<Dealer> melee;
        for (uint64 i = 1; i <= 3; ++i)
            melee.push_back(MakeDealer(i, false, 100.0f, { Vexhul, Spawn }));
        Fixture f;
        REQUIRE(CountOn(f.PlanAndCommit(Fight({ MakeTwin(Vexhul, 257361, 1000000, 691.6f, -16.2f), spawn() }, melee)), Spawn,
            BotOrder::TargetRole::Focus) == 3);
        // A dead ranged dealer does not hold them off it.
        melee.push_back(MakeDealer(4, true, 100.0f, { Vexhul, Spawn }));
        melee.back().Alive = false;
        Fixture g;
        REQUIRE(CountOn(g.PlanAndCommit(Fight({ MakeTwin(Vexhul, 257361, 1000000, 691.6f, -16.2f), spawn() }, melee)), Spawn,
            BotOrder::TargetRole::Focus) == 3);
    }
}

TEST_CASE("Target planner: the first priority add is the focus, the shielded boss is held", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 3; ++i)
        dealers.push_back(MakeDealer(i, i != 3, 100.0f, { Nekzali, Echo1, Echo2 }));
    // The second Echo has the lower rank tie broken by its spawn order: Echo1 is summoned first.
    std::vector<Order> const plan = f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 500000, true),
        MakeEnemy(Echo2, 263050, UnitKind::Priority, 0, 400000), MakeEnemy(Echo1, 263050, UnitKind::Priority, 0, 400000) }, dealers));
    REQUIRE(CountOn(plan, Echo1, BotOrder::TargetRole::Focus) == 3);
    REQUIRE(CountOn(plan, Echo2, BotOrder::TargetRole::Focus) == 0);
    REQUIRE(CountOn(plan, Nekzali, BotOrder::TargetRole::Focus) == 0);
}

TEST_CASE("Target planner: only a unit that takes no damage gives hold orders", "[bottarget]")
{
    Fixture f;
    std::vector<Order> const plan = f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 500000, true) },
        { MakeDealer(1, true, 100.0f, { Nekzali }) }));
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Pick.Role == BotOrder::TargetRole::Hold);
    REQUIRE(plan[0].Target == Nekzali);
}

TEST_CASE("Target planner: a walking add is given the dealers its health and time need, the rest stay on the focus", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 10; ++i)
        dealers.push_back(MakeDealer(i, true, 1000.0f, { Nekzali, Amani1 }));
    // 10000 health, 13 s to the well: (13 - 3) s, need 10000 / 10 * 1.3 = 1300/s -> two dealers of 1000/s.
    std::vector<Order> const plan = f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000),
        MakeEnemy(Amani1, 261509, UnitKind::Walking, 1, 10000, false, 13.0f) }, dealers));
    REQUIRE(CountOn(plan, Amani1, BotOrder::TargetRole::Add) == 2);
    REQUIRE(CountOn(plan, Nekzali, BotOrder::TargetRole::Focus) == 8);
    // The nearest dealers take it.
    for (Order const& order : plan)
        if (order.Target == Amani1)
            REQUIRE((order.Bot == Guid(1) || order.Bot == Guid(2)));
}

TEST_CASE("Target planner: the add that arrives first is sized first, capped per add", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 8; ++i)
        dealers.push_back(MakeDealer(i, true, 100.0f, { Nekzali, Amani1, Amani2 }));
    Config const& cfg = f.Cfg;
    std::vector<Order> const plan = f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000),
        MakeEnemy(Amani1, 261509, UnitKind::Walking, 1, 100000, false, 20.0f),
        MakeEnemy(Amani2, 261509, UnitKind::Walking, 1, 100000, false, 5.0f) }, dealers));
    REQUIRE(CountOn(plan, Amani2, BotOrder::TargetRole::Add) == cfg.MaxPerAdd);
    REQUIRE(CountOn(plan, Amani1, BotOrder::TargetRole::Add) == 3);
    REQUIRE(CountOn(plan, Nekzali, BotOrder::TargetRole::Focus) == 0);
}

TEST_CASE("Target planner: while the focus is a priority add a walking add gets one dealer", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 8; ++i)
        dealers.push_back(MakeDealer(i, true, 100.0f, { Nekzali, Echo1, Amani1 }));
    std::vector<Order> const plan = f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000, true),
        MakeEnemy(Echo1, 263050, UnitKind::Priority, 0, 400000), MakeEnemy(Amani1, 261509, UnitKind::Walking, 1, 100000, false, 5.0f) }, dealers));
    REQUIRE(CountOn(plan, Amani1, BotOrder::TargetRole::Add) == f.Cfg.MaxPerAddWhileFocusAdd);
    REQUIRE(CountOn(plan, Echo1, BotOrder::TargetRole::Focus) == 8 - f.Cfg.MaxPerAddWhileFocusAdd);
}

TEST_CASE("Target planner: a kept order keeps its id, the dealers on an add stay on it", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 4; ++i)
        dealers.push_back(MakeDealer(i, true, 1000.0f, { Nekzali, Amani1 }));
    auto const enemies = [](float eta) { return std::vector<Enemy>{ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000),
        MakeEnemy(Amani1, 261509, UnitKind::Walking, 1, 5000, false, eta) }; };
    std::vector<Order> const first = f.PlanAndCommit(Fight(enemies(13.0f), dealers));
    ObjectGuid onAdd;
    for (Order const& order : first)
        if (order.Target == Amani1)
            onAdd = order.Bot;
    REQUIRE(!onAdd.IsEmpty());
    uint64 const id = f.OpenOf(onAdd)->Id;
    // The dealer on it now stands farther than the others: it keeps the add.
    for (Dealer& dealer : dealers)
        if (dealer.Bot == onAdd)
            for (Reach& reach : dealer.Reaches)
                reach.DistanceYd = 40.0f;
    std::vector<Order> const second = f.PlanAndCommit(Fight(enemies(12.0f), dealers, Now + 500));
    REQUIRE(f.OpenOf(onAdd)->Id == id);
    REQUIRE(CountOn(second, Amani1, BotOrder::TargetRole::Add) == 1);
}

TEST_CASE("Target lane: acknowledgement, the first damage fires, the close takes the outcome from the damage", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers = { MakeDealer(1, true, 100.0f, { Nekzali, Echo1 }), MakeDealer(2, true, 100.0f, { Nekzali, Echo1 }) };
    f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000) }, dealers));
    uint64 const a = f.OpenOf(Guid(1))->Id;
    uint64 const b = f.OpenOf(Guid(2))->Id;
    f.TheLane.Ack(a, Reason::None, Now + 100);
    f.TheLane.Ack(b, Reason::None, Now + 100);
    f.TheLane.ReportDamage(a, 5000, Now + 300);
    f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000) }, dealers, Now + 500));
    REQUIRE(f.Orders.Find(a)->State == OrderState::Fired);
    REQUIRE(f.Orders.Find(b)->State == OrderState::Accepted);
    // An Echo joins and takes the focus: both Boss orders close, the one with damage Landed, the other Missed.
    f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000), MakeEnemy(Echo1, 263050, UnitKind::Priority, 0, 400000) },
        dealers, Now + 1000));
    REQUIRE(f.Orders.Find(a)->State == OrderState::Landed);
    REQUIRE(f.Orders.Find(b)->State == OrderState::Missed);
    REQUIRE(f.Orders.Find(b)->Why == Reason::NoOutcome);
    REQUIRE(f.Orders.Find(b)->Pick.ClosedBy == Reason::OtherOrder);
    REQUIRE(f.OpenOf(Guid(1))->Target == Echo1);
    REQUIRE(f.OpenOf(Guid(2))->Target == Echo1);
}

TEST_CASE("Target lane: an unacknowledged order is refused{unknown}", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers = { MakeDealer(1, true, 100.0f, { Nekzali }) };
    f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000) }, dealers));
    uint64 const id = f.OpenOf(Guid(1))->Id;
    f.TheLane.Sweep(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000) }, dealers, Now + f.Cfg.AckTimeoutMs + 1), f.Cfg);
    REQUIRE(f.Orders.Find(id)->State == OrderState::Refused);
    REQUIRE(f.Orders.Find(id)->Why == Reason::Unknown);
}

TEST_CASE("Target planner: a refused add share is reassigned to the next dealer, the refuser is not asked again", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 4; ++i)
        dealers.push_back(MakeDealer(i, true, 1000.0f, { Nekzali, Amani1 }));
    auto const enemies = std::vector<Enemy>{ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000),
        MakeEnemy(Amani1, 261509, UnitKind::Walking, 1, 5000, false, 13.0f) };
    std::vector<Order> const first = f.PlanAndCommit(Fight(enemies, dealers));
    REQUIRE(CountOn(first, Amani1, BotOrder::TargetRole::Add) == 1);
    Order const* const share = f.OpenOf(Guid(1));
    REQUIRE(share->Target == Amani1);
    uint64 const refused = share->Id;
    f.TheLane.Ack(refused, Reason::Range, Now + 100);

    std::vector<Order> const second = f.PlanAndCommit(Fight(enemies, dealers, Now + 500));
    REQUIRE(f.Orders.Find(refused)->State == OrderState::Refused);
    REQUIRE(f.Orders.Find(refused)->Why == Reason::Range);
    Order const* replacement = nullptr;
    for (Order const& order : f.TheLane.Orders())
        if (order.Target == Amani1 && BotOrder::IsOpen(order.State))
            replacement = &order;
    REQUIRE(replacement);
    REQUIRE(replacement->Bot != Guid(1));
    REQUIRE(replacement->Replaces == refused);
    REQUIRE(replacement->Attempt == 1);
    // The refuser takes the focus meanwhile.
    REQUIRE(f.OpenOf(Guid(1))->Target == Nekzali);

    // Past the retry hold, with the replacement gone, it may be asked again; its refusal is replaced only once.
    std::vector<Order> const third = f.PlanAndCommit(Fight(enemies, dealers, Now + 1000));
    std::size_t replaces = 0;
    for (Order const& order : f.TheLane.Orders())
        if (order.Replaces == refused)
            ++replaces;
    REQUIRE(replaces == 1);
}

TEST_CASE("Target lane: a dead dealer's unfired order is refused{dead} and its target gone closes the rest", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers = { MakeDealer(1, true, 100.0f, { Echo1 }), MakeDealer(2, true, 100.0f, { Echo1 }) };
    f.PlanAndCommit(Fight({ MakeEnemy(Echo1, 263050, UnitKind::Priority, 0, 400000) }, dealers));
    uint64 const a = f.OpenOf(Guid(1))->Id;
    uint64 const b = f.OpenOf(Guid(2))->Id;
    f.TheLane.Ack(b, Reason::None, Now + 100);
    f.TheLane.ReportDamage(b, 1000, Now + 200);
    dealers[0].Alive = false;
    // The Echo died: it is no longer in the snapshot.
    f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000) }, dealers, Now + 500));
    REQUIRE(f.Orders.Find(a)->State == OrderState::Refused);
    REQUIRE(f.Orders.Find(a)->Why == Reason::Dead);
    REQUIRE(f.Orders.Find(b)->State == OrderState::Landed);
    REQUIRE(f.Orders.Find(b)->Why == Reason::TargetGone);
}

TEST_CASE("Target lane: a party that leaves the encounter has its orders closed", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers = { MakeDealer(1, true, 100.0f, { Nekzali }) };
    f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000) }, dealers));
    uint64 const id = f.OpenOf(Guid(1))->Id;
    Snapshot empty;
    empty.NowMs = Now + 500;
    f.PlanAndCommit(empty);
    REQUIRE(!BotOrder::IsOpen(f.Orders.Find(id)->State));
    REQUIRE(!f.TheLane.Planned(Raid));
}

TEST_CASE("Target orders are not busy for the other kinds' planners", "[bottarget]")
{
    BotOrder::Board board;
    Order order;
    order.Kind = OrderKind::Target;
    order.Bot = Guid(1);
    board.Issue(order, Now);
    REQUIRE(!BotOrder::BusyForOtherKind(board, Guid(1), OrderKind::Tactic));
    REQUIRE(std::string(BotOrder::KindName(OrderKind::Target)) == "target");
}

TEST_CASE("Target planner: boss-through gives no walking add an order", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 4; ++i)
        dealers.push_back(MakeDealer(i, true, 1000.0f, { Nekzali, Amani1 }));
    Snapshot snapshot = Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000),
        MakeEnemy(Amani1, 261509, UnitKind::Walking, 1, 100000, false, 5.0f) }, dealers);
    snapshot.Parties[0].BossThrough = true;
    std::vector<Order> const plan = f.PlanAndCommit(snapshot);
    REQUIRE(CountOn(plan, Amani1, BotOrder::TargetRole::Add) == 0);
    REQUIRE(CountOn(plan, Nekzali, BotOrder::TargetRole::Focus) == 4);
}

TEST_CASE("Target strategy: boss-through when the projected kill comes before full energy", "[bottarget]")
{
    StrategyInput input;
    input.PriorRatePerSec = 2000000.0f;
    input.WorkLeft = 100e6;                 // 50 s at the prior
    input.Energy = 0.0f;
    input.MaxEnergy = 100.0f;
    input.EnergyPerSec = 4.0f / 9.0f;
    input.EnergyPerAdd = 5.0f;
    input.AddsWalking = 0;
    input.AddsPerWave = 6;
    input.WaveEverySec = 40.0f;             // 0.15 arrivals a second: 0.75 + 0.44 energy a second, full in 84 s
    StrategyConfig const config;
    StrategyVerdict verdict = ChooseStrategy(input, config);
    REQUIRE(verdict.BossThrough);
    REQUIRE(std::fabs(verdict.KillSec - 50.0f) < 0.01f);
    REQUIRE(std::fabs(verdict.RageSec - 100.0f / (4.0f / 9.0f + 0.75f)) < 0.01f);
    REQUIRE(verdict.MarginSec > 0.0f);

    // The measured rate replaces the prior by its weight: at half the prior the kill (100 s) passes full energy.
    input.MeasuredRatePerSec = 1000000.0f;
    input.MeasuredWeight = 1.0f;
    verdict = ChooseStrategy(input, config);
    REQUIRE(!verdict.BossThrough);
    REQUIRE(std::string(verdict.Why) == "rage_before_kill");

    // Six adds already walking take 30 energy of the room.
    input.MeasuredWeight = 0.0f;
    input.WorkLeft = 120e6;                 // 60 s * 1.2 = 72 s
    REQUIRE(ChooseStrategy(input, config).BossThrough);
    input.AddsWalking = 6;                  // (100 - 30) / 1.19 = 59 s
    REQUIRE(!ChooseStrategy(input, config).BossThrough);

    // Fast enough, but the rites' damage over time outgrows the healing: 10 rites at once, 3.1% a second a stack.
    input.AddsWalking = 0;
    input.WorkLeft = 100e6;
    input.BossCurve.RaidHealthPct = 90.0f;
    input.BossCurve.BaseTakenPctPerSec = 1.0f;
    input.BossCurve.HealPctPerSec = 6.0f;
    input.BossCurve.BurstPct = 2.5f;
    input.BossCurve.DotTickSec = 2.0f;
    input.BossCurve.DotPctPerTick = 0.6f;    // 0.3% a second a stack
    input.BossCurve.DotSec = 44.0f;
    input.BossCurve.DotMaxStacks = 99;
    input.BossCurve.EventSec = { 5.0f, 5.0f, 6.0f, 6.0f, 7.0f, 7.0f };
    verdict = ChooseStrategy(input, config);
    REQUIRE(verdict.BossThrough);           // 6 stacks: 1 + 1.8 = 2.8 a second against 6
    REQUIRE(verdict.BossCurve.MaxStacks == 6);
    REQUIRE(verdict.BossCurve.SustainOk);
    input.BossCurve.EventSec.insert(input.BossCurve.EventSec.end(), { 20.0f, 20.0f, 21.0f, 21.0f, 22.0f, 22.0f, 30.0f, 30.0f, 31.0f, 31.0f, 32.0f, 32.0f });
    verdict = ChooseStrategy(input, config);  // 18 stacks: 1 + 5.4 = 6.4 > 6 / 1.1
    REQUIRE(!verdict.BossThrough);
    REQUIRE(std::string(verdict.Why) == "healing");
    REQUIRE(!verdict.BossCurve.SustainOk);
    StrategyConfig reported;
    reported.GateOnHealing = false;
    REQUIRE(ChooseStrategy(input, reported).BossThrough);

    // The health floor: a spread raid whose burst of rites drops its lowest member under 30%.
    input.BossCurve.EventSec = { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };
    input.BossCurve.BurstPct = 8.0f;
    input.BossCurve.SpreadPct = 25.0f;      // 95 - 50.8 + 6 = 50.2, - 25 = 25.2
    verdict = ChooseStrategy(input, config);
    REQUIRE(!verdict.BossThrough);
    REQUIRE(std::string(verdict.Why) == "health_floor");
    REQUIRE(verdict.BossCurve.LowestMemberPct < 30.0f);
    input.BossCurve.SpreadPct = 0.0f;
    REQUIRE(ChooseStrategy(input, config).BossThrough);

    // The mana: out of mana at 10 s, the capacity falls to 30% (1.8 a second) under the 6 stacks' 2.8.
    input.BossCurve.BurstPct = 2.5f;
    input.BossCurve.EventSec = { 5.0f, 5.0f, 6.0f, 6.0f, 7.0f, 7.0f };
    input.BossCurve.ManaSec = 10.0f;
    verdict = ChooseStrategy(input, config);
    REQUIRE(!verdict.BossThrough);
    REQUIRE(verdict.BossCurve.ManaOutSec == 10.0f);
    input.BossCurve.ManaSec = 1e9f;

    // No rate at all: split.
    input.PriorRatePerSec = 0.0f;
    input.MeasuredRatePerSec = 0.0f;
    REQUIRE(!ChooseStrategy(input, config).BossThrough);
}

TEST_CASE("Target strategy: the hysteresis keeps a strategy inside the margin band", "[bottarget]")
{
    HysteresisConfig const config;
    StrategyVerdict verdict;
    char const* why = "";
    verdict.BossThrough = false;
    verdict.Why = "rage_before_kill";
    verdict.KillSec = 50.0f;

    // No strategy yet: the verdict.
    REQUIRE(!KeepStrategy(false, true, verdict, 0.0f, 0.0f, config, why));

    // Boss-through holds while the margin is under 0 by less than 5 s, and leaves past it.
    verdict.MarginSec = -3.0f;
    REQUIRE(KeepStrategy(true, true, verdict, 60.0f, 1.0f, config, why));
    REQUIRE(std::string(why) == "hold_margin");
    verdict.MarginSec = -6.0f;
    REQUIRE(!KeepStrategy(true, true, verdict, 60.0f, 1.0f, config, why));

    // A failed health test leaves boss-through at once.
    verdict.MarginSec = -1.0f;
    verdict.BossCurve.SustainOk = false;
    REQUIRE(!KeepStrategy(true, true, verdict, 60.0f, 1.0f, config, why));
    verdict.BossCurve.SustainOk = true;

    // The split goes to boss-through only past +5 s.
    verdict.BossThrough = true;
    verdict.Why = "affordable";
    verdict.MarginSec = 3.0f;
    REQUIRE(!KeepStrategy(true, false, verdict, 60.0f, 1.0f, config, why));
    verdict.MarginSec = 8.0f;
    REQUIRE(KeepStrategy(true, false, verdict, 60.0f, 1.0f, config, why));

    // In the first 20 s nothing changes until half the rate is measured.
    REQUIRE(!KeepStrategy(true, false, verdict, 8.0f, 0.4f, config, why));
    REQUIRE(std::string(why) == "settling");
    REQUIRE(KeepStrategy(true, false, verdict, 12.0f, 0.6f, config, why));
}

TEST_CASE("Target planner: healers take the focus, a tank only a priority focus it does not tank another enemy against", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers;
    dealers.push_back(MakeDealer(1, true, 100.0f, { Nekzali, Echo1, Echo2 }));
    Dealer healer = MakeDealer(2, true, 0.0f, { Nekzali, Echo1, Echo2 });
    healer.Role = MemberRole::Healer;
    Dealer freeTank = MakeDealer(3, false, 50.0f, { Nekzali, Echo1, Echo2 });
    freeTank.Role = MemberRole::Tank;
    Dealer echoTank = MakeDealer(4, false, 50.0f, { Nekzali, Echo1, Echo2 });
    echoTank.Role = MemberRole::Tank;
    echoTank.Tanking = Echo2;
    dealers.push_back(healer);
    dealers.push_back(freeTank);
    dealers.push_back(echoTank);
    std::vector<Order> const plan = f.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 500000, true),
        MakeEnemy(Echo1, 263050, UnitKind::Priority, 0, 400000), MakeEnemy(Echo2, 263050, UnitKind::Priority, 0, 400000) }, dealers));
    REQUIRE(CountOn(plan, Echo1, BotOrder::TargetRole::Focus) == 3);  // the dealer, the healer, the free tank
    REQUIRE(CountOn(plan, Echo2, BotOrder::TargetRole::Focus) == 0);
    for (Order const& order : plan)
        REQUIRE(order.Bot != echoTank.Bot);

    // On the boss the tanks get no order; the healer does.
    Fixture g;
    std::vector<Dealer> bossDealers = { dealers[0], healer, freeTank };
    std::vector<Order> const bossPlan = g.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 500000) }, bossDealers));
    REQUIRE(CountOn(bossPlan, Nekzali, BotOrder::TargetRole::Focus) == 2);
    for (Order const& order : bossPlan)
        REQUIRE(order.Bot != freeTank.Bot);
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

TEST_CASE("Target strategy: boss-through needs the projected healing over the projected damage taken by the margin", "[bottarget]")
{
    StrategyInput input;
    input.PriorRatePerSec = 2000000.0f;
    input.WorkLeft = 100e6;
    input.MaxEnergy = 100.0f;
    input.EnergyPerSec = 4.0f / 9.0f;
    input.EnergyPerAdd = 5.0f;
    input.AddsPerWave = 6;
    input.WaveEverySec = 40.0f;
    StrategyConfig config;
    config.GateOnHealing = false;
    REQUIRE(ChooseStrategy(input, config).BossThrough);     // nothing projected: the damage test alone

    input.TakenPerSec = 600000.0f;
    input.HealPerSec = 600000.0f * 1.15f + 1.0f;
    StrategyVerdict verdict = ChooseStrategy(input, config);
    REQUIRE(verdict.BossThrough);
    REQUIRE(verdict.HealOk);

    input.HealPerSec = 600000.0f * 1.10f;                   // covers the damage, not by the margin
    verdict = ChooseStrategy(input, config);
    REQUIRE(!verdict.BossThrough);
    REQUIRE(!verdict.HealOk);
    REQUIRE(std::string(verdict.Why) == "healing_short");

    // The damage test comes first: too slow is rage_before_kill whatever the healing.
    input.HealPerSec = 2e6f;
    input.WorkLeft = 200e6;
    verdict = ChooseStrategy(input, config);
    REQUIRE(std::string(verdict.Why) == "rage_before_kill");

    // A held boss-through leaves at once when the healing test fails.
    HysteresisConfig const hysteresis;
    StrategyVerdict held;
    held.KillSec = 50.0f;
    held.MarginSec = 2.0f;
    held.HealOk = false;
    held.CurveGates = false;
    char const* why = "";
    REQUIRE(!KeepStrategy(true, true, held, 60.0f, 1.0f, hysteresis, why));
    held.HealOk = true;
    held.BossCurve.SustainOk = false;                       // the curve only reports
    REQUIRE(KeepStrategy(true, true, held, 60.0f, 1.0f, hysteresis, why));
}

TEST_CASE("Output model: a build row overrides the spec row, x is clamped, a spec with no row takes its role's median", "[bottarget]")
{
    using namespace BotOutputModel;
    Table table;
    Row arcane;
    arcane.Spec = 62;
    arcane.Build = "*";
    arcane.A = -337642.0;
    arcane.B = 1293.6;
    arcane.XMin = 276.8;
    arcane.XMax = 330.8;
    arcane.Spread = 18000.0;
    table.Add(arcane, Role::Damage);
    Row build = arcane;
    build.Build = "export:09b81271";
    build.A = 100000.0;
    build.B = 0.0;
    table.Add(build, Role::Damage);
    Row fire;
    fire.Spec = 63;
    fire.Build = "*";
    fire.A = 30000.0;
    fire.XMin = 278.0;
    fire.XMax = 330.0;
    table.Add(fire, Role::Damage);
    Row frost = fire;
    frost.Spec = 64;
    frost.A = 46000.0;
    table.Add(frost, Role::Damage);

    Projection p = table.Project(62, "", Role::Damage, 320.0, 0.0);
    REQUIRE(std::string(p.Source) == "spec");
    REQUIRE(std::fabs(p.Rate - (-337642.0 + 1293.6 * 320.0)) < 1.0);
    // Below the fitted range the line would be negative: x is clamped to x_min.
    p = table.Project(62, "", Role::Damage, 62.0, 0.0);
    REQUIRE(std::fabs(p.Rate - (-337642.0 + 1293.6 * 276.8)) < 1.0);
    REQUIRE(p.Rate > 0.0);
    p = table.Project(62, "export:09b81271", Role::Damage, 320.0, 0.0);
    REQUIRE(std::string(p.Source) == "build");
    REQUIRE(std::fabs(p.Rate - 100000.0) < 1.0);
    // Below the build row's one item level, the spec row's slope: 100000 - 1293.6 * 20.
    Row single = arcane;
    single.Build = "export:single";
    single.A = 100000.0;
    single.B = 0.0;
    single.XMin = single.XMax = 320.0;
    table.Add(single, Role::Damage);
    p = table.Project(62, "export:single", Role::Damage, 300.0, 0.0);
    REQUIRE(std::fabs(p.Rate - (100000.0 - 1293.6 * 20.0)) < 1.0);
    p = table.Project(62, "export:single", Role::Damage, 320.0, 0.0);
    REQUIRE(std::fabs(p.Rate - 100000.0) < 1.0);
    p = table.Project(62, "export:unknown", Role::Damage, 320.0, 0.0);
    REQUIRE(std::string(p.Source) == "spec");
    // Spec 66 has no row: the median of the three damage rows at x 320 (30000, 46000, 76310).
    p = table.Project(66, "", Role::Damage, 320.0, 0.0);
    REQUIRE(std::string(p.Source) == "role");
    REQUIRE(std::fabs(p.Rate - 46000.0) < 1.0);
    REQUIRE(table.Project(66, "", Role::Tank, 320.0, 0.0).Rate == 0.0);
}

TEST_CASE("Output model: a healer's mana over the kill and the rites' stacks", "[bottarget]")
{
    using namespace BotOutputModel;
    Row healer;
    healer.ManaSpentPerSec = 2000.0;
    healer.ManaRegenPerSec = 1000.0;
    REQUIRE(ManaShareOverHorizon(healer, 250000.0, 200.0) == 1.0);    // dry at 250 s
    // Dry at 100 s of 200: the second half at regeneration's share (0.5).
    REQUIRE(std::fabs(ManaShareOverHorizon(healer, 100000.0, 200.0) - 0.75) < 1e-9);
    healer.ManaSpentPerSec = -1.0;                                      // no mana logged
    REQUIRE(ManaShareOverHorizon(healer, 0.0, 200.0) == 1.0);

    // Two rites 10 s apart lasting 44 s, over 60 s: one stack 10-20 s, two 20-54 s, one 54-60 s... (refresh: both end at 64).
    RiteLoad load = LoadOfRites({ 10.0f, 20.0f }, 60.0, 44.0, 99);
    REQUIRE(load.Events == 2);
    REQUIRE(load.MaxStacks == 2);
    REQUIRE(std::fabs(load.MeanStacks - (10.0 * 1 + 40.0 * 2) / 60.0) < 1e-9);
    load = LoadOfRites({ 10.0f, 70.0f }, 60.0, 44.0, 99);       // the second after the horizon
    REQUIRE(load.Events == 1);
    REQUIRE(std::fabs(load.MeanStacks - 44.0 / 60.0) < 1e-9);
}

TEST_CASE("Target planner: a trash guard caster gets the nearest melee dealer with an interrupt, who keeps it", "[bottarget]")
{
    // An Earthwhisper Tender (Healing Breeze) casting 30 yd from the party: one melee kicker stands on it; the ranged
    // dealer, the melee dealer without an interrupt, the healer and the tank are not sent; no other order is given.
    ObjectGuid const Tender = Guid(820);
    ObjectGuid const Tender2 = Guid(821);
    Fixture f;
    std::vector<Dealer> dealers;
    Dealer far = MakeDealer(1, false, 100.0f, { Tender, Tender2 }, 30.0f);
    far.Kicks = true;
    Dealer nearMelee = MakeDealer(2, false, 100.0f, { Tender, Tender2 }, 20.0f);
    nearMelee.Kicks = true;
    Dealer noKick = MakeDealer(3, false, 100.0f, { Tender, Tender2 }, 5.0f);
    Dealer ranged = MakeDealer(4, true, 100.0f, { Tender, Tender2 }, 5.0f);
    ranged.Kicks = true;
    Dealer healer = MakeDealer(5, true, 0.0f, { Tender, Tender2 }, 5.0f);
    healer.Role = MemberRole::Healer;
    healer.Kicks = true;
    Dealer tank = MakeDealer(6, false, 50.0f, { Tender, Tender2 }, 5.0f);
    tank.Role = MemberRole::Tank;
    tank.Kicks = true;
    for (Dealer const& d : { far, nearMelee, noKick, ranged, healer, tank })
        dealers.push_back(d);
    Snapshot snapshot = Fight({ MakeEnemy(Tender, 241814, UnitKind::Guard, 0, 400000) }, dealers);
    snapshot.Parties[0].Encounter = 0;
    snapshot.Parties[0].Trash = true;
    std::vector<Order> const plan = f.PlanAndCommit(snapshot);
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(2));
    REQUIRE(plan[0].Target == Tender);
    REQUIRE(plan[0].Pick.Role == BotOrder::TargetRole::Guard);

    // The guard keeps its caster though another kicker now stands nearer; a second caster gets the next melee kicker.
    dealers[0].Reaches = { { Tender, 4.0f, true }, { Tender2, 25.0f, true } };
    dealers[1].Reaches = { { Tender, 9.0f, true }, { Tender2, 15.0f, true } };
    Snapshot second = Fight({ MakeEnemy(Tender, 241814, UnitKind::Guard, 0, 400000), MakeEnemy(Tender2, 241814, UnitKind::Guard, 0, 400000) },
        dealers, Now + 1000);
    second.Parties[0].Encounter = 0;
    second.Parties[0].Trash = true;
    std::vector<Order> const plan2 = f.PlanAndCommit(second);
    REQUIRE(plan2.size() == 2);
    REQUIRE(CountOn(plan2, Tender, BotOrder::TargetRole::Guard) == 1);
    REQUIRE(CountOn(plan2, Tender2, BotOrder::TargetRole::Guard) == 1);
    for (Order const& order : plan2)
        REQUIRE((order.Target == Tender) == (order.Bot == Guid(2)));
}

TEST_CASE("Target planner: the escort is the one whose interrupt is the shortest walk away", "[bottarget]")
{
    ObjectGuid const Tender = Guid(820);
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 low : { 1, 2, 3 })
    {
        dealers.push_back(MakeDealer(low, low == 3, 100.0f, { Tender }, low == 3 ? 28.0f : 20.0f));
        dealers.back().Kicks = true;
        dealers.back().Reaches[0].KickWalkYd = low == 3 ? 0.0f : 17.0f;
    }
    Enemy caster = MakeEnemy(Tender, 241814, UnitKind::Guard, 0, 400000);
    caster.Escorts = 1;
    Snapshot snapshot = Fight({ caster }, dealers, Now);
    snapshot.Parties[0].Encounter = 0;
    snapshot.Parties[0].Trash = true;
    snapshot.Parties[0].HasPriority = true;
    // The farthest one is in its range already.
    std::vector<Order> const plan = f.PlanAndCommit(snapshot);
    REQUIRE(CountOn(plan, Tender, BotOrder::TargetRole::Escort) == 1);
    REQUIRE(f.OpenOf(Guid(3))->Target == Tender);
}

TEST_CASE("Target planner: the escort is the dealer whose way costs the stack the least, none late in the fight", "[bottarget]")
{
    ObjectGuid const Tender = Guid(820);
    std::vector<Dealer> dealers;
    for (uint64 low : { 1, 2, 3 })
    {
        dealers.push_back(MakeDealer(low, low == 3, 100.0f, { Tender }, 30.0f));
        dealers.back().Kicks = true;
        dealers.back().Reaches[0].KickWalkYd = low == 3 ? 18.0f : 14.0f;
    }
    auto const fight = [&](uint64 fightingHealth, uint32 now)
    {
        Enemy caster = MakeEnemy(Tender, 241814, UnitKind::Guard, 0, 4000);
        caster.Escorts = 1;
        Snapshot snapshot = Fight({ caster }, dealers, now);
        snapshot.Parties[0].Encounter = 0;
        snapshot.Parties[0].Trash = true;
        snapshot.Parties[0].HasPriority = true;
        snapshot.Parties[0].Fighting = 10;
        snapshot.Parties[0].FightingHealth = fightingHealth;
        return snapshot;
    };
    // The ranged one walks farther and strikes the stack again from there.
    Fixture f;
    REQUIRE(CountOn(f.PlanAndCommit(fight(31000, Now)), Tender, BotOrder::TargetRole::Escort) == 1);
    REQUIRE(f.OpenOf(Guid(3))->Target == Tender);
    // One on its way keeps the order when the stack is nearly dead.
    REQUIRE(CountOn(f.PlanAndCommit(fight(5000, Now + 1000)), Tender, BotOrder::TargetRole::Escort) == 1);

    // Its interrupt away, the melee dealer that deals less goes.
    dealers[2].KickLeftMs = 14000;
    dealers[0].RatePerSec = 150.0f;
    Fixture g;
    REQUIRE(CountOn(g.PlanAndCommit(fight(31000, Now)), Tender, BotOrder::TargetRole::Escort) == 1);
    REQUIRE(g.OpenOf(Guid(2))->Target == Tender);
    // Nobody leaves a stack that is nearly dead for it.
    Fixture h;
    REQUIRE(CountOn(h.PlanAndCommit(fight(6000, Now)), Tender, BotOrder::TargetRole::Escort) == 0);
}

TEST_CASE("Target planner: a guard off the most of the pack stays while a ranged interrupt reaches the caster", "[bottarget]")
{
    ObjectGuid const Tender = Guid(820);
    std::vector<Dealer> dealers;
    for (uint64 low : { 1, 2, 3 })
    {
        dealers.push_back(MakeDealer(low, low == 3, 100.0f, { Tender }, 20.0f));
        dealers.back().Kicks = true;
        dealers.back().Reaches[0].KickWalkYd = low == 3 ? 0.0f : 15.0f;
    }
    auto const guards = [&](uint32 cleave, uint32 most, bool comes = false)
    {
        Enemy caster = MakeEnemy(Tender, 241814, UnitKind::Guard, 0, 400000);
        caster.Cleave = cleave;
        caster.Comes = comes;
        Snapshot snapshot = Fight({ caster }, dealers, Now);
        snapshot.Parties[0].Encounter = 0;
        snapshot.Parties[0].Trash = true;
        snapshot.Parties[0].HasPriority = true;
        snapshot.Parties[0].Fighting = 10;
        snapshot.Parties[0].MostCleave = most;
        Fixture f;
        return CountOn(f.PlanAndCommit(snapshot), Tender, BotOrder::TargetRole::Guard);
    };
    REQUIRE(guards(2, 9) == 0);
    REQUIRE(guards(7, 9) == 1);
    // Its interrupt spent, or out of its reach: a melee dealer goes.
    dealers[2].KickLeftMs = 9000;
    REQUIRE(guards(2, 9) == 1);
    dealers[2].KickLeftMs = 0;
    dealers[2].Reaches[0].KickWalkYd = 5.0f;
    REQUIRE(guards(2, 9) == 1);
    // One on its way to the tank is met there, unless it walks with the pack.
    REQUIRE(guards(2, 9, true) == 0);
    REQUIRE(guards(8, 9, true) == 1);
}

TEST_CASE("Target planner: a caster that stands off from the tank gets kickers in turns, one dealer stays", "[bottarget]")
{
    ObjectGuid const Tender = Guid(820);
    ObjectGuid const Tender2 = Guid(821);
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 low : { 1, 2, 3 })
    {
        dealers.push_back(MakeDealer(low, low == 3, 100.0f, { Tender, Tender2 }, 30.0f));
        dealers.back().Kicks = true;
    }
    auto const fight = [&](uint8 first, uint8 second, uint32 now)
    {
        Enemy a = MakeEnemy(Tender, 241814, UnitKind::Guard, 0, 400000);
        a.Escorts = first;
        Enemy b = MakeEnemy(Tender2, 241814, UnitKind::Guard, 0, 400000);
        b.Escorts = second;
        Snapshot snapshot = Fight({ a, b }, dealers, now);
        snapshot.Parties[0].Encounter = 0;
        snapshot.Parties[0].Trash = true;
        snapshot.Parties[0].HasPriority = true;
        return snapshot;
    };
    // Two far casters: one kicker each before a second one for the first.
    std::vector<Order> const both = f.PlanAndCommit(fight(2, 2, Now));
    REQUIRE(CountOn(both, Tender, BotOrder::TargetRole::Escort) == 1);
    REQUIRE(CountOn(both, Tender2, BotOrder::TargetRole::Escort) == 1);
    REQUIRE(both.size() == 2);
    REQUIRE(f.TheLane.HasOpen(Tender, BotOrder::TargetRole::Escort));
    ObjectGuid const keeper = f.OpenOf(Guid(1))->Target == Tender ? Guid(1) : Guid(2);

    // The second is in the stack: its kicker joins the first caster's, who stays.
    Snapshot one = fight(2, 0, Now + 1000);
    one.Parties[0].Enemies.pop_back();
    std::vector<Order> const plan = f.PlanAndCommit(one);
    REQUIRE(CountOn(plan, Tender, BotOrder::TargetRole::Escort) == 2);
    REQUIRE(f.OpenOf(keeper)->Target == Tender);

    // Its interrupt spent, the keeper goes back and the third dealer, whose own is ready, takes over.
    for (Dealer& dealer : dealers)
        dealer.KickLeftMs = dealer.Bot == Guid(3) ? 0 : 14000;
    std::vector<Order> const turn = f.PlanAndCommit(fight(1, 0, Now + 2000));
    REQUIRE(CountOn(turn, Tender, BotOrder::TargetRole::Escort) == 1);
    REQUIRE(f.OpenOf(Guid(3))->Target == Tender);

    // One that needs a single interrupt gets one; a dealer without an interrupt is never sent.
    for (Dealer& dealer : dealers)
    {
        dealer.Kicks = dealer.Bot == Guid(2);
        dealer.KickLeftMs = 0;
    }
    Fixture g;
    std::vector<Order> const single = g.PlanAndCommit(fight(1, 1, Now));
    REQUIRE(single.size() == 1);
    REQUIRE(single[0].Bot == Guid(2));
}

TEST_CASE("Target planner: the dealers strike the boss, the creatures carried into its pull die to the cleave", "[bottarget]")
{
    ObjectGuid const Hoardmonger = Guid(840);
    ObjectGuid const Yearling = Guid(841);
    ObjectGuid const Tender = Guid(842);
    ObjectGuid const Add = Guid(843);
    using BotOrder::TargetRole;
    Enemy boss = MakeEnemy(Hoardmonger, 241812, UnitKind::Boss, 0, 198000000);
    Enemy yearling = MakeEnemy(Yearling, 241809, UnitKind::Carried, 0, 6500000);
    Enemy tender = MakeEnemy(Tender, 241814, UnitKind::Carried, 1, 24400000);
    tender.GuardCaster = true;
    std::vector<ObjectGuid> const all = { Hoardmonger, Yearling, Tender, Add };
    Dealer melee = MakeDealer(1, false, 100.0f, all, 5.0f);
    melee.Kicks = true;
    Dealer noKick = MakeDealer(2, false, 100.0f, all, 5.0f);
    Dealer ranged = MakeDealer(3, true, 100.0f, all, 25.0f);
    Dealer healer = MakeDealer(4, true, 0.0f, all, 25.0f);
    healer.Role = MemberRole::Healer;
    Dealer tank = MakeDealer(5, false, 50.0f, all, 5.0f);
    tank.Role = MemberRole::Tank;
    tank.Tanking = Hoardmonger;
    std::vector<Dealer> const dealers = { melee, noKick, ranged, healer, tank };

    SECTION("the pack beside the boss: every dealer and the healer on the boss, no order to the tank")
    {
        Fixture f;
        std::vector<Order> const plan = f.PlanAndCommit(Fight({ boss, yearling, tender }, dealers));
        REQUIRE(plan.size() == 4);
        REQUIRE(CountOn(plan, Hoardmonger, TargetRole::Focus) == 4);
    }
    SECTION("a dealer that does not reach the boss takes the first carried creature it reaches, and goes back")
    {
        Fixture f;
        std::vector<Dealer> some = dealers;
        some[1].Reaches = { { Tender, 5.0f, true }, { Yearling, 9.0f, true } };
        some[3].Reaches = { { Tender, 5.0f, true } };
        std::vector<Order> plan = f.PlanAndCommit(Fight({ boss, yearling, tender }, some));
        REQUIRE(CountOn(plan, Hoardmonger, TargetRole::Focus) == 2);
        REQUIRE(CountOn(plan, Yearling, TargetRole::Focus) == 1);
        REQUIRE(CountOn(plan, Tender, TargetRole::Focus) == 0);
        plan = f.PlanAndCommit(Fight({ boss, yearling, tender }, dealers, Now + 1000));
        REQUIRE(CountOn(plan, Hoardmonger, TargetRole::Focus) == 4);
    }
    SECTION("a carried creature that hurts the whole party and outlives the cleave goes before the boss")
    {
        Enemy rumbler = MakeEnemy(Tender, 241911, UnitKind::Carried, 1, 23400000);
        rumbler.HurtsParty = true;
        rumbler.OwnPerSec = 33000.0f;
        rumbler.WatchedSec = 5.0f;
        Fixture f;
        std::vector<Order> plan = f.PlanAndCommit(Fight({ boss, yearling, rumbler }, dealers));
        REQUIRE(CountOn(plan, Tender, TargetRole::Focus) == 3);
        // The healer keeps to the boss, and the dealers to the creature although it loses its health fast now.
        REQUIRE(CountOn(plan, Hoardmonger, TargetRole::Focus) == 1);
        rumbler.OwnPerSec = 1000000.0f;
        plan = f.PlanAndCommit(Fight({ boss, yearling, rumbler }, dealers, Now + 200));
        REQUIRE(CountOn(plan, Tender, TargetRole::Focus) == 3);
        // Dead: back to the boss.
        plan = f.PlanAndCommit(Fight({ boss, yearling }, dealers, Now + 400));
        REQUIRE(CountOn(plan, Hoardmonger, TargetRole::Focus) == 4);
        // One that dies in the cleave within half a minute, one not watched long enough, and one that hurts only its victim draw nobody.
        Fixture soon;
        REQUIRE(CountOn(soon.PlanAndCommit(Fight({ boss, yearling, rumbler }, dealers)), Hoardmonger, TargetRole::Focus) == 4);
        rumbler.OwnPerSec = 33000.0f;
        rumbler.WatchedSec = 2.0f;
        REQUIRE(CountOn(soon.PlanAndCommit(Fight({ boss, yearling, rumbler }, dealers, Now + 200)), Hoardmonger, TargetRole::Focus) == 4);
        rumbler.WatchedSec = 5.0f;
        rumbler.HurtsParty = false;
        REQUIRE(CountOn(soon.PlanAndCommit(Fight({ boss, yearling, rumbler }, dealers, Now + 400)), Hoardmonger, TargetRole::Focus) == 4);
        // A priority add of the encounter still goes first.
        rumbler.HurtsParty = true;
        Fixture add;
        plan = add.PlanAndCommit(Fight({ boss, rumbler, MakeEnemy(Add, 244759, UnitKind::Priority, 0, 5000000) }, dealers));
        REQUIRE(CountOn(plan, Tender, TargetRole::Focus) == 0);
    }
    SECTION("no boss takes damage: the carried creatures in their order")
    {
        Fixture f;
        Enemy shielded = boss;
        shielded.NoDamage = true;
        std::vector<Order> plan = f.PlanAndCommit(Fight({ shielded, yearling, tender }, dealers));
        REQUIRE(CountOn(plan, Yearling, TargetRole::Focus) == 4);
        plan = f.PlanAndCommit(Fight({ shielded, tender }, dealers, Now + 1000));
        REQUIRE(CountOn(plan, Tender, TargetRole::Focus) == 4);
    }
    SECTION("a carried caster out of the boss's cleave gets one melee kicker, not while a priority add lives")
    {
        Fixture f;
        Enemy away = tender;
        away.X = 25.0f;
        std::vector<Order> plan = f.PlanAndCommit(Fight({ boss, yearling, away }, dealers));
        REQUIRE(CountOn(plan, Tender, TargetRole::Guard) == 1);
        REQUIRE(CountOn(plan, Hoardmonger, TargetRole::Focus) == 3);
        for (Order const& order : plan)
            REQUIRE((order.Target == Tender) == (order.Bot == Guid(1)));
        Enemy const add = MakeEnemy(Add, 1, UnitKind::Priority, 0, 1000000);
        plan = f.PlanAndCommit(Fight({ boss, yearling, away, add }, dealers, Now + 1000));
        REQUIRE(CountOn(plan, Tender, TargetRole::Guard) == 0);
        REQUIRE(CountOn(plan, Add, TargetRole::Focus) == 4);
        // Walking to the stack: no guard.
        away.GuardCaster = false;
        plan = f.PlanAndCommit(Fight({ boss, yearling, away }, dealers, Now + 2000));
        REQUIRE(CountOn(plan, Hoardmonger, TargetRole::Focus) == 4);
    }
    SECTION("a dealer whose priority add is out of reach is not sent to a carried creature")
    {
        Fixture f;
        std::vector<Dealer> some = dealers;
        some[1].Reaches = { { Hoardmonger, 5.0f, true }, { Yearling, 5.0f, true } };
        std::vector<Order> const plan = f.PlanAndCommit(Fight({ boss, yearling, MakeEnemy(Add, 1, UnitKind::Priority, 0, 1000000) }, some));
        REQUIRE(CountOn(plan, Yearling, TargetRole::Focus) == 0);
        REQUIRE(CountOn(plan, Add, TargetRole::Focus) == 3);
    }
}

TEST_CASE("Target planner: a guard caster with a kill-first creature takes its kicker first, the rest kill the kill-first", "[bottarget]")
{
    ObjectGuid const Tender = Guid(820);
    ObjectGuid const Effigy = Guid(801);
    Fixture f;
    std::vector<Dealer> dealers;
    for (uint64 i = 1; i <= 3; ++i)
    {
        Dealer d = MakeDealer(i, i == 3, 100.0f, { Tender, Effigy }, 10.0f);
        d.Kicks = true;
        dealers.push_back(d);
    }
    Snapshot snapshot = Fight({ MakeEnemy(Effigy, 245567, UnitKind::Priority, 0, 300000), MakeEnemy(Tender, 241814, UnitKind::Guard, 0, 400000) },
        dealers);
    snapshot.Parties[0].Encounter = 0;
    snapshot.Parties[0].Trash = true;
    std::vector<Order> const plan = f.PlanAndCommit(snapshot);
    REQUIRE(plan.size() == 3);
    REQUIRE(CountOn(plan, Tender, BotOrder::TargetRole::Guard) == 1);
    REQUIRE(CountOn(plan, Effigy, BotOrder::TargetRole::Focus) == 2);
    for (Order const& order : plan)
        if (order.Target == Tender)
            REQUIRE(order.Bot == Guid(1));
}

namespace
{
    ObjectGuid const AwayEffigy = Guid(801);
    ObjectGuid const PackSpirit = Guid(810);

    /// A creature of the stack without a cast that takes health (rank 5), and a kill-first one 12 yd away from the stack (rank 6) whose
    /// cast takes 15% of every member's maximum health each 6 s, four at once.
    Snapshot AwayFight(float walkYd, uint64 stackHealth, float arrivalSec, uint32 now = Now, uint32 fighting = 6)
    {
        Enemy effigy = MakeEnemy(AwayEffigy, 1, UnitKind::Priority, 6, 3500000);
        effigy.Away = true;
        effigy.StackArrivalSec = arrivalSec;
        effigy.CastLossPct = 15.0f;
        effigy.CastPeriodSec = 6.0f;
        effigy.NextCastSec = 6.0f;
        effigy.CastMaxStacks = 4;
        std::vector<Dealer> dealers;
        for (uint64 i = 1; i <= 3; ++i)
        {
            Dealer dealer = MakeDealer(i, false, 750000.0f, {});
            dealer.Reaches = { { AwayEffigy, walkYd, false }, { PackSpirit, 3.0f, true } };
            dealers.push_back(dealer);
        }
        Snapshot snapshot = Fight({ effigy, MakeEnemy(PackSpirit, 2, UnitKind::Priority, 5, stackHealth) }, dealers, now);
        snapshot.Parties[0].Encounter = 0;
        snapshot.Parties[0].Trash = true;
        snapshot.Parties[0].Fighting = fighting;
        return snapshot;
    }
}

TEST_CASE("Target planner: the casts of an enemy take health by how many finish while it lives", "[bottarget]")
{
    Enemy effigy = MakeEnemy(AwayEffigy, 1, UnitKind::Priority, 6, 3500000);
    REQUIRE(CastHarmPct(effigy, 100.0f) == 0.0f);
    effigy.CastLossPct = 15.0f;
    effigy.CastPeriodSec = 6.0f;
    effigy.NextCastSec = 8.0f;
    effigy.CastMaxStacks = 4;
    REQUIRE(CastHarmPct(effigy, 6.0f) == 0.0f);                         // dead before the first one ends, also a third late
    REQUIRE(std::fabs(CastHarmPct(effigy, 10.5f) - 12.0f) < 0.01f);     // 4 of the 5 lives see it end
    REQUIRE(std::fabs(CastHarmPct(effigy, 100.0f) - 60.0f) < 0.01f);    // four at once
}

TEST_CASE("Target planner: a cast that comes again while its aura lasts stacks to the aura's limit", "[bottarget]")
{
    // Insatiable Hunger: 25 s, renewed by each cast 6 s after the one before, up to five.
    REQUIRE(StacksHeld(25.0f, 6.0f, 5) == 5);
    REQUIRE(StacksHeld(5.0f, 6.0f, 5) == 1);
    REQUIRE(StacksHeld(25.0f, 6.0f, 0) == 1);
}

TEST_CASE("Target planner: a kill-first creature the tank left 47 yards behind is gone back to", "[bottarget]")
{
    // It casts on at the party for as long as it lives, with nine creatures at the stack.
    Snapshot left = AwayFight(47.0f, 40000000, -1.0f, Now, 9);
    left.Parties[0].Enemies[0].CastMaxStacks = 5;
    Fixture f;
    REQUIRE(CountOn(f.PlanAndCommit(left), AwayEffigy, BotOrder::TargetRole::Focus) >= 1);
}

TEST_CASE("Target planner: a kill-first creature away from the stack is worth a short walk by the health its casts take", "[bottarget]")
{
    Fixture f;
    // 12 yd away, the stack's creature lives another 70 s, the tank does not come: the dealers go.
    REQUIRE(CountOn(f.PlanAndCommit(AwayFight(12.0f, 40000000, -1.0f)), AwayEffigy, BotOrder::TargetRole::Focus) == 3);
    // Sent once, they stay on it though the stack's creature is nearly dead now.
    REQUIRE(CountOn(f.PlanAndCommit(AwayFight(4.0f, 100000, -1.0f, Now + 500)), AwayEffigy, BotOrder::TargetRole::Focus) == 3);
    // 35 yd off two go, the third stays at the stack: one more there kills it little sooner.
    Fixture two;
    REQUIRE(CountOn(two.PlanAndCommit(AwayFight(35.0f, 40000000, -1.0f, Now, 9)), AwayEffigy, BotOrder::TargetRole::Focus) == 2);
    REQUIRE(CountOn(two.PlanAndCommit(AwayFight(35.0f, 40000000, -1.0f, Now + 500, 9)), AwayEffigy, BotOrder::TargetRole::Focus) == 2);
    // 60 yd away the walk costs more than the casts.
    Fixture far;
    REQUIRE(CountOn(far.PlanAndCommit(AwayFight(60.0f, 40000000, -1.0f)), PackSpirit, BotOrder::TargetRole::Focus) == 3);
    // The stack's creature dies within a second: it goes first.
    Fixture soon;
    REQUIRE(CountOn(soon.PlanAndCommit(AwayFight(12.0f, 500000, -1.0f)), PackSpirit, BotOrder::TargetRole::Focus) == 3);
    // The tank brings a stack of 20 to it in 1.5 s: nobody leaves the stack.
    Fixture brought;
    REQUIRE(CountOn(brought.PlanAndCommit(AwayFight(12.0f, 40000000, 1.5f, Now, 20)), PackSpirit, BotOrder::TargetRole::Focus) == 3);
    // 20 yd off in a pack of 18 the walk of the whole party costs more than the casts.
    Fixture whole;
    REQUIRE(CountOn(whole.PlanAndCommit(AwayFight(20.0f, 40000000, -1.0f, Now, 18)), AwayEffigy, BotOrder::TargetRole::Focus) == 0);
}

TEST_CASE("Target planner: while the party bursts no melee dealer leaves the stack for a creature a ranged one reaches", "[bottarget]")
{
    auto const burst = [](bool ranged)
    {
        Snapshot snapshot = AwayFight(12.0f, 40000000, -1.0f);
        snapshot.Parties[0].Burst = true;
        snapshot.Parties[0].Dealers[2].Ranged = ranged;
        return snapshot;
    };
    Fixture f;
    std::vector<Order> const plan = f.PlanAndCommit(burst(true));
    for (Order const& order : plan)
        if (order.Target == AwayEffigy)
            REQUIRE(order.Bot == Guid(3));
    REQUIRE(CountOn(plan, AwayEffigy, BotOrder::TargetRole::Focus) == 1);
    // A cast of it is on a member: a melee dealer whose walk the next casts are worth joins the ranged one.
    Snapshot landed = burst(true);
    for (Enemy& enemy : landed.Parties[0].Enemies)
        if (enemy.Guid == AwayEffigy)
        {
            enemy.MemberStacks = 1;
            enemy.DueSec = enemy.NextCastSec = 6.0f;
        }
    Fixture joined;
    std::vector<Order> const both = joined.PlanAndCommit(landed);
    REQUIRE(CountOn(both, AwayEffigy, BotOrder::TargetRole::Focus) == 2);
    // No ranged dealer: the melee go as at any other time.
    Fixture none;
    REQUIRE(CountOn(none.PlanAndCommit(burst(false)), AwayEffigy, BotOrder::TargetRole::Focus) >= 1);
}

namespace
{
    ObjectGuid const StackEffigy = Guid(803);
    ObjectGuid const Tender1 = Guid(821);
    ObjectGuid const Tender2 = Guid(822);
    ObjectGuid const Tender3 = Guid(823);

    // A stand of sixteen: the Spirit of Hunger is the priority enemy, a Starvation Effigy beside it, three melee dealers of 1.1M a second.
    Snapshot Stand(uint64 effigyHealth, float areaPerSec, float dueSec, uint32 tenders = 0, uint32 now = Now)
    {
        Enemy effigy = MakeEnemy(StackEffigy, 1, UnitKind::Priority, 0, effigyHealth);
        effigy.CastLossPct = 15.0f;
        effigy.CastPeriodSec = 6.0f;
        effigy.NextCastSec = dueSec - 6.0f;
        effigy.CastMaxStacks = 4;
        effigy.DueSec = dueSec;
        effigy.AreaPerSec = areaPerSec;
        std::vector<Enemy> enemies = { effigy, MakeEnemy(PackSpirit, 2, UnitKind::Priority, 5, 40000000) };
        std::vector<ObjectGuid> const casters = { Tender1, Tender2, Tender3 };
        for (uint32 i = 0; i < tenders; ++i)
            enemies.push_back(MakeEnemy(casters[i], 3, UnitKind::Guard, 0, 20000000));
        std::vector<Dealer> dealers;
        for (uint64 i = 1; i <= 3; ++i)
        {
            Dealer dealer = MakeDealer(i, false, 900000.0f + 100000.0f * float(i), { StackEffigy, PackSpirit });
            dealer.Kicks = true;
            for (uint32 t = 0; t < tenders; ++t)
                dealer.Reaches.push_back({ casters[t], 14.0f, false });
            dealers.push_back(dealer);
        }
        Snapshot snapshot = Fight(enemies, dealers, now);
        snapshot.Parties[0].Encounter = 0;
        snapshot.Parties[0].Trash = true;
        snapshot.Parties[0].HasPriority = true;
        snapshot.Parties[0].Fighting = 16;
        return snapshot;
    }
}

TEST_CASE("Target planner: a kill-first creature beside the priority enemy gets the dealers the area damage is short of", "[bottarget]")
{
    // The area damage has it dead in 8 s, the second cast ends in 14 s: every dealer stays on the Spirit.
    Fixture enough;
    REQUIRE(CountOn(enough.PlanAndCommit(Stand(3200000, 400000.0f, 14.0f)), PackSpirit, BotOrder::TargetRole::Focus) == 3);
    // Dead in 12.5 s, a life a tenth longer after the dealer's turn would see the cast end: one dealer. It strikes it until it is dead,
    // whatever the area damage does meanwhile.
    Fixture shortOf;
    REQUIRE(CountOn(shortOf.PlanAndCommit(Stand(5000000, 400000.0f, 14.0f)), StackEffigy, BotOrder::TargetRole::Focus) == 1);
    std::vector<Order> const kept = shortOf.PlanAndCommit(Stand(3300000, 400000.0f, 10.0f, 0, Now + 500));
    REQUIRE(CountOn(kept, StackEffigy, BotOrder::TargetRole::Focus) == 1);
    REQUIRE(CountOn(kept, PackSpirit, BotOrder::TargetRole::Focus) == 2);
    std::vector<Order> const spare = shortOf.PlanAndCommit(Stand(2900000, 400000.0f, 10.0f, 0, Now + 1000));
    REQUIRE(CountOn(spare, StackEffigy, BotOrder::TargetRole::Focus) == 1);
    REQUIRE(CountOn(spare, PackSpirit, BotOrder::TargetRole::Focus) == 2);
    // The cast ends in 3 s, which nothing beats: the dealers the one after it needs, 9 s from now.
    Fixture late;
    REQUIRE(CountOn(late.PlanAndCommit(Stand(2000000, 250000.0f, 3.0f)), StackEffigy, BotOrder::TargetRole::Focus) == 1);
    // The priority enemy is what summons it: the same.
    Fixture summoner;
    Snapshot stand = Stand(5000000, 400000.0f, 14.0f);
    stand.Parties[0].Summoner = true;
    REQUIRE(CountOn(summoner.PlanAndCommit(stand), StackEffigy, BotOrder::TargetRole::Focus) == 1);
}

TEST_CASE("Target planner: the dealers that turn last to a kill-first creature stay on the priority enemy while the others are enough", "[bottarget]")
{
    auto const lastOn = [](std::vector<Order> const& plan, ObjectGuid target, ObjectGuid bot)
    {
        return std::any_of(plan.begin(), plan.end(), [&](Order const& order) { return order.Bot == bot && order.Target == target; });
    };
    // The slowest dealer would be enough alone, but turns last: the next slowest goes.
    Fixture f;
    Snapshot stand = Stand(5000000, 400000.0f, 14.0f);
    stand.Parties[0].Summoner = true;
    stand.Parties[0].Dealers[0].Turn = 2;
    std::vector<Order> plan = f.PlanAndCommit(stand);
    REQUIRE(CountOn(plan, StackEffigy, BotOrder::TargetRole::Focus) == 1);
    REQUIRE(lastOn(plan, PackSpirit, stand.Parties[0].Dealers[0].Bot));
    // More is missing than the others deal: it goes too.
    Fixture all;
    stand = Stand(4000000, 100000.0f, 14.0f);
    stand.Parties[0].Dealers[0].Turn = stand.Parties[0].Dealers[1].Turn = 2;
    plan = all.PlanAndCommit(stand);
    REQUIRE(CountOn(plan, StackEffigy, BotOrder::TargetRole::Focus) == 2);
    REQUIRE(lastOn(plan, StackEffigy, stand.Parties[0].Dealers[2].Bot));
}

TEST_CASE("Target planner: a summoner's creature away from the stack gets the dealers it needs, each by its own walk", "[bottarget]")
{
    auto const away = [](float yd, float arrivalSec)
    {
        Snapshot stand = Stand(3500000, 250000.0f, 14.0f);
        stand.Parties[0].Summoner = true;
        stand.Parties[0].Enemies[0].Away = true;
        stand.Parties[0].Enemies[0].Rank = 6;
        stand.Parties[0].Enemies[0].StackArrivalSec = arrivalSec;
        stand.Parties[0].Enemies[0].WatchedSec = 2.0f;
        for (Dealer& dealer : stand.Parties[0].Dealers)
            for (Reach& reach : dealer.Reaches)
                if (reach.Enemy == StackEffigy)
                    reach = { StackEffigy, yd, false };
        return stand;
    };
    // The tank never brings the stack there: two go for one 12 yd off, the third stays on the summoner; one for one 60 yd off too, which
    // nobody's damage reaches.
    Fixture near;
    REQUIRE(CountOn(near.PlanAndCommit(away(12.0f, -1.0f)), StackEffigy, BotOrder::TargetRole::Focus) == 2);
    Fixture far;
    REQUIRE(CountOn(far.PlanAndCommit(away(60.0f, -1.0f)), StackEffigy, BotOrder::TargetRole::Focus) == 1);
    // The stack is there within a second and a half, and its damage has it dead before the cast: nobody runs ahead. Short of that one goes.
    Fixture brought, slower;
    Snapshot soon = away(12.0f, 1.5f);
    REQUIRE(CountOn(slower.PlanAndCommit(soon), StackEffigy, BotOrder::TargetRole::Focus) == 1);
    soon.Parties[0].Enemies[0].AreaPerSec = 400000.0f;
    REQUIRE(CountOn(brought.PlanAndCommit(soon), PackSpirit, BotOrder::TargetRole::Focus) == 3);
    // 24 yd off the same number goes, and the next plan sends no more.
    Fixture two;
    REQUIRE(CountOn(two.PlanAndCommit(away(24.0f, -1.0f)), StackEffigy, BotOrder::TargetRole::Focus) == 2);
    REQUIRE(CountOn(two.PlanAndCommit(away(24.0f, -1.0f)), StackEffigy, BotOrder::TargetRole::Focus) == 2);
    // A ranged one that sees it after a step counts that step, not the whole way.
    Snapshot sight = away(48.0f, -1.0f);
    for (Dealer& dealer : sight.Parties[0].Dealers)
        for (Reach& reach : dealer.Reaches)
            if (reach.Enemy == StackEffigy)
                reach.StrikeWalkYd = 11.0f;
    Fixture steps;
    REQUIRE(CountOn(steps.PlanAndCommit(sight), StackEffigy, BotOrder::TargetRole::Focus) == 2);
}

TEST_CASE("Target planner: a kill-first creature outside the area damage gets dealers by what it loses itself", "[bottarget]")
{
    // The stack's rate has it dead in time; it loses a tenth of that itself.
    Fixture f;
    REQUIRE(CountOn(f.PlanAndCommit(Stand(3200000, 400000.0f, 14.0f)), StackEffigy, BotOrder::TargetRole::Focus) == 0);
    Snapshot outside = Stand(3100000, 400000.0f, 13.0f, 0, Now + 1000);
    outside.Parties[0].Enemies[0].OwnPerSec = 40000.0f;
    // One sample of a creature just summoned says little yet.
    outside.Parties[0].Enemies[0].WatchedSec = 0.5f;
    Fixture fresh;
    REQUIRE(CountOn(fresh.PlanAndCommit(outside), StackEffigy, BotOrder::TargetRole::Focus) == 0);
    outside.Parties[0].Enemies[0].WatchedSec = 6.0f;
    REQUIRE(CountOn(f.PlanAndCommit(outside), StackEffigy, BotOrder::TargetRole::Focus) >= 1);
    // What the dealers on it deal is not counted twice.
    REQUIRE(BotPriorityEnemy::AreaOn(400000.0, -1.0, 100000.0) == 400000.0);
    REQUIRE(BotPriorityEnemy::AreaOn(400000.0, 300000.0, 100000.0) == 200000.0);
    REQUIRE(BotPriorityEnemy::AreaOn(400000.0, 50000.0, 100000.0) == 0.0);
}

TEST_CASE("Target planner: a summoner's creature in the stack is dead before its second cast with few dealers on it", "[bottarget]")
{
    // The +24 parties: 3.53M health, casts that end every 6.1 s from 8.1 s on, what each dealer deals a second and what its target
    // takes of that. The area damage reaches the creature 1.5 s after the summon, a dealer's strikes 1 s after the order.
    struct Result { double Life; double DealerSec; };
    auto const run = [](double areaPerSec, double stackPerSec, double areaLater = -1.0, double fallsAtSec = 0.0)
    {
        double const rate[3] = { 857000.0, 1428000.0, 1287000.0 }, moves[3] = { 99000.0, 40000.0, 107000.0 };
        Fixture f;
        double health = 3530000.0, dealerSec = 0.0;
        double since[3] = { -1.0, -1.0, -1.0 };
        for (uint32 ms = 0; ms < 40000; ms += 500)
        {
            double const t = ms / 1000.0;
            uint32 const now = Now + ms;
            Watched const watched = f.TheLane.Watch(StackEffigy, uint64(health), now);
            float next = t < 2.0 ? 7.0f : float(8.1 - t);
            while (next <= 0.0f)
                next += 6.1f;
            Snapshot stand = Stand(uint64(health), float(stackPerSec), next, 0, now);
            stand.Parties[0].Summoner = true;
            Enemy& effigy = stand.Parties[0].Enemies[0];
            effigy.CastPeriodSec = 6.1f;
            effigy.WatchedSec = float(watched.AtMs - watched.SinceMs) / 1000.0f;
            if (watched.AtMs != watched.SinceMs)
                effigy.OwnPerSec = watched.LossPerSec;
            for (std::size_t i = 0; i < 3; ++i)
                stand.Parties[0].Dealers[i].RatePerSec = float(rate[i]);
            stand.Parties[0].Dealers[1].FocusEnemies = BotPriorityEnemy::FocusEnemies(103);
            stand.Parties[0].Dealers[2].Turn = BotPriorityEnemy::TurnOf(71, false);
            std::vector<Order> const plan = f.PlanAndCommit(stand);
            double loss = t < 1.5 ? 0.0 : t >= fallsAtSec && areaLater >= 0.0 ? areaLater : areaPerSec;
            for (std::size_t i = 0; i < 3; ++i)
            {
                Order const* const open = f.OpenOf(stand.Parties[0].Dealers[i].Bot);
                if (open && open->State == BotOrder::OrderState::Issued)
                    f.TheLane.Ack(open->Id, Reason::None, now);
                bool const on = open && open->Target == StackEffigy;
                since[i] = !on ? -1.0 : since[i] < 0.0 ? t : since[i];
                dealerSec += on ? 0.5 : 0.0;
                if (on && t - since[i] >= 1.0)
                    f.TheLane.ReportDamage(open->Id, open->Pick.Damage + uint64(moves[i] * 0.5), now);
                loss += on && t - since[i] >= 1.0 ? moves[i] : 0.0;
            }
            health -= loss * 0.5;
            if (health <= 0.0)
                return Result{ t + 0.5, dealerSec };
        }
        return Result{ 40.0, dealerSec };
    };
    // The opening of the stand: the area damage alone is a little late for the second cast, two dealers bring it in time.
    Result const opening = run(270000.0, 280000.0);
    CHECK(opening.Life > 8.1);
    CHECK(opening.Life < 14.2);
    CHECK(opening.DealerSec <= 20.0);
    // Fewer creatures are left and the area damage is lower: more dealers, still in time.
    Result const later = run(200000.0, 200000.0);
    CHECK(later.Life < 14.2);
    CHECK(later.DealerSec > opening.DealerSec);
    // A pack that loses more has it dead before its first cast ends: nobody turns.
    CHECK(run(750000.0, 750000.0).DealerSec == 0.0);
    CHECK(run(750000.0, 750000.0).Life < 8.1);
    // Part of the area damage does not reach it although it stands in the stack, or that damage falls while they strike it: the third dealer
    // stays on the summoner all the same, and it is dead soon after its second cast, well before the third ends (20.3 s).
    CHECK(run(150000.0, 280000.0).Life < 16.7);
    CHECK(run(260000.0, 260000.0, 100000.0, 5.0).Life < 16.7);
    CHECK(run(300000.0, 300000.0, 100000.0, 6.0).Life < 16.7);
    CHECK(run(340000.0, 340000.0, 100000.0, 6.0).Life < 16.7);
}

TEST_CASE("Target planner: a dealer sent to a kill-first creature strikes it until it is dead", "[bottarget]")
{
    auto const watched = [](uint64 health, float area, float castSec, uint32 now, float own)
    {
        Snapshot stand = Stand(health, area, castSec, 0, now);
        stand.Parties[0].Enemies[0].WatchedSec = 6.0f;
        stand.Parties[0].Enemies[0].OwnPerSec = own;
        return stand;
    };
    auto const on = [](Fixture const& f)
    {
        std::vector<ObjectGuid> bots;
        for (uint64 i = 1; i <= 3; ++i)
            if (Order const* const open = f.OpenOf(Guid(i)); open && open->Target == StackEffigy)
                bots.push_back(open->Bot);
        return bots;
    };
    // A plan the dealers accept.
    auto const plan = [](Fixture& f, Snapshot const& stand)
    {
        std::vector<Order> const orders = f.PlanAndCommit(stand);
        for (uint64 i = 1; i <= 3; ++i)
            if (Order const* const open = f.OpenOf(Guid(i)); open && open->State == BotOrder::OrderState::Issued)
                f.TheLane.Ack(open->Id, Reason::None, stand.NowMs);
        return orders;
    };
    Fixture f;
    // All three are short of the cast: two go at once, one stays on the priority enemy.
    plan(f, Stand(4000000, 100000.0f, 14.0f));
    std::vector<ObjectGuid> const first = on(f);
    REQUIRE(first.size() == 2);
    uint64 const id = f.OpenOf(first[0])->Id;
    // Its own loss is measured and short: the third stays all the same.
    plan(f, watched(3000000, 100000.0f, 12.0f, Now + 2500, 100000.0f));
    REQUIRE(on(f).size() == 2);
    REQUIRE(f.OpenOf(first[0])->Id == id);
    // The cast can no longer be beaten, the one after it is 7 s off, and then the area damage alone is enough: nobody turns back.
    plan(f, watched(1400000, 300000.0f, 1.0f, Now + 7000, 400000.0f));
    REQUIRE(on(f).size() == 2);
    plan(f, watched(900000, 400000.0f, 6.0f, Now + 8000, 700000.0f));
    REQUIRE(on(f).size() == 2);
    REQUIRE(f.OpenOf(first[0])->Id == id);
    // Dead: all are back on the priority enemy.
    Snapshot dead = Stand(1, 0.0f, 6.0f, 0, Now + 9000);
    dead.Parties[0].Enemies.erase(dead.Parties[0].Enemies.begin());
    REQUIRE(CountOn(plan(f, dead), PackSpirit, BotOrder::TargetRole::Focus) == 3);
    // Nobody joins for the last second of a creature that one dealer has nearly dead.
    Fixture last;
    plan(last, Stand(5000000, 400000.0f, 14.0f));
    REQUIRE(on(last).size() == 1);
    plan(last, watched(500000, 100000.0f, 1.0f, Now + 2500, 100000.0f));
    REQUIRE(on(last).size() == 1);
}

TEST_CASE("Target planner: a caster is brought in by a dealer that strikes no kill-first creature while there is one", "[bottarget]")
{
    Fixture f;
    f.PlanAndCommit(Stand(5000000, 400000.0f, 14.0f));
    ObjectGuid striker;
    for (uint64 i = 1; i <= 3; ++i)
        if (f.OpenOf(Guid(i))->Target == StackEffigy)
            striker = Guid(i);
    REQUIRE(!striker.IsEmpty());
    Snapshot stand = Stand(4500000, 400000.0f, 13.0f, 1, Now + 1000);
    stand.Parties[0].Summoner = true;
    stand.Parties[0].Enemies.back().Escorts = 1;
    // The striker is the nearest to the caster.
    for (Dealer& dealer : stand.Parties[0].Dealers)
        dealer.Reaches.back().DistanceYd = dealer.Bot == striker ? 5.0f : 20.0f;
    std::vector<Order> const plan = f.PlanAndCommit(stand);
    REQUIRE(CountOn(plan, Tender1, BotOrder::TargetRole::Escort) == 1);
    REQUIRE(f.OpenOf(striker)->Target == StackEffigy);
}

TEST_CASE("Target planner: beside a priority enemy the guards leave dealers to it and to the kill-first creature", "[bottarget]")
{
    Fixture f;
    std::vector<Order> const plan = f.PlanAndCommit(Stand(5000000, 400000.0f, 14.0f, 3));
    REQUIRE(CountOn(plan, StackEffigy, BotOrder::TargetRole::Focus) == 1);
    REQUIRE(CountOn(plan, PackSpirit, BotOrder::TargetRole::Focus) == 1);
    REQUIRE(CountOn(plan, Tender1, BotOrder::TargetRole::Guard) == 1);
    // Without one every caster keeps its guard.
    Fixture g;
    Snapshot plain = Stand(4000000, 250000.0f, 14.0f, 3);
    plain.Parties[0].HasPriority = false;
    plain.Parties[0].Enemies[0].DueSec = 0.0f;
    std::vector<Order> const guards = g.PlanAndCommit(plain);
    REQUIRE(CountOn(guards, Tender1, BotOrder::TargetRole::Guard) == 1);
    REQUIRE(CountOn(guards, Tender2, BotOrder::TargetRole::Guard) == 1);
    REQUIRE(CountOn(guards, Tender3, BotOrder::TargetRole::Guard) == 1);
}

TEST_CASE("Target lane: the health an enemy loses a second, forgotten after ten seconds", "[bottarget]")
{
    Fixture f;
    REQUIRE(f.TheLane.Watch(PackSpirit, 1000000, Now).LossPerSec == 0.0f);
    REQUIRE(f.TheLane.Watch(PackSpirit, 900000, Now + 500).LossPerSec == 0.0f);
    REQUIRE(f.TheLane.Watch(PackSpirit, 800000, Now + 1000).LossPerSec == 200000.0f);
    REQUIRE(f.TheLane.Watch(PackSpirit, 800000, Now + 2000).LossPerSec == 120000.0f);
    REQUIRE(f.TheLane.Watch(PackSpirit, 900000, Now + 20000).SinceMs == Now + 20000);
    f.TheLane.SetPriority(Raid, PackSpirit);
    REQUIRE(f.TheLane.PriorityOf(Raid) == PackSpirit);
    f.TheLane.SetPriority(Raid, ObjectGuid::Empty);
    REQUIRE(f.TheLane.PriorityOf(Raid).IsEmpty());
    f.TheLane.SetSummoners(Raid, { PackSpirit });
    REQUIRE(f.TheLane.IsSummoner(Raid, PackSpirit));
    f.TheLane.SetSummoners(Raid, {});
    REQUIRE_FALSE(f.TheLane.IsSummoner(Raid, PackSpirit));
}

TEST_CASE("Target planner: no order on an enemy the member does not reach", "[bottarget]")
{
    // On trash the member takes the next creature by rank that it reaches; in an encounter it gets no order.
    Fixture f;
    Snapshot trash = AwayFight(12.0f, 40000000, -1.0f);
    trash.Parties[0].Dealers[0].Reaches = { { PackSpirit, 3.0f, true } };
    trash.Parties[0].Dealers[1].Reaches.clear();
    std::vector<Order> const plan = f.PlanAndCommit(trash);
    REQUIRE(plan.size() == 2);
    REQUIRE(f.OpenOf(Guid(1))->Target == PackSpirit);
    REQUIRE(f.OpenOf(Guid(2)) == nullptr);
    REQUIRE(f.OpenOf(Guid(3))->Target == AwayEffigy);

    Fixture g;
    std::vector<Dealer> dealers = { MakeDealer(1, true, 100.0f, { Nekzali }), MakeDealer(2, true, 100.0f, {}) };
    REQUIRE(g.PlanAndCommit(Fight({ MakeEnemy(Nekzali, 259927, UnitKind::Boss, 0, 1000000) }, dealers)).size() == 1);
}

TEST_CASE("Target planner: a dealer on its way to one kill-first creature is not turned round to another", "[bottarget]")
{
    // The creature summoned later is listed first. One dealer goes to the only creature there; the next one is another dealer's.
    ObjectGuid const next = Guid(906);
    Snapshot stand = Stand(5000000, 400000.0f, 14.0f);
    Fixture f;
    f.PlanAndCommit(stand);
    REQUIRE(CountOn(f.PlanAndCommit(stand), StackEffigy, BotOrder::TargetRole::Focus) == 1);
    ObjectGuid sent;
    for (Dealer const& dealer : stand.Parties[0].Dealers)
        if (f.OpenOf(dealer.Bot)->Target == StackEffigy)
            sent = dealer.Bot;
    Enemy second = *stand.Parties[0].FindEnemy(StackEffigy);
    second.Guid = next;
    stand.Parties[0].Enemies.insert(stand.Parties[0].Enemies.begin(), second);
    for (Dealer& dealer : stand.Parties[0].Dealers)
        dealer.Reaches.push_back({ next, 3.0f, true });
    stand.NowMs += 500;
    std::vector<Order> const both = f.PlanAndCommit(stand);
    REQUIRE(f.OpenOf(sent)->Target == StackEffigy);
    REQUIRE(CountOn(both, StackEffigy, BotOrder::TargetRole::Focus) == 1);
    REQUIRE(CountOn(both, next, BotOrder::TargetRole::Focus) == 1);
}

TEST_CASE("Target planner: a dealer whose place is taken strikes only what it reaches from there", "[bottarget]")
{
    // The kill-first creature stands 4 yd of walk away, the creature of the pack beside the dealers. The second dealer holds its shelter.
    Fixture f;
    Snapshot trash = AwayFight(4.0f, 40000000, -1.0f);
    std::vector<Dealer>& dealers = trash.Parties[0].Dealers;
    for (Dealer& dealer : dealers)
        dealer.Reaches = { { AwayEffigy, 4.0f, false }, { PackSpirit, 3.0f, true } };
    dealers[1].Held = true;
    f.PlanAndCommit(trash);
    REQUIRE(f.OpenOf(Guid(1))->Target == AwayEffigy);
    REQUIRE(f.OpenOf(Guid(2))->Target == PackSpirit);
    REQUIRE(f.OpenOf(Guid(3))->Target == AwayEffigy);
    // It gets no order when nothing stands in its reach, and one again once its feet are its own.
    dealers[1].Reaches = { { AwayEffigy, 4.0f, false } };
    trash.NowMs += 500;
    f.PlanAndCommit(trash);
    REQUIRE(f.OpenOf(Guid(2)) == nullptr);
    dealers[1].Held = false;
    trash.NowMs += 500;
    f.PlanAndCommit(trash);
    REQUIRE(f.OpenOf(Guid(2))->Target == AwayEffigy);
}

TEST_CASE("Target planner: a member whose place is taken brings in no caster", "[bottarget]")
{
    ObjectGuid const caster = Guid(903);
    Enemy guard = MakeEnemy(caster, 241814, UnitKind::Guard, 0, 900000);
    guard.Escorts = 1;
    std::vector<Dealer> dealers = { MakeDealer(1, true, 1000.0f, { caster }, 10.0f), MakeDealer(2, true, 1000.0f, { caster }, 30.0f) };
    for (Dealer& dealer : dealers)
        dealer.Kicks = true;
    dealers[0].Held = true;
    Snapshot fight = Fight({ guard }, dealers);
    fight.Parties[0].Encounter = 0;
    fight.Parties[0].Trash = true;
    Fixture f;
    f.PlanAndCommit(fight);
    REQUIRE(f.OpenOf(Guid(1)) == nullptr);
    REQUIRE(f.OpenOf(Guid(2))->Target == caster);
}

TEST_CASE("Target lane: an order on trash nothing comes of ends while the dealer's damage goes elsewhere", "[bottarget]")
{
    ObjectGuid const first = Guid(904);
    ObjectGuid const second = Guid(905);
    std::vector<Enemy> const enemies = { MakeEnemy(first, 245567, UnitKind::Priority, 0, 900000), MakeEnemy(second, 245855, UnitKind::Priority, 1, 900000) };
    auto const at = [&](uint32 ms, uint64 damage, bool trash = true)
    {
        Dealer dealer = MakeDealer(1, false, 1000.0f, {});
        dealer.Reaches = { { first, 14.0f, false }, { second, 2.0f, true } };
        dealer.FightDamage = damage;
        Snapshot fight = Fight(enemies, { dealer }, Now + ms);
        fight.Parties[0].Trash = trash;
        return fight;
    };
    Config const config;
    // 14 yd are a walk of 2 s.
    uint32 const endsMs = config.NoHitMs + uint32(14.0f / config.RunYdPerSec * 1000.0f);

    Fixture f;
    f.PlanAndCommit(at(0, 100));
    uint64 const id = f.OpenOf(Guid(1))->Id;
    REQUIRE(f.OpenOf(Guid(1))->Target == first);
    f.TheLane.Ack(id, Reason::None, Now);
    f.PlanAndCommit(at(0, 100));
    f.PlanAndCommit(at(endsMs, 90000));
    REQUIRE(f.OpenOf(Guid(1))->Id == id);
    f.PlanAndCommit(at(endsMs + 1, 90000));
    REQUIRE(f.Orders.Find(id)->State == OrderState::Refused);
    REQUIRE(f.Orders.Find(id)->Why == Reason::NoOutcome);
    REQUIRE(f.OpenOf(Guid(1))->Target == second);
    // Not that creature again before the hold is over.
    f.TheLane.Ack(f.OpenOf(Guid(1))->Id, Reason::None, Now + endsMs + 1);
    f.PlanAndCommit(at(endsMs + config.NoHitHoldMs, 90000));
    REQUIRE(f.OpenOf(Guid(1))->Target == second);
    f.PlanAndCommit(at(endsMs + config.NoHitHoldMs + 2, 90000));
    REQUIRE(f.OpenOf(Guid(1))->Target == first);

    // A dealer that deals no damage at all waits with its order: for the tank's first strike, or on its way.
    Fixture g;
    g.PlanAndCommit(at(0, 100));
    uint64 const waiting = g.OpenOf(Guid(1))->Id;
    g.TheLane.Ack(waiting, Reason::None, Now);
    g.PlanAndCommit(at(0, 100));
    g.PlanAndCommit(at(3 * endsMs, 100));
    REQUIRE(g.OpenOf(Guid(1))->Id == waiting);
    // So does one with a hit on it.
    g.TheLane.ReportDamage(waiting, 50, Now + 3 * endsMs);
    g.PlanAndCommit(at(4 * endsMs, 90000));
    REQUIRE(g.OpenOf(Guid(1))->Id == waiting);

    // In an encounter the order stays.
    Fixture h;
    h.PlanAndCommit(at(0, 100, false));
    uint64 const boss = h.OpenOf(Guid(1))->Id;
    h.TheLane.Ack(boss, Reason::None, Now);
    h.PlanAndCommit(at(0, 100, false));
    h.PlanAndCommit(at(3 * endsMs, 90000, false));
    REQUIRE(h.OpenOf(Guid(1))->Id == boss);
}

TEST_CASE("Target lane: an order whose target died to it is landed, one without damage refused{target_dead}", "[bottarget]")
{
    Fixture f;
    std::vector<Dealer> dealers = { MakeDealer(1, true, 100.0f, { Echo1 }), MakeDealer(2, true, 100.0f, { Echo1 }) };
    f.PlanAndCommit(Fight({ MakeEnemy(Echo1, 263050, UnitKind::Priority, 0, 400000) }, dealers));
    uint64 const a = f.OpenOf(Guid(1))->Id;
    uint64 const b = f.OpenOf(Guid(2))->Id;
    f.TheLane.Ack(a, Reason::None, Now + 100);
    f.TheLane.Ack(b, Reason::None, Now + 100);
    f.TheLane.ReportDamage(a, 1000, Now + 200);
    f.TheLane.Ack(a, Reason::TargetDead, Now + 200);
    f.TheLane.Ack(b, Reason::TargetDead, Now + 200);
    REQUIRE(f.Orders.Find(a)->State == OrderState::Landed);
    REQUIRE(f.Orders.Find(a)->Why == Reason::TargetGone);
    REQUIRE(f.Orders.Find(b)->State == OrderState::Refused);
    REQUIRE(f.Orders.Find(b)->Why == Reason::TargetDead);
}

TEST_CASE("BotTargetPlan: a rooted dealer breaks the prison it reaches first", "[BotTargetOrders]")
{
    // Two members' prisons on trash, the healer's (summoned first) 20 yd off: the rooted melee dealer strikes the one it stands
    // in, the free ones go to the first.
    ObjectGuid const healerPrison = Guid(901);
    ObjectGuid const ownPrison = Guid(902);
    std::vector<Enemy> prisons = { MakeEnemy(healerPrison, 246591, UnitKind::Priority, 0, 900000), MakeEnemy(ownPrison, 246591, UnitKind::Priority, 0, 900000) };
    for (Enemy& prison : prisons)
        prison.Prison = true;
    std::vector<Dealer> dealers;
    for (uint64 low : { 1, 2, 3 })
    {
        Dealer dealer = MakeDealer(low, false, 100000.0f, {});
        dealer.Reaches = { { healerPrison, 20.0f, false }, { ownPrison, 0.5f, true } };
        dealer.Rooted = low == 1;
        dealers.push_back(std::move(dealer));
    }
    Snapshot fight = Fight(prisons, dealers);
    fight.Parties[0].Encounter = 0;
    fight.Parties[0].Trash = true;
    fight.Parties[0].Fighting = 6;
    Fixture f;
    std::vector<Order> const plan = f.PlanAndCommit(fight);
    REQUIRE(CountOn(plan, ownPrison, BotOrder::TargetRole::Focus) == 1);
    REQUIRE(CountOn(plan, healerPrison, BotOrder::TargetRole::Focus) == 2);
}

TEST_CASE("BotTargetPlan: the prison that holds the tank is broken before every other", "[BotTargetOrders]")
{
    // The whole party is entombed in one stack: each dealer reaches its own prison and the tank's, which came last.
    ObjectGuid const tankPrison = Guid(919);
    std::vector<Enemy> prisons;
    std::vector<Dealer> dealers;
    for (uint64 low : { 1, 2, 3 })
    {
        ObjectGuid const own = Guid(910 + low);
        prisons.push_back(MakeEnemy(own, 246591, UnitKind::Priority, 0, 900000));
        Dealer dealer = MakeDealer(low, false, 100000.0f, {});
        dealer.Reaches = { { own, 0.5f, true }, { tankPrison, 3.0f, true } };
        dealer.Rooted = true;
        dealers.push_back(std::move(dealer));
    }
    prisons.push_back(MakeEnemy(tankPrison, 246591, UnitKind::Priority, -1, 900000));
    for (Enemy& prison : prisons)
        prison.Prison = true;
    // One that stands too far off to strike it breaks its own.
    dealers.back().Reaches = { { Guid(913), 0.5f, true }, { tankPrison, 15.0f, false } };
    Snapshot fight = Fight(prisons, dealers);
    fight.Parties[0].Encounter = 0;
    fight.Parties[0].Trash = true;
    fight.Parties[0].Fighting = 8;
    Fixture f;
    std::vector<Order> const plan = f.PlanAndCommit(fight);
    REQUIRE(CountOn(plan, tankPrison, BotOrder::TargetRole::Focus) == 2);
    REQUIRE(CountOn(plan, Guid(913), BotOrder::TargetRole::Focus) == 1);
}

TEST_CASE("BotTargetPlan: the healer's prison is broken after the tank's and before a dealer's", "[BotTargetOrders]")
{
    REQUIRE(PrisonRank(true, false, 0) < PrisonRank(false, true, 0));
    REQUIRE(PrisonRank(false, true, 0) < PrisonRank(false, false, 0));
    REQUIRE(PrisonRank(false, false, 3) == 3);
    // A dealer about to be struck is freed before a tank that is not.
    REQUIRE(PrisonRank(false, false, 3, true) < PrisonRank(true, false, 0));
    // Among the struck the tank goes first, then the healer.
    REQUIRE(PrisonRank(false, true, 0, true) < PrisonRank(false, false, 0, true));
    REQUIRE(PrisonRank(true, false, 0, true) < PrisonRank(false, true, 0, true));
    // One in the area of its jailer's next strike goes after those and before all others.
    REQUIRE(PrisonRank(true, false, 0, true, true) < PrisonRank(false, true, 0, false, true, true));
    REQUIRE(PrisonRank(true, false, 0, false, false, true) < PrisonRank(false, true, 0, false, true));
    REQUIRE(PrisonRank(true, false, 0, false, false, true) < PrisonRank(false, false, 3, false, false, true));
    // A dealer the hazard finds outside a shelter is freed before a sheltered tank, after a member about to be struck.
    REQUIRE(PrisonRank(false, false, 3, false, true) < PrisonRank(true, false, 0));
    REQUIRE(PrisonRank(false, false, 3, true) < PrisonRank(true, false, 0, false, true));

    // The dealer's own prison was summoned first; it reaches the healer's from where it is held.
    ObjectGuid const dealerPrison = Guid(921);
    ObjectGuid const healerPrison = Guid(922);
    std::vector<Enemy> prisons = { MakeEnemy(dealerPrison, 246591, UnitKind::Priority, PrisonRank(false, false, 0), 900000),
        MakeEnemy(healerPrison, 246591, UnitKind::Priority, PrisonRank(false, true, 0), 900000) };
    for (Enemy& prison : prisons)
        prison.Prison = true;
    std::vector<Dealer> dealers;
    for (uint64 low : { 1, 2, 3 })
    {
        Dealer dealer = MakeDealer(low, false, 100000.0f, {});
        dealer.Reaches = { { dealerPrison, 0.5f, true }, { healerPrison, 3.0f, true } };
        dealer.Rooted = low == 1;
        dealers.push_back(std::move(dealer));
    }
    Snapshot fight = Fight(prisons, dealers);
    fight.Parties[0].Encounter = 0;
    fight.Parties[0].Trash = true;
    fight.Parties[0].Fighting = 6;
    Fixture f;
    std::vector<Order> const plan = f.PlanAndCommit(fight);
    REQUIRE(CountOn(plan, healerPrison, BotOrder::TargetRole::Focus) == 3);
}

TEST_CASE("BotTargetPlan: a dealer on its way into shelter breaks a prison first when there is time", "[BotTargetOrders]")
{
    ObjectGuid const prison = Guid(931);
    auto const planned = [&](bool frees)
    {
        std::vector<Enemy> prisons = { MakeEnemy(prison, 246591, UnitKind::Priority, PrisonRank(false, true, 0, false, true), 600000) };
        prisons[0].Prison = true;
        Dealer dealer = MakeDealer(1, false, 900000.0f, {});
        Reach reach{ prison, 28.0f, false };
        reach.Frees = frees;
        dealer.Reaches = { reach };
        dealer.Held = true;
        Snapshot fight = Fight(prisons, { dealer });
        fight.Parties[0].Encounter = 0;
        fight.Parties[0].Trash = true;
        fight.Parties[0].Fighting = 7;
        Fixture f;
        return CountOn(f.PlanAndCommit(fight), prison, BotOrder::TargetRole::Focus);
    };
    REQUIRE(planned(true) == 1);
    REQUIRE(planned(false) == 0);
}

TEST_CASE("BotTargetPlan: a prison gets the dealers the area damage is short of", "[BotTargetOrders]")
{
    // Broken within the hold time, or before the caster's next strike when that is sooner; overdue at once.
    REQUIRE(PrisonDueSec(0.0f, -1.0f, false) == PRISON_HOLD_SEC);
    REQUIRE(PrisonDueSec(0.0f, -1.0f, true) == NEEDED_PRISON_HOLD_SEC);
    REQUIRE(PrisonDueSec(1.0f, 10.0f, false) == PRISON_HOLD_SEC - 1.0f);
    REQUIRE(PrisonDueSec(1.0f, 2.5f, false) == 2.5f);
    REQUIRE(PrisonDueSec(9.0f, 5.0f, true) == 0.1f);
    REQUIRE(LeaveStrikeSec(12.0f, 5.0f, 7.0f) == LEAVE_REACT_SEC + 1.0f);
    REQUIRE(LeaveStrikeSec(12.0f, 13.0f, 7.0f) == 0.0f);
    REQUIRE(LeaveStrikeSec(0.0f, 5.0f, 7.0f) == 0.0f);
    // The freed member has to walk out of the strike before it lands.
    REQUIRE(PrisonDueSec(1.0f, 5.0f, false, 2.0f) == 3.0f);
    REQUIRE(PrisonDueSec(1.0f, 1.0f, false, 2.0f) == 0.1f);
    REQUIRE(PrisonDueSec(1.0f, -1.0f, false, 2.0f) == PRISON_HOLD_SEC - 1.0f);

    ObjectGuid const prison = Guid(941);
    ObjectGuid const avatar = Guid(942);
    auto const planned = [&](uint64 health, float areaPerSec, float dueSec, float watchedSec, float ownPerSec, bool rooted = false, bool avatarNear = true)
    {
        Enemy tomb = MakeEnemy(prison, 246591, UnitKind::Priority, 3, health);
        tomb.Prison = true;
        tomb.DueSec = dueSec;
        tomb.AreaPerSec = areaPerSec;
        tomb.WatchedSec = watchedSec;
        tomb.OwnPerSec = ownPerSec;
        std::vector<Dealer> dealers;
        for (uint64 low : { 1, 2, 3 })
        {
            dealers.push_back(MakeDealer(low, false, 900000.0f, {}));
            dealers.back().Reaches = { { prison, 2.0f, true }, { avatar, 5.0f, avatarNear } };
            dealers.back().Rooted = dealers.back().Held = rooted;
        }
        Snapshot fight = Fight({ tomb, MakeEnemy(avatar, 241869, UnitKind::Priority, 5, 50000000) }, dealers);
        fight.Parties[0].Encounter = 0;
        fight.Parties[0].Trash = true;
        fight.Parties[0].HasPriority = true;
        fight.Parties[0].Fighting = 6;
        Fixture f;
        std::vector<Order> const plan = f.PlanAndCommit(fight);
        REQUIRE(CountOn(plan, prison, BotOrder::TargetRole::Focus) + CountOn(plan, avatar, BotOrder::TargetRole::Focus) == 3);
        return CountOn(plan, prison, BotOrder::TargetRole::Focus);
    };
    // The area damage breaks it in time: nobody turns to it.
    REQUIRE(planned(1358000, 400000.0f, 6.0f, 0.0f, -1.0f) == 0);
    // It is short: one goes, and more once the prison's own loss says how much is missing.
    REQUIRE(planned(1358000, 50000.0f, 6.0f, 0.0f, -1.0f) == 1);
    REQUIRE(planned(1300000, 50000.0f, 3.0f, 3.0f, 20000.0f) == 3);
    // Overdue: all.
    REQUIRE(planned(900000, 50000.0f, 0.1f, 6.5f, 70000.0f) == 3);
    // Its member needs it broken at once.
    REQUIRE(planned(1358000, 400000.0f, 0.0f, 0.0f, -1.0f) == 3);
    // Held in prisons themselves they strike the other enemy from their place, and the prison when they reach nothing else.
    REQUIRE(planned(1358000, 400000.0f, 6.0f, 0.0f, -1.0f, true) == 0);
    REQUIRE(planned(1358000, 400000.0f, 6.0f, 0.0f, -1.0f, true, false) == 3);
}

TEST_CASE("BotTargetPlan: with too few dealers the prison in the coming strike's area gets them first", "[BotTargetOrders]")
{
    ObjectGuid const outside = Guid(951);
    ObjectGuid const inside = Guid(952);
    std::vector<Enemy> prisons = { MakeEnemy(outside, 246591, UnitKind::Priority, PrisonRank(false, false, 3), 900000),
        MakeEnemy(inside, 246591, UnitKind::Priority, PrisonRank(false, false, 3, false, false, true), 900000) };
    for (Enemy& prison : prisons)
    {
        prison.Prison = true;
        prison.DueSec = 5.0f;
        prison.WatchedSec = 3.0f;
        prison.OwnPerSec = 0.0f;
    }
    Dealer dealer = MakeDealer(1, true, 300000.0f, {});
    dealer.Reaches = { { outside, 5.0f, true }, { inside, 5.0f, true } };
    Snapshot fight = Fight(prisons, { dealer });
    fight.Parties[0].Encounter = 0;
    fight.Parties[0].Trash = true;
    fight.Parties[0].Fighting = 6;
    Fixture f;
    REQUIRE(CountOn(f.PlanAndCommit(fight), inside, BotOrder::TargetRole::Focus) == 1);
}

TEST_CASE("Target planner: beside a summoner two dealers turn to its creature at most", "[bottarget]")
{
    auto const stand = [](uint32 fighting, uint32 now)
    {
        Snapshot stand = Stand(4000000, 50000.0f, 14.0f, 0, now);
        stand.Parties[0].Summoner = true;
        stand.Parties[0].Priority = PackSpirit;
        stand.Parties[0].Fighting = fighting;
        stand.Parties[0].Enemies[0].WatchedSec = 6.0f;
        stand.Parties[0].Enemies[0].OwnPerSec = 50000.0f;
        return stand;
    };
    auto const turned = [](Fixture& f, Snapshot const& snapshot)
    {
        f.PlanAndCommit(snapshot);
        return CountOn(f.PlanAndCommit(snapshot), StackEffigy, BotOrder::TargetRole::Focus);
    };
    Fixture few, crowd;
    CHECK(turned(few, stand(8, Now)) == 2);
    CHECK(turned(crowd, stand(20, Now)) == 2);
}

TEST_CASE("Target planner: a living creature that weakens the party has a dealer on it unless damage or its summoner's death ends it in time", "[bottarget]")
{
    // It just landed, its first cast ends in 8 s, nothing is measured on it yet.
    auto const landed = [](float areaPerSec, float goneSec, bool away, uint32 ms = 0, float dueSec = 8.0f)
    {
        Snapshot stand = Stand(3500000, areaPerSec, dueSec, 0, Now + ms);
        stand.Parties[0].Summoner = true;
        stand.Parties[0].Priority = PackSpirit;
        Enemy& effigy = stand.Parties[0].Enemies[0];
        effigy.GoneSec = goneSec;
        effigy.Away = away;
        for (Dealer& dealer : stand.Parties[0].Dealers)
        {
            dealer.Turn = 2;
            for (Reach& reach : dealer.Reaches)
                if (away && reach.Enemy == StackEffigy)
                    reach = { StackEffigy, 40.0f, false };
        }
        return stand;
    };
    auto const on = [](Fixture& f, Snapshot const& stand) { return CountOn(f.PlanAndCommit(stand), StackEffigy, BotOrder::TargetRole::Focus); };
    // From its landing, in the stack and away from it, with every crowd and burst, and whatever the turn of the dealers there are.
    for (uint32 const fighting : { 3u, 8u, 14u, 25u })
        for (bool const burst : { false, true })
            for (bool const away : { false, true })
            {
                Fixture f;
                Snapshot stand = landed(200000.0f, -1.0f, away);
                stand.Parties[0].Fighting = fighting;
                stand.Parties[0].Burst = burst;
                uint32 const turned = on(f, stand);
                CHECK(turned >= 1);
                CHECK(turned <= 2);         // never all of them
            }
    // The damage that reaches it has it dead before the cast: nobody needs to turn, unless the members carry two casts already.
    Fixture area, urgent;
    CHECK(on(area, landed(600000.0f, -1.0f, false)) == 0);
    Snapshot stacks = landed(600000.0f, -1.0f, false);
    stacks.Parties[0].Enemies[0].MemberStacks = BotPriorityEnemy::STACKS_URGENT;
    CHECK(on(urgent, stacks) == 1);
    // Its summoner dies first and takes it along: it is left alone. The projection slips: a dealer goes at that very plan.
    Fixture f;
    CHECK(on(f, landed(100000.0f, 4.0f, false)) == 0);
    CHECK(on(f, landed(100000.0f, 3.5f, false, 500, 7.5f)) == 0);
    CHECK(on(f, landed(100000.0f, 9.0f, false, 1000, 7.0f)) >= 1);
}

TEST_CASE("Target planner: a dealer that reaches the summoner leaves the casters", "[bottarget]")
{
    Snapshot stand = Stand(3200000, 400000.0f, 14.0f, 3);
    stand.Parties[0].Enemies.back().Escorts = 1;
    Fixture f;
    f.PlanAndCommit(stand);
    REQUIRE(CountOn(f.PlanAndCommit(stand), PackSpirit, BotOrder::TargetRole::Focus) < 3);
    // The summoner comes into reach: the guard and the escort end.
    stand.NowMs += 500;
    stand.Parties[0].Summoner = true;
    stand.Parties[0].Priority = PackSpirit;
    REQUIRE(CountOn(f.PlanAndCommit(stand), PackSpirit, BotOrder::TargetRole::Focus) == 3);
    // One that does not reach it still goes to a caster.
    std::erase_if(stand.Parties[0].Dealers[0].Reaches, [](Reach const& reach) { return reach.Enemy == PackSpirit; });
    stand.NowMs += 500;
    std::vector<Order> const plan = f.PlanAndCommit(stand);
    REQUIRE(CountOn(plan, PackSpirit, BotOrder::TargetRole::Focus) == 2);
    REQUIRE(f.OpenOf(Guid(1)) != nullptr);
    REQUIRE(f.OpenOf(Guid(1))->Target != PackSpirit);
}

TEST_CASE("Target planner: a ranged dealer a short walk away brings a caster in while the summoner is struck", "[bottarget]")
{
    Snapshot stand = Stand(3200000, 400000.0f, 14.0f, 3);
    stand.Parties[0].Enemies.back().Escorts = 1;
    stand.Parties[0].Summoner = true;
    stand.Parties[0].Priority = PackSpirit;
    ObjectGuid const caster = stand.Parties[0].Enemies.back().Guid;
    Fixture melee;
    REQUIRE(CountOn(melee.PlanAndCommit(stand), caster, BotOrder::TargetRole::Escort) == 0);
    Dealer& mage = stand.Parties[0].Dealers[0];
    mage.Ranged = true;
    mage.Reaches.back().KickWalkYd = 12.0f;
    Fixture near;
    std::vector<Order> const plan = near.PlanAndCommit(stand);
    REQUIRE(CountOn(plan, caster, BotOrder::TargetRole::Escort) == 1);
    REQUIRE(near.OpenOf(mage.Bot)->Target == caster);
    REQUIRE(CountOn(plan, PackSpirit, BotOrder::TargetRole::Focus) == 2);
    // A long walk is not taken from the summoner.
    mage.Reaches.back().KickWalkYd = BotCasterEscort::SUMMONER_WALK_YD + 1.0f;
    Fixture far;
    REQUIRE(CountOn(far.PlanAndCommit(stand), caster, BotOrder::TargetRole::Escort) == 0);
}

TEST_CASE("Target planner: a dealer's strike order comes before the stand's priority enemy, not before a kill-first creature", "[bottarget]")
{
    ObjectGuid const Tender = Guid(830), Gatherer = Guid(831), Effigy = Guid(832);
    auto const fight = [&](bool effigy, uint32 now)
    {
        std::vector<Enemy> enemies{ MakeEnemy(Tender, 241814, UnitKind::Priority, 1, 4000), MakeEnemy(Gatherer, 241813, UnitKind::Priority, STRIKE_ORDER_RANK, 4000) };
        if (effigy)
            enemies.push_back(MakeEnemy(Effigy, 245567, UnitKind::Priority, 0, 400));
        std::vector<Dealer> dealers{ MakeDealer(1, false, 100.0f, { Tender, Gatherer, Effigy }), MakeDealer(2, false, 100.0f, { Tender, Gatherer, Effigy }),
            MakeDealer(3, false, 100.0f, { Tender }) };
        dealers[0].Strikes = Gatherer;
        dealers[2].Strikes = Gatherer;      // out of its reach
        Snapshot snapshot = Fight(enemies, dealers, now);
        snapshot.Parties[0].Encounter = 0;
        snapshot.Parties[0].Trash = true;
        snapshot.Parties[0].HasPriority = true;
        snapshot.Parties[0].Priority = Tender;
        return snapshot;
    };
    Fixture f;
    f.PlanAndCommit(fight(false, Now));
    REQUIRE(f.OpenOf(Guid(1))->Target == Gatherer);
    REQUIRE(f.OpenOf(Guid(2))->Target == Tender);
    REQUIRE(f.OpenOf(Guid(3))->Target == Tender);
    f.PlanAndCommit(fight(true, Now + 500));
    REQUIRE(f.OpenOf(Guid(1))->Target == Effigy);
}

TEST_CASE("BotTargetPlan: while the pack goes first a dealer has no target it would leave it for", "[BotTargetPlan]")
{
    STATIC_REQUIRE(BotTargetPlan::LeavesPack(true, true, false, false, false));
    STATIC_REQUIRE(BotTargetPlan::LeavesPack(true, true, false, true, false));      // a melee dealer beside it goes back to the pack
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeavesPack(true, true, true, true, false)); // a ranged one strikes it from its place
    STATIC_REQUIRE(BotTargetPlan::LeavesPack(true, true, true, true, false, false, true)); // but not while the pack is in its reach there
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeavesPack(true, true, true, true, false, false, true, true)); // unless it lowers the maximum health
    STATIC_REQUIRE(BotTargetPlan::LeavesPack(true, true, true, false, false, false, true, true));   // it does not walk to that one
    STATIC_REQUIRE(BotTargetPlan::LeavesPack(true, true, false, true, false, false, true, true));   // nor does a melee dealer go
    STATIC_REQUIRE(BotTargetPlan::LeavesPack(true, true, true, false, false));
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeavesPack(true, true, false, false, true));
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeavesPack(true, true, false, false, false, true)); // an escort under way brings its caster in
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeavesPack(true, false, false, false, false));
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeavesPack(false, true, false, false, false));
}

namespace
{
    // Three creatures round a boss, a dealer's walk to each in seconds.
    Burner MakeBurner(float x, float y, double burnPct = 12.0, double areaPerSec = 0.0)
    {
        return { 300000.0, areaPerSec, burnPct, x, y };
    }

    BurnHand MakeHand(std::vector<float> walkSec, int on = -1, double lossPct = 0.1)
    {
        return { 150000.0, lossPct, std::move(walkSec), on };
    }
}

TEST_CASE("Target planner: creatures that burn the whole party are shared out, each to the nearest dealer", "[bottarget]")
{
    Config const config;
    std::vector<Burner> const burners = { MakeBurner(0.0f, 20.0f), MakeBurner(20.0f, 0.0f), MakeBurner(-20.0f, 0.0f) };
    CHECK(ShareBurners(burners, { MakeHand({ 3.0f, 0.5f, 4.0f }), MakeHand({ 0.5f, 3.0f, 3.0f }), MakeHand({ 3.0f, 4.0f, 1.0f }) }, config) == std::vector<int>{ 1, 0, 2 });
    // A ranged dealer that strikes one from its place has it; the melee dealers walk to the others.
    CHECK(ShareBurners(burners, { MakeHand({ 3.0f, 2.0f, 3.0f }), MakeHand({ 3.0f, 3.0f, 2.0f }), MakeHand({ 0.0f, 0.0f, 0.0f }) }, config) == std::vector<int>{ 1, 2, 0 });
}

TEST_CASE("Target planner: more dealers go to one burning creature only when that saves the party more than it costs", "[bottarget]")
{
    Config const config;
    std::vector<Burner> const one = { MakeBurner(0.0f, 0.0f) };
    CHECK(ShareBurners(one, { MakeHand({ 1.0f }), MakeHand({ 1.0f }), MakeHand({ 1.0f }) }, config) == std::vector<int>{ 0, 0, 0 });
    // A weak burner beside a large pack: the nearest dealer alone.
    std::vector<Burner> const weak = { MakeBurner(0.0f, 0.0f, 1.0) };
    CHECK(ShareBurners(weak, { MakeHand({ 2.0f }, -1, 1.0), MakeHand({ 0.0f }, -1, 1.0), MakeHand({ 2.0f }, -1, 1.0) }, config) == std::vector<int>{ -1, 0, -1 });
    // One the area damage has dead at once is nobody's.
    CHECK(ShareBurners({ MakeBurner(0.0f, 0.0f, 1.0, 600000.0) }, { MakeHand({ 1.0f }, -1, 1.0) }, config) == std::vector<int>{ -1 });
}

TEST_CASE("Target planner: a dealer on a burning creature stays until it is dead, one it does not reach gets nobody", "[bottarget]")
{
    Config const config;
    std::vector<Burner> const burners = { MakeBurner(0.0f, 20.0f), MakeBurner(20.0f, 0.0f) };
    CHECK(ShareBurners(burners, { MakeHand({ 1.0f, 0.0f }, 0), MakeHand({ 3.0f, 1.0f }) }, config) == std::vector<int>{ 0, 1 });
    // One on its way is joined by a dealer that stands beside the creature and has it dead before the first is there.
    CHECK(ShareBurners(burners, { MakeHand({ 3.0f, 0.0f }, 0), MakeHand({ 0.0f, 3.0f }) }, config) == std::vector<int>{ 0, 0 });
    CHECK(ShareBurners(burners, { MakeHand({ -1.0f, -1.0f }), MakeHand({ 0.0f, -1.0f }) }, config) == std::vector<int>{ -1, 0 });
    // With one dealer the nearer one is first; the other waits for it and counts by when that is.
    CHECK(ShareBurners(burners, { MakeHand({ 1.0f, 3.0f }) }, config) == std::vector<int>{ 0 });
    CHECK(BurnCost(burners, { MakeHand({ 1.0f, 3.0f }) }, { 0 }, config) < BurnCost(burners, { MakeHand({ 1.0f, 3.0f }) }, { 1 }, config));
    CHECK(BurnCost(burners, { MakeHand({ 1.0f, 3.0f }) }, { 0 }, config) < BurnCost(burners, { MakeHand({ 1.0f, 3.0f }) }, { -1 }, config));
}

TEST_CASE("Target planner: burning creatures far from the tank have their dealers before the priority enemy", "[bottarget]")
{
    Fixture f;
    ObjectGuid const caller = Guid(520), near = Guid(531), far = Guid(532), farther = Guid(533);
    auto const burning = [&](ObjectGuid guid, float x, float y, bool away)
    {
        Enemy enemy = MakeEnemy(guid, 272074, UnitKind::Priority, away ? 6 : 1, 370000);
        enemy.Away = away;
        enemy.BurnPctPerSec = 12.0f;
        enemy.X = x;
        enemy.Y = y;
        return enemy;
    };
    auto const dealer = [&](uint64 low, float nearYd, float farYd, float fartherYd)
    {
        Dealer d = MakeDealer(low, false, 150000.0f, { caller });
        d.Reaches.push_back({ near, nearYd, nearYd <= 0.0f, -1.0f, nearYd });
        d.Reaches.push_back({ far, farYd, false, -1.0f, farYd });
        d.Reaches.push_back({ farther, fartherYd, false, -1.0f, fartherYd });
        return d;
    };
    Snapshot snapshot = Fight({ burning(near, 5.0f, 0.0f, false), burning(far, 25.0f, 0.0f, true), burning(farther, -30.0f, 0.0f, true),
        MakeEnemy(caller, 244889, UnitKind::Priority, 5, 20000000) }, { dealer(1, 0.0f, 20.0f, 35.0f), dealer(2, 5.0f, 15.0f, 35.0f), dealer(3, 5.0f, 25.0f, 25.0f) });
    Party& party = snapshot.Parties.front();
    party.Trash = true;
    party.HasPriority = true;
    party.Priority = caller;
    party.Fighting = 4;
    std::vector<Order> plan = f.PlanAndCommit(snapshot);
    CHECK(CountOn(plan, near, BotOrder::TargetRole::Focus) == 1);
    CHECK(CountOn(plan, far, BotOrder::TargetRole::Focus) == 1);
    CHECK(CountOn(plan, farther, BotOrder::TargetRole::Focus) == 1);
    CHECK(CountOn(plan, caller, BotOrder::TargetRole::Focus) == 0);
    // The tank steps across the line of the stack: nobody is turned round.
    ObjectGuid const first = f.OpenOf(Guid(2))->Target;
    party.Enemies[1].Away = false;
    party.Enemies[1].Rank = 1;
    snapshot.NowMs += 500;
    plan = f.PlanAndCommit(snapshot);
    CHECK(f.OpenOf(Guid(2))->Target == first);
    CHECK(CountOn(plan, caller, BotOrder::TargetRole::Focus) == 0);
    // They are dead: back to the priority enemy.
    party.Enemies.erase(party.Enemies.begin(), party.Enemies.begin() + 3);
    party.Fighting = 1;
    snapshot.NowMs += 500;
    CHECK(CountOn(f.PlanAndCommit(snapshot), caller, BotOrder::TargetRole::Focus) == 3);
}

TEST_CASE("Target planner: a weak burning creature in a pack takes one dealer, the others keep the priority enemy", "[bottarget]")
{
    Fixture f;
    ObjectGuid const caller = Guid(520), totem = Guid(531);
    Enemy burning = MakeEnemy(totem, 248666, UnitKind::Priority, 1, 37000);
    burning.BurnPctPerSec = 1.2f;
    Snapshot snapshot = Fight({ burning, MakeEnemy(caller, 245144, UnitKind::Priority, 5, 5000000) },
        { MakeDealer(1, true, 400000.0f, { caller, totem }), MakeDealer(2, false, 400000.0f, { caller, totem }), MakeDealer(3, false, 400000.0f, { caller, totem }) });
    Party& party = snapshot.Parties.front();
    party.Trash = true;
    party.HasPriority = true;
    party.Priority = caller;
    party.Fighting = 9;
    std::vector<Order> const plan = f.PlanAndCommit(snapshot);
    CHECK(CountOn(plan, totem, BotOrder::TargetRole::Focus) == 1);
    CHECK(CountOn(plan, caller, BotOrder::TargetRole::Focus) == 2);
}

TEST_CASE("BotTargetPlan: a struck creature that lowers the party's maximum health is not left alone", "[BotTargetPlan]")
{
    STATIC_REQUIRE(BotTargetPlan::LeftAlone(true, true, false, 50.0f, 0));
    STATIC_REQUIRE(BotTargetPlan::LeftAlone(true, true, true, 100.0f, 0));      // not begun, nobody carries its cast
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeftAlone(true, true, true, 56.0f, 0));
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeftAlone(true, true, true, 100.0f, 1));
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeftAlone(false, true, false, 100.0f, 0));
    STATIC_REQUIRE_FALSE(BotTargetPlan::LeftAlone(true, false, false, 100.0f, 0));
}

TEST_CASE("Target planner: a tank with one other enemy strikes a burning creature beside it", "[bottarget]")
{
    Config const config;
    STATIC_REQUIRE(TankBurns(1, 5.0f, Config{}));
    STATIC_REQUIRE_FALSE(TankBurns(2, 5.0f, Config{}));
    STATIC_REQUIRE_FALSE(TankBurns(1, 25.0f, Config{}));

    ObjectGuid const caller = Guid(520), totem = Guid(531), other = Guid(532);
    auto const planned = [&](float tankYd, bool second)
    {
        Fixture f;
        Enemy burning = MakeEnemy(totem, 272074, UnitKind::Priority, 1, 400000);
        burning.BurnPctPerSec = 9.0f;
        std::vector<Enemy> enemies = { burning, MakeEnemy(caller, 244889, UnitKind::Priority, 5, 20000000) };
        if (second)
            enemies.push_back(MakeEnemy(other, 244890, UnitKind::Priority, 6, 20000000));
        Dealer tank = MakeDealer(9, false, 80000.0f, { caller });
        tank.Role = MemberRole::Tank;
        tank.Tanking = caller;
        tank.Reaches.push_back({ totem, tankYd, tankYd <= 0.0f, -1.0f, tankYd });
        Snapshot snapshot = Fight(enemies, { MakeDealer(1, false, 150000.0f, { caller, totem }), tank });
        Party& party = snapshot.Parties.front();
        party.Trash = true;
        party.HasPriority = true;
        party.Priority = caller;
        party.Fighting = uint32(enemies.size());
        f.PlanAndCommit(snapshot);
        Order const* const open = f.OpenOf(Guid(9));
        return open && open->Target == totem;
    };
    CHECK(planned(0.0f, false));
    CHECK(planned(8.0f, false));
    CHECK_FALSE(planned(30.0f, false));     // too far from the enemy it holds
    CHECK_FALSE(planned(0.0f, true));       // two others: it keeps them
}

TEST_CASE("Target planner: a burning creature whose melee places are covered is left to a ranged dealer", "[bottarget]")
{
    Config const config;
    std::vector<Burner> const burners = { MakeBurner(0.0f, 20.0f), MakeBurner(20.0f, 0.0f) };
    CHECK(ShareBurners(burners, { MakeHand({ -1.0f, 1.0f }), MakeHand({ 1.0f, 0.5f }) }, config) == std::vector<int>{ 1, 0 });
}

TEST_CASE("Target planner: a member strikes a burning creature on instead of a heal that saves nobody", "[bottarget]")
{
    STATIC_REQUIRE(StrikesOn(45.0f, 12.0f, 20.0f, 2.0f, 6.0f, 0.0f));         // it outlives the next strike
    STATIC_REQUIRE_FALSE(StrikesOn(15.0f, 12.0f, 20.0f, 2.0f, 6.0f, 0.0f));   // the heal has it outlive the strike
    STATIC_REQUIRE(StrikesOn(15.0f, 12.0f, 20.0f, 2.0f, 1.0f, 0.0f));         // the creature is dead before
    STATIC_REQUIRE(StrikesOn(5.0f, 12.0f, 20.0f, 2.0f, 6.0f, 0.0f));    // the heal does not suffice
    // What else lands counts with the strike, and the creature's death does not stop it.
    STATIC_REQUIRE_FALSE(StrikesOn(45.0f, 12.0f, 20.0f, 2.0f, 6.0f, 30.0f));
    STATIC_REQUIRE_FALSE(StrikesOn(35.0f, 12.0f, 20.0f, 2.0f, 1.0f, 40.0f));
    STATIC_REQUIRE(StrikesOn(35.0f, 12.0f, 20.0f, 2.0f, 1.0f, 30.0f));
}

TEST_CASE("Target planner: no guard goes to a caster out of the healer's reach", "[bottarget]")
{
    ObjectGuid const Tender = Guid(820);
    std::vector<Dealer> dealers{ MakeDealer(1, false, 100.0f, { Tender }, 20.0f), MakeDealer(2, false, 100.0f, { Tender }, 30.0f) };
    dealers[0].Kicks = true;
    dealers[1].Kicks = true;
    dealers[0].Reaches[0].BeyondHealer = true;
    Snapshot snapshot = Fight({ MakeEnemy(Tender, 241814, UnitKind::Guard, 0, 400000) }, dealers);
    snapshot.Parties[0].Encounter = 0;
    snapshot.Parties[0].Trash = true;
    Fixture f;
    std::vector<Order> const plan = f.PlanAndCommit(snapshot);
    REQUIRE(plan.size() == 1);
    CHECK(plan[0].Bot == Guid(2));
    dealers[1].Reaches[0].BeyondHealer = true;
    Snapshot none = Fight({ MakeEnemy(Tender, 241814, UnitKind::Guard, 0, 400000) }, dealers);
    none.Parties[0].Encounter = 0;
    none.Parties[0].Trash = true;
    Fixture g;
    CHECK(g.PlanAndCommit(none).empty());
}
