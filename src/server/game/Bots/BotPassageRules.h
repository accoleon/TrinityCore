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


#ifndef TRINITYCORE_BOT_PASSAGE_RULES_H
#define TRINITYCORE_BOT_PASSAGE_RULES_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

/// The decisions of the passage lane (`BotPassageOrders`) on plain values, so they are tested offline: which means takes the party past
/// creatures it does not fight, who may walk on and who waits, and how a passage ends.
namespace BotPassageRules
{
    /// The means of a guide's passage: the way itself is clear of every creature (`Walk`), a member conceals the party (`Conceal`), or a
    /// member holds one creature under a crowd control and the way is clear of the others (`Hold`). With none left the pack is pulled.
    enum class Means : uint8 { Walk, Conceal, Hold };
    inline char const* MeansName(Means means)
    {
        switch (means)
        {
            case Means::Walk:    return "walk";
            case Means::Conceal: return "conceal";
            case Means::Hold:    return "hold";
        }
        return "none";
    }

    /// A cooldown is waited for at most this long: past it the pack is pulled.
    constexpr uint32 COOLDOWN_WAIT_MS = 20000;
    /// The concealment outlasts the walk by this.
    constexpr uint32 CONCEAL_RESERVE_MS = 2000;
    /// A member this far ahead of the last one waits for it, so that the party stays inside the concealment's radius.
    constexpr float AHEAD_YD = 8.0f;
    /// The puller waits for the party at this distance from the way's first point or nearer; the members follow behind it and are near while
    /// they are no farther off than that.
    constexpr float START_YD = 150.0f;
    constexpr float BEHIND_YD = 40.0f;
    constexpr bool PullerWaits(float yd) { return yd <= START_YD; }
    constexpr bool MemberNear(float yd) { return yd <= START_YD + BEHIND_YD; }
    /// A point of the way is passed within this, its end is reached within `ARRIVED_YD`.
    constexpr float REACHED_YD = 1.5f;
    constexpr float ARRIVED_YD = 3.0f;
    /// A member stands at its place within this. One that walks no nearer to it (`STILL_MS`) counts as there too within `NEAR_YD` of the point the
    /// party gathers at: on uneven ground no walk may lead over the last yards.
    constexpr float AT_SPOT_YD = 2.5f;
    constexpr float NEAR_YD = 6.0f;
    constexpr uint32 STILL_MS = 1500;
    constexpr bool StandsAt(float spotYd, float pointYd, uint32 stillMs)
    {
        return spotYd <= AT_SPOT_YD || (pointYd <= NEAR_YD && stillMs >= STILL_MS);
    }
    /// The bounds of the gathering at the start, of the means taking effect and of the walk (on top of its own time).
    constexpr uint32 GATHER_MS = 45000;
    constexpr uint32 TAKES_MS = 15000;
    constexpr uint32 WALK_SLACK_MS = 12000;
    /// The party at the start waits at most this long for what still damages a member: each tick takes the concealment off that member, and it
    /// is laid on it again only half a second later.
    constexpr uint32 SETTLE_MS = 12000;
    /// Damage without an end of its own (a tank's deferred damage, which ends when its pool is empty).
    constexpr uint32 HURTS_OPEN = std::numeric_limits<uint32>::max();

    /// The dungeon's own hazard is waited out for at most this long, apart from the bound of the gathering: a hazard's cycle and the walk back.
    constexpr uint32 HAZARD_WAIT_MS = 90000;
    /// The means takes effect within this once everybody stands at the start.
    constexpr uint32 TAKE_NEEDS_MS = 2000;

    /// Whether the party waits, \a waitedMs so far, for damage on a member that has \a leftMs to run (0: none). Damage that outlasts the bound
    /// is not waited for at all.
    constexpr bool WaitsForHurt(uint32 leftMs, uint32 waitedMs)
    {
        return leftMs && waitedMs < SETTLE_MS && (leftMs == HURTS_OPEN || leftMs <= SETTLE_MS - waitedMs);
    }

    /// Whether the passage before the pull \a before is the party's next thing, the first pull left being \a next (0: none is). A pull \a before that is
    /// \a done does not close the passage: its creatures live, and a party that has them on its way still (\a onWay: it starts there, or comes back
    /// after a wipe) goes past them the same way.
    constexpr bool ComesDue(uint32 before, bool done, uint32 next, bool onWay)
    {
        return next == before || (done && onWay && (!next || next > before));
    }

    struct Point
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
        bool Jump = false;      // reached by a jump from the point before it
    };

    /// A creature the party passes, with the distance at which it notices a member that is not concealed.
    struct Passed
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Radius = 0.0f;
    };

    inline float SegmentYd(Point const& a, Point const& b, float x, float y)
    {
        float const dx = b.X - a.X, dy = b.Y - a.Y, len2 = dx * dx + dy * dy;
        float const t = len2 > 0.0f ? std::clamp(((x - a.X) * dx + (y - a.Y) * dy) / len2, 0.0f, 1.0f) : 0.0f;
        return std::hypot(a.X + t * dx - x, a.Y + t * dy - y);
    }

    /// Whether \a way stays outside the radius of every one of \a passed.
    inline bool WayClear(std::vector<Point> const& way, std::vector<Passed> const& passed)
    {
        for (Passed const& creature : passed)
            for (std::size_t i = 1; i < way.size(); ++i)
                if (SegmentYd(way[i - 1], way[i], creature.X, creature.Y) < creature.Radius)
                    return false;
        return true;
    }

    /// The yards of \a way up to its point \a to, the height included.
    inline float YardsTo(std::vector<Point> const& way, std::size_t to)
    {
        float yd = 0.0f;
        for (std::size_t i = 1; i < way.size() && i <= to; ++i)
            yd += std::sqrt((way[i].X - way[i - 1].X) * (way[i].X - way[i - 1].X) + (way[i].Y - way[i - 1].Y) * (way[i].Y - way[i - 1].Y)
                + (way[i].Z - way[i - 1].Z) * (way[i].Z - way[i - 1].Z));
        return yd;
    }
    inline float LengthOf(std::vector<Point> const& way) { return way.empty() ? 0.0f : YardsTo(way, way.size() - 1); }

    /// The point of \a way at which a concealment is laid that lasts \a lastsMs: the first from which it outlasts the rest of the walk at \a speed,
    /// when the way up to there is clear of \a passed. The party walks to it uncovered. 0 (the start) when none is, too.
    inline std::size_t CoverFrom(std::vector<Point> const& way, std::vector<Passed> const& passed, float speed, uint32 lastsMs)
    {
        for (std::size_t from = 0; from + 1 < way.size(); ++from)
        {
            std::vector<Point> const open(way.begin(), way.begin() + from + 1);
            if (from && !WayClear(open, passed))
                return 0;
            if ((LengthOf(way) - YardsTo(way, from)) / speed * 1000.0f + float(CONCEAL_RESERVE_MS) <= float(lastsMs))
                return from;
        }
        return 0;
    }

    /// Whether a place at (\a x, \a y) lies behind the creatures of a passage a member at (\a ownX, \a ownY) has passed on \a way: the member is
    /// nearer to the way's end, the place to its start.
    inline bool LiesBehind(std::vector<Point> const& way, float ownX, float ownY, float x, float y)
    {
        if (way.size() < 2)
            return false;
        auto const past = [&](float atX, float atY)
        {
            return std::hypot(way.back().X - atX, way.back().Y - atY) < std::hypot(way.front().X - atX, way.front().Y - atY);
        };
        return past(ownX, ownY) && !past(x, y);
    }

    /// How far along \a way a member at (\a x, \a y) on its walk to the point \a next is.
    inline float ProgressOf(std::vector<Point> const& way, std::size_t next, float x, float y)
    {
        if (way.empty())
            return 0.0f;
        next = std::min(next, way.size() - 1);
        float const before = next ? YardsTo(way, next - 1) : 0.0f;
        return std::max(before, YardsTo(way, next) - std::hypot(way[next].X - x, way[next].Y - y));
    }

    /// The point a member at (\a x, \a y) on its walk to \a next goes to now: past every point it has reached, never past the last.
    inline std::size_t NextOf(std::vector<Point> const& way, std::size_t next, float x, float y)
    {
        while (next + 1 < way.size() && std::hypot(way[next].X - x, way[next].Y - y) <= REACHED_YD)
            ++next;
        return next;
    }

    /// Whether a member at \a own yards waits for the last one, at \a last.
    inline bool WaitsForLast(float own, float last) { return own - last > AHEAD_YD; }

    /// What one means row of a passage offers now.
    struct Offer
    {
        Means Kind = Means::Walk;
        bool Tried = false;             // it failed at this passage already
        bool Caster = false;            // a living member has the ability
        uint32 ReadyMs = 0;             // until its cooldown ends
        uint32 LastsMs = 0;             // how long the concealment lasts
        uint32 WalkMs = 0;              // the party's walk
        bool Clear = false;             // the way is clear of the creatures that are left awake
    };

    /// Why \a offer does not serve, "" when it does.
    inline char const* MissOf(Offer const& offer)
    {
        if (offer.Tried)
            return "tried";
        if (offer.Kind != Means::Walk)
        {
            if (!offer.Caster)
                return "nobody";
            if (offer.ReadyMs > COOLDOWN_WAIT_MS)
                return "cooldown";
        }
        if (offer.Kind == Means::Conceal)
            return offer.LastsMs < offer.WalkMs + CONCEAL_RESERVE_MS ? "too_short" : "";
        return offer.Clear ? "" : "way_closed";
    }

    /// The first of \a offers, in the guide's order, that serves; their number when none does and the pack is pulled.
    inline std::size_t PickMeans(std::vector<Offer> const& offers)
    {
        return std::size_t(std::find_if(offers.begin(), offers.end(), [](Offer const& offer) { return !*MissOf(offer); }) - offers.begin());
    }

    /// Whether the party's concealment is taken off once its passage is over (\a over) and a member fights: it is laid on a member again half
    /// a second after its attack broke it, and a creature turns from a tank it does not see, whatever its threat and its taunts.
    constexpr bool EndsConcealment(bool over, bool fights)
    {
        return over && fights;
    }

    enum class Step : uint8 { Gather, Take, Walk };
    inline char const* StepName(Step step) { return step == Step::Gather ? "gather" : step == Step::Take ? "take" : "walk"; }

    enum class Result : uint8 { Going, Next, Passed, Woken, Died, Unconcealed, TooLong, NoMeans, NotBegun };
    inline char const* ResultName(Result result)
    {
        switch (result)
        {
            case Result::Going:       return "going";
            case Result::Next:        return "next";
            case Result::Passed:      return "passed";
            case Result::Woken:       return "woken";
            case Result::Died:        return "died";
            case Result::Unconcealed: return "unconcealed";
            case Result::TooLong:     return "too_long";
            case Result::NoMeans:     return "no_means";
            case Result::NotBegun:    return "not_begun";
        }
        return "none";
    }

    /// Whether the creatures of a passage that ended with \a result are pulled: they stand on the party's only way and nothing woke them. Those on
    /// none of the route's pulls (\a onPull: false) are left alone whatever became of the passage.
    constexpr bool BecomesPull(Result result, bool onPull)
    {
        return onPull && (result == Result::TooLong || result == Result::Unconcealed || result == Result::NoMeans || result == Result::NotBegun);
    }

    /// Whether the passage is behind the party, or given up, once it ended with \a result in the step \a at. After a death the recovery comes first
    /// and it is still ahead; so it is when a fight broke up the gathering and no creature of the passage is in it (\a awake).
    constexpr bool EndsForGood(Result result, Step at, bool awake)
    {
        return result != Result::Died && !(result == Result::Woken && at == Step::Gather && !awake);
    }

    /// Whether a party that walks without its means any more (\a over) is exposed: not on a way that is clear of the creatures (\a clear).
    constexpr bool WalksExposed(bool over, bool clear) { return over && !clear; }

    /// The party as a step of the passage reads it.
    struct Reading
    {
        Step At = Step::Gather;
        Means With = Means::Walk;
        uint32 StepMs = 0;              // since the step began
        uint32 WalkMs = 0;              // the walk's own time
        bool Awake = false;             // a creature the party passes is in combat
        bool Fights = false;            // a member is
        bool Dead = false;              // a member died since the passage began
        uint32 Members = 0;
        uint32 Placed = 0;              // the members at the start (gather) or at the end (walk)
        bool Hazard = false;            // at the start: the dungeon's hazard comes before the party is through
        uint32 HazardMs = 0;            // the time of this step it waited for that
        bool Unsettled = false;         // at the start: a member is still damaged, and the party waits (`WaitsForHurt`)
        bool Taken = false;             // the means took effect: every member is concealed, the creature is held
        bool Exposed = false;           // walking: the concealment or the hold is over
    };

    /// What becomes of the passage: it goes on, takes its next step, or ends.
    inline Result Judge(Reading const& now)
    {
        if (now.Awake || now.Fights)
            return Result::Woken;
        if (now.Dead)
            return Result::Died;
        switch (now.At)
        {
            case Step::Gather:
                if (now.Hazard)
                    return now.HazardMs >= HAZARD_WAIT_MS ? Result::TooLong : Result::Going;
                if (now.Members && now.Placed == now.Members && !now.Unsettled)
                    return Result::Next;
                return now.StepMs - std::min(now.StepMs, now.HazardMs) >= GATHER_MS ? Result::TooLong : Result::Going;
            case Step::Take:
                if (now.With == Means::Walk || now.Taken)
                    return Result::Next;
                return now.StepMs >= TAKES_MS + COOLDOWN_WAIT_MS ? Result::TooLong : Result::Going;
            case Step::Walk:
                if (now.Members && now.Placed == now.Members)
                    return Result::Passed;
                if (now.Exposed)
                    return Result::Unconcealed;
                return now.StepMs >= now.WalkMs + WALK_SLACK_MS ? Result::TooLong : Result::Going;
        }
        return Result::Going;
    }
}

#endif // TRINITYCORE_BOT_PASSAGE_RULES_H
