// Replays the whole-fight plans (own defensives, then the healer's externals) over the recorded Hearty Bellows and throws.
#include "BotExternalPlanner.h"
#include "BotResourcePlanner.h"
#include "tc_catch2.h"
#include <cstdio>
#include <map>
#include <string>
namespace DP = BotDefensivePlan; namespace EP = BotExternalPlan;
namespace
{
ObjectGuid G(uint64 l){ ObjectGuid g; g.SetRawValue(1,l); return g; }
char const* Nm[]={"","Holy","Arms","Elemental","Subtlety"};
struct Def{ uint32 Spell, Rec, Dur; float Share; int32 Ready; bool SpellHits; char const* N; };
struct Pull{ char const* N; std::vector<uint32> Land; std::vector<std::pair<uint32,uint32>> Died; // member, bellow index it died in or before
 std::vector<uint32> Served; int32 Dp, Dbts, Astral, Sac, Bop; };
}
TEST_CASE("replay","[.replay]")
{
 uint32 const P=1000000;
 std::vector<Pull> pulls={
 {"ba5",{9,49,89,129,169,210,250},{{2,6}},{89,249},10,0,0,0,0},
 {"bb6",{9,49,89,129,169,210,250},{{1,5},{2,5}},{47,87,208},0,69,0,0,0},
 {"bc7",{9,49,89,129,169,210,250},{{3,5}},{49,89,208},0,0,0,0,0},
 {"bd8",{9,49,89,129,170,210,250},{{3,5},{2,6},{3,6}},{48,208},0,67,0,67,0},
 {"bd9",{9,49,89,129,169,210},{{1,2},{3,5},{1,5},{4,5},{2,5}},{47,87,209},0,0,83,61,0},
 {"bd14",{9,49,89,129,169,210},{{3,4},{1,5},{2,5}},{48,87},0,0,0,0,0}};
 for(int shield=0;shield<2;++shield) for(Pull const&p:pulls){
  std::map<uint32,std::vector<Def>> own={{1,{{498,42000,8000,.2f,p.Dp*1000,true,"DivineProtection"},{642,210000,8000,1.f,shield?0:100000000,true,"DivineShield"}}},
   {2,{{118038,120000,8000,.3f,p.Dbts*1000,true,"DieByTheSword"}}},{3,{{108271,120000,12000,.4f,p.Astral*1000,true,"AstralShift"}}},{4,{{1966,15000,6000,.4f,0,false,"Feint"}}}};
  std::map<uint32,uint32> ready,stands; for(auto&[m,v]:own)for(auto&d:v)ready[d.Spell]=P+d.Ready;
  std::map<uint32,uint32> ext={{6940,P+uint32(p.Sac*1000)},{1022,P+uint32(p.Bop*1000)}};
  std::map<std::pair<uint32,uint32>,std::string> got; int thr=0;
  auto land=[&](size_t i){return P+p.Land[i]*1000+500;};
  auto served=[&](size_t i){for(uint32 s:p.Served) if(std::abs(int(s)-int(p.Land[i]))<=4) return true; return false;};
  for(uint32 now=P;now<P+p.Land.back()*1000+1000;now+=100){
   std::map<uint32,std::vector<DP::FightUse>> plan;
   for(auto&[m,v]:own){ std::vector<DP::BurstWindow> raid,burst; for(size_t i=0;i<p.Land.size();++i){ if(DP::After(land(i),now)) raid.push_back({land(i),land(i)+10000,1.f,served(i),i==0}); uint32 b=land(i)-18000; if(i&&DP::After(b,now)) burst.push_back({b,b+4400}); }
    std::vector<DP::Defensive> d; for(auto&x:v) d.push_back({x.Spell,DP::After(ready[x.Spell],now)?ready[x.Spell]-now:0,x.Dur,x.Rec,stands[m]&&DP::After(stands[m],now)?stands[m]:0,x.Share,x.SpellHits});
    plan[m]=DP::PlanFight(burst,d,now,500,raid);
    for(auto&u:plan[m]){ if(DP::Diff(u.StartMs,now)>0 && DP::Diff(u.StartMs,now)<=int64(std::max(1500u,u.LeadMs)) && !DP::After(ready[u.Spell],now) && !(stands[m]&&DP::After(stands[m],u.StartMs))){
      Def const*x=nullptr; for(auto&q:v) if(q.Spell==u.Spell)x=&q; ready[u.Spell]=now+x->Rec; stands[m]=now+x->Dur; bool r=false; for(size_t i=0;i<p.Land.size();++i) if(land(i)==u.StartMs){got[{m,uint32(i)}]=x->N;r=true;} if(!r)++thr; break; } } }
   std::vector<EP::RaidTurn> turns; for(size_t i=1;i<p.Land.size();++i) if(DP::After(land(i),now)){ EP::RaidTurn t; t.LandMs=land(i); t.SchoolMask=1;
     for(uint32 m:{1u,2u,3u,4u}) if(!(stands[m]&&!DP::After(land(i),stands[m])) && std::none_of(plan[m].begin(),plan[m].end(),[&](auto&u){return u.StartMs==t.LandMs;})) t.Members.push_back({G(m),m==2||m==4}); turns.push_back(t);}
   EP::Agent a; a.Bot=G(1); for(auto&[s,r]:ext){ EP::External e; e.Spell=s; e.RecoveryMs=s==1022?240000:120000; e.ReadyInMs=DP::After(r,now)?r-now:0; e.DurationMs=s==1022?10000:12000; e.SchoolMask=s==1022?1:127; e.Redirects=s==6940; e.SelfOk=s!=6940; a.Externals.push_back(e);}
   for(auto&u:EP::PlanRaidTurns({a},turns,now,500)) if(!DP::After(u.FireMs,now)&&!DP::After(ext[u.Spell],now)){ uint32 m=0; for(uint32 k:{1u,2u,3u,4u}) if(G(k)==u.Target)m=k; for(size_t i=0;i<p.Land.size();++i) if(land(i)==u.LandMs) got[{m,uint32(i)}]=u.Spell==1022?"BlessingOfProtection":"BlessingOfSacrifice"; ext[u.Spell]=now+u.RecoveryMs; stands[m]=now+10000; }
  }
  printf("== %s, Divine Shield %s, %d own defensives on throws\n",p.N,shield?"ready":"away",thr);
  for(uint32 m:{1u,2u,3u,4u}){ printf("  %-10s",Nm[m]); for(size_t i=0;i<p.Land.size();++i){ bool died=false; for(auto&[dm,b]:p.Died) died|=dm==m&&b==i; auto it=got.find({m,uint32(i)}); printf(" %u:%s%s%s",p.Land[i],it==got.end()?(i?"-":"(first)"):it->second.c_str(),i&&served(i)?"+raid":"",died?"[DIED]":""); } printf("\n"); }
 }
}
