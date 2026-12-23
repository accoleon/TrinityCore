#include "BotPriorityEnemy.h"
#include <cstdio>
using namespace BotPriorityEnemy;
int main(){ for(double per:{1.0e5,2.0e5,3.6e5}) for(int k:{2,5,8,10,12,14,16,18,20,24}){ double m=1; for(int i=1;i<k;i++) m*=i<10?1.07:1.1; double r=m/ (std::pow(1.07,9)*std::pow(1.1,14));
 auto E=[&](double h,double t,double o,bool c=false){ Enemy e; e.Health=e.MaxHealth=h*r; e.HarmPerSec=Harm(t*r,o*r,1.2e6); e.Caster=c; return e;};
 Enemy s=E(40.7e6,163490,153689); s.Summons.push_back({25.5,3.53e6*r,0,per*.7,.15,8,6.1,25,4}); Enemy t=E(24e6,49563,0,true); t.HealPerSec=.2/31;
 std::vector<Enemy> v{s,t,t,E(27e6,87965,17949),E(24.5e6,78086,55000),E(31e6,122700,0)}; std::vector<Enemy> b=v; b[0].Summons.clear();
 auto w=Worth(v,per*6); double sc=SummonCosts(v,Costs(v),per*6)[0];
 // the health at which the Spirit loses its place
 double lo=1; for(double h=1;h>0;h-=.02){ v[0].Health=40.7e6*r*h; if(Pick(v,-1,per*6,per)!=0){lo=h;break;} lo=0; }
 std::printf("per enemy %.1fM +%d: summon cost %.3f summoner %d, picked %d (without the summon's cost %d), worth Spirit %.2f Tender %.2f, loses its place at %.0f%% of its health\n",per/1e6,k,sc,int(Summoners({s,t,t,v[3],v[4],v[5]},per*6)[0]),Pick({s,t,t,v[3],v[4],v[5]},-1,per*6,per),Pick(b,-1,per*6,per),w[0],w[1],lo*100);} }
