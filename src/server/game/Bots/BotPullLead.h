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

#ifndef TRINITYCORE_BOT_PULL_LEAD_H
#define TRINITYCORE_BOT_PULL_LEAD_H

#include "Define.h"
#include <algorithm>

/// How far the puller of a gather goes ahead of its party's healer, on plain values (`BotPullApproachOrders::WaitsForHealer`). A puller in good health
/// draws on until its healer falls out of heal reach, and stands with what it drew until that is near again. One that
/// is hurt keeps a shorter lead once a member is hurt too, and stands until the healer has closed up. A healer whose way a patrol
/// holds comes no nearer by the puller's drawing on: the puller stands for as long as the way is held.
namespace BotPullLead
{
    /// The lead is weighed where the two will be this much later: the healer at the speed it walks now, the puller at its own.
    constexpr float AHEAD_SEC = 1.0f;
    /// The lead a hurt puller keeps while the others are well: a healer closes 10 yd of it while the pack is gathered at the stand.
    constexpr float LEAD_YD = 48.0f;
    /// The lead with a member hurt or dying out of its healer's reach, or the healer itself: the heal reach.
    constexpr float LEAD_HURT_YD = 36.0f;
    /// A healer farther than this is not in the puller's fight (it runs back to it): nothing is gained by standing.
    constexpr float FAR_YD = 90.0f;
    /// The wait ends with the healer this near.
    constexpr float CLOSED_YD = 26.0f;
    /// And begins with the healer farther than this now: one that stands near for a cast parts at the puller's full speed for a moment, and a
    /// wait begun for that ends at once and breaks the draw it interrupts.
    constexpr float BEGIN_YD = 27.5f;
    /// The longest one wait lasts, and all of a gather's: the creatures drawn strike the puller meanwhile.
    constexpr uint32 WAIT_MS = 6000;
    constexpr uint32 WAITS_MS = 12000;
    /// After a wait the puller walks at least this long, unless the healer's way is held: that one falls behind by the second.
    constexpr uint32 AGAIN_MS = 4000;
    /// From this health on the puller does not wait.
    constexpr float HEALTHY_PCT = 60.0f;
    /// Below this one it does not stand on the way either: the stand has its defensives and the party.
    constexpr float PULLER_PCT = 40.0f;
    /// The lead of a puller in good health: with more the healer reaches neither it nor the members beside it. The wait ends within
    /// `HEALTHY_CLOSED_YD`, so that it costs the draw a second or two.
    constexpr float LEAD_HEALTHY_YD = 42.0f;
    constexpr float HEALTHY_CLOSED_YD = 33.0f;
    /// From this health on the puller draws on ahead of a healer that closes up while both walk, with nobody hurt.
    constexpr float DRAWS_ON_PCT = 80.0f;
    /// A healer whose way is held may be this far, and the wait for it lasts this long: a pack brought to the stand without the healer and the members
    /// held with it is not fought there either.
    constexpr float LEAD_HELD_YD = 36.0f;
    constexpr uint32 HELD_WAIT_MS = 15000;
    constexpr uint32 HELD_WAITS_MS = 20000;
    /// A member below this health has the next draw wait until it is back at `LOW_ON_PCT`: a heal takes as long as the first strikes of what is drawn, and
    /// those would find the member still low.
    constexpr float LOW_PCT = 35.0f;
    constexpr float LOW_ON_PCT = 55.0f;
    /// On the last way to a stand that a hazard comes over soon the healer walks close behind: one that is held on the way there stands in the hazard,
    /// out of the shelter, while the pack strikes the puller.
    constexpr float LEAD_HAZARD_YD = 20.0f;
    constexpr float HAZARD_CLOSED_YD = 15.0f;
    /// How soon the hazard comes for that.
    constexpr uint32 HAZARD_SOON_MS = 20000;
    /// The puller spends no speed spell on its draw with its healer farther behind than one that has closed up.
    constexpr float SPEED_YD = CLOSED_YD;

    struct View
    {
        bool Healer = false;        // a living healer that fights is on the map
        bool Waiting = false;
        float HealerYd = 0.0f;
        float ApartYdS = 0.0f;      // how fast the two part (below 0: the healer closes up)
        bool Held = false;          // a patrol, or its use of a boon, holds the healer on its way to the puller
        bool Comes = false;         // it stayed behind to drink and is at the stand before the puller
        bool Noticed = false;       // a creature nobody has pulled comes to notice the puller where it is
        bool Hurt = false;          // the healer, or a member behind the puller, is hurt or dies of its auras
        float PullerPct = 100.0f;
        bool HealerAhead = false;   // the healer is nearer the stand the puller walks to: it stops for the puller (`BotHealerReach::WaitsOnWayBack`)
        float StandYd = -1.0f;      // what is left of the walk to the stand; below 0: a creature is still to be drawn
        bool Hazard = false;        // the puller is on the last way to a stand that a hazard comes over within `HAZARD_SOON_MS`
        float LowestPct = 100.0f;   // the lowest health of the members beside the puller
        uint32 WaitMs = 0;          // this wait
        uint32 WaitsMs = 0;         // the gather's waits before it
        uint32 SinceMs = 0;         // since the last wait ended; 0: none was
    };

    constexpr bool Waits(View const& view)
    {
        // Past `FAR_YD` it is waited for while a member is hurt: nothing else brings that one's health back.
        bool const far = view.HealerYd > FAR_YD, draws = view.StandYd < 0.0f;
        if (!view.Healer || view.PullerPct < PULLER_PCT || (far && !(draws && (view.Waiting || view.Hurt))))
            return false;
        bool const healthy = view.PullerPct >= HEALTHY_PCT, bound = view.Held || far;
        uint32 const waitMs = bound ? HELD_WAIT_MS : WAIT_MS, waitsMs = bound ? HELD_WAITS_MS : WAITS_MS;
        bool const low = draws && view.LowestPct < (view.Waiting ? LOW_ON_PCT : LOW_PCT);
        if ((view.HealerAhead || (view.Comes && !view.Hurt)) && !low)
            return false;
        if (view.Waiting)
            return (low || view.Held || view.HealerYd > (view.Hazard ? HAZARD_CLOSED_YD : healthy ? HEALTHY_CLOSED_YD : CLOSED_YD)) && view.WaitMs < waitMs && view.WaitsMs + view.WaitMs < waitsMs;
        if ((view.HealerYd <= (view.Hazard ? LEAD_HAZARD_YD : BEGIN_YD) && !low) || view.WaitsMs >= waitsMs || (!view.Held && view.SinceMs && view.SinceMs < AGAIN_MS))
            return false;
        if (!low && !view.Hurt && !view.Held && !view.Hazard && view.ApartYdS <= 0.0f && view.PullerPct >= DRAWS_ON_PCT)
            return false;
        if (low || far)
            return !view.Noticed;
        // The rest of a short walk to the stand is walked: the healer comes there.
        if (view.StandYd >= 0.0f && view.StandYd < CLOSED_YD)
            return false;
        if ((view.Held || healthy) && view.Noticed)
            return false;
        float const leadYd = view.Hazard ? LEAD_HAZARD_YD : view.Held ? LEAD_HELD_YD : healthy ? LEAD_HEALTHY_YD : view.Hurt ? LEAD_HURT_YD : LEAD_YD;
        return view.HealerYd + std::max(0.0f, view.ApartYdS) * AHEAD_SEC > leadYd;
    }

    /// \a back: on the way back to the stand, where the healer is.
    constexpr bool SpendsSpeed(float healerYd, bool back) { return back || healerYd <= SPEED_YD; }
}

#endif // TRINITYCORE_BOT_PULL_LEAD_H
