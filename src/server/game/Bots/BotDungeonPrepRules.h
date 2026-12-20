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

/// The between-pulls mana decisions, the keystone start's readiness test and top-up, and the guide boon's user pick of a
/// dungeon run (BotDungeonMgr's healer hold, `BotKeystoneOrders`, `BotBoonOrders`), on plain values so they are tested
/// offline.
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

    /// What a party member still lacks before the keystone goes in, in the order a player party prepares: the party
    /// buffs the group can give, then the buffs of the consumables it carries (a dish eaten to its Well Fed tick), then
    /// full health and mana. The party moves to the ready check at `Ready` for every member.
    enum class KeystonePrep : uint8 { Buffs = 0, Consumables = 1, Resources = 2, Ready = 3 };

    /// Health and mana at or above this percent count as full.
    constexpr float KEYSTONE_FULL_PCT = 99.0f;

    /// A member's stage: \a buffsMissing party buffs it lacks that a member can cast, \a consumablesMissing carried
    /// consumables whose buff it lacks, \a eating a dish's eating aura before its Well Fed tick, \a manaPct 100 for a
    /// member without mana.
    constexpr KeystonePrep KeystonePrepStage(uint32 buffsMissing, uint32 consumablesMissing, bool eating, float healthPct, float manaPct)
    {
        if (buffsMissing)
            return KeystonePrep::Buffs;
        if (consumablesMissing || eating)
            return KeystonePrep::Consumables;
        if (healthPct < KEYSTONE_FULL_PCT || manaPct < KEYSTONE_FULL_PCT)
            return KeystonePrep::Resources;
        return KeystonePrep::Ready;
    }

    constexpr char const* KeystonePrepName(KeystonePrep stage)
    {
        switch (stage)
        {
            case KeystonePrep::Buffs:       return "buffs";
            case KeystonePrep::Consumables: return "consumables";
            case KeystonePrep::Resources:   return "resources";
            default:                        return "ready";
        }
    }

    /// A member uses its consumables only once the whole party stands at \a partyStage `Consumables` or later: a dish
    /// eaten before the buffs are out is stood up by the buff casts.
    constexpr bool KeystoneConsumablesOpen(KeystonePrep partyStage)
    {
        return partyStage >= KeystonePrep::Consumables;
    }

    /// What a gathered member at the resources stage tops up from its bags: mana first (a member with mana below full,
    /// not drinking, carrying a drink), else health (below full, not eating, carrying food).
    enum class KeystoneTopUp : uint8 { None, Drink, Eat };
    constexpr KeystoneTopUp KeystoneTopUpOf(bool hasMana, float manaPct, bool drinking, uint32 drinks, float healthPct, bool eating,
        uint32 foods)
    {
        if (hasMana && manaPct < KEYSTONE_FULL_PCT && !drinking && drinks)
            return KeystoneTopUp::Drink;
        if (healthPct < KEYSTONE_FULL_PCT && !eating && foods)
            return KeystoneTopUp::Eat;
        return KeystoneTopUp::None;
    }

    /// A guide boon's user: a member that meets the use now (\a meets) beats one that must take the boon's form first, and
    /// among equals the nearer to the spawn. Whether the candidate at \a yd replaces the user picked so far (none:
    /// \a haveUser false).
    constexpr bool BoonUserBetter(bool meets, float yd, bool haveUser, bool userMeets, float userYd)
    {
        return !haveUser || (meets && !userMeets) || (meets == userMeets && yd < userYd);
    }

    /// The drinks a member that drinks is stocked with at a run's start: none while it carries \a low or more,
    /// else up to \a stack.
    constexpr uint32 DrinksToSupply(uint32 carried, uint32 low, uint32 stack)
    {
        return carried >= low || carried >= stack ? 0 : stack - carried;
    }
}

#endif
