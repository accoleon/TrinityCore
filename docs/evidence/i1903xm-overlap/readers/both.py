# /// script
# requires-python = ">=3.12"
# dependencies = ["click>=8.5,<9"]
# ///
import sys,importlib.util,importlib.machinery,sqlite3,json
from collections import defaultdict,Counter
from statistics import median
sys.dont_write_bytecode=True
R='/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare'
sys.path[:0]=['/home/accoleon/wowmidnight/tools/mplus-compare','/home/accoleon/wowmidnight/tools/lib']
l=importlib.machinery.SourceFileLoader('mpc',R); s=importlib.util.spec_from_loader('mpc',l); m=importlib.util.module_from_spec(s); sys.modules['mpc']=m; l.exec_module(m)
DIVE,FEAST=1238439,1238725
def show(lab,hits,secs):
    """hits (t,who,spell,amount after absorb+absorbed, share or None)"""
    out=[lab]
    for sp,n in ((DIVE,'Razor Dive'),(FEAST,'Feast')):
        hs=[h for h in hits if h[2]==sp]; 
        if not hs: out.append(f'{n}: none'); continue
        by=defaultdict(list)
        for h in hs: by[h[1]].append(h[0])
        runs=0;L=[]
        for ts in by.values():
            ts.sort(); a=ts[0];b=a
            for t in ts[1:]+[1e18]:
                if t-b>2.5: runs+=1; L.append(b-a); a=t
                b=t
        out.append(f"{n}: ticks {len(hs)} runs {runs} len {median(L):.1f}s k/tick {median(h[3] for h in hs)/1000:.0f} max {max(h[3] for h in hs)/1000:.0f}"+(f" share {100*median(h[4] for h in hs):.0f}%" if hs[0][4] else ''))
    d=defaultdict(lambda:[0,0])
    for h in hits: d[h[1],int(h[0])][h[2]==FEAST]+=h[3]
    both=[sum(v) for v in d.values() if v[0] and v[1]]; tot=Counter(k[0] for k,v in d.items() if v[0] and v[1])
    out.append(f"seconds with both on one member {len(both)} ({len(both)/max(secs,1)*60:.1f}/key-part min), median {median(both)/1000 if both else 0:.0f}k")
    print(' | '.join(out),flush=True)
k=sys.argv[1]
if k!='ours':
    wc=m.WclCache(m.runtime_root()/'cache'/'warcraftlogs'); ref=m.resolve_ref(k,wc); pl=ref.players(); hits=[];tank=ref.by_role('tank')
    try: ev=ref.events('DamageTaken','Friendlies',0,420)
    except m.Fail as e: print(k,str(e)[:120]); sys.exit()
    for e in ev:
        if e['type']=='damage' and e.get('abilityGameID') in (DIVE,FEAST) and e.get('targetID') in pl: hits.append((ref.fs(e['timestamp']),e['targetID'],e['abilityGameID'],e.get('unmitigatedAmount') or e['amount']+e.get('absorbed',0),None))
    a=[(e.get('amount',0)+e.get('absorbed',0)) for e in ev if e['type']=='damage' and e.get('abilityGameID')==FEAST]
    show(f"{k} +{ref.record.get('mythic_level')}",hits,420)
    c=Counter()
    for e in ref.events('Casts','Enemies',0,420,check=False): 
        if e.get('abilityGameID') in (1238687,1238725,1238439,1238438): c[e['abilityGameID'],e['type']]+=1
    print('    enemy casts',dict(c), 'taken k/tick after reductions',{n:round(median([e.get('amount',0)+e.get('absorbed',0) for e in ev if e['type']=='damage' and e.get('abilityGameID')==sp] or [0])/1000) for sp,n in ((DIVE,'dive'),(FEAST,'feast'))})
else:
    c=sqlite3.connect('/home/accoleon/wowmidnight-runtime/i1903xm-work/xf.sqlite'); st={}
    for t,p in c.execute("select t,payload from event_row where type='keystone' and feature='run' and payload like '%running%'"):
        d=json.loads(p); st.setdefault(d['instance_id'],t-(d.get('elapsed_ms') or 0))
    H=defaultdict(list);aft=defaultdict(list)
    for t,g,i,sp,o,dm,ab,mx in c.execute(f"select t,guid,instance_id,spell,original,damage,absorbed,max_hp from damage_taken where spell in ({DIVE},{FEAST})"):
        if i in st and t-st[i]<420000: H[i].append(((t-st[i])/1000,g,sp,o or 0,(dm or 0)/(mx or 1))); aft[sp].append((dm or 0))
    for i in sorted(H)[:5]: show(f'ours {i}',H[i],420)
    show('ours all 14',[(t,(i,g),s,o,sh) for i in H for t,g,s,o,sh in H[i]],420*14); print('  taken k/tick after reductions',{s:round(median(v)/1000) for s,v in aft.items()})
