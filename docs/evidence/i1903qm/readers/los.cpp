#include "VMapFactory.h"
#include "VMapManager.h"
#include "VMapDefinitions.h"
#include "ModelIgnoreFlags.h"
#include <cstdio>
#include <cmath>
#include <iostream>
// stdin: x1 y1 z1 x2 y2 z2 per line; prints distance, sight, and the yards walked on the straight line until sight
int main(int c, char** v)
{
    auto* m = VMAP::VMapFactory::createOrGetVMapManager(); m->InitializeThreadUnsafe(2825, -1);
    for (uint32 x = 0; x < 64; ++x) for (uint32 y = 0; y < 64; ++y) m->loadMap(v[1], 2825, x, y);
    float a,b,z1,d,e,z2; 
    while (std::cin >> a >> b >> z1 >> d >> e >> z2)
    {
        float yd = std::hypot(d-a, e-b), first = -1;
        for (float w = 0; w <= yd && first < 0; w += 1.0f)
            if (float s = yd > 0 ? w/yd : 0; m->isInLineOfSight(2825, a+(d-a)*s, b+(e-b)*s, z1+(z2-z1)*s+2.0f, d, e, z2+2.0f, VMAP::ModelIgnoreFlags::Nothing)) first = w;
        std::printf("%.1f,%.1f -> %.1f,%.1f yd %.1f sight_after %.0f\n", a,b,d,e,yd,first);
    }
}
