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
/// draws on whatever its lead: the logged one runs its whole draw with the healer up to 49 yd behind, and the healer closes up at the stand. One that
/// is hurt stands with what it drew until the healer has closed up.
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
    /// After a wait the puller walks at least this long.
    constexpr uint32 AGAIN_MS = 4000;
    /// From this health on the puller does not wait.
    constexpr float HEALTHY_PCT = 60.0f;
    /// Below this one it does not stand on the way either: the stand has its defensives and the party.
    constexpr float PULLER_PCT = 40.0f;
    /// The puller spends no speed spell on its draw with its healer farther behind: the logged one rolls on at 31 yd.
    constexpr float SPEED_YD = 32.0f;

    struct View
    {
        bool Healer = false;        // a living healer that fights is on the map
        bool Waiting = false;
        float HealerYd = 0.0f;
        float ApartYdS = 0.0f;      // how fast the two part (below 0: the healer closes up)
        bool Hurt = false;          // the healer, or a member behind the puller, is hurt or dies of its auras
        float PullerPct = 100.0f;
        float StandYd = -1.0f;      // what is left of the walk to the stand; below 0: a creature is still to be drawn
        uint32 WaitMs = 0;          // this wait
        uint32 WaitsMs = 0;         // the gather's waits before it
        uint32 SinceMs = 0;         // since the last wait ended; 0: none was
    };

    constexpr bool Waits(View const& view)
    {
        if (!view.Healer || view.HealerYd > FAR_YD || view.PullerPct < PULLER_PCT || view.PullerPct >= HEALTHY_PCT)
            return false;
        if (view.Waiting)
            return view.HealerYd > CLOSED_YD && view.WaitMs < WAIT_MS && view.WaitsMs + view.WaitMs < WAITS_MS;
        if (view.HealerYd <= BEGIN_YD || view.WaitsMs >= WAITS_MS || (view.SinceMs && view.SinceMs < AGAIN_MS))
            return false;
        // The rest of a short walk to the stand is walked: the healer comes there.
        if (view.StandYd >= 0.0f && view.StandYd < CLOSED_YD)
            return false;
        return view.HealerYd + std::max(0.0f, view.ApartYdS) * AHEAD_SEC > (view.Hurt ? LEAD_HURT_YD : LEAD_YD);
    }

    /// \a back: on the way back to the stand, where the healer is.
    constexpr bool SpendsSpeed(float healerYd, bool back) { return back || healerYd <= SPEED_YD; }
}

#endif // TRINITYCORE_BOT_PULL_LEAD_H
