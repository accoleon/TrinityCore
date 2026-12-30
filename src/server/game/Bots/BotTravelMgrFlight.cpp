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

// BotTravelMgr: a flight leg, from its line and its gates to its landing.

#include "BotTravelMgr.h"
#include "BotAggroMap.h"
#include "BotConfig.h"
#include "BotEventLog.h"
#include "BotNavLinks.h"
#include "BotSteer.h"
#include "BotTravelMgrInternal.h"
#include "CellImpl.h"
#include "Creature.h"
#include "DB2Stores.h"
#include "DetourCommon.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Map.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "PathGenerator.h"
#include "PhaseShift.h"
#include "Player.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellInfo.h"
#include "StringFormat.h"
#include "Timer.h"
#include "Transport.h"
#include "Util.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <functional>
#include <limits>
#include <numeric>
#include <string>
#include <unordered_set>
#include <utility>

using namespace BotTravelDetail;

void BotTravelMgr::NoteArrival(Player* bot)
{
    Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight;
    if (!flight || flight->Done || flight->Refused || flight->X == 0.0f)
        return;
    if (getMSTime() - flight->AtMs < 2000 || !bot->movespline->Finalized())
        return;
    flight->Done = true;
    flight->LandedAtEnd = Distance3D(bot, flight->EndX, flight->EndY, flight->EndZ) <= FLIGHT_CUT_SHORT_YD;
    EmitLanded(bot, flight->EndX, flight->EndY, flight->EndZ);
    if (FlightEndedDown(bot, flight->EndX, flight->EndY, flight->EndZ))
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
}

bool BotTravelMgr::FlightEndedDown(Player const* bot, float x, float y, float z)
{
    // The finalized spline may not be this flight's: a BotSteer air leg replaces it and can end in the air (an air
    // target, a horizon leg at cruise height). FLYING is cleared only where this flight ended, at its target, or on
    // a floor (or a water surface) within FLIGHT_DOWN_YD below the bot; a bot left in the air keeps flying.
    constexpr float FLIGHT_END_YD = 3.0f;
    constexpr float FLIGHT_DOWN_YD = 3.0f;
    if (bot->GetExactDist(x, y, z) <= FLIGHT_END_YD)
        return true;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const bz = bot->GetPositionZ();
    float const floor = map->GetHeight(ps, bot->GetPositionX(), bot->GetPositionY(), bz + FLIGHT_DOWN_YD, true, 50.0f);
    if (floor > INVALID_HEIGHT && bz - floor <= FLIGHT_DOWN_YD)
        return true;
    LiquidData liquid;
    return map->GetLiquidStatus(ps, bot->GetPositionX(), bot->GetPositionY(), bz, {}, &liquid) != LIQUID_MAP_NO_WATER
        && std::fabs(bz - liquid.level) <= FLIGHT_DOWN_YD;
}

void BotTravelMgr::EmitLanded(Player* bot, float x, float y, float z)
{
    BotEvent("Travel", "flight", "leg").Bot(bot).Str("how", "fly").Str("result", "landed")
        .Real("to_x", x).Real("to_y", y).Real("to_z", z).Real("from_target_yd", bot->GetDistance(x, y, z))
        .Real("ground_z", bot->GetMap()->GetHeight(bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()))
        .Emit();
}

namespace
{
    // From the body (1 yd up) at the ends of a leg on the ground.
    constexpr float FLIGHT_BODY_LIFT_YD = 1.0f;
    // A point with a surface within this above it is under cover (a roof, a colonnade's ceiling): the open
    // shape's climb or descent goes through it.
    constexpr float COVER_SKY_YD = 40.0f;
    // The covered shape's level line flies the bot's feet this far above the covered floor (a player flies in
    // between the pillars at floor height).
    constexpr float COVER_LEVEL_LIFT_YD = 2.0f;
    // A direct line keeps the bot's feet this far above the terrain (the grid: vmap is the line-of-sight's).
    constexpr float DIRECT_TERRAIN_YD = 1.0f;

    bool AreaRefusesFlying(Map* map, PhaseShift const& ps, float x, float y, float z)
    {
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(map->GetAreaId(ps, x, y, z));
        return area && !area->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts);
    }

    // Why the straight line a -> b (both at the bot's feet) cannot be flown, empty when it can: vmap at the feet
    // and at the head (\a headYd up), the terrain under its interior samples every 4 yd, and the no-fly areas on it.
    std::string DirectLineRefusal(Map* map, PhaseShift const& ps, G3D::Vector3 const& a, G3D::Vector3 const& b, float headYd)
    {
        if (!map->isInLineOfSight(ps, a.x, a.y, a.z, b.x, b.y, b.z, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
            return "vmap obstacle at the feet";
        if (!map->isInLineOfSight(ps, a.x, a.y, a.z + headYd, b.x, b.y, b.z + headYd, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
            return "vmap obstacle at the head";
        uint32 const n = std::max<uint32>(2, uint32((b - a).length() / 4.0f));
        for (uint32 i = 1; i < n; ++i)
        {
            G3D::Vector3 const p = a + (b - a) * (float(i) / float(n));
            float const grid = map->GetGridHeight(ps, p.x, p.y);
            if (grid > INVALID_HEIGHT && p.z - grid < DIRECT_TERRAIN_YD)
                return fmt::format("terrain z {:.1f} at ({:.1f}, {:.1f}) under the line at z {:.1f}", grid, p.x, p.y, p.z);
            if (AreaRefusesFlying(map, ps, p.x, p.y, p.z))
                return "an area on the line refuses flying mounts";
        }
        return {};
    }

    // Whether the terrain crosses the line a -> b, which the line of sight (models only) does not see.
    bool TerrainOnLine(Map* map, PhaseShift const& ps, G3D::Vector3 const& a, G3D::Vector3 const& b)
    {
        constexpr float SAMPLE_YD = 8.0f;
        uint32 const n = std::max<uint32>(2, uint32((b - a).length() / SAMPLE_YD));
        for (uint32 i = 1; i < n; ++i)
        {
            G3D::Vector3 const p = a + (b - a) * (float(i) / float(n));
            float const grid = map->GetGridHeight(ps, p.x, p.y);
            if (grid > INVALID_HEIGHT && grid > p.z + FLIGHT_BODY_LIFT_YD)
                return true;
        }
        return false;
    }

    bool Covered(Map* map, PhaseShift const& ps, G3D::Vector3 const& p)
    {
        return !map->isInLineOfSight(ps, p.x, p.y, p.z + FLIGHT_BODY_LIFT_YD, p.x, p.y, p.z + COVER_SKY_YD, LINEOFSIGHT_ALL_CHECKS,
            VMAP::ModelIgnoreFlags::Nothing);
    }

    // A point with the ground's own surface far over it: a cave or a cavern, whose ceiling may be terrain (no line of sight
    // meets it) or higher than COVER_SKY_YD.
    constexpr float GROUND_OVER_YD = 10.0f;
    bool Underground(Map* map, PhaseShift const& ps, G3D::Vector3 const& p)
    {
        return BotSteer::TopSurface(map, ps, p.x, p.y, p.z) - p.z > GROUND_OVER_YD;
    }

    // The terrain itself lies over the point: no flight climbs out of there. A model over it may be a canopy to fly under.
    bool UnderTerrain(Map* map, PhaseShift const& ps, G3D::Vector3 const& p)
    {
        return map->GetGridHeight(ps, p.x, p.y) - p.z > GROUND_OVER_YD;
    }

    struct CoverGate
    {
        G3D::Vector3 P;           // the gate point, in the air at the covered floor + COVER_LEVEL_LIFT_YD
        float HeadingDeg = 0.0f;  // from the covered point to the gate
        float Dist = 0.0f;
    };

    // The gate points of a covered floor point c, one per heading (the nearest distance that clears the cover),
    // in heading order from \a prefer (radians, from c) outwards: 16 headings, distances 6..42 yd. A gate is at the floor's
    // height + COVER_LEVEL_LIFT_YD, has nothing above it (the top-down surface is under it and open sky up to
    // COVER_SKY_YD), is no building's interior, and its level line to the point above c is clear at the feet and the head,
    // over the floor (no parapet within 0.5 yd under the feet) and in no no-fly area. \a tally: per heading, the count of
    // each refusal.
    std::vector<CoverGate> CoverGates(Map* map, PhaseShift const& ps, G3D::Vector3 const& c, float prefer, float headYd, std::string& tally)
    {
        constexpr uint32 HEADINGS = 16;
        constexpr float STEP = 2.0f * float(M_PI) / float(HEADINGS);
        float const lz = c.z + COVER_LEVEL_LIFT_YD;
        G3D::Vector3 const above(c.x, c.y, lz);
        std::vector<CoverGate> gates;
        // The heading order: prefer, then +-1 step, +-2, ..., the opposite heading last.
        std::vector<float> headings = { prefer };
        for (uint32 k = 1; k < HEADINGS / 2; ++k)
        {
            headings.push_back(prefer + STEP * float(k));
            headings.push_back(prefer - STEP * float(k));
        }
        headings.push_back(prefer + float(M_PI));
        for (float const h : headings)
        {
            uint32 terrain = 0, roofed = 0, indoor = 0, los = 0, parapet = 0, nofly = 0;
            float const ux = std::cos(h), uy = std::sin(h);
            bool found = false;
            for (float d = 6.0f; d <= 42.0f && !found; d += 4.0f)
            {
                G3D::Vector3 const g(c.x + ux * d, c.y + uy * d, lz);
                float const top = BotSteer::TopSurface(map, ps, g.x, g.y, g.z);
                if ((top > INVALID_HEIGHT && top > g.z - 1.0f)
                    || !map->isInLineOfSight(ps, g.x, g.y, g.z, g.x, g.y, g.z + COVER_SKY_YD, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                {
                    // The tally tells the terrain (the gate is under the ground's own surface) from a model over the gate.
                    float const ground = map->GetGridHeight(ps, g.x, g.y);
                    ++(ground > INVALID_HEIGHT && ground > g.z - 1.0f ? terrain : roofed);
                    continue;
                }
                if (BotSteer::IndoorsAt(map, ps, g.x, g.y, g.z))
                {
                    ++indoor;
                    continue;
                }
                if (!map->isInLineOfSight(ps, g.x, g.y, g.z, above.x, above.y, above.z, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)
                    || !map->isInLineOfSight(ps, g.x, g.y, g.z + headYd, above.x, above.y, above.z + headYd, LINEOFSIGHT_ALL_CHECKS,
                        VMAP::ModelIgnoreFlags::Nothing))
                {
                    ++los;
                    continue;
                }
                bool under = false, noFly = false;
                for (float s = 2.0f; s < d && !under && !noFly; s += 2.0f)
                {
                    float const px = c.x + ux * s, py = c.y + uy * s;
                    float const floor = map->GetHeight(ps, px, py, lz, true, 50.0f);
                    under = floor > INVALID_HEIGHT && floor > lz - 0.5f;
                    noFly = !under && AreaRefusesFlying(map, ps, px, py, lz);
                }
                if (under || noFly)
                {
                    ++(under ? parapet : nofly);
                    continue;
                }
                found = true;
                float deg = std::fmod(h * 180.0f / float(M_PI) + 720.0f, 360.0f);
                gates.push_back({ g, deg, d });
            }
            if (!found)
                tally += fmt::format("{}h{:.0f}:terrain{},roofed{},indoor{},los{},parapet{},nofly{}", tally.empty() ? "" : " ",
                    std::fmod(h * 180.0f / float(M_PI) + 720.0f, 360.0f), terrain, roofed, indoor, los, parapet, nofly);
        }
        return gates;
    }
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanFlightLine(Player const* bot, float x, float y, float z, bool covered, G3D::Vector3 const* from) const
{
    FlightPlan plan;
    auto fail = [&](std::string why)
    {
        plan.Refusal = std::move(why);
        return plan;
    };
    Map* map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    G3D::Vector3 const s = from ? *from : G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 const t(x, y, z);
    // A client cannot fly indoors, nor through a roof. No leg starts inside a building, and none ends inside
    // one or on top of one (a roof over a room, the arch over a doorway): the caller walks in from outside.
    if (BotSteer::IndoorsAt(map, ps, s.x, s.y, s.z))
    {
        plan.StartCovered = true;
        return fail("the start is inside a building");
    }
    if (BotSteer::IndoorColumn(map, ps, x, y, z, BotSteer::INDOOR_COLUMN_LANDING_YD))
    {
        plan.TargetIndoors = true;
        return fail("the target is inside a building or on top of one");
    }
    // A target on a ledge in a cliff's side is reached from the open air in front of the ledge: when the descent along the
    // leg's own bearing runs into the rock, an approach point FLIGHT_APPROACH_YD out from the target on one of eight
    // headings (the leg's own side first), above the target with open ground under it and a clear line down to the
    // target, is flown to and the last segment drops onto the ledge.
    auto openFlight = [&](G3D::Vector3 const& from) -> FlightPlan
    {
        FlightPlan open = PlanOpenFlight(map, ps, from, t);
        if (open.Ok || (open.Refusal != "vmap obstacle on the descent" && open.Refusal != "terrain on the descent"))
            return open;
        float const fromTarget = std::atan2(from.y - t.y, from.x - t.x);
        static constexpr float ORDER[8] = { 0.0f, 1.0f, 7.0f, 2.0f, 6.0f, 3.0f, 5.0f, 4.0f };
        // How far out and how far up, the nearest first. The widest pair stands clear of a tower's top, whose own model blocks
        // the flight to a nearer point.
        struct ApproachOffset { float Out; float Up; };
        static constexpr ApproachOffset OFFSETS[] = { { 25.0f, 15.0f }, { 25.0f, 30.0f }, { 45.0f, 15.0f }, { 45.0f, 30.0f }, { 60.0f, 40.0f } };
        for (auto const& [out, up] : OFFSETS)
            for (uint32 k = 0; k < 8; ++k)
            {
                float const a = fromTarget + ORDER[k] * float(M_PI) / 4.0f;
                G3D::Vector3 const ap(t.x + std::cos(a) * out, t.y + std::sin(a) * out, t.z + up);
                float const g = map->GetHeight(ps, ap.x, ap.y, ap.z, true, 200.0f);
                if (g > INVALID_HEIGHT && ap.z - g < 3.0f)
                    continue;                               // inside the rock or on the ground
                if (map->GetGridHeight(ps, ap.x, ap.y) > ap.z)
                    continue;                               // under the terrain, which the line of sight does not see
                if (AreaRefusesFlying(map, ps, ap.x, ap.y, ap.z))
                    continue;
                if (!map->isInLineOfSight(ps, ap.x, ap.y, ap.z, t.x, t.y, t.z + FLIGHT_BODY_LIFT_YD, LINEOFSIGHT_ALL_CHECKS,
                        VMAP::ModelIgnoreFlags::Nothing))
                    continue;
                FlightPlan toAp = PlanOpenFlight(map, ps, from, ap);
                if (!toAp.Ok)
                    continue;
                toAp.Path.push_back(t);
                toAp.Length += (t - ap).length();
                toAp.Shape = "approach";
                toAp.ShapeDetail = fmt::format("direct: {}; approach {:.0f} yd out at heading {:.0f} deg, {:.0f} yd up ({:.1f}, {:.1f}, {:.1f})",
                    open.Refusal, out, a * 180.0f / float(M_PI), up, ap.x, ap.y, ap.z);
                toAp.Smooth = false;
                return toAp;
            }
        open.Refusal += "; no approach point has a clear line down";
        return open;
    };
    plan = openFlight(s);
    // A mountain or a rock arch across the line is flown around, the way a player steers past it: the direct line is
    // refused for its height or for a model across the cruise, so the leg goes through a waypoint beside the block.
    if (!plan.Ok && plan.HasBlock)
    {
        FlightPlan detour = PlanDetourFlight(map, ps, s, t, plan);
        if (detour.Ok)
            return detour;
        plan.Refusal = fmt::format("{}; {}", plan.Refusal, detour.Refusal);
    }
    // A target straight over the start (a cliff top above its foot, a ledge over an overhang) has no run-out to climb along,
    // or its climb runs up the rock: the bot flies out from under it first, the way a player backs away from a cliff
    // before climbing. A run-out point FLIGHT_RUNOUT_YD away on one of eight headings, climbed to over the higher of the
    // start's ground, the run-out's ground and the target, with a clear line from the start's body to it; the open flight
    // from there.
    if (!plan.Ok && (plan.Refusal == "the leg has no horizontal length" || plan.Refusal == "vmap obstacle on the climb"
        || plan.Refusal.rfind("vmap obstacle on the climb", 0) == 0 || plan.Refusal.rfind("terrain on the climb", 0) == 0))
    {
        constexpr float FLIGHT_RUNOUT_CLEARANCE = 40.0f;
        std::string const direct = plan.Refusal;
        std::string fromRunout;                                 // why the flight from the last clear run-out point is refused
        float const toTarget = std::atan2(t.y - s.y, t.x - s.x);
        for (float const runout : { 30.0f, 60.0f })
            for (uint32 k = 0; k < 8; ++k)
            {
                // Away from the target first: the heading behind the start, then the sides, the target's side last.
                static constexpr float ORDER[8] = { 4.0f, 3.0f, 5.0f, 2.0f, 6.0f, 1.0f, 7.0f, 0.0f };
                float const a = toTarget + ORDER[k] * float(M_PI) / 4.0f;
                float const ox = s.x + std::cos(a) * runout, oy = s.y + std::sin(a) * runout;
                if (AreaRefusesFlying(map, ps, ox, oy, s.z))
                    continue;
                float const og = BotSteer::TopSurface(map, ps, ox, oy, std::max(s.z, t.z));
                float const oz = std::max({ og > INVALID_HEIGHT ? og : s.z, s.z, t.z }) + FLIGHT_RUNOUT_CLEARANCE;
                if (oz - std::max(s.z, t.z) > 400.0f)
                    continue;
                if (!map->isInLineOfSight(ps, s.x, s.y, s.z + FLIGHT_BODY_LIFT_YD, ox, oy, oz, LINEOFSIGHT_ALL_CHECKS,
                        VMAP::ModelIgnoreFlags::Nothing)
                    || TerrainOnLine(map, ps, s, G3D::Vector3(ox, oy, oz)))
                    continue;
                FlightPlan rest = openFlight(G3D::Vector3(ox, oy, oz));
                if (!rest.Ok)
                {
                    fromRunout = rest.Refusal;
                    continue;
                }
                rest.Path.insert(rest.Path.begin(), s);
                rest.Length += (rest.Path[1] - s).length();
                rest.Dist2d += runout;
                rest.ShapeDetail = fmt::format("direct: {}; run-out {:.0f} yd at heading {:.0f} deg to ({:.1f}, {:.1f}, {:.1f}){}{}",
                    direct, runout, a * 180.0f / float(M_PI), ox, oy, oz, rest.ShapeDetail.empty() ? "" : "; then ", rest.ShapeDetail);
                rest.Shape = rest.Shape == "approach" ? "runout_approach" : "runout";
                rest.Smooth = false;
                return rest;
            }
        plan.Refusal = fromRunout.empty() ? fmt::format("{}; no run-out heading has a clear climb", direct)
            : fmt::format("{}; a run-out climbs clear, but the flight from it is refused: {}", direct, fromRunout);
    }
    if (plan.Ok || !covered)
        return plan;
    // A target under a roof (a colonnade's covered floor) or a start under one is not flown over the roof: the
    // descent onto it or the climb from it goes through the roof. A player flies in level between the pillars, and out the
    // same way.
    bool const startCovered = Covered(map, ps, s), targetCovered = Covered(map, ps, t);
    plan.StartCovered = startCovered;
    // A cave is walked into from outside, as a building is: its floor has no covered shape of its own. A start that is under
    // the terrain too walks the whole way.
    plan.TargetCovered = targetCovered || (Underground(map, ps, t) && !UnderTerrain(map, ps, s));
    if (!startCovered && !targetCovered)
        return plan;
    FlightPlan cov = PlanCoveredFlight(map, ps, s, t, startCovered, targetCovered, std::max(bot->GetCollisionHeight(), 2.0f));
    if (cov.Ok)
        return cov;
    plan.Refusal = fmt::format("{}; {}", plan.Refusal, cov.Refusal);
    return plan;
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanDetourFlight(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t,
    FlightPlan const& direct)
{
    FlightPlan plan;
    float const dx = t.x - s.x, dy = t.y - s.y, len = std::hypot(dx, dy);
    if (len < 1.0f || !direct.HasBlock)
    {
        plan.Refusal = "detour: no block to fly around";
        return plan;
    }
    constexpr float CLEARANCE = 40.0f;
    // The waypoint is CLEARANCE over the highest surface under it, read from the leg's own ceiling down.
    float const high = std::max(s.z, t.z);
    float const probeTop = high + 400.0f + CLEARANCE * 3.0f;
    float const probeDepth = probeTop - std::min(s.z, t.z) + 200.0f;
    float const nx = -dy / len, ny = dx / len;
    std::string tried;
    for (float const off : { 150.0f, 300.0f, 500.0f, 800.0f })
        for (float const side : { 1.0f, -1.0f })
        {
            float const vx = direct.BlockX + nx * off * side, vy = direct.BlockY + ny * off * side;
            float const g = std::max(map->GetHeight(ps, vx, vy, probeTop, true, probeDepth), map->GetGridHeight(ps, vx, vy));
            float const vz = (g > INVALID_HEIGHT ? std::max(g, std::min(s.z, t.z)) : high) + CLEARANCE;
            G3D::Vector3 const via(vx, vy, vz);
            auto note = [&](std::string_view why)
            {
                tried += fmt::format("{}{:+.0f}: {}", tried.empty() ? "" : ", ", off * side, why);
            };
            if (vz - high > 400.0f)
            {
                note("too high");
                continue;
            }
            if (AreaRefusesFlying(map, ps, vx, vy, vz))
            {
                note("no-fly area");
                continue;
            }
            FlightPlan const a = PlanOpenFlight(map, ps, s, via);
            if (!a.Ok)
            {
                note(fmt::format("first leg: {}", a.Refusal.substr(0, a.Refusal.find(" ("))));
                continue;
            }
            FlightPlan const b = PlanOpenFlight(map, ps, via, t);
            if (!b.Ok)
            {
                note(fmt::format("second leg: {}", b.Refusal.substr(0, b.Refusal.find(" ("))));
                continue;
            }
            plan.Ok = true;
            plan.Shape = "detour";
            plan.ShapeDetail = fmt::format("direct: {}; waypoint {:.0f} yd {} of the block at ({:.1f}, {:.1f}, {:.1f})",
                direct.Refusal, off, side > 0.0f ? "left" : "right", vx, vy, vz);
            plan.Smooth = false;
            plan.Path = a.Path;
            plan.Path.insert(plan.Path.end(), b.Path.begin() + 1, b.Path.end());
            plan.Cruise = std::max(a.Cruise, b.Cruise);
            plan.Dist2d = a.Dist2d + b.Dist2d;
            plan.Length = a.Length + b.Length;
            return plan;
        }
    plan.Refusal = fmt::format("detour: no waypoint gives two clear legs ({})", tried);
    return plan;
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanOpenFlight(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t)
{
    // A model that hangs over the terrain (a zone's canopy of roots) is flown under, the way a player does, when the line
    // over it is refused.
    constexpr float HANGING_YD = 40.0f;
    float ground = 0.0f, terrain = 0.0f;
    FlightPlan over = PlanOpenFlightPass(map, ps, s, t, false, ground, terrain);
    if (over.Ok || ground - terrain <= HANGING_YD)
        return over;
    FlightPlan under = PlanOpenFlightPass(map, ps, s, t, true, ground, terrain);
    if (under.Ok)
    {
        under.ShapeDetail = fmt::format("under the models on the line; over them: {}", over.Refusal);
        under.Smooth = false;
        return under;
    }
    // The refused line under the models tells where a way round them starts; one refused at its ends keeps the block of the
    // line over them.
    if (!over.HasBlock)
        return over;
    if (!under.HasBlock)
    {
        under.HasBlock = true;
        under.BlockX = over.BlockX;
        under.BlockY = over.BlockY;
    }
    return under;
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanOpenFlightPass(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t,
    bool under, float& ground, float& terrain)
{
    FlightPlan plan;
    auto fail = [&](std::string why)
    {
        plan.Refusal = std::move(why);
        return plan;
    };
    float const sx = s.x, sy = s.y, sz = s.z, x = t.x, y = t.y, z = t.z;
    constexpr float CLEARANCE = 40.0f;
    float const dist2d = std::hypot(x - sx, y - sy);
    if (dist2d < 1.0f)
        return fail("the leg has no horizontal length");
    float const stepLen = 25.0f;
    uint32 const samples = std::max<uint32>(2, uint32(dist2d / stepLen));
    float maxGround = std::max(sz, z), maxTerrain = maxGround;
    // The ground under the line is read from the highest cruise this leg may fly (400 yd over its higher end plus the
    // raised clearances) down, so a model's top (a rock arch, a cliff or a building made of world models, not terrain)
    // counts as ground: the vmap ray searches down from the given z only, and one cast from MAX_HEIGHT reaches no model.
    // The terrain height is taken on its own too, since GetHeight drops terrain above the probe.
    float const probeTop = std::max(sz, z) + 400.0f + CLEARANCE * 3.0f;
    float const probeDepth = probeTop - std::min(sz, z) + 200.0f;
    float peakX = sx, peakY = sy;
    for (uint32 i = 0; i <= samples; ++i)
    {
        float const tt = float(i) / float(samples);
        float const px = sx + (x - sx) * tt, py = sy + (y - sy) * tt;
        float const grid = map->GetGridHeight(ps, px, py);
        float const g = under ? grid : std::max(map->GetHeight(ps, px, py, probeTop, true, probeDepth), grid);
        maxTerrain = std::max(maxTerrain, grid);
        if (g > INVALID_HEIGHT && g > maxGround)
        {
            maxGround = g;
            peakX = px;
            peakY = py;
        }
        // Is the point itself inside an area that refuses flying?
        if (AreaRefusesFlying(map, ps, px, py, std::max(g, sz)))
            return fail("an area on the line refuses flying mounts");
    }
    ground = maxGround;
    terrain = maxTerrain;
    float cruise = maxGround + CLEARANCE;
    // The ceiling is not measured from the lower end of the leg. A leg that starts high and ends low (from Duke
    // Lankral at z 652 to the ground 230 yd under The Skybreaker's path, z 403) was refused for the descent's own height.
    // Nor from the start: a leg that starts low and ends high (Ohn'ahran Plains at z 188 to Camp Antonidas in
    // The Azure Span at z 618, over a ridge at z 913) was refused for the climb to the target's own height, while the same
    // line flown the other way was accepted. The cruise is at most 400 yd over the leg's higher end, either direction.
    float const ceilingBase = std::max(sz, z);
    if (cruise - ceilingBase > 400.0f)
    {
        plan.HasBlock = true;
        plan.BlockX = peakX;
        plan.BlockY = peakY;
        return fail(fmt::format("terrain on the line too high (ground up to {:.0f} at ({:.0f}, {:.0f}), {:.0f} yd over the leg's higher end at {:.0f})",
            maxGround, peakX, peakY, maxGround - ceilingBase, ceilingBase));
    }

    // Climb above the start, cruise, then descend onto the target; each sampled point
    // must be clear above ground (vmap line of sight along the cruise line).
    float const dx = x - sx, dy = y - sy, len = std::sqrt(dx * dx + dy * dy);
    float const climbDist = std::min(60.0f, len * 0.2f);
    float descDist = std::min(80.0f, len * 0.25f);
    float const ux = dx / len, uy = dy / len;
    // The ground samples are 25 yd apart, so a spire between two of them is under the cruise line
    // only by chance (from the Stormwind flight master's tower to the harbor the line was refused from one
    // spot and clear from another 2.5 yd away). A blocked line is tried one and two clearances higher before
    // the leg is refused, within the same 400 yd ceiling. A line under the models is tried up to that ceiling, and keeps
    // HEADROOM_YD of air over it.
    constexpr float HEADROOM_YD = 10.0f;
    uint32 const raises = under ? 9 : 2;
    float lastCruise = cruise;
    auto cruiseClear = [&](float ax, float ay, float bx, float by, float height)
    {
        return map->isInLineOfSight(ps, ax, ay, height, bx, by, height, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)
            && (!under || map->isInLineOfSight(ps, ax, ay, height + HEADROOM_YD, bx, by, height + HEADROOM_YD, LINEOFSIGHT_ALL_CHECKS,
                VMAP::ModelIgnoreFlags::Nothing));
    };
    bool clear = false;
    for (uint32 raise = 0; raise <= raises && !clear; ++raise)
    {
        float const tryCruise = maxGround + CLEARANCE * float(1 + raise);
        if (tryCruise - ceilingBase > 400.0f)
            break;
        lastCruise = tryCruise;
        if (cruiseClear(sx + ux * climbDist, sy + uy * climbDist, x - ux * descDist, y - uy * descDist, tryCruise))
        {
            clear = true;
            cruise = tryCruise;
        }
    }
    if (!clear)
    {
        // Where the highest tried cruise line is first blocked, and the surface there, for the refusal.
        float const ax = sx + ux * climbDist, ay = sy + uy * climbDist, bx = x - ux * descDist, by = y - uy * descDist;
        float const run = std::hypot(bx - ax, by - ay);
        uint32 const segs = std::max<uint32>(1, uint32(run / stepLen));
        for (uint32 i = 0; i < segs; ++i)
        {
            float const t0 = float(i) / float(segs), t1 = float(i + 1) / float(segs);
            float const x0 = ax + (bx - ax) * t0, y0 = ay + (by - ay) * t0, x1 = ax + (bx - ax) * t1, y1 = ay + (by - ay) * t1;
            if (cruiseClear(x0, y0, x1, y1, lastCruise))
                continue;
            float const top = map->GetHeight(ps, x1, y1, probeTop, true, probeDepth);
            plan.HasBlock = true;
            plan.BlockX = x1;
            plan.BlockY = y1;
            return fail(fmt::format("vmap obstacle on the cruise line (cruise {:.0f} over ground up to {:.0f}; blocked between "
                "({:.0f}, {:.0f}) and ({:.0f}, {:.0f}), surface there {:.0f})", lastCruise, maxGround, x0, y0, x1, y1, top));
        }
        plan.HasBlock = true;
        plan.BlockX = (sx + x) * 0.5f;
        plan.BlockY = (sy + y) * 0.5f;
        return fail(fmt::format("vmap obstacle on the cruise line (cruise {:.0f} over ground up to {:.0f})", lastCruise, maxGround));
    }
    // The climb from the start and the descent onto the target are straight lines too; a roof, a wall or a
    // ceiling across either is flown through (the descent onto Mortwake's Tower's top floor went through its roof).
    // From the body (1 yd up) at the ends on the ground.
    if (!map->isInLineOfSight(ps, sx, sy, sz + FLIGHT_BODY_LIFT_YD, sx + ux * climbDist, sy + uy * climbDist, cruise,
            LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        return fail("vmap obstacle on the climb");
    if (under && TerrainOnLine(map, ps, s, G3D::Vector3(sx + ux * climbDist, sy + uy * climbDist, cruise)))
        return fail("terrain on the climb");
    // A descent through a tree or a building beside the target is flown steeper, the way a player drops onto a spot
    // between them: half and a quarter of the run-in, each with the cruise line extended to it.
    {
        bool open = false;
        for (float const dd : { descDist, descDist * 0.5f, descDist * 0.25f })
        {
            if (map->isInLineOfSight(ps, x - ux * dd, y - uy * dd, cruise, x, y, z + FLIGHT_BODY_LIFT_YD, LINEOFSIGHT_ALL_CHECKS,
                    VMAP::ModelIgnoreFlags::Nothing)
                && (dd == descDist || map->isInLineOfSight(ps, x - ux * descDist, y - uy * descDist, cruise,
                    x - ux * dd, y - uy * dd, cruise, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing)))
            {
                descDist = dd;
                open = true;
                break;
            }
        }
        if (!open)
            return fail("vmap obstacle on the descent");
        if (under && TerrainOnLine(map, ps, G3D::Vector3(x - ux * descDist, y - uy * descDist, cruise), t))
            return fail("terrain on the descent");
    }

    plan.Ok = true;
    plan.Cruise = cruise;
    plan.Dist2d = len;
    std::vector<G3D::Vector3>& path = plan.Path;
    path.emplace_back(sx, sy, sz);
    path.emplace_back(sx + ux * climbDist, sy + uy * climbDist, cruise);
    path.emplace_back(x - ux * descDist, y - uy * descDist, cruise);
    path.emplace_back(x, y, z);

    for (size_t i = 1; i < path.size(); ++i)
        plan.Length += (path[i] - path[i - 1]).length();
    return plan;
}

BotTravelMgr::FlightPlan BotTravelMgr::PlanCoveredFlight(Map* map, PhaseShift const& ps, G3D::Vector3 const& s, G3D::Vector3 const& t,
    bool startCovered, bool targetCovered, float headYd)
{
    FlightPlan plan;
    auto fail = [&](std::string why)
    {
        plan.Refusal = std::move(why);
        return plan;
    };
    G3D::Vector3 const lift(0.0f, 0.0f, COVER_LEVEL_LIFT_YD);
    G3D::Vector3 const body(0.0f, 0.0f, FLIGHT_BODY_LIFT_YD);
    std::vector<G3D::Vector3> prefix = { s };
    G3D::Vector3 a = s;                 // where the middle leg starts
    bool aOnGround = true;
    std::string detail;
    if (startCovered)
    {
        std::string tally;
        std::vector<CoverGate> const exits = CoverGates(map, ps, s, std::atan2(t.y - s.y, t.x - s.x), headYd, tally);
        if (exits.empty())
            return fail(fmt::format("covered_exit: no heading has a clear level line out ({})", tally));
        CoverGate const& g = exits.front();
        prefix.push_back(s + lift);
        prefix.push_back(g.P);
        a = g.P;
        aOnGround = false;
        detail = fmt::format("exit ({:.1f}, {:.1f}, {:.1f}) heading {:.0f} at {:.0f} yd", g.P.x, g.P.y, g.P.z, g.HeadingDeg, g.Dist);
    }
    // The middle leg from a to b (b at the feet when it is a gate, the target on the ground otherwise): the direct line when
    // it is clear (the way a player flies low from one to the other), else the open climb/cruise/descend.
    auto middle = [&](G3D::Vector3 const& b, bool bOnGround, std::string& kind, std::string& why) -> std::vector<G3D::Vector3>
    {
        std::string const direct = DirectLineRefusal(map, ps, aOnGround ? a + body : a, bOnGround ? b + body : b, headYd);
        if (direct.empty())
        {
            kind = "direct";
            return { a, b };
        }
        FlightPlan const open = PlanOpenFlight(map, ps, a, b);
        if (open.Ok)
        {
            kind = "cruise";
            return open.Path;
        }
        why = fmt::format("direct: {}; cruise: {}", direct, open.Refusal);
        return {};
    };
    std::vector<G3D::Vector3> path;
    std::string kind;
    if (targetCovered)
    {
        std::string tally;
        std::vector<CoverGate> const entries = CoverGates(map, ps, t, std::atan2(a.y - t.y, a.x - t.x), headYd, tally);
        if (entries.empty())
            return fail(fmt::format("covered_entry: no heading has a clear level line in ({})", tally));
        std::string tried;
        for (CoverGate const& g : entries)
        {
            std::string why;
            std::vector<G3D::Vector3> const mid = middle(g.P, false, kind, why);
            if (mid.empty())
            {
                tried += fmt::format("{}h{:.0f}@{:.0f}: {}", tried.empty() ? "" : " | ", g.HeadingDeg, g.Dist, why);
                continue;
            }
            path = prefix;
            path.insert(path.end(), mid.begin() + 1, mid.end());
            path.push_back(t + lift);
            path.push_back(t);
            detail += fmt::format("{}entry ({:.1f}, {:.1f}, {:.1f}) heading {:.0f} at {:.0f} yd", detail.empty() ? "" : "; ",
                g.P.x, g.P.y, g.P.z, g.HeadingDeg, g.Dist);
            break;
        }
        if (path.empty())
            return fail(fmt::format("covered_entry: no entry point is reached from {} ({}; headings with no entry: {})",
                startCovered ? "the exit point" : "the start", tried, tally.empty() ? "none" : tally));
    }
    else
    {
        std::string why;
        std::vector<G3D::Vector3> const mid = middle(t, true, kind, why);
        if (mid.empty())
            return fail(fmt::format("covered_exit: the target is not reached from the exit point ({}; {})", detail, why));
        path = prefix;
        path.insert(path.end(), mid.begin() + 1, mid.end());
    }
    plan.Ok = true;
    plan.Shape = startCovered && targetCovered ? "covered_both" : (startCovered ? "covered_exit" : "covered_entry");
    plan.ShapeDetail = fmt::format("{}; middle {}", detail, kind);
    plan.Smooth = false;
    plan.Dist2d = std::hypot(t.x - s.x, t.y - s.y);
    plan.Path = std::move(path);
    for (size_t i = 0; i < plan.Path.size(); ++i)
    {
        plan.Cruise = std::max(plan.Cruise, plan.Path[i].z);
        if (i)
            plan.Length += (plan.Path[i] - plan.Path[i - 1]).length();
    }
    return plan;
}

bool BotTravelMgr::CutBackToOpenSky(Player* bot, G3D::Vector3 const& from, float x, float y, float z, float& ex, float& ey, float& ez,
    std::string& why, std::function<bool(float, float, float)> const& reject, bool walkRequired, bool wayOut) const
{
    // A candidate has open sky over it and a navmesh polygon under it: the top-down surface there is the ground (nothing
    // above it up to OPEN_SKY_YD: no roof, no arch, no overhang, no rib of a skeleton), is no building's interior
    // (IndoorColumn), and has a polygon. The leg's own approach line (target -> from, 2D) is searched first, up to
    // CUT_MAX_YD and never past the start; then the navmesh flood from the target's polygon (below); then, when the flood
    // has no target polygon or stops at its caps, the other headings around the target, ring by ring out to AROUND_MAX_YD,
    // the headings nearest the approach first in each ring, so the landing is the nearest qualifying point.
    constexpr float SAMPLE_YD = 2.0f;
    constexpr float CUT_MAX_YD = 40.0f;
    constexpr float AROUND_MAX_YD = 60.0f;
    constexpr float OPEN_SKY_YD = 40.0f;
    constexpr uint32 HEADINGS = 16;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const dx = from.x - x, dy = from.y - y;
    float const len = std::hypot(dx, dy);
    if (len < SAMPLE_YD)
    {
        why = "the bot is at the target";
        return false;
    }
    float const approach = std::atan2(dy, dx);
    float const approachYd = std::min(CUT_MAX_YD, len);
    // The terrain and the models load on the first height read, the navmesh tiles only with the map's grid: a target
    // beyond the grids the bot keeps loaded has no polygon to walk from until its grids load.
    constexpr float FLOOD_YD = 150.0f;
    map->LoadGridsInRange(x, y, FLOOD_YD);
    dtNavMeshQuery const* query = BotSteer::NavQuery(map, ps, x, y);
    // The open-sky point is where the target is walked from: a navmesh walk from it reaches the target (NORMAL),
    // or cut at PathGenerator's polygon cap and reached by the wider search. A hill over a cave (the Deadmines' portal cave under the hill at
    // trigger 78) has open sky and a polygon but no walk down: its corridor ends on the hill. At most WALK_CALLS walks on the
    // approach line and AROUND_WALK_CALLS on the other headings, at most HEADING_WALK_CALLS failed ones per heading (a
    // heading that leads onto a hill or a ledge with no walk down fails again further out).
    constexpr uint32 WALK_CALLS = 8;
    constexpr uint32 AROUND_WALK_CALLS = 16;
    constexpr uint32 HEADING_WALK_CALLS = 2;
    constexpr uint32 CUT_WALK_NODES = 8192;     // BotSteer's CAPPED_WAY_SEARCH_* budget
    constexpr uint32 CUT_WALK_POLYS = 2048;
    uint32 roofed = 0, indoor = 0, nopoly = 0, raised = 0, nowalk = 0, rejected = 0, walkCalls = 0, aroundWalkCalls = 0;
    std::array<uint32, HEADINGS> headingFails = {};
    auto tally = [&]()
    {
        return fmt::format("indoor {}, roofed {}, no poly {}, raised {}, rejected {}, no walk {}, walks {}", indoor, roofed, nopoly,
            raised, rejected, nowalk, walkCalls + aroundWalkCalls);
    };
    // Whether a walk leads to its end: NORMAL, or a corridor cut at PathGenerator's polygon cap whose end the wider search the
    // walker takes reaches too. A corridor under a roof is cut on its way up, and the roof is on no walk.
    auto const leads = [](PathGenerator const& walk, G3D::Vector3 const& start, G3D::Vector3 const& end) -> bool
    {
        if (walk.GetPathType() == PATHFIND_NORMAL)
            return true;
        return walk.GetPathType() == PATHFIND_INCOMPLETE && walk.GetPolyLength() >= MAX_PATH_LENGTH
            && walk.SearchLongPath(start, end, CUT_WALK_NODES, CUT_WALK_POLYS).Reached;
    };
    // A target whose piece of navmesh has no open sky over it is entered by a verified open-world link (`bot_nav_link` kind
    // `drop`, from -> to, or `walk`, from either mouth when two-way) whose far mouth lies on that piece: the far mouth
    // within FLOOD_YD of the target and a walk from it to the target. The landing is
    // this search's own answer for the link's near mouth (an open-sky point the near mouth is walked to from, since the near
    // mouth may itself lie on top of a model), and the walk takes the link from there (BotSteer PlanNavLink). One level
    // deep; only when walkRequired.
    // The links tried are appended to \a why either way.
    auto linkMouth = [&]() -> bool
    {
        static thread_local bool inLink = false;
        if (!walkRequired || wayOut || inLink || map->Instanceable())
            return false;
        std::string tried;
        float best = std::numeric_limits<float>::max();
        float bx = 0.0f, by = 0.0f, bz = 0.0f;
        auto tryLink = [&](BotNavLinks::Link const& link, G3D::Vector3 const& mouth, G3D::Vector3 const& foot)
        {
            if ((foot - G3D::Vector3(x, y, z)).length() > FLOOD_YD)
                return;
            PathGenerator walk(bot);
            walk.CalculatePath(foot.x, foot.y, foot.z, x, y, z, false);
            if (!leads(walk, foot, G3D::Vector3(x, y, z)))
            {
                tried += fmt::format("{}link{}:foot_walk:{}", tried.empty() ? "" : " ", link.Id, uint32(walk.GetPathType()));
                return;
            }
            float mx = 0.0f, my = 0.0f, mz = 0.0f;
            std::string sub;
            inLink = true;
            bool const ok = CutBackToOpenSky(bot, from, mouth.x, mouth.y, mouth.z, mx, my, mz, sub, reject, true);
            inLink = false;
            if (!ok)
            {
                tried += fmt::format("{}link{}:mouth:{}", tried.empty() ? "" : " ", link.Id, sub);
                return;
            }
            float const yd = (G3D::Vector3(mx, my, mz) - from).length();
            tried += fmt::format("{}link{}:ok:({:.1f}, {:.1f}, {:.1f}) {}", tried.empty() ? "" : " ", link.Id, mx, my, mz, sub);
            if (yd >= best)
                return;
            best = yd;
            bx = mx;
            by = my;
            bz = mz;
        };
        for (BotNavLinks::Link const& link : BotNavLinks::Copy(map->GetId()))
        {
            if (link.Kind != "drop" && link.Kind != "walk")
                continue;
            G3D::Vector3 const a(link.Ax, link.Ay, link.Az), b(link.Bx, link.By, link.Bz);
            tryLink(link, a, b);
            if (link.Bidirectional && link.Kind == "walk")
                tryLink(link, b, a);
        }
        if (best == std::numeric_limits<float>::max())
        {
            if (!tried.empty())
                why += fmt::format("; links: {}", tried);
            return false;
        }
        ex = bx;
        ey = by;
        ez = bz;
        why = fmt::format("the open-sky point of a link's near mouth onto the target's navmesh ({}); {}", tried, why);
        return true;
    };
    // Whether (px, py) qualifies; \a top receives its ground. \a k: the heading's index (0 the approach line).
    auto qualifies = [&](float px, float py, uint32 k, float& top) -> bool
    {
        top = BotSteer::TopSurface(map, ps, px, py, z);
        if (!(top > INVALID_HEIGHT))
            return false;
        if (BotSteer::IndoorColumn(map, ps, px, py, top))
        {
            ++indoor;
            return false;
        }
        if (!map->isInLineOfSight(ps, px, py, top + 0.5f, px, py, top + OPEN_SKY_YD, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
        {
            ++roofed;
            return false;
        }
        // The top surface is a roof, not the ground, when a floor at the target's own level lies more than
        // RAISED_YD under it (the Defias Hideout's doorway: 2 yd back the top was the roof at z 54.6 over the 43.2 floor,
        // and the bot that landed there could not walk down). The ground outside the door is the landing.
        constexpr float RAISED_YD = 4.0f;
        float const under = map->GetHeight(ps, px, py, z + RAISED_YD, true, MAX_FALL_DISTANCE);
        if (under > INVALID_HEIGHT && top - under > RAISED_YD)
        {
            ++raised;
            return false;
        }
        BotSteer::PolyHit const poly = BotSteer::NearestPoly(query, px, py, top, { 1.5f }, 2.0f);
        if (!poly.Found || std::fabs(poly.Z - top) > 2.0f)
        {
            ++nopoly;   // the top of an arch or a wall: no walk from it
            return false;
        }
        if (reject && reject(px, py, top))
        {
            ++rejected;
            return false;
        }
        if (!walkRequired)
            return true;
        uint32& calls = k ? aroundWalkCalls : walkCalls;
        if (calls >= (k ? AROUND_WALK_CALLS : WALK_CALLS) || headingFails[k] >= HEADING_WALK_CALLS)
        {
            ++nowalk;
            return false;
        }
        ++calls;
        PathGenerator walk(bot);
        G3D::Vector3 const target(x, y, z), point(px, py, top);
        G3D::Vector3 const& start = wayOut ? target : point;
        G3D::Vector3 const& end = wayOut ? point : target;
        walk.CalculatePath(start.x, start.y, start.z, end.x, end.y, end.z, false);
        if (!leads(walk, start, end))
        {
            ++nowalk;
            ++headingFails[k];
            return false;
        }
        return true;
    };
    for (float d = SAMPLE_YD; d <= approachYd; d += SAMPLE_YD)
    {
        float top = 0.0f;
        float const px = x + std::cos(approach) * d, py = y + std::sin(approach) * d;
        if (!qualifies(px, py, 0, top))
            continue;
        ex = px;
        ey = py;
        ez = top;
        why = fmt::format("{:.0f} yd back from ({:.1f}, {:.1f}, {:.1f}) on the approach line ({})", d, x, y, z, tally());
        return true;
    }
    // The walk out from under the cover: the navmesh is flooded from the target's own polygon by walk cost (Detour's
    // Dijkstra search, up to FLOOD_YD around the target and FLOOD_POLYS polygons), and the landing is the cheapest polygon
    // whose centroid has open sky: the top-down surface there is that polygon's floor (within FLOOD_FLOOR_YD), a clear line
    // from it up OPEN_SKY_YD, no building's interior and no no-fly area. The flood itself is the walk, so no path is built;
    // but the navmesh has one-way steps (a drop into a pool), so a landing also needs the target on the navmesh reached from
    // it: a second flood, up to FLOOD_POLYS polygons, that ends without the target's polygon has walked a closed piece, and
    // none of its polygons is a landing. Under an overhang or inside a throne room the top-down surface over the radial lines is the rock
    // above, while the floor leads out to open sky past them. A flood that ends below its caps without one has walked the
    // whole piece of navmesh the target stands on: the target is cut off and no landing walks to it.
    // A flood that stops at its caps without one (a cavern under a mountain, whose mouth lies farther than FLOOD_YD of walk
    // from the target), or at the circle's edge with the navmesh going on past it, is run again over WIDE_FLOOD_YD and WIDE_FLOOD_POLYS on a query of its own, whose node pool holds
    // that many polygons (the map's shared query holds 1024).
    // A piece with no open sky and no link onto it is flooded once more for a mouth under a high overhang (a cave's ledge
    // behind a waterfall, a rock arch far over it): there a model more than OPEN_SKY_YD over the floor is no roof, and the
    // polygon is a landing only with a clear level line from it out to open sky (CoverGates), so a high-ceilinged cavern
    // stays cut off. The line's headings are fixed: the answer does not depend on where the bot is. At most
    // OVERHANG_GATE_CHECKS polygons are asked for that line.
    constexpr uint32 OVERHANG_GATE_CHECKS = 64;
    constexpr int FLOOD_POLYS = 512;
    constexpr float WIDE_FLOOD_YD = 600.0f;
    constexpr int WIDE_FLOOD_POLYS = 8192;
    constexpr float FLOOD_FLOOR_YD = 3.0f;
    std::string floodTally = walkRequired ? "no navmesh" : "no flood (no walk required)";
    if (query && walkRequired)
    {
        dtQueryFilter filter;
        float const point[3] = { y, z, x };
        dtPolyRef startRef = 0;
        float startAt[3] = { 0.0f, 0.0f, 0.0f };
        for (float const box : { 3.0f, 10.0f })
        {
            float const extents[3] = { box, 4.0f, box };
            if (dtStatusSucceed(query->findNearestPoly(point, extents, &filter, &startRef, startAt)) && startRef)
                break;
            startRef = 0;
        }
        std::unordered_set<dtPolyRef> closed;
        // The polygon the landing stands on (beside a shelf's edge that is the one under the shelf's) and the point on it; 0
        // on a piece already found closed.
        auto const landingPoly = [&](dtNavMeshQuery const* q, float px, float py, float pz, float (&at)[3]) -> dtPolyRef
        {
            float const landing[3] = { py, pz, px }, box[3] = { 1.5f, 2.0f, 1.5f };
            dtPolyRef ref = 0;
            if (dtStatusFailed(q->findNearestPoly(landing, box, &filter, &ref, at)) || !ref || closed.contains(ref))
                return 0;
            return ref;
        };
        auto const leadsBack = [&](dtNavMeshQuery const* q, dtPolyRef ref, float const (&at)[3]) -> bool
        {
            constexpr float ANY_YD = 100000.0f;
            std::array<dtPolyRef, FLOOD_POLYS> reached;
            int count = 0;
            dtStatus const status = q->findPolysAroundCircle(ref, at, ANY_YD, &filter, reached.data(), nullptr, nullptr, &count, FLOOD_POLYS);
            if (dtStatusFailed(status) || count >= FLOOD_POLYS || dtStatusDetail(status, DT_BUFFER_TOO_SMALL)
                || dtStatusDetail(status, DT_OUT_OF_NODES) || std::find(reached.begin(), reached.begin() + count, startRef) != reached.begin() + count)
                return true;
            closed.insert(reached.begin(), reached.begin() + count);
            return false;
        };
        // Whether a polygon of the flood is linked to one the flood did not take: the circle ended it, not the piece's edge.
        auto const leavesCircle = [&](dtNavMeshQuery const* q, std::vector<dtPolyRef> const& polys, int count) -> bool
        {
            dtNavMesh const* const mesh = q->getAttachedNavMesh();
            std::unordered_set<dtPolyRef> const taken(polys.begin(), polys.begin() + count);
            for (int i = 0; i < count; ++i)
            {
                dtMeshTile const* tile = nullptr;
                dtPoly const* poly = nullptr;
                if (dtStatusFailed(mesh->getTileAndPolyByRef(polys[i], &tile, &poly)))
                    continue;
                for (unsigned int link = poly->firstLink; link != DT_NULL_LINK; link = tile->links[link].next)
                {
                    dtPolyRef const next = tile->links[link].ref;
                    dtMeshTile const* nextTile = nullptr;
                    dtPoly const* nextPoly = nullptr;
                    if (next && !taken.contains(next) && dtStatusSucceed(mesh->getTileAndPolyByRef(next, &nextTile, &nextPoly))
                        && filter.passFilter(next, nextTile, nextPoly))
                        return true;
                }
            }
            return false;
        };
        // One flood over \a radius and \a maxPolys on \a q: true with the landing in ex/ey/ez and \a why; \a capped tells
        // whether it stopped at its caps; its tally goes to floodTally. \a overhang: the landings under a high overhang.
        auto flood = [&](dtNavMeshQuery const* q, float radius, int maxPolys, bool& capped, bool overhang) -> bool
        {
            auto const started = std::chrono::steady_clock::now();
            std::vector<dtPolyRef> polys(maxPolys);
            std::vector<float> cost(maxPolys);
            int count = 0;
            dtStatus const status = q->findPolysAroundCircle(startRef, startAt, radius, &filter, polys.data(), nullptr, cost.data(),
                &count, maxPolys);
            capped = count >= maxPolys || dtStatusDetail(status, DT_BUFFER_TOO_SMALL) || dtStatusDetail(status, DT_OUT_OF_NODES)
                || leavesCircle(q, polys, count);
            std::vector<int> byCost(count);
            std::iota(byCost.begin(), byCost.end(), 0);
            std::sort(byCost.begin(), byCost.end(), [&](int a, int b) { return cost[a] < cost[b]; });
            float reach = 0.0f;
            for (int i = 0; i < count; ++i)
                reach = std::max(reach, cost[i]);
            uint32 fCovered = 0, fRoofed = 0, fIndoor = 0, fNoFly = 0, fRejected = 0, fClosed = 0, fNoGate = 0, gateChecks = 0;
            dtNavMesh const* const mesh = q->getAttachedNavMesh();
            int found = -1;
            float fx = 0.0f, fy = 0.0f, fz = 0.0f;
            for (int i : byCost)
            {
                dtMeshTile const* tile = nullptr;
                dtPoly const* poly = nullptr;
                if (dtStatusFailed(mesh->getTileAndPolyByRef(polys[i], &tile, &poly)) || !poly->vertCount
                    || poly->getType() != DT_POLYTYPE_GROUND)
                    continue;
                float centroid[3] = { 0.0f, 0.0f, 0.0f };
                for (uint8 v = 0; v < poly->vertCount; ++v)
                    dtVadd(centroid, centroid, &tile->verts[poly->verts[v] * 3]);
                dtVscale(centroid, centroid, 1.0f / float(poly->vertCount));
                float on[3] = { centroid[0], centroid[1], centroid[2] };
                if (dtStatusFailed(q->closestPointOnPoly(polys[i], centroid, on, nullptr)))
                    continue;
                float const px = on[2], py = on[0], floor = on[1];
                float const top = overhang
                    ? std::max(map->GetHeight(ps, px, py, floor + FLOOD_FLOOR_YD, true, 2.0f * FLOOD_FLOOR_YD), map->GetGridHeight(ps, px, py))
                    : BotSteer::TopSurface(map, ps, px, py, floor);
                if (!(top > INVALID_HEIGHT) || std::fabs(top - floor) > FLOOD_FLOOR_YD)
                {
                    ++fCovered;
                    continue;
                }
                if (BotSteer::IndoorColumn(map, ps, px, py, top, BotSteer::INDOOR_COLUMN_LANDING_YD))
                {
                    ++fIndoor;
                    continue;
                }
                if (!map->isInLineOfSight(ps, px, py, top + 0.5f, px, py, top + OPEN_SKY_YD, LINEOFSIGHT_ALL_CHECKS,
                        VMAP::ModelIgnoreFlags::Nothing))
                {
                    ++fRoofed;
                    continue;
                }
                if (AreaRefusesFlying(map, ps, px, py, top))
                {
                    ++fNoFly;
                    continue;
                }
                if (overhang)
                {
                    std::string gateTally;
                    if (gateChecks >= OVERHANG_GATE_CHECKS || (++gateChecks, CoverGates(map, ps, G3D::Vector3(px, py, top), 0.0f,
                        std::max(bot->GetCollisionHeight(), 2.0f), gateTally).empty()))
                    {
                        ++fNoGate;
                        continue;
                    }
                }
                float at[3] = { 0.0f, 0.0f, 0.0f };
                dtPolyRef const landingRef = wayOut ? 0 : landingPoly(q, px, py, top, at);
                if (!wayOut && !landingRef)
                {
                    ++fClosed;
                    continue;
                }
                if (reject && reject(px, py, wayOut ? floor : top))
                {
                    ++fRejected;
                    continue;
                }
                // The second flood comes last: it runs once per closed piece and once for the landing taken.
                if (!wayOut && !leadsBack(q, landingRef, at))
                {
                    ++fClosed;
                    continue;
                }
                found = i;
                fx = px;
                fy = py;
                fz = wayOut ? floor : top;
                break;
            }
            long long const us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - started).count();
            floodTally = fmt::format("{}flood {} polygons{} within {:.0f} yd, walk reach {:.0f} yd, covered {}, roofed {}, indoor {}, "
                "no-fly {}, no line out {}, no way back {}, rejected {}, {} us", overhang ? "high overhang " : floodTally.empty() ? "" : floodTally + "; wide ", count,
                capped ? " (capped)" : "", radius, reach, fCovered, fRoofed, fIndoor, fNoFly, fNoGate, fClosed, fRejected, us);
            if (found < 0)
                return false;
            ex = fx;
            ey = fy;
            ez = fz;
            why = fmt::format("{:.0f} yd of walk from ({:.1f}, {:.1f}, {:.1f}) by the navmesh flood ({}; approach line: {})",
                cost[found], x, y, z, floodTally, tally());
            return true;
        };
        if (!startRef)
            floodTally = "no target polygon";
        else
        {
            floodTally.clear();
            bool capped = false;
            if (flood(query, FLOOD_YD, FLOOD_POLYS, capped, false))
                return true;
            if (capped)
            {
                struct QueryFree { void operator()(dtNavMeshQuery* q) const { dtFreeNavMeshQuery(q); } };
                static thread_local std::unique_ptr<dtNavMeshQuery, QueryFree> wide(dtAllocNavMeshQuery());
                map->LoadGridsInRange(x, y, WIDE_FLOOD_YD);
                // The map's own query again: the grids just loaded may have added tiles to the mesh it is attached to.
                query = BotSteer::NavQuery(map, ps, x, y);
                if (wide && query && dtStatusSucceed(wide->init(query->getAttachedNavMesh(), WIDE_FLOOD_POLYS)))
                {
                    if (flood(wide.get(), WIDE_FLOOD_YD, WIDE_FLOOD_POLYS, capped, false))
                        return true;
                }
                else
                    floodTally += "; wide flood: no query";
            }
            if (!capped)
            {
                why = fmt::format("the target's navmesh is cut off from open sky: {} (approach line: {})", floodTally, tally());
                if (linkMouth())
                    return true;
                bool overhangCapped = false;
                if (flood(query, FLOOD_YD, FLOOD_POLYS, overhangCapped, true))
                    return true;
                why += fmt::format("; {}", floodTally);
                return false;
            }
        }
    }
    // The heading order: the approach line's neighbours first (+-1 step, +-2, ...), the opposite heading last; the
    // approach line itself (index 0) only past the part searched above.
    constexpr float STEP = 2.0f * float(M_PI) / float(HEADINGS);
    std::array<std::pair<uint32, float>, HEADINGS> order;
    order[0] = { 0, 0.0f };
    for (uint32 k = 1, n = 1; k < HEADINGS / 2; ++k)
    {
        order[n++] = { 2 * k - 1, STEP * float(k) };
        order[n++] = { 2 * k, -STEP * float(k) };
    }
    order[HEADINGS - 1] = { HEADINGS - 1, float(M_PI) };
    for (float d = SAMPLE_YD; d <= AROUND_MAX_YD; d += SAMPLE_YD)
        for (auto const& [k, off] : order)
        {
            if (k == 0 && d <= approachYd)
                continue;
            float const h = approach + off;
            float top = 0.0f;
            float const px = x + std::cos(h) * d, py = y + std::sin(h) * d;
            if (!qualifies(px, py, k, top))
                continue;
            ex = px;
            ey = py;
            ez = top;
            why = fmt::format("{:.0f} yd out from ({:.1f}, {:.1f}, {:.1f}) at {:+.0f} deg off the approach line ({})", d, x, y, z,
                off * 180.0f / float(M_PI), tally());
            return true;
        }
    why = fmt::format("no open-sky navmesh point within {:.0f} yd on the approach line nor {:.0f} yd around the target ({}; {})",
        approachYd, AROUND_MAX_YD, tally(), floodTally);
    return linkMouth();
}

bool BotTravelMgr::AtInteractLanding(Player* bot, float x, float y)
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    return flight && flight->InteractLanding && flight->Done && flight->LandedAtEnd && !flight->Refused
        && std::fabs(flight->X - x) < 1.0f && std::fabs(flight->Y - y) < 1.0f && !InAir(bot)
        && Distance3D(bot, flight->EndX, flight->EndY, flight->EndZ) <= FLIGHT_CUT_SHORT_YD;
}

bool BotTravelMgr::LandNearNpc(Player* bot, Creature const* npc, Creature const* threat, float rangeYd, float& ex, float& ey, float& ez,
    std::string& why) const
{
    // A candidate has open sky over it and a navmesh polygon under it, as CutBackToOpenSky's candidates do.
    constexpr float OPEN_SKY_YD = 40.0f;
    constexpr uint32 HEADINGS = 16;
    constexpr float STEP_YD = 1.5f;
    constexpr float MAX_RING_YD = 24.0f;
    Map* const map = bot->GetMap();
    PhaseShift const& ps = bot->GetPhaseShift();
    float const nx = npc->GetPositionX(), ny = npc->GetPositionY(), nz = npc->GetPositionZ();
    map->LoadGridsInRange(nx, ny, 60.0f);
    dtNavMeshQuery const* query = BotSteer::NavQuery(map, ps, nx, ny);
    float const reaches = npc->GetCombatReach() + bot->GetCombatReach();
    float bestThreatYd = -1.0f;
    uint32 tried = 0, inRange = 0;
    for (float r = STEP_YD; r <= MAX_RING_YD; r += STEP_YD)
        for (uint32 k = 0; k < HEADINGS; ++k)
        {
            float const a = float(k) * (2.0f * float(M_PI) / float(HEADINGS));
            float const px = nx + std::cos(a) * r, py = ny + std::sin(a) * r;
            float const top = map->GetHeight(ps, px, py, nz + 1.0f, true, 200.0f);
            if (!(top > INVALID_HEIGHT))
                continue;
            ++tried;
            // Unit::GetDistance: the 3D distance less both combat reaches, from the bot standing on the ground.
            float const d3 = std::sqrt(r * r + (top - nz) * (top - nz)) - reaches;
            if (d3 > rangeYd)
                continue;
            ++inRange;
            if (BotSteer::IndoorColumn(map, ps, px, py, top)
                || !map->isInLineOfSight(ps, px, py, top + 0.5f, px, py, top + OPEN_SKY_YD, LINEOFSIGHT_ALL_CHECKS, VMAP::ModelIgnoreFlags::Nothing))
                continue;
            BotSteer::PolyHit const poly = BotSteer::NearestPoly(query, px, py, top, { 1.5f }, 2.0f);
            if (!poly.Found || std::fabs(poly.Z - top) > 2.0f)
                continue;
            float const threatYd = std::hypot(px - threat->GetPositionX(), py - threat->GetPositionY());
            if (threatYd > bestThreatYd)
            {
                bestThreatYd = threatYd;
                ex = px;
                ey = py;
                ez = top;
            }
        }
    if (bestThreatYd < 0.0f)
    {
        why = fmt::format("no open-sky navmesh point within {:.1f} yd of entry {} ({} sampled, {} in range)", rangeYd, npc->GetEntry(), tried, inRange);
        return false;
    }
    why = fmt::format("{:.1f} yd from entry {} at ({:.1f}, {:.1f}, {:.1f}), {:.1f} yd from the threat ({} sampled, {} in range)",
        std::sqrt((ex - nx) * (ex - nx) + (ey - ny) * (ey - ny) + (ez - nz) * (ez - nz)), npc->GetEntry(), nx, ny, nz, bestThreatYd, tried, inRange);
    return true;
}

std::vector<Creature*> BotTravelMgr::AboveLevelThreats(Player* bot, float x, float y, float radius) const
{
    std::vector<Creature*> threats;
    int32 const maxAbove = sBotConfig->Questing.MaxTargetLevelDelta;
    if (maxAbove < 0)
        return threats;
    Map* const map = bot->GetMap();
    // A point beyond the grids the bot keeps loaded has no creatures until its grids load: unloaded reads as clear.
    map->LoadGridsInRange(x, y, radius);
    struct AboveLevel
    {
        Player const* Bot;
        int32 MaxAbove;
        bool operator()(Creature* c) const
        {
            return BotAggroMap::IsThreat(c, Bot, /*evading*/ true) && BotAggroMap::IsAboveLevel(c, Bot, MaxAbove);
        }
    } check{ bot, maxAbove };
    Trinity::CreatureListSearcher searcher(bot, threats, check);
    Cell::VisitGridObjects(x, y, map, searcher, radius);
    return threats;
}

std::vector<Creature*> BotTravelMgr::AllThreats(Player* bot, float x, float y, float radius) const
{
    std::vector<Creature*> threats;
    Map* const map = bot->GetMap();
    map->LoadGridsInRange(x, y, radius);
    struct AnyThreat
    {
        Player const* Bot;
        bool operator()(Creature* c) const { return BotAggroMap::IsThreat(c, Bot, /*evading*/ true); }
    } check{ bot };
    Trinity::CreatureListSearcher searcher(bot, threats, check);
    Cell::VisitGridObjects(x, y, map, searcher, radius);
    return threats;
}

Creature* BotTravelMgr::ThreatCovering(std::vector<Creature*> const& threats, Player const* bot, float x, float y, float z, float* reach,
    float* yd)
{
    Creature* nearest = nullptr;
    float nearestYd = 0.0f;
    G3D::Vector3 const p(x, y, z);
    for (Creature* c : threats)
    {
        // A creature evading home is judged where it will stand again.
        Position const at = c->IsInEvadeMode() ? c->GetHomePosition() : c->GetPosition();
        float lineYd = 0.0f;
        if (!BotAggroMap::CoversPoint(c, at, bot, p, lineYd) || (nearest && lineYd >= nearestYd))
            continue;
        nearest = c;
        nearestYd = lineYd;
    }
    if (nearest)
    {
        if (reach)
            *reach = BotAggroMap::Reach(nearest, bot);
        if (yd)
            *yd = nearestYd;
    }
    return nearest;
}

std::string BotTravelMgr::DescribeThreat(Creature const* c, Player const* bot, float reach, float yd)
{
    return fmt::format("entry {} spawn {} level {}, reach {:.1f} yd, at {:.1f} yd", c->GetEntry(), c->GetSpawnId(),
        c->GetLevelForTarget(bot), reach, yd);
}

bool BotTravelMgr::PointHeldAloft(Player const* bot, float x, float y, float z)
{
    constexpr float ALOFT_BOX_YD = 1.0f;
    constexpr float ALOFT_SEARCH_YD = 30.0f;
    constexpr float ALOFT_HOLD_YD = 1.0f;
    float const floor = BotSteer::NavFloorZ(bot->GetMap(), bot->GetPhaseShift(), x, y, z, ALOFT_BOX_YD, ALOFT_SEARCH_YD);
    if (std::isnan(floor) || z - floor <= FLOOR_YD)
        return false;
    float const held = bot->GetMap()->GetHeight(bot->GetPhaseShift(), x, y, z + 0.5f, true, 100.0f);
    return held > INVALID_HEIGHT && std::fabs(held - z) <= ALOFT_HOLD_YD;
}

bool BotTravelMgr::WaitsOutCast(Player const* bot)
{
    if (!bot->HasUnitState(UNIT_STATE_CASTING))
        return false;
    if (Spell const* generic = bot->GetCurrentSpell(CURRENT_GENERIC_SPELL); generic && generic->getState() != SPELL_STATE_FINISHED)
        return true;
    Spell const* channel = bot->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
    return !channel || !channel->GetSpellInfo()->IsMoveAllowedChannel() || channel->GetSpellInfo()->GetMaxDuration() >= 0;
}

bool BotTravelMgr::CanFlyByTravel(Player const* bot)
{
    return bot && sBotConfig->Travel.Flight.Enabled
        && (bot->HasSpell(SKYRIDING_BASICS_SPELL) || bot->GetSkillValue(SKILL_RIDING) >= 225);
}

uint32 BotTravelMgr::HostilesOnWalkLine(Player* bot, float x, float y, float z, std::string& who) const
{
    who.clear();
    Map* const map = bot->GetMap();
    float const sx = bot->GetPositionX(), sy = bot->GetPositionY(), sz = bot->GetPositionZ();
    float const dx = x - sx, dy = y - sy, dz = z - sz;
    float const len2 = dx * dx + dy * dy + dz * dz;
    // Every creature whose aggro radius (at most 45 yd, Creature::GetAttackDistance) can reach the line: around its
    // midpoint, half its length plus that.
    constexpr float MAX_AGGRO_YD = 45.0f;
    float const radius = std::sqrt(len2) * 0.5f + MAX_AGGRO_YD + 10.0f;
    struct AnyCreature
    {
        bool operator()(Creature* c) const { return c != nullptr; }
    } check;
    std::vector<Creature*> creatures;
    Trinity::CreatureListSearcher searcher(bot, creatures, check);
    Cell::VisitGridObjects(sx + dx * 0.5f, sy + dy * 0.5f, map, searcher, radius);

    struct Hit { float Line; uint32 Entry; uint64 Spawn; };
    std::vector<Hit> hits;
    uint32 notHostile = 0, notAggressive = 0, offLine = 0, atTarget = 0, offFloor = 0;
    for (Creature* c : creatures)
    {
        if (!c->IsAlive() || !c->IsInWorld() || c->IsInEvadeMode() || c->IsCivilian() || !c->IsVisible() || c->IsImmuneToPC()
            || c->HasUnitFlag(UnitFlags(UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_UNINTERACTIBLE)) || !c->IsHostileTo(bot) || c->IsNeutralToAll())
        {
            ++notHostile;
            continue;
        }
        if (!c->HasReactState(REACT_AGGRESSIVE))
        {
            ++notAggressive;
            continue;
        }
        float const cx = c->GetPositionX(), cy = c->GetPositionY(), cz = c->GetPositionZ();
        // The reach CanStartAttack tests (IsWithinDistInMap: the aggro radius, the creature's combat distance and both
        // combat reaches), and its height rule for a creature that cannot fly.
        float const reach = BotAggroMap::Reach(c, bot);
        if (reach <= 0.0f)
            continue;
        // The target lies among them: the flight lands there too, so it avoids nothing.
        if (c->GetExactDist(x, y, z) <= reach)
        {
            ++atTarget;
            continue;
        }
        // The walk's nearest point to the creature (2D), on the floor under the straight line there: the bot walks the
        // ground, not the chord between its two ends.
        float const len2d2 = dx * dx + dy * dy;
        float t = len2d2 > 0.0f ? ((cx - sx) * dx + (cy - sy) * dy) / len2d2 : 0.0f;
        t = std::clamp(t, 0.0f, 1.0f);
        float const px = sx + dx * t, py = sy + dy * t;
        float const flat = std::hypot(cx - px, cy - py);
        if (flat > reach)
        {
            ++offLine;
            continue;
        }
        float pz = sz + dz * t;
        float const floor = map->GetHeight(bot->GetPhaseShift(), px, py, pz + 5.0f, true, 50.0f);
        if (floor > INVALID_HEIGHT)
            pz = floor;
        float const line = std::sqrt(flat * flat + (cz - pz) * (cz - pz));
        if ((!c->CanFly() && std::fabs(cz - pz) - (c->GetCombatReach() + bot->GetCombatReach()) > CREATURE_Z_ATTACK_RANGE) || line > reach)
        {
            ++offFloor;
            continue;
        }
        hits.push_back({ line, c->GetEntry(), c->GetSpawnId() });
    }
    std::sort(hits.begin(), hits.end(), [](Hit const& a, Hit const& b) { return a.Line < b.Line; });
    for (size_t i = 0; i < hits.size() && i < 5; ++i)
        who += fmt::format("{}{} spawn {} at {:.1f} yd", i ? ", " : "", hits[i].Entry, hits[i].Spawn, hits[i].Line);
    // The verdict, with what each rule left out: the creatures searched, not hostile/attackable, not aggressive, whose
    // aggro reach covers the target, off the line (2D), off the line's floor (height).
    BotEvent("Travel", "flight", "walk_line").Bot(bot).Real("to_x", x).Real("to_y", y).Real("to_z", z).Real("yd", std::sqrt(len2))
        .UInt("creatures", uint32(creatures.size())).UInt("not_hostile", notHostile).UInt("not_aggressive", notAggressive)
        .UInt("at_target", atTarget).UInt("off_line", offLine).UInt("off_floor", offFloor).UInt("hostiles", uint32(hits.size()))
        .Str("who", who).Emit();
    return uint32(hits.size());
}

namespace
{
    /// The bot stands at a leg's launch point within this of it, and the walk there takes at most this long.
    constexpr float LAUNCH_ARRIVE_YD = 3.0f;
    constexpr uint32 LAUNCH_WALK_MS = 120000;

    /// A FindFlightGate search that finds nothing plans many flights: it is not run again for the leg's target for a while.
    bool GateSearchHeld(BotTravelFlightLeg const& leg)
    {
        constexpr uint32 GATE_NONE_RETRY_MS = 120000;
        return leg.GateNoneMs && getMSTimeDiff(leg.GateNoneMs, getMSTime()) < GATE_NONE_RETRY_MS;
    }

    bool LegIsTo(BotTravelFlightLeg const& leg, float x, float y)
    {
        return std::fabs(leg.X - x) < 1.0f && std::fabs(leg.Y - y) < 1.0f;
    }

    void SetLaunch(BotTravelFlightLeg& leg, G3D::Vector3 const& launch)
    {
        leg.Refused = true;
        leg.Launch = true;
        leg.LaunchX = launch.x;
        leg.LaunchY = launch.y;
        leg.LaunchZ = launch.z;
    }

    /// Travel.flight.leg how=fly, from the bot's position to the leg's target.
    BotEvent FlyLegEvent(Player* bot, float x, float y, float z, char const* result, char const* walkBlocked)
    {
        BotEvent ev("Travel", "flight", "leg");
        ev.Bot(bot).Str("how", "fly").Str("result", result)
            .Real("from_x", bot->GetPositionX()).Real("from_y", bot->GetPositionY()).Real("from_z", bot->GetPositionZ())
            .Real("to_x", x).Real("to_y", y).Real("to_z", z);
        if (walkBlocked)
            ev.Str("reason", "walk_blocked").Str("walk_blocked", walkBlocked).Real("min_dist", sBotConfig->Travel.Flight.MinDistance)
                .Real("dist2d", bot->GetExactDist2d(x, y)).Real("dist3d", bot->GetExactDist(x, y, z));
        return ev;
    }

    void EmitWalkToLaunch(Player* bot, BotTravelFlightLeg const& leg, float x, float y, float z, char const* walkBlocked,
        std::string const& why, std::string const& launchWhy)
    {
        FlyLegEvent(bot, x, y, z, "walk_to_launch", walkBlocked).Str("why", why)
            .Real("launch_x", leg.LaunchX).Real("launch_y", leg.LaunchY).Real("launch_z", leg.LaunchZ)
            .Real("launch_yd", bot->GetExactDist(leg.LaunchX, leg.LaunchY, leg.LaunchZ)).Str("launch", launchWhy).Emit();
    }

    /// TryStartMount's place rules at a point: outdoors by the core's test, in an area with ground mounts.
    bool MountablePlace(Map* map, PhaseShift const& ps, float x, float y, float z)
    {
        PositionFullTerrainStatus status;
        map->GetFullTerrainStatusForPosition(ps, x, y, z, status);
        AreaTableEntry const* area = sAreaTableStore.LookupEntry(status.areaId);
        return status.outdoors && (!area || area->GetMountFlags().HasFlag(AreaMountFlags::AllowGroundMounts));
    }
}

bool BotTravelMgr::FindFlightGate(Player* bot, G3D::Vector3 const& covered, G3D::Vector3 const& other, bool wayOut, G3D::Vector3& point,
    std::string& why, bool mountable) const
{
    // Each candidate is a whole flight plan; a refused one speaks for the ground around it.
    constexpr uint32 PLANS = 8;
    constexpr float SPACING_YD = 25.0f;
    uint32 const started = getMSTime();
    std::vector<G3D::Vector3> refused;
    std::string last;
    auto const blocked = [&](float px, float py, float pz)
    {
        G3D::Vector3 const p(px, py, pz);
        if (mountable && !MountablePlace(bot->GetMap(), bot->GetPhaseShift(), px, py, pz))
            return true;
        if (refused.size() >= PLANS || std::ranges::any_of(refused, [&](G3D::Vector3 const& r) { return (r - p).length() < SPACING_YD; }))
            return true;
        G3D::Vector3 const& from = wayOut ? p : other;
        G3D::Vector3 const& to = wayOut ? other : p;
        FlightPlan const plan = PlanFlightLine(bot, to.x, to.y, to.z, /*covered*/ true, &from);
        if (plan.Ok)
            return false;
        refused.push_back(p);
        last = plan.Refusal;
        return true;
    };
    std::string cut;
    bool const found = CutBackToOpenSky(bot, other, covered.x, covered.y, covered.z, point.x, point.y, point.z, cut, blocked,
        /*walkRequired*/ true, wayOut);
    why = fmt::format("{} ({} places refused{}{}, {} ms)", cut, refused.size(), last.empty() ? "" : ", the last: ", last,
        getMSTimeDiff(started, getMSTime()));
    return found;
}

bool BotTravelMgr::LaunchWalk(Player const* bot, float x, float y, float& lx, float& ly, float& lz) const
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    LaunchState const launch = GetLaunchState(bot, x, y);
    if (!flight || launch == LaunchState::None || launch == LaunchState::Expired)
        return false;
    lx = flight->LaunchX;
    ly = flight->LaunchY;
    lz = flight->LaunchZ;
    return true;
}

BotTravelMgr::LaunchState BotTravelMgr::GetLaunchState(Player const* bot, float x, float y) const
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    if (!flight || !flight->Launch || !LegIsTo(*flight, x, y))
        return LaunchState::None;
    if (getMSTimeDiff(flight->AtMs, getMSTime()) >= LAUNCH_WALK_MS)
        return LaunchState::Expired;
    return Distance3D(bot, flight->LaunchX, flight->LaunchY, flight->LaunchZ) > LAUNCH_ARRIVE_YD ? LaunchState::Walking : LaunchState::There;
}

void BotTravelMgr::EndLaunchWalk(Player* bot)
{
    Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight;
    if (!flight || !flight->Launch)
        return;
    flight->Launch = false;
    flight->GateNoneMs = std::max<uint32>(getMSTime(), 1);
}

bool BotTravelMgr::StartLaunchWalk(Player* bot, float x, float y, float z, char const* walkBlocked, float maxYd)
{
    if (!CanFlyByTravel(bot) || bot->GetLevel() < MOUNT_MIN_LEVEL || bot->IsInCombat() || bot->IsInFlight() || bot->GetTransport()
        || bot->GetVehicle() || bot->GetMap()->IsDungeon())
        return false;
    BotTravelState& state = StateFor(bot);
    if (!state.Flight)
        state.Flight.emplace();
    BotTravelState::FlightLeg& leg = *state.Flight;
    bool const sameTarget = LegIsTo(leg, x, y);
    if (sameTarget && GateSearchHeld(leg))
        return false;
    leg = BotTravelState::FlightLeg{ x, y, z, false, true, getMSTime(), x, y, z };
    std::string const why = fmt::format("the bot is indoors (area {}) and cannot mount", bot->GetAreaId());
    G3D::Vector3 const here(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    G3D::Vector3 launch;
    std::string launchWhy;
    if (!FindFlightGate(bot, here, G3D::Vector3(x, y, z), /*wayOut*/ true, launch, launchWhy, /*mountable*/ true))
    {
        leg.GateNoneMs = std::max<uint32>(getMSTime(), 1);
        FlyLegEvent(bot, x, y, z, "refused", walkBlocked).Str("why", fmt::format("{}; no launch point: {}", why, launchWhy)).Emit();
        NoteFlightRefused(bot, x, y);
        return false;
    }
    if (maxYd > 0.0f && (launch - here).length() > maxYd)
    {
        leg.GateNoneMs = std::max<uint32>(getMSTime(), 1);
        FlyLegEvent(bot, x, y, z, "refused", walkBlocked).Str("why", fmt::format("{}; the launch point is {:.0f} yd away, over {:.0f}: {}", why,
            (launch - here).length(), maxYd, launchWhy)).Emit();
        return false;
    }
    SetLaunch(leg, launch);
    EmitWalkToLaunch(bot, leg, x, y, z, walkBlocked, why, launchWhy);
    return true;
}

bool BotTravelMgr::TryFlyTo(Player* bot, float x, float y, float z, char const* walkBlocked, BotFlightInteract const* interact)
{
    if (!sBotConfig->Travel.Flight.Enabled || !bot->IsMounted())
        return false;
    if (bot->IsInFlight())   // A taxi ride (not IsFlying): the rider is mounted but the taxi moves it
        return false;
    // A passenger of a transport is carried by it; its leaving is the transport boarding driver's (a take-off).
    if (bot->GetTransport() || bot->GetVehicle())
        return false;

    BotTravelState& state = StateFor(bot);
    if (!state.Flight)
        state.Flight.emplace();
    BotTravelState::FlightLeg& leg = *state.Flight;
    bool sameTarget = std::fabs(leg.X - x) < 1.0f && std::fabs(leg.Y - y) < 1.0f;

    // One leg per bot, and more than one caller per tick can ask for a flight (two MoveToArriving
    // callers with different targets). A launched leg that is still in the air belongs to the call
    // that launched it: a short-target or other-target call must not overwrite it - the overwrite
    // (and the short call's reset to (0,0)) would cancel the flight every tick, so neither caller
    // would ever fly. The bot is moving under the spline; the other caller waits for the landing.
    // A launched leg is the only one with a target, Done and Refused both false (a short call
    // stores (0,0), a refusal sets Refused).
    bool const legLaunched = !leg.Done && !leg.Refused && (leg.X != 0.0f || leg.Y != 0.0f);
    if (legLaunched && (!bot->movespline->Finalized() || getMSTime() - leg.AtMs < 2000))
    {
        if (!sameTarget)
            return leg.Released && FliesLeg(bot) ? ReplaceFlightLeg(bot, x, y, z, walkBlocked, interact) : true;
        leg.Released = false;
    }
    // A leg that waits for the walk to its launch point is planned again there, or once the walk takes too long; that plan
    // looks for no other launch point.
    bool launchDone = false;
    if (sameTarget && leg.Launch)
    {
        if (Distance3D(bot, leg.LaunchX, leg.LaunchY, leg.LaunchZ) > LAUNCH_ARRIVE_YD && getMSTimeDiff(leg.AtMs, getMSTime()) < LAUNCH_WALK_MS)
            return false;
        if (bot->IsInCombat())
            return false;
        leg.Launch = false;
        launchDone = true;
        sameTarget = false;
    }
    // A blocked walk's flight is asked once per hop; a held refusal of this target (a short or not-worth leg)
    // does not answer it - it plans again with the walk's verdict.
    if (sameTarget && leg.Refused && walkBlocked)
        sameTarget = false;
    // Nor does a leg that is over answer it for a target on another floor (it landed on the mountain over a pass's floor),
    // or for a bot that has since left a target the leg ended at and finds the walk back blocked. A leg that ended at
    // another point (the open-sky point of a covered target) stays done: the walk in leads away from it.
    if (sameTarget && leg.Done && walkBlocked && (std::fabs(leg.Z - z) > FLOOR_YD
        || (std::hypot(leg.EndX - x, leg.EndY - y, leg.EndZ - z) <= FLOOR_YD && Distance3D(bot, x, y, z) > FLOOR_YD)))
        sameTarget = false;
    if (sameTarget && leg.Refused)
    {
        if (getMSTime() - leg.AtMs < leg.RetryMs)
            return false;
        sameTarget = false;                                // retry after 30 s
    }
    if (sameTarget && !leg.Done)
    {
        if (!bot->movespline->Finalized() || getMSTime() - leg.AtMs < 2000)
            return true;                                   // still in the air leg (the launch is queued a tick)
        leg.Done = true;
        leg.LandedAtEnd = Distance3D(bot, leg.EndX, leg.EndY, leg.EndZ) <= FLIGHT_CUT_SHORT_YD;
        EmitLanded(bot, leg.EndX, leg.EndY, leg.EndZ);
        if (FlightEndedDown(bot, leg.EndX, leg.EndY, leg.EndZ))
            bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
        return false;
    }
    // A leg that "landed" far from its target was cut short (a logout mid-flight - the forced relog
    // right after 66589 is accepted lands the bot on Stormwind Keep's roof, 546 yd short of the flight master's
    // tower). Done for that target would refuse every later flight to it and leave the bot to walk a route the
    // flight was chosen for; it plans again instead.
    // The bot-vs-target distances of a flight are 3D (Distance3D), as the air-vs-ride comparison is. A leg is cut
    // short only when the bot stands neither at the leg's own planned end (EndX/EndY/EndZ: the target, or the open-sky
    // point of a covered target) nor at the target: a leg that landed where it was planned to land is done for that target,
    // even under or over it - planned again it lands at the same place (with a blocked walk, a re-fly loop). A leg that
    // landed at its planned end stays done when the walk from there leads away (LandedAtEnd: the way into Jangolode Mine
    // from its open-sky point winds out to the mouth first, 100 yd and more from both, and a flight back would restart it).
    if (sameTarget && leg.Done && (leg.LandedAtEnd || Distance3D(bot, leg.EndX, leg.EndY, leg.EndZ) <= FLIGHT_CUT_SHORT_YD
        || Distance3D(bot, x, y, z) <= FLIGHT_CUT_SHORT_YD))
        return false;

    // No leg is launched in combat. The combat layer dismounts a bot to attack or cast (BotAI's attack,
    // BotRotationMgr's cast), and a dismount does not stop the launched spline: the bot flew on unmounted and fought
    // from the air at z 61 (SPELL_FAILED_LINE_OF_SIGHT) until the spline ended 116 yd short. Not a remembered
    // refusal - the leg is planned again once the fight is over. A leg already in the air is kept (above).
    if (bot->IsInCombat())
        return false;

    uint32 const gateNoneMs = std::fabs(leg.X - x) < 1.0f && std::fabs(leg.Y - y) < 1.0f ? leg.GateNoneMs : 0;
    leg = BotTravelState::FlightLeg{ x, y, z, false, false, getMSTime(), x, y, z };
    leg.GateNoneMs = gateNoneMs;

    float const minDist = sBotConfig->Travel.Flight.MinDistance;
    float const dist3d = Distance3D(bot, x, y, z);
    // A leg under the minimum, or one the air does not shorten, is still flown when the walk would take the bot
    // through hostile creatures that would attack it (HostilesOnWalkLine) - the way a player mounts at a door and flies
    // over the camp in front of it. The verdict is kept SHORT_LEG_CHECK_MS for the same target.
    constexpr uint32 SHORT_LEG_CHECK_MS = 1000;
    auto walkLineHostiles = [&](float tx, float ty, float tz, std::string& who) -> uint32
    {
        BotTravelState::ShortLegCheck& c = state.ShortLeg;
        uint32 const nowMs = getMSTime();
        if (c.AtMs && std::fabs(c.X - tx) < 1.0f && std::fabs(c.Y - ty) < 1.0f && getMSTimeDiff(c.AtMs, nowMs) < SHORT_LEG_CHECK_MS)
        {
            who = c.Who;
            return c.Hostiles;
        }
        c.X = tx;
        c.Y = ty;
        c.AtMs = nowMs;
        c.Hostiles = HostilesOnWalkLine(bot, tx, ty, tz, c.Who);
        who = c.Who;
        return c.Hostiles;
    };
    uint32 hostiles = 0;
    std::string hostilesWho;
    // A walk that cannot reach the point is flown at any distance (the PlanFlightLine checks below still hold).
    if (dist3d < minDist && !walkBlocked)
    {
        hostiles = walkLineHostiles(x, y, z, hostilesWho);
        if (!hostiles)
        {
            leg.X = leg.Y = 0.0f;                          // too short: not a remembered refusal
            return false;
        }
        leg.RetryMs = SHORT_LEG_CHECK_MS;
    }

    float const fromX = bot->GetPositionX(), fromY = bot->GetPositionY(), fromZ = bot->GetPositionZ();
    auto flyLeg = [&](char const* result) { return FlyLegEvent(bot, x, y, z, result, walkBlocked); };
    auto refuse = [&](char const* why)
    {
        leg.Refused = true;
        flyLeg("refused").Str("why", why).Emit();
        NoteFlightRefused(bot, x, y);
        // A flight that was cut short in the air (a scene, a stun) and cannot go on from there: with FLYING cleared, the
        // walk falls to the floor under the bot first (BotSteer's hover rule).
        if (bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING) && bot->movespline->Finalized())
            bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
        return false;
    };

    // A refused leg whose start has a roof over it is flown from the nearest open place the bot walks to, when the walk
    // there and the flight beat the ride (a blocked walk has no ride to beat).
    auto refuseOrLaunch = [&](FlightPlan const& refusedPlan, float tx, float ty, float tz, MountCapabilityEntry const* capability,
        std::string const& why)
    {
        if (!refusedPlan.StartCovered || launchDone || !capability || !(capability->Flags & MOUNT_CAPABILITY_FLAG_FLYING)
            || GateSearchHeld(leg))
            return refuse(why.c_str());
        G3D::Vector3 launch;
        std::string launchWhy;
        if (!FindFlightGate(bot, G3D::Vector3(fromX, fromY, fromZ), G3D::Vector3(tx, ty, tz), /*wayOut*/ true, launch, launchWhy))
        {
            leg.GateNoneMs = std::max<uint32>(getMSTime(), 1);
            return refuse(fmt::format("{}; no launch point: {}", why, launchWhy).c_str());
        }
        float const walkYd = Distance3D(bot, launch.x, launch.y, launch.z);
        float const airYd = (G3D::Vector3(tx, ty, tz) - launch).length();
        float const run = std::max(bot->GetSpeed(MOVE_RUN), MIN_RUN_SPEED);
        float const air = std::max(sBotConfig->Travel.Flight.Speed, MIN_RUN_SPEED);
        if (walkYd <= LAUNCH_ARRIVE_YD || (!walkBlocked && (airYd < minDist || walkYd / run + airYd / air >= dist3d / run)))
            return refuse(fmt::format("{}; its launch point ({:.1f}, {:.1f}, {:.1f}) is {:.0f} yd away and the flight from it {:.0f} yd, "
                "no gain over the ride", why, launch.x, launch.y, launch.z, walkYd, airYd).c_str());
        SetLaunch(leg, launch);
        EmitWalkToLaunch(bot, leg, x, y, z, walkBlocked, why, launchWhy);
        return false;
    };

    // Does the mount's capability resolve to a flying one *here*?
    // A mount summoned before the bot knew Skyriding (or in a ground-only area) carries a
    // ground capability; recompute it for the current place and skills first.
    auto currentCap = [&]() -> MountCapabilityEntry const*
    {
        MountCapabilityEntry const* found = nullptr;
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
            if (MountCapabilityEntry const* c = sMountCapabilityStore.LookupEntry(eff->GetAmountAsInt()))
                if (!found || (c->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
                    found = c;
        return found;
    };
    MountCapabilityEntry const* cap = currentCap();
    if (!cap || !(cap->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
    {
        bot->UpdateMountCapability();
        cap = currentCap();
    }
    // A flight only when it pays. The line is probed first (cheap, no mmaps); the
    // flight is flown only when it beats riding the leg at the bot's current mounted ground
    // speed (the 3D straight line = the ground lower bound). The warband cloud (BOT_MOUNT_SPELL) is
    // always flying-capable where flight is allowed, so there is no re-summon to count; a
    // non-flying capability here was refused above, with its id.
    // A target or a start under a roof is flown in or out level between its pillars (the covered shape).
    FlightPlan plan = PlanFlightLine(bot, x, y, z, /*covered*/ true);
    // A target inside a building (or on top of one), in a cave, or under a roof no covered shape flies in under, is walked into
    // from outside, the way a client lands at the door: the leg ends at the nearest point with open sky, a navmesh polygon
    // and a walk to the target (CutBackToOpenSky), when that is still a flight's distance away; none: refused, and the bot
    // rides.
    float endX = x, endY = y, endZ = z;
    bool entrance = false;
    std::string entranceWhy;
    if (!plan.Ok && (plan.TargetIndoors || plan.TargetCovered))
    {
        std::string why;
        G3D::Vector3 const here(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
        if (!CutBackToOpenSky(bot, here, x, y, z, endX, endY, endZ, why))
            return refuse(fmt::format("{}; {}", plan.Refusal, why).c_str());
        float const cutYd = Distance3D(bot, endX, endY, endZ);
        if (cutYd < minDist && !walkBlocked && !(hostiles = walkLineHostiles(endX, endY, endZ, hostilesWho)))
            return refuse(fmt::format("{}; its open-sky point ({:.1f}, {:.1f}, {:.1f}) is {:.0f} yd away, under the {:.0f} yd minimum",
                plan.Refusal, endX, endY, endZ, cutYd, minDist).c_str());
        plan = PlanFlightLine(bot, endX, endY, endZ, /*covered*/ true);
        // The nearest open-sky point may lie where no clear flight comes down: the next one that has one.
        if (!plan.Ok && !plan.StartCovered && !GateSearchHeld(leg))
        {
            G3D::Vector3 landing;
            std::string landingWhy;
            if (FindFlightGate(bot, G3D::Vector3(x, y, z), here, /*wayOut*/ false, landing, landingWhy))
            {
                if (FlightPlan other = PlanFlightLine(bot, landing.x, landing.y, landing.z, /*covered*/ true); other.Ok)
                {
                    plan = std::move(other);
                    endX = landing.x;
                    endY = landing.y;
                    endZ = landing.z;
                }
            }
            else
                leg.GateNoneMs = std::max<uint32>(getMSTime(), 1);
            why = landingWhy;
        }
        if (!plan.Ok)
            return refuseOrLaunch(plan, endX, endY, endZ, cap,
                fmt::format("to the open-sky point ({:.1f}, {:.1f}, {:.1f}): {}; {}", endX, endY, endZ, plan.Refusal, why));
        entrance = true;
        entranceWhy = why;
        leg.EndX = endX;
        leg.EndY = endY;
        leg.EndZ = endZ;
    }
    if (!plan.Ok)
        return refuseOrLaunch(plan, x, y, z, cap, plan.Refusal);
    if (!cap || !(cap->Flags & MOUNT_CAPABILITY_FLAG_FLYING))
    {
        AreaTableEntry const* here = sAreaTableStore.LookupEntry(bot->GetAreaId());
        bool const noFly = here && !here->GetMountFlags().HasFlag(AreaMountFlags::AllowFlyingMounts);
        return refuse(fmt::format("{}mount capability {} here is not a flying one (area {}, mountflags {})",
            noFly ? "no-fly area (mountflags lack AllowFlyingMounts): " : "", cap ? cap->ID : 0, bot->GetAreaId(),
            uint32(here ? here->GetMountFlags().AsUnderlyingType() : 0)).c_str());
    }
    // The landing stays outside the reach of every threat above the level delta (the reach CanStartAttack tests, with
    // its height rule): a bot set down inside one is attacked on landing by a creature it cannot fight. The leg lands
    // instead at the nearest open-sky navmesh point clear of them - one the target is walked to from first, else any -
    // or is refused naming the creature.
    std::string threatNamed, threatWhy, interactWhy;
    bool threatWalks = false;
    bool interactLanding = false;
    uint32 interactEntry = 0;
    float interactNpcYd = 0.0f, interactThreatYd = 0.0f;
    {
        // The aggro radius is at most 45 yd (Creature::GetAttackDistance), plus both combat reaches.
        constexpr float THREAT_SEARCH_YD = 80.0f;
        // CutBackToOpenSky searches up to its 150 yd navmesh flood around the target.
        constexpr float CLEAR_SEARCH_YD = 150.0f + THREAT_SEARCH_YD;
        // A landing inside the reach of BOT_FLIGHT_CAMP_COVER or more threats of any level is a landing in a camp: the
        // whole camp attacks on touchdown. The leg lands at the camp's edge instead, at the nearest open-sky point clear
        // of every threat, and the target layer pulls from there; without such a point it keeps its landing.
        constexpr uint32 BOT_FLIGHT_CAMP_COVER = 2;
        // The step's NPC counts as the target's when it stands within this of it (a guide point lies a few yards off the NPC).
        constexpr float INTERACT_NPC_AT_TARGET_YD = 40.0f;
        float reach = 0.0f, yd = 0.0f;
        std::vector<Creature*> const nearby = AboveLevelThreats(bot, endX, endY, THREAT_SEARCH_YD);
        Creature const* covering = ThreatCovering(nearby, bot, endX, endY, endZ, &reach, &yd);
        bool camp = false;
        if (!covering)
        {
            std::vector<Creature*> const pack = AllThreats(bot, endX, endY, THREAT_SEARCH_YD);
            uint32 covers = 0;
            G3D::Vector3 const end(endX, endY, endZ);
            for (Creature* c : pack)
            {
                float lineYd = 0.0f;
                if (BotAggroMap::CoversPoint(c, c->IsInEvadeMode() ? c->GetHomePosition() : c->GetPosition(), bot, end, lineYd))
                    ++covers;
            }
            if (covers >= BOT_FLIGHT_CAMP_COVER)
            {
                camp = true;
                covering = ThreatCovering(pack, bot, endX, endY, endZ, &reach, &yd);
            }
        }
        if (covering)
        {
            threatNamed = DescribeThreat(covering, bot, reach, yd);
            // A step that talks to an NPC standing inside the reach lands beside the NPC: a walk in across the reach is the
            // exposure that gets a bot killed, and the interaction needs only the range.
            if (interact && !camp)
            {
                Creature const* npc = nullptr;
                {
                    struct OfEntry
                    {
                        Player const* Bot;
                        std::vector<uint32> const* Entries;
                        bool operator()(Creature* c) const
                        {
                            return std::ranges::find(*Entries, c->GetEntry()) != Entries->end() && c->IsAlive() && c->InSamePhase(Bot);
                        }
                    } check{ bot, &interact->Entries };
                    std::vector<Creature*> found;
                    Trinity::CreatureListSearcher searcher(bot, found, check);
                    Cell::VisitGridObjects(x, y, bot->GetMap(), searcher, THREAT_SEARCH_YD);
                    float best = 0.0f;
                    for (Creature* c : found)
                    {
                        float const d = c->GetExactDist2d(x, y);
                        if (d <= INTERACT_NPC_AT_TARGET_YD && (!npc || d < best))
                        {
                            npc = c;
                            best = d;
                        }
                    }
                }
                float lx = 0.0f, ly = 0.0f, lz = 0.0f;
                if (npc && LandNearNpc(bot, npc, covering, interact->RangeYd, lx, ly, lz, interactWhy))
                {
                    FlightPlan landing = PlanFlightLine(bot, lx, ly, lz, /*covered*/ true);
                    if (landing.Ok)
                    {
                        plan = std::move(landing);
                        endX = lx;
                        endY = ly;
                        endZ = lz;
                        leg.EndX = endX;
                        leg.EndY = endY;
                        leg.EndZ = endZ;
                        leg.InteractLanding = true;
                        interactLanding = true;
                        interactEntry = npc->GetEntry();
                        interactNpcYd = bot->GetMap() ? std::max(0.0f, std::sqrt((lx - npc->GetPositionX()) * (lx - npc->GetPositionX())
                            + (ly - npc->GetPositionY()) * (ly - npc->GetPositionY()) + (lz - npc->GetPositionZ()) * (lz - npc->GetPositionZ()))) : 0.0f;
                        interactThreatYd = std::hypot(lx - covering->GetPositionX(), ly - covering->GetPositionY());
                    }
                    else
                        interactWhy = "its landing point: " + landing.Refusal;
                }
            }
            if (!interactLanding)
            {
                std::vector<Creature*> const threats = camp ? AllThreats(bot, x, y, CLEAR_SEARCH_YD) : AboveLevelThreats(bot, x, y, CLEAR_SEARCH_YD);
                auto const covered = [&](float px, float py, float pz) { return ThreatCovering(threats, bot, px, py, pz) != nullptr; };
                G3D::Vector3 const here(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
                float cx = 0.0f, cy = 0.0f, cz = 0.0f;
                std::string walkWhy, anyWhy;
                threatWalks = CutBackToOpenSky(bot, here, x, y, z, cx, cy, cz, walkWhy, covered, true);
                if (threatWalks)
                    threatWhy = walkWhy;
                else if (CutBackToOpenSky(bot, here, x, y, z, cx, cy, cz, anyWhy, covered, false))
                    threatWhy = fmt::format("{} (no walk to the target: {})", anyWhy, walkWhy);
                else if (camp)
                    threatNamed.clear();
                else
                    return refuse(fmt::format("the landing ({:.1f}, {:.1f}, {:.1f}) is inside the reach of {}, and no open-sky navmesh "
                        "point is clear of the threats above the level delta: {}; {}", endX, endY, endZ, threatNamed, walkWhy, anyWhy).c_str());
                if (!threatNamed.empty())
                {
                    FlightPlan clear = PlanFlightLine(bot, cx, cy, cz, /*covered*/ true);
                    if (!clear.Ok)
                        return refuse(fmt::format("the landing ({:.1f}, {:.1f}, {:.1f}) is inside the reach of {}; to its clear point ({:.1f}, "
                            "{:.1f}, {:.1f}): {}", endX, endY, endZ, threatNamed, cx, cy, cz, clear.Refusal).c_str());
                    plan = std::move(clear);
                    endX = cx;
                    endY = cy;
                    endZ = cz;
                    leg.EndX = endX;
                    leg.EndY = endY;
                    leg.EndZ = endZ;
                    if (camp)
                        threatNamed = "camp: " + threatNamed;
                }
            }
        }
    }
    {
        float const flySpeed = std::max(sBotConfig->Travel.Flight.Speed, MIN_RUN_SPEED);
        float const airSeconds = plan.Length / flySpeed;
        float const rideSeconds = Distance3D(bot, endX, endY, endZ) / std::max(bot->GetSpeed(MOVE_RUN), MIN_RUN_SPEED);
        if (airSeconds >= rideSeconds && !walkBlocked && !hostiles && !(hostiles = walkLineHostiles(endX, endY, endZ, hostilesWho)))
        {
            flyLeg("not_worth").Real("air_s", airSeconds).Real("ride_s", rideSeconds).Emit();
            leg.Refused = true;
            return false;
        }
    }
    std::vector<G3D::Vector3> const& path = plan.Path;
    float const cruise = plan.Cruise, len = plan.Dist2d;

    {
        BotEvent ev = flyLeg("launched");
        ev.Real("dist", len).Real("cruise_z", cruise).UInt("capability", cap->ID).Str("shape", plan.Shape);
        if (!plan.ShapeDetail.empty())
            ev.Str("shape_detail", plan.ShapeDetail).UInt("points", uint32(path.size())).Real("length", plan.Length);
        if (hostiles)
            ev.UInt("walk_hostiles", hostiles).Str("walk_hostiles_who", hostilesWho).Real("min_dist", minDist);
        if (interactLanding)
            ev.Str("end", "interact_npc").Real("end_x", endX).Real("end_y", endY).Real("end_z", endZ).UInt("npc_entry", interactEntry)
                .Str("threat", threatNamed).Real("npc_yd", interactNpcYd).Real("threat_yd", interactThreatYd).Str("cut", interactWhy);
        else if (!threatNamed.empty())
            ev.Str("end", "threat_clear").Real("end_x", endX).Real("end_y", endY).Real("end_z", endZ).Str("threat", threatNamed)
                .Str("cut", threatWhy).Str("walks", threatWalks ? "yes" : "no");
        else if (entrance)
            ev.Str("end", "open_sky").Real("end_x", endX).Real("end_y", endY).Real("end_z", endZ).Str("cut", entranceWhy);
        ev.Emit();
    }
    float const flySpeed = std::max(sBotConfig->Travel.Flight.Speed, MIN_RUN_SPEED);
    // A player in the air carries MOVEMENTFLAG_FLYING (his client sets it on take-off); MoveSplineInit::SetFly sets
    // only the spline's flag, so without this the bot is IsFlying() false for the whole flight. The landing
    // (TryFlyTo / NoteArrival), Dismount and SetCanFly(false) clear it.
    bot->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    bool const smooth = plan.Smooth;
    // The flight ends before a closed door it would cross.
    std::vector<G3D::Vector3> flightPath = path;
    if (BotDoorRows::CutBotMove(bot, flightPath, "flight") == 2)
        return false;
    bot->GetMotionMaster()->LaunchMoveSpline([flightPath, flySpeed, smooth](Movement::MoveSplineInit& init)
    {
        init.MovebyPath(flightPath);
        init.SetFly();
        init.SetVelocity(flySpeed);
        if (smooth)
            init.SetSmooth();
    }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
    state.Stuck = BotTravelStuckPlace();
    return true;
}

bool BotTravelMgr::ReplaceFlightLeg(Player* bot, float x, float y, float z, char const* walkBlocked, BotFlightInteract const* interact)
{
    constexpr uint32 REPLACE_RETRY_MS = 10000;
    Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight;
    if (!flight)
        return false;
    BotTravelFlightLeg const old = *flight;
    if (ReplacementRefused(bot, x, y) && getMSTimeDiff(old.TriedMs, getMSTime()) < REPLACE_RETRY_MS)
        return true;
    // The plan starts from where the spline has carried the bot; the position is written only now and then on the way.
    if (!bot->movespline->Finalized())
    {
        Movement::Location const at = bot->movespline->ComputePosition();
        bot->UpdatePosition(at.x, at.y, at.z, at.orientation);
    }
    flight->Done = true;
    // From the air no leg is too short to fly: the alternative is a fall.
    if (TryFlyTo(bot, x, y, z, walkBlocked ? walkBlocked : "in_air", interact))
    {
        FlyLegEvent(bot, old.X, old.Y, old.Z, "replaced", nullptr).Real("by_x", x).Real("by_y", y).Real("by_z", z)
            .UInt("ms", getMSTimeDiff(old.AtMs, getMSTime())).Emit();
        return true;
    }
    BotTravelFlightLeg& leg = flight.emplace(old);
    leg.TriedX = x;
    leg.TriedY = y;
    leg.TriedMs = std::max<uint32>(getMSTime(), 1);
    return true;
}

void BotTravelMgr::FlyCourse(Player* bot, std::vector<G3D::Vector3> const& points)
{
    float const speed = std::max(sBotConfig->Travel.Flight.Speed, MIN_RUN_SPEED);
    bot->AddUnitMovementFlag(MOVEMENTFLAG_FLYING);
    bot->GetMotionMaster()->LaunchMoveSpline([points, speed](Movement::MoveSplineInit& init)
    {
        init.MovebyPath(points);
        init.SetFly();
        init.SetSmooth();
        init.SetVelocity(speed);
    }, 0, MOTION_PRIORITY_HIGHEST, EFFECT_MOTION_TYPE);
}

bool BotTravelMgr::MountFlies(Player* bot) const
{
    if (!bot || !bot->IsMounted())
        return false;
    auto flies = [bot]() -> bool
    {
        for (AuraEffect const* eff : bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED))
            if (MountCapabilityEntry const* c = sMountCapabilityStore.LookupEntry(eff->GetAmountAsInt()))
                if (c->Flags & MOUNT_CAPABILITY_FLAG_FLYING)
                    return true;
        return false;
    };
    if (flies())
        return true;
    bot->UpdateMountCapability();
    return flies();
}

void BotTravelMgr::Dismount(Player* bot, std::source_location const site)
{
    if (!bot)
        return;

    // A dismount during a TryFlyTo leg (MOVEMENTFLAG_FLYING with its spline still running; a taxi is
    // IsInFlight and not ours). The combat layer dismounts to attack or cast; the fly spline did not stop with the
    // mount, so the unmounted bot flew on and fought from the air (Fanley over Moonbrook, z 61,
    // SPELL_FAILED_LINE_OF_SIGHT, the leg ending 115 yd short). A player who dismounts in the air falls: the bot does too.
    bool const airLeg = bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING) && !bot->movespline->Finalized() && !bot->IsInFlight()
        && !bot->GetTransport() && !bot->GetVehicle();

    uint32 removedSpell = 0;
    if (bot->HasAuraType(SPELL_AURA_MOUNTED))
    {
        Unit::AuraEffectList const& mounted = bot->GetAuraEffectsByType(SPELL_AURA_MOUNTED);
        if (!mounted.empty())
            removedSpell = mounted.front()->GetId();
        // HandleAuraMounted's remove branch runs Dismount(), drops the capability speed aura and the flight capability
        bot->RemoveAurasByType(SPELL_AURA_MOUNTED);
    }
    else
        bot->Dismount();
    bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);

    BotEvent ev("Travel", "executor", "dismount");
    ev.Bot(bot).UInt("spell", removedSpell).Bool("in_air", airLeg)
        .Str("site", Trinity::StringFormat("{}:{}", std::string_view(site.file_name()).substr(std::string_view(site.file_name()).rfind('/') + 1), site.line()));
    if (airLeg)
    {
        float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
        float const ground = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bx, by, bz + 0.5f, true, 200.0f);
        // Over water the fall ends on the surface (BotSteer's fall rule).
        LiquidData liquid;
        ZLiquidStatus const liquidStatus = bot->GetMap()->GetLiquidStatus(bot->GetPhaseShift(), bx, by, bz, {}, &liquid,
            bot->GetCollisionHeight());
        float const land = liquidStatus != LIQUID_MAP_NO_WATER && ground > INVALID_HEIGHT && liquid.level > ground ? liquid.level : ground;
        if (land > INVALID_HEIGHT && bz - land > 0.5f)
            bot->GetMotionMaster()->LaunchMoveSpline([bx, by, land](Movement::MoveSplineInit& init)
            {
                init.MoveTo(bx, by, land, false);
                init.SetFall();
            }, 0, MOTION_PRIORITY_NORMAL, EFFECT_MOTION_TYPE);
        else
            bot->StopMoving();
        ev.Real("air_z", bz).Real("land_z", land);
        // The leg is over: TryFlyTo plans the target again (FLIGHT_CUT_SHORT_YD) once the bot rides again.
        sBotTravelMgr->EndFlightLeg(bot);
    }
    ev.Emit();
}

bool BotTravelMgr::OnFlightLeg(Player const* bot)
{
    return bot && (bot->IsMounted() || bot->HasAuraType(SPELL_AURA_MOUNTED)) && bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING)
        && !bot->IsInFlight() && !bot->GetTransport() && !bot->GetVehicle() && !bot->movespline->Finalized();
}

void BotTravelMgr::EndFlightLeg(Player* bot)
{
    if (Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight)
        flight->Done = true;
}

bool BotTravelMgr::LaunchedFlightTarget(Player const* bot, float& x, float& y)
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    if (!flight || flight->Done || flight->Refused || (flight->X == 0.0f && flight->Y == 0.0f))
        return false;
    x = flight->X;
    y = flight->Y;
    return true;
}

bool BotTravelMgr::LandedAtFlightEnd(Player const* bot, float x, float y)
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    return flight && FlewToFlightEnd(bot, x, y) && !InAir(bot)
        && Distance3D(bot, flight->EndX, flight->EndY, flight->EndZ) <= FLIGHT_CUT_SHORT_YD;
}

bool BotTravelMgr::FlewToFlightEnd(Player const* bot, float x, float y)
{
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    return flight && flight->Done && flight->LandedAtEnd && !flight->Refused && LegIsTo(*flight, x, y);
}

bool BotTravelMgr::FliesLeg(Player const* bot)
{
    if (!bot || !bot->IsMounted() || !bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING) || bot->IsInFlight() || bot->GetTransport()
        || bot->GetVehicle())
        return false;
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    return flight && !flight->Done && !flight->Refused && (flight->X != 0.0f || flight->Y != 0.0f)
        && (!bot->movespline->Finalized() || getMSTimeDiff(flight->AtMs, getMSTime()) < 2000);
}

bool BotTravelMgr::ReleaseFlightLeg(Player* bot, char const* why)
{
    Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight;
    if (!flight || !FliesLeg(bot))
        return CancelFlightLeg(bot, why);
    BotTravelFlightLeg& leg = *flight;
    if (leg.Released)
        return true;
    leg.Released = true;
    leg.TriedMs = 0;
    FlyLegEvent(bot, leg.X, leg.Y, leg.Z, "released", nullptr).Str("why", why ? why : "")
        .UInt("ms", getMSTimeDiff(leg.AtMs, getMSTime())).Emit();
    return true;
}

bool BotTravelMgr::ReplacementRefused(Player const* bot, float x, float y)
{
    constexpr float SAME_YD = 10.0f;        // a target that moves is asked for again only once it is somewhere else
    Optional<BotTravelState::FlightLeg> const& flight = StateFor(bot).Flight;
    return flight && flight->Released && flight->TriedMs && std::hypot(flight->TriedX - x, flight->TriedY - y) <= SAME_YD;
}

namespace
{
    constexpr float STUCK_PLACE_YD = 10.0f;             // the bot has not left the place within this of it
    constexpr uint32 STUCK_ISLAND_POLYS = 2048;         // a navmesh island larger than this is no closed place
    constexpr std::size_t STRANDED_TARGETS = 3;         // refused flights (or blocked walks) to this many different targets
    constexpr uint32 STRANDED_MS = 60000;

    G3D::Vector3 PlaceOf(Player const* bot) { return G3D::Vector3(bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ()); }

    /// The bot is still at \a place: near it, or elsewhere on the closed navmesh island it lies on.
    bool AtStuckPlace(Player* bot, BotTravelStuckPlace const& place)
    {
        if (!place.LastMs || place.Map != bot->GetMapId())
            return false;
        if (bot->GetExactDist(place.X, place.Y, place.Z) <= STUCK_PLACE_YD)
            return true;
        PathGenerator path(bot);
        PathGenerator::IslandFlood const island = path.FloodIsland(G3D::Vector3(place.X, place.Y, place.Z), STUCK_ISLAND_POLYS);
        return island.Complete && island.Polys.contains(path.PolyOf(PlaceOf(bot)));
    }

    void AddTarget(std::vector<std::pair<float, float>>& targets, float x, float y)
    {
        constexpr float SAME_YD = 10.0f;
        if (targets.size() < 8 && std::ranges::none_of(targets, [&](auto const& t) { return std::hypot(t.first - x, t.second - y) <= SAME_YD; }))
            targets.emplace_back(x, y);
    }

    /// Whatever holds the bot for a reason of its own.
    bool HeldElsewhere(Player* bot)
    {
        return !bot->IsAlive() || bot->IsInCombat() || bot->GetTransport() || bot->GetVehicle() || bot->IsBeingTeleported()
            || bot->GetMap()->Instanceable() || BotTravelMgr::InAir(bot);
    }
}

void BotTravelMgr::NoteStuck(Player* bot, bool flight, float x, float y)
{
    constexpr uint32 FAIL_GAP_MS = 5000;
    // A leg refused in the air says nothing about the ground under it.
    if (InAir(bot))
        return;
    BotTravelStuckPlace& place = StateFor(bot).Stuck;
    if (HeldElsewhere(bot))
    {
        place = BotTravelStuckPlace();
        return;
    }
    uint32 const now = std::max<uint32>(getMSTime(), 1);
    if (!AtStuckPlace(bot, place))
    {
        place = BotTravelStuckPlace();
        place.Map = bot->GetMapId();
        place.X = bot->GetPositionX();
        place.Y = bot->GetPositionY();
        place.Z = bot->GetPositionZ();
        place.LastMs = now;
    }
    place.FailMs += std::min(getMSTimeDiff(place.LastMs, now), FAIL_GAP_MS);
    place.LastMs = now;
    AddTarget(flight ? place.Flights : place.Walks, x, y);
}

bool BotTravelMgr::Stranded(Player* bot, std::string* detail, bool stalled)
{
    constexpr uint32 TEST_EVERY_MS = 30000;
    BotTravelStuckPlace& place = StateFor(bot).Stuck;
    if ((!stalled && place.FailMs < STRANDED_MS) || HeldElsewhere(bot) || !AtStuckPlace(bot, place))
        return false;
    uint32 const now = std::max<uint32>(getMSTime(), 1);
    if (!detail && place.TestedMs && getMSTimeDiff(place.TestedMs, now) < TEST_EVERY_MS)
        return place.Stranded;
    place.TestedMs = now;
    place.Stranded = false;

    G3D::Vector3 const here = PlaceOf(bot);
    PathGenerator path(bot);
    PathGenerator::IslandFlood const island = path.FloodIsland(here, STUCK_ISLAND_POLYS);
    dtNavMeshQuery const* const query = BotSteer::NavQuery(bot->GetMap(), bot->GetPhaseShift(), here.x, here.y);
    bool const offMesh = !query || !BotSteer::NearestPoly(query, here.x, here.y, here.z, { 3.0f }, 5.0f).Found;
    bool const noWalk = offMesh || island.Complete || place.Walks.size() >= STRANDED_TARGETS;

    // Flights the bot did not ask for make up the number of targets: one that starts is a way out.
    uint32 probes = 0;
    bool flightClear = false;
    bool const flies = CanFlyByTravel(bot);
    if (noWalk && flies)
    {
        constexpr float PROBE_YD = 200.0f;
        for (uint32 i = 0; i < 4 && place.Flights.size() + probes < STRANDED_TARGETS && !flightClear; ++i)
        {
            float const angle = float(i) * float(M_PI) / 2.0f;
            float const tx = here.x + std::cos(angle) * PROBE_YD, ty = here.y + std::sin(angle) * PROBE_YD;
            float const tz = bot->GetMap()->GetGridHeight(bot->GetPhaseShift(), tx, ty);
            if (tz <= INVALID_HEIGHT)
                continue;
            G3D::Vector3 launch;
            std::string why;
            flightClear = bot->IsOutdoors() ? PlanFlightLine(bot, tx, ty, tz, /*covered*/ true).Ok
                : FindFlightGate(bot, here, G3D::Vector3(tx, ty, tz), /*wayOut*/ true, launch, why, /*mountable*/ true);
            ++probes;
        }
    }
    place.Stranded = noWalk && (!flies || (!flightClear && place.Flights.size() + probes >= STRANDED_TARGETS));
    if (detail)
        *detail = fmt::format("failed for {} s at ({:.1f}, {:.1f}, {:.1f}): off the navmesh {}, closed island {} ({} polygons), walks blocked to {} "
            "targets, can fly {}, flights refused to {} targets and {} probes, a probe is clear {}", place.FailMs / IN_MILLISECONDS, place.X, place.Y,
            place.Z, offMesh, island.Complete, island.Polys.size(), place.Walks.size(), flies, place.Flights.size(), probes, flightClear);
    return place.Stranded;
}

bool BotTravelMgr::CancelFlightLeg(Player* bot, char const* why)
{
    if (!bot)
        return false;
    Optional<BotTravelState::FlightLeg>& flight = StateFor(bot).Flight;
    if (!flight || flight->Done || flight->Refused || (flight->X == 0.0f && flight->Y == 0.0f))
        return false;
    BotTravelState::FlightLeg& leg = *flight;
    leg.Done = true;
    leg.LandedAtEnd = false;
    // The leg's own spline (TryFlyTo sets MOVEMENTFLAG_FLYING with it); a taxi, a transport or a vehicle moves the bot
    // on its own. On death the core has already disabled the spline (StopOnDeath).
    bool const ours = bot->HasUnitMovementFlag(MOVEMENTFLAG_FLYING) && !bot->IsInFlight() && !bot->GetTransport() && !bot->GetVehicle();
    bool const splineRunning = !bot->movespline->Finalized();
    bool const stopped = ours && splineRunning;
    if (stopped)
        bot->StopMoving();
    // A player who gives up a flight is not left flying: with FLYING cleared, a walk from here falls to the floor under the
    // bot first (BotSteer's hover rule), and a flight to the new target sets it again on launch (TryFlyTo).
    if (ours)
        bot->RemoveUnitMovementFlag(MOVEMENTFLAG_FLYING);
    float const bx = bot->GetPositionX(), by = bot->GetPositionY(), bz = bot->GetPositionZ();
    float const floor = bot->GetMap()->GetHeight(bot->GetPhaseShift(), bx, by, bz + 0.5f, true, 200.0f);
    BotEvent ev("Travel", "flight", "leg");
    ev.Bot(bot).Str("how", "fly").Str("result", "cancelled").Str("why", why ? why : "")
        .Real("to_x", leg.X).Real("to_y", leg.Y).Real("to_z", leg.Z).Real("from_target_yd", Distance3D(bot, leg.X, leg.Y, leg.Z))
        .Real("x", bx).Real("y", by).Real("z", bz).UInt("ms", getMSTimeDiff(leg.AtMs, getMSTime()))
        .Bool("spline_stopped", stopped).Bool("was_flying", ours).Bool("alive", bot->IsAlive());
    if (floor > INVALID_HEIGHT)
        ev.Real("floor_z", floor).Real("above_floor_yd", bz - floor);
    ev.Emit();
    return true;
}
