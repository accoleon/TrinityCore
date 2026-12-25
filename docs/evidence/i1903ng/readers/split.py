import importlib.util, sys, pickle, os
from importlib.machinery import SourceFileLoader
from collections import defaultdict, Counter
CLI="/home/accoleon/wowmidnight/tools/mplus-compare/mplus-compare"
l=SourceFileLoader("mc",CLI); M=importlib.util.module_from_spec(importlib.util.spec_from_loader("mc",l)); sys.modules["mc"]=M
_a=sys.argv; sys.argv=["x"]; l.exec_module(M); sys.argv=_a
from pathlib import Path
BOSS=241812
def refside(run,lo=-20,hi=900):
    f=f"/tmp/ng/ref{run}.pk"
    if os.path.exists(f): return pickle.load(open(f,"rb"))
    cache=M.WclCache(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
    ref=M.resolve_ref(run,cache); ref=ref[0] if isinstance(ref,tuple) else ref
    act,ab=ref.master(); pl=ref.players()
    hi=min(hi,1500)
    hits=[(t,a,s,am,act.get(int(k.split('.')[0]),{}).get('gameID'),k,cr,pet) for a,r in M.ref_player_damage(ref,lo,hi).items() for t,s,am,pet,cr,k in r]
    casts=[(t,a,s,(act.get(tg) or {}).get('gameID'),e.get('spellPower'),e.get('attackPower'),e.get('classResources')) for a,r in M.ref_player_casts(ref,lo,hi).items() for t,s,tg,e in r]
    begin=[(ref.fs(e['timestamp']),e['sourceID'],e['abilityGameID']) for e in ref.events("Casts","Friendlies",lo,hi) if e['type']=='begincast' and e.get('sourceID') in pl]
    names=dict(ab) if isinstance(ab,dict) else {}
    d=dict(members={a:p['spec'] for a,p in pl.items()},hits=sorted(hits,key=lambda x:x[0]),casts=sorted(casts,key=lambda x:x[0]),names=names,begin=begin)
    pickle.dump(d,open(f,"wb")); return d
def ours(db,suffixes=None,run=None):
    o=M.Ours(db); out=[]
    for P in o.parties(level=20):
        lo,hi=P.start-20000,P.start+1100000
        g=",".join(map(str,P.members))
        hits=[((t-P.start)/1000,gu,s or 0,a,e,ug,bool(fl&2),src) for t,gu,s,a,e,ug,fl,src in o.q(f"select d.t,d.guid,d.spell,coalesce(d.amount,0)+coalesce(d.absorbed,0),u.entry,u.guid,d.flags,coalesce(s.entry,0) from damage_done d join unit u on u.id=d.target left join unit s on s.id=d.source where d.run_id=? and d.guid in ({g}) and d.t between ? and ? and u.entry order by d.t",P.run,lo,hi)]
        casts=[]
        for m in P.members:
            casts+=[((t-P.start)/1000,m,s,d.get('target_entry')) for t,s,_,d in M.dedupe_casts(M.our_casts(P,m,lo,hi,("rotation","heal","cooldown","kick","item","lust")))]
        out.append(dict(label=P.suffix,members={m:x['spec'] for m,x in P.members.items()},hits=hits,casts=sorted(casts,key=lambda x:x[0]),P=P,run=P.run,inst=P.instance,start=P.start))
    return out
SP=M.Spells()
def nm(x,extra={}):
    if x in(0,1): return 'Melee'
    v=extra.get(x); v=v if isinstance(v,str) else (v or {}).get('name') if v else None
    return v or SP.name(x)
def stack0(hits,n=8):
    b=defaultdict(set)
    for h in hits: b[int(h[0])].add(h[5])
    for s in sorted(b):
        if len(b[s])>=n and len(b.get(s+1,()))>=n: return s
def boss0(hits):
    t=[h[0] for h in hits if h[4]==BOSS]
    return min(t) if t else None
def bossend(hits): return max(h[0] for h in hits if h[4]==BOSS)
def table(side,m,a,n,boss,names):
    R=defaultdict(lambda:[0,0,0,0,0,set()]); C=Counter()
    for h in side['hits']:
        if h[1]==m and a<=h[0]<a+n and (not boss or h[4]==BOSS):
            r=R[nm(h[2],names)]; r[0]+=h[3]; r[1]+=1; r[2]+=h[6]
            if not h[6]: r[3]+=h[3]; r[4]+=1
            r[5].add(h[2])
    for c in side['casts']:
        if c[1]==m and a<=c[0]<a+n: C[nm(c[2],names)]+=1
    return R,C
