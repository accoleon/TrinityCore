# The logged parties: (1) creatures struck before a boss began and still alive after it, the share of their damage still to come; (2) at the start of each
# gather (the first damage on three or more fresh creatures within 6 s after a lull of new ones) what is left of the last one; (3) who deals the last share.
import sys,importlib.machinery,importlib.util
from pathlib import Path
from collections import defaultdict,Counter
R='/home/accoleon/wowmidnight/tools/'
sys.path[:0]=[R+'mplus-compare',R+'mplus-run',R+'lib']
def load(n,p):
    l=importlib.machinery.SourceFileLoader(n,p); m=importlib.util.module_from_spec(importlib.util.spec_from_loader(n,l)); sys.modules[n]=m; l.exec_module(m); return m
MC=load('mplus_compare',R+'mplus-compare/mplus-compare')
import places
BOSS={'The Hoardmonger','Sentinel of Winter','Nalorakk'}
SKIP={'Glacial Tomb','Fractured Shard','Volatile Totem'}
for sel in sys.argv[1:]:
    r=MC.resolve_ref(sel,MC.WclCache(str(MC.runtime_root()/'cache/warcraftlogs')))
    pl,ow,(act,ab)=r.players(),r.owner(),r.master()
    hits=defaultdict(list)
    for e in MC.ref_damage_events(r,None,None):
        s,t=e.get('sourceID'),e.get('targetID')
        if e['type']!='damage' or not(s in pl or s in ow) or t in pl or t in ow: continue
        n=act.get(t,{}).get('name',str(t))
        if n in SKIP: continue
        hits[(n,t,e.get('targetInstance',0))].append((r.fs(e['timestamp']),ow.get(s,s),e.get('amount',0)+e.get('absorbed',0),e.get('abilityGameID')))
    for v in hits.values(): v.sort(key=lambda x:x[0])
    first={k:v[0][0] for k,v in hits.items()}; last={k:v[-1][0] for k,v in hits.items()}; tot={k:sum(x[2] for x in v) for k,v in hits.items()}
    print('##',sel)
    def leftat(t):
        return [(k,sum(x[2] for x in hits[k] if x[0]>=t),last[k]-t) for k in hits if first[k]<t-1.5 and last[k]>t+0.5 and k[0] not in BOSS and tot[k]>2e6]
    for k in sorted(hits,key=first.get):
        if k[0] in BOSS:
            print(f"  boss {k[0]} {first[k]:.0f}: "+('; '.join(f"{a[0]} {l/1e6:.1f}M left ({100*l/tot[a]:.0f}%) lives {s:.0f} s" for a,l,s in leftat(first[k])) or 'nothing alive'))
    # gathers
    starts=sorted(first[k] for k in hits if k[0] not in BOSS and tot[k]>2e6); g=[]
    for t in starts:
        if g and t-g[-1][-1]<=9: g[-1].append(t)
        else: g.append([t])
    rows=[]
    for q in g:
        if len(q)<3: continue
        rows.append((q[0],len(q),leftat(q[0])))
    n0=sum(1 for x in rows if not x[2]); print(f"  gathers {len(rows)}, begun with nothing alive {n0}")
    for t,n,l in rows:
        if l: print(f"    {t:.0f} s, {n} drawn: "+'; '.join(f"{a[0]} {x/1e6:.1f}M ({100*x/tot[a]:.0f}%) lives {s:.0f} s" for a,x,s in l))
    # the last creatures of each gather: from the moment two or fewer live, who strikes and with what
    share=Counter(); spells=defaultdict(Counter); members=[]; dur=[]
    bossspan=[(first[k],last[k]) for k in hits if k[0] in BOSS]
    for k in hits:
        if k[0] in BOSS or tot[k]<5e6 or any(a<=last[k]<=b for a,b in bossspan): continue
        others=[o for o in hits if o!=k and first[o]<last[k]-1 and last[o]>last[k]-1 and tot[o]>2e6]
        later=[o for o in hits if first[o]<last[k] and last[o]>last[k] and tot[o]>2e6]
        if later: continue
        t0=max([last[o] for o in hits if o!=k and first[o]<last[k] and last[o]<=last[k]] or [first[k]]); t0=max(t0,first[k]) 
        x=[h for h in hits[k] if h[0]>=t0]; s=sum(h[2] for h in x)
        if last[k]-t0<1 or not s: continue
        by=Counter(); 
        for h in x: by[h[1]]+=h[2]; spells[pl[h[1]]['spec']][ab.get(h[3],h[3])]+=h[2]
        dur.append((k[0],round(last[k]-t0,1),round(s/1e6,1),round(s/1e6/(last[k]-t0),2),sum(1 for m,a in by.items() if a>.1*s)))
        for m,a in by.items(): share[pl[m]['spec']]+=a
    print('   alone at the end (creature, s, M, M a s, members with over a tenth):',dur)
    S=sum(share.values()) or 1
    print('   who: '+', '.join(f"{m} {100*a/S:.0f}% ("+', '.join(str(z) for z,_ in spells[m].most_common(4))+')' for m,a in share.most_common()))
