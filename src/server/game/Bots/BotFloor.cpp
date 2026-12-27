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

#include "BotFloor.h"
#include "BotFloorRules.h"
#include "BotPerf.h"
#include "BotSteer.h"
#include "DetourNavMeshQuery.h"
#include "Map.h"
#include "MMapDefines.h"
#include "PathGenerator.h"
#include "Player.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace
{
    // A unit stands beside the polygon under it by the mesh's edge margin, and over or under it by the mesh's height error.
    constexpr float POLY_BOX_YD = 2.0f;
    constexpr float POLY_VERT_YD = 3.0f;
    // The search for the end from the start covers this much round the step, up to NEAR_POLYS polygons.
    constexpr float NEAR_SLACK_YD = 10.0f;
    constexpr int NEAR_POLYS = 64;

    struct Poly
    {
        dtPolyRef Ref = 0;
        std::array<float, 3> At{};
    };

    dtQueryFilter PlayerFilter()
    {
        dtQueryFilter filter;
        filter.setIncludeFlags(NAV_GROUND | NAV_WATER);
        filter.setExcludeFlags(0);
        return filter;
    }

    Poly PolyAt(dtNavMeshQuery const* query, dtQueryFilter const& filter, float x, float y, float z)
    {
        float const point[3] = { y, z, x };
        float const extents[3] = { POLY_BOX_YD, POLY_VERT_YD, POLY_BOX_YD };
        Poly poly;
        if (dtStatusFailed(query->findNearestPoly(point, extents, &filter, &poly.Ref, poly.At.data())) || !poly.Ref)
            return {};
        // Detour admits a polygon by its bounds: its closest point can lie outside the box.
        if (std::fabs(poly.At[1] - z) > POLY_VERT_YD || std::hypot(poly.At[0] - y, poly.At[2] - x) > POLY_BOX_YD)
            return {};
        return poly;
    }

    bool ReachedNear(dtNavMeshQuery const* query, dtQueryFilter const& filter, Poly const& from, Poly const& to, float radius)
    {
        std::array<dtPolyRef, NEAR_POLYS> found;
        int count = 0;
        query->findPolysAroundCircle(from.Ref, from.At.data(), radius, &filter, found.data(), nullptr, nullptr, &count, NEAR_POLYS);
        return std::find(found.begin(), found.begin() + count, to.Ref) != found.begin() + count;
    }

    PathGenerator::IslandFlood Flood(Player* bot, Poly const& poly)
    {
        PathGenerator path(bot);
        return path.FloodIsland(G3D::Vector3(poly.At[2], poly.At[0], poly.At[1]), BotFloorRules::CLOSED_PART_POLYS);
    }
}

char const* BotFloor::StepRefused(Player* bot, float x, float y, float z)
{
    if (!bot || !bot->GetMap() || !bot->GetMap()->IsDungeon() || bot->GetTransport() || bot->GetVehicle() || bot->IsFlying())
        return nullptr;
    BotPerf::Scope const scope(BotPerf::Id::FloorStep);
    dtNavMeshQuery const* const query = BotSteer::NavQuery(bot->GetMap(), bot->GetPhaseShift(), bot->GetPositionX(), bot->GetPositionY());
    if (!query)
        return nullptr;
    dtQueryFilter const filter = PlayerFilter();
    Poly const start = PolyAt(query, filter, bot->GetPositionX(), bot->GetPositionY(), bot->GetPositionZ());
    Poly const end = PolyAt(query, filter, x, y, z);

    BotFloorRules::Ends ends;
    ends.StartOnMesh = start.Ref != 0;
    ends.EndOnMesh = end.Ref != 0;
    ends.RunYd = bot->GetExactDist2d(x, y);
    ends.RiseYd = z - bot->GetPositionZ();
    if (start.Ref && end.Ref)
        ends.SamePart = start.Ref == end.Ref || ReachedNear(query, filter, start, end, ends.RunYd + NEAR_SLACK_YD);
    if (end.Ref && !ends.SamePart)
    {
        PathGenerator::IslandFlood const part = Flood(bot, end);
        ends.EndClosed = part.Ran && part.Complete;
        ends.SamePart = start.Ref && part.Polys.count(start.Ref);
        if (!ends.SamePart && !ends.EndClosed && start.Ref)
        {
            PathGenerator::IslandFlood const own = Flood(bot, start);
            ends.StartClosed = own.Ran && own.Complete;
        }
    }
    BotFloorRules::Step const step = BotFloorRules::JudgeStep(ends);
    return step == BotFloorRules::Step::Allowed ? nullptr : BotFloorRules::StepName(step);
}

char const* BotFloor::StepBeside(Player* bot, Unit const* target, float yd, float& x, float& y, float& z)
{
    constexpr float SIDES[] = { 0.0f, 1.05f, -1.05f, 2.1f, -2.1f, 3.14f };
    float const angle = target->GetAbsoluteAngle(bot);
    char const* first = nullptr;
    for (float const side : SIDES)
    {
        x = target->GetPositionX() + yd * std::cos(angle + side);
        y = target->GetPositionY() + yd * std::sin(angle + side);
        z = target->GetPositionZ();
        bot->UpdateAllowedPositionZ(x, y, z);
        char const* const refused = StepRefused(bot, x, y, z);
        if (!refused)
            return nullptr;
        if (!first)
            first = refused;
    }
    return first;
}

BotFloor::Ground BotFloor::GroundAt(Player* bot, float x, float y, float z)
{
    dtNavMeshQuery const* const query = BotSteer::NavQuery(bot->GetMap(), bot->GetPhaseShift(), x, y);
    if (!query)
        return Ground::Open;
    Poly const poly = PolyAt(query, PlayerFilter(), x, y, z);
    if (!poly.Ref)
        return Ground::None;
    PathGenerator::IslandFlood const part = Flood(bot, poly);
    return part.Ran && part.Complete ? Ground::Closed : Ground::Open;
}

bool BotFloor::DoorBetween(Player const* bot, Unit const* target)
{
    auto const at = [](Unit const* unit) { return G3D::Vector3(unit->GetPositionX(), unit->GetPositionY(), unit->GetPositionZ()); };
    return bot->GetMap()->GetClosedDoorOnSegment(bot->GetPhaseShift(), at(bot), at(target)) != nullptr;
}

bool BotFloor::SamePart(Player* bot, float ax, float ay, float az, float bx, float by, float bz)
{
    dtNavMeshQuery const* const query = BotSteer::NavQuery(bot->GetMap(), bot->GetPhaseShift(), ax, ay);
    if (!query)
        return true;
    dtQueryFilter const filter = PlayerFilter();
    Poly const a = PolyAt(query, filter, ax, ay, az);
    Poly const b = PolyAt(query, filter, bx, by, bz);
    return a.Ref && b.Ref && Flood(bot, a).Polys.count(b.Ref);
}
