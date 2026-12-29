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


#ifndef TRINITYCORE_BOT_VENDOR_MGR_H
#define TRINITYCORE_BOT_VENDOR_MGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Creature;
class Player;
struct Position;

/// Vendor index and the opportunistic vendor visit of server-side bots (design after Voidspark Playerbot V2's RepairVendorIndex and
/// VendorRules, own code).
///
/// `Load` indexes every `creature` spawn whose template (or spawn override) npcflag
/// has VENDOR or REPAIR, by map. `Update` is called from the quest tick between
/// guide steps: a bot out of combat with work for a friendly vendor inside
/// `Bot.Vendor.DetourRange` walks to it and repairs (`DurabilityRepairAll` with the
/// reputation discount, paid from its money) and sells the `BotLootMgr` surplus as a
/// real vendor sale (`Player::SellItemToVendor`, the buyback slot included).
///
/// The detour is chosen against where the bot is going (`heading`: the routed hop's
/// walk destination, or the step's own point): only a vendor whose detour costs at
/// most a third of the range over the straight walk is taken, so a bot crossing a
/// town of vendors is not pulled back and forth by whichever is nearest each check.
/// A patrolling vendor (a spawn with a movement type) is not indexed for the visit:
/// its spawn point says nothing about where it walks.
class TC_GAME_API BotVendorMgr
{
public:
    static BotVendorMgr* instance();

    BotVendorMgr(BotVendorMgr const&) = delete;
    BotVendorMgr& operator=(BotVendorMgr const&) = delete;

    /// Grand Expedition Yak: the critical-trip mount. Its seat-1 passenger (Cousin Slowhands 62822) is the vendor.
    static constexpr uint32 YAK_MOUNT_SPELL = 122708;

    struct Spawn
    {
        ObjectGuid::LowType Guid = 0;
        uint32 Entry = 0;
        uint32 Map = 0;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
        uint32 Faction = 0;
        bool Repair = false;
        bool Moves = false;     // MovementType != IDLE: it patrols or wanders
    };

    /// Build the index from the world DB; logs `Bot vendor index: ...`.
    void Load();

    /// Whether any repair vendor is spawned on the map.
    bool HasRepairVendor(uint32 mapId) const;

    /// Nearest same-map spawn the bot is not hostile to (repair-capable only when
    /// `wantRepair`) and stationary, or null. `distance` receives the 2D distance. With
    /// `heading`, only a spawn whose detour (bot -> vendor -> heading, less bot ->
    /// heading) is at most `budget` yards counts, and the smallest detour wins;
    /// `detour` receives it.
    Spawn const* FindNearest(Player const* bot, bool wantRepair, float* distance = nullptr,
        Position const* heading = nullptr, float budget = 0.0f, float* detour = nullptr) const;

    /// One quest-tick step. `heading`: where the bot's movement is going, when known.
    /// @return true while the visit owns the bot's movement.
    bool Update(Player* bot, Position const* heading = nullptr);

    /// The critical trip's yak is cast and its vendor not yet seated: the trip owns the bot's mount and movement.
    bool IsSummoning(Player const* bot) const;

    /// The bot's entry in BotMgr::LogoutBot's teardown list: its visit state (a walk, a yak summon, a
    /// walk-out or a hearth in progress) and its visit history. A relog starts with no visit.
    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (`_state`, `_visits`); \a kept receives the
    /// kept-tagged ones (none). Under `_stateMutex`.
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

private:
    BotVendorMgr() = default;

    struct BotState
    {
        uint32 NextCheckMs = 0;
        bool Walking = false;
        ObjectGuid Vendor;
        ObjectGuid::LowType VendorSpawn = 0;
        uint32 StartMs = 0;
        ObjectGuid::LowType PassedSpawn = 0; // the last vendor logged as off the way (one line per vendor)
        bool Summoning = false;     // the yak was cast; waiting for the seated vendor
        uint32 SummonMs = 0;
        uint32 CriticalBackoffUntilMs = 0;
        bool CriticalBackedOff = false;
        bool IndoorsNoted = false;  // the critical trip's "waiting indoors" line was logged for this stretch
        // Last outdoor ground spot (recorded at each vendor check), the walk-out toward it and the hearthstone escape.
        bool HaveOut = false;
        uint32 OutMap = 0;
        float OutX = 0.0f, OutY = 0.0f, OutZ = 0.0f;
        bool WalkingOut = false;
        uint32 WalkOutMs = 0;
        bool OutAbandoned = false;  // the walk-out failed this indoor stretch: the hearthstone is next
        bool Hearthing = false;     // the hearthstone was cast; waiting for the landing
        uint32 HearthMs = 0;
        uint32 HearthMap = 0;
        float HearthX = 0.0f, HearthY = 0.0f;
        uint32 HearthLandedMs = 0;  // first tick after the landing (0 = not landed yet)
        std::string WalkHow = "vendor"; // DoVisit's `how` for the current walk
    };
    struct Visit
    {
        uint32 AtMs = 0;
        uint32 LeftSurplus = 0;     // sellable items the visit left behind
        uint64 LeftRepairCost = 0;  // repair cost the visit left behind
        bool Unreachable = false;   // the vendor could not be reached in 3D: no revisit within REVISIT_MS
    };

    void DoVisit(Player* bot, Creature* vendor, BotState& st, char const* how = "vendor");
    bool UpdateCritical(Player* bot, BotState& st, uint32 now);
    bool UpdateWalkOut(Player* bot, BotState& st, uint32 now);
    bool UpdateHearth(Player* bot, BotState& st, uint32 now);
    bool TryHearth(Player* bot, BotState& st, uint32 now, char const* why);
    void AbandonWalkOut(Player* bot, BotState& st, char const* why);
    void EndSummon(Player* bot, BotState& st, char const* phase, char const* why, Creature* vendor);
    bool BuyBag(Player* bot, Creature* vendor);
    void EnsureYakGranted(Player* bot);

    // _byMap is built once in Load() at startup and only read afterwards: no lock.
    std::unordered_map<uint32, std::vector<Spawn>> _byMap;
    mutable std::mutex _stateMutex; // guards _state and _visits (map-update threads)
    std::unordered_map<ObjectGuid, BotState> _state;   // bot-state: teardown BotVendorMgr::StopBot
    std::unordered_map<ObjectGuid, std::unordered_map<ObjectGuid::LowType, Visit>> _visits;   // bot-state: kept _stateMutex the 10-minute revisit guard (an unreachable vendor), outlives a step relog and expires by time
};

#define sBotVendorMgr BotVendorMgr::instance()

#endif
