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
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "BotGearMgr.h"
#include "BotLootMgr.h"
#include "BotRotationMgr.h"
#include "CharacterDatabase.h"
#include "Config.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "Player.h"
#include "StringFormat.h"
#include "Timer.h"
#include "World.h"
#include <algorithm>

namespace
{
    // How often a bot looks through its bags (the loot / login / level hooks run
    // immediately; this is the catch-all).
    constexpr uint32 GEAR_SCAN_INTERVAL_MS = 5000;

    // Equipment slots a candidate can fight for.
    constexpr uint8 NO_SLOT = 0xFF;

    // Armour-type grace: below the type's level limit the type is fully valid, up
    // to +10 levels past it the score is scaled, past that it is scaled harder
    // (mirrors the addon's `itemtypes[type] < 0` handling).
    constexpr float TYPE_SCORE_GRACE = 0.9f;
    constexpr float TYPE_SCORE_EXPIRED = 0.5f;
    constexpr uint8 TYPE_GRACE_LEVELS = 10;

    /// InventoryType -> the slot an upgrade would take (weapons handled separately).
    uint8 SlotForInventoryType(InventoryType inventoryType)
    {
        switch (inventoryType)
        {
            case INVTYPE_HEAD:           return EQUIPMENT_SLOT_HEAD;
            case INVTYPE_NECK:           return EQUIPMENT_SLOT_NECK;
            case INVTYPE_SHOULDERS:      return EQUIPMENT_SLOT_SHOULDERS;
            case INVTYPE_BODY:           return EQUIPMENT_SLOT_BODY;
            case INVTYPE_CHEST:
            case INVTYPE_ROBE:           return EQUIPMENT_SLOT_CHEST;
            case INVTYPE_WAIST:          return EQUIPMENT_SLOT_WAIST;
            case INVTYPE_LEGS:           return EQUIPMENT_SLOT_LEGS;
            case INVTYPE_FEET:           return EQUIPMENT_SLOT_FEET;
            case INVTYPE_WRISTS:         return EQUIPMENT_SLOT_WRISTS;
            case INVTYPE_HANDS:          return EQUIPMENT_SLOT_HANDS;
            case INVTYPE_FINGER:         return EQUIPMENT_SLOT_FINGER1;
            case INVTYPE_TRINKET:        return EQUIPMENT_SLOT_TRINKET1;
            case INVTYPE_CLOAK:          return EQUIPMENT_SLOT_BACK;
            case INVTYPE_SHIELD:
            case INVTYPE_HOLDABLE:       return EQUIPMENT_SLOT_OFFHAND;
            case INVTYPE_RANGED:
            case INVTYPE_THROWN:
            case INVTYPE_RANGEDRIGHT:    return EQUIPMENT_SLOT_RANGED;
            case INVTYPE_RELIC:          return EQUIPMENT_SLOT_RANGED;
            case INVTYPE_WEAPON:
            case INVTYPE_WEAPONMAINHAND: return EQUIPMENT_SLOT_MAINHAND;
            case INVTYPE_WEAPONOFFHAND:  return EQUIPMENT_SLOT_OFFHAND;
            case INVTYPE_2HWEAPON:       return EQUIPMENT_SLOT_MAINHAND;
            default:                     return NO_SLOT;
        }
    }

}

BotGearMgr* BotGearMgr::instance()
{
    static BotGearMgr instance;
    return &instance;
}

void BotGearMgr::Load()
{
    if (_loaded)
        return;
    _loaded = true;

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GEAR_RULESETS)))
    {
        do
        {
            Field* f = result->Fetch();

            BotGearRuleset ruleset;
            uint32 const specId = f[0].GetUInt32();
            ruleset.Class            = f[1].GetUInt8();
            ruleset.PrimaryStat      = f[2].GetUInt8();
            ruleset.WhiteScoreWeight = f[3].GetFloat();
            _rulesets[specId] = ruleset;
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GEAR_STAT_WEIGHTS)))
    {
        do
        {
            Field* f = result->Fetch();
            auto itr = _rulesets.find(f[0].GetUInt32());
            if (itr != _rulesets.end())
                itr->second.StatWeights[f[1].GetString()] = f[2].GetFloat();
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GEAR_ITEMTYPE_WEIGHTS)))
    {
        do
        {
            Field* f = result->Fetch();
            auto itr = _rulesets.find(f[0].GetUInt32());
            if (itr != _rulesets.end())
                itr->second.ItemTypeLimits[f[1].GetString()] = f[2].GetFloat();
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GEAR_STAT_MAP)))
    {
        do
        {
            Field* f = result->Fetch();

            BotGearStatSource source;
            std::string const key = f[0].GetString();
            source.Source      = f[1].GetString();
            source.ItemModType = f[2].GetUInt16();

            _statSources[key] = source;
            if (source.Source == "item_mod" && source.ItemModType)
                _statKeysByMod[source.ItemModType] = key;
        } while (result->NextRow());
    }

    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_GEAR_ITEMTYPE_MAP)))
    {
        do
        {
            Field* f = result->Fetch();

            std::string const key = f[0].GetString();
            BotGearItemType type;
            type.Class         = f[1].GetUInt32();
            type.SubClass      = f[2].GetUInt32();
            type.InventoryType = f[3].GetUInt8();

            _itemTypes[key] = type;
            // A type entry with an inventory type (the off-hand holdable) is only
            // matched on that inventory type, so the key stays unambiguous.
            _typeKeyByClassSubclass[(type.Class << 16) | type.SubClass] = key;
        } while (result->NextRow());
    }

    uint32 statRows = 0;
    for (auto const& entry : _rulesets)
        statRows += uint32(entry.second.StatWeights.size());

    TC_LOG_INFO("bots", "Bot gear manager loaded {} ruleset(s), {} stat weight(s), {} item type(s), {} stat key(s)",
        uint32(_rulesets.size()), statRows, uint32(_itemTypes.size()), uint32(_statSources.size()));
}

std::string BotGearMgr::GetTypeKey(ItemTemplate const* proto) const
{
    if (!proto)
        return std::string();

    uint32 const classSubclass = (proto->GetClass() << 16) | proto->GetSubClass();
    auto itr = _typeKeyByClassSubclass.find(classSubclass);
    if (itr == _typeKeyByClassSubclass.end())
        return std::string();

    // Ambiguous entries (an armour type and the misc off-hand share class 4/0)
    // are told apart by the inventory type.
    auto typeItr = _itemTypes.find(itr->second);
    if (typeItr != _itemTypes.end() && typeItr->second.InventoryType
        && uint8(proto->GetInventoryType()) != typeItr->second.InventoryType)
        return std::string();

    return itr->second;
}

float BotGearMgr::ScoreItem(Item* item, Player* bot, uint32 specId) const
{
    if (!item || !bot)
        return 0.0f;

    auto rulesetItr = _rulesets.find(specId);
    if (rulesetItr == _rulesets.end())
        return 0.0f;

    ItemTemplate const* proto = item->GetTemplate();
    BotGearRuleset const& ruleset = rulesetItr->second;

    float score = 0.0f;

    // Item stats: the template names the stat type, the item instance knows the
    // (level-scaled) value.
    for (uint32 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
    {
        int32 const statType = item->GetItemStatType(i);
        if (statType <= 0)
            continue;

        auto keyItr = _statKeysByMod.find(uint16(statType));
        if (keyItr == _statKeysByMod.end())
            continue;

        auto weightItr = ruleset.StatWeights.find(keyItr->second);
        // A stat the ruleset does not weight is worth nothing, not "unweighted".
        if (weightItr == ruleset.StatWeights.end())
            continue;

        score += item->GetItemStatValue(i, bot) * weightItr->second;
    }

    // Armour and weapon DPS: explicit weight, else the ruleset's white weight.
    uint32 const itemLevel = item->GetItemLevel(bot);
    if (proto->GetClass() == ITEM_CLASS_ARMOR)
    {
        auto armorWeight = ruleset.StatWeights.find("ARMOR");
        float const weight = armorWeight != ruleset.StatWeights.end() ? armorWeight->second
                                                                     : ruleset.WhiteScoreWeight;
        score += float(proto->GetArmor(itemLevel)) * weight;
    }

    if (proto->GetClass() == ITEM_CLASS_WEAPON && proto->GetDelay())
    {
        auto dpsWeight = ruleset.StatWeights.find("DAMAGE_PER_SECOND");
        float const weight = dpsWeight != ruleset.StatWeights.end() ? dpsWeight->second
                                                                   : ruleset.WhiteScoreWeight;
        score += proto->GetDPS(item->GetItemLevel(bot)) * weight;
    }

    // Sockets: count them and score each at the ruleset's socket weight (the
    // addon scores real gems, which bots never loot).
    if (auto socketWeight = ruleset.StatWeights.find("EMPTY_SOCKET_PRISMATIC"); socketWeight != ruleset.StatWeights.end())
    {
        uint32 sockets = 0;
        for (uint32 i = 0; i < MAX_ITEM_PROTO_SOCKETS; ++i)
            if (proto->GetSocketColor(i) != SocketColor(0))
                ++sockets;

        score += float(sockets) * socketWeight->second;
    }

    // Armour-type level grace: a type the ruleset tolerates only until a level is
    // devalued (not removed) past it.
    std::string const typeKey = GetTypeKey(proto);
    auto limitItr = ruleset.ItemTypeLimits.find(typeKey);
    if (limitItr != ruleset.ItemTypeLimits.end() && limitItr->second < 0)
    {
        int32 const toleranceLevel = int32(-limitItr->second);
        int32 const botLevel = int32(bot->GetLevel());
        if (botLevel >= toleranceLevel)
            score *= botLevel >= toleranceLevel + TYPE_GRACE_LEVELS ? TYPE_SCORE_EXPIRED : TYPE_SCORE_GRACE;
    }

    return score;
}

bool BotGearMgr::CanDualWield(Player* bot, uint32 specId) const
{

    {
        default:
    }
}

uint8 BotGearMgr::GetTargetSlot(Item* item, Player* bot, uint32 specId) const
{
    if (!item)
        return NO_SLOT;



        return NO_SLOT;

    {




    }

}

{
    BotGearVerdict verdict;
    if (!item || !bot)
    {
        verdict.Reason = "no item";
        return verdict;
    }

    auto rulesetItr = _rulesets.find(verdict.ScoreSpec);
    if (rulesetItr == _rulesets.end())
    {
        verdict.Reason = Trinity::StringFormat("no gear ruleset for spec {}", verdict.ScoreSpec);
        return verdict;
    }

    ItemTemplate const* proto = item->GetTemplate();

    // Only real equipment can be scored; a bag / quest key has no slot.
    if (proto->GetInventoryType() == INVTYPE_NON_EQUIP || proto->GetInventoryType() == INVTYPE_BAG)
    {
        verdict.Reason = "not equippable";
        return verdict;
    }

    if (proto->GetQuality() >= ITEM_QUALITY_HEIRLOOM)
    {
        verdict.Reason = "heirloom quality";
        return verdict;
    }

    verdict.TypeKey = GetTypeKey(proto);
    if (verdict.TypeKey.empty())
    {
        verdict.Reason = Trinity::StringFormat("item class {} subclass {} is not a mapped type",
            proto->GetClass(), proto->GetSubClass());
        return verdict;
    }

    auto limitItr = rulesetItr->second.ItemTypeLimits.find(verdict.TypeKey);
    if (limitItr == rulesetItr->second.ItemTypeLimits.end())
    {
        verdict.Reason = Trinity::StringFormat("{} is not usable by this class/spec", verdict.TypeKey);
        return verdict;
    }

    float const limit = limitItr->second;
    if (limit > 0.0f && float(bot->GetLevel()) < limit)
    {
        verdict.Reason = Trinity::StringFormat("{} needs level {}", verdict.TypeKey, uint32(limit));
        return verdict;
    }
    if (limit < 0.0f && float(bot->GetLevel()) >= -limit)
    {
        verdict.Reason = Trinity::StringFormat("{} armour type expired at level {}", verdict.TypeKey, uint32(-limit));
        return verdict;
    }

    {
        verdict.Reason = "core usability check failed (level / class / skill)";
        return verdict;
    }

    // Unique items the bot already carries (in the bags or equipped).
    if (proto->GetMaxCount() == 1 && bot->GetItemCount(proto->GetId(), true))
    {
        verdict.Reason = "already carried (unique)";
        return verdict;
    }

    verdict.Usable = true;
    verdict.Score = ScoreItem(item, bot, verdict.ScoreSpec);
    verdict.BestSlot = GetTargetSlot(item, bot, verdict.ScoreSpec);
    if (verdict.BestSlot == NO_SLOT)
    {
        verdict.Usable = false;
        verdict.Reason = "no free/eligible equipment slot";
        return verdict;
    }

    Item* equipped = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, verdict.BestSlot);
    verdict.EquippedScore = equipped ? ScoreItem(equipped, bot, verdict.ScoreSpec) : 0.0f;

    // Nothing there is always an upgrade; otherwise the candidate must be
    // strictly better (a low-quality item with score 0 loses to any positive).
    verdict.Upgrade = !equipped || verdict.Score > verdict.EquippedScore;
    if (!verdict.Upgrade)
        verdict.Reason = Trinity::StringFormat("not better than the equipped item ({:.1f} <= {:.1f})",
            verdict.Score, verdict.EquippedScore);

    return verdict;
}

{
    if (!bot || !_loaded)
        return 0;

    if (!sConfigMgr->GetBoolDefault("Bot.AutoGear.Enabled", true))
        return 0;

    uint8 const minQuality = uint8(sConfigMgr->GetIntDefault("Bot.AutoGear.MinQuality", 1));
    uint32 equipped = 0;

    // A slot can be filled at most once per pass, and the items list is walked
    // while items move between bag and equipment slots, so collect the verdicts
    // first.
    struct Candidate
    {
        Item* Item;
        uint8 Slot;
        float Score;
    };
    std::vector<Candidate> candidates;

    bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
    {
        if (item && item->GetTemplate()->GetQuality() >= minQuality)
        {
            if (verdict.Usable && verdict.Upgrade)
                candidates.push_back({ item, verdict.BestSlot, verdict.Score });
        }

        return ItemSearchCallbackResult::Continue;
    });

    // Best score first: a weak upgrade must not block a strong one for the same slot.
    std::sort(candidates.begin(), candidates.end(),
        [](Candidate const& a, Candidate const& b) { return a.Score > b.Score; });

    std::vector<uint8> filled;

    for (Candidate const& candidate : candidates)
    {
        if (std::find(filled.begin(), filled.end(), candidate.Slot) != filled.end())
            continue;

        // Re-check: a previous swap may have changed what is in the slot.
        if (!verdict.Usable || !verdict.Upgrade)
            continue;

        float const replacedScore = verdict.EquippedScore;

        // Ask the core first: with `swap` it also requires room for the item
        // being replaced, so a failed check leaves the bags untouched.
        uint16 dest = 0;
        InventoryResult const result = bot->CanEquipItem(candidate.Slot, dest, candidate.Item, true);
        if (result != EQUIP_ERR_OK)
        {
            TC_LOG_DEBUG("bots", "Bot '{}' cannot equip item {} ({}): result {}",
                bot->GetName(), candidate.Item->GetEntry(), verdict.TypeKey, uint32(result));
            continue;
        }

        uint8 const srcBag = candidate.Item->GetBagSlot();
        uint8 const srcSlot = candidate.Item->GetSlot();
        if (candidate.Item->GetPos() == dest)
            continue; // already there

        Item* replaced = bot->GetItemByPos(dest);

        // The move sequence mirrors the core's equip handler
        // (HandleAutoEquipItemOpcode): the candidate has to be taken out of its bag
        // *before* EquipItem, and the replaced item stored back afterwards.
        // EquipItem alone only applies the mods/visuals - the item would stay in
        // the bag while the slot still read empty, so the bot "equipped" the same
        // item on every pass.
        ItemPosCountVec replacedDest;
        if (replaced)
        {
            if (bot->CanUnequipItem(dest, true) != EQUIP_ERR_OK)
            {
                TC_LOG_DEBUG("bots", "Bot '{}' cannot unequip slot {} for item {}: slot locked",
                    bot->GetName(), uint32(candidate.Slot), candidate.Item->GetEntry());
                continue;
            }

            // The replaced item goes into the bag slot the candidate came from.
            InventoryResult storeResult = bot->CanStoreItem(srcBag, srcSlot, replacedDest, replaced, true);
            if (storeResult != EQUIP_ERR_OK)
                storeResult = bot->CanStoreItem(srcBag, NULL_SLOT, replacedDest, replaced, true);
            if (storeResult != EQUIP_ERR_OK)
                storeResult = bot->CanStoreItem(NULL_BAG, NULL_SLOT, replacedDest, replaced, true);

            if (storeResult != EQUIP_ERR_OK)
            {
                TC_LOG_DEBUG("bots", "Bot '{}' keeps item {}: no room for the replaced item {}",
                    bot->GetName(), candidate.Item->GetEntry(), replaced->GetEntry());
                continue;
            }

            bot->RemoveItem(replaced->GetBagSlot(), replaced->GetSlot(), false);
            bot->RemoveItem(srcBag, srcSlot, false);
            bot->EquipItem(dest, candidate.Item, true);
            bot->StoreItem(replacedDest, replaced, true);
        }
        else
        {
            bot->RemoveItem(srcBag, srcSlot, false);
            bot->EquipItem(dest, candidate.Item, true);
        }

        bot->AutoUnequipOffhandIfNeed();

        filled.push_back(candidate.Slot);
        ++equipped;

        TC_LOG_INFO("bots", "Bot '{}' equipped {} (item {}) in slot {}: score {:.2f} > {:.2f}",
            bot->GetName(), verdict.TypeKey, candidate.Item->GetEntry(), uint32(candidate.Slot),
            verdict.Score, replacedScore);

        if (replaced && sConfigMgr->GetBoolDefault("Bot.AutoGear.SellReplaced", true))
    }

    return equipped;
}

void BotGearMgr::UpdateBot(Player* bot, uint32 /*diff*/)
{
    if (!_loaded || !bot || !bot->IsInWorld() || !bot->IsAlive())
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.AutoGear.Enabled", true))
        return;

    uint32 const now = getMSTime();
    uint32& nextScan = _nextScanMs[bot->GetGUID()];
    if (nextScan && now < nextScan)
        return;

    nextScan = now + GEAR_SCAN_INTERVAL_MS;
}

void BotGearMgr::StopBot(ObjectGuid guid)
{
    _nextScanMs.erase(guid);
}

uint32 BotGearMgr::GetGearSpec(Player* bot) const
{
    if (!bot)
        return 0;

    // Gear and rotation share the spec id space, so the rotation's answer is the
    // right one (baseline below level 10, class default above).
    uint32 const spec = sBotRotationMgr->GetRotationSpec(bot);
    if (spec && _rulesets.find(spec) != _rulesets.end())
        return spec;

    uint32 const baseline = BotRotationMgr::GetBaselineSpec(bot->GetClass());
    if (_rulesets.find(baseline) != _rulesets.end())
        return baseline;

    return 0;
}

std::string BotGearMgr::DescribeItem(Item* item, Player* bot) const
{
    if (!item || !bot)
        return "no item";

    BotGearVerdict const verdict = Evaluate(item, bot);

    std::string const name = item->GetTemplate()->GetName(sWorld->GetDefaultDbcLocale());
    if (!verdict.Usable)

    return Trinity::StringFormat("item {} ({}) type {} spec {}: score {:.2f}, slot {} (equipped {:.2f}), {}",
        item->GetEntry(), name, verdict.TypeKey, verdict.ScoreSpec, verdict.Score, uint32(verdict.BestSlot),
        verdict.EquippedScore, verdict.Upgrade ? "UPGRADE" : "not an upgrade");
}
