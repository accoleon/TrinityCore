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

#ifndef TRINITYCORE_BOT_LOOT_MGR_H
#define TRINITYCORE_BOT_LOOT_MGR_H

#include "Define.h"
#include "ObjectGuid.h"

#include <vector>

class Creature;
class Item;
class GameObject;
class Player;
struct Loot;

/// Looting controller for server-side bots.
///
/// A bot has no client to open a corpse or a chest and click the loot slots, so
/// this manager drives the ordinary loot path server-side: `Player::SendLoot`
/// opens the loot view (the outgoing packets are silently dropped by the bot
/// session) and `Player::StoreLootItem` stores every item, exactly like
/// `HandleAutostoreLootItemOpcode` does for a real client. Money is taken
/// through `HandleLootMoneyOpcode`, so quest credit, criteria and group money
/// sharing all stay in the normal core code.
///
/// Both loot containers go through the same storing code (`StoreLootView`): a
/// corpse (see LootCreature) and a gameobject (see LootGameObject) differ only
/// in how their loot view is generated and opened.
///
/// Because a bot cannot run to a vendor, the inventory is kept from filling up
/// by simulating a vendor sale (`SellSurplus`): everything the gear advisor
/// would not wear - not an upgrade for its slot, and not an upgrade it will be
/// able to wear at a higher level - is destroyed and its vendor sell price is
/// credited to the bot. Quest items, keys, protected items, heirlooms and
/// containers are never sold. See `Bot.AutoSell.*` / `Bot.Loot.*` for the knobs.
class TC_GAME_API BotLootMgr
{
public:
    static BotLootMgr* instance();

    BotLootMgr(BotLootMgr const&) = delete;
    BotLootMgr(BotLootMgr&&) = delete;
    BotLootMgr& operator=(BotLootMgr const&) = delete;
    BotLootMgr& operator=(BotLootMgr&&) = delete;

    /// Loot a dead creature the bot is allowed to loot: money, items and quest
    /// credit. The bot must be alive and within loot range; the creature must
    /// be dead and not fully looted.
    ///
    /// If the inventory is full for an item, the junk items in the bot's bags
    /// are sold (see SellJunk) and the item is retried. Items that still do not
    /// fit are left on the corpse for a real player.
    ///
    /// @return true if at least one thing (money or item) was looted.
    bool LootCreature(Player* bot, Creature* creature);

    /// Area loot - what a client's loot click does with `Loot.EnableAELoot` on. Every
    /// corpse in \a corpses that passes the core's own checks (`AELootCreatureCheck`: dead, within
    /// 30 yd, `isAllowedToLoot`, loot not empty) is opened and emptied in this one call, at most 50,
    /// in the order given; with `Loot.EnableAELoot = 0` only the first valid one is. The autogear
    /// pass runs once for the whole set. The corpses opened go to \a opened.
    ///
    /// @return true if at least one thing (money or item) was looted.
    bool LootCreatures(Player* bot, std::vector<Creature*> const& corpses, std::vector<Creature*>& opened);

    /// Whether the corpse still holds an item one of the bot's quests needs (a quest
    /// drop, or \a wantedItemId) that the bot may take.
    static bool HoldsNeededQuestItem(Player* bot, Creature* creature, uint32 wantedItemId);

    /// Loot a gameobject the bot is allowed to interact with: money and items,
    /// exactly what right-clicking it in a client does.
    ///
    /// The gameobject is *used* first (`GameObject::Use`, the body of
    /// `CMSG_GAMEOBJ_USE`), which is what generates the loot of a chest, fishing
    /// hole or gathering node, runs the gameobject's script and lets the core
    /// credit what it credits on use (a goober credits its own GAMEOBJECT
    /// objective). The loot view `Use` opens is then emptied like a corpse's.
    ///
    /// This is the path that sources an item objective whose item lies in
    /// `gameobject_loot_template` - the item-objective hunt's creature path can
    /// never credit those.
    ///
    /// @return true if at least one thing (money or item) was looted.
    bool LootGameObject(Player* bot, GameObject* go, std::string* why = nullptr);

    /// False for a chest a client cannot open right now: one restocking after its last loot (GO_NOT_READY), or a
    /// conditional chest the client is not shown as usable for \a bot. GameObject::Use does not refuse either, so the
    /// bot's click is gated here the way the client's is.
    static bool ChestOpenableBy(Player const* bot, GameObject const* go);

    /// Open \a go the way a client's click does and take its loot view. A locked object whose lock the
    /// bot can open with a spell it knows (GameObject::GetSpellForLock: a key spell, or an OPEN_LOCK spell matching
    /// a skill lock) gets that spell cast at it (CMSG_CAST_SPELL; Spell::EffectOpenLock checks the lock and opens
    /// the loot); any other object is used (CMSG_GAMEOBJ_USE -> GameObject::Use). When the object's loot for the bot
    /// exists the view is stored (StoreLootView) and released. \a outcome names each step and every loot item.
    /// @return true when the loot view was found and at least one thing was taken.
    bool OpenGameObject(Player* bot, GameObject* go, std::string& outcome);

    /// Open a container item of the bags the way a client's right click does (CMSG_OPEN_ITEM), store its loot and release it;
    /// the core destroys the emptied container.
    /// @return true when at least one thing was taken.
    bool OpenContainerItem(Player* bot, Item* item);

    /// Simulate selling the bot's surplus to a vendor without travelling to one.
    ///
    /// "Surplus" is the gear advisor's verdict, not a quality ceiling: an item the
    /// advisor would wear (a better item for its slot, or one for a slot nothing
    /// fills yet) is kept, and so is an item it will be able to wear at a higher
    /// level (`BotGearVerdict::FutureUpgrade`) - everything else the bot carries
    /// with a vendor sell price is destroyed and its sell price is added to the
    /// bot's money. Quest items, keys, `ITEM_FLAG_NO_USER_DESTROY` items,
    /// heirlooms and containers are never sold, and neither is anything the bot
    /// has equipped (only the bags and their contents are scanned).
    ///
    /// Called when a loot needs the room (see LootCreature) and on a periodic
    /// sweep from `BotAI` (`Bot.AutoSell.Interval`). Without advisor data
    /// (`bot_gear*` not loaded, or no ruleset for the bot) the decision falls back
    /// to `Bot.AutoSell.MaxQuality`, because a bot must not vendor something it
    /// might be able to wear.
    ///
    /// @return the number of items sold.
    /// \a why names the caller in the `Items.sell.sold` event (sweep / bag_pressure / replaced / quest_reward).
    uint32 SellSurplus(Player* bot, char const* why);

    /// An item the bot can neither sell, use nor quest with (sell price 0, not equippable, no
    /// use effect, no quest, not a consumable/reagent/token/container/key). \a item is the carried copy, or
    /// null for a loot template.
    static bool IsBagJunk(Player* bot, ItemTemplate const* proto, Item* item);

    /// Destroy every carried item IsBagJunk accepts (Bot.Loot.DiscardJunk); one `Items.bags.discarded` event.
    /// \a why: bag_pressure / critical. @return the number of items destroyed.
    static uint32 DiscardJunk(Player* bot, char const* why);

    /// Forget the bot's `Items.bags.kept` record at logout.
    static void StopBot(ObjectGuid guid);
    /// 1 while the bot's `Items.bags.kept` record (`KeptWritten`, BotLootMgr.cpp) holds \a guid;
    /// \a kept receives 0 (nothing is kept). Under `KeptLock`.
    static std::size_t CountBotState(ObjectGuid guid, std::size_t& kept);

    /// The shared sell predicate (SellSurplus and the BotVendorMgr visit): every
    /// inventory item the gear advisor would not keep. Ignores Bot.AutoSell.Enabled.
    static void CollectSurplus(Player* bot, std::vector<Item*>& out);

    /// Keep the bot's equipment repaired. A questing bot repairs at a
    /// vendor (BotVendorMgr); this free repair covers two cases: the global
    /// simulated one (`Bot.AutoRepair.Enabled`, how = simulated) and the per-bot
    /// instance one (`Bot.AutoRepair.Instance`, how = instance: out of combat on
    /// a dungeon or raid map, where no vendor is reachable). Every damaged
    /// equipped item is restored to full durability; a no-op when nothing is damaged.
    void RepairEquipment(Player* bot);

private:
    BotLootMgr() = default;
    ~BotLootMgr() = default;

    /// Empty an already opened loot view the way the client's autostore loot
    /// handler does: money first (it never needs bag space), then every item
    /// slot the bot is allowed to take, vendoring junk when the bags are full.
    /// Shared by the creature and gameobject paths, which differ only in how the
    /// view is generated and opened.
    ///
    /// @return true if at least one thing (money or item) was stored.
    bool StoreLootView(Player* bot, Loot& loot);

    /// Open, empty and release one corpse's loot view after the core's loot checks; no autogear.
    /// @return false when the corpse is not a valid loot target (it was not opened).
    bool OpenAndStoreCorpse(Player* bot, Creature* creature, bool& lootedAnything);
};

#define sBotLootMgr BotLootMgr::instance()

#endif // TRINITYCORE_BOT_LOOT_MGR_H
