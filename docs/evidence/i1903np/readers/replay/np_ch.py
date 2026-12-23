import sys; sys.argv=['x']
import choose as X, replay as R
for f in R.F:
    if f['o'].get('free') or f['boss']: continue
    s=X.setup(f)
    if not s: continue
    U,T,bes,j=s; n=X.choose(f,True); took=[u for u in U if u[0] in T]; r=X.chance(f,took,bes,j,True)
    print(f['src'],f['group'][-2:],f['level'],round(f['at']),'took',sum(len(u[1]) for u in took),'chance %.2f'%r[0],'kill %d real %d'%(r[1],f['o']['fight_s']),'chosen',sum(len(u[1]) for u in n[0]),'forced' if n[3] else '','rumbler' if any(X.SP[s][0]==241911 for u in took for s in u[1]) or any(l[1]==241911 for l in bes) else '','DIED' if f['deaths'] else 'survived')
