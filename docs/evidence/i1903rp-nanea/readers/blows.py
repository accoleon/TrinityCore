#!/usr/bin/env python3
"""Every blow on Volatile Totems by one spec, totem by totem, as `seconds spell thousands`: log FILE.pkl SPEC | wave FILE.sqlite SPEC-ID ROUTE."""
import pickle,sqlite3,sys,collections as C
mode,f,spec=sys.argv[1:4]
if mode=='log':
    d=pickle.load(open(f,'rb')); T=d['T']; act=d['act']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000
    gid=lambda i:(act.get(i) or {}).get('gameID'); own=lambda i: i if i in pl else (act.get(i) or {}).get('petOwner')
    sp=lambda i: pl[i].get('spec') if isinstance(pl.get(i),dict) else pl.get(i)
    D=C.defaultdict(list)
    for e in T['DamageDone','Friendlies']:
        if gid(e.get('targetID'))==272074: D[e.get('targetInstance',0)].append((fs(e),own(e.get('sourceID')),e['abilityGameID'],(e.get('amount') or 0)+(e.get('absorbed') or 0)))
    first=min(z[0] for v in D.values() for z in v)
    for u,v in sorted(D.items(),key=lambda x:x[1][0][0]):
        r=[z for z in v if sp(z[1]) and sp(z[1]).replace(' ','')==spec]
        if r: print(u,'at %.1f'%(v[0][0]-first),'alive to %.1f'%(v[-1][0]-v[0][0]),sum(z[3] for z in r)//1000,'k:',' '.join('%.1f/%d/%d'%(z[0]-v[0][0],z[2],z[3]//1000) for z in r))
else:
    d=sqlite3.connect(f'file:{f}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
    who={g:str(s) for g,s in d.execute('select guid,spec from keystone_member')}
    for i,s0 in d.execute('select instance_id,started_ms from keystone_run where route=?',(sys.argv[4],)):
        D=C.defaultdict(list)
        for t,g,u,s,a in d.execute('select damage_done.t,damage_done.guid,target,spell,amount from damage_done join unit on unit.id=target where damage_done.instance_id=? and entry=272074 and amount>0 order by 1',(i,)): D[u].append((t/1e3,g,s,a))
        for u,v in sorted(D.items(),key=lambda x:x[1][0][0]):
            r=[z for z in v if who.get(z[1])==spec]
            if r: print(i,'at %.0f'%(v[0][0]-s0/1e3),'alive to %.1f'%(v[-1][0]-v[0][0]),sum(z[3] for z in r)//1000,'k:',' '.join('%.1f/%d/%d'%(z[0]-v[0][0],z[2],z[3]//1000) for z in r))
