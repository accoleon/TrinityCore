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

#include "ScriptMgr.h"
#include "Bag.h"
#include "BotRbac.h"
#include "Chat.h"
#include "ChatCommand.h"
#include "Creature.h"
#include "Item.h"
#include "Loot.h"
#include "LootPackets.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "Player.h"
#include "PreyHuntMgr.h"
#include "PreyRewards.h"
#include "SpellPackets.h"
#include "StringFormat.h"
#include "WorldSession.h"

using namespace Prey;
using namespace Trinity::ChatCommands;

class prey_commandscript : public CommandScript
{
public:
    prey_commandscript() : CommandScript("prey_commandscript") { }

    std::span<ChatCommandBuilder const> GetCommands() const override
    {
        static ChatCommandTable preyCommandTable =
        {
            { "info", HandlePreyInfoCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "offer", HandlePreyOfferCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "progress", HandlePreyProgressCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "open", HandlePreyOpenCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "buy",  HandlePreyBuyCommand,  rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "points", HandlePreyPointsCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "point", HandlePreyPointCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
            { "find", HandlePreyFindCommand, rbac::RBAC_PERM_COMMAND_VAULT, Console::Yes },
        };
        static ChatCommandTable commandTable =
        {
            { "prey", preyCommandTable },
        };
        return commandTable;
    }

    static Player* GetTarget(ChatHandler* handler, PlayerIdentifier const& target)
    {
        Player* player = target.GetConnectedPlayer();
        if (!player || !player->IsInWorld())
        {
            handler->SendSysMessage("That player is not in the world.");
            handler->SetSentErrorMessage(true);
            return nullptr;
        }
        return player;
    }

    static constexpr uint32 PLACEMENT_TRIES = 100;

    // A character on the map: the audit borrows its phase and path finding and leaves it where it is
    static Player* GetMapWalker(ChatHandler* handler, uint32 mapId)
    {
        if (Player* self = handler->GetSession() ? handler->GetSession()->GetPlayer() : nullptr; self && self->GetMapId() == mapId)
            return self;

        if (Map* map = sMapMgr->FindMap(mapId, 0))
            for (MapReference const& ref : map->GetPlayers())
                if (ref.GetSource()->IsInWorld())
                    return ref.GetSource();

        return nullptr;
    }

    // How often each outcome comes up in tries of the placement test with the hunter on the point
    static std::array<uint32, size_t(PlaceRefusal::Max)> TryPlaces(Player const* walker, Position const& point, HuntValues const& values, uint32 tries)
    {
        std::array<uint32, size_t(PlaceRefusal::Max)> results = { };
        for (uint32 i = 0; i < tries; ++i)
        {
            Position place;
            ++results[size_t(PreyHuntMgr::TryPlace(walker, point, values, place))];
        }
        return results;
    }

    static void LoadAround(Map* map, float x, float y, float reach)
    {
        for (float dx : { -reach, 0.0f, reach })
            for (float dy : { -reach, 0.0f, reach })
                map->LoadGrid(x + dx, y + dy);
    }

    // One line about a crystal point: its ground, and how many tries of the placement test pass with the hunter on it
    static std::string AuditPoint(Player* walker, Position const& point, HuntValues const& values, uint32 tries)
    {
        Map* map = walker->GetMap();
        PhaseShift const& phase = walker->GetPhaseShift();
        float const x = point.GetPositionX();
        float const y = point.GetPositionY();
        float const z = point.GetPositionZ();
        LoadAround(map, x, y, values.ObjectMaxDistance + 2.0f * INTERACTION_DISTANCE);

        auto height = [](float value) { return value <= INVALID_HEIGHT ? std::string("none") : Trinity::StringFormat("{:.1f}", value); };
        float const ground = map->GetHeight(phase, x, y, z + 5.0f);
        float const top = map->GetHeight(phase, x, y, MAX_HEIGHT, true, 2.0f * MAX_HEIGHT);
        float const stand = ground > INVALID_HEIGHT ? ground : z;
        PositionFullTerrainStatus terrain;
        map->GetFullTerrainStatusForPosition(phase, x, y, stand, terrain, {}, walker->GetCollisionHeight());

        std::array<uint32, size_t(PlaceRefusal::Max)> const results = TryPlaces(walker, point, values, tries);

        return Trinity::StringFormat("ground {} top {} water {} indoors {} pass {} of {}, refused: no ground {} water {} slope {} no path {} long path {}",
            height(ground), height(top), map->IsInWater(phase, x, y, stand) ? 1 : 0, terrain.outdoors ? 0 : 1,
            results[size_t(PlaceRefusal::None)], tries, results[size_t(PlaceRefusal::NoGround)], results[size_t(PlaceRefusal::Water)],
            results[size_t(PlaceRefusal::Slope)], results[size_t(PlaceRefusal::NoPath)], results[size_t(PlaceRefusal::LongPath)]);
    }

    // .prey points [zone]: audits every distinct crystal point; needs a character on each zone's map and changes nothing
    static bool HandlePreyPointsCommand(ChatHandler* handler, Optional<uint8> zone)
    {
        struct Point
        {
            HuntTarget const* Target = nullptr;
            uint32 Rows = 0;
        };

        std::map<std::tuple<uint8, float, float, float, uint8>, Point> points;
        for (HuntTarget const& target : sPreyHuntMgr->GetTargets())
        {
            if (zone && target.Zone != *zone)
                continue;

            Point& point = points[{ target.Zone, target.Crystal.GetPositionX(), target.Crystal.GetPositionY(), target.Crystal.GetPositionZ(), uint8(target.Difficulty) }];
            point.Target = &target;
            ++point.Rows;
        }

        uint32 audited = 0;
        for (auto const& [key, point] : points)
        {
            auto const& [zoneId, x, y, z, difficulty] = key;
            uint32 const mapId = point.Target->Crystal.GetMapId();
            Player* walker = GetMapWalker(handler, mapId);
            if (!walker)
            {
                handler->SendSysMessage(Trinity::StringFormat("Prey point: zone {} at {:.1f} {:.1f} {:.1f} skipped, no character on map {}", zoneId, x, y, z, mapId));
                continue;
            }

            std::string const line = Trinity::StringFormat("Prey point: zone {} difficulty {} rows {} quest {} at {:.1f} {:.1f} {:.1f} {}", zoneId, difficulty, point.Rows,
                point.Target->QuestId, x, y, z, AuditPoint(walker, point.Target->Crystal, sPreyHuntMgr->GetValues(*point.Target), PLACEMENT_TRIES));
            handler->SendSysMessage(line);
            TC_LOG_INFO("server.prey", "{}", line);
            ++audited;
        }

        handler->SendSysMessage(Trinity::StringFormat("Prey points: {} of {} audited", audited, points.size()));
        return true;
    }

    // .prey point <map> <x> <y> <z> [tries]: the same audit for any place, with the amounts of the first target on that map
    static bool HandlePreyPointCommand(ChatHandler* handler, uint32 mapId, float x, float y, float z, Optional<uint32> tries)
    {
        std::vector<HuntTarget> const& targets = sPreyHuntMgr->GetTargets();
        auto target = std::ranges::find_if(targets, [mapId](HuntTarget const& t) { return t.Crystal.GetMapId() == mapId; });
        Player* walker = GetMapWalker(handler, mapId);
        if (target == targets.end() || !walker)
        {
            handler->SendSysMessage(Trinity::StringFormat("No hunt target or no character on map {}.", mapId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        handler->SendSysMessage(Trinity::StringFormat("Prey place: map {} at {:.1f} {:.1f} {:.1f} {}", mapId, x, y, z,
            AuditPoint(walker, Position(x, y, z), sPreyHuntMgr->GetValues(*target), std::clamp(tries.value_or(PLACEMENT_TRIES), 1u, PLACEMENT_TRIES))));
        return true;
    }

    // .prey find <map> <x> <y> <z> <radius> [degrees]: the dry surfaces on a circle around x, y where 40 of 100 tries pass, the
    // search for a new crystal point. A short screen goes first; the spots of it nearest in height to z get the 100 tries.
    static bool HandlePreyFindCommand(ChatHandler* handler, uint32 mapId, float x, float y, float wantedZ, float radius, Optional<float> degrees)
    {
        static constexpr uint32 SCREEN_TRIES = 20;
        static constexpr uint32 FIRST_TRIES = 8;
        static constexpr uint32 FIRST_PASSES = 1;
        static constexpr uint32 SCREEN_SHARE = 30;
        static constexpr uint32 PASS_SHARE = 40;
        static constexpr uint32 SURFACES = 4;

        std::vector<HuntTarget> const& targets = sPreyHuntMgr->GetTargets();
        auto target = std::ranges::find_if(targets, [mapId](HuntTarget const& t) { return t.Crystal.GetMapId() == mapId; });
        Player* walker = GetMapWalker(handler, mapId);
        if (target == targets.end() || !walker)
        {
            handler->SendSysMessage(Trinity::StringFormat("No hunt target or no character on map {}.", mapId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        HuntValues const& values = sPreyHuntMgr->GetValues(*target);
        Map* map = walker->GetMap();
        PhaseShift const& phase = walker->GetPhaseShift();
        uint32 const spots = radius <= 0.0f ? 1 : radius <= 16.0f ? 8 : 16;
        std::multimap<float, Position> screened;
        for (uint32 i = 0; i < spots; ++i)
        {
            float const angle = float(i) * float(2 * M_PI) / float(spots) + degrees.value_or(0.0f) * float(M_PI) / 180.0f;
            float const sx = x + radius * std::cos(angle);
            float const sy = y + radius * std::sin(angle);
            LoadAround(map, sx, sy, values.ObjectMaxDistance + 2.0f * INTERACTION_DISTANCE);
            float from = MAX_HEIGHT;
            for (uint32 surface = 0; surface < SURFACES; ++surface)
            {
                float const z = map->GetHeight(phase, sx, sy, from, true, 2.0f * MAX_HEIGHT);
                if (z <= INVALID_HEIGHT || z >= from)
                    break;

                from = z - walker->GetCollisionHeight();
                // the crystal is set on the highest surface within 5 yd above its height, so a place must be that surface
                if (map->IsInWater(phase, sx, sy, z) || std::fabs(map->GetHeight(phase, sx, sy, z + 5.0f) - z) > 3.0f)
                    continue;

                if (TryPlaces(walker, Position(sx, sy, z), values, FIRST_TRIES)[size_t(PlaceRefusal::None)] < FIRST_PASSES)
                    continue;

                uint32 const passed = TryPlaces(walker, Position(sx, sy, z), values, SCREEN_TRIES)[size_t(PlaceRefusal::None)];
                if (passed * 100 >= SCREEN_TRIES * SCREEN_SHARE)
                    screened.emplace(std::fabs(z - wantedZ), Position(sx, sy, z));
            }
        }

        uint32 found = 0;
        uint32 confirmed = 0;
        for (auto const& [heightOff, spot] : screened)
        {
            uint32 const passed = TryPlaces(walker, spot, values, PLACEMENT_TRIES)[size_t(PlaceRefusal::None)];
            if (passed >= PASS_SHARE)
            {
                PositionFullTerrainStatus terrain;
                map->GetFullTerrainStatusForPosition(phase, spot.GetPositionX(), spot.GetPositionY(), spot.GetPositionZ(), terrain, {}, walker->GetCollisionHeight());
                handler->SendSysMessage(Trinity::StringFormat("Prey found: {:.1f} {:.1f} {:.1f} indoors {} pass {}", spot.GetPositionX(), spot.GetPositionY(),
                    spot.GetPositionZ(), terrain.outdoors ? 0 : 1, passed));
                ++found;
            }
            if (++confirmed == 8)
                break;
        }

        handler->SendSysMessage(Trinity::StringFormat("Prey find: radius {:.0f}, {} of {} screened spots confirmed", radius, found, screened.size()));
        return true;
    }

    // .prey info <player>: the week's hunts by difficulty, the cap and the Preyhunter's Journey rank
    static constexpr uint32 UNLOCKED_DIFFICULTY = 188; // PlayerDataElementAccount

    static bool HandlePreyInfoCommand(ChatHandler* handler, PlayerIdentifier target)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        PlayerPreyRewards const* weekly = player->GetPreyRewards();
        handler->SendSysMessage(Trinity::StringFormat("Prey of {}: {} of {} hunts this week (Normal {}, Hard {}, Nightmare {}), another hunt {}, Preyhunter's Journey rank {}, difficulty {} unlocked",
            player->GetName(), weekly->GetWeeklyHunts(), Prey::WEEKLY_HUNT_CAP, weekly->GetWeeklyHunts(1), weekly->GetWeeklyHunts(2), weekly->GetWeeklyHunts(3),
            sPreyRewardMgr->CanStartHunt(player) ? "allowed" : "refused", sPreyRewardMgr->GetJourneyRank(player), std::get<int64>(player->GetDataElementAccount(UNLOCKED_DIFFICULTY))));
        return true;
    }

    // .prey offer <quest> <zone>: the Hunt Table offers this hunt until the offers are recomputed, once a minute
    static bool HandlePreyOfferCommand(ChatHandler* handler, uint32 questId, uint8 zone)
    {
        bool const offered = sPreyHuntMgr->OfferHunt(questId, zone);
        handler->SendSysMessage(Trinity::StringFormat("Hunt {} in zone {} is {}.", questId, zone, offered ? "offered" : "unknown"));
        if (!offered)
            handler->SetSentErrorMessage(true);
        return offered;
    }

    // .prey progress <player> <amount>: sets the progress of the player's hunt
    static bool HandlePreyProgressCommand(ChatHandler* handler, PlayerIdentifier target, uint32 amount)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        bool const set = sPreyHuntMgr->SetHuntProgress(player, amount);
        handler->SendSysMessage(Trinity::StringFormat("{} {}.", player->GetName(), set ? "has the progress" : "has no hunt whose target hides"));
        if (!set)
            handler->SetSentErrorMessage(true);
        return set;
    }

    // .prey open <player> <item>: opens a carried chest or sack and takes everything in it, through the client's own handlers
    static bool HandlePreyOpenCommand(ChatHandler* handler, PlayerIdentifier target, uint32 itemId)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        Item* container = player->GetItemByEntry(itemId);
        if (!container)
        {
            handler->SendSysMessage(Trinity::StringFormat("{} carries no item {}.", player->GetName(), itemId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        WorldSession* session = player->GetSession();
        WorldPackets::Spells::OpenItem open((WorldPacket(CMSG_OPEN_ITEM)));
        open.Slot = container->GetBagSlot();
        open.PackSlot = container->GetSlot();
        session->HandleOpenItemOpcode(open);

        Loot* loot = container->m_loot.get();
        if (!loot)
        {
            handler->SendSysMessage(Trinity::StringFormat("Item {} gave no loot.", itemId));
            handler->SetSentErrorMessage(true);
            return false;
        }

        uint64 money = player->GetMoney();
        WorldPackets::Loot::LootMoney lootMoney((WorldPacket(CMSG_LOOT_MONEY)));
        session->HandleLootMoneyOpcode(lootMoney);
        std::string contents = Trinity::StringFormat("{} copper", player->GetMoney() - money);
        for (std::size_t slot = 0; slot < loot->items.size(); ++slot)
        {
            uint32 lootId = loot->items[slot].itemid;
            contents += Trinity::StringFormat(", {} {} x{}", loot->items[slot].type == LootItemType::Currency ? "currency" : "item", lootId, uint32(loot->items[slot].count));
            player->StoreLootItem(loot->GetGUID(), uint8(slot), loot);
            if (loot->items[slot].type == LootItemType::Item)
                if (Item const* looted = player->GetItemByEntry(lootId))
                    contents += Trinity::StringFormat(" (item level {})", looted->GetItemLevel(player));
        }
        session->DoLootRelease(loot);
        handler->SendSysMessage(Trinity::StringFormat("{} opened {}: {}", player->GetName(), itemId, contents));
        return true;
    }

    // .prey buy <player> <vendor creature> <item>: buys one item from the vendor nearby, with every check of the client's purchase
    static bool HandlePreyBuyCommand(ChatHandler* handler, PlayerIdentifier target, uint32 vendorEntry, uint32 itemId)
    {
        Player* player = GetTarget(handler, target);
        if (!player)
            return false;

        Creature* vendor = player->FindNearestCreature(vendorEntry, INTERACTION_DISTANCE);
        VendorItemData const* stock = vendor ? vendor->GetVendorItems() : nullptr;
        if (!stock)
        {
            handler->SendSysMessage(Trinity::StringFormat("No vendor {} within reach of {}.", vendorEntry, player->GetName()));
            handler->SetSentErrorMessage(true);
            return false;
        }

        for (uint32 slot = 0; slot < stock->GetItemCount(); ++slot)
        {
            if (stock->GetItem(slot)->item != itemId)
                continue;

            uint32 before = player->GetItemCount(itemId);
            player->BuyItemFromVendorSlot(vendor->GetGUID(), slot, itemId, 1, NULL_BAG, NULL_SLOT);
            bool bought = player->GetItemCount(itemId) > before;
            handler->SendSysMessage(Trinity::StringFormat("{} item {} at {}: {}, Preyhunter's Journey rank {}", player->GetName(), itemId, vendorEntry,
                bought ? "bought" : "refused", sPreyRewardMgr->GetJourneyRank(player)));
            return true;
        }

        handler->SendSysMessage(Trinity::StringFormat("Vendor {} does not sell item {}.", vendorEntry, itemId));
        handler->SetSentErrorMessage(true);
        return false;
    }
};

void AddSC_prey_commandscript()
{
    new prey_commandscript();
}
