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
#include <limits>
#include <utility>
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
    /// So much of that berth a member on an errand gives up where no way round keeps it.
    constexpr float GRAZE_YD = 1.0f;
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
    /// Before a patrol, and in a pocket the search over the floor found no way out of, it stands longer: a patrol walks on, and a member that
    /// walks out of the pocket brings the creature to a fight far off, or to nobody.
    constexpr uint32 HOLD_PATROL_MS = 20000;
    constexpr uint32 HOLD_POCKET_MS = 30000;
    constexpr uint32 HoldMaxMs(bool patrol, bool pocket)
    {
        return patrol ? HOLD_PATROL_MS : pocket ? HOLD_POCKET_MS : HOLD_MAX_MS;
    }
    /// How long a member far from its tank has had no way to it past the creatures nobody has pulled: they stand, and the party comes no nearer
    /// before it is whole, so waiting longer changes nothing. A gap in the notes or a walk away from the place starts it again.
    struct ShutClock
    {
        static constexpr uint32 GAP_MS = 5000;
        static constexpr float MOVED_YD = 20.0f;
        static constexpr uint32 STRANDED_MS = 30000;
        uint32 SinceMs = 0;
        uint32 SeenMs = 0;
        float X = 0.0f, Y = 0.0f;

        /// Noted at \a now where the member stands; true once it has been shut off for `STRANDED_MS`.
        bool Note(uint32 now, float x, float y)
        {
            now = now ? now : 1;
            if (!SinceMs || now - SeenMs > GAP_MS || std::hypot(x - X, y - Y) > MOVED_YD)
            {
                SinceMs = now;
                X = x;
                Y = y;
            }
            SeenMs = now;
            return now - SinceMs >= STRANDED_MS;
        }
    };

    /// How long a member at \a healthPct lasts without its healer when it lost \a lostPct of its health in the last \a lostSec.
    constexpr float LastsSec(float healthPct, float lostPct, float lostSec)
    {
        return lostPct > 0.0f ? healthPct * lostSec / lostPct : std::numeric_limits<float>::max();
    }

    /// Whether the healer goes on through a patrol's reach instead of waiting for it: a member that fights (\a fights) farther off (\a memberYd) than a
    /// heal reaches (\a healYd), below `PASS_HEALTH_PCT` (\a healthPct), falls (\a lastsSec) before the healer that lets the patrol go by reaches it
    /// (\a reachSec). The patrol comes with it to the party, which costs more than a wait: a few heavy strikes on a member in good health do not count as its
    /// fall, since a tank heals itself of them.
    constexpr float PASS_HEALTH_PCT = 50.0f;
    constexpr bool PassesPatrol(bool healer, bool fights, float memberYd, float healYd, float healthPct, float lastsSec, float reachSec)
    {
        return healer && fights && memberYd > healYd && healthPct < PASS_HEALTH_PCT && lastsSec < reachSec;
    }

    /// How long a member that creatures attack stands before a patrol: they strike it standing or walking, and the patrol walks by.
    constexpr uint32 HOLD_ATTACKED_MS = 6000;
    /// Whether a member that creatures attack goes on past the creature its walk meets \a atYd on: \a patrol it walks, held for \a heldMs already;
    /// \a mayPass the member may walk past it.
    constexpr bool AttackedGoesOn(bool patrol, bool mayPass, float atYd, uint32 heldMs)
    {
        return atYd > HOLD_YD || (patrol ? heldMs >= HOLD_ATTACKED_MS : mayPass);
    }

    /// Whether a member stops waiting for a \a patrol at once: it comes back by itself from a use (\a away), a creature casts at it or strikes it
    /// (\a beset), no healer reaches it (\a alone) and it has lost health to it. Standing there it lives no longer than what is left lasts. One on its
    /// way with the party waits: the patrol it wakes comes to all.
    constexpr float ALONE_HURT_PCT = 75.0f;
    constexpr bool LeavesAlone(bool patrol, bool away, bool beset, bool alone, float healthPct)
    {
        return patrol && away && beset && alone && healthPct < ALONE_HURT_PCT;
    }

    /// A place to stand is free of every patrol for this long.
    constexpr float STAND_FREE_SEC = 8.0f;
    /// A member that stepped back before a patrol goes on to a waypoint for this long only where no patrol comes in `STAND_FREE_SEC`: past it the
    /// member would step back from the same patrol again.
    constexpr uint32 BACK_MS = 6000;
    constexpr uint32 LET_GO_MS = 10000;
    /// The tank's walk of the run, in combat and out of it: a point every `WALKED_STEP_YD`, the last `WALKED_POINTS`. A member with no way
    /// round goes back to it and up it until the way to its goal is clear over its whole length (`WALKED_LOOK_YD`), `WALKED_MAX_MS` at most.
    constexpr float WALKED_STEP_YD = 3.0f;
    constexpr std::size_t WALKED_POINTS = 150;
    constexpr float WALKED_LOOK_YD = 200.0f;
    constexpr uint32 WALKED_MAX_MS = 45000;
    constexpr uint32 WALKED_AFTER_MS = 2000;       // it stood before a standing creature that long
    constexpr uint32 WALKED_FIND_MS = 1500;
    /// The points of it a member tries, the newest first: within `WALKED_NEAR_YD`, `WALKED_APART_YD` apart, `WALKED_TRIES` of them.
    constexpr float WALKED_NEAR_YD = 80.0f;
    constexpr float WALKED_APART_YD = 7.0f;
    constexpr uint32 WALKED_TRIES = 12;

    /// The search over the floor of a member that stands before a standing creature with no way round of one point, again after `FLOOR_FIND_MS`:
    /// it leads out of a pocket between packs, away from the goal first, so it may be longer and lead farther aside than a puller's.
    constexpr uint32 FLOOR_FIND_MS = 2000;
    /// In a pocket it is made again after this long: the packs round it stand.
    constexpr uint32 FLOOR_POCKET_MS = 10000;
    inline BotPullApproach::RoundConfig FloorSearch()
    {
        BotPullApproach::RoundConfig config;
        config.MarginYd = 80.0f;
        config.MaxStretch = 4.0f;
        config.MaxSteps = 6000;
        config.MaxLegCells = 90;
        return config;
    }

    /// The puller's walk as the lane reads it.
    struct PullerView
    {
        bool Planned = false;       // the walk plan of a pull or a gather leads it, round what the pull does not take
        bool Attacked = false;      // a creature is on it
        bool Chases = false;        // to a creature that does not fight yet
        bool ToGate = false;        // to a spawn the party uses
        bool Rests = false;         // between two pulls: a walk to the party's regroup, or back from it
        bool Recovers = false;      // the recovery walks it, whatever pull was planned
        bool Waits = false;         // it waits on the way of a gather for its party or its pack: only its chase of what it drew moves it
    };
    /// Whether the lane leads the puller as it leads a member: on a walk no plan of its own keeps clear, with nothing on it that
    /// needs its moves; the walk to a spawn the party uses goes on with a pack behind it, and is led all the same.
    constexpr bool LeadsPuller(PullerView const& puller)
    {
        return puller.Waits || (puller.Recovers && !puller.Attacked) || (!puller.Planned && (puller.ToGate || (!puller.Attacked && (puller.Chases || puller.Rests))));
    }

    /// What a puller's walk with its pack strays from the line it was planned on.
    constexpr float REACH_SLACK_YD = 1.0f;
    /// The yards past a creature's own reach that no margin taken off a radius goes below.
    constexpr float PASSED_YD = 0.5f;

    /// A creature nobody has pulled: its aggro radius with the margin and its walk from now on (one point when it stands).
    struct Body
    {
        uint64 Id = 0;
        float Radius = 0.0f;
        Track Places;
        float KeepYd = 0.0f;                    // the puller keeps this far from it (its radius at least)
        bool Unplanned = false;                 // on no pull of a route with a corridor
        bool Kept = false;                      // the corridor's table names the yards kept from it
        float ReachYd = 0.0f;                   // its aggro radius alone: no walk is led nearer, whatever is taken off the margins

        bool Walks() const { return Places.size() > 1; }
        /// `Radius` with \a lessYd taken off, `PASSED_YD` past the creature's own reach at least.
        float Less(float lessYd) const { return std::max(Radius - lessYd, std::min(Radius, ReachYd > 0.0f ? ReachYd + PASSED_YD : 0.0f)); }
        float Margin() const { return Walks() ? PATROL_MARGIN_YD : MARGIN_YD; }
    };

    /// The radius of a standing creature for a member that goes with the puller of a draw: where the puller walked by nearer than the margins
    /// round the creature's own reach (\a passedYd, its nearest point) and was not noticed, the member walks by too.
    inline float PassedRadius(float radius, float reachYd, float passedYd)
    {
        return std::min(radius, std::max(reachYd + PASSED_YD, passedYd - PASSED_YD));
    }

    /// The radius of a standing creature on no pull for a member that goes with the puller of a draw: the wider berth \a radius, on whichever line the
    /// puller passed it, for a member's summons stand and walk yards beside it. Only a member that found no way at it (\a narrow) passes as
    /// near as the puller did (`PassedRadius` without the berth's \a extraYd).
    inline float FollowedRadius(float radius, float extraYd, float marginYd, float passedYd, bool narrow)
    {
        return narrow ? PassedRadius(radius - extraYd, radius - extraYd - marginYd, passedYd) : radius;
    }

    /// A member with no way round a creature on no pull passes it at its reach and the margin round any other for this long: the wider berth is
    /// for a walk that has the room.
    constexpr uint32 NARROW_MS = 10000;
    /// \a bodies with the \a extraYd of the wider berth taken off the creatures that have it.
    inline std::vector<Body> Narrowed(std::vector<Body> bodies, float extraYd)
    {
        for (Body& body : bodies)
            if (body.Unplanned && !body.Walks())
                body.Radius -= extraYd;
        return bodies;
    }

    struct Step
    {
        float X = 0.0f;
        float Y = 0.0f;
        float Z = 0.0f;
    };

    /// A creature near a place, as the choice of a place to stand or to wait sees it.
    struct Bystander
    {
        bool InCombat = false;
        bool Aggressive = false;            // it attacks who comes near
        bool SummonedByCreature = false;
        bool SummonerInCombat = false;
        bool SummonerHostile = false;       // to the member
    };
    /// Whether \a near may be a sleeper that a member wakes. What a creature of the fight summoned (its totem) is of that fight.
    inline bool MayBeWoken(Bystander const& near)
    {
        return !near.InCombat && near.Aggressive && !(near.SummonedByCreature && near.SummonerInCombat && near.SummonerHostile);
    }

    /// Whether a walk that begins \a fromMarginYd outside a sleeper's notice (negative: inside it) enters it at a point \a marginYd outside.
    /// The notice is the aggro radius and \a spareYd more. From inside it, or less than `EdgeYd` outside, the way on may first lead nearer, round a
    /// corner of the ground: a point counts only when it is nearer than the begin and within `WakesYd` of the aggro radius itself.
    inline bool EntersNotice(float fromMarginYd, float marginYd, float spareYd)
    {
        constexpr float DeeperYd = 0.1f;
        constexpr float WakesYd = 1.0f;
        constexpr float EdgeYd = 1.0f;
        return marginYd < (fromMarginYd < EdgeYd ? std::min(fromMarginYd - DeeperYd, WakesYd - spareYd) : 0.0f);
    }

    /// A boss the instance lets go within `WAKES_SOON_MS` counts as one that waits where a place to stand or to wait is chosen: the party is
    /// still there when it can be woken. One that comes free within `LEAVES_BEFORE_MS` is left by whoever stands in its reach.
    constexpr uint32 WAKES_SOON_MS = 30000;
    constexpr uint32 LEAVES_BEFORE_MS = 5000;
    /// \a boss: it is an encounter's, hostile and aggressive; \a immune: no player can attack it yet; \a inMs: until the instance lets it go,
    /// 0 when that is not known.
    constexpr bool WakesSoon(bool boss, bool immune, uint32 inMs, uint32 withinMs)
    {
        return boss && immune && inMs && inMs <= withinMs;
    }

    /// A member that stands inside the reach of a creature that waits leaves it by the shortest straight way that comes nearer to none:
    /// `OUT_MAX_YD` at most, `OUT_SLACK_YD` past the reach, again after `OUT_AGAIN_MS` at the earliest.
    constexpr float OUT_MAX_YD = 30.0f;
    constexpr float OUT_SLACK_YD = 1.0f;
    constexpr uint32 OUT_BEARINGS = 16;
    constexpr uint32 OUT_AGAIN_MS = 3000;

    /// The standing creature among \a bodies whose reach \a at lies in the deepest, -1 for none. \a counts is asked of each one found.
    template <typename Counts>
    int32 InReachOf(std::vector<Body> const& bodies, Step const& at, Counts&& counts)
    {
        int32 found = -1;
        float deepest = 0.0f;
        for (std::size_t i = 0; i < bodies.size(); ++i)
        {
            Body const& body = bodies[i];
            if (body.Places.empty() || body.Walks() || std::fabs(at.Z - body.Places[0].Z) > FLOOR_YD)
                continue;
            float const deep = body.Radius - std::hypot(at.X - body.Places[0].X, at.Y - body.Places[0].Y);
            if (deep > deepest && counts(body, body.Places[0], at))
            {
                deepest = deep;
                found = int32(i);
            }
        }
        return found;
    }

    /// Where a member led along the puller's \a trail (oldest first) goes on to when the point it walks to, \a goal, lies in the reach of a standing
    /// creature: the puller got by there unnoticed, a member that stops short of it stays behind for good. The first later point of the trail out
    /// of every reach; -1 where \a goal lies in none or off the trail, or no later point is free.
    constexpr float ON_TRAIL_YD = 3.0f;
    template <typename Counts>
    int32 PastReach(std::vector<Step> const& trail, Step const& goal, std::vector<Body> const& bodies, Counts&& counts)
    {
        if (InReachOf(bodies, goal, counts) < 0)
            return -1;
        std::size_t at = trail.size();
        float nearest = ON_TRAIL_YD;
        for (std::size_t i = 0; i < trail.size(); ++i)
            if (float const yd = std::hypot(trail[i].X - goal.X, trail[i].Y - goal.Y); yd <= nearest)
            {
                nearest = yd;
                at = i;
            }
        for (std::size_t i = at + 1; i < trail.size(); ++i)
            if (InReachOf(bodies, trail[i], counts) < 0)
                return int32(i);
        return -1;
    }

    /// The ends of the straight ways out of every standing creature's reach from \a here, the shortest first. None leads nearer to a creature
    /// \a here is in reach of, nor through another's reach.
    inline std::vector<Step> WaysOut(std::vector<Body> const& bodies, Step const& here)
    {
        std::vector<std::pair<float, Step>> ends;
        for (uint32 b = 0; b < OUT_BEARINGS; ++b)
        {
            float const angle = float(2.0 * M_PI) * float(b) / float(OUT_BEARINGS);
            for (float yd = STEP_YD; yd <= OUT_MAX_YD; yd += STEP_YD)
            {
                Step const at{ here.X + yd * std::cos(angle), here.Y + yd * std::sin(angle), here.Z };
                bool inside = false, shut = false;
                for (Body const& body : bodies)
                {
                    if (body.Places.empty() || body.Walks() || std::fabs(here.Z - body.Places[0].Z) > FLOOR_YD)
                        continue;
                    float const from = std::hypot(here.X - body.Places[0].X, here.Y - body.Places[0].Y);
                    float const away = std::hypot(at.X - body.Places[0].X, at.Y - body.Places[0].Y);
                    if (away >= body.Radius + OUT_SLACK_YD)
                        continue;
                    inside = true;
                    // Out of its reach at the start, or nearer than there.
                    shut = shut || (away < body.Radius && from >= body.Radius) || away < std::min(from, body.Radius) - 0.01f;
                }
                if (shut)
                    break;
                if (!inside)
                {
                    ends.emplace_back(yd, at);
                    break;
                }
            }
        }
        std::stable_sort(ends.begin(), ends.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
        std::vector<Step> out;
        for (auto const& [yd, at] : ends)
            out.push_back(at);
        return out;
    }

    /// Whether a bot in reach of a creature that waits leaves it now: \a fights it is in combat, \a sent it is on its way to a spawn the
    /// party uses there, \a walksInto its walk under way comes nearer to one that waits, \a standing it does not walk.
    constexpr bool LeavesReach(bool inReach, bool fights, bool sent, bool standing, bool walksInto)
    {
        return inReach && !fights && !sent && (standing || walksInto);
    }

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

    /// Whether a leap or a charge minds a creature that waits out of combat: a member minds every one, the \a puller all but those of the pull it
    /// opens (\a inPack). A charge at a creature that runs in from its draw lands where that one is, beside whatever stands there.
    constexpr bool MindsLeap(bool puller, bool inPack) { return !puller || !inPack; }

    /// The first meeting within `LOOK_YD` of the walk \a way at \a speed with one of \a bodies, each radius less \a lessYd. \a counts is asked of
    /// each place found (the creature sees the member there, it is still out of combat). \a lookYd: how far along the walk is tested.
    template <typename Counts>
    Meeting FirstMeeting(std::vector<Step> const& way, float speed, std::vector<Body> const& bodies, Counts&& counts, float lessYd = 0.0f,
        float lookYd = LOOK_YD)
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
        float const length = std::min(LengthOf(way), lookYd);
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
                if (away >= body.Less(lessYd) || away >= n.StartYd - CLOSER_YD || std::fabs(member.Z - at.Z) > FLOOR_YD)
                    continue;
                if (counts(body, at, member))
                    return { n.Body, yd, at, member };
            }
        }
        return none;
    }

    /// The first second from now on, \a maxSec at most, at which a walk \a way that begins then meets none of \a bodies; -1: none is. The walks of the
    /// bodies have to be known for that long and the walk itself.
    template <typename Counts>
    float ClearsSec(std::vector<Step> const& way, float speed, std::vector<Body> const& bodies, Counts&& counts, float maxSec)
    {
        for (float sec = 0.0f; sec <= maxSec; sec += 1.0f)
        {
            std::vector<Body> later = bodies;
            for (Body& body : later)
                body.Places = BotPatrolRules::Later(body.Places, sec);
            if (FirstMeeting(way, speed, later, counts).Body < 0)
                return sec;
        }
        return -1.0f;
    }

    /// The points of the tank's walk \a walked (oldest first) that a member at \a from tries, the newest first; only those from \a first on.
    template <typename Points>
    std::vector<std::size_t> WalkedPicks(Points const& walked, Step const& from, std::size_t first)
    {
        std::vector<std::size_t> picks;
        for (std::size_t i = walked.size(); i-- > first && picks.size() < WALKED_TRIES;)
        {
            if (std::hypot(walked[i][0] - from.X, walked[i][1] - from.Y) > WALKED_NEAR_YD)
                continue;
            if (!picks.empty() && std::hypot(walked[i][0] - walked[picks.back()][0], walked[i][1] - walked[picks.back()][1]) < WALKED_APART_YD)
                continue;
            picks.push_back(i);
        }
        return picks;
    }

    /// The points of \a walked from \a from on, either way, to the one nearest \a to.
    template <typename Points>
    std::vector<std::size_t> WalkedBetween(Points const& walked, std::size_t from, Step const& to)
    {
        std::vector<std::size_t> between;
        if (from >= walked.size())
            return between;
        std::size_t end = from;
        for (std::size_t i = 0; i < walked.size(); ++i)
            if (std::hypot(walked[i][0] - to.X, walked[i][1] - to.Y) < std::hypot(walked[end][0] - to.X, walked[end][1] - to.Y))
                end = i;
        for (std::size_t i = from; i != end;)
        {
            i = i < end ? i + 1 : i - 1;
            between.push_back(i);
        }
        return between;
    }

    /// The yards kept from a creature hold the puller for one stay at most: where they leave it no way (\a sinceMs ago; \a shut: it has met that), it
    /// goes round the creature's own reach for this long.
    constexpr uint32 KEPT_OFF_MS = 45000;
    constexpr bool KeepsYards(bool shut, uint32 sinceMs) { return !shut || sinceMs >= KEPT_OFF_MS; }

    /// Whether a way round to \a point leads back to one of \a left, the places the member set out from in this stay, round a creature or over the
    /// floor: past two creatures the better side changes with every few yards, and a way over the floor leads away from the goal first, to where
    /// the point round is the one it came from. The member would walk between the same two points.
    constexpr float LEADS_BACK_YD = 4.0f;
    inline bool LeadsBack(std::vector<BotPullApproach::Point> const& left, BotPullApproach::Point point)
    {
        return std::any_of(left.begin(), left.end(), [&](BotPullApproach::Point const& at)
            { return std::hypot(at.first - point.first, at.second - point.second) < LEADS_BACK_YD; });
    }

    /// How far along the walk on from a point of the tank's trail, \a pointYd from the member, it is tested: past the place at \a meetingYd of its own
    /// walk where the member meets the creature. A point that lies back along that walk only takes the creature out of the yards looked at, and the
    /// member, let go there, walks into the same meeting again.
    constexpr float TrailLookYd(float pointYd, float meetingYd) { return pointYd + (meetingYd > LOOK_YD ? meetingYd : LOOK_YD) + HOLD_YD; }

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

    /// Whether a patrol among \a bodies comes within its own aggro radius of a member at \a at between \a fromSec and \a toSec from now.
    inline bool PatrolComes(std::vector<Body> const& bodies, Step const& at, float fromSec, float toSec)
    {
        for (Body const& body : bodies)
            if (body.Walks())
                for (float t = fromSec; t <= toSec; t += 0.5f)
                    if (BotPatrolRules::TrackPoint const place = BotPatrolRules::PlaceAt(body.Places, t); std::fabs(at.Z - place.Z) <= FLOOR_YD
                        && std::hypot(at.X - place.X, at.Y - place.Y) < (body.ReachYd > 0.0f ? body.ReachYd : body.Radius))
                        return true;
        return false;
    }

    /// The least yards a patrol among \a bodies keeps outside its radius of a member that stands at \a at in the next \a sec seconds; negative inside it.
    inline float PatrolClearance(std::vector<Body> const& bodies, Step const& at, float sec)
    {
        float least = std::numeric_limits<float>::max();
        for (Body const& body : bodies)
            if (body.Walks())
                for (float t = 0.0f; t <= sec; t += 0.5f)
                    if (BotPatrolRules::TrackPoint const place = BotPatrolRules::PlaceAt(body.Places, t); std::fabs(at.Z - place.Z) <= FLOOR_YD)
                        least = std::min(least, std::hypot(at.X - place.X, at.Y - place.Y) - body.Radius);
        return least;
    }

    /// Whether a member that finds no place free of a patrol steps to one that is \a there clear instead of staying where it is \a here clear.
    constexpr float BACK_GAINS_YD = 3.0f;
    constexpr bool StepsBack(float here, float there) { return there > here + BACK_GAINS_YD; }

    /// What a member puts down and does not walk (a totem) stands this far from the place its spell names at most.
    constexpr float PUT_DOWN_YD = 1.0f;
    /// What is added to a creature's own notice range for a unit called or put down beside it.
    constexpr float NOTICE_SLACK_YD = 1.0f;

    /// Fighters a spell calls: how far from the caster they appear, their combat reach past the caster's own (the notice range counts it),
    /// and whether they run to the caster's target or fight it from where they appear.
    struct Called
    {
        float OffsetYd = 3.0f;
        float ReachMoreYd = 0.0f;
        bool Runs = false;
    };
    constexpr float CALLED_YD_SEC = 10.0f;
    /// Whether fighters \a called at \a from wake one of \a bodies where they appear, on their way to \a to, or beside it for \a sec seconds
    /// from the call; a patrol walks meanwhile.
    inline bool CalledWake(std::vector<Body> const& bodies, Step const& from, Step const& to, Called const& called, float sec)
    {
        float const way = called.Runs ? std::hypot(to.X - from.X, to.Y - from.Y) : 0.0f;
        for (float t = 0.0f; t <= sec; t += 0.25f)
        {
            float const gone = way > 0.0f ? std::min(1.0f, CALLED_YD_SEC * t / way) : 0.0f;
            Step const at{ from.X + (to.X - from.X) * gone, from.Y + (to.Y - from.Y) * gone, from.Z + (to.Z - from.Z) * gone };
            for (Body const& body : bodies)
            {
                float const reach = (body.ReachYd > 0.0f ? body.ReachYd : body.Radius) + called.ReachMoreYd + called.OffsetYd * (1.0f - gone) + NOTICE_SLACK_YD;
                if (BotPatrolRules::TrackPoint const place = BotPatrolRules::PlaceAt(body.Places, body.Walks() ? t : 0.0f);
                    std::fabs(at.Z - place.Z) <= FLOOR_YD && std::hypot(at.X - place.X, at.Y - place.Y) < reach)
                    return true;
            }
        }
        return false;
    }
    /// Whether summons called at \a at wake one of \a bodies: they stand up to \a spreadYd round it for \a sec seconds, a patrol walks meanwhile.
    inline bool SummonsWake(std::vector<Body> const& bodies, Step const& at, float spreadYd, float sec)
    {
        for (Body const& body : bodies)
        {
            float const reach = (body.ReachYd > 0.0f ? body.ReachYd : body.Radius) + spreadYd;
            for (float t = 0.0f; t <= (body.Walks() ? sec : 0.0f); t += 0.5f)
                if (BotPatrolRules::TrackPoint const place = BotPatrolRules::PlaceAt(body.Places, t);
                    std::fabs(at.Z - place.Z) <= FLOOR_YD && std::hypot(at.X - place.X, at.Y - place.Y) < reach)
                    return true;
        }
        return false;
    }

    /// The first creature of \a bodies whose body comes within \a strikeYd of the walk \a way at \a speed and stays there \a forSec in all; below 0:
    /// none. What strikes round the walker reaches it there. A body's `ReachYd` is its combat reach here.
    inline int32 StruckOnWay(std::vector<Step> const& way, float speed, std::vector<Body> const& bodies, float strikeYd, float forSec = 0.0f,
        float walkerSec = -1.0f)
    {
        if (way.size() < 2 || speed <= 0.0f)
            return -1;
        float const length = LengthOf(way);
        uint32 const steps = uint32(std::ceil(length / STEP_YD));
        std::vector<float> withinSec(bodies.size(), 0.0f);
        for (uint32 k = 0; k <= steps; ++k)
        {
            float const yd = std::min(float(k) * STEP_YD, length);
            Step const at = AlongWay(way, yd);
            for (std::size_t i = 0; i < bodies.size(); ++i)
            {
                if (bodies[i].Places.empty())
                    continue;
                BotPatrolRules::TrackPoint const place = BotPatrolRules::PlaceAt(bodies[i].Places, yd / speed);
                if (std::fabs(at.Z - place.Z) <= FLOOR_YD && std::hypot(at.X - place.X, at.Y - place.Y) <= strikeYd + bodies[i].ReachYd
                    && (withinSec[i] += STEP_YD / speed) >= (walkerSec >= 0.0f && bodies[i].Walks() ? walkerSec : forSec))
                    return int32(i);
            }
        }
        return -1;
    }

    /// The run of a creature at \a speed from \a from after a walker that goes along \a way at \a walkerSpeed and stands at its end: at every
    /// moment straight at where the walker is then, so it cuts the walker's corners only by what it is behind. It ends beside the walker.
    inline std::vector<Step> ChaseOf(Step const& from, float speed, std::vector<Step> const& way, float walkerSpeed)
    {
        constexpr float TICK_SEC = 0.5f;
        constexpr float BESIDE_YD = 3.0f;
        constexpr uint32 TICKS_MAX = 60;
        std::vector<Step> run{ from };
        if (way.empty() || speed <= 0.0f)
            return run;
        float const length = LengthOf(way);
        for (uint32 tick = 1; tick <= TICKS_MAX; ++tick)
        {
            Step const& at = run.back();
            Step const goal = way.size() < 2 ? way.front() : AlongWay(way, std::min(length, walkerSpeed * TICK_SEC * float(tick)));
            float const yd = std::hypot(goal.X - at.X, goal.Y - at.Y);
            if (yd <= BESIDE_YD)
                break;
            float const share = std::min(1.0f, speed * TICK_SEC / yd);
            run.push_back({ at.X + (goal.X - at.X) * share, at.Y + (goal.Y - at.Y) * share, at.Z + (goal.Z - at.Z) * share });
        }
        return run;
    }

    /// Whether a member that stepped back \a sinceBackMs ago (\a stepped: it did) may go on to the waypoint \a at.
    inline bool GoesOn(bool stepped, uint32 sinceBackMs, std::vector<Body> const& bodies, Step const& at)
    {
        return !stepped || sinceBackMs >= BACK_MS || !PatrolReaches(bodies, at, STAND_FREE_SEC);
    }

    /// Whether a member that stepped back from a patrol \a sinceBackMs ago (\a stepped: it did) stays where it is, though its walk to \a goal
    /// ends before the patrol comes or meets it far off: the patrol comes to the goal, and the member would stand in its way there.
    inline bool WaitsForPatrol(bool stepped, uint32 sinceBackMs, std::vector<Body> const& bodies, Step const& here, Step const& goal)
    {
        return stepped && sinceBackMs < BACK_MS && PatrolReaches(bodies, goal, STAND_FREE_SEC) && !PatrolReaches(bodies, here, STAND_FREE_SEC);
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
