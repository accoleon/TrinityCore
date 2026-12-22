"""refcrit.py: the reference Outlaw's crits over the nearest plain hit of the same ability on the same creature within 4 s with the same buffs, by ability; whole run"""
import sys,importlib.machinery,importlib.util,collections as C,statistics as st
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path.insert(0,str(ROOT/'tools/lib'))
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
r=mpc.resolve_ref('26582959',mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')); E=[]
a=0
while a<1650:
    try: E+=[(r.fs(e['timestamp']),e) for e in r.events('DamageDone','Friendlies',a,a+25)]
    except mpc.Fail as x: 
        if a==0: print(str(x)[:200])
    a+=25
who=int(sys.argv[1]); H=C.defaultdict(list)
for t,e in E:
    if e['type']=='damage' and e.get('sourceID')==who and not e.get('tick'):
        H[e['abilityGameID'],e.get('targetID'),e.get('targetInstance')].append((t,(e['amount']+e.get('absorbed',0)+e.get('overkill',0))/max(1,e.get('unmitigatedAmount') or 1e12),e.get('hitType')==2,set((e.get('buffs') or '').split('.'))))
print(len(E)); R=C.defaultdict(list)
for (s,*_),L in H.items():
    for t,a,c,b in L:
        if not c: continue
        n=[(abs(u-t),x) for u,x,k,q in L if not k and x>0 and abs(u-t)<6 ]
        if n: R[s].append(a/min(n)[1])
for s,q in sorted(R.items(),key=lambda x:-len(x[1]))[:16]:
    h=C.Counter(round(x*20)/20 for x in q); print(s,'',len(q),'median',round(st.median(q),2),sorted(h.items()))
