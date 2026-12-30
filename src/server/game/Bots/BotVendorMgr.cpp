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


#include "BotVendorMgr.h"
#include "BotConfig.h"
#include "BotIds.h"
#include "BotSteer.h"
#include "BotLootMgr.h"
#include "BotEventLog.h"
#include "CollectionMgr.h"
#include "Creature.h"
#include "CreatureData.h"
#include "DB2Stores.h"
#include "DatabaseEnv.h"
#include "GameTime.h"
#include "Item.h"
#include "ItemTemplate.h"
#include "Log.h"
#include "Map.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SharedDefines.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "BotTravelMgr.h"
#include "StartupQuery.h"
#include "Vehicle.h"
#include "WorldSession.h"
#include "StringFormat.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr uint32 CHECK_INTERVAL_MS = 10000;
constexpr uint32 WALK_TIMEOUT_MS = 60000;
constexpr uint32 REVISIT_MS = 10 * 60 * 1000;
constexpr float INTERACT_DIST = 4.5f;
constexpr uint32 YAK_VENDOR_ENTRY = 62822;       // Cousin Slowhands, seat 1 of the yak's vehicle
constexpr int8 YAK_VENDOR_SEAT = 1;
constexpr uint32 BAG_ITEM = 60335;               // Thick Hide Pack, sold by Cousin Slowhands
constexpr uint8 WANTED_BAGS = 4;
constexpr uint32 SUMMON_TIMEOUT_MS = 10000;
constexpr uint32 CRITICAL_BACKOFF_MS = 10 * 60 * 1000;
constexpr uint32 WALK_OUT_TIMEOUT_MS = 60000;
constexpr float OUT_SPOT_FRESH_YD = 150.0f;
constexpr uint32 HEARTH_LAND_TIMEOUT_MS = 25000;
constexpr float HEARTH_VENDOR_RANGE = 250.0f;   // Sentinel Hill: the bind point is 170-210 yd from its repairers
constexpr uint32 HEARTH_SETTLE_MS = 2000;
constexpr float HEARTH_BIND_YD = 40.0f;
// Below this durability the repair visit goes to the nearest repair vendor in range,
// whatever the bot's heading: gear about to break outweighs the walk back.
constexpr uint32 URGENT_REPAIR_PCT = 25;

// Lowest durability percent among the worn items (101 when nothing is damaged).
// `cheapest` receives the smallest single-item repair cost (0 when nothing is damaged).
uint32 MinDurabilityPct(Player* bot, uint64& repairCost, uint64* cheapest = nullptr)
{
    uint32 minPct = 101;
    repairCost = 0;
    if (cheapest)
        *cheapest = 0;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
    {
        Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        if (!item)
            continue;
        uint32 const maxDur = *item->m_itemData->MaxDurability;
        if (!maxDur)
            continue;
        uint64 const cost = item->CalculateDurabilityRepairCost(1.0f);
        if (!cost)
            continue;
        repairCost += cost;
        if (cheapest && (!*cheapest || cost < *cheapest))
            *cheapest = cost;
        minPct = std::min(minPct, uint32(uint64(*item->m_itemData->Durability) * 100 / maxDur));
    }
    return minPct;
}
}

BotVendorMgr* BotVendorMgr::instance()
{
    static BotVendorMgr instance;
    return &instance;
}

void BotVendorMgr::StopBot(ObjectGuid guid)
{
    // World thread (BotMgr::LogoutBot), outside the map update: the bot's own tick, the only user of its
    // `BotState` reference, is not running.
    std::lock_guard<std::mutex> lock(_stateMutex);
    _state.erase(guid);
    // `_visits` is kept: the revisit guard's verdict on a vendor (unreachable, nothing new to sell) holds for its
    // 10 minutes across a step relog, or the relogged bot walks straight back to it.
}

bool BotVendorMgr::IsSummoning(Player const* bot) const
{
    std::lock_guard<std::mutex> lock(_stateMutex);
    auto const itr = _state.find(bot->GetGUID());
    return itr != _state.end() && itr->second.Summoning;
}

std::size_t BotVendorMgr::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::lock_guard<std::mutex> lock(_stateMutex);
    kept = _visits.count(guid);
    return _state.count(guid);
}

static StartupQuery<WorldDatabaseConnection> VendorSpawnQuery(WorldDatabase, 370,
    "SELECT c.guid, c.id, c.map, c.position_x, c.position_y, c.position_z, ct.faction, COALESCE(c.npcflag, ct.npcflag), c.MovementType "
    "FROM creature c JOIN creature_template ct ON ct.entry = c.id "
    "WHERE (COALESCE(c.npcflag, ct.npcflag) & 4224) != 0");

void BotVendorMgr::Load()
{
    _byMap.clear();
    uint32 total = 0, repair = 0, moving = 0;

    QueryResult result = VendorSpawnQuery.Get();
    if (result)
    {
        do
        {
            Field* f = result->Fetch();
            Spawn s;
            s.Guid = f[0].GetUInt64();
            s.Entry = f[1].GetUInt32();
            s.Map = f[2].GetUInt32();
            s.X = f[3].GetFloat();
            s.Y = f[4].GetFloat();
            s.Z = f[5].GetFloat();
            s.Faction = f[6].GetUInt32();
            s.Repair = (f[7].GetUInt64() & UNIT_NPC_FLAG_REPAIR) != 0;
            s.Moves = f[8].GetUInt8() != 0;
            if (s.Moves)
                ++moving;
            _byMap[s.Map].push_back(s);
            ++total;
            if (s.Repair)
                ++repair;
        } while (result->NextRow());
    }

    BotEvent("Debug", "startup", "vendor_index").By("framework").UInt("vendors", total).UInt("repair", repair).UInt("patrolling", moving)
        .UInt("maps", _byMap.size()).Emit();
}

bool BotVendorMgr::HasRepairVendor(uint32 mapId) const
{
    auto const itr = _byMap.find(mapId);
    return itr != _byMap.end() && std::ranges::any_of(itr->second, &Spawn::Repair);
}

BotVendorMgr::Spawn const* BotVendorMgr::FindNearest(Player const* bot, bool wantRepair, float* distance,
    Position const* heading, float budget, float* detour) const
{
    auto it = _byMap.find(bot->GetMapId());
    if (it == _byMap.end())
        return nullptr;

    float const straight = heading ? bot->GetExactDist2d(heading) : 0.0f;
    Spawn const* best = nullptr;
    float bestDist = 0.0f;
    float bestKey = 0.0f;
    float bestDetour = 0.0f;
    for (Spawn const& s : it->second)
    {
        if (wantRepair && !s.Repair)
            continue;
        // A patrolling vendor is not where its spawn row says: the visit would chase
        // it along its path. Only a stationary one is a known detour.
        if (s.Moves)
            continue;
        float const d = bot->GetExactDist2d(s.X, s.Y);
        if (std::fabs(s.Z - bot->GetPositionZ()) > 30.0f)
            continue;
        float extra = 0.0f;
        if (heading)
        {
            extra = d + heading->GetExactDist2d(s.X, s.Y) - straight;
            if (extra > budget)
                continue;
        }
        float const key = heading ? extra : d;
        if (best && key >= bestKey)
            continue;
        FactionTemplateEntry const* ft = sFactionTemplateStore.LookupEntry(s.Faction);
        if (!ft || WorldObject::GetFactionReactionTo(ft, bot) < REP_NEUTRAL)
            continue;
        best = &s;
        bestDist = d;
        bestKey = key;
        bestDetour = extra;
    }
    if (best && distance)
        *distance = bestDist;
    if (best && detour)
        *detour = bestDetour;
    return best;
}

bool BotVendorMgr::Update(Player* bot, Position const* heading)
{
    if (!bot || !bot->IsInWorld() || !bot->IsAlive())
        return false;
    if (!sBotConfig->Vendor.Enabled)
        return false;

    uint32 const now = getMSTime();
    BotState* stp;
    {
        std::lock_guard<std::mutex> lock(_stateMutex);
        stp = &_state[bot->GetGUID()]; // node-based map: the reference outlives rehashes, and only this bot's tick uses it
    }
    BotState& st = *stp;

    if (st.Summoning)
        return UpdateCritical(bot, st, now);
    if (st.WalkingOut)
        return UpdateWalkOut(bot, st, now);
    if (st.Hearthing)
        return UpdateHearth(bot, st, now);

    if (st.Walking)
    {
        bool const busy = bot->IsInFlight() || !bot->m_taxi.empty() || bot->GetTransport() || bot->GetVehicle();
        Creature* vendor = ObjectAccessor::GetCreature(*bot, st.Vendor);
        // On the vendor's spot in 2D but not within reach in 3D (another floor): it never arrives.
        bool const unreachable = vendor && vendor->IsAlive() && !bot->IsWithinDistInMap(vendor, INTERACT_DIST)
            && bot->GetExactDist2d(vendor) <= INTERACT_DIST && !bot->isMoving();
        if (!vendor || !vendor->IsAlive() || busy || bot->IsInCombat() || unreachable || now - st.StartMs > WALK_TIMEOUT_MS)
        {
            BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "abandoned").UInt("vendor", vendor ? vendor->GetEntry() : 0)
                .UInt("spawn", st.VendorSpawn).Str("name", vendor ? vendor->GetName() : std::string())
                .Str("why", !vendor ? "vendor_not_found" : busy ? "travel" : bot->IsInCombat() ? "combat" : unreachable ? "unreachable" : "timeout").Emit();
            {
                // Store what the bot still carries, so the revisit guard sees no new work.
                uint64 cost = 0;
                MinDurabilityPct(bot, cost);
                std::vector<Item*> left;
                BotLootMgr::CollectSurplus(bot, left);
                std::lock_guard<std::mutex> lock(_stateMutex);
                Visit& v = _visits[bot->GetGUID()][st.VendorSpawn];
                v.AtMs = now;
                v.LeftSurplus = uint32(left.size());
                v.LeftRepairCost = cost;
                v.Unreachable = unreachable;
            }
            st.Walking = false;
            st.WalkHow = "vendor";
            return false;
        }
        if (bot->IsWithinDistInMap(vendor, INTERACT_DIST))
        {
            st.Walking = false;
            bot->StopMoving();
            DoVisit(bot, vendor, st, st.WalkHow.c_str());
            st.WalkHow = "vendor";
            return true;
        }
        if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
            BotSteer::MoveTo(bot, vendor->GetPositionX(), vendor->GetPositionY(), vendor->GetPositionZ(), "vendor");
        return true;
    }

    // wrap-safe: a signed difference; 0 means not armed yet
    if (st.NextCheckMs && int32(now - st.NextCheckMs) < 0)
        return false;
    st.NextCheckMs = now + CHECK_INTERVAL_MS;

    // Junk no vendor takes is destroyed as soon as the bags reach the critical threshold. It moves
    // nothing, so it runs ahead of the travel gates below and of UpdateCritical's yak gates: a bot keeps its
    // route mount between steps (and across a relog), and a mounted or flying bot never reaches the yak check.
    if (!bot->IsBeingTeleported() && bot->GetFreeInventorySlotCount(ItemSearchLocation::Inventory)
        <= uint32(sBotConfig->Vendor.CriticalFreeSlots))
        BotLootMgr::DiscardJunk(bot, "critical");

    // The last outdoor ground spot: where a critical bot that finds itself indoors walks back to.
    if (st.HaveOut && st.OutMap != bot->GetMapId())
        st.HaveOut = false;
    if (bot->IsOutdoors())
    {
        st.OutAbandoned = false;
        if (!bot->IsFlying() && !bot->IsFalling() && !bot->IsInFlight() && !bot->GetTransport() && !bot->GetVehicle()
            && !bot->IsInWater() && !bot->IsBeingTeleported())
        {
            st.HaveOut = true;
            st.OutMap = bot->GetMapId();
            st.OutX = bot->GetPositionX();
            st.OutY = bot->GetPositionY();
            st.OutZ = bot->GetPositionZ();
        }
    }

    // A bot on its own flight leg (BotTravelMgr::TryFlyTo, IsFlying) is not turned aside either: the
    // detour's ground leg replaces the flight spline in the air and leaves the bot hanging above the floor (a
    // Chromie Time bot descending onto the Stormwind flight master's tower stopped 12 yd over it, by Tannec Stonebeak).
    if (bot->IsInCombat() || bot->GetVictim() || bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported()
        || bot->IsInFlight() || bot->IsFlying() || !bot->m_taxi.empty() || bot->GetTransport() || bot->GetVehicle())
        return false;

    if (sBotConfig->Vendor.Mount.Enabled && UpdateCritical(bot, st, now))
        return true;

    // No detour inside a dungeon for a bot with no group run there: its stop is a quest's scripted leg at the
    // entrance (26320's Incense Burner at the Deadmines' portal). The detour to the Vend-O-Tron D-Luxe 24935 took Fanley
    // across the entrance and its walk back crossed the exit trigger 119, out of the instance.
    if (bot->GetMap()->IsDungeon() && !bot->GetGroup())
        return false;

    float const range = sBotConfig->Vendor.DetourRange;
    uint32 const repairBelow = sBotConfig->Vendor.RepairBelowPct;
    uint32 const sellMin = std::max<uint32>(1, sBotConfig->Vendor.SellMinItems);

    uint64 repairCost = 0;
    uint64 cheapestRepair = 0;
    uint32 const minPct = MinDurabilityPct(bot, repairCost, &cheapestRepair);
    // A purse that cannot pay even the cheapest damaged item has no repair work: the
    // visit would repair nothing, and every other repair vendor in range (the revisit
    // guard is per spawn) would draw the same walk again.
    bool const repairWork = minPct < repairBelow && bot->HasEnoughMoney(cheapestRepair);

    // Cheap geometry first: skip the item scan when no vendor is near at all.
    float dist = 0.0f;
    Spawn const* any = sBotVendorMgr->FindNearest(bot, false, &dist);
    if (!any || dist > range)
        return false;

    std::vector<Item*> surplus;
    BotLootMgr::CollectSurplus(bot, surplus);
    bool const sellWork = surplus.size() >= sellMin;
    if (!repairWork && !sellWork)
        return false;

    // The detour is judged against where the bot is going: a vendor counts only when
    // going by it costs at most a third of the range over the straight walk. Without a
    // heading (or once there), the nearest one in range, as before; urgent repair too.
    float const budget = range / 3.0f;
    Position const* way = heading && bot->GetExactDist2d(heading) > INTERACT_DIST ? heading : nullptr;
    Spawn const* hit = nullptr;
    float hitDist = 0.0f;
    float hitDetour = 0.0f;
    if (repairWork)
    {
        float rd = 0.0f, rx = 0.0f;
        Spawn const* r = FindNearest(bot, true, &rd, minPct < URGENT_REPAIR_PCT ? nullptr : way, budget, &rx);
        if (r && rd <= range)
        {
            hit = r;
            hitDist = rd;
            hitDetour = rx;
        }
    }
    if (!hit && sellWork)
    {
        float sd = 0.0f, sx = 0.0f;
        Spawn const* s = way ? FindNearest(bot, false, &sd, way, budget, &sx) : any;
        if (!way)
            sd = dist;
        if (s && sd <= range)
        {
            hit = s;
            hitDist = sd;
            hitDetour = sx;
        }
    }
    if (!hit)
    {
        // The work stays for a vendor on the way: say once which vendor was passed (the
        // nearest one that could do the work - a repair vendor when only repair is due).
        float nd = dist;
        Spawn const* near = repairWork && !sellWork ? FindNearest(bot, true, &nd) : any;
        if (way && near && nd <= range && st.PassedSpawn != near->Guid)
        {
            st.PassedSpawn = near->Guid;
            BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "passed").UInt("vendor", near->Entry).UInt("spawn", near->Guid)
                .Real("distance", nd).Real("off_way_yd", nd + way->GetExactDist2d(near->X, near->Y) - bot->GetExactDist2d(way))
                .Real("way_x", way->GetPositionX()).Real("way_y", way->GetPositionY()).Real("allowance_yd", budget)
                .Bool("repair_work", repairWork).UInt("sellable", surplus.size()).Emit();
        }
        return false;
    }

    // Oscillation guard: the same vendor is not revisited within 10 minutes unless
    // there is new work (more sellable items, or more repair cost) than it left.
    {
        std::lock_guard<std::mutex> lock(_stateMutex);
        auto& visits = _visits[bot->GetGUID()];
        if (auto vit = visits.find(hit->Guid); vit != visits.end() && now - vit->second.AtMs < REVISIT_MS)
        {
            if (vit->second.Unreachable)
                return false;
            bool const newSell = sellWork && surplus.size() > vit->second.LeftSurplus;
            bool const newRepair = repairWork && hit->Repair && repairCost > vit->second.LeftRepairCost;
            if (!newSell && !newRepair)
                return false;
        }
    }

    Creature* vendor = bot->FindNearestCreature(hit->Entry, range + 30.0f);
    if (!vendor)
    {
        std::lock_guard<std::mutex> lock(_stateMutex);
        _visits[bot->GetGUID()][hit->Guid].AtMs = now;
        return false;
    }

    st.Walking = true;
    st.Vendor = vendor->GetGUID();
    st.VendorSpawn = hit->Guid;
    st.StartMs = now;
    st.PassedSpawn = 0;
    BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "detour").UInt("vendor", hit->Entry).UInt("spawn", hit->Guid)
        .Str("name", vendor->GetName()).Real("distance", hitDist).Real("off_way_yd", way ? hitDetour : 0.0f)
        .Real("way_x", way ? way->GetPositionX() : 0.0f).Real("way_y", way ? way->GetPositionY() : 0.0f)
        .Bool("repair_work", repairWork).UInt("sellable", surplus.size()).Emit();
    BotSteer::MoveTo(bot, vendor->GetPositionX(), vendor->GetPositionY(), vendor->GetPositionZ(), "vendor");
    return true;
}

void BotVendorMgr::DoVisit(Player* bot, Creature* vendor, BotState& st, char const* how)
{
    uint64 repaired = 0;
    uint64 leftCost = 0;
    if (vendor->HasNpcFlag(UNIT_NPC_FLAG_REPAIR))
    {
        uint64 cost = 0;
        MinDurabilityPct(bot, cost);
        if (cost)
        {
            bool wasBroken = false;
            for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
                if (Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    wasBroken = wasBroken || item->IsBroken();
            uint64 const before = bot->GetMoney();
            bot->DurabilityRepairAll(true, bot->GetReputationPriceDiscount(vendor), false);
            // DurabilityRepairAll is all-or-nothing when the purse cannot cover the whole
            // bill: a bot that cannot pay everything repairs what it can, cheapest first.
            MinDurabilityPct(bot, leftCost);
            if (leftCost)
            {
                std::vector<std::pair<uint64, Item*>> damaged;
                float const discount = bot->GetReputationPriceDiscount(vendor);
                for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END; ++slot)
                    if (Item* item = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                        if (uint64 const c = item->CalculateDurabilityRepairCost(discount))
                            damaged.emplace_back(c, item);
                std::sort(damaged.begin(), damaged.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
                for (auto const& [c, item] : damaged)
                    if (bot->HasEnoughMoney(c))
                        bot->DurabilityRepair(item->GetPos(), true, discount);
            }
            repaired = before - bot->GetMoney();
            MinDurabilityPct(bot, leftCost);
            BotEvent("Items", "repair", "repaired").Bot(bot).Str("how", how).UInt("copper", repaired)
                .Bool("broken", wasBroken).UInt("left_copper", leftCost).UInt("vendor", vendor->GetEntry()).Emit();
        }
    }

    uint32 sold = 0;
    uint64 earned = 0;
    uint32 left = 0;
    std::string items = "[";
    if (vendor->HasNpcFlag(UNIT_NPC_FLAG_VENDOR) && !(vendor->GetCreatureTemplate()->flags_extra & CREATURE_FLAG_EXTRA_NO_SELL_VENDOR))
    {
        std::vector<Item*> surplus;
        BotLootMgr::CollectSurplus(bot, surplus);
        for (Item* item : surplus)
        {
            if (!item || item->GetOwnerGUID() != bot->GetGUID() || item->IsRefundable())
                continue;
            uint32 const count = item->GetCount();
            uint32 const entry = item->GetEntry();
            uint64 const before = bot->GetMoney();
            if (bot->CanSellItemToVendor(item, count))
            {
                ++left;
                continue;
            }
            if (bot->SellItemToVendor(item, count))
            {
                ++left;
                continue;
            }
            uint64 const got = bot->GetMoney() - before;
            earned += got;
            ++sold;
            if (items.size() > 1)
                items += ',';
            items += Trinity::StringFormat("[{},{},{}]", entry, count, got);
        }
    }

    if (sold)
        BotEvent("Items", "sell", "sold").Bot(bot).Str("how", how).Str("why", how).UInt("n", sold)
            .UInt("copper", earned).Json("items", items + "]").Emit();
    BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "done").Str("how", how).UInt("vendor", vendor->GetEntry())
        .UInt("spawn", st.VendorSpawn).Str("name", vendor->GetName()).UInt("repaired_copper", repaired).UInt("sold", sold)
        .UInt("sold_copper", earned).UInt("left", left).Emit();

    if (std::string_view(how) == "mount")
        return;
    std::lock_guard<std::mutex> lock(_stateMutex);
    Visit& v = _visits[bot->GetGUID()][st.VendorSpawn];
    v.AtMs = getMSTime();
    v.LeftSurplus = left;
    v.LeftRepairCost = leftCost;
}

void BotVendorMgr::EnsureYakGranted(Player* bot)
{
    WorldSession* session = bot->GetSession();
    CollectionMgr* collection = session ? session->GetCollectionMgr() : nullptr;
    if (!collection || bot->HasSpell(YAK_MOUNT_SPELL))
        return;
    // CollectionMgr::AddMount records the mount for the warband (a no-op when it is listed) and teaches
    // the current character through TrinityCore's own path. A session whose login did not teach it
    // (its collection holds the row, the character lacks the spell) is taught by the same call.
    bool const listed = collection->GetAccountMounts().contains(YAK_MOUNT_SPELL);
    collection->AddMount(YAK_MOUNT_SPELL, MOUNT_STATUS_NONE);
    BotEvent("Items", "vendor", "mount_granted").Bot(bot).Str("how", "mount").UInt("spell", YAK_MOUNT_SPELL)
        .Bool("was_listed", listed).Bool("known", bot->HasSpell(YAK_MOUNT_SPELL)).Emit();
}

void BotVendorMgr::EndSummon(Player* bot, BotState& st, char const* phase, char const* why, Creature* vendor)
{
    st.Summoning = false;
    bot->RemoveAurasDueToSpell(YAK_MOUNT_SPELL);
    st.CriticalBackedOff = true;
    bool const done = std::string_view(phase) == "done";
    // A finished trip backs off briefly only when it ended the critical state: one that could not pay the
    // whole bill or left unsellable items behind would otherwise summon the yak again every 30 s.
    bool stillCritical = true;
    if (done)
    {
        uint64 cost = 0;
        uint32 const minPct = MinDurabilityPct(bot, cost);
        stillCritical = minPct <= uint32(sBotConfig->Vendor.CriticalDurabilityPct)
            || bot->GetFreeInventorySlotCount(ItemSearchLocation::Inventory) <= uint32(sBotConfig->Vendor.CriticalFreeSlots);
    }
    st.CriticalBackoffUntilMs = getMSTime() + (done && !stillCritical ? 30000 : CRITICAL_BACKOFF_MS);
    // DoVisit already logged the visit's phase=done; this line is the dismount.
    BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", done ? "dismounted" : phase).Str("how", "mount").Str("why", why)
        .Bool("still_critical", done && stillCritical).UInt("vendor", vendor ? vendor->GetEntry() : 0).Emit();
}

bool BotVendorMgr::BuyBag(Player* bot, Creature* vendor)
{
    uint8 bags = 0;
    uint8 freeSlot = 0;
    for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
    {
        if (bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            ++bags;
        else if (!freeSlot)
            freeSlot = slot;
    }
    if (bags >= WANTED_BAGS || !freeSlot || !vendor->HasNpcFlag(UNIT_NPC_FLAG_VENDOR))
        return false;
    VendorItemData const* items = vendor->GetVendorItems();
    if (!items)
        return false;
    uint32 vslot = items->GetItemCount();
    for (uint32 i = 0; i < items->GetItemCount(); ++i)
        if (VendorItem const* vi = items->GetItem(i); vi && vi->item == BAG_ITEM)
            vslot = i;
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(BAG_ITEM);
    if (vslot == items->GetItemCount() || !proto)
        return false;
    uint64 const before = bot->GetMoney();
    if (!bot->HasEnoughMoney(uint64(proto->GetBuyPrice())))
    {
        BotEvent("Items", "bags", "could_not_afford").Bot(bot).Str("how", "mount").UInt("item", BAG_ITEM)
            .UInt("price", proto->GetBuyPrice()).UInt("money", before).UInt("bags", bags).Emit();
        return false;
    }
    bot->BuyItemFromVendorSlot(vendor->GetGUID(), vslot, BAG_ITEM, 1, INVENTORY_SLOT_BAG_0, freeSlot);
    uint64 const paid = before - std::min(before, bot->GetMoney());
    bool const got = bot->GetItemByPos(INVENTORY_SLOT_BAG_0, freeSlot) != nullptr;
    BotEvent("Items", "bags", got ? "bought" : "buy_failed").Bot(bot).Str("how", "mount").UInt("item", BAG_ITEM)
        .UInt("price", paid).UInt("money_before", before).UInt("money_after", bot->GetMoney()).UInt("slot", freeSlot)
        .UInt("bags", bags + (got ? 1 : 0)).UInt("free_slots", bot->GetFreeInventorySlotCount(ItemSearchLocation::Inventory)).Emit();
    return got;
}

// The critical vendor trip. Called every quest tick while summoning, and from the check interval otherwise.
// @return true while the trip owns the bot.
bool BotVendorMgr::UpdateCritical(Player* bot, BotState& st, uint32 now)
{
    if (st.Summoning)
    {
        Creature* vendor = nullptr;
        if (Vehicle* kit = bot->GetVehicleKit())
            if (Unit* passenger = kit->GetPassenger(YAK_VENDOR_SEAT))
                if (passenger->GetEntry() == YAK_VENDOR_ENTRY)
                    vendor = passenger->ToCreature();
        if (bot->IsInCombat() || bot->IsInFlight() || !bot->m_taxi.empty() || bot->GetTransport())
        {
            EndSummon(bot, st, "abandoned", bot->IsInCombat() ? "combat" : "travel", vendor);
            return false;
        }
        if (vendor && vendor->IsAlive() && bot->HasAura(YAK_MOUNT_SPELL))
        {
            BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "seated").Str("how", "mount")
                .UInt("vendor", vendor->GetEntry()).UInt("ms", now - st.SummonMs).Emit();
            DoVisit(bot, vendor, st, "mount");
            BuyBag(bot, vendor);
            EndSummon(bot, st, "done", "done", vendor);
            return true;
        }
        if (now - st.SummonMs > SUMMON_TIMEOUT_MS)
        {
            EndSummon(bot, st, "abandoned", bot->HasAura(YAK_MOUNT_SPELL) ? "no_passenger" : "not_mounted", nullptr);
            return false;
        }
        return true;
    }

    if (st.CriticalBackedOff && int32(now - st.CriticalBackoffUntilMs) < 0)
        return false;
    if (bot->IsInCombat() || bot->GetVictim() || bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported()
        || bot->IsInFlight() || bot->IsFlying() || !bot->m_taxi.empty() || bot->GetTransport() || bot->GetVehicle()
        || bot->GetVehicleKit() || bot->GetMap()->Instanceable() || bot->IsMounted())
        return false;

    uint32 const critPct = sBotConfig->Vendor.CriticalDurabilityPct;
    uint32 const critFree = sBotConfig->Vendor.CriticalFreeSlots;
    uint64 repairCost = 0, cheapest = 0;
    uint32 const minPct = MinDurabilityPct(bot, repairCost, &cheapest);
    uint32 const freeSlots = bot->GetFreeInventorySlotCount(ItemSearchLocation::Inventory);
    bool const lowDurability = minPct <= critPct;
    // Update has already destroyed the junk no vendor takes; the trip is for what is left.
    bool const fullBags = freeSlots <= critFree;
    if (!lowDurability && !fullBags)
        return false;

    // The yak is an outdoor mount (SPELL_FAILED_ONLY_OUTDOORS indoors): an indoor bot first walks back to its
    // last outdoor spot, else uses the hearthstone; with neither it waits for the next check. Said once per stretch.
    if (!bot->IsOutdoors())
    {
        if (st.HaveOut && !st.OutAbandoned && st.OutMap == bot->GetMapId()
            && bot->GetExactDist2d(st.OutX, st.OutY) <= OUT_SPOT_FRESH_YD)
        {
            BotSteer::Issue issue;
            BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "walk_out").Str("how", "mount")
                .Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
                .Real("to_x", st.OutX).Real("to_y", st.OutY).Real("to_z", st.OutZ)
                .Real("distance", bot->GetExactDist2d(st.OutX, st.OutY)).UInt("durability_pct", minPct).Emit();
            st.WalkingOut = true;
            st.WalkOutMs = now;
            if (!BotSteer::MoveTo(bot, st.OutX, st.OutY, st.OutZ, "vendor_out", &issue) && !issue.Issued)
            {
                AbandonWalkOut(bot, st, "path_failed");
                return TryHearth(bot, st, now, "walk_out_failed");
            }
            return true;
        }
        if (TryHearth(bot, st, now, st.OutAbandoned ? "walk_out_failed" : "no_outdoor_spot"))
            return true;
        if (!st.IndoorsNoted)
        {
            st.IndoorsNoted = true;
            BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "waiting").Str("how", "mount").Str("why", "indoors")
                .UInt("durability_pct", minPct).UInt("free_slots", freeSlots).Emit();
        }
        return false;
    }
    st.IndoorsNoted = false;

    // Work the yak vendor could do: affordable repair, surplus to sell, a bag to buy.
    std::vector<Item*> surplus;
    BotLootMgr::CollectSurplus(bot, surplus);
    uint8 bags = 0;
    for (uint8 slot = INVENTORY_SLOT_BAG_START; slot < INVENTORY_SLOT_BAG_END; ++slot)
        if (bot->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            ++bags;
    ItemTemplate const* bagProto = sObjectMgr->GetItemTemplate(BAG_ITEM);
    bool const repairWork = lowDurability && cheapest && bot->HasEnoughMoney(cheapest);
    bool const bagWork = bags < WANTED_BAGS && bagProto && bot->HasEnoughMoney(uint64(bagProto->GetBuyPrice()));
    if (!repairWork && surplus.empty() && !bagWork)
    {
        st.CriticalBackedOff = true;
        st.CriticalBackoffUntilMs = now + CRITICAL_BACKOFF_MS;
        BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "could_not_afford").Str("how", "mount").UInt("durability_pct", minPct)
            .UInt("free_slots", freeSlots).UInt("repair_copper", repairCost).UInt("money", bot->GetMoney()).Emit();
        return false;
    }

    EnsureYakGranted(bot);
    if (!bot->HasSpell(YAK_MOUNT_SPELL))
    {
        st.CriticalBackedOff = true;
        st.CriticalBackoffUntilMs = now + CRITICAL_BACKOFF_MS;
        BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "refused").Str("how", "mount").Str("why", "yak_not_known").Emit();
        return false;
    }

    BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "critical").Str("how", "mount").UInt("durability_pct", minPct)
        .UInt("free_slots", freeSlots).UInt("repair_copper", repairCost).UInt("sellable", surplus.size()).UInt("bags", bags).Emit();
    if (bot->isMoving())
        bot->StopMoving();
    SpellCastResult const result = bot->CastSpell(bot, YAK_MOUNT_SPELL, TRIGGERED_NONE);
    if (result != SPELL_CAST_OK)
    {
        st.CriticalBackedOff = true;
        st.CriticalBackoffUntilMs = now + CRITICAL_BACKOFF_MS;
        BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "refused").Str("how", "mount")
            .Str("why", "cast_refused").UInt("result", uint32(result)).Bool("outdoors", bot->IsOutdoors())
            .Bool("silenced", bot->IsSilenced(SPELL_SCHOOL_MASK_ALL)).Emit();
        return false;
    }
    st.Summoning = true;
    st.SummonMs = now;
    return true;
}

void BotVendorMgr::AbandonWalkOut(Player* bot, BotState& st, char const* why)
{
    st.WalkingOut = false;
    st.OutAbandoned = true;
    if (bot->isMoving())
        bot->StopMoving();
    BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "walk_out_abandoned").Str("how", "mount").Str("why", why).Emit();
}

// The walk back to the last outdoor spot. @return true while it owns the bot.
bool BotVendorMgr::UpdateWalkOut(Player* bot, BotState& st, uint32 now)
{
    if (bot->IsOutdoors())
    {
        st.WalkingOut = false;
        st.OutAbandoned = false;
        BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "walked_out").Str("how", "mount").UInt("ms", now - st.WalkOutMs)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).Emit();
        if (bot->isMoving())
            bot->StopMoving();
        st.CriticalBackedOff = false;
        return UpdateCritical(bot, st, now);
    }
    bool const busy = bot->IsInFlight() || !bot->m_taxi.empty() || bot->GetTransport() || bot->GetVehicle();
    if (bot->IsInCombat() || busy)
    {
        AbandonWalkOut(bot, st, bot->IsInCombat() ? "combat" : "travel");
        return false;
    }
    if (bot->GetMapId() != st.OutMap)
    {
        AbandonWalkOut(bot, st, "map_changed");
        return false;
    }
    if (now - st.WalkOutMs > WALK_OUT_TIMEOUT_MS)
    {
        AbandonWalkOut(bot, st, "timeout");
        return false;
    }
    if (bot->GetMotionMaster()->GetCurrentMovementGeneratorType(MOTION_SLOT_ACTIVE) != POINT_MOTION_TYPE)
    {
        BotSteer::Issue issue;
        bool const arrived = bot->GetExactDist2d(st.OutX, st.OutY) < 1.5f;
        if (arrived || (!BotSteer::MoveTo(bot, st.OutX, st.OutY, st.OutZ, "vendor_out", &issue) && !issue.Issued && !bot->isMoving()))
        {
            AbandonWalkOut(bot, st, arrived ? "arrived_still_indoors" : "path_failed");
            return false;
        }
    }
    return true;
}

// Cast the Hearthstone (the island escape's cast). @return true when the cast started.
bool BotVendorMgr::TryHearth(Player* bot, BotState& st, uint32 now, char const* why)
{
    Item* stone = bot->GetItemByEntry(BotIds::HEARTHSTONE_ITEM);
    SpellInfo const* spell = sSpellMgr->GetSpellInfo(BotIds::HEARTHSTONE_SPELL, DIFFICULTY_NONE);
    if (!stone || !spell || !bot->GetSpellHistory()->IsReady(spell, stone->GetEntry()))
        return false;
    if (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED))
        BotTravelMgr::Dismount(bot);
    bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
    bot->StopMoving();
    SpellCastResult const r = bot->CastSpell(bot, BotIds::HEARTHSTONE_SPELL, CastSpellExtraArgs(TRIGGERED_NONE).SetCastItem(stone));
    BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "hearth").Str("how", "hearth").Str("why", why)
        .UInt("result", uint32(r)).UInt("map", bot->GetMapId()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Emit();
    if (r != SPELL_CAST_OK)
        return false;
    st.Hearthing = true;
    st.HearthMs = now;
    st.HearthMap = bot->GetMapId();
    st.HearthX = bot->GetPositionX();
    st.HearthY = bot->GetPositionY();
    return true;
}

// The hearthstone's cast and landing, then the summon outdoors or the walk to the nearest repair vendor.
bool BotVendorMgr::UpdateHearth(Player* bot, BotState& st, uint32 now)
{
    if (bot->IsBeingTeleported())
        return true;
    // At the bind point, not merely away from where the cast began: a death on the way moves the bot too.
    bool const landed = bot->GetMapId() == bot->m_homebind.GetMapId() && bot->GetExactDist2d(bot->m_homebind) <= HEARTH_BIND_YD
        && (bot->GetMapId() != st.HearthMap || bot->GetExactDist2d(st.HearthX, st.HearthY) > 30.0f);
    if (!landed)
    {
        if (now - st.HearthMs > HEARTH_LAND_TIMEOUT_MS || (!bot->HasUnitState(UNIT_STATE_CASTING) && now - st.HearthMs > 3000))
        {
            st.Hearthing = false;
            st.CriticalBackedOff = true;
            st.CriticalBackoffUntilMs = now + CRITICAL_BACKOFF_MS;
            BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "abandoned").Str("how", "hearth").Str("why", "cast_interrupted").Emit();
            return false;
        }
        return true;
    }
    // The outdoor flag is refreshed by the map update after the landing (it reads false on the first tick even
    // in the open): judge it once it has had HEARTH_SETTLE_MS to settle.
    if (!st.HearthLandedMs)
    {
        st.HearthLandedMs = now ? now : 1;
        BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "hearthed").Str("how", "hearth").UInt("map", bot->GetMapId())
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .UInt("ms", now - st.HearthMs).Emit();
    }
    if (!bot->IsOutdoors() && now - st.HearthLandedMs < HEARTH_SETTLE_MS)
        return true;
    st.HearthLandedMs = 0;
    st.Hearthing = false;
    st.HaveOut = false;
    st.CriticalBackedOff = false;
    st.NextCheckMs = now + CHECK_INTERVAL_MS;
    if (bot->IsOutdoors())
        return UpdateCritical(bot, st, now);

    float dist = 0.0f;
    Spawn const* hit = FindNearest(bot, true, &dist);
    Creature* vendor = hit && dist <= HEARTH_VENDOR_RANGE ? bot->FindNearestCreature(hit->Entry, HEARTH_VENDOR_RANGE + 30.0f) : nullptr;
    if (!vendor)
    {
        BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "abandoned").Str("how", "hearth").Str("why", "no_repair_vendor").Emit();
        return false;
    }
    st.Walking = true;
    st.WalkHow = "hearth";
    st.Vendor = vendor->GetGUID();
    st.VendorSpawn = hit->Guid;
    st.StartMs = now;
    BotEvent("Items", "vendor", "visit").Bot(bot).Str("phase", "detour").Str("how", "hearth").UInt("vendor", hit->Entry)
        .UInt("spawn", hit->Guid).Str("name", vendor->GetName()).Real("distance", dist).Emit();
    BotSteer::MoveTo(bot, vendor->GetPositionX(), vendor->GetPositionY(), vendor->GetPositionZ(), "vendor");
    return true;
}
