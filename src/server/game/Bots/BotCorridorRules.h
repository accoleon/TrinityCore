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

#ifndef TRINITYCORE_BOT_CORRIDOR_RULES_H
#define TRINITYCORE_BOT_CORRIDOR_RULES_H

#include "Define.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

/// The corridor of a dungeon's pull route (`bot_dungeon_corridor`, `bot_dungeon_avoid`) on plain values: the way the tank walks from pull to
/// pull with a half width, and the distance it keeps from creatures the route leaves standing. `BotRouteView` reads it for a run.
namespace BotCorridorRules
{
    enum class Kind : uint8 { To, Drag, Stand };

    struct Row
    {
        uint32 MapId = 0;
        uint32 Route = 0;
        uint32 Pull = 0;
        Kind Is = Kind::To;
        uint32 Idx = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        float HalfWidth = 0.0f;
    };
    struct AvoidRow
    {
        uint32 MapId = 0;
        uint32 Route = 0;
        uint64 Spawn = 0;
        float KeepYd = 0.0f;
    };

    struct Place
    {
        float X = 0.0f, Y = 0.0f;
        float HalfWidth = 0.0f;
        float Z = 0.0f;
    };
    /// A stretch of the corridor: a line of the walk, or (both ends the same) the stand.
    struct Stretch
    {
        Place From, To;
    };

    struct Corridor
    {
        std::map<uint32, std::vector<Stretch>> Pulls;   // by route pull: its walk, its drag and its stand
        std::unordered_map<uint64, float> Avoid;        // spawn -> the yards kept from it
    };
    using Corridors = std::map<std::pair<uint32, uint32>, std::shared_ptr<Corridor const>>;

    /// The kind named \a name in the table; false for none.
    inline bool KindOf(std::string_view name, Kind& kind)
    {
        if (name == "to")
            kind = Kind::To;
        else if (name == "drag")
            kind = Kind::Drag;
        else if (name == "stand")
            kind = Kind::Stand;
        else
            return false;
        return true;
    }

    /// The corridors by (map, route). Consecutive places of one pull and kind are joined; a pull's walk is joined to the last place
    /// walked before it. A stand stands alone: the pulls of one gather name the same one.
    inline Corridors Build(std::vector<Row> rows, std::vector<AvoidRow> const& avoid)
    {
        std::sort(rows.begin(), rows.end(), [](Row const& a, Row const& b)
            { return std::tie(a.MapId, a.Route, a.Pull, a.Is, a.Idx) < std::tie(b.MapId, b.Route, b.Pull, b.Is, b.Idx); });
        std::map<std::pair<uint32, uint32>, Corridor> building;
        Row const* walked = nullptr;
        for (Row const& row : rows)
        {
            Place const here{ row.X, row.Y, row.HalfWidth, row.Z };
            Place from = here;
            if (row.Is != Kind::Stand)
            {
                if (walked && walked->MapId == row.MapId && walked->Route == row.Route)
                    from = { walked->X, walked->Y, walked->HalfWidth, walked->Z };
                walked = &row;
            }
            building[{ row.MapId, row.Route }].Pulls[row.Pull].push_back({ from, here });
        }
        for (AvoidRow const& row : avoid)
            building[{ row.MapId, row.Route }].Avoid[row.Spawn] = row.KeepYd;
        Corridors out;
        for (auto& [key, corridor] : building)
            out[key] = std::make_shared<Corridor const>(std::move(corridor));
        return out;
    }

    /// The stretches of the pulls \a first to \a last.
    inline std::vector<Stretch> Window(Corridor const& corridor, uint32 first, uint32 last)
    {
        std::vector<Stretch> out;
        for (auto it = corridor.Pulls.lower_bound(first); it != corridor.Pulls.end() && it->first <= last; ++it)
            out.insert(out.end(), it->second.begin(), it->second.end());
        return out;
    }

    /// The first pull of \a corridor after \a pull, \a pull itself when none follows.
    inline uint32 NextPull(Corridor const& corridor, uint32 pull)
    {
        auto const it = corridor.Pulls.upper_bound(pull);
        return it == corridor.Pulls.end() ? pull : it->first;
    }
    /// The last pull of \a corridor before \a pull, \a pull itself when none precedes.
    inline uint32 PullBefore(Corridor const& corridor, uint32 pull)
    {
        auto const it = corridor.Pulls.lower_bound(pull);
        return it == corridor.Pulls.begin() ? pull : std::prev(it)->first;
    }

    /// A stretch longer than this joins two places nobody knows the way between: the floor leads there, this share of its length to either side.
    constexpr float GAP_YD = 40.0f;
    constexpr float GAP_SHARE = 0.25f;

    /// How far (\a x, \a y) lies outside of \a stretches: 0 inside, the largest float when there is none.
    inline float OutsideYd(std::vector<Stretch> const& stretches, float x, float y)
    {
        float least = std::numeric_limits<float>::max();
        for (Stretch const& s : stretches)
        {
            float const dx = s.To.X - s.From.X, dy = s.To.Y - s.From.Y;
            float const square = dx * dx + dy * dy;
            float const f = square > 0.0f ? std::clamp(((x - s.From.X) * dx + (y - s.From.Y) * dy) / square, 0.0f, 1.0f) : 0.0f;
            float const off = std::hypot(x - s.From.X - f * dx, y - s.From.Y - f * dy);
            float const length = std::sqrt(square);
            float const half = s.From.HalfWidth + f * (s.To.HalfWidth - s.From.HalfWidth) + (length > GAP_YD ? length * GAP_SHARE : 0.0f);
            least = std::min(least, std::max(0.0f, off - half));
        }
        return least;
    }

    /// The half width is where the walks spread, no wall: a walk is led this much farther to either side.
    constexpr float SLACK_YD = 4.0f;
    /// What a walk keeps from a standing creature on no pull beyond its margin round any other.
    constexpr float UNPLANNED_MARGIN_YD = 3.0f;
    /// The line itself is asked for first: a way this near to it, before one through the whole width.
    constexpr float LINE_YD = 4.0f;
    /// The creatures of a pull stand beside its line: a walk may leave the corridor this near its end.
    constexpr float END_YD = 15.0f;
    /// A walk that sets out farther outside than this is not led by the corridor.
    constexpr float JOIN_YD = 40.0f;
    /// A tank this far outside has left the corridor.
    constexpr float LEFT_YD = 5.0f;

    /// \a stretches no wider than `LINE_YD` to either side.
    inline std::vector<Stretch> Line(std::vector<Stretch> stretches)
    {
        for (Stretch& s : stretches)
        {
            s.From.HalfWidth = std::min(s.From.HalfWidth, LINE_YD);
            s.To.HalfWidth = std::min(s.To.HalfWidth, LINE_YD);
        }
        return stretches;
    }

    /// Whether a walk to (\a toX, \a toY) may step from (\a x, \a y) to (\a nextX, \a nextY): inside the corridor, nearer to it from outside, or
    /// near its end. \a slackYd: how far past the half width it may lead.
    inline bool StepStays(std::vector<Stretch> const& stretches, float x, float y, float nextX, float nextY, float toX, float toY, float slackYd = SLACK_YD)
    {
        if (std::hypot(nextX - toX, nextY - toY) <= END_YD)
            return true;
        float const next = OutsideYd(stretches, nextX, nextY);
        return next <= slackYd || next < OutsideYd(stretches, x, y);
    }

    /// A walk whose only free way inside the corridor is shut by a patrol waits this long for it, then takes the way there is.
    constexpr uint32 PATROL_WAIT_MS = 6000;

    /// Whether a bot with no way round a standing creature may walk on through its reach. Never where the creature is on no pull of a route
    /// with a corridor (\a unplanned): the bot stays held, or goes back along the corridor, until a way exists. The puller's own choice of a
    /// walk counted what it wakes, except a creature the corridor keeps it from (\a kept).
    constexpr bool MayWalkThrough(bool unplanned, bool puller, bool kept)
    {
        return !unplanned || (puller && !kept);
    }

    /// Whether the tank stands and waits: a member stands or steps back for a patrol, nothing fights the party, and the tank has not waited longer
    /// than a patrol takes to walk by.
    constexpr uint32 MEMBERS_WAIT_MS = 9000;
    /// For the healer out of its heal reach (\a healerAway) it waits as long as the healer itself does (`BotWayRules::HOLD_PATROL_MS`) and its way after it.
    constexpr uint32 HEALER_WAIT_MS = 26000;
    constexpr bool WaitsForMembers(bool memberHeldByPatrol, bool fights, uint32 waitedMs, bool healerAway = false)
    {
        return memberHeldByPatrol && !fights && waitedMs < (healerAway ? HEALER_WAIT_MS : MEMBERS_WAIT_MS);
    }

    /// What the tank does as it stands outside the corridor.
    struct LeaveView
    {
        bool Errand = false;        // on its way to a spawn the party uses
        bool Regroup = false;       // the party recovers
        bool Fights = false;        // it moves in a fight, no walk of a pull leads it
        bool NoWay = false;         // the last walk found no free way inside
    };
    constexpr char const* LeaveReason(LeaveView const& view)
    {
        return view.Regroup ? "regroup" : view.Errand ? "errand" : view.Fights ? "fight" : view.NoWay ? "no_way" : "unplanned";
    }
}

#endif // TRINITYCORE_BOT_CORRIDOR_RULES_H
