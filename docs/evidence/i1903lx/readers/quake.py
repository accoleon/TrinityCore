from gaps import *
cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')
r,_o=pickle.load(open(W/'gaps.pkl','rb')); del _o
for rid in sorted({x['run'] for x in r}):
    try: rf=mpc.resolve_ref(rid,cache)
    except mpc.Fail:
        d=json.load(open(ROOT/f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json')); rf=mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}",cache)
    pl=rf.players(); end=rf.fs(rf.end_ms)
    ev=[]
    for kind in('Debuffs',):
        try: ev=[e for e in rf.events(kind,'Friendlies',0,end,check=False) if e.get('abilityGameID') in(1247367,1247366) and e['type'] in('applydebuff','removedebuff')]
        except Exception as x: print(x)
    on={}
    for e in ev:
        t=rf.fs(e['timestamp']);k=(e['targetID'],e['abilityGameID'])
        if e['type']=='applydebuff': on[k]=t
        elif k in on:
            a=on.pop(k); key=f"{e['targetID']}.0"; p=rf.near(key,a,1.5); q=rf.near(key,t,1.5); V=[z for z in rf.positions().get(key,[]) if a<=z[0]<=t]
            cs=[c for c in rf.events('Casts','Friendlies',a,t,check=False) if c.get('sourceID')==e['targetID'] and c['type']=='cast' and c['abilityGameID'] in ONGCD]
            path=sum(math.dist(u[1:3],v[1:3]) for u,v in zip(V,V[1:])) if V else None
            print(rid,pl.get(e['targetID'],{}).get('spec'),k[1],f"{a:.1f} {t-a:.1f}s net {math.dist(p[1:3],q[1:3]):.0f} yd" if p and q else 'no pos',f"path {path:.0f}" if path else '',len(cs),'casts')
