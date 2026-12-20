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

#ifndef TRINITYCORE_BOT_DUNGEON_PREP_RULES_H
#define TRINITYCORE_BOT_DUNGEON_PREP_RULES_H

#include "Define.h"

/// The between-pulls mana decisions of a dungeon run (BotDungeonMgr's healer hold and keystone start), on plain
/// values so they are tested offline.
namespace BotDungeonPrepRules
{
    /// A healer below its ready line regains no mana in a hold: mana is its shortfall (health is the lower one only
    /// when it heals itself), it is not drinking and it carries no drink.
    constexpr bool HealerRegainsNoMana(float manaPct, float healthPct, bool drinking, uint32 drinksCarried)
    {
        return manaPct <= healthPct && !drinking && drinksCarried == 0;
    }

    /// Before the keystone goes in, a healer is waited for while it drinks to full, or while it is below its ready
    /// line for mana (not health, which it heals itself) with a drink to drink.
    constexpr bool KeystoneWaitsForDrink(bool drinking, float manaPct, float healthPct, bool ready, uint32 drinksCarried)
    {
        return manaPct < 100.0f && (drinking || (!ready && drinksCarried > 0 && manaPct <= healthPct));
    }

    /// The drinks a member that drinks is stocked with at a run's start: none while it carries \a low or more,
    /// else up to \a stack.
    constexpr uint32 DrinksToSupply(uint32 carried, uint32 low, uint32 stack)
    {
        return carried >= low || carried >= stack ? 0 : stack - carried;
    }
}

#endif
