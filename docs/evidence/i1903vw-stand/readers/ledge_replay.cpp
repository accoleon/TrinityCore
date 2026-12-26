// ledge_replay.cpp DATADIR: the rule `BotFloorRules::LedgeOut` on the collision and navmesh files, at the places of two members on a raised spot under Poison Spear Volley.
#include "VMapManager.h"
#include "MMapManager.h"
#include "MMapDefines.h"
#include "DetourNavMeshQuery.h"
#include "../../../../src/server/game/Bots/BotFloorRules.h"
#include <cstdio>
#include <string>
#include <set>
#include <queue>
using namespace BotFloorRules;
static VMAP::VMapManager V; static MMAP::MMapManager M; static dtNavMeshQuery const* Q; static dtNavMesh const* N;
static dtQueryFilter Filter() { dtQueryFilter f; f.setIncludeFlags(NAV_GROUND | NAV_WATER); f.setExcludeFlags(0); return f; }
static float Ground(float x, float y, float z) { return V.getHeight(2825, x, y, z + 1.0f, 50.0f); }
static bool Los(float ax, float ay, float az, float bx, float by, float bz) { return V.isInLineOfSight(2825, ax, ay, az, bx, by, bz, VMAP::ModelIgnoreFlags::Nothing); }
static dtPolyRef Poly(float x, float y, float z, float* at)
{
    dtQueryFilter f = Filter(); float p[3] = { y, z, x }, e[3] = { 2, 3, 2 }; dtPolyRef r = 0;
    if (dtStatusFailed(Q->findNearestPoly(p, e, &f, &r, at)) || !r || std::fabs(at[1] - z) > 3 || std::hypot(at[0] - y, at[2] - x) > 2) return 0;
    return r;
}
static char const* Part(float x, float y, float z)
{
    float at[3]; dtPolyRef const s = Poly(x, y, z, at); if (!s) return "none";
    std::set<dtPolyRef> seen{ s }; std::queue<dtPolyRef> q; q.push(s);
    while (!q.empty() && seen.size() < CLOSED_PART_POLYS)
    {
        dtMeshTile const* t; dtPoly const* p; N->getTileAndPolyByRefUnsafe(q.front(), &t, &p); q.pop();
        for (unsigned l = p->firstLink; l != DT_NULL_LINK; l = t->links[l].next)
            if (dtPolyRef const r = t->links[l].ref; r && seen.insert(r).second) q.push(r);
    }
    return seen.size() >= CLOSED_PART_POLYS ? "open" : "closed";
}
static float Path(float ax, float ay, float az, float bx, float by, float bz)
{
    float a[3], b[3]; dtPolyRef const s = Poly(ax, ay, az, a), e = Poly(bx, by, bz, b); if (!s || !e) return -1;
    dtQueryFilter f = Filter(); dtPolyRef c[256]; int n = 0; Q->findPath(s, e, a, b, &f, c, &n, 256); if (!n || c[n - 1] != e) return -2;
    float w[256 * 3]; int k = 0; Q->findStraightPath(a, b, c, n, w, nullptr, nullptr, &k, 256); float d = 0;
    for (int i = 1; i < k; ++i) d += std::hypot(w[i * 3] - w[i * 3 - 3], w[i * 3 + 2] - w[i * 3 - 1]);
    return d;
}
struct Case { char const* Name; float X, Y, Z, R; std::vector<std::pair<float, float>> Circles; };
int main(int, char** v)
{
    std::string const dir = v[1];
    V.GetLiquidFlagsPtr = [](uint32) -> uint32 { return 0; }; V.IsVMAPDisabledForPtr = [](uint32, uint8) { return false; };
    V.InitializeThreadUnsafe({ { 2825, {} } }); M.InitializeThreadUnsafe({ { 2825, {} } });
    for (int x = 22; x <= 24; ++x) for (int y = 40; y <= 42; ++y)
        std::printf("tile %d %d vmap %d mmap %d\n", x, y, int(V.loadMap(dir + "/vmaps/", 2825, x, y)), int(M.loadMap(dir + "/", 2825, 0, x, y)));
    M.loadMapInstance(dir + "/", 2825, 2825, 0); Q = M.GetNavMeshQuery(2825, 2825, 0); N = M.GetNavMesh(2825, 0);
    if (!Q || !N) { std::puts("no navmesh"); return 1; }
    Case const cases[] = {
        { "circle of 6 yd", 4735.85f, -4864.55f, -25.177f, 7.5f, { { 4736.2f, -4883.0f }, { 4724.2f, -4869.9f }, { 4735.8f, -4864.5f }, { 4739.2f, -4875.2f }, { 4732.9f, -4869.9f } } },
        { "circle of 4 yd", 4738.15f, -4863.99f, -25.177f, 5.5f, { { 4742.5f, -4871.7f }, { 4738.2f, -4864.0f }, { 4737.6f, -4874.3f }, { 4740.7f, -4872.6f }, { 4733.6f, -4871.7f } } } };
    for (Case const& c : cases)
    {
        std::printf("== %s at %.2f %.2f ground %.2f part %s\n", c.Name, c.X, c.Y, Ground(c.X, c.Y, c.Z), Part(c.X, c.Y, c.Z));
        int good = 0; std::set<std::pair<float, float>> landings;
        for (float run : { 3.0f, 6.0f, 9.0f, 12.0f, 15.0f, 18.0f, 21.0f }) for (int i = 0; i < 24; ++i)
        {
            float const a = 2 * float(M_PI) * i / 24, x = c.X + std::cos(a) * run, y = c.Y + std::sin(a) * run;
            bool struck = false; for (auto const& [cx, cy] : c.Circles) struck |= std::hypot(x - cx, y - cy) <= c.R + 2.0f;
            if (struck) continue;
            float const share = LedgeJumpYd(run, 7.0f) / run, lx = c.X + (x - c.X) * share, ly = c.Y + (y - c.Y) * share, lz = Ground(lx, ly, c.Z);
            float z = lz, steep = 0; int const yards = std::max(1, int(std::ceil(std::hypot(x - lx, y - ly))));
            for (int k = 1; k <= yards && steep <= STEP_OUT_STEEP_YD; ++k) { float const s = float(k) / yards, was = z; z = Ground(lx + (x - lx) * s, ly + (y - ly) * s, z + STEP_OUT_STEEP_YD); steep = std::max(steep, std::fabs(z - was)); }
            float const eye = c.Z + 3;
            bool const rule = LedgeOut(run, c.Z - lz, steep, 7.0f, 2950), clear = Los(c.X, c.Y, eye, lx, ly, eye) && Los(lx, ly, eye, lx, ly, lz + 1), on = Los(lx, ly, lz + 2, x, y, z + 2);
            std::string const pl = Part(lx, ly, lz), ps = Part(x, y, z); bool const ok = rule && clear && on && pl == "open" && ps == "open"; good += ok; if (ok) landings.insert({ lx, ly });
            std::printf("%s run %4.1f angle %3d land %.1f %.1f drop %5.2f %s, on to %.1f %.1f %.1f steepest %.2f %s, jump clear %d, walk clear %d, path after landing %.1f, path without %.1f\n", ok ? "OUT " : "  - ", run, i * 15, lx, ly, c.Z - lz, pl.c_str(), x, y, z, steep, ps.c_str(), clear, on, Path(lx, ly, lz, x, y, z), Path(c.X, c.Y, c.Z, x, y, z));
        }
        std::printf("spots out: %d\n", good);
        // The escape goes on from the landing: its own ring of spots, a path within what 7 yd a second leaves.
        if (good) for (auto const& [lx, ly] : landings)
        {
            float const lz = Ground(lx, ly, c.Z), left = 2.95f - std::hypot(lx - c.X, ly - c.Y) / JUMP_SPEED - 0.3f; int n = 0; float least = 1000;
            for (float run = 3; run <= 33; run += 3) for (int i = 0; i < 24; ++i)
            {
                float const a = 2 * float(M_PI) * i / 24, x = lx + std::cos(a) * run, y = ly + std::sin(a) * run;
                bool struck = false; for (auto const& [cx, cy] : c.Circles) struck |= std::hypot(x - cx, y - cy) <= c.R + 2.0f;
                if (struck) continue;
                float const z = Ground(x, y, lz + 1.0f), path = Path(lx, ly, lz, x, y, z);
                if (path >= 0 && path <= left * 7.0f) { ++n; least = std::min(least, path); }
            }
            std::printf("from the landing %.1f %.1f with %.2f s left: %d spots on a path in time, the nearest %.1f yd\n", lx, ly, left, n, least);
        }
    }
}
