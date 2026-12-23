import subprocess,re
T='/home/accoleon/wowmidnight/stacks/active/i1903nk/tree/'; show=lambda r,p:subprocess.run(['git','-C',T,'show',f'{r}:{p}'],capture_output=True,text=True,check=True).stdout
MAIN='''
int main(){ using namespace BotDefensivePlan; const uint32 P=100000;
 struct Pull{const char*n; std::vector<uint32> land;}; std::vector<Pull> pulls={{"nb ba, third pull",{0,41000,82000,122000,162000,202000,242000,283000,323000}},{"nb bc",{0,43000,81000,121000,161000,201000,241000}},{"nb bb, second pull",{0,41000,82000,122000,163000,203000}}};
 for(auto const&p:pulls) for(int ds=0;ds<2;++ds){ uint32 ready[2]={P,ds?P:P+100000000u},rec[2]={42000,210000}; float share[2]={0.2f,DSSHARE}; uint32 id[2]={498,642}; std::vector<std::string> got(p.land.size()); int thrown=0; uint32 stands=0;
  for(uint32 now=P;now<P+p.land.back()+20000;now+=100){ std::vector<BurstWindow> raid,burst; for(size_t i=0;i<p.land.size();++i){uint32 l=P+20000+p.land[i]; if(After(l,now)) raid.push_back({l,l+10000,1.0f,i==0}); uint32 b=l+21000; if(After(b,now)&&i+1<p.land.size()) burst.push_back({b,b+4400});}
   std::vector<Defensive> d; for(int k=0;k<2;++k) d.push_back({id[k],ready[k]>now?ready[k]-now:0,8000,rec[k],stands&&After(stands,now)?stands:0,share[k]});
   for(auto const&u:PlanFight(burst,d,now,500,raid)){ uint32 lead=LEAD; if(Diff(u.StartMs,now)<=int64(lead)&&Diff(u.StartMs,now)>0){int k=u.Spell==498?0:1; if(ready[k]>now||(stands&&After(stands,u.StartMs))) continue; ready[k]=now+rec[k]; stands=now+8000; bool r=false; for(size_t i=0;i<p.land.size();++i) if(P+20000+p.land[i]==u.StartMs){got[i]=(k?"Divine Shield -":"Divine Protection -")+std::to_string(Diff(u.StartMs,now)/100/10.0).substr(0,3); r=true;} if(!r)++thrown; break;}}}
  int c=0; printf("%s, Divine Shield %s: ",p.n,ds?"ready":"away"); for(auto&g:got){c+=!g.empty(); printf("[%s] ",g.empty()?"none":g.c_str());} printf("= %d of %zu bellows, %d on throws\\n",c,got.size(),thrown);} }
'''
for tag,rev,ds,lead in(('old','0ea605ce6e7','0.0f','1500'),('new','HEAD','1.0f','std::max(1500u,u.LeadMs)')):
    h=show(rev,'src/server/game/Bots/BotResourcePlanner.h'); c=show(rev,'src/server/game/Bots/BotResourcePlanner.cpp'); ns=h[h.index('namespace BotDefensivePlan'):]
    def struct(n): i=ns.index('    struct '+n+'\n'); return ns[i:ns.index('\n    };\n',i)+8]
    o='#include <vector>\n#include <string>\n#include <optional>\n#include <algorithm>\n#include <cstdint>\n#include <cstdio>\n#include <cstdlib>\nusing uint32=uint32_t;using int64=int64_t;using int32=int32_t;using uint8=uint8_t;using uint64=uint64_t;\nnamespace BotDefensivePlan{ inline int64 Diff(uint32 a,uint32 b){return int32(a-b);} inline bool After(uint32 a,uint32 b){return Diff(a,b)>0;}\n'+struct('Defensive')+struct('BurstWindow')+struct('FightUse')
    i=h.index('    std::vector<FightUse> PlanFight('); o+=h[i:h.index(';',i)+1]+'\n'; k='    namespace\n    {\n        constexpr uint32 UsualLeadMs'; i=c.index(k) if k in c else c.index('    std::vector<FightUse> PlanFight('); o+=c[i:c.index('    void KeepLandingHits(',i)]+'}\n'
    open(f'plan_{tag}.cpp','w').write(o+MAIN.replace('DSSHARE',ds).replace('LEAD',lead))
