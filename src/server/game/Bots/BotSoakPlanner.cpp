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

#include "BotSoakPlanner.h"
#include "BotHypot.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <tuple>

namespace BotSoakPlan
{
    Member const* Snapshot::FindMember(ObjectGuid guid) const
    {
        for (Member const& member : Members)
            if (member.Guid == guid)
                return &member;
        return nullptr;
    }

    uint32 Member::StacksOf(uint32 aura) const
    {
        for (auto const& [id, stacks] : AuraStacks)
            if (id == aura)
                return stacks;
        return 0;
    }

    bool Lane::Gathers(ObjectGuid bot, uint32 aura, uint32 nowMs) const
    {
        return std::any_of(_state.Gatherers.begin(), _state.Gatherers.end(), [&](Gathering const& entry)
        {
            return entry.Bot == bot && entry.Aura == aura && After(entry.UntilMs + GatherGraceMs, nowMs);
        });
    }

    uint32 Lane::OpenMs(ObjectGuid party, uint32 aura, uint32 nowMs) const
    {
        for (TouchField const& field : _state.Fields)
            if (field.Party == party && field.Aura == aura && field.OpenUntilMs)
                return uint32(std::max<int64>(0, Diff(field.OpenUntilMs, nowMs)));
        return 0;
    }

    int32 Lane::NextTouchMs(ObjectGuid bot, ObjectGuid party, uint32 nowMs) const
    {
        constexpr int32 StandingMs = 1000;
        for (Gathering const& entry : _state.Gatherers)
            if (entry.Bot == bot && After(entry.UntilMs + GatherGraceMs, nowMs))
                return int32(std::max<int64>(0, Diff(entry.FirstMs, nowMs)));
        int32 next = -1;
        for (TouchField const& field : _state.Fields)
        {
            if (field.Party != party)
                continue;
            if (field.OpenUntilMs && After(field.OpenUntilMs, nowMs))
                return StandingMs;
            if (int64 const inMs = Diff(field.NextMs, nowMs); field.NextMs && inMs >= 0 && (next < 0 || inMs < next))
                next = int32(inMs);
        }
        // The circles are made then, and the step on the first of them is a walk later.
        return next < 0 ? next : std::max(next, StandingMs);
    }

    TouchAura const* Member::TouchOf(uint32 aura) const
    {
        for (TouchAura const& touch : Touches)
            if (touch.Aura == aura)
                return &touch;
        return nullptr;
    }

    Cast const* Snapshot::FindCast(ObjectGuid caster, ObjectGuid castId) const
    {
        for (Cast const& cast : Casts)
            if (cast.Caster == caster && cast.CastId == castId)
                return &cast;
        return nullptr;
    }

    uint32 HitsFor(Cast const& cast, uint32 alive, Config const& config)
    {
        if (cast.AtCaster)
            return cast.RuleSoakers;
        uint32 hits = uint32(std::ceil(float(alive) * config.MarkedShare));
        hits = std::max(hits, std::min<uint32>(config.MinHits, alive));
        return std::min<uint32>(hits, uint32(cast.RuleSoakers) + 1);
    }

    uint32 WalkInMs(Member const& member, Cast const& cast, Config const& config)
    {
        float const yards = std::max(0.0f, BotHypot(member.X - cast.X, member.Y - cast.Y) - cast.Radius * config.WholeStandShare);
        uint32 const straightMs = config.ReactionMs + uint32(yards / (std::max(member.RunSpeed, 1.0f) * TravelSlack) * 1000.0f);
        // A way known to lead round something is walked as it lies.
        auto const way = std::find_if(cast.Ways.begin(), cast.Ways.end(), [&member](auto const& entry) { return entry.first == member.Guid; });
        if (way == cast.Ways.end())
            return straightMs;
        float const wayYd = std::max(0.0f, way->second - cast.Radius * config.WholeStandShare);
        return std::max(straightMs, config.ReactionMs + uint32(wayYd / (std::max(member.RunSpeed, 1.0f) * config.SidePace) * 1000.0f));
    }

    // ---- Lane --------------------------------------------------------------------------------------------------------

    ObjectGuid Lane::ProjectionKey(ObjectGuid caster, uint32 spell, uint32 landMs, ObjectGuid fresh)
    {
        for (Projection& projection : _state.Projections)
            if (projection.Caster == caster && projection.Spell == spell)
            {
                if (std::abs(Diff(landMs, projection.LandMs)) >= int64(SameProjectionMs))
                    projection.Key = fresh;
                projection.LandMs = landMs;
                return projection.Key;
            }
        _state.Projections.push_back({ caster, spell, fresh, landMs });
        return fresh;
    }

    void Lane::EndProjection(ObjectGuid caster, uint32 spell)
    {
        std::erase_if(_state.Projections, [&](Projection const& projection) { return projection.Caster == caster && projection.Spell == spell; });
    }

    Order* Lane::Find(uint64 id)
    {
        Order* const order = _board.Find(id);
        return order && order->Kind == OrderKind::Soak ? order : nullptr;
    }

    Order const* Lane::OpenOrderOf(ObjectGuid bot) const
    {
        for (Order const& order : Orders())
            if (order.Bot == bot && IsOpen(order.State))
                return &order;
        return nullptr;
    }

    bool Lane::Planned(ObjectGuid party) const
    {
        return std::find(_state.Parties.begin(), _state.Parties.end(), party) != _state.Parties.end();
    }

    Tracked* Lane::FindTracked(ObjectGuid caster, ObjectGuid castId)
    {
        for (Tracked& cast : _state.Casts)
            if (cast.Caster == caster && cast.CastId == castId)
                return &cast;
        return nullptr;
    }

    Tracked const* Lane::FindTracked(ObjectGuid caster, ObjectGuid castId) const
    {
        for (Tracked const& cast : _state.Casts)
            if (cast.Caster == caster && cast.CastId == castId)
                return &cast;
        return nullptr;
    }

    bool Lane::Tracks(ObjectGuid caster, ObjectGuid castId) const
    {
        Tracked const* const cast = FindTracked(caster, castId);
        return cast && !cast->Resolved;
    }

    bool Lane::Fire(uint64 id, uint32 nowMs)
    {
        Order* const order = Find(id);
        if (!order || order->State != OrderState::Accepted)
            return false;
        _board.SetState(*order, OrderState::Fired, Reason::None, nowMs);
        return true;
    }

    LandResult Lane::Land(ObjectGuid caster, ObjectGuid castId, std::vector<ObjectGuid> const& hit, uint32 nowMs)
    {
        LandResult result;
        Tracked* const cast = FindTracked(caster, castId);
        if (!cast || cast->Resolved)
            return result;
        result.Tracked = true;
        result.Planned = cast->Planned;
        result.Unasked = cast->Unasked;
        cast->Resolved = true;
        cast->ResolvedMs = nowMs;

        std::vector<ObjectGuid> ordered;
        for (Order& order : _board.Of(OrderKind::Soak))
        {
            if (order.Soak.Caster != caster || order.Soak.CastId != castId || !IsOpen(order.State))
                continue;
            ++result.Ordered;
            ordered.push_back(order.Bot);
            if (std::find(hit.begin(), hit.end(), order.Bot) != hit.end())
            {
                ++result.Landed;
                _board.SetState(order, OrderState::Landed, Reason::None, nowMs);
            }
            else
            {
                ++result.Missed;
                _board.SetState(order, OrderState::Missed, Reason::Range, nowMs);
            }
        }
        for (ObjectGuid const& guid : hit)
            if (std::find(ordered.begin(), ordered.end(), guid) == ordered.end())
                ++result.Unordered;
        return result;
    }

    std::vector<Unasked> Lane::NoteUnasked(std::vector<Unasked> const& unasked)
    {
        std::vector<Unasked> fresh;
        for (Tracked& cast : _state.Casts)
        {
            auto const entry = std::find_if(unasked.begin(), unasked.end(), [&cast](Unasked const& one) { return one.Caster == cast.Caster && one.CastId == cast.CastId; });
            std::string const why = entry == unasked.end() ? "" : entry->Why;
            if (cast.Resolved || cast.Unasked == why)
                continue;
            cast.Unasked = why;
            if (!why.empty())
                fresh.push_back(*entry);
        }
        return fresh;
    }

    std::optional<SideStand> SideStandOf(Cast const& cast, Cast const& whole, uint32 alive, Config const& config)
    {
        if (&cast == &whole || !WholeParty(whole, alive) || whole.Party != cast.Party || cast.RuleSoakers >= alive)
            return std::nullopt;
        float const apart = BotHypot(cast.X - whole.X, cast.Y - whole.Y);
        // A circle that lands early enough to walk back into the whole party's before that one begins is soaked first.
        float const backYd = std::max(0.0f, apart - whole.Radius);
        int32 const backMs = int32(config.ReactionMs) + int32(backYd / 7.0f * 1000.0f);
        if (!whole.Standing && cast.RemainingMs + backMs <= whole.RemainingMs)
            return std::nullopt;
        // From the circle's centre toward the whole party's, as far as it takes to stand inside both, or to this one's edge.
        float const reachYd = std::max(cast.Radius - config.SideInsetYd, 0.0f);
        float const towardYd = std::clamp(apart - (whole.Radius - config.SideInsetYd), 0.0f, reachYd);
        SideStand stand;
        float const share = apart > 0.0f ? towardYd / apart : 0.0f;
        stand.X = cast.X + (whole.X - cast.X) * share;
        stand.Y = cast.Y + (whole.Y - cast.Y) * share;
        stand.OutsideYd = std::max(apart - towardYd - whole.Radius, 0.0f);
        stand.WholeX = whole.X;
        stand.WholeY = whole.Y;
        stand.WholeYd = whole.Radius;
        return stand;
    }

    std::optional<SideStand> SideStandOf(Cast const& cast, Snapshot const& snapshot, Config const& config)
    {
        uint32 const alive = uint32(std::count_if(snapshot.Members.begin(), snapshot.Members.end(),
            [&cast](Member const& member) { return member.Party == cast.Party && member.Alive; }));
        std::optional<SideStand> out;
        for (Cast const& whole : snapshot.Casts)
            if (std::optional<SideStand> const stand = SideStandOf(cast, whole, alive, config); stand && (!out || stand->OutsideYd > out->OutsideYd))
                out = stand;
        return out;
    }

    namespace
    {
        /// Everything the search of a stand reads.
        struct StandAsked
        {
            float X = 0.0f;
            float Y = 0.0f;
            float Radius = -1.0f;
            std::vector<GroundArea> Ground;
            std::vector<GroundArea> Holds;
            std::pair<float, float> Member;
            std::optional<std::pair<float, float>> Held;
            std::optional<GroundArea> Floor;
            std::optional<std::pair<float, float>> Stand;
        };

        bool SameArea(GroundArea const& a, GroundArea const& b) { return a.X == b.X && a.Y == b.Y && a.Radius == b.Radius; }

        std::optional<std::pair<float, float>> SearchCircleStand(float x, float y, float radius, std::vector<GroundArea> const& ground,
            std::vector<GroundArea> const& holds, std::pair<float, float> member, std::optional<std::pair<float, float>> const& held,
            std::optional<GroundArea> const& floor)
        {
            constexpr float RingStepYd = 0.5f;
            constexpr uint32 Bearings = 36;
            // The member's own place counts as in the circle this far past the spots' edge: a push that small walks it nowhere.
            constexpr float OwnSlackYd = 0.5f;
            // A spot to walk to lies this far inside the edge of the area that holds: the walk ends short of its point.
            constexpr float HoldInsetYd = 1.5f;
            /// The areas that hurt over a spot, then whether nothing holds it there: the smaller is the better one.
            using Worth = std::pair<std::ptrdiff_t, bool>;
            auto const worthAt = [&](std::pair<float, float> spot, float insetYd) -> Worth
            {
                auto const over = [spot](GroundArea const& area, float yd) { return BotHypot(spot.first - area.X, spot.second - area.Y) <= yd; };
                return { std::count_if(ground.begin(), ground.end(), [&](GroundArea const& area) { return over(area, area.Radius); }) + (floor && !over(*floor, floor->Radius) ? 1 : 0),
                    std::none_of(holds.begin(), holds.end(), [&](GroundArea const& area) { return over(area, area.Radius - insetYd); }) };
            };
            // With nothing that holds and nothing that hurts in the circle any place is as good.
            bool const onFloor = !floor || BotHypot(floor->X - x, floor->Y - y) + radius <= floor->Radius;
            bool const harmless = onFloor && std::none_of(ground.begin(), ground.end(), [&](GroundArea const& area) { return BotHypot(area.X - x, area.Y - y) < area.Radius + radius; });
            if (harmless && holds.empty())
                return {};
            static std::array<std::pair<float, float>, Bearings> const directions = []
            {
                std::array<std::pair<float, float>, Bearings> all;
                for (uint32 i = 0; i < Bearings; ++i)
                {
                    float const angle = float(i) * 2.0f * float(M_PI) / float(Bearings);
                    all[i] = { std::cos(angle), std::sin(angle) };
                }
                return all;
            }();
            std::pair<float, float> best{ x, y };
            Worth bestWorth = worthAt(best, HoldInsetYd);
            float bestYd = BotHypot(x - member.first, y - member.second);
            for (float ring = RingStepYd; ring <= radius; ring += RingStepYd)
                for (auto const& [directionX, directionY] : directions)
                {
                    std::pair<float, float> const spot{ x + ring * directionX, y + ring * directionY };
                    Worth const worth = worthAt(spot, HoldInsetYd);
                    float const yd = BotHypot(spot.first - member.first, spot.second - member.second);
                    if (worth < bestWorth || (worth == bestWorth && yd < bestYd))
                    {
                        best = spot;
                        bestWorth = worth;
                        bestYd = yd;
                    }
                }
            if (bestWorth.second && harmless)
                return {};
            auto const stays = [&](std::pair<float, float> spot, float slackYd)
            {
                return BotHypot(spot.first - x, spot.second - y) <= radius + slackYd && worthAt(spot, 0.0f) <= bestWorth;
            };
            if (stays(member, OwnSlackYd))
                return member;
            if (held && stays(*held, 0.0f))
                return held;
            return best;
        }
    }

    std::optional<std::pair<float, float>> CircleStand(float x, float y, float radius, std::vector<GroundArea> const& ground,
        std::vector<GroundArea> const& holds, std::pair<float, float> member, std::optional<std::pair<float, float>> const& held,
        std::optional<GroundArea> const& floor)
    {
        // A member that stands in its circle asks the same again until it, the circle or an area moves.
        thread_local std::array<StandAsked, 16> last;
        thread_local std::size_t next = 0;
        for (StandAsked const& asked : last)
            if (asked.Radius == radius && asked.X == x && asked.Y == y && asked.Member == member && asked.Held == held
                && asked.Floor.has_value() == floor.has_value() && (!floor || SameArea(*asked.Floor, *floor))
                && std::ranges::equal(asked.Ground, ground, SameArea) && std::ranges::equal(asked.Holds, holds, SameArea))
                return asked.Stand;
        std::optional<std::pair<float, float>> const stand = SearchCircleStand(x, y, radius, ground, holds, member, held, floor);
        last[next] = { x, y, radius, ground, holds, member, held, floor, stand };
        next = (next + 1) % last.size();
        return stand;
    }

    std::optional<std::pair<float, float>> CircleStandNear(float x, float y, float radius, float nearYd, std::vector<GroundArea> const& ground,
        std::vector<GroundArea> const& holds, std::pair<float, float> member, std::optional<std::pair<float, float>> const& held,
        std::optional<GroundArea> const& floor)
    {
        std::optional<std::pair<float, float>> const near = CircleStand(x, y, nearYd, ground, holds, member, held, floor);
        bool const offFloor = near && floor && BotHypot(near->first - floor->X, near->second - floor->Y) > floor->Radius;
        if (!near || (!offFloor && std::none_of(ground.begin(), ground.end(), [&](GroundArea const& area)
            { return BotHypot(near->first - area.X, near->second - area.Y) <= area.Radius; })))
            return near;
        return CircleStand(x, y, radius, ground, holds, member, held, floor);
    }

    std::optional<std::pair<float, float>> ClearOfTouch(float x, float y, float radius, std::vector<GroundArea> const& touches, float marginYd,
        std::pair<float, float> member, std::optional<std::pair<float, float>> const& held)
    {
        if (std::none_of(touches.begin(), touches.end(), [&](GroundArea const& area) { return BotHypot(area.X - x, area.Y - y) < area.Radius + radius; }))
            return {};
        // A creature that mills about takes the margin back with a step: the strike itself is kept off by this much.
        constexpr float StrikeGapYd = 0.5f;
        for (float const lessYd : { 0.0f, std::max(marginYd - StrikeGapYd, 0.0f) })
        {
            std::vector<GroundArea> ground = touches;
            for (GroundArea& area : ground)
                area.Radius -= lessYd;
            // With the margin gone none may reach into the circle any more: its centre is as good as any spot then.
            std::pair<float, float> const spot = CircleStand(x, y, radius, ground, {}, member, held).value_or(std::pair{ x, y });
            if (std::none_of(ground.begin(), ground.end(), [spot](GroundArea const& area) { return BotHypot(spot.first - area.X, spot.second - area.Y) <= area.Radius; }))
                return spot;
        }
        return {};
    }

    bool StrikesPast(int64 circleEndMs, int64 strikeMs, float insideYd, float runSpeed)
    {
        return strikeMs - circleEndMs >= int64(BotTurn::LengthMs()) + int64(std::max(insideYd, 0.0f) / std::max(runSpeed, 1.0f) * 1000.0f);
    }

    uint32 SideWalkMs(Member const& member, SideStand const& stand, Config const& config)
    {
        float const yards = BotHypot(member.X - stand.X, member.Y - stand.Y);
        return config.SideSpareMs + uint32(yards / (std::max(member.RunSpeed, 1.0f) * config.SidePace) * 1000.0f);
    }

    bool Shielded(Member const& member, SideStand const& stand, Config const& config)
    {
        float const outMs = stand.OutsideYd / (std::max(member.RunSpeed, 1.0f) * config.SidePace) * 1000.0f;
        return member.SideShell && float(member.SideShellMs) >= outMs + float(config.SideSpareMs);
    }

    ShellStep StepOfShell(ShellWay const& way, Config const& config)
    {
        float const speed = std::max(way.RunSpeed, 1.0f);
        auto const paced = [&](float yards) { return int64(yards / (speed * config.SidePace) * 1000.0f); };
        auto const run = [&](float yards) { return int64(yards / speed * 1000.0f); };
        ShellStep step;
        step.GivesUp = !way.Ready || std::max(int64(way.BusyMs), run(way.ToWaitYd)) + run(way.OutYd) > int64(way.RemainingMs);
        int64 const leaveInMs = int64(way.RemainingMs) - paced(way.OutYd) - int64(config.SideSpareMs);
        int64 const coversInMs = int64(way.RemainingMs) + paced(way.OutsideYd) - int64(way.ShellMs);
        step.PressInMs = uint32(std::max<int64>(std::min(leaveInMs, coversInMs), 0));
        return step;
    }

    std::pair<float, float> ShellWait(float wholeX, float wholeY, float wholeYd, float standX, float standY, Config const& config)
    {
        float const apart = BotHypot(standX - wholeX, standY - wholeY);
        float const share = apart > 0.0f ? std::min(std::max(wholeYd - config.ShellWaitInsetYd, 0.0f) / apart, 1.0f) : 0.0f;
        return { wholeX + (standX - wholeX) * share, wholeY + (standY - wholeY) * share };
    }

    bool KeptOut(Cast const& cast, Snapshot const& snapshot, Config const& config)
    {
        std::optional<SideStand> const stand = SideStandOf(cast, snapshot, config);
        if (!stand || cast.RuleSoakers > 1)
            return stand.has_value();
        // A member under way has part of its immunity behind it: it is asked to hold only as it sets out.
        return stand->OutsideYd > std::max(config.SideOutsideYd, config.SideOutsideTankYd)
            && std::none_of(snapshot.Members.begin(), snapshot.Members.end(), [&](Member const& member)
                { return member.Party == cast.Party && member.Bot && member.Alive && member.SideShell; });
    }

    void Lane::Sweep(Snapshot const& snapshot, Config const& config)
    {
        uint32 const now = snapshot.NowMs;
        std::vector<uint64> ids;
        for (Order const& order : Orders())
            if (IsOpen(order.State))
                ids.push_back(order.Id);
        for (uint64 const id : ids)
        {
            Order* const order = Find(id);
            Tracked const* const cast = FindTracked(order->Soak.Caster, order->Soak.CastId);
            Member const* const member = snapshot.FindMember(order->Bot);
            if (!member || !member->Alive)
            {
                if (IsUnfired(order->State))
                    _board.SetState(*order, OrderState::Refused, Reason::Dead, now);
                else
                    _board.SetState(*order, OrderState::Missed, Reason::Dead, now);
                continue;
            }
            Cast const* const current = snapshot.FindCast(order->Soak.Caster, order->Soak.CastId);
            // Kept out of it, or told to go there before the whole party's circle counted: the way there waits in that one.
            if (std::optional<SideStand> const stand = current ? SideStandOf(*current, snapshot, config) : std::nullopt;
                stand && (KeptOut(*current, snapshot, config)
                    || (stand->OutsideYd > 0.0f && !order->Soak.Side && current->RemainingMs > int32(SideWalkMs(*member, *stand, config)))))
            {
                _board.SetState(*order, OrderState::Cancelled, Reason::NeedGone, now);
                continue;
            }
            if (!current)
            {
                // The cast is no longer being cast and its hit was not reported: it stopped before its end, or it ended
                // and nothing reported the hit.
                uint32 const landMs = cast ? cast->LandMs : order->Soak.LandMs;
                if (Diff(landMs, now) > 300)
                    _board.SetState(*order, OrderState::Cancelled, Reason::CastEnded, now);
                // A soaker beside the whole party's circle goes back at once.
                else if (Diff(now, landMs) > int64(order->Soak.Side ? config.SideOutcomeMs : config.OutcomeMs))
                    _board.SetState(*order, OrderState::Expired, Reason::NoOutcome, now);
                continue;
            }
            // The schedule moves with what the caster does before it.
            if (current->Projected)
                order->Soak.LandMs = now + uint32(std::max(current->RemainingMs, 0));
            if (order->State == OrderState::Issued && Diff(now, order->IssuedMs) > int64(config.AckTimeoutMs))
                _board.SetState(*order, OrderState::Refused, Reason::Unknown, now);
        }

        // Of two members asked for a circle of one the first there keeps it.
        std::vector<uint64> spare;
        for (Order const& order : Orders())
            if (IsUnfired(order.State))
                for (Order const& other : Orders())
                    if (other.Id != order.Id && other.Soak.Caster == order.Soak.Caster && other.Soak.CastId == order.Soak.CastId
                        && other.State == OrderState::Fired && (order.Soak.Second || other.Soak.Second))
                    {
                        spare.push_back(order.Id);
                        break;
                    }
        for (uint64 const id : spare)
            if (Order* const order = Find(id))
                _board.SetState(*order, OrderState::Cancelled, Reason::Covered, now);

        // A human who walked into a circle after its plan is a hit the plan counts on: the bots still walking in beyond the
        // planned hits stand down (covered), the farthest first. A member already in the circle keeps its spot.
        for (Cast const& cast : snapshot.Casts)
        {
            Tracked const* const tracked = FindTracked(cast.Caster, cast.CastId);
            if (!tracked || !tracked->Planned || tracked->Resolved)
                continue;
            auto const distance = [&cast](Member const& member) { return BotHypot(member.X - cast.X, member.Y - cast.Y); };
            uint32 humans = 0;
            uint32 present = 0;
            for (Member const& member : snapshot.Members)
            {
                if (member.Party != cast.Party || !member.Alive)
                    continue;
                bool const marked = !cast.AtCaster && member.Guid == cast.Marked;
                bool const inside = marked || distance(member) <= cast.Radius;
                if (inside && !member.Bot)
                {
                    ++humans;
                    ++present;
                }
                else if (inside && member.Tank && !marked)
                    ++present;
            }
            if (!humans)
                continue;
            uint32 open = 0;
            std::vector<std::pair<float, uint64>> walking;
            for (Order const& order : Orders())
            {
                if (order.Soak.Caster != cast.Caster || order.Soak.CastId != cast.CastId || !IsOpen(order.State))
                    continue;
                Member const* const member = snapshot.FindMember(order.Bot);
                // A tank in the circle is counted as present already.
                if (member && member->Tank && distance(*member) <= cast.Radius && !order.Soak.Marked)
                    continue;
                ++open;
                if (!order.Soak.Marked && IsUnfired(order.State) && member && distance(*member) > cast.Radius)
                    walking.emplace_back(distance(*member), order.Id);
            }
            if (open + present <= tracked->Planned)
                continue;
            std::sort(walking.begin(), walking.end(), [](auto const& a, auto const& b) { return a.first > b.first; });
            uint32 const extra = std::min<uint32>(open + present - tracked->Planned, uint32(walking.size()));
            for (uint32 i = 0; i < extra; ++i)
                if (Order* const order = Find(walking[i].second))
                    _board.SetState(*order, OrderState::Cancelled, Reason::Covered, now);
        }

        std::erase_if(_state.Casts, [&](Tracked const& cast)
        {
            uint32 const end = cast.Resolved ? cast.ResolvedMs : cast.LandMs + config.OutcomeMs;
            return Diff(now, end) > int64(config.KeepMs);
        });
        _board.EraseIf([&](Order const& order)
        {
            return order.Kind == OrderKind::Soak && !IsOpen(order.State) && Diff(now, order.StateMs) > int64(config.KeepMs);
        });
    }

    void Lane::Commit(Snapshot const& snapshot, std::vector<Order> orders)
    {
        _state.Parties = snapshot.Parties;
        for (Cast const& cast : snapshot.Casts)
        {
            if (Tracked* const known = FindTracked(cast.Caster, cast.CastId))
            {
                if (cast.Projected)
                    known->LandMs = snapshot.NowMs + uint32(std::max(cast.RemainingMs, 0));
                continue;
            }
            Tracked tracked;
            tracked.Party = cast.Party;
            tracked.Caster = cast.Caster;
            tracked.CastId = cast.CastId;
            tracked.Spell = cast.Spell;
            tracked.LandMs = snapshot.NowMs + uint32(std::max(cast.RemainingMs, 0));
            _state.Casts.push_back(tracked);
        }
        for (Order& order : orders)
        {
            if (Tracked* const tracked = FindTracked(order.Soak.Caster, order.Soak.CastId))
                tracked->Planned = order.Soak.Planned;
            for (Order& other : _board.Of(OrderKind::Soak))
                if (other.Bot == order.Bot && IsOpen(other.State) && other.Soak.CastId != order.Soak.CastId)
                    _board.SetState(other, OrderState::Cancelled, Reason::OtherOrder, snapshot.NowMs);
            _board.Issue(std::move(order), snapshot.NowMs);
        }
    }

    // ---- the planner -------------------------------------------------------------------------------------------------

    namespace
    {
        float DistanceTo(Member const& member, Cast const& cast)
        {
            return BotHypot(member.X - cast.X, member.Y - cast.Y);
        }

        /// How well \a member reaches the circle of \a cast before it lands: 0 = not at all, 1 = only at its full run speed
        /// (or, in a cast's first plan, within `MaxWalkYd`), 2 = at `TravelSlack` of its run speed, with time to spare.
        /// A healer is never walked beyond `MaxWalkYd`, but into a circle for the whole party.
        int ReachTier(Member const& member, Cast const& cast, float distance, Config const& config, bool replacement, bool whole = false)
        {
            if (distance <= cast.Radius)
                return 2;
            if (!member.CanMove)
                return 0;
            // What waits outside the whole party's circle hits as long as the member is out of it.
            if (whole && cast.Standing)
                return 1;
            float const runSeconds = float(std::max<int32>(cast.RemainingMs - int32(config.ReactionMs), 0)) / 1000.0f;
            float const reach = member.RunSpeed * runSeconds;
            bool const runReaches = distance <= cast.Radius + reach;
            if (member.Healer && !whole && distance > config.MaxWalkYd)
                return 0;
            if (distance <= cast.Radius + reach * TravelSlack)
                return 2;
            if (runReaches)
                return 1;
            // Nobody else takes a member's place in the whole party's circle: it comes late rather than not at all.
            return whole || (!replacement && distance <= config.MaxWalkYd) ? 1 : 0;
        }

        Order MakeOrder(Member const& member, Cast const& cast, uint32 planned, uint8 rank, bool marked, float distance, uint32 now)
        {
            Order order;
            order.Kind = OrderKind::Soak;
            order.Bot = member.Guid;
            order.BotName = member.Name;
            order.Party = cast.Party;
            order.Target = cast.AtCaster ? cast.Caster : cast.Marked;
            order.TargetEntry = cast.CasterEntry;
            order.Spell = cast.Spell;
            order.Soak.Caster = cast.Caster;
            order.Soak.CastId = cast.CastId;
            order.Soak.X = cast.X;
            order.Soak.Y = cast.Y;
            order.Soak.Radius = cast.Radius;
            order.Soak.LandMs = now + uint32(std::max(cast.RemainingMs, 0));
            order.Soak.Rank = rank;
            order.Soak.Planned = uint8(std::min<uint32>(planned, 255));
            order.Soak.Marked = marked;
            order.Soak.DistanceYd = distance;
            return order;
        }
    }

    /// The stacks of \a aura \a member carries after a touch in \a touchMs over the square of its health, 0 while an immunity keeps it off.
    static float StackCost(Member const& member, uint32 aura, uint32 touchMs)
    {
        if (Refuses(member, touchMs))
            return 0.0f;
        float const health = std::max(member.HealthPct / 100.0f, 0.1f);
        return float(member.StacksOf(aura) + 1) / (health * health);
    }

    float TouchCost(Member const& member, uint32 aura, float distance, Config const& config)
    {
        return StackCost(member, aura, uint32(distance / std::max(member.RunSpeed, 1.0f) * 1000.0f)) + distance * config.WalkCost
            + (member.Tank || member.Healer ? 0.0f : config.DamageDealerCost);
    }

    float AwaySec(Member const& member, Cast const& cast)
    {
        if (member.WorkYd < 0.0f)
            return 0.0f;
        float const walk = std::max(BotHypot(member.X - cast.X, member.Y - cast.Y) - cast.Radius, 0.0f);
        float const outThere = std::max(BotHypot(cast.X - member.WorkX, cast.Y - member.WorkY) - cast.Radius - member.WorkYd, 0.0f);
        float const outNow = std::max(BotHypot(member.X - member.WorkX, member.Y - member.WorkY) - member.WorkYd, 0.0f);
        // Out of its reach already, it would have had to walk back there anyway.
        float const yards = (member.WorkStands ? walk : std::min(walk, outNow + outThere)) + outThere - outNow;
        return std::max(yards, 0.0f) / std::max(member.RunSpeed, 1.0f);
    }

    float AwayCostOf(Member const& member, Cast const& cast, Config const& config)
    {
        return AwaySec(member, cast) * (member.Tank ? (member.BossCasts ? config.AwayTankFreeCost : config.AwayTankCost) : member.Healer ? config.AwayHealerCost
            : member.WorkStands ? config.AwayRangedCost : config.AwayCost);
    }

    float TouchCost(Member const& member, Cast const& cast, Config const& config)
    {
        if (member.WorkYd < 0.0f)
            return TouchCost(member, cast.PreferLowAura, BotHypot(member.X - cast.X, member.Y - cast.Y), config);
        return StackCost(member, cast.PreferLowAura, WalkMs(member, cast)) + AwayCostOf(member, cast, config);
    }

    /// The course of a member's health is reckoned in steps of this length: a strike of one moment takes one.
    static constexpr uint32 StepMs = 250;

    std::vector<float> LowestAtHits(Member const& member, uint32 aura, std::optional<uint32> touchMs)
    {
        std::vector<float> out(member.Hits.size(), member.HealthPct);
        TouchAura const* const touch = member.TouchOf(aura);
        float const tickPerMs = touch && touch->PeriodMs ? touch->TickPct / float(touch->PeriodMs) : 0.0f;
        uint32 const stacks = touch ? touch->Stacks : 0;
        uint32 const leftMs = touch ? touch->LeftMs : 0;
        uint32 const durationMs = touch ? touch->DurationMs : 0;
        uint32 endMs = 0;
        for (PartyHit const& hit : member.Hits)
            endMs = std::max(endMs, hit.InMs + std::max(hit.SpanMs, StepMs));
        std::vector<bool> landed(member.Hits.size(), false);
        float health = member.HealthPct;
        for (uint32 ms = 0; ms < endMs; ms += StepMs)
        {
            uint32 ticking = ms < leftMs ? stacks : 0;
            if (touchMs && ms >= *touchMs)
                ticking = ms < *touchMs + durationMs ? (leftMs > *touchMs ? stacks : 0) + 1 : 0;
            float perMs = member.HealPctPerSec / 1000.0f - tickPerMs * float(ticking);
            auto const lands = [&](PartyHit const& hit) { return ms >= hit.InMs && ms < hit.InMs + std::max(hit.SpanMs, StepMs); };
            for (PartyHit const& hit : member.Hits)
                if (lands(hit))
                    perMs -= hit.LossPct / float(std::max(hit.SpanMs, StepMs));
            if (touch && touch->InitialTick && !stacks && touchMs && ms >= *touchMs && ms < *touchMs + StepMs)
                perMs -= touch->TickPct / float(StepMs);
            health = std::min(100.0f, health + perMs * float(StepMs));
            for (std::size_t i = 0; i < member.Hits.size(); ++i)
                if (lands(member.Hits[i]))
                {
                    // Healing comes and ticks take in steps: a strike of one moment may land right after a tick.
                    float const tick = !member.Hits[i].SpanMs && touch ? touch->TickPct * float(ticking) : 0.0f;
                    float const left = health - tick;
                    out[i] = landed[i] ? std::min(out[i], left) : left;
                    landed[i] = true;
                }
        }
        return out;
    }

    float LowestAtHit(Member const& member, uint32 aura, std::optional<uint32> touchMs)
    {
        std::vector<float> const lowest = LowestAtHits(member, aura, touchMs);
        return lowest.empty() ? member.HealthPct : *std::min_element(lowest.begin(), lowest.end());
    }

    /// What the health lost between two courses of the same hits weighs.
    static float RiskBetween(std::vector<float> const& with, std::vector<float> const& without, Config const& config)
    {
        float risk = 0.0f;
        for (std::size_t i = 0; i < with.size(); ++i)
        {
            // One that dies of the hit with it alone loses all it has.
            float const lostPct = with[i] <= 0.0f && without[i] > 0.0f ? 100.0f : std::max(without[i] - with[i], 0.0f);
            risk += config.RiskCost * lostPct / std::max(with[i], config.RiskFloorPct);
        }
        return risk;
    }

    float TouchRisk(Member const& member, uint32 aura, uint32 touchMs, Config const& config)
    {
        TouchAura const* const touch = member.TouchOf(aura);
        if (!touch || touch->TickPct <= 0.0f || member.Hits.empty() || Refuses(member, touchMs))
            return 0.0f;
        return RiskBetween(LowestAtHits(member, aura, touchMs), LowestAtHits(member, aura, std::nullopt), config);
    }

    float CarryRisk(Member const& member, uint32 aura, Config const& config)
    {
        TouchAura const* const touch = member.TouchOf(aura);
        if (!touch || !touch->Stacks || touch->TickPct <= 0.0f || member.Hits.empty())
            return 0.0f;
        Member clean = member;
        clean.Touches.clear();
        return RiskBetween(LowestAtHits(member, aura, std::nullopt), LowestAtHits(clean, aura, std::nullopt), config);
    }

    uint32 BestTouchMs(Member const& member, Cast const& cast, Config const& config, float& risk)
    {
        uint32 best = WalkMs(member, cast);
        risk = TouchRisk(member, cast.PreferLowAura, best, config);
        for (PartyHit const& hit : member.Hits)
        {
            uint32 const overMs = hit.InMs + std::max(hit.SpanMs, StepMs);
            if (overMs <= best || int64(overMs) + int64(config.ReactionMs + config.LateMs) > int64(cast.RemainingMs))
                continue;
            if (float const later = TouchRisk(member, cast.PreferLowAura, overMs, config); later < risk)
            {
                best = overMs;
                risk = later;
            }
        }
        return best;
    }

    uint32 CuresBetween(std::vector<Cure> const& cures, uint32 fromMs, uint32 untilMs)
    {
        uint32 uses = 0;
        for (Cure const& cure : cures)
            if (uint32 const first = std::max(cure.ReadyInMs, fromMs); first <= untilMs)
                uses += 1 + (cure.RecoveryMs ? (untilMs - first) / cure.RecoveryMs : 0);
        return uses;
    }

    float WayYd(Member const& member, Cast const& cast)
    {
        float const straightYd = BotHypot(member.X - cast.X, member.Y - cast.Y);
        auto const way = std::find_if(cast.Ways.begin(), cast.Ways.end(), [&member](auto const& entry) { return entry.first == member.Guid; });
        return way == cast.Ways.end() || straightYd <= cast.Radius ? straightYd : std::max(straightYd, way->second);
    }

    bool SecondGoes(int32 remainingMs, uint32 firstWalkMs, uint32 nextWalkMs, Config const& config)
    {
        int64 const nextMs = int64(config.ReactionMs) + nextWalkMs;
        return remainingMs < int64(firstWalkMs) + config.SecondSpareMs && remainingMs >= nextMs && remainingMs < nextMs + config.SecondLastCallMs;
    }

    uint32 WalkMs(Member const& member, Cast const& cast)
    {
        float const yards = std::max(WayYd(member, cast) - cast.Radius, 0.0f);
        return uint32(yards / std::max(member.RunSpeed, 1.0f) * 1000.0f);
    }

    bool BurstHolds(Cast const& cast, std::vector<Cast const*> const& circles, std::vector<Member> const& members, Config const& config)
    {
        if (!cast.BurstMs)
            return false;
        uint32 takers = 0;
        uint32 walkMs = 0;
        for (Member const& member : members)
            if (member.Party == cast.Party && member.Alive && member.Bot && !member.Tank)
                if (uint32 const own = WalkMs(member, cast); !takers++ || own < walkMs)
                    walkMs = own;
        if (!takers)
            return false;
        uint32 const before = uint32(std::count_if(circles.begin(), circles.end(), [&cast](Cast const* other)
        {
            return other->RemainingMs != cast.RemainingMs ? other->RemainingMs < cast.RemainingMs : other->Caster < cast.Caster;
        }));
        return int64(cast.BurstMs) + int64(float(walkMs) / TravelSlack) + int64(before / takers) * int64(config.BurstTurnMs)
            + int64(config.ReactionMs + config.LateMs) <= int64(cast.RemainingMs);
    }

    std::vector<TankStep> TankCircles(Member const& tank, Cast const* walkingTo, std::vector<Cast const*> casts, Config const& config,
        std::function<uint32(std::vector<TankStep> const&)> const& lostWith)
    {
        float const speed = std::max(tank.RunSpeed * config.TankSoakPace, 0.1f);
        // The way that begins with \a first (null: with the nearest) and goes on to the nearest each time. \a runs: to the first at its full run speed.
        auto const wayFrom = [&](Cast const* first, bool runs = false)
        {
            std::vector<TankStep> out;
            std::vector<Cast const*> left = casts;
            float x = tank.X, y = tank.Y, ms = 0.0f;
            auto const walkMs = [&](Cast const& cast)
            {
                return std::max(BotHypot(cast.X - x, cast.Y - y) - cast.Radius, 0.0f) / speed * 1000.0f;
            };
            auto const go = [&](Cast const& cast, float arrive)
            {
                ms = arrive;
                x = cast.X;
                y = cast.Y;
            };
            if (walkingTo)
                go(*walkingTo, walkMs(*walkingTo));
            uint32 stacks = walkingTo ? 1 : 0;
            while (!left.empty())
            {
                Cast const* next = nullptr;
                float nextMs = 0.0f;
                for (Cast const* const cast : left)
                {
                    float const walk = walkMs(*cast) * (first && runs ? std::min(config.TankSoakPace, 1.0f) : 1.0f);
                    if ((first && cast != first) || ms + float(config.TankSoakTurnMs) + walk + float(config.TankSoakSpareMs) > float(cast->RemainingMs)
                        || tank.StacksOf(cast->PreferLowAura) + stacks >= config.TankSoakStacks)
                        continue;
                    if (!next || walk < nextMs || (walk == nextMs && cast->Caster < next->Caster))
                    {
                        next = cast;
                        nextMs = walk;
                    }
                }
                if (!next)
                    break;
                first = nullptr;
                go(*next, ms + float(config.TankSoakTurnMs) + nextMs);
                out.push_back({ next, uint32(ms) });
                ++stacks;
                std::erase(left, next);
            }
            return out;
        };
        std::vector<TankStep> best = wayFrom(nullptr);
        // What a way is worth: the fewest circles left that nobody else reaches, then the most taken, then those that end sooner, so that what is
        // left stands longer for a member that is free again by then.
        auto const worth = [&](std::vector<TankStep> const& way)
        {
            int64 leftMs = 0;
            for (TankStep const& step : way)
                leftMs += step.Circle->RemainingMs;
            return std::make_tuple(lostWith ? lostWith(way) : 0u, casts.size() - way.size(), leftMs);
        };
        for (Cast const* const first : casts)
        {
            if (best.size() == casts.size())
                break;
            if (std::vector<TankStep> way = wayFrom(first); !way.empty() && worth(way) < worth(best))
                best = std::move(way);
            // One it reaches at a run only is worth it when it would be left else.
            if (std::vector<TankStep> way = wayFrom(first, true); lostWith && !way.empty() && lostWith(way) < lostWith(best))
                best = std::move(way);
        }
        return best;
    }

    bool TankKeeps(TankStep const& step, Member const* other, Config const& config)
    {
        return !other || int64(step.ArriveMs) + int64(WalkMs(*other, *step.Circle)) + int64(config.ReactionMs) <= int64(step.Circle->RemainingMs);
    }

    std::vector<Order> PlanSoaks(Snapshot const& snapshot, Lane const& lane, Config const& config, std::vector<Gathering>* gathering,
        std::vector<Unasked>* unasked)
    {
        std::vector<Order> out;
        auto const leave = [unasked](Cast const& cast, std::string why)
        {
            if (unasked && cast.Standing && cast.RuleSoakers == 1)
                unasked->push_back({ cast.Caster, cast.CastId, std::move(why) });
        };
        uint32 const now = snapshot.NowMs;
        // A member holds one soak at a time: an open order on an earlier cast, or one given in this plan, keeps it.
        std::vector<ObjectGuid> busy;
        for (Order const& order : lane.Orders())
            if (IsOpen(order.State))
                busy.push_back(order.Bot);

        std::vector<Cast const*> casts;
        for (Cast const& cast : snapshot.Casts)
            casts.push_back(&cast);
        // Circles that overlap in time are planned in the order they land.
        std::sort(casts.begin(), casts.end(), [](Cast const* a, Cast const* b)
        {
            return a->RemainingMs != b->RemainingMs ? a->RemainingMs < b->RemainingMs : a->Caster < b->Caster;
        });

        // A small party's touch circles: the tank's way through them. The first is its next order, the rest wait for it a moment.
        auto const smallTouch = [&](Cast const& cast)
        {
            return cast.AtCaster && cast.PreferLowAura && uint32(std::count_if(snapshot.Members.begin(), snapshot.Members.end(),
                [&cast](Member const& member) { return member.Party == cast.Party; })) <= config.TankSoakMembers;
        };
        auto const underImpact = [&config](Cast const& cast) { return cast.UnderImpact && cast.RemainingMs > int32(config.ImpactHoldMs); };
        std::map<ObjectGuid, bool> held;
        for (Cast const* const cast : casts)
        {
            if (!cast->BurstMs || !smallTouch(*cast))
                continue;
            std::vector<Cast const*> circles;
            for (Cast const* const other : casts)
            {
                auto orders = lane.Orders();
                if (other->Party == cast->Party && smallTouch(*other) && std::none_of(orders.begin(), orders.end(), [other](Order const& order)
                    { return IsOpen(order.State) && order.Soak.Caster == other->Caster && order.Soak.CastId == other->CastId; }))
                    circles.push_back(other);
            }
            held[cast->Caster] = BurstHolds(*cast, circles, snapshot.Members, config);
        }
        auto const burstHolds = [&held](Cast const& cast)
        {
            auto const found = held.find(cast.Caster);
            return found != held.end() && found->second;
        };
        // A circle that keeps the tank from its boss longer than the touch costs another free member with time to spare is that member's.
        auto const dearer = [&](Member const& tank, Cast const& cast)
        {
            float const own = AwayCostOf(tank, cast, config);
            return own > 0.0f && std::any_of(snapshot.Members.begin(), snapshot.Members.end(), [&](Member const& member)
            {
                if (member.Tank || !member.Bot || !member.Alive || member.Party != cast.Party || member.WorkYd < 0.0f
                    || std::find(busy.begin(), busy.end(), member.Guid) != busy.end() || burstHolds(cast)
                    || ReachTier(member, cast, DistanceTo(member, cast), config, false) < 2)
                    return false;
                float risk = 0.0f;
                BestTouchMs(member, cast, config, risk);
                return TouchCost(member, cast, config) + risk < own;
            });
        };
        std::vector<std::pair<TankStep, Member const*>> tankNext;
        std::vector<std::pair<TankStep, Member const*>> tankLater;
        for (Member const& tank : snapshot.Members)
        {
            if (!tank.Tank || !tank.Bot || !tank.Alive || !tank.CanMove || (tank.HealthPct < config.TankSoakHealthPct && !Refuses(tank, 0)))
                continue;
            Order const* const held = lane.OpenOrderOf(tank.Guid);
            Cast const* const walkingTo = held ? snapshot.FindCast(held->Soak.Caster, held->Soak.CastId) : nullptr;
            std::vector<Cast const*> free;
            for (Cast const* const cast : casts)
            {
                if (cast->Party != tank.Party || !smallTouch(*cast) || underImpact(*cast))
                    continue;
                auto orders = lane.Orders();
                bool const taken = std::any_of(orders.begin(), orders.end(), [&](Order const& order)
                {
                    return order.Soak.Caster == cast->Caster && order.Soak.CastId == cast->CastId && (IsOpen(order.State) || order.Bot == tank.Guid);
                });
                // What keeps the aura off it stands for seconds: it goes to every circle it reaches in them.
                if (!taken && (Refuses(tank, WalkMs(tank, *cast)) || !dearer(tank, *cast)))
                    free.push_back(cast);
            }
            // The circles the others do not reach either: each goes on from where it stands, or from the circle it is on its way to, and takes
            // those the way leaves one after another, the one that ends soonest first.
            struct Free { Member Who; int64 Ms; };
            std::vector<Free> others;
            for (Member const& member : snapshot.Members)
            {
                if (member.Tank || !member.Bot || !member.Alive || !member.CanMove || member.Party != tank.Party)
                    continue;
                Free one{ member, 0 };
                Order const* const order = lane.OpenOrderOf(member.Guid);
                if (Cast const* const first = order ? snapshot.FindCast(order->Soak.Caster, order->Soak.CastId) : nullptr)
                {
                    one.Ms = WalkMs(member, *first);
                    one.Who.X = first->X;
                    one.Who.Y = first->Y;
                }
                others.push_back(std::move(one));
            }
            std::vector<Cast const*> open;
            for (Cast const* const cast : casts)
            {
                auto orders = lane.Orders();
                if (cast->Party == tank.Party && smallTouch(*cast) && std::none_of(orders.begin(), orders.end(), [cast](Order const& order)
                    { return IsOpen(order.State) && order.Soak.Caster == cast->Caster && order.Soak.CastId == cast->CastId; }))
                    open.push_back(cast);
            }
            auto const lostWith = [&](std::vector<TankStep> const& steps)
            {
                std::vector<Free> free = others;
                uint32 lost = 0;
                for (Cast const* const cast : open)
                {
                    if (std::any_of(steps.begin(), steps.end(), [cast](TankStep const& step) { return step.Circle == cast; }))
                        continue;
                    Free* soonest = nullptr;
                    int64 soonestMs = 0;
                    for (Free& one : free)
                    {
                        int64 const there = one.Ms + config.ReactionMs + WalkMs(one.Who, *cast);
                        if (there <= int64(cast->RemainingMs) && !(one.Who.Healer && DistanceTo(one.Who, *cast) > config.MaxWalkYd) && (!soonest || there < soonestMs))
                        {
                            soonest = &one;
                            soonestMs = there;
                        }
                    }
                    if (!soonest)
                    {
                        ++lost;
                        continue;
                    }
                    soonest->Ms = soonestMs;
                    soonest->Who.X = cast->X;
                    soonest->Who.Y = cast->Y;
                }
                return lost;
            };
            std::vector<TankStep> const way = TankCircles(tank, walkingTo, std::move(free), config, lostWith);
            Cast const* const last = way.empty() ? walkingTo : way.back().Circle;
            if (gathering && last && smallTouch(*last))
                gathering->push_back({ tank.Guid, last->PreferLowAura, now + (way.empty() ? WalkMs(tank, *last) : way.back().ArriveMs),
                    now + (walkingTo && smallTouch(*walkingTo) ? WalkMs(tank, *walkingTo) : way.front().ArriveMs) });
            for (TankStep const& step : way)
            {
                if (!held && std::none_of(tankNext.begin(), tankNext.end(), [&](auto const& next) { return next.second == &tank; }))
                    tankNext.emplace_back(step, &tank);
                else
                    tankLater.emplace_back(step, &tank);
            }
        }

        if (gathering)
            for (Member const& member : snapshot.Members)
                if (Order const* const held = lane.OpenOrderOf(member.Guid); held && member.Alive
                    && std::none_of(gathering->begin(), gathering->end(), [&](Gathering const& entry) { return entry.Bot == member.Guid; }))
                    if (Cast const* const cast = snapshot.FindCast(held->Soak.Caster, held->Soak.CastId); cast && smallTouch(*cast))
                        gathering->push_back({ member.Guid, cast->PreferLowAura, now + WalkMs(member, *cast), now + WalkMs(member, *cast) });

        // Whether the party has a cure left for \a member, touching \a cast at \a touchMs, before the hit that follows: one for it beside each other
        // member that carries the aura or is on its way to a circle, the tank only while the aura costs it much there.
        auto const cured = [&](Member const& member, Cast const& cast, uint32 touchMs)
        {
            auto const hit = std::find_if(member.Hits.begin(), member.Hits.end(), [&](PartyHit const& coming) { return coming.InMs > touchMs + config.CureLeadMs; });
            if (member.Tank || cast.Cures.empty() || hit == member.Hits.end())
                return false;
            uint32 bearers = 1;
            for (Member const& other : snapshot.Members)
            {
                if (other.Guid == member.Guid || other.Party != cast.Party || !other.Alive)
                    continue;
                TouchAura const* const touch = other.TouchOf(cast.PreferLowAura);
                bool const carries = touch && touch->Stacks && touch->LeftMs > hit->InMs;
                Order const* const held = lane.OpenOrderOf(other.Guid);
                Cast const* const first = held ? snapshot.FindCast(held->Soak.Caster, held->Soak.CastId) : nullptr;
                bool const goes = (first && smallTouch(*first)) || std::any_of(out.begin(), out.end(), [&](Order const& order)
                {
                    Cast const* const next = order.Bot == other.Guid ? snapshot.FindCast(order.Soak.Caster, order.Soak.CastId) : nullptr;
                    return next && smallTouch(*next);
                });
                if (other.Tank ? carries && CarryRisk(other, cast.PreferLowAura, config) >= 1.0f : carries || goes)
                    ++bearers;
            }
            // A cure goes to the bearer nearest to death, not to the one it was counted for: who dies of a hit with the aura still on needs one to spare.
            if (LowestAtHit(member, cast.PreferLowAura, touchMs) <= 0.0f)
                ++bearers;
            return CuresBetween(cast.Cures, touchMs, hit->InMs - config.CureLeadMs) >= bearers;
        };

        for (Cast const* const castPtr : casts)
        {
            Cast const& cast = *castPtr;
            if (std::find(snapshot.Parties.begin(), snapshot.Parties.end(), cast.Party) == snapshot.Parties.end())
                continue;
            bool const known = lane.Tracks(cast.Caster, cast.CastId);
            bool resolved = false;
            for (Tracked const& tracked : lane.Casts())
                if (tracked.Caster == cast.Caster && tracked.CastId == cast.CastId && tracked.Resolved)
                    resolved = true;
            if (resolved)
                continue;
            if (KeptOut(cast, snapshot, config))
            {
                leave(cast, "far");
                continue;
            }

            uint32 alive = 0;
            for (Member const& member : snapshot.Members)
                if (member.Party == cast.Party && member.Alive)
                    ++alive;
            bool const whole = WholeParty(cast, alive);
            uint32 const planned = whole ? alive : HitsFor(cast, alive, config);

            // The orders this cast holds: open ones count toward the plan; failed ones are replaced once each and keep
            // their bot out of it.
            uint32 open = 0;
            uint32 openSoakers = 0;
            std::vector<ObjectGuid> failedBots;
            std::vector<Order const*> toReplace;
            for (Order const& order : lane.Orders())
            {
                if (order.Soak.Caster != cast.Caster || order.Soak.CastId != cast.CastId)
                    continue;
                if (IsOpen(order.State))
                {
                    ++open;
                    if (!order.Soak.Marked)
                        ++openSoakers;
                }
                // A member taken off the circle for another one, or while its way there waits, comes back to it.
                else if (order.State != OrderState::Cancelled || (order.Why != Reason::OtherOrder && order.Why != Reason::NeedGone))
                {
                    failedBots.push_back(order.Bot);
                    if (IsFailed(order.State) && !order.Soak.Marked)
                    {
                        bool replaced = false;
                        for (Order const& other : lane.Orders())
                            if (other.Replaces == order.Id)
                                replaced = true;
                        if (!replaced)
                            toReplace.push_back(&order);
                    }
                }
            }

            bool const fromDealers = KeptFromDealers(cast, uint32(std::count_if(snapshot.Members.begin(), snapshot.Members.end(),
                [&cast](Member const& member) { return member.Party == cast.Party; })), config);
            // Who takes such a circle, the smallest first: the healer and the tank in turn, then the damage dealers.
            auto const turnOf = [&](Member const& member)
            {
                if (!fromDealers)
                    return 0;
                if ((!member.Healer && !member.Tank) || member.HealthPct < (member.Tank ? config.TankSoakHealthPct : config.SideHealthPct))
                    return 4;
                auto orders = lane.Orders();
                bool const had = std::any_of(orders.begin(), orders.end(), [&](Order const& order)
                {
                    return order.Bot == member.Guid && order.Spell == cast.Spell && order.Soak.CastId != cast.CastId
                        && (IsOpen(order.State) || (order.State == OrderState::Landed && Diff(now, order.Soak.LandMs) < int64(config.SoakTurnMs)));
                });
                return (had ? 2 : 0) + (member.Tank ? 1 : 0);
            };

            // A one-soaker circle beside the whole party's: one member leaves that one for it as late as its walk allows.
            if (std::optional<SideStand> const stand = SideStandOf(cast, snapshot, config))
            {
                if (open || std::any_of(snapshot.Members.begin(), snapshot.Members.end(), [&cast](Member const& member)
                    { return member.Party == cast.Party && member.Alive && !member.Bot && DistanceTo(member, cast) <= cast.Radius; }))
                    continue;
                Member const* best = nullptr;
                std::string kept;
                float const farYd = std::max(config.SideOutsideYd, config.SideOutsideTankYd);
                auto const rank = [&](Member const& member)
                {
                    return std::make_tuple(member.Healer, (fromDealers || stand->OutsideYd > 0.0f) && !member.Tank, SideWalkMs(member, *stand, config), member.Guid);
                };
                for (Member const& member : snapshot.Members)
                {
                    if (member.Party != cast.Party || !member.Bot || !member.Alive)
                        continue;
                    // A member on its way to another one-soaker circle keeps it.
                    Order const* const held = lane.OpenOrderOf(member.Guid);
                    char const* const why = !member.CanMove ? "held"
                        : stand->OutsideYd > 0.0f && member.HealthPct < (member.Tank ? config.TankSoakHealthPct : config.SideHealthPct) ? "health"
                        : stand->OutsideYd > (member.Tank ? config.SideOutsideTankYd : config.SideOutsideYd)
                            && (stand->OutsideYd <= farYd || !Shielded(member, *stand, config)) ? "outside"
                        : int64(SideWalkMs(member, *stand, config)) > int64(cast.RemainingMs) + config.SideSpareMs ? "walk"
                        : std::find(failedBots.begin(), failedBots.end(), member.Guid) != failedBots.end() ? "failed"
                        : (held && held->Soak.Planned <= 1)
                            || std::any_of(out.begin(), out.end(), [&](Order const& order) { return order.Bot == member.Guid && order.Soak.Side; }) ? "other_circle"
                        : nullptr;
                    if (why)
                    {
                        kept += (kept.empty() ? "" : ", ") + member.Name + " " + why;
                        continue;
                    }
                    if (!best || rank(member) < rank(*best))
                        best = &member;
                }
                uint32 const leadMs = stand->OutsideYd > farYd ? config.ShellLeadMs : 0;
                if (!best || (stand->OutsideYd > 0.0f && cast.RemainingMs > int32(SideWalkMs(*best, *stand, config) + leadMs)))
                {
                    leave(cast, best ? "waits" : "nobody: " + kept);
                    continue;
                }
                Order order = MakeOrder(*best, cast, planned, 1, false, DistanceTo(*best, cast), now);
                order.Soak.Side = true;
                order.Soak.X = stand->X;
                order.Soak.Y = stand->Y;
                order.Soak.OutsideYd = stand->OutsideYd;
                order.Soak.WholeX = stand->WholeX;
                order.Soak.WholeY = stand->WholeY;
                order.Soak.WholeYd = stand->WholeYd;
                if (stand->OutsideYd > farYd)
                    order.Soak.Shell = best->SideShell;
                if (!toReplace.empty())
                {
                    order.Replaces = toReplace.front()->Id;
                    order.Attempt = uint8(std::min<uint32>(toReplace.front()->Attempt + 1u, 255));
                }
                std::erase_if(out, [best](Order const& other) { return other.Bot == best->Guid; });
                out.push_back(std::move(order));
                busy.push_back(best->Guid);
                continue;
            }

            // The marked member is hit wherever it stands: it is ordered to hold still (a human is counted, not ordered).
            uint32 present = 0;
            if (!cast.AtCaster)
                if (Member const* const marked = snapshot.FindMember(cast.Marked); marked && marked->Alive)
                {
                    if (!marked->Bot)
                        ++present;
                    else if (!known && std::find(busy.begin(), busy.end(), marked->Guid) == busy.end()
                        && std::find(failedBots.begin(), failedBots.end(), marked->Guid) == failedBots.end())
                    {
                        out.push_back(MakeOrder(*marked, cast, planned, 0, true, 0.0f, now));
                        busy.push_back(marked->Guid);
                        ++open;
                    }
                }

            // The candidates: living members that reach the circle in time: those with time to spare first, a tank last.
            struct Candidate { int Tier; float Distance; Member const* Who; float Cost; uint32 WaitMs; int Turn; };
            bool const touch = smallTouch(cast);
            std::vector<Candidate> candidates;
            for (Member const& member : snapshot.Members)
            {
                if (member.Party != cast.Party || !member.Alive || member.Guid == cast.Marked)
                    continue;
                // The way it really walks, round what hurts on it: a circle near by may be a long way off.
                float const distance = WayYd(member, cast);
                if (!member.Bot)
                {
                    // A human is not ordered; one standing in the circle is a hit the plan counts on.
                    if (distance <= cast.Radius)
                        ++present;
                    continue;
                }
                if (member.Tank && !whole && distance <= cast.Radius)
                {
                    // A tank keeps its spot: one already in the circle is a hit the plan counts on. In a circle for the whole
                    // party it is ordered like the others: its own escapes and stands would take it out while the circle counts.
                    ++present;
                    continue;
                }
                if (std::find(busy.begin(), busy.end(), member.Guid) != busy.end()
                    || std::find(failedBots.begin(), failedBots.end(), member.Guid) != failedBots.end())
                    continue;
                // The tank's next touch circle is another one: a circle off its way would take it from those on it.
                if (touch && std::any_of(tankNext.begin(), tankNext.end(), [&](auto const& next) { return next.second == &member && next.first.Circle != castPtr; }))
                    continue;
                if (whole && !cast.Standing && cast.RemainingMs > int32(WalkInMs(member, cast, config) + config.WholeSlackMs))
                    continue;
                int const tier = ReachTier(member, cast, distance, config, known, whole);
                if (!tier)
                    continue;
                // A tank outside the circle is a last resort and only where it can run there in time.
                float risk = 0.0f;
                uint32 touchMs = touch ? BestTouchMs(member, cast, config, risk) : 0;
                if (touch && !member.Tank && burstHolds(cast) && touchMs < cast.BurstMs + WalkMs(member, cast))
                {
                    touchMs = cast.BurstMs + WalkMs(member, cast);
                    risk = TouchRisk(member, cast.PreferLowAura, touchMs, config);
                }
                // One cure takes every stack: the circles go to as many members as there are cures for before the next hit.
                if (uint32 const soonestMs = std::max(touch ? WalkMs(member, cast) : 0, touch && burstHolds(cast) ? cast.BurstMs + WalkMs(member, cast) : 0);
                    touch && risk > 0.0f && cured(member, cast, soonestMs))
                {
                    touchMs = soonestMs;
                    risk = 0.0f;
                }
                // The tank leaves its place for one no further than what it goes beside the whole party's.
                int const turn = fromDealers && (tier < 2 || (member.Tank && distance - cast.Radius > config.SideOutsideTankYd)) ? 4 : turnOf(member);
                candidates.push_back({ member.Tank && (!fromDealers || turn == 4) ? 0 : tier, distance, &member,
                    touch ? TouchCost(member, cast, config) + risk : 0.0f, touch ? touchMs - WalkMs(member, cast) : 0, turn });
            }
            auto const isPlanned = [&cast](Member const* member)
            {
                return std::find(cast.Planned.begin(), cast.Planned.end(), member->Guid) != cast.Planned.end();
            };
            std::sort(candidates.begin(), candidates.end(), [&](auto const& a, auto const& b)
            {
                if (!a.Tier != !b.Tier)
                    return a.Tier > b.Tier;
                if (a.Turn != b.Turn)
                    return a.Turn < b.Turn;
                if (a.Tier != b.Tier)
                    return a.Tier > b.Tier;
                bool const aPlanned = isPlanned(a.Who), bPlanned = isPlanned(b.Who);
                if (aPlanned != bPlanned)
                    return aPlanned;
                if (touch)
                {
                    if (a.Cost != b.Cost)
                        return a.Cost < b.Cost;
                }
                else if (cast.PreferLowAura)
                {
                    uint32 const aStacks = a.Who->StacksOf(cast.PreferLowAura), bStacks = b.Who->StacksOf(cast.PreferLowAura);
                    if (aStacks != bStacks)
                        return aStacks < bStacks;
                }
                return a.Distance != b.Distance ? a.Distance < b.Distance : a.Who->Guid < b.Who->Guid;
            });

            // The best of the others stands first: the tank is the last tier.
            Member const* const other = !candidates.empty() && !candidates.front().Who->Tank ? candidates.front().Who : nullptr;
            auto const isCast = [castPtr](auto const& entry) { return entry.first.Circle == castPtr; };
            if (auto const next = std::find_if(tankNext.begin(), tankNext.end(), isCast); next != tankNext.end())
            {
                auto const tank = std::find_if(candidates.begin(), candidates.end(), [&](Candidate const& candidate) { return candidate.Who == next->second; });
                if (tank != candidates.end())
                {
                    tank->WaitMs = 0;
                    std::rotate(candidates.begin(), tank, tank + 1);
                }
            }
            else if (auto const later = std::find_if(tankLater.begin(), tankLater.end(), isCast); later != tankLater.end()
                && (later->second->Hits.empty() ? cast.AgeMs < config.TankSoakHoldMs : TankKeeps(later->first, other, config)))
                continue;
            // One still on its way to another circle takes this one next when it then costs less than sending the best of the free now.
            if (touch && !open && other && candidates.front().Who == other && other->WorkYd >= 0.0f)
            {
                auto const nextFor = [&](Member const& member)
                {
                    Order const* const held = lane.OpenOrderOf(member.Guid);
                    Cast const* const first = held ? snapshot.FindCast(held->Soak.Caster, held->Soak.CastId) : nullptr;
                    if (member.Party != cast.Party || member.Tank || !member.Bot || !member.Alive || !member.CanMove || !first || !smallTouch(*first))
                        return false;
                    Member then = member;
                    then.X = first->X;
                    then.Y = first->Y;
                    TankStep const step{ castPtr, WalkMs(member, *first) + config.TankSoakTurnMs + WalkMs(then, cast) };
                    if (int64(step.ArriveMs) + int64(config.TankSoakSpareMs) > int64(cast.RemainingMs) || !TankKeeps(step, other, config))
                        return false;
                    for (auto& [aura, stacks] : then.AuraStacks)
                        if (aura == cast.PreferLowAura)
                            ++stacks;
                    float const risk = cured(member, cast, step.ArriveMs) ? 0.0f : TouchRisk(then, cast.PreferLowAura, step.ArriveMs, config);
                    if (TouchCost(then, cast, config) + risk >= candidates.front().Cost)
                        return false;
                    // Its cure waits for this one too.
                    if (gathering)
                        for (Gathering& entry : *gathering)
                            if (entry.Bot == member.Guid && After(now + step.ArriveMs, entry.UntilMs))
                                entry.UntilMs = now + step.ArriveMs;
                    return true;
                };
                if (std::any_of(snapshot.Members.begin(), snapshot.Members.end(), nextFor))
                    continue;
            }
            // The member it costs least steps on it later: nobody goes yet.
            if (touch && !open && !candidates.empty() && candidates.front().WaitMs)
                continue;

            uint32 const have = open + present;
            // A circle for one whose soaker is still on its way with little to spare: the next member sets out as its last moment to do so comes.
            auto const askSecond = [&](Member const* first, uint32 beginsMs)
            {
                if (!first || planned != 1 || whole || touch || present || !cast.Standing || DistanceTo(*first, cast) <= cast.Radius)
                    return;
                Candidate const* next = nullptr;
                for (Candidate const& candidate : candidates)
                    if (candidate.Who != first && candidate.Tier && !candidate.Who->Tank && (!next || candidate.Distance < next->Distance))
                        next = &candidate;
                if (!next || !SecondGoes(cast.RemainingMs, beginsMs + WalkMs(*first, cast), WalkMs(*next->Who, cast), config))
                    return;
                Order order = MakeOrder(*next->Who, cast, planned, 2, false, next->Distance, now);
                order.Soak.Second = true;
                out.push_back(std::move(order));
                busy.push_back(next->Who->Guid);
            };
            if (have >= planned)
            {
                if (open == 1)
                    for (Order const& order : lane.Orders())
                        if (order.Soak.Caster == cast.Caster && order.Soak.CastId == cast.CastId && IsUnfired(order.State) && !order.Soak.Marked)
                        {
                            askSecond(snapshot.FindMember(order.Bot), 0);
                            break;
                        }
                continue;
            }
            // Late in the cast no new soaker is walked in, but back into a circle the whole party stands in; the first plan of a cast
            // always orders.
            if (known && !(whole && cast.Standing) && cast.RemainingMs < int32(config.LateMs))
            {
                if (!open)
                    leave(cast, "late");
                continue;
            }
            // An areatrigger circle under impacts still landing waits for them while it has time.
            if (open == 0 && failedBots.empty() && underImpact(cast))
            {
                leave(cast, "impact");
                continue;
            }
            if (!open && candidates.empty() && unasked)
            {
                std::string kept;
                for (Member const& member : snapshot.Members)
                    if (member.Party == cast.Party && member.Bot && member.Alive)
                        kept += (kept.empty() ? "" : ", ") + member.Name + (!member.CanMove ? " held"
                            : std::find(failedBots.begin(), failedBots.end(), member.Guid) != failedBots.end() ? " failed"
                            : std::find(busy.begin(), busy.end(), member.Guid) != busy.end() ? " other_circle" : " walk");
                leave(cast, "nobody: " + kept);
            }
            uint32 rank = openSoakers;
            std::size_t next = 0;
            for (uint32 n = have; n < planned && next < candidates.size(); ++n, ++next)
            {
                float const distance = candidates[next].Distance;
                Member const* const member = candidates[next].Who;
                Order order = MakeOrder(*member, cast, planned, uint8(std::min<uint32>(++rank, 255)), false, distance, now);
                if (touch && !member->Hits.empty())
                {
                    order.Soak.HitInMs = member->Hits.back().InMs;
                    order.Soak.HitLossPct = member->Hits.back().LossPct;
                    order.Soak.LowestPct = LowestAtHit(*member, cast.PreferLowAura, WalkMs(*member, cast));
                }
                if (!toReplace.empty())
                {
                    order.Replaces = toReplace.front()->Id;
                    order.Attempt = uint8(std::min<uint32>(toReplace.front()->Attempt + 1u, 255));
                    toReplace.erase(toReplace.begin());
                }
                out.push_back(std::move(order));
                busy.push_back(member->Guid);
                askSecond(member, config.ReactionMs);
            }
        }
        return out;
    }
}
