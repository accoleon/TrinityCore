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

#ifndef TRINITYCORE_BOT_PATROL_RULES_H
#define TRINITYCORE_BOT_PATROL_RULES_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <vector>

/// The decisions of the patrol lane (`BotPatrolOrders`) on plain values, so they are tested offline.
namespace BotPatrolRules
{
    struct Point
    {
        float X = 0.0f;
        float Y = 0.0f;
    };
    /// Where a patrol will be \a Sec seconds from now.
    struct TrackPoint
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Sec = 0.0f;
        float Z = 0.0f;
    };

    /// Whether the members stay with the puller although a patrol comes to where they stand: it is \a drawing a gather and has walked \a leg of its
    /// \a legs, so the fight is elsewhere in a moment. One that stands aside is left behind in the patrol's way.
    constexpr bool GoesWithPuller(bool drawing, std::size_t leg, std::size_t legs) { return drawing && leg < legs; }

    /// The patrol's place on its \a track at \a sec (its last point after the track's end), its height with it.
    inline TrackPoint PlaceAt(std::vector<TrackPoint> const& track, float sec)
    {
        for (std::size_t i = 1; i < track.size(); ++i)
            if (sec < track[i].Sec)
            {
                TrackPoint const& a = track[i - 1];
                TrackPoint const& b = track[i];
                float const f = b.Sec > a.Sec ? std::clamp((sec - a.Sec) / (b.Sec - a.Sec), 0.0f, 1.0f) : 1.0f;
                return { a.X + f * (b.X - a.X), a.Y + f * (b.Y - a.Y), sec, a.Z + f * (b.Z - a.Z) };
            }
        return track.empty() ? TrackPoint() : TrackPoint{ track.back().X, track.back().Y, sec, track.back().Z };
    }
    inline Point At(std::vector<TrackPoint> const& track, float sec)
    {
        TrackPoint const at = PlaceAt(track, sec);
        return { at.X, at.Y };
    }

    /// The point \a yd along \a way (its first point before the start, its last after the end).
    inline Point Along(std::vector<Point> const& way, float yd)
    {
        for (std::size_t i = 1; i < way.size(); ++i)
        {
            float const len = std::hypot(way[i].X - way[i - 1].X, way[i].Y - way[i - 1].Y);
            if (yd < len)
            {
                float const f = std::max(0.0f, yd) / len;
                return { way[i - 1].X + f * (way[i].X - way[i - 1].X), way[i - 1].Y + f * (way[i].Y - way[i - 1].Y) };
            }
            yd -= len;
        }
        return way.empty() ? Point() : way.back();
    }

    inline float LengthOf(std::vector<Point> const& way)
    {
        float yd = 0.0f;
        for (std::size_t i = 1; i < way.size(); ++i)
            yd += std::hypot(way[i].X - way[i - 1].X, way[i].Y - way[i - 1].Y);
        return yd;
    }

    /// Whether a party that stands \a delaySec and then walks \a way at \a speed, its last member \a tailYd behind the first,
    /// comes within \a reach of the patrol before the last one arrives.
    inline bool Meets(std::vector<Point> const& way, float speed, float tailYd, std::vector<TrackPoint> const& track, float reach, float delaySec)
    {
        constexpr float STEP_SEC = 0.5f;
        if (way.empty() || track.empty() || speed <= 0.0f)
            return false;
        float const endSec = delaySec + (LengthOf(way) + tailYd) / speed;
        for (float sec = 0.0f; sec <= endSec; sec += STEP_SEC)
        {
            Point const patrol = At(track, sec);
            float const yd = (sec - delaySec) * speed;
            for (float const behind : { 0.0f, tailYd * 0.5f, tailYd })
            {
                Point const p = Along(way, yd - behind);
                if (std::hypot(p.X - patrol.X, p.Y - patrol.Y) <= reach)
                    return true;
            }
        }
        return false;
    }

    /// How many seconds the party waits where it stands so that its walk does not meet the patrol: 0 when it does not meet it
    /// now, the shortest wait up to \a maxSec that avoids it, -1 when none does (the walk then goes on: a wait gains nothing).
    inline int32 WalkDelay(std::vector<Point> const& way, float speed, float tailYd, std::vector<TrackPoint> const& track, float reach, uint32 maxSec)
    {
        for (uint32 sec = 0; sec <= maxSec; ++sec)
            if (!Meets(way, speed, tailYd, track, reach, float(sec)))
                return int32(sec);
        return -1;
    }

    // ---- the stand of a fight ----

    /// How near a patrol that is no part of the pull may come to a fight's stand, in yards from the stand: the members stand
    /// round it within \a spreadYd, and the patrol sees one of them at \a aggroYd (centre to centre); the tank stops up to
    /// \a shortYd short of the stand once the pack is on it, and the party's area damage reaches \a areaYd round it. \a marginYd more.
    constexpr float StandReach(float aggroYd, float spreadYd, float shortYd, float areaYd, float marginYd)
    {
        return marginYd + std::max(spreadYd + aggroYd, shortYd + areaYd);
    }

    /// How near a patrol comes to a stand before it notices a member that fights round the tank there.
    constexpr float NoticeReach(float aggroYd, float spreadYd, float marginYd)
    {
        return aggroYd + spreadYd + marginYd;
    }

    /// The nearest a patrol on \a track comes to (\a x, \a y) from \a fromSec to \a toSec where it \a sees it, and when; `Yd` negative: never.
    struct Nearest
    {
        float Yd = -1.0f;
        float Sec = 0.0f;
    };
    template <class Sees>
    Nearest NearestOf(std::vector<TrackPoint> const& track, float x, float y, float fromSec, float toSec, Sees&& sees)
    {
        constexpr float STEP_SEC = 2.0f;
        Nearest out;
        if (track.empty())
            return out;
        for (float sec = std::max(0.0f, fromSec); sec <= toSec; sec += STEP_SEC)
        {
            TrackPoint const at = PlaceAt(track, sec);
            float const yd = std::hypot(at.X - x, at.Y - y);
            if ((out.Yd < 0.0f || yd < out.Yd) && sees(at))
                out = { yd, sec };
        }
        return out;
    }

    /// The chance that a patrol which comes within \a yd of a stand joins the fight there, where the stand found no clear place: certain
    /// where it notices the members (\a noticeYd), none beyond the stand's reach (\a reachYd, `StandReach`), falling evenly between.
    inline float StandChance(float yd, float noticeYd, float reachYd)
    {
        if (yd < 0.0f)
            return 0.0f;
        return reachYd <= noticeYd ? (yd <= noticeYd ? 1.0f : 0.0f) : std::clamp((reachYd - yd) / (reachYd - noticeYd), 0.0f, 1.0f);
    }

    /// The part of the patrols forecast to meet a gather that join its fight: the party holds for one on its way, and the tank moves the
    /// fight off a walk that comes near (`MovesFight`), which the forecast's course does not hold.
    constexpr float FORECAST_JOINS = 0.25f;
    constexpr float JoinChance(float meets) { return meets * FORECAST_JOINS; }

    /// The chance from which a creature that may join counts as one that does.
    constexpr float LIKELY_CHANCE = 0.5f;
    constexpr bool LikelyJoins(float chance) { return chance >= LIKELY_CHANCE; }

    /// Whether a step of the tank at its stand is taken as to the patrols: \a hereSec and \a thereSec, when one first notices the fight where it
    /// stands and where the step ends (-1: none does). No step leads to a place a patrol comes to; where it already stands in such
    /// a place a step leads to one reached later, out of a ground area (\a leaves) also to one reached no sooner.
    constexpr bool StepKeepsClear(float hereSec, float thereSec, bool leaves)
    {
        return thereSec < 0.0f || (hereSec >= 0.0f && (leaves ? thereSec >= hereSec : thereSec > hereSec));
    }

    /// How long the tank stays at a creature the party kills where it stands, the walk away from it included.
    constexpr float STAY_SEC = 12.0f;
    /// Until when a stand's patrols are looked at: to the end of the fight (\a untilSec), or, while such a creature lives (\a stays), to the end of
    /// that stay. Its place need not be clear for the whole fight: the tank leaves it after the kill, and before the patrol comes.
    constexpr float LookEnd(float fromSec, float untilSec, bool stays)
    {
        return stays && fromSec + STAY_SEC < untilSec ? fromSec + STAY_SEC : untilSec;
    }

    /// What a fight does about a patrol that comes to it: nothing comes, it moves to a clear place, a member holds the patrol, or
    /// neither can be done and the party takes it on.
    enum class FightAnswer : uint8 { Stays, Moves, Holds, Takes };
    constexpr FightAnswer AnswerOf(float hereSec, bool clearPlace, bool canHold)
    {
        return hereSec < 0.0f ? FightAnswer::Stays : clearPlace ? FightAnswer::Moves : canHold ? FightAnswer::Holds : FightAnswer::Takes;
    }

    /// Whether a creature walks far enough on \a track to come to a stand: one that stays within \a yd of where it is now is judged
    /// as a standing creature is.
    inline bool Roams(std::vector<TrackPoint> const& track, float yd)
    {
        return std::any_of(track.begin(), track.end(), [&](TrackPoint const& point)
        {
            return std::hypot(point.X - track.front().X, point.Y - track.front().Y) > yd;
        });
    }

    /// Whether a patrol now at \a at is watched for a fight at \a place that the tank, at \a tank, still walks to: it is within
    /// \a searchYd of either. The walk to a gather's stand is longer than the search.
    inline bool Watched(Point at, Point tank, Point place, float searchYd)
    {
        return std::min(std::hypot(at.X - tank.X, at.Y - tank.Y), std::hypot(at.X - place.X, at.Y - place.Y)) <= searchYd;
    }

    /// The first second from \a fromSec to \a toSec at which the patrol on \a track stands within \a reach of (\a x, \a y) and
    /// \a sees(its place); -1 when none.
    template <class Sees>
    float FirstReach(std::vector<TrackPoint> const& track, float x, float y, float reach, float fromSec, float toSec, Sees&& sees)
    {
        constexpr float STEP_SEC = 2.0f;
        if (track.empty())
            return -1.0f;
        for (float sec = std::max(0.0f, fromSec); sec <= toSec; sec += STEP_SEC)
        {
            TrackPoint const at = PlaceAt(track, sec);
            if (std::hypot(at.X - x, at.Y - y) <= reach && sees(at))
                return sec;
        }
        return -1.0f;
    }

    /// How likely a patrol comes to a gather, and the second of the gather (from the contact with its first pack) it does.
    struct Coming
    {
        float Chance = 0.0f;
        float Sec = 0.0f;
        float FirstSec = -1.0f;     // the first second from now at which it comes at any pace; -1: at none
    };

    /// A party's course to its fight: \a Way from the tank's place over the packs to the stand, each point's `Sec` the yards walked to it;
    /// the first pack at \a LeadYd; the last member \a TailYd behind the tank; the fight \a FightSec long from the first contact.
    struct GatherCourse
    {
        std::vector<TrackPoint> Way;
        float LeadYd = 0.0f;
        float TailYd = 0.0f;
        float FightSec = 0.0f;

        void Add(float x, float y, float z)
        {
            Way.push_back({ x, y, Way.empty() ? 0.0f : Way.back().Sec + std::hypot(x - Way.back().X, y - Way.back().Y), z });
        }
        float Yards() const { return Way.empty() ? 0.0f : Way.back().Sec; }
    };

    /// The chance that the patrol on \a track meets the party on its \a course: the share of the \a paces (yards a second; how fast a tank gathers
    /// is not known before) at which it comes within \a walkReach of a member on the way, or within \a standReach of the stand before the
    /// fight ends, and \a sees(its place, the party's).
    template <class Sees>
    Coming Comes(GatherCourse const& course, std::vector<TrackPoint> const& track, float walkReach, float standReach, std::initializer_list<float> paces, Sees&& sees)
    {
        constexpr float STEP_SEC = 1.0f;
        constexpr int32 TAIL_POINTS = 4;
        Coming out;
        if (course.Way.empty() || track.empty() || !paces.size())
            return out;
        float const yards = course.Yards();
        uint32 met = 0;
        float sum = 0.0f;
        for (float const pace : paces)
        {
            float const lead = course.LeadYd / pace;
            float const end = std::max(lead + course.FightSec, yards / pace);
            bool comes = false;
            for (float sec = 0.0f; sec <= end && !comes; sec += STEP_SEC)
            {
                TrackPoint const patrol = PlaceAt(track, sec);
                auto const near = [&](TrackPoint const& at, float reach) { return std::hypot(at.X - patrol.X, at.Y - patrol.Y) <= reach && sees(patrol, at); };
                float const head = sec * pace;
                comes = head >= yards && near(course.Way.back(), standReach);
                for (int32 k = 0; k <= TAIL_POINTS && !comes; ++k)
                    if (float const at = head - course.TailYd * float(k) / float(TAIL_POINTS); at >= 0.0f && at <= yards)
                        comes = near(PlaceAt(course.Way, at), walkReach);
                if (comes)
                {
                    sum += std::max(0.0f, sec - lead);
                    out.FirstSec = out.FirstSec < 0.0f ? sec : std::min(out.FirstSec, sec);
                }
            }
            met += comes ? 1 : 0;
        }
        out.Chance = float(met) / float(paces.size());
        out.Sec = met ? sum / float(met) : 0.0f;
        return out;
    }

    /// The walk of \a track as it is \a sec from now.
    inline std::vector<TrackPoint> Later(std::vector<TrackPoint> const& track, float sec)
    {
        std::vector<TrackPoint> out;
        if (track.empty())
            return out;
        out.push_back(PlaceAt(track, sec));
        out.back().Sec = 0.0f;
        for (TrackPoint const& point : track)
            if (point.Sec > sec)
                out.push_back({ point.X, point.Y, point.Sec - sec, point.Z });
        return out;
    }

    /// The first \a sec seconds of the walk \a track.
    inline std::vector<TrackPoint> FirstSeconds(std::vector<TrackPoint> const& track, float sec)
    {
        std::vector<TrackPoint> out;
        for (TrackPoint const& point : track)
        {
            if (point.Sec >= sec && !out.empty())
            {
                out.push_back(PlaceAt(track, sec));
                break;
            }
            out.push_back(point);
        }
        return out;
    }

    /// How many seconds a party waits before its gather on \a course so that no patrol of \a tracks (each with its reach on the way and at the
    /// stand) comes to it at any of the \a paces: 0 when none comes now, -1 when no wait up to \a maxSec avoids them all (the
    /// projection then counts them) or one comes to the place the party waits at first. Patrols that come at some of the paces only are waited for up
    /// to \a partSec: such a one mostly passes the party by, and a long wait costs it more.
    struct Patrol
    {
        std::vector<TrackPoint> Track;
        float WalkReach = 0.0f;
        float StandReach = 0.0f;
        float PackReach = 0.0f;     // how near it may come to a creature the party strikes (a strike round that one hits it); 0: not asked
    };
    template <class Sees>
    int32 GatherDelay(GatherCourse const& course, std::vector<Patrol> const& patrols, std::initializer_list<float> paces, uint32 maxSec, uint32 partSec, Sees&& sees)
    {
        if (partSec < maxSec && std::none_of(patrols.begin(), patrols.end(), [&](Patrol const& patrol)
            { return Comes(course, patrol.Track, patrol.WalkReach, patrol.StandReach, paces, sees).Chance >= 1.0f; }))
            maxSec = partSec;
        for (uint32 sec = 0; sec <= maxSec; sec += 2)
        {
            if (sec && !course.Way.empty() && std::any_of(patrols.begin(), patrols.end(), [&](Patrol const& patrol)
                {
                    TrackPoint const at = PlaceAt(patrol.Track, float(sec));
                    return std::hypot(at.X - course.Way.front().X, at.Y - course.Way.front().Y) <= patrol.StandReach && sees(at, course.Way.front());
                }))
                return -1;
            if (std::none_of(patrols.begin(), patrols.end(), [&](Patrol const& patrol)
                { return Comes(course, Later(patrol.Track, float(sec)), patrol.WalkReach, patrol.StandReach, paces, sees).Chance > 0.0f; }))
                return int32(sec);
        }
        return -1;
    }

    /// Whether a gather begins its wait for a patrol where the tank is: its first pack is no farther than this, or the patrol is met within so many
    /// seconds. Farther off it walks on and asks again: how fast it walks makes the more difference the longer the way is, so a wait asked early is
    /// longer than one asked near.
    constexpr float WAIT_NEAR_YD = 64.0f;
    constexpr float WAIT_NEAR_SEC = 12.0f;
    constexpr bool WaitsHere(float leadYd, float meetSec)
    {
        return leadYd <= WAIT_NEAR_YD || (meetSec >= 0.0f && meetSec <= WAIT_NEAR_SEC);
    }

    /// A line of places as a way: each point's `Sec` the yards walked to it.
    inline std::vector<TrackPoint> WayOf(std::vector<TrackPoint> points)
    {
        for (std::size_t i = 0; i < points.size(); ++i)
            points[i].Sec = i ? points[i - 1].Sec + std::hypot(points[i].X - points[i - 1].X, points[i].Y - points[i - 1].Y) : 0.0f;
        return points;
    }

    /// Places of the walk \a track at most \a yd apart, its own points among them.
    inline std::vector<TrackPoint> Spread(std::vector<TrackPoint> const& track, float yd)
    {
        std::vector<TrackPoint> out;
        for (std::size_t i = 0; i < track.size(); ++i)
        {
            TrackPoint const& to = track[i];
            if (out.empty())
            {
                out.push_back(to);
                continue;
            }
            TrackPoint const from = track[i - 1];
            float const len = std::hypot(to.X - from.X, to.Y - from.Y);
            uint32 const steps = uint32(std::ceil(len / std::max(1.0f, yd)));
            for (uint32 k = 1; k <= steps; ++k)
            {
                float const f = float(k) / float(steps);
                out.push_back({ from.X + f * (to.X - from.X), from.Y + f * (to.Y - from.Y), from.Sec + f * (to.Sec - from.Sec), from.Z + f * (to.Z - from.Z) });
            }
        }
        return out;
    }

    /// Adds to \a points the straight walk from their last one toward \a target up to \a yd from it; nothing when that is as near.
    inline void WalkUpTo(std::vector<TrackPoint>& points, TrackPoint target, float yd)
    {
        if (points.empty())
            return;
        TrackPoint const from = points.back();
        float const far = std::hypot(target.X - from.X, target.Y - from.Y);
        if (far <= yd)
            return;
        float const f = (far - yd) / far;
        points.push_back({ from.X + f * (target.X - from.X), from.Y + f * (target.Y - from.Y), 0.0f, from.Z + f * (target.Z - from.Z) });
    }

    /// The walk of a tank that fetches a pack: along \a Out to where it draws, \a DrawSec there until the pack is on it, and back with it
    /// (`WayOf`; an empty way takes no time).
    struct Fetch
    {
        std::vector<TrackPoint> Out;
        float DrawSec = 0.0f;
        std::vector<TrackPoint> Back;
        float PackYd = 0.0f;        // how far behind the tank the last of the pack runs on the way back
        float EscortYd = 0.0f;      // how far behind it the member walks that goes with it (0: it goes alone)

        float Seconds(float pace) const
        {
            return ((Out.empty() ? 0.0f : Out.back().Sec) + (Back.empty() ? 0.0f : Back.back().Sec)) / pace + DrawSec;
        }
        /// Where the tank is \a sec after it set out at \a pace.
        TrackPoint PlaceOf(float sec, float pace) const
        {
            float const outSec = Out.empty() ? 0.0f : Out.back().Sec / pace;
            if (!Out.empty() && (sec < outSec || Back.empty()))
                return PlaceAt(Out, sec * pace);
            return PlaceAt(Back, std::max(0.0f, sec - outSec - DrawSec) * pace);
        }
        /// Whether the tank is on the way back \a sec after it set out.
        bool Returns(float sec, float pace) const { return !Back.empty() && sec >= (Out.empty() ? 0.0f : Out.back().Sec / pace) + DrawSec; }
    };

    /// How a tank that stands \a delaySec and then walks \a fetch at \a pace passes \a patrols where they \a sees it: `ClearYd` the least yards it, the
    /// pack at its heels and its escort have outside the reach of one (negative: inside), the patrol `By`; `MeetSec` the first second, counted from
    /// now, inside one's (-1: never). \a untilMet: the search ends there.
    struct Passing
    {
        float ClearYd = std::numeric_limits<float>::max();
        float MeetSec = -1.0f;
        std::size_t By = 0;
        bool Met() const { return MeetSec >= 0.0f; }
    };
    template <class Sees>
    Passing PassingOf(Fetch const& fetch, std::vector<Patrol> const& patrols, float pace, float delaySec, Sees&& sees, bool untilMet = false)
    {
        constexpr float STEP_SEC = 0.5f;
        constexpr float LOOK_YD = 15.0f;        // sight is asked only this near a reach
        Passing out;
        if ((fetch.Out.empty() && fetch.Back.empty()) || pace <= 0.0f)
            return out;
        float const seconds = fetch.Seconds(pace);
        for (float sec = 0.0f; sec <= seconds; sec += STEP_SEC)
        {
            TrackPoint const tank = fetch.PlaceOf(sec, pace);
            float const packSec = sec - fetch.PackYd / pace;
            bool const packFollows = fetch.PackYd > 0.0f && fetch.Returns(packSec, pace);
            float const escortSec = sec - fetch.EscortYd / pace;
            bool const escorted = fetch.EscortYd > 0.0f && escortSec >= 0.0f;
            TrackPoint const pack = packFollows ? fetch.PlaceOf(packSec, pace) : tank;
            TrackPoint const escort = escorted ? fetch.PlaceOf(escortSec, pace) : tank;
            for (std::size_t i = 0; i < patrols.size(); ++i)
            {
                Patrol const& patrol = patrols[i];
                if (patrol.Track.empty())
                    continue;
                TrackPoint const at = PlaceAt(patrol.Track, delaySec + sec);
                TrackPoint nearest = tank;
                float clear = std::hypot(at.X - tank.X, at.Y - tank.Y) - patrol.WalkReach;
                auto const also = [&](TrackPoint const& place, float reach)
                {
                    if (float const yd = std::hypot(at.X - place.X, at.Y - place.Y) - reach; yd < clear)
                    {
                        clear = yd;
                        nearest = place;
                    }
                };
                if (packFollows && patrol.PackReach > 0.0f)
                    also(pack, patrol.PackReach);
                if (escorted)
                    also(escort, patrol.WalkReach);
                if (clear >= out.ClearYd || (clear <= LOOK_YD && !sees(at, nearest)))
                    continue;
                out.ClearYd = clear;
                out.By = i;
                if (clear <= 0.0f && !out.Met())
                    out.MeetSec = delaySec + sec;
                if (untilMet && out.Met())
                    return out;
            }
        }
        return out;
    }

    /// How many seconds a tank waits where it stands before it fetches a pack, so that at each of \a paces one of the ways back leads it past
    /// every patrol (\a fetches: the same walk with each of them): 0 when it need not wait, -1 when no wait up to \a maxSec helps or a
    /// patrol comes to the place it waits at first. \a walked receives which of \a fetches is free then.
    template <class Sees>
    int32 FetchDelay(std::vector<Fetch> const& fetches, std::vector<Patrol> const& patrols, std::initializer_list<float> paces, uint32 maxSec, Sees&& sees,
        std::size_t* walked = nullptr)
    {
        if (fetches.empty())
            return -1;
        TrackPoint const here = fetches.front().Out.empty() ? fetches.front().PlaceOf(0.0f, 1.0f) : fetches.front().Out.front();
        for (uint32 sec = 0; sec <= maxSec; ++sec)
        {
            if (sec && std::any_of(patrols.begin(), patrols.end(), [&](Patrol const& patrol)
                {
                    TrackPoint const at = PlaceAt(patrol.Track, float(sec));
                    return !patrol.Track.empty() && std::hypot(at.X - here.X, at.Y - here.Y) <= patrol.WalkReach && sees(at, here);
                }))
                return -1;
            auto const free = std::find_if(fetches.begin(), fetches.end(), [&](Fetch const& fetch)
                {
                    return std::all_of(paces.begin(), paces.end(), [&](float pace) { return !PassingOf(fetch, patrols, pace, float(sec), sees, true).Met(); });
                });
            if (free != fetches.end())
            {
                if (walked)
                    *walked = std::size_t(free - fetches.begin());
                return int32(sec);
            }
        }
        return -1;
    }

    /// The wait of a fetch that no wait leads past every patrol: the one up to \a maxSec whose way passes farthest from them, a longer one only for
    /// `BETTER_YD` more, and none that lets a patrol come to the place the tank waits at.
    template <class Sees>
    uint32 FetchFarthest(std::vector<Fetch> const& fetches, std::vector<Patrol> const& patrols, float pace, uint32 maxSec, Sees&& sees)
    {
        constexpr float BETTER_YD = 2.0f;
        if (fetches.empty())
            return 0;
        TrackPoint const here = fetches.front().Out.empty() ? fetches.front().PlaceOf(0.0f, 1.0f) : fetches.front().Out.front();
        uint32 best = 0;
        float bestYd = std::numeric_limits<float>::lowest();
        for (uint32 sec = 0; sec <= maxSec; ++sec)
        {
            if (sec && std::any_of(patrols.begin(), patrols.end(), [&](Patrol const& patrol)
                {
                    TrackPoint const at = PlaceAt(patrol.Track, float(sec));
                    return !patrol.Track.empty() && std::hypot(at.X - here.X, at.Y - here.Y) <= patrol.WalkReach && sees(at, here);
                }))
                break;
            float farthest = std::numeric_limits<float>::lowest();
            for (Fetch const& fetch : fetches)
                farthest = std::max(farthest, PassingOf(fetch, patrols, pace, float(sec), sees).ClearYd);
            if (farthest >= bestYd + BETTER_YD || !sec)
            {
                best = sec;
                bestYd = farthest;
            }
        }
        return best;
    }

    /// How many of the \a leftSec seconds a tank may still wait are spent on such a wait: the patrol notices it all the same, so of a wait of
    /// \a wholeSec only the first `FARTHEST_SEC` are worth it.
    constexpr uint32 FARTHEST_SEC = 15;
    constexpr uint32 FarthestSec(uint32 leftSec, uint32 wholeSec)
    {
        uint32 const waitedSec = wholeSec > leftSec ? wholeSec - leftSec : 0;
        return waitedSec >= FARTHEST_SEC ? 0 : std::min(leftSec, FARTHEST_SEC - waitedSec);
    }

    /// How near the whole walk \a track of a patrol leads to \a at, wherever on it the patrol is now.
    inline float WalkYd(std::vector<TrackPoint> const& track, TrackPoint const& at)
    {
        float nearest = std::numeric_limits<float>::max();
        for (std::size_t i = 0; i < track.size(); ++i)
        {
            TrackPoint const& a = track[i];
            TrackPoint const& b = track[i + 1 < track.size() ? i + 1 : i];
            float const dx = b.X - a.X, dy = b.Y - a.Y;
            float const long2 = dx * dx + dy * dy;
            float const share = long2 > 0.0f ? std::clamp(((at.X - a.X) * dx + (at.Y - a.Y) * dy) / long2, 0.0f, 1.0f) : 0.0f;
            nearest = std::min(nearest, std::hypot(a.X + share * dx - at.X, a.Y + share * dy - at.Y));
        }
        return nearest;
    }

    /// Whether \a at lies in the reach of a patrol (its `StandReach`) at some time of its whole walk.
    inline bool OnWalk(std::vector<Patrol> const& patrols, TrackPoint const& at)
    {
        return std::any_of(patrols.begin(), patrols.end(), [&](Patrol const& patrol) { return WalkYd(patrol.Track, at) <= patrol.StandReach; });
    }

    /// Whether \a way comes onto the walk of one of \a patrols.
    inline bool CrossesWalk(std::vector<Patrol> const& patrols, std::vector<TrackPoint> const& way)
    {
        std::vector<TrackPoint> const points = Spread(way, 5.0f);
        return std::any_of(points.begin(), points.end(), [&](TrackPoint const& at) { return OnWalk(patrols, at); });
    }

    /// Where the party waits while its tank fetches a pack by \a out across a patrol's walk. Where no patrol comes to \a here, the place it is at as the
    /// tank sets out, on its whole walk and it is \a clear: the farthest place along \a out with nothing but such places before it, so that a long
    /// way to the pack does not part the party from its tank; else on the first of \a backs (the ways from the draw to the stand) that leaves such a
    /// place: the one nearest the draw with nothing but such places between it and the stand, so that the pack comes to the party from the draw's
    /// side and the party is ahead of it. Not set when there is none, and when \a out and one of \a backs keep off every walk: the party goes with
    /// the tank then.
    struct WaitPlace
    {
        bool Set = false;
        TrackPoint At;
        float WayYd = 0.0f;     // how far along the tank's way out it lies; 0: the party does not go with the tank to it
    };
    template <class Clear>
    WaitPlace PartyPlace(TrackPoint const& here, std::vector<std::vector<TrackPoint>> const& backs, std::vector<TrackPoint> const& out,
        std::vector<Patrol> const& patrols, Clear&& clear)
    {
        constexpr float STEP_YD = 5.0f;
        if (!CrossesWalk(patrols, out) && !std::all_of(backs.begin(), backs.end(), [&](std::vector<TrackPoint> const& back) { return CrossesWalk(patrols, back); }))
            return {};
        auto const free = [&](TrackPoint const& at) { return !OnWalk(patrols, at) && clear(at); };
        if (free(here))
        {
            WaitPlace place{ true, here };
            TrackPoint last = here;
            float wayYd = 0.0f;
            for (TrackPoint const& at : Spread(out, STEP_YD))
            {
                if (!free(at))
                    break;
                wayYd += std::hypot(at.X - last.X, at.Y - last.Y);
                last = at;
                place = { true, at, wayYd };
            }
            return place;
        }
        for (std::vector<TrackPoint> const& back : backs)
        {
            WaitPlace place;
            std::vector<TrackPoint> const points = Spread(back, STEP_YD);
            for (std::size_t i = points.size(); i-- > 0 && free(points[i]);)
                place = { true, points[i] };
            if (place.Set)
                return place;
        }
        return {};
    }

    /// Whether a place \a drawYd from where the tank draws the pack leaves it out of its healer's reach there: the party goes with it then, and the
    /// tank picks a time for the draw at which no patrol meets the members behind it either.
    constexpr bool PartsParty(float drawYd)
    {
        constexpr float HEALER_REACH_YD = 40.0f;
        return drawYd > HEALER_REACH_YD;
    }

    /// Whether a tank with \a leftYd of its way to the party's place left lets a patrol go by there; before that it walks on.
    constexpr bool HoldsOnWay(float leftYd)
    {
        constexpr float NEAR_PLACE_YD = 35.0f;
        return leftYd <= NEAR_PLACE_YD;
    }

    /// Whether a fetch planned to begin at \a from is still the one a tank at \a at waits for: it \a holds and has not left the place.
    inline bool KeepsFetch(bool holds, TrackPoint const& from, TrackPoint const& at)
    {
        constexpr float MOVED_YD = 3.0f;
        return holds && std::hypot(from.X - at.X, from.Y - at.Y) <= MOVED_YD;
    }

    /// What a pull that has waited \a waitedMs for the patrols may still wait, of \a maxMs. A wait that runs (\a waits) was begun because its end lies
    /// within \a maxMs; the patrol comes by up to WAIT_LATE_MS later than its walk was read, and a wait given up before its end sends the tank out as it
    /// passes.
    constexpr uint32 WAIT_LATE_MS = 3000;
    constexpr uint32 WaitLeftMs(bool waits, uint32 waitedMs, uint32 maxMs)
    {
        uint32 const endMs = maxMs + (waits ? WAIT_LATE_MS : 0);
        return waitedMs < endMs ? endMs - waitedMs : 0;
    }

    /// The way back a tank takes among those that leave \a clearYd, listed the preferred first: the first that passes every patrol `BACK_WANTS_YD`
    /// outside its reach (the pack on the tank changes its pace, and its members walk beside it), else the one that passes farthest from them.
    /// The vector's size for an empty list.
    constexpr float BACK_WANTS_YD = 5.0f;
    inline std::size_t PickBack(std::vector<float> const& clearYd)
    {
        std::size_t best = clearYd.size();
        for (std::size_t i = 0; i < clearYd.size(); ++i)
        {
            if (clearYd[i] >= BACK_WANTS_YD)
                return i;
            if (best == clearYd.size() || clearYd[i] > clearYd[best])
                best = i;
        }
        return best;
    }

    /// Whether a walk of the puller that is no pull looks for the patrols on it: it need not while it fights, except where the fight is the
    /// members' alone and it walks on out of it (\a attacked: a creature is on the puller itself).
    constexpr bool WalkLooks(bool fights, bool walksOn, bool attacked) { return !fights || (walksOn && !attacked); }

    /// The tank's fight as the rule that moves it off a patrol's walk reads it.
    struct FightView
    {
        bool Keystone = false;
        bool Boss = false;          // an encounter's fight
        bool Draws = false;         // it walks a gather
        bool Fought = false;        // a creature answers the fight: a combat flag alone is no fight
        bool Opens = false;         // it is on its way to a creature of its pull that does not fight yet
    };
    /// Whether the fight is moved off the patrols' walks. A pull that is opened is carried through: the tank is not walked off a
    /// creature it goes to, and a combat nobody answers has no stand.
    constexpr bool MovesFight(FightView const& fight)
    {
        return fight.Keystone && fight.Fought && !fight.Boss && !fight.Draws && !fight.Opens;
    }

    /// Whether the spot chosen off a patrol's walk is still this fight's: the rule has moved the fight without a break since it was chosen, and
    /// the spot is within \a maxYd of the tank. A later fight elsewhere chooses its own.
    constexpr bool KeepsSpot(bool moves, bool laneOn, float spotYd, float maxYd)
    {
        return moves && laneOn && spotYd <= maxYd;
    }

    /// Whether a pull may still wait for a patrol: nobody of the party fights (\a memberFights: anything but what the pull before left, which
    /// the party kills while it waits), nothing of the pull is drawn, and it is no encounter's.
    constexpr bool DrawWaits(bool keystone, bool memberFights, bool drawn, bool boss)
    {
        return keystone && !memberFights && !drawn && !boss;
    }

    /// When a fight's watch ends: \a fightSec after the tank is at its place, by the straight walk (\a fromSec) or over what it draws
    /// before (\a lateSec), whichever is later.
    constexpr float WatchEnd(float fromSec, float lateSec, float fightSec)
    {
        return (lateSec > fromSec ? lateSec : fromSec) + fightSec;
    }

    /// The first \a maxYd of \a way.
    inline std::vector<Point> FirstOf(std::vector<Point> const& way, float maxYd)
    {
        std::vector<Point> out;
        float yd = 0.0f;
        for (std::size_t i = 0; i < way.size(); ++i)
        {
            float const len = i ? std::hypot(way[i].X - way[i - 1].X, way[i].Y - way[i - 1].Y) : 0.0f;
            if (yd + len > maxYd)
            {
                out.push_back(Along(way, maxYd));
                break;
            }
            yd += len;
            out.push_back(way[i]);
        }
        return out;
    }

    /// \a way walked to its end and back to its start.
    inline std::vector<Point> OutAndBack(std::vector<Point> way)
    {
        for (std::size_t i = way.size(); i-- > 1;)
            way.push_back(way[i - 1]);
        return way;
    }

    /// What a member on its run back does about the patrols: it walks on, stands until one has gone by, or goes back along its way.
    enum class RunBack : uint8 { Goes, Holds, Back };
    /// \a meetsNear: one comes to it on the next yards of the way; \a meetsFar: one does farther along it too; \a comes: one comes to the
    /// place it stands at; \a waitedMs of \a maxMs are spent. A walking member stops for a near one only, and a member that stands
    /// (\a held) walks on once the far look is clear: a patrol at the edge of one look does not stop and start it in turn.
    constexpr RunBack RunBackOf(bool meetsNear, bool meetsFar, bool held, bool comes, uint32 waitedMs, uint32 maxMs)
    {
        bool const meets = meetsNear || (held && meetsFar);
        return !meets || waitedMs >= maxMs ? RunBack::Goes : comes ? RunBack::Back : RunBack::Holds;
    }

    /// The chance that a creature that stands \a yd from a fight's stand is woken by it: certain inside its aggro radius \a aggroYd, none where
    /// neither a member \a spreadYd from the stand is noticed nor one's area damage of \a areaYd reaches, falling evenly between.
    inline float WakeChance(float yd, float aggroYd, float spreadYd, float areaYd)
    {
        float const none = spreadYd + std::max(aggroYd, areaYd);
        return none <= aggroYd ? (yd <= aggroYd ? 1.0f : 0.0f) : std::clamp((none - yd) / (none - aggroYd), 0.0f, 1.0f);
    }

    /// The stand among \a reachedSec, the second a patrol first reaches each one (-1: none does while the fight lasts), listed
    /// the preferred first: the first no patrol reaches, else the one reached last, the first of equals. The vector's size
    /// for an empty list.
    inline std::size_t PickStand(std::vector<float> const& reachedSec)
    {
        std::size_t best = reachedSec.size();
        for (std::size_t i = 0; i < reachedSec.size(); ++i)
        {
            if (reachedSec[i] < 0.0f)
                return i;
            if (best == reachedSec.size() || reachedSec[i] > reachedSec[best])
                best = i;
        }
        return best;
    }

    /// Where a member stands while a patrol on \a track comes to it and no point beside the tank at \a tank is free of it: the point on the ring of
    /// \a ringYd round the tank, or the tank's own (ring 0), that the track stays farthest from for \a horizonSec and that \a open lets it
    /// stand at. Not set when none is \a gainYd farther from the track than \a here.
    struct FarPlace
    {
        bool Set = false;
        Point At;
        float Yd = 0.0f;
    };
    template <class Open>
    FarPlace FarthestPlace(std::vector<TrackPoint> const& track, Point tank, Point here, float ringYd, float horizonSec, float gainYd, Open&& open)
    {
        constexpr uint32 BEARINGS = 12;
        auto const yardsAt = [&](Point at) { return NearestOf(track, at.X, at.Y, 0.0f, horizonSec, [](TrackPoint const&) { return true; }).Yd; };
        FarPlace best;
        if (track.empty())
            return best;
        best.Yd = yardsAt(here) + gainYd;
        for (uint32 i = 0; i <= BEARINGS; ++i)
        {
            float const ring = i ? ringYd : 0.0f;
            float const angle = float(2.0 * M_PI) * float(i) / float(BEARINGS);
            Point const at{ tank.X + ring * std::cos(angle), tank.Y + ring * std::sin(angle) };
            if (float const yd = yardsAt(at); yd >= best.Yd && open(at))
                best = { true, at, yd };
        }
        return best;
    }

    /// Whether the wait for a patrol that reaches the planned fight ends: it walks away and is back only after \a needMs. On a
    /// \a keystone clock also once it turned away while the pull waited for it (its way back is never longer than then), or
    /// when it is back no sooner than half of that. There a patrol out of reach (\a clear) that walks toward the fight and comes into its
    /// reach only after that half is not waited for either: a wait until it has passed is as long as the time it leaves.
    constexpr bool WaitEnds(bool away, bool clear, uint32 returnMs, uint32 needMs, bool waitedForIt, bool keystone)
    {
        bool const half = keystone && returnMs >= needMs / 2;
        return (away && (returnMs >= needMs || half || (keystone && waitedForIt))) || (clear && half);
    }
}

#endif // TRINITYCORE_BOT_PATROL_RULES_H
