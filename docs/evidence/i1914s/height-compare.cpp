// The model floor search of TerrainInfo::GetStaticHeight, the full search distance against the one that ends at the ground, on a map's real
// model tiles and at random points of its navmesh. The ground under the point is a parameter: every point is asked with many of them, on the
// model floor and just beside it included. Second part: VMAP::EntersBox against G3D::Ray::intersectionTime, as GameObjectModel uses them.
//   height-compare <data dir> <map> <points>
// Links the build's common library and Detour. Not in it: the grid files, and the threads of a server.
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "RayBox.h"
#include "VMapManager.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

static float const Invalid = -100000.0f, InvalidValue = -200000.0f;

// The choice of GetStaticHeight between ground and model floor.
static float Choose(float mapHeight, float vmapHeight, float z)
{
    if (vmapHeight > Invalid)
    {
        if (mapHeight > Invalid)
            return vmapHeight > mapHeight || std::fabs(mapHeight - z) > std::fabs(vmapHeight - z) ? vmapHeight : mapHeight;
        return vmapHeight;
    }
    return mapHeight;
}

int main(int argc, char** argv)
{
    if (argc != 4)
        return 2;
    std::string const data = argv[1], map = argv[2];
    long const wanted = atol(argv[3]);
    unsigned const mapId = unsigned(atoi(argv[2]));

    dtNavMesh mesh; dtNavMeshQuery query; dtQueryFilter filter;
    struct { unsigned a, b; dtNavMeshParams p; unsigned c; } head;
    FILE* f = fopen((data + "/mmaps/" + map + ".mmap").c_str(), "rb");
    if (!f || fread(&head, 40, 1, f) != 1)
        return 1;
    fclose(f);
    mesh.init(&head.p);
    int navTiles = 0;
    for (auto const& e : std::filesystem::directory_iterator(data + "/mmaps"))
    {
        if (e.path().filename().string().rfind(map + "_", 0) != 0)
            continue;
        unsigned th[5];
        f = fopen(e.path().c_str(), "rb");
        if (!f || fread(th, 20, 1, f) != 1)
            return 1;
        auto* d = static_cast<unsigned char*>(dtAlloc(th[3], DT_ALLOC_PERM));
        if (fread(d, th[3], 1, f) != 1)
            return 1;
        fclose(f);
        navTiles += dtStatusSucceed(mesh.addTile(d, int(th[3]), DT_TILE_FREE_DATA, 0, nullptr));
    }
    query.init(&mesh, 1024);

    VMAP::VMapManager models;
    models.InitializeThreadUnsafe(mapId, -1);
    int modelTiles = 0;
    for (unsigned x = 0; x < 64; ++x)
        for (unsigned y = 0; y < 64; ++y)
            modelTiles += models.loadMap(data + "/vmaps", mapId, x, y) == VMAP::LoadResult::Success;
    printf("navmesh tiles %d, model tiles %d\n", navTiles, modelTiles);

    static std::mt19937 rng(7);
    static std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    auto rnd = [] { return unit(rng); };

    struct Ask { float x, y, z, ground, reach; };
    std::vector<Ask> asks;
    long points = 0, floors = 0, differ = 0, modelWins = 0;
    float const above[] = { 0.0f, 0.3f, 0.5f, 2.0f, 5.0f };
    float const under[] = { -0.05f, -0.01f, 0.0f, 0.01f, 0.05f, 0.1f, 0.5f, 1.0f, 3.0f, 10.0f, 30.0f };
    float const beside[] = { -0.11f, -0.1f, -0.01f, -0.0001f, 0.0f, 0.0001f, 0.01f, 0.1f, 0.11f };
    while (points < wanted)
    {
        dtPolyRef ref; float p[3];
        if (dtStatusFailed(query.findRandomPoint(&filter, rnd, &ref, p)))
            continue;
        ++points;
        for (float up : above)
        {
            float const x = p[2], y = p[0], z = p[1] + up;
            for (float reach : { 50.0f, 4.0f })
            {
                float const full = models.getHeight(mapId, x, y, z, reach);
                std::vector<float> grounds;
                for (float d : under)
                    grounds.push_back(z - d);
                if (full > Invalid)
                {
                    ++floors;
                    for (float d : beside)
                        if (full + d <= z + 0.05f)
                            grounds.push_back(full + d);
                }
                for (float ground : grounds)
                {
                    float const shorter = models.getHeight(mapId, x, y, z, std::min(reach, std::fabs(z - ground) + 0.1f));
                    float const before = Choose(ground, full, z), after = Choose(ground, shorter, z);
                    modelWins += before == full && before != ground;
                    if (memcmp(&before, &after, sizeof(float)))
                        if (++differ <= 10)
                            printf("differ at %f %f %f reach %f ground %f: %f, %f\n", x, y, z, reach, ground, before, after);
                    asks.push_back({ x, y, z, ground, reach });
                }
            }
        }
    }
    printf("points %ld, asked %zu, model floors found %ld, floor chosen over ground %ld, differ %ld\n", points, asks.size(), floors, modelWins, differ);

    double sum = 0;
    for (float gap : { 0.0f, 0.5f, 3.0f })
    {
        for (int side = 0; side < 2; ++side)
        {
            auto const start = std::chrono::steady_clock::now();
            long n = 0;
            for (size_t i = 0; i < asks.size(); i += 17, ++n)
                sum += models.getHeight(mapId, asks[i].x, asks[i].y, asks[i].z, side ? gap + 0.1f : 50.0f);
            double const ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count();
            printf("ground %.1f yd under the point, %s: %.0f ns a question\n", gap, side ? "to the ground" : "50 yd", ns / double(n));
        }
    }

    // EntersBox may answer yes a margin beyond the reach; it must never answer no where the box is entered within the reach.
    long rays = 0, entered = 0, missed = 0, spared = 0;
    for (; rays < 20000000; ++rays)
    {
        G3D::Vector3 const low((rnd() - 0.5f) * 40, (rnd() - 0.5f) * 40, (rnd() - 0.5f) * 40);
        G3D::AABox const box(low, low + G3D::Vector3(rnd() * 20, rnd() * 20, rnd() * 20));
        G3D::Vector3 dir = rays % 3 ? G3D::Vector3(rnd() - 0.5f, rnd() - 0.5f, rnd() - 0.5f) : G3D::Vector3(0, 0, -1);
        if (dir.squaredLength() < 1e-6f)
            continue;
        G3D::Ray const ray = G3D::Ray::fromOriginAndDirection(G3D::Vector3((rnd() - 0.5f) * 60, (rnd() - 0.5f) * 60, (rnd() - 0.5f) * 60), dir.direction());
        float const reach = rnd() * 60;
        float const time = ray.intersectionTime(box);
        bool const now = VMAP::EntersBox(ray, box, reach);
        bool const within = time != G3D::finf() && time <= reach;
        entered += within;
        missed += within && !now;
        spared += time != G3D::finf() && !now;
    }
    printf("rays %ld, box entered within reach %ld, of those refused %ld, refused past the reach %ld\n", rays, entered, missed, spared);
    return differ || missed || std::isnan(sum) ? 1 : 0;
}
