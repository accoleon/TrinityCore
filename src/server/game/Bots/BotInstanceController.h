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

#ifndef TRINITYCORE_BOT_INSTANCE_CONTROLLER_H
#define TRINITYCORE_BOT_INSTANCE_CONTROLLER_H

#include "BotDungeonMgr.h"
#include "Define.h"
#include "ObjectGuid.h"
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

class Group;
class InstanceMap;
class Player;

/// The per-instance owner of the bot dungeon runs on one `InstanceMap`: one `BotDungeonMgr::Run` per group that
/// runs the instance (a raid normally has one), and each member's place in its run.
///
/// Created on the first tick of a driven run's member on the instance (`EnsureRun`), found by instance id through
/// `BotInstanceRegistry` (owned by `BotMgr`), ticked at the end of `InstanceMap::Update` on the instance map's
/// worker, and released when its last run ends or in `InstanceMap::~InstanceMap`.
///
/// Threads: every member of the instance updates on the instance map's worker, which also ticks the controller.
/// Two other kinds of caller reach it: a bot that left the instance and gives its place up from its new map's
/// worker (`LeaveRun`), and the world thread (GM status, the finder layer, the stuck watchdog, a logout), which
/// runs while no map worker does. Both take the controller's recursive mutex, so every access to `Runs` and
/// `BotRun` holds it.
///
/// Lock order: controller -> BotCombatMetrics::_mutex -> BotDungeonMgr::_navMutex. The registry's mutex is a
/// leaf: it may be taken while a controller is held, and nothing is locked while it is held. A thread that
/// holds one controller only try-locks another (`Lock`), so two map workers never wait on each other's
/// controller.
class TC_GAME_API BotInstanceController
{
public:
    using Run = BotDungeonMgr::Run;

    BotInstanceController(uint32 instanceId, uint32 mapId);
    ~BotInstanceController();

    BotInstanceController(BotInstanceController const&) = delete;
    BotInstanceController& operator=(BotInstanceController const&) = delete;

    uint32 GetInstanceId() const { return _instanceId; }
    uint32 GetMapId() const { return _mapId; }

    /// The controller's mutex, held by `Lock`. While one thread holds another controller, a further controller is
    /// only try-locked: a lookup that cannot take it answers "no run".
    class TC_GAME_API Lock
    {
    public:
        Lock() = default;
        explicit Lock(BotInstanceController& controller);
        ~Lock();
        Lock(Lock&& other) noexcept;
        Lock& operator=(Lock&& other) noexcept;
        Lock(Lock const&) = delete;
        Lock& operator=(Lock const&) = delete;

        bool Owns() const { return _controller != nullptr; }

    private:
        void Release();
        BotInstanceController* _controller = nullptr;
    };

    // ---- run state; every call below requires the controller's lock -------------------------------------------

    /// The run of \a group on this instance, or null.
    Run* FindRun(ObjectGuid group);
    /// Whether \a bot holds a place in a run of this instance.
    bool HasMember(ObjectGuid bot) const;
    /// The run \a bot holds a place in, or null (no place, or its run is gone).
    Run* FindMemberRun(ObjectGuid bot);
    bool Empty() const { return Runs.empty(); }

    // ---- the run lifecycle ------------------------------------------------------------------------------------

    /// The run of \a bot's group on the instance \a bot stands on, created on first sight, and \a bot's place in
    /// it. A group whose run lives on another instance (it moved) has that run moved here. Called on the instance
    /// map's worker from `BotDungeonMgr::UpdateBot`, with no controller held. The returned reference is valid
    /// while \a lock is held.
    static Run* EnsureRun(Player* bot, Group* group, std::shared_ptr<BotInstanceController>& controller, Lock& lock);

    /// Drop \a guid's place in its run, wherever that run lives (the bot may have left the instance); the run
    /// ends - and writes its summary line - when no member of its group is still in it. Takes the controller the
    /// registry indexes \a guid to; called with no controller held.
    static void LeaveRun(ObjectGuid guid, Player* bot);

    /// End \a run: its summary row, the metrics report, every member's place and nav state, and the run itself.
    /// Releases the controller from the registry once it holds no run. \a run must not be used after this call.
    void EndRun(Run& run, std::string const& why, Player* by = nullptr);

    /// The instance map's tick (its worker, end of `InstanceMap::Update`): closes the runs whose party is gone,
    /// throttled, as `BotDungeonMgr::Update` did on the world thread.
    void Update(uint32 diff);

    // ---- InstanceMap hooks --------------------------------------------------------------------------------------
    static void OnInstanceMapUpdate(InstanceMap* map, uint32 diff);
    static void OnInstanceMapUnload(InstanceMap* map);

private:
    friend class BotDungeonMgr;

    /// Close every run whose party no longer holds a member in it (`BotDungeonMgr::MemberStillInRun`).
    void CloseGoneRuns(char const* gone);
    /// Add \a bot to \a group's run here (the run exists), indexing it in the registry.
    void AddMember(ObjectGuid bot, ObjectGuid group);
    /// Drop \a bot's place here; returns its run's group guid, or empty when it had none.
    ObjectGuid RemoveMember(ObjectGuid bot);

    uint32 const _instanceId;
    uint32 const _mapId;
    mutable std::recursive_mutex _mutex;
    uint32 _nextCloseMs = 0;

    // A bot's place is dropped by `LeaveRun` (`BotDungeonMgr::StopBot` at logout) and `EndRun`.
    std::map<ObjectGuid, Run> Runs;           // bot-state: lock _mutex
    std::map<ObjectGuid, ObjectGuid> BotRun;  // bot-state: lock _mutex
};

/// The controllers by instance id, and two indexes: each bot and each group to the instance whose controller holds
/// its run. Owned by `BotMgr`. Its mutex is taken only to find, insert or remove; a caller locks the controller it
/// got only after the registry's mutex is released, and holds the `shared_ptr` while it uses the controller, so a
/// controller released meanwhile stays alive until that caller is done.
class TC_GAME_API BotInstanceRegistry
{
public:
    std::shared_ptr<BotInstanceController> Find(uint32 instanceId) const;
    std::shared_ptr<BotInstanceController> FindForBot(ObjectGuid bot) const;
    std::shared_ptr<BotInstanceController> FindForGroup(ObjectGuid group) const;
    std::shared_ptr<BotInstanceController> GetOrCreate(uint32 instanceId, uint32 mapId);
    /// Remove \a controller (only if it is still the one registered for its instance) and its index entries.
    void Remove(BotInstanceController const* controller);
    std::vector<std::shared_ptr<BotInstanceController>> All() const;

    void IndexBot(ObjectGuid bot, uint32 instanceId);
    /// Forget \a bot's index entry when it still points at \a instanceId.
    void UnindexBot(ObjectGuid bot, uint32 instanceId);
    void IndexGroup(ObjectGuid group, uint32 instanceId);
    void UnindexGroup(ObjectGuid group, uint32 instanceId);
    std::size_t CountBot(ObjectGuid bot) const;

private:
    mutable std::mutex _mutex;
    std::unordered_map<uint32, std::shared_ptr<BotInstanceController>> _byInstance;
    std::unordered_map<ObjectGuid, uint32> _botInstance;     // bot-state: lock _mutex
    std::unordered_map<ObjectGuid, uint32> _groupInstance;   // bot-state: lock _mutex
};

/// A run reached through the registry: the controller (kept alive), its lock and the run, for as long as this
/// object lives. Empty when there is no run, or when the controller could not be taken because this thread already
/// holds another one (see `BotInstanceController::Lock`).
class TC_GAME_API BotRunRef
{
public:
    using Run = BotInstanceController::Run;

    BotRunRef() = default;
    BotRunRef(BotRunRef&&) noexcept = default;
    BotRunRef& operator=(BotRunRef&&) noexcept = default;

    /// The run \a bot holds a place in.
    static BotRunRef OfBot(ObjectGuid bot);
    /// The run of \a group.
    static BotRunRef OfGroup(ObjectGuid group);

    explicit operator bool() const { return _run != nullptr; }
    Run* operator->() const { return _run; }
    Run& operator*() const { return *_run; }
    Run* Get() const { return _run; }
    /// \a bot (`OfBot`) holds a place in a run of the controller, whether or not that run is still there.
    bool Member() const { return _member; }
    BotInstanceController* Controller() const { return _controller.get(); }

private:
    // Declared in this order so the lock is released before the controller can be freed.
    std::shared_ptr<BotInstanceController> _controller;
    BotInstanceController::Lock _lock;
    Run* _run = nullptr;
    bool _member = false;
};

#endif // TRINITYCORE_BOT_INSTANCE_CONTROLLER_H
