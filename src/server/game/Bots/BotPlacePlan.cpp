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

#include "BotPlacePlan.h"
#include "BotHypot.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace
{
    using BotHazard::EscapeQuery;
    using BotHazard::EscapeShape;
    using BotPlacePlan::Config;
    using BotPlacePlan::Member;
    using BotPlacePlan::Need;
    using BotPlacePlan::Party;
    using BotPlacePlan::Role;
    using Places = std::vector<std::pair<float, float>>;

    constexpr float LATE_COST = 60.0f;          // a walk that ends after a strike, and per yard it is short
    constexpr float LATE_YARD_COST = 3.0f;
    constexpr float THROUGH_STRIKE_COST = 40.0f;    // a walk into an area as it strikes
    constexpr float ENTER_STRIKE_COST = 1000.0f;    // the same by a member that stands outside every strike: it waits at the edge
    constexpr float CROSS_COST = 6.0f;          // a walk over ground the member stands outside, where its ticks are not known
    constexpr float PACK_ONLY_COST = BotHazard::PACK_ONLY_COST_YD; // in reach of another creature than its target
    constexpr std::size_t PACK_RING_CREATURES = 3;
    constexpr float PACK_RING_SHARE = 0.9f;
    constexpr float NO_MELEE_COST = 10.0f;      // out of every creature's reach
    constexpr float NO_RANGE_COST = 25.0f;
    constexpr float FRONT_COST = BotHazard::FRONT_COST_YD; // before a creature that strikes another member
    constexpr float OUT_OF_HEAL_COST = 40.0f;
    constexpr float HEAL_YARD_COST = 0.6f;
    constexpr float TANK_YARD_COST = 0.4f;
    constexpr float HOME_YARD_COST = 0.8f;
    constexpr float DETOUR_YARD_COST = 0.5f;    // off the way the member is on
    constexpr float CIRCLE_COST = 50.0f;
    constexpr float FRONT_HALF_ARC = 1.0f;      // radians
    constexpr float PAST_REACH_YARD_COST = 0.3f;
    constexpr float MUSTER_YARD_COST = 3.0f;    // from the anchor as a holding cast comes
    constexpr float MUSTER_SLACK_YD = 3.0f;
    constexpr float THROW_YARD_COST = 3.0f;     // from the healer's landing after a throw
    constexpr float THROW_CENTRE_COST = 40.0f;
    constexpr float THROW_LATE_COST = 3.0f;     // a yard of walk that does not end before the throw

    constexpr float ARC_YARD_COST = 3.0f;       // past the distance an arc about to begin is left from
    constexpr float ARC_INSIDE_YD = 1.0f;       // a place beside its caster lies this far within that distance

    constexpr float EDGE_PAST_YD = 0.1f;        // a place at an area's edge lies this far past its clearance
    constexpr std::array<float, 9> OWN_RINGS = { 2.0f, 3.5f, 5.0f, 7.0f, 9.0f, 12.0f, 15.0f, 19.0f, 24.0f };
    constexpr std::array<float, 5> MUSTER_RINGS = { 1.5f, 3.0f, 3.5f, 5.0f, 8.0f }; // round the anchor; four members on the third are 5 yd apart
    constexpr std::array<float, 2> VICTIM_RINGS = { 0.55f, 0.9f };      // of the reach

    float Yd(float x, float y, float toX, float toY) { return BotHypot(x - toX, y - toY); }
    float Past(float yd, float slack) { return std::max(0.0f, yd - slack); }

    /// Whether (\a x, \a y) lies in \a shape or within \a clearance of it.
    bool Inside(EscapeShape const& shape, float x, float y, float clearance)
    {
        if (!shape.Frontal)
            return Yd(x, y, shape.X, shape.Y) <= shape.Radius + clearance;
        EscapeQuery one;
        one.Clearance = clearance;
        one.Shapes.push_back(shape);
        one.Shapes.back().Clearance = -1.0f;
        return !BotHazard::IsEscapeSpotSafe(one, x, y);
    }

    EscapeShape ShapeFor(BotPlacePlan::Danger const& danger, Member const& member, Config const& config)
    {
        EscapeShape shape = danger.Shape;
        shape.Radius += member.CombatReach;
        if (shape.HalfWidth > 0.0f)
            shape.HalfWidth += member.CombatReach;
        if (member.FightsInMelee && member.Part != Role::Tank && !shape.Frontal && shape.StrikesInSec < 0.0f && shape.Clearance < 0.0f)
            shape.Clearance = config.CloseClearYd;
        return shape;
    }

    /// The distance two members' places need for the circle \a bearer carries to miss \a other.
    float CircleYd(Member const& bearer, Member const& other) { return bearer.CarriedYd + other.CombatReach; }

    std::size_t RankOf(Member const& member)
    {
        if (member.Part == Role::Tank)
            return 0;
        if (member.CarriedYd > 0.0f)
            return 1;
        return member.Part == Role::Healer ? 2 : member.Part == Role::Melee ? 3 : 4;
    }

    /// Whether a walk to (\a x, \a y) brings the member into the healer's reach (the healer: into the tank's).
    bool BringsIntoReach(Party const& party, std::size_t index, float x, float y, Places const& places, Config const& config)
    {
        Member const& member = party.Members[index];
        if (Yd(member.X, member.Y, x, y) < config.ReachStepYd)
            return false;
        for (std::size_t other = 0; other < party.Members.size(); ++other)
            if (other != index && party.Members[other].Part == (member.Part == Role::Healer ? Role::Tank : Role::Healer)
                && (Yd(x, y, places[other].first, places[other].second) > party.HealYd || Clouded(party, x, y, places[other].first, places[other].second)))
                return false;
        return true;
    }

    /// A straight walk as slowing ground lets it pass.
    struct SlowedWalk
    {
        float Yards = 0.0f;             // the yards at the full speed that take as long as the walk
        float Share = 1.0f;             // of the walk, done in the time asked about
    };

    /// The walk of \a walkYd to (\a x, \a y), of which \a runYd at the full speed fit into the time.
    SlowedWalk WalkOver(Party const& party, Member const& member, float x, float y, float walkYd, float runYd)
    {
        constexpr float StepYd = 1.0f;
        if (walkYd <= 0.01f)
            return { walkYd, 1.0f };
        if (party.Slows.empty())
            return { walkYd, std::min(1.0f, runYd / walkYd) };
        uint32 const steps = uint32(std::ceil(walkYd / StepYd));
        float const step = walkYd / float(steps);
        SlowedWalk walk;
        float doneYd = 0.0f;
        for (uint32 i = 0; i < steps; ++i)
        {
            float const along = (float(i) + 0.5f) / float(steps);
            float const atX = member.X + (x - member.X) * along, atY = member.Y + (y - member.Y) * along;
            float share = 1.0f;
            for (BotPlacePlan::Slow const& slow : party.Slows)
                if (Yd(atX, atY, slow.X, slow.Y) < slow.Radius)
                    share = std::min(share, slow.RunShare);
            float const takes = step / share;
            doneYd += step * std::clamp((runYd - walk.Yards) / takes, 0.0f, 1.0f);
            walk.Yards += takes;
        }
        walk.Share = std::min(1.0f, doneYd / walkYd);
        return walk;
    }

    bool Movable(Member const& member) { return member.Ordered && member.CanMove; }
}

char const* BotPlacePlan::NeedName(Need need)
{
    switch (need)
    {
        case Need::Hazard:  return "hazard";
        case Need::Carried: return "carried";
        case Need::Apart:   return "apart";
        case Need::Muster:  return "muster";
        case Need::Near:    return "near";
        case Need::Reach:   return "reach";
        case Need::None:    break;
    }
    return "none";
}

BotHazard::EscapeQuery BotPlacePlan::QueryOf(Party const& party, std::size_t index, Config const& config)
{
    Member const& member = party.Members[index];
    EscapeQuery query;
    query.BotX = member.X;
    query.BotY = member.Y;
    query.Speed = member.Speed;
    query.Clearance = config.ClearYd;
    query.HasArena = member.HasArena;
    query.ArenaX = member.ArenaX;
    query.ArenaY = member.ArenaY;
    query.ArenaRadius = member.ArenaRadius;
    for (Danger const& danger : party.Dangers)
        if (danger.Threatens & (1 << index))
            query.Shapes.push_back(ShapeFor(danger, member, config));
    return query;
}

bool BotPlacePlan::OnSleeper(Party const& party, float x, float y)
{
    return std::any_of(party.Sleepers.begin(), party.Sleepers.end(), [x, y](Sleeper const& sleeper) { return Yd(x, y, sleeper.X, sleeper.Y) < sleeper.Radius; });
}

bool BotPlacePlan::CrossesSleeper(Party const& party, float fromX, float fromY, float toX, float toY)
{
    float const dx = toX - fromX, dy = toY - fromY;
    float const lengthSq = dx * dx + dy * dy;
    return std::any_of(party.Sleepers.begin(), party.Sleepers.end(), [&](Sleeper const& sleeper)
    {
        if (sleeper.Walks)
            return false;
        float const along = lengthSq > 0.01f ? std::clamp(((sleeper.X - fromX) * dx + (sleeper.Y - fromY) * dy) / lengthSq, 0.0f, 1.0f) : 0.0f;
        float const nearest = Yd(fromX + dx * along, fromY + dy * along, sleeper.X, sleeper.Y);
        // From inside, only a walk that comes no nearer.
        return nearest < std::min(sleeper.Radius, Yd(fromX, fromY, sleeper.X, sleeper.Y)) - 0.01f;
    });
}

float BotPlacePlan::ReachWalkYd(float awayYd, float healYd, Config const& config, bool dying)
{
    float const missing = Past(awayYd, healYd);
    float const maxYd = dying ? config.DyingWalkMaxYd : config.ReachWalkMaxYd;
    return missing > maxYd ? 0.0f : std::min(missing + config.ReachPastYd, maxYd);
}

std::size_t BotPlacePlan::MusterAnchor(Party const& party)
{
    for (Role const role : { Role::Tank, Role::Healer })
        for (std::size_t i = 0; i < party.Members.size(); ++i)
            if (party.Members[i].Part == role)
                return i;
    return party.Members.size();
}

std::pair<float, float> BotPlacePlan::MusterPoint(Party const& party, std::size_t anchor, std::vector<std::pair<float, float>> const& places)
{
    return party.HasMusterPoint ? std::pair(party.MusterX, party.MusterY) : places[anchor];
}

float BotPlacePlan::MusterApartYd(Party const& party, Member const& member)
{
    constexpr float SPARE_YD = 0.5f;
    return party.ComingYd > 0.0f ? party.ComingYd + member.CombatReach + SPARE_YD : 0.0f;
}

std::size_t BotPlacePlan::ThrowAnchor(Party const& party)
{
    if (party.Thrown.InSec >= 0.0f)
        for (std::size_t i = 0; i < party.Members.size(); ++i)
            if (party.Members[i].Part == Role::Healer)
                return i;
    return party.Members.size();
}

float BotPlacePlan::LandedApartYd(Throw const& thrown, float ax, float ay, float bx, float by)
{
    auto const land = [&thrown](float x, float y) -> std::pair<float, float>
    {
        float const yd = std::max(Yd(x, y, thrown.X, thrown.Y), 0.01f);
        return { x + (x - thrown.X) / yd * thrown.Yd, y + (y - thrown.Y) / yd * thrown.Yd };
    };
    auto const [toAX, toAY] = land(ax, ay);
    auto const [toBX, toBY] = land(bx, by);
    return Yd(toAX, toAY, toBX, toBY);
}

float BotPlacePlan::ArcNearYd(Arc const& arc, float speed, Config const& config)
{
    // The way out is square to the edge; past a right angle to each side it is as long as the distance itself.
    float const side = std::sin(std::min(arc.HalfRad, float(M_PI) / 2.0f));
    float const walkYd = std::max(0.0f, arc.CastSec - config.ArcSpareSec) * speed - config.ClearYd;
    return std::max(walkYd, 0.0f) / std::max(side, 0.1f);
}

BotPlacePlan::Need BotPlacePlan::NeedAt(Party const& party, std::size_t index, float x, float y, Places const& places, Config const& config)
{
    Member const& member = party.Members[index];
    for (Danger const& danger : party.Dangers)
        if ((danger.Due & danger.Threatens & (1 << index)) && Inside(ShapeFor(danger, member, config), x, y, config.TriggerYd))
            return Need::Hazard;
    // The tank keeps its pack where it is: the others step out of its circle.
    if (member.CarriedYd > 0.0f && member.Part != Role::Tank)
        for (std::size_t other = 0; other < party.Members.size(); ++other)
            if (other != index && Yd(x, y, places[other].first, places[other].second) <= CircleYd(member, party.Members[other]))
                return Need::Carried;
    if (member.CarriedYd <= 0.0f)
        for (std::size_t other = 0; other < party.Members.size(); ++other)
            if (Member const& bearer = party.Members[other]; other != index && bearer.CarriedYd > 0.0f
                && (!Movable(bearer) || bearer.Part == Role::Tank) && Yd(x, y, places[other].first, places[other].second) <= CircleYd(bearer, member))
                return Need::Apart;
    if (std::size_t const anchor = MusterAnchor(party); party.MusterInSec >= 0.0f && anchor < party.Members.size() && anchor != index)
    {
        auto const [atX, atY] = MusterPoint(party, anchor, places);
        // One that stands with the others, in the circle a held member is about to carry, takes a place of its own beside them.
        auto const crowds = [&](std::size_t other)
        {
            return other != index && party.Members[other].Part != Role::Tank && Yd(x, y, places[other].first, places[other].second) < MusterApartYd(party, member);
        };
        bool crowded = false;
        for (std::size_t other = 0; other < party.Members.size() && !member.HasGoal; ++other)
            crowded = crowded || crowds(other);
        if (float const yd = Yd(x, y, atX, atY); (yd > config.MusterYd || crowded) && yd <= config.MusterSpanYd
            && yd / std::max(member.Speed, 1.0f) + config.MusterSlackSec >= party.MusterInSec)
            return Need::Muster;
    }
    if (std::size_t const anchor = ThrowAnchor(party); anchor < party.Members.size() && anchor != index && !member.Sent)
        if (Yd(x, y, places[anchor].first, places[anchor].second) <= config.MusterSpanYd
            && LandedApartYd(party.Thrown, x, y, places[anchor].first, places[anchor].second) > config.ThrowApartYd)
            return Need::Muster;
    // The tank walks to the caster in any case.
    if (party.Coming.BeginSec >= 0.0f && member.Part != Role::Tank && !member.Sent)
        if (float const missingYd = Yd(x, y, party.Coming.X, party.Coming.Y) - ArcNearYd(party.Coming, member.Speed, config); missingYd > 0.0f
            && missingYd / std::max(member.Speed, 1.0f) + config.ArcSlackSec >= party.Coming.BeginSec)
            return Need::Near;
    if (member.OutOfReach)
        for (std::size_t other = 0; other < party.Members.size(); ++other)
            if (other != index && (member.Part == Role::Healer || party.Members[other].Part == Role::Healer)
                && (Yd(x, y, places[other].first, places[other].second) > config.HealSlackYd || Clouded(party, x, y, places[other].first, places[other].second)))
                return Need::Reach;
    return Need::None;
}

bool BotPlacePlan::Clouded(Party const& party, float ax, float ay, float bx, float by)
{
    return std::any_of(party.Clouds.begin(), party.Clouds.end(), [&](Cloud const& cloud)
        { return (Yd(ax, ay, cloud.X, cloud.Y) <= cloud.Radius) != (Yd(bx, by, cloud.X, cloud.Y) <= cloud.Radius); });
}

float BotPlacePlan::CostOf(Party const& party, std::size_t index, float x, float y, Places const& places, EscapeQuery const& query,
    Config const& config, bool& late)
{
    Member const& member = party.Members[index];
    float const walkYd = Yd(member.X, member.Y, x, y);
    float cost = WalkOver(party, member, x, y, walkYd, 0.0f).Yards;
    if (member.HasWay)
        cost += std::max(0.0f, walkYd + Yd(x, y, member.WayX, member.WayY) - Yd(member.X, member.Y, member.WayX, member.WayY)) * DETOUR_YARD_COST;
    // The tank goes back to its gather's place after a throw: it is no reason to be thrown the other way.
    if (member.HasHome && ThrowAnchor(party) >= party.Members.size())
        cost += Past(Yd(x, y, member.HomeX, member.HomeY), config.HomeSlackYd) * HOME_YARD_COST;
    late = false;

    bool const struck = std::any_of(query.Shapes.begin(), query.Shapes.end(),
        [&](EscapeShape const& shape) { return shape.StrikesInSec >= 0.0f && Inside(shape, member.X, member.Y, 0.0f); });
    for (EscapeShape const& shape : query.Shapes)
    {
        bool const inside = Inside(shape, member.X, member.Y, 0.0f);
        if (shape.StrikesInSec >= 0.0f)
        {
            float const runYd = member.Speed * std::max(0.0f, shape.StrikesInSec - config.ReactSec);
            auto const [slowedYd, share] = WalkOver(party, member, x, y, walkYd, runYd);
            if (Inside(shape, member.X + (x - member.X) * share, member.Y + (y - member.Y) * share, 0.0f))
            {
                cost += inside ? LATE_COST + (slowedYd - runYd) * LATE_YARD_COST : struck ? THROUGH_STRIKE_COST : ENTER_STRIKE_COST;
                late = late || inside;
            }
            else if (!inside && BotHazard::WalkMeetsLateImpact(shape.X, shape.Y, shape.Radius, shape.StrikesInSec, shape.StrikesInSec, member.X, member.Y, x, y,
                member.Speed))
                cost += struck ? THROUGH_STRIKE_COST : ENTER_STRIKE_COST;
        }
        else if (!inside && !shape.Frontal && !shape.Ticks.PeriodMs)
        {
            float const along = walkYd > 0.01f
                ? std::clamp(((shape.X - member.X) * (x - member.X) + (shape.Y - member.Y) * (y - member.Y)) / (walkYd * walkYd), 0.0f, 1.0f) : 0.0f;
            if (Inside(shape, member.X + (x - member.X) * along, member.Y + (y - member.Y) * along, 0.0f))
                cost += CROSS_COST;
        }
    }
    cost += BotHazard::TickCostOnWalk(query, x, y);

    if (member.HasVictim)
    {
        float const victimYd = Yd(x, y, member.VictimX, member.VictimY);
        bool const melee = member.FightsInMelee;
        if (victimYd > member.VictimReachYd)
        {
            bool const inPack = !member.KeepsVictim && std::any_of(member.Pack.begin(), member.Pack.end(),
                [x, y](BotHazard::ReachDisk const& disk) { return Yd(x, y, disk.X, disk.Y) <= disk.Radius; });
            cost += melee ? (inPack ? PACK_ONLY_COST : NO_MELEE_COST) : NO_RANGE_COST;
            if (!inPack)
                cost += (victimYd - member.VictimReachYd) * PAST_REACH_YARD_COST;
        }
        else if (melee && member.Part != Role::Tank && member.HasVictimFacing)
        {
            float const off = std::remainder(std::atan2(y - member.VictimY, x - member.VictimX) - member.VictimFacing, float(2.0 * M_PI));
            if (std::fabs(off) < FRONT_HALF_ARC)
                cost += FRONT_COST;
        }
    }

    if (std::size_t const anchor = MusterAnchor(party); party.MusterInSec >= 0.0f && anchor < party.Members.size() && anchor != index)
    {
        auto const [atX, atY] = MusterPoint(party, anchor, places);
        cost += Past(Yd(x, y, atX, atY), MUSTER_SLACK_YD) * MUSTER_YARD_COST;
        for (std::size_t other = 0; other < party.Members.size(); ++other)
            if (other != index && party.Members[other].Part != Role::Tank && Yd(x, y, places[other].first, places[other].second) < MusterApartYd(party, member))
                cost += CIRCLE_COST;
    }
    if (std::size_t const anchor = ThrowAnchor(party); anchor < party.Members.size() && anchor != index && !member.Sent)
        cost += Past(LandedApartYd(party.Thrown, x, y, places[anchor].first, places[anchor].second), config.ThrowSlackYd) * THROW_YARD_COST
            + (Yd(x, y, party.Thrown.X, party.Thrown.Y) < config.ThrowCentreYd ? THROW_CENTRE_COST : 0.0f)
            + Past(walkYd, member.Speed * std::max(0.0f, party.Thrown.InSec - config.ReactSec)) * THROW_LATE_COST;

    if (party.Coming.BeginSec >= 0.0f && member.Part != Role::Tank && !member.Sent)
        cost += Past(Yd(x, y, party.Coming.X, party.Coming.Y), ArcNearYd(party.Coming, member.Speed, config)) * ARC_YARD_COST;

    for (std::size_t other = 0; other < party.Members.size(); ++other)
    {
        if (other == index)
            continue;
        Member const& mate = party.Members[other];
        float const yd = Yd(x, y, places[other].first, places[other].second);
        if (mate.Part == Role::Healer || member.Part == Role::Healer)
        {
            // The healer's own place counts every member, each for a part.
            float const weight = member.Part == Role::Healer ? 0.5f : 1.0f;
            cost += weight * (Past(yd, config.HealSlackYd) * HEAL_YARD_COST + (yd > party.HealYd || Clouded(party, x, y, places[other].first, places[other].second) ? OUT_OF_HEAL_COST : 0.0f));
        }
        if (mate.Part == Role::Tank)
            cost += Past(yd, member.Part == Role::Melee ? config.MeleeSlackYd : config.RangedSlackYd) * TANK_YARD_COST;
        if (mate.CarriedYd > 0.0f && yd <= CircleYd(mate, member) + 0.5f)
            cost += CIRCLE_COST;
        if (member.CarriedYd > 0.0f && member.Part != Role::Tank && yd <= CircleYd(member, mate) + config.CarriedClearYd)
            cost += CIRCLE_COST;
    }
    return cost;
}

std::vector<BotPlacePlan::Place> BotPlacePlan::Assign(Party const& party, Config const& config, UsableFn const& usable, CutOffFn const& cutOff, TicksFn const& ticks)
{
    std::size_t const count = std::min(party.Members.size(), MAX_MEMBERS);
    Places places;
    std::vector<std::size_t> order;
    for (std::size_t i = 0; i < party.Members.size(); ++i)
    {
        Member const& member = party.Members[i];
        places.emplace_back(member.HasGoal ? member.GoalX : member.X, member.HasGoal ? member.GoalY : member.Y);
        if (i < count)
            order.push_back(i);
    }
    std::stable_sort(order.begin(), order.end(), [&party](std::size_t left, std::size_t right)
        { return RankOf(party.Members[left]) < RankOf(party.Members[right]); });

    std::vector<Place> given;
    std::array<std::vector<std::pair<float, float>>, MAX_MEMBERS> candidates;
    std::array<EscapeQuery, MAX_MEMBERS> queries;

    auto const refused = [&](Member const& member, float x, float y)
    {
        return std::any_of(member.Refused.begin(), member.Refused.end(),
            [&](std::pair<float, float> const& spot) { return Yd(x, y, spot.first, spot.second) < config.RefusedYd; });
    };

    // The cheapest usable place of a member against the others' places.
    auto const choose = [&](std::size_t index, Need need) -> bool
    {
        Member const& member = party.Members[index];
        std::vector<std::pair<float, float>>& spots = candidates[index];
        if (spots.empty())
        {
            queries[index] = QueryOf(party, index, config);
            if (ticks)
                ticks(index, queries[index]);
            auto const ring = [&](float centreX, float centreY, float radius, float from = 0.0f)
            {
                for (uint32 step = 0; step < BotHazard::RING_ANGLES; ++step)
                {
                    float const angle = from + float(2.0 * M_PI) * float(step) / float(BotHazard::RING_ANGLES);
                    float const x = centreX + std::cos(angle) * radius;
                    float const y = centreY + std::sin(angle) * radius;
                    if (!refused(member, x, y) && !OnSleeper(party, x, y) && !CrossesSleeper(party, member.X, member.Y, x, y)
                        && BotHazard::IsEscapeSpotSafe(queries[index], x, y))
                        spots.emplace_back(x, y);
                }
            };
            if (std::size_t const anchor = MusterAnchor(party); party.MusterInSec >= 0.0f && anchor < party.Members.size() && anchor != index)
                for (auto const [atX, atY] = MusterPoint(party, anchor, places); float const radius : MUSTER_RINGS)
                    ring(atX, atY, radius);
            if (std::size_t const anchor = ThrowAnchor(party); need == Need::Muster && anchor < party.Members.size() && anchor != index)
                for (float const radius : MUSTER_RINGS)
                    ring(places[anchor].first, places[anchor].second, radius);
            // The straight way to the caster's place among them.
            if (need == Need::Near)
                ring(party.Coming.X, party.Coming.Y, std::max(ArcNearYd(party.Coming, member.Speed, config) - ARC_INSIDE_YD, 0.0f),
                    std::atan2(member.Y - party.Coming.Y, member.X - party.Coming.X));
            for (float const radius : OWN_RINGS)
                ring(member.X, member.Y, radius);
            // The nearest places out of each area it stands in, the straight way out among them: between two rings the next one is up to 5 yd longer.
            for (EscapeShape const& shape : queries[index].Shapes)
                if (float const clearYd = shape.Clearance < 0.0f ? config.ClearYd : shape.Clearance; !shape.Frontal && Inside(shape, member.X, member.Y, clearYd))
                    ring(shape.X, shape.Y, shape.Radius + clearYd + EDGE_PAST_YD, std::atan2(member.Y - shape.Y, member.X - shape.X));
            if (member.HasVictim && member.FightsInMelee)
                for (float const share : VICTIM_RINGS)
                    ring(member.VictimX, member.VictimY, member.VictimReachYd * share);
            // And round the nearest others of the pack: with the ground at its target taken, it strikes one of them from there.
            if (member.HasVictim && member.FightsInMelee && !member.KeepsVictim && !member.Pack.empty())
            {
                std::vector<BotHazard::ReachDisk> pack = member.Pack;
                auto const last = pack.begin() + std::min<std::size_t>(pack.size(), PACK_RING_CREATURES);
                std::partial_sort(pack.begin(), last, pack.end(), [&member](BotHazard::ReachDisk const& left, BotHazard::ReachDisk const& right)
                    { return Yd(member.X, member.Y, left.X, left.Y) < Yd(member.X, member.Y, right.X, right.Y); });
                for (auto disk = pack.cbegin(); disk != last; ++disk)
                    ring(disk->X, disk->Y, disk->Radius * PACK_RING_SHARE, std::atan2(member.Y - disk->Y, member.X - disk->X));
            }
            if (need == Need::Reach)
                for (std::size_t other = 0; other < party.Members.size(); ++other)
                    if (other != index && (member.Part == Role::Healer || party.Members[other].Part == Role::Healer))
                        ring(places[other].first, places[other].second, config.HealSlackYd - 1.0f);
        }

        // The walk that is no longer than what is missing of the reach.
        float walkMaxYd = std::numeric_limits<float>::max();
        if (need == Need::Reach)
        {
            float awayYd = 0.0f;
            for (std::size_t other = 0; other < party.Members.size(); ++other)
                if (other != index && party.Members[other].Part == (member.Part == Role::Healer ? Role::Tank : Role::Healer))
                    awayYd = std::max(awayYd, Yd(member.X, member.Y, places[other].first, places[other].second));
            walkMaxYd = ReachWalkYd(awayYd, party.HealYd, config, member.Dying);
        }
        struct Ranked { float Cost; std::size_t Spot; bool Late; };
        std::vector<Ranked> ranked;
        ranked.reserve(spots.size());
        for (std::size_t spot = 0; spot < spots.size(); ++spot)
        {
            if (need == Need::Reach && (Yd(member.X, member.Y, spots[spot].first, spots[spot].second) > walkMaxYd
                || !BringsIntoReach(party, index, spots[spot].first, spots[spot].second, places, config)))
                continue;
            bool late = false;
            float const cost = CostOf(party, index, spots[spot].first, spots[spot].second, places, queries[index], config, late);
            ranked.push_back({ cost, spot, late });
        }
        auto const last = std::find_if(given.begin(), given.end(), [index](Place const& place) { return place.Member == index; });
        float limit = std::numeric_limits<float>::max();
        if (last != given.end())
        {
            bool late = false;
            limit = CostOf(party, index, last->X, last->Y, places, queries[index], config, late) - config.GainYd;
        }
        // A muster has no place that is right by every measure where the members' circles need more room than the anchor's ring gives: a member
        // goes only to one that is better than its own, or it would step about until the cast lands.
        else if (need == Need::Muster)
        {
            bool late = false;
            limit = CostOf(party, index, places[index].first, places[index].second, places, queries[index], config, late) - config.GainYd;
        }
        // The queries are few: only the front of the order is ever read, and neighbours of a refused place are passed over: the nearer the place,
        // the closer to it they lie, or one refused step aside would leave only places far away.
        std::vector<std::pair<float, float>> missed;
        for (uint32 query = 0; query < config.Queries && !ranked.empty();)
        {
            auto const best = std::min_element(ranked.begin(), ranked.end(), [](Ranked const& left, Ranked const& right) { return left.Cost < right.Cost; });
            Ranked const pick = *best;
            *best = ranked.back();
            ranked.pop_back();
            if (pick.Cost >= limit)
                break;
            auto const [x, y] = spots[pick.Spot];
            float const apartYd = std::clamp(Yd(member.X, member.Y, x, y) * 0.5f, 1.0f, 3.0f);
            if (std::any_of(missed.begin(), missed.end(), [x, y, apartYd](std::pair<float, float> const& spot) { return Yd(x, y, spot.first, spot.second) < apartYd; }))
                continue;
            if (!missed.empty() && cutOff && cutOff(index, x, y))
                continue;
            ++query;
            float pathYd = Yd(member.X, member.Y, x, y);
            if (!usable(index, x, y, pathYd) || pathYd > walkMaxYd)
            {
                missed.emplace_back(x, y);
                continue;
            }
            Place place;
            place.Member = index;
            place.Why = need;
            place.X = x;
            place.Y = y;
            place.WalkYd = pathYd;
            place.Cost = pick.Cost;
            place.Late = pick.Late;
            for (EscapeShape const& shape : queries[index].Shapes)
                if (shape.StrikesInSec >= 0.0f && Inside(shape, member.X, member.Y, 0.0f) && (place.DueSec < 0.0f || shape.StrikesInSec < place.DueSec))
                    place.DueSec = shape.StrikesInSec;
            places[index] = { x, y };
            if (last != given.end())
                *last = place;
            else
                given.push_back(place);
            return true;
        }
        return false;
    };

    std::array<bool, MAX_MEMBERS> tried{ };
    for (std::size_t const index : order)
    {
        Member const& member = party.Members[index];
        if (!Movable(member))
            continue;
        Need need = NeedAt(party, index, places[index].first, places[index].second, places, config);
        if (need == Need::None && member.Asks)
            need = Need::Hazard;
        if (need == Need::None)
            continue;
        tried[index] = true;
        choose(index, need);
    }
    // Once more against the places all of them have now; a place given late may leave a member that stood well in a circle.
    for (std::size_t const index : order)
    {
        Member const& member = party.Members[index];
        if (!Movable(member))
            continue;
        if (tried[index])
        {
            if (auto const mine = std::find_if(given.begin(), given.end(), [index](Place const& place) { return place.Member == index; }); mine != given.end() && given.size() > 1)
                choose(index, mine->Why);
        }
        else if (Need const need = NeedAt(party, index, places[index].first, places[index].second, places, config); need != Need::None)
            choose(index, need);
    }
    return given;
}
