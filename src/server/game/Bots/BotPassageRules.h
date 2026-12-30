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
    /// The means of a guide's passage: the way itself is clear of every creature (`Walk`), a member conceals the party (`Conceal`), a
    /// member holds one creature under a crowd control and the way is clear of the others (`Hold`), or a member lets one creature notice it
    /// and drops out of its sight once the others are past, while the way is clear of the rest (`Lure`): a creature that fights notices nobody
    /// else, and it goes back to its place. With none left the pack is pulled.
    enum class Means : uint8 { Walk, Conceal, Hold, Lure };
    inline char const* MeansName(Means means)
    {
        switch (means)
        {
            case Means::Walk:    return "walk";
            case Means::Conceal: return "conceal";
            case Means::Hold:    return "hold";
            case Means::Lure:    return "lure";
        }
        return "none";
    }

    /// A cooldown is waited for at most this long: past it the pack is pulled.
    constexpr uint32 COOLDOWN_WAIT_MS = 20000;
    /// The concealment outlasts the walk by this.
    constexpr uint32 CONCEAL_RESERVE_MS = 2000;
    /// The same where the walk's time counts each member's own speed and its speed abilities.
    constexpr uint32 COVERED_RESERVE_MS = 500;
    /// On such a walk a member waits only for the one that casts the concealment, this far ahead of it, and that one for the last member: the
    /// concealment reaches 30 yd.
    constexpr float COVER_AHEAD_YD = 14.0f;
    /// A cast takes the concealment off its caster for up to half a second: on the walk one is made only this far before a reach, a sped-up
    /// member's yards of that time with a margin, and a leap only over a stretch that is longer than its shortest.
    constexpr float UNCOVERED_YD = 10.0f;
    constexpr float LEAP_LEAST_YD = 15.0f;
    /// A member whose concealment a cast took walks no nearer than this to the next creature's reach until it is covered again.
    constexpr float UNCOVERED_STOP_YD = 3.0f;
    /// A speed ability that lasts at least this long is cast before the concealment is laid, a shorter one on the way's open stretch.
    constexpr float LONG_SPEED_SEC = 8.0f;
    /// The member that lured a creature drops out of its sight when a cast of the creature that strikes more than its victim has this long left:
    /// a tick of the controller and one of the member. Struck by it, the whole party is in the fight.
    constexpr uint32 LURE_CAST_LEAD_MS = 300;
    /// It is this much farther from the creature than the creature sees through what hides it: both move between the reading and the cast.
    constexpr float HIDDEN_MARGIN_YD = 1.0f;
    /// A lured creature that still fights this long after that saw the member all the same.
    constexpr uint32 LURE_FAILS_MS = 500;
    /// Of a party's speed that one member's cast gives before the concealment, this much is over before the walk begins.
    constexpr float LAYS_SEC = 0.5f;
    /// The seconds a leap over a stretch of the way takes.
    constexpr float LEAP_SEC = 1.0f;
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
    /// A patrol no pull takes that comes to the way's end as the party arrives there, or within `PATROL_CLEAR_MS` of it, is waited out at the start for
    /// at most `PATROL_WAIT_MS`: at the end the next pull waits for the patrol in its reach. Asked anew every `PATROL_LOOK_MS`.
    constexpr uint32 PATROL_CLEAR_MS = 10000;
    constexpr uint32 PATROL_WAIT_MS = 60000;
    constexpr uint32 PATROL_LOOK_MS = 500;
    /// A shelter this near to the way's end, clear of the patrols for this long after the party arrives, takes the party for the hazard: the wait for
    /// the next pull's patrol is then spent there, not at the start.
    constexpr uint32 END_SHELTER_MS = 6000;
    constexpr uint32 END_SHELTER_CLEAR_MS = 30000;
    /// The pull after the way waits at its end until no patrol comes to its creatures for this long.
    constexpr uint32 PULL_CLEAR_MS = 15000;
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

    /// Whether \a passed would notice a member at (\a x, \a y) that is not concealed.
    inline bool NoticedAt(std::vector<Passed> const& passed, float x, float y)
    {
        return std::any_of(passed.begin(), passed.end(), [&](Passed const& creature) { return std::hypot(creature.X - x, creature.Y - y) < creature.Radius; });
    }

    /// What a way under a concealment asks of it. \a CoverYd: from the way's first point to where it leaves the reach of the last of the
    /// passed; \a OpenYd: its longest stretch between two reaches, where a member may leap.
    struct Cover
    {
        float CoverYd = 0.0f;
        float OpenYd = 0.0f;
    };
    inline Cover CoverOf(std::vector<Point> const& way, std::vector<Passed> const& passed)
    {
        constexpr float STEP_YD = 0.5f;
        Cover cover;
        float yd = 0.0f, open = 0.0f;
        for (std::size_t i = 1; i < way.size(); ++i)
        {
            float const leg = YardsTo(way, i) - YardsTo(way, i - 1);
            uint32 const steps = std::max<uint32>(1, uint32(leg / STEP_YD));
            for (uint32 n = 1; n <= steps; ++n)
            {
                float const at = float(n) / float(steps);
                yd += leg / float(steps);
                if (NoticedAt(passed, way[i - 1].X + (way[i].X - way[i - 1].X) * at, way[i - 1].Y + (way[i].Y - way[i - 1].Y) * at))
                {
                    // The stretch before the first reach is walked before anybody is near.
                    if (cover.CoverYd > 0.0f)
                        cover.OpenYd = std::max(cover.OpenYd, open);
                    cover.CoverYd = yd;
                    open = 0.0f;
                }
                else
                    open += leg / float(steps);
            }
        }
        return cover;
    }

    /// The clear stretch of a way before a member: where it ends, the point of the way the member walks to from there, and its yards.
    struct Stretch
    {
        Point To;
        std::size_t Next = 0;
        float Yd = 0.0f;
    };

    /// How far a member at (\a x, \a y) on its walk to the point \a next may go along \a way unseen: to the last point, at most \a yd on, before a
    /// reach of \a passed or a jump. It ends at (\a x, \a y) itself where the member is in a reach.
    inline Stretch ClearAhead(std::vector<Point> const& way, std::size_t next, float x, float y, float z, std::vector<Passed> const& passed, float yd)
    {
        constexpr float STEP_YD = 1.0f;
        Stretch clear{ { x, y, z }, next, 0.0f };
        Point from = clear.To;
        for (float before = 0.0f; next < way.size() && before < yd && !way[next].Jump; from = way[next++])
        {
            float const leg = std::sqrt((way[next].X - from.X) * (way[next].X - from.X) + (way[next].Y - from.Y) * (way[next].Y - from.Y)
                + (way[next].Z - from.Z) * (way[next].Z - from.Z));
            for (float along = 0.0f; along <= std::min(leg, yd - before); along += STEP_YD)
            {
                float const share = leg > 0.0f ? along / leg : 0.0f;
                Point const step{ from.X + (way[next].X - from.X) * share, from.Y + (way[next].Y - from.Y) * share, from.Z + (way[next].Z - from.Z) * share };
                if (NoticedAt(passed, step.X, step.Y))
                    return clear;
                clear = { step, next, before + along };
            }
            before += leg;
        }
        return clear;
    }

    /// What a member's ready abilities give on such a walk: \a Rate times its speed from an ability without an end, \a SpeedSec seconds saved by
    /// its best one that ends, and a leap of \a LeapYd yards.
    struct Gain
    {
        float Rate = 1.0f;
        float SpeedSec = 0.0f;
        float LeapYd = 0.0f;
    };

    /// The milliseconds a member that runs \a speed yards a second takes for \a yd of a way with a ready speed ability that saves \a speedSec
    /// seconds and a leap of \a leapYd yards over a stretch of \a openYd.
    inline uint32 CoveredMs(float yd, float speed, float speedSec, float leapYd, float openYd)
    {
        float const leaps = std::min(leapYd, openYd) / speed - LEAP_SEC;
        return uint32(std::max(0.0f, yd / speed - speedSec - std::max(0.0f, leaps)) * 1000.0f);
    }

    /// The seconds an ally's speed effect of \a share for \a sec seconds saves a member that runs \a rate times its speed anyway: of two such
    /// effects the stronger one counts.
    constexpr float AllySavesSec(float share, float sec, float rate) { return sec * (std::max(rate, 1.0f + share) / rate - 1.0f); }

    /// The milliseconds one member's speed effect of \a share for \a sec seconds saves the party on a passage the dungeon's hazard hurries: the
    /// time in which the means takes effect (\a takeMs) is lost of it, and it saves nothing past the walk of \a walkMs. An effect that saves less
    /// than `HURRY_LEAST_MS` is not spent.
    constexpr uint32 HURRY_LEAST_MS = 1500;
    constexpr uint32 HurrySavesMs(float share, float sec, uint32 walkMs, uint32 takeMs)
    {
        float const runsMs = std::max(0.0f, sec * 1000.0f - float(takeMs));
        float const savesMs = std::min(runsMs * share, float(walkMs) * share / (1.0f + share));
        return savesMs >= float(HURRY_LEAST_MS) ? uint32(savesMs) : 0;
    }

    /// Whether a member's speed for the party hurries a passage by \a means whether or not the hazard is near: the party walks at its slowest
    /// member's pace, and a concealment does not last long. Members that leap (\a leaps) each have a speed of their own.
    constexpr bool Hurries(Means means, bool leaps) { return (means == Means::Conceal || means == Means::Walk) && !leaps; }

    /// Whether an open walk by \a means leaves the party's speed to a later passage before the same pull: a concealment there does not last for the
    /// walk without it (\a coverNeeds), and the ability is not ready again by then. A walk the \a hazard would meet at the party's own pace takes it.
    constexpr bool KeepsSpeed(Means means, bool coverNeeds, bool hazard) { return means == Means::Walk && coverNeeds && !hazard; }

    /// Whether the concealing member waits for that speed, \a ms after the party stood at the start: a member that cannot cast holds nobody up.
    constexpr uint32 HURRY_WAIT_MS = 1500;
    constexpr bool WaitsForHurry(uint32 ms) { return ms < HURRY_WAIT_MS; }

    /// Whether the member that lured a creature drops out of its sight now: the others are out of the reach of the creature's place and the
    /// creature would not see the member (\a hidden), or its cast on more than its victim is about to end (\a castLeftMs, below 0: none runs).
    constexpr bool DropsLure(bool othersPast, bool hidden, int32 castLeftMs)
    {
        return (othersPast && hidden) || (castLeftMs >= 0 && castLeftMs <= int32(LURE_CAST_LEAD_MS));
    }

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
    inline bool WaitsForLast(float own, float last, float aheadYd = AHEAD_YD) { return own - last > aheadYd; }

    /// Whether a passage past \a spawns lies behind a party that has passed \a passed: it led past all of them.
    inline bool LedPast(std::vector<uint64> const& passed, std::vector<uint64> const& spawns)
    {
        return std::all_of(spawns.begin(), spawns.end(), [&](uint64 spawn) { return std::find(passed.begin(), passed.end(), spawn) != passed.end(); });
    }

    /// What one means row of a passage offers now.
    struct Offer
    {
        Means Kind = Means::Walk;
        bool Tried = false;             // it failed at this passage already
        bool Caster = false;            // a living member has the ability
        uint32 ReadyMs = 0;             // until its cooldown ends, and those of the speed abilities the walk needs
        uint32 WaitMs = COOLDOWN_WAIT_MS;   // it is waited for at most this long
        uint32 LastsMs = 0;             // how long the concealment lasts
        uint32 WalkMs = 0;              // the party's walk
        uint32 ReserveMs = CONCEAL_RESERVE_MS;  // the concealment outlasts it by this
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
            if (offer.ReadyMs > offer.WaitMs)
                return "cooldown";
        }
        if (offer.Kind == Means::Conceal)
            return offer.LastsMs < offer.WalkMs + offer.ReserveMs ? "too_short" : "";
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
        uint32 WaitMs = COOLDOWN_WAIT_MS;   // the bound of the wait for the means' cooldowns
        bool Awake = false;             // a creature the party passes is in combat
        bool Fights = false;            // a member is
        bool Dead = false;              // a member died since the passage began
        uint32 Members = 0;
        uint32 Placed = 0;              // the members at the start (gather) or at the end (walk)
        bool Hazard = false;            // at the start: the dungeon's hazard comes before the party is through
        uint32 HazardMs = 0;            // the time of this step it waited for that
        bool Patrol = false;            // at the start: a patrol is at the way's end when the party arrives
        uint32 PatrolMs = 0;            // the time since it first waited for that
        bool Unsettled = false;         // at the start: a member is still damaged, and the party waits (`WaitsForHurt`)
        bool Taken = false;             // the means took effect: every member is concealed, the creature is held
        bool Exposed = false;           // walking: the concealment or the hold is over
        bool Lured = false;             // walking: a creature still fights the member that lured it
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
                if (now.Patrol && now.PatrolMs < PATROL_WAIT_MS)
                    return Result::Going;
                if (now.Members && now.Placed == now.Members && !now.Unsettled)
                    return Result::Next;
                return now.StepMs - std::min(now.StepMs, now.HazardMs + now.PatrolMs) >= GATHER_MS ? Result::TooLong : Result::Going;
            case Step::Take:
                if (now.With == Means::Walk || now.Taken)
                    return Result::Next;
                return now.StepMs >= TAKES_MS + now.WaitMs ? Result::TooLong : Result::Going;
            case Step::Walk:
                if (now.Members && now.Placed == now.Members && !now.Lured)
                    return Result::Passed;
                if (now.Exposed)
                    return Result::Unconcealed;
                return now.StepMs >= now.WalkMs + WALK_SLACK_MS ? Result::TooLong : Result::Going;
        }
        return Result::Going;
    }
}

#endif // TRINITYCORE_BOT_PASSAGE_RULES_H
