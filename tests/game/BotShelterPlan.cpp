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
#include "BotPullApproach.h"
#include "BotShelterPlan.h"
#include <cmath>
#include <limits>

using namespace BotShelterPlan;
using BotHazard::EscapeShape;

namespace
{
    EscapeShape Ground(float x, float y, float radius)
    {
        EscapeShape shape;
        shape.X = x;
        shape.Y = y;
        shape.Radius = radius;
        return shape;
    }

    BotShelterEllipse Shelter(float x, float y, float rx, float ry, uint32 order)
    {
        return { x, y, rx, ry, order };
    }

    float Yd(Point a, Point b)
    {
        return std::hypot(a.first - b.first, a.second - b.second);
    }

    /// Open ground: every walk is the straight one.
    bool Open(Point from, Point to, std::vector<Point>& points, float& yd)
    {
        points = { from, to };
        yd = Yd(from, to);
        return true;
    }

    View At(Point bot, std::vector<BotShelterEllipse> shelters, std::vector<EscapeShape> shapes)
    {
        View view;
        view.Bot = bot;
        view.Shelters = std::move(shelters);
        view.Shapes = std::move(shapes);
        view.Path = Open;
        view.ReachYd = 70.0f;
        return view;
    }

    /// One member stepped over successive updates the way the server steps it: the controller plans every second update,
    /// the hazard escape starts within COMBAT_TRIGGER_MARGIN of an effect and ends past COMBAT_RELEASE_MARGIN, and walks to
    /// the shelter goal when that lies clear, else straight out; the shelter order walks to its goal otherwise.
    struct Sim
    {
        View Member;
        Goal Order;
        bool HasOrder = false;
        bool Blind = false;         // the order is the shelter's centre whatever hazard covers it
        bool Escaping = false;
        uint32 Escapes = 0;         // hazard episodes
        uint32 Entered = 0;         // updates that moved it from outside an effect to inside
        uint32 Reversals = 0;       // hazard -> shelter -> hazard changes of the mover
        char Last = 0;

        void Plan(Point prefer)
        {
            if (Blind)
            {
                Order.Index = 0;
                Order.Spot = prefer;
                return;
            }
            if (HasOrder && Order.Index >= 0 && Keep(Member, Order))
                return;
            Order = Choose(Member, HasOrder && Order.Index >= 0 ? Order.Index : 0, prefer);
            HasOrder = true;
        }

        bool Inside(float margin) const { return !Clear(Member.Shapes, Member.Bot, margin); }

        void Step(Point to, float yd)
        {
            float const d = Yd(Member.Bot, to);
            if (d <= yd)
                Member.Bot = to;
            else
            {
                Member.Bot.first += (to.first - Member.Bot.first) * yd / d;
                Member.Bot.second += (to.second - Member.Bot.second) * yd / d;
            }
        }

        void Run(uint32 updates, Point prefer)
        {
            constexpr float StepYd = 7.0f * 0.06f;
            for (uint32 i = 0; i < updates; ++i)
            {
                if (i % 2 == 0)
                    Plan(prefer);
                bool const wasInside = Inside(0.0f);
                if (Inside(Escaping ? BotHazard::COMBAT_RELEASE_MARGIN : BotHazard::COMBAT_TRIGGER_MARGIN))
                {
                    if (!Escaping)
                    {
                        ++Escapes;
                        if (Last == 's')
                            ++Reversals;
                    }
                    Escaping = true;
                    Last = 'h';
                    Point const goal = Order.HasLeg ? Order.Leg : Order.Spot;
                    if (Order.Index >= 0 && Clear(Member.Shapes, goal, BotHazard::COMBAT_RELEASE_MARGIN))
                        Step(goal, StepYd);
                    else
                        for (EscapeShape const& shape : Member.Shapes)
                            if (!Clear({ shape }, Member.Bot, BotHazard::COMBAT_RELEASE_MARGIN))
                            {
                                float const d = std::max(0.1f, Yd(Member.Bot, { shape.X, shape.Y }));
                                Step({ shape.X + (Member.Bot.first - shape.X) / d * (shape.Radius + 10.0f),
                                    shape.Y + (Member.Bot.second - shape.Y) / d * (shape.Radius + 10.0f) }, StepYd);
                                break;
                            }
                }
                else
                {
                    Escaping = false;
                    if (Order.Index >= 0)
                    {
                        Last = 's';
                        Step(Order.HasLeg ? Order.Leg : Order.Spot, StepYd);
                    }
                }
                if (!wasInside && Inside(0.0f))
                    ++Entered;
            }
        }
    };
}

TEST_CASE("BotShelterPlan: with no hazard the member takes the spot it prefers", "[bots][shelter]")
{
    Goal const goal = Choose(At({ 20.0f, 0.0f }, { Shelter(0, 0, 8, 6, 1) }, {}), 0, { 2.0f, 1.0f });
    REQUIRE(goal.Index == 0);
    REQUIRE(Yd(goal.Spot, { 2.0f, 1.0f }) < 0.01f);
    REQUIRE_FALSE(goal.HasLeg);
}

TEST_CASE("BotShelterPlan: a partly covered shelter gives its hazard-free part", "[bots][shelter]")
{
    std::vector<EscapeShape> const shapes{ Ground(4.0f, 0.0f, 5.0f) };
    BotShelterEllipse const shelter = Shelter(0, 0, 10, 9, 1);
    Goal const goal = Choose(At({ -20.0f, 0.0f }, { shelter, Shelter(-30, 0, 8, 8, 2) }, shapes), 0, { 0.0f, 0.0f });
    REQUIRE(goal.Index == 0);
    REQUIRE(InEllipse(shelter, goal.Spot.first, goal.Spot.second, 0.0f));
    REQUIRE(Clear(shapes, goal.Spot, SPOT_CLEARANCE_YD));
    REQUIRE_FALSE(goal.HasLeg);
}

TEST_CASE("BotShelterPlan: the Snowdrift beside a small patch leaves its far rim", "[bots][shelter]")
{
    // Den of Nalorakk's patch 7 with a 5 yd Snowdrift 5.9 yd from its centre (the member's 1.5 yd reach added).
    std::vector<EscapeShape> const shapes{ Ground(4492.7f, -5348.3f, 6.5f) };
    BotShelterEllipse const patch = Shelter(4488.1f, -5344.6f, 3.6f, 3.5f, 7);
    REQUIRE_FALSE(Clear(shapes, { patch.X, patch.Y }, BotHazard::COMBAT_TRIGGER_MARGIN));
    Goal const goal = Choose(At({ 4470.0f, -5340.0f }, { patch }, shapes), 0, { patch.X, patch.Y });
    REQUIRE(goal.Index == 0);
    REQUIRE(InEllipse(patch, goal.Spot.first, goal.Spot.second, 0.0f));
    REQUIRE(Clear(shapes, goal.Spot, SPOT_CLEARANCE_YD));
}

TEST_CASE("BotShelterPlan: a fully covered shelter gives way to another", "[bots][shelter]")
{
    std::vector<EscapeShape> const shapes{ Ground(0.0f, 0.0f, 9.0f) };
    std::vector<BotShelterEllipse> const shelters{ Shelter(0, 0, 4, 4, 1), Shelter(60, 0, 6, 6, 2), Shelter(-35, 0, 6, 6, 3) };
    Goal goal = Choose(At({ -14.0f, 0.0f }, shelters, shapes), 0, { 0.0f, 0.0f });
    REQUIRE(goal.Index == 2);

    // Another ellipse of the same shelter comes before a nearer other shelter.
    std::vector<BotShelterEllipse> same = shelters;
    same.push_back(Shelter(0, 30, 6, 6, 1));
    goal = Choose(At({ -14.0f, 0.0f }, same, shapes), 0, { 0.0f, 0.0f });
    REQUIRE(goal.Index == 3);

    // A shelter reached only after the instance hazard has ended is no shelter for it: it waits.
    View late = At({ -14.0f, 0.0f }, shelters, shapes);
    late.ReachYd = 10.0f;
    REQUIRE(Choose(late, 0, { 0.0f, 0.0f }).Index == -1);
}

TEST_CASE("BotShelterPlan: a strike that lands in time keeps the member at its shelter", "[bots][shelter]")
{
    EscapeShape strike = Ground(0.0f, 0.0f, 12.0f);
    strike.StrikesInSec = 3.0f;
    View view = At({ 13.0f, 0.0f }, { Shelter(0.0f, 0.0f, 5.0f, 5.0f, 3), Shelter(68.0f, 0.0f, 5.0f, 5.0f, 4) }, { strike });
    view.ReachYd = 100.0f;

    // The strike lands and the member is back before the hazard begins.
    view.HazardInSec = 6.0f;
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == -1);
    // It is back late, but no later than it would stand in the other shelter.
    view.HazardInSec = 1.0f;
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == -1);
    // The other shelter is reached sooner.
    view.Shelters[1] = Shelter(28.0f, 0.0f, 5.0f, 5.0f, 4);
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == 1);
    // Ground that stays covers it beside the strike: the member goes to the other one.
    view.Shelters[1] = Shelter(68.0f, 0.0f, 5.0f, 5.0f, 4);
    view.Shapes.push_back(Ground(0.0f, 0.0f, 9.0f));
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == 1);

    // A little late at its shelter still beats one out of heal reach, not one within it.
    view.Shapes.pop_back();
    view.Shelters[1] = Shelter(42.0f, 0.0f, 5.0f, 5.0f, 4);
    view.HazardInSec = 0.5f;
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == -1);
    view.Shelters[1] = Shelter(28.0f, 0.0f, 5.0f, 5.0f, 4);
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == 1);
    // Later than that it goes to the other one.
    view.Shelters[1] = Shelter(42.0f, 0.0f, 5.0f, 5.0f, 4);
    strike.StrikesInSec = 9.0f;
    view.Shapes = { strike };
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == 1);
}

TEST_CASE("BotShelterPlan: an area a member carries keeps the member at its shelter", "[bots][shelter]")
{
    EscapeShape carried = Ground(0.0f, 0.0f, 6.0f);
    carried.PassesInSec = 2.0f;
    View view = At({ 2.0f, 0.0f }, { Shelter(0.0f, 0.0f, 5.0f, 5.0f, 3), Shelter(62.0f, 0.0f, 5.0f, 5.0f, 4) }, { carried });
    view.ReachYd = 100.0f;
    // The hazard is near, or on: the walk to the other shelter lies in it for longer than the area lasts.
    view.HazardInSec = 2.2f;
    CHECK(Choose(view, 0, { 0.0f, 0.0f }).Index == -1);
    view.HazardInSec = 0.0f;
    CHECK(Choose(view, 0, { 0.0f, 0.0f }).Index == -1);
    // A part of the shelter the area leaves free comes first.
    view.Shelters[0] = Shelter(8.0f, 0.0f, 14.0f, 14.0f, 3);
    CHECK(Choose(view, 0, { 8.0f, 0.0f }).Index == 0);
    // An area nobody ends is left for another shelter reached sooner.
    view.Shelters[0] = Shelter(0.0f, 0.0f, 5.0f, 5.0f, 3);
    view.Shapes[0].PassesInSec = 12.0f;
    CHECK(Choose(view, 0, { 0.0f, 0.0f }).Index == 1);
    // Ground that stays covers it for good.
    view.Shapes[0].PassesInSec = -1.0f;
    CHECK(Choose(view, 0, { 0.0f, 0.0f }).Index == 1);
}

TEST_CASE("BotShelterPlan: a walk to a shelter goes on toward an area that is over before it comes there", "[bots][shelter]")
{
    EscapeShape carried = Ground(0.0f, 0.0f, 6.0f);
    carried.PassesInSec = 2.0f;
    View view = At({ 30.0f, 0.0f }, { Shelter(0.0f, 0.0f, 5.0f, 5.0f, 3) }, { carried });
    Goal goal;
    goal.Index = 0;
    goal.Spot = { 0.0f, 0.0f };
    CHECK(Keep(view, goal));
    view.Bot = { 12.0f, 0.0f };
    CHECK_FALSE(Keep(view, goal));
    view.Bot = { 30.0f, 0.0f };
    view.Shapes[0].PassesInSec = -1.0f;
    CHECK_FALSE(Keep(view, goal));
}

TEST_CASE("BotHazard: how long an area a member carries lasts", "[bots][hazard]")
{
    CHECK(BotHazard::CarriedPassMs(0, 10000) == BotHazard::CARRIED_PASS_MS);
    CHECK(BotHazard::CarriedPassMs(1900, 8100) == BotHazard::CARRIED_PASS_MS);
    // Nobody has ended it: it runs to its end.
    CHECK(BotHazard::CarriedPassMs(2000, 8000) == 8000);
    CHECK(BotHazard::CarriedPassMs(500, 700) == 700);
    CHECK(BotHazard::CarriedPassMs(0, -1) == BotHazard::CARRIED_PASS_MS);
    CHECK(BotHazard::CarriedPassMs(5000, -1) == -1);
}

TEST_CASE("BotShelterPlan: a shelter that draws an idle creature comes after one that draws none", "[bots][shelter]")
{
    std::vector<BotShelterEllipse> const shelters{ Shelter(0, 0, 5, 5, 1), Shelter(-50, 0, 5, 5, 2) };
    View view = At({ -20.0f, 0.0f }, shelters, {});
    view.Idle.Left = { Ground(3.0f, 3.0f, 18.0f) };
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == 1);

    // With the other one out of its reach in time, the member takes none: the creature stays where it stands.
    view.ReachYd = 10.0f;
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == -1);

    // A creature the run fights later does not close a shelter.
    std::swap(view.Idle.Left, view.Idle.Later);
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == 0);
    std::swap(view.Idle.Left, view.Idle.Later);

    // A creature the run fights later is drawn before one it leaves standing.
    view.ReachYd = 70.0f;
    view.Idle.Later = { Ground(-50.0f, 5.0f, 18.0f) };
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == 1);

    REQUIRE(Draws(view.Idle, { 0.0f, 0.0f }, { view.Bot, { 0.0f, 0.0f } }) == 2);
    REQUIRE(Draws(view.Idle, { -50.0f, 0.0f }, { view.Bot, { -50.0f, 0.0f } }) == 1);
    REQUIRE(Draws(view.Idle, { -20.0f, 40.0f }, { view.Bot, { -20.0f, 40.0f } }) == 0);
    // The walk counts: a shelter behind the creature.
    REQUIRE(Draws(view.Idle, { 40.0f, 0.0f }, { view.Bot, { 40.0f, 0.0f } }) == 2);
}

TEST_CASE("BotShelterPlan: no shelter reachable leaves the member waiting", "[bots][shelter]")
{
    View view = At({ -20.0f, 0.0f }, { Shelter(0, 0, 8, 8, 1), Shelter(30, 0, 8, 8, 2) }, { Ground(0.0f, 0.0f, 3.0f) });
    view.Path = [](Point, Point, std::vector<Point>&, float&) { return false; };
    REQUIRE(Choose(view, 0, { 0.0f, 0.0f }).Index == -1);
    REQUIRE(Choose(view, -1, { 0.0f, 0.0f }).Index == -1);
}

TEST_CASE("BotShelterPlan: a hazard on the way is gone round", "[bots][shelter]")
{
    std::vector<EscapeShape> const shapes{ Ground(-15.0f, 0.0f, 6.5f) };
    View const view = At({ -30.0f, 0.0f }, { Shelter(0, 0, 6, 6, 1) }, shapes);
    REQUIRE_FALSE(WalkClear(shapes, { { -30.0f, 0.0f }, { 0.0f, 0.0f } }));
    Goal const goal = Choose(view, 0, { 0.0f, 0.0f });
    REQUIRE(goal.Index == 0);
    REQUIRE(goal.HasLeg);
    REQUIRE(WalkClear(shapes, { view.Bot, goal.Leg }));
}

TEST_CASE("BotShelterPlan: a walk out of a hazard goes no deeper into it", "[bots][shelter]")
{
    std::vector<EscapeShape> const shapes{ Ground(0.0f, 0.0f, 6.0f) };
    REQUIRE(WalkClear(shapes, { { 5.0f, 0.0f }, { 20.0f, 0.0f } }));
    REQUIRE_FALSE(WalkClear(shapes, { { 5.0f, 0.0f }, { -20.0f, 0.0f } }));
    REQUIRE_FALSE(WalkClear(shapes, { { 5.0f, 0.0f }, { 3.0f, 0.0f } }));
}

TEST_CASE("BotShelterPlan: hazard and shelter do not take turns moving a member", "[bots][shelter]")
{
    BotShelterEllipse const patch = Shelter(4488.1f, -5344.6f, 3.6f, 3.5f, 7);
    Point const centre{ patch.X, patch.Y };

    SECTION("an order blind to the Snowdrift takes turns with the escape")
    {
        Sim sim;
        sim.Blind = true;
        sim.Member = At(centre, { patch }, { Ground(4492.7f, -5348.3f, 6.5f) });
        sim.Run(300, centre);
        REQUIRE(sim.Reversals > 10);
    }

    SECTION("a Snowdrift lands on the member holding its patch")
    {
        Sim sim;
        sim.Member = At(centre, { patch }, {});
        sim.Run(20, centre);
        sim.Member.Shapes = { Ground(4492.7f, -5348.3f, 6.5f) };
        sim.Run(300, centre);
        REQUIRE(sim.Escapes <= 1);
        REQUIRE(sim.Reversals <= 1);
        REQUIRE(sim.Entered == 0);
        REQUIRE_FALSE(sim.Inside(BotHazard::COMBAT_TRIGGER_MARGIN));
        REQUIRE(InEllipse(patch, sim.Member.Bot.first, sim.Member.Bot.second, 0.0f));
    }

    SECTION("the hazard covers the only patch: the member waits outside it")
    {
        Sim sim;
        sim.Member = At(centre, { patch }, { Ground(4489.0f, -5345.0f, 8.0f) });
        sim.Run(300, centre);
        REQUIRE(sim.Order.Index == -1);
        REQUIRE(sim.Escapes == 1);
        REQUIRE(sim.Reversals == 0);
        REQUIRE(sim.Entered == 0);
        REQUIRE_FALSE(sim.Inside(BotHazard::COMBAT_TRIGGER_MARGIN));

        // It ends: the member goes back to its patch.
        sim.Member.Shapes.clear();
        sim.Run(100, centre);
        REQUIRE(Yd(sim.Member.Bot, centre) < 0.5f);
    }

    SECTION("every start round a hazard between the member and its patch")
    {
        for (uint32 i = 0; i < 72; ++i)
            for (float const away : { 2.0f, 6.0f, 9.0f, 14.0f, 25.0f })
            {
                float const angle = float(i) * float(M_PI) / 36.0f;
                Sim sim;
                sim.Member = At({ 100.0f + away * std::cos(angle), away * std::sin(angle) }, { Shelter(112, 0, 5, 5, 1) },
                    { Ground(100.0f, 0.0f, 6.5f) });
                sim.Run(600, { 112.0f, 0.0f });
                INFO("start " << i * 5 << " degrees, " << away << " yd");
                REQUIRE(sim.Escapes <= 1);
                REQUIRE(sim.Reversals == 0);
                REQUIRE(sim.Entered == 0);
                REQUIRE(ShelterAt(sim.Member.Shelters, sim.Member.Bot.first, sim.Member.Bot.second, 0.0f) == 0);
            }
    }
}

TEST_CASE("BotShelterPlan: a shelter that is an area effect is no hazard to the member sheltering in it", "[bots][shelter]")
{
    // The Winter Squall's ring (10 yd, the member's 1.5 yd reach added), patch 7 out of reach of the wind's end.
    BotShelterEllipse const ring = Shelter(4519.3f, -5300.5f, 10, 10, 9);
    BotShelterEllipse const patch = Shelter(4488.1f, -5344.6f, 3.6f, 3.5f, 7);
    EscapeShape const effect = Ground(ring.X, ring.Y, 11.5f);
    Point const centre{ ring.X, ring.Y };

    SECTION("the ring is the only shelter in reach")
    {
        View view = At({ 4519.3f, -5325.0f }, { patch, ring }, { effect });
        view.ReachYd = 30.0f;
        REQUIRE(Choose(view, 1, centre).Index == -1);

        view.Shapes.clear();
        view.Effects = { { 1, effect } };
        Goal const goal = Choose(view, 1, centre);
        REQUIRE(goal.Index == 1);
        REQUIRE(Yd(goal.Spot, centre) < 0.01f);
        REQUIRE_FALSE(goal.HasLeg);
        Goal kept = goal;
        REQUIRE(Keep(view, kept));

        Sim sim;
        sim.Member = view;
        sim.Order = goal;
        sim.HasOrder = true;
        sim.Run(300, centre);
        REQUIRE(sim.Escapes == 0);
        REQUIRE(sim.Order.Index == 1);
        REQUIRE(Yd(sim.Member.Bot, centre) < 0.5f);
    }

    SECTION("the ring is a hazard on the way to another shelter, and to a member that waits")
    {
        BotShelterEllipse const beyond = Shelter(ring.X, ring.Y + 30.0f, 5, 5, 10);
        View view = At({ ring.X, ring.Y - 30.0f }, { beyond, ring }, {});
        view.Effects = { { 1, effect } };
        view.ReachYd = 100.0f;
        Goal const goal = Choose(view, 0, { beyond.X, beyond.Y });
        REQUIRE(goal.Index == 0);
        REQUIRE(goal.HasLeg);
        REQUIRE(WalkClear({ effect }, { view.Bot, goal.Leg }));
        REQUIRE(ShapesFor(view, 1).empty());
        REQUIRE(ShapesFor(view, 0).size() == 1);
        REQUIRE(ShapesFor(view, -1).size() == 1);
    }

    SECTION("a second hazard inside the ring")
    {
        // A 5 yd Snowdrift 3 yd from the ring's centre.
        EscapeShape const drift = Ground(ring.X + 3.0f, ring.Y, 6.5f);
        Sim sim;
        sim.Member = At(centre, { patch, ring }, { drift });
        sim.Member.Effects = { { 1, effect } };
        sim.Member.ReachYd = 30.0f;
        sim.Order.Index = 1;
        sim.Order.Spot = centre;
        sim.HasOrder = true;
        sim.Run(300, centre);
        REQUIRE(sim.Order.Index == 1);
        REQUIRE(sim.Escapes == 1);
        REQUIRE(sim.Reversals == 0);
        REQUIRE(sim.Entered == 0);
        REQUIRE(Clear({ drift }, sim.Member.Bot, BotHazard::COMBAT_TRIGGER_MARGIN));
        REQUIRE(InEllipse(ring, sim.Member.Bot.first, sim.Member.Bot.second, 0.0f));
    }
}

namespace
{
    /// A caster in a fight between winds, no shelter order: the posture closes to 3 yd of the victim (the interference close),
    /// the escape leaves the effects in \a query. The changes from posture to escape over 30 s; the farthest it got from the victim.
    uint32 FightTurns(BotHazard::EscapeQuery query, float& farthest)
    {
        constexpr float StepYd = 7.0f * 0.06f;
        Point const victim{ query.VictimX, query.VictimY };
        uint32 turns = 0;
        bool escaping = false;
        bool hasSpot = false;
        Point spot;
        farthest = 0.0f;
        for (uint32 i = 0; i < 500; ++i)
        {
            Point at{ query.BotX, query.BotY };
            Point to = at;
            if (!Clear(query.Shapes, at, escaping ? BotHazard::COMBAT_RELEASE_MARGIN : BotHazard::COMBAT_TRIGGER_MARGIN))
            {
                if (!escaping)
                    ++turns;
                escaping = true;
                if (!hasSpot)
                {
                    BotHazard::EscapeChoice const choice = BotHazard::ChooseEscapeSpot(query);
                    REQUIRE_FALSE(choice.Safe.empty());
                    spot = { choice.Safe.front().X, choice.Safe.front().Y };
                    hasSpot = true;
                }
                to = spot;
            }
            else
            {
                escaping = false;
                hasSpot = false;
                if (Yd(at, victim) > 3.0f)
                    to = victim;
            }
            float const d = Yd(at, to);
            if (d > 0.01f)
            {
                float const step = std::min(1.0f, StepYd / d);
                query.BotX += (to.first - at.first) * step;
                query.BotY += (to.second - at.second) * step;
            }
            farthest = std::max(farthest, Yd({ query.BotX, query.BotY }, victim));
        }
        return turns;
    }
}

TEST_CASE("BotShelterPlan: a member fighting The Winter Squall between winds stays in its ring", "[bots][shelter]")
{
    // A caster 2 yd from the Squall, held within 22 yd of it.
    BotHazard::EscapeQuery query;
    query.BotX = 2.0f;
    query.HasVictim = true;
    query.HoldLimit = 22.0f;
    float farthest = 0.0f;

    SECTION("the ring as a hazard takes turns with the close on the victim")
    {
        query.Shapes = { Ground(0.0f, 0.0f, 11.5f) };
        REQUIRE(FightTurns(query, farthest) > 5);
        REQUIRE(farthest > 11.5f);
    }

    SECTION("the area that holds the fight is no shape")
    {
        REQUIRE(FightTurns(query, farthest) == 0);
        REQUIRE(farthest < 3.0f);
    }

    SECTION("an escape from another effect stays inside the area")
    {
        // An effect beside the Squall, over the caster and not the Squall. The ranged band alone sends the caster out of the ring.
        query.Shapes = { Ground(7.5f, 0.0f, 5.5f) };
        query.PreferMin = 15.0f;
        BotHazard::EscapeChoice choice = BotHazard::ChooseEscapeSpot(query);
        REQUIRE_FALSE(choice.Safe.empty());
        REQUIRE(choice.Safe.front().VictimYd > 11.5f);

        query.PreferMin = 0.0f;
        query.HasPreferDisk = true;
        query.PreferDiskRadius = 9.0f;
        choice = BotHazard::ChooseEscapeSpot(query);
        REQUIRE_FALSE(choice.Safe.empty());
        REQUIRE(choice.Safe.front().VictimYd <= 9.0f);
        REQUIRE(FightTurns(query, farthest) == 1);
        REQUIRE(farthest <= 9.0f);

        // An effect over the whole area outranks it: the spots outside remain.
        query.Shapes = { Ground(0.0f, 0.0f, 13.5f) };
        choice = BotHazard::ChooseEscapeSpot(query);
        REQUIRE_FALSE(choice.Safe.empty());
        REQUIRE(choice.Safe.front().VictimYd > 13.5f);
    }
}

TEST_CASE("BotShelterPlan: the tank leaves a shelter when it reaches the pack's own shelter before the hazard", "[bots][shelter]")
{
    // 122 yd to the pack and 122 back at 7 yd/s with 3 s spare waits 30 s of calm out; 45 yd on to the next shelter does not.
    REQUIRE(BotShelterPlan::Leave(37857, 37000, 15000).Hold);
    REQUIRE(BotShelterPlan::Leave(36388, 37000, 30090).Hold);
    REQUIRE_FALSE(BotShelterPlan::Leave(26857, 37000, 30090).Hold);
    REQUIRE(BotShelterPlan::Leave(26857, 37000, 25511).Hold);
    // A way longer than any calm starts in the calm's first half.
    REQUIRE_FALSE(BotShelterPlan::Leave(60000, 37000, 30000).Hold);
}

TEST_CASE("Shelter plan: the seek starts early enough for the longest walk of the members out of shelter", "[botshelter]")
{
    // Everyone in shelter, or a short walk: the least lead.
    REQUIRE(BotShelterPlan::LeadMs({}, 3000, 6000, 37000) == 6000);
    REQUIRE(BotShelterPlan::LeadMs({ 1200, 2500 }, 3000, 6000, 37000) == 6000);
    // One member 98 yd away at 7 yd/s.
    REQUIRE(BotShelterPlan::LeadMs({ 1200, 14000 }, 3000, 6000, 37000) == 17000);
    // Never longer than the calm.
    REQUIRE(BotShelterPlan::LeadMs({ 60000 }, 3000, 6000, 37000) == 37000);
}

TEST_CASE("Shelter plan: a member at the edge of the hazard's area enters only when it is in shelter before the hazard", "[botshelter]")
{
    // The hazard is on or announced.
    REQUIRE(BotShelterPlan::Leave(6000, 37000, 0).Hold);
    // 98 yd to the first shelter: not with 13 s left, but with 30 s.
    REQUIRE(BotShelterPlan::Leave(17000, 37000, 13000).Hold);
    REQUIRE_FALSE(BotShelterPlan::Leave(17000, 37000, 30000).Hold);
}

TEST_CASE("Shelter plan: a wiped party enters the empty area behind its tank", "[botshelter]")
{
    using enum BotShelterPlan::OpenWait;
    // A member that runs back alone does not start the cycle for itself.
    REQUIRE(BotShelterPlan::OpensArea(false, true, false, 0, 60000) == Tank);
    REQUIRE(BotShelterPlan::OpensArea(false, true, true, 30000, 60000) == Tank);
    // The tank waits for everyone, then goes in.
    REQUIRE(BotShelterPlan::OpensArea(true, true, false, 0, 60000) == Party);
    REQUIRE(BotShelterPlan::OpensArea(true, true, true, 0, 60000) == None);
    // No living tank: together. Nobody waits for good.
    REQUIRE(BotShelterPlan::OpensArea(false, false, false, 0, 60000) == Party);
    REQUIRE(BotShelterPlan::OpensArea(false, false, true, 0, 60000) == None);
    REQUIRE(BotShelterPlan::OpensArea(false, true, false, 60000, 60000) == None);
    // After a wipe the tank is still on its run from the entrance 60 s later: the members at the edge wait on.
    REQUIRE(BotShelterPlan::OpensArea(false, true, false, 60200, BotShelterPlan::OpenBoundMs(false)) == None);
    REQUIRE(BotShelterPlan::OpensArea(false, true, false, 60200, BotShelterPlan::OpenBoundMs(true)) == Tank);
    REQUIRE(BotShelterPlan::OpensArea(false, true, false, 200000, BotShelterPlan::OpenBoundMs(true)) == None);
}

TEST_CASE("Shelter plan: the party stands apart where the shelter has the room", "[botshelter]")
{
    BotShelterEllipse const wide = Shelter(0, 0, 9, 9, 1);
    for (uint32 slot = 0; slot < RING_SLOTS; ++slot)
        REQUIRE(Yd(MemberSpot(wide, { 0.0f, 0.0f }, slot), MemberSpot(wide, { 0.0f, 0.0f }, slot + 1)) > 5.5f);

    // A narrow one: as far out as it goes on each side, never outside it.
    BotShelterEllipse const narrow = Shelter(0, 0, 9, 3.5f, 1);
    REQUIRE(Yd(MemberSpot(narrow, { 0.0f, 0.0f }, 0), { 0.0f, 0.0f }) > RING_YD - 0.3f);
    for (uint32 slot = 0; slot < RING_SLOTS; ++slot)
    {
        Point const at = MemberSpot(narrow, { 0.0f, 0.0f }, slot);
        REQUIRE(InEllipse(narrow, at.first, at.second, 0.0f));
    }
}

TEST_CASE("Shelter plan: a member that stops a yard short of its place is in shelter", "[botshelter]")
{
    // The small patches of Enduring Winter (1, 2, 6 and 7), the tank on the centre and off it.
    for (BotShelterEllipse const& patch : { Shelter(0, 0, 6.3f, 5.2f, 1), Shelter(0, 0, 4.1f, 4.4f, 2), Shelter(0, 0, 5.3f, 4.9f, 6), Shelter(0, 0, 3.6f, 3.5f, 7) })
        for (Point const& tank : { Point{ 0.0f, 0.0f }, Point{ 1.0f, -1.0f } })
            for (uint32 slot = 0; slot < RING_SLOTS; ++slot)
            {
                Point const at = MemberSpot(patch, tank, slot);
                for (uint32 side = 0; side < 16; ++side)
                {
                    float const angle = float(side) * float(M_PI) / 8.0f;
                    REQUIRE(InEllipse(patch, at.first + std::cos(angle), at.second + std::sin(angle), 0.0f));
                }
            }
}

TEST_CASE("Shelter plan: a melee member strikes from inside the shelter", "[botshelter]")
{
    BotShelterEllipse const patch = Shelter(0, 0, 6, 6, 1);
    Point const spot{ -4.0f, 0.0f };
    constexpr float Reach = 5.0f;

    // In reach from its place: it stays.
    std::optional<Point> const kept = StrikeSpot(patch, {}, spot, { -1.0f, 0.0f }, Reach);
    REQUIRE(kept.has_value());
    REQUIRE(Yd(*kept, spot) == 0.0f);

    // A target at the rim and one just outside it: a place inside that reaches it.
    for (Point const& target : { Point{ 5.0f, 0.0f }, Point{ 8.0f, 0.0f }, Point{ 0.0f, 7.5f } })
    {
        std::optional<Point> const at = StrikeSpot(patch, {}, spot, target, Reach);
        REQUIRE(at.has_value());
        REQUIRE(InEllipse(patch, at->first, at->second, MEMBER_RIM_YD));
        REQUIRE(Yd(*at, target) <= Reach - STRIKE_SPARE_YD);
    }

    // Too far outside: none.
    REQUIRE_FALSE(StrikeSpot(patch, {}, spot, { 14.0f, 0.0f }, Reach).has_value());

    // A ground area over every place that reaches: none; one beside them leaves a place.
    REQUIRE_FALSE(StrikeSpot(patch, { Ground(4.5f, 0.0f, 4.0f) }, spot, { 7.0f, 0.0f }, Reach).has_value());
    std::optional<Point> const beside = StrikeSpot(patch, { Ground(0.0f, -8.0f, 3.0f) }, spot, { 7.0f, 0.0f }, Reach);
    REQUIRE(beside.has_value());
    REQUIRE(Clear({ Ground(0.0f, -8.0f, 3.0f) }, *beside, SPOT_CLEARANCE_YD));

    // One over both straight ways to the target: a place beside them that reaches.
    std::vector<BotHazard::EscapeShape> const between{ Ground(3.0f, -2.5f, 1.0f) };
    std::optional<Point> const round = StrikeSpot(patch, between, spot, { 6.0f, 0.0f }, Reach);
    REQUIRE(round.has_value());
    REQUIRE(Clear(between, *round, SPOT_CLEARANCE_YD));
    REQUIRE(InEllipse(patch, round->first, round->second, MEMBER_RIM_YD));
    REQUIRE(Yd(*round, { 6.0f, 0.0f }) <= Reach - STRIKE_SPARE_YD);
}

TEST_CASE("BotShelterPlan: the tank walks on to a shelter nearer to its pack while the hazard would meet the whole way", "[bots][shelter]")
{
    // The whole way takes longer than the calm that is left, the shelter on it does not.
    REQUIRE(BotShelterPlan::Leave(23800, 37000, 18600).Hold);
    REQUIRE(BotShelterPlan::WalksOn(10000, 3000, 18600, 70.0f));
    REQUIRE(BotShelterPlan::WalksOn(15600, 3000, 18600, 70.0f));
    REQUIRE_FALSE(BotShelterPlan::WalksOn(15601, 3000, 18600, 70.0f));
    // A shelter that is hardly nearer is not worth the walk.
    REQUIRE_FALSE(BotShelterPlan::WalksOn(2000, 3000, 18600, 19.0f));
}

TEST_CASE("BotShelterPlan: a member leaves its shelter for the tank's only when a heal does not reach from one to the other", "[bots][shelter]")
{
    REQUIRE(LeavesForTanks(-1.0f));             // it stands on none
    REQUIRE_FALSE(LeavesForTanks(12.0f));       // two parts of one shelter, or neighbours
    REQUIRE_FALSE(LeavesForTanks(HEAL_APART_YD));
    REQUIRE(LeavesForTanks(66.0f));
}

TEST_CASE("BotShelterPlan: a healthy member comes a little late to the tank's shelter", "[bots][shelter]")
{
    CHECK(BotShelterPlan::JoinLateMs(80.0f) == GATHER_LATE_MS);
    CHECK(BotShelterPlan::JoinLateMs(79.0f) == 1000);
}

TEST_CASE("BotShelterPlan: a pack beyond the hazard's reach asks for the walk out of it only", "[bots][shelter]")
{
    BotShelterPlan::Point out;
    // Harsh Winds reach Enduring Winter past a slanted line; the pack stands at x 4315.
    BotShelterEdge const winds{ 0.45399f, 0.89101f, -2978.3f };
    // Members the wind strikes, and members that stand it out in the open.
    REQUIRE(winds.PastYd(4364.0f, -5566.0f) >= 0.0f);
    REQUIRE(winds.PastYd(4403.0f, -5531.0f) > 40.0f);
    REQUIRE(winds.PastYd(4381.0f, -5579.0f) < 0.0f);
    REQUIRE(winds.PastYd(4336.0f, -5605.0f) < -40.0f);
    std::optional<float> const yd = BotShelterPlan::ExposedYd({ { 4421.0f, -5506.0f }, { 4399.0f, -5530.0f }, { 4339.0f, -5590.0f }, { 4315.0f, -5601.0f } }, winds, out);
    REQUIRE(yd);
    REQUIRE(std::abs(winds.PastYd(out.first, out.second)) < 0.01f);
    REQUIRE(out.first < 4399.0f);
    REQUIRE(out.first > 4339.0f);
    REQUIRE(std::abs(*yd - (32.56f + std::hypot(out.first - 4399.0f, out.second + 5530.0f))) < 0.1f);
    // The way there and back is longer than the calm that is left, the way out is not.
    REQUIRE(BotShelterPlan::Leave(46776, 37000, 15082).Hold);
    REQUIRE_FALSE(BotShelterPlan::Leave(uint32(*yd / 7.0f * 1000.0f) + 3000, 37000, 15082).Hold);
    REQUIRE(BotShelterPlan::Leave(uint32(*yd / 7.0f * 1000.0f) + 3000, 37000, 9035).Hold);
    BotShelterEdge const zero{ 1.0f, 0.0f, 0.0f };
    // A walk that comes back into the reach counts up to its last way out.
    std::optional<float> const twice = BotShelterPlan::ExposedYd({ { 10.0f, 0.0f }, { -10.0f, 0.0f }, { 10.0f, 0.0f }, { -10.0f, 0.0f } }, zero, out);
    REQUIRE(twice);
    REQUIRE(std::abs(*twice - 50.0f) < 0.01f);
    // A pack in the reach has no such way; a walk that never enters it is free.
    REQUIRE_FALSE(BotShelterPlan::ExposedYd({ { -10.0f, 0.0f }, { 10.0f, 0.0f } }, zero, out));
    REQUIRE_FALSE(BotShelterPlan::ExposedYd({}, zero, out));
    REQUIRE(BotShelterPlan::ExposedYd({ { -10.0f, 0.0f }, { -20.0f, 0.0f } }, zero, out) == 0.0f);
    // As the others seek shelter the tank goes on only when it is out in time.
    REQUIRE(BotShelterPlan::WalksOut(4700, 5800));
    REQUIRE_FALSE(BotShelterPlan::WalksOut(4900, 5800));
    REQUIRE_FALSE(BotShelterPlan::WalksOut(0, 0));
}

TEST_CASE("BotShelterPlan: the shelter a creature's fight opens counts only for a party about to begin it", "[bots][shelter]")
{
    ObjectGuid const squall = ObjectGuid::Create<HighGuid::Creature>(2825, 250478, 7), other = ObjectGuid::Create<HighGuid::Creature>(2825, 241869, 8);
    BotShelterEllipse ring = Shelter(4519.3f, -5300.5f, 10.0f, 10.0f, 9);
    ring.Opener = squall;
    std::vector<BotShelterEllipse> const all{ Shelter(4488.1f, -5344.6f, 3.6f, 3.5f, 7), ring };
    std::vector<BotShelterEllipse> kept = all;
    KeepOpened(kept, [&](ObjectGuid const& opener) { return opener == other; });
    REQUIRE(kept.size() == 1);
    REQUIRE(kept[0].Order == 7);
    kept = all;
    KeepOpened(kept, [&](ObjectGuid const& opener) { return opener == squall; });
    REQUIRE(kept.size() == 2);
    // Its fight has begun: it stands as any other.
    kept = all;
    kept[1].Opener.Clear();
    KeepOpened(kept, [](ObjectGuid const&) { return false; });
    REQUIRE(kept.size() == 2);
    // From the shelter two before it, 110 yd away with 26 s to the hazard, the pull ends in time at its own shelter and not at the last one
    // on the way, 54 yd back.
    REQUIRE_FALSE(Leave(uint32(110.0f / 7.0f * 1000.0f) + 6000, 35800, 26000).Hold);
    REQUIRE(Leave(uint32(164.0f / 7.0f * 1000.0f) + 3000, 35800, 26000).Hold);
}

TEST_CASE("BotShelterPlan: the creature whose death ends the hazard is killed before the puller fetches the next pack", "[bots][shelter]")
{
    // 13M left at 0.8M a second, the next pack 55 yd away.
    REQUIRE_FALSE(FetchesBesideEnder(16.0, 7.9));
    // Those left with it deal a third of the rate: 11M at 0.9M a second is alive when the pack 94 yd away has been brought.
    REQUIRE_FALSE(FetchesBesideEnder(12.1, 13.4));
    REQUIRE_FALSE(FetchesBesideEnder(5.6, 13.4));
    REQUIRE(FetchesBesideEnder(4.0, 13.4));
    // A boss waits for its death.
    REQUIRE_FALSE(FetchesBesideEnder(3.0, 13.4, true));
    REQUIRE_FALSE(FetchesBesideEnder(4.0, 7.9));
    REQUIRE_FALSE(FetchesBesideEnder(-1.0, 7.9));
    // Dead before the hazard comes again, it keeps no pull waiting.
    REQUIRE(EndsBefore(7.0, 20000));
    REQUIRE_FALSE(EndsBefore(7.0, 7000));
    REQUIRE_FALSE(EndsBefore(-1.0, 20000));
}

TEST_CASE("BotShelterPlan: the creature whose death ends the hazard is fought inside its own shelter", "[bots][shelter]")
{
    ObjectGuid const squall = ObjectGuid::Create<HighGuid::Creature>(2825, 250478, 7);
    BotShelterEllipse ring = Shelter(4519.3f, -5300.5f, 10.0f, 10.0f, 9);
    ring.Opener = squall;
    std::vector<BotShelterEllipse> shelters{ Shelter(4519.0f, -5301.0f, 3.6f, 3.5f, 7), ring };
    // The one it makes itself, before its fight as after its beginning, not the plain ground it stands on.
    REQUIRE(EnderShelter(shelters, 4519.3f, -5300.5f) == 1);
    shelters[1].Opener.Clear();
    shelters[1].Effect = ObjectGuid::Create<HighGuid::AreaTrigger>(2825, 44242, 9);
    REQUIRE(EnderShelter(shelters, 4519.3f, -5300.5f) == 1);
    REQUIRE(EnderShelter(shelters, 4540.0f, -5300.5f) == -1);
    shelters.pop_back();
    REQUIRE(EnderShelter(shelters, 4519.3f, -5300.5f) == -1);

    // The tank comes from the south-west; each place lies in the ring, a fighting member's yard inside its rim, in melee reach of its centre.
    Point const from{ 4502.0f, -5331.0f };
    std::vector<Point> const places = EnderStands(ring, from);
    REQUIRE(places.size() == ENDER_STAND_BEARINGS);
    auto const yd = [](Point const& a, Point const& b) { return std::hypot(a.first - b.first, a.second - b.second); };
    for (std::size_t i = 0; i < places.size(); ++i)
    {
        REQUIRE(InEllipse(ring, places[i].first, places[i].second, MEMBER_RIM_YD));
        REQUIRE(yd(places[i], { ring.X, ring.Y }) < 7.0f);
        REQUIRE(yd(from, places[0]) <= yd(from, places[i]) + 0.01f);
        for (std::size_t j = 0; j < i; ++j)
            REQUIRE(yd(places[i], places[j]) > 1.0f);
    }
    // The next ones lie beside the first, the last one behind the creature.
    REQUIRE(yd(places[0], places[1]) < 3.5f);
    REQUIRE(yd(places[0], places[2]) < 3.5f);
    REQUIRE(yd(places[0], places.back()) > 11.0f);
}

TEST_CASE("BotShelterPlan: a fighting member's walk ends where its posture stops it", "[bots][shelter]")
{
    // Nine tenths of a yard short of its spot: neither is done, so both walk it on.
    REQUIRE_FALSE(Settled(true, true, false, 0.9f));
    REQUIRE_FALSE(Settled(true, false, false, 0.9f));
    // On the spot both let it stand, on the shelter's rim too, and at a leg of the walk the next leg follows.
    REQUIRE(Settled(true, false, false, ON_SPOT_YD));
    REQUIRE(Settled(true, true, true, 0.5f));
    // Fighting nothing it stops once it is inside.
    REQUIRE(Settled(false, true, false, 1.9f));
    REQUIRE_FALSE(Settled(false, true, true, 1.9f));
    REQUIRE_FALSE(Settled(false, false, false, 0.5f));
}

TEST_CASE("BotShelterPlan: a member with a spot in a shelter is moved by its shelter order alone", "[bots][shelter]")
{
    REQUIRE(OrderMoves(true, true, false));
    // No seek, no spot yet, or a wait outside a ground hazard: the run's other orders move it.
    REQUIRE_FALSE(OrderMoves(false, true, false));
    REQUIRE_FALSE(OrderMoves(true, false, false));
    REQUIRE_FALSE(OrderMoves(true, true, true));
}

TEST_CASE("BotShelterPlan: a sheltered member walks out of an area cast when it must", "[bots][shelter]")
{
    // A 4 s cast, 10 yd to its edge at 7 yd a second: it stays 1.2 s.
    REQUIRE(StaysUnder(4.0f, 10.0f, 7.0f));
    REQUIRE(StaysUnder(2.8f, 10.0f, 7.0f));
    REQUIRE_FALSE(StaysUnder(2.7f, 10.0f, 7.0f));
    // On its way out it does not turn back: the walk left shrinks with the time left.
    for (float walked = 0.0f; walked <= 1.4f; walked += 0.1f)
        REQUIRE_FALSE(StaysUnder(2.7f - walked, 10.0f - 7.0f * walked, 7.0f));
    // A snared member leaves sooner, one at the edge later.
    REQUIRE_FALSE(StaysUnder(4.0f, 10.0f, 3.5f));
    REQUIRE(StaysUnder(1.5f, 1.0f, 7.0f));
    // Ground that is a hazard already, and a member that cannot walk.
    REQUIRE_FALSE(StaysUnder(-1.0f, 10.0f, 7.0f));
    REQUIRE_FALSE(StaysUnder(4.0f, 10.0f, 0.0f));
}

TEST_CASE("BotShelterPlan: the seek starts early enough that a prison finds the members in shelter", "[bots][shelter]")
{
    // The prison lands 4.9 s before the hazard, 24 yd (3.4 s) to walk.
    REQUIRE_FALSE(SeeksBeforePrison(6000, 10900, 3400));
    REQUIRE(SeeksBeforePrison(4400, 9300, 3400));
    // Too late for the walk already: the seek still starts, those nearer are in it.
    REQUIRE(SeeksBeforePrison(1000, 5900, 3400));
    // Broken long before the hazard, after it, or none known.
    REQUIRE_FALSE(SeeksBeforePrison(3000, 12000, 3400));
    REQUIRE_FALSE(SeeksBeforePrison(6000, 6000, 3400));
    REQUIRE_FALSE(SeeksBeforePrison(-1, 6000, 3400));
}

TEST_CASE("BotShelterPlan: a fetch ends where the puller's pull reaches the creature", "[bots][shelter]")
{
    std::vector<Point> const way = { { 0.0f, 0.0f }, { 60.0f, 0.0f }, { 60.0f, 50.0f } };
    float yd = 0.0f;
    Point at = TurnsBackAt(way, 30.0f, yd);
    REQUIRE(std::fabs(yd - 80.0f) < 0.01f);
    REQUIRE(std::fabs(at.first - 60.0f) < 0.01f);
    REQUIRE(std::fabs(at.second - 20.0f) < 0.01f);
    at = TurnsBackAt(way, 70.0f, yd);
    REQUIRE(std::fabs(yd - 40.0f) < 0.01f);
    REQUIRE(std::fabs(at.first - 40.0f) < 0.01f);
    at = TurnsBackAt(way, 200.0f, yd);  // it reaches the creature from where it stands
    REQUIRE(yd == 0.0f);
    REQUIRE(at.first == 0.0f);
    REQUIRE(TurnsBackAt(way, 0.0f, yd) == way.back());
    // 110 yd to the pull, 37 yd from it to a shelter, the hazard in 18 s: the whole way is too long, the way to the cast and
    // the 13 yd to the shelter beside it are not.
    REQUIRE(Leave(uint32((110.0f + 37.0f) / 7.0f * 1000.0f) + 3000, 35800, 18000).Hold);
    REQUIRE_FALSE(Leave(uint32((80.0f + 13.0f) / 7.0f * 1000.0f) + 3000, 35800, 18000).Hold);
}

TEST_CASE("BotShelterPlan: a gather under the seek is brought to the shelter", "[bots][shelter]")
{
    // On its walk the puller leaves the rest and takes what it drew to its spot, 33 yd off; without a stand yet or with one elsewhere.
    REQUIRE(SeekInGather(false, 33.0f, std::numeric_limits<float>::max(), true) == GatherSeek::ToShelter);
    REQUIRE(SeekInGather(false, 33.0f, 60.0f, true) == GatherSeek::ToShelter);
    // The stand is there: the walk goes on, and the pack closes on the puller at the spot.
    REQUIRE(SeekInGather(false, 20.0f, 0.0f, true) == GatherSeek::GoesOn);
    REQUIRE(SeekInGather(true, 1.5f, 0.0f, true) == GatherSeek::GoesOn);
    // A stand off the spot does not wait for the pack to close.
    REQUIRE(SeekInGather(true, 43.0f, 43.0f, true) == GatherSeek::Ends);
    // The end of the walk to the stand lies on the spot.
    REQUIRE(SeekInGather(true, BotPullApproach::RegroupYd(true, 20.0f), 0.0f, true) == GatherSeek::GoesOn);
    // The hazard is there before the puller: it goes on as it was.
    REQUIRE(SeekInGather(false, 73.0f, 60.0f, false) == GatherSeek::GoesOn);
    REQUIRE(SeekInGather(true, 43.0f, 43.0f, false) == GatherSeek::GoesOn);
    REQUIRE(GatherInTime(5400, 5800));
    REQUIRE(GatherInTime(9500, 7100));
    REQUIRE_FALSE(GatherInTime(9100, 700));
    // While it runs a spot close by is worth the walk.
    REQUIRE(GatherInTime(2500, 0));
    REQUIRE_FALSE(GatherInTime(8600, 0));
}

TEST_CASE("BotShelterPlan: a raise under way ends before the walk to the shelter", "[bots][shelter]")
{
    REQUIRE(RaisesFirst(900, 2200, 3800));
    REQUIRE_FALSE(RaisesFirst(1500, 5400, 6000));
    // The hazard runs already.
    REQUIRE_FALSE(RaisesFirst(100, 100, 0));
}

TEST_CASE("BotShelterPlan: a gather is fought before the hazard's reach while the way on enters it too late", "[bots][shelter]")
{
    uint32 const calm = 38800;
    // The first pack inside lies a walk of 18 s to and on to a shelter away: the hazard is announced, runs, or comes too soon.
    REQUIRE(EntersTooLate(true, 18000, calm, 4000));
    REQUIRE(EntersTooLate(true, 18000, calm, 0));
    REQUIRE(EntersTooLate(true, 18000, calm, 17000));
    REQUIRE_FALSE(EntersTooLate(true, 18000, calm, calm));
    // A pack drawn from outside the reach is no way into it.
    REQUIRE_FALSE(EntersTooLate(false, 18000, calm, 4000));
    // A way no calm can hold starts early in the calm.
    REQUIRE_FALSE(EntersTooLate(true, 45000, calm, 30000));
    REQUIRE(EntersTooLate(true, 45000, calm, 10000));

    REQUIRE(StandsBeforeReach(false, true, true, true));
    REQUIRE_FALSE(StandsBeforeReach(true, true, true, true));
    REQUIRE_FALSE(StandsBeforeReach(false, false, true, true));
    REQUIRE_FALSE(StandsBeforeReach(false, true, false, true));
    REQUIRE_FALSE(StandsBeforeReach(false, true, true, false));
}

TEST_CASE("BotShelterPlan: a hazard interrupts a gather's draw and the draw goes on after it", "[bots][shelter]")
{
    DrawView view;
    view.Fights = true;
    view.LegsLeft = true;
    view.UntilHazardMs = 4000;
    view.UntilCalmMs = 15200;
    // Outside the reach the puller waits while the next leg enters it too late, and goes on when it does not.
    REQUIRE(PausesDraw(view) == DrawPause::None);
    view.TooLate = true;
    REQUIRE(PausesDraw(view) == DrawPause::Here);
    // A wait goes on outside the reach while the party seeks shelter, also after a step back out of it, unless the leg leads elsewhere.
    view.TooLate = false;
    view.Waits = true;
    REQUIRE(PausesDraw(view) == DrawPause::None);
    view.Seeks = true;
    REQUIRE(PausesDraw(view) == DrawPause::Here);
    view.LegOutside = true;
    REQUIRE(PausesDraw(view) == DrawPause::None);
    view = DrawView{ .Fights = true, .LegsLeft = true, .TooLate = true, .UntilHazardMs = 4000, .UntilCalmMs = 15200 };
    // Inside: the shelter it reaches in time, though the edge is nearer.
    view.InReach = true;
    REQUIRE(PausesDraw(view) == DrawPause::None);
    view.Seeks = true;
    view.ShelterMs = 6500;
    view.EdgeMs = 1000;
    REQUIRE(PausesDraw(view) == DrawPause::Shelter);
    // The shelter lies too far: a few steps back lead out of the reach.
    view.ShelterMs = 9000;
    REQUIRE(PausesDraw(view) == DrawPause::Edge);
    view.EdgeMs = 10000;
    REQUIRE(PausesDraw(view) == DrawPause::Shelter);
    // The hazard is over before it is anywhere: it goes on.
    view.UntilHazardMs = 0;
    view.UntilCalmMs = 5000;
    REQUIRE(PausesDraw(view) == DrawPause::None);
    view.EdgeMs = NO_WAY_MS;
    view.ShelterMs = NO_WAY_MS;
    view.UntilCalmMs = 11000;
    REQUIRE(PausesDraw(view) == DrawPause::None);
    // Nothing drawn, nothing left to draw, or waited long enough.
    view.EdgeMs = 1000;
    REQUIRE(PausesDraw(view) == DrawPause::Edge);
    // The next creature is drawn from outside the reach: no wait, the way to it leads out.
    view.LegOutside = true;
    REQUIRE(PausesDraw(view) == DrawPause::None);
    view.LegOutside = false;
    view.Fights = false;
    REQUIRE(PausesDraw(view) == DrawPause::None);
    view.Fights = true;
    view.LegsLeft = false;
    REQUIRE(PausesDraw(view) == DrawPause::None);
    view.LegsLeft = true;
    view.HeldMs = DRAW_PAUSE_MAX_MS;
    REQUIRE(PausesDraw(view) == DrawPause::None);
}

TEST_CASE("BotShelterPlan: the walk to the stand waits outside the hazard and never for a shelter", "[bots][shelter]")
{
    REQUIRE(PausesWalk(DrawPause::Here) == DrawPause::Here);
    REQUIRE(PausesWalk(DrawPause::Edge) == DrawPause::Edge);
    REQUIRE(PausesWalk(DrawPause::None) == DrawPause::None);
    // A shelter it reaches in time becomes its stand.
    REQUIRE(PausesWalk(DrawPause::Shelter) == DrawPause::None);
}

TEST_CASE("Shelter: a member too far from its shelter waits beside a puller outside the hazard's reach", "[botshelter]")
{
    using BotShelterPlan::WaitsWithPuller;
    // 80 yd to the shelter with the hazard on, a few yards back to the puller.
    REQUIRE(WaitsWithPuller(true, 11000, 1500, 0));
    // The shelter is reached in time, or lies nearer than the puller.
    REQUIRE_FALSE(WaitsWithPuller(true, 6500, 1500, 4000));
    REQUIRE_FALSE(WaitsWithPuller(true, 5000, 6000, 0));
    // The puller stands in the reach itself, or does not wait.
    REQUIRE_FALSE(WaitsWithPuller(false, 11000, 1500, 0));
}

TEST_CASE("Shelter: a damage dealer breaks a prison first when it is in shelter before the hazard all the same", "[botshelter]")
{
    using BotShelterPlan::FreesFirst;
    // 30 yd to the prison with 0.6M health left, 30 yd back, 8.2 s before the wind.
    REQUIRE(FreesFirst(2600, 600000.0, 900000.0, 2600, 8200));
    // A whole one, or one on foot at the usual pace, takes too long.
    REQUIRE_FALSE(FreesFirst(2600, 1400000.0, 900000.0, 2600, 8200));
    REQUIRE_FALSE(FreesFirst(4300, 600000.0, 900000.0, 4300, 8200));
    // During the wind, and for a dealer whose damage is not known.
    REQUIRE_FALSE(FreesFirst(0, 100000.0, 900000.0, 0, 0));
    REQUIRE_FALSE(FreesFirst(1000, 600000.0, 0.0, 1000, 8200));
}

TEST_CASE("Shelter: a damage dealer stays at a prison a strike is about to reach", "[botshelter]")
{
    using BotShelterPlan::FreesFromStrike;
    // It stands at the prison, the strike lands in 6.6 s and the hazard comes in 6.2 s; 1.2 s out of the strike, 3.2 s to its shelter.
    REQUIRE(FreesFromStrike(0, 6600, 1200, 3200, 6200, 95.0f));
    // It leaves in time for its own way out of the strike.
    REQUIRE_FALSE(FreesFromStrike(0, 2000, 1200, 3200, 1600, 95.0f));
    REQUIRE(FreesFromStrike(0, 2100, 1200, 3200, 1700, 95.0f));
    // A walk there pays only when it still strikes the prison.
    REQUIRE(FreesFromStrike(1000, 6600, 1200, 3200, 6200, 95.0f));
    REQUIRE_FALSE(FreesFromStrike(1000, 4000, 1200, 3200, 3600, 95.0f));
    // The hazard is long on by the time it is in its shelter; a member with little health bears less of it.
    REQUIRE_FALSE(FreesFromStrike(0, 12000, 1200, 3200, 6200, 95.0f));
    REQUIRE_FALSE(FreesFromStrike(0, 8600, 1200, 3200, 6200, 60.0f));
    REQUIRE(FreesFromStrike(0, 8600, 1200, 3200, 6200, 95.0f));
    // No strike is coming.
    REQUIRE_FALSE(FreesFromStrike(0, -1, 1200, 3200, 6200, 95.0f));
}

TEST_CASE("Shelter: a member leaves the shelter beside an undrawn creature of the pull to the tank", "[botshelter]")
{
    using BotShelterPlan::LeavesToTank;
    // The tank is 70 yd from the creature: the member does not shelter in its reach.
    REQUIRE(LeavesToTank(false, 70.0f, 20.0f));
    // The tank stands at it, or its own shelter is there.
    REQUIRE_FALSE(LeavesToTank(false, 14.0f, 20.0f));
    REQUIRE_FALSE(LeavesToTank(false, 25.0f, 20.0f));
    // The tank itself goes where its pull is.
    REQUIRE_FALSE(LeavesToTank(true, 70.0f, 20.0f));

    // A shelter in that reach is none, the one farther off is taken.
    BotShelterPlan::IdleReach idle;
    BotHazard::EscapeShape creature;
    creature.X = 40.0f;
    creature.Y = 0.0f;
    creature.Radius = 20.0f;
    idle.Left.push_back(creature);
    REQUIRE(BotShelterPlan::Draws(idle, { 30.0f, 10.0f }, { { 0.0f, 0.0f }, { 30.0f, 10.0f } }) == 2);
    REQUIRE(BotShelterPlan::Draws(idle, { -30.0f, 0.0f }, { { 0.0f, 0.0f }, { -30.0f, 0.0f } }) == 0);
}

TEST_CASE("BotShelterPlan: a walk's end keeps the calm its own shelter needs", "[bots][shelter]")
{
    REQUIRE(EndLeadMs(0, 10000) == 10000);          // no shelter known at the end
    REQUIRE(EndLeadMs(14000, 10000) == 10000);
    uint32 const lead = EndLeadMs(5500, 10000);     // one 25 yd off
    REQUIRE(lead == 5500);
    // A walk of 19.5 s with 28.4 s of a 38.7 s calm left goes; the longest lead holds it for the next calm.
    REQUIRE_FALSE(Leave(19500 + lead, 38700, 28400).Hold);
    REQUIRE(Leave(19500 + 10000, 38700, 28400).Hold);
    REQUIRE(Leave(19500 + lead, 38700, 23400).Hold);
}

TEST_CASE("BotShelterPlan: the tank and the healer take one shelter", "[bots][shelter]")
{
    using BotShelterPlan::SharedOption;
    using BotShelterPlan::SharedShelter;
    // The tank's nearest is out of the healer's time, the next one serves both.
    std::vector<SharedOption> const far = { { 9, 2000, 14000, 0 }, { 8, 4500, 5000, 0 } };
    CHECK(SharedShelter(far, -1, 5800) == 8);
    // One that draws a creature the run leaves standing, for either of them, is none; one fought later comes last.
    CHECK(SharedShelter({ { 10, 10000, 13500, 2 }, { 8, 5000, 5000, 1 } }, -1, 17000) == 8);
    CHECK(SharedShelter({ { 10, 10000, 13500, 0 }, { 8, 5000, 5000, 1 } }, -1, 17000) == 10);
    // Neither comes in time: the one the later of the two reaches first, a few seconds into the hazard at most.
    CHECK(SharedShelter({ { 9, 2000, 7000, 0 }, { 8, 6200, 1000, 0 } }, -1, 5800) == 8);
    CHECK(SharedShelter({ { 9, 2000, 10300, 0 } }, -1, 5800) == 9);
    CHECK(SharedShelter({ { 9, 2000, 10301, 0 } }, -1, 5800) == -1);
    // Of several both reach in time the tank's nearest.
    CHECK(SharedShelter({ { 3, 4000, 1000, 0 }, { 5, 1000, 4000, 0 } }, -1, 6000) == 5);
    // The one the tank stands in, or was sent to, stays while it serves both.
    CHECK(SharedShelter({ { 3, 0, 9000, 0 }, { 5, 1000, 1000, 0 } }, 3, 6000) == 3);
    CHECK(SharedShelter({ { 3, 0, 12000, 0 }, { 5, 1000, 1000, 0 } }, 3, 6000) == 5);
    CHECK(SharedShelter({}, 3, 6000) == -1);
    // Before the shelter nearest to the tank the one that every other member gets to as well.
    CHECK(SharedShelter({ { 8, 4000, 3000, 0, 0 }, { 9, 2000, 4000, 0, 2 } }, -1, 8000) == 8);
    CHECK(SharedShelter({ { 8, 4000, 3000, 1, 0 }, { 9, 2000, 4000, 0, 1 } }, -1, 8000) == 8);
}

TEST_CASE("BotShelterPlan: a tank that brings its pack to a stand takes the shelter there", "[bots][shelter]")
{
    CHECK(KeptShelter(-1, -1, 12) == 12);
    CHECK(KeptShelter(10, -1, 12) == 12);       // it walks through another one on its way
    // Once the pair was sent to one the seek stays with it.
    CHECK(KeptShelter(10, 10, 12) == 10);
    CHECK(KeptShelter(-1, 10, 12) == 10);
    // No stand with a shelter: the one it stands in, else the one chosen before.
    CHECK(KeptShelter(9, 10, -1) == 9);
    CHECK(KeptShelter(-1, 10, -1) == 10);
    CHECK(KeptShelter(-1, -1, -1) == -1);
    // The healer reaches the stand's a little into the hazard and another one before it: the stand's is taken. Too late for the healer, it is not.
    CHECK(SharedShelter({ { 10, 4300, 1300 }, { 12, 1200, 8700 } }, KeptShelter(-1, -1, 12), 6900) == 12);
    CHECK(SharedShelter({ { 10, 4300, 1300 }, { 12, 1200, 11500 } }, KeptShelter(-1, -1, 12), 6900) == 10);
}

TEST_CASE("BotShelterPlan: the healer follows the tank into the hazard's reach", "[bots][shelter]")
{
    using BotShelterPlan::FollowsIn;
    CHECK(FollowsIn(50.0f, 7600, 1700, 100.0f));
    // Within reach of the tank it waits outside unharmed.
    CHECK_FALSE(FollowsIn(30.0f, 7600, 1700, 100.0f));
    // Too long in the hazard, or hurt already.
    CHECK(FollowsIn(34.0f, 8200, 500, 100.0f));
    CHECK_FALSE(FollowsIn(50.0f, 8200, 100, 100.0f));
    CHECK_FALSE(FollowsIn(50.0f, 7600, 1700, 79.0f));
}

TEST_CASE("BotShelterPlan: a tank that fights nothing goes to the healer's shelter", "[bots][shelter]")
{
    using BotShelterPlan::TankJoinsHealer;
    // Its nearest lies past the pack, 130 yards from the healer's.
    CHECK(TankJoinsHealer(false, 130.0f, 9000, 12000));
    // It reaches none by itself.
    CHECK(TankJoinsHealer(false, -1.0f, 9000, 12000));
    // The two are in heal reach of each other, a pack holds it, or the walk is too long.
    CHECK_FALSE(TankJoinsHealer(false, 25.0f, 9000, 12000));
    CHECK_FALSE(TankJoinsHealer(true, 130.0f, 9000, 12000));
    CHECK_FALSE(TankJoinsHealer(false, 130.0f, 17000, 12000));
    // With no shelter of its own it goes with the healer through the hazard's first seconds; alone it would bear all of it.
    CHECK(TankJoinsHealer(false, -1.0f, 13800, 6000));
    CHECK_FALSE(TankJoinsHealer(false, 130.0f, 13800, 6000));
    CHECK_FALSE(TankJoinsHealer(false, -1.0f, 14001, 6000));
    CHECK_FALSE(TankJoinsHealer(true, -1.0f, 13800, 6000));
}

TEST_CASE("BotShelterPlan: the healer's walk sets the start when the tank finds no shelter", "[bots][shelter]")
{
    using BotShelterPlan::MeasuresAll;
    CHECK(MeasuresAll(false, false, false));
    // The tank's own walk does once it finds one; a tank that fights holds the party where it is.
    CHECK_FALSE(MeasuresAll(false, false, true));
    CHECK_FALSE(MeasuresAll(false, true, false));
    CHECK(MeasuresAll(true, true, true));
}

TEST_CASE("BotShelterPlan: a puller that has drawn nothing goes into the shelter with its party", "[bots][shelter]")
{
    DrawView view{ .InReach = true, .Seeks = true, .LegsLeft = true, .UntilHazardMs = 10700, .UntilCalmMs = 21900, .ShelterMs = 7600, .EdgeMs = 1000 };
    CHECK(PausesDraw(view) == DrawPause::Shelter);
    // It stays there while the hazard lasts.
    view.ShelterMs = 0;
    view.UntilHazardMs = 0;
    CHECK(PausesDraw(view) == DrawPause::Shelter);
    // It draws on where nobody seeks, the pack is met outside the hazard's reach, or no shelter is reached in time.
    view.Seeks = false;
    CHECK(PausesDraw(view) == DrawPause::None);
    view.Seeks = true;
    view.LegOutside = true;
    CHECK(PausesDraw(view) == DrawPause::None);
    view.LegOutside = false;
    view.ShelterMs = 9000;
    CHECK(PausesDraw(view) == DrawPause::None);
    view.ShelterMs = NO_WAY_MS;
    CHECK(PausesDraw(view) == DrawPause::None);
}

TEST_CASE("BotShelterPlan: a strike over the shelter both go to does not send one past the creatures beside another", "[bots][shelter]")
{
    CHECK(WeighsAgain(5, 6, false));
    CHECK_FALSE(WeighsAgain(5, 5, false));
    CHECK_FALSE(WeighsAgain(5, 6, true));
    CHECK_FALSE(WeighsAgain(5, -1, false));     // it waits outside the strike
}

TEST_CASE("BotShelterPlan: a member that fell behind its fighting tank goes back to it", "[bots][shelter]")
{
    // Its own shelter lies as far from the tank, or it has none; the walk ends in the hazard's first seconds.
    CHECK(ReturnsToTank(true, 60.0f, 54.0f, 8500, 5000, GATHER_LATE_MS));
    CHECK(ReturnsToTank(true, 60.0f, -1.0f, 8500, 5000, GATHER_LATE_MS));
    CHECK_FALSE(ReturnsToTank(true, 60.0f, 54.0f, 9600, 5000, GATHER_LATE_MS));   // too far: its own shelter
    CHECK_FALSE(ReturnsToTank(true, 60.0f, 20.0f, 8500, 5000, GATHER_LATE_MS));   // its shelter is in the tank's reach
    CHECK_FALSE(ReturnsToTank(true, 20.0f, 54.0f, 2000, 5000, GATHER_LATE_MS));   // it is there: `StaysBesideTank`
    CHECK_FALSE(ReturnsToTank(false, 60.0f, 54.0f, 8500, 5000, GATHER_LATE_MS));
}

TEST_CASE("BotShelterPlan: a victim that does not fight yet leads no waiting puller out of its shelter", "[bots][shelter]")
{
    CHECK_FALSE(TankFights(false, true));
    CHECK(TankFights(true, true));
    CHECK(TankFights(false, false));
}

TEST_CASE("BotShelterPlan: a member waits the hazard out beside its fighting tank instead of in a shelter out of heal reach", "[bots][shelter]")
{
    CHECK(StaysBesideTank(true, 4.0f, 54.0f));
    // The tank fights nothing, the shelter is in reach, or the member is apart already: it takes the shelter.
    CHECK_FALSE(StaysBesideTank(false, 4.0f, 54.0f));
    CHECK_FALSE(StaysBesideTank(true, 4.0f, 25.0f));
    CHECK_FALSE(StaysBesideTank(true, 45.0f, 54.0f));
    // Past creatures it left behind the party stays together though its tank fights nothing: a shelter 103 yd back is not a member's own to take.
    CHECK(StaysBesideTank(HoldsParty(false, true), 8.0f, 103.0f));
    CHECK_FALSE(StaysBesideTank(HoldsParty(false, false), 8.0f, 103.0f));
    CHECK_FALSE(StaysBesideTank(HoldsParty(false, true), 8.0f, 25.0f));
}

TEST_CASE("BotShelterPlan: a draw goes on through the hazard to the shelter at its stand", "[bots][shelter]")
{
    // The stand at the last creature, which opens a shelter there: 98 yd over the legs left at 8.5 yd/s, the hazard in 12 s.
    REQUIRE(DrawsThrough(true, 11500, 12000, 100.0f));
    // A little into the hazard is accepted from a healthy puller only.
    REQUIRE(DrawsThrough(true, 11500, 7500, 100.0f));
    REQUIRE_FALSE(DrawsThrough(true, 11500, 7500, 60.0f));
    REQUIRE_FALSE(DrawsThrough(true, 11500, 6500, 100.0f));
    // A stand in the open is no end for it.
    REQUIRE_FALSE(DrawsThrough(false, 1000, 12000, 100.0f));

    // A creature off the straight way adds its detour, one on it nothing.
    REQUIRE(DrawYd({ 0.0f, 0.0f }, {}, { 100.0f, 0.0f }, 110.0f) == 110.0f);
    REQUIRE(DrawYd({ 0.0f, 0.0f }, { { 50.0f, 0.0f } }, { 100.0f, 0.0f }, 110.0f) == 110.0f);
    REQUIRE(DrawYd({ 0.0f, 0.0f }, { { 0.0f, 30.0f } }, { 40.0f, 0.0f }, 40.0f) == 80.0f);

    // Through it the puller does not pause; before its first creature it shelters with its party all the same.
    DrawView view;
    view.InReach = view.Seeks = view.Fights = view.LegsLeft = true;
    view.UntilHazardMs = 6000;
    view.UntilCalmMs = 17200;
    view.ShelterMs = 2000;
    REQUIRE(PausesDraw(view) == DrawPause::Shelter);
    view.Through = true;
    REQUIRE(PausesDraw(view) == DrawPause::None);
    view.Fights = false;
    REQUIRE(PausesDraw(view) == DrawPause::Shelter);
}

TEST_CASE("BotShelterPlan: a shelter behind passed creatures is none", "[bots][shelter]")
{
    IdleReach idle;
    BotHazard::EscapeShape shape;
    shape.X = 0.0f;
    shape.Y = -80.0f;
    shape.Radius = PASSED_SHELTER_YD;
    idle.Left.push_back(shape);
    REQUIRE(Draws(idle, { 0.0f, -80.0f }, { { 0.0f, 0.0f }, { 0.0f, -80.0f } }) == 2);
    REQUIRE(Draws(idle, { 0.0f, 60.0f }, { { 0.0f, 0.0f }, { 0.0f, 60.0f } }) == 0);
}

TEST_CASE("Shelter plan: a damage dealer goes to the shelter chosen for tank and healer", "[botshelterplan]")
{
    CHECK(BotShelterPlan::PartysShelter(10, 10));
    CHECK_FALSE(BotShelterPlan::PartysShelter(2, 10));
    CHECK_FALSE(BotShelterPlan::PartysShelter(-1, -1));
}

TEST_CASE("BotShelterPlan: a member joins the party's shelter by the time in the hazard its walk adds", "[bots][shelter]")
{
    // The hazard runs and both shelters are as far: the one the healer reaches.
    CHECK(JoinsParty(4100, 4100, 0, 66.0f));
    CHECK(JoinsParty(4200, 3700, 0, 75.0f));
    CHECK_FALSE(JoinsParty(5200, 3700, 0, 75.0f));
    // A healthy member bears more of it, up to a bound.
    CHECK(JoinsParty(5200, 1800, 400, 100.0f));
    CHECK_FALSE(JoinsParty(10000, 4300, 900, 100.0f));
    CHECK_FALSE(JoinsParty(9500, 6000, 1000, 100.0f));
    // One in its own shelter adds the whole walk; one with none stands in all of the hazard.
    CHECK_FALSE(JoinsParty(5000, 0, 0, 100.0f));
    CHECK(JoinsParty(10900, 11200, 0, 50.0f));
    // Before the hazard only what is late counts.
    CHECK(JoinsParty(8400, 1000, 4000, 100.0f));
    CHECK_FALSE(JoinsParty(8400, 1000, 4000, 60.0f));
}

TEST_CASE("BotShelterPlan: a held member keeps its order to a shelter", "[bots][shelter]")
{
    CHECK(WaitsForRelease(true, false));
    CHECK_FALSE(WaitsForRelease(true, true));
    CHECK_FALSE(WaitsForRelease(false, false));
}

TEST_CASE("BotShelterPlan: a member waits at the edge of the hazard on its way", "[bots][shelter]")
{
    View view = At({ 0.0f, 0.0f }, { Shelter(40.0f, 0.0f, 6.0f, 6.0f, 1) }, { Ground(38.0f, 0.0f, 12.0f) });
    std::optional<Point> const place = WaitPlace(view, 0);
    REQUIRE(place.has_value());
    CHECK(place->first > 22.0f);
    CHECK(place->first < 26.0f);
    CHECK(Clear(view.Shapes, *place, SPOT_CLEARANCE_YD));
    // An idle creature on the way ends it sooner; one that stands at the edge, or inside, stays there.
    view.Idle.Left.push_back(Ground(15.0f, 0.0f, 5.0f));
    REQUIRE(WaitPlace(view, 0).has_value());
    CHECK(WaitPlace(view, 0)->first < 10.0f);
    view.Idle.Left.clear();
    view.Bot = *place;
    CHECK_FALSE(WaitPlace(view, 0).has_value());
    view.Bot = { 30.0f, 0.0f };
    CHECK_FALSE(WaitPlace(view, 0).has_value());
    CHECK_FALSE(WaitPlace(view, -1).has_value());
}

TEST_CASE("BotShelterPlan: a strike over the party's shelter is waited for when another shelter is no nearer", "[bots][shelter]")
{
    // The party's shelter 29 yd one way under a strike, another one 29 yd the other way, the hazard running.
    EscapeShape strike = Ground(29.0f, 0.0f, 12.0f);
    strike.StrikesInSec = 2.4f;
    View view = At({ 0.0f, 0.0f }, { Shelter(29.0f, 0.0f, 6.0f, 6.0f, 1), Shelter(-29.0f, 0.0f, 6.0f, 6.0f, 2) }, { strike });
    view.HazardInSec = 0.0f;
    view.HealthPct = 60.0f;
    CHECK(Choose(view, 0, { 29.0f, 0.0f }).Index == -1);
    // One that still takes long to land sends the member to the other.
    view.Shapes.front().StrikesInSec = 6.0f;
    CHECK(Choose(view, 0, { 29.0f, 0.0f }).Index == 1);
}

TEST_CASE("BotShelterPlan: a member ahead of its tank steps back over the edge of the hazard's reach", "[bots][shelter]")
{
    CHECK(StepsBack(true, false, 900, 7600, 4000));
    // In time for a shelter, with a tank that is in, in a fight, or with the shelter nearer than the edge it goes on.
    CHECK_FALSE(StepsBack(true, false, 900, 3500, 4000));
    CHECK_FALSE(StepsBack(false, false, 900, 7600, 4000));
    CHECK_FALSE(StepsBack(true, true, 900, 7600, 4000));
    CHECK_FALSE(StepsBack(true, false, 8000, 7600, 4000));
}

TEST_CASE("BotShelterPlan: the shelter the pair stands in stays the party's when a strike over it is over sooner than another one is reached", "[bots][shelter]")
{
    EscapeShape strike = Ground(0.0f, 0.0f, 12.0f);
    strike.StrikesInSec = 3.5f;
    View view = At({ 2.0f, 0.0f }, { Shelter(0.0f, 0.0f, 5.0f, 5.0f, 1), Shelter(68.0f, 0.0f, 5.0f, 5.0f, 2) }, { strike });
    view.SpeedYd = 8.0f;
    CHECK(ClearsInMs(view, 1) == 0u);
    std::optional<uint32> const clear = ClearsInMs(view, 0);
    REQUIRE(clear.has_value());
    CHECK(*clear == 5000u);
    // Kept while the hazard has run for a few seconds at most; else the one the pair is in soonest.
    CHECK(SharedShelter({ { 0, 0, 0, 0, 0, *clear }, { 1, 6600, 5700, 0 } }, 0, 4000) == 0);
    CHECK(SharedShelter({ { 0, 1200, 1500, 0, 0, *clear }, { 1, 6600, 5700, 0 } }, -1, 4000) == 0);
    CHECK(SharedShelter({ { 0, 0, 0, 0, 0, 9000 }, { 1, 6600, 5700, 0 } }, 0, 4000) == 1);
    // Ground that stays rules it out.
    view.Shapes[0].StrikesInSec = -1.0f;
    CHECK_FALSE(ClearsInMs(view, 0).has_value());
}
