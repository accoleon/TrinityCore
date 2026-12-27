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

#ifndef _PATH_GENERATOR_H
#define _PATH_GENERATOR_H

#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "MMapDefines.h"
#include "MoveSplineInitArgs.h"
#include <G3D/Vector3.h>
#include <memory>
#include <unordered_set>
#include <string>
#include <vector>

class GameObject;
class Map;
class PhaseShift;
class WorldObject;

// The navmesh is shared by every instance of a map and holds no gameobjects, so a closed door cannot be a
// polygon flag (one instance's door state would close it in the others). This filter, owned by one PathGenerator, adds
// DOOR_CROSSING_COST to every step of the search that crosses a closed door of the mover's own map
// (Map::GetClosedDoorOnSegment: collision enabled, the mover's phase, instanceable maps), so the path goes around the door
// when the navmesh has a way around; a path with no way around still crosses it and is cut there (CutAtClosedDoor).
class PathDoorFilter : public dtQueryFilter
{
public:
    static constexpr float DOOR_CROSSING_COST = 10000.0f;

    float getCost(float const* pa, float const* pb,
        dtPolyRef const prevRef, dtMeshTile const* prevTile, dtPoly const* prevPoly,
        dtPolyRef const curRef, dtMeshTile const* curTile, dtPoly const* curPoly,
        dtPolyRef const nextRef, dtMeshTile const* nextTile, dtPoly const* nextPoly) const override;
    bool passFilter(dtPolyRef const ref, dtMeshTile const* tile, dtPoly const* poly) const override;

    // Whether a magma, slime or NAV_BOT_LIQUID_HAZARD polygon was asked about since ForgetLiquid, allowed or not: when none
    // was, the same search with those polygons allowed is the same search.
    bool LiquidMet() const { return _liquidMet; }
    void ForgetLiquid() { _liquidMet = false; }
    void NoteLiquid(bool met) { _liquidMet = _liquidMet || met; }

    // The map whose closed doors the search pays for (nullptr: none), and the mover's phase; clears the door met.
    void SetDoors(Map const* map, PhaseShift const* phaseShift) { _map = map; _phaseShift = phaseShift; _doorMet = nullptr; }
    // The last closed door a step of the search crossed (valid until the map changes it).
    GameObject const* GetDoorMet() const { return _doorMet; }
    // Whether the search pays for closed doors (SetDoors was given a map).
    bool HasDoors() const { return _map != nullptr; }
    // A search that may cross NAV_BOT_LIQUID_HAZARD polys (a bot starting on one, or an end with no other
    // poly) pays this multiple of their cost, so it crosses as little of the liquid as it can (1: no extra cost).
    void SetLiquidCost(float multiplier) { _liquidCost = multiplier; }
    float GetLiquidCost() const { return _liquidCost; }
    // Polygons the search pays AVOID_COST to cross (nullptr: none): a walk the caller refused there, so the search goes
    // round them when the navmesh has another way and still crosses them when it has none.
    static constexpr float AVOID_COST = 10000.0f;
    void SetAvoid(std::vector<uint64> const* polys) { _avoid = polys; }

private:
    Map const* _map = nullptr;
    PhaseShift const* _phaseShift = nullptr;
    mutable GameObject const* _doorMet = nullptr;
    float _liquidCost = 1.0f;
    mutable bool _liquidMet = false;
    std::vector<uint64> const* _avoid = nullptr;
};

// number_of_points * interval = max_path_len: 74 points * SMOOTH_PATH_STEP_SIZE (4y) = 296y, which
// is way more than the actual evade range.
// DO NOT RAISE THIS. A pair of 256 for distant flight masters freezes the world thread past the
// 60 s FreezeDetector: the travel-graph snapshot build runs a per-node Detour path probe and a
// 256-poly probe costs ~3.5x the A*. A long path belongs behind a
// net-progress gate (accept PATHFIND_INCOMPLETE when the truncated end is meaningfully closer and
// re-path from there), not behind a bigger global cap.
#define MAX_PATH_LENGTH         74
#define MAX_POINT_PATH_LENGTH   74

#define SMOOTH_PATH_STEP_SIZE   4.0f
#define SMOOTH_PATH_SLOP        0.3f

#define VERTEX_SIZE       3
#define INVALID_POLYREF   0

enum PathType
{
    PATHFIND_BLANK             = 0x00,   // path not built yet
    PATHFIND_NORMAL            = 0x01,   // normal path
    PATHFIND_SHORTCUT          = 0x02,   // travel through obstacles, terrain, air, etc (old behavior)
    PATHFIND_INCOMPLETE        = 0x04,   // we have partial path to follow - getting closer to target
    PATHFIND_NOPATH            = 0x08,   // no valid path at all or error in generating one
    PATHFIND_NOT_USING_PATH    = 0x10,   // used when we are either flying/swiming or on map w/o mmaps
    PATHFIND_SHORT             = 0x20,   // path is longer or equal to its limited path length
    PATHFIND_FARFROMPOLY_START = 0x40,   // start position is far from the mmap poligon
    PATHFIND_FARFROMPOLY_END   = 0x80,   // end positions is far from the mmap poligon
    PATHFIND_FARFROMPOLY       = PATHFIND_FARFROMPOLY_START | PATHFIND_FARFROMPOLY_END, // start or end positions are far from the mmap poligon
};

class Player;
class Unit;
namespace BotDoorRows { struct PreparedCut; }

/**
 * The Travel.door.cut row of a bot's path a closed door cut, held until it is known whether a spline was launched
 * along the path. PathGenerator::CutAtClosedDoor sets it (the row's fields are read then); MoveSplineInit::Launch (NoteLaunch)
 * writes it `launched` 1 when the launched spline ends at the cut point (within 1 yd); a row nobody launched is written
 * `launched` 0 (a probe) when the next CalculatePath starts or its holder is destroyed. A holder that outlives the generator
 * (PathGenerator::TakeDoorCutRow) keeps the row for a path copied and launched later. Pending rows are in one list under a
 * mutex: a movement generator's path keeps its row between map updates, which run on any MapUpdater thread.
 */
class TC_GAME_API PendingDoorCut
{
    public:
        PendingDoorCut();
        PendingDoorCut(PendingDoorCut&& other) noexcept;
        PendingDoorCut& operator=(PendingDoorCut&& other) noexcept;
        PendingDoorCut(PendingDoorCut const&) = delete;
        PendingDoorCut& operator=(PendingDoorCut const&) = delete;
        ~PendingDoorCut();

        bool IsPending() const { return _unit != nullptr; }
        void Set(Player const* bot, uint64 doorSpawnId, uint32 doorEntry, G3D::Vector3 const& point, uint32 pathType, G3D::Vector3 const& end);
        /// Writes the row (when pending) with `launched` \a launched and clears it.
        void Write(bool launched);
        /// A spline of \a unit ending at \a end was launched: writes `launched` 1 every pending row of the unit whose cut point is within 1 yd of it.
        static void NoteLaunch(Unit const* unit, G3D::Vector3 const& end);

    private:
        Unit const* _unit = nullptr;    // the bot, compared only (never read: the row's fields were read at Set)
        G3D::Vector3 _point;
        std::unique_ptr<BotDoorRows::PreparedCut> _row;
};

class TC_GAME_API PathGenerator
{
    public:
        explicit PathGenerator(WorldObject const* owner);
        ~PathGenerator();

        PathGenerator(PathGenerator const& right) = delete;
        PathGenerator(PathGenerator&& right) = delete;
        PathGenerator& operator=(PathGenerator const& right) = delete;
        PathGenerator& operator=(PathGenerator&& right) = delete;

        // Calculate the path from owner to given destination
        // return: true if new path was calculated, false otherwise (no change needed)
        bool CalculatePath(float srcX, float srcY, float srcZ, float destX, float destY, float destZ, bool forceDest = false);
        bool CalculatePath(float destX, float destY, float destZ, bool forceDest = false);
        bool IsInvalidDestinationZ(WorldObject const* target) const;

        // option setters - use optional
        void SetUseStraightPath(bool useStraightPath) { _useStraightPath = useStraightPath; }
        void SetPathLengthLimit(float distance) { _pointPathLimit = std::min<uint32>(uint32(distance/SMOOTH_PATH_STEP_SIZE), MAX_POINT_PATH_LENGTH); }
        void SetUseRaycast(bool useRaycast) { _useRaycast = useRaycast; }

        // result getters
        G3D::Vector3 const& GetStartPosition() const { return _startPosition; }
        G3D::Vector3 const& GetEndPosition() const { return _endPosition; }
        G3D::Vector3 const& GetActualEndPosition() const { return _actualEndPosition; }

        Movement::PointsArray const& GetPath() const { return _pathPoints; }
        float GetPathLength() const;

        PathType GetPathType() const { return _type; }
        // The polygon corridor's length: MAX_PATH_LENGTH when Detour cut a longer corridor to its first polygons.
        uint32 GetPolyLength() const { return _polyLength; }
        // Which check made the last CalculatePath a shortcut (PATHFIND_NOT_USING_PATH):
        // "none", "no_navmesh", "ignore_pathfinding", "start_tile" or "dest_tile".
        char const* GetShortcutCause() const { return _shortcutCause; }

        // The last BuildPolyPath's start/end polygons (tile x,y and poly index, distance from the point to the
        // nearest poly), the corridor (polygon count, last polygon) and the point path (point count, where it
        // failed, its last point's distance to the end). A bot's Travel.steer.blocked carries it for a NOPATH try.
        std::string DescribePolyDiag() const;

        // The corridor from start to end on a private dtNavMeshQuery with maxNodes search nodes and
        // up to maxPolys polygons, with this generator's filter (call CalculatePath first): the Detour status bits
        // (partial, out_of_nodes, buffer_too_small), whether the corridor ends on the end's polygon, its straight-path
        // length and up to `corners` of its corners. Answers whether two points are connected past MAX_PATH_LENGTH and
        // the production query's 1024-node pool.
        std::string DescribeLongPath(G3D::Vector3 const& start, G3D::Vector3 const& end, uint32 maxNodes, uint32 maxPolys, uint32 corners) const;
        // DescribeLongPath / SearchLongPath with every polygon flag allowed (no NAV_* filter).
        void SetProbeAnyFlags(bool any) { _probeAnyFlags = any; }

        // DescribeLongPath's search as a result. Fail names why no search ran (no_navmesh, query_init_failed,
        // no_poly: no polygon near the start or the end). Searched is the node pool's count; a search that ran without
        // OutOfNodes (and without BufferTooSmall) and did not reach the end's polygon searched the start's whole navmesh
        // island, so the end lies off it. \a describe, when given, receives DescribeLongPath's text.
        struct LongPathResult
        {
            char const* Fail = nullptr;
            bool Ran = false;
            bool Ok = false;
            bool Partial = false;
            bool OutOfNodes = false;
            bool BufferTooSmall = false;
            bool Reached = false;
            int Searched = 0;
            int Polys = 0;
            // The visited polygons' tile-border edges (DT_EXT_LINK) that have no link and whose neighbouring tile is not
            // in the navmesh (its grid is not loaded): the search stopped there because the tile is absent, not because
            // the mesh ends. A neighbour tile that is loaded (a real cliff at the seam) does not count.
            uint32 UnloadedEdges = 0;
            struct UnloadedTile
            {
                int TileX = 0;
                int TileY = 0;
                float X = 0.0f;              // the tile's centre in world coordinates (Map::LoadGrid's x, y)
                float Y = 0.0f;
                uint32 Edges = 0;
            };
            std::vector<UnloadedTile> UnloadedTiles;   // distinct neighbour tiles, up to MAX_UNLOADED_TILES
            static constexpr std::size_t MAX_UNLOADED_TILES = 16;
            // The end lies off the start's island: the search ran to completion, never reached the end's polygon, and
            // no unloaded tile bounds the searched area.
            bool OffIsland() const { return Ran && Ok && !Reached && !OutOfNodes && !BufferTooSmall && !UnloadedEdges; }
        };
        // \a path, when given, receives the corridor's straight path (world coordinates, from the start's closest
        // point on its polygon to the end's, or to the last polygon's point nearest the end when the search did not reach it);
        // left empty when no corridor was found.
        // \a avoid, when given, are polygons the search pays PathDoorFilter::AVOID_COST to cross (PathDoorFilter::SetAvoid).
        LongPathResult SearchLongPath(G3D::Vector3 const& start, G3D::Vector3 const& end, uint32 maxNodes, uint32 maxPolys,
            std::string* describe = nullptr, uint32 corners = 0, Movement::PointsArray* path = nullptr,
            std::vector<uint64> const* avoid = nullptr) const;

        // The navmesh island of a point. Flood visits the polygons reachable from the point's nearest polygon
        // (this generator's filter, off-mesh links followed) up to \a maxPolys. Complete is the SearchLongPath
        // OffIsland completeness: the flood ended inside the budget and no visited polygon borders an unloaded tile.
        // An incomplete island is unknown, never a restriction. PolyOf is the polygon a point maps to (0 = none).
        struct IslandFlood
        {
            bool Ran = false;
            bool Complete = false;
            uint64 Start = 0;
            uint32 UnloadedEdges = 0;
            std::unordered_set<uint64> Polys;
        };
        IslandFlood FloodIsland(G3D::Vector3 const& start, uint32 maxPolys) const;
        uint64 PolyOf(G3D::Vector3 const& point) const;

        // False when CalculatePath from the owner's place to the destination cannot answer a complete path of at most \a maxYd: the end
        // is off the navmesh, or no polygons that such a path could touch join the start to it (PathSearchRules::ReachesWithin). True when
        // it may (the path has to be searched). Asked of a player's generator before its first path; it costs a few dozen polygons
        // where the search for an end behind a wall costs the whole node pool several times.
        bool MayReachWithin(float destX, float destY, float destZ, float maxYd);
        // The same question for many ends round one start: the polygons joined to the owner's place within \a maxYd, collected once, and
        // whether an end lies off them, so that MayReachWithin answers false for it with any limit of at most \a maxYd. MayBeJoined answers
        // true for every end when the polygons are not known.
        struct JoinedGround
        {
            bool Known = false;
            std::unordered_set<dtPolyRef> Polys;
        };
        JoinedGround JoinedGroundWithin(float maxYd);
        bool MayBeJoined(JoinedGround const& ground, float destX, float destY, float destZ);
        // Whether \a end lies on a small part of the navmesh (SMALL_PART_POLYS) that nothing joins to \a start: no search, however wide,
        // reaches it.
        bool EndIsCutOff(G3D::Vector3 const& start, G3D::Vector3 const& end) const;
        // LongPathResult::OffIsland's test of the start's side alone: its whole island has at most \a maxPolys polygons and borders no
        // unloaded tile. Ends at the first unloaded tile.
        bool OnClosedIsland(G3D::Vector3 const& start, uint32 maxPolys) const;

        // shortens the path until the destination is the specified distance from the target point
        void ShortenPathUntilDist(G3D::Vector3 const& target, float dist);

        // The closed door (Map::GetClosedDoorOnSegment) the last CalculatePath cut its path before. The navmesh
        // holds no gameobjects, so a path to a point behind a closed door runs through it; every CalculatePath result
        // (a navmesh path, a shortcut, a straight line) ends DOOR_CUT_MARGIN short of the first closed door it crosses, as
        // PATHFIND_INCOMPLETE, or PATHFIND_NOPATH when nothing of it is left. Cut is false when no door cut it.
        struct DoorCut
        {
            bool Cut = false;
            uint64 DoorSpawnId = 0;
            uint32 DoorEntry = 0;
            G3D::Vector3 Hit;       // where the path met the door
            G3D::Vector3 Point;     // the path's new end
        };
        DoorCut const& GetDoorCut() const { return _doorCut; }
        // The bot's pending Travel.door.cut row of the last CalculatePath (see PendingDoorCut). A caller that copies
        // the path and launches it after this generator is gone takes it and keeps it until the launch.
        PendingDoorCut TakeDoorCutRow() { return std::move(_pendingCut); }
        // The closed door the last CalculatePath's search met and routed around (its path does not cross it);
        // DoorSpawnId 0 when none.
        struct DoorAround
        {
            uint64 DoorSpawnId = 0;
            uint32 DoorEntry = 0;
        };
        DoorAround const& GetDoorAround() const { return _doorAround; }
        // The same cut on any points (a bot's raw spline, a straight move): None when no closed door is crossed, Cut when
        // \a points now end before it, Nothing when nothing of them is left (\a points is then the start twice).
        enum class DoorCutResult : uint8 { None, Cut, Nothing };
        static DoorCutResult CutPointsAtClosedDoor(WorldObject const* mover, Movement::PointsArray& points, DoorCut& doorCut);
        static constexpr float DOOR_CUT_MARGIN = 1.0f;     // how far before the door the cut path ends (plus the mover's bounding radius)
        static constexpr float DOOR_CUT_MIN_PATH = 0.5f;   // a cut path shorter than this is no path

        // A ground unit's height search started under the surface it stands on. UpdateAllowedPositionZ searches down
        // from z + Z_OFFSET_FIND_HEIGHT (0.5 yd); a navmesh point (and a unit walking on one) can sit 0.5-1.8 yd under the model
        // surface (the Den of Nalorakk walkway, z -23..-42), so the search starts under it, finds no model and returns the
        // terrain grid 30-40 yd below. When \a z (the search's answer) is more than SURFACE_MISS_DROP_YD under \a refZ, the
        // search runs again from SURFACE_RESEARCH_UP_YD above \a refZ; a floor it finds no lower than SURFACE_MISS_DROP_YD under
        // \a refZ replaces \a z. A unit that can fly, flies, is in water or on a transport is left alone. True when \a z changed.
        static bool RecoverGroundSurface(WorldObject const* source, float x, float y, float refZ, float& z);
        static constexpr float SURFACE_MISS_DROP_YD = 3.0f;
        static constexpr float SURFACE_RESEARCH_UP_YD = 2.0f;   // plus GetMapHeight's own Z_OFFSET_FIND_HEIGHT: 2.5 yd above refZ
        // NormalizePath keeps a navmesh point's own z when the ground search lands more than this under it and no surface
        // was recovered near it: the navmesh was built on geometry there that the height search does not see.
        static constexpr float NAVMESH_KEEP_DROP_YD = 8.0f;
        // A navmesh point on a liquid's surface (the mmaps generator lays walkable polygons on it) with a gameobject floor
        // at most DECK_SEARCH_UP_YD above it and no lower than the liquid's level (a causeway or bridge spawned over the
        // liquid; the navmesh is built without gameobjects) is put on that floor. True when \a z changed.
        static bool RaiseOntoGameObjectDeck(WorldObject const* source, float x, float y, float navZ, float& z);
        static constexpr float DECK_SEARCH_UP_YD = 2.5f;
        static constexpr float DECK_SEARCH_DOWN_YD = 3.0f;

    private:

        dtPolyRef _pathPolyRefs[MAX_PATH_LENGTH];   // array of detour polygon references
        uint32 _polyLength;                         // number of polygons in the path

        Movement::PointsArray _pathPoints;  // our actual (x,y,z) path to the target
        PathType _type;                     // tells what kind of path this is
        char const* _shortcutCause = "none"; // first check that failed in CalculatePath
        DoorCut _doorCut;                   // the closed door the last CalculatePath cut the path before
        PendingDoorCut _pendingCut;         // a bot's row for that cut, written when a spline is launched or as a probe
        bool _probeAnyFlags = false;
        DoorAround _doorAround;             // the closed door the last CalculatePath's search went around
        // Ends the path before the first closed door it crosses (see GetDoorCut).
        void CutAtClosedDoor();
        void SetPendingDoorCutRow();
        // The closed door the plain search's path (no door cost) crosses for the last CalculatePath, nullptr when none.
        GameObject const* PlainPathDoor() const;
        // A door-cost findPath that met a closed door and returned a partial corridor (DT_PARTIAL_RESULT: out of
        // nodes, its last polygon is the visited one nearest the end, which can lie before the door) is searched again with
        // the plain filter (no door cost); the plain corridor replaces \a polys / \a polyCount / \a status when it reaches
        // \a endPoly, so CutAtClosedDoor cuts it at the door. Returns whether it replaced them. Sets _plainSearched.
        bool PlainResearch(dtPolyRef startPoly, dtPolyRef endPoly, float const* startPoint, float const* endPoint, dtPolyRef* polys,
            uint32& polyCount, uint32 maxPolys, dtStatus& status);
        // Whether the door-cost corridor of this findPath result needs the plain re-search (PlainResearch).
        bool NeedsPlainResearch(dtStatus status, uint32 polyCount) const;
        bool _corridorReused = false;       // the last BuildPolyPath kept part of the previous corridor (both ends were on it)
        bool _builtFromNothing = false;     // the last BuildPolyPath started without an older corridor
        bool _plainSearched = false;        // the last BuildPolyPath ran the plain re-search (PlainPathDoor is not run again)
        GameObject const* _plainDoor = nullptr; // the closed door the re-search's corridor crosses when it did not reach (PlainPathDoor's answer)
        // The first closed door on the straight path along \a polys, nullptr when none.
        GameObject const* CorridorDoor(float const* startPoint, float const* endPoint, dtPolyRef const* polys, int polyCount) const;
        // Whether a door row may be written about this generator's path: a bot's own, or a creature's whose victim is a bot.
        bool WritesDoorRows() const;

        struct PolyDiag
        {
            dtPolyRef StartPoly = 0, EndPoly = 0, LastPoly = 0;
            float StartDist = -1.0f, EndDist = -1.0f, LastToEnd = -1.0f;
            uint32 PolyLength = 0, Points = 0, SmoothPolysLeft = 0;
            G3D::Vector3 P1, PMid, PLast;
            char const* Stage = "none";
        } _diag;
        uint32 _navMapId = 0;   // the terrain map whose navmesh this generator queries (a terrain swap's, when phased)
        std::string PolyRefLabel(dtPolyRef ref) const;
        // findStraightPath over the current corridor, when FindSmoothPath stalled on it; false when it does not fit.
        bool StraightPathAlongCorridor(float const* startPoint, float const* endPoint, float* pathPoints, uint32& pointCount) const;
        // Adds the corridor floor's points to a corner path where it leaves the corner-to-corner line (a stair).
        void AddCorridorHeightPoints(float* pathPoints, uint32& pointCount) const;

        bool _useStraightPath;  // type of path will be generated
        bool _forceDestination; // when set, we will always arrive at given point
        uint32 _pointPathLimit; // limit point path size; min(this, MAX_POINT_PATH_LENGTH)
        bool _useRaycast;       // use raycast if true for a straight line path

        G3D::Vector3 _startPosition;        // {x, y, z} of current location
        G3D::Vector3 _endPosition;          // {x, y, z} of the destination
        G3D::Vector3 _actualEndPosition;    // {x, y, z} of the closest possible point to given destination

        WorldObject const* const _source;       // the object that is moving
        dtNavMesh const* _navMesh;              // the nav mesh
        dtNavMeshQuery const* _navMeshQuery;    // the nav mesh query used to find the path

        PathDoorFilter _filter;  // use single filter for all movements, update it when needed

        void SetStartPosition(G3D::Vector3 const& point) { _startPosition = point; }
        void SetEndPosition(G3D::Vector3 const& point) { _actualEndPosition = point; _endPosition = point; }
        void SetActualEndPosition(G3D::Vector3 const& point) { _actualEndPosition = point; }
        void NormalizePath(bool navmeshPoints = true);

        void Clear()
        {
            _polyLength = 0;
            _pathPoints.clear();
        }

        bool InRange(G3D::Vector3 const& p1, G3D::Vector3 const& p2, float r, float h) const;
        float Dist3DSqr(G3D::Vector3 const& p1, G3D::Vector3 const& p2) const;
        bool InRangeYZX(float const* v1, float const* v2, float r, float h) const;

        dtPolyRef GetPathPolyByPosition(dtPolyRef const* polyPath, uint32 polyPathSize, float const* Point, float* Distance = nullptr) const;
        dtPolyRef GetPolyByLocation(float const* Point, float* Distance) const;
        bool HaveTile(G3D::Vector3 const& p) const;

        void BuildPolyPath(G3D::Vector3 const& startPos, G3D::Vector3 const& endPos);
        // Whether the built point path has a segment through a closed door of the mover's map.
        bool PathCrossesClosedDoor() const;
        void BuildPointPath(float const* startPoint, float const* endPoint);
        void BuildShortcut();

        // Net-progress gate for a point path that ran to its budget: true when the last point it
        // produced is closer to the destination than the start is, i.e. the truncated walk is a
        // usable partial one rather than the loop FindSmoothPath's own cap comment warns about.
        bool TruncatedPathClosesDistance(float const* pathPoints, uint32 pointCount, float const* startPoint, float const* endPoint) const;

        // Drop near-coincident consecutive path points (< 0.1y) before they reach a MoveSplineInit.
        // A sub-0.1y segment makes MoveSplineInitArgs::_checkPathLengths() reject the ENTIRE
        // spline (the unit never moves), so the complete path and the INCOMPLETE (partial
        // corridor) one are deduped alike -- BuildPolyPath sets the INCOMPLETE flag before it
        // calls BuildPointPath, so there is only one place to do it.
        void RemoveNearCoincidentPathPoints();

        NavTerrainFlag GetNavTerrain(float x, float y, float z) const;
        bool StartsOnLiquidHazardPoly() const;   // the bot's start poly carries NAV_BOT_LIQUID_HAZARD
        // A bot's path point lies on a magma/slime or NAV_BOT_LIQUID_HAZARD poly nearer than \a allowedDist (the point's
        // nearest poly under the bot's own filter).
        bool OnLiquidPoly(float const* point, float allowedDist) const;
        // A bot's path point (recast order) stands on a gameobject floor over a liquid's surface, with no map floor under it.
        bool OnGameObjectDeckOverLiquid(float const* point) const;
        void RetryAcrossLiquid(G3D::Vector3 const& start, G3D::Vector3 const& dest);
        void CreateFilter();
        void UpdateFilter();

        // smooth path aux functions
        uint32 FixupCorridor(dtPolyRef* path, uint32 npath, uint32 maxPath, dtPolyRef const* visited, uint32 nvisited);
        bool GetSteerTarget(float const* startPos, float const* endPos, float minTargetDist, dtPolyRef const* path, uint32 pathSize, float* steerPos,
                            unsigned char& steerPosFlag, dtPolyRef& steerPosRef);
        dtStatus FindSmoothPath(float const* startPos, float const* endPos,
                              dtPolyRef const* polyPath, uint32 polyPathSize,
                              float* smoothPath, int* smoothPathSize, uint32 maxSmoothPathSize);

        void AddFarFromPolyFlags(bool startFarFromPoly, bool endFarFromPoly);
};

#endif
