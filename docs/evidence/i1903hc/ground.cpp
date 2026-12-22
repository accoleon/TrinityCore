// ground.cpp: heights, sight lines and walking distances of one map from the server's own vmaps and mmaps, without a server.
// stdin lines:  s x y z x2 y2 z2 -> 1 when in sight (both ends 2 yd up);  h x y z -> the navmesh's height;  w x y z x2 y2 z2 -> yards walked, -1 without a complete way.
// Built with the worldserver's link line (ground.sh).  ground DATA MAP
#include "MMapManager.h"
#include "ModelIgnoreFlags.h"
#include "VMapFactory.h"
#include "VMapManager.h"
#include "MMapDefines.h"
#include "DetourCommon.h"
#include "DetourNavMeshQuery.h"
#include <cstdio>
#include <cmath>
#include <iostream>
#include <sstream>
int main(int argc, char** argv)
{
    std::string const base = std::string(argv[1]) + "/";
    uint32 const map = std::stoul(argv[2]);
    VMAP::VMapManager* const vm = VMAP::VMapFactory::createOrGetVMapManager();
    vm->setEnableLineOfSightCalc(true);
    vm->setEnableHeightCalc(true);
    MMAP::MMapManager* const mm = MMAP::MMapManager::instance();
    mm->InitializeThreadUnsafe({ { map, {} } });
    int v = 0, m = 0;
    for (uint32 x = 18; x < 30; ++x)
        for (uint32 y = 36; y < 50; ++y)
        {
            v += vm->loadMap(base + "vmaps", map, x, y) == VMAP::LoadResult::Success;
            m += mm->loadMap(base, map, 0, x, y) == MMAP::LoadResult::Success;
        }
    mm->loadMapInstance(base, map, map, 0);
    dtNavMeshQuery const* const query = mm->GetNavMeshQuery(map, map, 0);
    fprintf(stderr, "vmap tiles %d, mmap tiles %d, query %d\n", v, m, query != nullptr);
    std::string line;
    while (std::getline(std::cin, line))
    {
        std::istringstream in(line);
        char k = 0;
        float a[6] = {};
        in >> k;
        for (float& f : a)
            in >> f;
        if (k == 's')
            printf("%d\n", vm->isInLineOfSight(map, a[0], a[1], a[2] + 2.0f, a[3], a[4], a[5] + 2.0f, VMAP::ModelIgnoreFlags::Nothing));
        else if (k == 'h')
        {
            // the navmesh's height within 1 yd of the point and 8 yd of its height, -1000 without ground
            float const p[3] = { a[1], a[2], a[0] }, ext[3] = { 1.0f, 8.0f, 1.0f };
            dtQueryFilter filter;
            filter.setIncludeFlags(NAV_GROUND);
            dtPolyRef ref = 0;
            float np[3];
            bool const found = query && dtStatusSucceed(query->findNearestPoly(p, ext, &filter, &ref, np)) && ref && std::hypot(np[0] - p[0], np[2] - p[2]) < 1.0f;
            printf("%.2f\n", found ? np[1] : -1000.0f);
        }
        else if (k == 'w')
        {
            float const p[3] = { a[1], a[2], a[0] }, q[3] = { a[4], a[5], a[3] }, ext[3] = { 3.0f, 5.0f, 3.0f };
            dtQueryFilter filter;
            filter.setIncludeFlags(NAV_GROUND);
            dtPolyRef from = 0, to = 0;
            float np[3], nq[3];
            double yd = -1.0;
            if (query && dtStatusSucceed(query->findNearestPoly(p, ext, &filter, &from, np)) && dtStatusSucceed(query->findNearestPoly(q, ext, &filter, &to, nq)) && from && to)
            {
                dtPolyRef polys[512];
                int n = 0;
                float way[3 * 512];
                int c = 0;
                if (dtStatusSucceed(query->findPath(from, to, np, nq, &filter, polys, &n, 512)) && n && polys[n - 1] == to
                    && dtStatusSucceed(query->findStraightPath(np, nq, polys, n, way, nullptr, nullptr, &c, 512)) && c)
                {
                    yd = 0.0;
                    for (int i = 1; i < c; ++i)
                        yd += std::sqrt(dtVdistSqr(way + 3 * i, way + 3 * (i - 1)));
                }
            }
            printf("%.1f\n", yd);
        }
        else
            printf("?\n");
    }
}
