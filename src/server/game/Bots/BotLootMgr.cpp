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

#include "BotConfig.h"
#include "BotQuestMgr.h"
#include "BotLootMgr.h"
#include "BotConsumables.h"
#include "BotLfgMgr.h"
#include "BotGearMgr.h"
#include "BotVendorMgr.h"
#include "BotEventLog.h"
#include "Creature.h"
#include "GameObject.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "LFG.h"
#include "Log.h"
#include "Loot.h"
#include "LootPackets.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SpellInfo.h"
#include "SpellPackets.h"
#include "StringFormat.h"
#include "World.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <map>
#include <mutex>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace
{
    // Same range the client's loot handler uses (AELootCreatureCheck).
    constexpr float BOT_LOOT_RANGE = 30.0f;
}

BotLootMgr* BotLootMgr::instance()
{
    static BotLootMgr instance;
    return &instance;
}

bool BotLootMgr::LootCreature(Player* bot, Creature* creature)
{
    if (!bot || !creature || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    if (!sBotConfig->Loot.Enabled)
        return false;

    bool lootedAnything = false;
    OpenAndStoreCorpse(bot, creature, lootedAnything);

    // Fresh loot may be an upgrade: the autogear pass runs right away instead of
    // waiting for the next throttled scan (it is also what the level / login
    // catch-all would do a few seconds later).
    if (lootedAnything)
        sBotGearMgr->TryEquipUpgrades(bot);

    return lootedAnything;
}

bool BotLootMgr::OpenAndStoreCorpse(Player* bot, Creature* creature, bool& lootedAnything)
{
    // Reuse the exact checks a client's CMSG_LOOT goes through (AELootCreatureCheck).
    if (!creature || creature->IsAlive())
        return false;

    if (!bot->IsWithinDist(creature, BOT_LOOT_RANGE))
        return false;

    if (!bot->isAllowedToLoot(creature))
        return false;

    Loot* loot = creature->GetLootForPlayer(bot);
    if (!loot || loot->isLooted())
        return false;

    // Opens the loot view: registers it in the bot's AELootView and sets the
    // looting state. The outgoing packet is dropped by the bot session.
    bot->SendLoot(*loot);

    if (StoreLootView(bot, *loot))
        lootedAnything = true;

    bot->GetSession()->DoLootRelease(loot);
    return true;
}

bool BotLootMgr::LootCreatures(Player* bot, std::vector<Creature*> const& corpses, std::vector<Creature*>& opened)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;

    if (!sBotConfig->Loot.Enabled)
        return false;

    // The core's area loot opens the clicked corpse and up to 49 more; with it off, one.
    size_t const cap = sWorld->getBoolConfig(CONFIG_ENABLE_AE_LOOT) ? 50 : 1;
    bool lootedAnything = false;
    for (Creature* creature : corpses)
    {
        if (opened.size() >= cap)
            break;
        if (OpenAndStoreCorpse(bot, creature, lootedAnything))
            opened.push_back(creature);
    }

    // One autogear pass for the whole set.
    if (lootedAnything)
        sBotGearMgr->TryEquipUpgrades(bot);

    return lootedAnything;
}

bool BotLootMgr::HoldsNeededQuestItem(Player* bot, Creature* creature, uint32 wantedItemId)
{
    if (!bot || !creature || creature->IsAlive())
        return false;

    Loot* loot = creature->GetLootForPlayer(bot);
    if (!loot || loot->isLooted())
        return false;

    for (LootItem const& item : loot->items)
    {
        if (item.is_looted || item.type != LootItemType::Item || !item.HasAllowedLooter(bot->GetGUID()))
            continue;
        if ((item.needs_quest || item.itemid == wantedItemId) && bot->HasQuestForItem(item.itemid))
            return true;
    }
    return false;
}

bool BotLootMgr::LootGameObject(Player* bot, GameObject* go, std::string* why)
{
    auto refuse = [why](std::string reason)
    {
        if (why)
            *why = std::move(reason);
        return false;
    };
    if (!bot || !go || !bot->IsInWorld() || !bot->IsAlive())
        return refuse("not_in_world");

    if (!sBotConfig->Loot.Enabled)
        return refuse("loot_disabled");

    // The gate a client's CMSG_GAMEOBJ_USE goes through: same map, same phase
    // and inside the gameobject's own interaction distance.
    if (!bot->GetGameObjectIfCanInteractWith(go->GetGUID()))
        return refuse(Trinity::StringFormat("out_of_interact_range {:.1f} yd", bot->GetDistance(go)));

    if (!ChestOpenableBy(bot, go))
        return refuse(Trinity::StringFormat("not_openable loot_state {}", uint32(go->getLootState())));

    // The client's click. For a chest / fishing hole / gathering node this is
    // what generates the loot (`chest.chestLoot`, `chest.chestPersonalLoot`,
    // `chest.chestPushLoot`), runs the gameobject's script, and credits what the
    // core credits on use - a goober credits its own GAMEOBJECT objective here.
    // It also opens the loot view (SendLoot is the last thing it does), so the
    // view is *not* opened again below.
    go->Use(bot);
    BotReportGameObjectUse(bot, go);

    Loot* loot = go->GetLootForPlayer(bot);
    if (!loot)
        return refuse("no_loot");
    if (loot->isLooted())
    {
        // Nothing to take, but the use opened the view: it is closed as a client closes an empty loot window.
        std::string reason = Trinity::StringFormat("loot_looted items {}", uint32(loot->items.size()));
        bot->GetSession()->DoLootRelease(loot);
        return refuse(std::move(reason));
    }

    bool const lootedAnything = StoreLootView(bot, *loot);
    if (!lootedAnything && why)
    {
        *why = Trinity::StringFormat("stored_nothing items {}:", uint32(loot->items.size()));
        for (LootItem const& item : loot->items)
            *why += Trinity::StringFormat(" {}x{}{}{}", item.itemid, item.count, item.is_looted ? " looted" : "",
                item.HasAllowedLooter(bot->GetGUID()) ? "" : " not_allowed");
    }

    bot->GetSession()->DoLootRelease(loot);

    if (lootedAnything)
        sBotGearMgr->TryEquipUpgrades(bot);

    return lootedAnything;
}

bool BotLootMgr::ChestOpenableBy(Player const* bot, GameObject const* go)
{
    if (!bot || !go || go->GetGoType() != GAMEOBJECT_TYPE_CHEST)
        return true;
    if (go->getLootState() == GO_NOT_READY)
        return false;
    return !go->HasConditionalInteraction() || go->CanActivateForPlayer(bot);
}

bool BotLootMgr::OpenGameObject(Player* bot, GameObject* go, std::string& outcome)
{
    if (!bot || !go || !bot->IsInWorld() || !bot->IsAlive())
    {
        outcome = "the bot is not in the world or not alive";
        return false;
    }

    // The gate both client messages go through.
    if (!bot->GetGameObjectIfCanInteractWith(go->GetGUID()))
    {
        outcome = Trinity::StringFormat("outside the interact range ({:.1f} yd, go state {})", bot->GetDistance(go), uint32(go->GetGoState()));
        return false;
    }

    outcome = Trinity::StringFormat("go state {} lock {} loot state {}", uint32(go->GetGoState()), go->GetGOInfo()->GetLockId(), uint32(go->getLootState()));
    Loot* loot = go->GetLootForPlayer(bot);
    if (!loot)
    {
        if (SpellInfo const* spell = go->GetSpellForLock(bot))
        {
            SpellCastResult const result = bot->CastSpell(go, spell->Id, CastSpellExtraArgs());
            outcome += Trinity::StringFormat(", cast lock spell {} at it: result {}", spell->Id, uint32(result));
        }
        else
        {
            go->Use(bot);
            outcome += ", used it (no lock spell)";
        }
        BotReportGameObjectUse(bot, go);
        loot = go->GetLootForPlayer(bot);
    }

    if (!loot)
    {
        outcome += ", no loot view yet (a cast still running opens it when it lands)";
        return false;
    }

    outcome += Trinity::StringFormat(", loot {} holds {} item(s), gold {}:", loot->GetGUID().ToString(), uint32(loot->items.size()), loot->gold);
    for (LootItem const& item : loot->items)
        outcome += Trinity::StringFormat(" {}x{}{}", item.itemid, item.count, item.is_looted ? " (looted)" : "");

    bool const took = StoreLootView(bot, *loot);
    uint32 left = 0;
    for (LootItem const& item : loot->items)
        if (!item.is_looted)
            ++left;
    outcome += Trinity::StringFormat("; stored: took {} left {}", took ? 1 : 0, left);
    bot->GetSession()->DoLootRelease(loot);
    return took;
}

bool BotLootMgr::OpenContainerItem(Player* bot, Item* item)
{
    if (!item || !item->GetTemplate()->HasFlag(ITEM_FLAG_HAS_LOOT))
        return false;

    WorldPackets::Spells::OpenItem packet((WorldPacket(CMSG_OPEN_ITEM)));
    packet.Slot = item->GetBagSlot();
    packet.PackSlot = item->GetSlot();
    bot->GetSession()->HandleOpenItemOpcode(packet);

    Loot* loot = item->m_loot.get();
    if (!loot)
        return false;

    bool const took = StoreLootView(bot, *loot);
    bot->GetSession()->DoLootRelease(loot);
    return took;
}

bool BotLootMgr::StoreLootView(Player* bot, Loot& loot)
{
    bool lootedAnything = false;

    // Money first - it never needs inventory space. Going through the normal
    // handler keeps group money sharing and criteria intact.
    if (sBotConfig->Loot.Money && loot.gold)
    {
        WorldPackets::Loot::LootMoney packet((WorldPacket(CMSG_LOOT_MONEY)));
        bot->GetSession()->HandleLootMoneyOpcode(packet);
        lootedAnything = true;
    }

    uint32 const itemCount = uint32(loot.items.size());
    for (uint32 slot = 0; slot < itemCount; ++slot)
    {
        LootItem const* lootItem = loot.GetItemInSlot(slot);
        if (!lootItem || lootItem->is_looted)
            continue;

        if (!lootItem->HasAllowedLooter(bot->GetGUID()))
            continue;

        // Items under a group roll / master loot are not ours to take.
        if (lootItem->is_blocked)
            continue;

        // Make room for a normal item by selling surplus, then skip it if the
        // bags are still full (it stays in the container for a real player).
        if (lootItem->type == LootItemType::Item)
        {
            // An item the bot can neither sell, use nor quest with is not taken; it stays for a real player.
            if (sBotConfig->Loot.DiscardJunk)
                if (ItemTemplate const* lootProto = sObjectMgr->GetItemTemplate(lootItem->itemid))
                    if (IsBagJunk(bot, lootProto, nullptr))
                    {
                        BotEvent("Items", "loot", "left").Bot(bot).UInt("item", lootItem->itemid).UInt("count", lootItem->count)
                            .Str("reason", "junk").UInt("result", 0).Emit();
                        continue;
                    }

            ItemPosCountVec dest;
            InventoryResult msg = bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, lootItem->itemid, lootItem->count);
            if (msg != EQUIP_ERR_OK && DiscardJunk(bot, "bag_pressure"))
            {
                dest.clear();
                msg = bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, lootItem->itemid, lootItem->count);
            }
            if (msg != EQUIP_ERR_OK && sBotConfig->AutoSell.Enabled)
            {
                uint32 const sold = SellSurplus(bot, "bag_pressure");
                if (sold)
                {
                    dest.clear();
                    msg = bot->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, lootItem->itemid, lootItem->count);
                }
            }

            if (msg != EQUIP_ERR_OK)
            {
                // The line has to name the actual reason: "no room" for every result
                // would make a count limit - or an item the server does
                // not know - look exactly like full bags.
                char const* reason = "refused";
                if (msg == EQUIP_ERR_INV_FULL)
                    reason = "inv_full";
                else if (msg == EQUIP_ERR_ITEM_NOT_FOUND)
                    reason = "not_in_store";
                else if (msg == EQUIP_ERR_ITEM_MAX_COUNT
                    || msg == EQUIP_ERR_ITEM_MAX_LIMIT_CATEGORY_COUNT_EXCEEDED_IS)
                    reason = "max_count";

                BotEvent("Items", "loot", "left").Bot(bot).UInt("item", lootItem->itemid).UInt("count", lootItem->count)
                    .Str("reason", reason).UInt("result", uint32(msg)).Emit();
                continue;
            }
        }

        bot->StoreLootItem(loot.GetGUID(), uint8(slot), &loot);
        lootedAnything = true;
    }

    return lootedAnything;
}

namespace
{
    /// `Items.bags.kept` is written once per (bot, item guid) per login, and again only when the
    /// reason, role, spec or score changes. CollectSurplus runs on map threads (the sweep, the vendor check).
    struct KeptKey
    {
        std::string Why;
        uint32 Spec = 0;
        uint8 Role = 0;
        float Score = 0.0f;
        bool operator==(KeptKey const& o) const { return Why == o.Why && Spec == o.Spec && Role == o.Role && Score == o.Score; }
    };
    std::mutex KeptLock;
    std::unordered_map<ObjectGuid, std::map<ObjectGuid, KeptKey>> KeptWritten;

    void EmitKept(Player* bot, Item* item, ItemTemplate const* proto, char const* why, uint32 specId, uint8 role,
        float score, bool future)
    {
        KeptKey key{ why, specId, role, score };
        {
            std::lock_guard<std::mutex> guard(KeptLock);
            auto& perBot = KeptWritten[bot->GetGUID()];
            auto [itr, inserted] = perBot.try_emplace(item->GetGUID(), key);
            if (!inserted)
            {
                if (itr->second == key)
                    return;
                itr->second = key;
            }
        }
        BotEvent("Items", "bags", "kept").Bot(bot).UInt("item", proto->GetId()).UInt("item_guid", item->GetGUID().GetCounter())
            .Str("name", proto->GetName(sWorld->GetDefaultDbcLocale())).Str("why", why)
            .UInt("spec", specId).Str("role", role ? lfg::GetRolesString(role) : std::string())
            .Real("score", score).Bool("future", future).Emit();
    }
}

void BotLootMgr::StopBot(ObjectGuid guid)
{
    std::lock_guard<std::mutex> guard(KeptLock);
    KeptWritten.erase(guid);
}

std::size_t BotLootMgr::CountBotState(ObjectGuid guid, std::size_t& kept)
{
    kept = 0;
    std::lock_guard<std::mutex> guard(KeptLock);
    return KeptWritten.count(guid);
}

void BotLootMgr::CollectSurplus(Player* bot, std::vector<Item*>& candidates)
{
    // The gear advisor owns the "keep it" decision. The quality ceiling is only
    // the fallback for a bot the advisor cannot judge (no `bot_gear*` data, or no
    // ruleset for its class/spec): a bot must not vendor something it might be
    // able to wear just because the weights are missing.
    bool const advisor = sBotGearMgr->IsLoaded() && sBotGearMgr->GetGearSpec(bot) != 0;
    uint32 const maxQuality = sBotConfig->AutoSell.MaxQuality;

    // Collect first: DestroyItem mutates the inventory, so it cannot run while
    // ForEachItem walks it.
    bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
    {
        if (!item)
            return ItemSearchCallbackResult::Continue;

        ItemTemplate const* proto = item->GetTemplate();
        if (!proto)
            return ItemSearchCallbackResult::Continue;

        // Never sell a quest or key item - they are what the bags are *for* - nor a
        // protected item, an heirloom/token, or a container (its contents would go
        // with it). Worn equipment is not in this search location at all, and the
        // `IsBag` guard keeps an equipped bag from being destroyed behind its
        // contents.
        if (proto->GetClass() == ITEM_CLASS_QUEST || proto->GetClass() == ITEM_CLASS_KEY)
            return ItemSearchCallbackResult::Continue;
        if (proto->HasFlag(ITEM_FLAG_NO_USER_DESTROY))
            return ItemSearchCallbackResult::Continue;
        if (proto->GetQuality() >= ITEM_QUALITY_HEIRLOOM)
            return ItemSearchCallbackResult::Continue;
        if (item->IsBag() || item->IsNotEmptyBag())
            return ItemSearchCallbackResult::Continue;
        // The rotation's `use_item` consumables (food, drink, potions, healthstone) are what the bags are for.
        if (BotConsumables::Classify(proto))
            return ItemSearchCallbackResult::Continue;
        if (item->GetSellPrice(bot, true) == 0)
            return ItemSearchCallbackResult::Continue;
        // An item a quest in the log still uses (held 1/1 included) is not surplus.
        if (bot->GetQuestObjectiveForItem(proto->GetId(), /*onlyIncomplete*/ false) || bot->HasQuestForItem(proto->GetId()))
        {
            EmitKept(bot, item, proto, "quest_item", 0, 0, 0.0f, false);
            return ItemSearchCallbackResult::Continue;
        }

        if (advisor)
        {
            // Keep what the advisor would wear, and what it will be able to wear
            // once the bot has the level for it. Everything else the bot carries is
            // surplus - including an item whose *type* the advisor has no Zygor key
            // for (a `class 4 subclass 0` ring, say): it will never be worn, so it
            // is money in the bags instead of a slot the next quest item needs.
            BotGearVerdict const verdict = sBotGearMgr->Evaluate(item, bot);
            if (verdict.Upgrade || verdict.FutureUpgrade)
                return ItemSearchCallbackResult::Continue;

            // A seated bot with a pending spec restore keeps the
            // weapons / off hands of the spec it goes back to.
            if (uint32 const restoreSpec = sBotLfgMgr->GetPendingRestoreSpec(bot->GetGUID()))
            {
                InventoryType const inv = proto->GetInventoryType();
                bool const weaponLike = inv == INVTYPE_WEAPON || inv == INVTYPE_2HWEAPON || inv == INVTYPE_WEAPONMAINHAND
                    || inv == INVTYPE_WEAPONOFFHAND || inv == INVTYPE_SHIELD || inv == INVTYPE_HOLDABLE
                    || inv == INVTYPE_RANGED || inv == INVTYPE_RANGEDRIGHT;
                if (weaponLike && sBotGearMgr->KeepsForSpec(item, bot, restoreSpec))
                {
                    EmitKept(bot, item, proto, "spec_restore", restoreSpec, 0, 0.0f, false);
                    return ItemSearchCallbackResult::Continue;
                }
            }

            // Layer 1: keep what a *role* the class can be
            // seated in would wear, even though this spec has no use for it. A
            // Fury warrior's ruleset has no SHIELD row, so `Evaluate` calls a
            // shield "not usable by this class/spec" and this sweep would
            // vendor exactly the gear the tank seat needs (a questing bot never
            // gets tank gear otherwise). Bounded by the class's own role specs -
            // warrior: shields and tank plate, nothing else.
            BotRoleGearKeep const roleKeep = sBotGearMgr->KeepForRole(item, bot);
            if (roleKeep.Role)
            {
                EmitKept(bot, item, proto, "role_set", roleKeep.SpecId, roleKeep.Role, roleKeep.Score, roleKeep.Future);
                return ItemSearchCallbackResult::Continue;
            }
        }
        else if (proto->GetQuality() > maxQuality)
            return ItemSearchCallbackResult::Continue;

        candidates.push_back(item);
        return ItemSearchCallbackResult::Continue;
    });
}

bool BotLootMgr::IsBagJunk(Player* bot, ItemTemplate const* proto, Item* item)
{
    if (!bot || !proto)
        return false;

    // Priced by the template for loot, by the carried item (scaling, bonuses) when there is one.
    if ((item ? item->GetSellPrice(bot, true) : proto->GetSellPrice()) != 0)
        return false;
    if (proto->GetInventoryType() != INVTYPE_NON_EQUIP)
        return false;
    switch (proto->GetClass())
    {
        case ITEM_CLASS_QUEST: case ITEM_CLASS_KEY: case ITEM_CLASS_CONTAINER: case ITEM_CLASS_QUIVER:
        case ITEM_CLASS_REAGENT: case ITEM_CLASS_TRADE_GOODS: case ITEM_CLASS_RECIPE: case ITEM_CLASS_GEM:
        case ITEM_CLASS_GLYPH: case ITEM_CLASS_CONSUMABLE: case ITEM_CLASS_MONEY: case ITEM_CLASS_WOW_TOKEN:
        case ITEM_CLASS_BATTLE_PETS: case ITEM_CLASS_PROFESSION: case ITEM_CLASS_HOUSING: case ITEM_CLASS_ITEM_ENHANCEMENT:
        case ITEM_CLASS_PROJECTILE:
            return false;
        default:
            break;
    }
    if (proto->GetStartQuest())
        return false;
    if (!proto->Effects.empty())
        return false;
    if (proto->HasFlag(ITEM_FLAG_NO_USER_DESTROY) || proto->GetQuality() >= ITEM_QUALITY_HEIRLOOM)
        return false;
    if (BotConsumables::Classify(proto))
        return false;
    if (bot->HasQuestForItem(proto->GetId()))
        return false;
    if (item && (item->IsBag() || item->IsNotEmptyBag()))
        return false;
    return true;
}

uint32 BotLootMgr::DiscardJunk(Player* bot, char const* why)
{
    if (!bot || !bot->IsInWorld() || !sBotConfig->Loot.DiscardJunk)
        return 0;

    std::vector<Item*> junk;
    bot->ForEachItem(ItemSearchLocation::Inventory, [&](Item* item) -> ItemSearchCallbackResult
    {
        if (item && item->GetTemplate() && IsBagJunk(bot, item->GetTemplate(), item))
            junk.push_back(item);
        return ItemSearchCallbackResult::Continue;
    });
    if (junk.empty())
        return 0;

    uint32 n = 0;
    std::string items = "[";
    for (Item* item : junk)
    {
        uint32 const entry = item->GetEntry();
        uint32 const count = item->GetCount();
        if (n)
            items += ',';
        items += Trinity::StringFormat("[{},{}]", entry, count);
        ++n;
        bot->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
    }
    items += ']';
    BotEvent("Items", "bags", "discarded").Bot(bot).Str("why", why).UInt("n", n).Json("items", items).Emit();
    return n;
}

uint32 BotLootMgr::SellSurplus(Player* bot, char const* why)
{
    if (!bot || !bot->IsInWorld())
        return 0;

    if (!sBotConfig->AutoSell.Enabled)
        return 0;

    std::vector<Item*> candidates;
    CollectSurplus(bot, candidates);
    if (candidates.empty())
        return 0;

    // Sell the least valuable first: everything the advisor rejected goes anyway,
    // but an interrupted pass should have sold the cheapest items.
    std::sort(candidates.begin(), candidates.end(), [bot](Item const* a, Item const* b)
    {
        return a->GetSellPrice(bot, true) < b->GetSellPrice(bot, true);
    });

    uint32 sold = 0;
    uint64 money = 0;
    std::string items = "[";
    for (Item* item : candidates)
    {
        // Re-validate: an earlier sale in this loop cannot remove another item,
        // but stay defensive.
        if (!item || item->GetOwnerGUID() != bot->GetGUID())
            continue;

        ItemTemplate const* proto = item->GetTemplate();
        if (!proto)
            continue;

        uint32 const price = item->GetSellPrice(bot, true);
        uint32 const count = item->GetCount();
        if (!price || !count)
            continue;

        uint64 const earned = uint64(price) * count;
        money += earned;
        ++sold;

        if (items.size() > 1)
            items += ',';
        items += Trinity::StringFormat("[{},{},{}]", proto->GetId(), count, earned);

        bot->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
    }

    if (money)
    {
        bot->ModifyMoney(int64(money));
        bot->UpdateCriteria(CriteriaType::MoneyEarnedFromSales, money);
        if (sold)
            bot->UpdateCriteria(CriteriaType::SellItemsToVendors, sold);

        items += ']';
        BotEvent("Items", "sell", "sold").Bot(bot).Str("how", "remote").Str("why", why).UInt("n", sold)
            .UInt("copper", money).Json("items", items).Emit();
    }

    return sold;
}

void BotLootMgr::RepairEquipment(Player* bot)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return;

    // Two cases: the global simulated repair (Bot.AutoRepair.Enabled), or the
    // per-bot instance repair (Bot.AutoRepair.Instance): out of combat on a
    // dungeon or raid map, where no vendor or mount trip is possible, or on a
    // quest's own map without a repair vendor.
    char const* how = "simulated";
    if (!sBotConfig->AutoRepair.Enabled)
    {
        Map* map = bot->GetMap();
        if (!sBotConfig->AutoRepair.Instance || !map
            || !(map->IsNonRaidDungeon() || map->IsRaid() || !sBotVendorMgr->HasRepairVendor(map->GetId())) || bot->IsInCombat())
            return;
        how = "instance";
    }

    // Remember whether anything critical was broken so the event can be logged;
    // DurabilityRepairAll(false, ...) itself is a no-op when nothing is damaged.
    bool damaged = false;
    bool wasBroken = false;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (!item)
            continue;

        if (item->IsBroken())
            wasBroken = true;
        if (item->CalculateDurabilityRepairCost(1.0f) > 0)
            damaged = true;
    }

    if (!damaged)
        return;

    // Free repair: the global simulated one has no vendor to visit (see SellSurplus);
    // the instance one has none reachable inside the dungeon.
    bot->DurabilityRepairAll(false, 1.0f, false);

    BotEvent("Items", "repair", "repaired").Bot(bot).Str("how", how).UInt("map", bot->GetMapId()).UInt("copper", 0).Bool("broken", wasBroken)
        .UInt("left_copper", 0).UInt("vendor", 0).Emit();
}
