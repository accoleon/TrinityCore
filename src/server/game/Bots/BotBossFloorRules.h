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

#ifndef TRINITYCORE_BOT_BOSS_FLOOR_RULES_H
#define TRINITYCORE_BOT_BOSS_FLOOR_RULES_H

#include <algorithm>
#include <cmath>
#include <vector>

/// Pure rules of the boss floor lane (`BotBossFloorOrders`): the members' place on the floor of a boss whose fight hurts every player
/// outside it, and when the puller begins that boss.
namespace BotBossFloorRules
{
    struct Point
    {
        float X = 0.0f, Y = 0.0f;
    };
    struct Floor
    {
        Point Centre;
        float Radius = 0.0f;
    };

    /// How far \a at lies outside the floor; 0 on it.
    inline float OutYd(Floor const& floor, Point const& at)
    {
        return std::max(0.0f, std::hypot(at.X - floor.Centre.X, at.Y - floor.Centre.Y) - floor.Radius);
    }

    /// The rings the members' place is looked for on, so far inside the rim: on the first every member within the wait radius of the place
    /// stands on the floor, on the second those on the rim's side have a step to it.
    constexpr float RINGS_IN_YD[] = { 8.0f, 5.0f };
    constexpr unsigned BEARINGS = 24;

    /// The yards from the waiting boss that the members' place keeps: \a noticeYd in which it notices a member, \a strikeYd in which a healing area laid at
    /// the members strikes it (0: they lay none), and \a calledYd in which it notices what a member's cooldown calls beside it (0: nothing).
    constexpr float KEEP_SLACK_YD = 1.0f;
    constexpr float KeepYd(float noticeYd, float strikeYd, float calledYd) { return std::max({ noticeYd, strikeYd, calledYd }) + KEEP_SLACK_YD; }

    /// The places on \a floor to look at, in order: ring by ring, on each the one nearest \a stand first. There the pack is fought until the
    /// boss begins, and the members on the floor are to reach it.
    inline std::vector<Point> Places(Floor const& floor, Point const& stand)
    {
        std::vector<Point> places;
        for (float const inYd : RINGS_IN_YD)
        {
            float const radius = floor.Radius - inYd;
            if (radius <= 0.0f)
                continue;
            float const first = std::atan2(stand.Y - floor.Centre.Y, stand.X - floor.Centre.X);
            // From the stand's bearing outward, one step to either side in turn.
            for (unsigned i = 0; i < BEARINGS; ++i)
            {
                float const step = float((i + 1) / 2) * (i % 2 ? 1.0f : -1.0f);
                float const angle = first + step * 2.0f * 3.14159265f / float(BEARINGS);
                places.push_back({ floor.Centre.X + radius * std::cos(angle), floor.Centre.Y + radius * std::sin(angle) });
            }
        }
        return places;
    }

    /// \a places as they are looked at round a \a boss that is not to be woken: as they come when the first keeps \a keepYd from it, else those that do
    /// first, the nearest to the \a stand before the others.
    inline std::vector<Point> KeptFirst(std::vector<Point> places, Point const& stand, Point const& boss, float keepYd)
    {
        auto const yd = [](Point const& a, Point const& b) { return std::hypot(a.X - b.X, a.Y - b.Y); };
        if (places.empty() || yd(places.front(), boss) >= keepYd)
            return places;
        auto const kept = std::stable_partition(places.begin(), places.end(), [&](Point const& at) { return yd(at, boss) >= keepYd; });
        std::stable_sort(places.begin(), kept, [&](Point const& a, Point const& b) { return yd(a, stand) < yd(b, stand); });
        return places;
    }

    /// Whether a member \a outYd outside the floor is on it before the floor's first strike: \a beginSec until the puller begins the boss,
    /// \a strikeSec from there to the first strike, and SLACK_SEC for its feet.
    constexpr float SLACK_SEC = 0.5f;
    constexpr bool InTime(float outYd, float speed, float beginSec, float strikeSec)
    {
        return outYd <= 0.0f || outYd / (speed > 1.0f ? speed : 1.0f) + SLACK_SEC <= beginSec + strikeSec;
    }

    /// The seconds until the puller \a yd from the boss begins it from \a rangeYd.
    constexpr float BeginSec(float yd, float rangeYd, float speed) { return yd > rangeYd ? (yd - rangeYd) / (speed > 1.0f ? speed : 1.0f) : 0.0f; }

    /// The boss answers the puller's opener within this long: it is in the air, and the boss not in a fight yet.
    constexpr unsigned BEGUN_MS = 3000;
    /// Whether the party has begun a boss that does not fight yet: \a begunMs since the opener was cast (negative: none was).
    constexpr bool Begun(int begunMs, bool fights) { return !fights && begunMs >= 0 && begunMs < int(BEGUN_MS); }

    /// Whether a melee member reaches a creature \a outYd outside the floor from a spot on it, \a meleeYd being its reach to that creature;
    /// a yard of it is left for the creature's next step.
    constexpr bool StruckFromFloor(float outYd, float meleeYd) { return outYd <= 0.0f || outYd <= meleeYd - 1.0f; }

    /// Members leave for the floor so long before the puller would be at the stand with them: a cast or a step aside on the way does not
    /// cost them the arrival.
    constexpr float LEAD_SEC = 1.0f;

    /// The puller waits this long at most for the members; then the pack is fought where it stands, and the boss is not asked for
    /// again for AGAIN_MS.
    constexpr unsigned WAIT_MS = 8000;
    /// The same for a door that shuts as the boss is pulled: a member that ran behind the whole draw is let in.
    constexpr unsigned DOOR_WAIT_MS = 15000;
    constexpr unsigned AGAIN_MS = 10000;

    enum class Answer { Begins, Waits, Refused };
    /// A boss without a floor of its own is fought on the ground this far round it, and the party goes there with the puller that brings it a pack.
    constexpr float ROUND_YD = 30.0f;
    /// So long after the first blow no member leaves that ground for a creature that lags behind.
    constexpr int ROUND_MS = 15000;
    /// Whether the members keep to the ground round a boss without a floor: on the way to it, and as its fight opens (\a sinceMs after its beginning,
    /// below 0: not known).
    constexpr bool OpensRound(bool fights, int sinceMs) { return !fights || (sinceMs >= 0 && sinceMs < ROUND_MS); }

    /// Whether the puller begins the boss now. \a hurts: its floor hurts outside; \a place: the members have a place on it; \a late: the
    /// members that would not be on it in time; \a waitedMs: since the party goes to it; \a limitMs: the longest wait. The ground round a boss
    /// that has no floor costs a member outside it nothing: the boss is begun at once, and its door has a wait of its own (`AskDoor`).
    constexpr Answer AnswerOf(bool hurts, bool place, unsigned late, unsigned waitedMs, unsigned limitMs = WAIT_MS)
    {
        if (!hurts)
            return Answer::Begins;
        if (!place)
            return Answer::Refused;
        return !late ? Answer::Begins : waitedMs < limitMs ? Answer::Waits : Answer::Refused;
    }
}

#endif // TRINITYCORE_BOT_BOSS_FLOOR_RULES_H
