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
#include "BotPerf.h"
#include "Config.h"
#include "GridDefines.h"
#include "Map.h"
#include "ModelIgnoreFlags.h"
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
    // A failing step whose walker is this deep in liquid is swimming: the rest of the leg is not judged.
    constexpr float SWIM_DEPTH_YD = 1.0f;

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
    int32 const v = sConfigMgr->GetIntDefault("Bot.Steer.WalkValidator", 2);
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
    if (unit->IsFlying() || unit->IsInWater())
        return false;
    return true;
}

BotWalkValidator::Result BotWalkValidator::Validate(Unit const* unit, Movement::PointsArray const& path, Options const& options)
{
    BotPerf::Scope const perfScope(BotPerf::Id::WalkValidate);
    auto const t0 = std::chrono::steady_clock::now();
    Result r;
    auto finish = [&]() -> Result
    {
        r.Ns = uint64(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count());
        if (!r.Ok())
            BotPerf::CountActed(BotPerf::Id::WalkValidate);
        if (r.Validated)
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
    float const head = std::max(unit->GetCollisionHeight() - HEAD_CLEARANCE_YD, KNEE_YD + 0.5f);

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
    auto inWater = [&](float x, float y, float z)
    {
        return map->IsInWater(phase, x, y, z + SWIM_DEPTH_YD);
    };

    auto fail = [&](Reason why, uint32 segment, float x, float y, float ground, float lineZ, float detail)
    {
        r.Why = why;
        r.Segment = segment;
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
            if (-gap > Z_TOL_ABOVE_YD && !options.DeliberateDrop && !inWater(b.x, b.y, walkerZ))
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
            float const x = ax + (b.x - ax) * f;
            float const y = ay + (b.y - ay) * f;
            float const lineZ = az + (b.z - az) * f;
            ++r.Steps;

            float const reach = stepUp + step * TAN_MAX_SLOPE;
            float const dropLimit = step * STEP_DOWN_FACTOR;
            // Where the line descends the walker does not climb: a probe from the full reach would stand it on a
            // banister, a table or the flight of stairs above while the line goes down the stairs below.
            float const probeTop = lineZ < walkerZ - 0.05f ? walkerZ + DESCEND_PROBE_YD : walkerZ + reach;
            float g = map->GetHeight(phase, x, y, probeTop, true, GROUND_SEARCH_YD);
            ++r.Probes;

            // A coarse step's reach (stepUp + 2 yd x tan 50) can start the probe above a platform over the walker's
            // head (a raised floor the navmesh walks under) and stand the walker on it: a rise beyond one step-up
            // on a coarse step is sampled again in fine steps.
            if (step > FINE_STEP_YD && g > INVALID_HEIGHT && g - walkerZ > stepUp)
            {
                t -= step;
                s -= step;
                --r.Steps;
                plain = false;
                continue;
            }

            bool kneeChecked = false;
            if (!(g > INVALID_HEIGHT) || walkerZ - g > dropLimit)
            {
                // No ground within reach: geometry rising past the step-up reach (a wall at knee height, or the
                // ADT surface the walker stood on rising above it), else a drop.
                kneeChecked = true;
                float const over = walkerZ + std::max(reach, JUMP_CLEAR_YD * scale);
                if (!enclosed && !los(px, py, walkerZ + KNEE_YD, x, y, walkerZ + KNEE_YD) && !los(px, py, over, x, y, over))
                {
                    hitAt(px, py, over, x, y, over);
                    fail(Reason::StepUp, uint32(i), x, y, walkerZ, lineZ, over - walkerZ);
                    return finish();
                }
                float const gridHere = map->GetGridHeight(phase, x, y);
                float const gridPrev = map->GetGridHeight(phase, px, py);
                if (gridHere > walkerZ + reach && std::fabs(gridPrev - walkerZ) <= KNEE_YD)
                {
                    fail(Reason::StepUp, uint32(i), x, y, walkerZ, lineZ, gridHere - walkerZ);
                    return finish();
                }
                if (!(g > INVALID_HEIGHT))
                {
                    if (inWater(px, py, walkerZ))
                        return finish();    // the rest is a swim
                    fail(Reason::NoGround, uint32(i), x, y, walkerZ, lineZ, GROUND_SEARCH_YD);
                    return finish();
                }
                fallDepth += walkerZ - g;
                if (fallDepth > FALL_TOLERATED_YD && !options.DeliberateDrop)
                {
                    if (inWater(x, y, g))
                        return finish();
                    fail(Reason::Fall, uint32(i), x, y, g, lineZ, fallDepth);
                    return finish();
                }
            }
            else
                fallDepth = 0.0f;

            // The spline line against the walked ground.
            float const gap = g - lineZ;
            r.MaxBelow = std::max(r.MaxBelow, gap);
            r.MaxAbove = std::max(r.MaxAbove, -gap);
            if (gap > Z_TOL_BELOW_YD)
            {
                if (inWater(x, y, g))
                    return finish();
                fail(Reason::BelowGround, uint32(i), x, y, g, lineZ, gap);
                return finish();
            }
            if (-gap > Z_TOL_ABOVE_YD && !options.DeliberateDrop)
            {
                // The navmesh lays liquid polys on the surface: a line over water deeper than SWIM_DEPTH_YD is a swim.
                if (inWater(x, y, g))
                    return finish();
                fail(Reason::AboveGround, uint32(i), x, y, g, lineZ, -gap);
                return finish();
            }

            // A sustained run steeper than 50 degrees: the rise over the last SLOPE_WINDOW_YD, one step-up of slack.
            while (windowStart + 1 < history.size() && s - history[windowStart + 1].S >= SLOPE_WINDOW_YD)
                ++windowStart;
            {
                Sample const& from = history[windowStart];
                float const run = s - from.S;
                float const rise = g - from.Z;
                if (rise > run * TAN_MAX_SLOPE + stepUp)
                {
                    fail(Reason::TooSteep, uint32(i), x, y, g, lineZ, rise);
                    return finish();
                }
            }
            history.push_back({ s, g });

            // Walls at knee height and overhangs at head height between the two steps.
            // Geometry the knee ray meets but a ray at the jump apex clears is a step the client climbs (TraceSurface ->
            // AttemptStepUp ~3703; the ground probe already stands the walker on top of it) or an obstacle it jumps.
            bool rayClear = true;
            bool const waived = enclosed;   // no ray refuses a step taken from inside geometry
            if (enclosed)
            {
                enclosed = !los(x, y, g + KNEE_YD, x, y, g + head);
                kneeChecked = true;
                rayClear = false;
            }
            if (!kneeChecked && !los(px, py, walkerZ + KNEE_YD, x, y, g + KNEE_YD))
            {
                float const top = std::max(walkerZ, g) + JUMP_CLEAR_YD * scale;
                if (!los(px, py, top, x, y, top))
                {
                    hitAt(px, py, top, x, y, top);
                    if (goalObjectHit())
                        return finish();
                    fail(Reason::KneeHit, uint32(i), x, y, g, lineZ, top - std::max(walkerZ, g));
                    return finish();
                }
                rayClear = false;
            }
            if (!waived && !los(px, py, walkerZ + head, x, y, g + head))
            {
                hitAt(px, py, walkerZ + head, x, y, g + head);
                if (goalObjectHit())
                    return finish();
                fail(Reason::HeadHit, uint32(i), x, y, g, lineZ, head);
                return finish();
            }

            plain = rayClear && std::fabs(g - map->GetGridHeight(phase, x, y)) <= PLAIN_TERRAIN_EPS_YD;
            walkerZ = g;
            px = x;
            py = y;
        }
    }
    return finish();
}
