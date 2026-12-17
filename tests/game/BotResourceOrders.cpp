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
#include "BotResourcePlanner.h"

namespace
{
    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    using BotOrder::MemberRole;
    using BotOrder::OrderState;
    using BotOrder::Reason;

    ObjectGuid const Raid = Guid(900);
    ObjectGuid const Tank = Guid(1);
    ObjectGuid const Healer = Guid(2);
    ObjectGuid const DpsA = Guid(3);
    ObjectGuid const DruidDps = Guid(10);
    ObjectGuid const DruidHealer = Guid(11);
    ObjectGuid const DkTank = Guid(12);
    ObjectGuid const Boss = Guid(500);
    constexpr uint32 Now = 100000;
    constexpr uint32 Rebirth = 20484;
    constexpr uint32 RaiseAlly = 61999;

    struct ResFixture
    {
        BotOrder::Board Orders;
        BotBattleResPlan::State State;
        BotBattleResPlan::Lane Lane{ Orders, State };
        BotBattleResPlan::Config Config;
    };

    BotBattleResPlan::Agent Raiser(ObjectGuid guid, char const* name, MemberRole role, uint32 spell, std::vector<ObjectGuid> reach)
    {
        BotBattleResPlan::Agent agent;
        agent.Bot = guid;
        agent.Name = name;
        agent.Party = Raid;
        agent.Role = role;
        agent.Spell = spell;
        agent.InReach = std::move(reach);
        return agent;
    }

    BotBattleResPlan::Dead Corpse(ObjectGuid guid, char const* name, MemberRole role, uint32 diedMs)
    {
        BotBattleResPlan::Dead dead;
        dead.Guid = guid;
        dead.Name = name;
        dead.Party = Raid;
        dead.Role = role;
        dead.DiedMs = diedMs;
        return dead;
    }

    BotBattleResPlan::Snapshot ResSnapshot(uint32 now, uint32 charges)
    {
        BotBattleResPlan::Snapshot snapshot;
        snapshot.NowMs = now;
        snapshot.Encounter = true;
        snapshot.Charges = charges;
        snapshot.Parties = { Raid };
        snapshot.Agents = {
            Raiser(DruidDps, "Balance", MemberRole::Damage, Rebirth, { Tank, Healer, DpsA }),
            Raiser(DruidHealer, "Resto", MemberRole::Healer, Rebirth, { Tank, Healer, DpsA }),
            Raiser(DkTank, "Blood", MemberRole::Tank, RaiseAlly, { Tank, Healer, DpsA }),
        };
        return snapshot;
    }

    std::vector<BotBattleResPlan::Order> Plan(ResFixture& f, BotBattleResPlan::Snapshot const& snapshot)
    {
        f.Lane.Sweep(snapshot, f.Config);
        std::vector<BotBattleResPlan::Held> held;
        std::vector<BotBattleResPlan::Order> orders = BotBattleResPlan::PlanBattleRes(snapshot, f.Lane, f.Config, held);
        std::vector<BotBattleResPlan::Order> copy = orders;
        f.Lane.Commit(snapshot, std::move(orders));
        return copy;
    }
}

TEST_CASE("Battle res orders: tank and healer before a damage dealer, within the charges", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    snapshot.Dead = { Corpse(DpsA, "Dps", MemberRole::Damage, Now - 5000), Corpse(Healer, "Heal", MemberRole::Healer, Now - 1000),
        Corpse(Tank, "Tank", MemberRole::Tank, Now - 500) };

    std::vector<BotBattleResPlan::Order> orders = Plan(f, snapshot);
    REQUIRE(orders.size() == 1);                // one charge: one order
    CHECK(orders[0].Target == Tank);            // the tank first, though it died last
    CHECK(orders[0].Bot == DruidDps);           // a damage dealer raises, the healer keeps healing
    CHECK(orders[0].Res.Charges == 1);

    // The order holds the charge: the next plan gives no second order.
    snapshot.NowMs = Now + 200;
    CHECK(Plan(f, snapshot).empty());

    // Two charges (one regained): the healer is next, by the next raiser in rank.
    snapshot.NowMs = Now + 400;
    snapshot.Charges = 2;
    orders = Plan(f, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Target == Healer);
    CHECK(orders[0].Bot == DruidHealer);
}

TEST_CASE("Battle res orders: a pending request holds a charge", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    BotBattleResPlan::Dead requested = Corpse(Healer, "Heal", MemberRole::Healer, Now - 1000);
    requested.Requested = true;
    snapshot.Dead = { requested, Corpse(DpsA, "Dps", MemberRole::Damage, Now - 500) };
    CHECK(Plan(f, snapshot).empty());
    CHECK(f.Lane.InFlight(snapshot) == 1);
}

TEST_CASE("Battle res orders: a corpse in a lasting hazard waits", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    BotBattleResPlan::Dead tank = Corpse(Tank, "Tank", MemberRole::Tank, Now - 500);
    tank.InHazard = true;
    snapshot.Dead = { tank, Corpse(DpsA, "Dps", MemberRole::Damage, Now - 5000) };
    f.Lane.Sweep(snapshot, f.Config);
    std::vector<BotBattleResPlan::Held> held;
    std::vector<BotBattleResPlan::Order> orders = BotBattleResPlan::PlanBattleRes(snapshot, f.Lane, f.Config, held);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Target == DpsA);
    REQUIRE(held.size() == 1);
    CHECK(held[0].Target == Tank);
    CHECK(held[0].Why == Reason::Hazard);
}

TEST_CASE("Battle res orders: ack, refusal and reassignment; fire and outcome", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    snapshot.Dead = { Corpse(Tank, "Tank", MemberRole::Tank, Now - 500) };
    REQUIRE(Plan(f, snapshot).size() == 1);
    uint64 const first = f.Orders.All().back().Id;

    // The raiser refuses (out of range): the next raiser is ordered, as a reassignment.
    CHECK(f.Orders.Ack(first, Reason::Range, Now + 100));
    snapshot.NowMs = Now + 200;
    std::vector<BotBattleResPlan::Order> orders = Plan(f, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Bot == DruidHealer);
    CHECK(orders[0].Attempt == 1);
    CHECK(orders[0].Replaces == first);
    uint64 const second = f.Orders.All().back().Id;

    // Accepted, cast, the target accepts: landed.
    CHECK(f.Orders.Ack(second, Reason::None, Now + 300));
    REQUIRE(f.Lane.AcceptedOrderOf(DruidHealer));
    CHECK(f.Lane.Fire(DruidHealer, "Resto", Raid, Tank, "Tank", Rebirth, Now + 400) == second);
    CHECK(f.Lane.Find(second)->State == OrderState::Fired);
    f.Lane.Outcome(DruidHealer, Tank, true, Now + 2400);
    CHECK(f.Lane.Find(second)->State == OrderState::Landed);
}

TEST_CASE("Battle res orders: an unacknowledged order is refused; the encounter's end cancels", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 2);
    snapshot.Dead = { Corpse(Tank, "Tank", MemberRole::Tank, Now - 500), Corpse(DpsA, "Dps", MemberRole::Damage, Now - 500) };
    REQUIRE(Plan(f, snapshot).size() == 2);
    uint64 const tankOrder = f.Orders.All()[0].Id;
    uint64 const dpsOrder = f.Orders.All()[1].Id;
    CHECK(f.Orders.Ack(dpsOrder, Reason::None, Now + 100));
    snapshot.NowMs = Now + 1000;
    snapshot.Encounter = false;
    snapshot.Parties.clear();
    f.Lane.Sweep(snapshot, f.Config);
    CHECK(f.Lane.Find(tankOrder)->State == OrderState::Refused);
    CHECK(f.Lane.Find(tankOrder)->Why == Reason::Unknown);
    CHECK(f.Lane.Find(dpsOrder)->State == OrderState::Cancelled);
    CHECK(f.Lane.Find(dpsOrder)->Why == Reason::WindowClosed);
}

TEST_CASE("Battle res orders: an own cast holds a charge until its outcome", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    snapshot.Dead = { Corpse(Tank, "Tank", MemberRole::Tank, Now - 500), Corpse(Healer, "Heal", MemberRole::Healer, Now - 500) };
    f.Lane.Fire(DruidDps, "Balance", Raid, Tank, "Tank", Rebirth, Now);
    CHECK(f.Lane.InFlight(snapshot) == 1);
    CHECK(Plan(f, snapshot).empty());
}

namespace
{
    constexpr uint32 IceBlock = 45438;
    constexpr uint32 Barrier = 235450;
    constexpr uint32 Venom = 1303196;
    ObjectGuid const Mage = Guid(20);

    struct DefFixture
    {
        BotOrder::Board Orders;
        BotDefensivePlan::State State;
        BotDefensivePlan::Lane Lane{ Orders, State };
        BotDefensivePlan::Config Config;
    };

    BotDefensivePlan::Snapshot DefSnapshot(uint32 now, uint32 landMs)
    {
        BotDefensivePlan::Snapshot snapshot;
        snapshot.NowMs = now;
        snapshot.Parties = { Raid };
        BotDefensivePlan::Member member;
        member.Guid = Mage;
        member.Name = "Mage";
        member.Party = Raid;
        member.HealthPct = 90.0f;
        member.Defensives = { { IceBlock, 0, 10000, 240000, 0 }, { Barrier, 0, 60000, 25000, 0 } };
        member.Hits = { { Boss, Venom, landMs, 4.0f } };
        snapshot.Members.push_back(member);
        return snapshot;
    }

    std::vector<BotDefensivePlan::Order> PlanDef(DefFixture& f, BotDefensivePlan::Snapshot const& snapshot)
    {
        f.Lane.Sweep(snapshot, f.Config);
        std::vector<BotDefensivePlan::Order> orders = BotDefensivePlan::PlanDefensives(snapshot, f.Lane, f.Config);
        std::vector<BotDefensivePlan::Order> copy = orders;
        f.Lane.Commit(snapshot, std::move(orders));
        return copy;
    }
}

TEST_CASE("Defensive orders: the member's own defensive timed to the hit, the shortest recovery first", "[botdefensive]")
{
    DefFixture f;
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 4000);
    std::vector<BotDefensivePlan::Order> orders = PlanDef(f, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Bot == Mage);
    CHECK(orders[0].Spell == Barrier);          // 25 s before Ice Block's 4 min
    CHECK(orders[0].Defense.FireAtMs == Now + 4000 - f.Config.LeadMs);
    CHECK(orders[0].Defense.DeadlineMs == Now + 4000);
    uint64 const id = f.Orders.All().back().Id;
    CHECK(f.Lane.Holds(Mage, Now));             // the self_deadly rows wait for it

    // A later prediction of the same hit is the same need: no second order, the fire time follows it.
    snapshot = DefSnapshot(Now + 200, Now + 4500);
    CHECK(PlanDef(f, snapshot).empty());
    CHECK(f.Lane.Find(id)->Defense.FireAtMs == Now + 4500 - f.Config.LeadMs);

    // Accepted, fired with its aura standing: landed.
    CHECK(f.Orders.Ack(id, Reason::None, Now + 300));
    CHECK(f.Lane.AcceptedOrderOf(Mage));
    CHECK(f.Lane.Fire(Mage, "Mage", Raid, Barrier, true, Now + 3000) == id);
    CHECK(f.Lane.Find(id)->State == OrderState::Landed);
    CHECK(f.Lane.Holds(Mage, Now + 4000));
    CHECK(!f.Lane.Holds(Mage, Now + 6000));
}

TEST_CASE("Defensive orders: an external covering the hit gets no order; one arriving cancels the unfired order", "[botdefensive]")
{
    DefFixture f;
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 4000);
    snapshot.Members[0].CoveredUntilMs = Now + 8000;
    CHECK(PlanDef(f, snapshot).empty());

    DefFixture g;
    snapshot = DefSnapshot(Now, Now + 4000);
    REQUIRE(PlanDef(g, snapshot).size() == 1);
    uint64 const id = g.Orders.All().back().Id;
    CHECK(g.Orders.Ack(id, Reason::None, Now + 100));
    snapshot = DefSnapshot(Now + 300, Now + 4000);
    snapshot.Members[0].CoveredUntilMs = Now + 8000;
    PlanDef(g, snapshot);
    CHECK(g.Lane.Find(id)->State == OrderState::Cancelled);
    CHECK(g.Lane.Find(id)->Why == Reason::Covered);
    CHECK(!g.Lane.Holds(Mage, Now + 400));     // the rows answer again
}

TEST_CASE("Defensive orders: a refusal goes to the next defensive; none ready leaves the rows", "[botdefensive]")
{
    DefFixture f;
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 4000);
    REQUIRE(PlanDef(f, snapshot).size() == 1);
    uint64 const id = f.Orders.All().back().Id;
    CHECK(f.Orders.Ack(id, Reason::Cooldown, Now + 100));
    snapshot = DefSnapshot(Now + 200, Now + 4000);
    std::vector<BotDefensivePlan::Order> orders = PlanDef(f, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == IceBlock);
    CHECK(orders[0].Replaces == id);
    CHECK(orders[0].Attempt == 1);

    DefFixture g;
    snapshot = DefSnapshot(Now, Now + 4000);
    snapshot.Members[0].Defensives = { { IceBlock, 30000, 10000, 240000, 0 } };
    CHECK(PlanDef(g, snapshot).empty());
    REQUIRE(g.Lane.Needs().size() == 1);
    CHECK(g.Lane.Needs()[0].NoDefensive);
    CHECK(!g.Lane.Holds(Mage, Now));
}

TEST_CASE("Defensive orders: an unfired order past its hit expires; the hit's lowest health is watched", "[botdefensive]")
{
    DefFixture f;
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 2000);
    REQUIRE(PlanDef(f, snapshot).size() == 1);
    uint64 const id = f.Orders.All().back().Id;
    CHECK(f.Orders.Ack(id, Reason::None, Now + 100));
    snapshot = DefSnapshot(Now + 2100, Now + 2000);
    snapshot.Members[0].Hits.clear();
    snapshot.Members[0].HealthPct = 35.0f;
    PlanDef(f, snapshot);
    snapshot.NowMs = Now + 2400;
    PlanDef(f, snapshot);
    CHECK(f.Lane.Find(id)->State == OrderState::Expired);
    CHECK(f.Lane.Find(id)->Why == Reason::Deadline);
    REQUIRE(f.Lane.Needs().size() == 1);
    CHECK(f.Lane.Needs()[0].LowestPct == Catch::Approx(35.0f));
}
