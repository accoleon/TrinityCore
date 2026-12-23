#pragma once
#include "DetourNavMesh.h"
#include "DetourNavMeshQuery.h"
#include "DetourAlloc.h"
#include "DetourCommon.h"
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>
#include <filesystem>
struct Nav{ dtNavMesh*m=nullptr; dtNavMeshQuery*q=nullptr; dtQueryFilter fl;
 struct V{float x,y,z;};
 bool load(std::string dir){ m=dtAllocNavMesh(); FILE*f=fopen((dir+"/2825.mmap").c_str(),"rb"); if(!f)return false; unsigned char h[256]; size_t n=fread(h,1,256,f); fclose(f);
  // header: magic, version, then dtNavMeshParams
  dtNavMeshParams p; size_t off=0; for(off=4;off+sizeof(p)<=n;off+=4){ memcpy(&p,h+off,sizeof p); if(p.tileWidth>500&&p.tileWidth<560&&p.tileHeight>500&&p.tileHeight<560&&p.maxTiles>0)break; }
  if(dtStatusFailed(m->init(&p)))return false; int c=0,b=0;
  for(auto&e:std::filesystem::directory_iterator(dir)){ auto s=e.path().filename().string(); if(s.rfind("2825_",0)||s.find("mmtile")==std::string::npos)continue; FILE*t=fopen(e.path().c_str(),"rb"); unsigned char th[20]; if(fread(th,1,20,t)!=20){fclose(t);continue;} unsigned sz; memcpy(&sz,th+12,4); unsigned char*d=(unsigned char*)dtAlloc(sz,DT_ALLOC_PERM); size_t r=fread(d,1,sz,t); fclose(t); if(r==sz&&dtStatusSucceed(m->addTile(d,sz,DT_TILE_FREE_DATA,0,nullptr)))++c; else ++b; }
  q=dtAllocNavMeshQuery(); q->init(m,4096); fl.setIncludeFlags(0xffff); fl.setExcludeFlags(0); fprintf(stderr,"tiles %d bad %d\n",c,b); return c>0; }
 bool near(float x,float y,float z,dtPolyRef&r,float*o){ float p[3]={y,z,x},e[3]={3,8,3}; q->findNearestPoly(p,e,&fl,&r,o); return r; }
 std::vector<V> path(float x,float y,float z,float X,float Y,float Z){ dtPolyRef a,b; float A[3],B[3]; std::vector<V> o; if(!near(x,y,z,a,A)||!near(X,Y,Z,b,B))return o; dtPolyRef pl[512]; int n=0; q->findPath(a,b,A,B,&fl,pl,&n,512); if(!n||pl[n-1]!=b)return o; float s[256*3]; int c=0; q->findStraightPath(A,B,pl,n,s,nullptr,nullptr,&c,256); for(int i=0;i<c;i++)o.push_back({s[i*3+2],s[i*3],s[i*3+1]}); return o; } };
