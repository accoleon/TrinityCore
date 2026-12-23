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

#ifndef TRINITYCORE_BOT_HEALER_REACH_H
#define TRINITYCORE_BOT_HEALER_REACH_H

#include "Define.h"
#include <algorithm>
#include <vector>

/// How a party's healer keeps the members in reach before they are hurt (`BotAI::UpdateStandSpot`), and when a member
/// parted from its party uses a link's object although it is in combat (`BotCrossOrders::ExecuteUse`). Nothing here reads
/// the world.
namespace BotHealerReach
{
    /// The healer keeps every member this far inside its heal reach: a member's step at the edge of the reach leaves it.
    constexpr float MARGIN_YD = 5.0f;
    /// A member farther than this is not in the healer's fight (it runs back, or fights elsewhere): no stand covers it.
    constexpr float SPAN_YD = 60.0f;
    /// With a member the healer reaches below this health the healer casts; it does not walk for one that is not hurt.
    constexpr float HURT_PCT = 50.0f;

    /// At a gather's stand the healer walks up to within \a stackYd of the tank and keeps that stand until the tank is this much
    /// farther: the tank steps round its pack all the time, and each walk after it costs a heal.
    constexpr float STACK_SLACK_YD = 8.0f;

    /// How far the tank may stand from a stand the healer holds, of its heal reach \a healRange.
    inline float StackLeaveYd(float stackYd, float healRange, bool gatherStand)
    {
        return gatherStand ? std::min(healRange, stackYd + STACK_SLACK_YD) : stackYd;
    }

    struct Member
    {
        float Yd = 0.0f;
        bool Sees = true;
        bool Passing = false;       // it walks for a mechanic and comes back: the healer does not follow it
        float HealthPct = 100.0f;
    };

    /// The distance within which the healer keeps the members, of its heal reach \a healRange.
    inline float KeepYd(float healRange)
    {
        return std::max(healRange - MARGIN_YD, healRange * 0.5f);
    }

    /// Whether a stand has to cover the member: it is in the healer's fight and not away for a mechanic.
    inline bool Counts(Member const& member)
    {
        return !member.Passing && member.Yd <= SPAN_YD;
    }

    /// The index of the member the healer's stand should be moved for although nobody it misses is hurt: the first counted
    /// one beyond the kept distance or out of its sight; -1 = none, or a member in reach needs the casts now.
    inline int32 Missed(std::vector<Member> const& members, float healRange)
    {
        int32 first = -1;
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            Member const& member = members[i];
            bool const reached = member.Yd <= healRange && member.Sees;
            if (reached && member.HealthPct < HURT_PCT)
                return -1;
            if (first < 0 && Counts(member) && (member.Yd > KeepYd(healRange) || !member.Sees))
                first = int32(i);
        }
        return first;
    }

    /// A melee healer thrown out of melee reach stands and casts from the first member below the one health until all are above the other.
    constexpr float STAND_BELOW_PCT = 65.0f;
    constexpr float STAND_UNTIL_PCT = 80.0f;

    /// Whether a melee healer out of its target's reach heals from where it stands before it walks back: a member it reaches and sees is
    /// hurt, and no member of its fight that it does not reach is. While it walks it casts instants only. \a standing: it stands so already.
    inline bool StandsToHeal(std::vector<Member> const& members, float healRange, bool standing)
    {
        bool hurt = false;
        for (Member const& member : members)
        {
            // A member out of its reach is hurt at the same health whether it stands or walks: with two, one between them would turn it
            // at every tick.
            if (member.Yd <= healRange && member.Sees)
                hurt = hurt || member.HealthPct < (standing ? STAND_UNTIL_PCT : STAND_BELOW_PCT);
            else if (member.HealthPct < STAND_BELOW_PCT && Counts(member))
                return false;
        }
        return hurt;
    }

    /// Whether a ranged member or healer of an instance group stands no nearer to its target than the ranged band's inner edge.
    /// A party's does not: its healer's reach is measured to the members, who stand at the target or on its far side, and a
    /// damage dealer walks out to the band again, its cast cancelled, each time the boss or a mechanic brings it inside. What
    /// strikes round a target is kept off by its own area. A raid's healer weighs the band against the members it reaches.
    inline bool KeepsBand(bool raid)
    {
        return raid;
    }

    /// An enemy this near keeps a bot in combat from using a link's object.
    constexpr float USE_LINK_ENEMY_YD = 40.0f;

    /// Whether a bot in combat may use a link's object: nothing attacks it and none of the enemies it is in combat with
    /// (\a enemyYds: their distances) is near. Such a combat is its party's fight elsewhere, held by its own running
    /// periodic damage, and does not end before that fight does.
    inline bool UseLinkInCombat(bool attacked, std::vector<float> const& enemyYds)
    {
        return !attacked && std::all_of(enemyYds.begin(), enemyYds.end(), [](float yd) { return yd > USE_LINK_ENEMY_YD; });
    }
}

#endif // TRINITYCORE_BOT_HEALER_REACH_H
