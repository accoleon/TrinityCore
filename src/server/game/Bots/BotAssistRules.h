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

#ifndef TRINITYCORE_BOT_ASSIST_RULES_H
#define TRINITYCORE_BOT_ASSIST_RULES_H

#include "Define.h"
#include <tuple>
#include <vector>

/// The party assist's rules for a creature that attacks nobody, on plain values so they are tested offline.
namespace BotAssistRules
{
    /// A creature as the assist reads it.
    struct IdleView
    {
        bool HasVictim = false;         // it attacks someone
        bool PriorityAdd = false;       // an engaged encounter's priority add (`BotEncounter::IsPriorityAddInCombat`)
        bool KillFirst = false;         // the guide's `kill_first` names it
        bool InCombat = false;
        bool HoldsMember = false;       // a member of the party summoned it: a prison around that member
        bool Ordered = false;           // the member's accepted target order names it
    };

    /// Whether the creature is one the party kills although it attacks nobody: a priority add, or a kill-first creature that
    /// fights the party or holds a member (a prison enters combat only at the first hit on it).
    constexpr bool KilledWhileIdle(IdleView const& view)
    {
        return view.PriorityAdd || (view.KillFirst && (view.InCombat || view.HoldsMember));
    }

    /// Whether a member other than the tank leaves the creature for the one that hits a member (\a memberHit).
    constexpr bool LeavesIdle(IdleView const& view, bool memberHit)
    {
        return memberHit && !view.HasVictim && !view.Ordered && !KilledWhileIdle(view);
    }

    /// Whether a damage dealer waits for the tank's first strike: its target attacks the tank (\a onTank) and of the creatures
    /// that do so beside it (\a pack, the target included) more than half have no threat from the tank (\a unstruck). A tank that
    /// pulled by walking in holds nothing: the first damage of another member turns the pack on it. Bounded by \a limitMs, so a
    /// tank that cannot strike leaves nobody idle.
    constexpr bool WaitsForTankStrike(bool onTank, uint32 unstruck, uint32 pack, uint32 waitedMs, uint32 limitMs)
    {
        return onTank && unstruck * 2 > pack && waitedMs < limitMs;
    }

    /// How long a target the member cannot strike stays out of its picks.
    inline constexpr uint32 SET_ASIDE_MS = 2000;

    /// Whether a member leaves a target it cannot strike now for another enemy: not the tank, whose target it holds, not at a boss
    /// (\a encounter), whose creatures the mechanics choose, and only with another one in its reach.
    constexpr bool SetsAside(bool tank, bool encounter, bool otherInReach)
    {
        return !tank && !encounter && otherInReach;
    }

    /// An enemy the party fights, as a member reads it whose place a mechanic holds.
    struct HeldSpotView
    {
        bool InReach = false;           // its strikes reach it from where it stands
        bool Ordered = false;           // its accepted target order names it
        bool Held = false;              // it strikes it now
        uint64 Health = 0;
    };

    /// The enemy a member strikes that may not walk: of those in its reach the ordered one, the one it strikes, the one with the
    /// most health; with none in reach the ordered one, then the one it strikes. The index in \a enemies, -1 for none.
    inline int32 HeldSpotPick(std::vector<HeldSpotView> const& enemies)
    {
        int32 best = -1;
        auto const rank = [](HeldSpotView const& view) { return std::make_tuple(view.InReach, view.Ordered, view.Held, view.Health); };
        for (std::size_t i = 0; i < enemies.size(); ++i)
        {
            HeldSpotView const& view = enemies[i];
            if (!view.InReach && !view.Ordered && !view.Held)
                continue;
            if (best < 0 || rank(view) > rank(enemies[best]))
                best = int32(i);
        }
        return best;
    }
}

#endif // TRINITYCORE_BOT_ASSIST_RULES_H
