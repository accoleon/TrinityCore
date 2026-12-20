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
#include "BotKickPlanner.h"

using namespace BotKickPlan;

namespace
{
    /// The kick records of a lane, in issue order.
    std::vector<Order> Kicks(Lane const& lane)
    {
        std::vector<Order> out;
        for (Order const& order : lane.Orders())
            out.push_back(order);
        return out;
    }
}

namespace
{
    ObjectGuid Guid(uint64 low)
    {
        ObjectGuid guid;
        guid.SetRawValue(1, low);
        return guid;
    }

    ObjectGuid const Party = Guid(900);
    ObjectGuid const Shivercore = Guid(500);
    ObjectGuid const Shivercore2 = Guid(501);
    constexpr uint32 Shroud = 1235829;
    constexpr uint32 Now = 100000;

    Kicker MakeKicker(uint64 low, uint8 rank, uint32 cooldownLeft = 0, uint32 cooldown = 15000)
    {
        Kicker kicker;
        kicker.Group = Party;
        kicker.Bot = Guid(low);
        kicker.Name = "k" + std::to_string(low);
        kicker.Rank = rank;
        kicker.KickSpell = 47528;
        kicker.CooldownLeftMs = cooldownLeft;
        kicker.CooldownMs = cooldown;
        return kicker;
    }

    Reach InRange(uint64 low, ObjectGuid caster)
    {
        Reach reach;
        reach.Bot = Guid(low);
        reach.Caster = caster;
        reach.InRange = true;
        return reach;
    }

    Need OpenCast(ObjectGuid caster, uint64 castId, uint32 remaining, uint8 danger = 4)
    {
        Need need;
        need.Group = Party;
        need.Caster = caster;
        need.CasterEntry = 244759;
        need.Spell = Shroud;
        need.CastId = Guid(castId);
        need.StartMs = Now;
        need.EndMs = Now + remaining;
        need.Danger = danger;
        return need;
    }

    Need Predicted(ObjectGuid caster, uint32 due, uint32 castTime = 3000, uint8 danger = 4)
    {
        Need need = OpenCast(caster, 0, 0, danger);
        need.CastId = ObjectGuid();
        need.StartMs = Now + due;
        need.EndMs = Now + due + castTime;
        return need;
    }

    Snapshot Base()
    {
        Snapshot snapshot;
        snapshot.NowMs = Now;
        snapshot.Kickers = { MakeKicker(1, 0), MakeKicker(2, 1), MakeKicker(3, 2) };
        for (uint64 low : { 1, 2, 3 })
        {
            snapshot.Reaches.push_back(InRange(low, Shivercore));
            snapshot.Reaches.push_back(InRange(low, Shivercore2));
        }
        snapshot.AliveCasters = { Shivercore, Shivercore2 };
        return snapshot;
    }
}

TEST_CASE("Kick planner: an open cast goes to the first kicker in rank", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(1));
    REQUIRE(plan[0].Kick.CastId == Guid(11));
    REQUIRE(plan[0].Kick.DeadlineMs == Now + 2500 - 350);
}

TEST_CASE("Kick planner: a kicker whose interrupt is not back in time is passed over", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers[0].CooldownLeftMs = 5000;
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(2));
}

TEST_CASE("Kick planner: a kicker out of reach is passed over; a step-in arrives in time or not at all", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Reaches.clear();
    Reach far;
    far.Bot = Guid(1);
    far.Caster = Shivercore;
    far.StepIn = true;
    far.TravelMs = 2800;
    Reach near = far;
    near.Bot = Guid(2);
    near.TravelMs = 800;
    snapshot.Reaches = { far, near };
    snapshot.Needs = { OpenCast(Shivercore, 11, 3000) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(2));
    REQUIRE(plan[0].Kick.StepIn);
}

TEST_CASE("Kick planner: consecutive casts of one caster rotate through the kickers", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2000), Predicted(Shivercore, 8000) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    std::vector<Order> plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 2);
    REQUIRE(plan[0].Bot == Guid(1));
    REQUIRE(plan[1].Bot == Guid(2));   // kicker 1's interrupt (15 s) is not back for the cast 8 s later
    REQUIRE(plan[1].Kick.CastId.IsEmpty());
    board.Commit(plan, Now);
    REQUIRE(Kicks(board)[0].Kick.Ordinal == 1);
    REQUIRE(Kicks(board)[1].Kick.Ordinal == 2);

    // Next pass: both needs are covered.
    REQUIRE(PlanKicks(snapshot, board, Config()).empty());
}

TEST_CASE("Kick board: a predicted order binds when its cast opens and is fired, then landed", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { Predicted(Shivercore, 1000) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    uint64 const id = Kicks(board)[0].Id;
    REQUIRE(boardOrders.Ack(id, OrderReason::None, Now + 50));

    snapshot.NowMs = Now + 1100;
    snapshot.Needs = { OpenCast(Shivercore, 12, 2900) };
    snapshot.Needs[0].EndMs = Now + 1100 + 2900;
    snapshot.OpenCasts = { Guid(12) };
    board.Sweep(snapshot, Config());
    REQUIRE(board.Find(id)->Kick.CastId == Guid(12));
    REQUIRE(board.Find(id)->State == OrderState::Accepted);
    REQUIRE(PlanKicks(snapshot, board, Config()).empty());

    board.Outcome(Guid(1), "k1", Shivercore, 244759, Guid(12), Shroud, 47528, OrderReason::None, Now + 3300);
    REQUIRE(board.Find(id)->State == OrderState::Landed);
    // The cast site's own Fire after the instant kick's effect: no second record.
    board.Fire(Guid(1), "k1", Shivercore, 244759, Guid(12), Shroud, 47528, Now + 3300);
    REQUIRE(Kicks(board).size() == 1);

    std::vector<Change> const changes = boardOrders.TakeChanges();
    REQUIRE(changes.size() == 4);   // issued, accepted, fired, landed
    REQUIRE(changes[2].State == OrderState::Fired);
    REQUIRE(changes[3].State == OrderState::Landed);
}

TEST_CASE("Kick planner: a SmartAI timer's cast is ordered within the lead of its due time", "[botkick]")
{
    Snapshot snapshot = Base();
    Need need = Predicted(Shivercore, 2400, 3500);
    need.Timer = true;
    snapshot.Needs = { need };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    REQUIRE(PlanKicks(snapshot, board, Config()).empty());

    // A melee kicker out of reach is ordered its walk earlier.
    snapshot.Reaches.clear();
    Reach walk;
    walk.Bot = Guid(1);
    walk.Caster = Shivercore;
    walk.StepIn = true;
    walk.TravelMs = 1800;
    snapshot.Reaches = { walk };
    std::vector<Order> plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Kick.StepIn);

    snapshot = Base();
    snapshot.NowMs = Now + 1700;
    snapshot.Needs = { need };
    plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(1));
    REQUIRE(plan[0].Kick.CastId.IsEmpty());

    // Before its lead the heal's kicker is held for it: a damage cast ending first goes to the next kicker.
    snapshot = Base();
    snapshot.Needs = { need, OpenCast(Shivercore2, 21, 2000, 4) };
    snapshot.Needs[0].Danger = 2;
    plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Target == Shivercore2);
    REQUIRE(plan[0].Bot == Guid(2));

    // A boss event's prediction is ordered as soon as it is listed.
    snapshot = Base();
    snapshot.Needs = { Predicted(Shivercore, 2400, 3500) };
    REQUIRE(PlanKicks(snapshot, board, Config()).size() == 1);
}

TEST_CASE("Kick board: a predicted order follows its cast's later due time, then binds", "[botkick]")
{
    Snapshot snapshot = Base();
    Need need = Predicted(Shivercore, 500, 3500);
    need.Timer = true;
    snapshot.Needs = { need };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    REQUIRE(Kicks(board).size() == 1);
    uint64 const id = Kicks(board)[0].Id;
    REQUIRE(boardOrders.Ack(id, OrderReason::None, Now + 20));

    // The caster's other cast holds the timer back: past the old due time plus the slack, the timeline still expects it.
    snapshot.NowMs = Now + 2600;
    snapshot.Needs[0].StartMs = Now + 3200;
    snapshot.Needs[0].EndMs = Now + 3200 + 3500;
    board.Sweep(snapshot, Config());
    REQUIRE(board.Find(id)->State == OrderState::Accepted);
    REQUIRE(board.Find(id)->Kick.DueMs == Now + 3200);
    REQUIRE(PlanKicks(snapshot, board, Config()).empty());

    snapshot.NowMs = Now + 3250;
    snapshot.Needs = { OpenCast(Shivercore, 14, 3450) };
    snapshot.Needs[0].EndMs = Now + 3250 + 3450;
    snapshot.OpenCasts = { Guid(14) };
    board.Sweep(snapshot, Config());
    REQUIRE(board.Find(id)->Kick.CastId == Guid(14));
    REQUIRE(board.Find(id)->State == OrderState::Accepted);
    REQUIRE(Kicks(board).size() == 1);
}

TEST_CASE("Kick board: a predicted order the timeline no longer lists is not cast past the slack", "[botkick]")
{
    Snapshot snapshot = Base();
    Need need = Predicted(Shivercore, 500, 3500);
    need.Timer = true;
    snapshot.Needs = { need };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    uint64 const id = Kicks(board)[0].Id;
    REQUIRE(boardOrders.Ack(id, OrderReason::None, Now + 20));

    snapshot.NowMs = Now + 2600;
    snapshot.Needs.clear();
    board.Sweep(snapshot, Config());
    REQUIRE(board.Find(id)->State == OrderState::Cancelled);
    REQUIRE(board.Find(id)->Why == OrderReason::NotCast);
}

TEST_CASE("Kick board: a refusal is reassigned to the next kicker in rank", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    snapshot.OpenCasts = { Guid(11) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    uint64 const first = Kicks(board)[0].Id;
    REQUIRE(boardOrders.Ack(first, OrderReason::Stunned, Now + 50));

    snapshot.NowMs = Now + 100;
    board.Sweep(snapshot, Config());
    std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(2));
    REQUIRE(plan[0].Replaces == first);
    REQUIRE(plan[0].Attempt == 1);
}

TEST_CASE("Kick board: a fired kick with the cast still running past the grace is missed and reassigned", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    snapshot.OpenCasts = { Guid(11) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    uint64 const first = Kicks(board)[0].Id;
    boardOrders.Ack(first, OrderReason::None, Now + 10);
    board.Fire(Guid(1), "k1", Shivercore, 244759, Guid(11), Shroud, 47528, Now + 20);

    snapshot.NowMs = Now + 100;
    board.Sweep(snapshot, Config());
    REQUIRE(board.Find(first)->State == OrderState::Fired);
    REQUIRE(PlanKicks(snapshot, board, Config()).empty());   // within the grace: no backup

    snapshot.NowMs = Now + 200;
    board.Sweep(snapshot, Config());
    REQUIRE(board.Find(first)->State == OrderState::Missed);
    REQUIRE(board.Find(first)->Why == OrderReason::NoOutcome);
    std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(2));
}

TEST_CASE("Kick board: an unanswered order is refused{unknown}; a gone cast cancels; a passed deadline expires", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500), OpenCast(Shivercore2, 21, 600) };
    snapshot.OpenCasts = { Guid(11), Guid(21) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    REQUIRE(Kicks(board).size() == 2);
    uint64 const a = Kicks(board)[0].Id;   // Shivercore2's, the earlier end
    uint64 const b = Kicks(board)[1].Id;
    REQUIRE(board.Find(a)->Target == Shivercore2);
    boardOrders.Ack(a, OrderReason::None, Now + 10);

    snapshot.NowMs = Now + 400;
    snapshot.OpenCasts = { Guid(21) };   // Shivercore's cast ended
    board.Sweep(snapshot, Config());
    REQUIRE(board.Find(b)->State == OrderState::Cancelled);
    REQUIRE(board.Find(b)->Why == OrderReason::CastEnded);
    REQUIRE(board.Find(a)->State == OrderState::Expired);   // deadline Now + 250

    Snapshot fresh = Base();
    fresh.Needs = { OpenCast(Shivercore, 13, 2500) };
    fresh.OpenCasts = { Guid(13) };
    BotOrder::Board otherOrders;
    State otherState;
    Lane other(otherOrders, otherState);
    other.Commit(PlanKicks(fresh, other, Config()), Now);
    fresh.NowMs = Now + 450;
    other.Sweep(fresh, Config());
    REQUIRE(Kicks(other)[0].State == OrderState::Refused);
    REQUIRE(Kicks(other)[0].Why == OrderReason::Unknown);
}

TEST_CASE("Kick board: a kick with no order is recorded fired, own; a landed interrupt cancels the other open orders", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    snapshot.OpenCasts = { Guid(11) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    uint64 const ordered = Kicks(board)[0].Id;
    boardOrders.Ack(ordered, OrderReason::None, Now + 10);

    board.Outcome(Guid(3), "k3", Shivercore, 244759, Guid(11), Shroud, 2139, OrderReason::None, Now + 20);
    REQUIRE(Kicks(board).size() == 2);
    Order const own = Kicks(board)[1];
    REQUIRE(own.Bot == Guid(3));
    REQUIRE(own.State == OrderState::Landed);
    REQUIRE(board.Find(ordered)->State == OrderState::Cancelled);
    REQUIRE(board.Find(ordered)->Why == OrderReason::OtherInterrupt);
    std::vector<Change> const changes = boardOrders.TakeChanges();
    bool sawOwnFired = false;
    for (Change const& change : changes)
        if (change.Bot == Guid(3) && change.State == OrderState::Fired && change.Why == OrderReason::Own)
            sawOwnFired = true;
    REQUIRE(sawOwnFired);
}

TEST_CASE("Kick board: a kick's second interrupt effect after it landed opens no record", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    snapshot.OpenCasts = { Guid(11) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    uint64 const id = Kicks(board)[0].Id;
    boardOrders.Ack(id, OrderReason::None, Now + 10);
    board.Outcome(Guid(1), "k1", Shivercore, 244759, Guid(11), Shroud, 47528, OrderReason::None, Now + 20);
    board.Outcome(Guid(1), "k1", Shivercore, 244759, ObjectGuid(), 0, 47528, OrderReason::NotCasting, Now + 20);
    board.Fire(Guid(1), "k1", Shivercore, 244759, Guid(11), Shroud, 47528, Now + 20);
    board.Outcome(Guid(1), "k1", Shivercore, 244759, ObjectGuid(), 0, 32747, OrderReason::NotCasting, Now + 280);
    REQUIRE(Kicks(board).size() == 1);
    REQUIRE(board.Find(id)->State == OrderState::Landed);
}

TEST_CASE("Kick board: a kick at a cast that already ended is one record, fired then missed", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    snapshot.OpenCasts = { Guid(11) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    uint64 const id = Kicks(board)[0].Id;
    boardOrders.Ack(id, OrderReason::None, Now + 10);
    board.Outcome(Guid(1), "k1", Shivercore, 244759, ObjectGuid(), 0, 47528, OrderReason::NotCasting, Now + 30);
    board.Fire(Guid(1), "k1", Shivercore, 244759, Guid(11), Shroud, 47528, Now + 30);
    REQUIRE(Kicks(board).size() == 1);
    REQUIRE(board.Find(id)->State == OrderState::Missed);
    REQUIRE(board.Find(id)->Why == OrderReason::NotCasting);

    BotOrder::Board ownOrders;
    State ownState;
    Lane own(ownOrders, ownState);
    own.Outcome(Guid(3), "k3", Shivercore, 244759, ObjectGuid(), 0, 2139, OrderReason::NotCasting, Now + 40);
    own.Fire(Guid(3), "k3", Shivercore, 244759, Guid(11), Shroud, 2139, Now + 40);
    REQUIRE(Kicks(own).size() == 1);
    REQUIRE(Kicks(own)[0].State == OrderState::Missed);
}

TEST_CASE("Kick board: a human's landed kick is the human's own record and cancels the bot's order on the cast", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    snapshot.OpenCasts = { Guid(11) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Commit(PlanKicks(snapshot, board, Config()), Now);
    uint64 const ordered = Kicks(board)[0].Id;
    REQUIRE(boardOrders.Ack(ordered, OrderReason::None, Now + 50));

    // The human (no kicker of the snapshot) kicks first.
    ObjectGuid const human = Guid(77);
    board.Outcome(human, "Accoleon", Shivercore, 244759, Guid(11), Shroud, 1766, OrderReason::None, Now + 300);
    REQUIRE(board.Find(ordered)->State == OrderState::Cancelled);
    REQUIRE(board.Find(ordered)->Why == OrderReason::OtherInterrupt);
    std::vector<Order> const kicks = Kicks(board);
    REQUIRE(kicks.size() == 2);
    REQUIRE(kicks[1].Bot == human);
    REQUIRE(kicks[1].State == OrderState::Landed);
    REQUIRE(kicks[1].Kick.CastId == Guid(11));

    // The cast is over: no order is issued for it, and no bot kick is left open on it.
    snapshot.NowMs = Now + 400;
    snapshot.Needs.clear();
    snapshot.OpenCasts.clear();
    board.Sweep(snapshot, Config());
    REQUIRE(PlanKicks(snapshot, board, Config()).empty());
    uint32 open = 0;
    for (Order const& order : board.Orders())
        if (IsOpen(order.State) && order.Bot != human)
            ++open;
    REQUIRE(open == 0);
}

TEST_CASE("Kick planner: of equal kickers in range, the one with fewer recent kicks takes the cast; a healer and a longer reach come after", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers[0].RangeYd = 5.0f;
    snapshot.Kickers[1].RangeYd = 5.0f;
    snapshot.Kickers[2].RangeYd = 30.0f;
    snapshot.Kickers[2].Healer = true;
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    // Kicker 1 (first in rank) landed a kick on another cast; its interrupt is back (a long cast later).
    board.Outcome(Guid(1), "k1", Shivercore2, 244759, Guid(10), Shroud, 6552, OrderReason::None, Now - 1000);
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(2));

    // With kicker 2 on cooldown the first in rank takes it, not the healer's longer reach.
    snapshot.Kickers[1].CooldownLeftMs = 9000;
    std::vector<Order> const plan2 = PlanKicks(snapshot, board, Config());
    REQUIRE(plan2.size() == 1);
    REQUIRE(plan2[0].Bot == Guid(1));
}

TEST_CASE("Kick planner: the healer's interrupt is kept for heal, control and deadly casts, and a damage cast no one else takes", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers[0].CooldownLeftMs = 9000;
    snapshot.Kickers[1].CooldownLeftMs = 9000;
    snapshot.Kickers[2].Healer = true;
    snapshot.Kickers[2].RangeYd = 30.0f;
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    // A cast of no danger (5) the others cannot take: no order, the healer passed over as kept.
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500, 5) };
    std::vector<Unassigned> unassigned;
    REQUIRE(PlanKicks(snapshot, board, Config(), &unassigned).empty());
    REQUIRE(unassigned.size() == 1);
    REQUIRE(unassigned[0].Why.find("k3:healer_kept") != std::string::npos);
    // A damage cast (danger 4) the others cannot take: the healer in range takes it.
    snapshot.Needs = { OpenCast(Shivercore, 13, 2500, 4) };
    {
        std::vector<Order> const fallback = PlanKicks(snapshot, board, Config());
        REQUIRE(fallback.size() == 1);
        REQUIRE(fallback[0].Bot == Guid(3));
    }
    // The same cast with a non-healer's interrupt back: the non-healer takes it.
    snapshot.Kickers[0].CooldownLeftMs = 0;
    snapshot.Needs = { OpenCast(Shivercore, 14, 2500, 4) };
    {
        std::vector<Order> const first = PlanKicks(snapshot, board, Config());
        REQUIRE(first.size() == 1);
        REQUIRE(first[0].Bot != Guid(3));
    }
    snapshot.Kickers[0].CooldownLeftMs = 9000;
    // A heal (danger 2): the healer takes it.
    snapshot.Needs = { OpenCast(Shivercore, 12, 2500, 2) };
    std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(3));
}
