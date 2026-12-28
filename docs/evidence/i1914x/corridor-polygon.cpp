// GetPathPolyByPosition with and without the box test before closestPointOnPoly: corridors and points of a map's navmesh.
#include "DetourCommon.h"
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <random>
#include <string>
using uint32=uint32_t;
    bool IsPolyBeyond(dtNavMesh const* navMesh, dtPolyRef ref, float const* point, float squaredDist)
    {
        static constexpr float ROUNDING_YD = 0.01f;
        dtMeshTile const* tile = nullptr;
        dtPoly const* poly = nullptr;
        if (dtStatusFailed(navMesh->getTileAndPolyByRef(ref, &tile, &poly)) || poly->getType() != DT_POLYTYPE_GROUND)
            return false;

        float const* corner = &tile->verts[poly->verts[0] * 3];
        float lowX = corner[0], highX = corner[0], lowZ = corner[2], highZ = corner[2];
        for (uint32 v = 1; v < poly->vertCount; ++v)
        {
            corner = &tile->verts[poly->verts[v] * 3];
            lowX = std::min(lowX, corner[0]);
            highX = std::max(highX, corner[0]);
            lowZ = std::min(lowZ, corner[2]);
            highZ = std::max(highZ, corner[2]);
        }
        float const x = std::max({ lowX - point[0], point[0] - highX, 0.0f }) - ROUNDING_YD;
        float const z = std::max({ lowZ - point[2], point[2] - highZ, 0.0f }) - ROUNDING_YD;
        return (x > 0.0f ? x * x : 0.0f) + (z > 0.0f ? z * z : 0.0f) > squaredDist;
    }

static long asked[2];
static dtPolyRef look(dtNavMeshQuery const& q, dtNavMesh const& m, dtPolyRef const* p, int n, float const* pt, float& d, bool box)
{
    dtPolyRef near=0; float best=FLT_MAX;
    for(int i=0;i<n;++i){ if(box && IsPolyBeyond(&m,p[i],pt,std::min(best,3.0f))) continue; ++asked[box]; float c[3]; if(dtStatusFailed(q.closestPointOnPoly(p[i],pt,c,nullptr))) continue;
        float s=dtVdistSqr(pt,c); if(s<best){best=s;near=p[i];} if(best<1.0f) break; }
    d=std::sqrt(best); return best<3.0f?near:0;
}
int main(int,char**a)
{
    std::string data=a[1],map=a[2]; dtNavMesh mesh; dtNavMeshQuery query; dtQueryFilter filter; struct{unsigned a,b;dtNavMeshParams p;unsigned c;}head;
    FILE*f=fopen((data+"/mmaps/"+map+".mmap").c_str(),"rb"); if(!f||fread(&head,40,1,f)!=1) return 1; fclose(f); mesh.init(&head.p);
    for(auto const&e:std::filesystem::directory_iterator(data+"/mmaps")){ if(e.path().filename().string().rfind(map+"_",0)!=0) continue; unsigned th[5]; f=fopen(e.path().c_str(),"rb"); if(!f||fread(th,20,1,f)!=1) return 1; auto*d=(unsigned char*)dtAlloc(th[3],DT_ALLOC_PERM); if(fread(d,th[3],1,f)!=1) return 1; fclose(f); mesh.addTile(d,int(th[3]),DT_TILE_FREE_DATA,0,nullptr);}
    query.init(&mesh,1024); static std::mt19937 rng(5); static std::uniform_real_distribution<float> u(0,1); auto rnd=[]{return u(rng);};
    long n=0,differ=0,found=0;
    for(int k=0;k<atoi(a[3]);++k){ dtPolyRef s,e; float p[3],q[3]; if(dtStatusFailed(query.findRandomPoint(&filter,rnd,&s,p))||dtStatusFailed(query.findRandomPointAroundCircle(s,p,60,&filter,rnd,&e,q))) continue;
        dtPolyRef path[74]; int c=0; query.findPath(s,e,p,q,&filter,path,&c,74); if(!c) continue;
        for(int j=0;j<20;++j){ float t=u(rng),pt[3]; int i=int(u(rng)*c); dtMeshTile const*tile;dtPoly const*poly; mesh.getTileAndPolyByRef(path[i],&tile,&poly); float const*v=&tile->verts[poly->verts[int(u(rng)*poly->vertCount)]*3];
            float r=j%4==0?0.0f:j%4==1?0.02f:j%4==2?2.0f:6.0f; for(int x=0;x<3;++x) pt[x]=(j%2?v[x]:p[x]+(q[x]-p[x])*t)+(u(rng)-0.5f)*2*r;
            float d0,d1; dtPolyRef r0=look(query,mesh,path,c,pt,d0,false),r1=look(query,mesh,path,c,pt,d1,true); ++n; found+=r0!=0; differ+=r0!=r1||(r0&&d0!=d1); } }
    printf("map %s: %ld points, %ld on the corridor, differ %ld; closestPointOnPoly %ld > %ld\n",map.c_str(),n,found,differ,asked[0],asked[1]);
}
