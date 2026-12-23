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

#ifndef TRINITYCORE_PREY_HUNT_MGR_H
#define TRINITYCORE_PREY_HUNT_MGR_H

#include "Define.h"
#include "Duration.h"
#include "ObjectGuid.h"
#include "Optional.h"
#include "Position.h"
#include <array>
#include <memory>
#include <shared_mutex>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Creature;
class GameObject;
class Player;
class WorldObject;
class Quest;

// A Prey hunt: a target taken at the Hunt Table, lured out by activities in its zone and killed at its crystal.
// The state of a hunt is the hunter's character data elements, which the client's crystal and the PlayerConditions
// read and the core saves; this manager keeps only the objects that stand in the world for a hunter.
namespace Prey
{
enum class HuntDifficulty : uint8
{
    Normal      = 1,
    Hard        = 2,
    Nightmare   = 3
};

enum class Stage : uint8
{
    None        = 0,
    Hunting     = 1,    // the crystal fills
    Revealed    = 2,    // the target waits at its crystal
    Slain       = 3     // the quest can be turned in
};

enum class Activity : uint8
{
    RareKill,
    Treasure,
    WorldQuest,
    CoalescingAnguish,
    TrapDisarmed,
    RemnantOfAnguish,
    AmbushSurvived,
    Riposte,
    Max
};

enum class ObjectType : uint8
{
    CoalescingAnguish,  // creature: spellclick (Empower Anguish) summons CoalescedAnguish
    CoalescedAnguish,   // creature: kill it
    Trap,               // creature: spellclick (Attempting to Disarm Trap); walking into it springs it
    Remnant,            // gameobject: open it
    Ambusher,           // creature: survive it, it flees at half its health
    AmbushTrail,        // creature: walk into it, the wounded prey appears
    WoundedPrey,        // creature: spellclick (Riposte)
    Crystal,            // creature: spellclick (Astalor's Challenge) starts the final fight
    Target              // creature: kill it
};

// When Astalor speaks to the hunter
enum class LineEvent : uint8
{
    Accepted    = 0,
    Revealed    = 1,
    TurnedIn    = 2,
    Max
};

struct HuntZone
{
    uint8 Zone = 0;
    uint32 MapId = 0;
    uint32 AreaId = 0;
    float KillAnguishChance = 0.0f;     // percent of kills that leave a Minor Coalescing Anguish
};

struct HuntTarget
{
    uint32 QuestId = 0;
    uint8 Zone = 0;
    HuntDifficulty Difficulty = HuntDifficulty::Normal;
    uint8 TargetIndex = 0;
    WorldLocation Crystal;
    uint32 CrystalEntry = 0;
    uint32 TargetEntry = 0;
    uint32 AmbusherEntry = 0;
    uint32 TrapEntry = 0;
};

struct HuntValues
{
    uint32 MaxProgress = 0;
    std::array<uint32, size_t(Activity::Max)> Progress = { };
    uint32 AmbushLost = 0;
    float AmbushChance = 0.0f;
    float TrapAmbushChance = 0.0f;
    float TrapDamage = 0.0f;
    float DisarmedTrapChance = 0.0f;
    uint32 ObjectCount = 0;
    Seconds ObjectInterval = 0s;
    float ObjectMinDistance = 0.0f;
    float ObjectMaxDistance = 0.0f;
    uint32 RemnantCurrency = 0;
};

// Why one try of the placement test put a trap or a crystal nowhere
enum class PlaceRefusal : uint8
{
    None = 0,
    NoGround,
    Water,
    Slope,
    NoPath,
    LongPath,
    Max
};

// What a hunter's hunt looks like at one moment
struct HuntStatus
{
    HuntTarget const* Target = nullptr;
    HuntZone const* Zone = nullptr;
    Prey::Stage Stage = Prey::Stage::None;
    uint32 Progress = 0;
    uint32 MaxProgress = 0;
};

struct HuntObject
{
    ObjectType Type = ObjectType::CoalescingAnguish;
    ObjectGuid Guid;
    Position Pos;
};
}

class TC_GAME_API PreyHuntMgr
{
    PreyHuntMgr();
    ~PreyHuntMgr();

public:
    PreyHuntMgr(PreyHuntMgr const&) = delete;
    PreyHuntMgr(PreyHuntMgr&&) = delete;
    PreyHuntMgr& operator=(PreyHuntMgr const&) = delete;
    PreyHuntMgr& operator=(PreyHuntMgr&&) = delete;

    static PreyHuntMgr* Instance();

    void LoadFromDB();
    std::vector<Prey::HuntTarget> const& GetTargets() const { return _targets; }
    Prey::HuntValues const& GetValues(Prey::HuntTarget const& target) const;
    // One try of the test that places traps and crystals around a hunter standing at origin, with the map, phase and path
    // finding of hunter. place is set when the result is None; nothing in the world changes.
    static Prey::PlaceRefusal TryPlace(WorldObject const* hunter, Position const& origin, Prey::HuntValues const& values, Position& place);
    // Writes the Hunt Table's offers of the current rotation period into their world states
    void UpdateOffers();

    // Hunt Table
    bool OpenHuntTable(Player* player, Creature* table);
    bool IsAtHuntTable(Player const* player) const;
    // False once the player closed the map or walked away; the validation aura is then gone
    bool UpdateHuntTable(Player* player, Creature const* table);
    std::vector<Prey::HuntTarget const*> GetOffers() const;
    // Whether the Hunt Table's map shows the player the hunt: AdventureMapPOI.db2 asks for its unlocked difficulty and more
    static bool IsShownOnMap(Player const* player, uint32 questId);
    // Checked for every hunt quest taken from the adventure map; false also once the weekly cap is reached
    bool CanAcceptHunt(Player const* player, uint32 questId) const;
    // What the client's CMSG_ADVENTURE_MAP_START_QUEST does; refused away from the table
    bool AcceptHunt(Player* player, uint32 questId);

    // The hunter's own hunt. The thread that updates the hunter calls these.
    bool HasActiveHunt(Player const* player) const { return GetActiveTarget(player) != nullptr; }
    Prey::HuntTarget const* GetActiveTarget(Player const* player) const;
    Optional<Prey::HuntStatus> GetHuntStatus(Player const* player) const;
    std::vector<Prey::HuntObject> GetHuntObjects(Player const* player) const;
    bool IsInHuntZone(Player const* player) const;
    static bool IsInZone(Prey::HuntZone const& zone, WorldLocation const& place);
    bool IsAmbushed(Player const* player) const;

    // The account has a hunt difficulty: To the Sanctum!, the last quest before the Hunt Table, gives Normal
    static bool IsUnlocked(Player const* player);
    // The hunts of the Hunt Table ask for the completed Midnight campaign
    static bool IsCampaignComplete(Player const* player);

    // Another quest asks for the targets of some hunts by the kill credit of their creatures
    static bool GivesKillCredit(Prey::HuntTarget const& target, uint32 creditEntry);
    bool IsHuntKillCredit(uint32 creditEntry) const;

    // Staging: the Hunt Table offers this hunt until UpdateOffers runs again; false when the target has no row in the zone
    bool OfferHunt(uint32 questId, uint8 zone) const;
    // Staging: false without a hunt whose target still hides
    bool SetHuntProgress(Player* player, uint32 progress);

    // Opens the reward window of a slain target's quest on the hunter's client, as the quest tracker's "Click to complete quest" does
    bool OfferReward(Player* player);
    // Takes the reward, as the window's "Complete Quest" does
    bool CompleteHunt(Player* player);

    // The portal to Astalor's Sanctum the hunter's last kill opened; null once it is used up, expired or out of sight
    GameObject* GetPortal(Player const* player) const;

    // Events of the hunt
    bool IsHuntQuest(uint32 questId) const { return _questIds.contains(questId); }
    void OnQuestStatusChange(Player* player, uint32 questId);
    void OnLogin(Player* player);
    void OnLogout(Player* player);
    void OnCreatureKill(Player* killer, Creature* killed);
    void OnChestOpened(Player* player, GameObject const* chest);
    void OnObjectUsed(Player* player, Creature* object, uint32 spellId);
    void OnRemnantUsed(Player* player, GameObject* remnant);
    // An ambusher at half its health flees instead of dying: takes the damage below the threshold away. True when it flees.
    bool OnAmbusherDamaged(Creature* ambusher, uint32& damage);

private:
    // The world state that carries a target's offer to the client's adventure map, and its value for the target's zone and difficulty
    static int32 GetOfferWorldState(Prey::HuntTarget const& target);
    static int32 GetOfferValue(Prey::HuntTarget const& target);

    struct Hunt;
    class UpdateEvent;

    std::shared_ptr<Hunt> GetHunt(Player const* player) const;
    Prey::HuntZone const* GetZone(uint8 zone) const;

    void StartHunt(Player* player, Prey::HuntTarget const& target);
    void ResumeHunt(Player* player);
    void ResetHunt(Player* player);
    void Schedule(Player* player, std::shared_ptr<Hunt> const& hunt) const;
    void RemoveObjects(Player* player, Hunt& hunt) const;

    // Starts one of the event's conversations for the hunter alone
    void SayLine(Player* player, Prey::HuntTarget const& target, Prey::LineEvent event) const;
    // The banner "Prey Defeated" with the time since the hunt was accepted
    void ShowDefeatedBanner(Player* player, time_t acceptTime) const;

    void AddProgress(Player* player, Hunt& hunt, Prey::Activity activity);
    void SetProgress(Player* player, Hunt& hunt, uint32 progress, std::string_view cause);
    void Reveal(Player* player, Hunt& hunt);

    void Update(Player* player, Hunt& hunt);
    void UpdateTorments(Player* player, Prey::HuntStatus const& status) const;
    void RemoveTorments(Player* player) const;
    void UpdateHunting(Player* player, Hunt& hunt);
    void UpdateAmbush(Player* player, Hunt& hunt);
    void UpdateFinalFight(Player* player, Hunt& hunt);
    // Portals open near the hunter after a kill from this Preyhunter's Journey rank on; a dead hunter's waits for its return
    void SchedulePortal(Player* player, uint32 mapId, Milliseconds delay) const;
    void OpenPortal(Player* player) const;
    void SpawnActivity(Player* player, Hunt& hunt);
    void LeaveCoalescingAnguish(Player* player, Hunt& hunt, Creature const* killed) const;
    void SpawnRemnant(Player* player, Hunt& hunt, Position const& pos) const;
    void SpringTrap(Player* player, Hunt& hunt, ObjectGuid trapGuid);
    void StartAmbush(Player* player, Hunt& hunt, std::string_view cause);

    std::vector<Prey::HuntZone> _zones;
    std::vector<Prey::HuntTarget> _targets;
    std::unordered_map<uint8, Prey::HuntValues> _values;
    std::unordered_set<uint32> _questIds;
    struct Line
    {
        uint8 TargetIndex = 0;      // 0: every target
        Prey::LineEvent Event = Prey::LineEvent::Accepted;
        uint32 ConversationId = 0;
    };
    std::vector<Line> _lines;

    mutable std::shared_mutex _huntsLock;
    std::unordered_map<ObjectGuid, std::shared_ptr<Hunt>> _hunts;
    // Chests counted for the running hunt of a hunter who is logged out
    std::unordered_map<ObjectGuid, GuidUnorderedSet> _openedChests;
};

#define sPreyHuntMgr PreyHuntMgr::Instance()

#endif // TRINITYCORE_PREY_HUNT_MGR_H
