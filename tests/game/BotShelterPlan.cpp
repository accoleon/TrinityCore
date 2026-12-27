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
