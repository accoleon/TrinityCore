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

#ifndef TRINITYCORE_BOT_WAY_RULES_H
#define TRINITYCORE_BOT_WAY_RULES_H

#include "BotPatrolRules.h"
#include "BotPullApproach.h"
#include "Define.h"
#include <algorithm>
#include <cmath>
#include <vector>

/// The way of a member that is not the puller past the creatures nobody has pulled (`BotWayOrders`), on plain values so it is
/// tested offline: where a walk comes within a creature's aggro radius, a patrol's where it will be by then, and the point to
/// walk to first so that it does not.
namespace BotWayRules
{
    using Track = std::vector<BotPatrolRules::TrackPoint>;

    /// The yards every walk of the bots keeps beyond the aggro radius of a standing creature and of a patrol (its place at a time is an
    /// estimate): what the walk strays from its line and the creature steps.
    constexpr float MARGIN_YD = 2.0f;
    constexpr float PATROL_MARGIN_YD = 3.0f;
    /// A creature this much higher or lower than the walk does not aggro on it.
    constexpr float FLOOR_YD = 8.0f;
    constexpr float STEP_YD = 1.0f;
    /// A walk that starts within a creature's radius meets it only when it comes this much nearer.
    constexpr float CLOSER_YD = 0.5f;
    /// The walk is tested this far ahead: a creature farther along is likely pulled, or walked on, by the time the member comes there.
    constexpr float LOOK_YD = 40.0f;
    /// A member with no way round walks on up to this distance before the meeting and stands there.
    constexpr float HOLD_YD = 8.0f;
    /// A member with no way round stands at most this long, then the creature is let go for the next time span: the party needs it
    /// at the fight.
    constexpr uint32 HOLD_MAX_MS = 6000;
    /// A place to stand is free of every patrol for this long.
    constexpr float STAND_FREE_SEC = 8.0f;
    constexpr uint32 LET_GO_MS = 10000;

    /// A creature nobody has pulled: its aggro radius with the margin and its walk from now on (one point when it stands).
    struct Body
    {
        uint64 Id = 0;
        float Radius = 0.0f;
        Track Places;

        bool Walks() const { return Places.size() > 1; }
        float Margin() const { return Walks() ? PATROL_MARGIN_YD : MARGIN_YD; }
    };

    struct Step
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };

    /// The first place of a walk within a creature's radius.
    struct Meeting
    {
        int32 Body = -1;
        float AtYd = 0.0f;                      // the walk up to it
        BotPatrolRules::TrackPoint Place;       // where the creature is then
        Step Member;
    };

    /// The point \a yd along \a way.
    inline Step AlongWay(std::vector<Step> const& way, float yd)
    {
        for (std::size_t i = 1; i < way.size(); ++i)
        {
            float const len = std::hypot(way[i].X - way[i - 1].X, way[i].Y - way[i - 1].Y);
            if (yd < len)
            {
                float const f = std::max(0.0f, yd) / len;
                return { way[i - 1].X + f * (way[i].X - way[i - 1].X), way[i - 1].Y + f * (way[i].Y - way[i - 1].Y),
                    way[i - 1].Z + f * (way[i].Z - way[i - 1].Z) };
            }
            yd -= len;
        }
        return way.empty() ? Step() : way.back();
    }

    inline float LengthOf(std::vector<Step> const& way)
    {
        float yd = 0.0f;
        for (std::size_t i = 1; i < way.size(); ++i)
            yd += std::hypot(way[i].X - way[i - 1].X, way[i].Y - way[i - 1].Y);
        return yd;
    }

    /// The first meeting within `LOOK_YD` of the walk \a way at \a speed with one of \a bodies, each radius less \a lessYd. \a counts is asked of
    /// each place found (the creature sees the member there, it is still out of combat).
    template <typename Counts>
    Meeting FirstMeeting(std::vector<Step> const& way, float speed, std::vector<Body> const& bodies, Counts&& counts, float lessYd = 0.0f)
    {
        Meeting none;
        if (way.size() < 2 || speed <= 0.0f)
            return none;
        float minX = way[0].X, maxX = way[0].X, minY = way[0].Y, maxY = way[0].Y;
        for (Step const& p : way)
        {
            minX = std::min(minX, p.X);
            maxX = std::max(maxX, p.X);
            minY = std::min(minY, p.Y);
            maxY = std::max(maxY, p.Y);
        }
        struct Near
        {
            int32 Body;
            float StartYd;
        };
        std::vector<Near> near;
        for (std::size_t i = 0; i < bodies.size(); ++i)
        {
            Body const& body = bodies[i];
            float bx0 = 0.0f, bx1 = 0.0f, by0 = 0.0f, by1 = 0.0f;
            for (std::size_t p = 0; p < body.Places.size(); ++p)
            {
                BotPatrolRules::TrackPoint const& at = body.Places[p];
                bx0 = p ? std::min(bx0, at.X) : at.X;
                bx1 = p ? std::max(bx1, at.X) : at.X;
                by0 = p ? std::min(by0, at.Y) : at.Y;
                by1 = p ? std::max(by1, at.Y) : at.Y;
            }
            if (body.Places.empty() || bx1 < minX - body.Radius || bx0 > maxX + body.Radius || by1 < minY - body.Radius || by0 > maxY + body.Radius)
                continue;
            BotPatrolRules::TrackPoint const at = BotPatrolRules::PlaceAt(body.Places, 0.0f);
            near.push_back({ int32(i), std::hypot(way[0].X - at.X, way[0].Y - at.Y) });
        }
        if (near.empty())
            return none;
        float const length = std::min(LengthOf(way), LOOK_YD);
        uint32 const steps = uint32(std::ceil(length / STEP_YD));
        for (uint32 k = 1; k <= steps; ++k)
        {
            float const yd = std::min(float(k) * STEP_YD, length);
            Step const member = AlongWay(way, yd);
            for (Near const& n : near)
            {
                Body const& body = bodies[n.Body];
                BotPatrolRules::TrackPoint const at = BotPatrolRules::PlaceAt(body.Places, yd / speed);
                float const away = std::hypot(member.X - at.X, member.Y - at.Y);
                if (away >= body.Radius - lessYd || away >= n.StartYd - CLOSER_YD || std::fabs(member.Z - at.Z) > FLOOR_YD)
                    continue;
                if (counts(body, at, member))
                    return { n.Body, yd, at, member };
            }
        }
        return none;
    }

    /// Whether a patrol among \a bodies comes within its radius of a member that stands at \a at in the next \a sec seconds.
    inline bool PatrolReaches(std::vector<Body> const& bodies, Step const& at, float sec)
    {
        for (Body const& body : bodies)
            if (body.Walks())
                for (float t = 0.0f; t <= sec; t += 0.5f)
                    if (BotPatrolRules::TrackPoint const place = BotPatrolRules::PlaceAt(body.Places, t);
                        std::fabs(at.Z - place.Z) <= FLOOR_YD && std::hypot(at.X - place.X, at.Y - place.Y) < body.Radius)
                        return true;
        return false;
    }

    /// The points the member may walk to first, the better side's first: round the creatures the walk meets (\a met: the first
    /// and every later one, each where it is met) to the walk's first point past them, clear of the \a beside ones. Empty when
    /// the walk's end lies within one's radius or no side is clear.
    inline std::vector<BotPullApproach::Point> RoundPoints(std::vector<Step> const& way, std::vector<BotPullApproach::Threat> met,
        std::vector<BotPullApproach::Threat> const& beside, float reachedYd)
    {
        using namespace BotPullApproach;
        std::vector<Point> out;
        if (way.size() < 2 || met.empty())
            return out;
        std::vector<Threat> disks = Joined(std::move(met));
        // The way past them starts where every one of them lies behind.
        float const length = LengthOf(way);
        float past = -1.0f;
        for (float yd = length; yd >= 0.0f; yd -= STEP_YD)
        {
            Step const at = AlongWay(way, yd);
            if (std::any_of(disks.begin(), disks.end(), [&](Threat const& t) { return std::hypot(at.X - t.X, at.Y - t.Y) <= t.Radius; }))
                break;
            past = yd;
        }
        if (past < 0.0f)
            return out;
        Step const exit = AlongWay(way, past);
        Point const from{ way.front().X, way.front().Y };
        disks.insert(disks.end(), beside.begin(), beside.end());
        // A disk the member stands in already is gone round at the distance it has.
        for (Threat& t : disks)
            t.Radius = std::min(t.Radius, std::max(0.1f, std::hypot(from.first - t.X, from.second - t.Y) - 0.1f));
        for (Plan const& plan : Plans(from, { exit.X, exit.Y }, disks))
            if (!plan.Blocked)
                for (Point const& p : plan.Waypoints)
                    if (std::hypot(p.first - from.first, p.second - from.second) > reachedYd)
                    {
                        out.push_back(p);
                        break;
                    }
        return out;
    }
}

#endif // TRINITYCORE_BOT_WAY_RULES_H
