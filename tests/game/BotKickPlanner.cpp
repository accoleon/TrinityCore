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
    REQUIRE(plan[0].Kick.DeadlineMs == Now + 2500 - Config().MinRemainingMs);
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
    far.TravelMs = 3001 - 2 * BotTurn::LengthMs();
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

TEST_CASE("Kick board: a member too far to walk in is asked again once it stands in reach", "[botkick]")
{
    for (bool const arrives : { false, true })
    {
        Snapshot snapshot = Base();
        snapshot.Kickers.resize(1);
        snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
        snapshot.OpenCasts = { Guid(11) };
        for (Reach& reach : snapshot.Reaches)
        {
            reach.InRange = false;
            reach.StepIn = true;
        }
        BotOrder::Board boardOrders;
        State boardState;
        Lane board(boardOrders, boardState);
        board.Commit(PlanKicks(snapshot, board, Config()), Now);
        REQUIRE(Kicks(board).size() == 1);
        uint64 const first = Kicks(board)[0].Id;
        REQUIRE(Kicks(board)[0].Kick.StepIn);
        REQUIRE(boardOrders.Ack(first, OrderReason::Range, Now + 50));

        snapshot.NowMs = Now + 100;
        for (Reach& reach : snapshot.Reaches)
            reach.InRange = arrives;
        board.Sweep(snapshot, Config());
        std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
        REQUIRE(plan.size() == (arrives ? 1u : 0u));
        if (arrives)
            REQUIRE(plan[0].Bot == Guid(1));
    }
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

    snapshot.NowMs = Now + 599;
    snapshot.OpenCasts = { Guid(21) };   // Shivercore's cast ended
    board.Sweep(snapshot, Config());
    REQUIRE(board.Find(b)->State == OrderState::Cancelled);
    REQUIRE(board.Find(b)->Why == OrderReason::CastEnded);
    REQUIRE(board.Find(a)->State == OrderState::Expired);   // its deadline is a turn before Now + 600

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

TEST_CASE("Kick planner: a longer interrupt is kept while a caster stands where only it reaches, else the kickers share the casts", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0), MakeKicker(2, 1, 0, 12000) };
    snapshot.Kickers[0].RangeYd = 5.0f;
    snapshot.Kickers[1].RangeYd = 30.0f;
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    board.Outcome(Guid(1), "k1", Shivercore2, 244759, Guid(10), Shroud, 6552, OrderReason::None, Now - 1000);
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    std::vector<Order> plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(2));

    // A second caster out of the short interrupt's reach: the long one stays for it.
    snapshot.Reaches[1].InRange = false;
    snapshot.Needs.push_back(OpenCast(Shivercore2, 12, 3500));
    plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 2);
    REQUIRE(plan[0].Bot == Guid(1));
    REQUIRE(plan[1].Bot == Guid(2));
    // One spent interrupt of each: the one that comes back sooner is asked first.
    board.Outcome(Guid(2), "k2", Shivercore2, 244759, Guid(13), Shroud, 57994, OrderReason::None, Now - 1000);
    snapshot.Needs.pop_back();
    plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(2));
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

TEST_CASE("Kick planner: with one interrupt left the cast that costs the party more is kicked, whatever its danger rank or end", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers[1].CooldownLeftMs = 9000;
    snapshot.Kickers[2].CooldownLeftMs = 9000;
    Need damage = OpenCast(Shivercore, 11, 2000, 4);
    damage.Cost = 0.3f;
    Need heal = OpenCast(Shivercore2, 12, 3000, 4);
    heal.Cost = 1.4f;
    snapshot.Needs = { damage, heal };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Target == Shivercore2);
    REQUIRE(plan[0].Kick.Cost == 1.4f);

    // Costs less than a tenth of a health apart: the danger rank decides.
    snapshot.Needs[0].Cost = 1.38f;
    snapshot.Needs[0].Danger = 1;
    std::vector<Order> const plan2 = PlanKicks(snapshot, board, Config());
    REQUIRE(plan2.size() == 1);
    REQUIRE(plan2[0].Target == Shivercore);
}

TEST_CASE("Kick planner: an interrupt that comes back in the last moments of the cast is not counted on", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers.resize(1);
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    Config const config;
    uint32 const lastWindow = 2500 - config.MinRemainingMs;
    snapshot.Kickers[0].CooldownLeftMs = lastWindow - config.ReadyMarginMs + 50;
    REQUIRE(PlanKicks(snapshot, board, config).empty());
    snapshot.Kickers[0].CooldownLeftMs = lastWindow - config.ReadyMarginMs - 50;
    REQUIRE(PlanKicks(snapshot, board, config).size() == 1);
}

TEST_CASE("Kick planner: a cast's cost is its damage, the deaths it causes, and the time its healing takes to deal again", "[botkick]")
{
    CastCostTerms terms;
    REQUIRE(CastCost(terms) == 0.0f);

    terms.DamageHealths = 0.6;
    REQUIRE(CastCost(terms) == Catch::Approx(0.6f));
    terms.UnknownDamage = true;         // a projection exists: the fixed amount is not added
    REQUIRE(CastCost(terms) == Catch::Approx(0.6f));
    terms.Deaths = 2;
    REQUIRE(CastCost(terms) == Catch::Approx(2.6f));

    CastCostTerms heal;
    heal.Healed = 20'000'000.0;
    float const unmeasured = CastCost(heal);
    REQUIRE(unmeasured > 0.0f);
    heal.PartyDps = 2'000'000.0;
    heal.LossPerSec = 0.2;
    REQUIRE(CastCost(heal) == Catch::Approx(2.0f));
    heal.Healed = 1e12;                 // bounded
    REQUIRE(CastCost(heal) == Catch::Approx(10.0f));

    CastCostTerms unknown;
    unknown.UnknownDamage = true;
    CastCostTerms control;
    control.Controls = true;
    REQUIRE(CastCost(unknown) > 0.0f);
    REQUIRE(CastCost(control) > CastCost(unknown));
}

TEST_CASE("Kick planner: a standing kicker holds the kick for part of the cast, a moving one and a channel's do not", "[botkick]")
{
    REQUIRE(KickHoldMs(3500, false, false) == 1500);
    REQUIRE(KickHoldMs(1500, false, false) == 200);
    REQUIRE(KickHoldMs(0, false, false) == 0);
    REQUIRE(KickHoldMs(3500, true, false) == 0);
    REQUIRE(KickHoldMs(3500, false, true) == 0);
    // Another kicker's interrupt still fits after the hold.
    for (uint32 castMs : { 1300u, 1500u, 2500u, 6000u })
        REQUIRE(castMs - KickHoldMs(castMs, false, false) >= Config().StallMs + 250);
}

namespace
{
    /// \a orders with every record accepted by its bot.
    void AcceptAll(BotOrder::Board& orders)
    {
        for (Order& order : orders.Of(OrderKind::Kick))
            if (order.State == OrderState::Issued)
                orders.Ack(order.Id, OrderReason::None, Now);
    }

    void PlanInto(Snapshot const& snapshot, Lane& lane)
    {
        lane.Sweep(snapshot, Config());
        lane.Commit(PlanKicks(snapshot, lane, Config()), snapshot.NowMs);
    }

    Reach OutOfReach(uint64 low, ObjectGuid caster)
    {
        Reach reach = InRange(low, caster);
        reach.InRange = false;
        return reach;
    }
}

TEST_CASE("Kick planner: an open cast whose kicker left its reach goes to a member that can kick now", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { OpenCast(Shivercore, 11, 2500) };
    snapshot.OpenCasts = { Guid(11) };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    PlanInto(snapshot, board);
    AcceptAll(boardOrders);
    REQUIRE(Kicks(board).size() == 1);
    REQUIRE(Kicks(board)[0].Bot == Guid(1));

    SECTION("in reach with its interrupt ready: it keeps the order")
    {
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).size() == 1);
        REQUIRE(CanKickNow(snapshot, Kicks(board)[0], Config()));
    }
    SECTION("out of reach: the next member in reach takes it and the first order is cancelled")
    {
        snapshot.Reaches[0] = OutOfReach(1, Shivercore);
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).size() == 2);
        REQUIRE(Kicks(board)[0].State == OrderState::Cancelled);
        REQUIRE(Kicks(board)[1].Bot == Guid(2));
        REQUIRE(Kicks(board)[1].Attempt == 1);
        REQUIRE(Kicks(board)[1].Replaces == Kicks(board)[0].Id);
    }
    SECTION("a predicted cast's kicker that stands away is replaced before the cast opens")
    {
        BotOrder::Board ahead;
        State aheadState;
        Lane lane(ahead, aheadState);
        snapshot.Needs = { Predicted(Shivercore, 600) };
        snapshot.OpenCasts.clear();
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).back().Bot == Guid(1));
        snapshot.Reaches[0] = OutOfReach(1, Shivercore);
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 2);
        REQUIRE(Kicks(lane).back().Bot == Guid(2));
        REQUIRE(Kicks(lane).front().State == OrderState::Cancelled);
    }
    SECTION("its interrupt is not back: the same")
    {
        snapshot.Kickers[0].CooldownLeftMs = 900;
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).back().Bot == Guid(2));
    }
    SECTION("its bot is held off the press: the next member takes it")
    {
        for (Order& order : boardOrders.Of(OrderKind::Kick))
            order.Kick.Blocked = true;
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).back().Bot == Guid(2));
    }
    SECTION("out of reach with nobody in reach: one whose walk arrives takes it")
    {
        snapshot.Reaches[0] = OutOfReach(1, Shivercore);
        snapshot.Reaches[2] = OutOfReach(2, Shivercore);
        snapshot.Reaches[4] = OutOfReach(3, Shivercore);
        snapshot.Reaches[4].StepIn = true;
        snapshot.Reaches[4].TravelMs = 800;
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).back().Bot == Guid(3));
        REQUIRE(Kicks(board).back().Kick.StepIn);
    }
    SECTION("nobody else can kick now: it keeps the order")
    {
        snapshot.Reaches[0] = OutOfReach(1, Shivercore);
        snapshot.Kickers[1].CooldownLeftMs = 100;
        snapshot.Reaches[4] = OutOfReach(3, Shivercore);
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).size() == 1);
        REQUIRE(Kicks(board)[0].State == OrderState::Accepted);
    }
    SECTION("the healer takes a damage cast over only near its end")
    {
        snapshot.Reaches[0] = OutOfReach(1, Shivercore);
        snapshot.Kickers[1].Healer = true;
        snapshot.Reaches[4] = OutOfReach(3, Shivercore);
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).size() == 1);
        snapshot.NowMs = Now + 1200;
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).back().Bot == Guid(2));
    }
    SECTION("in reach and ready, but the cast is nearly over: its bot does not kick, another does")
    {
        snapshot.NowMs = Now + 1900;
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).back().Bot == Guid(2));
        AcceptAll(boardOrders);
        // The second one has its turn first: the cast does not change hands again.
        for (uint32 at : { 1900u + BotTurn::LengthMs(), 1899u + 2 * BotTurn::LengthMs() })
        {
            snapshot.NowMs = Now + at;
            PlanInto(snapshot, board);
            REQUIRE(Kicks(board).size() == 2);
            REQUIRE(Kicks(board).back().State == OrderState::Accepted);
        }
    }
    SECTION("a cast changes hands a few times at most")
    {
        for (uint32 i = 0; i < 8; ++i)
        {
            uint64 const holder = Kicks(board).back().Bot == Guid(1) ? 1 : 2;
            snapshot.Reaches[0] = holder == 1 ? OutOfReach(1, Shivercore) : InRange(1, Shivercore);
            snapshot.Reaches[2] = holder == 2 ? OutOfReach(2, Shivercore) : InRange(2, Shivercore);
            snapshot.Reaches[4] = OutOfReach(3, Shivercore);
            PlanInto(snapshot, board);
            AcceptAll(boardOrders);
        }
        REQUIRE(Kicks(board).back().Attempt == Config().MaxHandOvers);
    }
}

TEST_CASE("Kick planner: a kicker whose interrupt or walk ends in time keeps the stops off its cast", "[botkick]")
{
    Snapshot snapshot = Base();
    Order order;
    order.Bot = Guid(1);
    order.Target = Shivercore;
    order.Kick.EndMs = Now + 1550;
    order.IssuedMs = Now - 1000;
    REQUIRE(KicksInTime(snapshot, order, Config()));
    snapshot.Kickers[0].CooldownLeftMs = 500;
    REQUIRE(KicksInTime(snapshot, order, Config()));
    REQUIRE_FALSE(CanKickNow(snapshot, order, Config()));
    snapshot.Kickers[0].CooldownLeftMs = 600;
    REQUIRE_FALSE(KicksInTime(snapshot, order, Config()));
    snapshot.Kickers[0].CooldownLeftMs = 0;
    snapshot.Reaches[0].InRange = false;
    REQUIRE_FALSE(KicksInTime(snapshot, order, Config()));
    snapshot.Reaches[0].StepIn = true;
    snapshot.Reaches[0].TravelMs = 400;
    REQUIRE(KicksInTime(snapshot, order, Config()));
    order.Kick.Blocked = true;
    REQUIRE_FALSE(KicksInTime(snapshot, order, Config()));
    order.Kick.Blocked = false;
    snapshot.Kickers[0].Alive = false;
    REQUIRE_FALSE(KicksInTime(snapshot, order, Config()));
}

TEST_CASE("Kick planner: a kicker held for a predicted cast kicks an open one that costs as much, not one that costs less", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0) };
    snapshot.Needs = { Predicted(Shivercore, 3000) };
    snapshot.Needs[0].Cost = 0.5f;
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    PlanInto(snapshot, board);
    AcceptAll(boardOrders);
    REQUIRE(Kicks(board).size() == 1);

    snapshot.Needs.push_back(OpenCast(Shivercore2, 12, 2500));
    snapshot.OpenCasts = { Guid(12) };
    SECTION("as much")
    {
        snapshot.Needs[1].Cost = 0.5f;
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).back().Kick.CastId == Guid(12));
        // One interrupt, one order: the predicted one is given up.
        REQUIRE(Kicks(board).front().State == OrderState::Cancelled);
        REQUIRE(Kicks(board).front().Why == OrderReason::OtherOrder);
    }
    SECTION("less")
    {
        snapshot.Needs[1].Cost = 0.2f;
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).size() == 1);
    }
}

TEST_CASE("Kick planner: a kicker held for a caster's expected cast kicks the heal that caster began instead", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0) };
    snapshot.Needs = { Predicted(Shivercore, 3000) };
    snapshot.Needs[0].Cost = 1.5f;
    snapshot.Needs[0].Danger = 1;
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    PlanInto(snapshot, board);
    AcceptAll(boardOrders);
    REQUIRE(Kicks(board).size() == 1);

    SECTION("a heal of the same caster")
    {
        snapshot.Needs.push_back(OpenCast(Shivercore, 12, 2500));
        snapshot.OpenCasts = { Guid(12) };
        snapshot.Needs[1].Spell = snapshot.Needs[0].Spell + 1;
        snapshot.Needs[1].Danger = 2;
        snapshot.Needs[1].Cost = 0.2f;
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).back().Kick.CastId == Guid(12));
        REQUIRE(Kicks(board).front().State == OrderState::Cancelled);
    }
    SECTION("a plain damage cast of it, and a heal of another caster, leave the grave one its kicker")
    {
        bool const other = GENERATE(false, true);
        snapshot.Needs.push_back(OpenCast(other ? Shivercore2 : Shivercore, 12, 2500));
        snapshot.OpenCasts = { Guid(12) };
        snapshot.Needs[1].Spell = snapshot.Needs[0].Spell + 1;
        snapshot.Needs[1].Danger = other ? 2 : 4;
        snapshot.Needs[1].Cost = 0.2f;
        PlanInto(snapshot, board);
        REQUIRE(Kicks(board).size() == 1);
    }
}

TEST_CASE("Kick planner: an open cast gets the kicker held for another caster's overdue one", "[botkick]")
{
    // one interrupt left; it is ordered on the first caster's cast that the timers put at now
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0) };
    Need predicted = Predicted(Shivercore, 0, 4000, 1);
    predicted.Cost = 4.0f;
    snapshot.Needs = { predicted };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    std::vector<Order> plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    board.Commit(plan, Now);
    // the second caster begins the same spell, which costs a little less at that moment
    Need open = OpenCast(Shivercore2, 21, 4000, 1);
    open.Cost = 3.6f;
    snapshot.Needs = { predicted, open };
    // the predicted cast that costs more keeps the kicker until it is overdue
    REQUIRE(PlanKicks(snapshot, board, Config()).empty());
    snapshot.NowMs = Now + 600;
    plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Kick.CastId == Guid(21));
    // and keeps it when overdue if it costs twice as much or more
    snapshot.Needs[1].Cost = 0.5f;
    REQUIRE(PlanKicks(snapshot, board, Config()).empty());
}

TEST_CASE("Kick planner: an area stop is used where more casts run than interrupts take", "[botkick]")
{
    REQUIRE(StopWorth({}, true) == 0.0f);
    REQUIRE(StopWorth({ { 0.5f, true }, { 0.5f, true } }, true) == 0.0f);          // the interrupts take both
    REQUIRE(StopWorth({ { 0.5f, false } }, true) == 0.0f);                          // one cast is a single-target stop's
    REQUIRE(StopWorth({ { 0.5f, false } }, false) == Catch::Approx(0.5f));
    REQUIRE(StopWorth({ { 0.7f, false } }, true) == Catch::Approx(0.7f));           // unless it costs most of a member's health
    float const mixed = StopWorth({ { 0.5f, false }, { 0.5f, true } }, true);
    REQUIRE(mixed > 0.5f);
    REQUIRE(mixed < StopWorth({ { 0.5f, false }, { 0.5f, false } }, true));
}

TEST_CASE("Kick planner: a slow stop goes before an interrupt that would leave it too late", "[botkick]")
{
    Config const config;
    // A cast of four seconds, a stop that takes 2.1 seconds: it can wait for 1875 ms at the most.
    CHECK_FALSE(StopBeforeKick(3.0f, 4000, 2100, 0, config));                       // the interrupt is able now
    CHECK_FALSE(StopBeforeKick(3.0f, 4000, 2100, 1500, config));
    CHECK(StopBeforeKick(3.0f, 4000, 2100, 2250, config));
    CHECK(StopBeforeKick(3.0f, 4000, 2100, UINT32_MAX, config));                    // nobody reaches the caster
    CHECK_FALSE(StopBeforeKick(3.0f, 2099 + BotTurn::LengthMs(), 2100, UINT32_MAX, config));              // the stop is too late itself
    CHECK_FALSE(StopBeforeKick(0.5f, 4000, 2100, UINT32_MAX, config));              // a lesser cast waits for its interrupt

    // A walk that comes no nearer hands the cast on; one that is under way or still closes does not.
    Approach walk;
    CHECK_FALSE(walk.Stuck(9.0f, false, 1000));
    CHECK_FALSE(walk.Stuck(7.0f, true, 1400));
    CHECK_FALSE(walk.Stuck(5.5f, true, 1800));
    CHECK_FALSE(walk.Stuck(5.5f, false, 2400));
    CHECK(walk.Stuck(5.4f, false, 2500));
    CHECK_FALSE(walk.Stuck(4.6f, false, 2600));

    // The stop is seen to have failed at 2300: a cast with time for an interrupt after that is left to it, a shorter one is kicked all the same.
    CHECK(LeftToStop(3500, 2300, config));
    CHECK_FALSE(LeftToStop(2300 + config.MinRemainingMs + 100, 2300, config));
    CHECK_FALSE(LeftToStop(2000, 2300, config));

    Snapshot snapshot = Base();
    Order order;
    order.Bot = Guid(1);
    order.Target = Shivercore;
    CHECK(KickerAbleMs(snapshot, order, config) == 0);
    snapshot.Kickers[0].CooldownLeftMs = 1950;
    CHECK(KickerAbleMs(snapshot, order, config) == 1950 + config.ReadyMarginMs);
    for (Reach& reach : snapshot.Reaches)
        reach.InRange = false;
    CHECK(KickerAbleMs(snapshot, order, config) == UINT32_MAX);
    for (Reach& reach : snapshot.Reaches)
    {
        reach.StepIn = true;
        reach.TravelMs = 3000;
    }
    CHECK(KickerAbleMs(snapshot, order, config) == 3000);
}

TEST_CASE("Kick planner: interrupts run short with two casters or more", "[botkick]")
{
    std::vector<uint32> const party = { 15000, 15000, 15000, 15000 };
    REQUIRE_FALSE(InterruptsShort(0, party));
    REQUIRE_FALSE(InterruptsShort(1, party));
    REQUIRE_FALSE(InterruptsShort(1, {}));
    REQUIRE(InterruptsShort(2, party));
    REQUIRE(InterruptsShort(4, party));
    REQUIRE_FALSE(InterruptsShort(2, std::vector<uint32>(20, 15000)));              // a raid's interrupts
}

TEST_CASE("Kick planner: an interrupt is kept for a heal that comes later", "[botkick]")
{
    BotOrder::Board orders;
    State state;
    Lane board(orders, state);
    Snapshot snapshot;
    snapshot.NowMs = Now;
    snapshot.AliveCasters = { Shivercore, Shivercore2 };
    snapshot.OpenCasts = { Guid(21) };
    snapshot.Kickers = { MakeKicker(1, 0), MakeKicker(2, 1) };
    snapshot.Reaches = { InRange(1, Shivercore), InRange(2, Shivercore) };
    Need heal;
    heal.Group = Party;
    heal.Caster = Shivercore2;
    heal.Spell = 77;
    heal.StartMs = Now + 9000;
    heal.EndMs = Now + 12500;
    heal.Danger = 2;
    heal.Cost = 1.2f;
    heal.Timer = true;
    heal.Ahead = true;
    Need bolt = OpenCast(Shivercore, 21, 2000);
    bolt.Cost = 0.4f;
    snapshot.Needs = { bolt, heal };

    // The heal's caster is out of everybody's reach now: one interrupt is kept for it, the other takes the bolt.
    std::vector<Order> plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Kick.CastId == Guid(21));

    // One interrupt alone is kept, and the bolt goes through.
    snapshot.Kickers = { MakeKicker(1, 0) };
    std::vector<Need const*> unheld;
    REQUIRE(PlanKicks(snapshot, board, Config(), nullptr, &unheld).empty());
    REQUIRE(unheld.empty());

    // The one whose interrupt is back only for the heal is kept, the ready one kicks the bolt.
    snapshot.Kickers = { MakeKicker(1, 0), MakeKicker(2, 1, 8000) };
    plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(1));

    // No interrupt is back in time: the heal is left to a stop.
    snapshot.Needs = { heal };
    snapshot.Kickers = { MakeKicker(1, 0, 14000) };
    REQUIRE(PlanKicks(snapshot, board, Config(), nullptr, &unheld).empty());
    REQUIRE(unheld.size() == 1);
}

TEST_CASE("Kick planner: a heal's worth", "[botkick]")
{
    // What the enemy lacks when the heal ends, not when it begins, and never more than the heal gives.
    REQUIRE(HealGain(1000.0, 1000.0, 200.0, 10.0, 3.0, 8.0) == Catch::Approx(110.0));
    REQUIRE(HealGain(500.0, 1000.0, 200.0, 10.0, 3.0, 8.0) == Catch::Approx(200.0));
    REQUIRE(HealGain(1000.0, 1000.0, 200.0, 0.0, 3.0, 8.0) == 0.0);
    // Dead before it lands.
    REQUIRE(HealGain(20.0, 1000.0, 200.0, 10.0, 3.0, 8.0) == 0.0);

    // A party that loses little health still pays for a longer fight.
    CastCostTerms terms;
    terms.Healed = 500.0;
    terms.PartyDps = 100.0;
    terms.LossPerSec = 0.001;
    REQUIRE(CastCost(terms) == Catch::Approx(5.0 * LEAST_LOSS_PER_SEC));
    terms.LossPerSec = 0.3;
    REQUIRE(CastCost(terms) == Catch::Approx(1.5));

    REQUIRE(PurgeWorth(200.0, 100.0));
    REQUIRE_FALSE(PurgeWorth(120.0, 100.0));
}

TEST_CASE("Kick planner: the last stop waits for the dearer cast nobody can kick", "[botkick]")
{
    REQUIRE(StopSpared(0.4f, 1, {}));
    REQUIRE_FALSE(StopSpared(0.4f, 1, { 1.2f }));
    REQUIRE(StopSpared(0.4f, 2, { 1.2f }));
    REQUIRE(StopSpared(1.2f, 1, { 1.2f }));
    REQUIRE_FALSE(StopSpared(0.4f, 0, {}));
}

namespace
{
    constexpr uint32 Roar = 1309919;
    ObjectGuid const Mauler = Guid(300);

    /// One kicker in reach of a Frigid Mauler and of a Fractured Shivercore, ordered on the Mauler's cast.
    struct RoarOrdered
    {
        Snapshot World;
        BotOrder::Board Orders;
        State LaneState;
        Lane Kicks{ Orders, LaneState };

        explicit RoarOrdered(std::vector<Kicker> kickers)
        {
            World.NowMs = Now;
            World.Kickers = std::move(kickers);
            for (Kicker const& kicker : World.Kickers)
                for (ObjectGuid const& caster : { Shivercore, Mauler })
                {
                    Reach reach;
                    reach.Bot = kicker.Bot;
                    reach.Caster = caster;
                    reach.InRange = true;
                    World.Reaches.push_back(reach);
                }
            World.AliveCasters = { Shivercore, Mauler };
            World.OpenCasts = { Guid(31) };
            World.Needs = { RoarCast() };
            Kicks.Commit(PlanKicks(World, Kicks, Config()), Now);
        }

        static Need RoarCast()
        {
            Need need = OpenCast(Mauler, 31, 3500, 3);
            need.Spell = Roar;
            need.Cost = 0.5f;
            return need;
        }
    };
}

TEST_CASE("Kick planner: a cast that costs far more takes the interrupt of an order not carried out yet", "[botkick]")
{
    Need shroud = Predicted(Shivercore, 1900, 4000);
    shroud.Cost = 4.6f;

    RoarOrdered one({ MakeKicker(1, 0) });
    one.World.Needs.push_back(shroud);
    std::vector<Order> const plan = PlanKicks(one.World, one.Kicks, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Target == Shivercore);
    REQUIRE(plan[0].Kick.Preempts != 0);
    one.Kicks.Commit(plan, Now);
    // The Roar's order is given up, and nobody is asked for it again while the interrupt is due elsewhere.
    REQUIRE(PlanKicks(one.World, one.Kicks, Config()).empty());

    // A free kicker takes the Shroud, and the Roar keeps its own.
    RoarOrdered two({ MakeKicker(1, 0), MakeKicker(2, 1) });
    two.World.Needs.push_back(shroud);
    std::vector<Order> const both = PlanKicks(two.World, two.Kicks, Config());
    REQUIRE(both.size() == 1);
    REQUIRE(both[0].Bot == Guid(2));
    REQUIRE(both[0].Kick.Preempts == 0);

    // A cast that costs little more leaves the order as it is.
    RoarOrdered close({ MakeKicker(1, 0) });
    shroud.Cost = 0.8f;
    close.World.Needs.push_back(shroud);
    REQUIRE(PlanKicks(close.World, close.Kicks, Config()).empty());
}

TEST_CASE("Kick planner: an interrupt is kept for the next cast of a caster whose cast still runs", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0), MakeKicker(2, 1) };
    snapshot.Reaches.push_back(InRange(1, Mauler));
    snapshot.Reaches.push_back(InRange(2, Mauler));
    Need running = OpenCast(Shivercore, 41, 4000);
    running.Cost = 3.0f;
    Need next = Predicted(Shivercore, 6000, 4000);
    next.Cost = 3.0f;
    next.Timer = true;
    next.Ahead = true;
    snapshot.Needs = { running, next, RoarOrdered::RoarCast() };
    BotOrder::Board boardOrders;
    State boardState;
    Lane board(boardOrders, boardState);
    std::vector<Order> const plan = PlanKicks(snapshot, board, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Kick.CastId == Guid(41));

    // Due within the lead, it is still held and not ordered while the cast before it runs.
    snapshot.Needs = { running, next };
    snapshot.Needs[1].StartMs = Now + 500;
    REQUIRE(PlanKicks(snapshot, board, Config()).size() == 1);

    REQUIRE(NextRepeatWaitMs(4000, 4000) == 2000);
    REQUIRE(NextRepeatWaitMs(9000, 4000) == 0);
}

namespace
{
    constexpr uint32 Bolt = 1241214;
    constexpr uint32 Breeze = 1297696;

    Need BoltOf(ObjectGuid caster, uint64 castId, float cost)
    {
        Need need = castId ? OpenCast(caster, castId, 2400) : Predicted(caster, 0, 2500);
        need.Spell = Bolt;
        need.Cost = cost;
        need.Timer = !castId;
        return need;
    }

    Need BreezeOf(ObjectGuid caster, float cost)
    {
        Need need = Predicted(caster, 0, 3500, 2);
        need.Spell = Breeze;
        need.Cost = cost;
        need.Timer = true;
        return need;
    }

    /// The world a moment later: a timer that is due still reads as due now.
    void Later(Snapshot& snapshot, uint32 ms)
    {
        snapshot.NowMs += ms;
        for (Need& need : snapshot.Needs)
            if (need.CastId.IsEmpty())
            {
                need.StartMs += ms;
                need.EndMs += ms;
            }
    }
}

TEST_CASE("Kick planner: a heal that is due and does not begin gives its kicker up after a while", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0) };
    snapshot.Needs = { BreezeOf(Shivercore, 0.9f) };
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    PlanInto(snapshot, lane);
    AcceptAll(orders);
    REQUIRE(Kicks(lane).size() == 1);

    // Each pass moves the due time along; what counts is since when it is due.
    for (int i = 0; i < 4; ++i)
    {
        Later(snapshot, 100);
        PlanInto(snapshot, lane);
    }
    snapshot.Needs.push_back(BoltOf(Shivercore2, 21, 0.7f));
    snapshot.Needs.back().EndMs = snapshot.NowMs + 2400;
    snapshot.OpenCasts = { Guid(21) };
    PlanInto(snapshot, lane);
    REQUIRE(Kicks(lane).size() == 1);
    Later(snapshot, 200);
    PlanInto(snapshot, lane);
    REQUIRE(Kicks(lane).back().Kick.CastId == Guid(21));
    REQUIRE(Kicks(lane).front().State == OrderState::Cancelled);

    SECTION("put off by the caster's other cast, it stays the cast that was due")
    {
        snapshot.Needs = { BreezeOf(Shivercore, 0.9f), BoltOf(Shivercore, 22, 0.7f) };
        snapshot.Needs[0].StartMs = snapshot.NowMs + 2500;
        lane.Sweep(snapshot, Config());
        REQUIRE(lane.DueSince(Shivercore, Breeze, 7) != 7);
    }
    SECTION("put off by a lockout, it is not overdue any more")
    {
        snapshot.Needs = { BreezeOf(Shivercore, 0.9f) };
        snapshot.Needs[0].StartMs = snapshot.NowMs + 3000;
        lane.Sweep(snapshot, Config());
        REQUIRE(lane.DueSince(Shivercore, Breeze, 7) == 7);
    }
}

TEST_CASE("Kick planner: an open cast nobody else takes gets the interrupt kept for an expected one of its kind", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0) };
    snapshot.Needs = { BoltOf(Shivercore, 0, 0.7f) };
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    PlanInto(snapshot, lane);
    AcceptAll(orders);
    snapshot.Needs.push_back(BoltOf(Shivercore2, 21, 0.6f));
    snapshot.OpenCasts = { Guid(21) };

    SECTION("the expected one is given up")
    {
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).back().Kick.CastId == Guid(21));
        REQUIRE(Kicks(lane).front().State == OrderState::Cancelled);
    }
    SECTION("a free kicker takes the open one first")
    {
        snapshot.Kickers.push_back(MakeKicker(2, 1));
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).back().Bot == Guid(2));
        REQUIRE(Kicks(lane).front().State == OrderState::Accepted);
    }
    SECTION("one that costs twice as much keeps its kicker")
    {
        snapshot.Needs[0].Cost = 1.6f;
        orders.Of(OrderKind::Kick).begin()->Kick.Cost = 1.6f;
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 1);
    }
}

TEST_CASE("Kick planner: an expected heal gives its kicker to an open cast only when another member covers it", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0), MakeKicker(2, 1) };
    snapshot.Reaches = { InRange(1, Shivercore), InRange(1, Shivercore2), InRange(2, Shivercore), OutOfReach(2, Shivercore2) };
    snapshot.Needs = { BreezeOf(Shivercore, 2.0f) };
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    PlanInto(snapshot, lane);
    AcceptAll(orders);
    REQUIRE(Kicks(lane).front().Bot == Guid(1));
    snapshot.Needs.push_back(BoltOf(Shivercore2, 21, 0.6f));
    snapshot.OpenCasts = { Guid(21) };

    SECTION("covered: the bolt is kicked and the other member takes the heal")
    {
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).back().Kick.CastId == Guid(21));
        REQUIRE(Kicks(lane).back().Bot == Guid(1));
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).back().Spell == Breeze);
        REQUIRE(Kicks(lane).back().Bot == Guid(2));
    }
    SECTION("the covering member is not spent on another open cast of the same pass")
    {
        ObjectGuid const third = Guid(502);
        snapshot.AliveCasters.push_back(third);
        snapshot.Reaches.push_back(InRange(2, third));
        snapshot.Needs.push_back(BoltOf(third, 31, 0.5f));
        snapshot.OpenCasts.push_back(Guid(31));
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).back().Kick.CastId == Guid(21));
        REQUIRE(Kicks(lane).size() == 2);
    }
    SECTION("a member that stands away covers a heal that comes later, not one that is due")
    {
        snapshot.Reaches[2] = OutOfReach(2, Shivercore);
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 1);
        snapshot.Needs[0].StartMs = Now + 5000;
        snapshot.Needs[0].EndMs = Now + 8500;
        snapshot.Needs[0].Ahead = true;
        // A grave one keeps the member that is near its caster.
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 1);
        snapshot.Needs[0].Cost = 0.7f;
        orders.Of(OrderKind::Kick).begin()->Kick.Cost = 0.7f;
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).back().Kick.CastId == Guid(21));
    }
    SECTION("not covered: the heal keeps its kicker")
    {
        snapshot.Kickers[1].CooldownLeftMs = 9000;
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 1);
    }
}

TEST_CASE("Kick planner: a step in leaves the time to get going and goes round no ground", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Reaches = { OutOfReach(1, Shivercore), OutOfReach(2, Shivercore) };
    for (Reach& reach : snapshot.Reaches)
    {
        reach.StepIn = true;
        reach.TravelMs = 1500;
        reach.Cost = 1.7f;
    }
    snapshot.Needs = { BoltOf(Shivercore, 11, 0.6f) };
    snapshot.Needs[0].EndMs = Now + 1500 + 2 * BotTurn::LengthMs() - 1;
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    REQUIRE(PlanKicks(snapshot, lane, Config()).empty());
    snapshot.Needs[0].EndMs = Now + 1500 + 2 * BotTurn::LengthMs();
    std::vector<Order> plan = PlanKicks(snapshot, lane, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(1));
    // The walk's length is judged by the caster's dearest cast, not by the ordered one.
    REQUIRE(plan[0].Kick.ReachCost == Catch::Approx(1.7f));
    REQUIRE(plan[0].Kick.Cost == Catch::Approx(0.6f));

    snapshot.Reaches[0].Ground = true;
    plan = PlanKicks(snapshot, lane, Config());
    REQUIRE(plan[0].Bot == Guid(2));
    snapshot.Reaches[1].Ground = true;
    REQUIRE(PlanKicks(snapshot, lane, Config())[0].Bot == Guid(1));
}

TEST_CASE("Kick planner: the healer walks the last yards for a cast nobody else takes", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0), MakeKicker(2, 1) };
    snapshot.Kickers[1].Healer = true;
    snapshot.Reaches = { OutOfReach(1, Shivercore), OutOfReach(2, Shivercore) };
    snapshot.Reaches[1].StepIn = true;
    snapshot.Reaches[1].TravelMs = 500;
    snapshot.Needs = { BoltOf(Shivercore, 11, 0.6f) };
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    std::vector<Order> plan = PlanKicks(snapshot, lane, Config());
    REQUIRE(plan.size() == 1);
    REQUIRE(plan[0].Bot == Guid(2));
    REQUIRE(plan[0].Kick.StepIn);
    snapshot.Reaches[0] = InRange(1, Shivercore);
    plan = PlanKicks(snapshot, lane, Config());
    REQUIRE(plan[0].Bot == Guid(1));
}

TEST_CASE("Kick planner: a grave expected cast keeps its interrupt from a cast that is not grave", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0) };
    snapshot.Needs = { BoltOf(Shivercore, 0, 0.9f) };
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    PlanInto(snapshot, lane);
    AcceptAll(orders);
    REQUIRE(Kicks(lane).size() == 1);
    snapshot.Needs.push_back(BoltOf(Shivercore2, 21, 0.5f));
    snapshot.OpenCasts = { Guid(21) };

    SECTION("nobody else has one")
    {
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 1);
        REQUIRE(Kicks(lane).front().State == OrderState::Accepted);
    }
    SECTION("overdue for a second it still does")
    {
        for (int i = 0; i < 10; ++i)
        {
            Later(snapshot, 100);
            snapshot.Needs[1].EndMs = snapshot.NowMs + 2400;
            PlanInto(snapshot, lane);
        }
        REQUIRE(Kicks(lane).size() == 1);
    }
    SECTION("a grave cast that runs takes it")
    {
        snapshot.Needs[1].Cost = 0.8f;
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).back().Kick.CastId == Guid(21));
    }
}

TEST_CASE("Kick planner: two casters of the same grave cast get two interrupts", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0), MakeKicker(2, 1), MakeKicker(3, 2) };
    snapshot.Reaches.clear();
    for (uint64 bot : { 1, 2, 3 })
        for (ObjectGuid caster : { Shivercore, Shivercore2 })
            snapshot.Reaches.push_back(InRange(bot, caster));
    ObjectGuid const third = Guid(502);
    snapshot.Reaches.push_back(InRange(1, third));
    snapshot.Reaches.push_back(InRange(2, third));
    snapshot.Reaches.push_back(InRange(3, third));
    snapshot.AliveCasters.push_back(third);
    // Both grave casts come later; a lesser one runs now and takes the one interrupt that is left.
    snapshot.Needs = { BoltOf(Shivercore, 0, 0.9f), BoltOf(Shivercore2, 0, 0.9f), BoltOf(third, 31, 0.5f) };
    for (std::size_t i = 0; i < 2; ++i)
    {
        snapshot.Needs[i].Ahead = true;
        snapshot.Needs[i].StartMs = snapshot.NowMs + 6000;
        snapshot.Needs[i].EndMs = snapshot.NowMs + 10000;
    }
    snapshot.OpenCasts = { Guid(31) };
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    PlanInto(snapshot, lane);
    REQUIRE(Kicks(lane).size() == 1);
    REQUIRE(Kicks(lane).front().Kick.CastId == Guid(31));

    // The last interrupt is spent: the next lesser cast is let through.
    snapshot.Kickers.pop_back();
    BotOrder::Board fresh;
    State freshState;
    Lane second(fresh, freshState);
    PlanInto(snapshot, second);
    REQUIRE(Kicks(second).empty());
}

TEST_CASE("Kick planner: a grave cast is walked to from farther and looked for sooner", "[botkick]")
{
    REQUIRE(StepInYd(0.5f, 20.0f, 35.0f) == 20.0f);
    REQUIRE(StepInYd(0.8f, 20.0f, 35.0f) == 35.0f);
    REQUIRE(StepInYd(0.9f, 40.0f, 35.0f) == 40.0f);

    REQUIRE(KeptAhead(false, 2, 0.1f, false));
    REQUIRE_FALSE(KeptAhead(false, 2, 0.9f, true));
    REQUIRE(KeptAhead(false, 4, 0.9f, false));
    REQUIRE_FALSE(KeptAhead(false, 4, 0.5f, false));
    REQUIRE(KeptAhead(true, 4, 0.9f, true));
}

TEST_CASE("Kick planner: an open heal or control goes before a grave damage cast that has not begun", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0) };
    snapshot.Needs = { BoltOf(Shivercore, 0, 0.9f) };
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    PlanInto(snapshot, lane);
    AcceptAll(orders);
    REQUIRE(Kicks(lane).size() == 1);
    snapshot.OpenCasts = { Guid(21) };

    SECTION("it is not let through, however little it costs")
    {
        for (uint8 const danger : { 2, 3 })
        {
            BotOrder::Board fresh;
            State freshState;
            Lane own(fresh, freshState);
            snapshot.Needs = { BoltOf(Shivercore, 0, 0.9f) };
            PlanInto(snapshot, own);
            AcceptAll(fresh);
            snapshot.Needs.push_back(BoltOf(Shivercore2, 21, 0.2f));
            snapshot.Needs.back().Danger = danger;
            PlanInto(snapshot, own);
            REQUIRE(Kicks(own).back().Kick.CastId == Guid(21));
            REQUIRE(Kicks(own).front().State == OrderState::Cancelled);
            // The cast that has not begun does not take the interrupt back.
            snapshot.Needs[0].Cost = 1.9f;
            std::size_t const orders = Kicks(own).size();
            PlanInto(snapshot, own);
            REQUIRE(Kicks(own).size() == orders);
        }
    }
    SECTION("nor when the interrupt is only held for a cast that comes later")
    {
        BotOrder::Board fresh;
        State freshState;
        Lane own(fresh, freshState);
        snapshot.Needs = { BoltOf(Shivercore, 0, 0.9f), BoltOf(Shivercore2, 21, 0.5f) };
        snapshot.Needs[0].Ahead = true;
        snapshot.Needs[0].StartMs = snapshot.NowMs + 6000;
        snapshot.Needs[0].EndMs = snapshot.NowMs + 10000;
        snapshot.Needs[1].Danger = 2;
        PlanInto(snapshot, own);
        REQUIRE(Kicks(own).back().Kick.CastId == Guid(21));
    }
    SECTION("a heal that gives nothing back is let through")
    {
        snapshot.Needs.push_back(BoltOf(Shivercore2, 21, 0.0f));
        snapshot.Needs.back().Danger = 2;
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 1);
        REQUIRE(Kicks(lane).front().State == OrderState::Accepted);
    }
    SECTION("an expected cast that costs the party several members keeps its interrupt")
    {
        BotOrder::Board fresh;
        State freshState;
        Lane own(fresh, freshState);
        snapshot.Needs = { BoltOf(Shivercore, 0, 4.6f) };
        PlanInto(snapshot, own);
        AcceptAll(fresh);
        snapshot.Needs.push_back(BoltOf(Shivercore2, 21, 0.5f));
        snapshot.Needs.back().Danger = 2;
        PlanInto(snapshot, own);
        REQUIRE(Kicks(own).size() == 1);
    }
    SECTION("a grave cast that runs keeps its interrupt")
    {
        snapshot.Needs = { BoltOf(Shivercore, 20, 0.9f), BoltOf(Shivercore2, 21, 0.5f) };
        snapshot.Needs.back().Danger = 2;
        snapshot.OpenCasts = { Guid(20), Guid(21) };
        BotOrder::Board fresh;
        State freshState;
        Lane own(fresh, freshState);
        PlanInto(snapshot, own);
        REQUIRE(Kicks(own).size() == 1);
        REQUIRE(Kicks(own).front().Kick.CastId == Guid(20));
    }
}

TEST_CASE("Kick planner: an expected chain cast costs its hit and its jumps, and an open heal goes before it", "[botkick]")
{
    std::vector<double> const hits(5, 0.85);
    // The first member and two jumps.
    REQUIRE(ChainHealths(0.85, hits, 3, 1.0f) == Catch::Approx(2.55));
    REQUIRE(ChainHealths(0.85, hits, 3, 0.5f) == Catch::Approx(0.85 * 1.75));
    REQUIRE(ChainHealths(0.85, hits, 1, 1.0f) == Catch::Approx(0.85));
    // No more jumps than there are other members, and no hit above a member's whole health.
    REQUIRE(ChainHealths(0.85, { 0.85, 0.85 }, 5, 1.0f) == Catch::Approx(1.7));
    REQUIRE(ChainHealths(1.4, std::vector<double>(5, 1.4), 2, 1.0f) == Catch::Approx(2.0));
    REQUIRE(ChainHealths(0.85, {}, 3, 1.0f) == Catch::Approx(0.0));

    CastCostTerms terms;
    terms.UnknownDamage = true;
    REQUIRE(KeptAhead(false, 4, CastCost(terms), false) == false);
    terms.DamageHealths = ChainHealths(0.85, hits, 3, 1.0f);
    float const chain = CastCost(terms);
    REQUIRE(KeptAhead(false, 4, chain, false));

    for (uint8 const danger : { 2, 3 })
    {
        Snapshot snapshot = Base();
        snapshot.Kickers = { MakeKicker(1, 0) };
        snapshot.Needs = { BoltOf(Shivercore, 0, chain) };
        BotOrder::Board orders;
        State state;
        Lane lane(orders, state);
        PlanInto(snapshot, lane);
        AcceptAll(orders);
        REQUIRE(Kicks(lane).size() == 1);
        snapshot.OpenCasts = { Guid(21) };
        snapshot.Needs.push_back(BoltOf(Shivercore2, 21, 0.5f));
        snapshot.Needs.back().Danger = danger;
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).back().Kick.CastId == Guid(21));
        std::size_t const count = Kicks(lane).size();
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == count);
    }
}

TEST_CASE("Kick planner: a long walk to a caster passes nothing that waits and ends on clear ground", "[botkick]")
{
    REQUIRE(LongWalkMade(false, false));
    REQUIRE_FALSE(LongWalkMade(true, false));
    REQUIRE_FALSE(LongWalkMade(false, true));
}

TEST_CASE("Kick planner: the walk to an expected cast begins in time for a member whose interrupt is back", "[botkick]")
{
    Snapshot snapshot = Base();
    // One stands in reach with its interrupt spent, the other has it and 18 yards to walk.
    snapshot.Kickers = { MakeKicker(1, 0, 14000), MakeKicker(2, 1) };
    Reach walk;
    walk.Bot = Guid(2);
    walk.Caster = Shivercore;
    walk.StepIn = true;
    walk.TravelMs = 2600;
    snapshot.Reaches = { InRange(1, Shivercore), walk };
    snapshot.Needs = { BoltOf(Shivercore, 0, 0.9f) };
    snapshot.Needs[0].StartMs = snapshot.NowMs + Config().PredictLeadMs + 2000;
    snapshot.Needs[0].EndMs = snapshot.Needs[0].StartMs + 4000;
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    PlanInto(snapshot, lane);
    REQUIRE(Kicks(lane).size() == 1);
    REQUIRE(Kicks(lane).front().Bot == Guid(2));
}

TEST_CASE("BotKickPlan::PetKicks takes the interrupt that is back first", "[BotKickPlanner]")
{
    CHECK(BotKickPlan::PetKicks(false, 0, 20000));       // the member has none of its own
    CHECK(BotKickPlan::PetKicks(true, 9000, 0));
    CHECK_FALSE(BotKickPlan::PetKicks(true, 0, 0));
    CHECK_FALSE(BotKickPlan::PetKicks(true, 3000, 12000));
}

namespace
{
    Reach WalkTo(uint64 low, ObjectGuid caster, uint32 travelMs, bool graveOnly = false)
    {
        Reach reach;
        reach.Bot = Guid(low);
        reach.Caster = caster;
        reach.StepIn = true;
        reach.TravelMs = travelMs;
        reach.GraveOnly = graveOnly;
        return reach;
    }

    Need Ahead(ObjectGuid caster, uint32 dueMs, float cost)
    {
        Need need = BoltOf(caster, 0, cost);
        need.Spell = 1297778;
        need.Ahead = true;
        need.Timer = true;
        need.StartMs = Now + dueMs;
        need.EndMs = Now + dueMs + 4000;
        return need;
    }
}

TEST_CASE("Kick planner: a reason of the member's own keeps it from a cast that is not grave only", "[botkick]")
{
    REQUIRE(OwnReasonBars(0.5f));
    REQUIRE_FALSE(OwnReasonBars(GRAVE_COST));
    REQUIRE(StepsIn(WalkTo(1, Shivercore, 500), 0.1f));
    REQUIRE_FALSE(StepsIn(WalkTo(1, Shivercore, 500, true), 0.5f));
    REQUIRE(StepsIn(WalkTo(1, Shivercore, 500, true), 3.5f));

    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0) };
    snapshot.Reaches = { WalkTo(1, Shivercore, 500, true) };
    snapshot.OpenCasts = { Guid(11) };
    for (float const cost : { 0.5f, 3.5f })
    {
        snapshot.Needs = { BoltOf(Shivercore, 11, cost) };
        BotOrder::Board orders;
        State state;
        Lane lane(orders, state);
        REQUIRE(PlanKicks(snapshot, lane, Config()).size() == (cost < GRAVE_COST ? 0u : 1u));
    }
}

TEST_CASE("Kick planner: a refused order on a grave cast goes to another member in the same pass", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Needs = { BoltOf(Shivercore, 11, 3.5f) };
    snapshot.OpenCasts = { Guid(11) };
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    PlanInto(snapshot, lane);
    REQUIRE(Kicks(lane).size() == 1);
    ObjectGuid const first = Kicks(lane).front().Bot;
    orders.Ack(Kicks(lane).front().Id, OrderReason::Range, Now);
    PlanInto(snapshot, lane);
    REQUIRE(Kicks(lane).size() == 2);
    REQUIRE(Kicks(lane).back().Bot != first);
    REQUIRE(Kicks(lane).back().Kick.CastId == Guid(11));
}

TEST_CASE("Kick planner: the interrupt that alone is near a far grave caster is kept for it", "[botkick]")
{
    // Member 1 stands beside one caster and reaches the other; 2 and 3 stand beside the first and walk for four seconds to the other.
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0, 0, 12000), MakeKicker(2, 1), MakeKicker(3, 2) };
    snapshot.Reaches = { InRange(1, Shivercore), InRange(2, Shivercore), InRange(3, Shivercore), InRange(1, Shivercore2),
        WalkTo(2, Shivercore2, 4200), WalkTo(3, Shivercore2, 4200) };
    std::vector<Keep> keeps;

    SECTION("the dearer grave cast beside everybody is given to another member")
    {
        snapshot.Needs = { Ahead(Shivercore, 5300, 5.5f), Ahead(Shivercore2, 3500, 3.5f) };
        BotOrder::Board orders;
        State state;
        Lane lane(orders, state);
        PlanKicks(snapshot, lane, Config(), nullptr, nullptr, &keeps);
        REQUIRE(keeps.size() == 2);
        REQUIRE(keeps[0].What->Caster == Shivercore);
        REQUIRE(keeps[0].Bot != Guid(1));
        REQUIRE(keeps[1].Bot == Guid(1));
        REQUIRE(keeps[1].Near);
    }
    SECTION("a lesser cast that runs goes to another member")
    {
        snapshot.Needs = { Ahead(Shivercore2, 3500, 3.5f), BoltOf(Shivercore, 21, 0.6f) };
        snapshot.OpenCasts = { Guid(21) };
        BotOrder::Board orders;
        State state;
        Lane lane(orders, state);
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 1);
        REQUIRE(Kicks(lane).front().Kick.CastId == Guid(21));
        REQUIRE(Kicks(lane).front().Bot != Guid(1));
    }
    SECTION("a lesser cast of the far caster is let through")
    {
        snapshot.Needs = { Ahead(Shivercore2, 8000, 3.5f), BoltOf(Shivercore2, 21, 0.6f) };
        snapshot.OpenCasts = { Guid(21) };
        BotOrder::Board orders;
        State state;
        Lane lane(orders, state);
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).empty());
    }
    SECTION("and taken when the interrupt is back before the grave one")
    {
        snapshot.Needs = { Ahead(Shivercore2, 15000, 3.5f), BoltOf(Shivercore2, 21, 0.6f) };
        snapshot.OpenCasts = { Guid(21) };
        BotOrder::Board orders;
        State state;
        Lane lane(orders, state);
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 1);
        REQUIRE(Kicks(lane).front().Bot == Guid(1));
    }
}

TEST_CASE("Kick planner: a deadly bolt goes by its cost against a grave cast that is expected", "[botkick]")
{
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0) };
    snapshot.Needs = { Ahead(Shivercore2, 3300, 2.0f), BoltOf(Shivercore, 21, 0.65f) };
    snapshot.Needs[1].Danger = 1;
    snapshot.OpenCasts = { Guid(21) };
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);
    PlanInto(snapshot, lane);
    REQUIRE(Kicks(lane).empty());

    REQUIRE_FALSE(BeganInstead(true, true, 1, 0.65f, 2.0f, Config()));
    REQUIRE(BeganInstead(true, true, 1, 0.65f, 0.6f, Config()));
    REQUIRE(BeganInstead(true, true, 2, 0.65f, 2.0f, Config()));
}

TEST_CASE("Kick planner: a caster left behind keeps the one interrupt that reaches it, and is walked to beyond the healer's reach", "[botkick]")
{
    // The party walks on: one member reaches the caster, the others have 24 and 47 yards to it.
    Snapshot snapshot = Base();
    snapshot.Kickers = { MakeKicker(1, 0, 0, 12000), MakeKicker(2, 1), MakeKicker(3, 2) };
    Reach healerBound = WalkTo(2, Shivercore, 2700, true);
    healerBound.Why = "beyond_healer";
    snapshot.Reaches = { InRange(1, Shivercore), healerBound, OutOfReach(3, Shivercore) };
    snapshot.Reaches[2].StepIn = false;
    BotOrder::Board orders;
    State state;
    Lane lane(orders, state);

    SECTION("its bolt is let through for the grave cast that follows")
    {
        snapshot.Needs = { Ahead(Shivercore, 6000, 2.4f), BoltOf(Shivercore, 21, 0.56f) };
        snapshot.OpenCasts = { Guid(21) };
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).empty());
    }
    SECTION("the grave cast is walked to when that interrupt is spent")
    {
        snapshot.Kickers[0].CooldownLeftMs = 7000;
        snapshot.Needs = { BoltOf(Shivercore, 31, 2.4f) };
        snapshot.Needs[0].EndMs = Now + 3900;
        snapshot.OpenCasts = { Guid(31) };
        PlanInto(snapshot, lane);
        REQUIRE(Kicks(lane).size() == 1);
        REQUIRE(Kicks(lane).front().Bot == Guid(2));
    }
}
