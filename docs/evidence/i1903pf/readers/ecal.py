# the tank's projected chance against its recorded deaths and saves, by what the Yearlings' deaths give in the fight: stacks x Matriarchs
import replay as R, math, sys, collections as C
F=R.load('no','nb','mj'); R.health(F); L=R.lib('tree'); G=C.defaultdict(lambda:[0,0.,0,0,0.])
for f in F:
    T=R.targets(f); m=sum(t[1]==241808 for t in T); y=sum(t[1]==241809 for t in T)
    x,o=R.project(L,f,T,cut=False); xs,os_=R.project(L,f,T)
    e=R.event(f); t=[z for z in sorted(f['deaths']+f['saved']) if z[1]=='t' and z[0]>=0]
    k=(f['spec'],f['level'],'sum of stacks '+('0' if not m*y else '1-4' if m*y<=4 else '5-8' if m*y<=8 else '9+'))
    g=G[k]; g[0]+=1; g[1]+=1-math.exp(-o[0]); g[2]+=bool(t); g[3]+=any(z[1]=='t' and z[0]>=0 for z in f['deaths']); g[4]+=1-math.exp(-os_[0])
    if m*y>=5 and '-v' in sys.argv: print(f['src'],f['level'],f['group'][-1],round(f['at']),f['spec'],m,y,'tank %.2f'%(1-math.exp(-o[0])),'kill %.0f real %.0f'%(o[2],f['o']['fight_s']),f['o']['outcome'],[(round(z[0]),z[2]) for z in t][:3])
print('spec level | fights | tank chance summed whole, to the first event | with a death or save | with a death')
for k,g in sorted(G.items()): print(*k,'|',g[0],'| %.2f %.2f |'%(g[1],g[4]),g[2],'|',g[3])
