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

#ifndef TRINITYCORE_BOT_HELD_MEMBER_H
#define TRINITYCORE_BOT_HELD_MEMBER_H

#include "Define.h"
#include <algorithm>

/// A member a prison holds away from its party, on plain values. Nobody breaks such a prison from the pack and no heal reaches it, so the party comes to it: the
/// damage dealers strike the prison first (`BotAITargetOrders`), the healer walks until it reaches the member (`BotDispelPlan::PlanHealCrossing`), and
/// the puller of a gather walks no farther off until the member is free and near again (`BotPullApproachOrders::WaitsForMember`). It begins no further
/// pull meanwhile (`BotPrepOrders`).
namespace BotHeldMember
{
    /// The puller goes no farther than this from a held member.
    constexpr float APART_YD = 30.0f;
    /// A member that was freed is with the party again this near the puller.
    constexpr float CLOSED_YD = 22.0f;
    /// The longest one wait lasts, and all of a gather's: the creatures drawn strike the puller meanwhile.
    constexpr uint32 WAIT_MS = 14000;
    constexpr uint32 WAITS_MS = 24000;
    /// Below this health the puller does not stand on the way: the stand has its defensives and the party.
    constexpr float PULLER_PCT = 30.0f;
    /// The longest a fight's end waits with the next pull for a held member.
    constexpr uint32 PULL_WAIT_MS = 10000;

    /// Whether a held member is away from the party: its healer does not reach it (\a reached: in range and in sight), or it stands off the tank (\a tankYd).
    constexpr bool Apart(bool reached, float tankYd) { return !reached || tankYd > APART_YD; }

    struct View
    {
        bool Draws = false;         // the puller walks on a gather with what it drew
        bool Waiting = false;       // it stands for the member already
        bool Held = false;          // a prison holds the member
        bool Reached = true;        // the healer reaches it
        bool Struck = false;        // the creature that follows the puller strikes the held member here, and not where the puller goes next
        float PullerYd = 0.0f;      // the member's distance to the puller
        float GoalYd = 0.0f;        // ... and to where the puller goes next
        float PullerPct = 100.0f;
        uint32 WaitMs = 0;          // this wait
        uint32 WaitsMs = 0;         // the gather's waits, this one included
    };

    constexpr bool Waits(View const& view)
    {
        if (!view.Draws || view.PullerPct < PULLER_PCT || view.WaitMs >= WAIT_MS || view.WaitsMs >= WAITS_MS)
            return false;
        if (view.Struck)
            return false;
        if (view.Held)
            return Apart(view.Reached, std::max(view.PullerYd, view.GoalYd));
        return view.Waiting && view.PullerYd > CLOSED_YD;
    }

    /// Whether the next pull waits for a member a prison holds; \a sinceMs: how long it has waited so. One that walks comes after the puller by itself.
    constexpr bool KeepsPull(bool held, uint32 sinceMs) { return held && sinceMs < PULL_WAIT_MS; }
}

#endif // TRINITYCORE_BOT_HELD_MEMBER_H
