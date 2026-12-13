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
#include "BotTacticPlanner.h"

namespace
{
    using BotOrder::OrderKind;
    using BotOrder::OrderState;
    using BotOrder::Reason;
    using BotOrder::Verb;
    using BotTacticPlan::Skip;

    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Stunner = Guid(2);
    ObjectGuid const Gripper = Guid(3);
    ObjectGuid const AddGuid = Guid(500);
    ObjectGuid const OtherAdd = Guid(501);
    constexpr uint32 Now = 100000;
    constexpr uint32 StunSpell = 408;
    constexpr uint32 GripSpell = 49576;

    struct Fixture
    {
        BotOrder::Board Orders;
        BotTacticPlan::State State;
        BotTacticPlan::Lane Lane{ Orders, State };
        BotTacticPlan::Config Config;
        BotTacticPlan::Snapshot Snapshot;

        Fixture()
        {
            Snapshot.NowMs = Now;
            BotTacticPlan::Agent agent;
            agent.Bot = Stunner;
            agent.Name = "stunner";
            agent.Roles = 1;
            agent.Abilities = { { Verb::Stun, StunSpell, 0, 0 } };
            Snapshot.Agents = { agent };
            BotTacticPlan::Add add;
            add.Guid = AddGuid;
            add.Entry = 261509;
            add.EtaMs = 20000;
            Snapshot.Adds = { add };
            Snapshot.Reaches = { { Stunner, AddGuid, StunSpell, true, 0 } };
            Snapshot.Rules = { { Verb::Stun, 1, 0 } };
        }

        BotTacticPlan::Candidate Verdict(Verb kind = Verb::Stun)
        {
            return BotTacticPlan::Evaluate(Snapshot, Lane, Config, {}, Snapshot.Agents[0], Snapshot.Adds[0], kind, Now);
        }

        /// The planner orders the add exactly when the gap names an agent with no test failed.
        bool Consistent()
        {
            BotTacticPlan::Gap const gap = BotTacticPlan::ExplainGap(Snapshot, Lane, Config, Snapshot.Adds[0]);
            bool chosen = false;
            for (BotTacticPlan::GapAgent const& agent : gap.Agents)
                chosen = chosen || agent.Verdict.Why == Skip::None;
            return chosen == !BotTacticPlan::PlanTactics(Snapshot, Lane, Config).empty();
        }

        BotOrder::Order& Put(OrderKind kind, ObjectGuid bot, ObjectGuid target, uint32 spell, OrderState state, uint32 stateMs)
        {
            BotOrder::Order order;
            order.Kind = kind;
            order.Bot = bot;
            order.Target = target;
            order.Spell = spell;
            order.Tactic.Verb = Verb::Stun;
            BotOrder::Order& added = Orders.Issue(order, stateMs);
            if (state != OrderState::Issued)
                Orders.SetState(added, state, state == OrderState::Missed ? Reason::NoOutcome : Reason::None, stateMs);
            return added;
        }
    };
}

TEST_CASE("tactic gap: a ready agent in reach is the planner's pick", "[bottacticgap]")
{
    Fixture f;
    BotTacticPlan::Candidate const verdict = f.Verdict();
    REQUIRE(verdict.Why == Skip::None);
    REQUIRE(verdict.Pick);
    REQUIRE(verdict.Pick->Spell == StunSpell);
    REQUIRE(f.Consistent());
}

TEST_CASE("tactic gap: each test of the planner names its reason", "[bottacticgap]")
{
    Fixture f;
    SECTION("dead") { f.Snapshot.Agents[0].Alive = false; REQUIRE(f.Verdict().Why == Skip::Dead); }
    SECTION("cannot act") { f.Snapshot.Agents[0].CanAct = false; REQUIRE(f.Verdict().Why == Skip::CannotAct); }
    SECTION("role") { f.Snapshot.Agents[0].Roles = 2; REQUIRE(f.Verdict().Why == Skip::Role); }
    SECTION("no rule for the verb") { REQUIRE(f.Verdict(Verb::Root).Why == Skip::Role); }
    SECTION("no ability")
    {
        f.Snapshot.Rules.push_back({ Verb::Root, 1, 0 });
        REQUIRE(f.Verdict(Verb::Root).Why == Skip::NoAbility);
    }
    SECTION("cooldown, with the time left past the fire time")
    {
        f.Snapshot.Agents[0].Abilities[0].CooldownLeftMs = 7000;
        BotTacticPlan::Candidate const verdict = f.Verdict();
        REQUIRE(verdict.Why == Skip::Cooldown);
        REQUIRE(verdict.CooldownLeftMs == 7000);
    }
    SECTION("out of reach") { f.Snapshot.Reaches.clear(); REQUIRE(f.Verdict().Why == Skip::OutOfReach); }
    SECTION("busy with its own open order")
    {
        f.Put(OrderKind::Tactic, Stunner, OtherAdd, StunSpell, OrderState::Accepted, Now - 100);
        REQUIRE(f.Verdict().Why == Skip::BusyOwn);
    }
    SECTION("busy with an unfired group cooldown order")
    {
        f.Put(OrderKind::GroupCooldown, Stunner, ObjectGuid::Empty, 740, OrderState::Accepted, Now - 100);
        REQUIRE(f.Verdict().Why == Skip::BusyOtherKind);
    }
    SECTION("an unfired kick order does not make it busy")
    {
        f.Put(OrderKind::Kick, Stunner, OtherAdd, 1, OrderState::Accepted, Now - 100);
        REQUIRE(f.Verdict().Why == Skip::None);
    }
    SECTION("missed lately")
    {
        f.Put(OrderKind::Tactic, Stunner, OtherAdd, StunSpell, OrderState::Missed, Now - 1000);
        REQUIRE(f.Verdict().Why == Skip::MissedRecently);
    }
    SECTION("failed on this add lately")
    {
        f.Put(OrderKind::Tactic, Stunner, AddGuid, StunSpell, OrderState::Refused, Now - 1000);
        REQUIRE(f.Verdict().Why == Skip::RetryHold);
    }
    SECTION("spell dead")
    {
        for (uint32 i = 0; i < BotTacticPlan::Lane::DeadSpellFires; ++i)
        {
            BotOrder::Order& order = f.Put(OrderKind::Tactic, Stunner, OtherAdd, StunSpell, OrderState::Fired, Now - 60000);
            f.Lane.Outcome(Stunner, OtherAdd, Verb::Stun, false, Reason::NoOutcome, Now - 60000);
            (void)order;
        }
        // The missed records fall outside the miss hold but the lane keeps the spell's results.
        REQUIRE(f.Lane.SpellDead(StunSpell));
        REQUIRE(f.Verdict().Why == Skip::SpellDead);
    }
    REQUIRE(f.Consistent());
}

TEST_CASE("tactic gap: the verbs tried and the closest verdict over them", "[bottacticgap]")
{
    Fixture f;
    f.Snapshot.Rules.push_back({ Verb::Grip, 1, 0 });
    BotTacticPlan::Agent gripper;
    gripper.Bot = Gripper;
    gripper.Name = "gripper";
    gripper.Roles = 1;
    gripper.Abilities = { { Verb::Grip, GripSpell, 0, 0 } };
    f.Snapshot.Agents.push_back(gripper);
    f.Snapshot.Reaches.push_back({ Gripper, AddGuid, GripSpell, true, 0 });

    SECTION("stun diminished: no stun is tried, the stunner has nothing left")
    {
        f.Snapshot.Adds[0].DrStun = 2;
        f.Snapshot.Agents[1].Abilities[0].CooldownLeftMs = 3000;
        BotTacticPlan::Gap const gap = BotTacticPlan::ExplainGap(f.Snapshot, f.Lane, f.Config, f.Snapshot.Adds[0]);
        REQUIRE(gap.Verbs == std::vector<Verb>{ Verb::Grip });
        REQUIRE(gap.Agents.size() == 2);
        REQUIRE(gap.Agents[0].Verdict.Why == Skip::NoAbility);
        REQUIRE(gap.Agents[1].Verdict.Why == Skip::Cooldown);
        REQUIRE(gap.Agents[1].Verdict.CooldownLeftMs == 3000);
    }
    SECTION("a grip landed lately: the gripper waits on the displace hold")
    {
        f.Snapshot.Agents[0].Abilities[0].CooldownLeftMs = 30000;
        BotOrder::Order& grip = f.Put(OrderKind::Tactic, Stunner, AddGuid, GripSpell, OrderState::Landed, Now - 1000);
        grip.Tactic.Verb = Verb::Grip;
        BotTacticPlan::Gap const gap = BotTacticPlan::ExplainGap(f.Snapshot, f.Lane, f.Config, f.Snapshot.Adds[0]);
        REQUIRE(gap.Displaced);
        REQUIRE(gap.Agents[0].Verdict.Why == Skip::Cooldown);
        REQUIRE(gap.Agents[0].Kind == Verb::Stun);
        REQUIRE(gap.Agents[1].Verdict.Why == Skip::DisplaceHold);
    }
    REQUIRE(f.Consistent());
}
