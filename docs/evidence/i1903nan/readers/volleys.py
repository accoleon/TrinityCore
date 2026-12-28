#!/usr/bin/env python3
"""Each summon of three Volatile Totems: the strikes at 2.5 s, 5 s, ... as totems that struck, a member's mean share of its health a strike, and the lowest
health after each. log FILE.pkl... | wave FILE.sqlite"""
import pickle,sqlite3,sys,collections as C,statistics as S
def show(name,H):   # H: (t, who, share, health after)
    H.sort(); G=[]
    for h in H:
        if G and h[0]-G[-1][-1][0]<12: G[-1].append(h)
        else: G.append([h])
    for g in G:
        V=[]
        for h in g:
            if V and h[0]-V[-1][0][0]<1.2: V[-1].append(h)
            else: V.append([h])
        out=[]
        for v in V:
            n=max(C.Counter(h[1] for h in v).values()); low=min([h[3] for h in v if h[3] is not None] or [-1])
            out.append(f'+{v[0][0]-g[0][0]:.1f}: {n} x {100*S.mean(h[2] for h in v):.0f}% low {100*low:.0f}%')
        print(name,'at %.0f'%g[0][0],' | '.join(out))
if sys.argv[1]=='log':
    for f in sys.argv[2:]:
        d=pickle.load(open(f,'rb')); T=d['T']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000
        show(f[-12:-4],[(fs(e),e['targetID'],((e.get('amount') or 0)+(e.get('absorbed') or 0))/(e.get('maxHitPoints') or 1),(e.get('hitPoints') or 0)/(e.get('maxHitPoints') or 1) if e.get('maxHitPoints') else None)
            for e in T['DamageTaken','Friendlies'] if e.get('abilityGameID')==1309931 and e.get('targetID') in pl and (e.get('maxHitPoints') or 0)>1000])
else:
    d=sqlite3.connect(f'file:{sys.argv[2]}?mode=ro',uri=True)
    for i,s0,rt in d.execute('select instance_id,started_ms,route from keystone_run order by instance_id').fetchall():
        show(f'{i} {rt}',[((t-s0)/1e3,g,((h or 0)+(a or 0))/(m or 1),hp/(m or 1)) for t,g,h,a,m,hp in d.execute('select t,guid,health_removed,absorbed,max_hp,hp from damage_taken where instance_id=? and spell=1309931',(i,))])
