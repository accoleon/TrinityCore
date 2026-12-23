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
#include "BotChargePlan.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace BotChargePlan
{
    namespace
    {
        constexpr float STEP_YD = 1.0f;             // under what the creature runs between two looks for a player
        constexpr float REACTION_SEC = 0.4f;        // the order reaching the member, its path starting
        constexpr float AHEAD_SEC = 0.2f;
        constexpr float TARGET_FLOOR_YD = 12.0f;    // a target's own floor is walkable past the arena's disc
        constexpr float TAKE_OUTSIDE_YD = 2.0f;     // a taker's spot is this far beyond where the creature would stop
        constexpr float TAKE_FARTHEST_YD = 14.0f;
        constexpr float APART_YD = 1.5f;            // two members the creature reaches within this much path: either may be hit
        constexpr float JUST_HIT_SEC = 4.0f;        // a member hit this recently has yet to be healed
        constexpr float JUST_HIT_COST = 0.05f;
        constexpr uint32 LOOK_AHEAD = 5;            // the next ones: their paths weigh more than the later ones'
        constexpr float KEEP_SPOT = 7.0f;           // what the spot a member goes to is worth over another: under what one of the next paths costs
        constexpr float LEAVE_SEC = 0.8f;           // a taker is still on its spot this long after its creature hit it
        constexpr float WAIT_COST = 60.0f;          // what a waiting spot in the path of one before its own costs
        constexpr float WAIT_COST_KEPT = 80.0f;     // what it may cost the member that waits already
        // What a spot out of reach of the member's foe costs while its health bears a hit and keeps FOE_KEEPS of it: less than the path of one
        // of the next ones (WAIT_COST), more than the longer walk to a free spot in reach and the paths of the later ones.
        constexpr float LEAVE_FOE = 32.0f;
        constexpr float FOE_KEEPS = 0.5f;
        constexpr float NEVER = std::numeric_limits<float>::max();

        struct Spot
        {
            float X = 0.0f;
            float Y = 0.0f;
        };

        float LengthOf(Runner const& runner)
        {
            return std::max(std::hypot(runner.TargetX - runner.X, runner.TargetY - runner.Y), 0.1f);
        }

        float SecondsTo(Runner const& runner, float yd)
        {
            return runner.StartsInSec + yd / std::max(runner.Speed, 0.1f);
        }

        float WalkSec(Member const& member, float x, float y)
        {
            float const yd = std::hypot(x - member.X, y - member.Y);
            return yd < 0.5f ? 0.0f : yd / std::max(member.Speed, 0.1f) + REACTION_SEC;
        }

        bool Allowed(Member const& member, Runner const& runner, float x, float y)
        {
            if (member.HasAnchor && std::hypot(x - member.AnchorX, y - member.AnchorY) > member.AnchorYd)
                return false;
            return !member.HasArena || std::hypot(x - member.ArenaX, y - member.ArenaY) <= member.ArenaYd
                || std::hypot(x - runner.TargetX, y - runner.TargetY) <= TARGET_FLOOR_YD;
        }

        float DepthIn(std::vector<BotHazard::EscapeShape> const& shapes, float x, float y)
        {
            float depth = 0.0f;
            for (BotHazard::EscapeShape const& shape : shapes)
                depth += std::max(shape.Radius - std::hypot(x - shape.X, y - shape.Y), 0.0f);
            return depth;
        }

        /// Whether a member at (\a x, \a y) is hit by \a runner, or may be, when its taker is reached \a takerYd along its path.
        bool InWayOf(Runner const& runner, float x, float y, float takerYd)
        {
            float const yd = ReachedAfterYd(runner, x, y, -0.5f);
            return yd >= 0.0f && yd < takerYd + APART_YD;
        }

        /// Whether a member at (\a x, \a y) from \a fromSec to \a toSec is there while \a runner has it in reach on the way to its taker.
        bool MeetsAt(Runner const& runner, float x, float y, float takerYd, float fromSec, float toSec)
        {
            if (!InWayOf(runner, x, y, takerYd))
                return false;
            float const reached = ReachedAfterYd(runner, x, y, -0.5f);
            float const leaves = std::min(reached + 2.0f * (runner.Row->InterceptRange + runner.Reach), takerYd + APART_YD);
            return toSec >= SecondsTo(runner, reached) - AHEAD_SEC && fromSec <= SecondsTo(runner, leaves) + AHEAD_SEC;
        }
    }

    float ReachedAfterYd(Runner const& runner, float x, float y, float marginYd)
    {
        float const length = LengthOf(runner);
        float const ux = (runner.TargetX - runner.X) / length;
        float const uy = (runner.TargetY - runner.Y) / length;
        float const range = runner.Row->InterceptRange + runner.Reach - marginYd;
        float const along = (x - runner.X) * ux + (y - runner.Y) * uy;
        float const across = std::fabs((x - runner.X) * uy - (y - runner.Y) * ux);
        if (across > range)
            return -1.0f;
        float const half = std::sqrt(range * range - across * across);
        float const reached = std::max(along - half, 0.0f);
        return along + half < 0.0f || reached > std::max(length - runner.Row->TargetReach, 0.0f) ? -1.0f : reached;
    }

    Plan PlanCharges(std::vector<Runner> const& runners, std::vector<Member> const& members, std::vector<BotHazard::EscapeShape> const& keepOut)
    {
        Plan plan;
        std::vector<uint32> queue;
        for (uint32 i = 0; i < runners.size(); ++i)
            if (runners[i].Row && runners[i].Speed > 0.0f)
                queue.push_back(i);
        if (queue.empty() || members.empty())
            return plan;
        auto const arrival = [&runners](uint32 i) { return SecondsTo(runners[i], LengthOf(runners[i])); };
        std::stable_sort(queue.begin(), queue.end(), [&](uint32 a, uint32 b) { return arrival(a) < arrival(b); });

        // The First member's stand beside the target: the spot that reaches the most paths, the next ones first.
        auto const first = std::find_if(members.begin(), members.end(), [](Member const& member) { return member.First && member.Speed > 0.0f; });
        bool const hasFirst = first != members.end();
        Runner const& next = runners[queue.front()];
        Spot stand;
        if (hasFirst)
        {
            float sumX = 0.0f, sumY = 0.0f;
            for (uint32 const i : queue)
            {
                sumX += (runners[i].X - runners[i].TargetX) / LengthOf(runners[i]);
                sumY += (runners[i].Y - runners[i].TargetY) / LengthOf(runners[i]);
            }
            float const middle = std::atan2(sumY, sumX);
            float bestCost = NEVER;
            auto const consider = [&](float x, float y)
            {
                if (!Allowed(*first, next, x, y))
                    return;
                float cost = std::hypot(x - first->X, y - first->Y) * 0.2f + DepthIn(keepOut, x, y) * 3.0f;
                uint32 place = 0;
                for (uint32 const i : queue)
                {
                    float const yd = ReachedAfterYd(runners[i], x, y, STEP_YD);
                    if (yd < 0.0f || SecondsTo(runners[i], yd) < WalkSec(*first, x, y) + AHEAD_SEC)
                        cost += place < LOOK_AHEAD ? 100.0f : 20.0f;
                    ++place;
                }
                if (cost < bestCost)
                {
                    bestCost = cost;
                    stand = { x, y };
                }
            };
            if (std::hypot(first->X - next.TargetX, first->Y - next.TargetY) <= next.Row->TargetReach)
                consider(first->X, first->Y);
            for (float const yd : { 2.0f, 1.0f, 3.0f, 4.5f, 6.0f })
                for (float const turn : { 0.0f, 0.5f, -0.5f, 1.0f, -1.0f, 1.6f, -1.6f, 2.4f, -2.4f })
                    consider(next.TargetX + std::cos(middle + turn) * yd, next.TargetY + std::sin(middle + turn) * yd);
            if (bestCost == NEVER)
                stand = { first->X, first->Y };
        }

        // The spots a member takes a runner on: on its path, outside the First member's stand and short of the target.
        auto const takeSpots = [&](Runner const& runner)
        {
            std::vector<Spot> spots;
            float const length = LengthOf(runner);
            for (float left = runner.Row->TargetReach + TAKE_OUTSIDE_YD; left <= TAKE_FARTHEST_YD; left += 1.5f)
            {
                float const along = std::min(left, length) / length;
                spots.push_back({ runner.TargetX + (runner.X - runner.TargetX) * along, runner.TargetY + (runner.Y - runner.TargetY) * along });
                if (left >= length)
                    break;
            }
            return spots;
        };
        // Where the member stands now takes the runner too when it comes there before the First member.
        auto const takesHere = [&](Member const& member, Runner const& runner)
        {
            float const here = ReachedAfterYd(runner, member.X, member.Y, STEP_YD);
            float const atStand = hasFirst ? ReachedAfterYd(runner, stand.X, stand.Y, 0.0f) : -1.0f;
            return here >= 0.0f && (atStand < 0.0f || here + APART_YD <= atStand);
        };
        std::vector<int32> taker(runners.size(), -1);
        std::vector<float> takerYd(runners.size(), NEVER);
        // The runners besides \a own that hit \a member at the spot from its arrival there until it leaves after its own at \a hitSec.
        auto const crossing = [&](uint32 m, uint32 own, float x, float y, float walk, float hitSec)
        {
            std::vector<uint32> out;
            for (uint32 const i : queue)
            {
                if (i == own || taker[i] == int32(m))
                    continue;
                // One its taker has not been chosen for yet is stopped by the First member at the latest.
                float stopYd = takerYd[i];
                if (taker[i] < 0 && hasFirst)
                    if (float const atStand = ReachedAfterYd(runners[i], stand.X, stand.Y, 0.0f); atStand >= 0.0f)
                        stopYd = atStand;
                float const yd = ReachedAfterYd(runners[i], x, y, 0.0f);
                if (yd < 0.0f || (stopYd != NEVER && yd + APART_YD > stopYd))
                    continue;
                if (float const sec = SecondsTo(runners[i], yd); sec >= walk && sec <= hitSec + LEAVE_SEC)
                    out.push_back(i);
            }
            return out;
        };
        // The walk to the best of them the member is on before the runner: the one the fewest others cross, then the nearest; the
        // least late one with none.
        struct Reachable
        {
            Spot At;
            float Walk = NEVER;
            float RunnerSec = 0.0f;
            bool InTime = false;
            float LateSec = NEVER;
            std::vector<uint32> Crossing;
        };
        auto const reach = [&](uint32 m, uint32 index)
        {
            Member const& member = members[m];
            Runner const& runner = runners[index];
            Reachable best;
            auto const consider = [&](float x, float y)
            {
                float const yd = ReachedAfterYd(runner, x, y, STEP_YD);
                if (yd < 0.0f || !Allowed(member, runner, x, y))
                    return;
                float const runnerSec = SecondsTo(runner, yd);
                float const walk = WalkSec(member, x, y);
                bool const inTime = walk == 0.0f || walk + AHEAD_SEC <= runnerSec;
                float const late = walk - runnerSec;
                std::vector<uint32> crossed;
                if (inTime && !member.First)
                    crossed = crossing(m, index, x, y, walk, runnerSec);
                if (inTime ? (!best.InTime || crossed.size() < best.Crossing.size() || (crossed.size() == best.Crossing.size() && walk < best.Walk))
                    : (!best.InTime && late < best.LateSec))
                    best = { { x, y }, walk, runnerSec, inTime, late, std::move(crossed) };
            };
            if (member.First)
                consider(stand.X, stand.Y);
            else
            {
                if (takesHere(member, runner))
                    consider(member.X, member.Y);
                for (Spot const& spot : takeSpots(runner))
                    consider(spot.X, spot.Y);
            }
            return best;
        };

        // The shares, in the order they arrive, each on the health the ones before leave.
        std::vector<float> health(members.size());
        std::vector<float> hitAt(members.size());
        std::vector<uint32> count(members.size(), 0);
        for (uint32 m = 0; m < members.size(); ++m)
        {
            health[m] = members[m].Health;
            hitAt[m] = -members[m].SinceHitSec;
        }
        std::vector<int32> shareOf(runners.size(), -1);
        auto const take = [&](uint32 i, uint32 m, float yd, float inSec)
        {
            health[m] -= members[m].HitLoss;
            hitAt[m] = std::max(hitAt[m], inSec);
            ++count[m];
            taker[i] = int32(m);
            takerYd[i] = yd < 0.0f ? NEVER : yd;
            if (shareOf[i] < 0)
            {
                shareOf[i] = int32(plan.Shares.size());
                plan.Shares.emplace_back();
            }
            plan.Shares[shareOf[i]] = { members[m].Guid, runners[i].Guid, i, inSec, 0.0f };
        };
        for (uint32 const i : queue)
        {
            if (taker[i] >= 0)
                continue;
            Runner const& runner = runners[i];
            int32 chosen = -1;
            float chosenWorth = 0.0f;
            int32 firstIndex = -1;
            int32 late = -1;
            Reachable lateBy;
            std::optional<uint32> kept;
            std::optional<uint32> before;
            float beforeWorth = 0.0f;
            std::optional<uint32> relief;
            float reliefWorth = 0.0f;
            for (uint32 m = 0; m < members.size(); ++m)
            {
                Member const& member = members[m];
                if (member.Speed <= 0.0f || (!member.Free && !member.First))
                    continue;
                Reachable const at = reach(m, i);
                if (!at.InTime)
                {
                    if (at.LateSec < lateBy.LateSec)
                    {
                        late = int32(m);
                        lateBy = at;
                    }
                    continue;
                }
                float const after = health[m] - member.HitLoss * float(1 + at.Crossing.size());
                if (member.First)
                    firstIndex = int32(m);
                if (runner.Running && runner.Taker == member.Guid && after >= (member.First ? FIRST_KEEPS : OTHER_KEEPS))
                    kept = m;
                float const worth = after - (at.RunnerSec - hitAt[m] < JUST_HIT_SEC ? JUST_HIT_COST : 0.0f);
                if (runner.Taker == member.Guid && !member.First && after >= OTHER_KEEPS)
                {
                    before = m;
                    beforeWorth = worth;
                }
                // One it was to take already is worth more, so two as healthy do not swap theirs.
                bool const own = runner.Taker == member.Guid;
                if (member.Relieves && !member.First && at.Crossing.empty() && after >= RELIEF_KEEPS - (own ? CHANGE_TAKER : 0.0f)
                    && at.RunnerSec - hitAt[m] >= RELIEF_GAP_SEC && (!relief || after + (own ? CHANGE_TAKER : 0.0f) > reliefWorth))
                {
                    relief = m;
                    reliefWorth = after + (own ? CHANGE_TAKER : 0.0f);
                }
                if (chosen < 0 || worth > chosenWorth)
                {
                    chosen = int32(m);
                    chosenWorth = worth;
                }
            }
            if (kept)
                chosen = int32(*kept);
            else if (relief)
                chosen = int32(*relief);
            else if (firstIndex >= 0 && health[firstIndex] - members[firstIndex].HitLoss >= FIRST_KEEPS + (before ? CHANGE_TAKER + members[firstIndex].HitLoss : 0.0f))
                chosen = firstIndex;
            else if (before && chosenWorth < beforeWorth + CHANGE_TAKER)
                chosen = int32(*before);
            else if (firstIndex >= 0 && chosen >= 0 && chosenWorth < OTHER_KEEPS
                && health[firstIndex] - members[firstIndex].HitLoss >= health[chosen] - members[chosen].HitLoss)
                chosen = firstIndex;
            if (chosen < 0)
                chosen = late;
            if (chosen < 0)
                continue;
            Reachable const at = reach(uint32(chosen), i);
            // Where the runner is stopped at the latest: a nearer path point of the taker's stops it sooner.
            Spot const stop = members[chosen].First ? stand : at.At;
            take(i, uint32(chosen), ReachedAfterYd(runner, stop.X, stop.Y, 0.0f), at.RunnerSec);
            // Those that cross its spot hit it as well: they are its own, whoever was to take them.
            for (uint32 const other : at.Crossing)
            {
                if (int32 const was = taker[other]; was >= 0)
                {
                    health[was] += members[was].HitLoss;
                    --count[was];
                }
                float const yd = ReachedAfterYd(runners[other], stop.X, stop.Y, 0.0f);
                take(other, uint32(chosen), yd, SecondsTo(runners[other], yd));
            }
        }
        std::stable_sort(plan.Shares.begin(), plan.Shares.end(), [](Share const& a, Share const& b) { return a.InSec < b.InSec; });
        for (uint32 m = 0; m < members.size(); ++m)
        {
            float left = members[m].Health;
            for (Share& share : plan.Shares)
                if (share.Member == members[m].Guid)
                    share.HealthAfter = left -= members[m].HitLoss;
        }

        // What a member's spot costs by the paths it is in the way of: the running ones weigh the most, then those that run before
        // \a before, the next ones, and the rest.
        auto const inWay = [&](uint32 m, float x, float y, uint32 before, bool& ofRunning)
        {
            float cost = 0.0f;
            uint32 place = 0;
            ofRunning = false;
            for (uint32 const i : queue)
            {
                ++place;
                if (taker[i] == int32(m) || taker[i] < 0 || !InWayOf(runners[i], x, y, takerYd[i]))
                    continue;
                ofRunning = ofRunning || runners[i].Running;
                cost += runners[i].Running ? 100.0f : place <= before ? WAIT_COST : place <= LOOK_AHEAD ? 8.0f : 4.0f;
            }
            return cost;
        };

        std::vector<Spot> given;
        if (hasFirst)
            given.push_back(stand);
        for (uint32 m = 0; m < members.size(); ++m)
        {
            Member const& member = members[m];
            if (!member.Free || member.Speed <= 0.0f)
                continue;
            Order order;
            order.Member = member.Guid;
            order.Shares = count[m];
            uint32 place = 0;
            uint32 dutyPlace = 0;
            int32 duty = -1;
            for (uint32 const i : queue)
            {
                if (taker[i] == int32(m))
                {
                    duty = int32(i);
                    dutyPlace = place;
                    break;
                }
                ++place;
            }
            auto const finish = [&](Spot const& at)
            {
                order.X = at.X;
                order.Y = at.Y;
                order.WalkSec = WalkSec(member, at.X, at.Y);
                order.TargetYd = std::hypot(at.X - next.TargetX, at.Y - next.TargetY);
                inWay(m, member.X, member.Y, 0, order.InWay);
                given.push_back(at);
                plan.Orders.push_back(order);
            };
            auto const setRunner = [&](uint32 i, Spot const& at)
            {
                Runner const& runner = runners[i];
                order.What = runner.Running ? Duty::Take : Duty::Wait;
                order.Runner = runner.Guid;
                order.RunnerIndex = i;
                float const yd = ReachedAfterYd(runner, at.X, at.Y, STEP_YD);
                order.RunnerSec = yd < 0.0f ? 0.0f : SecondsTo(runner, yd);
                float const walk = WalkSec(member, at.X, at.Y);
                order.Late = yd < 0.0f || (walk > 0.0f && walk + AHEAD_SEC > order.RunnerSec);
            };

            if (member.First)
            {
                if (duty >= 0)
                    setRunner(uint32(duty), stand);
                else
                    order.What = Duty::Wait;
                given.pop_back();       // finish() puts it back
                finish(stand);
                continue;
            }

            float bestCost = NEVER;
            Spot best;
            if (duty >= 0)
            {
                Runner const& runner = runners[duty];
                std::vector<Spot> spots = takeSpots(runner);
                if (takesHere(member, runner))
                    spots.push_back({ member.X, member.Y });
                for (Spot const& spot : spots)
                {
                    float const yd = ReachedAfterYd(runner, spot.X, spot.Y, STEP_YD);
                    if (yd < 0.0f || !Allowed(member, runner, spot.X, spot.Y))
                        continue;
                    bool unused = false;
                    float const walk = WalkSec(member, spot.X, spot.Y);
                    float cost = walk * 3.0f + inWay(m, spot.X, spot.Y, dutyPlace, unused) + DepthIn(keepOut, spot.X, spot.Y) * 3.0f;
                    if (float const late = walk + AHEAD_SEC - SecondsTo(runner, yd); walk > 0.0f && late > 0.0f)
                        cost += 30.0f + late * 20.0f;
                    if (cost < bestCost)
                    {
                        bestCost = cost;
                        best = spot;
                    }
                }
                // Its turn, or a spot that leaves the ones before it to their takers.
                if (bestCost < NEVER && (runner.Running || bestCost < (member.Waits ? WAIT_COST_KEPT : WAIT_COST)))
                {
                    setRunner(uint32(duty), best);
                    finish(best);
                    continue;
                }
            }

            // Out of the way: where it stands when no path passes there, else the nearest spot none passes, in reach of its foe
            // and close to where it takes its own.
            bool const waits = duty >= 0 && bestCost < NEVER;
            Spot const turn = best;
            bestCost = NEVER;
            best = { member.X, member.Y };
            auto const consider = [&](float x, float y, bool here, float bonus = 0.0f)
            {
                if (!here && !Allowed(member, next, x, y))
                    return;
                bool unused = false;
                // Nor does the walk there enter a running one's path the member is not on already.
                float crossed = 0.0f;
                if (!here)
                    for (float const part : { 0.35f, 0.7f })
                        for (uint32 const i : queue)
                            if (runners[i].Running && taker[i] >= 0 && taker[i] != int32(m)
                                && !InWayOf(runners[i], member.X, member.Y, takerYd[i])
                                && InWayOf(runners[i], member.X + (x - member.X) * part, member.Y + (y - member.Y) * part, takerYd[i]))
                                crossed += 15.0f;
                // One that would have it in reach on the walk, the order carried out at once or a moment later, hits it as surely as on the spot.
                if (!here)
                    for (uint32 const i : queue)
                    {
                        if (taker[i] < 0 || taker[i] == int32(m) || InWayOf(runners[i], member.X, member.Y, takerYd[i]))
                            continue;
                        for (float const part : { 0.1f, 0.2f, 0.35f, 0.5f, 0.7f, 0.85f })
                        {
                            float const walkedSec = part * std::hypot(x - member.X, y - member.Y) / std::max(member.Speed, 0.1f);
                            if (MeetsAt(runners[i], member.X + (x - member.X) * part, member.Y + (y - member.Y) * part, takerYd[i], walkedSec, walkedSec + REACTION_SEC))
                            {
                                crossed += runners[i].Running ? 100.0f : WAIT_COST;
                                break;
                            }
                        }
                    }
                float cost = inWay(m, x, y, waits ? dutyPlace : LOOK_AHEAD, unused) + std::hypot(x - member.X, y - member.Y)
                    + DepthIn(keepOut, x, y) * 6.0f + crossed - bonus;
                if (member.HasFoe)
                    if (float const past = std::hypot(x - member.FoeX, y - member.FoeY) - member.FoeYd; past > 0.0f)
                        cost += past * 3.0f + (member.Health - member.HitLoss >= FOE_KEEPS ? LEAVE_FOE : 0.0f);
                if (waits)
                    cost += std::hypot(x - turn.X, y - turn.Y) * 0.7f;
                if (!here)
                {
                    cost += 1.0f;
                    for (Spot const& other : given)
                        cost += std::max(1.5f - std::hypot(x - other.X, y - other.Y), 0.0f) * 2.0f;
                }
                if (cost < bestCost)
                {
                    bestCost = cost;
                    best = { x, y };
                }
            };
            consider(member.X, member.Y, true);
            if (member.HasSpot)
                consider(member.SpotX, member.SpotY, false, KEEP_SPOT);
            for (uint32 step = 0; step < 24; ++step)
            {
                float const angle = float(2.0 * M_PI) * float(step) / 24.0f;
                for (float const yd : { 3.0f, 5.0f, 7.0f, 9.0f, 12.0f, 16.0f })
                {
                    consider(next.TargetX + std::cos(angle) * yd, next.TargetY + std::sin(angle) * yd, false);
                    consider(member.X + std::cos(angle) * yd, member.Y + std::sin(angle) * yd, false);
                }
                if (member.HasFoe && member.FoeYd < 12.0f)
                    consider(member.FoeX + std::cos(angle) * member.FoeYd * 0.9f, member.FoeY + std::sin(angle) * member.FoeYd * 0.9f, false);
            }
            order.What = Duty::Clear;
            finish(best);
        }
        return plan;
    }
}
