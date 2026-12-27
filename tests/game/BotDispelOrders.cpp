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
#include "BotDispelPlanner.h"
#include "BotExternalPlanner.h"
#include "BotOrderBoard.h"
#include <algorithm>
#include <set>

namespace
{
    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Raid = Guid(900);
    ObjectGuid const HealerA = Guid(1);
    ObjectGuid const HealerB = Guid(2);
    ObjectGuid const Dps = Guid(3);
    ObjectGuid const Bearer = Guid(10);
    ObjectGuid const Bearer2 = Guid(11);
    ObjectGuid const Boss = Guid(500);
    constexpr uint32 Now = 100000;
    constexpr uint32 EssenceRend = 1287434;
    constexpr uint32 NaturesCure = 88423;
    constexpr uint32 Purify = 527;

    struct Fixture
    {
        BotOrder::Board Orders;
        BotDispelPlan::State State;
        BotDispelPlan::Lane Lane{ Orders, State };
    };

    BotDispelPlan::Agent Healer(ObjectGuid guid, char const* name, uint8 subgroup, uint32 spell, uint32 mask, std::vector<ObjectGuid> reach, float distance = 20.0f)
    {
        BotDispelPlan::Agent agent;
        agent.Bot = guid;
        agent.Name = name;
        agent.Party = Raid;
        agent.Subgroup = subgroup;
        agent.Healer = true;
        agent.Spells = { { spell, mask, 0 } };
        for (ObjectGuid const& member : reach)
            agent.InReach.push_back({ member, distance });
        return agent;
    }

    BotDispelPlan::Member MemberOf(ObjectGuid guid, char const* name, uint8 subgroup)
    {
        BotDispelPlan::Member member;
        member.Guid = guid;
        member.Name = name;
        member.Party = Raid;
        member.Subgroup = subgroup;
        return member;
    }

    BotDispelPlan::Application Rend(ObjectGuid bearer, uint8 type = BotDispelPlan::TYPE_MAGIC)
    {
        BotDispelPlan::Application application;
        application.Bearer = bearer;
        application.Aura = EssenceRend;
        application.Caster = Boss;
        application.Type = type;
        application.RemainingMs = 12000;
        return application;
    }

    constexpr uint32 MagicCurse = (1u << BotDispelPlan::TYPE_MAGIC) | (1u << BotDispelPlan::TYPE_CURSE);
    constexpr uint32 MagicOnly = 1u << BotDispelPlan::TYPE_MAGIC;

    /// One bearer in subgroup 1 carrying Essence Rend, a healer of its subgroup and a healer of another.
    BotDispelPlan::Snapshot Raid25()
    {
        BotDispelPlan::Snapshot snapshot;
        snapshot.NowMs = Now;
        snapshot.Parties = { Raid };
        snapshot.Members = { MemberOf(Bearer, "bearer", 1), MemberOf(HealerA, "healera", 1), MemberOf(HealerB, "healerb", 2) };
        snapshot.Agents = { Healer(HealerA, "healera", 1, NaturesCure, MagicCurse, { Bearer }), Healer(HealerB, "healerb", 2, Purify, MagicOnly, { Bearer }) };
        snapshot.Applications = { Rend(Bearer) };
        return snapshot;
    }

    std::vector<BotOrder::Order> Plan(Fixture& fixture, BotDispelPlan::Snapshot const& snapshot, bool commit = true)
    {
        BotDispelPlan::Config const config;
        std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
        std::vector<BotOrder::Order> orders = BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
        if (commit)
            fixture.Lane.Commit(snapshot, orders, needs);
        return orders;
    }

    BotOrder::Order const& Only(Fixture& fixture)
    {
        auto orders = std::as_const(fixture.Orders).Of(BotOrder::OrderKind::Dispel);
        REQUIRE(orders.begin() != orders.end());
        return *orders.begin();
    }

    size_t Count(Fixture& fixture)
    {
        size_t count = 0;
        for (BotOrder::Order const& order : std::as_const(fixture.Orders).Of(BotOrder::OrderKind::Dispel))
        {
            (void)order;
            ++count;
        }
        return count;
    }
}

TEST_CASE("Dispel planner: a healer of the bearer's party is chosen first, one order per application", "[botdispel]")
{
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Raid25();
    // A second application on another bearer in the same party, and a third on the first bearer.
    snapshot.Members.push_back(MemberOf(Bearer2, "bearer2", 1));
    snapshot.Applications.push_back(Rend(Bearer2));
    snapshot.Agents[0].InReach.push_back({ Bearer2, 15.0f });
    snapshot.Agents[1].InReach.push_back({ Bearer2, 15.0f });
    BotDispelPlan::Application poison = Rend(Bearer, BotDispelPlan::TYPE_POISON);
    poison.Aura = 1290147;
    snapshot.Applications.push_back(poison);

    std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
    // Bearer: one order (the second application waits), bearer2: one order; the party's healer first, the other healer the second.
    REQUIRE(orders.size() == 2);
    REQUIRE(orders[0].Target == Bearer);
    REQUIRE(orders[0].Bot == HealerA);
    REQUIRE(orders[0].Spell == NaturesCure);
    REQUIRE(orders[0].Dispel.Tier == 0);
    REQUIRE(orders[1].Target == Bearer2);
    REQUIRE(orders[1].Bot == HealerB);
    REQUIRE(orders[1].Dispel.Tier == 1);
    for (BotOrder::Order const& order : orders)
        REQUIRE(order.Kind == BotOrder::OrderKind::Dispel);
    REQUIRE(std::string(BotOrder::KindName(BotOrder::OrderKind::Dispel)) == "dispel");

    // The same plan again issues nothing new: each bearer holds an open order.
    snapshot.NowMs = Now + 100;
    REQUIRE(Plan(fixture, snapshot).empty());
    REQUIRE(Count(fixture) == 2);
}

TEST_CASE("Dispel planner: a healer assigned to a tank is chosen after one that is not", "[botdispel]")
{
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Raid25();
    snapshot.Members.push_back(MemberOf(Guid(4), "healerc", 1));
    snapshot.Agents.push_back(Healer(Guid(4), "healerc", 1, NaturesCure, MagicCurse, { Bearer }));
    snapshot.Agents[0].TankAssigned = true;
    std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
    REQUIRE(orders.size() == 1);
    REQUIRE(orders[0].Bot == Guid(4));
}

TEST_CASE("Dispel planner: a held application has no need until its hold releases, then one order", "[botdispel]")
{
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Raid25();
    snapshot.Applications[0].Held = true;
    REQUIRE(BotDispelPlan::FindNeeds(snapshot, fixture.Lane, BotDispelPlan::Config()).empty());
    REQUIRE(Plan(fixture, snapshot).empty());
    REQUIRE(Count(fixture) == 0);

    snapshot.NowMs = Now + 3000;
    snapshot.Applications[0].Held = false;
    std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
    REQUIRE(orders.size() == 1);
    REQUIRE(orders[0].Bot == HealerA);
    // The need began when the hold released.
    REQUIRE(orders[0].Dispel.NeedSinceMs == Now + 3000);
}

TEST_CASE("Dispel planner: a skipped application (bot_dispel_skip) and a dead bearer have no need", "[botdispel]")
{
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Raid25();
    snapshot.Applications[0].Skip = true;
    REQUIRE(Plan(fixture, snapshot).empty());
    snapshot = Raid25();
    snapshot.Members[0].Alive = false;
    REQUIRE(Plan(fixture, snapshot).empty());
}

TEST_CASE("Dispel planner: an aura that lowers maximum health does not wait for a healer that cannot answer it", "[botdispel]")
{
    auto const party = [](bool lowersHealth)
    {
        BotDispelPlan::Snapshot snapshot;
        snapshot.NowMs = Now;
        snapshot.Parties = { Raid };
        snapshot.Members = { MemberOf(Bearer, "bearer", 1), MemberOf(Bearer2, "bearer2", 1), MemberOf(HealerA, "healera", 1), MemberOf(Dps, "dps", 1) };
        snapshot.Agents = { Healer(HealerA, "healera", 1, NaturesCure, MagicCurse, { Bearer, Bearer2 }), Healer(Dps, "dps", 1, 2782, MagicCurse, { Bearer, Bearer2 }) };
        snapshot.Agents[1].Healer = false;
        snapshot.Applications = { Rend(Bearer, BotDispelPlan::TYPE_CURSE), Rend(Bearer2, BotDispelPlan::TYPE_CURSE) };
        for (BotDispelPlan::Application& application : snapshot.Applications)
        {
            application.LowersHealth = lowersHealth;
            application.LoweredPct = lowersHealth ? 30.0f : 0.0f;
        }
        return snapshot;
    };
    // The healer takes the first bearer, the other dispeller the second at once; another aura's second bearer waits.
    {
        Fixture fixture;
        std::vector<BotOrder::Order> const orders = Plan(fixture, party(true));
        REQUIRE(orders.size() == 2);
        CHECK(orders[0].Bot == HealerA);
        CHECK(orders[0].Target == Bearer);
        CHECK(orders[1].Bot == Dps);
        CHECK(orders[1].Target == Bearer2);
    }
    {
        Fixture fixture;
        std::vector<BotOrder::Order> const orders = Plan(fixture, party(false));
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Bot == HealerA);
    }
    // One bearer the healer can answer stays the healer's; with its spell on cooldown the other dispeller takes it.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = party(true);
        snapshot.Applications.pop_back();
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Bot == HealerA);
    }
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = party(true);
        snapshot.Applications.pop_back();
        snapshot.Agents[0].Spells[0].ReadyInMs = 4000;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Bot == Dps);
    }
    // The bearer with more stacks is first, whatever the order they came in.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = party(true);
        snapshot.Applications[1].Stacks = 3;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 2);
        CHECK(orders[0].Target == Bearer2);
        CHECK(orders[0].Bot == HealerA);
    }
}

TEST_CASE("Dispel planner: no healer able, the nearest other dispeller, then the bearer itself", "[botdispel]")
{
    // The party's healer is on cooldown, the other healer out of reach: the need waits for the party's healer for
    // HealerFirstMs, then the nearest other dispeller (a Dps) takes it.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Agents[0].Spells[0].ReadyInMs = 4000;
        snapshot.Agents[1].InReach.clear();
        BotDispelPlan::Agent dps = Healer(Dps, "dps", 3, 213644, MagicOnly, { Bearer }, 30.0f);
        dps.Healer = false;
        snapshot.Agents.push_back(dps);
        snapshot.Members.push_back(MemberOf(Dps, "dps", 3));
        REQUIRE(Plan(fixture, snapshot).empty());
        snapshot.NowMs = Now + BotDispelPlan::Config().HealerFirstMs - 1;
        REQUIRE(Plan(fixture, snapshot).empty());
        snapshot.NowMs = Now + BotDispelPlan::Config().HealerFirstMs;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Bot == Dps);
        REQUIRE(orders[0].Dispel.Tier == 1);
    }
    // The bearer is a damage dealer with its own cure and the party's healer is on cooldown: the bearer waits for the healer.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Agents[0].Spells[0].ReadyInMs = 4000;
        snapshot.Agents[1].InReach.clear();
        BotDispelPlan::Agent self = Healer(Bearer, "bearer", 1, 2782, MagicCurse, {});
        self.Healer = false;
        snapshot.Agents.push_back(self);
        REQUIRE(Plan(fixture, snapshot).empty());
        snapshot.Agents[0].Spells[0].ReadyInMs = 0;
        snapshot.NowMs = Now + 500;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Bot == HealerA);
    }
    // The nearest of two other dispellers.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Agents[0].CanAct = false;
        snapshot.Agents[1].InReach = { { Bearer, 35.0f } };
        BotDispelPlan::Agent near = Healer(Dps, "dps", 3, 213644, MagicOnly, { Bearer }, 12.0f);
        near.Healer = false;
        snapshot.Agents.push_back(near);
        snapshot.Members.push_back(MemberOf(Dps, "dps", 3));
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Bot == Dps);
    }
    // Nobody else: the bearer, when its own spell covers the type.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Agents.clear();
        snapshot.Agents.push_back(Healer(Bearer, "bearer", 1, NaturesCure, MagicCurse, {}));
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Bot == Bearer);
        REQUIRE(orders[0].Target == Bearer);
        REQUIRE(orders[0].Dispel.Tier == 2);
    }
    // A spell that does not cover the type is no candidate; with none the need is marked and no order is issued.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Applications[0].Type = BotDispelPlan::TYPE_DISEASE;
        BotDispelPlan::Config const config;
        std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
        REQUIRE(BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs).empty());
        REQUIRE(needs.size() == 1);
        REQUIRE(needs[0].NoCandidate);
        // The rows' own walk is not held back for a need nobody can take.
        fixture.Lane.Commit(snapshot, {}, needs);
        REQUIRE(!fixture.Lane.Claimed(Bearer, Now + 50, config));
    }
}

TEST_CASE("Dispel planner: a refusal, an acknowledgement timeout and a fire timeout reassign the need", "[botdispel]")
{
    BotDispelPlan::Config const config;
    // Refused (cooldown): the other healer takes it, the order names the one it replaces.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        Plan(fixture, snapshot);
        uint64 const first = Only(fixture).Id;
        REQUIRE(Only(fixture).Bot == HealerA);
        REQUIRE(fixture.Orders.Ack(first, BotOrder::Reason::Cooldown, Now + 20));
        snapshot.NowMs = Now + 100;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Bot == HealerB);
        REQUIRE(orders[0].Attempt == 1);
        REQUIRE(orders[0].Replaces == first);
    }
    // Refused (held): the cast-time walk-out check names its reason and the other healer takes it.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        Plan(fixture, snapshot);
        REQUIRE(fixture.Orders.Ack(Only(fixture).Id, BotOrder::Reason::Held, Now + 20));
        REQUIRE(std::string(BotOrder::ReasonName(BotOrder::Reason::Held)) == "held");
        snapshot.NowMs = Now + 100;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Bot == HealerB);
    }
    // Issued and never acknowledged: the sweep refuses it, the next plan gives it to the other healer.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        Plan(fixture, snapshot);
        snapshot.NowMs = Now + config.AckTimeoutMs + 50;
        fixture.Lane.Sweep(snapshot, config);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Refused);
        REQUIRE(Only(fixture).Why == BotOrder::Reason::Unknown);
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Bot == HealerB);
    }
    // Accepted and never fired: expires, reassigned.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        Plan(fixture, snapshot);
        REQUIRE(fixture.Orders.Ack(Only(fixture).Id, BotOrder::Reason::None, Now + 20));
        snapshot.NowMs = Now + 20 + config.FireTimeoutMs + config.AckTimeoutMs + 50;
        fixture.Lane.Sweep(snapshot, config);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Expired);
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Bot == HealerB);
    }
}

TEST_CASE("Dispel lane: the outcome of the cast lands or misses the order, the aura ending closes it", "[botdispel]")
{
    BotDispelPlan::Config const config;
    auto const issue = [&](Fixture& fixture)
    {
        Plan(fixture, Raid25());
        REQUIRE(fixture.Orders.Ack(Only(fixture).Id, BotOrder::Reason::None, Now + 10));
    };
    // Removed: landed.
    {
        Fixture fixture;
        issue(fixture);
        uint64 const id = Only(fixture).Id;
        REQUIRE(fixture.Lane.Fire(HealerA, "healera", Raid, Bearer, "bearer", NaturesCure, Now + 20) == id);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Fired);
        REQUIRE(fixture.Lane.Outcome(HealerA, "healera", Raid, NaturesCure, Bearer, "bearer", { { EssenceRend, Boss, true } }, Now + 30) == id);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Landed);
    }
    // Resisted: missed; nothing to remove: missed.
    {
        Fixture fixture;
        issue(fixture);
        fixture.Lane.Fire(HealerA, "healera", Raid, Bearer, "bearer", NaturesCure, Now + 20);
        fixture.Lane.Outcome(HealerA, "healera", Raid, NaturesCure, Bearer, "bearer", { { EssenceRend, Boss, false } }, Now + 30);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Missed);
        REQUIRE(Only(fixture).Why == BotOrder::Reason::Miss);
    }
    {
        Fixture fixture;
        issue(fixture);
        fixture.Lane.Fire(HealerA, "healera", Raid, Bearer, "bearer", NaturesCure, Now + 20);
        fixture.Lane.Outcome(HealerA, "healera", Raid, NaturesCure, Bearer, "bearer", {}, Now + 30);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Missed);
        REQUIRE(Only(fixture).Why == BotOrder::Reason::NoOutcome);
    }
    // An instant cast: the effect runs inside the cast call, before the fire.
    {
        Fixture fixture;
        issue(fixture);
        uint64 const id = Only(fixture).Id;
        REQUIRE(fixture.Lane.Outcome(HealerA, "healera", Raid, NaturesCure, Bearer, "bearer", { { EssenceRend, Boss, true } }, Now + 20) == id);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Accepted);
        REQUIRE(fixture.Lane.Fire(HealerA, "healera", Raid, Bearer, "bearer", NaturesCure, Now + 21) == id);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Landed);
    }
    // The aura ends another way (expiry, the bearer's death, another bot's dispel): the open order closes.
    {
        Fixture fixture;
        issue(fixture);
        fixture.Lane.AuraEnded(Bearer, EssenceRend, Boss, false, Now + 40);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Cancelled);
        REQUIRE(Only(fixture).Why == BotOrder::Reason::NeedGone);
    }
    {
        Fixture fixture;
        issue(fixture);
        fixture.Lane.Fire(HealerA, "healera", Raid, Bearer, "bearer", NaturesCure, Now + 20);
        fixture.Lane.AuraEnded(Bearer, EssenceRend, Boss, true, Now + 40);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Cancelled);
        REQUIRE(Only(fixture).Why == BotOrder::Reason::TargetGone);
    }
    // The sweep closes an order whose aura is gone from the snapshot.
    {
        Fixture fixture;
        issue(fixture);
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Applications.clear();
        snapshot.NowMs = Now + 100;
        fixture.Lane.Sweep(snapshot, config);
        REQUIRE(Only(fixture).State == BotOrder::OrderState::Cancelled);
        REQUIRE(Only(fixture).Why == BotOrder::Reason::NeedGone);
    }
}

TEST_CASE("Dispel lane: a bot with no order never dispels an application another bot's open order holds", "[botdispel]")
{
    BotDispelPlan::Config const config;
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Raid25();
    // The need exists and the planner has a bot for it: the rows' own walk waits for the order for the grace.
    std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
    BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
    REQUIRE(!needs[0].NoCandidate);
    fixture.Lane.Commit(snapshot, {}, needs);
    REQUIRE(fixture.Lane.Claimed(Bearer, Now + 100, config));
    REQUIRE(!fixture.Lane.Claimed(Bearer, Now + config.GraceMs + 100, config));

    // An open order claims the bearer for as long as it is open; a landed one does not.
    Fixture second;
    Plan(second, snapshot);
    REQUIRE(second.Lane.Claimed(Bearer, Now + 10000, config));
    REQUIRE(second.Lane.OpenOrderOn(Bearer, Now + 10000, config.OutcomeMs) != nullptr);
    second.Lane.Fire(HealerA, "healera", Raid, Bearer, "bearer", NaturesCure, Now + 20);
    second.Lane.Outcome(HealerA, "healera", Raid, NaturesCure, Bearer, "bearer", { { EssenceRend, Boss, true } }, Now + 30);
    REQUIRE(second.Lane.OpenOrderOn(Bearer, Now + 10000, config.OutcomeMs) == nullptr);

    // A cast with no order is an own record: claimed while in flight, and its outcome closes it.
    Fixture own;
    uint64 const id = own.Lane.Fire(HealerB, "healerb", Raid, Bearer, "bearer", Purify, Now + 20);
    REQUIRE(own.Lane.Claimed(Bearer, Now + 100, config));
    REQUIRE(own.Lane.Outcome(HealerB, "healerb", Raid, Purify, Bearer, "bearer", { { EssenceRend, Boss, true } }, Now + 30) == id);
    REQUIRE(!own.Lane.Claimed(Bearer, Now + 100, config));
    REQUIRE(Only(own).Why == BotOrder::Reason::Own);
}

TEST_CASE("Dispel planner: a second dispeller's cast on a removed application closes its order, a bot busy with another kind is skipped", "[botdispel]")
{
    BotDispelPlan::Config const config;
    {
        Fixture fixture;
        Plan(fixture, Raid25());
        uint64 const id = Only(fixture).Id;
        REQUIRE(fixture.Orders.Ack(id, BotOrder::Reason::None, Now + 10));
        // Another bot (HealerB, no order) removes the aura first.
        fixture.Lane.Outcome(HealerB, "healerb", Raid, Purify, Bearer, "bearer", { { EssenceRend, Boss, true } }, Now + 20);
        REQUIRE(fixture.Orders.Find(id)->State == BotOrder::OrderState::Cancelled);
        REQUIRE(fixture.Orders.Find(id)->Why == BotOrder::Reason::NeedGone);
    }
    {
        // HealerA holds an unfired external order: busy, so the other healer is ordered.
        Fixture fixture;
        BotExternalPlan::State externalState;
        BotExternalPlan::Lane externals{ fixture.Orders, externalState };
        BotExternalPlan::Snapshot external;
        external.NowMs = Now;
        external.Parties = { Raid };
        BotExternalPlan::Agent agent;
        agent.Bot = HealerA;
        agent.Name = "healera";
        agent.Party = Raid;
        BotExternalPlan::External spell;
        spell.Spell = 33206;
        spell.RecoveryMs = 180000;
        agent.Externals = { spell };
        agent.InReach = { Bearer };
        external.Agents = { agent };
        BotExternalPlan::Member member;
        member.Guid = Bearer;
        member.Name = "bearer";
        member.Party = Raid;
        member.Deadly = true;
        external.Members = { member };
        std::vector<BotExternalPlan::Need> needs = BotExternalPlan::FindNeeds(external, externals, BotExternalPlan::Config());
        externals.Commit(external, BotExternalPlan::PlanExternals(external, externals, BotExternalPlan::Config(), needs), needs);
        REQUIRE(fixture.Orders.All().size() == 1);

        std::vector<BotOrder::Order> const orders = Plan(fixture, Raid25());
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Bot == HealerB);
        // And an unfired dispel order makes its bot busy for the external planner.
        REQUIRE(BotOrder::BusyForOtherKind(fixture.Orders, HealerB, BotOrder::OrderKind::External));
    }
    (void)config;
}

TEST_CASE("Dispel lane: a triggered dispel takes no record and still closes another bot's order on a removed application", "[botdispel]")
{
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Raid25();
    Plan(fixture, snapshot);
    size_t const before = Count(fixture);
    // A passive proc (Soul Cleanse) by a bot that holds no order: no own record, no order id.
    REQUIRE(fixture.Lane.Outcome(HealerB, "healerb", Raid, 1266617, Bearer, "bearer", {}, Now + 30, true) == 0);
    REQUIRE(Count(fixture) == before);
    // It removes an application another bot holds an open order on: that order closes without a cast of its own.
    REQUIRE(fixture.Lane.Outcome(HealerB, "healerb", Raid, 1266617, Bearer, "bearer", { { EssenceRend, Boss, true } }, Now + 40, true) == 0);
    REQUIRE(Count(fixture) == before);
    REQUIRE(Only(fixture).State == BotOrder::OrderState::Cancelled);
    REQUIRE(Only(fixture).Why == BotOrder::Reason::NeedGone);
}

TEST_CASE("Dispel lane: a human's dispel is its own record and cancels the bot's order as covered", "[botdispel]")
{
    Fixture fixture;
    Plan(fixture, Raid25());
    uint64 const id = Only(fixture).Id;
    REQUIRE(fixture.Orders.Ack(id, BotOrder::Reason::None, Now + 10));
    ObjectGuid human;
    human.SetRawValue(1, 777);
    fixture.Lane.Outcome(human, "Accoleon", Raid, 4987, Bearer, "bearer", { { EssenceRend, Boss, true } }, Now + 30, false, true);
    BotOrder::Order const* const order = fixture.Orders.Find(id);
    REQUIRE(order->State == BotOrder::OrderState::Cancelled);
    REQUIRE(order->Why == BotOrder::Reason::Covered);
    bool recorded = false;
    for (BotOrder::Order const& other : fixture.Orders.All())
        if (other.Bot == human && other.State == BotOrder::OrderState::Landed && other.Why == BotOrder::Reason::Own)
            recorded = true;
    REQUIRE(recorded);
}

TEST_CASE("Dispel reads: an improved cure's 0-point dispel effect counts only with its talent", "[botdispel]")
{
    std::set<uint32> known;
    auto const has = [&known](uint32 talent) { return known.count(talent) != 0; };

    // Purify Spirit 77130 EFFECT_1 (Curse) has no points: without Improved Purify Spirit it removes nothing.
    REQUIRE(BotDispelPlan::CureEffectValue(77130, 0.0, has) == 0.0);
    known.insert(383016);
    REQUIRE(BotDispelPlan::CureEffectValue(77130, 0.0, has) == 100.0);
    // Its Magic effect keeps its own value, and another cure's talent does not complete it.
    REQUIRE(BotDispelPlan::CureEffectValue(77130, 100.0, has) == 100.0);
    REQUIRE(BotDispelPlan::CureEffectValue(88423, 0.0, has) == 0.0);
    known.insert(392378);
    REQUIRE(BotDispelPlan::CureEffectValue(88423, 0.0, has) == 100.0);
    // A spell that is not an improved cure is left at its value.
    REQUIRE(BotDispelPlan::CureEffectValue(2782, 0.0, has) == 0.0);
}

TEST_CASE("Dispel planner: a group cure is ordered with two bearers in its radius, beside the single cures", "[botdispel]")
{
    constexpr uint32 PoisonCleansingTotem = 383013;
    constexpr uint32 Detox = 218164;
    constexpr uint32 PoisonOnly = 1u << BotDispelPlan::TYPE_POISON;
    BotDispelPlan::Config const config;
    REQUIRE(BotDispelPlan::FindGroupCure(PoisonCleansingTotem));
    REQUIRE(BotDispelPlan::FindGroupCure(PoisonCleansingTotem)->Cure == 383015);
    REQUIRE(!BotDispelPlan::FindGroupCure(Detox));

    auto const poisoned = [&](std::vector<ObjectGuid> const& bearers, float healerDistance)
    {
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Members.push_back(MemberOf(Bearer2, "bearer2", 1));
        snapshot.Members.push_back(MemberOf(Dps, "dps", 1));
        snapshot.Applications.clear();
        for (ObjectGuid const& bearer : bearers)
            snapshot.Applications.push_back(Rend(bearer, BotDispelPlan::TYPE_POISON));
        // The healer's only Poison answer is the totem; the damage dealer has a single cure.
        BotDispelPlan::Agent healer = Healer(HealerA, "healera", 1, 77130, MagicOnly, { Bearer, Bearer2 }, healerDistance);
        healer.Spells.push_back({ PoisonCleansingTotem, PoisonOnly, 0, 30.0f });
        BotDispelPlan::Agent dps = Healer(Dps, "dps", 1, Detox, PoisonOnly, { Bearer, Bearer2 }, 10.0f);
        dps.Healer = false;
        snapshot.Agents = { healer, dps };
        return snapshot;
    };

    // Two bearers in the radius: the totem and one single cure in the same plan. The totem does not make the healer the owner.
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = poisoned({ Bearer, Bearer2 }, 20.0f);
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 2);
        REQUIRE(orders[0].Bot == HealerA);
        REQUIRE(orders[0].Spell == PoisonCleansingTotem);
        REQUIRE(orders[0].Target == Bearer);
        REQUIRE(orders[1].Bot == Dps);
        REQUIRE(orders[1].Spell == Detox);
        REQUIRE(orders[1].Target == Bearer2);

        // Cast: the order is done, and its bearer is free for a single cure.
        uint64 const id = Only(fixture).Id;
        REQUIRE(fixture.Orders.Ack(id, BotOrder::Reason::None, Now + 20));
        REQUIRE(fixture.Lane.Fire(HealerA, "healera", Raid, Bearer, "bearer", PoisonCleansingTotem, Now + 50) == id);
        REQUIRE(fixture.Lane.Find(id)->State == BotOrder::OrderState::Landed);
        REQUIRE(!fixture.Lane.OpenOrderOn(Bearer, Now + 60, config.OutcomeMs));
    }
    // One bearer: the single cure alone, at once.
    {
        Fixture fixture;
        std::vector<BotOrder::Order> const orders = Plan(fixture, poisoned({ Bearer }, 20.0f));
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Spell == Detox);
    }
    // The bearers are out of the totem's radius, or it is on cooldown.
    {
        Fixture fixture;
        for (BotOrder::Order const& order : Plan(fixture, poisoned({ Bearer, Bearer2 }, 35.0f)))
            REQUIRE(order.Spell == Detox);
        Fixture cooling;
        BotDispelPlan::Snapshot snapshot = poisoned({ Bearer, Bearer2 }, 20.0f);
        snapshot.Agents[0].Spells[1].ReadyInMs = 5000;
        for (BotOrder::Order const& order : Plan(cooling, snapshot))
            REQUIRE(order.Spell == Detox);
    }
}

TEST_CASE("A dispel takes harmful auras off a friend and beneficial ones off an enemy", "[BotDispelPlan]")
{
    // positive, passive, friendly
    REQUIRE(BotDispelPlan::DispelOffers(false, false, true));    // a curse on a member
    REQUIRE(!BotDispelPlan::DispelOffers(true, false, true));    // a member's own buff
    REQUIRE(BotDispelPlan::DispelOffers(true, false, false));    // an enemy's enrage
    REQUIRE(!BotDispelPlan::DispelOffers(false, false, false));  // the party's debuff on an enemy
    REQUIRE(!BotDispelPlan::DispelOffers(true, true, false));    // an enemy's passive aura
    REQUIRE(!BotDispelPlan::DispelOffers(false, true, true));
}

namespace
{
    /// Glacial Torment 1235549 on three members of a party of five, one healer with one Purify Spirit (8 s).
    BotDispelPlan::Snapshot Torments(uint32 nowMs = Now)
    {
        BotDispelPlan::Snapshot snapshot;
        snapshot.NowMs = nowMs;
        snapshot.Parties = { Raid };
        snapshot.Members = { MemberOf(HealerA, "healera", 1), MemberOf(Dps, "dps", 1), MemberOf(Bearer, "bearer", 1), MemberOf(Bearer2, "bearer2", 1) };
        snapshot.Agents = { Healer(HealerA, "healera", 1, NaturesCure, MagicCurse, { Dps, Bearer, Bearer2 }) };
        snapshot.Agents[0].Spells[0].RecoveryMs = 8000;
        for (auto const& [guid, left] : { std::pair(Dps, -150.0f), std::pair(Bearer, -260.0f), std::pair(Bearer2, -200.0f) })
        {
            snapshot.Applications.push_back(Rend(guid));
            snapshot.Applications.back().RemainingMs = 16000;
            snapshot.Applications.back().LeftPct = left;
            snapshot.Applications.back().LossPct = 100.0f - left;
        }
        return snapshot;
    }

    BotDispelPlan::Need const& NeedOf(std::vector<BotDispelPlan::Need> const& needs, ObjectGuid bearer)
    {
        return *std::find_if(needs.begin(), needs.end(), [&](BotDispelPlan::Need const& need) { return need.Bearer == bearer; });
    }
}

TEST_CASE("Dispel planner: the member an aura leaves the least health is cured first, the rest get their expected time", "[botdispel]")
{
    BotDispelPlan::Config const config;
    Fixture fixture;
    BotDispelPlan::Snapshot const snapshot = Torments();
    std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
    std::vector<BotOrder::Order> const orders = BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Target == Bearer);
    BotDispelPlan::ProjectRemovals(snapshot, fixture.Lane, config, orders, needs);
    CHECK(NeedOf(needs, Bearer).RemovedMs == Now + 700);
    CHECK(NeedOf(needs, Bearer2).RemovedMs == Now + 9400);
    // The third would be reached after its 16 s: nobody removes it.
    CHECK(NeedOf(needs, Dps).RemovedMs == 0);
}

TEST_CASE("Dispel planner: of two bearers the one worse off while the cure recovers goes first", "[botdispel]")
{
    // The aura of the healthier one runs longer, past the time the cure is back.
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Torments();
    snapshot.Applications.resize(2);
    auto const carries = [](BotDispelPlan::Application& application, float health, float loss, float unserved)
    {
        application.LossPct = loss;
        application.LeftPct = health - loss;
        application.UnservedLossPct = unserved;
    };
    carries(snapshot.Applications[0], 70.0f, 136.0f, 136.0f);
    carries(snapshot.Applications[1], 92.0f, 170.0f, 136.0f);
    std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Target == Dps);
}

TEST_CASE("Dispel planner: a cure not yet cast goes to a much graver bearer that came up after its order", "[botdispel]")
{
    BotDispelPlan::Config const config;
    // A bearer whose aura ends in 3 s, then the healer itself for the aura's whole time.
    BotDispelPlan::Snapshot snapshot = Torments();
    snapshot.Applications.resize(1);
    snapshot.Applications[0].LossPct = 90.0f;
    snapshot.Applications[0].LeftPct = -9.0f;
    BotDispelPlan::Application own = Rend(HealerA);
    own.LossPct = 226.0f;
    own.LeftPct = -149.0f;
    own.UnservedLossPct = 180.0f;
    auto const plan = [&](Fixture& fixture, uint32 nowMs)
    {
        snapshot.NowMs = nowMs;
        fixture.Lane.Yield(snapshot, BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config), config);
        return Plan(fixture, snapshot);
    };
    auto const ordered = [&](Fixture& fixture)
    {
        std::vector<BotOrder::Order> const orders = plan(fixture, Now);
        REQUIRE(orders.size() == 1);
        REQUIRE(orders[0].Target == Dps);
        uint64 const id = Only(fixture).Id;
        fixture.Orders.Ack(id, BotOrder::Reason::None, Now + 50);
        return id;
    };
    SECTION("accepted, not cast")
    {
        Fixture fixture;
        uint64 const id = ordered(fixture);
        snapshot.Applications.push_back(own);
        std::vector<BotOrder::Order> const orders = plan(fixture, Now + 200);
        CHECK(fixture.Lane.Find(id)->State == BotOrder::OrderState::Cancelled);
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Target == HealerA);
        // It is not taken back.
        CHECK(plan(fixture, Now + 300).empty());
    }
    SECTION("a bearer little worse off, or one the aura does not kill, waits")
    {
        Fixture fixture;
        uint64 const id = ordered(fixture);
        own.LossPct = 100.0f;
        own.LeftPct = -20.0f;
        own.UnservedLossPct.reset();
        snapshot.Applications.push_back(own);
        CHECK(plan(fixture, Now + 200).empty());
        CHECK(fixture.Lane.Find(id)->State == BotOrder::OrderState::Accepted);
    }
    SECTION("cast already")
    {
        Fixture fixture;
        uint64 const id = ordered(fixture);
        fixture.Lane.Fire(HealerA, "healera", Raid, Dps, "dps", NaturesCure, Now + 100);
        snapshot.Applications.push_back(own);
        CHECK(plan(fixture, Now + 200).empty());
        CHECK(fixture.Lane.Find(id)->State == BotOrder::OrderState::Fired);
    }
    SECTION("another healer is free for it")
    {
        Fixture fixture;
        uint64 const id = ordered(fixture);
        snapshot.Members.push_back(MemberOf(HealerB, "healerb", 1));
        snapshot.Agents.push_back(Healer(HealerB, "healerb", 1, Purify, MagicOnly, { HealerA, Dps }));
        snapshot.Applications.push_back(own);
        std::vector<BotOrder::Order> const orders = plan(fixture, Now + 200);
        CHECK(fixture.Lane.Find(id)->State == BotOrder::OrderState::Accepted);
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Bot == HealerB);
    }
}

TEST_CASE("Dispel planner: a late order, or one asked again after it failed, is not counted on", "[botdispel]")
{
    BotDispelPlan::Config const config;
    BotDispelPlan::Snapshot snapshot = Raid25();
    snapshot.Agents.pop_back();                                 // one healer alone
    auto const plan = [&](Fixture& fixture, uint32 nowMs)
    {
        snapshot.NowMs = nowMs;
        std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
        std::vector<BotOrder::Order> const orders = BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
        BotDispelPlan::ProjectRemovals(snapshot, fixture.Lane, config, orders, needs);
        fixture.Lane.Commit(snapshot, orders, needs);
        return orders.size();
    };
    Fixture fixture;
    CHECK(fixture.Lane.DueMs(Bearer, EssenceRend, Now, config) == 1);      // not looked at yet
    REQUIRE(plan(fixture, Now) == 1);
    CHECK(fixture.Lane.DueMs(Bearer, EssenceRend, Now, config) == int64(config.LandMs));
    uint64 const id = Only(fixture).Id;
    fixture.Orders.Ack(id, BotOrder::Reason::None, Now + 50);
    // Each plan expects the open order anew; past its time it is late.
    plan(fixture, Now + 900);
    CHECK(fixture.Lane.DueMs(Bearer, EssenceRend, Now + 900, config) > 0);
    plan(fixture, Now + 1100);
    CHECK(fixture.Lane.DueMs(Bearer, EssenceRend, Now + 1100, config) == 0);
    // Refused and asked again of the same healer.
    fixture.Orders.Ack(id, BotOrder::Reason::Busy, Now + 1500);
    REQUIRE(plan(fixture, Now + 1550) == 1);
    CHECK(fixture.Lane.DueMs(Bearer, EssenceRend, Now + 1550, config) == 0);
}

TEST_CASE("Dispel planner: a refused order given to another healer is counted on", "[botdispel]")
{
    BotDispelPlan::Config const config;
    BotDispelPlan::Snapshot snapshot = Raid25();
    Fixture fixture;
    for (uint32 const nowMs : { Now, Now + 1550 })
    {
        snapshot.NowMs = nowMs;
        std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
        std::vector<BotOrder::Order> const orders = BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Bot == (nowMs == Now ? HealerA : HealerB));
        BotDispelPlan::ProjectRemovals(snapshot, fixture.Lane, config, orders, needs);
        fixture.Lane.Commit(snapshot, orders, needs);
        CHECK(fixture.Lane.DueMs(Bearer, EssenceRend, nowMs, config) == int64(config.LandMs));
        if (nowMs == Now)
        {
            uint64 const id = Only(fixture).Id;
            fixture.Orders.Ack(id, BotOrder::Reason::None, Now + 50);
            fixture.Orders.Ack(id, BotOrder::Reason::Busy, Now + 1500);
        }
    }
}

TEST_CASE("Dispel planner: the bearer the aura costs most at the coming hits is cured first, one that still collects it last", "[botdispel]")
{
    BotDispelPlan::Config const config;
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Torments();
    snapshot.Applications[0].HitRisk = 5.0f;
    snapshot.Applications[1].HitRisk = 3.0f;
    auto const cured = [&]
    {
        std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
        return BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
    };
    REQUIRE(cured().size() == 1);
    CHECK(cured()[0].Target == Dps);
    snapshot.Applications[0].Gathers = true;
    REQUIRE(cured().size() == 1);
    CHECK(cured()[0].Target == Bearer);
    for (BotDispelPlan::Application& application : snapshot.Applications)
        application.Gathers = true;
    CHECK(cured().empty());
}

TEST_CASE("Dispel planner: a healthy bearer's cure waits while others die of their ticks unless healed", "[botdispel]")
{
    BotDispelPlan::Config const config;
    SECTION("who dies")
    {
        std::vector<BotDispelPlan::Struck> struck{ { Bearer, 30.0f, 60.0f, 7000 }, { Dps, 40.0f, 39.0f, 8000 } };
        CHECK(BotDispelPlan::StruckLeftMs(struck, Dps) == 7000);
        CHECK(BotDispelPlan::StruckLeftMs(struck, Bearer) == 0);
        struck[1].LossPct = 40.0f;
        CHECK(BotDispelPlan::StruckLeftMs(struck, Bearer) == 8000);
        CHECK(BotDispelPlan::StruckLeftMs({}, Bearer) == 0);
    }
    SECTION("whose cure waits")
    {
        BotDispelPlan::Application application;
        application.LossPct = 28.0f;
        application.LeftPct = 72.0f;
        CHECK(BotDispelPlan::HealsFirstMs(application, config) == 0);
        application.StruckMs = 6000;
        CHECK(BotDispelPlan::HealsFirstMs(application, config) == 6000);
        application.LeftPct = 20.0f;
        CHECK(BotDispelPlan::HealsFirstMs(application, config) == 0);
        application.LeftPct = 72.0f;
        application.LowersHealth = true;
        CHECK(BotDispelPlan::HealsFirstMs(application, config) == 0);
    }
    SECTION("no order until then")
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Applications[0].LossPct = 28.0f;
        snapshot.Applications[0].LeftPct = 72.0f;
        snapshot.Applications[0].StruckMs = 5000;
        CHECK(Plan(fixture, snapshot).empty());
        snapshot.Applications[0].StruckMs = 0;
        CHECK(Plan(fixture, snapshot).size() == 1);
    }
}

TEST_CASE("Dispel planner: a healer's cure waits for a burst of throws to land, unless the aura takes more than a heal gives", "[botdispel]")
{
    BotDispelPlan::Config const config;
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Raid25();
    BotDispelPlan::Application& rend = snapshot.Applications[0];
    rend.LossPct = 60.0f;
    rend.LeftPct = -5.0f;
    rend.BurstMs = 3000;
    rend.BurstLossPct = 24.0f;

    SECTION("held, claimed past the grace time, projected after the burst, then ordered")
    {
        CHECK(Plan(fixture, snapshot).empty());
        CHECK(fixture.Lane.Claimed(Bearer, Now + config.GraceMs + 1000, config));
        std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
        CHECK_FALSE(needs[0].NoCandidate);
        BotDispelPlan::ProjectRemovals(snapshot, fixture.Lane, config, {}, needs);
        CHECK(needs[0].RemovedMs == Now + 3000 + config.LandMs);
        snapshot.NowMs = Now + 3000;
        rend.BurstMs = 0;
        rend.BurstLossPct = 0.0f;
        CHECK(Plan(fixture, snapshot).size() == 1);
    }
    SECTION("an aura that takes more until the burst is over is cured now")
    {
        rend.BurstLossPct = 36.0f;
        CHECK(Plan(fixture, snapshot).size() == 1);
    }
    SECTION("one that lowers maximum health is cured now")
    {
        rend.LowersHealth = true;
        CHECK(Plan(fixture, snapshot).size() == 1);
    }
    SECTION("the bearer's own cure takes no global cooldown: it does not wait")
    {
        BotDispelPlan::Agent self;
        self.Bot = Bearer;
        self.Name = "bearer";
        self.Party = Raid;
        self.Subgroup = 1;
        self.Spells = { { .Spell = 20594, .TypeMask = MagicOnly, .OwnOnly = true } };
        snapshot.Agents = { self };
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Bot == Bearer);
    }
}

TEST_CASE("Dispel planner: a light aura waits for the heavy ones, light ones keep their age order", "[botdispel]")
{
    BotDispelPlan::Config const config;
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Torments();
    snapshot.Applications[1].LossPct = 10.0f;
    snapshot.Applications[1].LeftPct = 5.0f;
    std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
    std::vector<BotOrder::Order> const orders = BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Target == Bearer2);
}

TEST_CASE("Dispel planner: a bearer whose own cure is ready is left to it for a moment, then cured as the others", "[botdispel]")
{
    BotDispelPlan::Config const config;
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Torments();
    snapshot.Applications[1].SelfCure = true;
    std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
    std::vector<BotOrder::Order> orders = BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Target == Bearer2);
    BotDispelPlan::ProjectRemovals(snapshot, fixture.Lane, config, orders, needs);
    // Its row counts the whole loss: the healer is not expected on it.
    CHECK(NeedOf(needs, Bearer).RemovedMs == 0);
    CHECK(NeedOf(needs, Dps).RemovedMs == Now + 9400);
    // Not cured by itself within `SelfCureMs`: the healer's, first again.
    for (BotDispelPlan::Need& need : needs)
        need.SinceMs = Now;
    fixture.Lane.Commit(snapshot, {}, needs);
    snapshot.NowMs = Now + config.SelfCureMs;
    needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
    orders = BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Target == Bearer);
}

namespace
{
    constexpr uint32 Stoneform = 20594;
    constexpr uint32 AllFive = (1u << BotDispelPlan::TYPE_MAGIC) | (1u << BotDispelPlan::TYPE_CURSE) | (1u << BotDispelPlan::TYPE_DISEASE)
        | (1u << BotDispelPlan::TYPE_POISON) | (1u << BotDispelPlan::TYPE_BLEED);

    /// \a guid can cure itself of every type (Stoneform).
    BotDispelPlan::Agent Dwarf(ObjectGuid guid, char const* name)
    {
        BotDispelPlan::Agent agent;
        agent.Bot = guid;
        agent.Name = name;
        agent.Party = Raid;
        agent.Subgroup = 1;
        BotDispelPlan::Dispeller stoneform{ Stoneform, AllFive, 0 };
        stoneform.RecoveryMs = 120000;
        stoneform.OwnOnly = true;
        agent.Spells = { stoneform };
        return agent;
    }

    BotDispelPlan::Application Grave(ObjectGuid bearer, float loss, float left, uint8 type = BotDispelPlan::TYPE_MAGIC)
    {
        BotDispelPlan::Application application = Rend(bearer, type);
        application.LossPct = loss;
        application.LeftPct = left;
        return application;
    }

    /// One healer whose cure is ready in \a readyInMs, three members beside it.
    BotDispelPlan::Snapshot OneHealer(uint32 readyInMs)
    {
        BotDispelPlan::Snapshot snapshot;
        snapshot.NowMs = Now;
        snapshot.Parties = { Raid };
        snapshot.Members = { MemberOf(HealerA, "healera", 1), MemberOf(Bearer, "bearer", 1), MemberOf(Bearer2, "bearer2", 1), MemberOf(Dps, "dps", 1) };
        snapshot.Agents = { Healer(HealerA, "healera", 1, NaturesCure, MagicCurse, { Bearer, Bearer2, Dps }) };
        snapshot.Agents[0].Spells[0].ReadyInMs = readyInMs;
        snapshot.Agents[0].Spells[0].RecoveryMs = 8000;
        return snapshot;
    }

    BotOrder::Order const* OrderOn(std::vector<BotOrder::Order> const& orders, ObjectGuid bearer)
    {
        auto const found = std::find_if(orders.begin(), orders.end(), [&](BotOrder::Order const& order) { return order.Target == bearer; });
        return found == orders.end() ? nullptr : &*found;
    }
}

TEST_CASE("Dispel planner: a bearer spends its own long cooldown when the healer's cure is recovering", "[botdispel]")
{
    BotDispelPlan::Snapshot snapshot = OneHealer(6000);
    snapshot.Agents.push_back(Dwarf(Bearer, "bearer"));
    snapshot.Applications = { Grave(Bearer, 60.0f, 20.0f) };
    {
        Fixture fixture;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Bot == Bearer);
        CHECK(orders[0].Spell == Stoneform);
        CHECK(orders[0].Dispel.Tier == 2);
    }
    // The healer's cure is back in a moment, or ready: it saves the cooldown.
    snapshot.Agents[0].Spells[0].ReadyInMs = 800;
    {
        Fixture fixture;
        CHECK(Plan(fixture, snapshot).empty());
    }
    snapshot.Agents[0].Spells[0].ReadyInMs = 0;
    {
        Fixture fixture;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Bot == HealerA);
    }
    // A light aura waits for the healer, and so does a grave one while the bearer cannot act or its own cure is recovering.
    snapshot.Agents[0].Spells[0].ReadyInMs = 6000;
    snapshot.Applications[0].LossPct = 10.0f;
    {
        Fixture fixture;
        CHECK(Plan(fixture, snapshot).empty());
    }
    snapshot.Applications[0].LossPct = 60.0f;
    snapshot.Agents[1].Spells[0].Usable = false;
    {
        Fixture fixture;
        CHECK(Plan(fixture, snapshot).empty());
    }
    snapshot.Agents[1].Spells[0].Usable = true;
    snapshot.Agents[1].Spells[0].ReadyInMs = 50000;
    Fixture fixture;
    CHECK(Plan(fixture, snapshot).empty());
}

TEST_CASE("Dispel planner: a bearer's own long cooldown waits while more circles are to be touched", "[botdispel]")
{
    BotDispelPlan::Snapshot snapshot = OneHealer(6000);
    snapshot.Agents.push_back(Dwarf(Bearer, "bearer"));
    snapshot.Applications = { Grave(Bearer, 60.0f, 20.0f) };
    snapshot.Applications[0].OpenMs = 2000;
    Fixture fixture;
    CHECK(Plan(fixture, snapshot).empty());
    snapshot.Applications[0].OpenMs = 0;
    std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Spell == Stoneform);
    // The healer's cure does not wait for them.
    snapshot.Applications[0].OpenMs = 2000;
    snapshot.Agents[0].Spells[0].ReadyInMs = 0;
    Fixture other;
    std::vector<BotOrder::Order> const cured = Plan(other, snapshot);
    REQUIRE(cured.size() == 1);
    CHECK(cured[0].Bot == HealerA);
}

TEST_CASE("Dispel planner: the healer's cure goes to the bearer with none of its own", "[botdispel]")
{
    // The dwarf's aura is the graver one, yet it helps itself and the healer the other.
    BotDispelPlan::Snapshot snapshot = OneHealer(0);
    snapshot.Agents.push_back(Dwarf(Bearer, "bearer"));
    snapshot.Applications = { Grave(Bearer, 70.0f, 5.0f), Grave(Bearer2, 50.0f, 30.0f) };
    {
        Fixture fixture;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 2);
        CHECK(OrderOn(orders, Bearer)->Spell == Stoneform);
        CHECK(OrderOn(orders, Bearer2)->Bot == HealerA);
    }
    // A light aura on the other member leaves the healer to the dwarf.
    snapshot.Applications[1].LossPct = 5.0f;
    {
        Fixture fixture;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        CHECK(orders[0].Bot == HealerA);
        CHECK(orders[0].Target == Bearer);
    }
    // Two dwarfs, one healer: one Stoneform. A third with a light aura keeps its own.
    snapshot.Applications = { Grave(Bearer, 70.0f, 5.0f), Grave(Bearer2, 50.0f, 30.0f), Grave(Dps, 5.0f, 80.0f) };
    snapshot.Agents.push_back(Dwarf(Bearer2, "bearer2"));
    snapshot.Agents.push_back(Dwarf(Dps, "dps"));
    Fixture fixture;
    std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
    REQUIRE(orders.size() == 2);
    CHECK(OrderOn(orders, Bearer)->Bot == HealerA);
    CHECK(OrderOn(orders, Bearer2)->Spell == Stoneform);
    CHECK(OrderOn(orders, Dps) == nullptr);
}

TEST_CASE("Dispel planner: a bleed is cured by its bearer, and an own cure is nobody else's", "[botdispel]")
{
    BotDispelPlan::Config const config;
    BotDispelPlan::Snapshot snapshot = OneHealer(0);
    snapshot.Agents.push_back(Dwarf(Bearer, "bearer"));
    snapshot.Agents.back().InReach = { { Bearer2, 5.0f } };
    snapshot.Applications = { Grave(Bearer, 60.0f, 20.0f, BotDispelPlan::TYPE_BLEED), Grave(Bearer2, 60.0f, 20.0f, BotDispelPlan::TYPE_BLEED) };
    Fixture fixture;
    std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
    std::vector<BotOrder::Order> const orders = BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Bot == Bearer);
    CHECK(orders[0].Target == Bearer);
    CHECK(orders[0].Dispel.Type == BotDispelPlan::TYPE_BLEED);
    BotDispelPlan::ProjectRemovals(snapshot, fixture.Lane, config, orders, needs);
    CHECK(NeedOf(needs, Bearer).RemovedMs == Now + config.LandMs);
    CHECK(NeedOf(needs, Bearer2).RemovedMs == 0);
}

TEST_CASE("Dispel planner: a dwarf healer's own cure does not make it the need's healer", "[botdispel]")
{
    // The healer cures magic and curse; its Stoneform covers poison, but only on itself: the poison is the other dispeller's at once.
    BotDispelPlan::Snapshot snapshot = OneHealer(0);
    snapshot.Agents[0].Spells.push_back(Dwarf(HealerA, "healera").Spells[0]);
    snapshot.Agents.push_back(Healer(Dps, "dps", 1, 213644, 1u << BotDispelPlan::TYPE_POISON, { Bearer }));
    snapshot.Agents.back().Healer = false;
    snapshot.Applications = { Grave(Bearer, 60.0f, 20.0f, BotDispelPlan::TYPE_POISON) };
    Fixture fixture;
    std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
    REQUIRE(orders.size() == 1);
    CHECK(orders[0].Bot == Dps);
}

TEST_CASE("Dispel planner: a bearer's own cure goes first when the healers' come late", "[botdispel]")
{
    CHECK_FALSE(BotDispelPlan::SelfCureFirst(1, 1));
    CHECK_FALSE(BotDispelPlan::SelfCureFirst(2, 1));    // the healer's next cure
    CHECK(BotDispelPlan::SelfCureFirst(3, 1));
    CHECK_FALSE(BotDispelPlan::SelfCureFirst(3, 2));
    CHECK(BotDispelPlan::SelfCureFirst(2, 0));
}

TEST_CASE("Dispel planner: an aura that kills its bearer goes before stacks that lower maximum health", "[botdispel]")
{
    BotDispelPlan::Snapshot snapshot = Torments();
    snapshot.Applications.pop_back();
    snapshot.Applications[0].LowersHealth = true;
    snapshot.Applications[0].LoweredPct = 45.0f;
    snapshot.Applications[0].Stacks = 3;
    snapshot.Applications[0].LossPct = 0.0f;
    snapshot.Applications[0].LeftPct = 90.0f;
    auto const first = [&]
    {
        Fixture fixture;
        return Plan(fixture, snapshot).at(0).Target;
    };
    CHECK(first() == Bearer);
    // One the bearer survives on its own health waits for the stacks.
    snapshot.Applications[1].LossPct = 30.0f;
    snapshot.Applications[1].LeftPct = 60.0f;
    CHECK(first() == Dps);
}

TEST_CASE("Dispel planner: of the bearers of a lowered maximum health the exposed one is cured first", "[botdispel]")
{
    BotDispelPlan::Snapshot snapshot = Torments();
    snapshot.Applications.pop_back();
    for (BotDispelPlan::Application& application : snapshot.Applications)
    {
        application.LowersHealth = true;
        application.LoweredPct = 30.0f;
        application.Stacks = 1;
        application.LossPct = 0.0f;
        application.LeftPct = 90.0f;
    }
    auto const first = [&]
    {
        Fixture fixture;
        return Plan(fixture, snapshot).at(0).Target;
    };
    for (std::size_t const exposed : { 0, 1 })
    {
        snapshot.Applications[exposed].Exposed = true;
        snapshot.Applications[1 - exposed].Exposed = false;
        CHECK(first() == snapshot.Applications[exposed].Bearer);
        // One more stack on the other does not turn it round, three more do.
        snapshot.Applications[exposed].Stacks = 2;
        snapshot.Applications[1 - exposed].Stacks = 3;
        CHECK(first() == snapshot.Applications[exposed].Bearer);
        snapshot.Applications[1 - exposed].Stacks = 5;
        CHECK(first() == snapshot.Applications[1 - exposed].Bearer);
        snapshot.Applications[0].Stacks = snapshot.Applications[1].Stacks = 1;
    }
}

TEST_CASE("Dispel planner: the bearer that carries the pack is freed of a lowered maximum health first", "[botdispel]")
{
    BotDispelPlan::Config const config;
    BotDispelPlan::Snapshot snapshot = Torments();
    snapshot.Applications.pop_back();
    for (BotDispelPlan::Application& application : snapshot.Applications)
    {
        application.LowersHealth = true;
        application.Exposed = true;
        application.LossPct = 0.0f;
        application.LeftPct = 90.0f;
    }
    for (uint8 const stacks : { 1, 3 })
        for (std::size_t const fronts : { 0, 1 })
        {
            for (BotDispelPlan::Application& application : snapshot.Applications)
            {
                application.Stacks = stacks;
                application.LoweredPct = 15.0f * stacks;
            }
            snapshot.Applications[fronts].Fronts = true;
            snapshot.Applications[1 - fronts].Fronts = false;
            Fixture fixture;
            CHECK(Plan(fixture, snapshot).at(0).Target == snapshot.Applications[fronts].Bearer);
        }

    // One stack on it is a damage dealer's work too, as it is on nobody else.
    BotDispelPlan::Snapshot single = Raid25();
    single.Agents = { Healer(Dps, "dps", 1, 51886, MagicCurse, { Bearer }) };
    single.Agents[0].Healer = false;
    single.Applications = { Rend(Bearer, BotDispelPlan::TYPE_CURSE) };
    single.Applications[0].LowersHealth = true;
    single.Applications[0].LoweredPct = 15.0f;
    {
        Fixture fixture;
        CHECK(Plan(fixture, single).empty());
    }
    single.Applications[0].Fronts = true;
    Fixture fixture;
    REQUIRE(Plan(fixture, single).size() == 1);
    CHECK_FALSE(fixture.Lane.OnlyLight(Bearer, config));
}

TEST_CASE("Dispel planner: a small loss of maximum health is a healer's cure, never a damage dealer's", "[botdispel]")
{
    BotDispelPlan::Config const config;
    BotDispelPlan::Snapshot snapshot = Raid25();
    snapshot.Agents = { Healer(Dps, "dps", 1, 51886, MagicCurse, { Bearer }) };
    snapshot.Agents[0].Healer = false;
    snapshot.Applications = { Rend(Bearer, BotDispelPlan::TYPE_CURSE) };
    snapshot.Applications[0].LowersHealth = true;
    snapshot.Applications[0].LoweredPct = 15.0f;
    {
        Fixture fixture;
        CHECK(Plan(fixture, snapshot).empty());
        CHECK(fixture.Lane.OnlyLight(Bearer, config));
        CHECK_FALSE(fixture.Lane.OnlyLight(HealerA, config));
    }
    // Two stacks are worth it, and so is one beside ticks that hurt.
    snapshot.Applications[0].Stacks = 2;
    snapshot.Applications[0].LoweredPct = 30.0f;
    {
        Fixture fixture;
        REQUIRE(Plan(fixture, snapshot).size() == 1);
        CHECK_FALSE(fixture.Lane.OnlyLight(Bearer, config));
    }
    snapshot.Applications[0].LoweredPct = 15.0f;
    snapshot.Applications[0].LossPct = 50.0f;
    {
        Fixture fixture;
        CHECK(Plan(fixture, snapshot).size() == 1);
    }
    // The healer takes the small one when it is free.
    snapshot.Applications[0].LossPct = 0.0f;
    snapshot.Agents.push_back(Healer(HealerA, "healera", 1, NaturesCure, MagicCurse, { Bearer }));
    Fixture fixture;
    REQUIRE(Plan(fixture, snapshot).size() == 1);
    CHECK(Only(fixture).Bot == HealerA);
}

TEST_CASE("Dispel planner: a healer that was busy or stunned is asked again at once when nobody else can", "[botdispel]")
{
    for (BotOrder::Reason const reason : { BotOrder::Reason::Busy, BotOrder::Reason::Stunned, BotOrder::Reason::Silenced, BotOrder::Reason::LineOfSight })
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Torments();
        REQUIRE(Plan(fixture, snapshot).at(0).Target == Bearer);
        CHECK(fixture.Lane.LossOf(Only(fixture)) == 360.0f);
        REQUIRE(fixture.Orders.Ack(Only(fixture).Id, reason, Now + 20));
        snapshot.NowMs = Now + 100;
        std::vector<BotOrder::Order> const orders = Plan(fixture, snapshot);
        REQUIRE(orders.size() == 1);
        // Out of sight of this bearer, the healer cures the next one instead.
        CHECK(orders[0].Target == (reason == BotOrder::Reason::LineOfSight ? Bearer2 : Bearer));
    }
    // Another healer that can take the need goes first.
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Raid25();
    Plan(fixture, snapshot);
    REQUIRE(fixture.Orders.Ack(Only(fixture).Id, BotOrder::Reason::Busy, Now + 20));
    snapshot.NowMs = Now + 100;
    CHECK(Plan(fixture, snapshot).at(0).Bot == HealerB);
}

namespace
{
    constexpr uint32 Cloud = 777;
    constexpr uint32 WarlockCure = 89808;

    /// The healer stands outside a cloud that bars targeting, the bearer of a deadly aura inside it with two others.
    BotDispelPlan::Snapshot Clouded()
    {
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Agents.pop_back();
        snapshot.Applications[0].LossPct = 190.0f;
        snapshot.Applications[0].LeftPct = -90.0f;
        BotDispelPlan::Agent& healer = snapshot.Agents[0];
        healer.InReach.clear();
        BotDispelPlan::Barred bar;
        bar.Member = Bearer;
        bar.Aura = Cloud;
        bar.Source = Boss;
        bar.Dispeller = { true, false, false, 1 };
        bar.Bearer = { true, false, true, 2 };
        healer.Bars = { bar };
        return snapshot;
    }

    std::vector<BotDispelPlan::Crossing> Cross(Fixture& fixture, BotDispelPlan::Snapshot const& snapshot)
    {
        BotDispelPlan::Config const config;
        std::vector<BotDispelPlan::Need> needs = BotDispelPlan::FindNeeds(snapshot, fixture.Lane, config);
        std::vector<BotOrder::Order> const orders = BotDispelPlan::PlanDispels(snapshot, fixture.Lane, config, needs);
        std::vector<BotDispelPlan::Crossing> const crossings = BotDispelPlan::PlanCrossings(snapshot, fixture.Lane, config, orders, needs);
        fixture.Lane.Commit(snapshot, orders, needs);
        fixture.Lane.Cross(crossings);
        return crossings;
    }
}

TEST_CASE("Dispel planner: who walks to the other's side of an aura that bars targeting", "[botdispel]")
{
    using BotDispelPlan::Crosser;
    using BotDispelPlan::Side;
    using BotDispelPlan::WhoCrosses;
    // The one that leaves fewer members behind.
    CHECK(WhoCrosses(Side{ true, false, false, 0 }, Side{ true, false, true, 3 }) == Crosser::Dispeller);
    CHECK(WhoCrosses(Side{ true, false, true, 3 }, Side{ true, false, false, 0 }) == Crosser::Bearer);
    CHECK(WhoCrosses(Side{ true, false, false, 3 }, Side{ true, false, true, 0 }) == Crosser::Bearer);
    // Of two alike the one outside walks in.
    CHECK(WhoCrosses(Side{ true, false, false, 1 }, Side{ true, false, true, 1 }) == Crosser::Dispeller);
    CHECK(WhoCrosses(Side{ true, false, true, 1 }, Side{ true, false, false, 1 }) == Crosser::Bearer);
    // Never the tank, nor one that cannot walk.
    CHECK(WhoCrosses(Side{ true, false, true, 3 }, Side{ true, true, false, 0 }) == Crosser::Dispeller);
    CHECK(WhoCrosses(Side{ false, false, false, 0 }, Side{ true, false, true, 3 }) == Crosser::Bearer);
    CHECK(WhoCrosses(Side{ false, false, false, 0 }, Side{ true, true, true, 3 }) == Crosser::None);
}

TEST_CASE("Dispel planner: a bearer the healer cannot target gets a walk, and the order once the bar is gone", "[botdispel]")
{
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Clouded();
    std::vector<BotDispelPlan::Crossing> crossings = Cross(fixture, snapshot);
    CHECK(Count(fixture) == 0);
    REQUIRE(crossings.size() == 1);
    CHECK(crossings[0].Walker() == HealerA);
    CHECK(crossings[0].Toward() == Bearer);
    REQUIRE(fixture.Lane.CrossingOf(HealerA));
    CHECK_FALSE(fixture.Lane.CrossingOf(Bearer));

    // The other one takes over when the walker is held, and keeps the walk.
    snapshot.NowMs = Now + 200;
    snapshot.Agents[0].Bars[0].Dispeller.Walks = false;
    CHECK(Cross(fixture, snapshot).at(0).Walker() == Bearer);
    snapshot.NowMs = Now + 400;
    snapshot.Agents[0].Bars[0].Dispeller.Walks = true;
    CHECK(Cross(fixture, snapshot).at(0).Walker() == Bearer);

    // On one side: the order goes out, and the walker holds its place until the aura is off.
    snapshot.NowMs = Now + 600;
    snapshot.Agents[0].InReach = { { Bearer, 9.0f } };
    snapshot.Agents[0].Bars.clear();
    CHECK(Cross(fixture, snapshot).size() == 1);
    CHECK(Only(fixture).Bot == HealerA);
    snapshot.NowMs = Now + 800;
    snapshot.Applications.clear();
    CHECK(Cross(fixture, snapshot).empty());
}

TEST_CASE("Dispel planner: a walk under way ends when it brings no cure", "[botdispel]")
{
    // The cure went to another member meanwhile, before the bar was gone and after it.
    for (bool const barred : { true, false })
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Clouded();
        REQUIRE(Cross(fixture, snapshot).size() == 1);
        snapshot.NowMs = Now + 200;
        snapshot.Agents[0].Spells[0].ReadyInMs = 8000;
        if (!barred)
            snapshot.Agents[0].Bars.clear();
        CHECK(Cross(fixture, snapshot).empty());
        CHECK_FALSE(fixture.Lane.CrossingOf(HealerA));
    }
    // Nothing bars it any more and no order comes, for the bearer is out of its reach: it holds its place a moment only.
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Clouded();
    REQUIRE(Cross(fixture, snapshot).size() == 1);
    snapshot.Agents[0].Bars.clear();
    BotDispelPlan::Config const config;
    snapshot.NowMs = Now + 200;
    CHECK(Cross(fixture, snapshot).size() == 1);
    snapshot.NowMs = Now + 200 + config.CrossClearMs;
    CHECK(Cross(fixture, snapshot).size() == 1);
    snapshot.NowMs += 100;
    CHECK(Cross(fixture, snapshot).empty());
}

TEST_CASE("Dispel planner: no walk for a light aura, a cure on cooldown, or a need another member dispels", "[botdispel]")
{
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Clouded();
        snapshot.Applications[0].LossPct = 10.0f;
        snapshot.Applications[0].LeftPct = 80.0f;
        CHECK(Cross(fixture, snapshot).empty());
    }
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Clouded();
        snapshot.Agents[0].Spells[0].ReadyInMs = 5000;
        CHECK(Cross(fixture, snapshot).empty());
    }
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Clouded();
        snapshot.Members.push_back(MemberOf(Dps, "dps", 1));
        BotDispelPlan::Agent dealer = Healer(Dps, "dps", 1, WarlockCure, MagicOnly, { Bearer });
        dealer.Healer = false;
        snapshot.Agents.push_back(dealer);
        CHECK(Cross(fixture, snapshot).empty());
        CHECK(Only(fixture).Bot == Dps);
    }
}

TEST_CASE("Dispel planner: an aura that kills its bearer does not wait for a healer whose cure is recovering", "[botdispel]")
{
    for (float const loss : { 190.0f, 50.0f })
    {
        Fixture fixture;
        BotDispelPlan::Snapshot snapshot = Raid25();
        snapshot.Agents.pop_back();
        snapshot.Agents[0].Spells[0].ReadyInMs = 5000;
        snapshot.Applications[0].LossPct = loss;
        snapshot.Applications[0].LeftPct = 100.0f - loss;
        snapshot.Members.push_back(MemberOf(Dps, "dps", 1));
        BotDispelPlan::Agent dealer = Healer(Dps, "dps", 1, WarlockCure, MagicOnly, { Bearer });
        dealer.Healer = false;
        snapshot.Agents.push_back(dealer);
        CHECK(Plan(fixture, snapshot).size() == (loss > 100.0f ? 1u : 0u));
    }
}

TEST_CASE("Dispel planner: a refusal for barred targeting is named and passes", "[botdispel]")
{
    CHECK(std::string(BotOrder::ReasonName(BotOrder::Reason::Interference)) == "interference");
    CHECK(BotOrder::Passes(BotOrder::Reason::Interference));
    // The healer is asked again as soon as it reaches the bearer.
    Fixture fixture;
    BotDispelPlan::Snapshot snapshot = Raid25();
    snapshot.Agents.pop_back();
    Plan(fixture, snapshot);
    REQUIRE(fixture.Orders.Ack(Only(fixture).Id, BotOrder::Reason::Interference, Now + 20));
    snapshot.NowMs = Now + 100;
    REQUIRE(Plan(fixture, snapshot).size() == 1);
}

TEST_CASE("Dispel planner: the healer and a low member come to one side of an aura that bars targeting", "[botdispel]")
{
    using namespace BotDispelPlan;
    Config const config;
    ObjectGuid const healer = ObjectGuid::Create<HighGuid::Player>(1), low = ObjectGuid::Create<HighGuid::Player>(2), other = ObjectGuid::Create<HighGuid::Player>(3);
    Side const rooted{ false, false, true, 0 }, free{ true, false, false, 2 }, alone{ true, false, true, 0 };
    auto const patient = [](ObjectGuid guid, float healthPct, bool falls = false) { Patient one; one.Member = guid; one.HealthPct = healthPct; one.Falls = falls; return one; };
    auto const across = [&](Patient one, Side const& member) { one.Bar = Barred{ one.Member, 77, ObjectGuid::Empty, free, member }; return one; };

    // A member held on the far side cannot come: the healer goes.
    std::optional<Crossing> crossing = PlanHealCrossing(healer, 90.0f, { across(patient(low, 40.0f), rooted), patient(other, 80.0f) }, nullptr, 1000, config);
    REQUIRE(crossing.has_value());
    CHECK(crossing->Heals);
    CHECK(crossing->Walker() == healer);
    CHECK(crossing->Toward() == low);
    // One that can walk and leaves nobody behind comes itself.
    crossing = PlanHealCrossing(healer, 90.0f, { across(patient(low, 40.0f), alone) }, nullptr, 1000, config);
    REQUIRE(crossing.has_value());
    CHECK(crossing->Walker() == low);
    // A healthy member needs none, unless a hit to come takes it down; one the healer reaches needs none.
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { across(patient(low, 80.0f), rooted) }, nullptr, 1000, config).has_value());
    CHECK(PlanHealCrossing(healer, 90.0f, { across(patient(low, 80.0f, true), rooted) }, nullptr, 1000, config).has_value());
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { patient(low, 20.0f) }, nullptr, 1000, config).has_value());
    // The healer leaves no member that stands lower, nor goes when it is the lowest itself.
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { across(patient(low, 40.0f), rooted), patient(other, 30.0f) }, nullptr, 1000, config).has_value());
    CHECK_FALSE(PlanHealCrossing(healer, 25.0f, { across(patient(low, 40.0f), rooted) }, nullptr, 1000, config).has_value());
    // One out of the healer's range as well comes to it; held, nobody goes. It holds no healer back from another member.
    auto const far = [](Patient one) { one.Far = true; return one; };
    crossing = PlanHealCrossing(healer, 90.0f, { far(across(patient(low, 40.0f), free)) }, nullptr, 1000, config);
    REQUIRE(crossing.has_value());
    CHECK(crossing->Walker() == low);
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { far(across(patient(low, 40.0f), Side{ false, false, false, 0 })) }, nullptr, 1000, config).has_value());

    // One a prison holds out of its reach it goes to at any health, across an edge or not, unless it leaves a lower one behind or cannot walk.
    auto const kept = [&](ObjectGuid guid, float healthPct, bool walks = true) { Patient one = far(patient(guid, healthPct)); one.Held = true; one.HealerWalks = walks; return one; };
    crossing = PlanHealCrossing(healer, 90.0f, { kept(low, 95.0f), patient(other, 80.0f) }, nullptr, 1000, config);
    REQUIRE(crossing.has_value());
    CHECK(crossing->Walker() == healer);
    CHECK(crossing->Reaches);
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { kept(low, 95.0f, false) }, nullptr, 1000, config).has_value());
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { kept(low, 95.0f), patient(other, 40.0f) }, nullptr, 1000, config).has_value());
    Patient barred = across(kept(low, 95.0f), rooted);
    CHECK(PlanHealCrossing(healer, 90.0f, { barred }, nullptr, 1000, config)->Reaches);
    // It stays there as long as the prison does, not a moment longer.
    Patient reached = kept(low, 95.0f);
    reached.Far = false;
    std::optional<Crossing> const stays = PlanHealCrossing(healer, 90.0f, { reached }, &*crossing, 1000 + config.CrossMaxMs + CROSS_HEAL_MS, config);
    REQUIRE(stays.has_value());
    CHECK(stays->Reaches);
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { reached }, nullptr, 2000, config).has_value());
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { patient(low, 40.0f) }, &*stays, 9000, config).has_value());

    // On one side the walker stays for the casts, then goes back to its own place.
    Crossing under = *PlanHealCrossing(healer, 90.0f, { across(patient(low, 40.0f), rooted) }, nullptr, 1000, config);
    std::optional<Crossing> const there = PlanHealCrossing(healer, 90.0f, { patient(low, 45.0f) }, &under, 2000, config);
    REQUIRE(there.has_value());
    CHECK(there->SinceMs == 1000);
    CHECK(there->ClearMs == 2000);
    CHECK(PlanHealCrossing(healer, 90.0f, { patient(low, 60.0f) }, &*there, 3000, config).has_value());
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { patient(low, 70.0f) }, &*there, 3000, config).has_value());
    CHECK_FALSE(PlanHealCrossing(healer, 90.0f, { patient(low, 45.0f) }, &*there, 2000 + CROSS_HEAL_MS + 1, config).has_value());
}

TEST_CASE("Heal crossing: a strike the walk leads out of in time holds nobody", "[botdispel]")
{
    using namespace BotDispelPlan;
    CHECK(ExitYd(0.0f, 0.0f, 1.0f, 0.0f, 12.0f) == Catch::Approx(12.0f));
    CHECK(ExitYd(5.0f, 0.0f, 1.0f, 0.0f, 12.0f) == Catch::Approx(17.0f));
    CHECK(ExitYd(5.0f, 0.0f, -1.0f, 0.0f, 12.0f) == Catch::Approx(7.0f));
    CHECK(ExitYd(20.0f, 0.0f, 1.0f, 0.0f, 12.0f) == 0.0f);
    CHECK(LeavesInTime(7.0f, 7.0f, 1500));
    CHECK_FALSE(LeavesInTime(7.0f, 7.0f, 1400));
}
