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
#include "BotPerf.h"
#include "BotStageMgr.h"
#include "BotAI.h"
#include "BotEventLog.h"
#include "BotLfgMgr.h"
#include "BotLootMgr.h"
#include "BotRotationMgr.h"
#include "BotSpecMgr.h"
#include "CharacterDatabase.h"
#include "CollectionMgr.h"
#include "Config.h"
#include "DB2Stores.h"
#include "Item.h"
#include "ItemBonusMgr.h"
#include "ItemTemplate.h"
#include "LFG.h"
#include "LFGMgr.h"
#include "Log.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "StringFormat.h"
#include "Timer.h"
#include "World.h"
#include "WorldSession.h"
#include <algorithm>
#include <memory>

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

    /// An item built only to be scored, as `Item::CreateItem` would build it, and
    /// never stored. It takes no item GUID: the generator's ids are for items that
    /// exist, and a pass scores hundreds of probes.
    std::unique_ptr<Item> MakeScoreProbe(uint32 entry, ItemContext context, Player const* bot, bool addDefaultBonuses)
    {
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(entry);
        if (!proto)
            return nullptr;

        std::unique_ptr<Item> probe(NewItemOrBag(proto));
        if (!probe->Create(UI64LIT(0), entry, context, bot))
            return nullptr;

        if (addDefaultBonuses)
            probe->SetBonuses(ItemBonusMgr::GetBonusListsForItem(entry, context));

        // A new item's slot is 0, which `Item::IsEquipped` reads as worn, and the
        // equip checks skip the core's `CanEquipItem` for a worn item (an off hand
        // behind a two-hander would pass). The probe is in no slot.
        probe->SetSlot(NULL_SLOT);

        return probe;
    }

    /// A probe carrying exactly \a bonusListIDs, the lists a drop of \a context generates.
    std::unique_ptr<Item> MakeDropProbe(uint32 entry, ItemContext context, std::vector<int32> const& bonusListIDs,
        Player const* bot)
    {
        std::unique_ptr<Item> probe = MakeScoreProbe(entry, context, bot, false);
        if (probe)
            probe->SetBonuses(bonusListIDs);
        return probe;
    }

    /// Whether any of \a bonusListIDs holds a bonus of \a type.
    bool BonusListsCarry(std::vector<int32> const& bonusListIDs, ItemBonusType type)
    {
        for (int32 bonusListId : bonusListIDs)
            for (ItemBonusEntry const* bonus : ItemBonusMgr::GetItemBonuses(bonusListId))
                if (bonus->Type == type)
                    return true;
        return false;
    }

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

    /// The armour slots every specialization fills whatever its armour type - neck, rings,
    /// trinkets and the cloak. The compiled `bot_gear_itemtype_map` has no key for them (a ring is class 4
    /// subclass 0 like the misc off hand, and a cloak is "cloth", which a plate ruleset expires at 27 and a
    /// demon hunter's never lists), so `GetTypeKey` names them here and the type gates let every spec wear
    /// them with no level limit.
    char const* AnySpecTypeKey(ItemTemplate const* proto)
    {
        if (proto->GetClass() != ITEM_CLASS_ARMOR)
            return nullptr;

        switch (proto->GetInventoryType())
        {
            case INVTYPE_NECK:    return "NECK";
            case INVTYPE_FINGER:  return "FINGER";
            case INVTYPE_TRINKET: return "TRINKET";
            case INVTYPE_CLOAK:   return "CLOAK";
            default:              return nullptr;
        }
    }

    bool IsAnySpecTypeKey(std::string const& key)
    {
        return key == "NECK" || key == "FINGER" || key == "TRINKET" || key == "CLOAK";
    }

    /// An item tuned for a special mode, not for the open world: its ContentTuning
    /// names no real expansion (ExpansionID < 0 - the Timerunning / MoP Remix
    /// pieces). The core has no such mode, so it scales them far past their own
    /// item level; a bot neither wears nor is given one.
    bool HasSpecialTuning(ItemTemplate const* proto)
    {
        ContentTuningEntry const* tuning = sContentTuningStore.LookupEntry(proto->GetScalingStatContentTuning());
        return tuning && tuning->ExpansionID < 0;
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

    BotEvent("Debug", "startup", "gear_manager").By("framework").UInt("rulesets", _rulesets.size()).UInt("stat_weights", statRows)
        .UInt("item_types", _itemTypes.size()).UInt("stat_keys", _statSources.size()).Emit();
}

std::string BotGearMgr::GetTypeKey(ItemTemplate const* proto) const
{
    if (!proto)
        return std::string();

    if (char const* anySpec = AnySpecTypeKey(proto))
        return anySpec;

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

    // Worth nothing, so a worn one loses its slot to any real piece.
    if (HasSpecialTuning(proto))
        return 0.0f;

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
    // The core's own state: EffectDualWield sets it when the class or spec passive
    // (Dual Wield, Fury 231842, Frost DK 674, Brewmaster/Windwalker 124146 ...) is
    // learned at login. Which spec wants which hand is GetCandidateSlots' business.
    if (!bot->CanDualWield())
        return false;

    // A hunter of any spec can dual wield, but only Survival fights with melee
    // weapons; ranged specs keep the (ranged) main hand and want no melee off hand.
    if (bot->GetClass() == CLASS_HUNTER)
        return specId == 255;

    return true;
}

bool BotGearMgr::CanTitanGrip(Player* bot, uint32 /*specId*/) const
{
    return bot->CanTitanGrip();
}

std::array<uint8, 2> BotGearMgr::GetCandidateSlots(ItemTemplate const* proto, Player* bot, uint32 specId,
    bool ignoreWornTwoHand) const
{
    std::array<uint8, 2> slots = { NULL_SLOT, NULL_SLOT };

    InventoryType const inventoryType = proto->GetInventoryType();
    bool const dualWield = CanDualWield(bot, specId);

    // A hunter that is not Survival fights with the ranged weapon in its main hand (Auto Shot
    // and every shot need it: SPELL_FAILED_EQUIPPED_ITEM_CLASS without one), so a melee weapon has no
    // slot for it. The pre-spec ruleset (`100000 + class`) is the union of the three specs and lists the
    // Survival two-handers too: a level-6 Worgen hunter equipped a quest-reward staff over its gun and
    // fought on with its pet alone. Same rule as CanDualWield's.
    if (bot->GetClass() == CLASS_HUNTER && specId != 255)
    {
        switch (inventoryType)
        {
            case INVTYPE_WEAPON:
            case INVTYPE_2HWEAPON:
            case INVTYPE_WEAPONMAINHAND:
            case INVTYPE_WEAPONOFFHAND:
                return slots;
            default:
                break;
        }
    }

    // The rogue-subtlety and enhancement-shaman exceptions: a one-hander the spec
    // does not want in the main hand is still an off-hand weapon (the addon's
    // `rogue_offhand_only` / dagger cases). A rogue below level 10 and an
    // enhancement shaman below 20 may use the dagger in both hands.
    uint32 const subClass = proto->GetSubClass();
    if (inventoryType == INVTYPE_WEAPON)
    {
        bool const isDagger = subClass == ITEM_SUBCLASS_WEAPON_DAGGER;

        // Rogue subtlety: a one-hander that is not a dagger is an off-hand weapon
        // (the addon's `rogue_offhand_only`).
        bool const rogueOffHandOnly = bot->GetClass() == CLASS_ROGUE && specId == 261 && !isDagger
            && (subClass == ITEM_SUBCLASS_WEAPON_AXE || subClass == ITEM_SUBCLASS_WEAPON_MACE
                || subClass == ITEM_SUBCLASS_WEAPON_SWORD || subClass == ITEM_SUBCLASS_WEAPON_FIST_WEAPON);

        // Rogue outlaw and enhancement shaman daggers are off-hand weapons, plus
        // the main hand while the spec has not unlocked its own main-hand weapon
        // (below 10 / 20, the addon's `playerlevel<10` / `<20` cases).
        bool const daggerOffHand = isDagger
            && ((bot->GetClass() == CLASS_ROGUE && specId == 260)
                || (bot->GetClass() == CLASS_SHAMAN && specId == 263));
        bool const daggerMainHandToo = daggerOffHand
            && ((bot->GetClass() == CLASS_ROGUE && bot->GetLevel() < 10)
                || (bot->GetClass() == CLASS_SHAMAN && bot->GetLevel() < 20));

        if (rogueOffHandOnly || daggerOffHand)
        {
            slots[0] = EQUIPMENT_SLOT_OFFHAND;
            if (daggerMainHandToo)
                slots[1] = EQUIPMENT_SLOT_MAINHAND;
            return slots;
        }

        slots[0] = EQUIPMENT_SLOT_MAINHAND;
        // A one-hander cannot share the hands with a two-hander in the main hand:
        // Player::CanEquipItem refuses that (EQUIP_ERR_CANT_EQUIP_WITH_TWOHANDED)
        // and FindEquipSlot's explicit-slot path does not model it, so the
        // candidate is dropped here rather than offered and refused at equip time.
        // The hands plan (PlanHands) asks with ignoreWornTwoHand to see the off hand a
        // pair would use once the two-hander is out of the way.
        if (dualWield && (ignoreWornTwoHand || !bot->IsTwoHandUsed()))
            slots[1] = EQUIPMENT_SLOT_OFFHAND;
        return slots;
    }

    switch (inventoryType)
    {
        case INVTYPE_2HWEAPON:
            // The core decides whether a second two-hander is allowed
            // (Player::CanTitanGrip is talent-driven); the advisor's own rule is
            // the Zygor one, so ask both through GetTargetSlot's validation.
            slots[0] = EQUIPMENT_SLOT_MAINHAND;
            if (dualWield && CanTitanGrip(bot, specId))
                slots[1] = EQUIPMENT_SLOT_OFFHAND;
            return slots;
        case INVTYPE_RANGED:
        case INVTYPE_RANGEDRIGHT:
        case INVTYPE_RELIC:
            // A modern ranged/relic weapon goes in the main hand: the separate
            // ranged slot this client had in older data no longer exists, so the
            // addon's mapping (and this) puts it in MAINHAND.
            slots[0] = EQUIPMENT_SLOT_MAINHAND;
            return slots;
        case INVTYPE_THROWN:
            slots[0] = EQUIPMENT_SLOT_OFFHAND;
            return slots;
        case INVTYPE_WEAPONMAINHAND:
            slots[0] = EQUIPMENT_SLOT_MAINHAND;
            return slots;
        case INVTYPE_WEAPONOFFHAND:
            slots[0] = EQUIPMENT_SLOT_OFFHAND;
            return slots;
        case INVTYPE_SHIELD:
        case INVTYPE_HOLDABLE:
            slots[0] = EQUIPMENT_SLOT_OFFHAND;
            return slots;
        case INVTYPE_FINGER:
            slots[0] = EQUIPMENT_SLOT_FINGER1;
            slots[1] = EQUIPMENT_SLOT_FINGER2;
            return slots;
        case INVTYPE_TRINKET:
            slots[0] = EQUIPMENT_SLOT_TRINKET1;
            slots[1] = EQUIPMENT_SLOT_TRINKET2;
            return slots;
        default:
            slots[0] = SlotForInventoryType(inventoryType);
            return slots;
    }
}

uint8 BotGearMgr::GetTargetSlot(Item* item, Player* bot, uint32 specId) const
{
    if (!item)
        return NO_SLOT;

    std::array<uint8, 2> const candidates = GetCandidateSlots(item->GetTemplate(), bot, specId);

    // The core has the last word on every candidate: dual wield, Titan's Grip, a
    // two-hander already in use, a shield or held off-hand in the way, the class
    // and level restrictions. A slot FindEquipSlot refuses is dropped here, so the
    // candidate is never handed to CanEquipItem with a slot the core rejects (and
    // an upgrade cannot silently fail to equip).
    std::array<uint8, 2> legal = { NULL_SLOT, NULL_SLOT };
    for (size_t i = 0; i < candidates.size(); ++i)
    {
        if (candidates[i] == NULL_SLOT || bot->FindEquipSlot(item, candidates[i], true) != candidates[i])
            continue;

        // FindEquipSlot does not model a two-hander already wielded
        // (EQUIP_ERR_2HANDED_EQUIPPED) or the swap needing bag room; CanEquipItem
        // does. A bag item the core would refuse for this slot is never an upgrade
        // for it (Finder's Battleaxe offered for the off hand behind a 2H).
        if (!item->IsEquipped())
        {
            uint16 dest = 0;
            if (bot->CanEquipItem(candidates[i], dest, item, true) != EQUIP_ERR_OK)
                continue;
        }
        legal[i] = candidates[i];
    }

    if (legal[0] == NULL_SLOT && legal[1] == NULL_SLOT)
        return NO_SLOT;

    // Only the second candidate is legal: a unique-equipped piece whose twin is
    // worn in the other ring / trinket slot may only replace that twin.
    if (legal[0] == NULL_SLOT)
        return legal[1];

    if (legal[1] == NULL_SLOT || legal[0] == legal[1])
        return legal[0];

    // Both are legal (rings, trinkets, the two hands of a dual-wielder): the
    // candidate fights for the slot holding the weaker item.
    Item* first = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, legal[0]);
    Item* second = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, legal[1]);

    if (!first && !second)
        return legal[0];
    if (!first)
        return legal[0];
    if (!second)
        return legal[1];

    return ScoreItem(first, bot, specId) <= ScoreItem(second, bot, specId) ? legal[0] : legal[1];
}

namespace
{
    /// Part E: the one main stat \a proto carries (0 strength, 1 agility,
    /// 2 intellect), or 3 for none or several. A hybrid main-stat modifier
    /// (agility/intellect, strength/intellect, ...) fits several specs and is 3, as
    /// is an item with two separate main stats (a strength + intellect shield).
    uint32 SingleMainStat(ItemTemplate const* proto)
    {
        if (!proto)
            return 3;

        bool seen[3] = { false, false, false };
        for (uint32 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
        {
            switch (proto->GetStatModifierBonusStat(i))
            {
                case ITEM_MOD_STRENGTH:     seen[0] = true; break;
                case ITEM_MOD_AGILITY:      seen[1] = true; break;
                case ITEM_MOD_INTELLECT:    seen[2] = true; break;
                case ITEM_MOD_AGI_STR_INT:
                case ITEM_MOD_AGI_STR:
                case ITEM_MOD_AGI_INT:
                case ITEM_MOD_STR_INT:
                    return 3;
                default:
                    break;
            }
        }

        if (int(seen[0]) + int(seen[1]) + int(seen[2]) != 1)
            return 3;
        return seen[0] ? 0 : seen[1] ? 1 : 2;
    }

    char const* MainStatName(uint32 stat)
    {
        static char const* const names[] = { "strength", "agility", "intellect" };
        return stat < 3 ? names[stat] : "no single main stat";
    }

    /// A weapon or off hand (shield, held frill, off-hand weapon) whose one main stat is not
    /// \a specId's. Weapon DPS dominates the score, so without this a Guardian druid was given and kept a
    /// strength two-hander. A hybrid or main-stat-less piece, and a spec with no main stat (the pre-spec
    /// baseline), are never refused.
    bool IsHandPiece(ItemTemplate const* proto)
    {
        InventoryType const inv = proto->GetInventoryType();
        return proto->GetClass() == ITEM_CLASS_WEAPON || inv == INVTYPE_SHIELD || inv == INVTYPE_HOLDABLE
            || inv == INVTYPE_WEAPONOFFHAND;
    }

    /// Whether \a proto carries one main stat and it is not \a specId's (an intellect-only
    /// plate chest for Retribution). A hybrid or main-stat-less piece, and a spec with no main stat, never are.
    bool MainStatRefused(ItemTemplate const* proto, uint32 specId)
    {
        if (!proto)
            return false;

        uint32 const itemStat = SingleMainStat(proto);
        uint32 const specStat = BotSpecMgr::MainStatOf(specId);
        return itemStat < 3 && specStat < 3 && itemStat != specStat;
    }

    bool HandStatRefused(ItemTemplate const* proto, uint32 specId)
    {
        return proto && IsHandPiece(proto) && MainStatRefused(proto, specId);
    }

    /// Whether \a proto carries \a specId's main stat, alone or in a hybrid modifier. The
    /// role-set pass conjures only such a weapon / off hand: a main-stat-less white (a War Maul for a
    /// Guardian) wins on weapon DPS alone and leaves the seat without its main stat. A spec with no main
    /// stat takes anything.
    bool CarriesSpecMainStat(ItemTemplate const* proto, uint32 specId)
    {
        uint32 const specStat = BotSpecMgr::MainStatOf(specId);
        if (specStat >= 3)
            return true;

        for (uint32 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
        {
            bool str = false;
            bool agi = false;
            bool intel = false;
            switch (proto->GetStatModifierBonusStat(i))
            {
                case ITEM_MOD_STRENGTH:    str = true; break;
                case ITEM_MOD_AGILITY:     agi = true; break;
                case ITEM_MOD_INTELLECT:   intel = true; break;
                case ITEM_MOD_AGI_STR_INT: str = agi = intel = true; break;
                case ITEM_MOD_AGI_STR:     str = agi = true; break;
                case ITEM_MOD_AGI_INT:     agi = intel = true; break;
                case ITEM_MOD_STR_INT:     str = intel = true; break;
                default: break;
            }
            if ((specStat == 0 && str) || (specStat == 1 && agi) || (specStat == 2 && intel))
                return true;
        }
        return false;
    }
}

bool BotGearMgr::WeaponMainStatMismatch(Player* bot, Item* item, uint8 slot, uint32 specId) const
{
    ItemTemplate const* proto = item ? item->GetTemplate() : nullptr;
    uint32 const itemStat = SingleMainStat(proto);
    uint32 const specStat = BotSpecMgr::MainStatOf(specId);
    if (itemStat >= 3 || specStat >= 3 || itemStat == specStat)
        return false;

    // One line per (bot, item, spec): the gear pass asks this every scan.
    bool const first = StateFor(bot).StatMismatchLogged.emplace(proto->GetId(), specId).second;
    if (first)
        BotEvent("Items", "gear", "stat_mismatch").Bot(bot).UInt("item", proto->GetId())
            .Str("slot", slot == EQUIPMENT_SLOT_MAINHAND ? "main_hand" : "off_hand").Str("item_stat", MainStatName(itemStat))
            .UInt("spec", specId).Str("spec_stat", MainStatName(specStat)).Emit();
    return true;
}

bool BotGearMgr::FitsWeaponSlot(ItemTemplate const* proto, Player* bot, uint32 specId, uint8 slot) const
{
    if (!proto || proto->GetClass() != ITEM_CLASS_WEAPON)
        return true;
    std::array<uint8, 2> const slots = GetCandidateSlots(proto, bot, specId, /*ignoreWornTwoHand=*/true);
    return slots[0] == slot || slots[1] == slot;
}

std::vector<uint8> BotGearMgr::MissingWeaponSlots(Player* bot, uint32 specId) const
{
    std::vector<uint8> slots;
    if (!bot)
        return slots;

    auto rulesetItr = _rulesets.find(specId);
    if (rulesetItr == _rulesets.end())
        return slots;

    // What the spec's ruleset actually asks for: any weapon type at all, and the
    // shield when the class fights with one.
    bool weaponType = false;
    bool shieldType = false;
    for (auto const& limit : rulesetItr->second.ItemTypeLimits)
    {
        if (limit.first == "SHIELD")
        {
            shieldType = true;
            continue;
        }

        auto typeItr = _itemTypes.find(limit.first);
        if (typeItr != _itemTypes.end() && typeItr->second.Class == ITEM_CLASS_WEAPON)
            weaponType = true;
    }

    uint8 const level = uint8(bot->GetLevel());

    // The main hand: empty, holding a type this spec cannot use (a Fury
    // two-hander on a Protection warrior) or a special-mode piece, or - for a
    // spec that carries a shield - holding a two-hander at all, because that
    // locks the off hand and the shield never goes on.
    if (weaponType)
    {
        Item* mainhand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        bool const twoHanded = mainhand && mainhand->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON;
        // The stat test first: IsRoleLegal refuses a wrong-main-stat weapon too, and the
        // stat_mismatch row is written by this call.
        // A one-hander the spec only takes in the off hand (an Outlaw rogue's dagger: Dispatch and Between the
        // Eyes require an axe, mace, sword or fist weapon in the main hand) is missing from the main hand too.
        if (!mainhand || WeaponMainStatMismatch(bot, mainhand, EQUIPMENT_SLOT_MAINHAND, specId)
            || !IsRoleLegal(mainhand->GetTemplate(), specId, level) || (shieldType && twoHanded)
            || !FitsWeaponSlot(mainhand->GetTemplate(), bot, specId, EQUIPMENT_SLOT_MAINHAND))
            slots.push_back(EQUIPMENT_SLOT_MAINHAND);

        // An off-hand weapon / frill of the wrong main stat counts as missing too.
        if (!shieldType)
            if (Item* offhand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
                offhand && WeaponMainStatMismatch(bot, offhand, EQUIPMENT_SLOT_OFFHAND, specId))
                slots.push_back(EQUIPMENT_SLOT_OFFHAND);
    }

    // A shield spec carries a shield: without one the spec's own kit (Shield
    // Slam, block) is dead.
    if (shieldType)
    {
        Item* offhand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
        if (!offhand || GetTypeKey(offhand->GetTemplate()) != "SHIELD"
            || WeaponMainStatMismatch(bot, offhand, EQUIPMENT_SLOT_OFFHAND, specId))
            slots.push_back(EQUIPMENT_SLOT_OFFHAND);
    }
    // Every other spec: an off hand it cannot use (a shield on a Fury warrior) or a special-mode piece
    // (worth nothing, `ScoreItem`) is replaced, and a spec that dual wields fills an empty off hand unless
    // a two-hander it cannot pair holds both hands. Its core attacks need the second weapon: Raging Blow
    // and Rampage carry SPELL_ATTR3_REQUIRES_OFF_HAND_WEAPON and are refused SPELL_FAILED_EQUIPPED_ITEM_CLASS
    // without one.
    else if (weaponType)
    {
        Item* offhand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
        if (offhand)
        {
            if (HasSpecialTuning(offhand->GetTemplate()) || !IsRoleLegal(offhand->GetTemplate(), specId, level))
                slots.push_back(EQUIPMENT_SLOT_OFFHAND);
        }
        else if (CanDualWield(bot, specId) && (!bot->IsTwoHandUsed() || CanTitanGrip(bot, specId)))
            slots.push_back(EQUIPMENT_SLOT_OFFHAND);
    }

    return slots;
}

BotRewardPick BotGearMgr::PickBestQuestReward(Player* bot, uint32 questId) const
{
    BotRewardPick pick;

    if (!_loaded || !bot)
        return pick;

    Quest const* quest = sObjectMgr->GetQuestTemplate(questId);
    if (!quest)
        return pick;

    uint32 const packageId = quest->GetQuestPackageID();
    if (quest->GetRewChoiceItemsCount() == 0 && !packageId)
        return pick;

    uint32 const specId = GetGearSpec(bot);
    if (!specId || _rulesets.find(specId) == _rulesets.end())
        return pick;

    // Candidates: the quest's own choice rows, then the package rows the bot may
    // select (the check HandleQuestgiverChooseReward makes), else the package's
    // fallback rows. Index is the RewardChoiceItem slot, -1 for a package row.
    struct Candidate
    {
        int32 Index;
        uint32 ItemId;
        uint32 Count;
    };
    std::vector<Candidate> candidates;

    for (uint32 i = 0; i < quest->GetRewChoiceItemsCount(); ++i)
    {
        uint32 const itemId = quest->RewardChoiceItemId[i];
        if (!itemId || quest->RewardChoiceItemType[i] != LootItemType::Item)
            continue; // a currency choice has no item to score or sell
        candidates.push_back({ int32(i), itemId, uint32(quest->RewardChoiceItemCount[i]) });
    }

    if (packageId)
    {
        bool anySelectable = false;
        if (std::vector<QuestPackageItemEntry const*> const* rows = sDB2Manager.GetQuestPackageItems(packageId))
            for (QuestPackageItemEntry const* row : *rows)
                if (bot->CanSelectQuestPackageItem(row))
                {
                    anySelectable = true;
                    candidates.push_back({ -1, uint32(row->ItemID), uint32(std::max<int32>(row->ItemQuantity, 1)) });
                }

        if (!anySelectable)
            if (std::vector<QuestPackageItemEntry const*> const* rows = sDB2Manager.GetQuestPackageItemsFallback(packageId))
                for (QuestPackageItemEntry const* row : *rows)
                    candidates.push_back({ -1, uint32(row->ItemID), uint32(std::max<int32>(row->ItemQuantity, 1)) });
    }

    int32 bestUpgrade = -1;
    float bestUpgradeChange = 0.0f;
    int32 bestFuture = -1;
    int32 bestSell = -1;
    uint64 bestSellValue = 0;

    for (size_t c = 0; c < candidates.size(); ++c)
    {
        // Judge the candidate exactly as the equip path would: a temporary item
        // created with the context the core uses when it hands the reward out
        // (ItemContext::Quest_Reward), with the context's default bonus lists the core
        // adds to it (a scaling reward's required level and item level come from them).
        // The reward's random bonus list is left off - it is rolled per instance.
        std::unique_ptr<Item> const reward = MakeScoreProbe(candidates[c].ItemId, ItemContext::Quest_Reward, bot, true);
        if (!reward)
            continue;

        BotGearVerdict const verdict = Evaluate(reward.get(), bot);
        // The same number `BotLootMgr::SellSurplus` credits for the item, compared
        // per *stack* as Zygor does (`sellPrice * itemStackCount`).
        uint64 const sellValue = uint64(reward->GetSellPrice(bot, true)) * candidates[c].Count;

        // Zygor's own reward comparison (`Item-Quest.lua`'s `GetQuestRewardIndex`):
        // the biggest score change wins; with no upgrade, a future upgrade; with
        // neither, the choice that sells for the most money.
        if (verdict.Upgrade)
        {
            float const change = verdict.Score - verdict.EquippedScore;
            if (bestUpgrade < 0 || change > bestUpgradeChange)
            {
                bestUpgrade = int32(c);
                bestUpgradeChange = change;
            }
        }
        else if (verdict.FutureUpgrade && bestFuture < 0)
            bestFuture = int32(c);

        if (bestSell < 0 || sellValue > bestSellValue)
        {
            bestSell = int32(c);
            bestSellValue = sellValue;
        }
    }

    int32 chosen = -1;
    if (bestUpgrade >= 0)
    {
        chosen = bestUpgrade;
        pick.Reason = "upgrade";
    }
    else if (bestFuture >= 0)
    {
        chosen = bestFuture;
        pick.Reason = "future upgrade";
    }
    else if (bestSellValue)
    {
        chosen = bestSell;
        pick.Reason = Trinity::StringFormat("sells for {} copper", bestSellValue);
    }
    else if (!candidates.empty())
    {
        // Not one candidate has a vendor price: the first, which is what the
        // turn-in takes.
        chosen = 0;
        pick.Reason = "nothing scorable";
    }

    if (chosen >= 0)
    {
        Candidate const& cand = candidates[chosen];
        pick.Index = cand.Index;
        pick.ItemId = cand.ItemId;
        pick.Count = cand.Count;
        pick.PackageId = cand.Index < 0 ? packageId : 0;
    }

    return pick;
}

bool BotGearMgr::PassesGates(Item* item, Player* bot, BotGearVerdict& verdict) const
{
    auto rulesetItr = _rulesets.find(verdict.ScoreSpec);
    if (rulesetItr == _rulesets.end())
    {
        verdict.Reason = Trinity::StringFormat("no gear ruleset for spec {}", verdict.ScoreSpec);
        return false;
    }

    ItemTemplate const* proto = item->GetTemplate();

    // Only real equipment can be scored; a bag / quest key has no slot.
    if (proto->GetInventoryType() == INVTYPE_NON_EQUIP || proto->GetInventoryType() == INVTYPE_BAG)
    {
        verdict.Reason = "not equippable";
        return false;
    }

    if (proto->GetQuality() >= ITEM_QUALITY_HEIRLOOM)
    {
        verdict.Reason = "heirloom quality";
        return false;
    }

    if (HasSpecialTuning(proto))
    {
        verdict.Reason = "special-mode tuning (Timerunning)";
        return false;
    }

    verdict.TypeKey = GetTypeKey(proto);
    if (verdict.TypeKey.empty())
    {
        verdict.Reason = Trinity::StringFormat("item class {} subclass {} is not a mapped type",
            proto->GetClass(), proto->GetSubClass());
        return false;
    }

    auto limitItr = rulesetItr->second.ItemTypeLimits.find(verdict.TypeKey);
    bool const anySpec = IsAnySpecTypeKey(verdict.TypeKey);
    if (limitItr == rulesetItr->second.ItemTypeLimits.end() && !anySpec)
    {
        verdict.Reason = Trinity::StringFormat("{} is not usable by this class/spec", verdict.TypeKey);
        return false;
    }

    if (HandStatRefused(proto, verdict.ScoreSpec))
    {
        verdict.Reason = Trinity::StringFormat("main stat {} is not the spec's {}", MainStatName(SingleMainStat(proto)),
            MainStatName(BotSpecMgr::MainStatOf(verdict.ScoreSpec)));
        return false;
    }

    // A neck, ring, trinket or cloak has no ruleset row and no level limit.
    float const limit = limitItr != rulesetItr->second.ItemTypeLimits.end() ? limitItr->second : 0.0f;
    if (limit > 0.0f && float(bot->GetLevel()) < limit)
    {
        // The item is right for this class/spec, it is only too high level for the
        // bot *now*: the sell path keeps it (it is a future upgrade, not surplus).
        verdict.FutureUpgrade = true;
        verdict.Reason = Trinity::StringFormat("{} needs level {}", verdict.TypeKey, uint32(limit));
        return false;
    }
    if (limit < 0.0f && float(bot->GetLevel()) >= -limit)
    {
        verdict.Reason = Trinity::StringFormat("{} armour type expired at level {}", verdict.TypeKey, uint32(-limit));
        return false;
    }

    // The item's own required level, not the template's: a scaling bonus (a quest reward that scales to
    // the player's level) lowers it far below the template's base required level.
    InventoryResult coreResult = bot->CanUseItem(proto, true);
    if (coreResult == EQUIP_ERR_OK && bot->GetLevel() < uint32(std::max(item->GetRequiredLevel(), 0)))
        coreResult = EQUIP_ERR_CANT_EQUIP_LEVEL_I;
    if (coreResult != EQUIP_ERR_OK)
    {
        // A required level the bot has not reached is the one failure that goes
        // away by itself, so the sell path must keep the item - the same reason the
        // ruleset's level gate above sets FutureUpgrade.
        verdict.FutureUpgrade = coreResult == EQUIP_ERR_CANT_EQUIP_LEVEL_I;
        verdict.Reason = "core usability check failed (level / class / skill)";
        return false;
    }

    // Unique items the bot already carries (in the bags or equipped).
    if (proto->GetMaxCount() == 1 && bot->GetItemCount(proto->GetId(), true))
    {
        verdict.Reason = "already carried (unique)";
        return false;
    }

    return true;
}

bool BotGearMgr::UsesHandPairing(Player* bot, uint32 specId) const
{
    return bot && specId && CanDualWield(bot, specId) && !CanTitanGrip(bot, specId);
}

BotHandsPlan BotGearMgr::PlanHands(Player* bot, uint32 specId, uint8 minQuality, Item* extra) const
{
    BotHandsPlan plan;
    if (!UsesHandPairing(bot, specId))
        return plan;
    plan.Applies = true;

    struct Option
    {
        Item* Entry;
        float Score;
        bool Two;
        bool Main;
        bool Off;
    };
    std::vector<Option> options;

    Item* wornMain = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
    Item* wornOff = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
    plan.WornTwoHand = wornMain && wornMain->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON
        && !bot->CanTitanGrip();

    auto fits = [&](Item* item, uint8 hand)
    {
        std::array<uint8, 2> const slots = GetCandidateSlots(item->GetTemplate(), bot, specId, true);
        return slots[0] == hand || slots[1] == hand;
    };

    // The worn weapons count in the hand they are in, when the spec wields them there. One whose main
    // stat is not the spec's is worth nothing to it, the same as `Evaluate` scores it.
    auto wornScore = [&](Item* worn)
    {
        return HandStatRefused(worn->GetTemplate(), specId) ? 0.0f : ScoreItem(worn, bot, specId);
    };
    if (wornMain && fits(wornMain, EQUIPMENT_SLOT_MAINHAND))
        options.push_back({ wornMain, wornScore(wornMain),
            wornMain->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON, true, false });
    if (wornOff && fits(wornOff, EQUIPMENT_SLOT_OFFHAND))
        options.push_back({ wornOff, wornScore(wornOff), false, false, true });

    auto consider = [&](Item* item) -> ItemSearchCallbackResult
    {
        if (!item || item->GetTemplate()->GetQuality() < minQuality)
            return ItemSearchCallbackResult::Continue;

        BotGearVerdict gate;
        gate.ScoreSpec = specId;
        if (!PassesGates(item, bot, gate))
            return ItemSearchCallbackResult::Continue;

        ItemTemplate const* proto = item->GetTemplate();
        bool const two = proto->GetInventoryType() == INVTYPE_2HWEAPON;
        bool canMain = fits(item, EQUIPMENT_SLOT_MAINHAND);
        bool canOff = fits(item, EQUIPMENT_SLOT_OFFHAND);

        // The plan asks only the rules that do not change from one scan to the next: the core's slot rule
        // (FindEquipSlot: dual wield, Titan's Grip) and its refusal of a one-hand polearm in the off hand.
        // CanEquipItem also answers for the moment - the in-combat weapon-change timer, a cast, a stun, a
        // worn two-hander in the way, bag room - and a plan built on that loses the off hand for one scan
        // and swaps the two-hander back on; EquipIntoSlot meets those refusals at equip time.
        auto legal = [&](uint8 hand)
        {
            if (bot->FindEquipSlot(item, hand, true) != hand)
                return false;
            return !(hand == EQUIPMENT_SLOT_OFFHAND && proto->GetInventoryType() == INVTYPE_WEAPON
                && proto->GetSubClass() == ITEM_SUBCLASS_WEAPON_POLEARM);
        };

        if (two)
            canOff = false;
        canMain = canMain && legal(EQUIPMENT_SLOT_MAINHAND);
        canOff = canOff && legal(EQUIPMENT_SLOT_OFFHAND);
        if (canMain || canOff)
            options.push_back({ item, ScoreItem(item, bot, specId), two, canMain, canOff });

        return ItemSearchCallbackResult::Continue;
    };
    bot->ForEachItem(ItemSearchLocation::Inventory, consider);
    // The piece being weighed that is not in the bags yet (the role-set probe) takes part as if
    // it were, so the plan the role-set pass asks is the plan the swap makes once the piece is stored.
    if (extra)
        consider(extra);

    bool haveTwo = false;
    for (Option const& o : options)
        if (o.Two && o.Main && (!haveTwo || o.Score > plan.TwoHandScore))
        {
            haveTwo = true;
            plan.TwoHand = o.Entry->GetGUID();
            plan.TwoHandScore = o.Score;
        }

    auto sameUnique = [](Item* a, Item* b)
    {
        ItemTemplate const* pa = a->GetTemplate();
        return a->GetEntry() == b->GetEntry()
            && (pa->HasFlag(ITEM_FLAG_UNIQUE_EQUIPPABLE) || pa->GetItemLimitCategory());
    };

    bool havePair = false;
    for (Option const& m : options)
    {
        if (m.Two || !m.Main)
            continue;
        Option const* bestOff = nullptr;
        for (Option const& o : options)
        {
            if (o.Entry == m.Entry || o.Two || !o.Off || sameUnique(o.Entry, m.Entry))
                continue;
            if (!bestOff || o.Score > bestOff->Score)
                bestOff = &o;
        }
        float const total = m.Score + (bestOff ? bestOff->Score : 0.0f);
        // The same two weapons in either hand sum to the same score: the stronger one takes the main hand.
        if (!havePair || total > plan.PairScore || (total == plan.PairScore && m.Score > plan.MainScore))
        {
            havePair = true;
            plan.PairScore = total;
            plan.Main = m.Entry->GetGUID();
            plan.MainScore = m.Score;
            plan.Off = bestOff ? bestOff->Entry->GetGUID() : ObjectGuid::Empty;
            plan.OffScore = bestOff ? bestOff->Score : 0.0f;
        }
    }

    if (!haveTwo)
        plan.PreferTwoHand = false;
    else if (!havePair)
        plan.PreferTwoHand = true;
    else
        plan.PreferTwoHand = plan.WornTwoHand ? plan.TwoHandScore >= plan.PairScore : plan.TwoHandScore > plan.PairScore;

    return plan;
}

std::string BotGearMgr::DescribeHands(Player* bot) const
{
    uint32 const spec = GetGearSpec(bot);
    uint8 const minQuality = uint8(sConfigMgr->GetIntDefault("Bot.AutoGear.MinQuality", 1));
    BotHandsPlan const plan = PlanHands(bot, spec, minQuality);
    if (!plan.Applies)
        return {};

    auto entry = [&](ObjectGuid guid) -> uint32
    {
        Item* item = guid.IsEmpty() ? nullptr : bot->GetItemByGuid(guid);
        return item ? item->GetEntry() : 0;
    };
    return Trinity::StringFormat("hands plan: two-hander {} {:.2f} vs pair {}+{} {:.2f} -> {}",
        entry(plan.TwoHand), plan.TwoHandScore, entry(plan.Main), entry(plan.Off), plan.PairScore,
        plan.PreferTwoHand ? "two_hand" : "pair");
}

BotGearVerdict BotGearMgr::Evaluate(Item* item, Player* bot, uint32 specId) const
{
    BotGearVerdict verdict;
    if (!item || !bot)
    {
        verdict.Reason = "no item";
        return verdict;
    }

    verdict.ScoreSpec = specId ? specId : GetGearSpec(bot);
    if (_rulesets.find(verdict.ScoreSpec) == _rulesets.end())
    {
        verdict.Reason = Trinity::StringFormat("no gear ruleset for spec {}", verdict.ScoreSpec);
        return verdict;
    }

    if (!PassesGates(item, bot, verdict))
        return verdict;

    ItemTemplate const* proto = item->GetTemplate();
    verdict.Usable = true;
    verdict.Score = ScoreItem(item, bot, verdict.ScoreSpec);
    // A spec that dual wields without Titan's Grip wears the better of the best two-hander and
    // the best one-hand pair, so a weapon is compared with the style it would belong to, not with one slot.
    if (UsesHandPairing(bot, verdict.ScoreSpec))
    {
        InventoryType const inv = proto->GetInventoryType();
        std::array<uint8, 2> const handSlots = GetCandidateSlots(proto, bot, verdict.ScoreSpec, true);
        bool const handItem = handSlots[0] == EQUIPMENT_SLOT_MAINHAND || handSlots[0] == EQUIPMENT_SLOT_OFFHAND
            || handSlots[1] == EQUIPMENT_SLOT_MAINHAND || handSlots[1] == EQUIPMENT_SLOT_OFFHAND;
        Item* wornMain = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        bool const wornTwo = wornMain && wornMain->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON
            && !bot->CanTitanGrip();
        bool const isTwo = inv == INVTYPE_2HWEAPON;
        if (handItem && (isTwo || wornTwo))
        {
            uint8 const minQuality = uint8(sConfigMgr->GetIntDefault("Bot.AutoGear.MinQuality", 1));
            ObjectGuid const guid = item->GetGUID();
            // An item the bot does not carry (the role-set probe, a quest reward) is weighed in the plan
            // as if it were in the bags: otherwise a one-hander meets an empty pair.
            Item* const extra = bot->GetItemByGuid(guid) == item ? nullptr : item;
            BotHandsPlan const plan = PlanHands(bot, verdict.ScoreSpec, minQuality, extra);
            if (isTwo)
            {
                verdict.BestSlot = EQUIPMENT_SLOT_MAINHAND;
                verdict.EquippedScore = plan.PairScore;
                verdict.Upgrade = plan.PreferTwoHand && plan.TwoHand == guid;
                if (!verdict.Upgrade)
                {
                    if (plan.TwoHand == guid)
                        verdict.Reason = Trinity::StringFormat("not better than the best one-hand pair ({:.2f} <= {:.2f})",
                            verdict.Score, plan.PairScore);
                    else
                        verdict.Reason = Trinity::StringFormat("not the best two-hander ({:.2f} vs {:.2f})",
                            verdict.Score, plan.TwoHandScore);
                }
            }
            else
            {
                bool const isMain = plan.Main == guid;
                bool const isOff = plan.Off == guid;
                verdict.BestSlot = isOff ? EQUIPMENT_SLOT_OFFHAND : (isMain ? EQUIPMENT_SLOT_MAINHAND : handSlots[0]);
                verdict.EquippedScore = ScoreItem(wornMain, bot, verdict.ScoreSpec);
                verdict.Upgrade = !plan.PreferTwoHand && (isMain || isOff);
                if (!verdict.Upgrade)
                {
                    if (plan.PreferTwoHand)
                        verdict.Reason = Trinity::StringFormat("the two-hander beats the one-hand pair ({:.2f} > {:.2f})",
                            plan.TwoHandScore, plan.PairScore);
                    else
                        verdict.Reason = Trinity::StringFormat("not in the best one-hand pair ({:.2f}, two-hander {:.2f})",
                            plan.PairScore, plan.TwoHandScore);
                }
            }
            return verdict;
        }
    }

    verdict.BestSlot = GetTargetSlot(item, bot, verdict.ScoreSpec);
    if (verdict.BestSlot == NO_SLOT)
    {
        verdict.Usable = false;
        verdict.Reason = "no free/eligible equipment slot";
        return verdict;
    }

    Item* equipped = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, verdict.BestSlot);
    // An equipped item the spec does not wield in this slot (a staff in a ranged hunter's main hand,
    // equipped before the slot rule above existed) is worth nothing there: any usable candidate replaces it.
    bool equippedFits = false;
    if (equipped)
    {
        std::array<uint8, 2> const equippedSlots = GetCandidateSlots(equipped->GetTemplate(), bot, verdict.ScoreSpec);
        equippedFits = equippedSlots[0] == verdict.BestSlot || equippedSlots[1] == verdict.BestSlot;
        // So is a worn weapon / off hand whose main stat is not the spec's.
        if (equippedFits && HandStatRefused(equipped->GetTemplate(), verdict.ScoreSpec))
            equippedFits = false;
    }
    verdict.EquippedScore = equipped && equippedFits ? ScoreItem(equipped, bot, verdict.ScoreSpec) : 0.0f;

    // Nothing there is always an upgrade; otherwise the candidate must be
    // strictly better (a low-quality item with score 0 loses to any positive).
    verdict.Upgrade = !equipped || verdict.Score > verdict.EquippedScore;
    if (!verdict.Upgrade)
        verdict.Reason = Trinity::StringFormat("not better than the equipped item ({:.1f} <= {:.1f})",
            verdict.Score, verdict.EquippedScore);

    return verdict;
}

bool BotGearMgr::EquipIntoSlot(Player* bot, Item* item, uint8 slot, uint32 scoreSpec, std::string const& typeKey,
    float score, float replacedScore, bool& replacedOut)
{
    replacedOut = false;
    // Ask the core first: with `swap` it also requires room for the item
    // being replaced, so a failed check leaves the bags untouched.
    uint16 dest = 0;
    InventoryResult const result = bot->CanEquipItem(slot, dest, item, true);
    if (result != EQUIP_ERR_OK)
    {
        BotEvent("Items", "gear", "refused").Bot(bot).UInt("item", item->GetEntry()).UInt("slot", slot)
            .Str("type_key", typeKey).Str("why", "cannot_equip").UInt("result", uint32(result)).Emit();
        return false;
    }

    uint8 const srcBag = item->GetBagSlot();
    uint8 const srcSlot = item->GetSlot();
    if (item->GetPos() == dest)
        return false; // already there

    Item* replaced = bot->GetItemByPos(dest);
    uint32 const replacedEntry = replaced ? replaced->GetEntry() : 0;

    // The move sequence mirrors the core's equip handler
    // (HandleAutoEquipItemOpcode): the candidate has to be taken out of its bag
    // *before* EquipItem, and the replaced item stored back afterwards.
    // EquipItem alone only applies the mods/visuals - the item would stay in
    // the bag while the slot still read empty, so the bot "equipped" the same
    // item on every pass.
    ItemPosCountVec replacedDest;
    if (replaced)
    {
        if (InventoryResult const unequip = bot->CanUnequipItem(dest, true); unequip != EQUIP_ERR_OK)
        {
            BotEvent("Items", "gear", "refused").Bot(bot).UInt("item", item->GetEntry()).UInt("slot", slot)
                .Str("type_key", typeKey).Str("why", "slot_locked").UInt("result", uint32(unequip)).Emit();
            return false;
        }

        // The replaced item goes into the bag slot the candidate came from.
        InventoryResult storeResult = bot->CanStoreItem(srcBag, srcSlot, replacedDest, replaced, true);
        if (storeResult != EQUIP_ERR_OK)
            storeResult = bot->CanStoreItem(srcBag, NULL_SLOT, replacedDest, replaced, true);
        if (storeResult != EQUIP_ERR_OK)
            storeResult = bot->CanStoreItem(NULL_BAG, NULL_SLOT, replacedDest, replaced, true);

        if (storeResult != EQUIP_ERR_OK)
        {
            BotEvent("Items", "gear", "refused").Bot(bot).UInt("item", item->GetEntry()).UInt("slot", slot)
                .Str("type_key", typeKey).Str("why", "no_room_for_replaced").UInt("result", uint32(storeResult))
                .UInt("replaced_item", replaced->GetEntry()).Emit();
            return false;
        }

        bot->RemoveItem(replaced->GetBagSlot(), replaced->GetSlot(), false);
        bot->RemoveItem(srcBag, srcSlot, false);
        bot->EquipItem(dest, item, true);
        bot->StoreItem(replacedDest, replaced, true);
    }
    else
    {
        bot->RemoveItem(srcBag, srcSlot, false);
        bot->EquipItem(dest, item, true);
    }

    bot->AutoUnequipOffhandIfNeed();

    BotEvent("Items", "gear", "equipped").Bot(bot).UInt("item", item->GetEntry()).Str("type_key", typeKey)
        .UInt("slot", slot).Real("score", score).Real("replaced_score", replacedScore)
        .UInt("replaced_item", replacedEntry).UInt("spec", scoreSpec).Emit();

    replacedOut = replaced != nullptr;
    return true;
}

/// Equip every upgrade in the bags, best candidate per slot. a spec that dual wields without
/// Titan's Grip first plans the hands as a whole (PlanHands) and swaps between a two-hander and a one-hand
/// pair in one pass; two-handers are then left out of the per-slot loop.
uint32 BotGearMgr::TryEquipUpgrades(Player* bot, uint32 specId)
{
    if (!bot || !_loaded)
        return 0;

    if (!sConfigMgr->GetBoolDefault("Bot.AutoGear.Enabled", true))
        return 0;

    // The role-set pass scores for the role's spec; everything else (the swap,
    // the replace sequence, the surplus sweep) is unchanged.
    uint32 const scoreSpec = specId ? specId : GetGearSpec(bot);
    if (!scoreSpec || _rulesets.find(scoreSpec) == _rulesets.end())
        return 0;


    uint8 const minQuality = uint8(sConfigMgr->GetIntDefault("Bot.AutoGear.MinQuality", 1));
    uint32 equipped = 0;

    // A slot can be filled at most once per pass, and the items list is walked
    // while items move between bag and equipment slots, so collect the verdicts
    // first. A candidate is held by GUID and looked up again before each use, so
    // nothing in the pass can leave it pointing at a freed item.
    struct Candidate
    {
        ObjectGuid Guid;
        uint8 Slot;
        float Score;
    };
    std::vector<Candidate> candidates;

    // An off-hand-only item is not an upgrade while a 2H weapon is wielded (the core answers
    // EQUIP_ERR_2HANDED_EQUIPPED = 13 and the pass retried it forever).
    auto blockedBy2H = [&](uint8 slot)
    {
        if (slot != EQUIPMENT_SLOT_OFFHAND)
            return false;
        Item* mh = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        if (!mh)
            return false;
        // The off hand a main hand brings itself (druid Fangs/Claws, ItemChildEquipment) is never replaced.
        if (Item* oh = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND))
            if (ItemChildEquipmentEntry const* child = sDB2Manager.GetItemChildEquipment(mh->GetEntry()))
                if (child->ChildItemID == int32(oh->GetEntry()))
                    return true;
        // With Titan's Grip the core lets a (two-hand) weapon share the hands with a two-hander
        // (Player::IsTwoHandUsed is false then); CanEquipItem below has the last word.
        return mh->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON && !bot->CanTitanGrip();
    };

    std::vector<uint8> filled;
    bool sweep = false;

    // A spec that dual wields without Titan's Grip decides the hands as one: the best two-hander
    // against the best one-hand pair (PlanHands, the same plan Evaluate reports). A style change moves both
    // hands in this pass, and the per-slot loop below leaves two-handers to this step.
    bool const pairing = UsesHandPairing(bot, scoreSpec);
    // A style change waits for the end of the fight: in combat the core starts a weapon-change timer with
    // the first weapon and refuses the second (EQUIP_ERR_ITEM_COOLDOWN), which leaves a hand empty
    // mid-fight. Evaluate's pair verdict would have the per-slot loop make that half swap too, so while a
    // two-hander is worn in combat neither hand moves.
    bool const handsLocked = pairing && bot->IsInCombat();
    if (handsLocked)
    {
        Item* mh = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        if (mh && mh->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON)
        {
            filled.push_back(EQUIPMENT_SLOT_MAINHAND);
            filled.push_back(EQUIPMENT_SLOT_OFFHAND);
        }
    }
    if (pairing && !handsLocked)
    {
        BotHandsPlan const plan = PlanHands(bot, scoreSpec, minQuality);
        auto wornScore = [&](uint8 slot)
        {
            Item* w = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
            return w ? ScoreItem(w, bot, scoreSpec) : 0.0f;
        };
        bool changed = false;
        bool replacedAny = false;
        // A half-done pair (the core refuses the second weapon, e.g. during a cast) keeps its pieces: the
        // sweep would sell the off hand the next scan equips.
        bool incomplete = false;
        if (plan.PreferTwoHand)
        {
            Item* two = plan.TwoHand.IsEmpty() ? nullptr : bot->GetItemByGuid(plan.TwoHand);
            if (two && !two->IsEquipped())
            {
                bool replaced = false;
                float const before = wornScore(EQUIPMENT_SLOT_MAINHAND);
                if (EquipIntoSlot(bot, two, EQUIPMENT_SLOT_MAINHAND, scoreSpec, GetTypeKey(two->GetTemplate()),
                        plan.TwoHandScore, before, replaced))
                {
                    changed = true;
                    replacedAny = replaced;
                    ++equipped;
                }
            }
        }
        else if (plan.WornTwoHand)
        {
            Item* main = plan.Main.IsEmpty() ? nullptr : bot->GetItemByGuid(plan.Main);
            if (main && !main->IsEquipped())
            {
                bool replaced = false;
                float const before = wornScore(EQUIPMENT_SLOT_MAINHAND);
                if (EquipIntoSlot(bot, main, EQUIPMENT_SLOT_MAINHAND, scoreSpec, GetTypeKey(main->GetTemplate()),
                        plan.MainScore, before, replaced))
                {
                    changed = true;
                    replacedAny = replaced;
                    ++equipped;
                    Item* off = plan.Off.IsEmpty() ? nullptr : bot->GetItemByGuid(plan.Off);
                    if (off && !off->IsEquipped())
                    {
                        bool replacedOff = false;
                        if (EquipIntoSlot(bot, off, EQUIPMENT_SLOT_OFFHAND, scoreSpec, GetTypeKey(off->GetTemplate()),
                                plan.OffScore, wornScore(EQUIPMENT_SLOT_OFFHAND), replacedOff))
                            ++equipped;
                        else
                            incomplete = true;
                    }
                }
            }
        }

        if (changed)
        {
            filled.push_back(EQUIPMENT_SLOT_MAINHAND);
            filled.push_back(EQUIPMENT_SLOT_OFFHAND);
            auto entryOf = [&](ObjectGuid guid) -> uint32
            {
                Item* it = guid.IsEmpty() ? nullptr : bot->GetItemByGuid(guid);
                return it ? it->GetEntry() : 0;
            };
            BotEvent("Items", "gear", "hands").Bot(bot).Str("set", plan.PreferTwoHand ? "two_hand" : "pair")
                .UInt("main", entryOf(plan.Main)).UInt("off", entryOf(plan.Off)).Real("pair_score", plan.PairScore)
                .UInt("two_hand", entryOf(plan.TwoHand)).Real("two_hand_score", plan.TwoHandScore)
                .UInt("spec", scoreSpec).Emit();
            if (replacedAny && !incomplete && sConfigMgr->GetBoolDefault("Bot.AutoGear.SellReplaced", true))
                sweep = true;
        }
    }

    bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
    {
        if (item && item->GetTemplate()->GetQuality() >= minQuality)
        {
            if (pairing && item->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON)
                return ItemSearchCallbackResult::Continue;
            BotGearVerdict const verdict = Evaluate(item, bot, scoreSpec);
            if (verdict.Usable && verdict.Upgrade && !blockedBy2H(verdict.BestSlot))
                candidates.push_back({ item->GetGUID(), verdict.BestSlot, verdict.Score });
        }

        return ItemSearchCallbackResult::Continue;
    });

    // Best score first: a weak upgrade must not block a strong one for the same slot.
    std::sort(candidates.begin(), candidates.end(),
        [](Candidate const& a, Candidate const& b) { return a.Score > b.Score; });

    for (Candidate const& candidate : candidates)
    {
        if (std::find(filled.begin(), filled.end(), candidate.Slot) != filled.end())
            continue;

        Item* item = bot->GetItemByGuid(candidate.Guid);
        if (!item)
            continue;

        // Re-check: a previous swap may have changed what is in the slot.
        BotGearVerdict const verdict = Evaluate(item, bot, scoreSpec);
        if (!verdict.Usable || !verdict.Upgrade || blockedBy2H(candidate.Slot))
            continue;

        bool replacedAny = false;
        if (!EquipIntoSlot(bot, item, candidate.Slot, scoreSpec, verdict.TypeKey, verdict.Score,
                verdict.EquippedScore, replacedAny))
            continue;

        filled.push_back(candidate.Slot);
        ++equipped;

        // The replaced item is in the bags now; the surplus sweep decides whether
        // it is worth keeping, once the swaps are done.
        if (replacedAny && sConfigMgr->GetBoolDefault("Bot.AutoGear.SellReplaced", true))
            sweep = true;
    }

    if (sweep)
        sBotLootMgr->SellSurplus(bot, "replaced");

    return equipped;
}

void BotGearMgr::UpdateBot(Player* bot, uint32 /*diff*/)
{
    BotPerf::Scope const perfScope(BotPerf::Id::GearUpdateBot);
    if (!_loaded || !bot || !bot->IsInWorld() || !bot->IsAlive())
        return;

    if (!sConfigMgr->GetBoolDefault("Bot.AutoGear.Enabled", true))
        return;

    // A stage file's exact gear set is the bot's equipment until `.bots delete` or an operator's `.bots gear <bot> provision` releases it.
    if (sBotStageMgr->IsGearPinned(bot->GetGUID()))
        return;

    uint32 const now = getMSTime();
    BotGearState& gear = StateFor(bot);
    {
        uint32& nextScan = gear.NextScanMs;
        if (nextScan && now < nextScan)
            return;

        nextScan = now + GEAR_SCAN_INTERVAL_MS;
    }

    // The seat the finder holds for the bot, if any. While the
    // bot is in one, the whole pass - what it wears *and* what the surplus sweep
    // keeps - is scored for that role's spec, exactly as it will be once the
    // bot's own spec moves to the role. The conjuring pass itself runs once
    // per (seat, spec, level): the role set is maintained by the ordinary scan
    // from then on, and a level-up re-provisions because the pool moved with the
    // level.
    // A bot a stage file seated apart from its specialization (`finder_role`) wears its own spec's gear.
    uint8 const role = sBotLfgMgr->GetStagedFinderRole(bot->GetGUID()) ? uint8(0) : sBotLfgMgr->GetSettledRole(bot->GetGUID());
    uint32 roleSpec = role ? sBotRotationMgr->GetRoleSpec(bot->GetClass(), role) : 0;

    // Part 0: the damage seat does not respec a bot already in a damage
    // spec, so it is scored for the spec it really has, not the class default.
    if (roleSpec && role == lfg::PLAYER_ROLE_DAMAGE)
        if (ChrSpecializationEntry const* own = sChrSpecializationStore.LookupEntry(uint32(bot->GetPrimarySpecialization()));
            own && own->ClassID == bot->GetClass() && own->GetRole() == ChrSpecializationRole::Dps
            && own->OrderIndex < INITIAL_SPECIALIZATION_INDEX && sBotRotationMgr->HasRotationForSpec(own->ID))
            roleSpec = own->ID;

    // The seat is not the only answer. The finder's exit points (`BotLfgMgr::
    // RestoreAfterLfg`) put back the spec a seat moved the bot off, but a bot still in
    // a tank/healer spec after a run is the normal case for one the finder assigned
    // that role (and for a premade party's bot, a generated bot, a combat deferral
    // or a pinned rotation). The spec stays the durable record: a bot
    // that kept the spec but lost the seat
    // (`_assignment` is in-memory and the finder's own roles read 0 once the run
    // is over) would be left out of the conjuring pass entirely: it would wear the
    // tank rotation with no weapon and no shield, permanently. The rotation
    // already reads the spec this way (`BotRotationMgr::GetRotationSpec`), and
    // so does `BotRotationMgr::IsPartyHealer` - this is the same fallback.
    uint32 const spec = roleSpec ? roleSpec : GetGearSpec(bot);
    if (!spec)
    {
        gear.RoleSet = BotGearState::RoleSetState{};
        gear.SpecSetPending = 0;
        TryEquipUpgrades(bot);
        return;
    }

    // A whole set asked for the bot's own new spec (`RequestSpecSet`). A seat provisions its own set, and a
    // spec that moved again since the request is no longer the one to dress for.
    if (gear.SpecSetPending && (roleSpec || gear.SpecSetPending != spec))
    {
        gear.SpecSetPending = 0;
        gear.SpecSetDeferred = false;
    }
    if (gear.SpecSetPending)
    {
        if (char const* blocker = GearChangeBlocker(bot))
        {
            bool const first = !gear.SpecSetDeferred;
            gear.SpecSetDeferred = true;
            if (first)
                BotEvent("Items", "gear", "role_set_deferred").Bot(bot).Str("role", "own_spec").UInt("spec", spec)
                    .Str("why", blocker).Emit();
        }
        else
        {
            gear.SpecSetPending = 0;
            gear.SpecSetDeferred = false;
            ProvisionSpecSet(bot, spec, 0, std::vector<uint8>());
            // The weapon-slot pass below is satisfied by the same set at this level.
            gear.RoleSet = BotGearState::RoleSetState{ 0, spec, uint8(bot->GetLevel()) };
        }
    }

    // What the pass would conjure: the whole set for a seat, else only the weapon
    // slots the bot's own spec needs and cannot fill. An unseated bot armed for
    // its spec has nothing missing, so it is never walked through the item store
    // and never re-equipped for the sake of it.
    std::vector<uint8> const missing = roleSpec ? std::vector<uint8>() : MissingWeaponSlots(bot, spec);
    bool const wants = roleSpec || !missing.empty();

    BotGearState::RoleSetState state = gear.RoleSet;
    bool const moved = state.Role != role || state.Spec != spec || state.Level != bot->GetLevel();

    if (wants && moved)
    {
        // The pass runs only when the swap can put the set on. In combat
        // `CanEquipItem` refuses armour, and during a cast, a stun or a charm every
        // piece, so every pick read "no free/eligible equipment slot" and the pass
        // ended `nothing` - and wrote the throttle, so it never ran again until the
        // next seat or level. Now the throttle stays unwritten and the next scan
        // after the blocker clears runs the pass.
        if (char const* blocker = GearChangeBlocker(bot))
        {
            bool const first = !gear.RoleSetDeferred;
            gear.RoleSetDeferred = true;
            if (first)
                BotEvent("Items", "gear", "role_set_deferred").Bot(bot)
                    .Str("role", role ? lfg::GetRolesString(role) : std::string("own_spec")).UInt("spec", spec)
                    .Str("why", blocker).Emit();
        }
        else
        {
            state.Role = role;
            state.Spec = spec;
            state.Level = bot->GetLevel();
            gear.RoleSet = state;
            gear.RoleSetDeferred = false;
            ProvisionSpecSet(bot, spec, role, missing);

            // The level-band set carries no dungeon item context, so it can sit below
            // the seat's dungeon requirement the finder only checks at the join.
            if (roleSpec)
            {
                uint32 const dungeonId = sBotLfgMgr->GetSeatDungeon(bot->GetGUID());
                uint16 const required = dungeonId ? sLFGMgr->GetRequiredItemLevel(dungeonId) : 0;
                float const before = bot->GetAverageItemLevel();
                if (required && before < float(required))
                {
                    std::string_view context = "none";
                    std::string error;
                    float const after = TopUpToItemLevel(bot, spec, role, required, context, error);
                    BotEvent ev("Items", "gear", "role_set_top_up");
                    ev.Bot(bot).Str("role", lfg::GetRolesString(role)).UInt("spec", spec).UInt("dungeon", dungeonId)
                        .UInt("required_item_level", required).Real("item_level_before", before)
                        .Real("item_level", after).Str("top_up_context", context);
                    if (!error.empty())
                        ev.Str("error", error);
                    ev.Emit();
                }
            }
        }
    }
    else if (!wants && (state.Role || state.Spec))
    {
        // Nothing to conjure for this bot right now: drop the throttle so a piece
        // it loses later (sold, destroyed, an operator unequipping it) is
        // conjured again without waiting for a level-up.
        gear.RoleSet = BotGearState::RoleSetState{};
    }

    TryEquipUpgrades(bot, spec);
}

void BotGearMgr::RequestSpecSet(Player* bot, uint32 specId)
{
    if (!bot || !specId)
        return;

    BotGearState& gear = StateFor(bot);
    gear.SpecSetPending = specId;
    gear.SpecSetDeferred = false;
    // The next scan runs at once rather than up to a scan interval later.
    gear.NextScanMs = 0;
}

char const* BotGearMgr::GearChangeBlocker(Player* bot)
{
    if (!bot)
        return "no_bot";
    if (bot->IsInCombat())
        return "combat";
    if (bot->HasUnitState(UNIT_STATE_STUNNED))
        return "stunned";
    if (bot->IsCharmed())
        return "charmed";
    // `Player::CanEquipItem`'s cast test: a spell that allows equipping while it is cast does not hold the gear.
    if (Spell const* spell = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        spell && !spell->GetSpellInfo()->HasAttribute(SPELL_ATTR6_ALLOW_EQUIP_WHILE_CASTING))
        return "casting";
    if (Spell const* spell = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
        spell && !spell->GetSpellInfo()->HasAttribute(SPELL_ATTR6_ALLOW_EQUIP_WHILE_CASTING))
        return "channeling";
    return nullptr;
}

void BotGearMgr::StopBot(ObjectGuid guid)
{
    // The gear-pass bookkeeping lives on the bot's `BotAI` and dies with it on logout; a bot stopped while
    // it is still in the world is reset here, which is what erasing its entries from the per-bot maps did. Called on
    // the world thread (`BotMgr` logout), outside the map update, so touching this bot's state is not a race with its tick.
    if (Player* const player = ObjectAccessor::FindConnectedPlayer(guid))
        if (BotGearState* const state = FindState(player))
            state->Reset();
}

std::size_t BotGearMgr::CountBotState(ObjectGuid /*guid*/, std::size_t& kept) const
{
    // No teardown-tagged member is left; the per-bot state is on the `BotAI` (as BotRotationMgr's).
    kept = 0;
    return 0;
}

BotGearState* BotGearMgr::FindState(Player const* bot)
{
    if (!bot)
        return nullptr;

    BotAI* const ai = dynamic_cast<BotAI*>(bot->GetAI());
    return ai ? &ai->GearState() : nullptr;
}

BotGearState& BotGearMgr::StateFor(Player const* bot)
{
    if (BotGearState* const state = FindState(bot))
        return *state;

    // Every caller is on the bot's own tick (`BotAI::UpdateAI` -> `UpdateBot`); a caller without a `BotAI` gets a
    // state that remembers nothing, i.e. the answers of a bot that has just logged in.
    thread_local BotGearState scratch;
    scratch.Reset();
    return scratch;
}

bool BotGearMgr::IsRoleLegal(ItemTemplate const* proto, uint32 specId, uint8 level) const
{
    if (!proto || HasSpecialTuning(proto))
        return false;

    auto rulesetItr = _rulesets.find(specId);
    if (rulesetItr == _rulesets.end())
        return false;

    // The same two gates `Evaluate` applies before it scores anything: the type
    // key must be one the ruleset lists, a positive limit is a level the bot must
    // have, a negative one a level past which the type is expired.
    std::string const typeKey = GetTypeKey(proto);
    if (typeKey.empty())
        return false;

    // A weapon / off hand of another main stat is not the spec's, whatever its type.
    if (HandStatRefused(proto, specId))
        return false;

    auto limitItr = rulesetItr->second.ItemTypeLimits.find(typeKey);
    if (limitItr == rulesetItr->second.ItemTypeLimits.end())
        return IsAnySpecTypeKey(typeKey);

    if (limitItr->second > 0.0f && float(level) < limitItr->second)
        return false;

    if (limitItr->second < 0.0f && float(level) >= -limitItr->second)
        return false;

    return true;
}

bool BotGearMgr::KeepsForSpec(Item* item, Player* bot, uint32 specId) const
{
    if (!_loaded || !item || !bot || _rulesets.find(specId) == _rulesets.end())
        return false;

    BotGearVerdict const verdict = Evaluate(item, bot, specId);
    if (!verdict.Usable)
        return false;
    if (verdict.Upgrade || verdict.FutureUpgrade)
        return true;

    // The best carried piece for that slot under the restore spec.
    InventoryType const inv = item->GetTemplate()->GetInventoryType();
    float const own = ScoreItem(item, bot, specId);
    bool best = true;
    bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* other) -> ItemSearchCallbackResult
    {
        if (!other || other == item || other->GetTemplate()->GetInventoryType() != inv)
            return ItemSearchCallbackResult::Continue;
        if (!IsRoleLegal(other->GetTemplate(), specId, uint8(bot->GetLevel())))
            return ItemSearchCallbackResult::Continue;
        if (ScoreItem(other, bot, specId) > own)
        {
            best = false;
            return ItemSearchCallbackResult::Stop;
        }
        return ItemSearchCallbackResult::Continue;
    });

    return best;
}

BotRoleGearKeep BotGearMgr::KeepForRole(Item* item, Player* bot) const
{
    BotRoleGearKeep keep;

    if (!_loaded || !item || !bot)
        return keep;

    if (!sConfigMgr->GetBoolDefault("Bot.AutoGear.RoleSets", true))
        return keep;

    ItemTemplate const* proto = item->GetTemplate();
    if (!proto)
        return keep;

    // The same quality floor the equip path uses: a grey shield is not a role set
    // piece, it is vendor trash.
    uint32 const minQuality = uint32(sConfigMgr->GetIntDefault("Bot.AutoGear.MinQuality", 1));
    if (proto->GetQuality() < minQuality)
        return keep;

    // One spec per role the bot's *class* can be assigned (at most tank, healer,
    // damage) - never "anything a warrior could wear". The bot's own spec is
    // skipped: `Evaluate(item, bot)` already answered that one, and this is the
    // second opinion that keeps the *other* role's set in the bags.
    //
    // Retention is per *role*, not per spec (the user's rule):
    // a class whose several specializations share one role (a mage's three damage
    // specs, a hunter's two) keeps **one** set for that role, not one per spec -
    // `GetRoleSpec` already reduces a role to a single spec, and the role
    // comparison below keeps a same-role spec out of the decision even when the
    // bot's own spec is not the one the map picked for that role.
    uint32 const current = GetGearSpec(bot);

    // The LFG role of a spec, from the same `ChrSpecialization` column
    // `GetRoleSpec` filters on (the finder's `1 << (role + 1)` bit).
    auto roleOf = [](uint32 specId) -> uint8
    {
        if (ChrSpecializationEntry const* entry = sChrSpecializationStore.LookupEntry(specId))
            if (!entry->IsPetSpecialization())
                return uint8(1 << (uint8(entry->GetRole()) + 1));
        return 0;
    };

    uint8 const currentRole = roleOf(current);

    for (uint8 role : { uint8(lfg::PLAYER_ROLE_TANK), uint8(lfg::PLAYER_ROLE_HEALER), uint8(lfg::PLAYER_ROLE_DAMAGE) })
    {
        uint32 const specId = sBotRotationMgr->GetRoleSpec(bot->GetClass(), role);
        if (!specId || specId == current || _rulesets.find(specId) == _rulesets.end())
            continue;

        if (currentRole && roleOf(specId) == currentRole)
            continue;

        // The role's own verdict - "would this seat wear it" - evaluated with
        // the role's spec instead of the bot's. A shield with a two-hander in the
        // hands still passes: the off hand is empty, so it is an upgrade for the
        // tank seat even though the Fury spec calls it unusable.
        BotGearVerdict const verdict = Evaluate(item, bot, specId);
        bool keepForRole = verdict.Upgrade || verdict.FutureUpgrade;

        // `Evaluate` compares a candidate against the worn piece by score alone,
        // and for *another* role's set that is the wrong question: what the bot
        // wears now is often something the role cannot use at all - a Fury
        // warrior's two-hander blocks the main hand a Protection seat puts a
        // one-hander in, and it scores higher than that one-hander besides. An
        // unusable worn piece is an empty slot, so the piece the seat *would*
        // wear is kept. The equip path reaches the same conclusion by taking the
        // two-hander off first (`ProvisionSpecSet`).
        if (!keepForRole && verdict.Usable)
        {
            Item* worn = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, verdict.BestSlot);
            keepForRole = !worn || !IsRoleLegal(worn->GetTemplate(), specId, uint8(bot->GetLevel()));
        }

        if (keepForRole)
        {
            keep.Role = role;
            keep.SpecId = specId;
            keep.Score = verdict.Score;
            keep.Future = verdict.FutureUpgrade;
            return keep;
        }
    }

    return keep;
}

uint32 BotGearMgr::ProvisionRoleSet(Player* bot, uint8 lfgRole)
{
    if (!_loaded || !bot || !bot->IsInWorld() || !lfgRole)
        return 0;

    // (a) role -> spec, from the one map (BotRotationMgr::GetRoleSpec).
    uint32 const specId = sBotRotationMgr->GetRoleSpec(bot->GetClass(), lfgRole);
    if (!specId)
    {
        // Specializations do not exist below level 10: there is no role spec to
        // resolve and nothing to wear, which is not worth a line.
        if (bot->GetLevel() >= BotRotationMgr::BASELINE_MAX_LEVEL)
            BotEvent("Items", "gear", "role_set").Bot(bot).Str("role", lfg::GetRolesString(lfgRole)).UInt("spec", 0)
                .Bool("shield_tank", false).Str("result", "no_spec").UInt("picks", 0).UInt("scanned", 0).UInt("scored", 0)
                .UInt("carried", 0).UInt("scaled_up", 0).UInt("level_scaling", 0).UInt("worn_better", 0).UInt("conjured", 0)
                .UInt("equipped", 0).UInt("dropped", 0).Emit();
        return 0;
    }

    // A generated bot that cannot change its gear right now is not given
    // a set the swap would refuse; it is seated with the role, so `UpdateBot`
    // provisions it at the first scan the blocker has cleared.
    if (char const* blocker = GearChangeBlocker(bot))
    {
        BotEvent("Items", "gear", "role_set_deferred").Bot(bot).Str("role", lfg::GetRolesString(lfgRole))
            .UInt("spec", specId).Str("why", blocker).Emit();
        return 0;
    }

    return ProvisionSpecSet(bot, specId, lfgRole, std::vector<uint8>());
}

uint32 BotGearMgr::ProvisionOnCommand(Player* bot, uint8 lfgRole, ItemBonusMgr::ItemBonusGenerationParams const* dropParams,
    std::string& error)
{
    if (!_loaded || !bot || !bot->IsInWorld())
    {
        error = "The gear advisor data is not loaded or the bot is not in the world.";
        return 0;
    }

    if (char const* blocker = GearChangeBlocker(bot))
    {
        error = Trinity::StringFormat("{} cannot change its gear now: {}.", bot->GetName(), blocker);
        return 0;
    }

    uint32 specId = 0;
    // The bot's own spec when it already fills the role: a Balance druid asked for a damage set wears a Balance
    // set, not the set of the class's default damage spec.
    if (lfgRole)
        if (ChrSpecializationEntry const* own = sChrSpecializationStore.LookupEntry(uint32(bot->GetPrimarySpecialization()));
            own && own->ClassID == bot->GetClass() && (lfgRole & (1 << (uint8(own->GetRole()) + 1)))
            && _rulesets.count(own->ID))
            specId = own->ID;
    if (lfgRole && !specId)
    {
        specId = sBotRotationMgr->GetRoleSpec(bot->GetClass(), lfgRole);
        if (!specId)
        {
            error = Trinity::StringFormat("{} has no {} spec to provision.", bot->GetName(), lfg::GetRolesString(lfgRole));
            return 0;
        }
    }
    else
        specId = GetGearSpec(bot);

    if (!specId)
    {
        error = Trinity::StringFormat("{} has no spec to provision.", bot->GetName());
        return 0;
    }

    return ProvisionSpecSet(bot, specId, lfgRole, std::vector<uint8>(), dropParams);
}

float BotGearMgr::TopUpToItemLevel(Player* bot, uint32 specId, uint8 lfgRole, uint16 required, std::string_view& context,
    std::string& error)
{
    if (!bot)
        return 0.0f;

    float itemLevel = bot->GetAverageItemLevel();
    if (!required || itemLevel >= float(required))
        return itemLevel;

    if (!_loaded || !bot->IsInWorld())
    {
        error = "The gear advisor data is not loaded or the bot is not in the world.";
        return itemLevel;
    }

    static constexpr std::pair<ItemContext, std::string_view> TopUpContexts[] =
    {
        { ItemContext::Dungeon_Heroic, "heroic" },
        { ItemContext::Dungeon_Mythic, "mythic" },
    };
    for (auto const& [itemContext, contextName] : TopUpContexts)
    {
        if (char const* blocker = GearChangeBlocker(bot))
        {
            error = Trinity::StringFormat("{} cannot change its gear now: {}.", bot->GetName(), blocker);
            break;
        }

        ItemBonusMgr::ItemBonusGenerationParams const params(itemContext);
        ProvisionSpecSet(bot, specId, lfgRole, std::vector<uint8>(), &params);
        context = contextName;
        itemLevel = bot->GetAverageItemLevel();
        if (itemLevel >= float(required))
            break;
    }
    return itemLevel;
}

uint32 BotGearMgr::ProvisionSpecSet(Player* bot, uint32 specId, uint8 lfgRole, std::vector<uint8> const& slots,
    ItemBonusMgr::ItemBonusGenerationParams const* dropParams)
{
    if (!_loaded || !bot || !bot->IsInWorld())
        return 0;

    if (!sConfigMgr->GetBoolDefault("Bot.AutoGear.Enabled", true)
        || !sConfigMgr->GetBoolDefault("Bot.AutoGear.RoleSets", true))
        return 0;

    // Specializations do not exist below level 10: there is no role spec to
    // resolve and nothing to wear.
    if (bot->GetLevel() < BotRotationMgr::BASELINE_MAX_LEVEL)
        return 0;

    // The seat the pass is for, as a word for the log lines; a bot provisioned
    // for its own spec has no seat to name.
    std::string const reason = lfgRole ? lfg::GetRolesString(lfgRole) : std::string("own_spec");

    // The pass's one `Items.gear.role_set` row, and one `Items.gear.role_piece` row per generated piece that
    // did not end up worn (or a worn piece kept over a generated one).
    uint32 belowBandPicks = 0;
    auto emitSet = [&](char const* result, bool shieldTank, uint32 picked, uint32 scanned, uint32 scored, uint32 carried,
        uint32 scaledUp, uint32 levelScaling, uint32 wornBetter, uint32 conjured, uint32 equipped, uint32 dropped)
    {
        BotEvent("Items", "gear", "role_set").Bot(bot).Str("role", reason).UInt("spec", specId).Bool("shield_tank", shieldTank)
            .Str("result", result).UInt("picks", picked).UInt("scanned", scanned).UInt("scored", scored)
            .UInt("carried", carried).UInt("scaled_up", scaledUp).UInt("level_scaling", levelScaling)
            .UInt("worn_better", wornBetter).UInt("conjured", conjured).UInt("equipped", equipped).UInt("dropped", dropped)
            .UInt("below_band", belowBandPicks).Emit();
    };
    auto emitPiece = [&](uint32 item, uint8 slot, char const* outcome, BotGearVerdict const* verdict, std::string_view why)
    {
        BotEvent("Items", "gear", "role_piece").Bot(bot).Str("role", reason).UInt("item", item).UInt("slot", slot)
            .Str("outcome", outcome).Bool("usable", verdict && verdict->Usable).Bool("upgrade", verdict && verdict->Upgrade)
            .UInt("best_slot", verdict ? verdict->BestSlot : 0xFF).Real("score", verdict ? verdict->Score : 0.0f)
            .Real("worn_score", verdict ? verdict->EquippedScore : 0.0f).Str("reason", why).Emit();
    };

    auto rulesetItr = _rulesets.find(specId);
    if (rulesetItr == _rulesets.end())
    {
        emitSet("no_ruleset", false, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        return 0;
    }

    BotGearRuleset const& ruleset = rulesetItr->second;
    uint8 const level = uint8(bot->GetLevel());

    // (g) TANK GOTCHA: a spec that carries a shield must wield a one-hander. A
    // two-hander locks the off hand, the shield never goes on, and the whole
    // protection kit (Shield Slam, block) is dead. Applied to the main-hand pick
    // *and* to what is already worn, below.
    bool const needsShield = ruleset.ItemTypeLimits.find("SHIELD") != ruleset.ItemTypeLimits.end();

    uint32 const minQuality = uint32(sConfigMgr->GetIntDefault("Bot.AutoGear.MinQuality", 1));
    uint32 const maxQuality = uint32(sConfigMgr->GetIntDefault("Bot.AutoGear.RoleSets.MaxQuality", ITEM_QUALITY_UNCOMMON));
    ItemContext const dropContext = dropParams ? dropParams->Context : ItemContext::NONE;
    uint32 const window = uint32(std::max(1, sConfigMgr->GetIntDefault("Bot.AutoGear.RoleSets.LevelWindow", 6)));

    // (b) the candidate pool. One walk over the item store, filtered to the
    // types this role's ruleset can wear and the bot's own level band, scored
    // with the existing ScoreItem; the best score per slot wins, ties by level
    // and then entry, so the set is deterministic (two warriors of the same class
    // and level get the same set - no dice, unlike the reference's random pool).
    // Rings and trinkets fill two slots each: the two best distinct pieces: the best goes
    // under FINGER1 / TRINKET1, the second under FINGER2 / TRINKET2.
    struct Pick
    {
        uint32 Entry = 0;
        uint32 RequiredLevel = 0;
        uint32 Quality = 0;
        uint32 ItemLevel = 0;
        float Score = 0.0f;
        uint32 Band = 0;
        uint32 LimitCategory = 0;
        std::vector<int32> BonusListIDs;
    };
    std::map<uint8, Pick> picks;

    // The level band: the item must be wearable now, and within the window below
    // the bot's level, so the set is level-appropriate instead of a level-1 item
    // that happens to size up. A slot the band offers nothing for (no agility
    // two-hander between 17 and 22 for a Guardian, no trinket without a
    // profession) takes the best piece of the nearest lower band instead
    // (band n holds required levels (level - (n+1) * window, level - n * window]).
    // A special-mode piece is never in any band.
    //
    // A drop context replaces the band and the quality ceiling: its pool is every item whose bonus tree
    // gives it an upgrade-track list (`ITEM_BONUS_ITEM_BONUS_LIST_GROUP`) for that context, which is the
    // season's loot at the context's track rank, with its required level and quality set by those lists.
    auto qualifies = [&](ItemTemplate const* proto)
    {
        int32 const requiredLevel = proto->GetBaseRequiredLevel();
        if (dropParams)
            return requiredLevel <= int32(level) && !HasSpecialTuning(proto);

        if (requiredLevel <= 0 || requiredLevel > int32(level))
            return false;

        uint32 const quality = proto->GetQuality();
        return quality >= minQuality && quality <= maxQuality && !HasSpecialTuning(proto);
    };

    uint32 scanned = 0;
    uint32 scored = 0;
    uint32 carried = 0;
    uint32 scaledUp = 0;
    uint32 levelScaling = 0;
    uint32 belowBand = 0;

    struct Candidate
    {
        ItemTemplate const* Proto;
        uint32 Band;
        bool Carried;
        std::vector<int32> BonusListIDs;
    };
    std::map<uint8, std::vector<Candidate>> pool;

    for (auto const& storeEntry : sObjectMgr->GetItemTemplateStore())
    {
        ItemTemplate const* proto = &storeEntry.second;
        if (!qualifies(proto))
            continue;

        int32 const requiredLevel = proto->GetBaseRequiredLevel();
        uint32 const band = dropParams ? 0 : uint32(int32(level) - requiredLevel) / window;

        // Class restriction (a warrior-only plate piece for a warrior) and the
        // profession-gated items (an item with a skill requirement is not loot).
        int32 const allowableClass = proto->GetAllowableClass();
        if (allowableClass >= 0 && !(allowableClass & (1 << (bot->GetClass() - 1))))
            continue;
        if (proto->GetRequiredSkill() || proto->GetRequiredSpell() || proto->GetRequiredReputationFaction())
            continue;

        if (band == 0)
            ++scanned;

        // The type has to be the role's business: the Zygor key of the item must
        // be one this role spec's ruleset lists (and not expired), or one every
        // spec wears (neck, ring, trinket, cloak); a weapon or off hand carries
        // the spec's main stat.
        if (!IsRoleLegal(proto, specId, level))
            continue;

        // The core's own usability check, which `Evaluate` applies before the swap:
        // a race-locked piece (a Haranir-only weapon for a human) would be conjured
        // only to be refused at equip time.
        if (bot->CanUseItem(proto) != EQUIP_ERR_OK)
            continue;

        // A one-hander is bucketed by the hand the spec wears it in (`GetCandidateSlots`), so a
        // subtlety rogue's daggers compete for the main hand and its axe/mace/sword/fist for the
        // off hand (an outlaw rogue's and an enhancement shaman's daggers for the off hand); every
        // other inventory type keeps its own slot.
        uint8 slot = SlotForInventoryType(proto->GetInventoryType());
        if (proto->GetInventoryType() == INVTYPE_WEAPON)
            slot = GetCandidateSlots(proto, bot, specId, true)[0];
        if (slot == NO_SLOT || slot == NULL_SLOT)
            continue;

        // A weapon the spec also wields in its off hand (dual wield, Titan's Grip) competes for the off hand
        // as well; asked for the off hand alone, it competes for that hand only.
        bool alsoOffHand = false;
        if (slot == EQUIPMENT_SLOT_MAINHAND && !needsShield
            && (proto->GetInventoryType() == INVTYPE_WEAPON || proto->GetInventoryType() == INVTYPE_2HWEAPON)
            && GetCandidateSlots(proto, bot, specId, true)[1] == EQUIPMENT_SLOT_OFFHAND)
        {
            bool const wantsMain = slots.empty()
                || std::find(slots.begin(), slots.end(), uint8(EQUIPMENT_SLOT_MAINHAND)) != slots.end();
            bool const wantsOff = slots.empty()
                || std::find(slots.begin(), slots.end(), uint8(EQUIPMENT_SLOT_OFFHAND)) != slots.end();
            if (!wantsMain && wantsOff)
                slot = EQUIPMENT_SLOT_OFFHAND;
            else
                alsoOffHand = wantsOff;
        }

        // (g) the main hand of a shield spec is a one-hander.
        if (needsShield && slot == EQUIPMENT_SLOT_MAINHAND && proto->GetInventoryType() == INVTYPE_2HWEAPON)
            continue;

        // A conjured weapon or off hand carries the spec's main stat, and no
        // conjured piece carries only another one.
        if (IsHandPiece(proto) && !CarriesSpecMainStat(proto, specId))
            continue;
        if (MainStatRefused(proto, specId))
            continue;

        // (g) ... and its off hand is a shield: an off-hand *weapon* there would
        // take the slot and still leave the spec's own kit (Shield Slam, block)
        // dead, which is the whole reason a shield set is provisioned at all.
        if (needsShield && slot == EQUIPMENT_SLOT_OFFHAND && GetTypeKey(proto) != "SHIELD")
            continue;

        // A bot provisioned for its own spec and for the specific weapon slots it
        // cannot fill conjures nothing else: the rest of its
        // set is loot's business. The question is asked of the *equip* mapping
        // (`GetCandidateSlots`), not of the pick's own bucket, because the two
        // disagree by design for a modern ranged weapon (the bucket is the old
        // ranged slot, its real home is the main hand).
        if (!slots.empty())
        {
            std::array<uint8, 2> const candidates = GetCandidateSlots(proto, bot, specId);
            if (std::find_first_of(candidates.begin(), candidates.end(), slots.begin(), slots.end()) == candidates.end())
                continue;
        }

        // A drop context's candidate carries the lists that drop generates: an upgrade-track list is
        // the proof the item drops in that context this season. A PvP item (its lists set a PvP item
        // level, `ITEM_BONUS_PVP_ITEM_LEVEL_BASE`, as every Gladiator's and Aspirant's piece does) is
        // not dungeon or raid loot.
        std::vector<int32> bonusListIDs;
        if (dropParams)
        {
            bonusListIDs = ItemBonusMgr::GetBonusListsForItem(proto->GetId(), *dropParams);
            if (!BonusListsCarry(bonusListIDs, ITEM_BONUS_ITEM_BONUS_LIST_GROUP))
                continue;
            if (BonusListsCarry(bonusListIDs, ITEM_BONUS_PVP_ITEM_LEVEL_BASE)
                || BonusListsCarry(bonusListIDs, ITEM_BONUS_PVP_ITEM_LEVEL_INCREMENT))
                continue;
        }

        // A piece the bot already carries is never conjured: the pass is
        // idempotent, and a re-provision cannot litter the bags. It still fills
        // its band, so a carried piece is not answered with a lower-band one.
        bool const isCarried = bot->GetItemCount(proto->GetId(), true) != 0;
        if (isCarried && band == 0)
            ++carried;

        if (alsoOffHand)
            pool[EQUIPMENT_SLOT_OFFHAND].push_back(Candidate{ proto, band, isCarried, bonusListIDs });
        pool[slot].push_back(Candidate{ proto, band, isCarried, std::move(bonusListIDs) });
    }

    // Score the pool one band at a time per slot, starting with the bot's own
    // band, until the slot has its piece (two for rings and trinkets): a lower
    // band is only probed for a slot the higher ones left empty.
    for (auto& [slot, cands] : pool)
    {
        std::stable_sort(cands.begin(), cands.end(),
            [](Candidate const& a, Candidate const& b) { return a.Band < b.Band; });

        bool const paired = slot == EQUIPMENT_SLOT_FINGER1 || slot == EQUIPMENT_SLOT_TRINKET1;
        uint32 const need = paired ? 2 : 1;
        std::vector<Pick> found;
        uint32 filled = 0;

        for (size_t i = 0; i < cands.size() && filled < need; )
        {
            uint32 const band = cands[i].Band;
            for (; i < cands.size() && cands[i].Band == band; ++i)
            {
                Candidate const& cand = cands[i];
                if (cand.Carried && !dropParams)
                {
                    // The worn main hand's only copy does not fill the off hand.
                    Item* wornMain = slot == EQUIPMENT_SLOT_OFFHAND ? bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND) : nullptr;
                    if (!wornMain || wornMain->GetEntry() != cand.Proto->GetId() || bot->GetItemCount(cand.Proto->GetId(), true) > 1)
                        ++filled;
                    continue;
                }

                ItemTemplate const* proto = cand.Proto;

                // The off hand takes another weapon than the main hand's pick.
                if (slot == EQUIPMENT_SLOT_OFFHAND)
                    if (auto mainItr = picks.find(EQUIPMENT_SLOT_MAINHAND); mainItr != picks.end() && mainItr->second.Entry == proto->GetId())
                        continue;

                // Score it exactly as the stored item will score: the same bonus lists (the
                // default ones, or the drop context's) and the same fixed level
                // `Player::StoreNewItem` applies.
                std::unique_ptr<Item> const candidate = dropParams
                    ? MakeDropProbe(proto->GetId(), dropContext, cand.BonusListIDs, bot)
                    : MakeScoreProbe(proto->GetId(), ItemContext::NONE, bot, true);
                if (!candidate)
                    continue;

                candidate->SetFixedLevel(bot);
                uint32 const itemLevel = candidate->GetItemLevel(bot);

                // A drop context's carried copy fills the slot only at the drop's level or above: the same
                // entry from a lower track (a Mythic 0 piece under a keystone's) is not the drop.
                if (cand.Carried)
                {
                    uint32 carriedLevel = 0;
                    bot->ForEachItem(ItemSearchLocation::Default, [&](Item* held)
                    {
                        if (held->GetEntry() == proto->GetId())
                            carriedLevel = std::max(carriedLevel, held->GetItemLevel(bot));
                        return ItemSearchCallbackResult::Continue;
                    });
                    if (carriedLevel >= itemLevel)
                    {
                        ++filled;
                        continue;
                    }
                }

                float const score = ScoreItem(candidate.get(), bot, specId);

                // Only a fixed-level piece is conjured. One whose stored level follows the
                // player's (the same two branches as `Item::GetItemLevel`: a player-level
                // curve, or a scaling config read at the player's level) grows with the bot
                // like an heirloom, so loot never replaces it - a Dragonflight quest reward
                // stored at ilvl = level up to 80.
                BonusData const* bonus = candidate->GetBonus();
                bool const followsLevel = bonus->ItemLevelOffsetCurveId ? bonus->ScalingConfigUsesPlayerLevel
                                                                        : bonus->PlayerLevelToItemLevelCurveId != 0;

                if (followsLevel)
                {
                    ++levelScaling;
                    continue;
                }

                // The band is chosen by the template's level; a piece the core stores at a
                // higher one (a scaling curve, a bonus list) would out-gear it. A drop
                // context's level is its bonus lists' by design.
                if (!dropParams && itemLevel > proto->GetBaseItemLevel())
                {
                    ++scaledUp;
                    continue;
                }

                // A piece with no stat the spec weights (a trinket whose whole value is
                // its use effect) scores 0 and is not conjured.
                if (score <= 0.0f)
                    continue;

                // The drop's required level comes from its lists, not the template.
                if (dropParams && candidate->GetRequiredLevel() > int32(level))
                    continue;

                ++scored;
                ++filled;
                found.push_back(Pick{ proto->GetId(), uint32(proto->GetBaseRequiredLevel()), proto->GetQuality(), itemLevel,
                    score, band, proto->GetItemLimitCategory(), cand.BonusListIDs });
            }
        }

        // A drop context ranks by the level its lists give first: the pool is the context's
        // track rank, and a piece left at a lower one is not the drop the context names.
        std::sort(found.begin(), found.end(), [&](Pick const& a, Pick const& b)
        {
            if (a.Band != b.Band)
                return a.Band < b.Band;
            if (dropParams && a.ItemLevel != b.ItemLevel)
                return a.ItemLevel > b.ItemLevel;
            if (a.Score != b.Score)
                return a.Score > b.Score;
            if (a.RequiredLevel != b.RequiredLevel)
                return a.RequiredLevel > b.RequiredLevel;
            return a.Entry < b.Entry;
        });

        if (found.empty())
            continue;

        picks[slot] = found[0];
        if (found[0].Band)
            ++belowBand;

        if (!paired)
            continue;

        // The second ring / trinket: the best other entry that the first does not
        // lock out (a shared limit category is unique-equipped between them).
        for (size_t j = 1; j < found.size(); ++j)
        {
            if (found[j].Entry == found[0].Entry
                || (found[0].LimitCategory && found[j].LimitCategory == found[0].LimitCategory))
                continue;

            picks[slot == EQUIPMENT_SLOT_FINGER1 ? uint8(EQUIPMENT_SLOT_FINGER2) : uint8(EQUIPMENT_SLOT_TRINKET2)] = found[j];
            if (found[j].Band)
                ++belowBand;
            break;
        }
    }
    belowBandPicks = belowBand;

    // (e) real loot > generated: a generated piece never pushes out a worn piece of a
    // higher item level. A piece of an equal level may come off only when the seat actually
    // scores the generated one higher, which the swap itself enforces (it requires a strictly
    // better score for this spec), so quest and loot gear is never churned for nothing.
    for (auto pickItr = picks.begin(); pickItr != picks.end(); )
    {
        Item* worn = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, pickItr->first);
        if (!worn)
        {
            ++pickItr;
            continue;
        }

        // Only a piece the role could wear is protected. A worn piece of
        // another single main stat (the intellect plate a heal spec left behind) or
        // a type the spec does not list is not "real loot" for this role, whatever
        // its level: the swap takes the pick.
        ItemTemplate const* wornProto = worn->GetTemplate();
        uint32 const wornLevel = worn->GetItemLevel(bot);
        bool const wornFits = pickItr->first != EQUIPMENT_SLOT_MAINHAND || !wornProto
            || FitsWeaponSlot(wornProto, bot, specId, EQUIPMENT_SLOT_MAINHAND);
        if (wornProto && wornLevel >= pickItr->second.ItemLevel && IsRoleLegal(wornProto, specId, level)
            && !MainStatRefused(wornProto, specId) && wornFits)
        {
            emitPiece(worn->GetEntry(), pickItr->first, "worn_kept", nullptr,
                Trinity::StringFormat("worn item level {} is at least the generated item {}'s {}", wornLevel,
                    pickItr->second.Entry, pickItr->second.ItemLevel));
            pickItr = picks.erase(pickItr);
            continue;
        }

        ++pickItr;
    }

    // The worn two-hander has to go before the shield can: with it in the hands
    // the off hand is locked. Only when a one-hander is actually in the pool, so
    // a shield spec with no one-hander available does not end up empty-handed.
    if (needsShield && picks.find(EQUIPMENT_SLOT_MAINHAND) != picks.end())
    {
        Item* mainhand = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
        if (mainhand && !IsRoleLegal(mainhand->GetTemplate(), specId, level))
        {
            ItemPosCountVec dest;
            if (bot->CanUnequipItem(EQUIPMENT_SLOT_MAINHAND, true) == EQUIP_ERR_OK
                && bot->CanStoreItem(NULL_BAG, NULL_SLOT, dest, mainhand, true) == EQUIP_ERR_OK)
            {
                uint32 const entry = mainhand->GetEntry();
                bot->RemoveItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, false);
                bot->StoreItem(dest, mainhand, true);
                emitPiece(entry, EQUIPMENT_SLOT_MAINHAND, "to_bags", nullptr, "two_hander_locks_shield");
            }
        }
    }

    // A slot whose worn piece already scores at least the pick is skipped: the
    // swap would refuse the pick and it would be conjured only to be destroyed.
    // The question is the swap's own (`Evaluate` on the pick as it would be
    // stored), so the slot it weighs is the one the swap would take - the weaker
    // ring, a ranged weapon's main hand - and the two-hander moved to the bags
    // above leaves the shield spec's main hand open. It is asked again right
    // before each piece is stored, because an earlier piece of the same pass (a
    // two-hander) can close a slot (the off hand) that was open when the set
    // was picked.
    uint32 wornBetter = 0;
    auto swapWouldTake = [&](uint8 slot, Pick const& pick)
    {
        std::unique_ptr<Item> const probe = dropParams
            ? MakeDropProbe(pick.Entry, dropContext, pick.BonusListIDs, bot)
            : MakeScoreProbe(pick.Entry, ItemContext::NONE, bot, true);
        if (probe)
            probe->SetFixedLevel(bot);

        BotGearVerdict const verdict = Evaluate(probe.get(), bot, specId);
        if (verdict.Usable && verdict.Upgrade)
            return true;

        emitPiece(pick.Entry, slot, "skipped", &verdict, verdict.Reason);
        ++wornBetter;
        return false;
    };

    // A two-hander the bot cannot hold beside an off hand (the main-hand pick, or the worn one when the
    // pass keeps it) leaves no off hand to fill.
    if (auto offItr = picks.find(EQUIPMENT_SLOT_OFFHAND); offItr != picks.end() && !bot->CanTitanGrip())
    {
        ItemTemplate const* mainProto = nullptr;
        if (auto mainItr = picks.find(EQUIPMENT_SLOT_MAINHAND); mainItr != picks.end())
            mainProto = sObjectMgr->GetItemTemplate(mainItr->second.Entry);
        else if (Item* wornMain = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND))
            mainProto = wornMain->GetTemplate();

        if (mainProto && mainProto->GetInventoryType() == INVTYPE_2HWEAPON)
        {
            emitPiece(offItr->second.Entry, EQUIPMENT_SLOT_OFFHAND, "skipped", nullptr,
                Trinity::StringFormat("the main hand takes the two-hander {}", mainProto->GetId()));
            ++wornBetter;
            picks.erase(offItr);
        }
    }

    for (auto pickItr = picks.begin(); pickItr != picks.end(); )
    {
        if (!swapWouldTake(pickItr->first, pickItr->second))
            pickItr = picks.erase(pickItr);
        else
            ++pickItr;
    }

    if (picks.empty())
    {
        emitSet("nothing", needsShield, 0, scanned, scored, carried, scaledUp, levelScaling, wornBetter, 0, 0, 0);
        return 0;
    }

    // A drop context (the GM command) replaces the worn piece in place: the worn piece in the slot the swap
    // would take is destroyed and the generated one is created straight into that slot, with the drop's
    // context and bonus lists, as `Player::StoreNewItem` would make it. No displaced piece reaches the
    // bags, so a full backpack does not stop the pass, and a unique-equipped pick replaces its own
    // lower-track twin instead of meeting it in the other slot.
    auto replaceInPlace = [&](uint8 pickSlot, Pick const& pick) -> bool
    {
        std::unique_ptr<Item> const probe = MakeDropProbe(pick.Entry, dropContext, pick.BonusListIDs, bot);
        if (!probe)
            return false;
        probe->SetFixedLevel(bot);

        BotGearVerdict const verdict = Evaluate(probe.get(), bot, specId);
        uint8 const slot = verdict.BestSlot;

        // (g) a shield spec's off hand is its shield: the hand plan of a bot that can dual wield may
        // offer the off hand to a one-hander, which would destroy the shield.
        if (needsShield && slot == EQUIPMENT_SLOT_OFFHAND && GetTypeKey(probe->GetTemplate()) != "SHIELD")
        {
            emitPiece(pick.Entry, pickSlot, "skipped", &verdict, "a shield spec's off hand is its shield");
            return false;
        }

        uint16 dest = 0;
        InventoryResult const canEquip = slot < EQUIPMENT_SLOT_END
            ? bot->CanEquipItem(slot, dest, probe.get(), true) : EQUIP_ERR_NOT_EQUIPPABLE;
        if (canEquip != EQUIP_ERR_OK)
        {
            emitPiece(pick.Entry, pickSlot, "cannot_equip", &verdict, Trinity::StringFormat("equip result {}", uint32(canEquip)));
            return false;
        }

        // A two-hander the bot cannot hold beside an off hand takes the off hand with it.
        bool const clearsOffHand = slot == EQUIPMENT_SLOT_MAINHAND
            && probe->GetTemplate()->GetInventoryType() == INVTYPE_2HWEAPON && !bot->CanTitanGrip(probe.get());
        Item* worn = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        Item* wornOff = clearsOffHand ? bot->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND) : nullptr;
        for (Item* old : { worn, wornOff })
        {
            if (!old)
                continue;
            if (InventoryResult const unequip = bot->CanUnequipItem(old->GetPos(), true); unequip != EQUIP_ERR_OK)
            {
                emitPiece(pick.Entry, pickSlot, "slot_locked", &verdict, Trinity::StringFormat("unequip result {}", uint32(unequip)));
                return false;
            }
        }

        Item* item = Item::CreateItem(pick.Entry, 1, dropContext, bot, pick.BonusListIDs.empty());
        if (!item)
            return false;
        if (!pick.BonusListIDs.empty())
            item->SetBonuses(pick.BonusListIDs);
        item->SetFixedLevel(bot);
        item->SetItemFlag(ITEM_FIELD_FLAG_NEW_ITEM);
        item->SetCreatePlayedTime(bot->GetTotalPlayedTime());

        uint32 const replacedEntry = worn ? worn->GetEntry() : 0;
        uint32 const replacedLevel = worn ? worn->GetItemLevel(bot) : 0;
        if (worn)
            bot->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
        if (wornOff)
            bot->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, true);

        item = bot->EquipItem(dest, item, true);
        bot->AutoUnequipOffhandIfNeed();
        bot->ItemAddedQuestCheck(pick.Entry, 1);
        bot->UpdateCriteria(CriteriaType::ObtainAnyItem, pick.Entry, 1);
        bot->UpdateCriteria(CriteriaType::AcquireItem, pick.Entry, 1);
        bot->GetSession()->GetCollectionMgr()->OnItemAdded(item);

        BotEvent("Items", "gear", "equipped").Bot(bot).UInt("item", pick.Entry).Str("type_key", verdict.TypeKey)
            .UInt("slot", slot).Real("score", verdict.Score).Real("replaced_score", verdict.EquippedScore)
            .UInt("replaced_item", replacedEntry).UInt("replaced_ilvl", replacedLevel).UInt("ilvl", pick.ItemLevel)
            .Bool("in_place", true).UInt("spec", specId).Emit();
        return true;
    };

    // (f) the effect happens. Without a drop context each piece appears in the bags and the existing swap
    // (`TryEquipUpgrades`) takes it from there - one equip path, one place the
    // replace sequence lives. The swap runs *per piece*, not once at the end: the
    // bag slot a piece lands in is free again the moment it goes on, so a bot
    // down to its last free slot is still given every piece it needs (the live
    // case: one free slot in a 6-slot sack, a 16/16 backpack - a one-hander *and*
    // a shield). A piece the swap displaces into the bags is destroyed, as the
    // in-place replace destroys the worn piece, so the pass leaves no silt that fills the bags.
    uint32 stored = 0;
    uint32 equipped = 0;
    uint32 dropped = 0;
    for (auto const& pick : picks)
    {
        if (!swapWouldTake(pick.first, pick.second))
            continue;

        if (dropParams)
        {
            if (replaceInPlace(pick.first, pick.second))
            {
                ++stored;
                ++equipped;
            }
            continue;
        }

        ItemPosCountVec dest;
        if (bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, pick.second.Entry, 1) != EQUIP_ERR_OK)
        {
            emitPiece(pick.second.Entry, pick.first, "no_bag_room", nullptr, "");
            continue;
        }

        ObjectGuid itemGuid;
        Item* newItem = dropParams
            ? bot->StoreNewItem(dest, pick.second.Entry, true, {}, GuidSet(), dropContext,
                pick.second.BonusListIDs.empty() ? nullptr : &pick.second.BonusListIDs)
            : bot->StoreNewItem(dest, pick.second.Entry, true);
        if (newItem)
            itemGuid = newItem->GetGUID();
        if (itemGuid.IsEmpty())
            continue;

        ++stored;
        std::array<ObjectGuid, EQUIPMENT_SLOT_END> wornBefore = {};
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
            if (Item* worn = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                wornBefore[slot] = worn->GetGUID();

        equipped += TryEquipUpgrades(bot, specId);

        for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
        {
            if (wornBefore[slot].IsEmpty())
                continue;
            Item* displaced = bot->GetItemByGuid(wornBefore[slot]);
            if (!displaced || displaced->IsEquipped())
                continue;
            emitPiece(displaced->GetEntry(), slot, "replaced_destroyed", nullptr,
                Trinity::StringFormat("ilvl {} replaced by {}", displaced->GetItemLevel(bot), pick.second.Entry));
            bot->DestroyItem(displaced->GetBagSlot(), displaced->GetSlot(), true);
        }

        // The swap's surplus sweep may have destroyed the piece (a new item is
        // freed at once), so it is looked up again by GUID, never held across it.
        Item* item = bot->GetItemByGuid(itemGuid);
        if (!item)
        {
            emitPiece(pick.second.Entry, pick.first, "swept", nullptr, "");
            ++dropped;
            continue;
        }

        // Still in a bag after its swap: it was never looted, so leaving it there
        // would be silt.
        if (item->GetBagSlot() == INVENTORY_SLOT_BAG_0 && item->GetSlot() < EQUIPMENT_SLOT_END)
            continue; // worn

        BotGearVerdict const verdict = Evaluate(item, bot, specId);
        emitPiece(pick.second.Entry, pick.first, "not_worn", &verdict, verdict.Reason);
        bot->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
        ++dropped;
    }

    emitSet("provisioned", needsShield, uint32(picks.size()), scanned, scored, carried, scaledUp, levelScaling, wornBetter,
        stored, equipped, dropped);

    return equipped;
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
    {
        // The verdict alone is not the sell decision any more: the role-aware
        // keep rule is why a shield in a Fury warrior's bags
        // survives the sweep. Say so where the operator looks.
        BotRoleGearKeep const roleKeep = KeepForRole(item, bot);
        std::string const roleNote = roleKeep.Role
            ? Trinity::StringFormat(" [kept for {}: {} gear, score {:.2f}]",
                lfg::GetRolesString(roleKeep.Role), BotRotationMgr::GetSpecName(roleKeep.SpecId), roleKeep.Score)
            : std::string(" [surplus]");

        return Trinity::StringFormat("item {} ({}) spec {}: not usable - {}{}", item->GetEntry(), name,
            verdict.ScoreSpec, verdict.Reason, roleNote);
    }

    return Trinity::StringFormat("item {} ({}) type {} spec {}: score {:.2f}, slot {} (equipped {:.2f}), {}",
        item->GetEntry(), name, verdict.TypeKey, verdict.ScoreSpec, verdict.Score, uint32(verdict.BestSlot),
        verdict.EquippedScore, verdict.Upgrade ? "UPGRADE" : "not an upgrade");
}
