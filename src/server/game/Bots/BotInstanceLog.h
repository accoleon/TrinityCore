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

#ifndef TRINITYCORE_BOT_INSTANCE_LOG_H
#define TRINITYCORE_BOT_INSTANCE_LOG_H

#include "Define.h"
#include "ObjectGuid.h"
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>

class Aura;
class AuraApplication;
class Creature;
class InstanceMap;
class Player;
class Unit;
enum class EvadeReason;

/**
 * BotInstanceLog: what the event log records about an instance rather than about one bot (BotEventLog's tables).
 *
 *   member_sample    every player of the instance each MEMBER_SAMPLE_MS: position, facing, health, moving, casting, target
 *   creature_sample  every creature in combat with one of them each CREATURE_SAMPLE_MS: the same, and whether it is a boss
 *   creature_combat  one row per creature and fight: when it began and ended, and what ended it
 *   member_aura      every beneficial aura of a player that comes, changes its stacks or goes, passive ones left out
 *   keystone_run, keystone_member   one row per keystone run from its timer's start to its end, and who ran it
 *
 * and `Group.pull.stand_reason`, the reason the run's puller stands, on each change.
 *
 * An instance map owns one while the log is on (Map::GetBotInstanceLog); it records nothing while no bot is in the
 * instance. Every call comes from the map's own update, the closes at the map's unload and at the shutdown from the world
 * thread while no map updates, so the object needs no lock.
 */
class TC_GAME_API BotInstanceLog
{
public:
    static constexpr uint32 MEMBER_SAMPLE_MS = 500;
    static constexpr uint32 CREATURE_SAMPLE_MS = 1000;
    /// A creature out of combat, alive and in its place is `yielded` when this has passed and it did not evade.
    static constexpr uint32 COMBAT_END_SETTLE_MS = 1000;
    /// A reason to stand shorter than this is no row.
    static constexpr int64 STAND_REASON_MIN_MS = 300;

    /// Null while the event log is off.
    static std::unique_ptr<BotInstanceLog> Create(InstanceMap* map);
    /// The server shuts down, the log still runs: every open row closes.
    static void CloseAll();

    explicit BotInstanceLog(InstanceMap* map);
    BotInstanceLog(BotInstanceLog const&) = delete;
    BotInstanceLog& operator=(BotInstanceLog const&) = delete;
    /// The instance unloads: every open row closes.
    ~BotInstanceLog();

    void Update(uint32 diff);

    /// \a creature entered combat with its first enemy, or left it with its last.
    void CombatChanged(Creature* creature, bool inCombat);
    void NoteKilled(Creature* creature, Unit* killer);

    /// While one lives, a creature that enters combat does so for \a how (a literal), called by \a caller when it answers another's call.
    class TC_GAME_API WakeScope
    {
    public:
        explicit WakeScope(char const* how, Unit const* caller = nullptr);
        ~WakeScope();
        WakeScope(WakeScope const&) = delete;
        WakeScope& operator=(WakeScope const&) = delete;
    private:
        char const* _outerHow;
        Unit const* _outerCaller;
    };
    void NoteEvade(Creature* creature, EvadeReason why);

    /// An aura of \a player was applied, changed its stacks or ends.
    void NoteAura(Player* player, AuraApplication const* application, bool ends);

    void KeystoneStarted(uint32 challengeMode, uint32 level, uint32 limitMs);
    void KeystoneRoute(std::string_view route);
    void KeystoneForces(uint64 forces, uint64 needed);
    void KeystoneDeaths(uint32 deaths, uint32 penaltyMs);
    void KeystoneEnded(char const* result, uint32 elapsedMs);
    /// The party's own run ended (`Group.run.end`), whatever the keystone run's state.
    void KeystoneRunEnd(std::string_view endedBy);

    /// One tick of a puller's run: the reason the tick gave (`Because`, else `Else`) goes to its instance's log at its end.
    /// Null: a member that is not the puller, whose reasons count for nothing.
    class TC_GAME_API StandScope
    {
    public:
        explicit StandScope(Player* puller);
        ~StandScope();
        StandScope(StandScope const&) = delete;
        StandScope& operator=(StandScope const&) = delete;
    private:
        Player* _puller;
        char const* _outerWhy;
        char const* _outerElse;
    };
    /// The puller stands in this tick for \a why (a literal): the first reason of a tick counts.
    static void Because(char const* why);
    /// The reason when the tick names none and the puller fights.
    static void Else(char const* why);

private:
    struct Fight
    {
        uint64 Id = 0;
        int64 ExitMs = 0;               // out of combat since, its cause not settled (0: in combat)
        int64 ExitHealth = 0;           // its health then: one that yields may be healed before its end is settled
        char const* Evade = nullptr;    // the cause of its evade
        uint64 Killer = 0;
    };
    struct Keystone
    {
        uint64 Id = 0;                  // 0: no run, or it ended
        uint64 LastId = 0;              // the run last ended, for its party's own end
        int64 StartedMs = 0;
        std::string Route;
        uint64 Forces = 0, ForcesNeeded = 0;
        uint32 Deaths = 0, PenaltyMs = 0;
    };
    enum class AuraRow : uint8 { Applied = 0, Stacks = 1, Ended = 2, Present = 3 };
    struct Member
    {
        std::unordered_map<Aura const*, uint8> Auras;   // the open rows, with the stacks written last
        bool Here = true;
    };

    struct StandState
    {
        char const* Why = "";           // the reason written last
        int64 SinceMs = 0;
        char const* Next = "";          // another one, held since NextMs
        int64 NextMs = 0;
    };

    /// The player's state; one seen first has a row for every aura it brings.
    Member& MemberOf(Player* player);
    void WriteAura(Player* player, Aura const* aura, AuraRow what);
    void SampleMembers();
    void SampleCreatures();
    void Open(Creature* creature);
    void End(Fight const& fight, Creature const* creature, int64 endMs, char const* by);
    void SettleEnds(int64 now);
    void CloseOpen(char const* fights, char const* keystone);
    void PullerStands(Player* puller, char const* why);

    InstanceMap* _map;
    bool _hasBot = false;
    uint32 _memberMs = 0;
    uint32 _creatureMs = 0;
    std::unordered_map<ObjectGuid, Fight> _fights;    // bot-state: owner BotInstanceLog - the creatures' open rows
    std::unordered_map<ObjectGuid, Member> _members;  // bot-state: owner BotInstanceLog - the players in it
    Keystone _keystone;
    StandState _stand;
};

#endif // TRINITYCORE_BOT_INSTANCE_LOG_H
