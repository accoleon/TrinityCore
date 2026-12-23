#include <cstdio>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <vector>
#include <string>
#include <algorithm>
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "DetourAlloc.h"
static dtNavMesh* M; static dtNavMeshQuery* Q;
extern "C" int nav_load(char const* dir, int map)
{
    char p[512]; snprintf(p,512,"%s/%04d.mmap",dir,map); FILE* f=fopen(p,"rb"); if(!f) return -1;
    struct { uint32_t a,b; dtNavMeshParams q; uint32_t n; } h; if(fread(&h,sizeof h,1,f)!=1) return -2; fclose(f);
    M=dtAllocNavMesh(); if(dtStatusFailed(M->init(&h.q))) return -3;
    int n=0; for(int x=0;x<64;++x) for(int y=0;y<64;++y){ snprintf(p,512,"%s/%04d_%02d_%02d.mmtile",dir,map,x,y); FILE* t=fopen(p,"rb"); if(!t) continue;
        struct { uint32_t m,d,v,size; char l,pad[3]; } th; if(fread(&th,20,1,t)!=1){fclose(t);continue;} unsigned char* d=(unsigned char*)dtAlloc(th.size,DT_ALLOC_PERM); size_t r=fread(d,th.size,1,t); fclose(t);
        if(r==1&&dtStatusSucceed(M->addTile(d,th.size,DT_TILE_FREE_DATA,0,nullptr))) ++n; }
    Q=dtAllocNavMeshQuery(); Q->init(M,2048); return n;
}
static dtPolyRef poly(dtQueryFilter& f,float const* p,float* c){ float e[3]={3,5,3}; dtPolyRef r=0; Q->findNearestPoly(p,e,&f,&r,c); if(!r){e[1]=50;Q->findNearestPoly(p,e,&f,&r,c);} return r; }
// highest mesh floor at (x,y) not above top; -9999 none
extern "C" float nav_floor(float x,float y,float top)
{
    dtQueryFilter f; f.setIncludeFlags(0x1|0x4); float c[3]={y,top-15,x}, e[3]={0.4f,20,0.4f}; dtPolyRef r[64]; int n=0; Q->queryPolygons(c,e,&f,r,&n,64); float best=-9999;
    for(int i=0;i<n;++i){ float q[3]={y,top,x}, o[3]; bool over=false; if(dtStatusFailed(Q->closestPointOnPoly(r[i],q,o,&over))||!over) continue; if(o[1]<=top+0.3f&&o[1]>best) best=o[1]; }
    return best;
}
// path length; -1 none or incomplete
extern "C" float nav_path(float x0,float y0,float z0,float x1,float y1,float z1,float* out,int* nout)
{
    dtQueryFilter f; f.setIncludeFlags(0x1|0x4); float a[3]={y0,z0,x0}, b[3]={y1,z1,x1}, ca[3], cb[3]; dtPolyRef pa=poly(f,a,ca), pb=poly(f,b,cb); if(!pa||!pb) return -1;
    if(std::hypot(cb[0]-b[0],cb[2]-b[2])>0.5f) return -1;
    dtPolyRef P[256]; int n=0; dtStatus s=Q->findPath(pa,pb,ca,cb,&f,P,&n,256); if(dtStatusFailed(s)||!n||P[n-1]!=pb) return -1;
    float S[256*3]; int m=0; Q->findStraightPath(ca,cb,P,n,S,nullptr,nullptr,&m,256,0); float L=0; for(int i=1;i<m;++i) L+=std::hypot(std::hypot(S[i*3]-S[i*3-3],S[i*3+2]-S[i*3-1]),S[i*3+1]-S[i*3-2]);
    if(out){ for(int i=0;i<m&&i<20;++i){out[i*3]=S[i*3+2];out[i*3+1]=S[i*3];out[i*3+2]=S[i*3+1];} *nout=std::min(m,20);} return L;
}
