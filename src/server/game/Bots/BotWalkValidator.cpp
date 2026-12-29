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

#include "BotWalkValidator.h"
#include "BotConfig.h"
#include "BotPerf.h"
#include "BotSteer.h"
#include "DB2Stores.h"
#include "StringFormat.h"
#include "GameObjectModel.h"
#include "GridDefines.h"
#include "Map.h"
#include "ModelIgnoreFlags.h"
#include "PathSearchRules.h"
#include "PhaseShift.h"
#include "PhasingHandler.h"
#include "VMapFactory.h"
#include "VMapManager.h"
#include "Unit.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <mutex>
#include <vector>

/*
 * Fidelity versus the 3.3.5a client (what this approximation misses, by design):
 *  - the client sweeps a square prism of half-width r on an inverted-pyramid foot (Movement.cpp
 *    BuildCollisionVolume); here the walker is a point and the rays are segments, so a gap narrower than the
 *    bot, a corner the prism would clip and an edge the foot would rest on are not seen;
 *  - the client's slope test reads the facet normal it stands on (IsTooSteepForUnit); here the slope is
 *    estimated from height deltas over SLOPE_WINDOW_YD, so a short steep facet under a step-up is not seen;
 *  - the server's vmaps carry only the M2 doodads the extractor kept collision for, and a GO only through the
 *    dynamic tree (and only when CONFIG_CHECK_GOBJECT_LOS is on): what the client collides with and the server
 *    has no model of is not seen;
 *  - a closed door a player opens by using it (GameObjectModelOwnerBase::IsDoorPlayerOpens) is read as open: the client
 *    walks it after one click, and the server moves a bot through it (no GO collision on player movement);
 *  - the client simulates per frame (dt <= 250 ms, a step of speed*dt); here the step is FINE_STEP_YD, or
 *    COARSE_STEP_YD on plain ADT terrain with clear rays.
 */
namespace
{
    // Movement.cpp GetStepUpHeight ~506 / SetCollisionBox ~1650: a player's step-up is 1.0 x scale/refScale.
    constexpr float STEP_UP_YD = 1.0f;
    // tan 50 deg: Movement.cpp IsTooSteepForUnit ~2043 refuses a facet whose normal z <= cos 50 = 0.64278764
    // (also the 1.1917536 step-up reach factor at Movement.cpp ~3170).
    constexpr float TAN_MAX_SLOPE = 1.1917536f;
    // Movement.cpp TraceSurface ~3896: the step-down probe after a horizontal move of d is d * 1.849399.
    constexpr float STEP_DOWN_FACTOR = 1.849399f;
    // The sampling step: a fine step anywhere vmap geometry is involved, a coarse one on plain ADT terrain.
    constexpr float FINE_STEP_YD = 0.5f;
    constexpr float COARSE_STEP_YD = 2.0f;
    // MovementShared.cpp ~1764: a jump starts falling at -7.9555473 yd/s under gravity 19.291105 (~35): its apex
    // is v^2 / 2g = 1.64 yd. An obstacle the knee ray meets whose top a ray at this height clears (a fence, a
    // beam, a low wall) is one a player jumps; a bot's spline crosses it the same way. Higher is a wall.
    constexpr float JUMP_CLEAR_YD = 7.9555473f * 7.9555473f / (2.0f * 19.291105f);
    // Knee-height ray: below it a riser is a step-up (STEP_UP_YD reach), above it geometry is a wall.
    constexpr float KNEE_YD = 0.5f;
    // The head ray runs this far under the collision height (Unit::GetCollisionHeight, client SetCollisionBox).
    constexpr float HEAD_CLEARANCE_YD = 0.15f;
    // The baseline the 50-degree slope is estimated over (one step-up of slack on top).
    constexpr float SLOPE_WINDOW_YD = 4.0f;
    // A fall (consecutive steps each dropping more than STEP_DOWN_FACTOR x the step) up to this depth is a ledge
    // a player walks off without harm, and the navmesh links (its walkableClimb is 1.6 yd); deeper is refused.
    constexpr float FALL_TOLERATED_YD = 2.0f;
    // The spline line may lie this far under / over the walked ground (navmesh detail error, a line between two
    // path corners over a bump) before the leg counts as buried / on another floor.
    constexpr float Z_TOL_BELOW_YD = 2.5f;
    constexpr float Z_TOL_ABOVE_YD = 3.5f;
    // GetHeight search depth under a probe: a fall deeper than this is NoGround.
    constexpr float GROUND_SEARCH_YD = 60.0f;
    // A step whose ground matches the ADT height this closely and whose rays are clear is plain terrain.
    constexpr float PLAIN_TERRAIN_EPS_YD = 0.05f;
    // A GameObject the rays meet this close to the leg's end is the leg's own goal (a quest object, a door the bot
    // opens): the client would stop against it in reach of it, so the walk ends there instead of refusing the leg.
    constexpr float GO_AT_END_YD = 5.0f;
    // The probe's start over the walker where the line descends (the current floor, never a surface above it).
    constexpr float DESCEND_PROBE_YD = 0.5f;
    // A failing step whose walker is this deep in liquid is swimming (the line must also run within Z_TOL_ABOVE_YD of
    // the liquid's surface): the rest of the leg is not judged.
    constexpr float SWIM_DEPTH_YD = 1.0f;
    // A refused sample is judged again SLIDE_STEP_YD, then SLIDE_MAX_YD to either side of the line: the client slides
    // along an edge the body meets at a glancing angle. An edge the line clips by more than SLIDE_MAX_YD is an obstacle
    // the line runs through, not past.
    constexpr float SLIDE_STEP_YD = 0.5f;
    constexpr float SLIDE_MAX_YD = 1.0f;

    // The exact cost samples behind ReadStats (capped; a reset starts a new window).
    constexpr size_t STATS_CAP = 500000;
    std::mutex StatsLock;
    std::vector<uint32> StatsNs;            // per judged leg, ns (saturates at 4.29 s)
    uint64 StatsLegs = 0, StatsRejected = 0, StatsSteps = 0, StatsProbes = 0, StatsRays = 0;
    double StatsTotalNs = 0.0;
    uint64 StatsByReason[9] = {};
    std::chrono::steady_clock::time_point StatsSince = std::chrono::steady_clock::now();

    struct Sample
    {
        float S;    // horizontal distance walked
        float Z;    // ground z there
    };

    // The head ray's height: the collision height less HEAD_CLEARANCE_YD, never under the unmounted rider's own (a mount
    // whose MountHeight is 0 halves Unit::GetCollisionHeight, and the core removes the mount where the rider is indoors).
    float HeadRayHeight(Unit const* unit)
    {
        float collision = unit->GetCollisionHeight();
        if (unit->IsMounted())
        {
            if (CreatureDisplayInfoEntry const* displayInfo = sCreatureDisplayInfoStore.LookupEntry(unit->GetNativeDisplayId()))
                if (CreatureModelDataEntry const* modelData = sCreatureModelDataStore.LookupEntry(displayInfo->ModelID))
                {
                    float const native = unit->GetObjectScale() * modelData->CollisionHeight * modelData->ModelScale * displayInfo->CreatureModelScale;
                    collision = std::max(collision, native == 0.0f ? DEFAULT_COLLISION_HEIGHT : native);
                }
        }
        return collision - HEAD_CLEARANCE_YD;
    }
}

char const* BotWalkValidator::ReasonName(Reason reason)
{
    switch (reason)
    {
        case Reason::Ok:          return "ok";
        case Reason::StepUp:      return "step_up";
        case Reason::TooSteep:    return "too_steep";
        case Reason::Fall:        return "fall";
        case Reason::NoGround:    return "no_ground";
        case Reason::BelowGround: return "below_ground";
        case Reason::AboveGround: return "above_ground";
        case Reason::KneeHit:     return "knee_hit";
        case Reason::HeadHit:     return "head_hit";
    }
    return "unknown";
}

BotWalkValidator::Mode BotWalkValidator::CurrentMode()
{
    int32 const v = sBotConfig->Travel.Executor.WalkValidator;
    if (v <= 0)
        return Mode::Off;
    return v == 1 ? Mode::Log : Mode::Enforce;
}

BotWalkValidator::Stats BotWalkValidator::ReadStats(bool reset)
{
    Stats out;
    std::vector<uint32> ns;
    {
        std::lock_guard<std::mutex> lock(StatsLock);
        ns = StatsNs;
        out.Legs = StatsLegs;
        out.Rejected = StatsRejected;
        out.Steps = StatsSteps;
        out.Probes = StatsProbes;
        out.Rays = StatsRays;
        out.TotalUs = StatsTotalNs / 1000.0;
        std::copy(std::begin(StatsByReason), std::end(StatsByReason), std::begin(out.ByReason));
        out.WindowMs = uint64(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - StatsSince).count());
        if (reset)
        {
            StatsNs.clear();
            StatsLegs = StatsRejected = StatsSteps = StatsProbes = StatsRays = 0;
            StatsTotalNs = 0.0;
            std::fill(std::begin(StatsByReason), std::end(StatsByReason), 0);
            StatsSince = std::chrono::steady_clock::now();
        }
    }
    if (!ns.empty())
    {
        std::sort(ns.begin(), ns.end());
        auto pct = [&](double p) { size_t k = size_t(std::ceil(p * double(ns.size()))); k = k ? k - 1 : 0; return ns[std::min(k, ns.size() - 1)] / 1000.0; };
        out.P50Us = pct(0.50);
        out.P90Us = pct(0.90);
        out.P99Us = pct(0.99);
        out.MaxUs = ns.back() / 1000.0;
        out.MeanUs = out.TotalUs / double(out.Legs ? out.Legs : 1);
    }
    return out;
}

bool BotWalkValidator::AppliesTo(Unit const* unit)
{
    if (!unit || !unit->IsInWorld())
        return false;
    if (unit->GetTransport() || unit->GetVehicle() || unit->GetVehicleKit())
        return false;
    if (unit->IsFlying() || unit->IsInWater() || OnSwimmableSurface(unit))
        return false;
    return true;
}

bool BotWalkValidator::OnSwimmableSurface(Unit const* unit)
{
    if (!unit || !unit->IsInWorld() || !unit->GetMap() || unit->IsFlying() || unit->IsInWater()
        || unit->HasUnitMovementFlag(MOVEMENTFLAG_WATERWALKING | MOVEMENTFLAG_HOVER))
        return false;
    LiquidData liquid;
    ZLiquidStatus const status = unit->GetMap()->GetLiquidStatus(unit->GetPhaseShift(), unit->GetPositionX(), unit->GetPositionY(),
        unit->GetPositionZ(), {}, &liquid, unit->GetCollisionHeight());
    // WATER_WALK covers z within 0.1 yd above the level; a knockback or a landing settles a little higher (ABOVE_WATER),
    // still within SURFACE_BAND_YD, the band BotSteer's fall to the surface leaves alone.
    constexpr float SURFACE_BAND_YD = 0.5f;
    if (!(status & LIQUID_MAP_WATER_WALK) && !((status & LIQUID_MAP_ABOVE_WATER) && unit->GetPositionZ() - liquid.level <= SURFACE_BAND_YD))
        return false;
    return liquid.level - liquid.depth_level > unit->GetCollisionHeight();
}

BotWalkValidator::Result BotWalkValidator::Validate(Unit const* unit, Movement::PointsArray const& path, Options const& options)
{
    BotPerf::Scope const perfScope(BotPerf::Id::WalkValidate);
    GameObjectModel::PlayerOpenedDoorsScope const passOpenableDoors;
    auto const t0 = std::chrono::steady_clock::now();
    Result r;
    auto finish = [&]() -> Result
    {
        r.Ns = uint64(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
        if (!r.Ok())
            BotPerf::CountActed(BotPerf::Id::WalkValidate);
        if (r.Validated && !options.FollowGround)
        {
            std::lock_guard<std::mutex> lock(StatsLock);
            ++StatsLegs;
            StatsRejected += r.Ok() ? 0 : 1;
            StatsSteps += r.Steps;
            StatsProbes += r.Probes;
            StatsRays += r.Rays;
            StatsTotalNs += double(r.Ns);
            ++StatsByReason[uint32(r.Why)];
            if (StatsNs.size() < STATS_CAP)
                StatsNs.push_back(uint32(std::min<uint64>(r.Ns, 0xFFFFFFFFull)));
        }
        return r;
    };

    if (!unit || path.size() < 2)
        return finish();

    Map* const map = unit->GetMap();
    PhaseShift const& phase = unit->GetPhaseShift();
    float const scale = std::max(unit->GetObjectScale(), 0.1f);
    float const stepUp = STEP_UP_YD * scale;
    float const head = std::max(HeadRayHeight(unit), KNEE_YD + 0.5f);
    if (options.Trace)
        *options.Trace += Trinity::StringFormat("head mounted={} collision={:.3f} head_ray={:.3f}\n", unit->IsMounted() ? 1 : 0, unit->GetCollisionHeight(), head);

    float const sx = options.FromPath ? path[0].x : unit->GetPositionX();
    float const sy = options.FromPath ? path[0].y : unit->GetPositionY();
    float const sz = options.FromPath ? path[0].z : unit->GetPositionZ();
    float walkerZ = map->GetHeight(phase, sx, sy, sz + stepUp, true, GROUND_SEARCH_YD);
    ++r.Probes;
    if (!(walkerZ > INVALID_HEIGHT))
        return finish();    // no terrain data under the bot: not judged
    // A bot standing more than Z_TOL_ABOVE_YD over the collision ground under it stands on a surface only the navmesh
    // has (or hovers: the server applies no gravity below BotSteer's fall threshold). The walk has no ground to start
    // from that matches the bot: not judged, the leg is left to the navmesh as before.
    if (!options.FromPath && !options.Jump && sz - walkerZ > Z_TOL_ABOVE_YD)
    {
        r.StartHover = true;
        r.GroundZ = walkerZ;
        return finish();
    }
    r.Validated = true;
    r.EndX = sx;
    r.EndY = sy;
    r.EndZ = walkerZ;

    auto los = [&](float x1, float y1, float z1, float x2, float y2, float z2)
    {
        ++r.Rays;
        return map->isInLineOfSight(phase, x1, y1, z1, x2, y2, z2, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing);
    };
    // Where a refused ray hits, for the report (only on a refusal).
    auto hitAt = [&](float x1, float y1, float z1, float x2, float y2, float z2)
    {
        float rx = x2, ry = y2, rz = z2;
        uint32 const terrainMapId = PhasingHandler::GetTerrainMapId(phase, map->GetId(), map->GetTerrain(), x1, y1);
        if (VMAP::VMapFactory::createOrGetVMapManager()->getObjectHitPos(terrainMapId, x1, y1, z1, x2, y2, z2, rx, ry, rz, 0.0f))
            r.HitGo = false;
        else if (map->getObjectHitPos(phase, x1, y1, z1, x2, y2, z2, rx, ry, rz, 0.0f))
            r.HitGo = true;
        r.HitX = rx;
        r.HitY = ry;
        r.HitZ = rz;
    };
    // The last ray hit (hitAt) is a GameObject within GO_AT_END_YD of the leg's end.
    auto goalObjectHit = [&]()
    {
        G3D::Vector3 const& end = path.back();
        return r.HitGo && std::hypot(r.HitX - end.x, r.HitY - end.y) <= GO_AT_END_YD;
    };
    // A swim: liquid SWIM_DEPTH_YD over the walker at (x, y, z), and the spline line there runs no higher than
    // Z_TOL_ABOVE_YD over the liquid's surface (the navmesh lays liquid polys on the surface). A line high over the
    // water crosses the air above it: the rest of the leg is still judged.
    // A line on a navmesh liquid polygon is one too where the server reads no liquid under it (a WMO liquid whose group the
    // collision ray does not hit: the venom pool of The Twin Fangs, polygons at z 467 over a collision floor at z 444.8).
    auto swimAt = [&](float x, float y, float z, float lineZ)
    {
        LiquidData liquid;
        if (map->IsInWater(phase, x, y, z + SWIM_DEPTH_YD, &liquid))
            return lineZ - liquid.level <= Z_TOL_ABOVE_YD;
        return BotSteer::LiquidPolyAt(map, phase, x, y, lineZ, Z_TOL_ABOVE_YD);
    };
    // Trace only: the first geometry straight above (x, y, z) within 8 yd (+8 when none).
    auto ceilingOver = [&](float x, float y, float z)
    {
        float rx = x, ry = y, rz = z + 8.0f;
        uint32 const terrainMapId = PhasingHandler::GetTerrainMapId(phase, map->GetId(), map->GetTerrain(), x, y);
        if (!VMAP::VMapFactory::createOrGetVMapManager()->getObjectHitPos(terrainMapId, x, y, z, x, y, z + 8.0f, rx, ry, rz, 0.0f))
            map->getObjectHitPos(phase, x, y, z, x, y, z + 8.0f, rx, ry, rz, 0.0f);
        return rz - z;
    };

    auto fail = [&](Reason why, uint32 segment, float x, float y, float ground, float lineZ, float detail)
    {
        r.Why = why;
        r.Segment = segment;
        if (segment >= 1 && segment < path.size())
        {
            r.SegAX = segment == 1 ? sx : path[segment - 1].x;
            r.SegAY = segment == 1 ? sy : path[segment - 1].y;
            r.SegAZ = segment == 1 ? sz : path[segment - 1].z;
            r.SegBX = path[segment].x;
            r.SegBY = path[segment].y;
            r.SegBZ = path[segment].z;
        }
        if (options.Trace)
            *options.Trace += Trinity::StringFormat("FAIL {} seg={} at=({:.2f},{:.2f}) ground={:.2f} line={:.2f} detail={:.2f}\n",
                ReasonName(why), segment, x, y, ground, lineZ, detail);
        r.X = x;
        r.Y = y;
        r.GroundZ = ground;
        r.LineZ = lineZ;
        r.Detail = detail;
    };

    if (options.Jump)
    {
        // A jump leaves the ground: its body sweeps the straight line, so the line at knee and head height must
        // clear geometry (a link through a wall or a floor).
        for (size_t i = 1; i < path.size(); ++i)
        {
            float const ax = i == 1 ? sx : path[i - 1].x;
            float const ay = i == 1 ? sy : path[i - 1].y;
            float const az = i == 1 ? walkerZ : path[i - 1].z;
            G3D::Vector3 const& b = path[i];
            ++r.Steps;
            if (!los(ax, ay, az + KNEE_YD, b.x, b.y, b.z + KNEE_YD))
            {
                hitAt(ax, ay, az + KNEE_YD, b.x, b.y, b.z + KNEE_YD);
                fail(Reason::KneeHit, uint32(i), b.x, b.y, az, b.z, KNEE_YD);
                return finish();
            }
            if (!los(ax, ay, az + head, b.x, b.y, b.z + head))
            {
                hitAt(ax, ay, az + head, b.x, b.y, b.z + head);
                fail(Reason::HeadHit, uint32(i), b.x, b.y, az, b.z, head);
                return finish();
            }
        }
        return finish();
    }

    std::vector<Sample> history;
    history.reserve(64);
    history.push_back({ 0.0f, walkerZ });

    // A bot that already stands where its body does not fit (geometry between its knee and its head straight above
    // it: under a floor the navmesh walks under, inside a model) cannot leave by any ray-clear leg. Until the walk
    // reaches a point with that clearance the rays do not refuse the leg; the ground and line checks still apply.
    bool enclosed = !los(sx, sy, walkerZ + KNEE_YD, sx, sy, walkerZ + head);
    r.Enclosed = enclosed;
    size_t windowStart = 0;

    float px = sx, py = sy;
    float s = 0.0f;
    float fallDepth = 0.0f;
    bool plain = false;


    for (size_t i = 1; i < path.size(); ++i)
    {
        float const ax = i == 1 ? sx : path[i - 1].x;
        float const ay = i == 1 ? sy : path[i - 1].y;
        float const az = i == 1 ? sz : path[i - 1].z;
        G3D::Vector3 const& b = path[i];
        float const segLen = std::hypot(b.x - ax, b.y - ay);
        if (segLen < 0.01f)
        {
            // A vertical segment: only its end z is judged against the ground under it.
            float const gap = walkerZ - b.z;
            if (gap > Z_TOL_BELOW_YD)
            {
                fail(Reason::BelowGround, uint32(i), b.x, b.y, walkerZ, b.z, gap);
                return finish();
            }
            if (-gap > Z_TOL_ABOVE_YD && !options.DeliberateDrop && !swimAt(b.x, b.y, walkerZ, b.z))
            {
                fail(Reason::AboveGround, uint32(i), b.x, b.y, walkerZ, b.z, -gap);
                return finish();
            }
            continue;
        }

        float t = 0.0f;
        while (t < segLen)
        {
            float const step = std::min(plain ? COARSE_STEP_YD : FINE_STEP_YD, segLen - t);
            t += step;
            s += step;
            float const f = t / segLen;
            float x = ax + (b.x - ax) * f;
            float y = ay + (b.y - ay) * f;
            // FollowGround: the path's own z is not judged, the walker's z is the line (a normal climb probe).
            float const lineZ = options.FollowGround ? walkerZ : az + (b.z - az) * f;
            ++r.Steps;

            float const reach = stepUp + step * TAN_MAX_SLOPE;
            float const dropLimit = step * STEP_DOWN_FACTOR;
            // Where the line descends the walker does not climb: a probe from the full reach would stand it on a
            // banister, a table or the flight of stairs above while the line goes down the stairs below.
            float const probeTop = lineZ < walkerZ - 0.05f ? walkerZ + DESCEND_PROBE_YD : walkerZ + reach;
            // One sample judged at (sx2, sy2): the ground under it and the rays from the walker to it. Nothing is committed;
            // a refusal is left in `pend` (Stop: the rest of the leg is not judged - a swim, the leg's own goal object).
            enum class Verdict { Pass, Fail, Stop };
            struct Judged
            {
                float G = 0.0f, Fall = 0.0f;
                bool Enclosed = false, RayClear = true;
                Reason Why = Reason::Ok;
                float Ground = 0.0f, Detail = 0.0f;
                bool Hit = false;
            };
            auto judge = [&](float jx, float jy, Judged& out) -> Verdict
            {
                out = Judged();
                out.Enclosed = enclosed;
                out.Fall = fallDepth;
                auto refuse = [&](Reason why, float ground, float detail) { out.Why = why; out.Ground = ground; out.Detail = detail; return Verdict::Fail; };
                float g = map->GetHeight(phase, jx, jy, probeTop, true, GROUND_SEARCH_YD);
                ++r.Probes;
                // A deliberate drop into a pit deeper than the ground search: the floor under it is searched down to the
                // drop's foot (the leg's last point), so the fall into it is judged like a shallower one.
                if (!(g > INVALID_HEIGHT) && options.DeliberateDrop && probeTop - path.back().z > GROUND_SEARCH_YD)
                {
                    g = map->GetHeight(phase, jx, jy, probeTop, true, probeTop - path.back().z + Z_TOL_BELOW_YD + 1.0f);
                    ++r.Probes;
                }
                // The navmesh line can dip under a tread or a ramp that rises a little (its detail error): the descend
                // probe then starts under that tread and reads the floor below it as a drop. Where it reads a drop, the
                // surface within one step-up over the walker is taken instead when it lies closer to the line - a riser
                // the client steps up. A banister or a flight above lies further from the descending line, or out of a
                // step-up's reach, and stays unread.
                if (probeTop < walkerZ + reach && (!(g > INVALID_HEIGHT) || walkerZ - g > dropLimit))
                {
                    float const up = map->GetHeight(phase, jx, jy, walkerZ + stepUp, true, GROUND_SEARCH_YD);
                    ++r.Probes;
                    if (up > INVALID_HEIGHT && up - walkerZ <= stepUp && (!(g > INVALID_HEIGHT) || std::fabs(up - lineZ) < std::fabs(g - lineZ)))
                        g = up;
                }
                // A crack between two floor models, narrower than the body, is walked across on the floors beside it.
                if (!options.DeliberateDrop && (!(g > INVALID_HEIGHT) || walkerZ - g > dropLimit))
                {
                    float const across = PathSearchRules::FloorAcrossCrack(jx, jy, walkerZ, PathSearchRules::CRACK_REACH_YD, stepUp, [&](float fx, float fy)
                    {
                        ++r.Probes;
                        return map->GetHeight(phase, fx, fy, walkerZ + stepUp, true, 2.0f * stepUp);
                    });
                    if (!std::isnan(across))
                        g = across;
                }
                out.G = g;
                if (options.Trace)
                    *options.Trace += Trinity::StringFormat("step s={:.2f} seg={} ({:.2f},{:.2f}) walker={:.2f} probe_top={:.2f} g={:.2f} line={:.2f} clear_walker={:.2f} clear_g={:.2f}\n",
                        s, i, jx, jy, walkerZ, probeTop, g, lineZ, ceilingOver(px, py, walkerZ + 0.05f), g > INVALID_HEIGHT ? ceilingOver(jx, jy, g + 0.05f) : 0.0f);

                bool kneeChecked = false;
                if (!(g > INVALID_HEIGHT) || walkerZ - g > dropLimit)
                {
                    // No ground within reach: geometry rising past the step-up reach (a wall at knee height, or the
                    // ADT surface the walker stood on rising above it), else a drop.
                    kneeChecked = true;
                    float const over = walkerZ + std::max(reach, JUMP_CLEAR_YD * scale);
                    if (!enclosed && !los(px, py, walkerZ + KNEE_YD, jx, jy, walkerZ + KNEE_YD) && !los(px, py, over, jx, jy, over))
                    {
                        hitAt(px, py, over, jx, jy, over);
                        out.Hit = true;
                        return refuse(Reason::StepUp, walkerZ, over - walkerZ);
                    }
                    float const gridHere = map->GetGridHeight(phase, jx, jy);
                    float const gridPrev = map->GetGridHeight(phase, px, py);
                    if (gridHere > walkerZ + reach && std::fabs(gridPrev - walkerZ) <= KNEE_YD)
                        return refuse(Reason::StepUp, walkerZ, gridHere - walkerZ);
                    if (!(g > INVALID_HEIGHT))
                    {
                        if (swimAt(px, py, walkerZ, lineZ))
                            return Verdict::Stop;   // the rest is a swim
                        return refuse(Reason::NoGround, walkerZ, GROUND_SEARCH_YD);
                    }
                    // A walker more than a step-up over the line stands on a surface the spline never touches (the foot of a
                    // sloped banister or stair stringer the probes climbed while the line stays level beside or through it):
                    // the bot moves along the line, so stepping off that surface is the walker returning to the line's own
                    // floor. Its depth is measured from the line, and the climb's earlier drops are not added; a floor
                    // deeper than FALL_TOLERATED_YD under the line is still a fall.
                    if (walkerZ - lineZ > stepUp)
                        out.Fall = std::max(0.0f, lineZ - g);
                    else
                        out.Fall += walkerZ - g;
                    if (out.Fall > FALL_TOLERATED_YD && !options.DeliberateDrop)
                    {
                        if (swimAt(jx, jy, g, lineZ))
                            return Verdict::Stop;
                        return refuse(Reason::Fall, g, out.Fall);
                    }
                }
                else
                    out.Fall = 0.0f;

                // The spline line against the walked ground.
                float const gap = g - lineZ;
                if (!options.FollowGround && gap > Z_TOL_BELOW_YD)
                {
                    if (swimAt(jx, jy, g, lineZ))
                        return Verdict::Stop;
                    return refuse(Reason::BelowGround, g, gap);
                }
                if (!options.FollowGround && -gap > Z_TOL_ABOVE_YD && !options.DeliberateDrop)
                {
                    // The navmesh lays liquid polys on the surface: a line over water deeper than SWIM_DEPTH_YD is a swim.
                    if (swimAt(jx, jy, g, lineZ))
                        return Verdict::Stop;
                    return refuse(Reason::AboveGround, g, -gap);
                }
                // A deliberate drop's line above the ground carries the body through the air: the rays run along the line
                // itself (knee and head height), not from the walker on the ground below it.
                if (options.DeliberateDrop && -gap > Z_TOL_ABOVE_YD)
                {
                    if (!los(px, py, lineZ + KNEE_YD, jx, jy, lineZ + KNEE_YD))
                    {
                        hitAt(px, py, lineZ + KNEE_YD, jx, jy, lineZ + KNEE_YD);
                        out.Hit = true;
                        return refuse(Reason::KneeHit, g, KNEE_YD);
                    }
                    if (!los(px, py, lineZ + head, jx, jy, lineZ + head))
                    {
                        hitAt(px, py, lineZ + head, jx, jy, lineZ + head);
                        out.Hit = true;
                        return refuse(Reason::HeadHit, g, head);
                    }
                    return Verdict::Pass;
                }

                // A sustained run steeper than 50 degrees: the rise over the last SLOPE_WINDOW_YD, one step-up of slack.
                {
                    Sample const& from = history[windowStart];
                    float const run = s - from.S;
                    float const rise = g - from.Z;
                    if (rise > run * TAN_MAX_SLOPE + stepUp)
                        return refuse(Reason::TooSteep, g, rise);
                }

                // Walls at knee height and overhangs at head height between the two steps.
                // Geometry the knee ray meets but a ray at the jump apex clears is a step the client climbs (TraceSurface ->
                // AttemptStepUp ~3703; the ground probe already stands the walker on top of it) or an obstacle it jumps.
                bool const waived = enclosed;   // no ray refuses a step taken from inside geometry
                if (enclosed)
                {
                    out.Enclosed = !los(jx, jy, g + KNEE_YD, jx, jy, g + head);
                    kneeChecked = true;
                    out.RayClear = false;
                }
                // The head ray's z at the previous step and at this one.
                float headA = walkerZ + head, headB = g + head;
                if (!kneeChecked && !los(px, py, walkerZ + KNEE_YD, jx, jy, g + KNEE_YD))
                {
                    float const top = std::max(walkerZ, g) + JUMP_CLEAR_YD * scale;
                    if (!los(px, py, top, jx, jy, top))
                    {
                        hitAt(px, py, top, jx, jy, top);
                        if (goalObjectHit())
                            return Verdict::Stop;
                        out.Hit = true;
                        return refuse(Reason::KneeHit, g, top - std::max(walkerZ, g));
                    }
                    out.RayClear = false;
                    // The apex ray cleared it: an obstacle a player jumps, which a head ray under that apex must not
                    // refuse. The jump's body is level at the higher of the two grounds, so on a downhill step the head
                    // ray's lower end is lifted to that level too (never under the apex ray).
                    float const level = std::max(walkerZ, g) + std::max(head, JUMP_CLEAR_YD * scale);
                    headA = level;
                    headB = level;
                }
                if (!waived && !los(px, py, headA, jx, jy, headB))
                {
                    hitAt(px, py, headA, jx, jy, headB);
                    if (goalObjectHit())
                        return Verdict::Stop;
                    out.Hit = true;
                    return refuse(Reason::HeadHit, g, headB - g);
                }
                return Verdict::Pass;
            };

            // A coarse step's reach (stepUp + 2 yd x tan 50) can start the probe above a platform over the walker's
            // head (a raised floor the navmesh walks under) and stand the walker on it: a rise beyond one step-up
            // on a coarse step is sampled again in fine steps.
            if (step > FINE_STEP_YD)
            {
                float const gc = map->GetHeight(phase, x, y, probeTop, true, GROUND_SEARCH_YD);
                ++r.Probes;
                if (gc > INVALID_HEIGHT && gc - walkerZ > stepUp)
                {
                    t -= step;
                    s -= step;
                    --r.Steps;
                    plain = false;
                    continue;
                }
            }

            while (windowStart + 1 < history.size() && s - history[windowStart + 1].S >= SLOPE_WINDOW_YD)
                ++windowStart;

            Judged j;
            Verdict v = judge(x, y, j);
            if (v == Verdict::Fail && step <= FINE_STEP_YD)
            {
                // The client slides along an edge it meets at a glancing angle: a line that clips the inner edge of a
                // turn (a spiral stair's inner rail, a door jamb, a corner) is walked by a body pressed against that
                // edge, up to SLIDE_MAX_YD to its side. The sample is judged again there, nearest first; a point that
                // passes every check is walked instead, and the walk returns to the line from it.
                float const nx = -(b.y - ay) / segLen, ny = (b.x - ax) / segLen;
                Judged const first = j;
                float const hx = r.HitX, hy = r.HitY, hz = r.HitZ;
                bool const hgo = r.HitGo;
                for (float off : { SLIDE_STEP_YD, -SLIDE_STEP_YD, SLIDE_MAX_YD, -SLIDE_MAX_YD })
                {
                    float const sx2 = x + nx * off, sy2 = y + ny * off;
                    Judged alt;
                    if (judge(sx2, sy2, alt) == Verdict::Pass)
                    {
                        if (options.Trace)
                            *options.Trace += Trinity::StringFormat("slide {} -> ({:.2f},{:.2f}) g={:.2f}\n", ReasonName(first.Why), sx2, sy2, alt.G);
                        ++r.Slides;
                        r.HitX = r.HitY = r.HitZ = 0.0f;
                        r.HitGo = false;
                        x = sx2;
                        y = sy2;
                        j = alt;
                        v = Verdict::Pass;
                        break;
                    }
                }
                if (v != Verdict::Pass)
                {
                    j = first;
                    r.HitX = hx; r.HitY = hy; r.HitZ = hz; r.HitGo = hgo;
                }
            }
            if (v == Verdict::Stop)
                return finish();
            if (v == Verdict::Fail)
            {
                if (!j.Hit)
                {
                    r.HitX = r.HitY = r.HitZ = 0.0f;
                    r.HitGo = false;
                }
                fail(j.Why, uint32(i), x, y, j.Ground, lineZ, j.Detail);
                return finish();
            }

            float const g = j.G;
            fallDepth = j.Fall;
            enclosed = j.Enclosed;
            r.MaxBelow = std::max(r.MaxBelow, g - lineZ);
            r.MaxAbove = std::max(r.MaxAbove, lineZ - g);
            history.push_back({ s, g });
            bool const rayClear = j.RayClear;

            plain = rayClear && std::fabs(g - map->GetGridHeight(phase, x, y)) <= PLAIN_TERRAIN_EPS_YD;
            walkerZ = g;
            px = x;
            py = y;
            r.EndX = x;
            r.EndY = y;
            r.EndZ = g;
            r.WalkedYd = s;
        }
    }
    return finish();
}
