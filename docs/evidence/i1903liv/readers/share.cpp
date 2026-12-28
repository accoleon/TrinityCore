#include <iostream>
#include <vector>
#include <cstdio>
#include "BotStrikeShare.h"
using namespace BotStrikeShare;
int main(int c,char**v){float per=atof(v[1]),run=atof(v[2]);std::string k;int n;float A=0,B=0;while(std::cin>>k>>n){std::vector<Mark> m(n);for(auto&x:m){std::cin>>x.X>>x.Y;x.Health=448872;}int d;std::cin>>d;std::vector<Hand> h(d);std::array<int,4> o{-1,-1,-1,-1};std::string who;
for(int i=0;i<d;++i){float x,y;int r;std::string s;std::cin>>x>>y>>o[i]>>r>>s;h[i].PerSec=per;h[i].Ranged=r;for(int j=0;j<n;++j)h[i].WalkSec[j]=std::max(0.f,std::hypot(m[j].X-x,m[j].Y-y)-(r?40:6))/run;who+=s+" ";}
if(!d)continue;auto b=Share(h,m,run);float old=CostOf(h,m,o,run);A+=old;B+=b.Cost;printf("%s %s| given",k.c_str(),who.c_str());for(int i=0;i<d;++i)printf(" %d",o[i]);printf(" %.1f | best",old);for(int i=0;i<d;++i)printf(" %d",b.On[i]);printf(" %.1f\n",b.Cost);}printf("sum %.0f -> %.0f\n",A,B);}
