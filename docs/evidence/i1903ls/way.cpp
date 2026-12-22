// Ways of BotPullApproach::Round over the dungeon's navmesh with stored creature places. Usage: way MMAPDIR MAP < cases
// case line: name fromX fromY fromZ toX toY toZ reach marginYd maxSteps radiusCut n (x y r)*n
#include "BotPullApproach.h"
#include "MMapDefines.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "DetourAlloc.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <cmath>
#include <chrono>
#include <cstdio>
int main(int c, char** v)
{
    std::string dir = v[1]; int map = atoi(v[2]);
    dtNavMesh mesh; char name[64]; snprintf(name, 64, "/%04d.mmap", map);
    std::ifstream f(dir + name, std::ios::binary); MmapNavMeshHeader h; f.read((char*)&h, sizeof h);
    if (!f || dtStatusFailed(mesh.init(&h.params))) { puts("no mesh"); return 1; }
    int tiles = 0; snprintf(name, 64, "%04d_", map);
    for (auto const& e : std::filesystem::directory_iterator(dir))
        if (e.path().filename().string().rfind(name, 0) == 0 && e.path().extension() == ".mmtile")
        {
            std::ifstream t(e.path(), std::ios::binary); MmapTileHeader th; t.read((char*)&th, sizeof th);
            unsigned char* d = (unsigned char*)dtAlloc(th.size, DT_ALLOC_PERM); t.read((char*)d, th.size);
            dtTileRef r = 0; if (dtStatusSucceed(mesh.addTile(d, th.size, DT_TILE_FREE_DATA, 0, &r))) ++tiles;
        }
    fprintf(stderr, "%d tiles\n", tiles);
    dtNavMeshQuery q; q.init(&mesh, 65535); dtQueryFilter filter; filter.setIncludeFlags(NAV_GROUND | NAV_WATER); filter.setExcludeFlags(0);
    BotPullApproach::FloorStep step = [&](BotPullApproach::Point from, BotPullApproach::Floor const& at, BotPullApproach::Point to, BotPullApproach::Floor& end)
    {
        float start[3] = { from.second, at.Z, from.first }; dtPolyRef ref = at.Ref;
        if (!ref) { float ext[3] = {3,5,3}, near[3]; if (dtStatusFailed(q.findNearestPoly(start, ext, &filter, &ref, near)) || !ref) return false; std::copy(near, near+3, start); }
        float goal[3] = { to.second, start[1], to.first }, reached[3]; dtPolyRef vis[32]; int n = 0;
        if (dtStatusFailed(q.moveAlongSurface(ref, start, goal, &filter, reached, vis, &n, 32)) || !n || std::hypot(reached[0]-goal[0], reached[2]-goal[2]) > 0.3f) return false;
        end.Ref = vis[n-1]; float hgt = start[1]; q.getPolyHeight(end.Ref, reached, &hgt); end.Z = hgt; return true;
    };
    std::string line;
    while (std::getline(std::cin, line))
    {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream s(line); std::string n; float fx, fy, fz, tx, ty, tz, reach, box; unsigned steps, k;
        s >> n >> fx >> fy >> fz >> tx >> ty >> tz >> reach >> box >> steps >> k;
        std::vector<BotPullApproach::Threat> th; std::vector<float> aggro;
        for (unsigned i = 0; i < k; ++i) { float x, y, r; s >> x >> y >> r; th.push_back({ x, y, r + 2.0f, i }); aggro.push_back(r); }
        th = BotPullApproach::Spared(BotPullApproach::Eased(th, aggro, { fx, fy }, { tx, ty }), 0.75f, { fx, fy }, { tx, ty });
        BotPullApproach::RoundConfig cfg; cfg.MarginYd = box; if (getenv("STRETCH")) cfg.MaxStretch = atof(getenv("STRETCH")); cfg.MaxSteps = steps; cfg.ReachYd = reach;
        auto t0=std::chrono::steady_clock::now(); auto w = BotPullApproach::Round({ fx, fy }, fz, { tx, ty }, th, step, cfg);
        double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
        printf("%s box %.0f steps<=%u: %s, %u steps, %.0f yd:", n.c_str(), box, steps, w.Found ? "FOUND" : "none", w.Steps, w.Length);
        fprintf(stderr,"%.1f ms\n",ms); for (auto const& p : w.Waypoints) printf(" (%.0f,%.0f,%.0f)", p.X, p.Y, p.Z);
        puts("");
    }
}
