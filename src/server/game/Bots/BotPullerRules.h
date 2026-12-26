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

#ifndef TRINITYCORE_BOT_PULLER_RULES_H
#define TRINITYCORE_BOT_PULLER_RULES_H

#include "Define.h"

/// The puller lane's decisions on plain values (`BotPullerOrders`): which pick may open, how long a refused pick holds the
/// run, and when a committed pack is let go.
namespace BotPullerRules
{
    /// What chose the pull (the `picker` of its rows).
    enum class Picker : uint8 { None, Engaged, Route, WalkClear, BossRoom, Guide, Proximity };

    constexpr char const* PickerName(Picker picker)
    {
        switch (picker)
        {
            case Picker::Engaged:   return "engaged";
            case Picker::Route:     return "route";
            case Picker::WalkClear: return "walk_clear";
            case Picker::BossRoom:  return "boss_room";
            case Picker::Guide:     return "guide";
            case Picker::Proximity: return "proximity";
            default:                return "";
        }
    }

    /// A pull that starts a fight: the shelter, patrol and pre-pull holds apply and its walk is planned. An engaged pick
    /// finishes the fight the party is in.
    constexpr bool OpensFight(Picker picker) { return picker != Picker::Engaged; }

    /// A pack the run went to because it stands on its way: given up on, it is not picked again during the guide step.
    constexpr bool SkippedWhenGivenUp(Picker picker) { return picker == Picker::WalkClear || picker == Picker::Route; }

    /// The party fights as many creatures as a new pull allows: only those creatures may be picked. \a maxEngaged 0: no cap.
    constexpr bool EngagedOnly(uint32 engaged, uint32 maxEngaged) { return maxEngaged && engaged >= maxEngaged; }

    /// A bounded hold's clock (0: not holding), and whether its end was said.
    struct HoldClock
    {
        uint32 SinceMs = 0;
        bool GaveUp = false;
    };

    enum class HoldStep : uint8 { Hold, GiveUp, Over };

    /// One tick of a bounded hold: it starts on its first ask, gives up once after \a boundMs, and is over from then on
    /// until its clock is cleared. A bound of 0 holds without end when \a zeroHolds, else not at all.
    constexpr HoldStep StepHold(HoldClock& clock, uint32 now, uint32 boundMs, bool zeroHolds)
    {
        if (!clock.SinceMs)
            clock = { now ? now : 1, false };
        // The clock stands at 1 when it starts at 0: no time has passed.
        uint32 const held = now ? now - clock.SinceMs : 0;
        if (boundMs ? held < boundMs : zeroHolds)
            return HoldStep::Hold;
        if (clock.GaveUp)
            return HoldStep::Over;
        clock.GaveUp = true;
        return HoldStep::GiveUp;
    }

    /// The guide's give-up clocks measure the walk to a step, so they stand still while the puller is not asked for it: a passage, a
    /// crossing or a recovery owns the party then.
    constexpr uint32 ASKED_EACH_MS = 2000;
    /// What a clock moves on by when the puller is asked at \a now, \a lastMs (0: never) being the last time.
    constexpr uint32 UnaskedMs(uint32 lastMs, uint32 now) { return lastMs && now - lastMs > ASKED_EACH_MS ? now - lastMs : 0; }

    /// Whether the boss of a kill step, \a state in its instance, still has to die; \a none is the state of a step without a boss.
    constexpr bool LivingBoss(uint32 state, uint32 done, uint32 none) { return state != done && state != none; }

    /// Whether a step the party gets no closer to is given up: a living boss of a keystone run never is, for no key is timed without it.
    constexpr bool GivesStepUp(uint32 idleMs, uint32 timeoutMs, bool keystone, bool livingBoss)
    {
        return timeoutMs && idleMs >= timeoutMs && !(keystone && livingBoss);
    }

    /// The committed pack is deferred behind a carry: something of it lives, and all that lives waits and fights nobody.
    constexpr bool CarryDefers(uint32 waiting, uint32 other) { return waiting && !other; }

    /// The party fights at its cap and none of what it fights is of the committed pack.
    constexpr bool EngagedElsewhere(uint32 engaged, uint32 maxEngaged, bool packMemberEngaged)
    {
        return EngagedOnly(engaged, maxEngaged) && !packMemberEngaged;
    }

    /// Whether a pack member's health since the last tick is progress on the pack: it lost health in combat (damage taken
    /// outside combat is regenerated and is no fight).
    constexpr bool HurtInFight(uint64 before, uint64 now, bool inCombat) { return now < before && inCombat; }

    /// The time without progress on the pack after a tick of \a dtMs. It stands still while the puller is held on a creature
    /// outside the pack or the party shelters.
    constexpr uint32 IdleAfter(uint32 idleMs, uint32 dtMs, bool progress, bool heldElsewhere, bool shelters)
    {
        return progress ? 0 : heldElsewhere || shelters ? idleMs : idleMs + dtMs;
    }

    /// Why a pack is given up on when its idle time is over.
    constexpr char const* IdleReason(bool anyLeft, bool everFought)
    {
        return !anyLeft ? "gone" : everFought ? "disengaged" : "never_engaged";
    }

    /// The route's pick is final for the tick: a crossing took it, or the puller left its fight for a route pull
    /// (\a overlapPull, no boss) and nothing else may be picked.
    constexpr bool RouteOnly(bool crossing, uint32 overlapPull, uint32 overlapBoss)
    {
        return crossing || (overlapPull && overlapPull != overlapBoss);
    }

    /// The pull brought to a fight (\a overlapPull) is not picked while the puller's health \a healthPct is under \a stopPct, at which its gather
    /// stops: a chain begun there would end at once and be picked again the next tick.
    constexpr bool OverlapWaits(uint32 overlapPull, float healthPct, float stopPct) { return overlapPull && healthPct < stopPct; }

    /// Whether a creature \a belowYd under the puller's floor and out of its sight can be taunted from that floor: no point of it lies in
    /// the taunt's \a rangeYd of one that is deeper. Such a creature is not given up: the puller stands on another floor later.
    constexpr bool TauntReachesBelow(float belowYd, float rangeYd) { return belowYd <= rangeYd; }

    /// A pick refused only by what ends by itself (the puller's health, the creatures already fighting) holds the walk,
    /// until the engaged hold's bound is spent.
    constexpr bool RefusalHoldsWalk(uint32 refused, bool engagedHoldGaveUp) { return refused && !engagedHoldGaveUp; }
}

#endif // TRINITYCORE_BOT_PULLER_RULES_H
