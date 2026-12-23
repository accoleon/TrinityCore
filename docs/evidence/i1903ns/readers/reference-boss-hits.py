"""Living creatures and their health at each boss's first hit in the stored retail runs of at least the given key level.
usage: uv run --with "click>=8.5" python3 reference-boss-hits.py LEVEL"""
import importlib.machinery,importlib.util,json,glob,sys
from collections import defaultdict
from pathlib import Path
R='/home/accoleon/wowmidnight/'
CLI=R+'tools/mplus-compare/mplus-compare'
l=importlib.machinery.SourceFileLoader('mc',CLI); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('mc',l)); l.exec_module(m)
cache=m.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
BOSS={241812:'Hoardmonger',244100:'Sentinel',246404:'Nalorakk'}
print('run      key fight               boss         hit_s idle_s creat health_M share% kill_s')
for f in sorted(glob.glob(R+'docs/reference/mplus/den-of-nalorakk/*.json')):
    d=json.load(open(f)); w=d['wcl']
    if d['mythic_level']<int(sys.argv[1]) or w.get('status')!='matched': continue
    rs=w.get('report_start_ms') or 0
    st=w.get('fight_start_ms') or w.get('start_ms') or w.get('start')
    if len(sys.argv)>2: print({k:v for k,v in w.items()})
    try:
        ref=m.RefFight(cache,w['report'],w['fight'],st-rs,w['fight_end_ms']-rs,d)
        ev=m.ref_damage_events(ref,None,None)
        ac,_=ref.master()
    except m.Fail as e:
        print(f[-13:-5],d['mythic_level'],'FAIL',str(e)[:160]); continue
    pl=set(a for a,x in ac.items() if x.get('type') in('Player','Pet'))
    by=defaultdict(list); party=[]
    for e in ev:
        if e['type']!='damage' or e.get('targetID') in pl or e.get('sourceID') not in pl: continue
        a=e.get('amount',0)+e.get('absorbed',0)
        t=ref.fs(e['timestamp']); by[(e['targetID'],e.get('targetInstance',0))].append((t,a)); party.append(t)
    for g,name in BOSS.items():
        ks=[k for k in by if ac.get(k[0],{}).get('gameID')==g]
        if not ks: continue
        b=min(ks,key=lambda k:by[k][0][0]); T=by[b][0][0]; end=by[b][-1][0]
        prev=[t for t in party if t<T-0.05]; idle=T-max(prev) if prev else 0
        n=0;h=0;full=0;who=defaultdict(list)
        for k,v in by.items():
            if ac.get(k[0],{}).get('gameID') in BOSS: continue
            if v[0][0]<=T and v[-1][0]>T:
                left=sum(a for t,a in v if t>T); tot=sum(a for t,a in v)
                if left>1e5: n+=1;h+=left;full+=tot;who[ac.get(k[0],{}).get('name')].append(round(T-v[0][0],1))
        print(f[-13:-5],'+%d'%d['mythic_level'],ref.label.ljust(20),name.ljust(12),'%6.0f %5.1f %4d %8.1f %5.0f %6.0f'%(T,idle,n,h/1e6,100*h/full if full else 0,end-T), '; '.join('%s x%d hit %s s before'%(a,len(b),'/'.join(map(str,sorted(b)))) for a,b in who.items()))
