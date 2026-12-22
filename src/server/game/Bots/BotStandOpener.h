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
#include <cmath>

/// How the damage dealers open on a gathered pack: when it counts as stacked, which of its creatures a melee member waits
/// for at the stand, and when a major cooldown is kept for the next stand. Plain numbers in, no world read:
/// `BotPullApproachOrders::PackStacked`, `BotAI::UpdateChainGatherAssist` and `BotLustOrders` fill them.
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

    /// Whether a melee member at the stand waits for a creature instead of walking out to it: it runs to the puller
    /// (\a attacksTank, \a moving) and is still \a yd yards (its own reach taken off) from it, beyond \a stackYd.
    inline bool WaitsForCreature(bool attacksTank, bool moving, float yd, float stackYd)
    {
        return attacksTank && moving && yd > stackYd;
    }

    /// Whether a member at the stand goes for the creature its order names instead of its own pick: the stand has begun (\a stands), the
    /// order is to strike (\a focus) a creature the party kills first (\a killFirst), which casts where it was summoned until it dies.
    inline bool TakesOrder(bool stands, bool focus, bool killFirst)
    {
        return stands && focus && killFirst;
    }

    /// The tank's threat on a creature, percent of the creature's maximum health, from which the tank has struck it (aggro by
    /// proximity and a taunt on a fresh creature leave none).
    inline constexpr float TANK_STRUCK_PCT = 0.5f;
    /// A creature this near the tank (yards, its reach taken off) is in the tank's next area hits.
    inline constexpr float TANK_REACH_YD = 12.0f;

    inline bool Struck(float tankThreatPct)
    {
        return tankThreatPct >= TANK_STRUCK_PCT;
    }

    /// Whether a member strikes a creature while the puller still draws the gather. One that attacks another member
    /// (\a attacksTank false) is always fought. One on the puller is a damage dealer's as soon as the puller has struck it; the
    /// healer (\a healer) leaves it until the stand, its first damage would turn the creatures drawn without a hit on it.
    inline bool StrikesWhileDrawn(bool healer, bool attacksTank, float tankThreatPct)
    {
        return !attacksTank || (!healer && Struck(tankThreatPct));
    }

    /// Whether a member other than the tank waits before it opens on a pack creature: it is only flagged for the fight (the puller
    /// chose it and has not reached it, \a engaged false), or it runs after the tank (\a attacksTank, \a moving), \a tankYd
    /// yards behind, and the tank has not struck it (\a tankThreatPct): the first hit would turn it on the member.
    inline bool WaitsForTank(bool engaged, bool attacksTank, bool moving, float tankYd, float tankThreatPct)
    {
        return !engaged || (attacksTank && moving && tankYd > TANK_REACH_YD && !Struck(tankThreatPct));
    }

    /// The fight now or the next one, as the major cooldowns' hold reads it: its stand \a InSec from now.
    struct Stand
    {
        double InSec = 0.0;
        uint32 Creatures = 0;
        bool Boss = false;
        double Sec = 0.0;               // how long it lasts from its stand (the fight now: from now), 0: not known
    };

    /// A major is kept for a stand at most this many seconds away with at least this many creatures and this many times the
    /// creatures left now. A longer wait costs more fight time than the larger stand gives back.
    inline constexpr double BURST_WAIT_SEC = 30.0;
    inline constexpr uint32 BURST_WAIT_CREATURES = 5;
    inline constexpr double BURST_WAIT_RATIO = 2.0;

    /// In a fight's last seconds a major is kept for the next stand when more of its window falls into that one. The window's
    /// worth is the seconds of it the fight lasts times the damage on its creatures; waiting costs its share of the cooldown.
    inline constexpr double BURST_END_SEC = 10.0;
    inline constexpr double BURST_WINDOW_SEC = 20.0;
    inline constexpr double BURST_COOLDOWN_SEC = 60.0;
    inline constexpr double BURST_AOE_EXP = 0.6;

    inline double BurstWorth(Stand const& stand)
    {
        return std::min(stand.Sec, BURST_WINDOW_SEC) * std::pow(double(stand.Creatures), BURST_AOE_EXP);
    }

    inline bool BurstWaitsAtEnd(Stand const& now, Stand const& next)
    {
        return now.Creatures && next.Creatures && now.Sec > 0.0 && now.Sec <= BURST_END_SEC && next.InSec < BURST_COOLDOWN_SEC
            && BurstWorth(now) < BurstWorth(next) * (1.0 - next.InSec / BURST_COOLDOWN_SEC);
    }

    /// Whether the damage dealers keep a ready major cooldown out of the fight \a now for the stand \a next.
    inline bool BurstWaits(Stand const& now, Stand const& next)
    {
        if (now.Boss)
            return false;
        return BurstWaitsAtEnd(now, next)
            || (now.Creatures && next.Creatures >= BURST_WAIT_CREATURES && next.InSec <= BURST_WAIT_SEC
                && double(next.Creatures) >= BURST_WAIT_RATIO * double(now.Creatures));
    }
}

#endif // TRINITYCORE_BOT_STAND_OPENER_H
