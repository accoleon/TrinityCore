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

class Creature;
class Player;

/// Looting controller for server-side bots.
///
/// session) and `Player::StoreLootItem` stores every item, exactly like
/// `HandleAutostoreLootItemOpcode` does for a real client. Money is taken
/// through `HandleLootMoneyOpcode`, so quest credit, criteria and group money
/// sharing all stay in the normal core code.
///
/// Because a bot cannot run to a vendor, the inventory is kept from filling up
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

    ///
    /// @return the number of items sold.

    /// Keep the bot's equipment repaired. Bots have no vendor to visit, so the
    /// every damaged item the bot has equipped or carries is restored to full
    /// durability. Without this, weapons eventually break and the bot silently
    /// stops being able to use weapon abilities. Gated by
    /// `Bot.AutoRepair.Enabled`; a no-op when nothing is damaged.
    void RepairEquipment(Player* bot);

private:
    BotLootMgr() = default;
    ~BotLootMgr() = default;
};

#define sBotLootMgr BotLootMgr::instance()

#endif // TRINITYCORE_BOT_LOOT_MGR_H
