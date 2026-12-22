"""logside.py: the idle seconds of the damage dealers in the same event windows, the +24 logs and ours: before the own interrupt, after the death of the
creature last struck, from boon use, while stepping (moved over 3 yd in the stretch), out of melee reach; per 100 s of combat."""
from gaps import *
r,o=pickle.load(open(W/'gaps.pkl','rb')); cache=mpc.WclCache(mpc.runtime_root()/'cache'/'warcraftlogs')
A=C.Counter(); I=C.Counter()
def ov(g,a,b): return sum(max(0,min(q,b)-max(p,a)) for p,q in g)
def uni(iv):
    out=[]
    for a,b in sorted(iv):
        if out and a<=out[-1][1]: out[-1][1]=max(b,out[-1][1])
        else: out.append([a,b])
    return out
RF={}
def ref(rid):
    if rid in RF: return RF[rid]
    try: rf=mpc.resolve_ref(rid,cache)
    except mpc.Fail:
        d=json.load(open(ROOT/f'.claude/worktrees/mplus-refs-den/docs/reference/mplus/den-of-nalorakk/{rid}.json')); rf=mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}",cache)
    end=rf.fs(rf.end_ms) if rf.end_ms else 2400
    act,ab=rf.master(); pl=rf.players()
    kicks=C.defaultdict(list)
    KN={'Kick','Pummel','Skull Bash','Wind Shear','Mind Freeze','Rebuke','Spear Hand Strike'}
    for e in rf.events('Casts','Friendlies',0,end,check=False):
        n=ab.get(e.get('abilityGameID'),''); 
        if e.get('type')=='cast' and n in KN: kicks[e['sourceID']].append(rf.fs(e['timestamp']))
        if 'ncense' in n: kicks['inc',e['sourceID']].append((rf.fs(e['timestamp']),n,e['type']))
    dt=C.defaultdict(list)
    try:
        for e in rf.events('DamageTaken','Friendlies',0,end,check=False):
            n=ab.get(e.get('abilityGameID'),'');dt[e.get('targetID')].append((rf.fs(e['timestamp']),n,e.get('amount',0)))
    except Exception as e: print(e)
    dm=mpc.ref_player_damage(rf,0,end); last={}
    for g,v in dm.items():
        for x in v: last[x[5]]=max(last.get(x[5],0),x[0])
    RF[rid]=(rf,pl,kicks,dt,dm,last,act); return RF[rid]
if __name__=='__main__':
    for rid in sorted({x['run'] for x in r}):
        rf,pl,k,dt,dm,last,act=ref(rid)
        print(rid,{p['spec']:len(k[g]) for g,p in pl.items()},'incense',{(pl.get(g[1]) or {}).get('spec'):v[:4] for g,v in k.items() if isinstance(g,tuple)})
        c=C.Counter(); s=C.Counter()
        for g,v in dt.items():
            for t,n,a in v:
                if 'Rotten' in n and g in pl: c[pl[g]['spec']]+=1; s[pl[g]['spec']]+=a
        print('   Rotten Ground ticks taken',dict(c),{a:round(b/1e6,1) for a,b in s.items()})
