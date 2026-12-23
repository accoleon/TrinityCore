#include "VMapManager.h"
#include "VMapFactory.h"
#include <cstdio>
#include <set>
#include <string>
using namespace VMAP;
int main(int, char** v){ VMapManager* m=VMapFactory::createOrGetVMapManager(); std::string base=v[1]; m->InitializeThreadUnsafe({ {2825u,{}} });
 std::set<std::pair<int,int>> L; float x,y,z; int n; FILE* f=fopen(v[2],"r");
 while(fscanf(f,"%f %f %f %d",&x,&y,&z,&n)==4){ int gx=int(32-x/533.3333f), gy=int(32-y/533.3333f);
  if(L.insert({gx,gy}).second){ auto r=m->loadMap(base,2825,gx,gy); fprintf(stderr,"tile %d %d -> %d\n",gx,gy,int(r)); }
  AreaAndLiquidData d; m->getAreaAndLiquidData(2825,x,y,z+0.5f,{},d);
  printf("%.2f %.2f %.2f %d %.2f",x,y,z,n,d.floorZ>-1e4?d.floorZ:-9999.f); if(d.areaInfo) printf(" %d %d %d %x",d.areaInfo->rootId,d.areaInfo->adtId,d.areaInfo->groupId,d.areaInfo->mogpFlags); puts(""); } }
