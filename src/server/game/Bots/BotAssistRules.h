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
}

#endif // TRINITYCORE_BOT_ASSIST_RULES_H
