"""mw.py: Mother's Wrath in both logs: stacks on each Territorial Matriarch over time, deaths of Yearlings and Matriarchs in each fight, the swings by stacks"""
import sys,importlib.machinery,importlib.util,pickle,collections as C,statistics as st
from pathlib import Path
ROOT=Path('/home/accoleon/wowmidnight'); sys.path[:0]=[str(ROOT/'tools/lib'),str(ROOT/'dev-tools/wowdb2')]
l=importlib.machinery.SourceFileLoader('mpc',str(ROOT/'tools/mplus-compare/mplus-compare')); s=importlib.util.spec_from_loader('mpc',l); mpc=importlib.util.module_from_spec(s); l.exec_module(mpc)
sys.path.insert(0,'.'); import lib
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs'); S=lib.load('S.pkl')
STK={}
for rid in('26968381','22980036'):
    r=mpc.resolve_ref(rid,cache); pl=r.players(); act,names=r.master(); tank=next(i for i,p in pl.items() if p['role']=='tank'); s=S[rid]
    try: B=list(r.events('Buffs','Enemies'))
    except Exception as x:
        print(rid,str(x)[:200]); B=list(r.events('Buffs','Enemies',hi_s=400,check=False))
    ch=C.defaultdict(list); f=lambda e:r.fs(e['timestamp'])-7.1
    for e in B:
        if e['abilityGameID']==1238053: 
            g=f"{e['targetID']}.{e.get('targetInstance',0)}"; ch[g].append((f(e),e['type'],0 if e['type']=='removebuff' else e.get('stack') or 1))
    STK[rid]=dict(ch); import bisect
    def stacks(g,t):
        v=[x for x in ch.get(g,()) if x[1]!='refreshbuff' and x[0]<=t]; return v[-1][2] if v else 0
    sw=C.defaultdict(list)
    for e in r.events('DamageTaken'):
        if e['type']=='damage' and e.get('targetID')==tank and e['abilityGameID']==1 and act.get(e.get('sourceID'),{}).get('gameID')==241808 and e.get('unmitigatedAmount'):
            t=f(e); g=f"{e['sourceID']}.{e.get('sourceInstance',0)}"; sw[stacks(g,t)].append((e['unmitigatedAmount'],e.get('amount',0)+e.get('absorbed',0)))
    print(rid,'swings of a Matriarch at the tank by stacks: n, median raw k, median k after reductions',{k:(len(v),round(st.median(x[0] for x in v)/1e3),round(st.median(x[1] for x in v)/1e3)) for k,v in sorted(sw.items())})
    for a,b in lib.spans([i for i in range(s.n) if s.alive.get(i) and s.fight[i]],6):
        M=[g for g in s.life if s.ent[g]==241808 and a-1<=s.life[g][0]<=b]; Y=[g for g in s.life if s.ent[g]==241809 and a-1<=s.life[g][0]<=b]
        if not M: continue
        print('  fight',a,b,'Matriarchs dead at',sorted(round(s.kill.get(g,-1)) for g in M),'Yearlings at',sorted(round(s.kill.get(g,-1)) for g in Y))
        for g in M: print('     ',g,[(round(t),y.replace('buff',''),k) for t,y,k in ch.get(g,()) if y!='refreshbuff'])
pickle.dump(STK,open('mw.pkl','wb'))
