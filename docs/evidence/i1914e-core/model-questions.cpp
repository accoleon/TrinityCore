// The answers of the static models at random points of a map's navmesh, written to a file; the same questions in every build.
//   probe <data dir> <map> <points> <out>
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "VMapManager.h"
#include "WorldModel.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <linux/perf_event.h>
#include <malloc.h>
#include <random>
#include <string>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>
#include <vector>
static long long now(int fd){long long v=0; if(fd>=0) (void)!read(fd,&v,8); return v;}
int main(int argc,char**argv)
{
    if(argc!=5) return 2;
    std::string const data=argv[1],map=argv[2]; unsigned const mapId=atoi(argv[2]); long const wanted=atol(argv[3]);
    dtNavMesh mesh; dtNavMeshQuery query; dtQueryFilter filter;
    struct{unsigned a,b;dtNavMeshParams p;unsigned c;}head;
    FILE*f=fopen((data+"/mmaps/"+map+".mmap").c_str(),"rb"); if(!f||fread(&head,40,1,f)!=1) return 1; fclose(f); mesh.init(&head.p);
    std::vector<std::string> tiles; for(auto const&e:std::filesystem::directory_iterator(data+"/mmaps")) if(e.path().filename().string().rfind(map+"_",0)==0) tiles.push_back(e.path());
    std::sort(tiles.begin(),tiles.end());
    for(auto const&p:tiles){unsigned th[5]; f=fopen(p.c_str(),"rb"); if(!f||fread(th,20,1,f)!=1) return 1; auto*d=(unsigned char*)dtAlloc(th[3],DT_ALLOC_PERM); if(fread(d,th[3],1,f)!=1) return 1; fclose(f); mesh.addTile(d,int(th[3]),DT_TILE_FREE_DATA,0,nullptr);}
    query.init(&mesh,1024);
    VMAP::VMapManager models; models.InitializeThreadUnsafe(mapId,-1);
    size_t const before=mallinfo2().uordblks+mallinfo2().hblkhd; auto t0=std::chrono::steady_clock::now(); int nt=0;
    for(unsigned x=0;x<64;++x)for(unsigned y=0;y<64;++y) nt+=models.loadMap(data+"/vmaps",mapId,x,y)==VMAP::LoadResult::Success;
    printf("model tiles %d, load %.0f ms, memory %.1f MiB\n",nt,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count(),(mallinfo2().uordblks+mallinfo2().hblkhd-before)/1048576.0);
    static std::mt19937 rng(11); static std::uniform_real_distribution<float> unit(0,1); auto rnd=[]{return unit(rng);};
    struct Q{float x,y,z,a,b,c;}; std::vector<Q> h,l; 
    while((long)h.size()<wanted*4){ dtPolyRef r; float p[3]; if(dtStatusFailed(query.findRandomPoint(&filter,rnd,&r,p))) continue;
        for(float up:{0.5f,2.5f}) for(float reach:{50.f,3.f}) h.push_back({p[2],p[0],p[1]+up,reach,0,0});
        float e[2]={rnd()*6.2832f,rnd()*40}; 
        for(int k=0;k<2;++k){ float ang=e[0]+k*2.f,d=e[1]*(k?0.4f:1.f); l.push_back({p[2],p[0],p[1]+2,p[2]+d*cosf(ang),p[0]+d*sinf(ang),p[1]+2+(rnd()-0.5f)*(k?1.f:8.f)}); }
        dtPolyRef near; float q[3]; if(dtStatusSucceed(query.findRandomPointAroundCircle(r,p,30,&filter,rnd,&near,q))) l.push_back({p[2],p[0],p[1]+2,q[2],q[0],q[1]+2});
    }
    perf_event_attr a{}; a.size=sizeof a; a.type=PERF_TYPE_HARDWARE; a.config=PERF_COUNT_HW_INSTRUCTIONS; a.exclude_kernel=1; a.exclude_hv=1; int fd=syscall(SYS_perf_event_open,&a,0,-1,-1,0);
    // Units on their way: steps of 0.3 yd from a random point, a floor (area and liquid) and a height at each.
    std::vector<Q> w; while((long)w.size()<wanted*4){ dtPolyRef r; float p[3]; if(dtStatusFailed(query.findRandomPoint(&filter,rnd,&r,p))) continue; float ang=rnd()*6.2832f; for(int k=0;k<100;++k) w.push_back({p[2]+k*0.3f*cosf(ang),p[0]+k*0.3f*sinf(ang),p[1]+0.5f+(rnd()-0.5f)*0.2f,50,0,0}); }
    FILE*o=fopen(argv[4],"wb"); std::vector<float> out; out.reserve(h.size()*2+l.size()*8);
    auto part=[&](char const*n,size_t c,auto&&go){long long i0=now(fd); auto t=std::chrono::steady_clock::now(); go(); long long i1=now(fd); printf("%-14s %9zu questions %7.0f instructions %6.0f ns each\n",n,c,double(i1-i0)/c,std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-t).count()/c);};
    part("height",h.size(),[&]{for(Q const&q:h) out.push_back(models.getHeight(mapId,q.x,q.y,q.z,q.a));});
    part("sight",l.size(),[&]{for(Q const&q:l) out.push_back(models.isInLineOfSight(mapId,q.x,q.y,q.z,q.a,q.b,q.c,VMAP::ModelIgnoreFlags::Nothing));});
    part("sight no M2",l.size(),[&]{for(Q const&q:l) out.push_back(models.isInLineOfSight(mapId,q.x,q.y,q.z,q.a,q.b,q.c,VMAP::ModelIgnoreFlags::M2));});
    part("hit position",l.size(),[&]{for(Q const&q:l){float x,y,z; out.push_back(models.getObjectHitPos(mapId,q.x,q.y,q.z,q.a,q.b,q.c,x,y,z,-0.5f)); out.push_back(x);out.push_back(y);out.push_back(z);}});
    part("area",h.size(),[&]{for(Q const&q:h){VMAP::AreaAndLiquidData d; models.getAreaAndLiquidData(mapId,q.x,q.y,q.z,{},d); out.push_back(d.floorZ); out.push_back(d.areaInfo?float(d.areaInfo->groupId):-7); out.push_back(d.liquidInfo?d.liquidInfo->level:-9);}});
    part("walk height",w.size(),[&]{for(Q const&q:w) out.push_back(models.getHeight(mapId,q.x,q.y,q.z,q.a));});
    part("walk area",w.size(),[&]{for(Q const&q:w){VMAP::AreaAndLiquidData d; models.getAreaAndLiquidData(mapId,q.x,q.y,q.z,{},d); out.push_back(d.floorZ); out.push_back(d.areaInfo?float(d.areaInfo->groupId):-7); out.push_back(d.liquidInfo?d.liquidInfo->level:-9);}});
    part("walk both",w.size(),[&]{for(Q const&q:w){out.push_back(models.getHeight(mapId,q.x,q.y,q.z,q.a)); VMAP::AreaAndLiquidData d; models.getAreaAndLiquidData(mapId,q.x,q.y,q.z,{},d); out.push_back(d.floorZ); out.push_back(d.areaInfo?float(d.areaInfo->groupId):-7); out.push_back(d.liquidInfo?d.liquidInfo->level:-9);}});
    fwrite(out.data(),4,out.size(),o); fclose(o); return 0;
}
