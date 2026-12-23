"""creatures (first hit, last hit, damage, wave, boss) and the party's dealers' damage a second of the logs and of ours, for lustreplay.cpp"""
import sys,collections as C
sys.path.insert(0,__file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil; mpc=abil.mpc
BOSS={241812,244100,246404}
def out(name,level,h,end,enc):
    seen=C.defaultdict(list)
    for t,a,g,b in h: seen[g].append((t,a,b))
    life=[]
    for g,v in seen.items():
        v.sort(); s=l=v[0][0]; d=0; b=v[0][2]
        for t,a,_ in v:
            if t-l>30: life.append([s,l,d,b]); s=t; d=0
            l=t; d+=a
        life.append([s,l,d,b])
    life=[x for x in life if x[2]>1e5]; life.sort()
    w=0; last=-99
    for x in life:
        if x[0]-last>=8: w+=1
        last=x[0]; x.append(w)
    ex=sum(sum(1 for v in life if v[0]<=t<=v[1])**.65 for t in range(int(end)+1)); dmg=sum(x[2] for x in life)
    per=C.Counter()
    for t,a,g,b in h: per[int(t)]+=a
    print('run',name,level,dmg/ex,int(end),len(life))
    for a,b,d,bo,ww in life: print(round(a,2),round(b,2),d,ww,int(bo))
    print(' '.join(str(per[t]) for t in range(int(end)+1)))
for rid,r,end in abil.refs():
    pl,own=r.players(),r.owner();fr=set(pl)|set(own);act,_=r.master();h=[]
    for e in mpc.ref_damage_events(r,0,end):
        if e['type']!='damage':continue
        o=e.get('sourceID');o=o if o in pl else own.get(o)
        if o is None or e.get('targetID') in fr or not e.get('amount'):continue
        h.append((r.fs(e['timestamp']),e['amount'],(e['targetID'],e.get('targetInstance',0)),act.get(e['targetID'],{}).get('gameID') in BOSS))
    out(rid,24,h,end,0)
db=mpc.Ours(sys.argv[1])
for P in db.parties():
    h=[]
    comp=db.q("select min(t) from event where run_id=? and type='keystone_complete' and guid in (%s)"%','.join(map(str,P.members)),P.run)[0][0]
    last=min(x for x in (comp,P.last) if x)
    for g in P.members:
        for t,_,d in db.rows([g],'damage','done',P.start,last,P.run):
            if d.get('target_entry') and d.get('amount') and not d.get('reflected'): h.append(((t-P.start)/1000,d['amount'],d['target_guid'],d['target_entry'] in BOSS))
    out('ours:'+P.suffix,P.level,h,(last-P.start)/1000,0)
