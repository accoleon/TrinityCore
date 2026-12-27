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
#include "BotCooldownPlanner.h"
#include "BotResourcePlanner.h"
#include <map>
#include <set>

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

    BotBattleResPlan::Dead MakeDead(ObjectGuid guid, char const* name, MemberRole role, uint32 diedMs)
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
    snapshot.Dead = { MakeDead(DpsA, "Dps", MemberRole::Damage, Now - 5000), MakeDead(Healer, "Heal", MemberRole::Healer, Now - 1000),
        MakeDead(Tank, "Tank", MemberRole::Tank, Now - 500) };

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
    BotBattleResPlan::Dead requested = MakeDead(Healer, "Heal", MemberRole::Healer, Now - 1000);
    requested.Requested = true;
    snapshot.Dead = { requested, MakeDead(DpsA, "Dps", MemberRole::Damage, Now - 500) };
    CHECK(Plan(f, snapshot).empty());
    CHECK(f.Lane.InFlight(snapshot) == 1);
}

TEST_CASE("Battle res orders: a raiser in a lasting hazard waits, and keeps the order it has", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    snapshot.Agents = { Raiser(DkTank, "Blood", MemberRole::Tank, RaiseAlly, { Healer }) };
    snapshot.Agents[0].InHazard = true;
    snapshot.Dead = { MakeDead(Healer, "Heal", MemberRole::Healer, Now - 500) };
    f.Lane.Sweep(snapshot, f.Config);
    std::vector<BotBattleResPlan::Held> held;
    CHECK(BotBattleResPlan::PlanBattleRes(snapshot, f.Lane, f.Config, held).empty());
    REQUIRE(held.size() == 1);
    CHECK(held[0].Target == Healer);
    CHECK(held[0].Why == Reason::Hazard);

    // Out of it the raiser is ordered, and a step back into it takes nothing back.
    snapshot.NowMs = Now + 200;
    snapshot.Agents[0].InHazard = false;
    REQUIRE(Plan(f, snapshot).size() == 1);
    uint64 const order = f.Orders.All().back().Id;
    snapshot.NowMs = Now + 400;
    snapshot.Agents[0].InHazard = true;
    CHECK(Plan(f, snapshot).empty());
    CHECK(f.Orders.All().back().Id == order);
    CHECK(BotOrder::IsOpen(f.Orders.All().back().State));

    // Another raiser that stands clear is asked instead.
    ResFixture other;
    snapshot.Agents.push_back(Raiser(DruidDps, "Balance", MemberRole::Damage, Rebirth, { Healer }));
    std::vector<BotBattleResPlan::Order> const orders = Plan(other, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Bot == DruidDps);
}

TEST_CASE("Battle res orders: ack, refusal and reassignment; fire and outcome", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    snapshot.Dead = { MakeDead(Tank, "Tank", MemberRole::Tank, Now - 500) };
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
    snapshot.Dead = { MakeDead(Tank, "Tank", MemberRole::Tank, Now - 500), MakeDead(DpsA, "Dps", MemberRole::Damage, Now - 500) };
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
    snapshot.Dead = { MakeDead(Tank, "Tank", MemberRole::Tank, Now - 500), MakeDead(Healer, "Heal", MemberRole::Healer, Now - 500) };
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
    CHECK(f.Lane.Fire(Mage, "Mage", Raid, Barrier, true, Now + 3000, {}) == id);
    CHECK(f.Lane.Find(id)->State == OrderState::Landed);
    CHECK(f.Lane.Holds(Mage, Now + 4000));
    CHECK(!f.Lane.Holds(Mage, Now + 6000));
}

TEST_CASE("Defensive orders: another defensive closes an order only when the hit no longer kills under it", "[botdefensive]")
{
    using Cast = BotDefensivePlan::Lane::Protection;
    constexpr uint32 DarkPact = 108416;
    auto const accepted = [](DefFixture& f, float projectedPct)
    {
        BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 4000);
        snapshot.Members[0].Hits[0].ProjectedPct = projectedPct;
        REQUIRE(PlanDef(f, snapshot).size() == 1);
        uint64 const id = f.Orders.All().back().Id;
        REQUIRE(f.Orders.Ack(id, Reason::None, Now + 10));
        return id;
    };
    // It takes 40 percent off a hit that leaves the member at -63: the order stays and its own spell closes it.
    DefFixture deadly;
    uint64 const open = accepted(deadly, -63.0f);
    CHECK(deadly.Lane.Fire(Mage, "Mage", Raid, DarkPact, true, Now + 3000, Cast{ 80.0f, 40.0f, 0.2f, 10.0f }) != open);
    REQUIRE(deadly.Lane.AcceptedOrderOf(Mage));
    CHECK(deadly.Lane.AcceptedOrderOf(Mage)->Id == open);
    CHECK(deadly.Lane.Fire(Mage, "Mage", Raid, Barrier, true, Now + 3050, Cast{ 80.0f, 0.0f, 0.0f, 10.0f }) == open);
    // The same one off a hit that leaves -20 keeps the member above the floor.
    DefFixture answered;
    uint64 const closed = accepted(answered, -20.0f);
    CHECK(answered.Lane.Fire(Mage, "Mage", Raid, DarkPact, true, Now + 3000, Cast{ 80.0f, 40.0f, 0.2f, 10.0f }) == closed);
    CHECK_FALSE(answered.Lane.AcceptedOrderOf(Mage));
    // An immunity answers any hit, one that takes nothing off it none.
    DefFixture immune;
    uint64 const whole = accepted(immune, -300.0f);
    CHECK(immune.Lane.Fire(Mage, "Mage", Raid, 642, true, Now + 2900, Cast{ 80.0f, 0.0f, 0.0f, 10.0f }) != whole);
    CHECK(immune.Lane.Fire(Mage, "Mage", Raid, 642, true, Now + 3000, Cast{ 80.0f, 0.0f, 1.0f, 10.0f }) == whole);
    // The hit is weighed by its last prediction when that is the worse one.
    DefFixture worse;
    uint64 const later = accepted(worse, -20.0f);
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now + 500, Now + 4000);
    snapshot.Members[0].Hits[0].ProjectedPct = -90.0f;
    worse.Lane.Sweep(snapshot, worse.Config);
    CHECK(worse.Lane.Fire(Mage, "Mage", Raid, DarkPact, true, Now + 3000, Cast{ 80.0f, 40.0f, 0.2f, 10.0f }) != later);

    CHECK(BotDefensivePlan::TakenOff(80.0f, -20.0f, 0.0f, 0.3f) == Catch::Approx(30.0f));
    CHECK(BotDefensivePlan::TakenOff(80.0f, -20.0f, 45.0f, 0.3f) == Catch::Approx(45.0f));
}

TEST_CASE("Defensive orders: no cast holds the member at the last moment its defensive can go out", "[botdefensive]")
{
    using BotDefensivePlan::HoldsOrder;
    CHECK(HoldsOrder(Now + 2000, Now, 1500, 0, 600));       // free again 500 ms before the hit
    CHECK_FALSE(HoldsOrder(Now + 2100, Now, 1500, 0, 600));
    CHECK(HoldsOrder(Now + 2100, Now, 1500, 2000, 600));    // its cast outlasts the global cooldown
    CHECK_FALSE(HoldsOrder(Now + 300, Now, 0, 0, 600));     // what holds nothing goes out beside it
    CHECK_FALSE(HoldsOrder(Now, Now, 1500, 0, 600));        // the hit has landed
}

TEST_CASE("Defensive orders: where the worth is known it decides, and the value rule's own hit takes its defensive or none", "[botdefensive]")
{
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 4000);
    snapshot.Members[0].Hits[0].ProjectedPct = -40.0f;
    snapshot.Members[0].Defensives[0].WorthPct = 90.0f;
    snapshot.Members[0].Defensives[0].BarPct = 60.0f;
    snapshot.Members[0].Defensives[1].WorthPct = 20.0f;
    snapshot.Members[0].Defensives[1].BarPct = 20.0f;
    DefFixture f;
    std::vector<BotDefensivePlan::Order> orders = PlanDef(f, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == IceBlock);         // the barrier back in 25 s does not save the member

    snapshot = DefSnapshot(Now, Now + 1500);
    snapshot.Members[0].Hits = { { Mage, Barrier, Now + 1500, 20.0f, Barrier } };
    DefFixture worth;
    orders = PlanDef(worth, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == Barrier);
    CHECK(orders[0].Defense.FireAtMs == Now);
    CHECK(worth.Orders.Ack(worth.Orders.All().back().Id, Reason::Cooldown, Now + 100));
    snapshot.NowMs = Now + 200;
    CHECK(PlanDef(worth, snapshot).empty());    // refused: no other in its place
}

TEST_CASE("Defensive orders: another defensive goes beside the one that stands when the hit kills through it", "[botdefensive]")
{
    for (bool const through : { false, true })
    {
        BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 1500);
        snapshot.Members[0].Defensives[0].StandsUntilMs = Now + 6000;
        snapshot.Members[0].Hits = { { Mage, Barrier, Now + 1500, -40.0f, Barrier, false, 0, through } };
        DefFixture f;
        std::vector<BotDefensivePlan::Order> const orders = PlanDef(f, snapshot);
        REQUIRE(orders.size() == (through ? 1u : 0u));
        if (through)
            CHECK(orders[0].Spell == Barrier);
    }
}

TEST_CASE("Defensive orders: a member that a prison holds before the hit fires its defensive ahead of the prison", "[botdefensive]")
{
    DefFixture f;
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 10000);
    snapshot.Members[0].PrisonMs = Now + 1800;
    std::vector<BotDefensivePlan::Order> const orders = PlanDef(f, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == Barrier);
    CHECK(orders[0].Defense.FireAtMs == Now + 1800 - BotDefensivePlan::PRISON_LEAD_MS);

    using BotDefensivePlan::FireBeforePrison;
    CHECK(FireBeforePrison(Now + 8500, Now + 10000, 0, 8000, Now) == Now + 8500);               // no prison
    CHECK(FireBeforePrison(Now + 8500, Now + 10000, Now + 11000, 8000, Now) == Now + 8500);     // it lands after the hit
    CHECK(FireBeforePrison(Now + 8500, Now + 10000, Now + 500, 16000, Now) == Now);
    CHECK_FALSE(FireBeforePrison(Now + 8500, Now + 10000, Now + 1500, 8000, Now));              // over before the hit
}

TEST_CASE("Defensive orders: a defensive kept for a later window answers a hit that kills without it", "[botdefensive]")
{
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 4000);
    snapshot.Members[0].Defensives = { { Barrier, 0, 60000, 25000, 0 } };
    BotDefensivePlan::FightUse use;
    use.Spell = Barrier;
    use.StartMs = use.AtMs = Now + 12000;
    use.RecoveryMs = 25000;
    snapshot.Members[0].Fight = { use };
    DefFixture kept;
    CHECK(PlanDef(kept, snapshot).empty());
    snapshot.Members[0].Hits[0].ProjectedPct = -9.0f;
    DefFixture killed;
    CHECK(PlanDef(killed, snapshot).size() == 1);
}

TEST_CASE("Defensive orders: a tank's short mitigation answers a heavy hit it stands over or is ready for", "[botdefensive]")
{
    using BotDefensivePlan::AnsweredByShort;
    uint32 const land = Now + 5000;
    CHECK(AnsweredByShort({ { Barrier, 20000, 8000, 25000, Now + 6000 } }, land, Now, 1500));
    CHECK_FALSE(AnsweredByShort({ { Barrier, 20000, 8000, 25000, Now + 4000 } }, land, Now, 1500));
    CHECK(AnsweredByShort({ { Barrier, 0, 8000, 25000, 0 } }, land, Now, 1500));
    CHECK(AnsweredByShort({ { Barrier, 3000, 8000, 25000, 0 } }, land, Now, 1500));
    CHECK_FALSE(AnsweredByShort({ { Barrier, 4000, 8000, 25000, 0 } }, land, Now, 1500));
    CHECK_FALSE(AnsweredByShort({ { Barrier, 0, 8000, 25000, 0 } }, Now + 1000, Now, 1500));
    CHECK_FALSE(AnsweredByShort({}, land, Now, 1500));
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

namespace
{
    struct LustFixture
    {
        BotOrder::Board Orders;
        BotLustPlan::State State;
        BotLustPlan::Lane Lane{ Orders, State };
        BotLustPlan::Config Config;
    };

    constexpr uint32 Pull = 50000;
    constexpr uint32 Bloodlust = 2825;
    constexpr uint32 TimeWarp = 80353;

    BotLustPlan::Party LustParty(bool engaged, ObjectGuid bot, uint32 spell)
    {
        BotLustPlan::Party party;
        party.Guid = Raid;
        party.Boss = Boss;
        party.BossEntry = 259927;
        party.Engaged = engaged;
        party.PullMs = engaged ? Pull : 0;
        party.EntryId = 40;
        party.EntryAtMs = 3000;
        party.EntryEndMs = 13000;
        party.Bot = bot;
        party.BotName = "B" + std::to_string(bot.GetCounter());
        party.Spell = spell;
        party.Candidates = 2;
        return party;
    }

    BotLustPlan::Snapshot LustSnapshot(uint32 now, BotLustPlan::Party party)
    {
        BotLustPlan::Snapshot snapshot;
        snapshot.NowMs = now;
        snapshot.Parties.push_back(std::move(party));
        return snapshot;
    }

    std::vector<BotOrder::Order> PlanL(LustFixture& f, BotLustPlan::Snapshot const& snapshot)
    {
        f.Lane.Sweep(snapshot, f.Config);
        std::vector<BotOrder::Order> orders = BotLustPlan::PlanLust(snapshot, f.Lane);
        f.Lane.Commit(orders);
        return orders;
    }
}

TEST_CASE("Lust orders: a keystone trash pull's lust is due when its schedule answers", "[botlust]")
{
    LustFixture f;
    BotLustPlan::KeystonePull pull;
    pull.PullMs = Pull;
    CHECK_FALSE(pull.Over(60000, 10000));
    pull.Victim = Boss;
    pull.QualifiedMs = 20000;
    BotLustPlan::Party party = LustParty(true, Healer, Bloodlust);
    party.EntryAtMs = pull.AtMs();
    party.EntryEndMs = pull.EndMs(10000);
    std::vector<BotOrder::Order> const orders = PlanL(f, LustSnapshot(Pull + 20000, party));
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Lust.FireAtMs == Pull + 20000);
    CHECK(orders[0].Lust.DeadlineMs == Pull + 30000);
    CHECK_FALSE(pull.Over(30000, 10000));
    CHECK(pull.Over(30001, 10000));
}

TEST_CASE("Lust orders: a refusal that passes is asked again while the window is open, a cast is not", "[botlust]")
{
    // The plan's moment is 3 s after the pull, its window ends at 13 s.
    for (Reason const why : { Reason::Silenced, Reason::Range, Reason::Stunned })
    {
        LustFixture f;
        REQUIRE(PlanL(f, LustSnapshot(Pull + 3000, LustParty(true, Healer, Bloodlust))).size() == 1);
        uint64 const first = f.Orders.All().back().Id;
        REQUIRE(f.Orders.Ack(first, why, Pull + 3010));
        REQUIRE(f.Lane.Find(first)->State == OrderState::Refused);
        CHECK(PlanL(f, LustSnapshot(Pull + 3200, LustParty(true, Healer, Bloodlust))).empty());
        std::vector<BotOrder::Order> const again = PlanL(f, LustSnapshot(Pull + 3600, LustParty(true, Healer, Bloodlust)));
        REQUIRE(again.size() == 1);
        CHECK(again[0].Bot == Healer);
        CHECK(again[0].Replaces == first);
        CHECK(again[0].Lust.DeadlineMs == Pull + 13000);
        // Accepted, then refused as it is cast: asked again too.
        uint64 const second = f.Orders.All().back().Id;
        REQUIRE(f.Orders.Ack(second, Reason::None, Pull + 3610));
        BotOrder::Order& open = *f.Orders.Find(second);
        f.Orders.SetState(open, OrderState::Refused, why, Pull + 4000);
        REQUIRE(PlanL(f, LustSnapshot(Pull + 4600, LustParty(true, Healer, Bloodlust))).size() == 1);
        uint64 const third = f.Orders.All().back().Id;
        REQUIRE(f.Orders.Ack(third, Reason::None, Pull + 4610));
        CHECK(f.Lane.Fire(Healer, Bloodlust, Pull + 4700) == third);
        // What was cast is not ordered twice, whatever became of it, nor is anything once the window is over.
        CHECK(PlanL(f, LustSnapshot(Pull + 9000, LustParty(true, Healer, Bloodlust))).empty());
    }
    LustFixture f;
    REQUIRE(PlanL(f, LustSnapshot(Pull + 3000, LustParty(true, Healer, Bloodlust))).size() == 1);
    REQUIRE(f.Orders.Ack(f.Orders.All().back().Id, Reason::Silenced, Pull + 3010));
    CHECK(PlanL(f, LustSnapshot(Pull + 13001, LustParty(true, Healer, Bloodlust))).empty());
}

TEST_CASE("Lust orders: one order at the pull for the plan's member, fired at the moment and landed by the aura", "[botlust]")
{
    LustFixture f;
    // Before the pull: no order.
    CHECK(PlanL(f, LustSnapshot(Pull - 1000, LustParty(false, Healer, Bloodlust))).empty());

    std::vector<BotOrder::Order> orders = PlanL(f, LustSnapshot(Pull + 200, LustParty(true, Healer, Bloodlust)));
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Bot == Healer);
    CHECK(orders[0].Lust.FireAtMs == Pull + 3000);
    CHECK(orders[0].Lust.DeadlineMs == Pull + 13000);
    CHECK(orders[0].Target == Boss);
    uint64 const id = f.Orders.All().back().Id;
    // One open order: nothing more.
    CHECK(PlanL(f, LustSnapshot(Pull + 400, LustParty(true, Healer, Bloodlust))).empty());
    CHECK(f.Orders.Ack(id, Reason::None, Pull + 450));
    CHECK(f.Lane.Find(id)->State == OrderState::Accepted);

    CHECK(f.Lane.Fire(Healer, Bloodlust, Pull + 3050) == id);
    CHECK(f.Lane.Find(id)->State == OrderState::Fired);
    BotLustPlan::Party spent = LustParty(true, Healer, Bloodlust);
    spent.Spent = true;
    spent.SpentBy = Healer;
    spent.SpentSpell = Bloodlust;
    spent.Buffed = 25;
    CHECK(PlanL(f, LustSnapshot(Pull + 3200, spent)).empty());
    CHECK(f.Lane.Find(id)->State == OrderState::Landed);
    CHECK(f.Lane.Find(id)->Lust.Buffed == 25);
    // The lust it fired is no `Own` record.
    CHECK(f.Orders.All().size() == 1);
}

TEST_CASE("Lust orders: a refusal waits for the re-plan's member, whose order replaces it", "[botlust]")
{
    LustFixture f;
    REQUIRE(PlanL(f, LustSnapshot(Pull + 200, LustParty(true, Healer, Bloodlust))).size() == 1);
    uint64 const id = f.Orders.All().back().Id;
    CHECK(f.Orders.Ack(id, Reason::Sated, Pull + 300));
    CHECK(f.Lane.Find(id)->State == OrderState::Refused);
    // The plan still names the refused member: no order to it again.
    CHECK(PlanL(f, LustSnapshot(Pull + 400, LustParty(true, Healer, Bloodlust))).empty());
    // The re-plan names the mage.
    std::vector<BotOrder::Order> orders = PlanL(f, LustSnapshot(Pull + 2300, LustParty(true, DpsA, TimeWarp)));
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Bot == DpsA);
    CHECK(orders[0].Spell == TimeWarp);
    CHECK(orders[0].Replaces == id);
    CHECK(orders[0].Attempt == 1);
}

TEST_CASE("Lust orders: ack timeout, deadline, the pull's end, and a lust no order fired", "[botlust]")
{
    LustFixture f;
    REQUIRE(PlanL(f, LustSnapshot(Pull + 200, LustParty(true, Healer, Bloodlust))).size() == 1);
    uint64 const first = f.Orders.All().back().Id;
    PlanL(f, LustSnapshot(Pull + 900, LustParty(true, Healer, Bloodlust)));
    CHECK(f.Lane.Find(first)->State == OrderState::Refused);
    CHECK(f.Lane.Find(first)->Why == Reason::Unknown);

    LustFixture g;
    REQUIRE(PlanL(g, LustSnapshot(Pull + 200, LustParty(true, Healer, Bloodlust))).size() == 1);
    uint64 const id = g.Orders.All().back().Id;
    CHECK(g.Orders.Ack(id, Reason::None, Pull + 300));
    PlanL(g, LustSnapshot(Pull + 13100, LustParty(true, Healer, Bloodlust)));
    CHECK(g.Lane.Find(id)->State == OrderState::Expired);
    CHECK(g.Lane.Find(id)->Why == Reason::Deadline);
    // Past the window: no new order.
    CHECK(PlanL(g, LustSnapshot(Pull + 13200, LustParty(true, DpsA, TimeWarp))).empty());
    // The rotation's own row cast it after the window: an `Own` record, once.
    BotLustPlan::Party spent = LustParty(true, DpsA, TimeWarp);
    spent.Spent = true;
    spent.SpentBy = DpsA;
    spent.SpentByName = "Mage";
    spent.SpentSpell = TimeWarp;
    spent.Buffed = 24;
    PlanL(g, LustSnapshot(Pull + 14000, spent));
    PlanL(g, LustSnapshot(Pull + 14200, spent));
    REQUIRE(g.Orders.All().size() == 2);
    BotOrder::Order const& own = g.Orders.All().back();
    CHECK(own.Why == Reason::Own);
    CHECK(own.State == OrderState::Landed);
    CHECK(own.Bot == DpsA);
    CHECK(own.Spell == TimeWarp);

    // A wipe ends the pull: the open order is cancelled.
    LustFixture h;
    REQUIRE(PlanL(h, LustSnapshot(Pull + 200, LustParty(true, Healer, Bloodlust))).size() == 1);
    uint64 const open = h.Orders.All().back().Id;
    PlanL(h, LustSnapshot(Pull + 1000, LustParty(false, Healer, Bloodlust)));
    CHECK(h.Lane.Find(open)->State == OrderState::Cancelled);
    CHECK(h.Lane.Find(open)->Why == Reason::WindowClosed);
}

namespace
{
    constexpr uint32 Short = 1;         // back 15 s after its use
    constexpr uint32 Middle = 2;        // 60 s
    constexpr uint32 Long = 3;          // 180 s

    std::vector<BotDefensivePlan::Defensive> OwnDefensives(uint32 shortReadyIn, uint32 middleReadyIn, uint32 longReadyIn)
    {
        return { { Short, shortReadyIn, 6000, 15000, 0 }, { Middle, middleReadyIn, 8000, 60000, 0 }, { Long, longReadyIn, 6000, 180000, 0 } };
    }

    BotDefensivePlan::HoldInput HoldAt(uint32 now, float health, bool danger)
    {
        BotDefensivePlan::HoldInput in;
        in.NowMs = now;
        in.Health = health;
        in.MaxHealth = 100.0f;
        in.HealPerSec = 10.0f;
        in.Danger = danger;
        return in;
    }
}

TEST_CASE("Fight plan: periodic damage alone does not spend a planned defensive, a hit to come or a member about to die does", "[botdefensive]")
{
    auto const keeps = [](float health, float lowest, bool loss, bool hit)
    {
        BotDefensivePlan::HoldInput in;
        in.NowMs = Now;
        in.Health = health;
        in.MaxHealth = 100.0f;
        in.PresentLowest = lowest;
        in.LossAhead = loss;
        in.HitAhead = hit;
        return BotDefensivePlan::KeepsPlanned(in);
    };
    CHECK(keeps(41.0f, 0.0f, true, false));         // a bleed that would take all of it, healed while it ticks
    CHECK_FALSE(keeps(25.0f, 0.0f, true, false));   // about to die of it
    CHECK(keeps(20.0f, 20.0f, false, false));       // low, with nothing on its way
    CHECK_FALSE(keeps(41.0f, 0.0f, true, true));    // a hit to come kills it
    CHECK(keeps(60.0f, 0.0f, true, true));          // above half its health a projected hit alone does not
    CHECK(keeps(41.0f, 30.0f, true, true));         // outlived
}

TEST_CASE("Fight plan: a cast that draws most of the members keeps a defensive of each", "[botdefensive]")
{
    CHECK(BotDefensivePlan::DrawnChance(3, 5) == Catch::Approx(0.6f));
    CHECK(BotDefensivePlan::DrawnChance(3, 2) == Catch::Approx(1.0f));
    CHECK(BotDefensivePlan::DrawnChance(3, 20) == Catch::Approx(0.0f));
    CHECK(BotDefensivePlan::DrawnChance(3, 0) == Catch::Approx(0.0f));

    // Marks 25 and 40 s apart, cooldowns of 42 s and 210 s: the short one is back for every other mark, the long one takes one of the others,
    // and neither is free for the hits on the whole party 11.5 s before a mark.
    std::vector<BotDefensivePlan::BurstWindow> marks;
    for (uint32 const atMs : { 9000, 34000, 74000, 99000, 139000, 164000, 204000, 229000 })
        marks.push_back({ Now + atMs, Now + atMs, BotDefensivePlan::DrawnChance(3, 5) });
    std::vector<BotDefensivePlan::Defensive> const own = { { Short, 0, 8000, 42000, 0, 0.2f }, { Long, 0, 8000, 210000, 0, 1.0f } };
    auto const uses = BotDefensivePlan::PlanFight(marks, own, Now, 2000);
    CHECK(std::count_if(uses.begin(), uses.end(), [](auto const& use) { return use.Spell == Short; }) == 4);
    CHECK(std::count_if(uses.begin(), uses.end(), [](auto const& use) { return use.Spell == Long; }) == 1);
    for (uint32 const hitMs : { 87000, 152000, 217000 })
    {
        std::vector<BotDefensivePlan::Defensive> ready = own;
        std::vector<BotDefensivePlan::FightUse> const left = BotDefensivePlan::PlanFight(marks, ready, Now + hitMs, 2000);
        CHECK(BotDefensivePlan::KeptForFight(Short, left, Now + hitMs, 2000));
    }

    // A shield on every member, 2 minutes of cooldown: it goes to the marks most members have nothing for, not to the hits on the whole party one
    // member of four has nothing for.
    std::vector<BotDefensivePlan::BurstWindow> open;
    for (uint32 const hitMs : { 87000, 152000, 217000 })
        open.push_back({ Now + hitMs, Now + hitMs + 2000, 0.25f });
    for (uint32 const atMs : { 34000, 99000, 164000, 229000 })
        open.push_back({ Now + atMs, Now + atMs, 0.75f * BotDefensivePlan::DrawnChance(3, 5) });
    std::vector<uint32> shielded;
    for (BotDefensivePlan::GuardUse const& use : BotDefensivePlan::PlanGuards(open, { { ObjectGuid::Create<HighGuid::Player>(1), { .Spell = 7, .RecoveryMs = 114500 } } }, Now, 2500))
        shielded.push_back(use.Use.StartMs - Now);
    std::sort(shielded.begin(), shielded.end());
    CHECK(shielded == std::vector<uint32>{ 99000, 229000 });

    // A mark every member is shielded at counts half: the long cooldown goes to one that is not.
    std::vector<BotDefensivePlan::BurstWindow> half = marks;
    half.back().Chance *= 0.5f;
    half[1].Chance *= 0.5f;
    std::vector<uint32> longAt;
    for (BotDefensivePlan::FightUse const& use : BotDefensivePlan::PlanFight(half, own, Now, 2000))
        if (use.Spell == Long)
            longAt.push_back(use.StartMs - Now);
    CHECK(longAt == std::vector<uint32>{ 164000 });
}

TEST_CASE("Fight plan: each defensive as often as the fight holds, the latest way to place it, one defensive a burst", "[botdefensive]")
{
    // Six bursts 40.1 s apart, 1 minute and 3 minutes of cooldown.
    std::vector<BotDefensivePlan::BurstWindow> bursts;
    for (uint32 turn = 0; turn < 6; ++turn)
        bursts.push_back({ Now + 30000 + turn * 40100, Now + 34400 + turn * 40100 });
    std::vector<BotDefensivePlan::Defensive> const both = { { Long, 0, 6000, 180000, 0 }, { Middle, 0, 8000, 60000, 0 } };
    auto const turnsOf = [&](std::vector<BotDefensivePlan::FightUse> const& uses, uint32 spell)
    {
        std::vector<uint32> turns;
        for (BotDefensivePlan::FightUse const& use : uses)
            if (use.Spell == spell)
                turns.push_back((use.StartMs - Now - 30000) / 40100 + 1);
        return turns;
    };
    auto const uses = BotDefensivePlan::PlanFight(bursts, both, Now, 2000);
    CHECK(turnsOf(uses, Middle) == std::vector<uint32>{ 2, 4, 6 });
    CHECK(turnsOf(uses, Long) == std::vector<uint32>{ 5 });
    CHECK(turnsOf(BotDefensivePlan::PlanFight(bursts, { { 9, 0, 12000, 120000, 0 } }, Now, 2000), 9) == std::vector<uint32>{ 3, 6 });

    // A burst the fight may not reach counts by its chance: it does not take a use from the ones before it, and gets one that is spare.
    std::vector<BotDefensivePlan::BurstWindow> unsure(bursts.begin(), bursts.begin() + 5);
    unsure.back().Chance = 0.4f;
    CHECK(turnsOf(BotDefensivePlan::PlanFight(unsure, { { Middle, 40000, 8000, 60000, 0 } }, Now, 2000), Middle) == std::vector<uint32>{ 2, 4 });
    unsure[2].Chance = 0.4f;
    unsure[3].Chance = 0.0f;
    CHECK(turnsOf(BotDefensivePlan::PlanFight(unsure, { { Middle, 0, 8000, 60000, 0 } }, Now, 2000), Middle) == std::vector<uint32>{ 1, 3, 5 });

    // One that only avoids area damage or melee swings is no answer to a throw while another is ready: it gets what is left.
    std::vector<BotDefensivePlan::Defensive> mixed = { { 9, 0, 6000, 15000, 0 }, { Middle, 0, 8000, 60000, 0 } };
    mixed.front().SpellHits = false;
    CHECK(turnsOf(BotDefensivePlan::PlanFight(bursts, mixed, Now, 2000), Middle) == std::vector<uint32>{ 2, 4, 6 });
    CHECK(turnsOf(BotDefensivePlan::PlanFight(bursts, mixed, Now, 2000), 9) == std::vector<uint32>{ 1, 3, 5 });

    // One that is not back for a burst is not placed there.
    CHECK(turnsOf(BotDefensivePlan::PlanFight(bursts, { { Middle, 100000, 8000, 60000, 0 } }, Now, 2000), Middle) == std::vector<uint32>{ 4, 6 });

    // Kept while a cast now would leave it recovering at its next burst; free once that burst is due, or when it is back by then.
    CHECK(BotDefensivePlan::KeptForFight(Middle, uses, Now + 30000, 2000));
    CHECK(!BotDefensivePlan::KeptForFight(Middle, uses, Now + 68500, 2000));
    CHECK(!BotDefensivePlan::KeptForFight(Middle, uses, Now + 5000, 2000));
    CHECK(BotDefensivePlan::KeptForFight(Long, uses, Now + 30000, 2000));
    CHECK(!BotDefensivePlan::KeptForFight(Short, uses, Now + 30000, 2000));
    CHECK(BotDefensivePlan::PlanFight({}, both, Now, 2000).empty());
}

TEST_CASE("Tank hits: a hit whose cast started is kept until it lands, once", "[botdefensive]")
{
    ObjectGuid const tank = Guid(1);
    std::vector<BotDefensivePlan::TankHit> const before = { { tank, Now + 2000, 5, 77, Now - 500, 300.0f, true }, { tank, Now + 9000, 6, 78, Now + 7000, 300.0f, true },
        { tank, Now - 100, 7, 79, Now - 2600, 300.0f, true } };
    // The event left its timer: its next turn alone is pending, the started cast is kept. One that has not started was cancelled, one landed is gone.
    std::vector<BotDefensivePlan::TankHit> hits = { { tank, Now + 27000, 5, 77, Now + 24500, 300.0f, true } };
    BotDefensivePlan::KeepLandingHits(hits, before, Now, 5000);
    REQUIRE(hits.size() == 2);
    CHECK(hits[1].LandMs == Now + 2000);
    // An overdue event still pending is the same hit, landing later.
    std::vector<BotDefensivePlan::TankHit> overdue = { { tank, Now + 2500, 5, 77, Now, 300.0f, true } };
    BotDefensivePlan::KeepLandingHits(overdue, before, Now, 5000);
    CHECK(overdue.size() == 1);
}

TEST_CASE("Tank hits: the next one on the member of at least that damage", "[botdefensive]")
{
    std::vector<BotDefensivePlan::TankHit> const hits = { { Guid(1), Now + 20000, 5, 77, Now + 17500, 300.0f, true }, { Guid(1), Now + 4000, 6, 78, Now + 4000, 50.0f, true },
        { Guid(2), Now + 1000, 5, 79, Now, 300.0f, true }, { Guid(1), Now + 45000, 5, 77, Now + 42500, 300.0f, true }, { Guid(1), Now - 1, 5, 77, Now - 2500, 300.0f, true } };
    CHECK(BotDefensivePlan::NextTankHitMs(hits, Guid(1), 90.0f, Now) == 20000);
    CHECK(BotDefensivePlan::NextTankHitMs(hits, Guid(1), 40.0f, Now) == 4000);
    CHECK(BotDefensivePlan::NextTankHitMs(hits, Guid(1), 301.0f, Now) == -1);
    CHECK(BotDefensivePlan::NextTankHitMs({}, Guid(1), 1.0f, Now) == -1);
}

TEST_CASE("Defensive hold: a defensive that would not be back for the next heavy window is kept for it", "[botdefensive]")
{
    std::vector<BotDefensivePlan::DamageWindow> const windows = { { Now + 11000, Now + 21000, 150.0f, false } };
    auto const defensives = OwnDefensives(0, 0, 0);
    CHECK(BotDefensivePlan::HeldForWindow(Short, defensives, windows, HoldAt(Now, 60.0f, false)));
    CHECK(BotDefensivePlan::HeldForWindow(Long, defensives, windows, HoldAt(Now, 60.0f, false)));
    // Back in time: free now.
    std::vector<BotDefensivePlan::DamageWindow> const later = { { Now + 20000, Now + 30000, 150.0f, false } };
    CHECK(!BotDefensivePlan::HeldForWindow(Short, defensives, later, HoldAt(Now, 60.0f, false)));
    CHECK(BotDefensivePlan::HeldForWindow(Middle, defensives, later, HoldAt(Now, 60.0f, false)));
    // A window that leaves the member healthy holds nothing, nor does a fight with no window.
    std::vector<BotDefensivePlan::DamageWindow> const light = { { Now + 11000, Now + 21000, 20.0f, false } };
    CHECK(!BotDefensivePlan::HeldForWindow(Long, defensives, light, HoldAt(Now, 60.0f, false)));
    CHECK(!BotDefensivePlan::HeldForWindow(Long, defensives, {}, HoldAt(Now, 60.0f, true)));
}

TEST_CASE("Defensive hold: one defensive answers a window, the soonest back first", "[botdefensive]")
{
    // The first window runs, met at full health, and the next is 40 s ahead.
    std::vector<BotDefensivePlan::DamageWindow> const windows = { { Now - 1500, Now + 8500, 150.0f, true }, { Now + 40000, Now + 50000, 150.0f, false } };
    auto defensives = OwnDefensives(0, 0, 0);
    CHECK(!BotDefensivePlan::HeldForWindow(Short, defensives, windows, HoldAt(Now, 100.0f, true)));
    CHECK(BotDefensivePlan::HeldForWindow(Middle, defensives, windows, HoldAt(Now, 100.0f, true)));
    CHECK(BotDefensivePlan::HeldForWindow(Long, defensives, windows, HoldAt(Now, 100.0f, true)));
    // One stands: the others are kept, until the member would die now.
    defensives[0].ReadyInMs = 15000;
    defensives[0].StandsUntilMs = Now + 6000;
    CHECK(BotDefensivePlan::HeldForWindow(Middle, defensives, windows, HoldAt(Now, 30.0f, true)));
    CHECK(!BotDefensivePlan::HeldForWindow(Middle, defensives, windows, HoldAt(Now, 25.0f, true)));
    // The only one the member has is spent when it is in danger.
    std::vector<BotDefensivePlan::Defensive> const single = { { Long, 0, 6000, 180000, 0 } };
    CHECK(!BotDefensivePlan::HeldForWindow(Long, single, windows, HoldAt(Now, 100.0f, true)));
}

TEST_CASE("Defensive hold: in danger the last defensive is kept for a larger window the member lives to see", "[botdefensive]")
{
    // The short one recovers; a hit that takes 40 is on its way and the next window, 16 s ahead, takes 110.
    auto const defensives = OwnDefensives(9000, 20000, 0);
    std::vector<BotDefensivePlan::DamageWindow> windows = { { Now + 16000, Now + 26000, 110.0f, false } };
    BotDefensivePlan::HoldInput in = HoldAt(Now, 70.0f, true);
    in.PresentLowest = 30.0f;
    CHECK(BotDefensivePlan::HeldForWindow(Long, defensives, windows, in));
    // The damage on its way would kill it: spent now.
    in.PresentLowest = 20.0f;
    CHECK(!BotDefensivePlan::HeldForWindow(Long, defensives, windows, in));
    in.PresentLowest = 0.0f;
    CHECK(!BotDefensivePlan::HeldForWindow(Long, defensives, windows, in));
    // Back by the window: spent now.
    in.PresentLowest = 30.0f;
    windows[0] = { Now + 190000, Now + 200000, 110.0f, false };
    CHECK(!BotDefensivePlan::HeldForWindow(Long, defensives, windows, in));
    // The window takes no more than the damage on its way: spent now.
    in.HealPerSec = 0.0f;
    windows[0] = { Now + 16000, Now + 26000, 39.0f, false };
    CHECK(!BotDefensivePlan::HeldForWindow(Long, defensives, windows, in));
    // No later window: spent now.
    CHECK(!BotDefensivePlan::HeldForWindow(Long, defensives, {}, in));
}

TEST_CASE("Defensive hold: a window whose cast began is the current one, not the next", "[botdefensive]")
{
    std::vector<BotDefensivePlan::DamageWindow> const windows = { { Now - 1500, Now + 8500, 150.0f, false }, { Now + 40000, Now + 50000, 150.0f, false } };
    auto const defensives = OwnDefensives(9000, 20000, 0);
    CHECK(!BotDefensivePlan::HeldForWindow(Long, defensives, windows, HoldAt(Now, 100.0f, false)));
    // Once it ended, the next holds.
    CHECK(BotDefensivePlan::HeldForWindow(Long, defensives, windows, HoldAt(Now + 9000, 100.0f, false)));
}

TEST_CASE("Defensive orders: a hit with no defensive ready says so after it landed", "[botdefensive]")
{
    DefFixture f;
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 2000);
    snapshot.Members[0].Defensives = { { IceBlock, 30000, 10000, 240000, 0 } };
    CHECK(PlanDef(f, snapshot).empty());
    snapshot.NowMs = Now + 2500;
    snapshot.Members[0].Hits.clear();
    PlanDef(f, snapshot);
    REQUIRE(f.Lane.Needs().size() == 1);
    CHECK(f.Lane.Needs()[0].NoDefensive);
}

TEST_CASE("Defensive orders: one defensive a hit over a fight of repeated heavy hits", "[botdefensive]")
{
    struct Known { uint32 Spell; uint32 DurationMs; uint32 RecoveryMs; };
    // The orders of one member for hits at 10, 50, 91 and 131 s, each predicted from 6 s ahead, fired when due.
    auto const ordersOf = [](std::vector<Known> const& known)
    {
        DefFixture f;
        std::map<uint32, uint32> readyAt, standsUntil;
        std::vector<uint32> spells;
        for (uint32 const land : { Now + 10000, Now + 50000, Now + 91000, Now + 131000 })
        {
            uint32 spell = 0, orders = 0;
            for (uint32 now = land - 6000; now <= land + 3000; now += 100)
            {
                BotDefensivePlan::Snapshot snapshot = DefSnapshot(now, land);
                if (now >= land)
                    snapshot.Members[0].Hits.clear();
                snapshot.Members[0].Defensives.clear();
                for (Known const& one : known)
                    snapshot.Members[0].Defensives.push_back({ one.Spell, readyAt[one.Spell] > now ? readyAt[one.Spell] - now : 0,
                        one.DurationMs, one.RecoveryMs, standsUntil[one.Spell] > now ? standsUntil[one.Spell] : 0 });
                for (BotDefensivePlan::Order const& order : PlanDef(f, snapshot))
                {
                    spell = order.Spell;
                    ++orders;
                    f.Orders.Ack(f.Orders.All().back().Id, Reason::None, now);
                }
                if (BotDefensivePlan::Order const* const order = f.Lane.AcceptedOrderOf(Mage); order && now >= order->Defense.FireAtMs)
                    for (Known const& one : known)
                        if (one.Spell == order->Spell)
                        {
                            readyAt[one.Spell] = now + one.RecoveryMs;
                            standsUntil[one.Spell] = now + one.DurationMs;
                            f.Lane.Fire(Mage, "Mage", Raid, one.Spell, true, now, {});
                            break;
                        }
            }
            CHECK(orders <= 1);
            spells.push_back(spell);
        }
        return spells;
    };
    using Spells = std::vector<uint32>;
    CHECK(ordersOf({ { 22812, 8000, 60000 }, { 61336, 6000, 180000 } }) == Spells{ 22812, 61336, 22812, 0 });
    CHECK(ordersOf({ { 1966, 6000, 15000 }, { 31224, 5000, 120000 }, { 5277, 10000, 120000 } }) == Spells{ 1966, 1966, 1966, 1966 });
    CHECK(ordersOf({ { 118038, 8000, 120000 } }) == Spells{ 118038, 0, 0, 118038 });
    CHECK(ordersOf({ { 108271, 12000, 120000 } }) == Spells{ 108271, 0, 0, 108271 });
}

TEST_CASE("A ready defensive fires at its moment and after it, one still recovering does not", "[Bots]")
{
    CHECK(BotDefensivePlan::ReadyByFire(0, Now + 1500, Now));
    CHECK(BotDefensivePlan::ReadyByFire(0, Now, Now));
    CHECK(BotDefensivePlan::ReadyByFire(0, Now - 17, Now));
    CHECK(BotDefensivePlan::ReadyByFire(1500, Now + 1500, Now));
    CHECK_FALSE(BotDefensivePlan::ReadyByFire(1501, Now + 1500, Now));
    CHECK_FALSE(BotDefensivePlan::ReadyByFire(1, Now - 17, Now));
}

TEST_CASE("Fight plan: the party's raid damage windows come before the bursts", "[botdefensive]")
{
    // Seven raid damage windows and six bursts between them, 40.1 s apart; two minutes, one minute, and one that lowers no party-wide hit.
    std::vector<BotDefensivePlan::BurstWindow> raid, bursts;
    for (uint32 turn = 0; turn < 7; ++turn)
        raid.push_back({ Now + 9000 + turn * 40100, Now + 19000 + turn * 40100 });
    for (uint32 turn = 0; turn < 6; ++turn)
        bursts.push_back({ Now + 31700 + turn * 40100, Now + 36100 + turn * 40100 });
    std::vector<BotDefensivePlan::Defensive> const own = { { Long, 0, 8000, 120000, 0, 0.3f }, { Middle, 0, 8000, 60000, 0, 0.2f }, { Short, 0, 8000, 90000, 0, 0.0f } };
    auto const startsOf = [](std::vector<BotDefensivePlan::FightUse> const& uses, uint32 spell)
    {
        std::vector<uint32> starts;
        for (BotDefensivePlan::FightUse const& use : uses)
            if (use.Spell == spell)
                starts.push_back(use.StartMs - Now);
        return starts;
    };
    auto const uses = BotDefensivePlan::PlanFight(bursts, own, Now, 2000, raid);
    CHECK(startsOf(uses, Long) == std::vector<uint32>{ 9000, 129300, 249600 });
    // The last burst comes more than a minute after its last raid damage window.
    CHECK(startsOf(uses, Middle) == std::vector<uint32>{ 49100, 169400, 232200 });
    for (uint32 start : startsOf(uses, Short))
        CHECK((start - 31700) % 40100 == 0);
    CHECK_FALSE(startsOf(uses, Short).empty());

    // A member with a form for those windows: the one minute one on the first, the long one on the second and each time it is back, the
    // rest of the one minute one's uses on the bursts, once the first has landed too.
    auto const formed = BotDefensivePlan::PlanFight(bursts, own, Now, 2000, raid, true, Now + 9000);
    CHECK(startsOf(formed, Middle) == std::vector<uint32>{ 9000, 71800, 152000, 232200 });
    CHECK(startsOf(formed, Long) == std::vector<uint32>{ 49100, 169400 });
    std::vector<BotDefensivePlan::Defensive> later = own;
    later[1].ReadyInMs = 58500;
    for (BotDefensivePlan::FightUse const& use : BotDefensivePlan::PlanFight(bursts, later, Now + 10000, 2000, raid, true, 0))
        if (use.Spell == Middle)
            CHECK((use.StartMs - Now - 31700) % 40100 == 0);

    // As many windows as the cooldown allows, the pull's first only where that costs no other; of the ways to that, the one with the window
    // no raid cooldown answers.
    std::vector<BotDefensivePlan::BurstWindow> open = raid;
    open[0].First = true;
    for (uint32 turn = 1; turn < 7; ++turn)
        open[turn].Served = turn != 4;
    CHECK(startsOf(BotDefensivePlan::PlanFight(bursts, own, Now, 2000, open), Long) == std::vector<uint32>{ 49100, 169400 });
    open[4].Served = true;
    open[3].Served = false;
    CHECK(startsOf(BotDefensivePlan::PlanFight(bursts, own, Now, 2000, open), Long) == std::vector<uint32>{ 9000, 129300, 249600 });
    std::vector<BotDefensivePlan::Defensive> three = own;
    three[0].RecoveryMs = 180000;
    CHECK(startsOf(BotDefensivePlan::PlanFight(bursts, three, Now, 2000, open, true, Now + 9000), Long) == std::vector<uint32>{ 49100, 249600 });

    // One stands over the next window: no other is spent on it.
    std::vector<BotDefensivePlan::Defensive> standing = own;
    standing[0].ReadyInMs = 118000;
    standing[0].StandsUntilMs = Now + 10000;
    for (BotDefensivePlan::FightUse const& use : BotDefensivePlan::PlanFight({}, standing, Now, 2000, raid))
        CHECK(use.StartMs != Now + 9000);
}

TEST_CASE("Fight plan: raid windows a little closer together than the cooldown", "[botdefensive]")
{
    constexpr uint32 Shield = 30, Wall = 31;
    std::vector<BotDefensivePlan::BurstWindow> raid;
    for (uint32 turn = 0; turn < 5; ++turn)
        raid.push_back({ Now + 20000 + turn * 40200, Now + 30000 + turn * 40200, 1.0f, false, turn == 0 });
    BotDefensivePlan::Defensive const wall{ Wall, 0, 8000, 42000, 0, 0.2f };
    auto const usesOf = [](std::vector<BotDefensivePlan::FightUse> const& uses, uint32 spell)
    {
        std::vector<BotDefensivePlan::FightUse> out;
        for (BotDefensivePlan::FightUse const& use : uses)
            if (use.Spell == spell)
                out.push_back(use);
        return out;
    };

    // Three in a row, each fired early enough that it is back for the next, one is out of its reach.
    std::vector<BotDefensivePlan::FightUse> const alone = usesOf(BotDefensivePlan::PlanFight({}, { wall }, Now, 500, raid), Wall);
    REQUIRE(alone.size() == 4);
    for (std::size_t i = 0; i < alone.size(); ++i)
    {
        CHECK(alone[i].LeadMs >= 500);
        CHECK(alone[i].LeadMs <= 5000);
        if (i)
            CHECK((alone[i].StartMs - alone[i].LeadMs) - (alone[i - 1].StartMs - alone[i - 1].LeadMs) >= 42000);
    }

    // With an immunity every window has its own.
    std::vector<BotDefensivePlan::FightUse> const both = BotDefensivePlan::PlanFight({}, { wall, { Shield, 0, 8000, 300000, 0, 1.0f } }, Now, 500, raid);
    CHECK(both.size() == 5);
    REQUIRE(usesOf(both, Shield).size() == 1);
    CHECK(usesOf(both, Shield)[0].StartMs == raid[1].StartMs);

    // The throws between two windows get none of it.
    std::vector<BotDefensivePlan::BurstWindow> throws;
    for (uint32 turn = 0; turn < 4; ++turn)
        throws.push_back({ Now + 41000 + turn * 40200, Now + 45000 + turn * 40200 });
    for (BotDefensivePlan::FightUse const& use : usesOf(BotDefensivePlan::PlanFight(throws, { wall, { Shield, 0, 8000, 300000, 0, 1.0f } }, Now, 500, raid), Wall))
        CHECK((use.StartMs - Now - 20000) % 40200 == 0);

    // A short aura that would be gone at the hit is not fired early.
    for (BotDefensivePlan::FightUse const& use : BotDefensivePlan::PlanFight({}, { { Wall, 0, 4000, 42000, 0, 0.2f } }, Now, 500, raid))
        CHECK(use.LeadMs <= 1500);
}

TEST_CASE("Fight plan: a use goes out early for a window past the projected end, and is not held for one", "[botdefensive]")
{
    // The Hoardmonger's bellows 40.1 s apart against 42 s of Divine Protection: the last one comes when the fight outlasts its projection.
    constexpr uint32 Wall = 31;
    std::vector<BotDefensivePlan::Defensive> const wall = { { Wall, 0, 8000, 42000, 0, 0.2f } };
    std::vector<BotDefensivePlan::BurstWindow> raid = { { .StartMs = Now + 5875 }, { .StartMs = Now + 45975 }, { .StartMs = Now + 86095, .PastEnd = true } };
    std::vector<BotDefensivePlan::FightUse> const uses = BotDefensivePlan::PlanFight({}, wall, Now, 500, raid);
    REQUIRE(uses.size() == 3);
    CHECK(uses[0].LeadMs > 1500);
    CHECK(uses[1].LeadMs > 1500);
    CHECK(uses[2].LeadMs >= 500);
    CHECK_FALSE(uses[1].PastEnd);
    CHECK(uses[2].PastEnd);
    // Without it the second use goes out at its usual moment and is not back for a third.
    raid.pop_back();
    CHECK(BotDefensivePlan::PlanFight({}, wall, Now, 500, raid)[1].LeadMs == 1500);

    // It never takes the place of a window the fight reaches, and holds nothing back.
    std::vector<BotDefensivePlan::FightUse> const one = BotDefensivePlan::PlanFight({}, { { Wall, 0, 8000, 60000, 0, 0.2f } }, Now, 500,
        { { .StartMs = Now + 20000, .Shielded = true }, { .StartMs = Now + 60000, .PastEnd = true } });
    REQUIRE(one.size() == 1);
    CHECK(one[0].StartMs == Now + 20000);
    std::vector<BotDefensivePlan::FightUse> const last = BotDefensivePlan::PlanFight({}, wall, Now, 500, { { .StartMs = Now + 30000, .PastEnd = true } });
    REQUIRE(last.size() == 1);
    CHECK_FALSE(BotDefensivePlan::KeptForFight(Wall, last, Now, 2000));
}

TEST_CASE("Defensive orders: a cast leaves the resource an ordered defensive costs", "[botdefensive]")
{
    // 47 energy, a 35 energy strike, Feint for 35 due now; the same strike 2.4 s ahead with 14 energy a second.
    CHECK_FALSE(BotDefensivePlan::LeavesCost(47, 35, 35, 10.0f, 100));
    CHECK(BotDefensivePlan::LeavesCost(47, 35, 35, 14.0f, 2400));
    CHECK(BotDefensivePlan::LeavesCost(100, 35, 35, 0.0f, 0));
    // One that costs nothing of it, or gives some, goes out.
    CHECK(BotDefensivePlan::LeavesCost(10, 0, 35, 0.0f, 0));
    CHECK(BotDefensivePlan::LeavesCost(10, -20, 35, 0.0f, 0));
}

TEST_CASE("Defensive orders: an instant defensive of its own goes out in an urgent escape", "[botdefensive]")
{
    CHECK(BotDefensivePlan::GoesOnEscape(false, false, true, 1.0f, false));
    CHECK_FALSE(BotDefensivePlan::GoesOnEscape(false, false, true, 0.0f, false));   // a heal
    CHECK_FALSE(BotDefensivePlan::GoesOnEscape(false, false, false, 0.2f, false));  // on another member
    CHECK_FALSE(BotDefensivePlan::GoesOnEscape(true, false, true, 1.0f, false));
    CHECK_FALSE(BotDefensivePlan::GoesOnEscape(false, true, true, 1.0f, false));
    CHECK_FALSE(BotDefensivePlan::GoesOnEscape(false, false, true, 0.2f, true));
}

TEST_CASE("Burst windows: a burst is under way from its lead until its last throw has landed", "[botdefensive]")
{
    std::vector<BotDefensivePlan::BurstWindow> bursts = { { 10000, 14400 }, { 50000, 54400 } };
    CHECK(BotDefensivePlan::BurstUntilMs(bursts, 0, 9000, 900, 600) == 0);
    CHECK(BotDefensivePlan::BurstUntilMs(bursts, 0, 9100, 900, 600) == 15000);
    // Between two throws the ones left are further off than the lead: the burst goes on.
    bursts[0] = { 12200, 14400 };
    CHECK(BotDefensivePlan::BurstUntilMs(bursts, 0, 10100, 900, 600) == 0);
    CHECK(BotDefensivePlan::BurstUntilMs(bursts, 15000, 10100, 900, 600) == 15000);
    // The last throw is in the air, then it has landed.
    bursts.erase(bursts.begin());
    CHECK(BotDefensivePlan::BurstUntilMs(bursts, 15000, 14900, 900, 600) == 15000);
    CHECK(BotDefensivePlan::BurstUntilMs(bursts, 15000, 15000, 900, 600) == 0);
}

TEST_CASE("Burst windows: the time to the next burst", "[botdefensive]")
{
    std::vector<BotDefensivePlan::BurstWindow> const bursts = { { 50000, 54400 }, { 10000, 14400 } };
    CHECK(BotDefensivePlan::NextBurstMs(bursts, 4000) == 6000);
    CHECK(BotDefensivePlan::NextBurstMs(bursts, 12000) == 0);
    CHECK(BotDefensivePlan::NextBurstMs(bursts, 14401) == 35599);
    CHECK(BotDefensivePlan::NextBurstMs(bursts, 54401) == -1);
    CHECK(BotDefensivePlan::NextBurstMs({}, 0) == -1);
}

TEST_CASE("BotDefensivePlan: a mark on the member and the next hit at members picked at random", "[BotResourceOrders]")
{
    using BotDefensivePlan::DeclaredHit;
    std::vector<DeclaredHit> const hits = { { 29000, false, 0.0f }, { 1800, true, 105.0f }, { 54000, false, 0.0f } };
    CHECK(BotDefensivePlan::MarkedHitPct(hits, 2000) == 105.0f);
    CHECK(BotDefensivePlan::MarkedHitPct(hits, 1500) == 0.0f);
    // The next cast picks its targets later: no hit on the member yet, but the hit it keeps a short defensive for.
    std::vector<DeclaredHit> const later = { { 29000, false, 0.0f } };
    std::vector<DeclaredHit> const schools = { { 900, true, 70.0f }, { 1200, true, 45.0f, true } };
    CHECK(BotDefensivePlan::MarkedHitPct(schools, 1500) == 70.0f);
    CHECK(BotDefensivePlan::MarkedHitPct(schools, 1500, true) == 45.0f);
    CHECK(BotDefensivePlan::MarkedHitPct(schools, 1000, true) == 0.0f);
    CHECK(BotDefensivePlan::MarkedHitPct(later, 60000) == 0.0f);
    CHECK(BotDefensivePlan::NextRandomHitMs(hits) == 1800);
    CHECK(BotDefensivePlan::NextRandomHitMs(later) == 29000);
    CHECK(BotDefensivePlan::NextRandomHitMs({}) == -1);
}

TEST_CASE("Battle res orders: a need nobody answers is held with what keeps the raiser nearest to casting", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    snapshot.Dead = { MakeDead(DpsA, "DpsA", MemberRole::Damage, Now - 3000) };
    auto const why = [&]
    {
        std::vector<BotBattleResPlan::Held> held;
        CHECK(BotBattleResPlan::PlanBattleRes(snapshot, f.Lane, f.Config, held).empty());
        REQUIRE(held.size() == 1);
        return held[0].Why;
    };
    // All three recover from their last one, in reach or not.
    for (BotBattleResPlan::Agent& agent : snapshot.Agents)
        agent.ReadyInMs = 300000;
    snapshot.Agents[0].InReach.clear();
    CHECK(why() == Reason::Cooldown);
    // One is ready but stunned, then able to act but too far.
    snapshot.Agents[0].ReadyInMs = 0;
    snapshot.Agents[0].CanAct = false;
    CHECK(why() == Reason::Stunned);
    snapshot.Agents[0].CanAct = true;
    CHECK(why() == Reason::Range);
    // Nobody living has one.
    for (BotBattleResPlan::Agent& agent : snapshot.Agents)
        agent.Alive = false;
    CHECK(why() == Reason::NotKnown);
}

TEST_CASE("Battle res orders: a death the charge is kept from gets no order, and is held with the answer", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    snapshot.Dead = { MakeDead(DpsA, "DpsA", MemberRole::Damage, Now - 3000) };
    snapshot.Dead[0].Call = BotBattleResRules::Call::Keep;
    std::vector<BotBattleResPlan::Held> held;
    CHECK(BotBattleResPlan::PlanBattleRes(snapshot, f.Lane, f.Config, held).empty());
    REQUIRE(held.size() == 1);
    CHECK(held[0].Call == BotBattleResRules::Call::Keep);

    // The tank dies next: the charge is its own.
    snapshot.Dead.push_back(MakeDead(Tank, "Tank", MemberRole::Tank, Now));
    std::vector<BotBattleResPlan::Order> const orders = Plan(f, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Target == Tank);
    // The fight is lost before the raiser casts: the charge is not spent.
    snapshot.Dead[1].Call = BotBattleResRules::Call::Lost;
    f.Lane.Sweep(snapshot, f.Config);
    CHECK(f.Orders.All().back().State == OrderState::Cancelled);
}

TEST_CASE("Battle res orders: a tank that keeps its form is asked once nothing attacks it", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    ObjectGuid const Bear = Guid(13);
    snapshot.Agents = { Raiser(Bear, "Guardian", MemberRole::Tank, Rebirth, { DpsA }) };
    snapshot.Agents[0].CastMs = 2000;
    snapshot.Agents[0].KeepsForm = true;
    snapshot.Dead = { MakeDead(DpsA, "DpsA", MemberRole::Damage, Now - 3000) };
    std::vector<BotBattleResPlan::Held> held;
    CHECK(BotBattleResPlan::PlanBattleRes(snapshot, f.Lane, f.Config, held).empty());
    REQUIRE(held.size() == 1);
    CHECK(held[0].Why == Reason::Busy);

    // Another member's is taken before.
    snapshot.Agents.push_back(Raiser(DruidHealer, "Resto", MemberRole::Healer, Rebirth, { DpsA }));
    held.clear();
    std::vector<BotBattleResPlan::Order> const other = BotBattleResPlan::PlanBattleRes(snapshot, f.Lane, f.Config, held);
    REQUIRE(other.size() == 1);
    CHECK(other[0].Bot == DruidHealer);
    snapshot.Agents.pop_back();

    // Nothing attacks it: it is ordered; a creature comes before the cast: the order ends; free again it is ordered anew.
    snapshot.Agents[0].KeepsForm = false;
    REQUIRE(Plan(f, snapshot).size() == 1);
    snapshot.Agents[0].KeepsForm = true;
    CHECK(Plan(f, snapshot).empty());
    CHECK(f.Orders.All().back().State == OrderState::Cancelled);
    snapshot.Agents[0].KeepsForm = false;
    CHECK(Plan(f, snapshot).size() == 1);
}

TEST_CASE("Battle res orders: a cast cut short is ordered again from the same raiser", "[botbattleres]")
{
    ResFixture f;
    BotBattleResPlan::Snapshot snapshot = ResSnapshot(Now, 1);
    snapshot.Agents.resize(1);
    snapshot.Agents[0].CastMs = 2000;
    snapshot.Agents[0].Casting = true;
    snapshot.Dead = { MakeDead(Tank, "Tank", MemberRole::Tank, Now) };
    REQUIRE(Plan(f, snapshot).size() == 1);
    uint64 const first = f.Orders.All().back().Id;
    CHECK(f.Orders.Ack(first, Reason::None, Now + 100));
    f.Lane.Fire(DruidDps, "Balance", Raid, Tank, "Tank", Rebirth, Now + 200);
    snapshot.NowMs = Now + 1200;
    CHECK(Plan(f, snapshot).empty());
    snapshot.Agents[0].Casting = false;
    std::vector<BotBattleResPlan::Order> const orders = Plan(f, snapshot);
    CHECK(f.Lane.Find(first)->State == OrderState::Missed);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Bot == DruidDps);
}

TEST_CASE("Defensive orders: the order for a later hit moves to a nearer one that kills", "[botdefensive]")
{
    DefFixture f;
    BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 5100);
    snapshot.Members[0].Defensives = { { Barrier, 0, 8000, 42000, 0 } };
    REQUIRE(PlanDef(f, snapshot).size() == 1);
    uint64 const id = f.Orders.All().back().Id;
    CHECK(f.Orders.Ack(id, Reason::None, Now + 100));

    // The throw before it kills now: the order fires for that one, and the later hit no longer predicted does not take it back.
    snapshot.NowMs = Now + 1000;
    snapshot.Members[0].Hits = { { Boss, Venom, Now + 2900, -33.0f } };
    CHECK(PlanDef(f, snapshot).empty());
    CHECK(f.Lane.Find(id)->Defense.LandMs == Now + 2900);
    CHECK(f.Lane.Find(id)->Defense.FireAtMs == Now + 2900 - f.Config.LeadMs);
    snapshot.NowMs = Now + 1400;
    snapshot.Members[0].Hits.clear();
    PlanDef(f, snapshot);
    CHECK(f.Lane.Find(id)->State == OrderState::Accepted);
}

TEST_CASE("Defensive orders: the order stays with its hit when the nearer one does not kill or the defensive is not back", "[botdefensive]")
{
    auto const landAfter = [](float projectedPct, uint32 readyInMs)
    {
        DefFixture f;
        BotDefensivePlan::Snapshot snapshot = DefSnapshot(Now, Now + 5100);
        snapshot.Members[0].Defensives = { { Barrier, 0, 8000, 42000, 0 } };
        PlanDef(f, snapshot);
        snapshot.NowMs = Now + 100;
        snapshot.Members[0].Defensives[0].ReadyInMs = readyInMs;
        snapshot.Members[0].Hits.push_back({ Boss, Venom, Now + 2900, projectedPct });
        PlanDef(f, snapshot);
        return f.Orders.All().back().Defense.LandMs;
    };
    CHECK(landAfter(-5.0f, 0) == Now + 2900);
    CHECK(landAfter(4.0f, 0) == Now + 5100);
    CHECK(landAfter(-5.0f, 3000) == Now + 5100);
}

TEST_CASE("Defensive orders: a due defensive breaks the bot's own cast only when that outlasts the hit", "[botdefensive]")
{
    CHECK(BotDefensivePlan::BreaksOwnCast(5000, Now + 1500, Now, 300));
    CHECK(BotDefensivePlan::BreaksOwnCast(1300, Now + 1500, Now, 300));
    CHECK(!BotDefensivePlan::BreaksOwnCast(1000, Now + 1500, Now, 300));
    CHECK(!BotDefensivePlan::BreaksOwnCast(5000, Now - 1, Now, 300));
}

TEST_CASE("Tank hits: a cooldown against magic asks for the hits that are not physical", "[botdefensive]")
{
    std::vector<BotDefensivePlan::TankHit> const hits = { { Guid(1), Now + 4000, 5, 77, Now, 300.0f, true, false }, { Guid(1), Now + 9000, 6, 78, Now, 300.0f, true, true } };
    CHECK(BotDefensivePlan::NextTankHitMs(hits, Guid(1), 90.0f, Now) == 4000);
    CHECK(BotDefensivePlan::NextTankHitMs(hits, Guid(1), 90.0f, Now, true) == 9000);
    CHECK(BotDefensivePlan::NextTankHitMs({ hits[0] }, Guid(1), 90.0f, Now, true) == -1);
}

TEST_CASE("Guards: a cooldown against magic goes on as many bursts of throws as it is back for", "[botdefensive]")
{
    constexpr uint32 Zone = 51052;
    std::vector<BotDefensivePlan::BurstWindow> bursts;
    for (uint32 at = 32000; at <= 232000; at += 40000)
        bursts.push_back({ Now + at, Now + at + 4400 });
    BotDefensivePlan::GuardHolder const one{ Guid(12), { .Spell = Zone, .DurationMs = 6000, .RecoveryMs = 120000 } };
    std::vector<BotDefensivePlan::GuardUse> const guards = BotDefensivePlan::PlanGuards(bursts, { one }, Now, 1000);
    REQUIRE(guards.size() == 2);
    CHECK(guards[1].Use.StartMs - guards[0].Use.StartMs >= 120000);
    CHECK(guards[0].EndMs == guards[0].Use.StartMs + 4400);
    // It is kept for the first of them, and free once that is due.
    CHECK(BotDefensivePlan::GuardKept(guards, Guid(12), Zone, guards[0].Use.StartMs - 20000, 1000));
    CHECK(!BotDefensivePlan::GuardKept(guards, Guid(12), Zone, guards[0].Use.StartMs - 1000, 1000));
    CHECK(!BotDefensivePlan::GuardKept(guards, Guid(13), Zone, Now, 1000));

    // A second holder takes other bursts.
    BotDefensivePlan::GuardHolder two = one;
    two.Bot = Guid(13);
    std::vector<BotDefensivePlan::GuardUse> const both = BotDefensivePlan::PlanGuards(bursts, { one, two }, Now, 1000);
    std::set<uint32> starts;
    for (BotDefensivePlan::GuardUse const& guard : both)
        starts.insert(guard.Use.StartMs);
    CHECK(both.size() == 4);
    CHECK(starts.size() == both.size());
    // One that is not back in time for a burst leaves it.
    BotDefensivePlan::GuardHolder late = one;
    late.Guard.ReadyInMs = 60000;
    for (BotDefensivePlan::GuardUse const& guard : BotDefensivePlan::PlanGuards(bursts, { late }, Now, 1000))
        CHECK(guard.Use.StartMs >= Now + 61000);
}

TEST_CASE("Guards: a shield on the whole party goes on the first of the raid windows that are alike", "[botdefensive]")
{
    using BotDefensivePlan::ShieldWorth;
    auto const shielded = [](std::vector<uint32> const& open, uint32 readyInMs)
    {
        std::vector<BotDefensivePlan::BurstWindow> windows;
        for (uint32 i = 0; i < open.size(); ++i)
            if (open[i])
                windows.push_back({ Now + 8000 + i * 40100, Now + 18000 + i * 40100, ShieldWorth(open[i], 4, 1.0f, i) });
        std::vector<uint32> at;
        for (BotDefensivePlan::GuardUse const& use : BotDefensivePlan::PlanGuards(windows, { { Guid(12), { .Spell = 1291894, .ReadyInMs = readyInMs, .RecoveryMs = 114500 } } }, Now, 2500))
            at.push_back((use.Use.StartMs - Now) / 40100);
        return at;
    };
    CHECK(shielded({ 2, 2 }, 0) == std::vector<uint32>{ 0 });
    CHECK(shielded({ 1, 1, 1, 1, 1 }, 0) == std::vector<uint32>{ 0, 3 });
    // The window with more members open goes first, and two windows before one where they have more members open together.
    CHECK(shielded({ 1, 2 }, 0) == std::vector<uint32>{ 1 });
    CHECK(shielded({ 1, 2, 1, 2 }, 0) == std::vector<uint32>{ 0, 3 });
    // Not back for the first.
    CHECK(shielded({ 2, 2 }, 20000) == std::vector<uint32>{ 1 });
}

TEST_CASE("Guards: the burst under way is not left for one the fight does not reach", "[botdefensive]")
{
    constexpr uint32 Zone = 51052;
    BotDefensivePlan::GuardHolder const one{ Guid(12), { .Spell = Zone, .DurationMs = 6000, .RecoveryMs = 240000 } };
    // The running channel's burst and the declared next one, 40.1 s later.
    auto const guarded = [&](uint32 leftMs)
    {
        std::vector<BotDefensivePlan::BurstWindow> bursts;
        for (uint32 turn = 0; turn < 2; ++turn)
        {
            BotDefensivePlan::BurstWindow burst{ Now + 1100 + turn * 40100, Now + 5500 + turn * 40100 };
            burst.Chance = BotCooldownPlan::DeclaredTurnChance(!turn, BotCooldownPlan::Diff(burst.EndMs, Now), leftMs);
            if (burst.Chance > 0.0f)
                bursts.push_back(burst);
        }
        std::vector<BotDefensivePlan::GuardUse> const guards = BotDefensivePlan::PlanGuards(bursts, { one }, Now, 1000);
        REQUIRE(guards.size() == 1);
        return (guards[0].Use.StartMs - Now) / 40100;
    };
    // The boss dies before the next one, or about with it: the cooldown goes on this one.
    CHECK(guarded(30000) == 0);
    CHECK(guarded(40000) == 0);
    // The fight outlasts both, or its length is not known: the later one, as for equal bursts.
    CHECK(guarded(90000) == 1);
    CHECK(guarded(0) == 1);
}

TEST_CASE("Guards: a burst that kills the member with the least health takes a guard", "[botdefensive]")
{
    // Three throws against a tank of 1.8M and four members of 0.91-1.05M: under the mean, over the least.
    CHECK(BotDefensivePlan::BurstNeedsGuard(950000.0f, 910000.0f));
    CHECK_FALSE(BotDefensivePlan::BurstNeedsGuard(900000.0f, 910000.0f));
    CHECK_FALSE(BotDefensivePlan::BurstNeedsGuard(900000.0f, 0.0f));
}

TEST_CASE("Fight plan: more health goes on the raid windows the other defensives leave", "[botdefensive]")
{
    constexpr uint32 Shift = 108271, Elemental = 198103;
    std::vector<BotDefensivePlan::BurstWindow> raid;
    for (uint32 turn = 0; turn < 7; ++turn)
        raid.push_back({ Now + 9000 + turn * 40100, Now + 19000 + turn * 40100, 1.0f, false, turn == 0 });
    std::vector<BotDefensivePlan::Defensive> own = { { Shift, 0, 12000, 120000, 0, 0.4f }, { Elemental, 0, 30000, 180000, 0, 0.13f, true, true } };
    auto const startsOf = [&](std::vector<BotDefensivePlan::BurstWindow> const& windows, uint32 spell)
    {
        std::vector<uint32> starts;
        for (BotDefensivePlan::FightUse const& use : BotDefensivePlan::PlanFight({}, own, Now, 500, windows))
            if (use.Spell == spell)
                starts.push_back((use.StartMs - Now - 9000) / 40100 + 1);
        return starts;
    };
    CHECK(startsOf(raid, Shift) == std::vector<uint32>{ 1, 4, 7 });
    std::vector<uint32> const more = startsOf(raid, Elemental);
    REQUIRE_FALSE(more.empty());
    for (uint32 turn : more)
        CHECK((turn != 1 && turn != 4 && turn != 7));

    // the windows a trinket shields every member in come after the ones with nothing
    std::vector<BotDefensivePlan::BurstWindow> shielded = raid;
    shielded[1].Shielded = shielded[4].Shielded = true;
    for (uint32 turn : startsOf(shielded, Elemental))
        CHECK((turn == 3 || turn == 6));

    // standing, it leaves the next window to another defensive; one that lowers the hit does not
    own[1].StandsUntilMs = Now + 20000;
    own[1].ReadyInMs = 170000;
    CHECK(startsOf(raid, Shift).front() == 1);
    own[1].MoreHealth = false;
    CHECK(startsOf(raid, Shift).front() != 1);
}

TEST_CASE("Defensive orders: more health standing over the hit leaves room for the member's defensive", "[botdefensive]")
{
    BotDefensivePlan::Member member;
    member.Guid = DpsA;
    member.Party = Raid;
    member.Defensives = { { 198103, 170000, 30000, 180000, Now + 20000, 0.13f, true, true }, { 108271, 0, 12000, 120000, 0, 0.4f } };
    member.Hits = { { Boss, 1234681, Now + 1500, -20.0f } };
    BotDefensivePlan::Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.Parties = { Raid };
    auto const ordered = [&]
    {
        BotOrder::Board board;
        BotDefensivePlan::State state;
        BotDefensivePlan::Lane lane{ board, state };
        snapshot.Members = { member };
        lane.Sweep(snapshot, {});
        std::vector<BotOrder::Order> const orders = BotDefensivePlan::PlanDefensives(snapshot, lane, {});
        return orders.empty() ? 0u : orders[0].Spell;
    };
    CHECK(ordered() == 108271);
    member.Defensives[0].MoreHealth = false;
    CHECK(ordered() == 0);
}

TEST_CASE("Guards: a trinket that shields every member goes on the raid windows where the most have nothing", "[botdefensive]")
{
    // Two of four members have nothing of their own at the second, third, fifth and sixth window, all have theirs at the others; two minutes less
    // the time it may be used ahead.
    std::vector<BotDefensivePlan::BurstWindow> windows;
    for (uint32 turn : { 2, 3, 5, 6 })
        windows.push_back({ Now + 9000 + (turn - 1) * 40100, Now + 19000 + (turn - 1) * 40100, turn == 2 || turn == 5 ? 0.75f : 0.5f });
    BotDefensivePlan::GuardHolder const trinket{ Healer, { .Spell = 1291894, .RecoveryMs = 114500 } };
    std::vector<BotDefensivePlan::GuardUse> const uses = BotDefensivePlan::PlanGuards(windows, { trinket }, Now, 2500);
    REQUIRE(uses.size() == 2);
    std::set<uint32> starts = { uses[0].Use.StartMs, uses[1].Use.StartMs };
    CHECK(starts == std::set<uint32>{ windows[0].StartMs, windows[2].StartMs });
    // held at the pull's first window, free from 8 s before its own
    CHECK(BotDefensivePlan::GuardKept(uses, Healer, 1291894, Now + 1000, 8000));
    CHECK_FALSE(BotDefensivePlan::GuardKept(uses, Healer, 1291894, windows[0].StartMs - 8000, 8000));
}

TEST_CASE("Battle res orders: a raiser walks to a corpse nobody reaches", "[botbattleres]")
{
    using namespace BotBattleResRules;
    Walk walk;
    walk.Raiser = Role::Healer;
    walk.Yd = 25.0f;
    walk.TankYd = 37.0f;
    walk.LowestPct = 80.0f;
    walk.FightLeftSec = 76.0f;
    CHECK(WalksToCorpse(walk));
    // The healer stays while a member is low and within its reach of the tank; on its way it turns back later.
    walk.LowestPct = 50.0f;
    CHECK_FALSE(WalksToCorpse(walk));
    walk.UnderWay = true;
    CHECK(WalksToCorpse(walk));
    walk.LowestPct = 30.0f;
    CHECK_FALSE(WalksToCorpse(walk));
    walk = { .Raiser = Role::Healer, .Yd = 25.0f, .TankYd = 45.0f };
    CHECK_FALSE(WalksToCorpse(walk));
    // On its way it goes on while the tank moves a few yards.
    CHECK(WalksToCorpse({ .Raiser = Role::Healer, .UnderWay = true, .Yd = 20.8f, .TankYd = 38.2f, .LowestPct = 94.0f, .FightLeftSec = 25.0f }));
    CHECK_FALSE(WalksToCorpse({ .Raiser = Role::Healer, .UnderWay = true, .Yd = 20.8f, .TankYd = 47.0f, .LowestPct = 94.0f, .FightLeftSec = 25.0f }));
    // A damage dealer is held by neither, by a creature on it and a way too long.
    walk.Raiser = Role::Damage;
    walk.LowestPct = 30.0f;
    CHECK(WalksToCorpse(walk));
    walk.Attacked = true;
    CHECK_FALSE(WalksToCorpse(walk));
    walk.Attacked = false;
    walk.Yd = WALK_MAX_YD + 1.0f;
    CHECK_FALSE(WalksToCorpse(walk));
    // The tank keeps the creatures; a fight about to end is not walked through.
    CHECK_FALSE(WalksToCorpse({ .Raiser = Role::Tank, .Yd = 10.0f }));
    CHECK_FALSE(WalksToCorpse({ .Raiser = Role::Damage, .Yd = 25.0f, .FightLeftSec = 15.0f }));
    CHECK(WalksToCorpse({ .Raiser = Role::Damage, .UnderWay = true, .Yd = 25.0f, .FightLeftSec = 15.0f }));
}

TEST_CASE("A hit at random members: a member it kills answers it, before the throw by a defensive, after it by what still counts", "[botdefensive]")
{
    using namespace BotDefensivePlan;
    constexpr uint32 Astral = 108271, Wall = 498, Bubble = 642, Feint = 1966;
    Defensive const wall{ .Spell = Wall, .RecoveryMs = 42000, .Share = 0.2f };
    Defensive const astral{ .Spell = Astral, .RecoveryMs = 90000, .Share = 0.4f };
    Defensive const bubble{ .Spell = Bubble, .RecoveryMs = 210000, .Share = 1.0f };
    ThrowRisk ahead{ .Spell = 1, .LaunchMs = 400, .LandMs = 1200, .Pct = 60.0f };
    ThrowRisk flying{ .Spell = 1, .LandMs = 900, .Thrown = true, .Pct = 60.0f };

    // it outlives the hit: nothing is spent
    CHECK(AnswerThrow(ahead, 61.0f, { wall, astral, bubble }).Spell == 0);
    CHECK_FALSE(AnswerThrow(flying, 61.0f, { }).Potion);
    ahead.AbsorbPct = 10.0f;
    CHECK(AnswerThrow(ahead, 51.0f, { astral }).Spell == 0);
    ahead.AbsorbPct = 0.0f;

    // the soonest back of those that leave it alive, and not before the healer has had its time
    CHECK(AnswerThrow(ahead, 50.0f, { bubble, astral, wall }).Spell == Wall);
    CHECK(AnswerThrow(ahead, 45.0f, { bubble, astral, wall }).Spell == Astral);
    CHECK(AnswerThrow(ahead, 30.0f, { bubble, astral, wall }).Spell == Bubble);
    ahead.Chance = 0.2f;
    CHECK(AnswerThrow(ahead, 50.0f, { astral }).Spell == 0);
    ahead.Chance = 0.6f;
    ahead.LaunchMs = 1500;
    CHECK(AnswerThrow(ahead, 50.0f, { astral }).Spell == 0);
    ahead.LaunchMs = 400;

    // on cooldown, standing already, or against area hits alone: none, and the potion waits for the throw
    CHECK(AnswerThrow(ahead, 50.0f, { Defensive{ .Spell = Astral, .ReadyInMs = 100, .Share = 0.4f } }).Spell == 0);
    CHECK(AnswerThrow(ahead, 50.0f, { Defensive{ .Spell = Astral, .StandsUntilMs = 5, .Share = 0.4f } }).Spell == 0);
    CHECK(AnswerThrow(ahead, 50.0f, { Defensive{ .Spell = Feint, .Share = 0.4f, .SpellHits = false } }).Spell == 0);
    CHECK_FALSE(AnswerThrow(ahead, 50.0f, { }).Potion);

    // a share comes too late for a throw in flight: an immunity, more health, else the potion
    CHECK(AnswerThrow(flying, 50.0f, { astral, wall }).Potion);
    CHECK(AnswerThrow(flying, 50.0f, { astral, bubble }).Spell == Bubble);
    CHECK(AnswerThrow(flying, 55.0f, { Defensive{ .Spell = 198103, .RecoveryMs = 300000, .Share = 0.13f, .MoreHealth = true } }).Spell == 198103);
}
