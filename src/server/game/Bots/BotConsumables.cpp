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

#include "BotConsumables.h"
#include "BotEventLog.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "SpellAuraDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include <cstring>
#include <map>
#include <mutex>

namespace BotConsumables
{
namespace
{
    constexpr uint32 BIT(Category c) { return 1u << uint32(c); }

    constexpr uint32 HEALTHSTONE_ENTRY = 5512;
    constexpr uint32 NONE_LOG_INTERVAL_MS = 30000;

    std::mutex _noneMutex;
    std::map<std::pair<uint64, uint8>, uint32> _noneLogged;   // (bot, category) -> getMSTime of the last line

    bool NoneDue(Player const* bot, Category category)
    {
        uint32 const now = getMSTime();
        std::lock_guard<std::mutex> lock(_noneMutex);
        uint32& last = _noneLogged[{ bot->GetGUID().GetCounter(), uint8(category) }];
        if (last && now - last < NONE_LOG_INTERVAL_MS)
            return false;
        last = now;
        return true;
    }
}

char const* Name(Category category)
{
    switch (category)
    {
        case Category::Drink:       return "drink";
        case Category::Food:        return "food";
        case Category::HealPotion:  return "heal_potion";
        case Category::ManaPotion:  return "mana_potion";
        case Category::Healthstone: return "healthstone";
        default:                    return "?";
    }
}

bool ParseCategory(std::string_view text, Category& out)
{
    for (uint8 i = 0; i < uint8(Category::Count); ++i)
        if (text == Name(Category(i)))
        {
            out = Category(i);
            return true;
        }
    return false;
}

uint32 UseSpell(ItemTemplate const* proto)
{
    if (!proto)
        return 0;
    for (ItemEffectEntry const* effect : proto->Effects)
        if (effect && effect->TriggerType == ITEM_SPELLTRIGGER_ON_USE && effect->SpellID > 0)
            return uint32(effect->SpellID);
    return 0;
}

uint32 Classify(ItemTemplate const* proto)
{
    if (!proto || proto->GetClass() != ITEM_CLASS_CONSUMABLE)
        return 0;
    uint32 const spellId = UseSpell(proto);
    if (!spellId)
        return 0;
    SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    if (!spell)
        return 0;

    // The healthstone family: the warlock stone (5512) and any later one by name; its spell is a
    // percentage heal, which no potion uses.
    bool const stone = proto->GetId() == HEALTHSTONE_ENTRY
        || (proto->GetName(DEFAULT_LOCALE) && strstr(proto->GetName(DEFAULT_LOCALE), "Healthstone"));
    uint32 mask = 0;
    for (SpellEffectInfo const& effect : spell->GetEffects())
    {
        switch (effect.Effect)
        {
            case SPELL_EFFECT_APPLY_AURA:
                // Food/drink: the seated regeneration auras (health 20 / power 21, mana for a drink).
                if (effect.ApplyAuraName == SPELL_AURA_OBS_MOD_HEALTH)
                    mask |= BIT(Category::Food);
                else if (effect.ApplyAuraName == SPELL_AURA_OBS_MOD_POWER && effect.MiscValue == POWER_MANA)
                    mask |= BIT(Category::Drink);
                break;
            case SPELL_EFFECT_HEAL:
            case SPELL_EFFECT_HEAL_PCT:
                mask |= stone ? BIT(Category::Healthstone) : BIT(Category::HealPotion);
                break;
            case SPELL_EFFECT_ENERGIZE:
            case SPELL_EFFECT_ENERGIZE_PCT:
                if (effect.MiscValue == POWER_MANA)
                    mask |= BIT(Category::ManaPotion);
                break;
            default:
                break;
        }
    }
    // A stone is only ever the healthstone category (a potion rule must not eat it).
    if (stone)
        mask &= BIT(Category::Healthstone);
    return mask;
}

uint64 Strength(ItemTemplate const* proto)
{
    if (!proto)
        return 0;
    return (uint64(proto->GetBaseRequiredLevel()) << 48) | (uint64(proto->GetBaseItemLevel()) << 32) | uint64(proto->GetId());
}

uint32 Count(Player const* bot, Category category)
{
    if (!bot)
        return 0;
    uint32 count = 0;
    bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
    {
        ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
        if (!proto || !(Classify(proto) & BIT(category)))
            return ItemSearchCallbackResult::Continue;
        if (bot->CanUseItem(proto) != EQUIP_ERR_OK)
            return ItemSearchCallbackResult::Continue;
        count += item->GetCount();
        return ItemSearchCallbackResult::Continue;
    });
    return count;
}

UseResult Use(Player* bot, Category category, bool inCombat, uint32& itemEntry, uint32& spellId)
{
    Item* best = nullptr;
    uint64 bestRank = 0;
    bool anyCooldown = false;
    bool anyAura = false;
    bool anySeat = false;

    bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
    {
        ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
        if (!proto || !(Classify(proto) & BIT(category)))
            return ItemSearchCallbackResult::Continue;
        if (bot->CanUseItem(proto) != EQUIP_ERR_OK)
            return ItemSearchCallbackResult::Continue;
        uint32 const spell = UseSpell(proto);
        SpellInfo const* spellInfo = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!spellInfo)
            return ItemSearchCallbackResult::Continue;
        // Item 946: a seat that does not allow the item's spell (SpellInfo::CheckVehicle: Crowley's Horse seat 5106)
        // makes the item unusable here, as the core would refuse it with SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW.
        if (bot->GetVehicle() && spellInfo->CheckVehicle(bot) != SPELL_CAST_OK)
        {
            anySeat = true;
            return ItemSearchCallbackResult::Continue;
        }
        if (!bot->GetSpellHistory()->IsReady(spellInfo, proto->GetId()))
        {
            anyCooldown = true;
            return ItemSearchCallbackResult::Continue;
        }
        if (bot->HasAura(spell))
        {
            anyAura = true;
            return ItemSearchCallbackResult::Continue;
        }
        uint64 const rank = Strength(proto);
        if (!best || rank > bestRank)
        {
            best = item;
            bestRank = rank;
        }
        return ItemSearchCallbackResult::Continue;
    });

    if (!best)
    {
        UseResult const why = anyCooldown ? UseResult::Cooldown : anyAura ? UseResult::AuraUp : UseResult::Empty;
        if (NoneDue(bot, category))
            BotEvent("Items", "consumable", "none").Bot(bot).Str("category", Name(category))
                .Str("why", why == UseResult::Cooldown ? "cooldown" : why == UseResult::AuraUp ? "aura_up" : anySeat ? "vehicle_seat" : "empty").Emit();
        return why;
    }

    itemEntry = best->GetEntry();
    spellId = UseSpell(best->GetTemplate());
    // Read before the cast: an instant heal/energize lands inside CastItemUseSpell.
    float const hpBefore = bot->GetHealthPct();
    float const manaBefore = bot->GetMaxPower(POWER_MANA) ? bot->GetPowerPct(POWER_MANA) : 100.0f;
    if (bot->IsMounted())
        bot->Dismount();
    bot->CastItemUseSpell(best, spellId, SpellCastTargets(), ObjectGuid::Empty, {});
    BotEvent("Items", "consumable", "used").Bot(bot).Str("category", Name(category)).UInt("item", itemEntry)
        .Str("name", best->GetTemplate()->GetName(DEFAULT_LOCALE)).Real("hp", hpBefore).Real("mana", manaBefore)
        .Bool("in_combat", inCombat).Bool("recuperate", HasRecuperateHeal(bot)).Emit();
    return UseResult::Used;
}

uint32 RecuperateHealSpell()
{
    static uint32 const healSpell = []() -> uint32
    {
        SpellInfo const* channel = sSpellMgr->GetSpellInfo(1231411, DIFFICULTY_NONE);
        if (!channel)
            return 0;
        for (SpellEffectInfo const& effect : channel->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_TRIGGER_SPELL) && effect.TriggerSpell)
                return effect.TriggerSpell;
        return 0;
    }();
    return healSpell;
}

bool HasRecuperateHeal(Player const* bot)
{
    uint32 const heal = RecuperateHealSpell();
    return bot && heal && bot->HasAura(heal);
}

}
