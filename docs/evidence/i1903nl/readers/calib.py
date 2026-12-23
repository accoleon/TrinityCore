"""calib.py: the base's projection over every recorded gather of the two sets, with the creatures it met: chance against deaths, projected against real kill, the members' lows."""
import collections as C, math, statistics as S, sys, replay as R
from fights import W
base,tree=R.libs(); R.rows(True); rows=[]
for f in R.F:
    if f['src'] not in ('nb','mj') or not R.judged(f): continue
    ch,o=R.project(base,f); sc,so=R.seen(base,f); ov=f['o']['outcome']=='overlapped'
    deaths=[d for d in f['deaths'] if d[0]<=f['o']['fight_s']+1]
    rows.append(dict(f=f,full=ch,seen=sc,stored=f['d']['proj_death_chance'],kill=o[2],real=f['o']['fight_s'],ov=ov,died=bool(deaths),deaths=deaths,n=sum(1 for l in f['life'].values() if l[2] in R.SEED),tank=so[0],oth=so[1],low=f['o'].get('members')))
def tab(n,v):
    if not v: return
    br=sum((x['seen']-x['died'])**2 for x in v)/len(v); bs=sum((x['stored']-x['died'])**2 for x in v)/len(v)
    print(f"{n:34} {len(v):3} gathers {sum(x['died'] for x in v):2} with a death, expected {sum(x['seen'] for x in v):5.1f} | Brier {br:.3f} stored {bs:.3f}")
for s in ('nb','mj'):
    for sp in ('Blood','Brewmaster'):
        for lv in (20,24): tab(f"{s} {sp} +{lv}",[x for x in rows if x['f']['src']==s and x['f']['spec']==sp and x['f']['level']==lv])
for lv in (20,24,None):
    A=[x for x in rows if lv in (None,x['f']['level'])]; tab(f"all +{lv}",A)
    for a,b in ((0,.1),(.1,.2),(.2,.3),(.3,.4),(.4,.55),(.55,1.01)): tab(f"   {a:.2f}-{b:.2f}",[x for x in A if a<=x['seen']<b])
k=[x for x in rows if not x['ov'] and not x['died'] and x['kill']>0]
for lv in (20,24): v=[x['real']/x['kill'] for x in k if x['f']['level']==lv]; print('kill real/projected',lv,len(v),'median %.2f'%S.median(v),'quartiles',[round(q,2) for q in S.quantiles(v,n=4)])
if '--rows' in sys.argv:
    for x in rows:
        f=x['f']; print(f['src'],f['group'][-2:],f['spec'][:5],f['level'],f"{f['at']:.0f}s",f['d']['route_pulls'][:32],'n',x['n'],'+',f['d']['beside'],'stored %.2f full %.2f seen %.2f (t %.2f o %.2f)'%(x['stored'],x['full'],x['seen'],x['tank'],x['oth']),'kill %d real %d %s'%(x['kill'],x['real'],f['o']['outcome']),'died',[(round(d[0]),d[1],d[2],d[3]) for d in x['deaths'][:2]])
print('intensity: tank expected %.1f, seen %d; others expected %.1f, seen %d'%(sum(x['tank'] for x in rows),sum(1 for x in rows if x['deaths'] and x['deaths'][0][1]=='t'),sum(x['oth'] for x in rows),sum(1 for x in rows if x['deaths'] and x['deaths'][0][1]!='t')))
for n,sel in (('Blood 20',lambda f:f['spec']=='Blood' and f['level']==20),('Blood 24',lambda f:f['level']==24),('Brew 20',lambda f:f['spec']!='Blood')):
    J=[x['f'] for x in rows if sel(x['f'])]; print(n,len(J),R.fit(tree,J)); tree.constants(1.6,14.0)
J=[x['f'] for x in rows]; print('both',R.fit(tree,J))
