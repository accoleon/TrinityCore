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

#ifndef TRINITYCORE_BOT_STAND_OPENER_H
#define TRINITYCORE_BOT_STAND_OPENER_H

#include "Define.h"
#include <algorithm>

/// How the damage dealers open on a gathered pack: when it counts as stacked, and which of its creatures a melee member
/// waits for at the stand. Plain numbers in, no world read: `BotPullApproachOrders::PackStacked` and
/// `BotAI::UpdateChainGatherAssist` fill them.
namespace BotStandOpener
{
    /// How long after a carry gather's boss was pulled the carried pack is waited for.
    inline constexpr uint32 CARRY_CLOSE_MS = 8000;

    /// Whether at least \a pct percent of the \a fighting creatures stand together: \a nearTank within the cleave's yards of
    /// the puller or \a nearVictim within them of the asking member's own target (where its cleave lands). No creature
    /// fighting: nothing to wait for.
    inline bool Stacked(uint32 fighting, uint32 nearTank, uint32 nearVictim, float pct)
    {
        return !fighting || float(std::max(nearTank, nearVictim)) * 100.0f >= pct * float(fighting);
    }

    /// Whether the asking member's own cleave reaches the stack: a ranged member's does from its place; a melee member's once it stands
    /// within \a yd of the puller (\a tankYd) or in reach of its target (\a targetInReach).
    inline bool CleaveReaches(bool melee, float tankYd, bool targetInReach, float yd)
    {
        return !melee || targetInReach || tankYd <= yd;
    }

    /// From this many creatures round the puller on, a member away from them holds its burst.
    inline constexpr uint32 OFF_PACK_MIN = 5;

    /// Whether the asking member is off the pack: \a atTank of the creatures the puller fights stand round the puller, and the member's own
    /// area abilities (round itself or its target) strike less than half as many (\a atMember).
    inline bool OffPack(uint32 atTank, uint32 atMember)
    {
        return atTank >= OFF_PACK_MIN && atMember * 2 < atTank;
    }

    /// Whether a melee member at the stand waits for a creature instead of walking out to it: it runs to the puller
    /// (\a attacksTank, \a moving) and is still \a yd yards (its own reach taken off) from it, beyond \a stackYd.
    inline bool WaitsForCreature(bool attacksTank, bool moving, float yd, float stackYd)
    {
        return attacksTank && moving && yd > stackYd;
    }

    /// Whether the healer lets a creature that attacks it come while the gather is drawn and stacked: it goes on to the puller, and strikes
    /// the creature once that is in its melee reach (\a inMelee). A walk out to it ends among the creatures nobody holds.
    inline bool HealerLetsCome(bool healer, bool attacksHealer, bool inMelee)
    {
        return healer && attacksHealer && !inMelee;
    }

    /// Whether a member at the stand goes for the creature its order names instead of its own pick: the stand has begun (\a stands), the
    /// order is to strike (\a focus) a creature the party kills first (\a killFirst), which casts where it was summoned until it dies.
    /// A prison on a member (\a prison) is struck during the draw too: the pack comes to no stand before the puller is free, and a
    /// member held at the wait point is not at the stand when the pack is. A \a summoner is ordered once the tank has struck it and is struck from then on.
    inline bool TakesOrder(bool stands, bool focus, bool killFirst, bool prison, bool summoner = false)
    {
        return focus && (((stands || prison) && killFirst) || summoner);
    }

    /// The tank's threat on a creature, percent of the creature's maximum health, from which the tank has struck it (aggro by
    /// proximity and a taunt on a fresh creature leave none).
    inline constexpr float TANK_STRUCK_PCT = 0.5f;

    inline bool Struck(float tankThreatPct)
    {
        return tankThreatPct >= TANK_STRUCK_PCT;
    }

    /// Whether the tank's \a threat holds a creature of \a maxHealth against a first hit of another member. On a \a boss any threat
    /// counts: half a percent of its health takes the tank seconds, and a boss is no pack that scatters.
    inline bool HoldsByStrike(float threat, uint64 maxHealth, bool boss)
    {
        return boss ? threat > 0.0f : maxHealth && Struck(100.0f * threat / float(maxHealth));
    }

    /// Whether a member strikes a creature while the puller still draws the gather. One that attacks another member
    /// (\a attacksTank false) is always fought. One on the puller is a damage dealer's as soon as the puller has struck it; the
    /// healer (\a healer) leaves it until the stand, its first damage would turn the creatures drawn without a hit on it.
    inline bool StrikesWhileDrawn(bool healer, bool attacksTank, float tankThreatPct)
    {
        return !attacksTank || (!healer && Struck(tankThreatPct));
    }

    /// Whether a creature's first hit is the tank's at all: one that attacks on sight, and a \a boss that stands until it is struck (\a defensive).
    constexpr bool TankOpens(bool aggressive, bool defensive, bool boss)
    {
        return aggressive || (defensive && boss);
    }

    /// How long the healer keeps a heal that reaches the tank back for the tank's first strike on what runs at it, and the health from which the tank
    /// and the healed member can wait for it.
    inline constexpr uint32 HEAL_WAIT_MS = 2500;
    inline constexpr float HEAL_WAIT_PCT = 60.0f;

    /// Whether a heal that reaches the tank waits: every creature that attacks the tank without a strike of it turns on the healer by the heal's
    /// threat, and a blow of each takes \a blowShares of the healer's health together. \a lowestPct: the lower health of tank and healed member,
    /// \a falls: one of them dies without the heal.
    constexpr bool HealWaits(float blowShares, float lowestPct, bool falls, uint32 waitedMs)
    {
        return blowShares > 0.0f && lowestPct >= HEAL_WAIT_PCT && !falls && waitedMs < HEAL_WAIT_MS;
    }
}

#endif // TRINITYCORE_BOT_STAND_OPENER_H
