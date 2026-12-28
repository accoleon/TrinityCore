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

#include "BotPullApproach.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>

namespace
{
    constexpr float TwoPi = 6.28318530718f;
    constexpr float RimStep = TwoPi / 12.0f;    // 30 degrees
    constexpr float AheadMin = 0.17f;           // the next rim point lies at least 10 degrees ahead
    constexpr float GrazeYd = 0.25f;            // a segment that grazes a rim by this much needs no way round
    /// A plan whose walk is longer than this many times the straight walk (plus a margin) is no way round.
    constexpr float MaxStretch = 3.0f;
    constexpr float StretchMarginYd = 20.0f;

    float Wrap(float angle)
    {
        angle = std::fmod(angle, TwoPi);
        return angle < 0.0f ? angle + TwoPi : angle;
    }

    float Dist(BotPullApproach::Point a, BotPullApproach::Point b)
    {
        return std::hypot(a.first - b.first, a.second - b.second);
    }

    bool Inside(BotPullApproach::Threat const& threat, BotPullApproach::Point p)
    {
        return std::hypot(p.first - threat.X, p.second - threat.Y) < threat.Radius;
    }

    /// The next rim point round \a threat from \a from toward \a to on side \a sign (+1 counter-clockwise).
    BotPullApproach::Point RimPoint(BotPullApproach::Threat const& threat, BotPullApproach::Point from, BotPullApproach::Point to, float sign)
    {
        float const fromAngle = std::atan2(from.second - threat.Y, from.first - threat.X);
        float const toAngle = std::atan2(to.second - threat.Y, to.first - threat.X);
        float const span = sign > 0.0f ? Wrap(toAngle - fromAngle) : Wrap(fromAngle - toAngle);
        float const ahead = fromAngle + sign * AheadMin;
        float next = sign > 0.0f ? std::ceil(ahead / RimStep) * RimStep : std::floor(ahead / RimStep) * RimStep;
        float const travel = sign > 0.0f ? Wrap(next - fromAngle) : Wrap(fromAngle - next);
        if (travel > span)
            next = toAngle;
        float const ring = threat.Radius / std::cos(RimStep / 2.0f) + 1.0f;
        return { threat.X + std::cos(next) * ring, threat.Y + std::sin(next) * ring };
    }

    /// The side round \a threat that turns the least from \a from to \a to.
    float ShorterSide(BotPullApproach::Threat const& threat, BotPullApproach::Point from, BotPullApproach::Point to)
    {
        float const fromAngle = std::atan2(from.second - threat.Y, from.first - threat.X);
        float const toAngle = std::atan2(to.second - threat.Y, to.first - threat.X);
        return std::remainder(toAngle - fromAngle, TwoPi) < 0.0f ? -1.0f : 1.0f;
    }
}

namespace BotPullApproach
{
    int32 FirstOnSegment(Point from, Point to, std::vector<Threat> const& threats, float* along)
    {
        float const dx = to.first - from.first;
        float const dy = to.second - from.second;
        float const lengthSq = dx * dx + dy * dy;
        int32 best = -1;
        float bestAlong = 0.0f;
        for (std::size_t i = 0; i < threats.size(); ++i)
        {
            Threat const& threat = threats[i];
            if (Inside(threat, from))
                continue;
            float t = lengthSq > 0.0f ? ((threat.X - from.first) * dx + (threat.Y - from.second) * dy) / lengthSq : 0.0f;
            t = std::clamp(t, 0.0f, 1.0f);
            float const nearX = from.first + t * dx;
            float const nearY = from.second + t * dy;
            if (std::hypot(nearX - threat.X, nearY - threat.Y) >= threat.Radius - GrazeYd)
                continue;
            float const at = t * std::sqrt(lengthSq);
            if (best < 0 || at < bestAlong)
            {
                best = int32(i);
                bestAlong = at;
            }
        }
        if (along)
            *along = bestAlong;
        return best;
    }

    float ClosesSec(Point spot, std::vector<Comer> const& pack)
    {
        if (pack.empty())
            return 0.0f;
        std::vector<float> sec;
        for (Comer const& comer : pack)
        {
            float const leftYd = std::max(0.0f, Dist(comer.At, spot) - MEET_NEAR_YD);
            sec.push_back(leftYd <= 0.0f ? 0.0f : comer.Speed > 0.0f ? std::min(MEET_NEVER_SEC, leftYd / comer.Speed) : MEET_NEVER_SEC);
        }
        std::size_t const last = std::max<std::size_t>(1, std::size_t(std::ceil(MEET_SHARE * float(sec.size()) - 0.001f))) - 1;
        std::nth_element(sec.begin(), sec.begin() + last, sec.end());
        return sec[last];
    }

    float PartyLateSec(Point spot, float walkSec, std::vector<Comer> const& members)
    {
        float last = 0.0f;
        for (Comer const& member : members)
        {
            float const leftYd = std::max(0.0f, Dist(member.At, spot) - MEET_PARTY_YD);
            last = std::max(last, leftYd / std::max(1.0f, member.Speed) - walkSec);
        }
        return std::min(last, MEET_PARTY_MAX_SEC);
    }

    std::vector<MeetSpot> MeetSpots(Point from, Point place, float speed, std::vector<Comer> const& pack, std::vector<Comer> const& members)
    {
        float const run = std::max(1.0f, speed);
        float const placeSec = ClosesSec(place, pack) + PartyLateSec(place, Dist(from, place) / run, members);
        std::vector<MeetSpot> spots;
        std::vector<Comer> toward = pack;
        toward.insert(toward.end(), members.begin(), members.end());
        for (Comer const& comer : toward)
        {
            float const yd = Dist(from, comer.At);
            for (float walkYd = 0.0f; walkYd <= std::min(yd, MEET_WALK_YD); walkYd += MEET_STEP_YD)
            {
                float const part = yd > 0.0f ? walkYd / yd : 0.0f;
                Point const at{ from.first + (comer.At.first - from.first) * part, from.second + (comer.At.second - from.second) * part };
                if (Dist(at, place) > MEET_PLACE_YD)
                    continue;
                float const sec = std::max(walkYd / run, ClosesSec(at, pack));
                float const lateSec = PartyLateSec(at, walkYd / run, members);
                if (sec + lateSec + MEET_SAVES_SEC + MEET_PLACE_SEC * Dist(at, place) <= placeSec)
                    spots.push_back({ at, sec, walkYd, lateSec });
            }
        }
        std::ranges::stable_sort(spots, {}, [&](MeetSpot const& spot) { return spot.Sec + spot.LateSec + MEET_PLACE_SEC * Dist(spot.At, place); });
        return spots;
    }

    bool EndsAtGround(Point from, Point to, std::vector<Threat> const& grounds)
    {
        for (Threat const& ground : grounds)
            if (Inside(ground, from))
                return true;
        return FirstOnSegment(from, to, grounds) >= 0;
    }

    bool MembersClose(float pullerSec, std::vector<float> const& memberSec)
    {
        return std::all_of(memberSec.begin(), memberSec.end(), [&](float sec) { return MemberCloses(pullerSec, sec); });
    }

    Point TaggedStand(Point stand, Point want)
    {
        float const yd = Dist(stand, want);
        if (yd <= TAGGED_MOVE_YD || yd > TAGGED_MOVE_YD + TAGGED_SHORT_YD)
            return want;
        float const f = TAGGED_MOVE_YD / yd;
        return { stand.first + f * (want.first - stand.first), stand.second + f * (want.second - stand.second) };
    }

    Point SummonerStand(Point stand, Point summoner, float reachYd)
    {
        float const yd = Dist(stand, summoner);
        if (yd <= reachYd || yd <= 0.0f)
            return stand;
        float const f = reachYd / yd;
        return { summoner.first + f * (stand.first - summoner.first), summoner.second + f * (stand.second - summoner.second) };
    }

    namespace
    {
        /// Walks \a from to \a drawYd short of \a next: the yards walked.
        float StepToDraw(Point& from, Point next, float drawYd)
        {
            float const yd = Dist(from, next);
            if (yd <= drawYd)
                return 0.0f;
            float const f = (yd - drawYd) / yd;
            from = { from.first + f * (next.first - from.first), from.second + f * (next.second - from.second) };
            return yd - drawYd;
        }
    }

    float DrawWalkYd(Point from, std::vector<Stop> const& stops, float linkYd, Point stand, float drawYd)
    {
        float yd = 0.0f;
        for (std::vector<uint32> const& pack : GatherPacks(from, stops, linkYd, &stand))
            yd += StepToDraw(from, { stops[pack.front()].X, stops[pack.front()].Y }, drawYd);
        return yd;
    }

    float DrawSec(Point from, std::vector<Point> const& left, Point stand, float speed, float drawYd)
    {
        float yd = 0.0f;
        for (Point const& next : left)
            yd += StepToDraw(from, next, drawYd);
        return (yd + std::max(0.0f, Dist(from, stand) - MEMBERS_CLOSE_YD)) / (DRAW_PACE * std::max(1.0f, speed));
    }

    std::vector<Threat> Joined(std::vector<Threat> merged)
    {
        for (bool again = true; again;)
        {
            again = false;
            for (std::size_t i = 0; i < merged.size() && !again; ++i)
                for (std::size_t j = i + 1; j < merged.size() && !again; ++j)
                {
                    Threat const a = merged[i], b = merged[j];
                    float const d = std::hypot(b.X - a.X, b.Y - a.Y);
                    if (d >= a.Radius + b.Radius)
                        continue;
                    Threat both = a.Radius >= d + b.Radius ? a : b.Radius >= d + a.Radius ? b : a;
                    if (a.Radius < d + b.Radius && b.Radius < d + a.Radius)
                    {
                        float const r = (d + a.Radius + b.Radius) / 2.0f;
                        float const f = d > 0.0f ? (r - a.Radius) / d : 0.0f;
                        both.X = a.X + (b.X - a.X) * f;
                        both.Y = a.Y + (b.Y - a.Y) * f;
                        both.Radius = r;
                    }
                    merged[i] = both;
                    merged.erase(merged.begin() + j);
                    again = true;
                }
        }
        return merged;
    }

    std::vector<Plan> Plans(Point from, Point to, std::vector<Threat> const& threats, uint32 maxWaypoints)
    {
        std::vector<Plan> out;
        int32 const first = FirstOnSegment(from, to, threats);
        if (first < 0)
        {
            Plan straight;
            straight.Length = Dist(from, to);
            out.push_back(straight);
            return out;
        }

        float const direct = Dist(from, to);
        for (float const side : { 1.0f, -1.0f })
        {
            Plan plan;
            plan.Side = int32(side);
            Point cur = from;
            for (uint32 guard = 0;; ++guard)
            {
                int32 const k = FirstOnSegment(cur, to, threats);
                if (k < 0)
                    break;
                if (guard >= maxWaypoints || Inside(threats[k], to))
                {
                    plan.Blocked = true;
                    plan.Blocker = k;
                    break;
                }
                float const sign = plan.Waypoints.empty() ? side : ShorterSide(threats[k], cur, to);
                Point const w = RimPoint(threats[k], cur, to, sign);
                auto const holder = std::find_if(threats.begin(), threats.end(), [&w](Threat const& t) { return Inside(t, w); });
                if (holder != threats.end())
                {
                    plan.Blocked = true;
                    plan.Blocker = int32(holder - threats.begin());
                    break;
                }
                plan.Length += Dist(cur, w);
                plan.Waypoints.push_back(w);
                cur = w;
            }
            plan.Length += Dist(cur, to);
            if (!plan.Blocked && plan.Length > direct * MaxStretch + StretchMarginYd)
            {
                plan.Blocked = true;
                plan.Blocker = first;
            }
            out.push_back(std::move(plan));
        }
        std::stable_sort(out.begin(), out.end(), [](Plan const& a, Plan const& b)
        {
            if (a.Blocked != b.Blocked)
                return !a.Blocked;
            return a.Length < b.Length;
        });
        return out;
    }

    std::vector<uint32> GatherOrder(Point from, std::vector<Stop> const& stops)
    {
        std::vector<uint32> order;
        std::vector<bool> taken(stops.size(), false);
        Point cur = from;
        while (order.size() < stops.size())
        {
            int64 best = -1;
            float bestYd = 0.0f;
            for (std::size_t i = 0; i < stops.size(); ++i)
            {
                if (taken[i])
                    continue;
                float const yd = Dist(cur, { stops[i].X, stops[i].Y });
                if (best < 0 || stops[i].Group < stops[best].Group || (stops[i].Group == stops[best].Group && yd < bestYd))
                {
                    best = int64(i);
                    bestYd = yd;
                }
            }
            taken[best] = true;
            order.push_back(uint32(best));
            cur = { stops[best].X, stops[best].Y };
        }
        return order;
    }

    std::vector<uint32> ShortestWalk(Point from, std::vector<Point> const& points, Point to)
    {
        auto const length = [&](std::vector<uint32> const& order)
        {
            float yd = 0.0f;
            Point cur = from;
            for (uint32 const i : order)
            {
                yd += Dist(cur, points[i]);
                cur = points[i];
            }
            return yd + Dist(cur, to);
        };
        std::vector<uint32> given(points.size());
        for (std::size_t i = 0; i < points.size(); ++i)
            given[i] = uint32(i);
        if (points.size() < 2 || points.size() > SHORTEST_WALK_MAX)
            return given;
        std::vector<uint32> best = given;
        float bestYd = length(given) - SHORTEST_WALK_GAIN_YD;
        for (std::vector<uint32> order = given; std::next_permutation(order.begin(), order.end());)
            if (float const yd = length(order); yd < bestYd)
            {
                best = order;
                bestYd = yd;
            }
        return best;
    }

    std::vector<std::vector<uint32>> GatherPacks(Point from, std::vector<Stop> const& stops, float linkYd, Point const* stand)
    {
        // Union of the stops of one group within linkYd of each other or sharing a link.
        std::vector<uint32> root(stops.size());
        for (std::size_t i = 0; i < stops.size(); ++i)
            root[i] = uint32(i);
        auto find = [&](uint32 i)
        {
            while (root[i] != i)
                i = root[i] = root[root[i]];
            return i;
        };
        for (std::size_t i = 0; i < stops.size(); ++i)
            for (std::size_t j = i + 1; j < stops.size(); ++j)
                if (stops[i].Group == stops[j].Group && ((stops[i].Link && stops[i].Link == stops[j].Link)
                    || Dist({ stops[i].X, stops[i].Y }, { stops[j].X, stops[j].Y }) <= linkYd))
                    root[find(uint32(i))] = find(uint32(j));
        std::vector<std::vector<uint32>> packs;
        std::vector<int32> packOf(stops.size(), -1);
        for (std::size_t i = 0; i < stops.size(); ++i)
        {
            uint32 const r = find(uint32(i));
            if (packOf[r] < 0)
            {
                packOf[r] = int32(packs.size());
                packs.emplace_back();
            }
            packs[packOf[r]].push_back(uint32(i));
        }
        std::vector<std::vector<uint32>> order;
        std::vector<bool> taken(packs.size(), false);
        Point cur = from;
        while (order.size() < packs.size())
        {
            int64 best = -1;
            float bestYd = 0.0f;
            uint32 bestGroup = 0;
            for (std::size_t p = 0; p < packs.size(); ++p)
            {
                if (taken[p])
                    continue;
                uint32 const group = stops[packs[p].front()].Group;
                float yd = -1.0f;
                for (uint32 const i : packs[p])
                {
                    float const d = Dist(cur, { stops[i].X, stops[i].Y });
                    if (yd < 0.0f || d < yd)
                        yd = d;
                }
                if (best < 0 || group < bestGroup || (group == bestGroup && yd < bestYd))
                {
                    best = int64(p);
                    bestYd = yd;
                    bestGroup = group;
                }
            }
            taken[best] = true;
            std::vector<Stop> members;
            for (uint32 const i : packs[best])
                members.push_back({ stops[i].X, stops[i].Y, 0, 0 });
            std::vector<uint32> pack;
            for (uint32 const k : GatherOrder(cur, members))
                pack.push_back(packs[best][k]);
            cur = { stops[pack.front()].X, stops[pack.front()].Y };
            order.push_back(std::move(pack));
        }
        if (!stand)
            return order;
        // Within each group the shortest walk through the packs' middles that ends at the stand.
        std::vector<std::vector<uint32>> walked;
        cur = from;
        for (std::size_t first = 0; first < order.size();)
        {
            uint32 const group = stops[order[first].front()].Group;
            std::vector<Point> middles;
            std::size_t last = first;
            for (; last < order.size() && stops[order[last].front()].Group == group; ++last)
            {
                Point middle{ 0.0f, 0.0f };
                for (uint32 const i : order[last])
                {
                    middle.first += stops[i].X / float(order[last].size());
                    middle.second += stops[i].Y / float(order[last].size());
                }
                middles.push_back(middle);
            }
            for (uint32 const k : ShortestWalk(cur, middles, *stand))
            {
                std::vector<Stop> members;
                for (uint32 const i : order[first + k])
                    members.push_back({ stops[i].X, stops[i].Y, 0, 0 });
                std::vector<uint32> pack;
                for (uint32 const m : GatherOrder(cur, members))
                    pack.push_back(order[first + k][m]);
                cur = { stops[pack.front()].X, stops[pack.front()].Y };
                walked.push_back(std::move(pack));
            }
            first = last;
        }
        return walked;
    }

    std::vector<Point> StackSpots(Point from, Point anchor, std::vector<float> const& reaches)
    {
        constexpr float KeptYdWeight = 1.5f;
        constexpr float CleaveYd = 4.0f, NearSideWeight = 6.0f;
        float const bearing = std::atan2(from.second - anchor.second, from.first - anchor.first);
        std::vector<std::pair<float, Point>> spots;
        for (float const reach : reaches)
            for (uint32 k = 0; k < 16; ++k)
            {
                float const angle = bearing + float(k) * float(M_PI) / 8.0f;
                Point const spot{ anchor.first + std::cos(angle) * reach, anchor.second + std::sin(angle) * reach };
                spots.emplace_back(std::hypot(spot.first - from.first, spot.second - from.second) + KeptYdWeight * reach
                    + NearSideWeight * std::max(0.0f, reach - CleaveYd) * std::max(0.0f, std::cos(angle - bearing)), spot);
            }
        std::stable_sort(spots.begin(), spots.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
        std::vector<Point> out;
        for (auto const& [cost, spot] : spots)
            out.push_back(spot);
        return out;
    }

    std::vector<Point> StackSteps(Point from, Point to, float stepYd)
    {
        std::vector<Point> steps;
        float const yd = std::hypot(to.first - from.first, to.second - from.second);
        if (yd <= 0.0f)
            return steps;
        float const step = std::min(yd, stepYd);
        float const bearing = std::atan2(to.second - from.second, to.first - from.first);
        for (int32 const turn : { 0, 1, -1, 2, -2, 3, -3 })
        {
            float const angle = bearing + float(turn) * float(M_PI) / 8.0f;
            Point const end{ from.first + std::cos(angle) * step, from.second + std::sin(angle) * step };
            if (std::hypot(to.first - end.first, to.second - end.second) < yd)
                steps.push_back(end);
        }
        return steps;
    }

    int32 FirstOnWalk(Point from, std::vector<Point> const& points, std::vector<Threat> const& threats)
    {
        Point cur = from;
        for (Point const& p : points)
        {
            if (int32 const k = FirstOnSegment(cur, p, threats); k >= 0)
                return k;
            cur = p;
        }
        return -1;
    }

    std::vector<Threat> Eased(std::vector<Threat> threats, std::vector<float> const& aggro, Point from, Point to)
    {
        constexpr float ShortYd = 0.5f;
        constexpr float NearerYd = 3.0f;    // a walk past a creature it starts beside comes a little nearer to it first
        for (std::size_t i = 0; i < threats.size(); ++i)
        {
            Threat& threat = threats[i];
            Point const centre{ threat.X, threat.Y };
            float const own = i < aggro.size() ? aggro[i] : 0.0f;
            if (float const yd = Dist(centre, from); yd < threat.Radius)
                threat.Radius = std::max({ 0.0f, std::min(own, yd - ShortYd), yd - NearerYd });
            if (float const yd = std::max(own, Dist(centre, to) - ShortYd); yd < threat.Radius)
                threat.Radius = yd;
        }
        return threats;
    }

    std::vector<Threat> Spared(std::vector<Threat> threats, float spareYd, Point from, Point to)
    {
        constexpr float ShortYd = 0.1f;
        for (Threat& threat : threats)
        {
            Point const centre{ threat.X, threat.Y };
            threat.Radius = std::max(threat.Radius, std::min({ threat.Radius + spareYd, Dist(centre, from) - ShortYd, Dist(centre, to) - ShortYd }));
        }
        return threats;
    }

    bool StandsIn(Point stand, std::vector<Threat> const& waiting)
    {
        return std::any_of(waiting.begin(), waiting.end(), [&](Threat const& threat) { return Inside(threat, stand); });
    }

    RoundWay Round(Point from, float fromZ, Point to, std::vector<Threat> const& threats, FloorStep const& step, RoundConfig const& config)
    {
        RoundWay way;
        float const direct = Dist(from, to);
        float const maxYd = direct * config.MaxStretch + config.SlackYd;
        float const minX = std::min(from.first, to.first) - config.MarginYd;
        float const minY = std::min(from.second, to.second) - config.MarginYd;
        int32 const startCol = int32((from.first - minX) / config.CellYd);
        int32 const startRow = int32((from.second - minY) / config.CellYd);
        int32 const cols = startCol + int32((std::max(from.first, to.first) + config.MarginYd - from.first) / config.CellYd) + 1;
        int32 const rows = startRow + int32((std::max(from.second, to.second) + config.MarginYd - from.second) / config.CellYd) + 1;
        auto const at = [&](int32 node) -> Point
        {
            return { from.first + float(node % cols - startCol) * config.CellYd, from.second + float(node / cols - startRow) * config.CellYd };
        };
        auto const inDisk = [&](Point p) { return std::any_of(threats.begin(), threats.end(), [&](Threat const& t) { return Inside(t, p); }); };
        auto const clear = [&](Point a, Point b) { return !inDisk(b) && FirstOnSegment(a, b, threats) < 0; };

        // Which cells a step can meet a disk from: most of the grid lies in none's reach and needs no test.
        enum : uint8 { Free, NearDisk, InDisk };
        std::vector<uint8> cover(std::size_t(cols) * rows, Free);
        for (Threat const& threat : threats)
        {
            float const nearYd = threat.Radius + 1.5f * config.CellYd;
            int32 const colLo = std::max(0, int32(std::floor((threat.X - nearYd - from.first) / config.CellYd)) + startCol);
            int32 const colHi = std::min(cols - 1, int32(std::ceil((threat.X + nearYd - from.first) / config.CellYd)) + startCol);
            int32 const rowLo = std::max(0, int32(std::floor((threat.Y - nearYd - from.second) / config.CellYd)) + startRow);
            int32 const rowHi = std::min(rows - 1, int32(std::ceil((threat.Y + nearYd - from.second) / config.CellYd)) + startRow);
            for (int32 row = rowLo; row <= rowHi; ++row)
                for (int32 col = colLo; col <= colHi; ++col)
                {
                    uint8& cell = cover[row * cols + col];
                    float const yd = Dist(at(row * cols + col), { threat.X, threat.Y });
                    cell = std::max<uint8>(cell, yd < threat.Radius ? InDisk : yd < nearYd ? NearDisk : Free);
                }
        }

        struct Node
        {
            float Cost = std::numeric_limits<float>::max();
            int32 Parent = -1;
            int32 Over = -1;                // the drop between the parent and this cell
            bool Closed = false;
            Floor Ground;
        };
        std::vector<Node> nodes(std::size_t(cols) * rows);
        int32 const start = startRow * cols + startCol;
        // A step is asked of the floor when the search takes it, not when it is found: every step to a cell waits in the queue
        // until one of them holds.
        struct Entry
        {
            float Total;
            float Cost;
            int32 Cell;
            int32 Parent;
            int32 Over;
            bool operator>(Entry const& other) const { return Total > other.Total; }
        };
        auto const leftYd = [&](Point p) { return std::max(0.0f, Dist(p, to) - config.ReachYd); };
        std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
        open.push({ leftYd(from), 0.0f, start, -1, -1 });
        // The floor leads to the edge, and from the landing on.
        auto const overDrop = [&](Point before, Floor const& ground, Drop const& drop, Point after, Floor& end)
        {
            constexpr float SameFloorYd = 2.5f;
            Floor edge;
            return step(before, ground, { drop.From.X, drop.From.Y }, edge) && std::fabs(edge.Z - drop.From.Z) <= SameFloorYd
                && step({ drop.To.X, drop.To.Y }, { drop.To.Z, 0 }, after, end);
        };
        float const besideYd = 1.5f * config.CellYd;
        int32 goal = -1;
        while (!open.empty())
        {
            Entry const entry = open.top();
            open.pop();
            int32 const node = entry.Cell;
            if (nodes[node].Closed)
                continue;
            Point const here = at(node);
            if (entry.Parent < 0)
                nodes[node].Ground.Z = fromZ;
            else
            {
                Floor ground;
                if (++way.Steps > config.MaxSteps)
                    return way;
                if (entry.Over >= 0 ? !overDrop(at(entry.Parent), nodes[entry.Parent].Ground, config.Drops[entry.Over], here, ground)
                    : !step(at(entry.Parent), nodes[entry.Parent].Ground, here, ground))
                    continue;
                nodes[node].Ground = ground;
            }
            nodes[node].Closed = true;
            nodes[node].Cost = entry.Cost;
            nodes[node].Parent = entry.Parent;
            nodes[node].Over = entry.Over;
            if (config.ReachYd > 0.0f)
            {
                if (Dist(here, to) <= config.ReachYd && (!config.Sees || config.Sees(here, nodes[node].Ground)))
                {
                    goal = node;
                    break;
                }
            }
            else if (Dist(here, to) <= config.CellYd)
            {
                // A creature can stand a little off the floor's mesh: the walk ends beside it.
                if (config.InsideCost > 0.0f || clear(here, to))
                {
                    goal = node;
                    break;
                }
            }
            for (int32 dRow = -1; dRow <= 1; ++dRow)
                for (int32 dCol = -1; dCol <= 1; ++dCol)
                {
                    int32 const col = node % cols + dCol;
                    int32 const row = node / cols + dRow;
                    if ((!dRow && !dCol) || col < 0 || row < 0 || col >= cols || row >= rows)
                        continue;
                    int32 const next = row * cols + col;
                    if (nodes[next].Closed)
                        continue;
                    Point const there = at(next);
                    float const yd = config.CellYd * (dRow && dCol ? 1.41421356f : 1.0f);
                    float cost = entry.Cost + yd;
                    if (config.InsideCost > 0.0f)
                    {
                        if (cover[next] == InDisk)
                            for (Threat const& threat : threats)
                                if (Inside(threat, there))
                                    cost += yd * config.InsideCost;
                    }
                    else if (cover[next] == InDisk || cost + leftYd(there) > maxYd
                        || (cover[next] == NearDisk && FirstOnSegment(here, there, threats) >= 0))
                        continue;
                    // A dearer step to a cell already found is kept in case the floor does not lead along the cheaper one.
                    open.push({ cost + leftYd(there), cost, next, node, -1 });
                }
            for (std::size_t i = 0; i < config.Drops.size(); ++i)
            {
                Drop const& drop = config.Drops[i];
                Point const edge{ drop.From.X, drop.From.Y }, landing{ drop.To.X, drop.To.Y };
                float const edgeYd = Dist(here, edge);
                if (edgeYd > besideYd || (config.InsideCost <= 0.0f && (!clear(here, edge) || !clear(edge, landing))))
                    continue;
                int32 const landCol = int32(std::lround((landing.first - from.first) / config.CellYd)) + startCol;
                int32 const landRow = int32(std::lround((landing.second - from.second) / config.CellYd)) + startRow;
                for (int32 row = std::max(0, landRow - 1); row <= std::min(rows - 1, landRow + 1); ++row)
                    for (int32 col = std::max(0, landCol - 1); col <= std::min(cols - 1, landCol + 1); ++col)
                    {
                        int32 const next = row * cols + col;
                        Point const there = at(next);
                        float const pastYd = Dist(landing, there);
                        if (nodes[next].Closed || pastYd > besideYd || (config.InsideCost <= 0.0f && !clear(landing, there)))
                            continue;
                        float yd = edgeYd + Dist(edge, landing) + pastYd;
                        if (config.InsideCost > 0.0f)
                            for (Threat const& threat : threats)
                                if (Inside(threat, there) || Inside(threat, landing))
                                    yd += (edgeYd + Dist(edge, landing) + pastYd) * config.InsideCost;
                        float const cost = entry.Cost + yd;
                        if (config.InsideCost > 0.0f || cost + leftYd(there) <= maxYd)
                            open.push({ cost + leftYd(there), cost, next, node, int32(i) });
                    }
            }
        }
        if (goal < 0)
            return way;

        std::vector<int32> chain;
        for (int32 node = goal; node >= 0; node = nodes[node].Parent)
            chain.push_back(node);
        std::reverse(chain.begin(), chain.end());
        way.Found = true;
        if (config.InsideCost > 0.0f)
        {
            auto const note = [&](Point p)
            {
                for (std::size_t i = 0; i < threats.size(); ++i)
                    if (Inside(threats[i], p) && std::find(way.Entered.begin(), way.Entered.end(), uint32(i)) == way.Entered.end())
                        way.Entered.push_back(uint32(i));
            };
            for (int32 const node : chain)
                note(at(node));
            if (config.ReachYd <= 0.0f)
                note(to);
        }

        // The corners of the grid's way are cut: each leg goes as far along it as a straight walk stays clear and on the floor.
        struct Stop
        {
            Point At;
            Floor Ground;
        };
        auto const cell = [&](std::size_t i) -> Stop { return { at(chain[i]), nodes[chain[i]].Ground }; };
        auto const straight = [&](Stop const& begin, Point b)
        {
            if (config.InsideCost > 0.0f || !clear(begin.At, b))
                return false;
            uint32 const steps = std::max(1u, uint32(std::ceil(Dist(begin.At, b) / config.CellYd)));
            Point cur = begin.At;
            Floor ground = begin.Ground;
            for (uint32 i = 1; i <= steps; ++i)
            {
                float const share = float(i) / float(steps);
                Point const next{ begin.At.first + (b.first - begin.At.first) * share, begin.At.second + (b.second - begin.At.second) * share };
                Floor end;
                ++way.Steps;
                if (!step(cur, ground, next, end))
                    return false;
                cur = next;
                ground = end;
            }
            return true;
        };
        auto const walks = [&](Stop const& begin, Point b, Floor const& end) { return !config.Walks || config.InsideCost > 0.0f || config.Walks(begin.At, begin.Ground, b, end); };
        Stop cur = cell(0);
        cur.At = from;
        auto const goTo = [&](WalkPoint const& point, Floor const& ground)
        {
            way.Waypoints.push_back(point);
            way.Length += Dist(cur.At, { point.X, point.Y });
            cur = { { point.X, point.Y }, ground };
        };
        // The cells from \a next up to \a last are gone through, on to \a end where it is one.
        auto const lead = [&](std::size_t next, std::size_t last, Stop const* end)
        {
            std::size_t const maxLeg = config.MaxLegCells ? config.MaxLegCells : chain.size();
            while (next <= last && (!end || last + 2 - next > maxLeg || !straight(cur, end->At) || !walks(cur, end->At, end->Ground)))
            {
                std::size_t to = next;
                while (to + 1 <= last && to + 1 - next < maxLeg && straight(cur, at(chain[to + 1])))
                    ++to;
                while (to > next && !walks(cur, at(chain[to]), nodes[chain[to]].Ground))
                    to = next - 1 + (to - next + 1) / 2;
                Stop const stop = cell(to);
                goTo({ stop.At.first, stop.At.second, stop.Ground.Z }, stop.Ground);
                next = to + 1;
            }
        };
        std::size_t begin = 1;
        for (std::size_t i = 1; i < chain.size(); ++i)
            if (int32 const over = nodes[chain[i]].Over; over >= 0)
            {
                Drop const& drop = config.Drops[over];
                Stop const edge{ { drop.From.X, drop.From.Y }, { drop.From.Z, 0 } };
                lead(begin, i - 1, &edge);
                goTo(drop.From, edge.Ground);
                goTo(drop.To, { drop.To.Z, 0 });
                begin = i;
            }
        // Short of the destination the way ends at its last cell.
        if (config.ReachYd > 0.0f)
            lead(begin, chain.size() - 1, nullptr);
        else
        {
            Stop const end{ to, nodes[chain.back()].Ground };
            lead(begin, chain.size() - 1, &end);
            way.Length += Dist(cur.At, to);
        }
        return way;
    }
}
