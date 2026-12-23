# what the Matriarchs deal to the tank in a fight: recorded against projected, with and without the stacks
import replay as R, math, collections as C, ctypes
F=[f for f in R.load('no','nb','mj') if f['spec']=='Blood']; R.health(F)
SUB=[('    inline double TANK_DEATHS = 1.1;','    inline double TANK_DEATHS = 1.1; inline double MS = 0, MB = 0, MC = 0, MT = 0;'),
 ('                tankRate += tank;','                tankRate += tank; if (target.Entry == 241808 && t <= CUT_SEC) { MS += tank * SIM_STEP_SEC; MB += tank / target.Enraged() * SIM_STEP_SEC; MC += target.Stacks * SIM_STEP_SEC; MT += SIM_STEP_SEC; }')]
L=R.lib('msum',sub=SUB); V={n:ctypes.c_double.in_dll(L,f'_ZN19BotGatherProjection2{n}E') for n in('MS','MB','MC','MT')}
G=C.defaultdict(lambda:[0,0,0,0,0,0,0])
for f in F:
    T=R.targets(f); m=sum(t[1]==241808 for t in T); y=sum(t[1]==241809 for t in T)
    if not m: continue
    for v in V.values(): v.value=0
    u=R.until; R.until=lambda f:f['o']['fight_s']; R.project(L,f,T); R.until=u
    life=sum(max(0,min(b,f['o']['fight_s'])-max(0,a)) for a,b,e,_,_ in f['life'].values() if e==241808)
    s=m*y; k=(f['level'],'0' if not s else '1-4' if s<=4 else '5-8' if s<=8 else '9+'); g=G[k]
    g[0]+=1; g[1]+=f['hits'][241808]; g[2]+=V['MS'].value*.55; g[3]+=V['MB'].value*.55; g[4]+=life; g[5]+=V['MT'].value; g[6]+=V['MC'].value
print('level sum of stacks | fights | recorded, projected, projected without stacks (M) | creature-seconds recorded, projected | mean stacks projected | recorded a creature-second (k)')
for k,g in sorted(G.items()): print(*k,'|',g[0],'| %.1f %.1f %.1f | %.0f %.0f | %.2f | %.0f, projected %.0f'%(g[1]/1e6,g[2]/1e6,g[3]/1e6,g[4],g[5],g[6]/max(g[5],1),g[1]/max(g[4],1)/1e3,g[2]/max(g[5],1)/1e3))
