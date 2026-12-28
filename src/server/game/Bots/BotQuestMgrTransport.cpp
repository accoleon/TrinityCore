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
// BotQuestMgr: boarding and leaving transports and teleport objects.

#include "BotGuideCondition.h"
#include "BotConfig.h"
#include "GitRevision.h"
#include "GridNotifiersImpl.h"
#include "BotQuestMgr.h"
#include "Creature.h"
#include "CellImpl.h"
#include "CriteriaHandler.h"
#include "DatabaseEnv.h"
#include "DB2Stores.h"
#include "GameObject.h"
#include "Item.h"
#include "Log.h"
#include <chrono>
#include "LootMgr.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MovementDefines.h"
#include "MoveSpline.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "PathGenerator.h"
#include "MoveSplineInit.h"
#include "PhasingHandler.h"
#include "PreyHuntMgr.h"
#include "Player.h"
#include "QuestDef.h"
#include "QuestPackets.h"
#include "SharedDefines.h"
#include "SmartScriptMgr.h"
#include "Spell.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "StringFormat.h"
#include "Timer.h"
#include "TerrainMgr.h"
#include "Transport.h"
#include "WorldPacket.h"
#include "WorldSession.h"
#include <algorithm>
#include <map>
#include <unordered_map>
#include <string_view>
#include <cmath>
#include <limits>
#include <mutex>
#include <unordered_set>
#include "BotQuestMgrInternal.h"
#include "BotQuestMgrTravelShared.h"

using namespace BotQuestDetail;

namespace
{
    /// Where a teleport gameobject's spell (a goober's or a spellcaster's) puts the player who uses it: the
    /// spell_target_position of its teleport effect. False for any other object.
    bool TeleportObjectLanding(GameObject const* go, WorldLocation& landing, uint32& spellId)
    {
        GameObjectTemplate const* info = go ? go->GetGOInfo() : nullptr;
        if (!info)
            return false;
        spellId = info->type == GAMEOBJECT_TYPE_GOOBER ? info->goober.spell
            : info->type == GAMEOBJECT_TYPE_SPELLCASTER ? info->spellCaster.spell : 0;
        SpellInfo const* spell = spellId ? sSpellMgr->GetSpellInfo(spellId, DIFFICULTY_NONE) : nullptr;
        if (!spell)
            return false;
        for (SpellEffectInfo const& effect : spell->GetEffects())
            if (effect.IsEffect(SPELL_EFFECT_TELEPORT_UNITS))
                if (SpellTargetPosition const* pos = sSpellMgr->GetSpellTargetPosition(spellId, effect.EffectIndex))
                {
                    landing.WorldRelocate(*pos);
                    return true;
                }
        return false;
    }
}

bool BotQuestMgr::FindTeleportObjectExit(Player* bot, WorldLocation const& dest, GameObject*& exit, WorldLocation& landing) const
{
    constexpr float EXIT_SEARCH_RANGE = 150.0f;     // an enclosed place's exit: the Vault of Memory's is 56 yd from its centre
    constexpr float EXIT_MIN_JUMP = 50.0f;          // a landing next to the bot is no way out
    constexpr float EXIT_MAX_JUMP = 1000.0f;        // a way out lands nearby (the vault's: 565 yd); a portal to another zone is no exit
    constexpr float EXIT_UNDER_TERRAIN = 10.0f;     // the bot stands this far under the map's terrain
    constexpr uint32 EXIT_ISLAND_NODES = 4096;      // the island test's budget: a small island is searched whole
    constexpr uint32 EXIT_ISLAND_POLYS = 8192;
    exit = nullptr;
    if (!bot)
        return false;
    // The enclosed place the travel data does not know lies under the map's terrain (the Vault of Memory's floor is
    // 475 yd under the Dornogal surface): a bot on the surface or in a city built on it (Valdrakken, Stormwind) takes
    // the router's own trip, never a teleporter that stands nearby.
    // Or the bot stands on a navmesh island the destination is not on (the Quel'Danas Armory's top floor,
    // reached only by the Translocation Portal 540373; the router's walk links are 2D and plan a straight walk off it):
    // a search from the bot that exhausts its island without reaching the destination. Such a place's way out may land
    // close by (the down portal 540376 lands 21 yd away, a floor below), so the landing's distance is not asked; the
    // landing still has to be off the bot's island and the router has to go on from it.
    float const terrain = bot->GetMap()->GetGridHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY());
    bool const underTerrain = terrain > INVALID_HEIGHT && terrain >= bot->GetPositionZ() + EXIT_UNDER_TERRAIN;
    bool const islandExit = !underTerrain;
    if (islandExit && dest.GetMapId() != bot->GetMapId())
        return false;
    // The island search runs once, and only when a teleport object near the bot lands on this map: a routed trip on
    // open ground (every trip start that walks or flies asks this) pays for a grid scan, not a 4096-node search.
    bool islandTested = false;
    bool islandOff = false;
    auto offIsland = [&]() -> bool
    {
        if (!islandTested)
        {
            islandTested = true;
            PathGenerator path(bot);
            if (!path.SearchLongPath(G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()),
                    G3D::Vector3(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ()), EXIT_ISLAND_NODES, EXIT_ISLAND_POLYS).OffIsland())
                return false;
            islandOff = true;
        }
        return islandOff;
    };

    std::list<GameObject*> objects;
    bot->GetGameObjectListWithEntryInGrid(objects, 0, EXIT_SEARCH_RANGE);
    BotRouterConfig cfg;
    cfg.CanFly = BotTravelMgr::CanFlyByTravel(bot);
    BotRouterPos const to{ dest.GetMapId(), dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), 0 };
    float nearest = 0.0f;
    for (GameObject* go : objects)
    {
        WorldLocation where;
        uint32 spellId = 0;
        // The grid search measures 2D: an object far above or below the bot (the vault's exit under a bot on the
        // Dornogal surface) is out of range here.
        if (!go->isSpawned() || !bot->InSamePhase(go) || bot->GetExactDist(go) > EXIT_SEARCH_RANGE
            || !TeleportObjectLanding(go, where, spellId))
            continue;
        // An enclosed place's way out lands on the same map, somewhere the bot cannot walk to from here.
        if (where.GetMapId() != bot->GetMapId() || (!islandExit && bot->GetExactDist(where) < EXIT_MIN_JUMP)
            || bot->GetExactDist(where) > EXIT_MAX_JUMP)
            continue;
        if (islandExit && !offIsland())
            return false;   // the bot's island reaches the destination: no exit is needed
        // ... and stands where the bot walks to: an object the navmesh does not reach from here is not this place's exit.
        {
            PathGenerator path(bot);
            path.CalculatePath(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ(), false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() != PATHFIND_NORMAL || pts.empty()
                || (pts.back() - G3D::Vector3(go->GetPositionX(), go->GetPositionY(), go->GetPositionZ())).length() > INTERACTION_DISTANCE - 1.0f)
                continue;
        }
        {
            PathGenerator path(bot);
            path.CalculatePath(where.GetPositionX(), where.GetPositionY(), where.GetPositionZ(), false);
            Movement::PointsArray const& pts = path.GetPath();
            if (path.GetPathType() == PATHFIND_NORMAL && !pts.empty()
                && (pts.back() - G3D::Vector3(where.GetPositionX(), where.GetPositionY(), where.GetPositionZ())).length() <= 3.0f)
                continue;
        }
        BotRouterPos const from{ where.GetMapId(), where.GetPositionX(), where.GetPositionY(), where.GetPositionZ(), 0 };
        if (!sBotRouter->Plan(bot, from, to, cfg).Found)
            continue;
        float const distance = bot->GetExactDist(go);
        if (!exit || distance < nearest)
        {
            exit = go;
            nearest = distance;
            landing = where;
        }
    }
    return exit != nullptr;
}

bool BotQuestMgr::DriveTeleportObjectExit(Player* bot, State& state)
{
    if (state.ExitObject.IsEmpty())
        return false;
    if (state.ExitObjectStep != state.Step)
    {
        state.ExitObject.Clear();
        return false;
    }

    constexpr float EXIT_MOVED_YD = 50.0f;
    constexpr float EXIT_LANDED_YD = 5.0f;
    constexpr uint32 EXIT_USE_WAIT_MS = 10 * IN_MILLISECONDS;
    constexpr uint32 EXIT_WALK_MAX_MS = 90 * IN_MILLISECONDS;   // the search admits an object within 150 yd by navmesh
    GameObject* go = ObjectAccessor::GetGameObject(*bot, state.ExitObject);
    if (state.ExitObjectUsedMs)
    {
        // The use's teleport moved the bot: the step's travel plans again from the landing. An island's way
        // out can land near its object (the Armory's down portal: 21 yd, a floor below), so standing at the object's
        // landing counts too.
        WorldLocation landing;
        uint32 landingSpell = 0;
        bool const landed = go && TeleportObjectLanding(go, landing, landingSpell) && landing.GetMapId() == bot->GetMapId()
            && bot->GetExactDist(landing) < EXIT_LANDED_YD;
        if (!go || bot->GetMapId() != go->GetMapId() || bot->GetExactDist(go) > EXIT_MOVED_YD || landed)
        {
            BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "took").UInt("map", bot->GetMapId())
                .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ()).UInt("area", bot->GetAreaId()).Emit();
            state.ExitObject.Clear();
            state.TravelStartedStep = UINT32_MAX;
            state.TravelCheckStep = UINT32_MAX;
            return false;
        }
        if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsBeingTeleported() || getMSTimeDiff(state.ExitObjectUsedMs, getMSTime()) < EXIT_USE_WAIT_MS)
            return true;
        BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "not_moved").Str("object", go->GetName()).UInt("entry", go->GetEntry()).Emit();
        state.ExitObject.Clear();
        state.TravelCheckStep = UINT32_MAX;
        return false;    // the next travel check stops the step with no_route (one exit per step)
    }

    if (!go || !go->isSpawned())
    {
        state.ExitObject.Clear();
        return false;
    }
    if (!go->IsWithinDistInMap(bot, INTERACTION_DISTANCE - 1.0f))
    {
        // The walk to the object is bounded: one that does not arrive gives the step back to its own travel.
        if (getMSTimeDiff(state.ExitObjectChosenMs, getMSTime()) > EXIT_WALK_MAX_MS)
        {
            BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "not_reached").Str("object", go->GetName())
                .UInt("entry", go->GetEntry()).UInt("after_s", EXIT_WALK_MAX_MS / IN_MILLISECONDS).Real("left_yd", bot->GetExactDist(go)).Emit();
            state.ExitObject.Clear();
            state.HasMoveTarget = false;
            state.TravelStartedStep = UINT32_MAX;
            state.TravelCheckStep = UINT32_MAX;
            return false;
        }
        WalkToTarget(bot, state, go->GetPositionX(), go->GetPositionY(), go->GetPositionZ());
        return true;
    }
    if (bot->HasUnitState(UNIT_STATE_CASTING) || bot->IsInCombat())
        return true;

    // The use's spell has a cast time (Translocate 1235254: 3 s) that a walk still running from the step's
    // own travel breaks: the bot stands still for it, as the island recovery does for the Hearthstone.
    bot->GetMotionMaster()->Clear(MOTION_SLOT_ACTIVE);
    bot->StopMoving();
    state.ExitObjectUsedMs = getMSTime();
    BotEvent("Travel", "executor", "exit_object").Bot(bot).Str("what", "use").Str("object", go->GetName()).UInt("entry", go->GetEntry())
        .Real("x", go->GetPositionX()).Real("y", go->GetPositionY()).Real("z", go->GetPositionZ()).Emit();
    go->Use(bot);
    BotReportGameObjectUse(bot, go);
    return true;
}

namespace BotQuestDetail
{
    std::unordered_map<uint32, std::vector<uint32>> const& TransportEntriesBySpawnMap()
    {
        static std::unordered_map<uint32, std::vector<uint32>> const index = []
        {
            std::unordered_map<uint32, std::vector<uint32>> built;
            for (auto const& [entry, goInfo] : sObjectMgr->GetGameObjectTemplates())
                if (goInfo.type == GAMEOBJECT_TYPE_MAP_OBJ_TRANSPORT && goInfo.moTransport.SpawnMap > 0)
                    built[uint32(goInfo.moTransport.SpawnMap)].push_back(entry);
            return built;
        }();
        return index;
    }
}

namespace
{
    /// A step target that spawns only aboard a transport: the spawn map, the target's entry and its spawn in
    /// the transport's frame (a spawn row on a transport's spawn map is a transport-local offset).
    struct AboardTarget
    {
        uint32 SpawnMap = 0;
        uint32 Entry = 0;
        bool Creature = true;
        float X = 0.0f, Y = 0.0f, Z = 0.0f;
    };

    /// The live transport on \a map whose passengers spawn on \a spawnMap (in the world on this map: a transport
    /// whose path is on another map now is not), \a cached first. Transports are not in the grids, so the map's object
    /// store is walked; the answer is kept per (map, instance, spawn map) and walked again only when it no longer holds
    /// (a "none" answer for TRANSPORT_NONE_RECHECK_MS).
    Transport* LiveTransportFor(Map* map, uint32 spawnMap, ObjectGuid const& cached)
    {
        constexpr uint32 TRANSPORT_NONE_RECHECK_MS = 10000;
        auto valid = [&](ObjectGuid const& guid) -> Transport*
        {
            if (guid.IsEmpty())
                return nullptr;
            Transport* t = map->GetTransport(guid);
            return t && t->IsInWorld() && t->GetMapIdForSpawning() == int32(spawnMap) && t->GetExpectedMapId() == map->GetId() ? t : nullptr;
        };
        if (Transport* t = valid(cached))
            return t;
        auto const& entries = TransportEntriesBySpawnMap();
        auto const itr = entries.find(spawnMap);
        if (itr == entries.end())
            return nullptr;
        static std::mutex lock;
        static std::map<std::tuple<uint32, uint32, uint32>, std::pair<ObjectGuid, uint32>> known;
        auto const key = std::make_tuple(map->GetId(), map->GetInstanceId(), spawnMap);
        uint32 const now = getMSTime();
        {
            std::lock_guard<std::mutex> guard(lock);
            if (auto const k = known.find(key); k != known.end())
            {
                if (Transport* t = valid(k->second.first))
                    return t;
                if (k->second.first.IsEmpty() && getMSTimeDiff(k->second.second, now) < TRANSPORT_NONE_RECHECK_MS)
                    return nullptr;
            }
        }
        Transport* found = nullptr;
        for (auto const& [guid, go] : map->GetObjectsStore().Data.FindContainer<GameObject>())
        {
            if (!guid.IsMOTransport() || !go)
                continue;
            Transport* t = go->ToTransport();
            if (t && t->IsInWorld() && t->GetExpectedMapId() == map->GetId()
                && std::ranges::find(itr->second, t->GetEntry()) != itr->second.end())
            {
                found = t;
                break;
            }
        }
        std::lock_guard<std::mutex> guard(lock);
        known[key] = { found ? found->GetGUID() : ObjectGuid::Empty, now };
        return found;
    }

    /// The step's target (its creature or gameobject entry; for an accept / turnin row with neither, a starter /
    /// ender of its quest) when every spawn of that entry stands on a transport's spawn map. An entry spawned on two
    /// transports (High Captain Justin Bartlett 30344 on The Skybreaker's map 623 and on map 712) is taken on the one
    /// \a preferSpawnMap names (the transport the bot rides), else the one whose transport is live on \a map. False when
    /// the step names no such target (one spawn anywhere else is a target the bot walks or flies to as before).
    bool StepTargetAboard(BotGuideStep const& step, Map* map, int32 preferSpawnMap, AboardTarget& out)
    {
        auto const& transportMaps = TransportEntriesBySpawnMap();
        std::unordered_map<uint32, int32> ranks;
        auto rank = [&](uint32 spawnMap) -> int32
        {
            if (int32(spawnMap) == preferSpawnMap)
                return 2;
            auto [r, isNew] = ranks.try_emplace(spawnMap, 0);
            if (isNew)
                r->second = LiveTransportFor(map, spawnMap, ObjectGuid::Empty) ? 1 : 0;
            return r->second;
        };
        // 1 aboard (t filled, its rank in r), 0 no spawn at all, -1 a spawn off every transport.
        auto pick = [&](uint32 entry, bool creature, auto const& spawns, AboardTarget& t, int32& r) -> int32
        {
            if (spawns.empty())
                return 0;
            r = -1;
            for (auto const& p : spawns)
            {
                if (!transportMaps.contains(p.Map))
                    return -1;
                if (int32 const pr = rank(p.Map); pr > r)
                {
                    r = pr;
                    t = AboardTarget{ p.Map, entry, creature, p.X, p.Y, p.Z };
                }
            }
            return 1;
        };
        auto creatureAboard = [&](uint32 entry, AboardTarget& t, int32& r) { return pick(entry, true, GetCreatureSpawnPoints(entry), t, r); };
        auto objectAboard = [&](uint32 entry, AboardTarget& t, int32& r) { return pick(entry, false, BotWorldIndex::GameObjectSpawns(entry), t, r); };
        int32 r = 0;
        if (step.NpcId)
            return creatureAboard(step.NpcId, out, r) == 1;
        if (step.GameObjectId)
            return objectAboard(step.GameObjectId, out, r) == 1;
        bool const accept = step.QuestId && step.Action == BotGuideAction::Accept;
        bool const turnIn = step.QuestId && step.Action == BotGuideAction::TurnIn;
        if (!accept && !turnIn)
            return false;
        // Every spawned source of the quest must be aboard a transport: one on the ground is the one the step goes to.
        bool any = false;
        int32 bestRank = -1;
        auto take = [&](int32 verdict, AboardTarget const& t, int32 tr) -> bool
        {
            if (verdict == 0)
                return true;                                // an unspawned source is no one's
            if (verdict < 0)
                return false;
            if (tr > bestRank)
            {
                bestRank = tr;
                out = t;
            }
            any = true;
            return true;
        };
        AboardTarget t;
        if (accept)
        {
            for (uint32 const entry : sBotGuideMgr->GetQuestStarters(step.QuestId))
                if (!take(creatureAboard(entry, t, r), t, r))
                    return false;
            for (uint32 const entry : sBotGuideMgr->GetQuestStarterGameObjects(step.QuestId))
                if (!take(objectAboard(entry, t, r), t, r))
                    return false;
        }
        else
        {
            for (auto const& e : sObjectMgr->GetCreatureQuestInvolvedRelationReverseBounds(step.QuestId))
                if (!take(creatureAboard(e.second, t, r), t, r))
                    return false;
            for (auto const& e : sObjectMgr->GetGOQuestInvolvedRelationReverseBounds(step.QuestId))
                if (!take(objectAboard(e.second, t, r), t, r))
                    return false;
        }
        return any;
    }

    /// StepTargetAboard through the bot's cache (State::AboardCache), keyed by (route, step, map, instance,
    /// preferred spawn map) and recomputed after ABOARD_VERDICT_TTL_MS (the live-transport rank can change). A \a step that
    /// is not the bot's current route row is computed uncached.
    template <class StateT>
    bool StepTargetAboardCached(StateT& state, BotGuideStep const& step, Map* map, int32 preferSpawnMap, AboardTarget& out)
    {
        constexpr uint32 ABOARD_VERDICT_TTL_MS = 10000;
        if (!state.Route || state.Step >= state.Route->Steps.size() || &state.Route->Steps[state.Step] != &step)
            return StepTargetAboard(step, map, preferSpawnMap, out);
        auto& c = state.AboardCache;
        uint32 const now = getMSTime();
        if (!c.Valid || c.Route != state.Route || c.Step != state.Step || c.MapId != map->GetId() || c.InstanceId != map->GetInstanceId()
            || c.PreferSpawnMap != preferSpawnMap || getMSTimeDiff(c.Ms, now) >= ABOARD_VERDICT_TTL_MS)
        {
            AboardTarget t;
            c.Aboard = StepTargetAboard(step, map, preferSpawnMap, t);
            c.Route = state.Route;
            c.Step = state.Step;
            c.MapId = map->GetId();
            c.InstanceId = map->GetInstanceId();
            c.PreferSpawnMap = preferSpawnMap;
            c.Ms = now;
            c.Valid = true;
            c.SpawnMap = t.SpawnMap;
            c.Entry = t.Entry;
            c.Creature = t.Creature;
            c.X = t.X;
            c.Y = t.Y;
            c.Z = t.Z;
        }
        if (c.Aboard)
            out = AboardTarget{ c.SpawnMap, c.Entry, c.Creature, c.X, c.Y, c.Z };
        return c.Aboard;
    }

    /// Why a bot aboard a transport the boarding driver owns leaves it for \a step, or nullptr when it stays.
    /// It stays for a target aboard the same spawn map (\a targetAboardSame), for a row located on the transport's own
    /// spawn map (a transport-local row), for a row on the bot's map within 5 yd of the boarded point (\a pointSet: the
    /// guide locates every row aboard there), and for a row with no coordinate that names no target (a `stand` use / tip /
    /// ding / cast row: done where the bot stands). It leaves for a row located on another map (other_map), a row on the
    /// bot's map elsewhere (target_not_aboard), and a row with no coordinate that names a target - an npc, a gameobject,
    /// or for an accept / turnin its quest's starter / ender - which StepTargetAboard did not place aboard (no_coordinate).
    char const* TransportTakeOffWhy(Player const* bot, BotGuideStep const& step, bool targetAboardSame, bool pointSet, float pointX, float pointY)
    {
        if (targetAboardSame)
            return nullptr;
        if (step.HasCoordinate() && step.HasMapId)
        {
            if (!OnStepMap(bot, step.MapId))
                return "other_map";
            if (step.MapId != bot->GetMapId())
                return nullptr;
            if (pointSet && std::hypot(step.WorldX - pointX, step.WorldY - pointY) <= 5.0f)
                return nullptr;
            return "target_not_aboard";
        }
        if (step.HasCoordinate())
            return nullptr;
        bool const questGiver = step.QuestId && (step.Action == BotGuideAction::Accept || step.Action == BotGuideAction::TurnIn);
        if (step.NpcId || step.GameObjectId || questGiver)
            return "no_coordinate";
        return nullptr;
    }

    /// Where the transport-local point \a local will be in the world \a aheadMs from now, from the transport's
    /// own path (TransportTemplate::ComputePosition at its path timer plus \a aheadMs); its live position when the path
    /// has no answer.
    Position TransportPointAhead(Transport const* t, Position const& local, uint32 aheadMs, Position* shipOut = nullptr)
    {
        Position ship = t->GetPosition();
        if (aheadMs)
            if (TransportTemplate const* tmpl = sTransportMgr->GetTransportTemplate(t->GetEntry()))
                if (uint32 const period = t->GetTransportPeriod())
                {
                    TransportMovementState moveState;
                    size_t legIndex = 0;
                    if (Optional<Position> p = tmpl->ComputePosition(uint32((uint64(t->GetTimer()) + aheadMs) % period), &moveState, &legIndex))
                        ship = *p;
                }
        if (shipOut)
            *shipOut = ship;
        return ship.GetPositionWithOffset(local);
    }

    // The boarding driver's tunables (constants, no conf key).
    constexpr float BOARD_BODY_LIFT_YD = 1.5f;      // the intercept aims this far above the target's floor
    constexpr float BOARD_ATTACH_YD = 5.0f;         // the bot is attached once this close (3D) to the live aim point
    constexpr float BOARD_LAND_NEAR_YD = 3.0f;      // the bot lands at most this far (2D, transport frame) from the target
    constexpr float BOARD_NEAR_YD = 60.0f;          // within this the intercept is a straight line at BOARD_NEAR_SPEED
    constexpr float BOARD_NEAR_SPEED = 20.0f;
    constexpr uint32 BOARD_TIMEOUT_MS = 240000;     // a boarding that has not attached by then gives up for the step
    constexpr uint32 BOARD_RELAUNCH_MS = 3000;      // a far intercept is re-aimed at least this often
    constexpr uint32 BOARD_AIM_LOG_MS = 2000;
    constexpr uint32 BOARD_MOUNT_TRIES = 8;
    constexpr float TAKEOFF_OUT_YD = 25.0f;         // the take-off flies this far out from the transport's centre line
    constexpr float TAKEOFF_UP_YD = 10.0f;
    constexpr float TAKEOFF_CLEAR_YD = 12.0f;       // The take-off ends this far outside the transport model's side
    constexpr uint32 TAKEOFF_HOLD_MS = 5000;
}

void BotQuestMgr::AdoptRiddenTransport(Player* bot, State& state, TransportBase* ridden)
{
    State::TransportBoard& b = state.Board;
    if (b.Boarded || state.Trip.Mode || !ridden || !ridden->GetTransportGUID().IsMOTransport())
        return;
    // A bot that cannot fly never takes off (the take-off needs a flying mount), so adopting it would only spend its mount
    // tries and write a take_off_no_flying_mount row per step: a new character on the Exile's Reach ship (NPE - Alliance
    // Ship 333479, NPE - Horde Transport 349879, both single-map transports with passengers) is not adopted.
    if (!BotTravelMgr::CanFlyByTravel(bot))
        return;
    Map* const map = bot->GetMap();
    Transport* const t = map->GetTransport(ridden->GetTransportGUID());
    if (!t)
        return;
    int32 const spawnMap = t->GetMapIdForSpawning();
    if (spawnMap <= 0)
        return;
    auto const& entries = TransportEntriesBySpawnMap();
    auto const itr = entries.find(uint32(spawnMap));
    if (itr == entries.end() || std::ranges::find(itr->second, t->GetEntry()) == itr->second.end())
        return;
    // A boat or zeppelin the router rides crosses maps (its template has more than one): never adopted.
    TransportTemplate const* tmpl = sTransportMgr->GetTransportTemplate(t->GetEntry());
    if (!tmpl || tmpl->MapIds.size() != 1)
        return;
    uint32 const now = getMSTime();
    b = State::TransportBoard();
    b.Transport = t->GetGUID();
    b.Entry = t->GetEntry();
    b.SpawnMap = uint32(spawnMap);
    b.Step = state.Step;
    b.Attempt = state.EvAttemptId;
    b.StartedMs = now;
    b.Boarded = true;
    // The boarded point: the nearest route row at or before the cursor whose target is aboard this spawn map and that is
    // located on the bot's map (the guide locates every row aboard at the ground under the ship's path). Once per adoption,
    // so uncached.
    int64 pointFrom = -1;
    if (state.Route)
    {
        for (uint32 i = std::min<uint32>(state.Step + 1, uint32(state.Route->Steps.size())); i-- > 0;)
        {
            BotGuideStep const& s = state.Route->Steps[i];
            if (!(s.HasCoordinate() && s.HasMapId && s.MapId == bot->GetMapId()))
                continue;
            AboardTarget tg;
            if (StepTargetAboard(s, map, spawnMap, tg) && tg.SpawnMap == uint32(spawnMap))
            {
                b.PointX = s.WorldX;
                b.PointY = s.WorldY;
                b.PointSet = true;
                pointFrom = i;
                break;
            }
        }
    }
    BotGuideStep const* cur = state.Route && state.Step < state.Route->Steps.size() ? &state.Route->Steps[state.Step] : nullptr;
    Position const local = bot->m_movementInfo.transport.pos;
    BotEvent("Travel", "transport", "adopted").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
        .Str("transport", t->GetName()).UInt("transport_counter", t->GetGUID().GetCounter()).UInt("spawn_map", b.SpawnMap)
        .UInt("step", state.Step).UInt("zygor_step", cur ? cur->Order : 0u).Str("why", "login_aboard").Int("point_from", pointFrom)
        .Real("point_x", b.PointX).Real("point_y", b.PointY).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY())
        .Real("z", bot->GetPositionZ()).Real("local_x", local.GetPositionX()).Real("local_y", local.GetPositionY())
        .Real("local_z", local.GetPositionZ()).Real("ship_x", t->GetPositionX()).Real("ship_y", t->GetPositionY())
        .Real("ship_z", t->GetPositionZ()).Emit();
}

bool BotQuestMgr::DriveTransportBoard(Player* bot, State& state, BotGuideStep const& step, bool leaveOnly)
{
    State::TransportBoard& b = state.Board;
    uint32 const now = getMSTime();
    if (!bot->IsAlive() || bot->IsBeingTeleported() || bot->IsInFlight() || bot->GetVehicle())
        return false;

    // The take-off spline (below) holds the step until it ends.
    if (b.LeftMs)
    {
        if (b.LeftStep == state.Step && !bot->movespline->Finalized() && getMSTimeDiff(b.LeftMs, now) < TAKEOFF_HOLD_MS)
            return true;
        b.LeftMs = 0;
        b.LeftStep = UINT32_MAX;
    }

    // A bot this driver boarded that is off the transport now (a teleport, a death, a relog) boards afresh.
    if (b.Boarded && !bot->GetTransport())
    {
        b.Boarded = false;
        b.Step = UINT32_MAX;
    }
    if (!bot->GetTransport() && b.Attempt != state.EvAttemptId)
        b.Step = UINT32_MAX;                                // a new attempt at the step (a restage) starts its own boarding

    Map* const map = bot->GetMap();
    AboardTarget target;

    // Aboard: a transport this driver boarded the bot onto (or adopted: a bot the core restored aboard at login). A step
    // whose target rides the same transport stays aboard (the step's own action walks the deck to it); the rest is
    // TransportTakeOffWhy's: a step on another map, one on the bot's map away from the boarded point, or one with no
    // coordinate that names a target takes off.
    if (TransportBase* const ridden = bot->GetTransport())
    {
        if (!b.Boarded)
            AdoptRiddenTransport(bot, state, ridden);
        if (!b.Boarded || ridden->GetTransportGUID() != b.Transport)
            return false;
        bool const targetAboard = StepTargetAboardCached(state, step, map, int32(b.SpawnMap), target);
        char const* const why = TransportTakeOffWhy(bot, step, targetAboard && target.SpawnMap == b.SpawnMap, b.PointSet, b.PointX, b.PointY);
        if (!why)
            return false;
        if (bot->IsInCombat() || b.GaveUpStep == state.Step)
            return false;
        if (bot->HasUnitState(UNIT_STATE_CASTING))
            return true;
        RefreshStepBudget(state, now);
        state.RestExit = "transport take-off";
        if (!bot->IsMounted() && b.LeaveMountTries < BOARD_MOUNT_TRIES)
        {
            ++b.LeaveMountTries;
            std::string summary;
            bool indoors = false;
            bool const ok = sBotTravelMgr->TryStartMount(bot, 1000.0f, summary, &indoors, /*walkBlocked*/ true);
            BotEvent("Travel", "transport", "mount").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("for", "take_off")
                .UInt("transport_entry", b.Entry).Bool("ok", ok).Str("summary", summary).Bool("indoors", indoors)
                .UInt("try", b.LeaveMountTries).Emit();
            return true;
        }
        Transport* const t = map->GetTransport(ridden->GetTransportGUID());
        Position const local = bot->m_movementInfo.transport.pos;
        Position const ship = t ? t->GetPosition() : Position();
        bool const flies = sBotTravelMgr->MountFlies(bot);
        // Off a flying transport only on a flying mount: detached without one, the bot falls from the deck (The Skybreaker
        // flies ~230 yd over the ground). It stays aboard and the step's own path runs (it ends at the step's budget).
        if (!flies)
        {
            if (b.GaveUpStep != state.Step)
            {
                b.GaveUpStep = state.Step;
                BotEvent("Travel", "transport", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId)
                    .UInt("transport_entry", b.Entry).Str("why", "take_off_no_flying_mount").Bool("mounted", bot->IsMounted())
                    .UInt("tries", b.LeaveMountTries).UInt("step", state.Step).UInt("zygor_step", step.Order).Emit();
            }
            return false;
        }
        float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
        bot->StopMoving();
        ridden->RemovePassenger(bot);
        b.Boarded = false;
        b.Transport.Clear();
        // Out sideways past the transport model's bounds (its GameObjectDisplayInfo GeoBox, in the transport's
        // frame) on the bot's side of the deck, and up. The model is in the map's dynamic tree, so a take-off point still
        // under the hull (The Skybreaker's box runs x -110..64, y -50..50: 25 yd astern of Chief Engineer Boltwrench's
        // stern spot is x -70) is covered sky to the flight planner, and every heading of its covered exit is refused.
        // Without display data: out from the transport's centre line, as before.
        G3D::Vector3 out;
        char const* takeoffRule = "centre_line";
        GameObjectDisplayInfoEntry const* const box = t ? sGameObjectDisplayInfoStore.LookupEntry(t->GetGOInfo()->displayId) : nullptr;
        if (box)
        {
            float const side = local.GetPositionY() < 0.0f ? -1.0f : 1.0f;
            float const half = (side > 0.0f ? box->GeoBoxMax.Y : -box->GeoBoxMin.Y) * t->GetObjectScale();
            Position const outLocal(local.GetPositionX(), side * (std::max(half, std::fabs(local.GetPositionY())) + TAKEOFF_CLEAR_YD),
                local.GetPositionZ() + TAKEOFF_UP_YD);
            Position const w = t->GetPositionWithOffset(outLocal);
            out = G3D::Vector3(w.GetPositionX(), w.GetPositionY(), w.GetPositionZ());
            takeoffRule = "model_box";
        }
        else
        {
            float dx = bx - ship.GetPositionX(), dy = by - ship.GetPositionY();
            float const d = std::hypot(dx, dy);
            if (d < 1.0f)
            {
                dx = std::cos(ship.GetOrientation() + float(M_PI) / 2.0f);
                dy = std::sin(ship.GetOrientation() + float(M_PI) / 2.0f);
            }
            else
            {
                dx /= d;
                dy /= d;
            }
            out = G3D::Vector3(bx + dx * TAKEOFF_OUT_YD, by + dy * TAKEOFF_OUT_YD, bz + TAKEOFF_UP_YD);
        }
        if (flies)
        {
            bot->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
            float const speed = BOARD_NEAR_SPEED;
            bot->GetMotionMaster()->LaunchMoveSpline([out, speed](Movement::MoveSplineInit& init)
            {
                init.MoveTo(out.x, out.y, out.z, false);
                init.SetFly();
                init.SetVelocity(speed);
            }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
            b.LeftMs = now;
            b.LeftStep = state.Step;
        }
        BotEvent("Travel", "transport", "left").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("transport", t ? t->GetName() : std::string()).Str("why", why)
            .Int("step_map", step.HasCoordinate() && step.HasMapId ? int64(step.MapId) : -1).Bool("pre_route", leaveOnly)
            .UInt("step", state.Step).UInt("zygor_step", step.Order)
            .Real("x", bx).Real("y", by).Real("z", bz).Real("ship_x", ship.GetPositionX()).Real("ship_y", ship.GetPositionY())
            .Real("ship_z", ship.GetPositionZ()).Real("ship_o", ship.GetOrientation()).Real("local_x", local.GetPositionX())
            .Real("local_y", local.GetPositionY()).Real("local_z", local.GetPositionZ()).Bool("mounted", bot->IsMounted())
            .Bool("flies", flies).Str("takeoff_rule", takeoffRule).Real("takeoff_x", out.x).Real("takeoff_y", out.y).Real("takeoff_z", out.z)
            .Real("next_x", step.WorldX).Real("next_y", step.WorldY).Emit();
        state.TravelStartedStep = UINT32_MAX;
        state.TravelCheckStep = UINT32_MAX;
        state.HasMoveTarget = false;
        return flies;
    }

    // Not aboard: board when the step's target spawns only aboard a transport that is live on this map. The pre-route call
    // never boards.
    if (leaveOnly)
        return false;
    bool const targetAboard = StepTargetAboardCached(state, step, map, b.Boarded ? int32(b.SpawnMap) : -1, target);
    if (!targetAboard || b.GaveUpStep == state.Step)
        return false;
    Transport* const t = LiveTransportFor(map, target.SpawnMap, b.Transport);
    if (!t)
    {
        if (b.RefusedStep != state.Step)
        {
            b.RefusedStep = state.Step;
            BotEvent("Travel", "transport", "refused").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("why", "no_live_transport")
                .UInt("spawn_map", target.SpawnMap).UInt("target_entry", target.Entry).UInt("map", bot->GetMapId())
                .UInt("step", state.Step).UInt("zygor_step", step.Order).Emit();
        }
        return false;
    }
    if (b.Step != state.Step || b.Transport != t->GetGUID() || b.TargetEntry != target.Entry)
    {
        b = State::TransportBoard();
        b.Transport = t->GetGUID();
        b.Entry = t->GetEntry();
        b.SpawnMap = target.SpawnMap;
        b.TargetEntry = target.Entry;
        b.LocalX = target.X;
        b.LocalY = target.Y;
        b.LocalZ = target.Z;
        b.Step = state.Step;
        b.Attempt = state.EvAttemptId;
        b.PointX = step.WorldX;
        b.PointY = step.WorldY;
        b.PointSet = step.HasWorldCoordinate;
        b.StartedMs = now;
        sBotTravelMgr->CancelFlightLeg(bot, "transport_board");
        if (state.Trip.Mode)
        {
            CloseTripEvent(bot, state, "abandoned", "the step's target rides a transport: boarding it by flight");
            ClearTravelPlan(state);
        }
        state.HasMoveTarget = false;
        BotEvent("Travel", "transport", "target").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("transport", t->GetName()).Str("transport_guid", t->GetGUID().ToString()).UInt("transport_counter", t->GetGUID().GetCounter()).UInt("spawn_map", b.SpawnMap)
            .UInt("target_entry", target.Entry).Bool("target_creature", target.Creature).Real("local_x", b.LocalX)
            .Real("local_y", b.LocalY).Real("local_z", b.LocalZ).Real("ship_x", t->GetPositionX()).Real("ship_y", t->GetPositionY())
            .Real("ship_z", t->GetPositionZ()).Real("ship_o", t->GetOrientation()).UInt("path_timer", t->GetTimer() % std::max<uint32>(1, t->GetTransportPeriod()))
            .UInt("period", t->GetTransportPeriod()).Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .Real("dist", bot->GetExactDist(t->GetPositionWithOffset(Position(b.LocalX, b.LocalY, b.LocalZ)))).UInt("step", state.Step)
            .UInt("zygor_step", step.Order).Emit();
    }
    if (getMSTimeDiff(b.StartedMs, now) > BOARD_TIMEOUT_MS)
    {
        b.GaveUpStep = state.Step;
        Position const live = t->GetPositionWithOffset(Position(b.LocalX, b.LocalY, b.LocalZ + BOARD_BODY_LIFT_YD));
        BotEvent("Travel", "transport", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("why", "timeout").UInt("after_s", BOARD_TIMEOUT_MS / IN_MILLISECONDS).UInt("launches", b.Launches)
            .Real("dist", bot->GetExactDist(live)).Bool("mounted", bot->IsMounted()).Bool("flies", sBotTravelMgr->MountFlies(bot)).Emit();
        if (!bot->movespline->Finalized())
            bot->StopMoving();
        return false;
    }
    if (bot->IsInCombat())
        return false;
    if (bot->HasUnitState(UNIT_STATE_CASTING))
        return true;
    RefreshStepBudget(state, now);
    state.RestExit = "transport board";

    Position const localAim(b.LocalX, b.LocalY, b.LocalZ + BOARD_BODY_LIFT_YD);
    Position const liveAim = t->GetPositionWithOffset(localAim);
    float const dist = bot->GetExactDist(liveAim);

    // Close enough: on the deck. A client in the air over the deck lands on it and its movement packets carry the
    // transport (WorldSession::HandleMovementOpcode adds it as a passenger); the bot is attached the same way, at its own
    // place over the deck, on the target's floor.
    if (dist <= BOARD_ATTACH_YD && sBotTravelMgr->MountFlies(bot))
    {
        Position local = t->GetPositionOffsetTo(bot->GetPosition());
        float ldx = local.GetPositionX() - b.LocalX, ldy = local.GetPositionY() - b.LocalY;
        float const ld = std::hypot(ldx, ldy);
        if (ld > BOARD_LAND_NEAR_YD)
        {
            ldx *= BOARD_LAND_NEAR_YD / ld;
            ldy *= BOARD_LAND_NEAR_YD / ld;
        }
        float const lo = Position::NormalizeOrientation(std::atan2(-ldy, -ldx));   // facing the target
        local.Relocate(b.LocalX + ldx, b.LocalY + ldy, b.LocalZ, lo);
        float const fromX = bot->GetPositionX(), fromY = bot->GetPositionY(), fromZ = bot->GetPositionZ();
        bot->StopMoving();
        t->AddPassenger(bot, local);
        bot->m_movementInfo.transport.seat = -1;
        bot->m_movementInfo.transport.time = getMSTime();
        Position const world = t->GetPositionWithOffset(local);
        map->PlayerRelocation(bot, world.GetPositionX(), world.GetPositionY(), world.GetPositionZ(), world.GetOrientation());
        sBotTravelMgr->Dismount(bot);
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
        bot->StopMoving();
        b.Boarded = bot->GetTransport() != nullptr;
        b.LeaveMountTries = 0;
        BotEvent("Travel", "transport", "boarded").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("transport", t->GetName()).Str("transport_guid", t->GetGUID().ToString()).UInt("transport_counter", t->GetGUID().GetCounter()).Bool("attached", b.Boarded)
            .Str("how", "flight").Real("from_x", fromX).Real("from_y", fromY).Real("from_z", fromZ)
            .Real("x", bot->GetPositionX()).Real("y", bot->GetPositionY()).Real("z", bot->GetPositionZ())
            .Real("ship_x", t->GetPositionX()).Real("ship_y", t->GetPositionY()).Real("ship_z", t->GetPositionZ())
            .Real("ship_o", t->GetOrientation()).UInt("path_timer", t->GetTimer() % std::max<uint32>(1, t->GetTransportPeriod()))
            .Bool("ship_stopped", t->IsStopped()).Real("local_x", local.GetPositionX()).Real("local_y", local.GetPositionY())
            .Real("local_z", local.GetPositionZ()).Real("target_local_x", b.LocalX).Real("target_local_y", b.LocalY)
            .Real("target_local_z", b.LocalZ).Real("dist", dist).UInt("target_entry", b.TargetEntry).UInt("launches", b.Launches)
            .UInt("ms", getMSTimeDiff(b.StartedMs, now)).UInt("step", state.Step).UInt("zygor_step", step.Order).Emit();
        state.TravelStartedStep = UINT32_MAX;
        state.TravelCheckStep = UINT32_MAX;
        return true;
    }

    // Mount up (on the warband flying mount) before the flight.
    if (!bot->IsMounted())
    {
        if (b.MountTries >= BOARD_MOUNT_TRIES)
        {
            b.GaveUpStep = state.Step;
            BotEvent("Travel", "transport", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
                .Str("why", "no_mount").UInt("tries", b.MountTries).Emit();
            return false;
        }
        ++b.MountTries;
        std::string summary;
        bool indoors = false;
        bool const ok = sBotTravelMgr->TryStartMount(bot, 1000.0f, summary, &indoors, /*walkBlocked*/ true);
        BotEvent("Travel", "transport", "mount").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).Str("for", "board")
            .UInt("transport_entry", b.Entry).Bool("ok", ok).Str("summary", summary).Bool("indoors", indoors).UInt("try", b.MountTries).Emit();
        return true;
    }
    if (!sBotTravelMgr->MountFlies(bot))
    {
        b.GaveUpStep = state.Step;
        AreaTableEntry const* here = sAreaTableStore.LookupEntry(bot->GetAreaId());
        BotEvent("Travel", "transport", "failed").Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry)
            .Str("why", "mount_does_not_fly_here").UInt("area", bot->GetAreaId())
            .UInt("mountflags", here ? uint32(here->GetMountFlags().AsUnderlyingType()) : 0u).Emit();
        return false;
    }

    // The intercept: where the deck point will be when the bot gets there (the transport's own path ahead), re-aimed as
    // the bot closes in. Far, the open-flight shape (climb, cruise, descend) to it; near, a straight line.
    float const flySpeed = std::max(sBotConfig->Travel.Flight.Speed, 7.0f);
    bool const near = dist <= BOARD_NEAR_YD;
    float const speed = near ? std::min(BOARD_NEAR_SPEED, flySpeed) : flySpeed;
    Position aim = liveAim, ship = t->GetPosition();
    uint32 aheadMs = 0;
    for (uint32 i = 0; i < 4; ++i)
    {
        aheadMs = std::min<uint32>(120000, uint32(bot->GetExactDist(aim) / speed * 1000.0f));
        aim = TransportPointAhead(t, localAim, aheadMs, &ship);
    }
    std::vector<G3D::Vector3> path;
    std::string shape = "direct";
    std::string refusal;
    G3D::Vector3 const from(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 const to(aim.GetPositionX(), aim.GetPositionY(), aim.GetPositionZ());
    if (!near)
    {
        BotTravelMgr::FlightPlan const plan = sBotTravelMgr->PlanFlightLine(bot, to.x, to.y, to.z);
        if (plan.Ok && plan.Path.size() >= 2)
        {
            path = plan.Path;
            shape = "open";
            // The plan's own length is the time to the deck: aim once more at the deck at that time.
            uint32 const planMs = std::min<uint32>(120000, uint32(plan.Length / speed * 1000.0f));
            Position const again = TransportPointAhead(t, localAim, planMs, &ship);
            if (again.GetExactDist(aim) > 3.0f)
            {
                aheadMs = planMs;
                aim = again;
                path.back() = G3D::Vector3(aim.GetPositionX(), aim.GetPositionY(), aim.GetPositionZ());
            }
        }
        else
            refusal = plan.Refusal;
    }
    if (path.empty())
        path = { from, G3D::Vector3(aim.GetPositionX(), aim.GetPositionY(), aim.GetPositionZ()) };
    else
        path.front() = from;

    G3D::Vector3 const end = path.back();
    bool const splineDone = bot->movespline->Finalized();
    float const moved = std::hypot(end.x - b.AimX, end.y - b.AimY) + std::fabs(end.z - b.AimZ);
    bool const relaunch = !b.Launches || splineDone || moved > std::max(1.5f, dist * 0.05f)
        || (!near && getMSTimeDiff(b.LaunchMs, now) >= BOARD_RELAUNCH_MS);
    if (relaunch && (end - from).length() >= 0.5f)
    {
        bot->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
        bot->GetMotionMaster()->LaunchMoveSpline([path, speed](Movement::MoveSplineInit& init)
        {
            init.MovebyPath(path);
            init.SetFly();
            init.SetVelocity(speed);
        }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
        b.AimX = end.x;
        b.AimY = end.y;
        b.AimZ = end.z;
        b.LaunchMs = now;
        ++b.Launches;
    }
    if (!b.AimLogMs || getMSTimeDiff(b.AimLogMs, now) >= BOARD_AIM_LOG_MS)
    {
        b.AimLogMs = now;
        BotEvent ev("Travel", "transport", "aim");
        ev.Bot(bot).Span(state.EvAttemptId, state.Trip.EvTripId).UInt("transport_entry", b.Entry).Str("transport", t->GetName())
            .Real("x", from.x).Real("y", from.y).Real("z", from.z)
            .Real("ship_x", t->GetPositionX()).Real("ship_y", t->GetPositionY()).Real("ship_z", t->GetPositionZ()).Real("ship_o", t->GetOrientation())
            .UInt("path_timer", t->GetTimer() % std::max<uint32>(1, t->GetTransportPeriod())).Bool("ship_stopped", t->IsStopped())
            .Real("local_x", localAim.GetPositionX()).Real("local_y", localAim.GetPositionY()).Real("local_z", localAim.GetPositionZ())
            .Real("live_x", liveAim.GetPositionX()).Real("live_y", liveAim.GetPositionY()).Real("live_z", liveAim.GetPositionZ())
            .Real("aim_x", aim.GetPositionX()).Real("aim_y", aim.GetPositionY()).Real("aim_z", aim.GetPositionZ()).UInt("ahead_ms", aheadMs)
            .Real("dist", dist).Real("speed", speed).Str("shape", shape).UInt("points", uint32(path.size())).Bool("relaunched", relaunch)
            .UInt("launches", b.Launches);
        if (!refusal.empty())
            ev.Str("open_refused", refusal);
        ev.Emit();
    }
    return true;
}
