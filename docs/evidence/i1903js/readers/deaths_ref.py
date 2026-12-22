"""deaths_ref.py: the 23 to 25 runs of the pooled list: player deaths during Loa Speaker Nanea's fight (Warcraft Logs, Deaths), the killing ability, and Volatile Flames 1309931 hits on that player between his death and her end"""
import sys,json,collections as C
sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903js/tree/docs/evidence/i1903al'); import recon
R=json.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ja/work/retail.json'))
w=recon.wcllib.GuardedWcl(recon.CACHE,offline='--fetch' not in sys.argv,reserve=300,wait=False,log=lambda m:print(m,file=sys.stderr))
runs=recon.runs(); K=C.Counter(); n=0
for i,(lev,code,fight) in enumerate(runs):
    if lev<20: continue
    x=next((u for u in R['units'] if u['run']==i and u['entry']==244889 and len(u['casts'])>7),None)
    if not x: continue
    try: ev=recon.events(w,code,fight,'Deaths','Friendlies')
    except Exception as e: print(code,str(e)[:90]); continue
    f=recon.meta(w,code,fight)['fights'][0]; t0=f['startTime']; n+=1
    a=min(c[0] for c in x['casts']); b=max([c[0] for c in x['casts']]+[h[0] for h in x['hits']])
    fl=[(h[0],h[3]) for u in R['units'] if u['run']==i and u['entry']==272074 for h in u['hits'] if h[1]==1309931]
    for e in ev:
        t=(e['timestamp']-t0)/1000
        if e['type']=='death' and a-1<=t<=b+3: K[e.get('killingAbilityGameID')]+=1; print(f"+{lev} {code} death {t:.1f} player {e['targetID']} by {e.get('killingAbilityGameID')} at {t-a:.0f} s of {b-a:.0f}; flames on him after {[round(q-t,1) for q,g in fl if g==e['targetID'] and q>t]}, on others {len({round(q,1) for q,g in fl if g!=e['targetID'] and q>t+3})}")
print(n,'runs',K)
