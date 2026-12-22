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

#ifndef TRINITYCORE_BOT_PULL_JAIL_H
#define TRINITYCORE_BOT_PULL_JAIL_H

#include "Define.h"
#include <algorithm>

/// When the puller of a chained gather waits before the leg of a creature that imprisons members (a jailer:
/// `BotPullApproachOrders::Jails`), on plain values. The prison is broken by the damage dealers beside it, and the jailer casts it
/// seconds after its aggro: a puller that is far ahead of its party then stands alone in its prison with the whole pack on it.
/// In the +19 to +25 Den of Nalorakk references a damage dealer stands within 6 yd of the tank at every one of 44 Glacial Tombs,
/// and the second nearest one within 40 yd as the jailer is tagged, 8 to 12 s before the first of them.
namespace BotPullJail
{
    /// The damage dealers that have to be near: two, or every living one of fewer.
    constexpr uint32 DEALERS = 2;
    /// Near enough for the jailer's leg: they reach the puller before the first prison.
    constexpr float NEAR_YD = 25.0f;
    /// Near enough for a walk on to a further creature once the jailer fights.
    constexpr float CLOSE_YD = 15.0f;
    /// The puller waits for its party this far from the jailer's pack: outside its reach, a short walk from the draw.
    constexpr float HOLD_YD = 38.0f;
    /// A jailer that walks off while the puller waits is let this much farther away before the walk goes on.
    constexpr float HOLD_SLACK_YD = 10.0f;
    /// A pack this near a jailer is not drawn without it: the leg waits as the jailer's own.
    constexpr float BESIDE_YD = 30.0f;
    /// A further creature this near is drawn from where the puller stands.
    constexpr float DRAW_YD = 28.0f;
    /// The farthest creature the puller walks on to once the jailer fights: a longer walk ends as the first prison lands, with
    /// the party still on its way.
    constexpr float WALK_ON_YD = 40.0f;
    /// The longest wait for the party before the jailer's leg, and before a further one.
    constexpr uint32 PARTY_MS = 8000;
    constexpr uint32 FOLLOW_MS = 4000;
    /// The longest all of a gather's waits last: an instance hazard and the warning before it.
    constexpr uint32 HELD_MAX_MS = 35000;
    /// The party is together at the stand this long after the draw; an instance hazard before that parts it.
    constexpr uint32 TOGETHER_MS = 4000;

    enum class Wait : uint8
    {
        None,       // the leg goes on
        Hazard,     // an instance hazard would come before the party stands together at the jailer: each member shelters where it is
        Party,      // too few damage dealers are near
        Leave       // the further creature is left to a later pull
    };

    inline char const* WaitName(Wait wait)
    {
        switch (wait)
        {
            case Wait::None:   return "none";
            case Wait::Hazard: return "hazard";
            case Wait::Party:  return "party";
            case Wait::Leave:  return "leave";
        }
        return "?";
    }

    struct View
    {
        bool LegJails = false;      // the leg's pack holds a jailer or stands beside one
        bool Waiting = false;       // the puller waits for its party before this leg already
        bool JailerFights = false;  // a jailer fights the party already
        float LegYd = 0.0f;         // the puller's distance to the nearest creature of the leg
        bool HazardMeets = false;   // an instance hazard would meet the puller on the way
        uint32 Dealers = 0;         // living damage dealers
        uint32 Near = 0;            // of them within NEAR_YD of the puller
        uint32 Close = 0;           // of them within CLOSE_YD
        uint32 PartyMs = 0;         // waited for the party before this leg
        uint32 HeldMs = 0;          // all waits of the gather
    };

    constexpr Wait Decide(View const& view)
    {
        uint32 const need = std::min(view.Dealers, DEALERS);
        if (view.JailerFights)
        {
            if (view.LegYd <= DRAW_YD)
                return Wait::None;
            if (view.LegYd > WALK_ON_YD)
                return Wait::Leave;
            if (view.Close >= need)
                return Wait::None;
            return view.PartyMs < FOLLOW_MS ? Wait::Party : Wait::Leave;
        }
        if (!view.LegJails || view.HeldMs >= HELD_MAX_MS)
            return Wait::None;
        if (view.HazardMeets)
            return Wait::Hazard;
        if (view.LegYd <= HOLD_YD + (view.Waiting ? HOLD_SLACK_YD : 0.0f) && view.Near < need && view.PartyMs < PARTY_MS)
            return Wait::Party;
        return Wait::None;
    }

    /// Whether the decision to go on stands for the rest of the leg: the puller is as near as it waits, so the party it leaves
    /// behind on the last yards does not stop it again.
    constexpr bool Settles(View const& view) { return view.JailerFights || view.LegYd <= HOLD_YD; }
}

#endif // TRINITYCORE_BOT_PULL_JAIL_H
