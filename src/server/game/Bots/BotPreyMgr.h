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

#ifndef TRINITY_BOTPREYMGR_H
#define TRINITY_BOTPREYMGR_H

#include "Define.h"
#include "ObjectGuid.h"
#include "Position.h"
#include "PreyHuntMgr.h"
#include <array>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Creature;
class Player;
class Unit;

/// The `BotGoal::Prey` controller: a bot plays whole Prey hunts as a player does, one after the other. The hunt itself - its
/// stage, its progress, its objects - is read from PreyHuntMgr every tick, so a bot that logs in with a hunt in its quest log
/// goes on where the hunt stands; the State here holds only the clocks, the choices and the failures of this session.
///
///   to_table   travel to the Hunt Table
///   table      open it, take the offered hunt whose zone is reached fastest
///   no_offer   nothing to take, or the accept was refused: wait beside the table, then look again
///   to_zone    travel to the hunting ground, around the target's crystal point
///   hunting    use the hunt's objects (the wounded prey and the ambush trail first, they expire); with none near, fight
///              ordinary enemies, whose fights draw ambushes; move to another spot when nothing comes
///   to_crystal travel to the crystal
///   rest       full health and a ready bot
///   challenge  use the crystal and wait for the target
///   fight      the target; a lost fight goes back to to_crystal, the third one drops the hunt
///   to_portal  walk to the portal the kill opened and use it
///   to_sanctum no portal, or one that is gone: travel to the Hunt Table's room
///   turn_in    complete the quest from the quest log in the Sanctum, or where the bot stands when it cannot get there
///
/// The hunt is played around its crystal point, or around the area of an active world quest of the zone when that quest is worth
/// the way (ChooseWorldQuest): the bot then kills the quest's creatures, uses the hunt's objects beside its way, and stays there for
/// the rest of the hunt.
///
/// The fights, the rest between them, the loot, the death recovery and the travel are the bot's own layers
/// (BotQuestMgr::UpdateGoalLayers, GoalTravel). Every phase has a time limit that writes `Prey.phase.timeout` with what the
/// bot was doing. Events: `Prey.phase.end` (a phase and its ms), `Prey.phase.timeout`, `Prey.table.*`, `Prey.object.*`,
/// `Prey.spot.moved`, `Prey.world_quest.*`, `Prey.portal.*`, `Prey.sanctum.arrived`, `Prey.reward.*`, `Prey.travel.failed`, `Prey.fight.*`, `Prey.hunt.*` (start, death, done, dropped, with the ms per phase).
class TC_GAME_API BotPreyMgr
{
public:
    static BotPreyMgr* instance();

    BotPreyMgr(BotPreyMgr const&) = delete;
    BotPreyMgr& operator=(BotPreyMgr const&) = delete;

    /// One goal tick for \a bot, alive or not. \a nextActionMs: when the next call is due. With \a wantedCredit only hunts whose
    /// target gives that kill credit are taken; false when the table offers none of them that the bot can take.
    bool UpdateBot(Player* bot, uint32* nextActionMs, uint32 wantedCredit = 0);

    void StopBot(ObjectGuid guid);
    /// How many teardown-tagged members still hold \a guid (`_entries`); \a kept receives the kept-tagged ones (none).
    std::size_t CountBotState(ObjectGuid guid, std::size_t& kept) const;

    /// \a bot was killed by \a killer (may be null: the environment). Counted by the bot's next tick.
    void NoteBotKilled(Player const* bot, Unit const* killer);

private:
    BotPreyMgr() = default;

    enum class Phase : uint8
    {
        None,
        ToTable,
        Table,
        NoOffer,
        ToZone,
        Hunting,
        ToCrystal,
        Rest,
        Challenge,
        Fight,
        ToPortal,
        ToSanctum,
        TurnIn,
        Max
    };

    struct PhaseInfo
    {
        char const* Name;
        uint32 LimitMs;
    };
    static PhaseInfo const& GetPhaseInfo(Phase phase);

    struct Death
    {
        uint32 KillerEntry = 0;
        std::string KillerName;
    };

    struct State
    {
        Phase Current = Phase::None;
        uint32 WantedCredit = 0;                // the kill credit a hunt has to give, 0 = any hunt
        uint32 PhaseStartMs = 0;
        std::string Doing;                      // what the last tick did, the reason a timeout reports
        uint32 LastTickMs = 0;

        // The hunt under way (HuntQuest 0 = none).
        uint32 HuntQuest = 0;
        uint32 HuntKey = 0;                     // counts the hunts of this session
        uint32 HuntStartMs = 0;
        bool HuntResumed = false;
        std::array<uint32, size_t(Phase::Max)> HuntPhaseMs = { };
        uint32 HuntDeaths = 0;
        uint32 HuntTimeouts = 0;
        uint32 FightsLost = 0;
        uint32 TravelFailures = 0;
        uint32 Progress = 0;
        uint32 ProgressMs = 0;                  // when the progress last rose or the bot last moved to another spot

        uint32 WaitUntilMs = 0;                 // no travel or table before this
        std::unordered_map<uint32, uint32> RefusedUntilMs;  // quest -> when it may be taken again

        Position Spot;                          // the hunting spot
        bool HasSpot = false;                   // the bot is on its way to it
        ObjectGuid SpotEnemy;                   // the enemy the spot was chosen for
        uint32 SpotLookMs = 0;                  // when the next look for one is due
        uint32 RoomSearches = 0;                // left of the search for a spot traps fit around
        uint32 RoomPasses = 0;                  // the placement tests the bot's place has to pass to be one
        Position RoomPlace;                     // where the bot last asked
        ObjectGuid Object;                      // the hunt object the bot goes to
        uint32 ObjectMs = 0;                    // the time spent on it, fights and rests not counted
        uint32 ObjectUses = 0;
        uint32 ObjectUseMs = 0;
        Optional<Position> ObjectStand;         // where the bot stands to use it
        std::unordered_set<ObjectGuid> SkippedObjects;      // given up on in this hunt; bot-state: owner State

        Optional<WorldLocation> Ground;         // where the hunt is played, the crystal point when unset
        uint32 WorldQuest = 0;                  // the world quest the bot does for the hunt
        uint32 WorldQuestMs = 0;                // when it was chosen, then when the bot got it
        bool WorldQuestStarted = false;         // it was in the quest log
        uint32 WorldQuestLimitMs = 0;
        uint32 WorldQuestAwayMs = 0;            // since when the hunting bot has not had it
        uint32 WorldQuestProgress = 0;          // the hunt's progress when the bot got it
        uint32 WorldQuestsDone = 0;             // in this hunt
        uint32 WorldQuestLookMs = 0;            // when the next look for one is due
        std::unordered_set<uint32> SkippedWorldQuests;      // given up on in this hunt
        uint32 PaceMs = 0;                      // hunting without a world quest, over the hunts of this session ...
        uint32 PaceProgress = 0;                // ... and the progress it gave

        uint32 SlainMs = 0;                     // when the bot's tick first saw the target dead
        bool UsedPortal = false;
        bool RewardShown = false;               // the reward window is open on a self-bot's client
    };

    struct Entry
    {
        State BotState;
        std::vector<Death> Deaths;
    };

    void UpdateState(Player* bot, State& state, std::vector<Death> const& deaths, uint32* nextActionMs);
    void SelectPhase(Player* bot, State& state, Optional<Prey::HuntStatus> const& status, uint32 elapsed, uint32 now);
    void Enter(Player* bot, State& state, Phase phase, char const* why, uint32 now);
    void StartHunt(Player* bot, State& state, Prey::HuntStatus const& status, uint32 now);
    void EndHunt(Player* bot, State& state, char const* result, uint32 now);
    void DropHunt(Player* bot, State& state, char const* why, uint32 now);
    void HandleTimeout(Player* bot, State& state, uint32 now);

    void DoToTable(Player* bot, State& state, uint32 now);
    void DoTable(Player* bot, State& state, uint32 now);
    void DoToZone(Player* bot, State& state, Prey::HuntStatus const& status, uint32 now);
    void DoHunting(Player* bot, State& state, Prey::HuntStatus const& status, Prey::HuntObject const* object, Creature const* questCreature,
        uint32 elapsed, uint32 now);
    /// The fight starts with the target's arrival; a bot that got away from the crystal goes back to it.
    void CheckCrystalPhase(Player* bot, State& state, Prey::HuntStatus const& status, bool targetUp, uint32 now);
    void DoCrystal(Player* bot, State& state, Prey::HuntStatus const& status, std::vector<Prey::HuntObject> const& objects, uint32 now);

    /// The way from the slain target to the reward. True when the tick is used up.
    bool UpdateReturn(Player* bot, State& state, uint32 now);
    bool DoToPortal(Player* bot, State& state, uint32 now);
    bool DoTurnIn(Player* bot, State& state, uint32 now);
    void EnterTurnIn(Player* bot, State& state, char const* why, uint32 now);

    bool Travel(Player* bot, State& state, WorldLocation const& dest, float arrivalYd, uint32 now);
    Prey::HuntObject const* SelectObject(Player* bot, State& state, Prey::HuntTarget const& target, std::vector<Prey::HuntObject> const& objects) const;
    /// Takes an active world quest of the zone, and its area as the hunt's ground, when its progress would take the bot longer to
    /// get from the hunt's objects than the way to the area and the kills the quest still needs.
    void ChooseWorldQuest(Player* bot, State& state, Prey::HuntStatus const& status, uint32 now) const;
    /// Turns the chosen world quest in, or gives it up.
    void UpdateWorldQuest(Player* bot, State& state, uint32 now);
    void EndWorldQuest(Player* bot, State& state, char const* result, uint32 now);
    /// The nearest creature of the chosen world quest, none when \a object is used first.
    Creature* SelectWorldQuestCreature(Player* bot, State const& state, Prey::HuntObject const* object) const;
    static bool ReturnsToWorldQuest(Player const* bot, State const& state, Prey::HuntObject const& object);
    static WorldLocation const& GroundPoint(State const& state, Prey::HuntTarget const& target);

    /// Walks to \a object and uses it. False while it is on the way or the use is not due.
    bool ReachAndUse(Player* bot, State& state, Prey::HuntObject const& object, uint32 now);
    bool PickSpot(Player* bot, State& state, Prey::HuntTarget const& target) const;
    void PickEnemySpot(Player* bot, State& state, Prey::HuntTarget const& target, uint32 now) const;
    void SkipObject(Player* bot, State& state, Prey::HuntObject const& object, char const* why) const;

    mutable std::mutex _entriesMutex;
    // bot-state: teardown BotPreyMgr::StopBot
    std::unordered_map<ObjectGuid, Entry> _entries;     // guarded by _entriesMutex
};

#define sBotPreyMgr BotPreyMgr::instance()

#endif
