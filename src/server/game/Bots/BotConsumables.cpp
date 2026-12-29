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
#include "BotBurstOrders.h"
#include "BotIds.h"
#include "BotEventLog.h"
#include "BotDungeonPrepRules.h"
#include "InstanceScript.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "CreatureData.h"
#include "DB2Stores.h"
#include "Log.h"
#include "ObjectMgr.h"
#include "ObjectGuid.h"
#include "Player.h"
#include "SpellAuraDefines.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "StringFormat.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "Spell.h"
#include "SpellDefines.h"
#include <array>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <vector>

namespace BotConsumables
{
namespace
{
    constexpr uint32 BIT(Category c) { return 1u << uint32(c); }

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

    std::mutex _failedMutex;
    std::map<std::pair<uint64, uint8>, uint32> _failedLogged;

    // One `consumable failed` row per bot and category a NONE_LOG_INTERVAL_MS: a refused use is retried every tick.
    bool FailedDue(Player const* bot, Category category)
    {
        uint32 const now = getMSTime();
        std::lock_guard<std::mutex> lock(_failedMutex);
        uint32& last = _failedLogged[{ bot->GetGUID().GetCounter(), uint8(category) }];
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
        case Category::Flask:       return "flask";
        case Category::DamagePotion: return "damage_potion";
        case Category::WellFed:     return "well_fed";
        case Category::AugmentRune: return "augment_rune";
        case Category::WeaponOil:   return "weapon_oil";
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

    // A weapon oil or stone puts a temporary enchant on an equipped weapon, used before a pull.
    if (spell->HasEffect(SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY))
        return BIT(Category::WeaponOil);

    // A flask (consumable subclass 3) is a timed self buff of its own spell, used before a pull.
    if (proto->GetSubClass() == ITEM_SUBCLASS_FLASK)
        return spell->HasEffect(SPELL_EFFECT_APPLY_AURA) ? BIT(Category::Flask) : 0;

    // An augment rune (consumable subclass 8) is a timed stat aura of its own spell, used before a pull.
    if (proto->GetSubClass() == ITEM_SUBCLASS_CONSUMABLE_OTHER)
    {
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsAura(SPELL_AURA_MOD_STAT) && spell->GetDuration() > 0)
                return BIT(Category::AugmentRune);
    }

    // A dish that leaves the Well Fed buff: a periodic aura triggering "Become Well Fed" (1219179).
    for (SpellEffectInfo const& effect : spell->GetEffects())
        if (effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) && effect.TriggerSpell == 1219179)
            return BIT(Category::WellFed);

    // A combat potion (consumable subclass 1) whose on-use spell is a timed buff raising a stat or a combat rating
    // (Light's Potential's primary stat, Potion of Recklessness' secondary ratings) and heals or restores nothing: a
    // damage potion, drunk with the major cooldowns in a boss fight.
    if (proto->GetSubClass() == ITEM_SUBCLASS_POTION && spell->GetDuration() > 0)
    {
        bool raises = false;
        bool restores = false;
        for (SpellEffectInfo const& effect : spell->GetEffects())
        {
            if (effect.IsAura(SPELL_AURA_MOD_STAT) || effect.IsAura(SPELL_AURA_MOD_RATING))
                raises = raises || effect.BasePoints > 0 || effect.Scaling.Coefficient > 0.0f;
            // A potion whose buff triggers a rating or stat aura on a period (Liquid Luster 1295132: Lustrous Gleam
            // 1295147 every 6 s) raises it too.
            if (effect.IsAura(SPELL_AURA_PERIODIC_TRIGGER_SPELL) && effect.TriggerSpell)
                if (SpellInfo const* const triggered = sSpellMgr->GetSpellInfo(effect.TriggerSpell, DIFFICULTY_NONE))
                    for (SpellEffectInfo const& inner : triggered->GetEffects())
                        if (inner.IsAura(SPELL_AURA_MOD_STAT) || inner.IsAura(SPELL_AURA_MOD_RATING))
                            raises = true;
            if (effect.IsEffect(SPELL_EFFECT_HEAL) || effect.IsEffect(SPELL_EFFECT_HEAL_PCT)
                || effect.IsEffect(SPELL_EFFECT_ENERGIZE) || effect.IsEffect(SPELL_EFFECT_ENERGIZE_PCT))
                restores = true;
        }
        if (raises && !restores)
            return BIT(Category::DamagePotion);
    }

    // The healthstone family: the warlock stone (5512) and any later one by name; its spell is a
    // percentage heal, which no potion uses.
    bool const stone = proto->GetId() == BotIds::HEALTHSTONE_ITEM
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

namespace
{
    // The first equipped weapon without a temporary enchant that \a oil (a SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY spell) fits.
    Item* WeaponToOil(Player const* bot, SpellInfo const* oil)
    {
        for (uint8 slot : { uint8(EQUIPMENT_SLOT_MAINHAND), uint8(EQUIPMENT_SLOT_OFFHAND) })
        {
            Item* const weapon = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            if (!weapon || weapon->GetTemplate()->GetClass() != ITEM_CLASS_WEAPON || weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT)
                || !weapon->IsFitToSpellRequirements(oil))
                continue;
            for (SpellEffectInfo const& effect : oil->GetEffects())
                if (effect.IsEffect(SPELL_EFFECT_ENCHANT_ITEM_TEMPORARY))
                    if (SpellItemEnchantmentEntry const* const enchant = sSpellItemEnchantmentStore.LookupEntry(effect.MiscValue);
                        enchant && int32(weapon->GetItemLevel(bot)) >= enchant->MinItemLevel)
                        return weapon;
        }
        return nullptr;
    }
}

uint64 Strength(ItemTemplate const* proto)
{
    if (!proto)
        return 0;
    return (uint64(proto->GetBaseRequiredLevel()) << 48) | (uint64(proto->GetBaseItemLevel()) << 32) | uint64(proto->GetId());
}

uint32 Count(Player const* bot, Category category, bool ready /*= false*/)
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
        if (ready)
            if (SpellInfo const* const info = sSpellMgr->GetSpellInfo(UseSpell(proto), DIFFICULTY_NONE); !info || !bot->GetSpellHistory()->IsReady(info, proto->GetId()))
                return ItemSearchCallbackResult::Continue;
        count += item->GetCount();
        return ItemSearchCallbackResult::Continue;
    });
    return count;
}

namespace
{
    // Whether a damage potion's buff is on \a bot, whichever potion it was.
    bool DamagePotionUp(Player const* bot)
    {
        for (auto const& [spellId, application] : bot->GetAppliedAuras())
            if (uint32 const item = application->GetBase()->GetCastItemId())
                if (Classify(sObjectMgr->GetItemTemplate(item)) & BIT(Category::DamagePotion))
                    return true;
        return false;
    }
}

UseResult Use(Player* bot, Category category, bool inCombat, uint32& itemEntry, uint32& spellId, Choice choice)
{
    // A damage potion's use would cancel the cast or channel in flight; it goes in between two casts.
    if (category == Category::DamagePotion && bot->IsNonMeleeSpellCast(false, false, true))
        return UseResult::Cooldown;

    Item* best = nullptr;
    std::pair<uint8, uint64> bestRank;
    bool const potionUp = category == Category::DamagePotion && DamagePotionUp(bot);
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
        // A seat that does not allow the item's spell (SpellInfo::CheckVehicle: Crowley's Horse seat 5106)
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
        if (category == Category::WeaponOil ? !WeaponToOil(bot, spellInfo) : potionUp || bot->HasAura(spell))
        {
            anyAura = true;
            return ItemSearchCallbackResult::Continue;
        }
        std::pair<uint8, uint64> const rank(spell == choice.Prefer ? 2 : spell == choice.Avoid ? 0 : 1, Strength(proto));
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
    SpellInfo const* const useInfo = sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE);
    // An aura that disables casting except the class's own abilities (Bladestorm) refuses the item's spell
    // (Spell::CheckCast, SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW): the use waits for it to end like a cast in flight.
    Unit::AuraEffectList const& disables = bot->GetAuraEffectsByType(SPELL_AURA_DISABLE_CASTING_EXCEPT_ABILITIES);
    if (!disables.empty() && !useInfo->HasAttribute(SPELL_ATTR12_IGNORE_CASTING_DISABLED))
    {
        if (NoneDue(bot, category))
            BotEvent("Items", "consumable", "none").Bot(bot).Str("category", Name(category)).Str("why", "casting_disabled")
                .UInt("item", itemEntry).UInt("aura", disables.front()->GetId()).Emit();
        return UseResult::Cooldown;
    }
    // Read before the cast: an instant heal/energize lands inside the cast.
    float const hpBefore = bot->GetHealthPct();
    float const manaBefore = bot->GetMaxPower(POWER_MANA) ? bot->GetPowerPct(POWER_MANA) : 100.0f;
    if (bot->IsMounted())
        bot->Dismount();
    // Player::CastItemUseSpell's cast, keeping the result it drops: only a cast that started is a use.
    Spell* const cast = new Spell(bot, useInfo, TRIGGERED_NONE);
    cast->m_fromClient = true;
    cast->m_CastItem = best;
    SpellCastTargets targets;
    if (category == Category::WeaponOil)
        targets.SetItemTarget(WeaponToOil(bot, useInfo));
    SpellCastResult const result = cast->prepare(targets);
    if (result != SPELL_CAST_OK)
    {
        if (FailedDue(bot, category))
        {
            std::string casting;
            for (CurrentSpellTypes type : { CURRENT_GENERIC_SPELL, CURRENT_CHANNELED_SPELL })
                if (Spell const* current = bot->GetCurrentSpell(type))
                    casting += Trinity::StringFormat("{}{}", casting.empty() ? "" : ",", current->GetSpellInfo()->Id);
            BotEvent("Items", "consumable", "failed").Bot(bot).Str("category", Name(category)).UInt("item", itemEntry).UInt("spell", spellId)
                .UInt("result", uint32(result)).Str("casting", casting).Bool("in_combat", inCombat).Emit();
        }
        return UseResult::Failed;
    }
    BotEvent("Items", "consumable", "used").Bot(bot).Str("category", Name(category)).UInt("item", itemEntry).UInt("spell", spellId)
        .Str("name", best->GetTemplate()->GetName(DEFAULT_LOCALE)).Real("hp", hpBefore).Real("mana", manaBefore)
        .Bool("in_combat", inCombat).Bool("recuperate", HasRecuperateHeal(bot)).Emit();
    return UseResult::Used;
}

std::optional<PartyShield> PartyShieldTrinket(Player const* bot)
{
    constexpr uint32 SPELL_SOULCOILER_RITUAL_VESSEL = 1291894;
    for (uint8 slot : { uint8(EQUIPMENT_SLOT_TRINKET1), uint8(EQUIPMENT_SLOT_TRINKET2) })
    {
        Item const* const item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (!item || item->IsBroken() || UseSpell(item->GetTemplate()) != SPELL_SOULCOILER_RITUAL_VESSEL)
            continue;
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(SPELL_SOULCOILER_RITUAL_VESSEL, DIFFICULTY_NONE);
        if (!info)
            continue;
        PartyShield shield{ info->Id, 0, std::max(info->RecoveryTime, info->CategoryRecoveryTime) };
        for (ItemEffectEntry const* const effect : item->GetTemplate()->Effects)
            if (effect && effect->SpellID == int32(info->Id))
                shield.RecoveryMs = uint32(std::max({ int32(shield.RecoveryMs), int32(effect->CoolDownMSec), int32(effect->CategoryCoolDownMSec) }));
        if (!bot->GetSpellHistory()->IsReady(info, item->GetEntry()))
            shield.ReadyInMs = uint32(std::max<int64>(1, std::chrono::duration_cast<Milliseconds>(bot->GetSpellHistory()->GetRemainingCooldown(info)).count()));
        return shield;
    }
    return std::nullopt;
}

UseResult UseTrinket(Player* bot, Unit* victim, Unit* ally, uint32& itemEntry, uint32& spellId)
{
    // A hunter's Auto Shot is an auto-repeat cast the whole fight; it does not hold the trinket.
    if (!bot || bot->IsNonMeleeSpellCast(false, false, true))
        return UseResult::Cooldown;

    bool anyCooldown = false;
    // In an encounter boss's fight the trinket that shields every member goes first: its moment is the boss's blow on the whole party.
    std::optional<PartyShield> const shield = PartyShieldTrinket(bot);
    InstanceScript const* const instance = shield ? bot->GetInstanceScript() : nullptr;
    std::array<uint8, 2> slots = { uint8(EQUIPMENT_SLOT_TRINKET1), uint8(EQUIPMENT_SLOT_TRINKET2) };
    if (shield && instance && instance->IsEncounterInProgress())
        if (Item const* const second = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slots[1]); second && UseSpell(second->GetTemplate()) == shield->Spell)
            std::swap(slots[0], slots[1]);
    for (uint8 const slot : slots)
    {
        Item* const item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (!item || item->IsBroken())
            continue;
        ItemTemplate const* const proto = item->GetTemplate();
        uint32 const spell = UseSpell(proto);
        SpellInfo const* const info = sSpellMgr->GetSpellInfo(spell, DIFFICULTY_NONE);
        if (!info || info->IsPassive())
            continue;
        // A cast-time use (Drum of Renewed Bonds, a 4 s quest ritual) is not a combat effect; the PvP
        // medallion only removes loss-of-control effects. A use that needs a spell focus object works beside that object only.
        if (info->CalcCastTime() > 0 || info->RequiresSpellFocus || info->HasAura(SPELL_AURA_MECHANIC_IMMUNITY))
            continue;
        if (!bot->GetSpellHistory()->IsReady(info, proto->GetId()))
        {
            anyCooldown = true;
            continue;
        }
        // It is kept for the boss ahead; the other one goes meanwhile.
        if (shield && spell == shield->Spell && BotBurstOrders::Holds(bot, BotBurstPlan::Action::Trinket, spell).value_or(false))
        {
            anyCooldown = true;
            continue;
        }
        if (bot->GetVehicle() && info->CheckVehicle(bot) != SPELL_CAST_OK)
            continue;

        SpellCastTargets targets;
        Unit* target = nullptr;
        if (info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_MASK)
        {
            // the health such a use costs its wearer makes the spell negative as a whole: its target's side decides
            if (info->GetExplicitTargetMask() & TARGET_FLAG_UNIT_ALLY)
            {
                float const range = info->GetMaxRange(true, bot);
                bool const reached = ally && ally->IsAlive() && bot->IsValidAssistTarget(ally)
                    && (range <= 0.0f || bot->IsWithinCombatRange(ally, range)) && bot->IsWithinLOSInMap(ally);
                target = reached ? ally : bot;
            }
            else if (info->IsPositive())
                target = bot;
            else
            {
                if (!victim || !victim->IsAlive() || !bot->IsValidAttackTarget(victim))
                    continue;
                float const range = info->GetMaxRange(false, bot);
                if (range > 0.0f && !bot->IsWithinCombatRange(victim, range))
                    continue;
                if (!bot->IsWithinLOSInMap(victim))
                    continue;
                target = victim;
            }
            targets.SetUnitTarget(target);
        }

        if (bot->IsMounted())
            bot->Dismount();
        // Player::CastItemUseSpell's cast, keeping the result it drops.
        Spell* const cast = new Spell(bot, info, TRIGGERED_NONE);
        cast->m_fromClient = true;
        cast->m_CastItem = item;
        SpellCastResult const result = cast->prepare(targets);
        bool const taken = result == SPELL_CAST_OK;
        // The auras the use put on the bot (its own spell and what it triggered), with each non-zero effect amount.
        std::string auras;
        for (auto const& [auraId, application] : bot->GetAppliedAuras())
        {
            Aura const* const aura = application->GetBase();
            if (aura->GetCastItemGUID() != item->GetGUID())
                continue;
            auras += Trinity::StringFormat("{}{}:", auras.empty() ? "" : " ", aura->GetId());
            for (AuraEffect const* effect : aura->GetAuraEffects())
                if (effect && effect->GetAmount())
                    auras += Trinity::StringFormat("e{}={},", effect->GetEffIndex(), effect->GetAmount());
        }
        BotEvent("Items", "trinket", taken ? "used" : "failed").Bot(bot).UInt("item", proto->GetId())
            .Str("name", proto->GetName(DEFAULT_LOCALE)).UInt("spell", spell).Str("target", target ? target->GetName() : "")
            .Str("auras", auras).UInt("result", uint32(result)).Bool("in_combat", bot->IsInCombat()).Emit();
        if (!taken)
            continue;

        itemEntry = proto->GetId();
        spellId = spell;
        return UseResult::Used;
    }
    return anyCooldown ? UseResult::Cooldown : UseResult::Empty;
}

bool UsePrePullFlask(Player* bot)
{
    if (!bot || !bot->IsAlive() || bot->IsInCombat() || bot->IsNonMeleeSpellCast(false) || !bot->GetMap()->IsDungeon())
        return false;

    // One flask aura at a time: an aura cast from any carried flask's spell means the bot is already flasked.
    bool carries = false;
    bool flasked = false;
    bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
    {
        ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
        if (!proto || !(Classify(proto) & BIT(Category::Flask)))
            return ItemSearchCallbackResult::Continue;
        carries = true;
        if (bot->HasAura(UseSpell(proto)))
            flasked = true;
        return ItemSearchCallbackResult::Continue;
    });
    if (!carries || flasked)
        return false;

    uint32 itemEntry = 0;
    uint32 spellId = 0;
    return Use(bot, Category::Flask, false, itemEntry, spellId) == UseResult::Used;
}

namespace
{
    // A Well Fed aura: its first effect is a dummy aura naming "Become Well Fed" (1219179), the spell that leaves it.
    bool HasWellFedAura(Player const* bot)
    {
        for (auto const& [id, application] : bot->GetAppliedAuras())
        {
            SpellInfo const* const info = application->GetBase()->GetSpellInfo();
            if (!info->GetEffects().empty() && info->GetEffect(EFFECT_0).IsAura(SPELL_AURA_DUMMY)
                && info->GetEffect(EFFECT_0).TriggerSpell == 1219179)
                return true;
        }
        return false;
    }

    // True when the bot carries an item of \a category (a category with an aura of its own is checked by that aura).
    bool Carries(Player* bot, Category category, bool& buffed)
    {
        bool carries = false;
        bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
        {
            ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
            if (!proto || !(Classify(proto) & BIT(category)) || bot->CanUseItem(proto) != EQUIP_ERR_OK)
                return ItemSearchCallbackResult::Continue;
            carries = true;
            uint32 const spell = UseSpell(proto);
            if (category == Category::WeaponOil ? !WeaponToOil(bot, sSpellMgr->AssertSpellInfo(spell, DIFFICULTY_NONE))
                : category == Category::WellFed ? HasWellFedAura(bot) : bot->HasAura(spell))
                buffed = true;
            return ItemSearchCallbackResult::Continue;
        });
        return carries;
    }
}

bool UsePrePullConsumables(Player* bot)
{
    if (!bot || !bot->IsAlive() || bot->IsInCombat() || bot->IsNonMeleeSpellCast(false) || !bot->GetMap()->IsDungeon())
        return false;
    // A dish's eating aura (a periodic trigger of Become Well Fed 1219179) leaves Well Fed only after 10 s seated: the
    // next consumable waits until it has ended.
    for (AuraEffect const* eating : bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_TRIGGER_SPELL))
        if (eating->GetSpellEffectInfo().TriggerSpell == 1219179)
            return false;
    for (Category category : { Category::AugmentRune, Category::WeaponOil, Category::WellFed, Category::Flask })
    {
        bool buffed = false;
        if (!Carries(bot, category, buffed) || buffed)
            continue;
        uint32 itemEntry = 0;
        uint32 spellId = 0;
        if (Use(bot, category, false, itemEntry, spellId) == UseResult::Used)
            return true;
    }
    return false;
}

uint32 PrePullBuffsMissing(Player* bot, std::string& names)
{
    if (!bot)
        return 0;
    uint32 missing = 0;
    for (Category category : { Category::AugmentRune, Category::WeaponOil, Category::WellFed, Category::Flask })
    {
        bool buffed = false;
        if (!Carries(bot, category, buffed) || buffed)
            continue;
        ++missing;
        names += Trinity::StringFormat("{}{}", names.empty() ? "" : "/", Name(category));
    }
    return missing;
}

bool EatingBeforeTick(Player const* bot)
{
    if (!bot || bot->IsStandState())
        return false;
    for (AuraEffect const* effect : bot->GetAuraEffectsByType(SPELL_AURA_PERIODIC_TRIGGER_SPELL))
        if (effect->GetSpellInfo()->HasAuraInterruptFlag(SpellAuraInterruptFlags::Standing) && effect->GetTickNumber() == 0)
            return true;
    return false;
}

uint32 SupplyDrinks(Player* bot, uint32 low, uint32 stack)
{
    if (!bot || !bot->IsInWorld() || bot->GetMaxPower(POWER_MANA) <= 0)
        return 0;
    uint32 const have = Count(bot, Category::Drink);
    uint32 const want = BotDungeonPrepRules::DrinksToSupply(have, low, stack);
    if (!want)
        return 0;

    // Every drink a vendor sells for money alone, read once from the vendor lists.
    static std::vector<ItemTemplate const*> const vendorDrinks = []()
    {
        std::vector<ItemTemplate const*> drinks;
        std::set<uint32> seen;
        for (auto const& [vendorEntry, list] : sObjectMgr->GetCacheVendorItemContainer())
            for (VendorItem const& vendorItem : list.m_items)
            {
                if (vendorItem.Type != ITEM_VENDOR_TYPE_ITEM || vendorItem.ExtendedCost || vendorItem.PlayerConditionId
                    || !seen.insert(vendorItem.item).second)
                    continue;
                ItemTemplate const* proto = sObjectMgr->GetItemTemplate(vendorItem.item);
                if (proto && proto->GetBuyPrice() && (Classify(proto) & BIT(Category::Drink)))
                    drinks.push_back(proto);
            }
        return drinks;
    }();

    ItemTemplate const* best = nullptr;
    for (ItemTemplate const* proto : vendorDrinks)
        if (bot->CanUseItem(proto) == EQUIP_ERR_OK && (!best || Strength(proto) > Strength(best)))
            best = proto;
    if (!best)
    {
        BotEvent("Items", "consumable", "none").Bot(bot).Str("category", Name(Category::Drink)).Str("why", "no_vendor_drink").Emit();
        return 0;
    }

    ItemPosCountVec dest;
    uint32 noSpace = 0;
    if (bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, best->GetId(), want, &noSpace) != EQUIP_ERR_OK && want <= noSpace)
    {
        BotEvent("Items", "consumable", "none").Bot(bot).Str("category", Name(Category::Drink)).Str("why", "bags_full").UInt("item", best->GetId()).Emit();
        return 0;
    }
    uint32 const count = want - noSpace;
    Item* const item = bot->StoreNewItem(dest, best->GetId(), true);
    if (!item)
        return 0;
    bot->SendNewItem(item, count, true, false);

    uint64 const price = uint64(best->GetBuyPrice()) * count / std::max<uint32>(1, best->GetBuyCount());
    uint64 const paid = bot->GetMoney() >= price ? price : 0;
    if (paid)
        bot->ModifyMoney(-int64(paid));
    BotEvent("Items", "consumable", "supplied").Bot(bot).Str("category", Name(Category::Drink)).UInt("item", best->GetId())
        .Str("name", best->GetName(DEFAULT_LOCALE)).UInt("count", count).UInt("had", have).UInt("copper", paid)
        .Real("mana", bot->GetPowerPct(POWER_MANA)).Emit();
    return count;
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
