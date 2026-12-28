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

#include "BotGroundWalk.h"
#include "BotHypot.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <queue>
#include <span>

namespace BotGroundWalk
{
    bool Covered(float x, float y, std::vector<Disk> const& disks)
    {
        return std::any_of(disks.begin(), disks.end(), [x, y](Disk const& disk) { return BotHypot(x - disk.X, y - disk.Y) <= disk.Radius; });
    }

    namespace
    {
    /// `InsideStretches` into \a covered, whose room is used again.
    void CollectStretches(float ax, float ay, float bx, float by, std::span<Disk const> disks, std::vector<std::pair<float, float>>& covered)
    {
        covered.clear();
        float const length = BotHypot(bx - ax, by - ay);
        if (length <= 0.0f)
            return;
        float const ux = (bx - ax) / length;
        float const uy = (by - ay) / length;
        // The stretch of the line each disk covers; stretches that overlap count once.
        for (Disk const& disk : disks)
        {
            float const along = (disk.X - ax) * ux + (disk.Y - ay) * uy;
            float const across = (disk.Y - ay) * ux - (disk.X - ax) * uy;
            float const halfSq = disk.Radius * disk.Radius - across * across;
            if (halfSq <= 0.0f)
                continue;
            float const half = std::sqrt(halfSq);
            float const from = std::max(0.0f, along - half);
            float const to = std::min(length, along + half);
            if (to > from)
                covered.emplace_back(from, to);
        }
        std::sort(covered.begin(), covered.end());
        std::size_t last = 0;
        for (std::size_t i = 1; i < covered.size(); ++i)
        {
            if (covered[i].first <= covered[last].second)
                covered[last].second = std::max(covered[last].second, covered[i].second);
            else
                covered[++last] = covered[i];
        }
        if (!covered.empty())
            covered.resize(last + 1);
    }

    float YardsInside(float ax, float ay, float bx, float by, std::span<Disk const> disks)
    {
        thread_local std::vector<std::pair<float, float>> covered;
        CollectStretches(ax, ay, bx, by, disks, covered);
        float inside = 0.0f;
        for (auto const& [from, to] : covered)
            inside += to - from;
        return inside;
    }
    }

    std::vector<std::pair<float, float>> InsideStretches(float ax, float ay, float bx, float by, std::vector<Disk> const& disks)
    {
        std::vector<std::pair<float, float>> covered;
        CollectStretches(ax, ay, bx, by, disks, covered);
        return covered;
    }

    float InsideYards(float ax, float ay, float bx, float by, std::vector<Disk> const& disks)
    {
        return YardsInside(ax, ay, bx, by, disks);
    }

    Step NextStep(float fromX, float fromY, float toX, float toY, std::vector<Disk> const& disks, Config const& config)
    {
        Step step;
        step.X = toX;
        step.Y = toY;
        step.WayYd = BotHypot(toX - fromX, toY - fromY);
        step.StraightInsideYd = InsideYards(fromX, fromY, toX, toY, disks);
        step.InsideYd = step.StraightInsideYd;
        if (step.StraightInsideYd <= 0.0f || step.WayYd > config.MaxWalkYd || config.CellYd <= 0.0f)
            return step;

        // The grid has the walker on a node; the end is joined to the node nearest to it.
        float const minX = std::min(fromX, toX) - config.MarginYd;
        float const minY = std::min(fromY, toY) - config.MarginYd;
        int32 const startCol = int32(std::ceil((fromX - minX) / config.CellYd));
        int32 const startRow = int32(std::ceil((fromY - minY) / config.CellYd));
        int32 const cols = startCol + int32(std::ceil((std::max(fromX, toX) + config.MarginYd - fromX) / config.CellYd)) + 1;
        int32 const rows = startRow + int32(std::ceil((std::max(fromY, toY) + config.MarginYd - fromY) / config.CellYd)) + 1;
        auto const xOf = [&](int32 node) { return fromX + float(node % cols - startCol) * config.CellYd; };
        auto const yOf = [&](int32 node) { return fromY + float(node / cols - startRow) * config.CellYd; };
        auto const costOf = [&](float ax, float ay, float bx, float by)
        {
            float const length = BotHypot(bx - ax, by - ay);
            float const outside = config.Bound.Radius > 0.0f ? std::max(0.0f, length - YardsInside(ax, ay, bx, by, { &config.Bound, 1 })) : 0.0f;
            return length + config.InsideCostYd * InsideYards(ax, ay, bx, by, disks) + config.OutsideCostYd * outside;
        };

        int32 const start = startRow * cols + startCol;
        int32 const goal = (startRow + int32(std::lround((toY - fromY) / config.CellYd))) * cols + startCol
            + int32(std::lround((toX - fromX) / config.CellYd));
        std::vector<float> cost(std::size_t(cols) * rows, std::numeric_limits<float>::max());
        std::vector<int32> parent(cost.size(), -1);
        using Entry = std::pair<float, int32>;
        std::priority_queue<Entry, std::vector<Entry>, std::greater<>> open;
        cost[start] = 0.0f;
        open.emplace(BotHypot(xOf(goal) - fromX, yOf(goal) - fromY), start);
        while (!open.empty())
        {
            auto const [estimate, node] = open.top();
            open.pop();
            if (node == goal)
                break;
            float const nx = xOf(node);
            float const ny = yOf(node);
            if (estimate > cost[node] + BotHypot(xOf(goal) - nx, yOf(goal) - ny) + 0.01f)
                continue;
            for (int32 dRow = -1; dRow <= 1; ++dRow)
                for (int32 dCol = -1; dCol <= 1; ++dCol)
                {
                    int32 const col = node % cols + dCol;
                    int32 const row = node / cols + dRow;
                    if ((!dRow && !dCol) || col < 0 || row < 0 || col >= cols || row >= rows)
                        continue;
                    int32 const next = row * cols + col;
                    // A way costs its yards at least.
                    if (cost[node] + BotHypot(xOf(next) - nx, yOf(next) - ny) >= cost[next])
                        continue;
                    float const total = cost[node] + costOf(nx, ny, xOf(next), yOf(next));
                    if (total >= cost[next])
                        continue;
                    cost[next] = total;
                    parent[next] = node;
                    open.emplace(total + BotHypot(xOf(goal) - xOf(next), yOf(goal) - yOf(next)), next);
                }
        }
        if (parent[goal] < 0)
            return step;

        std::vector<std::pair<float, float>> way{ { toX, toY } };
        for (int32 node = goal; node >= 0; node = parent[node])
            if (node != goal || node == start)
                way.emplace_back(xOf(node), yOf(node));
        std::reverse(way.begin(), way.end());

        // The corners of the grid's way are cut: each leg goes to the farthest point the straight line reaches as cheaply.
        std::vector<float> along(way.size(), 0.0f);
        for (std::size_t i = 1; i < way.size(); ++i)
            along[i] = along[i - 1] + costOf(way[i - 1].first, way[i - 1].second, way[i].first, way[i].second);
        float length = 0.0f;
        float inside = 0.0f;
        float whole = 0.0f;
        std::size_t first = 0;
        for (std::size_t at = 0; at + 1 < way.size();)
        {
            std::size_t next = at + 1;
            for (std::size_t i = way.size() - 1; i > next; --i)
                if (costOf(way[at].first, way[at].second, way[i].first, way[i].second) <= along[i] - along[at] + 0.05f)
                {
                    next = i;
                    break;
                }
            if (!first)
                first = next;
            length += BotHypot(way[next].first - way[at].first, way[next].second - way[at].second);
            inside += InsideYards(way[at].first, way[at].second, way[next].first, way[next].second, disks);
            whole += costOf(way[at].first, way[at].second, way[next].first, way[next].second);
            at = next;
        }
        if (whole >= costOf(fromX, fromY, toX, toY) - 0.05f)
            return step;
        step.X = way[first].first;
        step.Y = way[first].second;
        step.Around = first + 1 < way.size();
        step.WayYd = length;
        step.InsideYd = inside;
        return step;
    }

    bool HasSlack(std::vector<Disk> const& disks)
    {
        return std::any_of(disks.begin(), disks.end(), [](Disk const& disk) { return disk.Slack > 0.0f; });
    }

    std::vector<Disk> WithoutSlack(std::vector<Disk> disks, float marginYd)
    {
        for (Disk& disk : disks)
        {
            disk.Radius += disk.Slack > 0.0f ? -disk.Slack : marginYd;
            disk.Slack = 0.0f;
        }
        return disks;
    }

    std::vector<Disk> FromWithinRim(std::vector<Disk> rim, std::vector<Disk> const& ground, float x, float y)
    {
        constexpr float NearerYd = 0.5f;
        for (std::size_t i = 0; i < rim.size() && i < ground.size(); ++i)
            if (float const yd = std::hypot(rim[i].X - x, rim[i].Y - y); yd < rim[i].Radius && yd >= ground[i].Radius)
                rim[i].Radius = std::max(ground[i].Radius, yd - NearerYd);
        return rim;
    }

    bool PassesBesideTouch(std::vector<std::pair<float, float>> const& path, Disk const& touch)
    {
        if (path.size() < 2 || BotHypot(path.back().first - touch.X, path.back().second - touch.Y) <= touch.Radius)
            return false;
        std::vector<Disk> const reach{ { touch.X, touch.Y, touch.Radius - touch.Slack } };
        return !Covered(path.front().first, path.front().second, reach) && PathClear(path, reach);
    }

    Step WalkRound(float fromX, float fromY, float toX, float toY, std::vector<Disk> const& disks, std::vector<float> const& marginsYd,
        Config const& config)
    {
        Step step;
        step.X = toX;
        step.Y = toY;
        step.WayYd = BotHypot(toX - fromX, toY - fromY);
        auto const planned = [&](std::vector<Disk> const& wide, Config const& grid)
        {
            float x = toX, y = toY;
            if (float const yd = BotHypot(toX - fromX, toY - fromY); yd > grid.MaxWalkYd)
            {
                float at = grid.MaxWalkYd * 2.0f / 3.0f;
                do
                {
                    x = fromX + (toX - fromX) * at / yd;
                    y = fromY + (toY - fromY) * at / yd;
                    at += 1.0f;
                } while (at < grid.MaxWalkYd && std::any_of(wide.begin(), wide.end(),
                    [&](Disk const& disk) { return BotHypot(x - disk.X, y - disk.Y) <= disk.Radius; }));
            }
            return NextStep(fromX, fromY, x, y, wide, grid);
        };
        for (float const margin : marginsYd)
        {
            std::vector<Disk> wide = disks;
            for (Disk& disk : wide)
                disk.Radius += margin;
            step = planned(wide, config);
            if (step.StraightInsideYd <= 0.0f || step.InsideYd <= 0.0f)
                return step;
        }
        if (HasSlack(disks))
        {
            Config narrow = config;
            narrow.CellYd = std::min(config.CellYd, SLACK_CELL_YD);
            step = planned(WithoutSlack(disks, marginsYd.empty() ? 0.0f : marginsYd.back()), narrow);
        }
        return step;
    }

    std::optional<Step> ClearWay(float fromX, float fromY, float toX, float toY, std::vector<Disk> const& disks, std::vector<float> const& marginsYd,
        Config const& config)
    {
        auto const clear = [&](std::vector<Disk> const& wide, Config const& grid) -> std::optional<Step>
        {
            Step step = NextStep(fromX, fromY, toX, toY, wide, grid);
            if (step.InsideYd > 0.0f)
                return std::nullopt;
            // From a corner under the walker the way goes on to the next one.
            if (step.Around && BotHypot(step.X - fromX, step.Y - fromY) < LEG_LEAST_YD)
            {
                float const cornerYd = BotHypot(step.X - fromX, step.Y - fromY);
                Step const on = NextStep(step.X, step.Y, toX, toY, wide, grid);
                if (on.InsideYd > 0.0f || InsideYards(fromX, fromY, on.X, on.Y, wide) > 0.0f)
                    return std::nullopt;
                step = on;
                step.WayYd += cornerYd;
            }
            return step;
        };
        for (float const margin : marginsYd)
        {
            std::vector<Disk> wide = disks;
            for (Disk& disk : wide)
                disk.Radius += margin;
            if (std::optional<Step> const step = clear(wide, config))
                return step;
        }
        if (!HasSlack(disks))
            return std::nullopt;
        Config narrow = config;
        narrow.CellYd = std::min(config.CellYd, SLACK_CELL_YD);
        return clear(WithoutSlack(disks, marginsYd.empty() ? 0.0f : marginsYd.back()), narrow);
    }

    PathMeets FirstGround(std::vector<std::pair<float, float>> const& path, std::vector<Disk> const& disks, float lookYd, float clearYd)
    {
        constexpr float StepYd = 0.5f;
        PathMeets meets;
        auto const inside = [&disks](float x, float y, float clear)
        {
            return std::any_of(disks.begin(), disks.end(), [&](Disk const& disk) { return BotHypot(x - disk.X, y - disk.Y) <= disk.Radius + clear; });
        };
        float walked = 0.0f;
        for (std::size_t i = 1; i < path.size(); ++i)
        {
            float const dx = path[i].first - path[i - 1].first;
            float const dy = path[i].second - path[i - 1].second;
            float const length = BotHypot(dx, dy);
            int32 const steps = std::max(1, int32(std::ceil(length / StepYd)));
            for (int32 step = i == 1 ? 0 : 1; step <= steps; ++step)
            {
                float const part = float(step) / float(steps);
                float const x = path[i - 1].first + dx * part;
                float const y = path[i - 1].second + dy * part;
                if (!meets.Meets)
                {
                    if (walked + length * part > lookYd)
                        return meets;
                    if (inside(x, y, 0.0f))
                    {
                        meets.Meets = true;
                        meets.MeetsYd = walked + length * part;
                    }
                }
                else if (!inside(x, y, clearYd))
                {
                    meets.HasExit = true;
                    meets.X = x;
                    meets.Y = y;
                    return meets;
                }
            }
            walked += length;
        }
        return meets;
    }

    bool PathClear(std::vector<std::pair<float, float>> const& path, std::vector<Disk> const& disks)
    {
        for (std::size_t i = 1; i < path.size(); ++i)
            if (InsideYards(path[i - 1].first, path[i - 1].second, path[i].first, path[i].second, disks) > 0.0f)
                return false;
        return true;
    }

    float ThrowLowYards(Throw const& knock, float x, float y, std::vector<Disk> const& disks, ThrowConfig const& config)
    {
        float const yd = BotHypot(x - knock.X, y - knock.Y);
        if (yd <= 0.0f || knock.Yd <= 0.0f)
            return 0.0f;
        float const ux = (x - knock.X) / yd, uy = (y - knock.Y) / yd;
        float const low = std::min(config.LowYd, knock.Yd / 2.0f);
        float const endX = x + ux * knock.Yd, endY = y + uy * knock.Yd;
        return InsideYards(x, y, x + ux * low, y + uy * low, disks) + InsideYards(endX - ux * low, endY - uy * low, endX, endY, disks);
    }

    std::vector<ThrowSpot> ThrowSpots(Throw const& knock, float fromX, float fromY, float minYd, float maxYd,
        std::vector<Disk> const& disks, Config const& walk, ThrowConfig const& config)
    {
        std::vector<ThrowSpot> spots;
        float const here = ThrowLowYards(knock, fromX, fromY, disks, config);
        if (here <= 0.0f)
            return spots;
        constexpr int32 Bearings = 36;
        constexpr float RingYd = 1.5f;
        for (float yd = minYd; yd <= maxYd; yd += RingYd)
            for (int32 step = 0; step < Bearings; ++step)
            {
                float const angle = float(step) * 2.0f * float(M_PI) / float(Bearings);
                ThrowSpot spot;
                spot.X = knock.X + std::cos(angle) * yd;
                spot.Y = knock.Y + std::sin(angle) * yd;
                float const way = BotHypot(spot.X - fromX, spot.Y - fromY);
                if (way > config.MaxWalkYd)
                    continue;
                spot.LowYd = ThrowLowYards(knock, spot.X, spot.Y, disks, config);
                if (spot.LowYd >= here)
                    continue;
                float const whole = InsideYards(spot.X, spot.Y, spot.X + std::cos(angle) * knock.Yd, spot.Y + std::sin(angle) * knock.Yd, disks);
                spot.Cost = way + walk.InsideCostYd * InsideYards(fromX, fromY, spot.X, spot.Y, disks) + config.LowCostYd * spot.LowYd
                    + config.HighCostYd * whole;
                spots.push_back(spot);
            }
        std::sort(spots.begin(), spots.end(), [](ThrowSpot const& a, ThrowSpot const& b) { return a.Cost < b.Cost; });
        return spots;
    }

    std::optional<std::pair<float, float>> DryPlace(float x, float y, float fromX, float fromY, std::vector<Disk> const& disks, float maxYd)
    {
        constexpr float RingYd = 1.0f;
        constexpr int32 Points = 24;
        if (!Covered(x, y, disks))
            return std::pair(x, y);
        for (float ring = RingYd; ring <= maxYd; ring += RingYd)
        {
            std::optional<std::pair<float, float>> best;
            float bestYd = 0.0f;
            for (int32 i = 0; i < Points; ++i)
            {
                float const angle = 2.0f * float(M_PI) * float(i) / float(Points);
                float const px = x + ring * std::cos(angle), py = y + ring * std::sin(angle);
                if (Covered(px, py, disks))
                    continue;
                float const yd = BotHypot(px - fromX, py - fromY);
                if (!best || yd < bestYd)
                {
                    best = std::pair(px, py);
                    bestYd = yd;
                }
            }
            if (best)
                return best;
        }
        return std::nullopt;
    }
}
