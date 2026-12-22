// ways.cpp: BotPullApproach::Round, Eased and Plans on one map's own navmesh and vmaps, without a server. Built by ways.sh.
// ways DATA MAP; stdin, one search a line:
//   MODE REACH MARGIN SPARE INSIDE x y z X Y Z n {x y aggro}   MODE new | old (the search before this slice, when built in)
// MODE legs: the way of `new`, searched with `Walks`, and after its waypoints `| w`: how many of its legs the pathfinder (findPath, findStraightPath, as PathGenerator walks
// to a waypoint) leads into a disk with half the margin or by a detour
// -> found length_yd steps us entered(,) waypoints(x:y:z ...)
#include "BotPullApproach.h"
#ifdef WITH_OLD
#include "BotPullApproachOld.h"
#endif
#include "DetourNavMeshQuery.h"
#include "MMapDefines.h"
#include "MMapManager.h"
#include "ModelIgnoreFlags.h"
#include "VMapFactory.h"
#include "VMapManager.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <sstream>
namespace N = BotPullApproach;
int main(int argc, char** argv)
{
    std::string const base = std::string(argv[1]) + "/";
    uint32 const map = std::stoul(argv[2]);
    VMAP::VMapManager* const vm = VMAP::VMapFactory::createOrGetVMapManager();
    vm->setEnableLineOfSightCalc(true);
    MMAP::MMapManager* const mm = MMAP::MMapManager::instance();
    mm->InitializeThreadUnsafe({ { map, {} } });
    for (uint32 x = 18; x < 30; ++x)
        for (uint32 y = 36; y < 50; ++y)
        {
            vm->loadMap(base + "vmaps", map, x, y);
            mm->loadMap(base, map, 0, x, y);
        }
    mm->loadMapInstance(base, map, map, 0);
    dtNavMeshQuery const* const query = mm->GetNavMeshQuery(map, map, 0);
    dtQueryFilter filter;
    filter.setIncludeFlags(NAV_GROUND | NAV_WATER);
    // the same step as NavStep of BotPullApproachOrders.cpp
    auto const walk = [&](float fx, float fy, float z, uint64 mark, float tx, float ty, float& endZ, uint64& endRef)
    {
        float start[3] = { fy, z, fx };
        dtPolyRef ref = mark;
        if (!ref)
        {
            float const extents[3] = { 3.0f, 5.0f, 3.0f };
            float nearest[3];
            if (dtStatusFailed(query->findNearestPoly(start, extents, &filter, &ref, nearest)) || !ref)
                return false;
            std::copy(nearest, nearest + 3, start);
        }
        float const goal[3] = { ty, start[1], tx };
        float reached[3];
        dtPolyRef visited[32];
        int count = 0;
        if (dtStatusFailed(query->moveAlongSurface(ref, start, goal, &filter, reached, visited, &count, 32)) || !count
            || std::hypot(reached[0] - goal[0], reached[2] - goal[2]) > 0.3f)
            return false;
        endRef = visited[count - 1];
        endZ = start[1];
        query->getPolyHeight(endRef, reached, &endZ);
        return true;
    };
    auto const refused = [&](N::WalkPoint const& f, N::WalkPoint const& t, std::vector<N::Threat> const& threats)
    {
        float const a[3] = { f.Y, f.Z, f.X }, b[3] = { t.Y, t.Z, t.X }, extents[3] = { 3.0f, 5.0f, 3.0f };
        dtPolyRef ra = 0, rb = 0, polys[74];
        float na[3], nb[3], points[74 * 3];
        int n = 0, count = 0;
        query->findNearestPoly(a, extents, &filter, &ra, na);
        query->findNearestPoly(b, extents, &filter, &rb, nb);
        if (!ra || !rb || dtStatusFailed(query->findPath(ra, rb, na, nb, &filter, polys, &n, 74)) || !n || polys[n - 1] != rb)
            return true;
        query->findStraightPath(na, nb, polys, n, points, nullptr, nullptr, &count, 74);
        float length = 0.0f;
        for (int i = 0; i + 1 < count; ++i)
        {
            N::Point const p{ points[i * 3 + 2], points[i * 3] }, q{ points[i * 3 + 5], points[i * 3 + 3] };
            length += std::hypot(std::hypot(q.first - p.first, q.second - p.second), points[i * 3 + 4] - points[i * 3 + 1]);
            if (N::FirstOnSegment(p, q, threats) >= 0)
                return true;
        }
        return length > std::hypot(t.X - f.X, t.Y - f.Y) * 1.6f + 8.0f;
    };
    std::string line;
    while (std::getline(std::cin, line))
    {
        std::istringstream in(line);
        std::string mode;
        float reach, margin, spare, inside, a[6];
        std::size_t n = 0;
        in >> mode >> reach >> margin >> spare >> inside;
        for (float& f : a)
            in >> f;
        in >> n;
        std::vector<N::Threat> threats(n);
        std::vector<float> aggro(n);
        for (std::size_t i = 0; i < n; ++i)
        {
            in >> threats[i].X >> threats[i].Y >> aggro[i];
            threats[i].Radius = aggro[i] + margin;
        }
        N::Point const from{ a[0], a[1] }, to{ a[3], a[4] };
        threats = N::Eased(threats, aggro, from, to);
        std::vector<N::Threat> kept(n);
        for (std::size_t i = 0; i < n; ++i)
            kept[i] = { threats[i].X, threats[i].Y, aggro[i] + N::KeptMargin(margin), 0 };
        kept = N::Eased(kept, aggro, from, to);
        if (spare > 0.0f)
            threats = N::Spared(threats, spare, from, to);
        float best = 1e9f;
        std::ostringstream out;
        for (int turn = 0; turn < 3; ++turn)
        {
            out.str("");
            auto const begin = std::chrono::steady_clock::now();
            auto const took = [&] { best = std::min(best, std::chrono::duration<float, std::micro>(std::chrono::steady_clock::now() - begin).count()); };
            if (mode != "old")
            {
                N::RoundConfig config;
                config.InsideCost = inside;
                config.ReachYd = reach;
                config.Sees = [&](N::Point p, N::Floor const& floor)
                    { return vm->isInLineOfSight(map, p.first, p.second, floor.Z + 2.0f, a[3], a[4], a[5] + 2.0f, VMAP::ModelIgnoreFlags::Nothing); };
                if (mode == "legs")
                    config.Walks = [&](N::Point f, N::Floor const& at, N::Point t, N::Floor const& end)
                        { return !refused({ f.first, f.second, at.Z }, { t.first, t.second, end.Z }, kept); };
                N::RoundWay const way = N::Round(from, a[2], to, threats, [&](N::Point f, N::Floor const& at, N::Point t, N::Floor& end)
                    { return walk(f.first, f.second, at.Z, at.Ref, t.first, t.second, end.Z, end.Ref); }, config);
                took();
                out << way.Found << ' ' << way.Length << ' ' << way.Steps << " US ";
                for (uint32 const i : way.Entered) out << i << ',';
                out << "- ";
                for (N::WalkPoint const& p : way.Waypoints) out << p.X << ':' << p.Y << ':' << p.Z << ' ';
                if (mode == "legs")
                {
                    int whole = 0;
                    N::WalkPoint cur{ a[0], a[1], a[2] };
                    for (N::WalkPoint const& p : way.Waypoints)
                    {
                        whole += refused(cur, p, kept);
                        cur = p;
                    }
                    out << "| " << whole;
                }
            }
#ifdef WITH_OLD
            else
            {
                std::vector<BotPullApproachOld::Threat> old;
                for (N::Threat const& t : threats) old.push_back({ t.X, t.Y, t.Radius, 0 });
                BotPullApproachOld::RoundConfig config;
                config.InsideCost = inside;
                uint32 steps = 0;
                BotPullApproachOld::RoundWay const way = BotPullApproachOld::Round(from, a[2], to, old, [&](auto f, auto const& at, auto t, auto& end)
                    { ++steps; return walk(f.first, f.second, at.Z, at.Ref, t.first, t.second, end.Z, end.Ref); }, config);
                took();
                out << way.Found << ' ' << way.Length << ' ' << steps << " US ";
                for (uint32 const i : way.Entered) out << i << ',';
                out << "- ";
            }
#endif
        }
        std::string text = out.str();
        text.replace(text.find("US"), 2, std::to_string(int(best)));
        puts(text.c_str());
    }
}
