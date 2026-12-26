// replay MMAPDIR MAP [LONGEST_UPDATE_S] < TRACKS (readers/tracks.py): teacher-forced replay of the chases of an event archive over the real navmesh with Detour: from each logged place the
// creature chases the logged tank to the next sample, with the older corridor kept as the core did, with a new search each time, and with a new search only when the end left the corridor.
// Build: g++ -O2 -std=c++20 -I$TREE/dep/recastnavigation/Detour/Include replay.cpp $TREE/dep/recastnavigation/Detour/Source/*.cpp -o replay; run with INC=1 (ground polygons only).
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "DetourCommon.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>
struct S { float t, x, y, z; };
struct P { float x, y, z; };
static dtNavMeshQuery* Q; static dtQueryFilter F;
static dtPolyRef Poly(float const* p) { float e[3]={3,5,3}, c[3]; dtPolyRef r=0; Q->findNearestPoly(p,e,&F,&r,c); if(!r){float g[3]={3,50,3};Q->findNearestPoly(p,g,&F,&r,c);} return r; }
typedef unsigned uint32; typedef int int32; static dtNavMesh const* M;
#define MAX_PATH_LENGTH 74
#define MAX_POINT_PATH_LENGTH 74
#define SMOOTH_PATH_STEP_SIZE 4.0f
#define SMOOTH_PATH_SLOP 0.3f
#define VERTEX_SIZE 3
#define INVALID_POLYREF 0
#define NAVMESH_KEEP_DROP_YD 8.0f
static bool InRangeYZX(float const* v1,float const* v2,float r,float h){float dx=v2[0]-v1[0],dy=v2[1]-v1[1],dz=v2[2]-v1[2];return (dx*dx+dz*dz)<r*r&&fabsf(dy)<h;}
uint32 FixupCorridor(dtPolyRef* path, uint32 npath, uint32 maxPath, dtPolyRef const* visited, uint32 nvisited)
{
    int32 furthestPath = -1;
    int32 furthestVisited = -1;

    // Find furthest common polygon.
    for (int32 i = npath-1; i >= 0; --i)
    {
        bool found = false;
        for (int32 j = nvisited-1; j >= 0; --j)
        {
            if (path[i] == visited[j])
            {
                furthestPath = i;
                furthestVisited = j;
                found = true;
            }
        }
        if (found)
            break;
    }

    // If no intersection found just return current path.
    if (furthestPath == -1 || furthestVisited == -1)
        return npath;

    // Concatenate paths.

    // Adjust beginning of the buffer to include the visited.
    uint32 req = nvisited - furthestVisited;
    uint32 orig = uint32(furthestPath + 1) < npath ? furthestPath + 1 : npath;
    uint32 size = npath > orig ? npath - orig : 0;
    if (req + size > maxPath)
        size = maxPath-req;

    if (size)
        memmove(path + req, path + orig, size * sizeof(dtPolyRef));

    // Store visited
    for (uint32 i = 0; i < req; ++i)
        path[i] = visited[(nvisited - 1) - i];

    return req+size;
}
bool GetSteerTarget(float const* startPos, float const* endPos,
                              float minTargetDist, dtPolyRef const* path, uint32 pathSize,
                              float* steerPos, unsigned char& steerPosFlag, dtPolyRef& steerPosRef)
{
    // Find steer target.
    static const uint32 MAX_STEER_POINTS = 3;
    float steerPath[MAX_STEER_POINTS*VERTEX_SIZE];
    unsigned char steerPathFlags[MAX_STEER_POINTS];
    dtPolyRef steerPathPolys[MAX_STEER_POINTS];
    uint32 nsteerPath = 0;
    dtStatus dtResult = Q->findStraightPath(startPos, endPos, path, pathSize,
                                                steerPath, steerPathFlags, steerPathPolys, (int*)&nsteerPath, MAX_STEER_POINTS);
    if (!nsteerPath || dtStatusFailed(dtResult))
        return false;

    // Find vertex far enough to steer to.
    uint32 ns = 0;
    while (ns < nsteerPath)
    {
        // Stop at Off-Mesh link or when point is further than slop away.
        if ((steerPathFlags[ns] & DT_STRAIGHTPATH_OFFMESH_CONNECTION) ||
            !InRangeYZX(&steerPath[ns*VERTEX_SIZE], startPos, minTargetDist, 1000.0f))
            break;
        ns++;
    }
    // Failed to find good point to steer to.
    if (ns >= nsteerPath)
        return false;

    dtVcopy(steerPos, &steerPath[ns*VERTEX_SIZE]);
    steerPos[1] = startPos[1];  // keep Z value
    steerPosFlag = steerPathFlags[ns];
    steerPosRef = steerPathPolys[ns];

    return true;
}
dtStatus FindSmoothPath(float const* startPos, float const* endPos,
                                     dtPolyRef const* polyPath, uint32 polyPathSize,
                                     float* smoothPath, int* smoothPathSize, uint32 maxSmoothPathSize)
{
    *smoothPathSize = 0;
    uint32 nsmoothPath = 0;

    dtPolyRef polys[MAX_PATH_LENGTH];
    memcpy(polys, polyPath, sizeof(dtPolyRef)*polyPathSize);
    uint32 npolys = polyPathSize;

    float iterPos[VERTEX_SIZE], targetPos[VERTEX_SIZE];

    if (polyPathSize > 1)
    {
        // Pick the closest points on poly border
        if (dtStatusFailed(Q->closestPointOnPolyBoundary(polys[0], startPos, iterPos)))
            return DT_FAILURE;

        if (dtStatusFailed(Q->closestPointOnPolyBoundary(polys[npolys - 1], endPos, targetPos)))
            return DT_FAILURE;
    }
    else
    {
        // Case where the path is on the same poly
        dtVcopy(iterPos, startPos);
        dtVcopy(targetPos, endPos);
        // A one-polygon INCOMPLETE corridor does not hold the end; walk to the polygon's point nearest it, as the
        // multi-polygon case walks to its last polygon's boundary, never to the raw end (a chase spot 30 yd under a walkway).
        // Only when the raw end lies more than NAVMESH_KEEP_DROP_YD under that point. A shallower drop keeps the
        // raw end: the Shadowfang Keep ledge 6 yd over the Dark Creeper pack is its own navmesh island, and a path that
        // ends on the ledge leaves the bot standing there out of reach and out of line of sight of the pack.
        if (false)
        {
            float closest[VERTEX_SIZE];
            if (dtStatusSucceed(Q->closestPointOnPoly(polys[0], endPos, closest, nullptr))
                && endPos[1] < closest[1] - NAVMESH_KEEP_DROP_YD)   // Detour vertices are (y, z, x): [1] is height
                dtVcopy(targetPos, closest);
        }
    }

    dtVcopy(&smoothPath[nsmoothPath*VERTEX_SIZE], iterPos);
    nsmoothPath++;

    // Move towards target a small advancement at a time until target reached or
    // when ran out of memory to store the path.
    while (npolys && nsmoothPath < maxSmoothPathSize)
    {
        // Find location to steer towards.
        float steerPos[VERTEX_SIZE];
        unsigned char steerPosFlag;
        dtPolyRef steerPosRef = INVALID_POLYREF;

        if (!GetSteerTarget(iterPos, targetPos, SMOOTH_PATH_SLOP, polys, npolys, steerPos, steerPosFlag, steerPosRef))
            break;

        bool endOfPath = (steerPosFlag & DT_STRAIGHTPATH_END) != 0;
        bool offMeshConnection = (steerPosFlag & DT_STRAIGHTPATH_OFFMESH_CONNECTION) != 0;

        // Find movement delta.
        float delta[VERTEX_SIZE];
        dtVsub(delta, steerPos, iterPos);
        float len = dtMathSqrtf(dtVdot(delta, delta));
        // If the steer target is end of path or off-mesh link, do not move past the location.
        if ((endOfPath || offMeshConnection) && len < SMOOTH_PATH_STEP_SIZE)
            len = 1.0f;
        else
            len = SMOOTH_PATH_STEP_SIZE / len;

        float moveTgt[VERTEX_SIZE];
        dtVmad(moveTgt, iterPos, delta, len);

        // Move
        float result[VERTEX_SIZE];
        const static uint32 MAX_VISIT_POLY = 16;
        dtPolyRef visited[MAX_VISIT_POLY];

        uint32 nvisited = 0;
        if (dtStatusFailed(Q->moveAlongSurface(polys[0], iterPos, moveTgt, &F, result, visited, (int*)&nvisited, MAX_VISIT_POLY)))
            return DT_FAILURE;
        npolys = FixupCorridor(polys, npolys, MAX_PATH_LENGTH, visited, nvisited);

        if (dtStatusFailed(Q->getPolyHeight(polys[0], result, &result[1])))
            ;
        result[1] += 0.5f;
        dtVcopy(iterPos, result);

        // Handle end of path and off-mesh links when close enough.
        if (endOfPath && InRangeYZX(iterPos, steerPos, SMOOTH_PATH_SLOP, 1.0f))
        {
            // Reached end of path.
            dtVcopy(iterPos, targetPos);
            if (nsmoothPath < maxSmoothPathSize)
            {
                dtVcopy(&smoothPath[nsmoothPath*VERTEX_SIZE], iterPos);
                nsmoothPath++;
            }
            break;
        }
        else if (offMeshConnection && InRangeYZX(iterPos, steerPos, SMOOTH_PATH_SLOP, 1.0f))
        {
            // Advance the path up to and over the off-mesh connection.
            dtPolyRef prevRef = INVALID_POLYREF;
            dtPolyRef polyRef = polys[0];
            uint32 npos = 0;
            while (npos < npolys && polyRef != steerPosRef)
            {
                prevRef = polyRef;
                polyRef = polys[npos];
                npos++;
            }

            for (uint32 i = npos; i < npolys; ++i)
                polys[i-npos] = polys[i];

            npolys -= npos;

            // Handle the connection.
            float connectionStartPos[VERTEX_SIZE], connectionEndPos[VERTEX_SIZE];
            if (dtStatusSucceed(M->getOffMeshConnectionPolyEndPoints(prevRef, polyRef, connectionStartPos, connectionEndPos)))
            {
                if (nsmoothPath < maxSmoothPathSize)
                {
                    dtVcopy(&smoothPath[nsmoothPath*VERTEX_SIZE], connectionStartPos);
                    nsmoothPath++;
                }
                // Move position at the other side of the off-mesh link.
                dtVcopy(iterPos, connectionEndPos);
                if (dtStatusFailed(Q->getPolyHeight(polys[0], iterPos, &iterPos[1])))
                    return DT_FAILURE;
                iterPos[1] += 0.5f;
            }
        }

        // Store results.
        if (nsmoothPath < maxSmoothPathSize)
        {
            dtVcopy(&smoothPath[nsmoothPath*VERTEX_SIZE], iterPos);
            nsmoothPath++;
        }
    }

    *smoothPathSize = nsmoothPath;
    

    // this is most likely a loop
    return nsmoothPath < MAX_POINT_PATH_LENGTH ? DT_SUCCESS : DT_FAILURE;
}
struct Path {
    dtPolyRef refs[74]; int n=0;
    dtPolyRef Loc(float const* p){ dtPolyRef best=0; float m=1e30f; for(int i=0;i<n;++i){ float c[3]; if(dtStatusFailed(Q->closestPointOnPoly(refs[i],p,c,nullptr))) continue; float d=dtVdistSqr(p,c); if(d<m){m=d;best=refs[i];} if(m<1.f) break; } return n&&m<3.f?best:Poly(p); } std::vector<P> pts; bool reused=false;
    bool twice() const { for(int i=0;i<n;++i) for(int j=i+1;j<n;++j) if(refs[i]==refs[j]) return true; return false; }
    void Calc(P a, P b, bool keep, bool rule=false) {
        float s[3]={a.y,a.z,a.x}, e[3]={b.y,b.z,b.x}; if(!keep) n=0; dtPolyRef sp=Loc(s), ep=Loc(e); reused=false; pts.clear(); if(!sp||!ep) return;
        int i=0; bool sf=false, ef=false; int j=0;
        if(sp==ep){refs[0]=sp;n=1;}
        else {
        if(n){ for(;i<n;++i) if(refs[i]==sp){sf=true;break;} for(j=n-1;j>i;--j) if(refs[j]==ep){ef=true;break;} }
        if(rule&&!ef) sf=false;
        if(sf&&ef){ n=j-i+1; memmove(refs,refs+i,n*sizeof(dtPolyRef)); reused=true; }
        else if(sf){ n-=i; int pre=int(n*0.8f+0.5f); memmove(refs,refs+i,pre*sizeof(dtPolyRef)); float c[3]; Q->closestPointOnPoly(refs[pre-1],e,c,nullptr); int suf=0;
            Q->findPath(refs[pre-1],ep,c,e,&F,refs+pre-1,&suf,74-pre); n=pre+suf-1; reused=true; }
        else { n=0; Q->findPath(sp,ep,s,e,&F,refs,&n,74); }
        }
        float o[74*3]; int m=0; if(getenv("STRAIGHT")) Q->findStraightPath(s,e,refs,n,o,nullptr,nullptr,&m,74); else FindSmoothPath(s,e,refs,n,o,&m,74); for(int k=0;k<m;++k) pts.push_back({o[k*3+2],o[k*3],o[k*3+1]});
    }
    float Len() const { float l=0; for(size_t k=1;k<pts.size();++k) l+=std::hypot(pts[k].x-pts[k-1].x,pts[k].y-pts[k-1].y); return l; }
};
static P At(std::vector<S> const& v, float t){ if(t<=v[0].t) return {v[0].x,v[0].y,v[0].z}; for(size_t i=1;i<v.size();++i) if(t<=v[i].t){ float f=(t-v[i-1].t)/std::max(.001f,v[i].t-v[i-1].t); return {v[i-1].x+(v[i].x-v[i-1].x)*f,v[i-1].y+(v[i].y-v[i-1].y)*f,v[i-1].z+(v[i].z-v[i-1].z)*f}; } return {v.back().x,v.back().y,v.back().z}; }
int main(int c,char**a){
    dtNavMesh mesh; char fn[512]; snprintf(fn,512,"%s/%04d.mmap",a[1],atoi(a[2])); FILE*f=fopen(fn,"rb"); unsigned h[2]; dtNavMeshParams pr; if(!f||fread(h,4,2,f)!=2||fread(&pr,sizeof pr,1,f)!=1) return 1; fclose(f); mesh.init(&pr);
    std::string pre=std::string(1,'0'); snprintf(fn,512,"%04d_",atoi(a[2])); pre=fn; int tiles=0;
    for(auto const& d:std::filesystem::directory_iterator(a[1])){ auto nm=d.path().filename().string(); if(nm.rfind(pre,0)||d.path().extension()!=".mmtile") continue; FILE*g=fopen(d.path().c_str(),"rb"); unsigned th[5]; if(fread(th,4,5,g)!=5) return 1; auto*b=(unsigned char*)dtAlloc(th[3],DT_ALLOC_PERM); if(fread(b,1,th[3],g)!=th[3]) return 1; fclose(g); if(dtStatusSucceed(mesh.addTile(b,th[3],DT_TILE_FREE_DATA,0,nullptr))) ++tiles; }
    Q=dtAllocNavMeshQuery(); Q->init(&mesh,1024); M=&mesh; F.setIncludeFlags(getenv("INC")?atoi(getenv("INC")):13); F.setExcludeFlags(0);
    if(c>=9){ Path p; P A={(float)atof(a[3]),(float)atof(a[4]),(float)atof(a[5])},B={(float)atof(a[6]),(float)atof(a[7]),(float)atof(a[8])}; p.Calc(A,B,false); printf("polys %d len %.1f direct %.1f:",p.n,p.Len(),std::hypot(A.x-B.x,A.y-B.y)); for(auto&q:p.pts) printf(" (%.1f,%.1f,%.1f)",q.x,q.y,q.z); puts(""); return 0; }

    float const UP=c>3?atof(a[3]):0.2f; srand(7); char k; S q; char nm[64]; std::vector<S> cr,tk; char line[256]; char const* M3[3]={"kept corridor (now)","new search always","new search when the end left"};
    long N=0,far=0,rep[3]={},det[3]={},upd[3]={},searches[3]={}; double err[3]={}; long bad[3]={},best[3]={}; 
    while(fgets(line,256,stdin)){ if(line[0]=='n'){ sscanf(line,"n %63[^\n]",nm); cr.clear(); tk.clear(); continue; } if(line[0]!='e'){ sscanf(line,"%c %f %f %f %f",&k,&q.t,&q.x,&q.y,&q.z); (k=='c'?cr:tk).push_back(q); continue; }
      if(tk.size()<2) continue; std::vector<float> e[3];
      for(int m=0;m<3;++m){ Path path; P p; float t=cr[0].t; size_t seg=1; srand(11);
        for(size_t i=1;i<cr.size();++i){ p={cr[i-1].x,cr[i-1].y,cr[i-1].z}; P last{0,0,0}; float sp=std::max(3.f,std::hypot(cr[i].x-cr[i-1].x,cr[i].y-cr[i-1].y)/std::max(.1f,cr[i].t-cr[i-1].t));
          while(t<cr[i].t){ float dt=0.03f+(UP-0.03f)*(rand()/(float)RAND_MAX); if(t+dt>cr[i].t) dt=cr[i].t-t; P g=At(tk,t); if(g.x!=last.x||g.y!=last.y){ last=g; path.Calc(p,g,m!=1,m==2); seg=1; ++upd[m]; searches[m]+=!path.reused; if(path.twice()) ++rep[m]; Path n; n.Calc(p,g,false); if(path.Len()>n.Len()*1.2f+2) ++det[m]; }
            float left=sp*dt; while(seg<path.pts.size()&&left>0&&std::hypot(p.x-g.x,p.y-g.y)>2.5f){ P b=path.pts[seg]; float d=std::hypot(b.x-p.x,b.y-p.y); if(d<=left){p=b;left-=d;++seg;} else { float w=left/d; p={p.x+(b.x-p.x)*w,p.y+(b.y-p.y)*w,p.z+(b.z-p.z)*w}; left=0; } }
            t+=dt+1e-4f; }
          e[m].push_back(std::hypot(p.x-cr[i].x,p.y-cr[i].y)); } }
      for(size_t i=0;i<e[0].size();++i){ ++N; for(int m=0;m<3;++m){ err[m]+=e[m][i]; bad[m]+=e[m][i]>3; } if(std::fabs(e[0][i]-e[2][i])>2){ ++far; ++best[e[0][i]<e[2][i]?0:2]; } }
    }
    printf("samples %ld\n",N); for(int m=0;m<3;++m) printf("%-30s mean error %.2f yd, over 3 yd %ld; updates %ld, a polygon twice %ld, way 20 percent and 2 yd longer than a new search's %ld, searches from the creature %ld\n",M3[m],err[m]/N,bad[m],upd[m],rep[m],det[m],searches[m]);
    printf("samples where the two rules part by 2 yd: %ld; the logged place is nearer to the kept corridor %ld, to the new rule %ld\n",far,best[0],best[2]);
}
