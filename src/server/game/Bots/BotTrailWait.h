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

#ifndef TRINITYCORE_BOT_TRAIL_WAIT_H
#define TRINITYCORE_BOT_TRAIL_WAIT_H

#include "Define.h"

/// When the puller of a gather waits for a creature it drew and left behind, on plain values (`BotPullApproachOrders::WaitsForTrail`). The creature
/// runs at the puller, not along the puller's way (`BotWayRules::ChaseOf`): the farther it is behind, the more of the way round what waits it cuts off. The party's
/// damage over time ticks on it wherever it is, and a tick sets off the strikes of worn procs round it.
namespace BotTrailWait
{
    /// A creature nearer than this follows in the puller's steps.
    constexpr float BEHIND_YD = 20.0f;
    /// The wait ends with it this near.
    constexpr float CLOSED_YD = 12.0f;
    /// A creature nobody has pulled is likely struck when the run stays this long within the reach of the strikes. A tick on one creature of the pack
    /// seldom sets one off, and a wait costs the strikes of all that is drawn for as long as it lasts.
    constexpr float STRUCK_SEC = 3.0f;
    /// The same for a creature on a patrol, which costs the party its whole fight when it joins: a run past it is short, for it walks too.
    constexpr float PATROL_STRUCK_SEC = 1.0f;
    /// The longest one wait lasts, and all of a gather's: the creatures drawn strike the puller meanwhile.
    constexpr uint32 WAIT_MS = 6000;
    constexpr uint32 WAITS_MS = 10000;
    /// After a wait the puller walks at least this long.
    constexpr uint32 AGAIN_MS = 4000;
    /// Below this health the puller does not stand on the way: the stand has its defensives and the party.
    constexpr float PULLER_PCT = 50.0f;
    /// How often the walks are looked at.
    constexpr uint32 CHECK_MS = 500;

    struct View
    {
        bool Waiting = false;
        bool Carries = false;       // a living creature of the party's fight that attacks the puller, with the party's damage over time on it
        float BehindYd = 0.0f;
        bool CutsHere = false;      // its run to where the puller is leads past a creature nobody has pulled
        bool CutsOn = false;        // its run after the puller, that walks on, does
        float PullerPct = 100.0f;
        uint32 WaitMs = 0;          // this wait
        uint32 WaitsMs = 0;         // the gather's waits before it
        uint32 SinceMs = 0;         // since the last wait ended; 0: none was
        bool Noticed = false;       // a creature nobody has pulled, a patrol on its walk included, notices the puller where it stands
    };
    /// A wait begins where nothing notices the puller for its whole length, and ends this long before a patrol does.
    constexpr float NOTICED_SEC = 2.0f;

    constexpr bool Waits(View const& view)
    {
        if (!view.Carries || view.Noticed || view.PullerPct < PULLER_PCT)
            return false;
        if (view.Waiting)
            return view.BehindYd > CLOSED_YD && view.WaitMs < WAIT_MS && view.WaitsMs + view.WaitMs < WAITS_MS;
        if (view.BehindYd < BEHIND_YD || view.WaitsMs >= WAITS_MS || (view.SinceMs && view.SinceMs < AGAIN_MS))
            return false;
        // Where its run leads past one already, standing here keeps nothing off it.
        return view.CutsOn && !view.CutsHere;
    }
}

#endif // TRINITYCORE_BOT_TRAIL_WAIT_H
