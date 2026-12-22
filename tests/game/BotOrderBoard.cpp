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
#include "BotExternalPlanner.h"
#include "BotKickPlanner.h"
#include "BotOrderBoard.h"
#include "BotTacticPlanner.h"
#include <set>

namespace
{
    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Party = Guid(900);
    ObjectGuid const Healer = Guid(1);
    ObjectGuid const Stunner = Guid(2);
    ObjectGuid const Kicker = Guid(3);
    ObjectGuid const Tank = Guid(4);
    ObjectGuid const Add = Guid(500);
    ObjectGuid const Caster = Guid(501);
    constexpr uint32 Now = 100000;
    constexpr uint32 Shroud = 1235829;
    constexpr uint32 StunSpell = 408;

    /// One board with the four lanes over it.
    struct Fixture
    {
        BotOrder::Board Orders;
        BotKickPlan::State KickState;
        BotTacticPlan::State TacticState;
        BotCooldownPlan::State CooldownState;
        BotExternalPlan::State ExternalState;
        BotKickPlan::Lane Kicks{ Orders, KickState };
        BotTacticPlan::Lane Tactics{ Orders, TacticState };
        BotCooldownPlan::Lane Cooldowns{ Orders, CooldownState };
        BotExternalPlan::Lane Externals{ Orders, ExternalState };
    };

    // ---- kick -------------------------------------------------------------------------------------------------------

    BotKickPlan::Snapshot KickSnapshot(ObjectGuid caster, uint64 castId, uint32 remaining)
    {
        BotKickPlan::Snapshot snapshot;
        snapshot.NowMs = Now;
        BotKickPlan::Kicker kicker;
        kicker.Group = Party;
        kicker.Bot = Kicker;
        kicker.Name = "kicker";
        kicker.Rank = 0;
        kicker.KickSpell = 47528;
        kicker.CooldownMs = 15000;
        snapshot.Kickers = { kicker };
        BotKickPlan::Reach reach;
        reach.Bot = Kicker;
        reach.Caster = caster;
        reach.InRange = true;
        snapshot.Reaches = { reach };
        BotKickPlan::Need need;
        need.Group = Party;
        need.Caster = caster;
        need.CasterEntry = 244759;
        need.Spell = Shroud;
        need.CastId = Guid(castId);
        need.StartMs = Now;
        need.EndMs = Now + remaining;
        need.Danger = 4;
        snapshot.Needs = { need };
        snapshot.AliveCasters = { caster };
        snapshot.OpenCasts = { Guid(castId) };
        return snapshot;
    }

    // ---- tactic -----------------------------------------------------------------------------------------------------

    BotTacticPlan::Snapshot TacticSnapshot(ObjectGuid bot, ObjectGuid target)
    {
        BotTacticPlan::Snapshot snapshot;
        snapshot.NowMs = Now;
        BotTacticPlan::Agent agent;
        agent.Bot = bot;
        agent.Name = "stunner";
        agent.Party = Party;
        agent.Roles = 1;
        BotTacticPlan::Ability ability;
        ability.Kind = BotOrder::Verb::Stun;
        ability.Spell = StunSpell;
        ability.CastMs = 0;
        agent.Abilities = { ability };
        snapshot.Agents = { agent };
        BotTacticPlan::Add add;
        add.Guid = target;
        add.Entry = 1000;
        snapshot.Adds = { add };
        BotTacticPlan::Reach reach;
        reach.Bot = bot;
        reach.Target = target;
        reach.Spell = StunSpell;
        reach.InRange = true;
        snapshot.Reaches = { reach };
        snapshot.Rules = { { BotOrder::Verb::Stun, 1, 0 } };
        return snapshot;
    }

    BotOrder::Order Stun(ObjectGuid bot, ObjectGuid target, BotOrder::OrderState state, uint32 fireAt, uint32 castMs)
    {
        BotOrder::Order order;
        order.Kind = BotOrder::OrderKind::Tactic;
        order.Bot = bot;
        order.Target = target;
        order.Spell = StunSpell;
        order.Tactic.Verb = BotOrder::Verb::Stun;
        order.Tactic.FireAtMs = fireAt;
        order.Tactic.CastMs = castMs;
        order.Tactic.DeadlineMs = fireAt + 2500;
        order.State = state;
        return order;
    }

    // ---- group cooldown ---------------------------------------------------------------------------------------------

    BotCooldownPlan::Snapshot CooldownSnapshot(ObjectGuid healer)
    {
        BotCooldownPlan::Snapshot snapshot;
        snapshot.NowMs = Now;
        snapshot.Parties = { Party };
        BotCooldownPlan::Agent agent;
        agent.Bot = healer;
        agent.Name = "healer";
        agent.Party = Party;
        agent.Healer = true;
        BotCooldownPlan::Cooldown cooldown;
        cooldown.Spell = 740;
        cooldown.Raid = true;
        cooldown.RecoveryMs = 180000;
        cooldown.EffectMs = 8000;
        agent.Cooldowns = { cooldown };
        snapshot.Agents = { agent };
        BotCooldownPlan::Window window;
        window.Key = 77;
        window.Party = Party;
        window.StartMs = Now;
        window.EndMs = Now + 8000;
        snapshot.Windows = { window };
        return snapshot;
    }

    // ---- external ---------------------------------------------------------------------------------------------------

    BotExternalPlan::Snapshot ExternalSnapshot(ObjectGuid healer, ObjectGuid member)
    {
        BotExternalPlan::Snapshot snapshot;
        snapshot.NowMs = Now;
        snapshot.Parties = { Party };
        BotExternalPlan::Agent agent;
        agent.Bot = healer;
        agent.Name = "healer";
        agent.Party = Party;
        BotExternalPlan::External external;
        external.Spell = 33206;
        external.RecoveryMs = 180000;
        agent.Externals = { external };
        agent.InReach = { member };
        snapshot.Agents = { agent };
        BotExternalPlan::Member target;
        target.Guid = member;
        target.Name = "tank";
        target.Party = Party;
        target.Deadly = true;
        target.ProjectedPct = 12.0f;
        snapshot.Members = { target };
        return snapshot;
    }

    std::vector<BotOrder::Order> PlanExternal(Fixture& fixture, BotExternalPlan::Snapshot const& snapshot)
    {
        BotExternalPlan::Config const config;
        std::vector<BotExternalPlan::Need> needs = BotExternalPlan::FindNeeds(snapshot, fixture.Externals, config);
        std::vector<BotOrder::Order> orders = BotExternalPlan::PlanExternals(snapshot, fixture.Externals, config, needs);
        return orders;
    }

    void CommitExternal(Fixture& fixture, BotExternalPlan::Snapshot const& snapshot)
    {
        BotExternalPlan::Config const config;
        std::vector<BotExternalPlan::Need> needs = BotExternalPlan::FindNeeds(snapshot, fixture.Externals, config);
        std::vector<BotOrder::Order> orders = BotExternalPlan::PlanExternals(snapshot, fixture.Externals, config, needs);
        fixture.Externals.Commit(snapshot, orders, needs);
    }

    void CommitCooldown(Fixture& fixture, BotCooldownPlan::Snapshot const& snapshot)
    {
        std::vector<std::pair<ObjectGuid, uint64>> noCandidate;
        std::vector<BotOrder::Order> orders = BotCooldownPlan::PlanCooldowns(snapshot, fixture.Cooldowns, BotCooldownPlan::Config(), noCandidate);
        fixture.Cooldowns.Commit(snapshot, orders, noCandidate);
    }

    std::vector<BotOrder::Order> PlanCooldown(Fixture& fixture, BotCooldownPlan::Snapshot const& snapshot)
    {
        std::vector<std::pair<ObjectGuid, uint64>> noCandidate;
        return BotCooldownPlan::PlanCooldowns(snapshot, fixture.Cooldowns, BotCooldownPlan::Config(), noCandidate);
    }
}

TEST_CASE("Order board: ids are unique across the four kinds", "[botorder]")
{
    Fixture fixture;
    BotKickPlan::Snapshot kickSnapshot = KickSnapshot(Caster, 11, 2500);
    fixture.Kicks.Commit(BotKickPlan::PlanKicks(kickSnapshot, fixture.Kicks, BotKickPlan::Config()), Now);
    BotTacticPlan::Snapshot tacticSnapshot = TacticSnapshot(Stunner, Add);
    fixture.Tactics.Commit(BotTacticPlan::PlanTactics(tacticSnapshot, fixture.Tactics, BotTacticPlan::Config()), Now);
    CommitCooldown(fixture, CooldownSnapshot(Healer));
    CommitExternal(fixture, ExternalSnapshot(Guid(7), Tank));

    std::set<uint64> ids;
    std::set<BotOrder::OrderKind> kinds;
    for (BotOrder::Order const& order : fixture.Orders.All())
    {
        REQUIRE(ids.insert(order.Id).second);
        kinds.insert(order.Kind);
    }
    REQUIRE(fixture.Orders.All().size() == 4);
    REQUIRE(kinds.size() == 4);
    REQUIRE(kinds.count(BotOrder::OrderKind::Kick) == 1);
    REQUIRE(kinds.count(BotOrder::OrderKind::Tactic) == 1);
    REQUIRE(kinds.count(BotOrder::OrderKind::GroupCooldown) == 1);
    REQUIRE(kinds.count(BotOrder::OrderKind::External) == 1);
    // One acknowledgement answers every kind.
    for (BotOrder::Order const& order : fixture.Orders.All())
        REQUIRE(fixture.Orders.Find(order.Id) != nullptr);
    std::vector<uint64> issued;
    for (BotOrder::Order const& order : fixture.Orders.All())
        issued.push_back(order.Id);
    for (uint64 id : issued)
        REQUIRE(fixture.Orders.Ack(id, BotOrder::Reason::None, Now + 10));
}

TEST_CASE("Order board: a healer with an unfired external gets no group cooldown order, and the reverse", "[botorder]")
{
    {
        Fixture fixture;
        CommitExternal(fixture, ExternalSnapshot(Healer, Tank));
        REQUIRE(fixture.Externals.Orders().begin() != fixture.Externals.Orders().end());
        REQUIRE(PlanCooldown(fixture, CooldownSnapshot(Healer)).empty());
    }
    {
        Fixture fixture;
        CommitCooldown(fixture, CooldownSnapshot(Healer));
        REQUIRE(fixture.Cooldowns.Orders().begin() != fixture.Cooldowns.Orders().end());
        REQUIRE(PlanExternal(fixture, ExternalSnapshot(Healer, Tank)).empty());
    }
    {
        // A fired order no longer holds the bot for the other kinds.
        Fixture fixture;
        CommitExternal(fixture, ExternalSnapshot(Healer, Tank));
        uint64 const id = fixture.Externals.Orders().begin()->Id;
        REQUIRE(fixture.Orders.Ack(id, BotOrder::Reason::None, Now + 10));
        fixture.Externals.Fire(Healer, "healer", Party, Tank, "tank", 33206, Now + 20);
        REQUIRE(PlanCooldown(fixture, CooldownSnapshot(Healer)).size() == 1);
    }
}

TEST_CASE("Order board: a bot with an unfired tactic order is busy for the cooldown and external planners, and the reverse", "[botorder]")
{
    {
        Fixture fixture;
        fixture.Tactics.Commit(BotTacticPlan::PlanTactics(TacticSnapshot(Healer, Add), fixture.Tactics, BotTacticPlan::Config()), Now);
        REQUIRE(fixture.Tactics.Orders().begin() != fixture.Tactics.Orders().end());
        REQUIRE(PlanCooldown(fixture, CooldownSnapshot(Healer)).empty());
        REQUIRE(PlanExternal(fixture, ExternalSnapshot(Healer, Tank)).empty());
    }
    {
        Fixture fixture;
        CommitCooldown(fixture, CooldownSnapshot(Healer));
        REQUIRE(BotTacticPlan::PlanTactics(TacticSnapshot(Healer, Add), fixture.Tactics, BotTacticPlan::Config()).empty());
    }
    {
        Fixture fixture;
        CommitExternal(fixture, ExternalSnapshot(Healer, Tank));
        REQUIRE(BotTacticPlan::PlanTactics(TacticSnapshot(Healer, Add), fixture.Tactics, BotTacticPlan::Config()).empty());
    }
}

TEST_CASE("Order board: a kick order neither makes a bot busy nor is blocked by the other kinds", "[botorder]")
{
    // The one bot is the kicker, the stunner, the healer for a cooldown and for an external.
    Fixture fixture;
    BotKickPlan::Snapshot kickSnapshot = KickSnapshot(Caster, 11, 2500);
    kickSnapshot.Kickers[0].Bot = Healer;
    kickSnapshot.Reaches[0].Bot = Healer;
    fixture.Kicks.Commit(BotKickPlan::PlanKicks(kickSnapshot, fixture.Kicks, BotKickPlan::Config()), Now);
    REQUIRE(fixture.Kicks.Orders().begin() != fixture.Kicks.Orders().end());
    REQUIRE(fixture.Kicks.Orders().begin()->Bot == Healer);

    REQUIRE(BotTacticPlan::PlanTactics(TacticSnapshot(Healer, Add), fixture.Tactics, BotTacticPlan::Config()).size() == 1);
    REQUIRE(PlanCooldown(fixture, CooldownSnapshot(Healer)).size() == 1);
    REQUIRE(PlanExternal(fixture, ExternalSnapshot(Healer, Tank)).size() == 1);

    // And an unfired tactic order on the bot does not stop a kick order planned for it.
    Fixture other;
    other.Tactics.Commit(BotTacticPlan::PlanTactics(TacticSnapshot(Healer, Add), other.Tactics, BotTacticPlan::Config()), Now);
    REQUIRE(BotKickPlan::PlanKicks(kickSnapshot, other.Kicks, BotKickPlan::Config()).size() == 1);
}

TEST_CASE("Order board: a caster a tactic stun covers gets no kick order", "[botorder]")
{
    BotKickPlan::Snapshot snapshot = KickSnapshot(Caster, 11, 2500);

    // Fired, outcome pending.
    {
        Fixture fixture;
        BotOrder::Order& stun = fixture.Orders.Issue(Stun(Stunner, Caster, BotOrder::OrderState::Issued, Now, 600), Now);
        fixture.Orders.SetState(stun, BotOrder::OrderState::Fired, BotOrder::Reason::None, Now + 5);
        REQUIRE(BotKickPlan::PlanKicks(snapshot, fixture.Kicks, BotKickPlan::Config()).empty());
    }
    // Accepted, landing before the kick's last window (the cast's end minus 350 ms).
    {
        Fixture fixture;
        BotOrder::Order& stun = fixture.Orders.Issue(Stun(Stunner, Caster, BotOrder::OrderState::Issued, Now + 500, 600), Now);
        fixture.Orders.SetState(stun, BotOrder::OrderState::Accepted, BotOrder::Reason::None, Now + 5);
        REQUIRE(BotKickPlan::PlanKicks(snapshot, fixture.Kicks, BotKickPlan::Config()).empty());
    }
    // Accepted, landing after the kick's last window: the kick is still ordered.
    {
        Fixture fixture;
        BotOrder::Order& stun = fixture.Orders.Issue(Stun(Stunner, Caster, BotOrder::OrderState::Issued, Now + 2000, 600), Now);
        fixture.Orders.SetState(stun, BotOrder::OrderState::Accepted, BotOrder::Reason::None, Now + 5);
        REQUIRE(BotKickPlan::PlanKicks(snapshot, fixture.Kicks, BotKickPlan::Config()).size() == 1);
    }
    // Landed: covered only while the hold is still on the caster.
    {
        Fixture fixture;
        BotOrder::Order& stun = fixture.Orders.Issue(Stun(Stunner, Caster, BotOrder::OrderState::Issued, Now, 600), Now);
        fixture.Orders.SetState(stun, BotOrder::OrderState::Landed, BotOrder::Reason::None, Now + 5);
        REQUIRE(BotKickPlan::PlanKicks(snapshot, fixture.Kicks, BotKickPlan::Config()).size() == 1);
        snapshot.StunnedCasters = { Caster };
        REQUIRE(BotKickPlan::PlanKicks(snapshot, fixture.Kicks, BotKickPlan::Config()).empty());
        snapshot.StunnedCasters.clear();
    }
    // A stun on another unit, or a root, covers nothing.
    {
        Fixture fixture;
        BotOrder::Order& other = fixture.Orders.Issue(Stun(Stunner, Add, BotOrder::OrderState::Issued, Now, 600), Now);
        fixture.Orders.SetState(other, BotOrder::OrderState::Fired, BotOrder::Reason::None, Now + 5);
        BotOrder::Order root = Stun(Stunner, Caster, BotOrder::OrderState::Issued, Now, 600);
        root.Tactic.Verb = BotOrder::Verb::Root;
        BotOrder::Order& rooted = fixture.Orders.Issue(root, Now);
        fixture.Orders.SetState(rooted, BotOrder::OrderState::Fired, BotOrder::Reason::None, Now + 5);
        REQUIRE(BotKickPlan::PlanKicks(snapshot, fixture.Kicks, BotKickPlan::Config()).size() == 1);
    }
}

TEST_CASE("Order board: an unfired kick order on a caster a stun then covers is cancelled{other_order}", "[botorder]")
{
    Fixture fixture;
    BotKickPlan::Snapshot snapshot = KickSnapshot(Caster, 11, 2500);
    fixture.Kicks.Commit(BotKickPlan::PlanKicks(snapshot, fixture.Kicks, BotKickPlan::Config()), Now);
    uint64 const kick = fixture.Kicks.Orders().begin()->Id;
    REQUIRE(fixture.Orders.Ack(kick, BotOrder::Reason::None, Now + 10));

    BotOrder::Order& stun = fixture.Orders.Issue(Stun(Stunner, Caster, BotOrder::OrderState::Issued, Now + 20, 600), Now + 15);
    fixture.Orders.SetState(stun, BotOrder::OrderState::Fired, BotOrder::Reason::None, Now + 25);

    snapshot.NowMs = Now + 100;
    fixture.Kicks.Sweep(snapshot, BotKickPlan::Config());
    BotOrder::Order const* const cancelled = fixture.Kicks.Find(kick);
    REQUIRE(cancelled != nullptr);
    REQUIRE(cancelled->State == BotOrder::OrderState::Cancelled);
    REQUIRE(cancelled->Why == BotOrder::Reason::OtherOrder);
    REQUIRE(std::string(BotOrder::ReasonName(cancelled->Why)) == "other_order");
    // The need stays covered while the stun holds: no second kick order.
    REQUIRE(BotKickPlan::PlanKicks(snapshot, fixture.Kicks, BotKickPlan::Config()).empty());

    // A fired kick is not cancelled.
    Fixture fired;
    fired.Kicks.Commit(BotKickPlan::PlanKicks(KickSnapshot(Caster, 12, 2500), fired.Kicks, BotKickPlan::Config()), Now);
    uint64 const firedKick = fired.Kicks.Orders().begin()->Id;
    fired.Orders.Ack(firedKick, BotOrder::Reason::None, Now + 10);
    fired.Kicks.Fire(Kicker, "kicker", Caster, 244759, Guid(12), Shroud, 47528, Now + 20);
    BotOrder::Order& stun2 = fired.Orders.Issue(Stun(Stunner, Caster, BotOrder::OrderState::Issued, Now + 20, 600), Now + 15);
    fired.Orders.SetState(stun2, BotOrder::OrderState::Fired, BotOrder::Reason::None, Now + 25);
    BotKickPlan::Snapshot later = KickSnapshot(Caster, 12, 2500);
    later.NowMs = Now + 40;
    fired.Kicks.Sweep(later, BotKickPlan::Config());
    REQUIRE(fired.Kicks.Find(firedKick)->State == BotOrder::OrderState::Fired);
}

TEST_CASE("Order board: a tactic stun order is never withheld because of a kick order", "[botorder]")
{
    Fixture fixture;
    // The stunner holds an unfired kick order on the add's cast; the add still gets its stun order from the stunner.
    BotKickPlan::Snapshot kickSnapshot = KickSnapshot(Add, 11, 2500);
    kickSnapshot.Kickers[0].Bot = Stunner;
    kickSnapshot.Reaches[0].Bot = Stunner;
    fixture.Kicks.Commit(BotKickPlan::PlanKicks(kickSnapshot, fixture.Kicks, BotKickPlan::Config()), Now);
    REQUIRE(fixture.Kicks.Orders().begin() != fixture.Kicks.Orders().end());

    std::vector<BotOrder::Order> const plan = BotTacticPlan::PlanTactics(TacticSnapshot(Stunner, Add), fixture.Tactics, BotTacticPlan::Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Tactic.Verb == BotOrder::Verb::Stun);
    REQUIRE(plan[0].Bot == Stunner);
    REQUIRE(plan[0].Party == Party);
}

TEST_CASE("BotOrder: a preparation order makes no bot busy for another kind", "[bots][orderboard]")
{
    BotOrder::Board board;
    BotOrder::Order order;
    order.Kind = BotOrder::OrderKind::Prep;
    order.Bot = Tank;
    order.Party = Party;
    order.Prep.Step = BotOrder::PrepStep::Hold;
    order.Prep.Detail = "conjure";
    BotOrder::Order& issued = board.Issue(order, Now);
    REQUIRE(issued.State == BotOrder::OrderState::Issued);
    REQUIRE(board.Ack(issued.Id, BotOrder::Reason::None, Now));
    REQUIRE_FALSE(BotOrder::BusyForOtherKind(board, Tank, BotOrder::OrderKind::GroupCooldown));
    REQUIRE(std::string(BotOrder::KindName(order.Kind)) == "prep");
    REQUIRE(std::string(BotOrder::PrepStepName(order.Prep.Step)) == "hold");
}

TEST_CASE("BotOrder: a crossing order makes no bot busy for another kind", "[bots][orderboard]")
{
    BotOrder::Board board;
    BotOrder::Order order;
    order.Kind = BotOrder::OrderKind::Cross;
    order.Bot = Tank;
    order.Party = Party;
    order.Cross.Step = BotOrder::CrossStep::Hop;
    BotOrder::Order& issued = board.Issue(order, Now);
    REQUIRE(board.Ack(issued.Id, BotOrder::Reason::None, Now));
    REQUIRE_FALSE(BotOrder::BusyForOtherKind(board, Tank, BotOrder::OrderKind::GroupCooldown));
    REQUIRE(std::string(BotOrder::KindName(order.Kind)) == "cross");
    REQUIRE(std::string(BotOrder::CrossStepName(order.Cross.Step)) == "hop");
}

TEST_CASE("BotOrder: a dungeon gate order makes no bot busy for another kind", "[bots][orderboard]")
{
    BotOrder::Board board;
    BotOrder::Order order;
    order.Kind = BotOrder::OrderKind::Gate;
    order.Bot = Tank;
    order.Party = Party;
    order.Gate.Step = BotOrder::GateStep::Use;
    BotOrder::Order& issued = board.Issue(order, Now);
    REQUIRE(board.Ack(issued.Id, BotOrder::Reason::None, Now));
    REQUIRE_FALSE(BotOrder::BusyForOtherKind(board, Tank, BotOrder::OrderKind::GroupCooldown));
    REQUIRE(std::string(BotOrder::KindName(order.Kind)) == "gate");
    REQUIRE(std::string(BotOrder::GateStepName(order.Gate.Step)) == "use");
}

TEST_CASE("BotOrder: a pull chain order makes no bot busy for another kind", "[bots][orderboard]")
{
    BotOrder::Board board;
    BotOrder::Order order;
    order.Kind = BotOrder::OrderKind::PullChain;
    order.Bot = Tank;
    order.Party = Party;
    order.Chain.Step = BotOrder::ChainStep::Tag;
    BotOrder::Order& issued = board.Issue(order, Now);
    REQUIRE(board.Ack(issued.Id, BotOrder::Reason::None, Now));
    REQUIRE_FALSE(BotOrder::BusyForOtherKind(board, Tank, BotOrder::OrderKind::GroupCooldown));
    REQUIRE(std::string(BotOrder::KindName(order.Kind)) == "pull_chain");
    REQUIRE(std::string(BotOrder::ChainStepName(order.Chain.Step)) == "tag");
}

TEST_CASE("BotOrder: a passage order makes no bot busy for another kind", "[bots][orderboard]")
{
    BotOrder::Board board;
    BotOrder::Order order;
    order.Kind = BotOrder::OrderKind::Passage;
    order.Bot = Tank;
    order.Party = Party;
    order.Passage.Id = 1;
    BotOrder::Order& issued = board.Issue(order, Now);
    REQUIRE(board.Ack(issued.Id, BotOrder::Reason::None, Now));
    REQUIRE_FALSE(BotOrder::BusyForOtherKind(board, Tank, BotOrder::OrderKind::GroupCooldown));
    REQUIRE(std::string(BotOrder::KindName(order.Kind)) == "passage");
}
