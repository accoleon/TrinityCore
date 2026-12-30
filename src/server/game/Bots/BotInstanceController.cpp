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

#include "BotCompletionOrders.h"
#include "BotInstanceController.h"
#include "BotAfterTankOrders.h"
#include "BotCooldownBoard.h"
#include "BotCrossOrders.h"
#include "BotDispelPlanner.h"
#include "BotDungeonMgr.h"
#include "BotEncounterBoard.h"
#include "BotExternalPlanner.h"
#include "BotForcesOrders.h"
#include "BotGateOrders.h"
#include "BotHoldOrders.h"
#include "BotKickBoard.h"
#include "BotPassageOrders.h"
#include "BotPlaceOrders.h"
#include "BotPositionBoard.h"
#include "BotPrepOrders.h"
#include "BotPullChainOrders.h"
#include "BotPullerOrders.h"
#include "BotPullPlanBoard.h"
#include "BotResourceBoard.h"
#include "BotRootOrders.h"
#include "BotShelterOrders.h"
#include "BotSoakPlanner.h"
#include "BotTankOrders.h"
#include "BotTargetBoard.h"
#include "BotTurnMemo.h"
#include "BotThreatPictures.h"
#include "BotConfig.h"
#include "BotAI.h"
#include "BotBoonOrders.h"
#include "BotCarryOrders.h"
#include "BotPullApproachOrders.h"
#include "BotKeystoneOrders.h"
#include "BotPaceOrders.h"
#include "BotRecoveryOrders.h"
#include "BotRouteView.h"
#include "BotCombatMetrics.h"
#include "BotLfgMgr.h"
#include "BotLoadedTable.h"
#include "BotMgr.h"
#include "BotPerf.h"
#include "BotPerfCount.h"
#include "BotPlanMemo.h"
#include "BotRotationMgr.h"
#include "BotRunTick.h"
#include "BotPositionOrders.h"
#include "BotPullPlanOrders.h"
#include "BotSoakOrders.h"
#include "BotEventLog.h"
#include "DatabaseEnv.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Log.h"
#include "Map.h"
#include "Player.h"
#include "Timer.h"
#include "LFGMgr.h"
#include "World.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <optional>
#include <set>
#include <shared_mutex>

/// The external coordination of one instance: the lane's state (`BotExternalPlan`). Written by `BotRotationMgr`
/// (`PlanExternalOrders`, the executor, the `external_claimed` gate's asks, the cast and aura hooks).
struct BotExternalBoard
{
    BotExternalPlan::State Plan;
    /// When the controller last planned (`BotRotationMgr::PlanExternalOrders`), getMSTime().
    uint32 LastPlanMs = 0;
};

/// The dispel coordination of one instance: the lane's state (`BotDispelPlan`). Written by `BotRotationMgr`
/// (`PlanDispelOrders`, the executor, the dispel effect and aura-end hooks).
struct BotDispelBoard
{
    BotDispelPlan::State Plan;
    /// When the controller last planned (`BotRotationMgr::PlanDispelOrders`), getMSTime().
    uint32 LastPlanMs = 0;
};

/// The soak coordination of one instance: the lane's state (`BotSoakPlan`). Written by `BotSoakOrders` (the plan and the
/// cast's landing) and the executor (`BotAI::UpdateEncounterSoak`).
struct BotSoakBoard
{
    BotSoakPlan::State Plan;
    /// When the controller last planned (`BotSoakOrders::Plan`), getMSTime().
    uint32 LastPlanMs = 0;
};

namespace
{
    /// How often a controller asks whether its runs still hold a member (the world-thread sweep's own cadence).
    constexpr uint32 BOT_INSTANCE_CLOSE_INTERVAL_MS = 2000;
    /// How often a controller plans its kick orders (a bot ticks every 100-200 ms; a plan between two of its ticks is
    /// read once).
    constexpr uint32 BOT_INSTANCE_KICK_PLAN_INTERVAL_MS = 100;
    constexpr uint32 BOT_INSTANCE_TACTIC_PLAN_INTERVAL_MS = 100;
    constexpr uint32 BOT_INSTANCE_COOLDOWN_PLAN_INTERVAL_MS = 100;
    /// The external orders are planned this often.
    constexpr uint32 BOT_INSTANCE_EXTERNAL_PLAN_INTERVAL_MS = 100;
    constexpr uint32 BOT_INSTANCE_RESOURCE_PLAN_INTERVAL_MS = 200;
    /// The dispel orders are planned this often.
    constexpr uint32 BOT_INSTANCE_DISPEL_PLAN_INTERVAL_MS = 100;
    /// The soak orders are planned this often.
    constexpr uint32 BOT_INSTANCE_SOAK_PLAN_INTERVAL_MS = 100;
    /// The walk-out and stand orders are planned this often.
    constexpr uint32 BOT_INSTANCE_POSITION_PLAN_INTERVAL_MS = 100;
    constexpr uint32 BOT_INSTANCE_TANK_PLAN_INTERVAL_MS = 100;
    constexpr uint32 BOT_INSTANCE_ROOT_PLAN_INTERVAL_MS = 100;
    /// The target orders are planned this often.
    constexpr uint32 BOT_INSTANCE_TARGET_PLAN_INTERVAL_MS = 500;
    // The run's preparation lanes: the keystone start and the guide boons.
    constexpr uint32 BOT_INSTANCE_KEYSTONE_PLAN_INTERVAL_MS = 200;
    constexpr uint32 BOT_INSTANCE_PACE_PLAN_INTERVAL_MS = 500;
    constexpr uint32 BOT_INSTANCE_BOON_PLAN_INTERVAL_MS = 250;
    /// How often the dungeon gate lane ends its uses and drops its records (it decides on the puller's tick).
    constexpr uint32 BOT_INSTANCE_GATE_PLAN_INTERVAL_MS = 500;
    constexpr uint32 BOT_INSTANCE_HOLD_PLAN_INTERVAL_MS = 200;
    constexpr uint32 BOT_INSTANCE_PASSAGE_PLAN_INTERVAL_MS = 100;
    constexpr uint32 BOT_INSTANCE_FORCES_PLAN_INTERVAL_MS = 1000;
    constexpr uint32 BOT_INSTANCE_PULL_WALK_PLAN_INTERVAL_MS = 100;
    constexpr uint32 BOT_INSTANCE_PULL_CHAIN_PLAN_INTERVAL_MS = 200;
    // The recovery lane: a corpse's call, the run-back and the regroup move at walking pace.
    constexpr uint32 BOT_INSTANCE_RECOVERY_PLAN_INTERVAL_MS = 500;
    /// How often the preparation lane closes and drops its records (its decisions are made on the members' ticks).
    constexpr uint32 BOT_INSTANCE_PREP_PLAN_INTERVAL_MS = 500;
    /// How often the crossing lane drops its closed records (it decides on the members' ticks).
    constexpr uint32 BOT_INSTANCE_CROSS_PLAN_INTERVAL_MS = 500;
    // The shelter lane: the hazard's phase and the members' spots.
    constexpr uint32 BOT_INSTANCE_SHELTER_PLAN_INTERVAL_MS = 100;
    /// How often the members' places are planned; a member that meets a danger is planned for at once.
    constexpr uint32 BOT_INSTANCE_PLACE_PLAN_INTERVAL_MS = 250;

    /// A controller this thread holds, and how many `Lock`s of the thread hold it: its mutex is taken by the first and released by the last.
    struct HeldController
    {
        BotInstanceController* Controller = nullptr;
        uint32 Locks = 0;
    };

    /// The controllers a thread holds, innermost last. It has a fixed room, so reading it asks for no set up of the thread's variables.
    struct HeldStack
    {
        std::array<HeldController, 64> Controllers{};
        uint32 Count = 0;

        HeldController* begin() { return Controllers.data(); }
        HeldController* end() { return Controllers.data() + Count; }
        bool Full() const { return Count == Controllers.size(); }
        void Add(BotInstanceController* controller) { Controllers[Count++] = { controller, 1 }; }
        void Drop(HeldController* held)
        {
            std::copy(held + 1, end(), held);
            --Count;
        }
    };

    constinit thread_local HeldStack tHeld;

    /// The open `BotRunRef::TickScope` of this thread: whose it is, the registry generation of its lookup and the
    /// controller the lookup found (null: the bot was indexed to none).
    struct RunTickView
    {
        BotRunTick::ViewKey Key;
        std::shared_ptr<BotInstanceController> Controller;
    };
    thread_local RunTickView tView;

    /// The controller of the open `BotRunRef::TickScope`. Its mutex stays taken between two `Lock`s of the scope (`Taken`, with no `Lock`
    /// of this thread left): most of a bot's turn asks its own controller again and again. A thread that asks for another controller
    /// gives it back first, so it waits for one controller while it has none, as without the scope.
    struct ScopeController
    {
        BotInstanceController* Controller = nullptr;
        bool Taken = false;
    };

    constinit thread_local ScopeController tScope;

    /// The open view's controller for a reference taken inside its scope: the view keeps the controller alive until the scope ends, after
    /// every such reference, so the reference counts no owner of its own (the count is one all threads that share the controller write).
    std::shared_ptr<BotInstanceController> OfView()
    {
        return std::shared_ptr<BotInstanceController>(std::shared_ptr<void>(), tView.Controller.get());
    }

    bool HeldByThisThread(BotInstanceController const* controller)
    {
        return std::ranges::find(tHeld, controller, &HeldController::Controller) != tHeld.end();
    }

    BotInstanceRegistry& Registry()
    {
        static BotInstanceRegistry& registry = sBotMgr->GetInstanceRegistry();
        return registry;
    }
}

// ---- Lock -------------------------------------------------------------------------------------------------------------

BotInstanceController::Lock::Lock(BotInstanceController& controller)
{
    if (auto const held = std::ranges::find(tHeld, &controller, &HeldController::Controller); held != tHeld.end())
    {
        ++held->Locks;
        _controller = &controller;
        return;
    }

    if (tScope.Taken && tScope.Controller == &controller)
    {
        tScope.Taken = false;
        tHeld.Add(&controller);
        _controller = &controller;
        return;
    }

    GiveBackScopeController();
    if (!tHeld.Count)
        controller._mutex.lock();
    else if (tHeld.Full() || !controller._mutex.try_lock())
    {
        // Another map worker holds it and this thread holds a controller of its own: waiting could deadlock.
        TC_LOG_DEBUG("bots", "BotInstanceController: instance {} busy, a lookup from inside instance {} answers no run",
            controller._instanceId, tHeld.Controllers[tHeld.Count - 1].Controller->_instanceId);
        return;
    }

    tHeld.Add(&controller);
    _controller = &controller;
}

void BotInstanceController::Lock::Release()
{
    if (!_controller)
        return;

    auto const held = std::ranges::find(tHeld, _controller, &HeldController::Controller);
    BotInstanceController* const controller = std::exchange(_controller, nullptr);
    if (held != tHeld.end() && --held->Locks)
        return;
    if (held != tHeld.end())
        tHeld.Drop(held);
    if (controller == tScope.Controller && !tHeld.Count)
        tScope.Taken = true;
    else
        controller->_mutex.unlock();
}

void BotInstanceController::Lock::GiveBackScopeController()
{
    if (std::exchange(tScope.Taken, false))
        tScope.Controller->_mutex.unlock();
}

// ---- BotRunRef --------------------------------------------------------------------------------------------------------

BotRunRef BotRunRef::OfBot(ObjectGuid bot)
{
    BotRunRef ref;
    if (bot.IsEmpty())
        return ref;

    // The bot's own per-tick view: the same controller the registry would answer (its index is unchanged since the
    // view's lookup), so only the registry's mutex is skipped, and the controller's too when an enclosing lock of
    // this thread already holds it. The run and the membership are read below, as on the registry's path.
    if (tView.Key.Answers(bot, Registry().Generation()))
    {
        BotPerf::CountShort<BotPerf::Id::DungeonRunLookup>(true);
        BotInstanceController* const controller = tView.Controller.get();
        if (!controller)
            return ref;

        bool const held = HeldByThisThread(controller);
        BotPerf::CountShort<BotPerf::Id::DungeonRunLock>(held);
        if (held)
            ref._borrowed = controller;
        else
        {
            ref._controller = OfView();
            ref._lock = BotInstanceController::Lock(*controller);
            if (!ref._lock.Owns())
                return ref;
        }

        ref._run = controller->FindMemberRun(bot);
        ref._member = ref._run || controller->HasMember(bot);
        return ref;
    }

    BotPerf::CountShort<BotPerf::Id::DungeonRunLookup>(false);
    ref._controller = Registry().FindForBot(bot);
    if (!ref._controller)
        return ref;

    ref._lock = BotInstanceController::Lock(*ref._controller);
    if (!ref._lock.Owns())
        return ref;

    ref._run = ref._controller->FindMemberRun(bot);
    ref._member = ref._run || ref._controller->HasMember(bot);
    return ref;
}

BotRunRef::TickScope::TickScope(ObjectGuid bot)
{
    if (tView.Key.Active || bot.IsEmpty())
        return;

    _owner = true;
    tView.Key.Bot = bot;
    tView.Key.Active = true;
    tView.Controller = Registry().FindForBot(bot, tView.Key.Generation);
    tScope.Controller = tView.Controller.get();
    BotPerf::CountShort<BotPerf::Id::DungeonRunView>(tView.Controller != nullptr);
}

BotRunRef::TickScope::~TickScope()
{
    if (!_owner)
        return;

    BotInstanceController::Lock::GiveBackScopeController();
    tScope.Controller = nullptr;
    tView.Key = BotRunTick::ViewKey();
    // The last reference to a controller released during the tick lets go here; a scope opened in UpdateBot is
    // destroyed while the caller's controller lock may still be held, so a release here can run under that lock.
    tView.Controller.reset();
}

BotRunRef BotRunRef::OfGroup(ObjectGuid group)
{
    BotRunRef ref;
    if (group.IsEmpty())
        return ref;

    ref._controller = Registry().FindForGroup(group);
    if (!ref._controller)
        return ref;

    ref._lock = BotInstanceController::Lock(*ref._controller);
    if (!ref._lock.Owns())
        return ref;

    ref._run = ref._controller->FindRun(group);
    return ref;
}

// ---- BotControllerRef -------------------------------------------------------------------------------------------------

BotControllerRef BotControllerRef::OfInstance(uint32 instanceId)
{
    BotControllerRef ref;
    if (!instanceId)
        return ref;

    // The bot's own per-tick view holds the registry's answer while its index has not changed (`BotRunRef::OfBot`).
    if (tView.Controller && tView.Controller->GetInstanceId() == instanceId && tView.Key.Generation == Registry().Generation())
    {
        ref._controller = OfView();
        ref._lock = BotInstanceController::Lock(*ref._controller);
        return ref;
    }

    // A controller this thread holds and the registry still names for its instance is the registry's answer.
    for (HeldController const& held : tHeld)
        if (held.Controller->GetInstanceId() == instanceId && held.Controller->IsRegistered())
            if (std::shared_ptr<BotInstanceController> controller = held.Controller->weak_from_this().lock())
            {
                ref._controller = std::move(controller);
                ref._lock = BotInstanceController::Lock(*ref._controller);
                return ref;
            }

    ref._controller = Registry().Find(instanceId);
    if (ref._controller)
        ref._lock = BotInstanceController::Lock(*ref._controller);
    return ref;
}

BotControllerRef BotControllerRef::OfObject(WorldObject const* object)
{
    Map const* const map = object ? object->FindMap() : nullptr;
    return map && map->IsDungeon() ? OfInstance(map->GetInstanceId()) : BotControllerRef();
}

// ---- BotInstanceController ------------------------------------------------------------------------------------------

BotInstanceController::BotInstanceController(uint32 instanceId, uint32 mapId) : _instanceId(instanceId), _mapId(mapId),
    _encounterBoard(std::make_unique<BotEncounterBoard>()),
    _kickBoard(std::make_unique<BotKickBoard>()),
    _cooldownBoard(std::make_unique<BotCooldownBoard>()),
    _externalBoard(std::make_unique<BotExternalBoard>()),
    _dispelBoard(std::make_unique<BotDispelBoard>()),
    _soakBoard(std::make_unique<BotSoakBoard>()),
    _positionBoard(std::make_unique<BotPositionBoard>()),
    _targetBoard(std::make_unique<BotTargetBoard>()),
    _pullPlanBoard(std::make_unique<BotPullPlanBoard>()),
    _gateState(std::make_unique<BotGateState>()),
    _holdState(std::make_unique<BotHoldState>()),
    _passageState(std::make_unique<BotPassageState>()),
    _pullerState(std::make_unique<BotPullerState>()),
    _pullChainState(std::make_unique<BotPullChainState>()),
    _forcesState(std::make_unique<BotForcesState>()),
    _tankState(std::make_unique<BotTankOrders::State>()),
    _patrolState(std::make_unique<BotPatrolState>()),
    _afterTankState(std::make_unique<BotAfterTankState>()),
    _rootState(std::make_unique<BotRootState>()),
    _prepState(std::make_unique<BotPrepState>()),
    _shelterState(std::make_unique<BotShelterOrdersState>()),
    _placeState(std::make_unique<BotPlaceState>()),
    _resourceBoard(std::make_unique<BotResourceBoard>()),
    _gatherCapacity(std::make_unique<BotGatherBoard>()),
    _crossState(std::make_unique<BotCrossState>())
{
    // Every order the planners issue is stamped with the pull plan entry it carries out.
    _orderBoard.SetLinker([this](BotOrder::Order& order) { BotPullPlanOrders::Link(*this, order); });
    // While a human is a member, the order changes a person can act on wait for the chat view's next tick.
    _orderBoard.SetObserver([this](BotOrder::Change const& change)
    {
        if (!_chatHuman || change.Why == BotOrder::Reason::Own)
            return;
        switch (change.State)
        {
            case BotOrder::OrderState::Issued:
            case BotOrder::OrderState::Cancelled:
            case BotOrder::OrderState::Refused:
            case BotOrder::OrderState::Expired:
            case BotOrder::OrderState::Missed:
                if (_chatInbox.size() < 512)
                    _chatInbox.push_back(change);
                break;
            default:
                break;
        }
    });
    _chatEnabled = sBotConfig->Controller.Chat.Enable;
    _chatConfig.MergeMs = uint32(std::max(0, sBotConfig->Controller.Chat.MergeMs));
    _chatConfig.LabelGapMs = uint32(std::max(0, sBotConfig->Controller.Chat.KindGapMs));
    _chatConfig.WindowMs = uint32(std::max(1, sBotConfig->Controller.Chat.WindowMs));
    _chatConfig.Lines = uint32(std::max(1, sBotConfig->Controller.Chat.LinesPerWindow));
    _chatConfig.RepeatMs = uint32(std::max(0, sBotConfig->Controller.Chat.RepeatMs));
    TC_LOG_DEBUG("bots", "BotInstanceController: created for instance {} (map {})", _instanceId, _mapId);
}

BotKickPlan::Lane BotInstanceController::KickLane() { return BotKickPlan::Lane(_orderBoard, _kickBoard->Plan); }
BotTacticPlan::Lane BotInstanceController::TacticLane() { return BotTacticPlan::Lane(_orderBoard, _encounterBoard->TacticPlan); }
BotCooldownPlan::Lane BotInstanceController::CooldownLane() { return BotCooldownPlan::Lane(_orderBoard, _cooldownBoard->Plan); }
BotExternalPlan::Lane BotInstanceController::ExternalLane() { return BotExternalPlan::Lane(_orderBoard, _externalBoard->Plan); }
BotDispelPlan::Lane BotInstanceController::DispelLane() { return BotDispelPlan::Lane(_orderBoard, _dispelBoard->Plan); }
BotSoakPlan::Lane BotInstanceController::SoakLane() { return BotSoakPlan::Lane(_orderBoard, _soakBoard->Plan); }
BotPositionPlan::Lane BotInstanceController::PositionLane() { return BotPositionPlan::Lane(_orderBoard, _positionBoard->Plan); }
BotTargetPlan::Lane BotInstanceController::TargetLane() { return BotTargetPlan::Lane(_orderBoard, _targetBoard->Plan); }
BotBattleResPlan::Lane BotInstanceController::BattleResLane() { return BotBattleResPlan::Lane(_orderBoard, _resourceBoard->BattleRes); }
BotDefensivePlan::Lane BotInstanceController::DefensiveLane() { return BotDefensivePlan::Lane(_orderBoard, _resourceBoard->Defensive); }
BotLustPlan::Lane BotInstanceController::LustLane() { return BotLustPlan::Lane(_orderBoard, _resourceBoard->Lust); }

BotInstanceController::~BotInstanceController()
{
    TC_LOG_DEBUG("bots", "BotInstanceController: destroyed for instance {} (map {}), {} run(s) left", _instanceId, _mapId,
        uint32(Runs.size()));
    // The last owner lets go: no thread holds the lock. The fights still open go on in the process-wide board, whose
    // sweep closes them and writes their summaries.
    if (!World::IsStopped())
        sBotTimeline->AdoptFights(_timelineBoard);
}

BotInstanceController::Run* BotInstanceController::FindRun(ObjectGuid group)
{
    auto const run = Runs.find(group);
    return run == Runs.end() ? nullptr : run->second.get();
}

bool BotInstanceController::HasMember(ObjectGuid bot) const
{
    return BotRun.find(bot) != BotRun.end();
}

BotInstanceController::Run* BotInstanceController::FindMemberRun(ObjectGuid bot)
{
    std::map<ObjectGuid, ObjectGuid>::const_iterator const member = BotRun.find(bot);
    return member == BotRun.end() ? nullptr : FindRun(member->second);
}

void BotInstanceController::AddMember(ObjectGuid bot, ObjectGuid group)
{
    BotRun[bot] = group;
    Registry().IndexBot(bot, _instanceId);
}

ObjectGuid BotInstanceController::RemoveMember(ObjectGuid bot)
{
    std::map<ObjectGuid, ObjectGuid>::iterator const member = BotRun.find(bot);
    if (member == BotRun.end())
        return ObjectGuid::Empty;

    // The bot's crossing ends with its place: a hop left behind would hold its follow in every later run.
    BotCrossOrders::Forget(*this, bot);
    ObjectGuid const group = member->second;
    BotRun.erase(member);
    Registry().UnindexBot(bot, _instanceId);
    return group;
}

BotInstanceController::Run* BotInstanceController::EnsureRun(Player* bot, Group* group,
    std::shared_ptr<BotInstanceController>& controller, Lock& lock)
{
    Map* const map = bot->GetMap();
    InstanceMap* const instance = map ? map->ToInstanceMap() : nullptr;
    if (!instance)
        return nullptr;

    BotInstanceRegistry& registry = Registry();
    uint32 const instanceId = instance->GetInstanceId();
    ObjectGuid const groupGuid = group->GetGUID();
    ObjectGuid const botGuid = bot->GetGUID();

    // The group's run is keyed by the group, not the instance: a group whose run lives on another instance's
    // controller (the party moved) takes its run, its members' places included, with it.
    std::unique_ptr<Run> moved;
    std::optional<BotPrepOrders::Party> movedPrep;
    std::optional<BotGateOrders::Party> movedGate;
    std::optional<BotPullerOrders::Party> movedPuller;
    std::optional<BotCrossOrders::Party> movedCross;
    std::vector<std::pair<ObjectGuid, BotCrossOrders::Member>> movedMembers;
    if (std::shared_ptr<BotInstanceController> const other = registry.FindForGroup(groupGuid);
        other && other->_instanceId != instanceId)
    {
        Lock otherLock(*other);
        if (otherLock.Owns())
        {
            auto const run = other->Runs.find(groupGuid);
            if (run != other->Runs.end())
            {
                moved = std::move(run->second);
                other->Runs.erase(run);
                if (auto prep = other->_prepState->Parties.extract(groupGuid))
                    movedPrep.emplace(std::move(prep.mapped()));
                if (auto gate = other->_gateState->Parties.extract(groupGuid))
                    movedGate.emplace(std::move(gate.mapped()));
                if (auto puller = other->_pullerState->Parties.extract(groupGuid))
                    movedPuller.emplace(std::move(puller.mapped()));
                if (auto cross = other->_crossState->Parties.extract(groupGuid))
                    movedCross.emplace(std::move(cross.mapped()));
                registry.UnindexGroup(groupGuid, other->_instanceId);
                for (std::map<ObjectGuid, ObjectGuid>::iterator member = other->BotRun.begin(); member != other->BotRun.end();)
                {
                    if (member->second == groupGuid)
                    {
                        movedMembers.emplace_back(member->first, BotCrossOrders::Take(*other, member->first));
                        registry.UnindexBot(member->first, other->_instanceId);
                        member = other->BotRun.erase(member);
                    }
                    else
                        ++member;
                }
                if (other->Runs.empty())
                    registry.Remove(other.get());
            }
        }
    }

    // A bot holds one place: one in another instance's run (it changed group) is given up, as the single
    // bot -> group map overwrote it.
    if (std::shared_ptr<BotInstanceController> const old = registry.FindForBot(botGuid); old && old->_instanceId != instanceId)
    {
        Lock oldLock(*old);
        if (oldLock.Owns())
            old->RemoveMember(botGuid);
    }

    // Take this instance's controller and lock it; a controller released between the lookup and the lock (its
    // last run ended on another thread) is not used: the registry hands out a new one.
    for (uint32 attempt = 0; attempt < 4; ++attempt)
    {
        controller = registry.GetOrCreate(instanceId, instance->GetId());
        lock = Lock(*controller);
        if (!lock.Owns())
            return nullptr;
        if (registry.Find(instanceId) == controller)
            break;
        lock = Lock();
        controller.reset();
    }
    if (!controller)
        return nullptr;

    if (moved)
    {
        controller->Runs.emplace(groupGuid, std::move(moved));
        if (movedPrep)
            controller->_prepState->Parties.insert_or_assign(groupGuid, std::move(*movedPrep));
        if (movedGate)
            controller->_gateState->Parties.insert_or_assign(groupGuid, std::move(*movedGate));
        if (movedPuller)
            controller->_pullerState->Parties.insert_or_assign(groupGuid, std::move(*movedPuller));
        if (movedCross)
            controller->_crossState->Parties.insert_or_assign(groupGuid, *movedCross);
        registry.IndexGroup(groupGuid, instanceId);
        for (auto& [member, crossing] : movedMembers)
        {
            controller->AddMember(member, groupGuid);
            controller->_crossState->Members.insert_or_assign(member, std::move(crossing));
        }
    }

    auto it = controller->Runs.find(groupGuid);
    if (it == controller->Runs.end())
    {
        std::unique_ptr<Run> run = std::make_unique<Run>();
        run->Group = groupGuid;
        run->StartedMs = getMSTime();
        it = controller->Runs.emplace(groupGuid, std::move(run)).first;
        registry.IndexGroup(groupGuid, instanceId);
    }

    controller->AddMember(botGuid, groupGuid);
    return it->second.get();
}

void BotInstanceController::LeaveRun(ObjectGuid guid, Player* bot)
{
    std::shared_ptr<BotInstanceController> const controller = Registry().FindForBot(guid);
    if (!controller)
        return;

    Lock lock(*controller);
    if (!lock.Owns())
        return;

    ObjectGuid const groupGuid = controller->RemoveMember(guid);
    if (groupGuid.IsEmpty())
        return;

    // The bot's rank, step-in walk and kick engage clock on this instance's kick board go with its place.
    controller->_kickBoard->EraseBot(guid);

    Run* const found = controller->FindRun(groupGuid);
    if (!found)
        return;

    Run& run = *found;
    run.Alive.erase(guid);

    if (bot)
        BotCompletionOrders::EmitRunLeave(bot, run);

    // The run is over when no member of its group is still driving it - the LFG manager's own teardown takes the
    // members out of the dungeon state one by one, and this is the line that closes the books. A member in the
    // ending phase's `FINISHED_DUNGEON` is still in the run (`MemberStillInRun`): the run only closes once the party
    // has really left.
    Group* const group = sGroupMgr->GetGroupByGUID(groupGuid);
    if (group)
        for (GroupReference const& reference : group->GetMembers())
            if (sBotDungeonMgr->MemberStillInRun(reference.GetSource(), run))
                return;

    if (run.Ending)
        controller->EndRun(run, BotCompletionOrders::EndedReason(run), bot);
    else if (group && sLFGMgr->GetState(groupGuid) == lfg::LFG_STATE_FINISHED_DUNGEON)
    {
        // A run a real player is in stands down on the finder's own completion (`IsDrivingRun`): the final
        // encounter's killing blow flipped the group to `FINISHED_DUNGEON`, so its end is that completion.
        if (run.End.EndedBy.empty())
            run.End.EndedBy = "finder_complete";
        controller->EndRun(run, "the finder declared the dungeon complete on its last encounter's killing blow; a run a real "
            "player is in stands down there; the player leaves through the finder's own UI", bot);
    }
    else
        controller->EndRun(run, group ? "no member of the party is in its dungeon state any more" : "the group is gone", bot);
}

void BotInstanceController::EndRun(Run& run, std::string const& why, Player* by)
{
    Lock lock(*this);
    uint32 const ranSeconds = run.StartedMs ? getMSTimeDiff(run.StartedMs, getMSTime()) / 1000 : 0;

    BotCompletionOrders::WriteRunEnd(run, why, by);

    // The run's own end is the metrics report's boundary too (Bot.Debug.CombatMetrics): one summary per run, written
    // exactly where the run's own summary is, before the book is dropped. The manager gates itself, so this call is
    // one line with the key off.
    sBotCombatMetrics->EndRun(run.Group, run.MapId, run.DungeonId, run.Pulls, run.Kills, run.Deaths, ranSeconds, why);

    BotInstanceRegistry& registry = Registry();
    ObjectGuid const groupGuid = run.Group;
    for (std::map<ObjectGuid, ObjectGuid>::iterator it = BotRun.begin(); it != BotRun.end();)
    {
        if (it->second == groupGuid)
        {
            // The run ends under its members: a hop in flight ends with it.
            BotCrossOrders::Forget(*this, it->first);
            registry.UnindexBot(it->first, _instanceId);
            it = BotRun.erase(it);
        }
        else
            ++it;
    }

    Runs.erase(groupGuid);
    _prepState->Parties.erase(groupGuid);
    _gateState->Parties.erase(groupGuid);
    _passageState->Parties.erase(groupGuid);
    _pullerState->Parties.erase(groupGuid);
    _forcesState->Parties.erase(groupGuid);
    _crossState->Parties.erase(groupGuid);
    _resourceBoard->Lust.Schedules.erase(groupGuid);
    _resourceBoard->Lust.KeystonePulls.erase(groupGuid);
    _resourceBoard->Burst.Parties.erase(groupGuid);
    registry.UnindexGroup(groupGuid, _instanceId);

    // A group a stage file formed is the stage's only until its run ends.
    sBotLfgMgr->DropStagedGroup(groupGuid, "its run ended: " + why);

    // The run ended and no bot of it is left here: the controller is released (freed once no caller holds it).
    if (Runs.empty())
        registry.Remove(this);
}

void BotInstanceController::CloseGoneRuns(char const* gone)
{
    // Close the runs that no longer hold a member. `LeaveRun` catches the normal exits - a bot that ticks outside
    // the instance gives its place up - but a member the core took out of the world (a far teleport that never
    // lands, the roll-out's own "Current Map X - Expected Map X" case) never ticks again, and a run whose every
    // member is like that would otherwise sit in `.bots dungeon status` for ever and never write its summary. The
    // question asked here is the same one `LeaveRun` asks - is any member of the group still *in this run*.
    std::vector<ObjectGuid> finished;
    for (auto const& entry : Runs)
    {
        Run const& run = *entry.second;

        Group* const group = sGroupMgr->GetGroupByGUID(run.Group);
        bool anyMember = false;

        if (group)
            for (GroupReference const& reference : group->GetMembers())
                if (sBotDungeonMgr->MemberStillInRun(reference.GetSource(), run))
                {
                    anyMember = true;
                    break;
                }

        if (!anyMember)
            finished.push_back(run.Group);
    }

    for (ObjectGuid const& groupGuid : finished)
    {
        Run* const run = FindRun(groupGuid);
        if (!run)
            continue;

        // A run in its ending phase did not lose its party - it *finished* the dungeon and took the party out; its
        // summary says so.
        EndRun(*run, run->Ending ? BotCompletionOrders::EndedReason(*run) : std::string(gone));
    }
}

void BotInstanceController::Update(InstanceMap* map, uint32 /*diff*/)
{
    BotPerf::Scope const perf(BotPerf::Id::ControllerUpdate);
    Lock lock(*this);
    if (!lock.Owns())
        return;

    if (Runs.empty())
    {
        Registry().Remove(this);
        return;
    }

    BotPerf::CountActed(BotPerf::Id::ControllerUpdate);
    uint32 const now = getMSTime();
    // The threat picture is read by the planners below and by every member until the next one.
    if (map)
        BotThreatPictures::Build(*this, map);
    // The pull plans first: the planners' orders below are linked to them.
    if (map)
        BotPullPlanOrders::Update(*this, map);
    if (map && getMSTimeDiff(_kickBoard->LastPlanMs, now) >= BOT_INSTANCE_KICK_PLAN_INTERVAL_MS)
    {
        _kickBoard->LastPlanMs = now;
        sBotRotationMgr->PlanKickOrders(*this, map);
    }
    if (map && getMSTimeDiff(_encounterBoard->TacticLastPlanMs, now) >= BOT_INSTANCE_TACTIC_PLAN_INTERVAL_MS)
    {
        _encounterBoard->TacticLastPlanMs = now;
        sBotRotationMgr->PlanTacticOrders(*this, map);
    }
    if (map && getMSTimeDiff(_cooldownBoard->LastPlanMs, now) >= BOT_INSTANCE_COOLDOWN_PLAN_INTERVAL_MS)
    {
        _cooldownBoard->LastPlanMs = now;
        BotPlanMemo::Scope const planning;
        sBotRotationMgr->PlanCooldownOrders(*this, map);
    }
    if (map && getMSTimeDiff(_externalBoard->LastPlanMs, now) >= BOT_INSTANCE_EXTERNAL_PLAN_INTERVAL_MS)
    {
        _externalBoard->LastPlanMs = now;
        BotPlanMemo::Scope const planning;
        sBotRotationMgr->PlanExternalOrders(*this, map);
    }
    if (map && getMSTimeDiff(_dispelBoard->LastPlanMs, now) >= BOT_INSTANCE_DISPEL_PLAN_INTERVAL_MS)
    {
        _dispelBoard->LastPlanMs = now;
        BotPlanMemo::Scope const planning;
        sBotRotationMgr->PlanDispelOrders(*this, map);
    }
    if (map && getMSTimeDiff(_soakBoard->LastPlanMs, now) >= BOT_INSTANCE_SOAK_PLAN_INTERVAL_MS)
    {
        _soakBoard->LastPlanMs = now;
        BotSoakOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_positionBoard->LastPlanMs, now) >= BOT_INSTANCE_POSITION_PLAN_INTERVAL_MS)
    {
        _positionBoard->LastPlanMs = now;
        BotPositionOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_tankState->LastPlanMs, now) >= BOT_INSTANCE_TANK_PLAN_INTERVAL_MS)
    {
        _tankState->LastPlanMs = now;
        BotTankOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_resourceBoard->LastPlanMs, now) >= BOT_INSTANCE_RESOURCE_PLAN_INTERVAL_MS)
    {
        _resourceBoard->LastPlanMs = now;
        BotPlanMemo::Scope const planning;
        sBotRotationMgr->PlanResourceOrders(*this, map);
    }
    // The prisons a cast ends are settled before the damage dealers are given the others.
    if (map && getMSTimeDiff(_rootLastPlanMs, now) >= BOT_INSTANCE_ROOT_PLAN_INTERVAL_MS)
    {
        _rootLastPlanMs = now;
        BotRootOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_targetBoard->LastPlanMs, now) >= BOT_INSTANCE_TARGET_PLAN_INTERVAL_MS)
    {
        _targetBoard->LastPlanMs = now;
        BotAI::PlanTargetOrders(*this, map);
    }
    if (map && getMSTimeDiff(_keystoneLastPlanMs, now) >= BOT_INSTANCE_KEYSTONE_PLAN_INTERVAL_MS)
    {
        _keystoneLastPlanMs = now;
        BotKeystoneOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_paceLastPlanMs, now) >= BOT_INSTANCE_PACE_PLAN_INTERVAL_MS)
    {
        _paceLastPlanMs = now;
        BotPaceOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_boonLastPlanMs, now) >= BOT_INSTANCE_BOON_PLAN_INTERVAL_MS)
    {
        _boonLastPlanMs = now;
        BotBoonOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_holdState->LastPlanMs, now) >= BOT_INSTANCE_HOLD_PLAN_INTERVAL_MS)
    {
        _holdState->LastPlanMs = now;
        BotHoldOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_passageState->LastPlanMs, now) >= BOT_INSTANCE_PASSAGE_PLAN_INTERVAL_MS)
    {
        _passageState->LastPlanMs = now;
        BotPassageOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_gateState->LastPlanMs, now) >= BOT_INSTANCE_GATE_PLAN_INTERVAL_MS)
    {
        _gateState->LastPlanMs = now;
        BotGateOrders::Plan(*this, map);
    }
    // The enemy forces lane settles the run's route before the pulls are planned from it.
    if (map && getMSTimeDiff(_forcesState->LastPlanMs, now) >= BOT_INSTANCE_FORCES_PLAN_INTERVAL_MS)
    {
        _forcesState->LastPlanMs = now;
        BotForcesOrders::Plan(*this, map);
    }
    if (map)
        BotPullerOrders::Plan(*this, map);
    // The carry lane decides what waits for a carry boss before the pull walk plans round it (it throttles itself).
    if (map)
        BotCarryOrders::Plan(*this, map);
    // The gather capacity lane measures every run's fights once a second (it throttles itself).
    if (map)
        BotGatherCapacity::Track(*this, map);
    if (map && getMSTimeDiff(_pullWalkLastPlanMs, now) >= BOT_INSTANCE_PULL_WALK_PLAN_INTERVAL_MS)
    {
        _pullWalkLastPlanMs = now;
        BotPullApproachOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_pullChainState->LastPlanMs, now) >= BOT_INSTANCE_PULL_CHAIN_PLAN_INTERVAL_MS)
    {
        _pullChainState->LastPlanMs = now;
        BotPullChainOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_recoveryLastPlanMs, now) >= BOT_INSTANCE_RECOVERY_PLAN_INTERVAL_MS)
    {
        _recoveryLastPlanMs = now;
        BotRecoveryOrders::Plan(*this, map);
        BotRouteView::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_prepState->LastPlanMs, now) >= BOT_INSTANCE_PREP_PLAN_INTERVAL_MS)
    {
        _prepState->LastPlanMs = now;
        BotPrepOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_shelterState->LastPlanMs, now) >= BOT_INSTANCE_SHELTER_PLAN_INTERVAL_MS)
    {
        _shelterState->LastPlanMs = now;
        BotShelterOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_placeState->LastPlanMs, now) >= BOT_INSTANCE_PLACE_PLAN_INTERVAL_MS)
    {
        _placeState->LastPlanMs = now;
        BotPlaceOrders::Plan(*this, map);
    }
    if (map && getMSTimeDiff(_crossState->LastPlanMs, now) >= BOT_INSTANCE_CROSS_PLAN_INTERVAL_MS)
    {
        _crossState->LastPlanMs = now;
        BotCrossOrders::Plan(*this, map);
    }
    if (map)
        UpdateChat(map, now);
    if (_nextCloseMs && now < _nextCloseMs)
        return;

    _nextCloseMs = now + BOT_INSTANCE_CLOSE_INTERVAL_MS;

    CloseGoneRuns("no member of the party is in its dungeon state any more (a member that never enters the world "
        "again cannot give its own place up)");
}

namespace
{
    using KillFirst = BotLoadedTable<std::map<uint32, std::vector<uint32>>, struct KillFirstTag>;       // map -> entries

    std::vector<uint32> const* KillFirstOf(uint32 mapId)
    {
        std::map<uint32, std::vector<uint32>> const& byMap = KillFirst::Get();
        auto const itr = byMap.find(mapId);
        return itr == byMap.end() ? nullptr : &itr->second;
    }
}

void BotInstanceController::LoadKillFirst(bool reload)
{
    std::map<uint32, std::vector<uint32>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_KILL_FIRST)))
    {
        do
        {
            Field* const fields = result->Fetch();
            fresh[fields[0].GetUInt32()].push_back(fields[1].GetUInt32());
            ++rows;
        } while (result->NextRow());
    }
    std::size_t const maps = fresh.size();
    KillFirst::Load(std::move(fresh));
    BotEvent ev("Debug", "startup", "kill_first");
    ev.Str("phase", reload ? "reload" : "startup").UInt("rows", rows).UInt("maps", maps);
    ev.By(reload ? "gm" : "framework");
    ev.Emit();
}

namespace
{
    using Focus = BotLoadedTable<std::map<uint32, std::vector<uint32>>, struct FocusTag>;       // map -> entries
}

void BotInstanceController::LoadFocus(bool reload)
{
    std::map<uint32, std::vector<uint32>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_FOCUS)))
    {
        do
        {
            Field* const fields = result->Fetch();
            fresh[fields[0].GetUInt32()].push_back(fields[1].GetUInt32());
            ++rows;
        } while (result->NextRow());
    }
    std::size_t const maps = fresh.size();
    Focus::Load(std::move(fresh));
    BotEvent ev("Debug", "startup", "focus");
    ev.Str("phase", reload ? "reload" : "startup").UInt("rows", rows).UInt("maps", maps);
    ev.By(reload ? "gm" : "framework");
    ev.Emit();
}

int32 BotInstanceController::FocusRank(uint32 mapId, uint32 entry)
{
    std::map<uint32, std::vector<uint32>> const& byMap = Focus::Get();
    auto const itr = byMap.find(mapId);
    if (itr == byMap.end())
        return -1;
    auto const at = std::find(itr->second.begin(), itr->second.end(), entry);
    return at == itr->second.end() ? -1 : int32(at - itr->second.begin());
}

namespace
{
    std::shared_mutex CarryKillLock;
    std::map<std::pair<uint32, uint32>, std::vector<uint32>> CarryKillByBoss;   // (map, boss entry), guarded by CarryKillLock
}

void BotInstanceController::LoadCarryKill(bool reload)
{
    std::map<std::pair<uint32, uint32>, std::vector<uint32>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_CARRY_KILL)))
    {
        do
        {
            Field* const fields = result->Fetch();
            fresh[{ fields[0].GetUInt32(), fields[1].GetUInt32() }].push_back(fields[2].GetUInt32());
            ++rows;
        } while (result->NextRow());
    }
    std::size_t const bosses = fresh.size();
    {
        std::unique_lock<std::shared_mutex> guard(CarryKillLock);
        CarryKillByBoss.swap(fresh);
    }
    BotEvent ev("Debug", "startup", "carry_kill");
    ev.Str("phase", reload ? "reload" : "startup").UInt("rows", rows).UInt("bosses", bosses);
    ev.By(reload ? "gm" : "framework");
    ev.Emit();
}

std::vector<uint32> BotInstanceController::CarryKillEntries(uint32 bossEntry) const
{
    std::shared_lock<std::shared_mutex> guard(CarryKillLock);
    auto const itr = CarryKillByBoss.find({ _mapId, bossEntry });
    return itr == CarryKillByBoss.end() ? std::vector<uint32>() : itr->second;
}

std::vector<uint32> BotInstanceController::KillFirstEntries() const
{
    std::vector<uint32> const* const entries = KillFirstOf(_mapId);
    return entries ? *entries : std::vector<uint32>();
}

namespace
{
    using KeystoneLust = BotLoadedTable<std::map<std::pair<uint32, uint32>, std::map<uint64, uint32>>, struct KeystoneLustTag>;     // (map, route id) -> spawn -> route pull
}

void BotInstanceController::LoadKeystoneLust(bool reload)
{
    std::map<std::pair<uint32, uint32>, std::map<uint64, uint32>> fresh;
    std::set<std::tuple<uint32, uint32, uint32>> pulls;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_LUST)))
    {
        do
        {
            Field* const fields = result->Fetch();
            uint32 const mapId = fields[0].GetUInt32();
            uint32 const pull = fields[1].GetUInt32();
            uint32 const route = fields[3].GetUInt32();
            fresh[{ mapId, route }].emplace(fields[2].GetUInt64(), pull);
            pulls.emplace(mapId, route, pull);
            ++rows;
        } while (result->NextRow());
    }
    std::size_t const routes = fresh.size();
    KeystoneLust::Load(std::move(fresh));
    BotEvent ev("Debug", "startup", "keystone_lust");
    ev.Str("phase", reload ? "reload" : "startup").UInt("spawns", rows).UInt("pulls", pulls.size()).UInt("routes", routes);
    ev.By(reload ? "gm" : "framework");
    ev.Emit();
}

uint32 BotInstanceController::KeystoneLustPull(uint32 mapId, uint32 route, uint64 spawnId)
{
    auto const& byRoute = KeystoneLust::Get();
    auto const map = byRoute.find({ mapId, route });
    if (map == byRoute.end())
        return 0;
    auto const spawn = map->second.find(spawnId);
    return spawn == map->second.end() ? 0 : spawn->second;
}

namespace
{
    std::shared_mutex NamedRoutesLock;
    std::map<std::pair<uint32, uint32>, std::vector<BotDungeonRoute::Named>> NamedRoutes;   // (map, difficulty); guarded by NamedRoutesLock
    std::map<ObjectGuid, std::string> RoutesGiven;   // group -> the route name it was given (`GiveRoute`); guarded by NamedRoutesLock
}

void BotInstanceController::LoadNamedRoutes(bool reload)
{
    std::map<std::pair<uint32, uint32>, std::vector<BotDungeonRoute::Named>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_ROUTES)))
    {
        do
        {
            Field* const fields = result->Fetch();
            BotDungeonRoute::Named route;
            route.Id = fields[2].GetUInt32();
            route.Name = fields[3].GetString();
            route.TankSpec = fields[4].GetUInt32();
            route.Seconds = fields[5].GetUInt32();
            if (!route.Id)
                continue;
            fresh[{ fields[0].GetUInt32(), fields[1].GetUInt32() }].push_back(std::move(route));
            ++rows;
        } while (result->NextRow());
    }
    // The passages past creatures that are on none of their route's pulls. A clear way needs nobody. A crowd control depends on the
    // creature and on who is free there, so it opens none beforehand.
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_ROUTE_NEEDS)))
    {
        std::map<std::tuple<uint32, uint32, uint32, uint32>, std::pair<bool, std::vector<uint32>>> passages;   // (walks, spells)
        do
        {
            Field* const fields = result->Fetch();
            auto& [walks, spells] = passages[{ fields[0].GetUInt32(), fields[1].GetUInt32(), fields[2].GetUInt32(), fields[3].GetUInt32() }];
            std::string const means = fields[4].GetString();
            walks = walks || means == "walk";
            if (means == "conceal")
                spells.push_back(fields[5].GetUInt32());
        } while (result->NextRow());
        for (auto const& [key, means] : passages)
            if (auto const routes = fresh.find({ std::get<0>(key), std::get<1>(key) }); routes != fresh.end() && !means.first)
                for (BotDungeonRoute::Named& route : routes->second)
                    if (route.Id == std::get<2>(key))
                        route.Needs.push_back(means.second);
    }
    {
        std::unique_lock<std::shared_mutex> guard(NamedRoutesLock);
        NamedRoutes.swap(fresh);
    }
    BotEvent("Debug", "startup", "named_routes").By(reload ? "gm" : "framework").Str("phase", reload ? "reload" : "startup")
        .UInt("rows", rows).Emit();
}

std::string BotInstanceController::RouteGivenTo(ObjectGuid group)
{
    std::shared_lock<std::shared_mutex> guard(NamedRoutesLock);
    auto const given = RoutesGiven.find(group);
    return given == RoutesGiven.end() ? std::string() : given->second;
}

uint32 BotInstanceController::RouteOfGroup(Group const* group, uint32 mapId, uint32 difficulty)
{
    if (!group)
        return 0;
    if (std::string const given = RouteGivenTo(group->GetGUID()); !given.empty())
        if (Optional<uint32> const route = RouteNamed(mapId, difficulty, given))
            return *route;
    uint32 tankSpec = 0;
    for (GroupReference const& reference : group->GetMembers())
        if (Player* const member = reference.GetSource(); member && sBotLfgMgr->IsPartyTank(member))
        {
            tankSpec = uint32(member->GetPrimarySpecialization());
            break;
        }
    std::shared_lock<std::shared_mutex> guard(NamedRoutesLock);
    auto const routes = NamedRoutes.find({ mapId, difficulty });
    return routes == NamedRoutes.end() ? 0 : BotDungeonRoute::RouteFor(routes->second, tankSpec, [group](uint32 spell)
    {
        for (GroupReference const& reference : group->GetMembers())
            if (Player const* const member = reference.GetSource(); member && member->HasSpell(spell))
                return true;
        return false;
    });
}

std::string BotInstanceController::RouteName(uint32 mapId, uint32 difficulty, uint32 route)
{
    std::shared_lock<std::shared_mutex> guard(NamedRoutesLock);
    if (auto const routes = NamedRoutes.find({ mapId, difficulty }); routes != NamedRoutes.end())
        for (BotDungeonRoute::Named const& named : routes->second)
            if (named.Id == route)
                return named.Name;
    return "default";
}

Optional<uint32> BotInstanceController::RouteNamed(uint32 mapId, uint32 difficulty, std::string_view name)
{
    if (StringEqualI(name, "default"))
        return 0;
    std::shared_lock<std::shared_mutex> guard(NamedRoutesLock);
    if (auto const routes = NamedRoutes.find({ mapId, difficulty }); routes != NamedRoutes.end())
        for (BotDungeonRoute::Named const& named : routes->second)
            if (StringEqualI(named.Name, name))
                return named.Id;
    return std::nullopt;
}

bool BotInstanceController::GiveRoute(ObjectGuid group, std::string_view name)
{
    bool const byTank = StringEqualI(name, "auto");
    {
        std::unique_lock<std::shared_mutex> guard(NamedRoutesLock);
        std::erase_if(RoutesGiven, [](auto const& given) { return !sGroupMgr->GetGroupByGUID(given.first); });
        bool known = byTank || StringEqualI(name, "default");
        for (auto const& [of, routes] : NamedRoutes)
            known = known || std::any_of(routes.begin(), routes.end(), [&](BotDungeonRoute::Named const& route) { return StringEqualI(route.Name, name); });
        if (!known)
            return false;
        if (byTank)
            RoutesGiven.erase(group);
        else
            RoutesGiven[group] = std::string(name);
    }
    for (std::shared_ptr<BotInstanceController> const& controller : sBotMgr->GetInstanceRegistry().All())
    {
        Lock const lock(*controller);
        // No difficulty read yet: the next `BotPullerOrders::RunRoute` loads the route again.
        if (lock.Owns())
            if (auto const it = controller->Runs.find(group); it != controller->Runs.end())
                it->second->PullRoute.Difficulty = 0;
    }
    return true;
}

namespace
{
    using Reflects = BotLoadedTable<std::map<uint32, std::map<uint32, bool>>, struct ReflectsTag>;      // map -> spell -> the party still interrupts it
}

void BotInstanceController::LoadReflect(bool reload)
{
    std::map<uint32, std::map<uint32, bool>> fresh;
    uint32 rows = 0;
    if (PreparedQueryResult result = CharacterDatabase.Query(CharacterDatabase.GetPreparedStatement(CHAR_SEL_BOT_DUNGEON_REFLECT)))
    {
        do
        {
            Field* const fields = result->Fetch();
            fresh[fields[0].GetUInt32()][fields[1].GetUInt32()] = fields[2].GetUInt8() != 0;
            ++rows;
        } while (result->NextRow());
    }
    std::size_t const maps = fresh.size();
    Reflects::Load(std::move(fresh));
    BotEvent ev("Debug", "startup", "reflect");
    ev.Str("phase", reload ? "reload" : "startup").UInt("rows", rows).UInt("maps", maps);
    ev.By(reload ? "gm" : "framework");
    ev.Emit();
}

BotInstanceController::Reflect BotInstanceController::ReflectOf(uint32 mapId, uint32 spell)
{
    std::map<uint32, std::map<uint32, bool>> const& byMap = Reflects::Get();
    auto const map = byMap.find(mapId);
    if (map == byMap.end())
        return Reflect::Unlisted;
    auto const listed = map->second.find(spell);
    return listed == map->second.end() ? Reflect::No : listed->second ? Reflect::Kicked : Reflect::Yes;
}

bool BotInstanceController::IsKillFirst(uint32 mapId, uint32 entry)
{
    std::vector<uint32> const* const entries = KillFirstOf(mapId);
    return entries && std::find(entries->begin(), entries->end(), entry) != entries->end();
}

void BotInstanceController::PlanTargetsNow()
{
    _targetBoard->LastPlanMs = getMSTime() - BOT_INSTANCE_TARGET_PLAN_INTERVAL_MS;
}

void BotInstanceController::OnInstanceMapUpdate(InstanceMap* map, uint32 diff)
{
    if (std::shared_ptr<BotInstanceController> const controller = Registry().Find(map->GetInstanceId()))
    {
        BotTurnMemo::Scope const turn;
        controller->Update(map, diff);
    }
}

void BotInstanceController::OnInstanceMapUnload(InstanceMap* map)
{
    std::shared_ptr<BotInstanceController> const controller = Registry().Find(map->GetInstanceId());
    if (!controller)
        return;

    Lock lock(*controller);
    // The map's players are gone: a run still held here lost its party. A shutdown drops the runs unwritten.
    if (!World::IsStopped())
    {
        std::vector<ObjectGuid> groups;
        for (auto const& entry : controller->Runs)
            groups.push_back(entry.first);
        for (ObjectGuid const& groupGuid : groups)
            if (Run* const run = controller->FindRun(groupGuid))
                controller->EndRun(*run, run->Ending ? BotCompletionOrders::EndedReason(*run)
                    : std::string("the instance map unloaded with the run still open"));
    }
    Registry().Remove(controller.get());
}

// ---- BotInstanceRegistry --------------------------------------------------------------------------------------------

std::shared_ptr<BotInstanceController> BotInstanceRegistry::Find(uint32 instanceId) const
{
    std::lock_guard<std::mutex> lock(_mutex);
    auto const it = _byInstance.find(instanceId);
    return it == _byInstance.end() ? nullptr : it->second;
}

std::shared_ptr<BotInstanceController> BotInstanceRegistry::FindForBot(ObjectGuid bot) const
{
    std::lock_guard<std::mutex> lock(_mutex);
    auto const index = _botInstance.find(bot);
    if (index == _botInstance.end())
        return nullptr;
    auto const it = _byInstance.find(index->second);
    return it == _byInstance.end() ? nullptr : it->second;
}

std::shared_ptr<BotInstanceController> BotInstanceRegistry::FindForBot(ObjectGuid bot, uint64& generation) const
{
    std::lock_guard<std::mutex> lock(_mutex);
    generation = _generation.load(std::memory_order_relaxed);
    auto const index = _botInstance.find(bot);
    if (index == _botInstance.end())
        return nullptr;
    auto const it = _byInstance.find(index->second);
    return it == _byInstance.end() ? nullptr : it->second;
}

std::shared_ptr<BotInstanceController> BotInstanceRegistry::FindForGroup(ObjectGuid group) const
{
    std::lock_guard<std::mutex> lock(_mutex);
    auto const index = _groupInstance.find(group);
    if (index == _groupInstance.end())
        return nullptr;
    auto const it = _byInstance.find(index->second);
    return it == _byInstance.end() ? nullptr : it->second;
}

std::shared_ptr<BotInstanceController> BotInstanceRegistry::GetOrCreate(uint32 instanceId, uint32 mapId)
{
    std::lock_guard<std::mutex> lock(_mutex);
    std::shared_ptr<BotInstanceController>& slot = _byInstance[instanceId];
    if (!slot)
    {
        slot = std::make_shared<BotInstanceController>(instanceId, mapId);
        slot->SetRegistered(true);
        Bump();
    }
    return slot;
}

void BotInstanceRegistry::Remove(BotInstanceController const* controller)
{
    // Every caller holds its own reference to \a controller, so it is never freed here, under its own lock; the
    // registry's reference is still dropped outside the registry's mutex.
    std::shared_ptr<BotInstanceController> released;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        uint32 const instanceId = controller->GetInstanceId();
        auto const it = _byInstance.find(instanceId);
        if (it == _byInstance.end() || it->second.get() != controller)
            return;

        for (auto bot = _botInstance.begin(); bot != _botInstance.end();)
            bot = bot->second == instanceId ? _botInstance.erase(bot) : std::next(bot);
        for (auto group = _groupInstance.begin(); group != _groupInstance.end();)
            group = group->second == instanceId ? _groupInstance.erase(group) : std::next(group);

        released = std::move(it->second);
        released->SetRegistered(false);
        _byInstance.erase(it);
        Bump();
    }
    TC_LOG_DEBUG("bots", "BotInstanceController: released for instance {} (map {})", released->GetInstanceId(),
        released->GetMapId());
}

std::vector<std::shared_ptr<BotInstanceController>> BotInstanceRegistry::All() const
{
    std::lock_guard<std::mutex> lock(_mutex);
    std::vector<std::shared_ptr<BotInstanceController>> all;
    all.reserve(_byInstance.size());
    for (auto const& entry : _byInstance)
        all.push_back(entry.second);
    return all;
}

void BotInstanceRegistry::IndexBot(ObjectGuid bot, uint32 instanceId)
{
    std::lock_guard<std::mutex> lock(_mutex);
    auto const [it, inserted] = _botInstance.try_emplace(bot, instanceId);
    if (!inserted)
    {
        if (it->second == instanceId)
            return;   // already indexed to this instance: no answer changes
        it->second = instanceId;
    }
    Bump();
}

void BotInstanceRegistry::UnindexBot(ObjectGuid bot, uint32 instanceId)
{
    std::lock_guard<std::mutex> lock(_mutex);
    auto const it = _botInstance.find(bot);
    if (it != _botInstance.end() && it->second == instanceId)
    {
        _botInstance.erase(it);
        Bump();
    }
}

void BotInstanceRegistry::IndexGroup(ObjectGuid group, uint32 instanceId)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _groupInstance[group] = instanceId;
}

void BotInstanceRegistry::UnindexGroup(ObjectGuid group, uint32 instanceId)
{
    std::lock_guard<std::mutex> lock(_mutex);
    auto const it = _groupInstance.find(group);
    if (it != _groupInstance.end() && it->second == instanceId)
        _groupInstance.erase(it);
}

std::size_t BotInstanceRegistry::CountBot(ObjectGuid bot) const
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _botInstance.count(bot);
}

std::size_t BotInstanceController::CountBotState(ObjectGuid guid, std::size_t& kept) const
{
    std::lock_guard<std::recursive_mutex> lock(_mutex);
    kept = _chatParties.size();
    return _crossState->Members.count(guid);
}
