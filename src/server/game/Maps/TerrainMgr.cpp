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

#include "TerrainMgr.h"
#include "BotPerf.h"
#include "BotPerfCount.h"
#include "DB2Stores.h"
#include "DetourNavMesh.h"
#include "DisableMgr.h"
#include "DynamicTree.h"
#include "GridMap.h"
#include "Log.h"
#include "Memory.h"
#include "MMapDefines.h"
#include "MMapManager.h"
#include "PhaseShift.h"
#include "PhasingHandler.h"
#include "Random.h"
#include "TerrainQueryMemo.h"
#include "TerrainReadAhead.h"
#include "Util.h"
#include "VMapFactory.h"
#include "VMapManager.h"
#include "World.h"
#include <G3D/g3dmath.h>
#include <algorithm>
#include <cfloat>
#include <map>

TerrainInfo::TerrainInfo(uint32 mapId) : _mapId(mapId), _parentTerrain(nullptr), _active(true), _loadedGrids(), _cleanupTimer(randtime(CleanupInterval / 2, CleanupInterval))
{
}

TerrainInfo::~TerrainInfo()
{
    VMAP::VMapFactory::createOrGetVMapManager()->unloadMap(GetId());
    TerrainQueryMemo::NoteChanged();
    MMAP::MMapManager::instance()->unloadMap(GetId());
}

char const* TerrainInfo::GetMapName() const
{
    return sMapStore.AssertEntry(GetId())->MapName[sWorld->GetDefaultDbcLocale()];
}

void TerrainInfo::DiscoverGridMapFiles()
{
    std::string tileListName = Trinity::StringFormat("{}maps/{:04}.tilelist", sWorld->GetDataPath(), GetId());
    // tile list is optional
    if (auto tileList = Trinity::make_unique_ptr_with_deleter<&::fclose>(fopen(tileListName.c_str(), "rb")))
    {
        u_map_magic mapMagic = { };
        uint32 versionMagic = { };
        uint32 build;
        char tilesData[MAX_NUMBER_OF_GRIDS * MAX_NUMBER_OF_GRIDS] = { };
        if (fread(mapMagic.data(), mapMagic.size(), 1, tileList.get()) == 1
            && mapMagic == MapMagic
            && fread(&versionMagic, sizeof(versionMagic), 1, tileList.get()) == 1
            && versionMagic == MapVersionMagic
            && fread(&build, sizeof(build), 1, tileList.get()) == 1
            && fread(&tilesData[0], MAX_NUMBER_OF_GRIDS * MAX_NUMBER_OF_GRIDS, 1, tileList.get()) == 1)
        {
            _gridFileExists = std::bitset<MAX_NUMBER_OF_GRIDS* MAX_NUMBER_OF_GRIDS>(tilesData, std::size(tilesData));
            return;
        }
    }

    for (int32 gx = 0; gx < MAX_NUMBER_OF_GRIDS; ++gx)
        for (int32 gy = 0; gy < MAX_NUMBER_OF_GRIDS; ++gy)
            _gridFileExists[GetBitsetIndex(gx, gy)] = ExistMap(GetId(), gx, gy, false);
}

bool TerrainInfo::ExistMap(uint32 mapid, int32 gx, int32 gy, bool log /*= true*/)
{
    std::string fileName = Trinity::StringFormat("{}maps/{:04}_{:02}_{:02}.map", sWorld->GetDataPath(), mapid, gx, gy);

    bool ret = false;
    auto file = Trinity::make_unique_ptr_with_deleter<&::fclose>(fopen(fileName.c_str(), "rb"));
    if (!file)
    {
        if (log)
        {
            TC_LOG_ERROR("maps", "Map file '{}' does not exist!", fileName);
            TC_LOG_ERROR("maps", "Please place MAP-files (*.map) in the appropriate directory ({}), or correct the DataDir setting in your worldserver.conf file.", (sWorld->GetDataPath() + "maps/"));
        }
    }
    else
    {
        map_fileheader header{ };
        if (fread(&header, sizeof(header), 1, file.get()) == 1)
        {
            if (header.mapMagic != MapMagic || header.versionMagic != MapVersionMagic)
            {
                if (log)
                    TC_LOG_ERROR("maps", "Map file '{}' is from an incompatible map version ({} v{}), {} v{} is expected. Please pull your source, recompile tools and recreate maps using the updated mapextractor, then replace your old map files with new files. If you still have problems search on forum for error TCE00018.",
                        fileName, std::string_view(header.mapMagic.data(), 4), header.versionMagic, std::string_view(MapMagic.data(), 4), MapVersionMagic);
            }
            else
                ret = true;
        }
    }

    return ret;
}

bool TerrainInfo::ExistVMap(uint32 mapid, int32 gx, int32 gy)
{
    if (VMAP::VMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager())
    {
        if (vmgr->isMapLoadingEnabled())
        {
            VMAP::LoadResult result = vmgr->existsMap(sWorld->GetDataPath() + "vmaps", mapid, gx, gy);
            std::string name = VMAP::VMapManager::getDirFileName(mapid, gx, gy);
            switch (result)
            {
                case VMAP::LoadResult::Success:
                    break;
                case VMAP::LoadResult::FileNotFound:
                    TC_LOG_ERROR("maps", "VMap file '{}vmaps/{}' does not exist", sWorld->GetDataPath(), name);
                    TC_LOG_ERROR("maps", "Please place VMAP files (*.vmtree and *.vmtile) in the vmap directory ({}), or correct the DataDir setting in your worldserver.conf file.", (sWorld->GetDataPath() + "vmaps/"));
                    return false;
                case VMAP::LoadResult::VersionMismatch:
                    TC_LOG_ERROR("maps", "VMap file '{}vmaps/{}' couldn't be loaded", sWorld->GetDataPath(), name);
                    TC_LOG_ERROR("maps", "This is because the version of the VMap file and the version of this module are different, please re-extract the maps with the tools compiled with this module.");
                    return false;
                case VMAP::LoadResult::ReadFromFileFailed:
                    TC_LOG_ERROR("maps", "VMap file '{}vmaps/{}' couldn't be loaded", sWorld->GetDataPath(), name);
                    TC_LOG_ERROR("maps", "This is because VMAP files are corrupted, please re-extract the maps with the tools compiled with this module.");
                    return false;
                case VMAP::LoadResult::DisabledInConfig:
                    TC_LOG_ERROR("maps", "VMap file '{}vmaps/{}' couldn't be loaded", sWorld->GetDataPath(), name);
                    TC_LOG_ERROR("maps", "This is because VMAP is disabled in config file.");
                    return false;
            }
        }
    }

    return true;
}

bool TerrainInfo::HasChildTerrainGridFile(uint32 mapId, int32 gx, int32 gy) const
{
    auto childMapItr = std::ranges::find(_childTerrain, mapId, [](std::shared_ptr<TerrainInfo> const& childTerrain) { return childTerrain->GetId(); });
    return childMapItr != _childTerrain.end() && (*childMapItr)->_gridFileExists[GetBitsetIndex(gx, gy)];
}

void TerrainInfo::AddChildTerrain(std::shared_ptr<TerrainInfo> childTerrain)
{
    childTerrain->_parentTerrain = this;
    childTerrain->_active = false;
    _childTerrain.emplace_back(std::move(childTerrain));
}

TerrainInfo* TerrainInfo::FindInactiveChildTerrain(uint32 mapId) const
{
    for (std::shared_ptr<TerrainInfo> const& childTerrain : _childTerrain)
    {
        if (childTerrain->GetId() == mapId)
            return childTerrain->_active.load(std::memory_order_acquire) ? nullptr : childTerrain.get();

        if (TerrainInfo* found = childTerrain->FindInactiveChildTerrain(mapId))
            return found;
    }
    return nullptr;
}

void TerrainInfo::ActivateChildTerrain(uint32 mapId) const
{
    if (mapId == GetId() || _childTerrain.empty())
        return;

    TerrainInfo* childTerrain = FindInactiveChildTerrain(mapId);
    if (!childTerrain)
        return;

    // a child's data is loaded with its parent's
    if (childTerrain->_parentTerrain != this)
        ActivateChildTerrain(childTerrain->_parentTerrain->GetId());

    std::scoped_lock lock(_navMeshMutex, _loadMutex);
    if (childTerrain->_active.load(std::memory_order_relaxed))
        return;

    for (int32 gx = 0; gx < MAX_NUMBER_OF_GRIDS; ++gx)
        for (int32 gy = 0; gy < MAX_NUMBER_OF_GRIDS; ++gy)
            if (_loadedGrids[gx] & (UI64LIT(1) << gy))
                childTerrain->LoadMapAndVMapImpl(gx, gy);

    // navmeshes are loaded for the direct children only
    if (childTerrain->_parentTerrain == this)
    {
        _navMeshLoads.ForEachInstance([&](uint32 instanceMapId, uint32 instanceId)
        {
            childTerrain->LoadMMapInstanceImpl(instanceMapId, instanceId);
        });
        _navMeshLoads.ForEachTile(MMAP::MMapManager::isRebuildingTilesEnabledOnMap(mapId), [&](uint32 instanceId, int32 gx, int32 gy)
        {
            childTerrain->LoadMMapImpl(instanceId, gx, gy);
        });
    }

    childTerrain->_active.store(true, std::memory_order_release);
    TC_LOG_DEBUG("maps", "Terrain {}: child terrain {} is in use, its data is loaded with the parent's", GetId(), mapId);
}

bool TerrainInfo::HoldsTerrain(uint32 mapId) const
{
    return mapId == GetId() || std::ranges::any_of(_childTerrain, [mapId](std::shared_ptr<TerrainInfo> const& childTerrain)
    {
        return childTerrain->HoldsTerrain(mapId);
    });
}

void TerrainInfo::AddTilesToRead(uint32 mapId, int32 gx, int32 gy, std::vector<TerrainTile>& tiles) const
{
    tiles.push_back({ .MapId = GetId(), .X = gx, .Y = gy });
    for (std::shared_ptr<TerrainInfo> const& childTerrain : _childTerrain)
        if (childTerrain->_active.load(std::memory_order_acquire) || childTerrain->HoldsTerrain(mapId))
            childTerrain->AddTilesToRead(mapId, gx, gy, tiles);
}

bool TerrainInfo::ReadAhead(uint32 mapId, float x, float y, float range, bool urgent) const
{
    auto const gridOf = [](float v) { return std::clamp(int32(CENTER_GRID_ID - v / SIZE_OF_GRIDS), 0, MAX_NUMBER_OF_GRIDS - 1); };

    std::vector<TerrainTile> tiles;
    for (int32 gx = gridOf(x + range); gx <= gridOf(x - range); ++gx)
        for (int32 gy = gridOf(y + range); gy <= gridOf(y - range); ++gy)
            if (!_referenceCountFromMap[gx][gy])
                AddTilesToRead(mapId, gx, gy, tiles);

    // the first use of a child terrain loads its data for every grid loaded here
    if (mapId != GetId())
        if (TerrainInfo const* childTerrain = FindInactiveChildTerrain(mapId))
            for (int32 gx = 0; gx < MAX_NUMBER_OF_GRIDS; ++gx)
                for (int32 gy = 0; gy < MAX_NUMBER_OF_GRIDS; ++gy)
                    if (_loadedGrids[gx] & (UI64LIT(1) << gy))
                        tiles.push_back({ .MapId = childTerrain->GetId(), .X = gx, .Y = gy });

    return TerrainReadAhead::Instance().Ask(tiles, urgent);
}

void TerrainInfo::LoadMapAndVMap(int32 gx, int32 gy)
{
    if (++_referenceCountFromMap[gx][gy] != 1)    // check if already loaded
        return;

    std::scoped_lock lock(_loadMutex);
    LoadMapAndVMapImpl(gx, gy);
}

void TerrainInfo::LoadMMapInstance(uint32 mapId, uint32 instanceId)
{
    // a map that is itself a child of this terrain uses its own data
    ActivateChildTerrain(mapId);

    std::scoped_lock lock(_navMeshMutex);
    if (!_childTerrain.empty())
        _navMeshLoads.AddInstance(mapId, instanceId);

    LoadMMapInstanceImpl(mapId, instanceId);

    for (std::shared_ptr<TerrainInfo> const& childTerrain : _childTerrain)
        if (childTerrain->_active.load(std::memory_order_acquire))
            childTerrain->LoadMMapInstanceImpl(mapId, instanceId);
}

void TerrainInfo::LoadMMap(uint32 instanceId, int32 gx, int32 gy)
{
    std::scoped_lock lock(_navMeshMutex);
    if (!_childTerrain.empty())
        _navMeshLoads.AddTile(instanceId, gx, gy);

    LoadMMapImpl(instanceId, gx, gy);

    for (std::shared_ptr<TerrainInfo> const& childTerrain : _childTerrain)
        if (childTerrain->_active.load(std::memory_order_acquire))
            childTerrain->LoadMMapImpl(instanceId, gx, gy);
}

void TerrainInfo::LoadMapAndVMapImpl(int32 gx, int32 gy)
{
    LoadMap(gx, gy);
    LoadVMap(gx, gy);

    for (std::shared_ptr<TerrainInfo> const& childTerrain : _childTerrain)
        if (childTerrain->_active.load(std::memory_order_acquire))
            childTerrain->LoadMapAndVMapImpl(gx, gy);

    _loadedGrids[gx] |= UI64LIT(1) << gy;
}

void TerrainInfo::LoadMMapInstanceImpl(uint32 mapId, uint32 instanceId)
{
    MMAP::MMapManager::instance()->loadMapInstance(sWorld->GetDataPath(), _mapId, mapId, instanceId);
}

void TerrainInfo::LoadMap(int32 gx, int32 gy)
{
    if (_gridMap[gx][gy])
        return;

    if (!_gridFileExists[GetBitsetIndex(gx, gy)])
        return;

    // map file name
    std::string fileName = Trinity::StringFormat("{}maps/{:04}_{:02}_{:02}.map", sWorld->GetDataPath(), GetId(), gx, gy);
    TC_LOG_DEBUG("maps", "Loading map {}", fileName);
    // loading data
    std::unique_ptr<GridMap> gridMap = std::make_unique<GridMap>();
    GridMap::LoadResult gridMapLoadResult = gridMap->loadData(fileName.c_str());
    if (gridMapLoadResult == GridMap::LoadResult::Ok)
        _gridMap[gx][gy] = std::move(gridMap);
    else
        _gridFileExists[GetBitsetIndex(gx, gy)] = false;

    if (gridMapLoadResult == GridMap::LoadResult::InvalidFile)
        TC_LOG_ERROR("maps", "Error loading map file: {}", fileName);
}

void TerrainInfo::LoadVMap(int32 gx, int32 gy)
{
    if (!VMAP::VMapFactory::createOrGetVMapManager()->isMapLoadingEnabled())
        return;

    VMAP::LoadResult const loaded = VMAP::VMapFactory::createOrGetVMapManager()->loadMap(sWorld->GetDataPath() + "vmaps", GetId(), gx, gy);
    TerrainQueryMemo::NoteChanged();
    switch (loaded)
    {
        case VMAP::LoadResult::Success:
            TC_LOG_DEBUG("maps", "VMAP loaded name:{}, id:{}, x:{}, y:{} (vmap rep.: x:{}, y:{})", GetMapName(), GetId(), gx, gy, gx, gy);
            break;
        case VMAP::LoadResult::VersionMismatch:
        case VMAP::LoadResult::ReadFromFileFailed:
            TC_LOG_ERROR("maps", "Could not load VMAP name:{}, id:{}, x:{}, y:{} (vmap rep.: x:{}, y:{})", GetMapName(), GetId(), gx, gy, gx, gy);
            break;
        case VMAP::LoadResult::DisabledInConfig:
            TC_LOG_DEBUG("maps", "Ignored VMAP name:{}, id:{}, x:{}, y:{} (vmap rep.: x:{}, y:{})", GetMapName(), GetId(), gx, gy, gx, gy);
            break;
        default:
            break;
    }
}

void TerrainInfo::LoadMMapImpl(uint32 instanceId, int32 gx, int32 gy)
{
    if (!DisableMgr::IsPathfindingEnabled(GetId()))
        return;

    MMAP::MMapManager::TilePreAddHook const tagger = [this, gx, gy](dtMeshHeader const* header, float const* verts, dtPoly* polys)
    {
        TagBotLiquidPolys(gx, gy, header, verts, polys);
    };
    switch (MMAP::LoadResult mmapLoadResult = MMAP::MMapManager::instance()->loadMap(sWorld->GetDataPath(), GetId(), instanceId, gx, gy, tagger))
    {
        case MMAP::LoadResult::Success:
            TC_LOG_DEBUG("mmaps.tiles", "MMAP loaded name:{}, id:{}, x:{}, y:{} (mmap rep.: x:{}, y:{})", GetMapName(), GetId(), gx, gy, gx, gy);
            break;
        case MMAP::LoadResult::AlreadyLoaded:
            break;
        case MMAP::LoadResult::FileNotFound:
            if (_parentTerrain)
                break; // don't log tile not found errors for child maps
            [[fallthrough]];
        default:
            TC_LOG_WARN("mmaps.tiles", "Could not load MMAP name:{}, id:{}, x:{}, y:{} (mmap rep.: x:{}, y:{}) result: {}", GetMapName(), GetId(), gx, gy, gx, gy, AsUnderlyingType(mmapLoadResult));
            break;
    }
}

void TerrainInfo::TagBotLiquidPolys(int32 gx, int32 gy, dtMeshHeader const* header, float const* verts, dtPoly* polys)
{
    // The generator keeps both the terrain and the liquid triangles of a quad where the ground pokes above a
    // shallow lava surface, and Recast's span merge keeps the higher area (ground 11 over magma 8), so the poly a bot
    // walks onto in such a pool is ground in the navmesh and the NAV_MAGMA_SLIME filter never sees it.
    // A ground or steep-ground poly whose surface stands in magma or slime is flagged NAV_BOT_LIQUID_HAZARD here: its
    // centroid in contact, or at least a third of its samples (the centroid, the vertices pulled 10% inwards, a lattice
    // inside the poly). Contact is the liquid's surface at or above the poly's height less LIQUID_CONTACT_YD, so a poly
    // high over lava (a bridge) is not flagged. The data is the tile's own copy before dtNavMesh::addTile, so the flag
    // is set once per load and no query sees a half-flagged tile.
    if (gx < 0 || gy < 0 || gx >= MAX_NUMBER_OF_GRIDS || gy >= MAX_NUMBER_OF_GRIDS || !header || !verts || !polys)
        return;
    GridMap const* grid = _gridMap[gx][gy].get();
    map_liquidHeaderTypeFlags const hazardTypes = map_liquidHeaderTypeFlags::Magma | map_liquidHeaderTypeFlags::Slime;
    if (!grid || !grid->HasLiquidType(hazardTypes))
        return;

    constexpr float LIQUID_CONTACT_YD = 0.5f;   // the liquid surface this far below the poly still touches a walker
    constexpr float QUERY_LIFT_YD = 0.3f;       // the query point sits above the poly (its height can be under the ground)
    constexpr uint32 MAX_SAMPLES = 32;
    PhaseShift const phaseShift;
    float const tileMinX = header->bmin[2] + 0.05f, tileMaxX = header->bmax[2] - 0.05f;
    float const tileMinY = header->bmin[0] + 0.05f, tileMaxY = header->bmax[0] - 0.05f;
    uint32 checked = 0, tagged = 0, byCentroid = 0, byAny = 0, samplesTotal = 0;
    std::map<uint32, uint32> entries;

    auto const contact = [&](float x, float y, float z, uint32& entry) -> bool
    {
        x = std::clamp(x, tileMinX, tileMaxX);
        y = std::clamp(y, tileMinY, tileMaxY);
        LiquidData data;
        ZLiquidStatus const status = GetLiquidStatus(phaseShift, GetId(), x, y, z + QUERY_LIFT_YD, hazardTypes, &data, 2.0f);
        if (status == LIQUID_MAP_NO_WATER)
            return false;
        if (!data.type_flags.HasFlag(hazardTypes) || data.level + LIQUID_CONTACT_YD < z || data.level <= data.depth_level)
            return false;
        entry = data.entry;
        return true;
    };

    // The generator marks a liquid of the magma sound bank as magma; where GetLiquidFlags reads water, the poly is water.
    auto const isHarmless = [&](dtPoly const& poly) -> bool
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        for (uint32 v = 0; v < poly.vertCount; ++v)
        {
            float const* p = &verts[poly.verts[v] * 3];
            x += p[2]; y += p[0]; z += p[1];
        }
        x = std::clamp(x / float(poly.vertCount), tileMinX, tileMaxX);
        y = std::clamp(y / float(poly.vertCount), tileMinY, tileMaxY);
        LiquidData data;
        return GetLiquidStatus(phaseShift, GetId(), x, y, z / float(poly.vertCount) + QUERY_LIFT_YD, {}, &data, 2.0f) != LIQUID_MAP_NO_WATER
            && data.type_flags.HasFlag(map_liquidHeaderTypeFlags::AllLiquids) && !data.type_flags.HasFlag(hazardTypes);
    };

    uint32 water = 0;
    for (int i = 0; i < header->polyCount; ++i)
    {
        dtPoly& poly = polys[i];
        if (poly.getType() != DT_POLYTYPE_GROUND || poly.vertCount < 3)
            continue;
        if ((poly.flags & NAV_MAGMA_SLIME) && isHarmless(poly))
        {
            poly.flags = (poly.flags & ~uint16(NAV_MAGMA_SLIME)) | NAV_WATER;
            poly.setArea(NAV_AREA_WATER);
            ++water;
            continue;
        }
        if (!(poly.flags & (NAV_GROUND | NAV_GROUND_STEEP)) || (poly.flags & NAV_BOT_LIQUID_HAZARD))
            continue;

        // world (x, y, z) of each vertex: recast stores (y, z, x)
        float vx[DT_VERTS_PER_POLYGON], vy[DT_VERTS_PER_POLYGON], vz[DT_VERTS_PER_POLYGON];
        float cx = 0.0f, cy = 0.0f, cz = 0.0f;
        float minX = FLT_MAX, maxX = -FLT_MAX, minY = FLT_MAX, maxY = -FLT_MAX;
        uint32 const n = poly.vertCount;
        for (uint32 v = 0; v < n; ++v)
        {
            float const* p = &verts[poly.verts[v] * 3];
            vx[v] = p[2]; vy[v] = p[0]; vz[v] = p[1];
            cx += vx[v]; cy += vy[v]; cz += vz[v];
            minX = std::min(minX, vx[v]); maxX = std::max(maxX, vx[v]);
            minY = std::min(minY, vy[v]); maxY = std::max(maxY, vy[v]);
        }
        cx /= float(n); cy /= float(n); cz /= float(n);

        // cheap gate: a liquid cell (~33 yd) of a hazard type under the poly's box (corners, centre, every 16 yd)
        bool nearLiquid = false;
        for (float x = minX; x <= maxX + 15.99f && !nearLiquid; x += 16.0f)
            for (float y = minY; y <= maxY + 15.99f && !nearLiquid; y += 16.0f)
                nearLiquid = grid->HasLiquidTypeAt(std::clamp(std::min(x, maxX), tileMinX, tileMaxX),
                    std::clamp(std::min(y, maxY), tileMinY, tileMaxY), hazardTypes);
        if (!nearLiquid)
            continue;
        ++checked;

        // the poly's height at (x, y): the fan triangle (v0, vk, vk+1) that holds it (polys are convex)
        auto const heightAt = [&](float x, float y, float& z) -> bool
        {
            for (uint32 k = 1; k + 1 < n; ++k)
            {
                float const x0 = vx[0], y0 = vy[0], x1 = vx[k], y1 = vy[k], x2 = vx[k + 1], y2 = vy[k + 1];
                float const det = (y1 - y2) * (x0 - x2) + (x2 - x1) * (y0 - y2);
                if (std::fabs(det) < 1e-6f)
                    continue;
                float const a = ((y1 - y2) * (x - x2) + (x2 - x1) * (y - y2)) / det;
                float const b = ((y2 - y0) * (x - x2) + (x0 - x2) * (y - y2)) / det;
                float const c = 1.0f - a - b;
                if (a < -1e-4f || b < -1e-4f || c < -1e-4f)
                    continue;
                z = a * vz[0] + b * vz[k] + c * vz[k + 1];
                return true;
            }
            return false;
        };

        uint32 samples = 0, hits = 0, entry = 0;
        bool const centroidHit = contact(cx, cy, cz, entry);
        ++samples;
        hits += centroidHit ? 1 : 0;
        for (uint32 v = 0; v < n; ++v)
        {
            float const x = vx[v] + (cx - vx[v]) * 0.1f, y = vy[v] + (cy - vy[v]) * 0.1f, z = vz[v] + (cz - vz[v]) * 0.1f;
            ++samples;
            uint32 e = 0;
            if (contact(x, y, z, e))
            {
                ++hits;
                entry = entry ? entry : e;
            }
        }
        float const span = std::max(maxX - minX, maxY - minY);
        float const step = std::max(2.0f, span / 5.0f);
        for (float x = minX + step * 0.5f; x < maxX && samples < MAX_SAMPLES; x += step)
            for (float y = minY + step * 0.5f; y < maxY && samples < MAX_SAMPLES; y += step)
            {
                float z;
                if (!heightAt(x, y, z))
                    continue;
                ++samples;
                uint32 e = 0;
                if (contact(x, y, z, e))
                {
                    ++hits;
                    entry = entry ? entry : e;
                }
            }
        samplesTotal += samples;
        if (hits)
            ++byAny;
        if (centroidHit)
            ++byCentroid;
        if (centroidHit || hits * 3 >= samples)
        {
            poly.flags |= NAV_BOT_LIQUID_HAZARD;
            ++tagged;
            ++entries[entry];
        }
    }

    std::string entryList;
    for (auto const& [entry, count] : entries)
        entryList += Trinity::StringFormat("{}{}x{}", entryList.empty() ? "" : ",", entry, count);
    TC_LOG_INFO("mmaps.bottag", "Bot liquid tag: map {} tile [{:02}, {:02}] ground polys on hazard liquid cells {} tagged {} (centroid rule {}, any-sample rule {}, samples {}) liquid entries [{}] magma polys that are water {}",
        GetId(), gx, gy, checked, tagged, byCentroid, byAny, samplesTotal, entryList, water);
}

void TerrainInfo::UnloadMap(int32 gx, int32 gy)
{
    --_referenceCountFromMap[gx][gy];
    // unload later
}

void TerrainInfo::UnloadMMapInstance(uint32 mapId, uint32 instanceId)
{
    std::scoped_lock lock(_navMeshMutex);
    _navMeshLoads.RemoveInstance(mapId, instanceId);

    UnloadMMapInstanceImpl(mapId, instanceId);

    for (std::shared_ptr<TerrainInfo> const& childTerrain : _childTerrain)
        if (childTerrain->_active.load(std::memory_order_acquire))
            childTerrain->UnloadMMapInstanceImpl(mapId, instanceId);
}

void TerrainInfo::UnloadMapImpl(int32 gx, int32 gy)
{
    _gridMap[gx][gy] = nullptr;
    VMAP::VMapFactory::createOrGetVMapManager()->unloadMap(GetId(), gx, gy);
    TerrainQueryMemo::NoteChanged();
    MMAP::MMapManager::instance()->unloadMap(GetId(), gx, gy);

    for (std::shared_ptr<TerrainInfo> const& childTerrain : _childTerrain)
        if (childTerrain->_active.load(std::memory_order_acquire))
            childTerrain->UnloadMapImpl(gx, gy);

    _loadedGrids[gx] &= ~(UI64LIT(1) << gy);
}

void TerrainInfo::UnloadMMapInstanceImpl(uint32 mapId, uint32 instanceId)
{
    MMAP::MMapManager::instance()->unloadMapInstance(_mapId, mapId, instanceId);
}

GridMap* TerrainInfo::GetGrid(uint32 mapId, float x, float y, bool loadIfMissing /*= true*/)
{
    // half opt method
    int32 gx = (int)(CENTER_GRID_ID - x / SIZE_OF_GRIDS);                   //grid x
    int32 gy = (int)(CENTER_GRID_ID - y / SIZE_OF_GRIDS);                   //grid y

    // ensure GridMap is loaded
    if (!(_loadedGrids[gx] & (UI64LIT(1) << gy)) && loadIfMissing)
    {
        std::scoped_lock lock(_loadMutex);
        LoadMapAndVMapImpl(gx, gy);
    }

    GridMap* grid = _gridMap[gx][gy].get();
    if (mapId != GetId())
    {
        auto childMapItr = std::ranges::find(_childTerrain, mapId, [](std::shared_ptr<TerrainInfo> const& childTerrain) { return childTerrain->GetId(); });
        if (childMapItr != _childTerrain.end() && (*childMapItr)->_gridMap[gx][gy])
            grid = (*childMapItr)->GetGrid(mapId, x, y, false);
    }

    return grid;
}

bool TerrainInfo::CleanUpGrids(uint32 diff, bool mayUnload)
{
    _cleanupTimer.Update(diff);
    if (_cleanupSweep.IsDone())
    {
        if (!_cleanupTimer.Passed())
            return false;

        _cleanupTimer.Reset(CleanupInterval);
        _cleanupSweep.Start();
    }

    if (!mayUnload)
        return false;

    // delete the next GridMap object which has refcount = 0
    auto const grid = _cleanupSweep.Next(_loadedGrids, [this](int32 x, int32 y) { return _referenceCountFromMap[x][y] != 0; });
    if (!grid)
        return false;

    std::scoped_lock lock(_navMeshMutex, _loadMutex);
    _navMeshLoads.RemoveTile(grid->first, grid->second);
    UnloadMapImpl(grid->first, grid->second);
    return true;
}

/// The model floor under a point with its area and liquid. The floor of a path point, of a spot that is scored and of a unit that stands is
/// asked for with the same point again.
static VMAP::AreaAndLiquidData GetModelFloor(uint32 terrainMapId, float x, float y, float z, Optional<map_liquidHeaderTypeFlags> reqLiquidType)
{
    thread_local TerrainQueryMemo::Memo<VMAP::AreaAndLiquidData, 3> floors;
    bool kept = false;
    return floors.Get(terrainMapId, reqLiquidType ? uint32(AsUnderlyingType(*reqLiquidType)) + 1 : 0, { x, y, z }, kept, [&]
    {
        VMAP::AreaAndLiquidData data;
        VMAP::VMapFactory::createOrGetVMapManager()->getAreaAndLiquidData(terrainMapId, x, y, z, reqLiquidType ? AsUnderlyingType(*reqLiquidType) : Optional<uint8>(), data);
        return data;
    });
}

static bool IsInWMOInterior(uint32 mogpFlags)
{
    return (mogpFlags & 0x2000) != 0;
}

void TerrainInfo::GetFullTerrainStatusForPosition(PhaseShift const& phaseShift, uint32 mapId, float x, float y, float z, PositionFullTerrainStatus& data,
    Optional<map_liquidHeaderTypeFlags> reqLiquidType, float collisionHeight, DynamicMapTree const* dynamicMapTree)
{
    VMAP::AreaAndLiquidData dynData;
    VMAP::AreaAndLiquidData* wmoData = nullptr;
    uint32 terrainMapId = PhasingHandler::GetTerrainMapId(phaseShift, mapId, this, x, y);
    GridMap* gmap = GetGrid(terrainMapId, x, y);
    // The WMO floor of a position is the surface below z + Z_OFFSET_FIND_HEIGHT, the floor WorldObject::GetMapHeight and
    // GetFloorZ use. A unit the server moves (a creature or a bot on a navmesh path) can sit a little under the WMO
    // surface it walks on; a query at its exact z then misses that surface (the vmap ray starts 0.1 above z, the floor
    // test below allows GROUND_HEIGHT_TOLERANCE) and the position reads the grid area under the building.
    float const wmoQueryZ = z + Z_OFFSET_FIND_HEIGHT;
    VMAP::AreaAndLiquidData vmapData = GetModelFloor(terrainMapId, x, y, wmoQueryZ, reqLiquidType);
    if (dynamicMapTree)
        dynamicMapTree->getAreaAndLiquidData(x, y, wmoQueryZ, phaseShift, reqLiquidType ? AsUnderlyingType(*reqLiquidType) : Optional<uint8>(), dynData);

    uint32 gridAreaId = 0;
    float gridMapHeight = INVALID_HEIGHT;
    if (gmap)
    {
        gridAreaId = gmap->getArea(x, y);
        gridMapHeight = gmap->getHeight(x, y);
    }

    // a terrain swap (child map) grid can store area 0 where this map's own grid has the area: read it from there
    if (!gridAreaId && terrainMapId != GetId())
        if (GridMap* parentGrid = GetGrid(GetId(), x, y))
            gridAreaId = parentGrid->getArea(x, y);

    bool useGridLiquid = true;

    // floor is the height we are closer to (but only if above)
    data.floorZ = VMAP_INVALID_HEIGHT;
    if (gridMapHeight > INVALID_HEIGHT && G3D::fuzzyGe(z, gridMapHeight - GROUND_HEIGHT_TOLERANCE))
        data.floorZ = gridMapHeight;
    if (vmapData.floorZ > VMAP_INVALID_HEIGHT &&
        G3D::fuzzyGe(wmoQueryZ, vmapData.floorZ - GROUND_HEIGHT_TOLERANCE) &&
        (G3D::fuzzyLt(z, gridMapHeight - GROUND_HEIGHT_TOLERANCE) || vmapData.floorZ > gridMapHeight))
    {
        data.floorZ = vmapData.floorZ;
        wmoData = &vmapData;
    }
    // NOTE: Objects will not detect a case when a wmo providing area/liquid despawns from under them
    // but this is fine as these kind of objects are not meant to be spawned and despawned a lot
    // example: Lich King platform
    if (dynData.floorZ > VMAP_INVALID_HEIGHT &&
        G3D::fuzzyGe(wmoQueryZ, dynData.floorZ - GROUND_HEIGHT_TOLERANCE) &&
        (G3D::fuzzyLt(z, gridMapHeight - GROUND_HEIGHT_TOLERANCE) || dynData.floorZ > gridMapHeight) &&
        (G3D::fuzzyLt(wmoQueryZ, vmapData.floorZ - GROUND_HEIGHT_TOLERANCE) || dynData.floorZ > vmapData.floorZ))
    {
        data.floorZ = dynData.floorZ;
        wmoData = &dynData;
    }

    if (wmoData)
    {
        if (wmoData->areaInfo)
        {
            // wmo found
            data.wmoLocation.emplace(wmoData->areaInfo->groupId, wmoData->areaInfo->adtId, wmoData->areaInfo->rootId, wmoData->areaInfo->uniqueId);
            data.outdoors = (wmoData->areaInfo->mogpFlags & 0x8) != 0;

            if (WMOAreaTableEntry const* wmoEntry = DB2Manager::GetWMOAreaTable(wmoData->areaInfo->rootId, wmoData->areaInfo->adtId, wmoData->areaInfo->groupId, true))
            {
                data.areaId = wmoEntry->AreaTableID;
                if (wmoEntry->HasFlag(WMOAreaTableFlags::ForceOutdoors))
                    data.outdoors = true;
                else if (wmoEntry->HasFlag(WMOAreaTableFlags::ForceIndoors))
                    data.outdoors = false;
            }

            if (!data.areaId)
                data.areaId = gridAreaId;

            useGridLiquid = !IsInWMOInterior(wmoData->areaInfo->mogpFlags);
        }
    }
    else
    {
        data.outdoors = true;
        data.areaId = gridAreaId;
        if (AreaTableEntry const* areaEntry = sAreaTableStore.LookupEntry(data.areaId))
            data.outdoors = areaEntry->GetFlags().HasFlag(AreaFlags::ForceOutdoors) || !areaEntry->GetFlags().HasFlag(AreaFlags::ForceIndoors);
    }

    if (!data.areaId)
        data.areaId = sMapStore.AssertEntry(GetId())->AreaTableID;

    AreaTableEntry const* areaEntry = sAreaTableStore.LookupEntry(data.areaId);

    // liquid processing
    data.liquidStatus = LIQUID_MAP_NO_WATER;
    if (wmoData && wmoData->liquidInfo && wmoData->liquidInfo->level > wmoData->floorZ)
    {
        uint32 liquidType = wmoData->liquidInfo->type;
        if (GetId() == 530 && liquidType == 2) // gotta love hacks
            liquidType = 15;

        if (liquidType && liquidType < 21 && areaEntry)
        {
            uint32 overrideLiquid = areaEntry->LiquidTypeID[(liquidType - 1) & 3];
            if (!overrideLiquid && areaEntry->ParentAreaID)
            {
                if (AreaTableEntry const* zoneEntry = sAreaTableStore.LookupEntry(areaEntry->ParentAreaID))
                    overrideLiquid = zoneEntry->LiquidTypeID[(liquidType - 1) & 3];
            }

            if (sLiquidTypeStore.HasRecord(overrideLiquid))
                liquidType = overrideLiquid;
        }

        data.liquidInfo.emplace();
        data.liquidInfo->level = wmoData->liquidInfo->level;
        data.liquidInfo->depth_level = wmoData->floorZ;
        data.liquidInfo->entry = liquidType;
        data.liquidInfo->type_flags = map_liquidHeaderTypeFlags(DB2Manager::GetLiquidFlags(liquidType));

        float delta = wmoData->liquidInfo->level - z;
        uint32 status = LIQUID_MAP_ABOVE_WATER;
        if (delta > collisionHeight)
            status = LIQUID_MAP_UNDER_WATER;
        else if (delta > 0.0f)
            status = LIQUID_MAP_IN_WATER;
        else if (delta > -0.1f)
            status = LIQUID_MAP_WATER_WALK;

        if (status != LIQUID_MAP_ABOVE_WATER)
            if (std::fabs(wmoData->floorZ - z) <= GROUND_HEIGHT_TOLERANCE)
                status |= LIQUID_MAP_OCEAN_FLOOR;

        data.liquidStatus = static_cast<ZLiquidStatus>(status);
    }
    // look up liquid data from grid map
    if (gmap && useGridLiquid)
    {
        LiquidData gridMapLiquid;
        ZLiquidStatus gridMapStatus = gmap->GetLiquidStatus(x, y, z, reqLiquidType, &gridMapLiquid, collisionHeight);
        if (gridMapStatus != LIQUID_MAP_NO_WATER && (!wmoData || gridMapLiquid.level > wmoData->floorZ))
        {
            if (GetId() == 530 && gridMapLiquid.entry == 2)
                gridMapLiquid.entry = 15;
            data.liquidInfo = gridMapLiquid;
            data.liquidStatus = gridMapStatus;
        }
    }
}

ZLiquidStatus TerrainInfo::GetLiquidStatus(PhaseShift const& phaseShift, uint32 mapId, float x, float y, float z, Optional<map_liquidHeaderTypeFlags> ReqLiquidType, LiquidData* data, float collisionHeight)
{
    ZLiquidStatus result = LIQUID_MAP_NO_WATER;
    bool useGridLiquid = true;
    uint32 terrainMapId = PhasingHandler::GetTerrainMapId(phaseShift, mapId, this, x, y);
    // Without a model's liquid the model floor only bounds the grid's liquid: it is looked up when the grid has one here.
    if (!VMAP::VMapFactory::createOrGetVMapManager()->MayHoldLiquid(terrainMapId, x, y, z))
    {
        GridMap const* const gmap = GetGrid(terrainMapId, x, y);
        LiquidData gridLiquid;
        if (!gmap || gmap->GetLiquidStatus(x, y, z, ReqLiquidType, &gridLiquid, collisionHeight) == LIQUID_MAP_NO_WATER)
            return LIQUID_MAP_NO_WATER;
    }
    VMAP::AreaAndLiquidData vmapData = GetModelFloor(terrainMapId, x, y, z, ReqLiquidType);
    if (vmapData.liquidInfo)
    {
        useGridLiquid = !vmapData.areaInfo || !IsInWMOInterior(vmapData.areaInfo->mogpFlags);
        TC_LOG_DEBUG("maps", "GetLiquidStatus(): vmap liquid level: {} ground: {} type: {}", vmapData.liquidInfo->level, vmapData.floorZ, vmapData.liquidInfo->type);
        // Check water level and ground level
        if (vmapData.liquidInfo->level > vmapData.floorZ && G3D::fuzzyGe(z, vmapData.floorZ - GROUND_HEIGHT_TOLERANCE))
        {
            // All ok in water -> store data
            if (data)
            {
                // hardcoded in client like this
                if (GetId() == 530 && vmapData.liquidInfo->type == 2)
                    vmapData.liquidInfo->type = 15;

                if (vmapData.liquidInfo->type && vmapData.liquidInfo->type < 21)
                {
                    if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(GetAreaId(phaseShift, mapId, x, y, z)))
                    {
                        uint32 overrideLiquid = area->LiquidTypeID[(vmapData.liquidInfo->type - 1) & 3];
                        if (!overrideLiquid && area->ParentAreaID)
                        {
                            area = sAreaTableStore.LookupEntry(area->ParentAreaID);
                            if (area)
                                overrideLiquid = area->LiquidTypeID[(vmapData.liquidInfo->type - 1) & 3];
                        }

                        if (sLiquidTypeStore.HasRecord(overrideLiquid))
                            vmapData.liquidInfo->type = overrideLiquid;
                    }
                }

                data->level = vmapData.liquidInfo->level;
                data->depth_level = vmapData.floorZ;

                data->entry = vmapData.liquidInfo->type;
                data->type_flags = map_liquidHeaderTypeFlags(DB2Manager::GetLiquidFlags(vmapData.liquidInfo->type));
            }

            float delta = vmapData.liquidInfo->level - z;

            // Get position delta
            uint32 status = LIQUID_MAP_ABOVE_WATER;
            if (delta > collisionHeight)            // Under water
                status = LIQUID_MAP_UNDER_WATER;
            else if (delta > 0.0f)                  // In water
                status = LIQUID_MAP_IN_WATER;
            else if (delta > -0.1f)                 // Walk on water
                status = LIQUID_MAP_WATER_WALK;

            if (status != LIQUID_MAP_ABOVE_WATER)
            {
                if (status != LIQUID_MAP_ABOVE_WATER)
                    if (std::fabs(vmapData.floorZ - z) <= GROUND_HEIGHT_TOLERANCE)
                        status |= LIQUID_MAP_OCEAN_FLOOR;

                return static_cast<ZLiquidStatus>(status);
            }

            result = LIQUID_MAP_ABOVE_WATER;
        }
    }

    if (useGridLiquid)
    {
        if (GridMap const* gmap = GetGrid(terrainMapId, x, y))
        {
            LiquidData map_data;
            ZLiquidStatus map_result = gmap->GetLiquidStatus(x, y, z, ReqLiquidType, &map_data, collisionHeight);
            // Not override LIQUID_MAP_ABOVE_WATER with LIQUID_MAP_NO_WATER:
            if (map_result != LIQUID_MAP_NO_WATER && (map_data.level > vmapData.floorZ))
            {
                if (data)
                {
                    // hardcoded in client like this
                    if (GetId() == 530 && map_data.entry == 2)
                        map_data.entry = 15;

                    *data = map_data;
                }
                return map_result;
            }
        }
    }
    return result;
}

bool TerrainInfo::GetAreaInfo(PhaseShift const& phaseShift, uint32 mapId, float x, float y, float z, uint32& mogpflags, int32& adtId, int32& rootId, int32& groupId, DynamicMapTree const* dynamicMapTree)
{
    float check_z = z;
    uint32 terrainMapId = PhasingHandler::GetTerrainMapId(phaseShift, mapId, this, x, y);
    VMAP::AreaAndLiquidData const vdata = GetModelFloor(terrainMapId, x, y, z, {});
    VMAP::AreaAndLiquidData ddata;

    bool hasVmapAreaInfo = vdata.areaInfo.has_value();
    bool hasDynamicAreaInfo = dynamicMapTree ? dynamicMapTree->getAreaAndLiquidData(x, y, z, phaseShift, {}, ddata) && ddata.areaInfo.has_value() : false;
    auto useVmap = [&] { check_z = vdata.floorZ; groupId = vdata.areaInfo->groupId; adtId = vdata.areaInfo->adtId; rootId = vdata.areaInfo->rootId; mogpflags = vdata.areaInfo->mogpFlags; };
    auto useDyn = [&] { check_z = ddata.floorZ; groupId = ddata.areaInfo->groupId; adtId = ddata.areaInfo->adtId; rootId = ddata.areaInfo->rootId; mogpflags = ddata.areaInfo->mogpFlags; };

    if (hasVmapAreaInfo)
    {
        if (hasDynamicAreaInfo && ddata.floorZ > vdata.floorZ)
            useDyn();
        else
            useVmap();
    }
    else if (hasDynamicAreaInfo)
    {
        useDyn();
    }

    if (hasVmapAreaInfo || hasDynamicAreaInfo)
    {
        // check if there's terrain between player height and object height
        if (GridMap* gmap = GetGrid(terrainMapId, x, y))
        {
            float mapHeight = gmap->getHeight(x, y);
            // z + 2.0f condition taken from GetHeight(), not sure if it's such a great choice...
            if (z + 2.0f > mapHeight && mapHeight > check_z)
                return false;
        }
        return true;
    }
    return false;
}

uint32 TerrainInfo::GetAreaId(PhaseShift const& phaseShift, uint32 mapId, float x, float y, float z, DynamicMapTree const* dynamicMapTree)
{
    uint32 mogpFlags;
    int32 adtId, rootId, groupId;
    float vmapZ = z;
    bool hasVmapArea = GetAreaInfo(phaseShift, mapId, x, y, vmapZ, mogpFlags, adtId, rootId, groupId, dynamicMapTree);

    uint32 gridAreaId = 0;
    float gridMapHeight = INVALID_HEIGHT;
    uint32 terrainMapId = PhasingHandler::GetTerrainMapId(phaseShift, mapId, this, x, y);
    if (GridMap* gmap = GetGrid(terrainMapId, x, y))
    {
        gridAreaId = gmap->getArea(x, y);
        gridMapHeight = gmap->getHeight(x, y);
    }

    // a terrain swap (child map) grid can store area 0 where this map's own grid has the area: read it from there
    if (!gridAreaId && terrainMapId != GetId())
        if (GridMap* parentGrid = GetGrid(GetId(), x, y))
            gridAreaId = parentGrid->getArea(x, y);

    uint32 areaId = 0;

    // floor is the height we are closer to (but only if above)
    if (hasVmapArea && G3D::fuzzyGe(z, vmapZ - GROUND_HEIGHT_TOLERANCE) && (G3D::fuzzyLt(z, gridMapHeight - GROUND_HEIGHT_TOLERANCE) || vmapZ > gridMapHeight))
    {
        // wmo found
        if (WMOAreaTableEntry const* wmoEntry = DB2Manager::GetWMOAreaTable(rootId, adtId, groupId, false))
            areaId = wmoEntry->AreaTableID;

        if (!areaId)
            areaId = gridAreaId;
    }
    else
        areaId = gridAreaId;

    if (!areaId)
        areaId = sMapStore.AssertEntry(GetId())->AreaTableID;

    return areaId;
}

uint32 TerrainInfo::GetZoneId(PhaseShift const& phaseShift, uint32 mapId, float x, float y, float z, DynamicMapTree const* dynamicMapTree)
{
    uint32 areaId = GetAreaId(phaseShift, mapId, x, y, z, dynamicMapTree);
    if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaId))
        if (area->ParentAreaID && area->GetFlags().HasFlag(AreaFlags::IsSubzone))
            return area->ParentAreaID;

    return areaId;
}

void TerrainInfo::GetZoneAndAreaId(PhaseShift const& phaseShift, uint32 mapId, uint32& zoneid, uint32& areaid, float x, float y, float z, DynamicMapTree const* dynamicMapTree)
{
    areaid = zoneid = GetAreaId(phaseShift, mapId, x, y, z, dynamicMapTree);
    if (AreaTableEntry const* area = sAreaTableStore.LookupEntry(areaid))
        if (area->ParentAreaID && area->GetFlags().HasFlag(AreaFlags::IsSubzone))
            zoneid = area->ParentAreaID;
}

float TerrainInfo::GetMinHeight(PhaseShift const& phaseShift, uint32 mapId, float x, float y)
{
    if (GridMap const* grid = GetGrid(PhasingHandler::GetTerrainMapId(phaseShift, mapId, this, x, y), x, y))
        return grid->getMinHeight(x, y);

    return -500.0f;
}

float TerrainInfo::GetGridHeight(PhaseShift const& phaseShift, uint32 mapId, float x, float y)
{
    if (GridMap* gmap = GetGrid(PhasingHandler::GetTerrainMapId(phaseShift, mapId, this, x, y), x, y))
        return gmap->getHeight(x, y);

    return VMAP_INVALID_HEIGHT_VALUE;
}

/// How far past the ground a model floor is still looked for, for rounding.
static constexpr float MODEL_FLOOR_MARGIN_YD = 0.1f;

float TerrainInfo::GetStaticHeight(PhaseShift const& phaseShift, uint32 mapId, float x, float y, float z, bool checkVMap /*= true*/, float maxSearchDist /*= DEFAULT_HEIGHT_SEARCH*/)
{
    // find raw .map surface under Z coordinates
    float mapHeight = VMAP_INVALID_HEIGHT_VALUE;
    uint32 terrainMapId = PhasingHandler::GetTerrainMapId(phaseShift, mapId, this, x, y);
    float gridHeight = GetGridHeight(phaseShift, mapId, x, y);
    if (G3D::fuzzyGe(z, gridHeight - GROUND_HEIGHT_TOLERANCE))
        mapHeight = gridHeight;

    float vmapHeight = VMAP_INVALID_HEIGHT_VALUE;
    if (checkVMap)
    {
        VMAP::VMapManager* vmgr = VMAP::VMapFactory::createOrGetVMapManager();
        if (vmgr->isHeightCalcEnabled())
        {
            // A model floor further under the point than the ground is from it loses to the ground below.
            if (mapHeight > INVALID_HEIGHT)
                maxSearchDist = std::min(maxSearchDist, std::fabs(z - mapHeight) + MODEL_FLOOR_MARGIN_YD);

            thread_local TerrainQueryMemo::Memo<float, 4> heights;
            bool kept = false;
            vmapHeight = heights.Get(terrainMapId, 0, { x, y, z, maxSearchDist }, kept, [&] { return vmgr->getHeight(terrainMapId, x, y, z, maxSearchDist); });
            BotPerf::CountShort<BotPerf::Id::StaticHeight>(kept);
        }
    }

    // mapHeight set for any above raw ground Z or <= INVALID_HEIGHT
    // vmapheight set for any under Z value or <= INVALID_HEIGHT
    if (vmapHeight > INVALID_HEIGHT)
    {
        if (mapHeight > INVALID_HEIGHT)
        {
            // we have mapheight and vmapheight and must select more appropriate

            // vmap height above map height
            // or if the distance of the vmap height is less the land height distance
            if (vmapHeight > mapHeight || std::fabs(mapHeight - z) > std::fabs(vmapHeight - z))
                return vmapHeight;

            return mapHeight;                           // better use .map surface height
        }

        return vmapHeight;                              // we have only vmapHeight (if have)
    }

    return mapHeight;                               // explicitly use map data
}

float TerrainInfo::GetWaterLevel(PhaseShift const& phaseShift, uint32 mapId, float x, float y)
{
    if (GridMap* gmap = GetGrid(PhasingHandler::GetTerrainMapId(phaseShift, mapId, this, x, y), x, y))
        return gmap->getLiquidLevel(x, y);

    return 0;
}

bool TerrainInfo::IsInWater(PhaseShift const& phaseShift, uint32 mapId, float x, float y, float pZ, LiquidData* data)
{
    LiquidData liquid_status;
    LiquidData* liquid_ptr = data ? data : &liquid_status;
    return (GetLiquidStatus(phaseShift, mapId, x, y, pZ, {}, liquid_ptr) & (LIQUID_MAP_IN_WATER | LIQUID_MAP_UNDER_WATER)) != 0;
}

bool TerrainInfo::IsUnderWater(PhaseShift const& phaseShift, uint32 mapId, float x, float y, float z)
{
    return (GetLiquidStatus(phaseShift, mapId, x, y, z, map_liquidHeaderTypeFlags::Water | map_liquidHeaderTypeFlags::Ocean) & LIQUID_MAP_UNDER_WATER) != 0;
}

float TerrainInfo::GetWaterOrGroundLevel(PhaseShift const& phaseShift, uint32 mapId, float x, float y, float z, float* ground /*= nullptr*/, bool /*swim = false*/, float collisionHeight /*= DEFAULT_COLLISION_HEIGHT*/, DynamicMapTree const* dynamicMapTree /*= nullptr*/)
{
    if (GetGrid(PhasingHandler::GetTerrainMapId(phaseShift, mapId, this, x, y), x, y))
    {
        // we need ground level (including grid height version) for proper return water level in point
        float ground_z = GetStaticHeight(phaseShift, mapId, x, y, z + Z_OFFSET_FIND_HEIGHT, true, 50.0f);
        if (dynamicMapTree)
            ground_z = std::max(ground_z, dynamicMapTree->getHeight(x, y, z + Z_OFFSET_FIND_HEIGHT, 50.0f, phaseShift));

        if (ground)
            *ground = ground_z;

        LiquidData liquid_status;

        ZLiquidStatus res = GetLiquidStatus(phaseShift, mapId, x, y, ground_z, {}, &liquid_status, collisionHeight);
        switch (res)
        {
            case LIQUID_MAP_ABOVE_WATER:
                return std::max<float>(liquid_status.level, ground_z);
            case LIQUID_MAP_NO_WATER:
                return ground_z;
            default:
                return liquid_status.level;
        }
    }

    return VMAP_INVALID_HEIGHT_VALUE;
}

TerrainMgr::TerrainMgr() = default;

TerrainMgr::~TerrainMgr() = default;

TerrainMgr& TerrainMgr::Instance()
{
    static TerrainMgr instance;
    return instance;
}

void TerrainMgr::InitializeParentMapData(std::unordered_map<uint32, std::vector<uint32>> const& mapData)
{
    _parentMapData = mapData;
}

std::shared_ptr<TerrainInfo> TerrainMgr::LoadTerrain(uint32 mapId)
{
    MapEntry const* entry = sMapStore.LookupEntry(mapId);
    if (!entry)
        return nullptr;

    while (entry->ParentMapID != -1 || entry->CosmeticParentMapID != -1)
    {
        uint32 parentMapId = entry->ParentMapID != -1 ? entry->ParentMapID : entry->CosmeticParentMapID;
        entry = sMapStore.LookupEntry(parentMapId);
        if (!entry)
            break;

        mapId = parentMapId;
    }

    auto itr = _terrainMaps.find(mapId);
    if (itr != _terrainMaps.end())
        if (std::shared_ptr<TerrainInfo> terrain = itr->second.lock())
            return terrain;

    std::shared_ptr<TerrainInfo> terrainInfo = LoadTerrainImpl(mapId);
    _terrainMaps[mapId] = terrainInfo;
    return terrainInfo;
}

void TerrainMgr::UnloadAll()
{
    TerrainReadAhead::Instance().Stop();
    _awaitedTerrains.clear();
    _terrainMaps.clear();
}

bool TerrainMgr::ReadAhead(uint32 mapId, float x, float y, float range)
{
    auto itr = _awaitedTerrains.find(mapId);
    if (itr == _awaitedTerrains.end())
    {
        std::shared_ptr<TerrainInfo> terrain = LoadTerrain(mapId);
        if (!terrain)
            return true;

        itr = _awaitedTerrains.try_emplace(mapId, std::move(terrain), TimeTracker(AwaitedTerrainTime)).first;
    }
    return itr->second.Terrain->ReadAhead(mapId, x, y, range, true);
}

void TerrainMgr::Update(uint32 diff)
{
    std::erase_if(_awaitedTerrains, [diff](auto& entry)
    {
        entry.second.Expiry.Update(diff);
        return entry.second.Expiry.Passed();
    });

    // global garbage collection, one grid per update: unloading a grid with its vmaps and navmesh takes milliseconds
    bool mayUnload = true;
    for (auto& [mapId, terrainRef] : _terrainMaps)
        if (std::shared_ptr<TerrainInfo> terrain = terrainRef.lock())
            if (terrain->CleanUpGrids(diff, mayUnload))
                mayUnload = false;
}

uint32 TerrainMgr::GetAreaId(PhaseShift const& phaseShift, uint32 mapid, float x, float y, float z)
{
    if (std::shared_ptr<TerrainInfo> t = LoadTerrain(mapid))
        return t->GetAreaId(phaseShift, mapid, x, y, z);
    return 0;
}

uint32 TerrainMgr::GetZoneId(PhaseShift const& phaseShift, uint32 mapid, float x, float y, float z)
{
    if (std::shared_ptr<TerrainInfo> t = LoadTerrain(mapid))
        return t->GetZoneId(phaseShift, mapid, x, y, z);
    return 0;
}

void TerrainMgr::GetZoneAndAreaId(PhaseShift const& phaseShift, uint32& zoneid, uint32& areaid, uint32 mapid, float x, float y, float z)
{
    if (std::shared_ptr<TerrainInfo> t = LoadTerrain(mapid))
        t->GetZoneAndAreaId(phaseShift, mapid, zoneid, areaid, x, y, z);
}

std::shared_ptr<TerrainInfo> TerrainMgr::LoadTerrainImpl(uint32 mapId)
{
    std::shared_ptr<TerrainInfo> rootTerrain(new TerrainInfo(mapId)); // intentionally not using make_shared, don't want control block allocated together, will be relying on weak_ptr

    rootTerrain->DiscoverGridMapFiles();

    for (uint32 childMapId : _parentMapData[mapId])
        rootTerrain->AddChildTerrain(LoadTerrainImpl(childMapId));

    return rootTerrain;
}

bool TerrainMgr::ExistMapAndVMap(uint32 mapid, float x, float y)
{
    GridCoord p = Trinity::ComputeGridCoord(x, y);

    int32 gx = (MAX_NUMBER_OF_GRIDS - 1) - p.x_coord;
    int32 gy = (MAX_NUMBER_OF_GRIDS - 1) - p.y_coord;

    return TerrainInfo::ExistMap(mapid, gx, gy) && TerrainInfo::ExistVMap(mapid, gx, gy);
}
