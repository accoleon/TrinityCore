"""pick.py: the projection of a fight (BotGatherProjection::Walk and Step) in which the party strikes the enemy BotPriorityEnemy::Pick names, for one version of that header"""
import subprocess,ctypes,os,re
TREE='/home/accoleon/wowmidnight/stacks/active/i1903rt/tree'; D=ctypes.c_double
def build(name,ref=None,subs=(),old=False):
    d=f'/tmp/i1903rt/pl/h/{name}'; os.makedirs(d,exist_ok=True)
    for h in('BotGatherCasts.h','BotEnrageRules.h','BotGatherProjection.h','BotPriorityEnemy.h'):
        s=subprocess.run(['git','-C',TREE,'show',f'{ref}:src/server/game/Bots/{h}'],capture_output=True,text=True,check=True).stdout if ref and h=='BotPriorityEnemy.h' else open(f'{TREE}/src/server/game/Bots/{h}').read()
        if h=='BotPriorityEnemy.h':
            for a,b in subs: assert a in s; s=s.replace(a,b)
        if h=='BotGatherProjection.h':
            s=s.replace('namespace BotGatherProjection\n{','#include "BotPriorityEnemy.h"\nnamespace BotGatherProjection\n{\n    inline double MEMBER=1.2e6; inline double SCALE=1.;',1)
            a='            if (!left || (fight.UntilSec > 0.0'; assert s.count(a)==1
            fill=('e.Summons = x.Entry==245855||x.Entry==245143;' if old else '''if (x.Entry==245855) e.Summons.push_back({25.5,3.53e6*SCALE,0.,area,.15,8.,6.1,25.,4}); if (x.Entry==245143) e.Summons.push_back({16.,54e3*SCALE,BotPriorityEnemy::Harm(15031*SCALE,73094*SCALE,MEMBER),area});''')
            s=s.replace(a,'''            {
                std::vector<BotPriorityEnemy::Enemy> es; std::vector<std::size_t> of; int at=-1; std::size_t n=0; for (Target const& x : targets) n+=inReach(x)&&x.Entry!=245567;
                double const per=fight.D1*AoeFactor(double(n),fight.AoeExp)/double(std::max<std::size_t>(1,n)), area=fight.D1*AoeFactor(double(n+1),fight.AoeExp)/double(n+1)*(1.-FOCUS_SHARE); (void)area;
                for (std::size_t i=0;i<targets.size();++i) { Target const& x=targets[i]; if (!inReach(x)||x.Entry==245567) continue; BotPriorityEnemy::Enemy e; e.Health=x.Health; e.MaxHealth=x.MaxHealth; e.HarmPerSec=BotPriorityEnemy::Harm(x.Tank,x.Other,MEMBER);
                    e.Caster=x.Entry==241814||x.Entry==241872||x.Entry==245139; if (x.Entry==241814) e.HealPerSec=.2/31.; e.Ends=x.Entry==250478; '''+fill+''' if (i==PICKED) at=int(es.size()); es.push_back(e); of.push_back(i); }
                int const p=BotPriorityEnemy::Pick(es,at,per*double(n),per); PICKED=p<0?targets.size()+999:of[p]; if (p>=0) struck=of[p];
            }
'''+a,1)
            s=s.replace('        SimResult r;\n        std::size_t most = 0;','        SimResult r; std::size_t PICKED=~std::size_t(0);\n        std::size_t most = 0;',1); assert 'PICKED=~' in s
        open(f'{d}/{h}','w').write(s)
    open(f'{d}/Define.h','w').write('#include <cstdint>\ntypedef uint32_t uint32; typedef uint64_t uint64; typedef uint8_t uint8; typedef int32_t int32;\n')
    c=open('/tmp/i1903rt/pl/h/project.cpp').read().replace('extern "C" void order(int o) { ORDER = o; }','extern "C" void member(double h,double k) { MEMBER=h; SCALE=k; }')
    open(f'{d}/p.cpp','w').write(c); subprocess.run(['g++','-std=c++20','-O2','-shared','-fPIC','-fno-gnu-unique',f'-I{d}',f'{d}/p.cpp','-o',f'{d}/p.so'],check=True)
    L=ctypes.CDLL(f'{d}/p.so'); L.project.restype=D; L.until.argtypes=[D]; L.member.argtypes=[D,D]; L.scatter.argtypes=[ctypes.c_int,D]; L.running.argtypes=[ctypes.c_int,ctypes.c_int,ctypes.POINTER(D),D]; L.scatter(250478,.35); L.mystic(1); return L
