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
