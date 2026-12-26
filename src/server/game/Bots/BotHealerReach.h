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
    /// Whether a damage dealer is not sent to a creature outside the tank's stand: the place it would strike or interrupt it from (\a placeYd from where
    /// the healer is, or will be) lies out of the healer's reach. The creature comes to the tank once nobody stands with it, and one that does not is met
    /// by the party.
    constexpr bool BeyondHealer(float placeYd, float healRange) { return placeYd > healRange; }

    /// Whether a member's walk to a creature (\a walkYd until it strikes it) parts it from its party. The healer keeps the puller in reach
    /// (\a placePullerYd: from the place it would strike from). A damage dealer goes to nothing that both the healer (\a placeHealerYd) and the puller
    /// (\a targetPullerYd: to the creature) are out of reach of: what fights beside the puller is the party's fight wherever the healer is.
    constexpr bool PartsFromParty(bool healer, float walkYd, float placeHealerYd, float placePullerYd, float targetPullerYd, float healRange)
    {
        return walkYd > 0.0f && (healer ? placePullerYd > healRange - MARGIN_YD : BeyondHealer(placeHealerYd, healRange) && targetPullerYd > healRange);
    }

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

    /// How near the tank a party's ranged damage dealer stands at a gather's stand, and how far off a stand it holds may come to lie: one on its own
    /// is out of the healer's and the others' reach when a creature holds it or turns on it.
    constexpr float DEALER_STACK_YD = 15.0f;
    constexpr float DEALER_LEAVE_YD = 22.0f;
    /// The same for ranged members and the healer beside a creature that imprisons members and strikes round itself: the party stands together between two
    /// prisons, and leaves the strike's area together.
    constexpr float JAIL_STACK_YD = 9.0f;
    constexpr float JAIL_LEAVE_YD = 14.0f;

    /// A member whose auras leave it no more than this much of its health dies of them.
    constexpr float DYING_PCT = 10.0f;

    /// A member out of the healer's reach that enemies strike dies of the next hits below this health.
    constexpr float STRUCK_DYING_PCT = 40.0f;
    constexpr bool Dies(float auraLowestPct, float healthPct, bool struck, bool reached)
    {
        return auraLowestPct <= DYING_PCT || (struck && !reached && healthPct < STRUCK_DYING_PCT);
    }

    struct Member
    {
        float Yd = 0.0f;
        bool Sees = true;
        bool Passing = false;       // it walks for a mechanic and comes back: the healer does not follow it
        float HealthPct = 100.0f;
        bool Dying = false;         // `Dies`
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

    /// Behind the puller of a gather the healer begins a stand with the puller this near and ends it once the puller is out of its reach: the way it
    /// loses it closes only while the puller stands.
    constexpr float WAY_BEGIN_YD = 28.0f;
    /// For a member that dies out of its reach behind it the puller may be this far.
    constexpr float WAY_SPAN_YD = 45.0f;
    /// Whether a healer that goes with the \a puller of a gather stands and heals instead: one of \a members (itself among them) it reaches is hurt
    /// (`StandsToHeal`) or dies of the auras on it, or a dying one falls out of its reach or sight behind it. The step it leaves out leads to the puller, so of
    /// the hurt ones it does not reach only the puller is a reason to go. \a waits: the puller stands for it (`BotPullLead`), so a stand costs no way.
    inline bool StandsOnTheWay(std::vector<Member> const& members, Member const& puller, float healRange, bool standing, bool waits)
    {
        if (puller.HealthPct < HURT_PCT && (puller.Yd > healRange || !puller.Sees))
            return false;
        float const span = waits ? SPAN_YD : standing ? healRange : WAY_BEGIN_YD;
        if (puller.Yd <= span && std::any_of(members.begin(), members.end(), [&](Member const& member)
            { return member.Dying && member.Sees && member.Yd <= healRange && member.HealthPct < STAND_UNTIL_PCT; }))
            return true;
        if (puller.Yd <= std::max(span, WAY_SPAN_YD) && std::any_of(members.begin(), members.end(), [&](Member const& member)
            { return member.Dying && Counts(member) && (!member.Sees || member.Yd > KeepYd(healRange) - (standing ? MARGIN_YD : 0.0f)); }))
            return true;
        if (puller.Yd > span)
            return false;
        std::vector<Member> reached{ puller };
        for (Member const& member : members)
            if (member.Sees && member.Yd <= healRange)
                reached.push_back(member);
        return StandsToHeal(reached, healRange, standing);
    }

    /// How far off a dying member the healer goes back to on the way of a gather: the two walk toward each other.
    constexpr float GO_SPAN_YD = 90.0f;
    /// The index of the member a healer behind the \a puller of a gather goes to instead of standing or following: the nearest that dies of the auras
    /// on it out of the healer's reach or sight. Nobody it reaches (\a members, itself among them) needs its heals, and the puller is well and stays in
    /// reach. -1: none.
    inline int32 GoesOnTheWay(std::vector<Member> const& members, Member const& puller, float healRange)
    {
        if (puller.HealthPct < STAND_UNTIL_PCT || puller.Yd > KeepYd(healRange) || !puller.Sees)
            return -1;
        int32 nearest = -1;
        for (std::size_t i = 0; i < members.size(); ++i)
        {
            Member const& member = members[i];
            if (member.Yd <= healRange && member.Sees)
            {
                if (member.HealthPct < STAND_BELOW_PCT)
                    return -1;
            }
            else if (member.Dying && !member.Passing && member.Yd <= GO_SPAN_YD && (nearest < 0 || member.Yd < members[nearest].Yd))
                nearest = int32(i);
        }
        return nearest;
    }

    /// Whether a member on its way back to a gather's stand stops until another has closed up: a damage dealer for the healer, the healer for the
    /// puller and the members that fight. It is nearer the stand (\a ownStandYd) than the other (\a otherStandYd) and so far from it (\a apartYd) that no
    /// heal passes between them a few yards on; \a waiting: it stands so already. One farther than `GO_SPAN_YD` is not on that way.
    constexpr float RESUME_YD = 5.0f;
    inline bool WaitsOnWayBack(float apartYd, float ownStandYd, float otherStandYd, float healRange, bool waiting)
    {
        return ownStandYd < otherStandYd && apartYd <= GO_SPAN_YD && apartYd > KeepYd(healRange) - (waiting ? RESUME_YD : 0.0f);
    }

    /// Whether such a stop is looked at: the member fights (\a fights), draws no creature of its own (\a draws), and the puller does not stand with the pack yet
    /// (\a stands). A pack carried to a boss's floor is no exception: nobody is healed on the way there either, and the puller waits for the members only once it stands.
    constexpr bool MayWaitOnWayBack(bool fights, bool draws, bool stands) { return fights && !draws && !stands; }

    /// A heal this near its end is finished in a hazard, for a member below this health, by a healer that stands above its own.
    constexpr int32 FINISH_HEAL_MS = 1000;
    constexpr float FINISH_HEAL_PCT = 60.0f;
    constexpr float FINISH_OWN_PCT = 50.0f;
    /// The step out of the hazard after the heal.
    constexpr int32 FINISH_LEAVE_MS = 1000;
    /// Whether the healer finishes its heal, \a leftMs before its end, before it leaves a hazard: \a strikeMs until that strikes (-1: it hurts for as
    /// long as the healer stands in it).
    constexpr bool FinishesHeal(int32 leftMs, float targetPct, float ownPct, int32 strikeMs)
    {
        return leftMs <= FINISH_HEAL_MS && targetPct < FINISH_HEAL_PCT && (strikeMs < 0 ? ownPct >= FINISH_OWN_PCT : strikeMs >= leftMs + FINISH_LEAVE_MS);
    }

    /// Whether the healer's fight is inside an area whose edge no cast crosses: \a inside of its \a others members stand in it.
    inline bool HealsInside(uint32 inside, uint32 others) { return inside && inside * 2 >= others; }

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
