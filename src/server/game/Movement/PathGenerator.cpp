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

#include "PathGenerator.h"
#include <atomic>
#include <chrono>
#include <mutex>
#include "BotEventLog.h"
#include "BotPerf.h"
#include "Creature.h"
#include "DetourCommon.h"
#include "DetourNavMeshQuery.h"
#include "DetourNode.h"
#include "DisableMgr.h"
#include "GameObject.h"
#include "G3DPosition.hpp"
#include "Log.h"
#include "MMapManager.h"
#include "Map.h"
#include "Player.h"
#include "WorldSession.h"
#include "Metric.h"
#include "PathSearchRules.h"
#include "PhasingHandler.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "StringFormat.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <unordered_map>
#include <vector>

namespace
{
    // Fire immunity that outlasts a walk over magma: an aura with no end or at least a minute left, so a short
    // defensive immunity never plans a path that ends inside a lava pool.
    bool HasLastingFireImmunity(Unit const* unit)
    {
        for (AuraType type : { SPELL_AURA_SCHOOL_IMMUNITY, SPELL_AURA_DAMAGE_IMMUNITY })
            for (AuraEffect const* effect : unit->GetAuraEffectsByType(type))
                if (effect->GetMiscValue() & SPELL_SCHOOL_MASK_FIRE)
                    if (Aura const* aura = effect->GetBase(); aura->GetDuration() < 0 || aura->GetDuration() >= 60000)
                        return true;
        return false;
    }
}

////////////////// PathGenerator //////////////////
// The cost multiple a bot's search pays for a NAV_BOT_LIQUID_HAZARD poly when it may cross one.
static constexpr float LIQUID_HAZARD_COST = 25.0f;
// An end farther than this from its poly is far from the navmesh (PATHFIND_FARFROMPOLY_END).
static constexpr float FAR_FROM_POLY_YD = 7.0f;
// A walk starts and ends on the nearest polygon and cuts its corners by SMOOTH_PATH_SLOP: what it can be shorter than the way
// between its two points.
static constexpr float REACH_SLACK_YD = 5.0f;
static constexpr std::size_t REACH_POLYS = 512;
// The most polygons of a part of the navmesh that is searched whole from the end's side.
static constexpr std::size_t SMALL_PART_POLYS = 1024;

namespace
{
    // Calls \a found with the neighbour tile's coordinates for each border edge of the polygon that leads into a tile the navmesh
    // does not hold, until it returns false.
    template <typename Found>
    void EachUnloadedEdge(dtNavMesh const* navMesh, dtMeshTile const* tile, dtPoly const* poly, Found&& found)
    {
        if (!tile || !poly || poly->getType() == DT_POLYTYPE_OFFMESH_CONNECTION)
            return;
        for (int j = 0; j < int(poly->vertCount); ++j)
        {
            if (!(poly->neis[j] & DT_EXT_LINK))
                continue;
            bool linked = false;
            for (unsigned int k = poly->firstLink; k != DT_NULL_LINK && !linked; k = tile->links[k].next)
                linked = tile->links[k].edge == j;
            if (linked)
                continue;
            int nx = tile->header->x, ny = tile->header->y;
            switch (poly->neis[j] & 0xff)
            {
                case 0: ++nx; break;
                case 2: ++ny; break;
                case 4: --nx; break;
                case 6: --ny; break;
                default: continue;
            }
            dtMeshTile const* neighbours[4];
            if (navMesh->getTilesAt(nx, ny, neighbours, 4) > 0)
                continue;               // the neighbour tile is loaded: a real edge at the seam
            if (!found(nx, ny))
                return;
        }
    }

    // Whether an off-mesh link that leads one way only starts in the tile or one beside it (a link lands at most one tile away).
    bool HasOneWayLinkNear(dtNavMesh const* navMesh, dtMeshTile const* tile)
    {
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy)
            {
                dtMeshTile const* tiles[4];
                int const count = navMesh->getTilesAt(tile->header->x + dx, tile->header->y + dy, tiles, 4);
                for (int i = 0; i < count; ++i)
                    for (int k = 0; k < tiles[i]->header->offMeshConCount; ++k)
                        if (!(tiles[i]->offMeshCons[k].flags & DT_OFFMESH_CON_BIDIR))
                            return true;
            }
        return false;
    }

    template <typename Next>
    void EachNextPoly(dtNavMesh const* navMesh, dtQueryFilter const& filter, dtPolyRef ref, Next&& next)
    {
        dtMeshTile const* tile = nullptr;
        dtPoly const* poly = nullptr;
        if (dtStatusFailed(navMesh->getTileAndPolyByRef(ref, &tile, &poly)))
            return;
        for (unsigned int k = poly->firstLink; k != DT_NULL_LINK; k = tile->links[k].next)
        {
            dtPolyRef const other = tile->links[k].ref;
            dtMeshTile const* otherTile = nullptr;
            dtPoly const* otherPoly = nullptr;
            if (other && dtStatusSucceed(navMesh->getTileAndPolyByRef(other, &otherTile, &otherPoly)) && filter.passFilter(other, otherTile, otherPoly))
                next(other);
        }
    }
}

PathGenerator::PathGenerator(WorldObject const* owner) :
    _polyLength(0), _type(PATHFIND_BLANK), _useStraightPath(false),
    _forceDestination(false), _pointPathLimit(MAX_POINT_PATH_LENGTH), _useRaycast(false),
    _startPosition(PositionToVector3(owner->GetPosition())), _endPosition(G3D::Vector3::zero()), _source(owner), _navMesh(nullptr),
    _navMeshQuery(nullptr)
{
    memset(_pathPolyRefs, 0, sizeof(_pathPolyRefs));

    TC_LOG_DEBUG("maps.mmaps", "++ PathGenerator::PathGenerator for {}", _source->GetGUID().ToString());

    uint32 mapId = PhasingHandler::GetTerrainMapId(_source->GetPhaseShift(), _source->GetMapId(), _source->GetMap()->GetTerrain(), _startPosition.x, _startPosition.y);
    _navMapId = mapId;
    if (DisableMgr::IsPathfindingEnabled(_source->GetMapId()))
    {
        MMAP::MMapManager* mmap = MMAP::MMapManager::instance();
        _navMeshQuery = mmap->GetNavMeshQuery(mapId, _source->GetMapId(), _source->GetInstanceId());
        _navMesh = _navMeshQuery ? _navMeshQuery->getAttachedNavMesh() : mmap->GetNavMesh(mapId, _source->GetInstanceId());
    }

    CreateFilter();
}

PathGenerator::~PathGenerator()
{
    TC_LOG_DEBUG("maps.mmaps", "++ PathGenerator::~PathGenerator() for {}", _source->GetGUID().ToString());
}

bool PathGenerator::CalculatePath(float srcX, float srcY, float srcZ, float destX, float destY, float destZ, bool forceDest)
{
    if (!Trinity::IsValidMapCoord(destX, destY, destZ) || !Trinity::IsValidMapCoord(srcX, srcY, srcZ))
        return false;

    TC_METRIC_DETAILED_EVENT("mmap_events", "CalculatePath", "");

    // The previous search's cut row that no launch took is a probe.
    _pendingCut.Write(false);

    G3D::Vector3 dest(destX, destY, destZ);
    SetEndPosition(dest);

    G3D::Vector3 start(srcX, srcY, srcZ);
    SetStartPosition(start);

    _forceDestination = forceDest;

    TC_LOG_DEBUG("maps.mmaps", "++ PathGenerator::CalculatePath() for {}", _source->GetGUID().ToString());

    // make sure navMesh works - we can run on map w/o mmap
    // check if the start and end point have a .mmtile loaded (can we pass via not loaded tile on the way?)
    Unit const* _sourceUnit = _source->ToUnit();
    if (!_navMesh || !_navMeshQuery)
        _shortcutCause = "no_navmesh";
    else if (_sourceUnit && _sourceUnit->HasUnitState(UNIT_STATE_IGNORE_PATHFINDING))
        _shortcutCause = "ignore_pathfinding";
    else if (!HaveTile(start))
        _shortcutCause = "start_tile";
    else if (!HaveTile(dest))
        _shortcutCause = "dest_tile";
    else
        _shortcutCause = nullptr;

    if (_shortcutCause)
    {
        BuildShortcut();
        _type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);
        CutAtClosedDoor();
        return true;
    }

    _shortcutCause = "none";
    struct SearchPerf
    {
        PathGenerator const& Path;
        std::optional<BotPerf::Scope> Scope;
        ~SearchPerf()
        {
            if (Scope && (Path._type & (PATHFIND_NOPATH | PATHFIND_INCOMPLETE)))
                BotPerf::CountActed(BotPerf::Id::PathSearch);
        }
    } searchPerf{ *this, {} };
    if (Player const* const player = _source->ToPlayer(); player && player->GetSession() && player->GetSession()->IsBotSession())
        searchPerf.Scope.emplace(BotPerf::Id::PathSearch);
    UpdateFilter();

    // The search pays for crossing a closed door of the mover's own map (PathDoorFilter).
    Map const* const map = _source->IsInWorld() ? _source->GetMap() : nullptr;
    _filter.SetDoors(map && map->HasDoors() && map->Instanceable() ? map : nullptr, &_source->GetPhaseShift());
    _doorAround = DoorAround();
    auto build = [&]
    {
        _plainSearched = false;
        _plainDoor = nullptr;
        if (_filter.HasDoors())
        {
            // The door-cost search's time (BotPerf path_door_search; acted = it met a closed door).
            {
                BotPerf::Scope const doorSearchScope(BotPerf::Id::PathDoorSearch);
                BuildPolyPath(start, dest);
            }
            if (_filter.GetDoorMet())
                BotPerf::CountActed(BotPerf::Id::PathDoorSearch);
        }
        else
            BuildPolyPath(start, dest);
        RetryAcrossLiquid(start, dest);
    };
    build();
    // A corridor kept from the previous search (BuildPolyPath's prefix reuse: the mover's poly is on it) was
    // never searched with the door cost toward this end, and a door it crosses (into a cell the previous end lay in)
    // cuts this path at the mover's feet, and every later search keeps the same prefix: the corridor is searched anew.
    if (_corridorReused && _filter.HasDoors() && PathCrossesClosedDoor())
    {
        Clear();
        UpdateFilter();
        _filter.SetDoors(map, &_source->GetPhaseShift());
        build();
    }
    CutAtClosedDoor();

    // The search met a closed door and its path does not cross one. Whether it went around a door is the plain search's
    // answer (no door cost): one more search, only for a path a bot row may be written about - a bot's own, or a creature's
    // whose victim is a bot. When BuildPolyPath already ran that plain search (PlainResearch), its answer is
    // kept (_plainDoor: the door its corridor crosses when it did not reach; none when its corridor became the path) and
    // the search is not run again.
    if (_filter.GetDoorMet() && !_doorCut.Cut && !(_type & PATHFIND_NOPATH))
    {
        Player const* const bot = BotDoorRows::AsBot(_source->ToUnit());
        if (WritesDoorRows())
        {
            _filter.SetDoors(nullptr, nullptr);
            if (GameObject const* door = _plainSearched ? _plainDoor : PlainPathDoor())
            {
                _doorAround.DoorSpawnId = door->GetSpawnId();
                _doorAround.DoorEntry = door->GetEntry();
                if (bot)
                    BotDoorRows::Around(bot, bot, "path", _doorAround.DoorSpawnId, _doorAround.DoorEntry, uint32(_type),
                        _actualEndPosition.x, _actualEndPosition.y, _actualEndPosition.z);
            }
        }
    }
    _filter.SetDoors(nullptr, nullptr);
    return true;
}

GameObject const* PathGenerator::PlainPathDoor() const
{
    if (!_navMeshQuery || _diag.StartPoly == INVALID_POLYREF || _diag.EndPoly == INVALID_POLYREF || !_source->IsInWorld())
        return nullptr;
    dtQueryFilter const plain = _filter;    // the base filter: the NAV_* flags, no door cost
    float const startPoint[VERTEX_SIZE] = { _startPosition.y, _startPosition.z, _startPosition.x };
    float const endPoint[VERTEX_SIZE] = { _endPosition.y, _endPosition.z, _endPosition.x };
    dtPolyRef polys[MAX_PATH_LENGTH];
    int polyCount = 0;
    {
        // The plain re-search's time (BotPerf path_door_plain; acted = it reached the end polygon).
        BotPerf::Scope const plainScope(BotPerf::Id::PathDoorPlain);
        if (dtStatusFailed(_navMeshQuery->findPath(_diag.StartPoly, _diag.EndPoly, startPoint, endPoint, &plain, polys, &polyCount, MAX_PATH_LENGTH))
            || polyCount < 1)
            return nullptr;
    }
    if (polys[polyCount - 1] == _diag.EndPoly)
        BotPerf::CountActed(BotPerf::Id::PathDoorPlain);
    return CorridorDoor(startPoint, endPoint, polys, polyCount);
}

bool PathGenerator::WritesDoorRows() const
{
    Unit const* const unit = _source->ToUnit();
    return BotDoorRows::AsBot(unit) || (unit && unit->ToCreature() && BotDoorRows::AsBot(unit->GetVictim()));
}

GameObject const* PathGenerator::CorridorDoor(float const* startPoint, float const* endPoint, dtPolyRef const* polys, int polyCount) const
{
    if (polyCount < 1 || !_source->IsInWorld())
        return nullptr;
    float points[MAX_POINT_PATH_LENGTH * VERTEX_SIZE];
    int pointCount = 0;
    if (dtStatusFailed(_navMeshQuery->findStraightPath(startPoint, endPoint, polys, polyCount, points, nullptr, nullptr, &pointCount,
        MAX_POINT_PATH_LENGTH)) || pointCount < 2)
        return nullptr;
    Map const* const map = _source->GetMap();
    for (int i = 1; i < pointCount; ++i)
    {
        G3D::Vector3 const a(points[(i - 1) * VERTEX_SIZE + 2], points[(i - 1) * VERTEX_SIZE], points[(i - 1) * VERTEX_SIZE + 1]);
        G3D::Vector3 const b(points[i * VERTEX_SIZE + 2], points[i * VERTEX_SIZE], points[i * VERTEX_SIZE + 1]);
        if (GameObject const* door = map->GetClosedDoorOnSegment(_source->GetPhaseShift(), a, b))
            return door;
    }
    return nullptr;
}

bool PathGenerator::NeedsPlainResearch(dtStatus status, uint32 polyCount) const
{
    // A corridor cut to the polygon budget (DT_BUFFER_TOO_SMALL) whose search did reach the end is not partial: it is the
    // door-cost route's first polygons, and the plain search would answer no better.
    return _filter.HasDoors() && _filter.GetDoorMet() && PathSearchRules::PlainSearchDiffers(dtStatusFailed(status) || !polyCount,
        (status & DT_PARTIAL_RESULT) != 0, (status & DT_OUT_OF_NODES) != 0);
}

bool PathGenerator::PlainResearch(dtPolyRef startPoly, dtPolyRef endPoly, float const* startPoint, float const* endPoint, dtPolyRef* polys,
    uint32& polyCount, uint32 maxPolys, dtStatus& status)
{
    _plainSearched = true;
    if (!maxPolys || maxPolys > MAX_PATH_LENGTH)
        return false;
    PathDoorFilter plain = _filter;     // the NAV_* flags, no door cost
    plain.SetDoors(nullptr, nullptr);
    plain.SetLiquidCost(1.0f);
    dtPolyRef found[MAX_PATH_LENGTH];
    int foundCount = 0;
    dtStatus foundStatus;
    {
        BotPerf::Scope const plainScope(BotPerf::Id::PathDoorPlain);
        foundStatus = _navMeshQuery->findPath(startPoly, endPoly, startPoint, endPoint, &plain, found, &foundCount, int(maxPolys));
    }
    _filter.NoteLiquid(plain.LiquidMet());
    if (dtStatusFailed(foundStatus) || foundCount < 1 || found[foundCount - 1] != endPoly)
    {
        // The door-cost corridor stays; whether it went around a door is this plain corridor's answer (PlainPathDoor).
        if (dtStatusSucceed(foundStatus) && foundCount > 0 && WritesDoorRows())
            _plainDoor = CorridorDoor(startPoint, endPoint, found, foundCount);
        return false;
    }
    BotPerf::CountActed(BotPerf::Id::PathDoorPlain);
    memcpy(polys, found, foundCount * sizeof(dtPolyRef));
    polyCount = uint32(foundCount);
    status = foundStatus;
    return true;
}

bool PathDoorFilter::passFilter(dtPolyRef const ref, dtMeshTile const* tile, dtPoly const* poly) const
{
    if (poly->flags & (NAV_BOT_LIQUID_HAZARD | NAV_MAGMA_SLIME))
        _liquidMet = true;
    return dtQueryFilter::passFilter(ref, tile, poly);
}

float PathDoorFilter::getCost(float const* pa, float const* pb,
    dtPolyRef const prevRef, dtMeshTile const* prevTile, dtPoly const* prevPoly,
    dtPolyRef const curRef, dtMeshTile const* curTile, dtPoly const* curPoly,
    dtPolyRef const nextRef, dtMeshTile const* nextTile, dtPoly const* nextPoly) const
{
    float cost = dtQueryFilter::getCost(pa, pb, prevRef, prevTile, prevPoly, curRef, curTile, curPoly, nextRef, nextTile, nextPoly);
    if (_liquidCost > 1.0f && curPoly && (curPoly->flags & (NAV_BOT_LIQUID_HAZARD | NAV_MAGMA_SLIME)))
        cost *= _liquidCost;
    if (_avoid && std::find(_avoid->begin(), _avoid->end(), uint64(curRef)) != _avoid->end())
        cost += AVOID_COST;
    if (!_map || !_phaseShift)
        return cost;
    // Detour's (y, z, x) order to world (x, y, z). A search step runs between portal midpoints, and a door standing on a
    // portal is met only at a step's end or start, where a ray misses it: the rays run DOOR_STEP_REACH_YD longer at both
    // ends. A step pays only when it passes the door leaf's middle itself, so a crossing the search makes in
    // several steps (into the doorway, through the leaf, out) pays once, and a step the reach alone brings to a leaf
    // (a doorway beside the corridor) pays nothing.
    static constexpr float DOOR_STEP_REACH_YD = 0.5f;
    G3D::Vector3 const a(pa[2], pa[0], pa[1]);
    G3D::Vector3 const b(pb[2], pb[0], pb[1]);
    if (GameObject const* door = _map->GetClosedDoorOnSegment(*_phaseShift, a, b, nullptr, nullptr, DOOR_STEP_REACH_YD))
    {
        _doorMet = door;
        return cost + DOOR_CROSSING_COST;
    }
    return cost;
}

bool PathGenerator::PathCrossesClosedDoor() const
{
    if (!_source->IsInWorld() || _pathPoints.size() < 2 || (_type & PATHFIND_NOPATH))
        return false;
    Map const* const map = _source->GetMap();
    for (size_t i = 1; i < _pathPoints.size(); ++i)
        if (map->GetClosedDoorOnSegment(_source->GetPhaseShift(), _pathPoints[i - 1], _pathPoints[i]))
            return true;
    return false;
}

void PathGenerator::CutAtClosedDoor()
{
    _doorCut = DoorCut();
    if (_pathPoints.size() < 2 || (_type & PATHFIND_NOPATH))
        return;

    PathType const farFlags = PathType(_type & PATHFIND_FARFROMPOLY);
    switch (CutPointsAtClosedDoor(_source, _pathPoints, _doorCut))
    {
        case DoorCutResult::None:
            return;
        case DoorCutResult::Nothing:
            _type = PATHFIND_NOPATH;
            break;
        case DoorCutResult::Cut:
            _type = PathType(PATHFIND_INCOMPLETE | farFlags);
            break;
    }
    SetActualEndPosition(_doorCut.Point);
    SetPendingDoorCutRow();
}

PathGenerator::DoorCutResult PathGenerator::CutPointsAtClosedDoor(WorldObject const* mover, Movement::PointsArray& points, DoorCut& doorCut)
{
    doorCut = DoorCut();
    if (!mover || !mover->IsInWorld() || points.size() < 2)
        return DoorCutResult::None;

    Map const* const map = mover->GetMap();
    if (!map || !map->HasDoors())
        return DoorCutResult::None;

    PhaseShift const& phaseShift = mover->GetPhaseShift();
    float travelled = 0.0f;     // the path's length up to point i - 1
    for (size_t i = 1; i < points.size(); ++i)
    {
        G3D::Vector3 const a = points[i - 1];
        G3D::Vector3 const b = points[i];
        float hitDist = 0.0f;
        G3D::Vector3 hit;
        GameObject const* const door = map->GetClosedDoorOnSegment(phaseShift, a, b, &hitDist, &hit);
        if (!door)
        {
            travelled += (b - a).length();
            continue;
        }

        // The cut point lies DOOR_CUT_MARGIN (plus the mover's radius) back along the path from the hit.
        float const margin = DOOR_CUT_MARGIN + (mover->ToUnit() ? mover->ToUnit()->GetBoundingRadius() : 0.0f);
        float const keepLength = travelled + hitDist - margin;

        doorCut.Cut = true;
        doorCut.DoorSpawnId = door->GetSpawnId();
        doorCut.DoorEntry = door->GetEntry();
        doorCut.Hit = hit;

        if (keepLength < DOOR_CUT_MIN_PATH)
        {
            doorCut.Point = points[0];
            points.resize(2);
            points[1] = points[0];
            return DoorCutResult::Nothing;
        }

        // Walk the kept length from the start: the cut point is on segment j - 1 -> j.
        float left = keepLength;
        size_t j = 1;
        G3D::Vector3 cut = points[0];
        for (; j <= i; ++j)
        {
            float const segLen = (points[j] - points[j - 1]).length();
            if (left <= segLen || j == i)
            {
                cut = segLen > 0.0f ? points[j - 1] + (points[j] - points[j - 1]) * (std::min(left, segLen) / segLen) : points[j - 1];
                break;
            }
            left -= segLen;
        }
        points.resize(j + 1);
        points[j] = cut;
        // A cut point within 0.1 yd of the point before it would make MoveSplineInitArgs::_checkPathLengths refuse the spline.
        if (j >= 2 && (points[j] - points[j - 1]).squaredLength() < 0.01f)
        {
            points[j - 1] = cut;
            points.resize(j);
        }
        doorCut.Point = cut;
        return DoorCutResult::Cut;
    }
    return DoorCutResult::None;
}

void PathGenerator::SetPendingDoorCutRow()
{
    // A bot's own cut is a row on itself; a creature's cut is written by its chase, on the bot it chases.
    if (Player const* bot = BotDoorRows::AsBot(_source->ToUnit()))
        _pendingCut.Set(bot, _doorCut.DoorSpawnId, _doorCut.DoorEntry, _doorCut.Point, uint32(_type), _endPosition);
}

namespace
{
    std::mutex g_pendingDoorCutLock;
    std::vector<PendingDoorCut*> g_pendingDoorCuts;     // every pending row, under g_pendingDoorCutLock
    std::atomic<uint32> g_pendingDoorCutCount{ 0 };     // its size, read without the lock by NoteLaunch

    void UnlistLocked(PendingDoorCut* row)
    {
        auto const it = std::find(g_pendingDoorCuts.begin(), g_pendingDoorCuts.end(), row);
        if (it == g_pendingDoorCuts.end())
            return;
        *it = g_pendingDoorCuts.back();
        g_pendingDoorCuts.pop_back();
        g_pendingDoorCutCount.store(uint32(g_pendingDoorCuts.size()), std::memory_order_relaxed);
    }
}

PendingDoorCut::PendingDoorCut() = default;

PendingDoorCut::PendingDoorCut(PendingDoorCut&& other) noexcept
{
    *this = std::move(other);
}

PendingDoorCut& PendingDoorCut::operator=(PendingDoorCut&& other) noexcept
{
    if (this == &other)
        return *this;
    Write(false);
    std::lock_guard<std::mutex> lock(g_pendingDoorCutLock);
    if (!other._unit)
        return *this;
    UnlistLocked(&other);
    _unit = other._unit;
    _point = other._point;
    _row = std::move(other._row);
    other._unit = nullptr;
    g_pendingDoorCuts.push_back(this);
    g_pendingDoorCutCount.store(uint32(g_pendingDoorCuts.size()), std::memory_order_relaxed);
    return *this;
}

PendingDoorCut::~PendingDoorCut()
{
    Write(false);
}

void PendingDoorCut::Set(Player const* bot, uint64 doorSpawnId, uint32 doorEntry, G3D::Vector3 const& point, uint32 pathType, G3D::Vector3 const& end)
{
    Write(false);
    auto row = std::make_unique<BotDoorRows::PreparedCut>(BotDoorRows::PrepareCut(bot, bot, "path", doorSpawnId, doorEntry,
        point.x, point.y, point.z, pathType, end.x, end.y, end.z));
    if (!row->Event)
        return;     // the event log is off
    std::lock_guard<std::mutex> lock(g_pendingDoorCutLock);
    _unit = bot;
    _point = point;
    _row = std::move(row);
    g_pendingDoorCuts.push_back(this);
    g_pendingDoorCutCount.store(uint32(g_pendingDoorCuts.size()), std::memory_order_relaxed);
}

void PendingDoorCut::Write(bool launched)
{
    std::unique_ptr<BotDoorRows::PreparedCut> row;
    {
        std::lock_guard<std::mutex> lock(g_pendingDoorCutLock);
        if (!_unit)
            return;
        UnlistLocked(this);
        _unit = nullptr;
        row = std::move(_row);
    }
    if (row)
        BotDoorRows::EmitCut(*row, launched);
}

void PendingDoorCut::NoteLaunch(Unit const* unit, G3D::Vector3 const& end)
{
    if (!g_pendingDoorCutCount.load(std::memory_order_relaxed) || !BotDoorRows::AsBot(unit))
        return;
    std::vector<std::unique_ptr<BotDoorRows::PreparedCut>> hit;
    {
        std::lock_guard<std::mutex> lock(g_pendingDoorCutLock);
        for (size_t i = 0; i < g_pendingDoorCuts.size();)
        {
            PendingDoorCut* const row = g_pendingDoorCuts[i];
            if (row->_unit == unit && (row->_point - end).squaredLength() <= 1.0f)
            {
                hit.push_back(std::move(row->_row));
                row->_unit = nullptr;
                g_pendingDoorCuts[i] = g_pendingDoorCuts.back();
                g_pendingDoorCuts.pop_back();
            }
            else
                ++i;
        }
        g_pendingDoorCutCount.store(uint32(g_pendingDoorCuts.size()), std::memory_order_relaxed);
    }
    for (std::unique_ptr<BotDoorRows::PreparedCut>& row : hit)
        if (row)
            BotDoorRows::EmitCut(*row, true);
}

bool PathGenerator::CalculatePath(float destX, float destY, float destZ, bool forceDest)
{
    float x, y, z;
    _source->GetPosition(x, y, z);
    return CalculatePath(x, y, z, destX, destY, destZ, forceDest);
}

dtPolyRef PathGenerator::GetPathPolyByPosition(dtPolyRef const* polyPath, uint32 polyPathSize, float const* point, float* distance) const
{
    if (!polyPath || !polyPathSize)
        return INVALID_POLYREF;

    dtPolyRef nearestPoly = INVALID_POLYREF;
    float minDist = FLT_MAX;

    for (uint32 i = 0; i < polyPathSize; ++i)
    {
        float closestPoint[VERTEX_SIZE];
        if (dtStatusFailed(_navMeshQuery->closestPointOnPoly(polyPath[i], point, closestPoint, nullptr)))
            continue;

        float d = dtVdistSqr(point, closestPoint);
        if (d < minDist)
        {
            minDist = d;
            nearestPoly = polyPath[i];
        }

        if (minDist < 1.0f) // shortcut out - close enough for us
            break;
    }

    if (distance)
        *distance = dtMathSqrtf(minDist);

    return (minDist < 3.0f) ? nearestPoly : INVALID_POLYREF;
}

dtPolyRef PathGenerator::GetPolyByLocation(float const* point, float* distance) const
{
    // first we check the current path
    // if the current path doesn't contain the current poly,
    // we need to use the expensive navMesh.findNearestPoly
    dtPolyRef polyRef = GetPathPolyByPosition(_pathPolyRefs, _polyLength, point, distance);
    if (polyRef != INVALID_POLYREF)
        return polyRef;

    // we don't have it in our old path
    // try to get it by findNearestPoly()
    // first try with low search box
    float extents[VERTEX_SIZE] = {3.0f, 5.0f, 3.0f};    // bounds of poly search area
    float closestPoint[VERTEX_SIZE] = {0.0f, 0.0f, 0.0f};
    if (dtStatusSucceed(_navMeshQuery->findNearestPoly(point, extents, &_filter, &polyRef, closestPoint)) && polyRef != INVALID_POLYREF)
    {
        *distance = dtVdist(closestPoint, point);
        return polyRef;
    }

    // still nothing ..
    // try with bigger search box
    // Note that the extent should not overlap more than 128 polygons in the navmesh (see dtNavMeshQuery::findNearestPoly)
    extents[1] = 50.0f;

    if (dtStatusSucceed(_navMeshQuery->findNearestPoly(point, extents, &_filter, &polyRef, closestPoint)) && polyRef != INVALID_POLYREF)
    {
        *distance = dtVdist(closestPoint, point);
        return polyRef;
    }

    *distance = FLT_MAX;
    return INVALID_POLYREF;
}

void PathGenerator::BuildPolyPath(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos)
{
    // *** getting start/end poly logic ***

    _builtFromNothing = !_polyLength;
    _filter.ForgetLiquid();
    float distToStartPoly, distToEndPoly;
    float startPoint[VERTEX_SIZE] = {startPos.y, startPos.z, startPos.x};
    float endPoint[VERTEX_SIZE] = {endPos.y, endPos.z, endPos.x};

    dtPolyRef startPoly = GetPolyByLocation(startPoint, &distToStartPoly);
    dtPolyRef endPoly = GetPolyByLocation(endPoint, &distToEndPoly);
    // A bot's end (or start) with no poly left once the shallow-liquid polys are excluded (a target standing
    // in a lava pool) is searched with them, so the flag never turns a reachable target into no path.
    // An end in the liquid first takes the nearest dry poly within LIQUID_END_REACH_YD (the path stops at the pool's edge,
    // inside a talk or a melee reach of a target standing in it).
    if (endPoly == INVALID_POLYREF && startPoly != INVALID_POLYREF && (_filter.getExcludeFlags() & NAV_BOT_LIQUID_HAZARD))
    {
        static constexpr float LIQUID_END_REACH_YD = 5.0f;
        float const extents[VERTEX_SIZE] = { LIQUID_END_REACH_YD, 5.0f, LIQUID_END_REACH_YD };
        float closest[VERTEX_SIZE];
        dtPolyRef ref = INVALID_POLYREF;
        if (dtStatusSucceed(_navMeshQuery->findNearestPoly(endPoint, extents, &_filter, &ref, closest)) && ref != INVALID_POLYREF)
        {
            endPoly = ref;
            distToEndPoly = dtVdist(closest, endPoint);
        }
    }
    if ((startPoly == INVALID_POLYREF || endPoly == INVALID_POLYREF) && (_filter.getExcludeFlags() & NAV_BOT_LIQUID_HAZARD))
    {
        _filter.setExcludeFlags(_filter.getExcludeFlags() & ~uint16(NAV_BOT_LIQUID_HAZARD));
        _filter.SetLiquidCost(LIQUID_HAZARD_COST);
        startPoly = GetPolyByLocation(startPoint, &distToStartPoly);
        endPoly = GetPolyByLocation(endPoint, &distToEndPoly);
    }
    // A bot's end (or start) standing on magma or slime polys (a boss fighting in a pool, a bot fighting beside it) whose
    // nearest allowed poly is far from it (the floor under the pool, 20 yd down) or missing: the search crosses the liquid,
    // NAV_MAGMA_SLIME included and the shallow-liquid exclusion lifted, at LIQUID_HAZARD_COST per liquid poly, so dry
    // ground still wins wherever it exists; lava the server reads at the point is never crossed (OnLiquidPoly). The relaxed
    // filter stays for this generator's later SearchLongPath (the wider search judges the same end).
    // A start or end standing on a gameobject floor laid over the liquid (a causeway the navmesh, built without gameobjects,
    // has as the liquid's surface) is reached the same way: its nearest dry poly is the bank, and the path would stop there.
    bool const startWet = ((startPoly == INVALID_POLYREF || distToStartPoly > FAR_FROM_POLY_YD)
        && OnLiquidPoly(startPoint, startPoly == INVALID_POLYREF ? FLT_MAX : distToStartPoly)) || OnGameObjectDeckOverLiquid(startPoint);
    bool const endWet = (startPoly != INVALID_POLYREF || startWet) && (((endPoly == INVALID_POLYREF || distToEndPoly > FAR_FROM_POLY_YD)
        && OnLiquidPoly(endPoint, endPoly == INVALID_POLYREF ? FLT_MAX : distToEndPoly)) || OnGameObjectDeckOverLiquid(endPoint));
    if (startWet || endWet)
    {
        _filter.setIncludeFlags(_filter.getIncludeFlags() | NAV_MAGMA_SLIME);
        _filter.setExcludeFlags(_filter.getExcludeFlags() & ~uint16(NAV_BOT_LIQUID_HAZARD));
        _filter.SetLiquidCost(LIQUID_HAZARD_COST);
        startPoly = GetPolyByLocation(startPoint, &distToStartPoly);
        endPoly = GetPolyByLocation(endPoint, &distToEndPoly);
    }
    _diag = PolyDiag();
    _diag.StartPoly = startPoly;
    _diag.EndPoly = endPoly;
    _diag.StartDist = distToStartPoly;
    _diag.EndDist = distToEndPoly;
    _diag.Stage = (startPoly == INVALID_POLYREF || endPoly == INVALID_POLYREF) ? "no_poly" : "corridor";

    _type = PathType(PATHFIND_NORMAL);
    _corridorReused = false;

    // we have a hole in our mesh
    // make shortcut path and mark it as NOPATH ( with flying and swimming exception )
    // its up to caller how he will use this info
    if (startPoly == INVALID_POLYREF || endPoly == INVALID_POLYREF)
    {
        TC_LOG_DEBUG("maps.mmaps", "++ BuildPolyPath :: (startPoly == 0 || endPoly == 0)");
        BuildShortcut();
        bool path = _source->GetTypeId() == TYPEID_UNIT && _source->ToCreature()->CanFly();

        bool waterPath = _source->GetTypeId() == TYPEID_UNIT && _source->ToCreature()->CanEnterWater();
        if (waterPath)
        {
            // Check both start and end points, if they're both in water, then we can *safely* let the creature move
            for (uint32 i = 0; i < _pathPoints.size(); ++i)
            {
                ZLiquidStatus status = _source->GetMap()->GetLiquidStatus(_source->GetPhaseShift(), _pathPoints[i].x, _pathPoints[i].y, _pathPoints[i].z, {}, nullptr, _source->GetCollisionHeight());
                // One of the points is not in the water, cancel movement.
                if (status == LIQUID_MAP_NO_WATER)
                {
                    waterPath = false;
                    break;
                }
            }
        }

        if (path || waterPath)
        {
            _type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);
            return;
        }

        // raycast doesn't need endPoly to be valid
        if (!_useRaycast)
        {
            _type = PATHFIND_NOPATH;
            return;
        }
    }

    // we may need a better number here
    bool startFarFromPoly = distToStartPoly > FAR_FROM_POLY_YD;
    bool endFarFromPoly = distToEndPoly > FAR_FROM_POLY_YD;
    if (startFarFromPoly || endFarFromPoly)
    {
        TC_LOG_DEBUG("maps.mmaps", "++ BuildPolyPath :: farFromPoly distToStartPoly={:.3f} distToEndPoly={:.3f}", distToStartPoly, distToEndPoly);

        bool buildShotrcut = false;

        G3D::Vector3 const& p = (distToStartPoly > 7.0f) ? startPos : endPos;
        if (_source->GetMap()->IsUnderWater(_source->GetPhaseShift(), p.x, p.y, p.z))
        {
            TC_LOG_DEBUG("maps.mmaps", "++ BuildPolyPath :: underWater case");
            if (Unit const* _sourceUnit = _source->ToUnit())
                if (_sourceUnit->CanSwim())
                    buildShotrcut = true;
        }
        else
        {
            TC_LOG_DEBUG("maps.mmaps", "++ BuildPolyPath :: flying case");
            if (Unit const* _sourceUnit = _source->ToUnit())
            {
                if (_sourceUnit->CanFly())
                    buildShotrcut = true;
                // Allow to build a shortcut if the unit is falling and it's trying to move downwards towards a target (i.e. charging)
                else if (_sourceUnit->IsFalling() && endPos.z < startPos.z)
                    buildShotrcut = true;
            }
        }

        if (buildShotrcut)
        {
            BuildShortcut();
            _type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);

            AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);

            return;
        }
        else
        {
            float closestPoint[VERTEX_SIZE];
            // we may want to use closestPointOnPolyBoundary instead
            if (dtStatusSucceed(_navMeshQuery->closestPointOnPoly(endPoly, endPoint, closestPoint, nullptr)))
            {
                dtVcopy(endPoint, closestPoint);
                SetActualEndPosition(G3D::Vector3(endPoint[2], endPoint[0], endPoint[1]));
            }

            _type = PathType(PATHFIND_INCOMPLETE);

            AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);
        }
    }

    // *** poly path generating logic ***

    // start and end are on same polygon
    // handle this case as if they were 2 different polygons, building a line path split in some few points
    if (startPoly == endPoly && !_useRaycast)
    {
        TC_LOG_DEBUG("maps.mmaps", "++ BuildPolyPath :: (startPoly == endPoly)");

        _pathPolyRefs[0] = startPoly;
        _polyLength = 1;

        if (startFarFromPoly || endFarFromPoly)
        {
            _type = PathType(PATHFIND_INCOMPLETE);

            AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);
        }
        else
         _type = PATHFIND_NORMAL;

        BuildPointPath(startPoint, endPoint);
        return;
    }

    // look for startPoly/endPoly in current path
    /// @todo we can merge it with getPathPolyByPosition() loop
    bool startPolyFound = false;
    bool endPolyFound = false;
    uint32 pathStartIndex = 0;
    uint32 pathEndIndex = 0;

    if (_polyLength)
    {
        for (; pathStartIndex < _polyLength; ++pathStartIndex)
        {
            // here to catch few bugs
            if (_pathPolyRefs[pathStartIndex] == INVALID_POLYREF)
            {
                TC_LOG_ERROR("maps.mmaps", "Invalid poly ref in BuildPolyPath. _polyLength: {}, pathStartIndex: {},"
                                     " startPos: {}, endPos: {}, mapid: {}",
                                     _polyLength, pathStartIndex, startPos.toString(), endPos.toString(),
                                     _source->GetMapId());

                break;
            }

            if (_pathPolyRefs[pathStartIndex] == startPoly)
            {
                startPolyFound = true;
                break;
            }
        }

        for (pathEndIndex = _polyLength-1; pathEndIndex > pathStartIndex; --pathEndIndex)
            if (_pathPolyRefs[pathEndIndex] == endPoly)
            {
                endPolyFound = true;
                break;
            }
    }

    if (startPolyFound && endPolyFound)
    {
        TC_LOG_DEBUG("maps.mmaps", "++ BuildPolyPath :: (startPolyFound && endPolyFound)");
        _corridorReused = true;

        // we moved along the path and the target did not move out of our old poly-path
        // our path is a simple subpath case, we have all the data we need
        // just "cut" it out

        _polyLength = pathEndIndex - pathStartIndex + 1;
        memmove(_pathPolyRefs, _pathPolyRefs + pathStartIndex, _polyLength * sizeof(dtPolyRef));
    }
    else if (startPolyFound && !endPolyFound)
    {
        TC_LOG_DEBUG("maps.mmaps", "++ BuildPolyPath :: (startPolyFound && !endPolyFound)");
        _corridorReused = true;

        // we are moving on the old path but target moved out
        // so we have atleast part of poly-path ready

        _polyLength -= pathStartIndex;

        // try to adjust the suffix of the path instead of recalculating entire length
        // at given interval the target cannot get too far from its last location
        // thus we have less poly to cover
        // sub-path of optimal path is optimal

        // take ~80% of the original length
        /// @todo play with the values here
        uint32 prefixPolyLength = uint32(_polyLength * 0.8f + 0.5f);
        memmove(_pathPolyRefs, _pathPolyRefs+pathStartIndex, prefixPolyLength * sizeof(dtPolyRef));

        dtPolyRef suffixStartPoly = _pathPolyRefs[prefixPolyLength-1];

        // we need any point on our suffix start poly to generate poly-path, so we need last poly in prefix data
        float suffixEndPoint[VERTEX_SIZE];
        if (dtStatusFailed(_navMeshQuery->closestPointOnPoly(suffixStartPoly, endPoint, suffixEndPoint, nullptr)))
        {
            // we can hit offmesh connection as last poly - closestPointOnPoly() don't like that
            // try to recover by using prev polyref
            --prefixPolyLength;
            suffixStartPoly = _pathPolyRefs[prefixPolyLength-1];
            if (dtStatusFailed(_navMeshQuery->closestPointOnPoly(suffixStartPoly, endPoint, suffixEndPoint, nullptr)))
            {
                // suffixStartPoly is still invalid, error state
                BuildShortcut();
                _type = PATHFIND_NOPATH;
                return;
            }
        }

        // generate suffix
        uint32 suffixPolyLength = 0;

        dtStatus dtResult;
        if (_useRaycast)
        {
            TC_LOG_ERROR("maps.mmaps", "PathGenerator::BuildPolyPath() called with _useRaycast with a previous path for unit {}", _source->GetGUID().ToString());
            BuildShortcut();
            _type = PATHFIND_NOPATH;
            return;
        }
        else
        {
            dtResult = _navMeshQuery->findPath(
                            suffixStartPoly,    // start polygon
                            endPoly,            // end polygon
                            suffixEndPoint,     // start position
                            endPoint,           // end position
                            &_filter,            // polygon search filter
                            _pathPolyRefs + prefixPolyLength - 1,    // [out] path
                            (int*)&suffixPolyLength,
                            MAX_PATH_LENGTH - prefixPolyLength);   // max number of polygons in output path
            // A partial door-cost suffix that met a closed door is searched again without the door cost; a door-cost
            // search that ran out of nodes is counted (BotPerf path_door_out_of_nodes; acted = the plain corridor replaced it).
            bool const outOfNodes = _filter.HasDoors() && (dtResult & DT_OUT_OF_NODES);
            bool const replaced = NeedsPlainResearch(dtResult, suffixPolyLength)
                && PlainResearch(suffixStartPoly, endPoly, suffixEndPoint, endPoint, _pathPolyRefs + prefixPolyLength - 1, suffixPolyLength,
                    MAX_PATH_LENGTH - prefixPolyLength, dtResult);
            if (outOfNodes)
                BotPerf::CountCall(BotPerf::Id::PathDoorOutOfNodes, replaced);
        }

        if (!suffixPolyLength || dtStatusFailed(dtResult))
        {
            // this is probably an error state, but we'll leave it
            // and hopefully recover on the next Update
            // we still need to copy our preffix
            TC_LOG_ERROR("maps.mmaps", "Path Build failed\n{}", _source->GetDebugInfo());
        }

        TC_LOG_DEBUG("maps.mmaps", "++  m_polyLength={} prefixPolyLength={} suffixPolyLength={}", _polyLength, prefixPolyLength, suffixPolyLength);

        // new path = prefix + suffix - overlap
        _polyLength = prefixPolyLength + suffixPolyLength - 1;
    }
    else
    {
        TC_LOG_DEBUG("maps.mmaps", "++ BuildPolyPath :: (!startPolyFound && !endPolyFound)");

        // either we have no path at all -> first run
        // or something went really wrong -> we aren't moving along the path to the target
        // just generate new path

        // free and invalidate old path data
        Clear();

        dtStatus dtResult;
        if (_useRaycast)
        {
            float hit = 0;
            float hitNormal[3];
            memset(hitNormal, 0, sizeof(hitNormal));

            dtResult = _navMeshQuery->raycast(
                            startPoly,
                            startPoint,
                            endPoint,
                            &_filter,
                            &hit,
                            hitNormal,
                            _pathPolyRefs,
                            (int*)&_polyLength,
                            MAX_PATH_LENGTH);

            if (!_polyLength || dtStatusFailed(dtResult))
            {
                BuildShortcut();
                _type = PATHFIND_NOPATH;
                AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);
                return;
            }

            // raycast() sets hit to FLT_MAX if there is a ray between start and end
            if (hit != FLT_MAX)
            {
                float hitPos[3];

                // Walk back a bit from the hit point to make sure it's in the mesh (sometimes the point is actually outside of the polygons due to float precision issues)
                hit *= 0.99f;
                dtVlerp(hitPos, startPoint, endPoint, hit);

                // if it fails again, clamp to poly boundary
                if (dtStatusFailed(_navMeshQuery->getPolyHeight(_pathPolyRefs[_polyLength - 1], hitPos, &hitPos[1])))
                    _navMeshQuery->closestPointOnPolyBoundary(_pathPolyRefs[_polyLength - 1], hitPos, hitPos);

                _pathPoints.resize(2);
                _pathPoints[0] = GetStartPosition();
                _pathPoints[1] = G3D::Vector3(hitPos[2], hitPos[0], hitPos[1]);

                NormalizePath();
                _type = PATHFIND_INCOMPLETE;
                AddFarFromPolyFlags(startFarFromPoly, false);
                return;
            }
            else
            {
                // clamp to poly boundary if we fail to get the height
                if (dtStatusFailed(_navMeshQuery->getPolyHeight(_pathPolyRefs[_polyLength - 1], endPoint, &endPoint[1])))
                    _navMeshQuery->closestPointOnPolyBoundary(_pathPolyRefs[_polyLength - 1], endPoint, endPoint);

                _pathPoints.resize(2);
                _pathPoints[0] = GetStartPosition();
                _pathPoints[1] = G3D::Vector3(endPoint[2], endPoint[0], endPoint[1]);

                NormalizePath();
                if (startFarFromPoly || endFarFromPoly)
                {
                    _type = PathType(PATHFIND_INCOMPLETE);

                    AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);
                }
                else
                    _type = PATHFIND_NORMAL;
                return;
            }
        }
        else
        {
            dtResult = _navMeshQuery->findPath(
                            startPoly,          // start polygon
                            endPoly,            // end polygon
                            startPoint,         // start position
                            endPoint,           // end position
                            &_filter,           // polygon search filter
                            _pathPolyRefs,     // [out] path
                            (int*)&_polyLength,
                            MAX_PATH_LENGTH);   // max number of polygons in output path
            // A partial door-cost corridor that met a closed door is searched again without the door cost; a door-cost
            // search that ran out of nodes is counted (BotPerf path_door_out_of_nodes; acted = the plain corridor replaced it).
            bool const outOfNodes = _filter.HasDoors() && (dtResult & DT_OUT_OF_NODES);
            bool const replaced = NeedsPlainResearch(dtResult, _polyLength)
                && PlainResearch(startPoly, endPoly, startPoint, endPoint, _pathPolyRefs, _polyLength, MAX_PATH_LENGTH, dtResult);
            if (outOfNodes)
                BotPerf::CountCall(BotPerf::Id::PathDoorOutOfNodes, replaced);
        }

        if (!_polyLength || dtStatusFailed(dtResult))
        {
            // only happens if we passed bad data to findPath(), or navmesh is messed up
            TC_LOG_ERROR("maps.mmaps", "{} Path Build failed: 0 length path", _source->GetGUID().ToString());
            _diag.Stage = "find_path";
            BuildShortcut();
            _type = PATHFIND_NOPATH;
            return;
        }
    }

    _diag.PolyLength = _polyLength;
    _diag.LastPoly = _pathPolyRefs[_polyLength - 1];

    // by now we know what type of path we can get
    if (_pathPolyRefs[_polyLength - 1] == endPoly && !(_type & PATHFIND_INCOMPLETE))
        _type = PATHFIND_NORMAL;
    else
        _type = PATHFIND_INCOMPLETE;

    AddFarFromPolyFlags(startFarFromPoly, endFarFromPoly);

    // generate the point-path out of our up-to-date poly-path
    BuildPointPath(startPoint, endPoint);
}

// Drop near-coincident consecutive points (< 0.1y). The smooth-path walker and the chase
// shortening below can emit two points within rounding distance of each other (typically at an
// off-mesh entry, or where the shortened endpoint lands on its predecessor); a sub-0.1y INTERIOR
// segment makes MoveSplineInitArgs::_checkPathLengths() reject the ENTIRE spline, so
// MoveSplineInit::Launch() silently returns 0 and the unit never moves -- the root cause of units
// (bots, creatures and vehicles) left motionless on the path they were handed. The endpoints are always preserved, so the true
// start and destination are never dropped, and a 2-point path is never collapsed
// (_checkPathLengths only inspects paths with more than two points).
void PathGenerator::RemoveNearCoincidentPathPoints()
{
    if (_pathPoints.size() <= 2)
        return;

    // In-place compaction: no allocation, this is a per-path, fleet-hot code path. Keep point 0,
    // skip interior points coincident with the last kept point, always keep the final point.
    size_t w = 1;
    for (size_t r = 1; r < _pathPoints.size(); ++r)
    {
        bool const isLast = (r + 1 == _pathPoints.size());
        if (!isLast && (_pathPoints[r] - _pathPoints[w - 1]).squaredLength() < 0.01f)
            continue;

        _pathPoints[w++] = _pathPoints[r];
    }

    // If the kept endpoint collapsed onto its predecessor, drop the predecessor instead
    // (preserve the true destination).
    if (w >= 3 && (_pathPoints[w - 1] - _pathPoints[w - 2]).squaredLength() < 0.01f)
    {
        _pathPoints[w - 2] = _pathPoints[w - 1];
        --w;
    }

    if (w >= 2 && w < _pathPoints.size())
        _pathPoints.resize(w);
}

// The smoother stops when it has produced `_pointPathLimit` points, whether it was still advancing
// along the corridor or had got stuck on a corner of its geometry - one Stockade window's own traces
// show both halves of the same walk (52.7 yd of a ~70 yd corridor closed, then a long stall at the
// corner). A truncated path is worth keeping only when it genuinely closed the distance to the
// destination: that one is a partial walk the caller follows and re-paths from, while a truncated
// path that closed nothing is the loop FindSmoothPath's own comment warns about.
bool PathGenerator::TruncatedPathClosesDistance(float const* pathPoints, uint32 pointCount, float const* startPoint, float const* endPoint) const
{
    if (pointCount < 2)
        return false;

    // Horizontal distance only. Detour's axis order is (y, z, x): index 1 is the height, and the
    // smoother writes its points at the polygon's height plus 0.5, so a stall on the start point (moveAlongSurface does
    // not move, every point lands on the start) still read as progress when that height lay nearer the end's z than the
    // start's - Den of Nalorakk, from (4234.12,-5565.93,63.80) to (4239.54,-5577.86,66.54): 74 points on the start,
    // kept as NORMAL|SHORT and walked as a zero-length spline. A stall now falls through to the corridor's own corners.
    // A truncated path must close at least TRUNCATED_PATH_MIN_PROGRESS_YD of horizontal distance.
    float const* const last = &pathPoints[(pointCount - 1) * VERTEX_SIZE];
    auto dist2d = [](float const* a, float const* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[2] - b[2]) * (a[2] - b[2])); };
    constexpr float TRUNCATED_PATH_MIN_PROGRESS_YD = 0.5f;
    return dist2d(last, endPoint) < dist2d(startPoint, endPoint) - TRUNCATED_PATH_MIN_PROGRESS_YD;
}

void PathGenerator::BuildPointPath(const float *startPoint, const float *endPoint)
{
    float pathPoints[MAX_POINT_PATH_LENGTH*VERTEX_SIZE];
    uint32 pointCount = 0;
    dtStatus dtResult = DT_FAILURE;
    if (_useRaycast)
    {
        // _straightLine uses raycast and it currently doesn't support building a point path, only a 2-point path with start and hitpoint/end is returned
        TC_LOG_ERROR("maps.mmaps", "PathGenerator::BuildPointPath() called with _useRaycast for unit {}", _source->GetGUID().ToString());
        BuildShortcut();
        _type = PATHFIND_NOPATH;
        return;
    }
    else if (_useStraightPath)
    {
        dtResult = _navMeshQuery->findStraightPath(
                startPoint,         // start position
                endPoint,           // end position
                _pathPolyRefs,     // current path
                _polyLength,       // lenth of current path
                pathPoints,         // [out] path corner points
                nullptr,               // [out] flags
                nullptr,               // [out] shortened path
                (int*)&pointCount,
                _pointPathLimit);   // maximum number of points/polygons to use
    }
    else
    {
        dtResult = FindSmoothPath(
                startPoint,         // start position
                endPoint,           // end position
                _pathPolyRefs,     // current path
                _polyLength,       // length of current path
                pathPoints,         // [out] path corner points
                (int*)&pointCount,
                _pointPathLimit);    // maximum number of points
    }

    _diag.Points = pointCount;
    if (pointCount)
    {
        auto at = [&](uint32 i) { return G3D::Vector3(pathPoints[i * VERTEX_SIZE + 2], pathPoints[i * VERTEX_SIZE], pathPoints[i * VERTEX_SIZE + 1]); };
        _diag.LastToEnd = dtVdist(&pathPoints[(pointCount - 1) * VERTEX_SIZE], endPoint);
        _diag.P1 = at(std::min<uint32>(1, pointCount - 1));
        _diag.PMid = at(pointCount / 2);
        _diag.PLast = at(pointCount - 1);
    }
    _diag.Stage = pointCount < 2 ? "point_short" : pointCount >= _pointPathLimit ? "point_cap" : dtStatusFailed(dtResult) ? "point_fail" : "point_ok";

    // Special case with start and end positions very close to each other
    if (_polyLength == 1 && pointCount == 1)
    {
        // First point is start position, append end position
        dtVcopy(&pathPoints[1 * VERTEX_SIZE], endPoint);
        // An INCOMPLETE one-polygon corridor ends on that polygon (FindSmoothPath's clamp), not at the raw end,
        // when the raw end lies more than NAVMESH_KEEP_DROP_YD under it. A shallower drop keeps the raw end - a
        // ledge over a floor its navmesh does not connect to (Shadowfang Keep, 6 yd) is walked off, not stood on.
        if (_type & PATHFIND_INCOMPLETE)
        {
            float closest[VERTEX_SIZE];
            if (dtStatusSucceed(_navMeshQuery->closestPointOnPoly(_pathPolyRefs[0], endPoint, closest, nullptr))
                && endPoint[1] < closest[1] - NAVMESH_KEEP_DROP_YD)   // Detour vertices are (y, z, x): [1] is height
                dtVcopy(&pathPoints[1 * VERTEX_SIZE], closest);
        }
        pointCount++;
    }
    // A point path that ran to its budget is *truncated*, not broken. FindSmoothPath cannot say
    // "partial" - it returns DT_FAILURE once it has produced exactly `_pointPathLimit` points (its
    // own comment on that return is "this is most likely a loop") - so the points it did produce
    // are a real walk the caller can follow. This arm is tested *before* the failure arm:
    // otherwise every capped smooth path is reported PATHFIND_NOPATH and its points are thrown
    // away for BuildShortcut()'s two-point straight line through the instance's geometry (a
    // WMO corridor whose geometry stalls the walker at a corner, as in the Stockade, builds
    // exactly such capped walks). The budget itself must not be raised: PathGenerator.h records that a
    // 256-point probe froze the world thread for longer than the FreezeDetector allows. Keep the truncated path instead - `PATHFIND_SHORT` is accepted by every movement
    // generator that rejects `PATHFIND_NOPATH`, so the unit walks what it got and re-paths from
    // where it ends, which is what that header comment prescribes for a long path.
    else if (pointCount >= 2 && pointCount >= _pointPathLimit && TruncatedPathClosesDistance(pathPoints, pointCount, startPoint, endPoint))
    {
        TC_LOG_DEBUG("maps.mmaps", "++ PathGenerator::BuildPointPath FAILED! path sized {} returned, lower than limit set to {}", pointCount, _pointPathLimit);
        _type = PathType(_type | PATHFIND_SHORT);
    }
    // The smoother stalled on a corridor that does reach the end (Greymane Manor's ground floor, map 654
    // terrain 638): moveAlongSurface steps onto a polygon that overlaps the corridor's floor in 2D (a stair rising
    // over the room), FixupCorridor prepends it, and every later step lands on the same spot 3 yd above the floor
    // until the point budget is spent - 74 points, the last one as far from the end as the start. The corridor
    // itself is sound, so walk its own corners: findStraightPath string-pulls the same polygons through their
    // portals and never leaves them. A corridor that does not reach the end keeps PATHFIND_INCOMPLETE.
    else if (!_useStraightPath && _polyLength > 1 && (pointCount < 2 || dtStatusFailed(dtResult) || pointCount >= _pointPathLimit)
        && StraightPathAlongCorridor(startPoint, endPoint, pathPoints, pointCount))
    {
        _diag.Stage = "corridor_corners";
        _diag.Points = pointCount;
        _diag.LastToEnd = dtVdist(&pathPoints[(pointCount - 1) * VERTEX_SIZE], endPoint);
    }
    else if ( pointCount < 2 || dtStatusFailed(dtResult) || pointCount >= _pointPathLimit)
    {
        // only happens if pass bad data to findStraightPath or navmesh is broken
        // single point paths can be generated here
        /// @todo check the exact cases
        TC_LOG_DEBUG("maps.mmaps", "++ PathGenerator::BuildPointPath FAILED! path sized {} returned\n", pointCount);
        BuildShortcut();
        _type = PathType(_type | PATHFIND_NOPATH);
        return;
    }

    _pathPoints.resize(pointCount);
    for (uint32 i = 0; i < pointCount; ++i)
        _pathPoints[i] = G3D::Vector3(pathPoints[i*VERTEX_SIZE+2], pathPoints[i*VERTEX_SIZE], pathPoints[i*VERTEX_SIZE+1]);

    NormalizePath();

    // first point is always our current location - we need the next one
    SetActualEndPosition(_pathPoints[pointCount-1]);

    // force the given destination, if needed
    if (_forceDestination &&
        (!(_type & PATHFIND_NORMAL) || !InRange(GetEndPosition(), GetActualEndPosition(), 1.0f, 1.0f)))
    {
        // we may want to keep partial subpath
        if (Dist3DSqr(GetActualEndPosition(), GetEndPosition()) < 0.3f * Dist3DSqr(GetStartPosition(), GetEndPosition()))
        {
            SetActualEndPosition(GetEndPosition());
            _pathPoints[_pathPoints.size()-1] = GetEndPosition();
        }
        else
        {
            SetActualEndPosition(GetEndPosition());
            BuildShortcut();
        }

        _type = PathType(PATHFIND_NORMAL | PATHFIND_NOT_USING_PATH);
    }

    // Drop near-coincident consecutive points so MoveSplineInitArgs::_checkPathLengths() accepts
    // the spline (see RemoveNearCoincidentPathPoints). This is the only site that builds a path
    // with more than two points, so the dedupe covers the complete path and the INCOMPLETE
    // (partial-corridor) one alike, and it sits after the forced-destination override above so
    // that override cannot reintroduce a sub-0.1y tail either. The endpoint itself is never
    // dropped, so the walked destination is unchanged.
    RemoveNearCoincidentPathPoints();
    pointCount = uint32(_pathPoints.size());

    TC_LOG_DEBUG("maps.mmaps", "++ PathGenerator::BuildPointPath path type {} size {} poly-size {}", _type, pointCount, _polyLength);
}

bool PathGenerator::RecoverGroundSurface(WorldObject const* source, float x, float y, float refZ, float& z)
{
    if (!source || z >= refZ - SURFACE_MISS_DROP_YD || source->GetTransport())
        return false;
    Unit const* unit = source->ToUnit();
    if (!unit || unit->CanFly() || unit->IsFlying() || unit->IsInWater())
        return false;
    float const floor = source->GetMapHeight(x, y, refZ + SURFACE_RESEARCH_UP_YD);
    if (floor <= INVALID_HEIGHT || floor < refZ - SURFACE_MISS_DROP_YD)
        return false;
    z = floor + unit->GetHoverOffset();
    return true;
}

bool PathGenerator::RaiseOntoGameObjectDeck(WorldObject const* source, float x, float y, float navZ, float& z)
{
    Unit const* unit = source ? source->ToUnit() : nullptr;
    if (!unit || !source->GetMap())
        return false;
    // The gameobject tree first: most points have no gameobject floor near them, and the liquid query costs more.
    float const deck = source->GetMap()->GetGameObjectFloor(source->GetPhaseShift(), x, y, navZ + DECK_SEARCH_UP_YD,
        DECK_SEARCH_UP_YD + DECK_SEARCH_DOWN_YD);
    if (deck <= INVALID_HEIGHT || deck + unit->GetHoverOffset() <= z)
        return false;
    LiquidData liquid;
    if (source->GetMap()->GetLiquidStatus(source->GetPhaseShift(), x, y, navZ, {}, &liquid) == LIQUID_MAP_NO_WATER
        || deck < liquid.level)
        return false;
    z = deck + unit->GetHoverOffset();
    return true;
}

void PathGenerator::NormalizePath(bool navmeshPoints)
{
    Unit const* unit = _source->ToUnit();
    // A ground unit on a navmesh point - not one that flies, swims or rides a transport (RecoverGroundSurface).
    bool const ground = navmeshPoints && unit && !unit->CanFly() && !unit->IsFlying() && !unit->IsInWater() && !_source->GetTransport();
    for (uint32 i = 0; i < _pathPoints.size(); ++i)
    {
        G3D::Vector3& p = _pathPoints[i];
        float const navZ = p.z;
        float groundZ = navZ;
        _source->UpdateAllowedPositionZ(p.x, p.y, p.z, &groundZ);
        // A ground unit's point on a liquid's navmesh surface under a gameobject floor (a causeway or bridge laid over the
        // liquid: the mmaps hold no gameobjects) walks on that floor, not in the liquid under it.
        if (ground && RaiseOntoGameObjectDeck(_source, p.x, p.y, navZ, p.z))
            continue;
        // A point put on a liquid surface (max_z above the ground) is the swimmer's height, not a ground search.
        if (!ground || p.z != groundZ || p.z >= navZ - SURFACE_MISS_DROP_YD)
            continue;

        float const searched = p.z;
        char const* how = "kept_navmesh";
        if (RecoverGroundSurface(_source, p.x, p.y, navZ, p.z))
            how = "surface";
        else if (p.z < navZ - NAVMESH_KEEP_DROP_YD)
            p.z = navZ;
        else
            how = "ground";
        TC_LOG_DEBUG("mmaps.chasedrop", "NormalizeMove mover={} ({}) at ({:.1f},{:.1f},{:.1f}) pt={}/{} ({:.1f},{:.1f}) navZ={:.1f} search={:.1f} -> {:.1f} {} type={} poly={}",
            _source->GetName(), _source->GetGUID().ToString(), _source->GetPositionX(), _source->GetPositionY(), _source->GetPositionZ(),
            i, _pathPoints.size(), p.x, p.y, navZ, searched, p.z, how, uint32(_type), _polyLength);
    }
}

void PathGenerator::BuildShortcut()
{
    TC_LOG_DEBUG("maps.mmaps", "++ BuildShortcut :: making shortcut");

    Clear();

    // make two point path, our curr pos is the start, and dest is the end
    _pathPoints.resize(2);

    // set start and a default next position
    _pathPoints[0] = GetStartPosition();
    _pathPoints[1] = GetActualEndPosition();

    NormalizePath(false);

    _type = PATHFIND_SHORTCUT;
}

void PathGenerator::CreateFilter()
{
    uint16 includeFlags = 0;
    uint16 excludeFlags = 0;

    if (_source->GetTypeId() == TYPEID_UNIT)
    {
        Creature* creature = (Creature*)_source;
        if (!creature->IsAquatic())
            includeFlags |= NAV_GROUND;          // walk

        // creatures don't take environmental damage
        if (creature->CanEnterWater())
            includeFlags |= (NAV_WATER | NAV_MAGMA_SLIME);                 // swim
    }
    else // assume Player
    {
        // perfect support not possible, just stay 'safe'
        includeFlags |= (NAV_GROUND | NAV_WATER | NAV_MAGMA_SLIME);

        // A bot has no player to steer it round a lava pool, so its paths never cross magma or slime unless it is
        // immune to fire (UpdateFilter re-adds the start tile's terrain when the bot is already standing in it, so it can path out).
        if (Player const* player = _source->ToPlayer())
            if (player->GetSession() && player->GetSession()->IsBotSession() && !HasLastingFireImmunity(player))
            {
                includeFlags &= ~uint16(NAV_MAGMA_SLIME);
                // Nor the ground polys that stand in shallow magma/slime (flagged at tile load); UpdateFilter
                // re-allows them when the bot stands on one, BuildPolyPath when no other poly is under an end.
                excludeFlags |= NAV_BOT_LIQUID_HAZARD;
            }
    }

    _filter.setIncludeFlags(includeFlags);
    _filter.setExcludeFlags(excludeFlags);

    UpdateFilter();
}

void PathGenerator::UpdateFilter()
{
    _filter.setIncludeFlags(_filter.getIncludeFlags() | _source->GetMap()->GetForceEnabledNavMeshFilterFlags());
    _filter.setExcludeFlags(_filter.getExcludeFlags() | _source->GetMap()->GetForceDisabledNavMeshFilterFlags());

    // allow creatures to cheat and use different movement types if they are moved
    // forcefully into terrain they can't normally move in
    if (Unit const* _sourceUnit = _source->ToUnit())
    {
        if (_sourceUnit->IsInWater() || _sourceUnit->IsUnderWater())
        {
            uint16 includedFlags = _filter.getIncludeFlags();
            includedFlags |= GetNavTerrain(_startPosition.x,
                                           _startPosition.y,
                                           _startPosition.z);

            _filter.setIncludeFlags(includedFlags);
        }

        // A bot standing in magma/slime (a corpse run, a knock-back) can path out of it: the start tile's
        // terrain is allowed even when the unit is not counted as in water (a lava surface is no swim).
        if (Player const* player = _source->ToPlayer())
            if (player->GetSession() && player->GetSession()->IsBotSession() && !HasLastingFireImmunity(player))
            {
                // NAV_MAGMA_SLIME is set again from the start alone (BuildPolyPath's end-in-liquid fallback may have added it).
                _filter.setIncludeFlags((_filter.getIncludeFlags() & ~uint16(NAV_MAGMA_SLIME)) | _source->GetMap()->GetForceEnabledNavMeshFilterFlags()
                    | GetNavTerrain(_startPosition.x, _startPosition.y, _startPosition.z));
                // A bot standing on a poly flagged NAV_BOT_LIQUID_HAZARD paths out over such polys (set again
                // each search: the previous search's start or BuildPolyPath's fallback may have cleared it).
                _filter.setExcludeFlags(_filter.getExcludeFlags() | NAV_BOT_LIQUID_HAZARD);
                _filter.SetLiquidCost(1.0f);
                if (StartsOnLiquidHazardPoly())
                {
                    _filter.setExcludeFlags(_filter.getExcludeFlags() & ~uint16(NAV_BOT_LIQUID_HAZARD));
                    _filter.SetLiquidCost(LIQUID_HAZARD_COST);
                }
            }

        if (Creature const* _sourceCreature = _source->ToCreature())
            if (_sourceCreature->IsInCombat() || _sourceCreature->IsInEvadeMode())
                _filter.setIncludeFlags(_filter.getIncludeFlags() | NAV_GROUND_STEEP);
    }
}

void PathGenerator::RetryAcrossLiquid(G3D::Vector3 const& start, G3D::Vector3 const& dest)
{
    // Whether the corridor stopped short of its end poly: a corridor cut by the poly budget (MAX_PATH_LENGTH) is not a
    // closed route and is kept.
    auto const stoppedShort = [this]
    {
        return _navMeshQuery && _diag.StartPoly != INVALID_POLYREF && _diag.EndPoly != INVALID_POLYREF && _polyLength
            && _polyLength < MAX_PATH_LENGTH && _pathPolyRefs[_polyLength - 1] != _diag.EndPoly && !(_type & PATHFIND_NOT_USING_PATH);
    };

    // A bot's corridor that stopped short of its end poly with the shallow-liquid polys excluded (the end is
    // only reached through the liquid: a quest giver on a ledge a lava strip rings) is searched again with them at
    // LIQUID_HAZARD_COST, so the flag never closes a route - it only makes the bot cross as little liquid as it can.
    if ((_filter.getExcludeFlags() & NAV_BOT_LIQUID_HAZARD) && stoppedShort())
    {
        _filter.setExcludeFlags(_filter.getExcludeFlags() & ~uint16(NAV_BOT_LIQUID_HAZARD));
        _filter.SetLiquidCost(LIQUID_HAZARD_COST);
        if (PathSearchRules::LiquidSearchDiffers(_filter.LiquidMet(), _builtFromNothing))
        {
            _polyLength = 0;
            BuildPolyPath(start, dest);
        }
    }

    // A bot's corridor that still stops short, with magma/slime polys kept out (a navmesh venom strip across a room's
    // entrance, the edge of a pool the way skirts), is searched again with them at LIQUID_HAZARD_COST. The new path is
    // kept only when it runs through no more than MAX_LAVA_CROSSING_YD of lava the server reads (sampled every yard
    // along the path); otherwise the first answer is searched again. Only in a dungeon or raid, whose routes are built
    // to be crossed: in the open world a path that stops short is left short (a questing bot is not walked into lava,
    // and an unreachable target does not pay for a second search).
    static constexpr float MAX_LAVA_CROSSING_YD = 30.0f;
    Player const* const player = _source->ToPlayer();
    if (!player || !player->GetSession() || !player->GetSession()->IsBotSession() || !_source->GetMap()->Instanceable())
        return;
    if ((_filter.getIncludeFlags() & NAV_MAGMA_SLIME) || !stoppedShort())
        return;

    uint16 const includeFlags = _filter.getIncludeFlags();
    uint16 const excludeFlags = _filter.getExcludeFlags();
    float const liquidCost = _filter.GetLiquidCost();
    _filter.setIncludeFlags(includeFlags | NAV_MAGMA_SLIME);
    _filter.setExcludeFlags(excludeFlags & ~uint16(NAV_BOT_LIQUID_HAZARD));
    _filter.SetLiquidCost(LIQUID_HAZARD_COST);
    // The first answer, kept for a crossing that is refused. One that was built on an older corridor is searched again instead.
    bool const differs = PathSearchRules::LiquidSearchDiffers(_filter.LiquidMet(), _builtFromNothing);
    bool const keepsFirst = _builtFromNothing;
    std::vector<dtPolyRef> const firstPolys(_pathPolyRefs, _pathPolyRefs + _polyLength);
    Movement::PointsArray const firstPoints = _pathPoints;
    PathType const firstType = _type;
    PolyDiag const firstDiag = _diag;
    G3D::Vector3 const firstEnd = _actualEndPosition;
    GameObject const* const firstPlainDoor = _plainDoor;
    bool const firstPlainSearched = _plainSearched;
    if (differs)
    {
        _polyLength = 0;
        BuildPolyPath(start, dest);
    }

    float lavaYards = 0.0f;
    for (std::size_t i = 1; i < _pathPoints.size() && lavaYards <= MAX_LAVA_CROSSING_YD; ++i)
    {
        G3D::Vector3 const& from = _pathPoints[i - 1];
        G3D::Vector3 const& to = _pathPoints[i];
        float const length = (to - from).length();
        uint32 const samples = std::max(1u, uint32(std::ceil(length)));
        for (uint32 k = 0; k < samples; ++k)
        {
            G3D::Vector3 const point = from + (to - from) * ((float(k) + 0.5f) / float(samples));
            LiquidData liquid;
            if (_source->GetMap()->GetLiquidStatus(_source->GetPhaseShift(), point.x, point.y, point.z, {}, &liquid) != LIQUID_MAP_NO_WATER
                && liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma))
                lavaYards += length / float(samples);
        }
    }
    bool const lava = lavaYards > MAX_LAVA_CROSSING_YD;
    TC_LOG_DEBUG("maps.mmaps.liquid", "PathGenerator: {} across magma/slime polys from ({:.1f}, {:.1f}, {:.1f}) to ({:.1f}, {:.1f}, {:.1f}): {} polys, {:.1f} yd in lava the server reads, {}",
        player->GetName(), start.x, start.y, start.z, dest.x, dest.y, dest.z, _polyLength, lavaYards, lava ? "refused" : "kept");
    if (!lava)
        return;

    _filter.setIncludeFlags(includeFlags);
    _filter.setExcludeFlags(excludeFlags);
    _filter.SetLiquidCost(liquidCost);
    if (!differs)
        return;
    if (!keepsFirst)
    {
        _polyLength = 0;
        BuildPolyPath(start, dest);
        return;
    }
    std::copy(firstPolys.begin(), firstPolys.end(), _pathPolyRefs);
    _polyLength = uint32(firstPolys.size());
    _pathPoints = firstPoints;
    _type = firstType;
    _diag = firstDiag;
    _actualEndPosition = firstEnd;
    _plainDoor = firstPlainDoor;
    _plainSearched = firstPlainSearched;
}

bool PathGenerator::OnLiquidPoly(float const* point, float allowedDist) const
{
    // Only a bot's filter keeps magma and slime out (CreateFilter); a filter that already allows them has nothing to lift.
    if (!_navMeshQuery || !_navMesh)
        return false;
    if ((_filter.getIncludeFlags() & NAV_MAGMA_SLIME) && !(_filter.getExcludeFlags() & NAV_BOT_LIQUID_HAZARD))
        return false;
    Player const* player = _source->ToPlayer();
    if (!player || !player->GetSession() || !player->GetSession()->IsBotSession())
        return false;
    // Lava the server reads at the point burns (the core's lava tick): a target standing in it is not walked to.
    LiquidData liquid;
    if (_source->GetMap()->GetLiquidStatus(_source->GetPhaseShift(), point[2], point[0], point[1], {}, &liquid) != LIQUID_MAP_NO_WATER
        && liquid.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma))
        return false;
    dtQueryFilter wet = _filter;
    wet.setIncludeFlags(wet.getIncludeFlags() | NAV_MAGMA_SLIME);
    wet.setExcludeFlags(wet.getExcludeFlags() & ~uint16(NAV_BOT_LIQUID_HAZARD));
    float const extents[VERTEX_SIZE] = { 3.0f, 5.0f, 3.0f };
    float closest[VERTEX_SIZE];
    dtPolyRef ref = INVALID_POLYREF;
    if (dtStatusFailed(_navMeshQuery->findNearestPoly(point, extents, &wet, &ref, closest)) || ref == INVALID_POLYREF)
        return false;
    unsigned short flags = 0;
    if (dtStatusFailed(_navMesh->getPolyFlags(ref, &flags)) || !(flags & (NAV_MAGMA_SLIME | NAV_BOT_LIQUID_HAZARD)))
        return false;
    return dtVdist(closest, point) < allowedDist;
}

bool PathGenerator::OnGameObjectDeckOverLiquid(float const* point) const
{
    // Only a bot's filter keeps magma and slime out (CreateFilter); a filter that already allows them has nothing to lift.
    if (!_navMeshQuery || !_navMesh || ((_filter.getIncludeFlags() & NAV_MAGMA_SLIME) && !(_filter.getExcludeFlags() & NAV_BOT_LIQUID_HAZARD)))
        return false;
    Player const* player = _source->ToPlayer();
    if (!player || !player->GetSession() || !player->GetSession()->IsBotSession())
        return false;
    float const x = point[2], y = point[0], z = point[1];
    if (!Trinity::IsValidMapCoord(x, y, z))
        return false;
    // The floor under the point is a gameobject's, within DECK_POINT_YD of the point's height, over a liquid's surface.
    static constexpr float DECK_POINT_YD = 1.5f;
    float const deck = _source->GetMap()->GetGameObjectFloor(_source->GetPhaseShift(), x, y, z + DECK_POINT_YD, 2.0f * DECK_POINT_YD);
    if (deck <= INVALID_HEIGHT || std::fabs(deck - z) > DECK_POINT_YD)
        return false;
    if (_source->GetMap()->GetStaticHeight(_source->GetPhaseShift(), x, y, deck + 0.5f, true, 2.0f * DECK_POINT_YD) > deck - DECK_POINT_YD)
        return false;   // the map's own floor is there too: an object standing on the ground, not a deck
    LiquidData liquid;
    if (_source->GetMap()->GetLiquidStatus(_source->GetPhaseShift(), x, y, deck, {}, &liquid) == LIQUID_MAP_NO_WATER
        || deck < liquid.level || deck > liquid.level + DECK_SEARCH_UP_YD + DECK_POINT_YD)
        return false;
    return true;
}

bool PathGenerator::StartsOnLiquidHazardPoly() const
{
    if (!_navMeshQuery || !_navMesh || !(_filter.getExcludeFlags() & NAV_BOT_LIQUID_HAZARD))
        return false;
    if (!Trinity::IsValidMapCoord(_startPosition.x, _startPosition.y, _startPosition.z))
        return false;
    dtQueryFilter any = _filter;
    any.setExcludeFlags(any.getExcludeFlags() & ~uint16(NAV_BOT_LIQUID_HAZARD));
    float const point[VERTEX_SIZE] = { _startPosition.y, _startPosition.z, _startPosition.x };
    float const extents[VERTEX_SIZE] = { 2.0f, 4.0f, 2.0f };
    float closest[VERTEX_SIZE];
    dtPolyRef ref = INVALID_POLYREF;
    if (dtStatusFailed(_navMeshQuery->findNearestPoly(point, extents, &any, &ref, closest)) || ref == INVALID_POLYREF)
        return false;
    unsigned short flags = 0;
    return dtStatusSucceed(_navMesh->getPolyFlags(ref, &flags)) && (flags & NAV_BOT_LIQUID_HAZARD);
}

NavTerrainFlag PathGenerator::GetNavTerrain(float x, float y, float z) const
{
    LiquidData data;
    ZLiquidStatus liquidStatus = _source->GetMap()->GetLiquidStatus(_source->GetPhaseShift(), x, y, z, {}, &data, _source->GetCollisionHeight());
    if (liquidStatus == LIQUID_MAP_NO_WATER)
        return NAV_GROUND;

    if (data.type_flags.HasFlag(map_liquidHeaderTypeFlags::Water | map_liquidHeaderTypeFlags::Ocean))
        return NAV_WATER;

    if (data.type_flags.HasFlag(map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime))
        return NAV_MAGMA_SLIME;

    return NAV_GROUND;
}

bool PathGenerator::HaveTile(const G3D::Vector3& p) const
{
    int tx = -1, ty = -1;
    float point[VERTEX_SIZE] = {p.y, p.z, p.x};

    _navMesh->calcTileLoc(point, &tx, &ty);

    /// Workaround
    /// For some reason, often the tx and ty variables wont get a valid value
    /// Use this check to prevent getting negative tile coords and crashing on getTileAt
    if (tx < 0 || ty < 0)
        return false;

    return (_navMesh->getTileAt(tx, ty, 0) != nullptr);
}

uint32 PathGenerator::FixupCorridor(dtPolyRef* path, uint32 npath, uint32 maxPath, dtPolyRef const* visited, uint32 nvisited)
{
    int32 furthestPath = -1;
    int32 furthestVisited = -1;

    // Find furthest common polygon.
    for (int32 i = npath-1; i >= 0; --i)
    {
        bool found = false;
        for (int32 j = nvisited-1; j >= 0; --j)
        {
            if (path[i] == visited[j])
            {
                furthestPath = i;
                furthestVisited = j;
                found = true;
            }
        }
        if (found)
            break;
    }

    // If no intersection found just return current path.
    if (furthestPath == -1 || furthestVisited == -1)
        return npath;

    // Concatenate paths.

    // Adjust beginning of the buffer to include the visited.
    uint32 req = nvisited - furthestVisited;
    uint32 orig = uint32(furthestPath + 1) < npath ? furthestPath + 1 : npath;
    uint32 size = npath > orig ? npath - orig : 0;
    if (req + size > maxPath)
        size = maxPath-req;

    if (size)
        memmove(path + req, path + orig, size * sizeof(dtPolyRef));

    // Store visited
    for (uint32 i = 0; i < req; ++i)
        path[i] = visited[(nvisited - 1) - i];

    return req+size;
}

bool PathGenerator::GetSteerTarget(float const* startPos, float const* endPos,
                              float minTargetDist, dtPolyRef const* path, uint32 pathSize,
                              float* steerPos, unsigned char& steerPosFlag, dtPolyRef& steerPosRef)
{
    // Find steer target.
    static const uint32 MAX_STEER_POINTS = 3;
    float steerPath[MAX_STEER_POINTS*VERTEX_SIZE];
    unsigned char steerPathFlags[MAX_STEER_POINTS];
    dtPolyRef steerPathPolys[MAX_STEER_POINTS];
    uint32 nsteerPath = 0;
    dtStatus dtResult = _navMeshQuery->findStraightPath(startPos, endPos, path, pathSize,
                                                steerPath, steerPathFlags, steerPathPolys, (int*)&nsteerPath, MAX_STEER_POINTS);
    if (!nsteerPath || dtStatusFailed(dtResult))
        return false;

    // Find vertex far enough to steer to.
    uint32 ns = 0;
    while (ns < nsteerPath)
    {
        // Stop at Off-Mesh link or when point is further than slop away.
        if ((steerPathFlags[ns] & DT_STRAIGHTPATH_OFFMESH_CONNECTION) ||
            !InRangeYZX(&steerPath[ns*VERTEX_SIZE], startPos, minTargetDist, 1000.0f))
            break;
        ns++;
    }
    // Failed to find good point to steer to.
    if (ns >= nsteerPath)
        return false;

    dtVcopy(steerPos, &steerPath[ns*VERTEX_SIZE]);
    steerPos[1] = startPos[1];  // keep Z value
    steerPosFlag = steerPathFlags[ns];
    steerPosRef = steerPathPolys[ns];

    return true;
}

dtStatus PathGenerator::FindSmoothPath(float const* startPos, float const* endPos,
                                     dtPolyRef const* polyPath, uint32 polyPathSize,
                                     float* smoothPath, int* smoothPathSize, uint32 maxSmoothPathSize)
{
    *smoothPathSize = 0;
    uint32 nsmoothPath = 0;

    dtPolyRef polys[MAX_PATH_LENGTH];
    memcpy(polys, polyPath, sizeof(dtPolyRef)*polyPathSize);
    uint32 npolys = polyPathSize;

    float iterPos[VERTEX_SIZE], targetPos[VERTEX_SIZE];

    if (polyPathSize > 1)
    {
        // Pick the closest points on poly border
        if (dtStatusFailed(_navMeshQuery->closestPointOnPolyBoundary(polys[0], startPos, iterPos)))
            return DT_FAILURE;

        if (dtStatusFailed(_navMeshQuery->closestPointOnPolyBoundary(polys[npolys - 1], endPos, targetPos)))
            return DT_FAILURE;
    }
    else
    {
        // Case where the path is on the same poly
        dtVcopy(iterPos, startPos);
        dtVcopy(targetPos, endPos);
        // A one-polygon INCOMPLETE corridor does not hold the end; walk to the polygon's point nearest it, as the
        // multi-polygon case walks to its last polygon's boundary, never to the raw end (a chase spot 30 yd under a walkway).
        // Only when the raw end lies more than NAVMESH_KEEP_DROP_YD under that point. A shallower drop keeps the
        // raw end: the Shadowfang Keep ledge 6 yd over the Dark Creeper pack is its own navmesh island, and a path that
        // ends on the ledge leaves the bot standing there out of reach and out of line of sight of the pack.
        if (_type & PATHFIND_INCOMPLETE)
        {
            float closest[VERTEX_SIZE];
            if (dtStatusSucceed(_navMeshQuery->closestPointOnPoly(polys[0], endPos, closest, nullptr))
                && endPos[1] < closest[1] - NAVMESH_KEEP_DROP_YD)   // Detour vertices are (y, z, x): [1] is height
                dtVcopy(targetPos, closest);
        }
    }

    dtVcopy(&smoothPath[nsmoothPath*VERTEX_SIZE], iterPos);
    nsmoothPath++;

    // Move towards target a small advancement at a time until target reached or
    // when ran out of memory to store the path.
    while (npolys && nsmoothPath < maxSmoothPathSize)
    {
        // Find location to steer towards.
        float steerPos[VERTEX_SIZE];
        unsigned char steerPosFlag;
        dtPolyRef steerPosRef = INVALID_POLYREF;

        if (!GetSteerTarget(iterPos, targetPos, SMOOTH_PATH_SLOP, polys, npolys, steerPos, steerPosFlag, steerPosRef))
            break;

        bool endOfPath = (steerPosFlag & DT_STRAIGHTPATH_END) != 0;
        bool offMeshConnection = (steerPosFlag & DT_STRAIGHTPATH_OFFMESH_CONNECTION) != 0;

        // Find movement delta.
        float delta[VERTEX_SIZE];
        dtVsub(delta, steerPos, iterPos);
        float len = dtMathSqrtf(dtVdot(delta, delta));
        // If the steer target is end of path or off-mesh link, do not move past the location.
        if ((endOfPath || offMeshConnection) && len < SMOOTH_PATH_STEP_SIZE)
            len = 1.0f;
        else
            len = SMOOTH_PATH_STEP_SIZE / len;

        float moveTgt[VERTEX_SIZE];
        dtVmad(moveTgt, iterPos, delta, len);

        // Move
        float result[VERTEX_SIZE];
        const static uint32 MAX_VISIT_POLY = 16;
        dtPolyRef visited[MAX_VISIT_POLY];

        uint32 nvisited = 0;
        if (dtStatusFailed(_navMeshQuery->moveAlongSurface(polys[0], iterPos, moveTgt, &_filter, result, visited, (int*)&nvisited, MAX_VISIT_POLY)))
            return DT_FAILURE;
        npolys = FixupCorridor(polys, npolys, MAX_PATH_LENGTH, visited, nvisited);

        if (dtStatusFailed(_navMeshQuery->getPolyHeight(polys[0], result, &result[1])))
            TC_LOG_DEBUG("maps.mmaps", "Cannot find height at position X: {} Y: {} Z: {} for {}", result[2], result[0], result[1], _source->GetDebugInfo());
        result[1] += 0.5f;
        dtVcopy(iterPos, result);

        // Handle end of path and off-mesh links when close enough.
        if (endOfPath && InRangeYZX(iterPos, steerPos, SMOOTH_PATH_SLOP, 1.0f))
        {
            // Reached end of path.
            dtVcopy(iterPos, targetPos);
            if (nsmoothPath < maxSmoothPathSize)
            {
                dtVcopy(&smoothPath[nsmoothPath*VERTEX_SIZE], iterPos);
                nsmoothPath++;
            }
            break;
        }
        else if (offMeshConnection && InRangeYZX(iterPos, steerPos, SMOOTH_PATH_SLOP, 1.0f))
        {
            // Advance the path up to and over the off-mesh connection.
            dtPolyRef prevRef = INVALID_POLYREF;
            dtPolyRef polyRef = polys[0];
            uint32 npos = 0;
            while (npos < npolys && polyRef != steerPosRef)
            {
                prevRef = polyRef;
                polyRef = polys[npos];
                npos++;
            }

            for (uint32 i = npos; i < npolys; ++i)
                polys[i-npos] = polys[i];

            npolys -= npos;

            // Handle the connection.
            float connectionStartPos[VERTEX_SIZE], connectionEndPos[VERTEX_SIZE];
            if (dtStatusSucceed(_navMesh->getOffMeshConnectionPolyEndPoints(prevRef, polyRef, connectionStartPos, connectionEndPos)))
            {
                if (nsmoothPath < maxSmoothPathSize)
                {
                    dtVcopy(&smoothPath[nsmoothPath*VERTEX_SIZE], connectionStartPos);
                    nsmoothPath++;
                }
                // Move position at the other side of the off-mesh link.
                dtVcopy(iterPos, connectionEndPos);
                if (dtStatusFailed(_navMeshQuery->getPolyHeight(polys[0], iterPos, &iterPos[1])))
                    return DT_FAILURE;
                iterPos[1] += 0.5f;
            }
        }

        // Store results.
        if (nsmoothPath < maxSmoothPathSize)
        {
            dtVcopy(&smoothPath[nsmoothPath*VERTEX_SIZE], iterPos);
            nsmoothPath++;
        }
    }

    *smoothPathSize = nsmoothPath;
    _diag.SmoothPolysLeft = npolys;

    // this is most likely a loop
    return nsmoothPath < MAX_POINT_PATH_LENGTH ? DT_SUCCESS : DT_FAILURE;
}

bool PathGenerator::StraightPathAlongCorridor(float const* startPoint, float const* endPoint, float* pathPoints, uint32& pointCount) const
{
    uint32 n = 0;
    dtStatus const status = _navMeshQuery->findStraightPath(startPoint, endPoint, _pathPolyRefs, _polyLength,
        pathPoints, nullptr, nullptr, (int*)&n, _pointPathLimit);
    if (dtStatusFailed(status) || n < 2 || n >= _pointPathLimit)
        return false;
    pointCount = n;
    AddCorridorHeightPoints(pathPoints, pointCount);
    return true;
}

void PathGenerator::AddCorridorHeightPoints(float* pathPoints, uint32& pointCount) const
{
    // FindStraightPath keeps only the corners where the corridor turns in 2D, each at its own height, so a
    // corner-to-corner line runs straight through a stair or a ramp whose floor rises unevenly between them (Shadowfang
    // Keep's stair up to Lord Walden: a 27 yd line 2.8 yd under the treads, which the bots' walk check refuses every time).
    // Where the corridor's floor (the polygons' height) lies more than CORRIDOR_HEIGHT_DEVIATION_YD off a line, the point
    // of the largest deviation is added, nearest the start first, while the point budget lasts.
    static constexpr float SAMPLE_STEP_YD = 2.0f;
    static constexpr float CORRIDOR_HEIGHT_DEVIATION_YD = 1.0f;
    if (pointCount < 2 || pointCount + 1 >= _pointPathLimit)
        return;

    // The corridor polygon's floor under (x, z) (recast order): the corridor is walked in order from `hint`.
    // The corridor's polygons are crossed in order, and a stair that turns over itself (a spiral) has polygons of two
    // floors over the same (x, z): the floor is read on the first polygon at or after the last one matched (a few ahead
    // at most), never on one the line already left - an earlier one can be the floor under or over it.
    static constexpr uint32 FLOOR_SEARCH_POLYS = 12;
    // A sample whose floor rises or drops more than a 50 degree slope plus one step-up from the previous sample is
    // another floor's polygon, not this line's: it is not used.
    static constexpr float TAN_MAX_SLOPE = 1.1917536f;
    static constexpr float STEP_UP_YD = 1.0f;
    uint32 hint = 0;
    auto floorAt = [&](float const* pos, float& h) -> bool
    {
        uint32 const from = hint ? hint - 1 : 0;
        uint32 const to = std::min<uint32>(_polyLength, hint + FLOOR_SEARCH_POLYS);
        for (uint32 idx = from; idx < to; ++idx)
        {
            if (dtStatusSucceed(_navMeshQuery->getPolyHeight(_pathPolyRefs[idx], pos, &h)))
            {
                hint = std::max(hint, idx);
                return true;
            }
        }
        return false;
    };

    struct P { float v[VERTEX_SIZE]; };
    std::vector<P> out;
    out.reserve(_pointPathLimit);
    uint32 budget = _pointPathLimit - 1 - pointCount;   // findStraightPath's result must stay under the limit
    out.push_back({ { pathPoints[0], pathPoints[1], pathPoints[2] } });
    for (uint32 i = 1; i < pointCount; ++i)
    {
        P const a = out.back();
        P const b = { { pathPoints[i * VERTEX_SIZE], pathPoints[i * VERTEX_SIZE + 1], pathPoints[i * VERTEX_SIZE + 2] } };
        float const len = std::sqrt((b.v[0] - a.v[0]) * (b.v[0] - a.v[0]) + (b.v[2] - a.v[2]) * (b.v[2] - a.v[2]));
        uint32 const steps = uint32(len / SAMPLE_STEP_YD);
        if (budget && steps >= 2)
        {
            // The floor at each sample along a -> b; NaN where no corridor polygon is under it.
            std::vector<P> samples(steps + 1);
            float const sampleLen = len / float(steps);
            float lastH = a.v[1];
            uint32 lastK = 0;
            for (uint32 k = 0; k <= steps; ++k)
            {
                float const t = float(k) / float(steps);
                P& q = samples[k];
                dtVlerp(q.v, a.v, b.v, t);
                float h = 0.0f;
                if (k && floorAt(q.v, h) && std::fabs(h - lastH) <= float(k - lastK) * sampleLen * TAN_MAX_SLOPE + STEP_UP_YD)
                {
                    q.v[1] = h;
                    lastH = h;
                    lastK = k;
                }
                else
                    q.v[1] = std::numeric_limits<float>::quiet_NaN();
            }
            samples.front() = a;
            samples.back() = b;
            // Split [lo, hi] at its largest deviation from the line lo -> hi, first half first.
            std::vector<P> added;
            auto split = [&](auto&& self, uint32 lo, uint32 hi) -> void
            {
                if (!budget || hi <= lo + 1)
                    return;
                float worst = CORRIDOR_HEIGHT_DEVIATION_YD;
                uint32 at = 0;
                for (uint32 k = lo + 1; k < hi; ++k)
                {
                    if (std::isnan(samples[k].v[1]))
                        continue;
                    float const t = float(k - lo) / float(hi - lo);
                    float const lineH = samples[lo].v[1] + (samples[hi].v[1] - samples[lo].v[1]) * t;
                    float const dev = std::fabs(samples[k].v[1] - lineH);
                    if (dev > worst)
                    {
                        worst = dev;
                        at = k;
                    }
                }
                if (!at)
                    return;
                --budget;
                self(self, lo, at);
                added.push_back(samples[at]);
                self(self, at, hi);
            };
            split(split, 0, steps);
            for (P const& q : added)
                out.push_back(q);
        }
        out.push_back(b);
    }

    if (out.size() == pointCount)
        return;
    pointCount = uint32(out.size());
    for (uint32 i = 0; i < pointCount; ++i)
        dtVcopy(&pathPoints[i * VERTEX_SIZE], out[i].v);
}

std::string PathGenerator::PolyRefLabel(dtPolyRef ref) const
{
    if (ref == INVALID_POLYREF || !_navMesh)
        return "0";
    dtMeshTile const* tile = nullptr;
    dtPoly const* poly = nullptr;
    if (dtStatusFailed(_navMesh->getTileAndPolyByRef(ref, &tile, &poly)) || !tile || !tile->header)
        return Trinity::StringFormat("{:x}?", uint64(ref));
    // The polygon's flags (NAV_GROUND, NAV_GROUND_STEEP, ...) and area, against the filter's include flags.
    return Trinity::StringFormat("{},{}#{}{}:f{:x}a{}", tile->header->x, tile->header->y, uint32(poly - tile->polys),
        poly->getType() == DT_POLYTYPE_OFFMESH_CONNECTION ? "o" : "", uint32(poly->flags), uint32(poly->getArea()));
}

std::string PathGenerator::DescribePolyDiag() const
{
    return Trinity::StringFormat("nav={} sp={}/{:.1f} ep={}/{:.1f} np={} last={} pts={}/{} st={} left={:.1f} cleft={} p1=({:.1f},{:.1f},{:.1f}) pm=({:.1f},{:.1f},{:.1f}) pl=({:.1f},{:.1f},{:.1f})",
        _navMapId, PolyRefLabel(_diag.StartPoly), _diag.StartDist, PolyRefLabel(_diag.EndPoly), _diag.EndDist,
        _diag.PolyLength, PolyRefLabel(_diag.LastPoly), _diag.Points, _pointPathLimit, _diag.Stage, _diag.LastToEnd,
        _diag.SmoothPolysLeft, _diag.P1.x, _diag.P1.y, _diag.P1.z, _diag.PMid.x, _diag.PMid.y, _diag.PMid.z, _diag.PLast.x, _diag.PLast.y, _diag.PLast.z);
}

std::string PathGenerator::DescribeLongPath(G3D::Vector3 const& start, G3D::Vector3 const& end, uint32 maxNodes, uint32 maxPolys, uint32 corners) const
{
    std::string out;
    SearchLongPath(start, end, maxNodes, maxPolys, &out, corners);
    return out;
}

uint64 PathGenerator::PolyOf(G3D::Vector3 const& point) const
{
    if (!_navMesh)
        return 0;
    dtNavMeshQuery query;
    if (dtStatusFailed(query.init(_navMesh, 64)))
        return 0;
    float const p[VERTEX_SIZE] = { point.y, point.z, point.x };
    float closest[VERTEX_SIZE];
    dtPolyRef ref = INVALID_POLYREF;
    float extents[VERTEX_SIZE] = { 3.0f, 5.0f, 3.0f };
    if (dtStatusSucceed(query.findNearestPoly(p, extents, &_filter, &ref, closest)) && ref != INVALID_POLYREF)
        return ref;
    extents[1] = 50.0f;
    if (dtStatusSucceed(query.findNearestPoly(p, extents, &_filter, &ref, closest)) && ref != INVALID_POLYREF)
        return ref;
    return 0;
}

// The polygons connected to the point's own (the filter's flags; off-mesh links followed), the same
// completeness test as SearchLongPath's UnloadedEdges: a visited polygon edge toward a tile the navmesh does not hold
// means the flood has not seen the whole island.
PathGenerator::IslandFlood PathGenerator::FloodIsland(G3D::Vector3 const& start, uint32 maxPolys) const
{
    IslandFlood res;
    uint64 const first = PolyOf(start);
    if (!first || !_navMesh)
        return res;
    res.Ran = true;
    res.Start = first;
    std::vector<dtPolyRef> stack{ first };
    res.Polys.insert(first);
    bool overflow = false;
    while (!stack.empty())
    {
        dtPolyRef const ref = stack.back();
        stack.pop_back();
        dtMeshTile const* tile = nullptr;
        dtPoly const* poly = nullptr;
        if (dtStatusFailed(_navMesh->getTileAndPolyByRef(ref, &tile, &poly)) || !tile || !tile->header || !poly)
            continue;
        for (unsigned int k = poly->firstLink; k != DT_NULL_LINK; k = tile->links[k].next)
        {
            dtPolyRef const nref = tile->links[k].ref;
            if (!nref || res.Polys.count(nref))
                continue;
            dtMeshTile const* ntile = nullptr;
            dtPoly const* npoly = nullptr;
            if (dtStatusFailed(_navMesh->getTileAndPolyByRef(nref, &ntile, &npoly)) || !ntile || !npoly)
                continue;
            if (!_filter.passFilter(nref, ntile, npoly))
                continue;
            if (res.Polys.size() >= maxPolys)
            {
                overflow = true;
                continue;
            }
            res.Polys.insert(nref);
            stack.push_back(nref);
        }
        EachUnloadedEdge(_navMesh, tile, poly, [&](int, int) { ++res.UnloadedEdges; return true; });
    }
    res.Complete = !overflow && !res.UnloadedEdges;
    return res;
}

bool PathGenerator::MayReachWithin(float destX, float destY, float destZ, float maxYd)
{
    Player const* const player = _source->ToPlayer();
    G3D::Vector3 const start = PositionToVector3(_source->GetPosition());
    G3D::Vector3 const dest(destX, destY, destZ);
    // What CalculatePath answers without a search, or by other rules than a player's, it is asked.
    if (!player || _polyLength || _useRaycast || !_navMesh || !_navMeshQuery || player->HasUnitState(UNIT_STATE_IGNORE_PATHFINDING)
        || !Trinity::IsValidMapCoord(destX, destY, destZ) || !HaveTile(start) || !HaveTile(dest))
        return true;
    SetStartPosition(start);
    SetEndPosition(dest);
    UpdateFilter();
    _filter.ForgetLiquid();
    float startYd = 0.0f, endYd = 0.0f;
    float const startPoint[VERTEX_SIZE] = { start.y, start.z, start.x };
    float const endPoint[VERTEX_SIZE] = { dest.y, dest.z, dest.x };
    dtPolyRef const startPoly = GetPolyByLocation(startPoint, &startYd);
    dtPolyRef const endPoly = GetPolyByLocation(endPoint, &endYd);
    if (startPoly == INVALID_POLYREF || endPoly == INVALID_POLYREF || _filter.LiquidMet())
        return true;
    // Far from the navmesh: a shortcut for a unit that flies, swims there or falls, else an incomplete path.
    if (startYd > FAR_FROM_POLY_YD || endYd > FAR_FROM_POLY_YD)
    {
        G3D::Vector3 const& far = startYd > FAR_FROM_POLY_YD ? start : dest;
        return player->CanFly() || player->IsFalling() || player->GetMap()->IsUnderWater(player->GetPhaseShift(), far.x, far.y, far.z);
    }
    auto const boxOf = [this](dtPolyRef ref)
    {
        dtMeshTile const* tile = nullptr;
        dtPoly const* poly = nullptr;
        _navMesh->getTileAndPolyByRefUnsafe(ref, &tile, &poly);
        PathSearchRules::Box box{ FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX };
        for (int i = 0; i < int(poly->vertCount); ++i)
        {
            float const* const vertex = &tile->verts[poly->verts[i] * VERTEX_SIZE];
            box.MinX = std::min(box.MinX, vertex[2]);
            box.MaxX = std::max(box.MaxX, vertex[2]);
            box.MinY = std::min(box.MinY, vertex[0]);
            box.MaxY = std::max(box.MaxY, vertex[0]);
        }
        return box;
    };
    auto const eachNext = [this](dtPolyRef ref, auto&& next) { EachNextPoly(_navMesh, _filter, ref, next); };
    PathSearchRules::Reach const reach = PathSearchRules::ReachesWithin(startPoly, endPoly, PathSearchRules::Spot{ start.x, start.y },
        PathSearchRules::Spot{ dest.x, dest.y }, maxYd + REACH_SLACK_YD, REACH_POLYS, boxOf, eachNext);
    // A liquid polygon on the way: the search may cross it (RetryAcrossLiquid).
    return reach != PathSearchRules::Reach::No || _filter.LiquidMet();
}

bool PathGenerator::EndIsCutOff(G3D::Vector3 const& start, G3D::Vector3 const& end) const
{
    dtPolyRef const startPoly = PolyOf(start);
    dtPolyRef const endPoly = PolyOf(end);
    if (startPoly == INVALID_POLYREF || endPoly == INVALID_POLYREF)
        return false;
    dtMeshTile const* asked = nullptr;
    auto const whole = [&](dtPolyRef ref)
    {
        dtMeshTile const* tile = nullptr;
        dtPoly const* poly = nullptr;
        _navMesh->getTileAndPolyByRefUnsafe(ref, &tile, &poly);
        if (tile != asked && HasOneWayLinkNear(_navMesh, tile))
            return false;
        asked = tile;
        bool loaded = true;
        EachUnloadedEdge(_navMesh, tile, poly, [&](int, int) { return loaded = false; });
        return loaded;
    };
    auto const eachNext = [this](dtPolyRef ref, auto&& next) { EachNextPoly(_navMesh, _filter, ref, next); };
    return PathSearchRules::JoinedFromEnd(startPoly, endPoly, SMALL_PART_POLYS, whole, eachNext) == PathSearchRules::Reach::No;
}

bool PathGenerator::OnClosedIsland(G3D::Vector3 const& start, uint32 maxPolys) const
{
    dtPolyRef const first = PolyOf(start);
    if (first == INVALID_POLYREF)
        return false;
    std::unordered_map<unsigned int, std::vector<bool>> seen;   // by tile, by polygon
    auto const isNew = [&](dtPolyRef ref)
    {
        unsigned int salt = 0, tileIndex = 0, polyIndex = 0;
        _navMesh->decodePolyId(ref, salt, tileIndex, polyIndex);
        std::vector<bool>& polys = seen[tileIndex];
        if (polys.size() <= polyIndex)
            polys.resize(polyIndex + 1);
        if (polys[polyIndex])
            return false;
        polys[polyIndex] = true;
        return true;
    };
    std::vector<dtPolyRef> open{ first };
    isNew(first);
    bool closed = true;
    for (std::size_t i = 0; closed && i < open.size(); ++i)
    {
        dtPolyRef const at = open[i];
        dtMeshTile const* tile = nullptr;
        dtPoly const* poly = nullptr;
        _navMesh->getTileAndPolyByRefUnsafe(at, &tile, &poly);
        EachUnloadedEdge(_navMesh, tile, poly, [&](int, int) { return closed = false; });
        EachNextPoly(_navMesh, _filter, at, [&](dtPolyRef next)
        {
            if (isNew(next))
                open.push_back(next);
        });
        if (open.size() > maxPolys)
            return false;
    }
    return closed;
}

PathGenerator::LongPathResult PathGenerator::SearchLongPath(G3D::Vector3 const& start, G3D::Vector3 const& end, uint32 maxNodes, uint32 maxPolys,
    std::string* describe, uint32 corners, Movement::PointsArray* path, std::vector<uint64> const* avoid) const
{
    // The wider search's cost - calls and the slowest call per minute, one Server.log line per minute.
    struct SearchCost
    {
        std::chrono::steady_clock::time_point Start = std::chrono::steady_clock::now();
        ~SearchCost()
        {
            static std::mutex lock;
            static uint32 calls = 0;
            static int64 worstUs = 0, totalUs = 0;
            static std::chrono::steady_clock::time_point windowStart = std::chrono::steady_clock::now();
            auto const end = std::chrono::steady_clock::now();
            int64 const us = std::chrono::duration_cast<std::chrono::microseconds>(end - Start).count();
            std::lock_guard<std::mutex> guard(lock);
            ++calls;
            totalUs += us;
            worstUs = std::max(worstUs, us);
            if (end - windowStart >= std::chrono::seconds(60))
            {
                TC_LOG_INFO("server.worldserver", "PathGenerator::SearchLongPath cost: {} calls in {} s, worst {} us, total {} us",
                    calls, std::chrono::duration_cast<std::chrono::seconds>(end - windowStart).count(), worstUs, totalUs);
                calls = 0;
                worstUs = 0;
                totalUs = 0;
                windowStart = end;
            }
        }
    } const searchCost;
    BotPerf::Scope const perfScope(BotPerf::Id::PathWide);
    LongPathResult res;
    if (path)
        path->clear();
    std::string scratch;
    std::string& out = describe ? *describe : scratch;
    auto failed = [&](char const* why, std::string text) { res.Fail = why; out = std::move(text); return res; };
    if (!_navMesh)
        return failed("no_navmesh", "no_navmesh");
    maxNodes = std::clamp<uint32>(maxNodes, 64, 65535);
    maxPolys = std::clamp<uint32>(maxPolys, 2, 16384);
    dtNavMeshQuery query;
    if (dtStatusFailed(query.init(_navMesh, int(maxNodes))))
        return failed("query_init_failed", "query_init_failed");
    float const startPoint[VERTEX_SIZE] = { start.y, start.z, start.x };
    float const endPoint[VERTEX_SIZE] = { end.y, end.z, end.x };
    // The wider search pays for a closed door's crossing as CalculatePath's does.
    PathDoorFilter filter = _filter;
    if (_probeAnyFlags)
    {
        filter.setIncludeFlags(0xffff);
        filter.setExcludeFlags(0);
    }
    {
        Map const* const map = _source->IsInWorld() ? _source->GetMap() : nullptr;
        filter.SetDoors(map && map->HasDoors() && map->Instanceable() ? map : nullptr, &_source->GetPhaseShift());
    }
    filter.SetAvoid(avoid);
    auto nearest = [&](float const* point, float* closest) -> dtPolyRef
    {
        dtPolyRef ref = INVALID_POLYREF;
        float extents[VERTEX_SIZE] = { 3.0f, 5.0f, 3.0f };
        if (dtStatusSucceed(query.findNearestPoly(point, extents, &filter, &ref, closest)) && ref != INVALID_POLYREF)
            return ref;
        extents[1] = 50.0f;
        if (dtStatusSucceed(query.findNearestPoly(point, extents, &filter, &ref, closest)) && ref != INVALID_POLYREF)
            return ref;
        return INVALID_POLYREF;
    };
    float sc[VERTEX_SIZE] = {}, ec[VERTEX_SIZE] = {};
    dtPolyRef const startPoly = nearest(startPoint, sc);
    dtPolyRef const endPoly = nearest(endPoint, ec);
    if (startPoly == INVALID_POLYREF || endPoly == INVALID_POLYREF)
        return failed("no_poly", Trinity::StringFormat("no_poly sp={} ep={}", PolyRefLabel(startPoly), PolyRefLabel(endPoly)));
    std::vector<dtPolyRef> polys(maxPolys);
    int nPolys = 0;
    dtStatus const st = query.findPath(startPoly, endPoly, sc, ec, &filter, polys.data(), &nPolys, int(maxPolys));
    res.Ran = true;
    res.Ok = dtStatusSucceed(st);
    res.Partial = (st & DT_PARTIAL_RESULT) != 0;
    res.OutOfNodes = (st & DT_OUT_OF_NODES) != 0;
    res.BufferTooSmall = (st & DT_BUFFER_TOO_SMALL) != 0;
    res.Searched = query.getNodePool() ? query.getNodePool()->getNodeCount() : 0;
    res.Polys = nPolys;
    res.Reached = nPolys && polys[nPolys - 1] == endPoly;
    if (res.Reached)
        BotPerf::CountActed(BotPerf::Id::PathWide);
    // The searched polygons' border edges toward a tile the navmesh does not hold (its grid is not loaded): a search
    // bounded by such an edge has not seen the start's whole island.
    if (dtNodePool const* pool = query.getNodePool())
    {
        dtNavMeshParams const* params = _navMesh->getParams();
        for (int i = 0; i < pool->getNodeCount(); ++i)
        {
            dtNode const* node = pool->getNodeAtIdx(unsigned(i + 1));
            if (!node || node->id == INVALID_POLYREF)
                continue;
            dtMeshTile const* tile = nullptr;
            dtPoly const* poly = nullptr;
            if (dtStatusFailed(_navMesh->getTileAndPolyByRef(node->id, &tile, &poly)) || !tile || !tile->header || !poly)
                continue;
            EachUnloadedEdge(_navMesh, tile, poly, [&](int nx, int ny)
            {
                ++res.UnloadedEdges;
                auto itr = std::find_if(res.UnloadedTiles.begin(), res.UnloadedTiles.end(),
                    [&](LongPathResult::UnloadedTile const& t) { return t.TileX == nx && t.TileY == ny; });
                if (itr != res.UnloadedTiles.end())
                    ++itr->Edges;
                else if (res.UnloadedTiles.size() < LongPathResult::MAX_UNLOADED_TILES)
                {
                    LongPathResult::UnloadedTile t;
                    t.TileX = nx;
                    t.TileY = ny;
                    // Detour's x is the world y and its z the world x.
                    t.Y = params->orig[0] + (float(nx) + 0.5f) * params->tileWidth;
                    t.X = params->orig[2] + (float(ny) + 0.5f) * params->tileHeight;
                    t.Edges = 1;
                    res.UnloadedTiles.push_back(t);
                }
                return true;
            });
        }
    }
    if (!describe && (!path || dtStatusFailed(st) || nPolys <= 0))
        return res;
    if (describe)
    {
        out = Trinity::StringFormat("nodes={} maxpolys={} sp={}@({:.1f},{:.1f},{:.1f}) ep={}@({:.1f},{:.1f},{:.1f}) status={}{}{}{}{} searched={} npolys={} last={} reached={}",
            maxNodes, maxPolys, PolyRefLabel(startPoly), sc[2], sc[0], sc[1], PolyRefLabel(endPoly), ec[2], ec[0], ec[1],
            dtStatusSucceed(st) ? "ok" : "fail", (st & DT_PARTIAL_RESULT) ? "|partial" : "", (st & DT_OUT_OF_NODES) ? "|out_of_nodes" : "",
            (st & DT_BUFFER_TOO_SMALL) ? "|buffer_too_small" : "", (st & DT_INVALID_PARAM) ? "|invalid_param" : "",
            query.getNodePool() ? query.getNodePool()->getNodeCount() : -1, nPolys, nPolys ? PolyRefLabel(polys[nPolys - 1]) : std::string("-"), (nPolys && polys[nPolys - 1] == endPoly) ? 1 : 0);
        // The searched polygons' extent: when the search ended without out_of_nodes, the whole mesh island the start lies on.
        if (dtNodePool const* pool = query.getNodePool(); pool && pool->getNodeCount() > 0)
        {
            float lo[VERTEX_SIZE] = { FLT_MAX, FLT_MAX, FLT_MAX }, hi[VERTEX_SIZE] = { -FLT_MAX, -FLT_MAX, -FLT_MAX };
            for (int i = 0; i < pool->getNodeCount(); ++i)
                if (dtNode const* node = pool->getNodeAtIdx(unsigned(i + 1)))
                    for (int k = 0; k < VERTEX_SIZE; ++k)
                    {
                        lo[k] = std::min(lo[k], node->pos[k]);
                        hi[k] = std::max(hi[k], node->pos[k]);
                    }
            out += Trinity::StringFormat(" searched_box=x{:.0f}..{:.0f},y{:.0f}..{:.0f},z{:.0f}..{:.0f}", lo[2], hi[2], lo[0], hi[0], lo[1], hi[1]);
        }
        out += Trinity::StringFormat(" unloaded_edges={}", res.UnloadedEdges);
        for (LongPathResult::UnloadedTile const& t : res.UnloadedTiles)
            out += Trinity::StringFormat(" unloaded_tile={},{}:{}@({:.0f},{:.0f})", t.TileX, t.TileY, t.Edges, t.X, t.Y);
    }
    if (dtStatusFailed(st) || nPolys <= 0)
        return res;
    // The straight path along the corridor, to the end's closest point when reached, else to the last polygon's.
    float target[VERTEX_SIZE];
    dtVcopy(target, ec);
    if (polys[nPolys - 1] != endPoly)
        query.closestPointOnPoly(polys[nPolys - 1], ec, target, nullptr);
    int const maxStraight = 4096;
    std::vector<float> pts(maxStraight * VERTEX_SIZE);
    int nPts = 0;
    query.findStraightPath(sc, target, polys.data(), nPolys, pts.data(), nullptr, nullptr, &nPts, maxStraight);
    if (path)
    {
        // A walk along the corridor: a vertex at every polygon edge it crosses, and between two vertices a point every
        // SMOOTH_PATH_STEP_SIZE whose height is the detail surface of the polygon that stretch crosses (getPolyHeight) -
        // the straight path's corners alone draw lines over the dips and through the rises between them.
        std::vector<float> cross(maxStraight * VERTEX_SIZE);
        std::vector<dtPolyRef> crossPolys(maxStraight);
        int nCross = 0;
        query.findStraightPath(sc, target, polys.data(), nPolys, cross.data(), nullptr, crossPolys.data(), &nCross, maxStraight,
            DT_STRAIGHTPATH_ALL_CROSSINGS);
        // A crossing vertex's height is Detour's lerp between the portal's two coarse polygon vertices
        // (appendPortals), which sags under the surface on a long portal edge whose far vertex lies lower: Den of Nalorakk's
        // bridge deck at (4237.63, -5546.67), crossing at 59.18 under the detail surface at 61.99 (deck collision 61.60). It
        // takes the detail surface of the polygon it enters (closestPointOnPoly: the detail mesh, its edges on the boundary)
        // when that point keeps its (x, y) within CROSSING_DETAIL_2D_YD. The lerp also rises over the surface (a slope
        // north of Stormwind Keep at (-8343.53, 518.86): crossing at 106.68 over the detail surface at 103.30, terrain
        // 102.27), and the polygon Detour names for a crossing need not touch it: then the polygon it leaves, else the
        // polygon nearest the vertex within CROSSING_DETAIL_Z_YD above or below it, gives the detail surface.
        constexpr float CROSSING_DETAIL_2D_YD = 0.25f;
        constexpr float CROSSING_DETAIL_Z_YD = 5.0f;
        auto detailAt = [&](dtPolyRef ref, float* a)
        {
            float c[VERTEX_SIZE];
            if (ref == INVALID_POLYREF || dtStatusFailed(query.closestPointOnPoly(ref, a, c, nullptr))
                || dtVdist2DSqr(a, c) > CROSSING_DETAIL_2D_YD * CROSSING_DETAIL_2D_YD)
                return false;
            a[1] = c[1];
            return true;
        };
        for (int i = 1; i < nCross; ++i)
        {
            float* a = &cross[i * VERTEX_SIZE];
            if (detailAt(crossPolys[i], a) || detailAt(crossPolys[i - 1], a))
                continue;
            float const box[VERTEX_SIZE] = { CROSSING_DETAIL_2D_YD, CROSSING_DETAIL_Z_YD, CROSSING_DETAIL_2D_YD };
            dtPolyRef near = INVALID_POLYREF;
            float c[VERTEX_SIZE];
            if (dtStatusSucceed(query.findNearestPoly(a, box, &filter, &near, c)))
                detailAt(near, a);
        }
        for (int i = 0; i < nCross; ++i)
        {
            float const* a = &cross[i * VERTEX_SIZE];
            path->emplace_back(a[2], a[0], a[1]);
            if (i + 1 >= nCross)
                break;
            float const* b = &cross[(i + 1) * VERTEX_SIZE];
            float const len = std::hypot(b[0] - a[0], b[2] - a[2]);
            uint32 const n = uint32(len / SMOOTH_PATH_STEP_SIZE);
            for (uint32 k = 1; k <= n && len > SMOOTH_PATH_STEP_SIZE; ++k)
            {
                float const t = float(k) * SMOOTH_PATH_STEP_SIZE / len;
                if (t >= 1.0f - 0.01f)
                    break;
                float p[VERTEX_SIZE] = { a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t };
                float h = 0.0f;
                if (dtStatusSucceed(query.getPolyHeight(crossPolys[i], p, &h)))
                    p[1] = h;
                path->emplace_back(p[2], p[0], p[1]);
            }
        }
    }
    if (!describe)
        return res;
    float len = 0.0f, minZ = FLT_MAX, maxZ = -FLT_MAX;
    for (int i = 0; i < nPts; ++i)
    {
        float const* v = &pts[i * VERTEX_SIZE];
        minZ = std::min(minZ, v[1]);
        maxZ = std::max(maxZ, v[1]);
        if (i)
            len += dtVdist(v, &pts[(i - 1) * VERTEX_SIZE]);
    }
    out += Trinity::StringFormat(" corners={} len={:.1f} z={:.1f}..{:.1f} end=({:.1f},{:.1f},{:.1f})", nPts, len, minZ, maxZ,
        target[2], target[0], target[1]);
    if (corners && nPts)
    {
        out += " path:";
        uint32 const n = std::min<uint32>(corners, uint32(nPts));
        for (uint32 k = 0; k < n; ++k)
        {
            int const i = n == 1 ? 0 : int((uint64(k) * uint64(nPts - 1)) / uint64(n - 1));
            float const* v = &pts[i * VERTEX_SIZE];
            out += Trinity::StringFormat(" {}:({:.1f},{:.1f},{:.1f})", i, v[2], v[0], v[1]);
        }
    }
    return res;
}

bool PathGenerator::InRangeYZX(float const* v1, float const* v2, float r, float h) const
{
    const float dx = v2[0] - v1[0];
    const float dy = v2[1] - v1[1]; // elevation
    const float dz = v2[2] - v1[2];
    return (dx * dx + dz * dz) < r * r && fabsf(dy) < h;
}

bool PathGenerator::InRange(G3D::Vector3 const& p1, G3D::Vector3 const& p2, float r, float h) const
{
    G3D::Vector3 d = p1 - p2;
    return (d.x * d.x + d.y * d.y) < r * r && fabsf(d.z) < h;
}

float PathGenerator::Dist3DSqr(G3D::Vector3 const& p1, G3D::Vector3 const& p2) const
{
    return (p1 - p2).squaredLength();
}

float PathGenerator::GetPathLength() const
{
    float length = 0.0f;
    for (std::size_t i = 0; i < _pathPoints.size() - 1; ++i)
        length += (_pathPoints[i + 1] - _pathPoints[i]).length();

    return length;
}

void PathGenerator::ShortenPathUntilDist(G3D::Vector3 const& target, float dist)
{
    if (GetPathType() == PATHFIND_BLANK || _pathPoints.size() < 2)
    {
        TC_LOG_ERROR("maps.mmaps", "PathGenerator::ReducePathLengthByDist called before path was successfully built");
        return;
    }

    float const distSq = dist * dist;

    // the first point of the path must be outside the specified range
    // (this should have really been checked by the caller...)
    if ((_pathPoints[0] - target).squaredLength() < distSq)
        return;

    // check if we even need to do anything
    if ((*_pathPoints.rbegin() - target).squaredLength() >= distSq)
        return;

    size_t i = _pathPoints.size()-1;
    float x, y, z, collisionHeight = _source->GetCollisionHeight();
    // find the first i s.t.:
    //  - _pathPoints[i] is still too close
    //  - _pathPoints[i-1] is too far away
    // => the end point is somewhere on the line between the two
    while (1)
    {
        // we know that pathPoints[i] is too close already (from the previous iteration)
        if ((_pathPoints[i-1] - target).squaredLength() >= distSq)
            break; // bingo!

        // check if the shortened path is still in LoS with the target
        _source->GetHitSpherePointFor({ _pathPoints[i - 1].x, _pathPoints[i - 1].y, _pathPoints[i - 1].z + collisionHeight }, x, y, z);
        if (!_source->GetMap()->isInLineOfSight(_source->GetPhaseShift(), x, y, z, _pathPoints[i - 1].x, _pathPoints[i - 1].y, _pathPoints[i - 1].z + collisionHeight, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        {
            // whenver we find a point that is not in LoS anymore, simply use last valid path
            _pathPoints.resize(i + 1);
            return;
        }

        if (!--i)
        {
            // no point found that fulfills the condition
            _pathPoints[0] = _pathPoints[1];
            _pathPoints.resize(2);
            return;
        }
    }

    // ok, _pathPoints[i] is too close, _pathPoints[i-1] is not, so our target point is somewhere between the two...
    //   ... settle for a guesstimate since i'm not confident in doing trig on every chase motion tick...
    // (@todo review this)
    _pathPoints[i] += (_pathPoints[i - 1] - _pathPoints[i]).direction() * (dist - (_pathPoints[i] - target).length());
    // The shortened endpoint can land within <0.1y of its predecessor when the "too far" vertex
    // [i-1] sits right at the `dist` boundary (the move amount is then ~= the whole last
    // segment). A sub-0.1y final segment makes MoveSplineInitArgs::_checkPathLengths() reject the
    // WHOLE spline, so the unit never moves -- the root cause of units stuck mid-chase and
    // during an approach. Drop the
    // collapsed endpoint and keep its predecessor as the path end (still >= 2 points; a 2-point
    // path is never affected, _checkPathLengths only inspects longer ones).
    if (i >= 2 && (_pathPoints[i] - _pathPoints[i - 1]).squaredLength() < 0.01f)
        --i;
    _pathPoints.resize(i+1);
}

bool PathGenerator::IsInvalidDestinationZ(WorldObject const* target) const
{
    return (target->GetPositionZ() - GetActualEndPosition().z) > 5.0f;
}

void PathGenerator::AddFarFromPolyFlags(bool startFarFromPoly, bool endFarFromPoly)
{
    if (startFarFromPoly)
        _type = PathType(_type | PATHFIND_FARFROMPOLY_START);
    if (endFarFromPoly)
        _type = PathType(_type | PATHFIND_FARFROMPOLY_END);
}
