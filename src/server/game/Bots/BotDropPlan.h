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

#ifndef TRINITYCORE_BOT_DROP_PLAN_H
#define TRINITYCORE_BOT_DROP_PLAN_H

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <numeric>
#include <vector>

/// Where the bearers of auras that land an area round them, and leave a creature that strikes the same area again, take them
/// (`BotPositionOrders`, a `bot_hazard_spell_area` aura row with a `gather_entry` that has a reach row). All the bearers of one cast
/// are placed together, on plain values so it is tested offline.
///
/// A spot lies out of every other bearer's area, of every standing creature's and of every member that carries none, as they are
/// when the area lands: `Gap` over the area's radius for the yards the bearers stop short. Among those, the bearers get the spots
/// with the least cost in all: the yards they walk, and the floor the new areas take that was still free
/// (`Config::CircleYd` yards of walk for a whole circle). Floor taken already costs nothing, nor does what lies past the edge, so the
/// drops lie side by side along the wall, as far apart as leaves a way between two of them (`OpenGapYd`); ground the fight needs next or
/// moves to later (`Keep`) costs more.
namespace BotDropPlan
{
    struct Point
    {
        float X = 0.0f;
        float Y = 0.0f;
    };

    inline float Yd(Point a, Point b) { return std::hypot(a.X - b.X, a.Y - b.Y); }

    /// The floor as square cells of `StepYd`, `Side` in a row, their centres from (X0, Y0) on.
    struct Floor
    {
        float X0 = 0.0f;
        float Y0 = 0.0f;
        float StepYd = 2.0f;
        int32_t Side = 0;
        std::vector<uint8_t> Cells;

        bool At(int32_t i, int32_t j) const { return i >= 0 && j >= 0 && i < Side && j < Side && Cells[std::size_t(j * Side + i)] != 0; }
        Point CentreOf(int32_t i, int32_t j) const { return { X0 + StepYd * float(i), Y0 + StepYd * float(j) }; }
        /// A cell with floor on all four sides: a member stands there and does not hang over the edge.
        bool Inside(int32_t i, int32_t j) const { return At(i, j) && At(i - 1, j) && At(i + 1, j) && At(i, j - 1) && At(i, j + 1); }
    };

    struct Bearer
    {
        Point At;
        float ReachYd = 0.0f;           // the longest walk it ends in time
        bool HasAnchor = false;         // its spot stays within AnchorYd of the anchor (the healer; for the healer the tank)
        Point Anchor;
        float AnchorYd = 0.0f;
        std::vector<Point> Refused;     // spots it cannot walk to
    };

    /// Ground the fight needs: a disk whose free cells cost `Weight` more each.
    struct Disk
    {
        Point At;
        float RadiusYd = 0.0f;
        float Weight = 0.0f;
    };

    /// Ground no drop lies on: from `From` along `Bearing`, `LengthYd` long and `HalfYd` to each side.
    struct Lane
    {
        Point From;
        float Bearing = 0.0f;
        float LengthYd = 0.0f;
        float HalfYd = 0.0f;
    };

    struct Need
    {
        float AreaYd = 0.0f;            // centre to centre
        float TouchYd = 0.0f;           // a standing creature strikes who comes this near its centre
        std::vector<Bearer> Bearers;
        std::vector<Point> Standing;    // the creatures the earlier casts left
        std::vector<Point> Members;     // the living members that carry none
        std::vector<Disk> Keep;
        std::vector<Lane> Lanes;
    };

    struct Config
    {
        float StopYd = 0.5f;            // a bearer stops at most this short of its spot
        float SpareYd = 0.25f;
        float MemberSpareYd = 2.0f;     // a member that carries none moves meanwhile
        float CircleYd = 28.0f;         // the walk a whole circle of free floor is worth
        float CrossYd = 12.0f;          // ... and a walk that is not through a standing creature's touch
        float WayYd = 2.25f;            // a way between two standing creatures keeps this far off the touch of each
        float ClosedYd = 9.0f;          // ... and a gap between two of them that leaves no such way
        uint32_t Beam = 5;              // the best spots of each bearer carried on to the next
        float RefusedYd = 3.0f;         // no other spot this near one the world refused
    };

    struct Spot
    {
        Point At;
        float WalkYd = 0.0f;
        bool Found = false;
    };

    /// The least yards between the spots of two bearers of one cast: neither stands in the other's area as both land.
    constexpr float PairGapYd(float areaYd, Config const& config) { return areaYd + 2.0f * config.StopYd + config.SpareYd; }
    /// The least yards from a spot to a creature that stands: it strikes its area while the bearer waits there.
    constexpr float StandingGapYd(float areaYd, Config const& config) { return areaYd + config.StopYd + config.SpareYd; }

    /// The least yards between two standing creatures that leave a way between them: closer ones shut whoever is behind them in, and a
    /// member one of them throws lands at the next.
    constexpr float OpenGapYd(float touchYd, Config const& config) { return 2.0f * (touchYd + config.WayYd); }
    /// The walk a spot at \a at is worth less for the gaps to \a others that it closes.
    inline float ClosedCost(Point at, std::vector<Point> const& others, float touchYd, Config const& config)
    {
        return touchYd <= 0.0f ? 0.0f : config.ClosedYd * float(std::count_if(others.begin(), others.end(),
            [&](Point other) { return Yd(at, other) < OpenGapYd(touchYd, config); }));
    }

    /// The yards from \a p to the straight walk from \a a to \a b.
    inline float WalkPassesYd(Point a, Point b, Point p)
    {
        float const dx = b.X - a.X;
        float const dy = b.Y - a.Y;
        float const square = dx * dx + dy * dy;
        float const t = square > 0.0f ? std::clamp(((p.X - a.X) * dx + (p.Y - a.Y) * dy) / square, 0.0f, 1.0f) : 0.0f;
        return std::hypot(a.X + dx * t - p.X, a.Y + dy * t - p.Y);
    }

    inline bool InLane(Lane const& lane, Point p, float marginYd)
    {
        float const dx = p.X - lane.From.X;
        float const dy = p.Y - lane.From.Y;
        float const along = dx * std::cos(lane.Bearing) + dy * std::sin(lane.Bearing);
        float const across = std::fabs(dy * std::cos(lane.Bearing) - dx * std::sin(lane.Bearing));
        return along >= 0.0f && along <= lane.LengthYd && across <= lane.HalfYd + marginYd;
    }

    /// What each floor cell costs a drop whose area covers it: 0 where there is no floor or a standing creature's area covers it already.
    inline std::vector<float> CellCosts(Floor const& floor, Need const& need)
    {
        std::vector<float> costs(floor.Cells.size(), 0.0f);
        for (int32_t j = 0; j < floor.Side; ++j)
            for (int32_t i = 0; i < floor.Side; ++i)
            {
                Point const cell = floor.CentreOf(i, j);
                if (!floor.At(i, j) || std::any_of(need.Standing.begin(), need.Standing.end(), [&](Point standing) { return Yd(cell, standing) <= need.AreaYd; }))
                    continue;
                float& cost = costs[std::size_t(j * floor.Side + i)];
                cost = 1.0f;
                for (Disk const& disk : need.Keep)
                    if (Yd(cell, disk.At) <= disk.RadiusYd)
                        cost += disk.Weight;
            }
        return costs;
    }

    /// Calls \a visit with the index of every cell whose centre lies in the area at \a at.
    template <typename Visit>
    void ForArea(Floor const& floor, Point at, float areaYd, Visit visit)
    {
        int32_t const i0 = std::max(0, int32_t(std::ceil((at.X - areaYd - floor.X0) / floor.StepYd)));
        int32_t const i1 = std::min(floor.Side - 1, int32_t(std::floor((at.X + areaYd - floor.X0) / floor.StepYd)));
        int32_t const j0 = std::max(0, int32_t(std::ceil((at.Y - areaYd - floor.Y0) / floor.StepYd)));
        int32_t const j1 = std::min(floor.Side - 1, int32_t(std::floor((at.Y + areaYd - floor.Y0) / floor.StepYd)));
        for (int32_t j = j0; j <= j1; ++j)
            for (int32_t i = i0; i <= i1; ++i)
                if (Yd(floor.CentreOf(i, j), at) <= areaYd)
                    visit(std::size_t(j * floor.Side + i));
    }

    /// The spots \a bearer may take on its own account, with the cost of the walk alone. \a laned: out of the lanes too.
    struct Candidate
    {
        Point At;
        float WalkYd = 0.0f;
        float WalkCost = 0.0f;
    };

    inline std::vector<Candidate> CandidatesOf(Floor const& floor, Need const& need, Bearer const& bearer, Config const& config, bool laned)
    {
        std::vector<Candidate> out;
        float const standingGap = StandingGapYd(need.AreaYd, config);
        auto const consider = [&](Point at)
        {
            float const walk = Yd(bearer.At, at);
            if (walk > bearer.ReachYd || (bearer.HasAnchor && Yd(at, bearer.Anchor) > bearer.AnchorYd))
                return;
            auto const nearer = [at](std::vector<Point> const& points, float yd)
            {
                return std::any_of(points.begin(), points.end(), [at, yd](Point point) { return Yd(at, point) < yd; });
            };
            if (nearer(need.Standing, standingGap) || nearer(need.Members, need.AreaYd + config.StopYd + config.MemberSpareYd)
                || nearer(bearer.Refused, config.RefusedYd))
                return;
            if (laned && std::any_of(need.Lanes.begin(), need.Lanes.end(), [at](Lane const& lane) { return InLane(lane, at, 0.0f); }))
                return;
            bool const touched = std::any_of(need.Standing.begin(), need.Standing.end(), [&](Point standing)
                { return Yd(bearer.At, standing) > need.TouchYd && WalkPassesYd(bearer.At, at, standing) <= need.TouchYd + config.SpareYd; });
            out.push_back({ at, walk, walk + (touched ? config.CrossYd : 0.0f) + ClosedCost(at, need.Standing, need.TouchYd, config) });
        };
        for (int32_t j = 0; j < floor.Side; ++j)
            for (int32_t i = 0; i < floor.Side; ++i)
                if (floor.Inside(i, j))
                    consider(floor.CentreOf(i, j));
        // Beside two standing creatures at once: the pockets between them lie off the cells' centres.
        float const beside = standingGap + 0.05f;
        for (std::size_t a = 0; a < need.Standing.size(); ++a)
            for (std::size_t b = a + 1; b < need.Standing.size(); ++b)
            {
                float const apart = Yd(need.Standing[a], need.Standing[b]);
                if (apart <= 0.1f || apart >= 2.0f * beside)
                    continue;
                float const mx = (need.Standing[a].X + need.Standing[b].X) / 2.0f;
                float const my = (need.Standing[a].Y + need.Standing[b].Y) / 2.0f;
                float const off = std::sqrt(beside * beside - apart * apart / 4.0f) / apart;
                for (float const side : { off, -off })
                {
                    Point const at = { mx - (need.Standing[b].Y - need.Standing[a].Y) * side, my + (need.Standing[b].X - need.Standing[a].X) * side };
                    if (floor.Inside(int32_t(std::lround((at.X - floor.X0) / floor.StepYd)), int32_t(std::lround((at.Y - floor.Y0) / floor.StepYd))))
                        consider(at);
                }
            }
        return out;
    }

    /// One spot for each bearer of \a need, in its order; a bearer without one keeps its own choice. The bearers are tried in every
    /// order (up to four of them), the best `Config::Beam` spots of each carried on to the next.
    inline std::vector<Spot> Plan(Floor const& floor, Need const& need, Config const& config = {})
    {
        std::vector<Spot> none(need.Bearers.size());
        if (!floor.Side || need.Bearers.empty())
            return none;
        std::vector<float> const costs = CellCosts(floor, need);
        float const circle = 3.14159265f * need.AreaYd * need.AreaYd / (floor.StepYd * floor.StepYd);
        float const cellYd = config.CircleYd / circle;
        float const pairGap = PairGapYd(need.AreaYd, config);

        struct Ranked
        {
            Candidate Of;
            float Cost = 0.0f;
        };
        std::vector<std::vector<Ranked>> candidates;
        for (Bearer const& bearer : need.Bearers)
        {
            std::vector<Candidate> found = CandidatesOf(floor, need, bearer, config, true);
            if (found.empty() && !need.Lanes.empty())
                found = CandidatesOf(floor, need, bearer, config, false);
            std::vector<Ranked>& ranked = candidates.emplace_back();
            for (Candidate const& candidate : found)
            {
                float taken = 0.0f;
                ForArea(floor, candidate.At, need.AreaYd, [&](std::size_t cell) { taken += costs[cell]; });
                ranked.push_back({ candidate, candidate.WalkCost + taken * cellYd });
            }
            std::stable_sort(ranked.begin(), ranked.end(), [](Ranked const& a, Ranked const& b) { return a.Cost < b.Cost; });
        }

        constexpr float NoSpotCost = 1000.0f;
        struct State
        {
            std::vector<Spot> Spots;
            float Cost = 0.0f;
        };
        State best{ none, NoSpotCost * float(need.Bearers.size() + 1) };
        std::vector<std::size_t> order(need.Bearers.size());
        std::iota(order.begin(), order.end(), std::size_t(0));
        do
        {
            std::vector<State> states{ { none, 0.0f } };
            for (std::size_t const b : order)
            {
                std::vector<State> next;
                for (State const& state : states)
                {
                    // The floor the bearers placed before take is no longer free: a spot beside them costs less.
                    auto const saved = [&](Point at)
                    {
                        float yd = 0.0f;
                        for (Spot const& spot : state.Spots)
                            if (spot.Found && Yd(spot.At, at) < 2.0f * need.AreaYd)
                            {
                                ForArea(floor, at, need.AreaYd, [&](std::size_t cell)
                                {
                                    int32_t const i = int32_t(cell) % floor.Side;
                                    int32_t const j = int32_t(cell) / floor.Side;
                                    if (std::any_of(state.Spots.begin(), state.Spots.end(), [&](Spot const& other)
                                        { return other.Found && Yd(floor.CentreOf(i, j), other.At) <= need.AreaYd; }))
                                        yd += costs[cell] * cellYd;
                                });
                                break;
                            }
                        return yd;
                    };
                    std::vector<Point> placed;
                    for (Spot const& spot : state.Spots)
                        if (spot.Found)
                            placed.push_back(spot.At);
                    std::vector<Ranked> top;
                    float const mostSaved = config.CircleYd * 0.6f;
                    for (Ranked const& ranked : candidates[b])
                    {
                        // Sorted by the cost without the neighbours: past this no later one can come among the best.
                        if (top.size() >= config.Beam && ranked.Cost - mostSaved > top.back().Cost)
                            break;
                        if (std::any_of(state.Spots.begin(), state.Spots.end(), [&](Spot const& spot) { return spot.Found && Yd(spot.At, ranked.Of.At) < pairGap; }))
                            continue;
                        Ranked const with{ ranked.Of, ranked.Cost - saved(ranked.Of.At) + ClosedCost(ranked.Of.At, placed, need.TouchYd, config) };
                        top.insert(std::upper_bound(top.begin(), top.end(), with, [](Ranked const& a, Ranked const& c) { return a.Cost < c.Cost; }), with);
                        if (top.size() > config.Beam)
                            top.pop_back();
                    }
                    if (top.empty())
                        next.push_back({ state.Spots, state.Cost + NoSpotCost });
                    for (Ranked const& ranked : top)
                    {
                        State& to = next.emplace_back(State{ state.Spots, state.Cost + ranked.Cost });
                        to.Spots[b] = { ranked.Of.At, ranked.Of.WalkYd, true };
                    }
                }
                std::stable_sort(next.begin(), next.end(), [](State const& a, State const& b2) { return a.Cost < b2.Cost; });
                if (next.size() > config.Beam * 2)
                    next.resize(config.Beam * 2);
                states = std::move(next);
            }
            if (!states.empty() && states.front().Cost < best.Cost)
                best = states.front();
        } while (need.Bearers.size() <= 4 && std::next_permutation(order.begin(), order.end()));
        return best.Spots;
    }

    /// `Plan`, each spot asked of \a usable (a floor, a way, sight): a refused one is left out and all are planned again.
    inline std::vector<Spot> PlanUsable(Floor const& floor, Need need, Config const& config,
        std::function<bool(std::size_t bearer, Point at)> const& usable, uint32_t rounds = 10)
    {
        std::vector<Spot> spots;
        for (uint32_t round = 0; round < rounds; ++round)
        {
            spots = Plan(floor, need, config);
            bool refused = false;
            for (std::size_t b = 0; b < spots.size(); ++b)
                if (spots[b].Found && !usable(b, spots[b].At))
                {
                    // A floor or a way that is not there is missing for every one of them.
                    for (Bearer& bearer : need.Bearers)
                        bearer.Refused.push_back(spots[b].At);
                    spots[b].Found = false;
                    refused = true;
                }
            if (!refused)
                break;
        }
        return spots;
    }

    /// The share of the floor outside every standing creature's area.
    inline float FreeShare(Floor const& floor, std::vector<Point> const& standing, float areaYd)
    {
        uint32_t cells = 0;
        uint32_t free = 0;
        for (int32_t j = 0; j < floor.Side; ++j)
            for (int32_t i = 0; i < floor.Side; ++i)
                if (floor.At(i, j))
                {
                    ++cells;
                    Point const cell = floor.CentreOf(i, j);
                    free += std::none_of(standing.begin(), standing.end(), [&](Point at) { return Yd(cell, at) <= areaYd; });
                }
        return cells ? float(free) / float(cells) : 0.0f;
    }
}

#endif // TRINITYCORE_BOT_DROP_PLAN_H
