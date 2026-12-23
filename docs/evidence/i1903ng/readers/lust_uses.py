import sqlite3,json,sys,collections as C
sys.path.insert(0,__file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil; mpc=abil.mpc
S={'Rogue-Subtlety','Warrior-Arms','Shaman-Elemental','Druid-Feral','Rogue-Outlaw','DemonHunter-Havoc','DeathKnight-Frost'}
L={2825,32182,80353,390386}
def show(tag,cast,hits,end):
    # hits (t,amount,target)
    secs=C.defaultdict(set)
    for t,a,g in hits: secs[int(t)].add(g)
    tot=len(hits); dm=sum(h[1] for h in hits)
    act=len(secs)
    out=[];hh=dd=0;sec=0
    for c in cast:
        w=[h for h in hits if c<=h[0]<c+40]
        k=[len(secs[x]) for x in range(int(c),int(c)+40) if x in secs]
        hh+=len(w);dd+=sum(x[1] for x in w);sec+=len(k)
        out.append(f"{c:.0f}s({sum(k)/max(1,len(k)):.1f}t {len(k)}s {100*len(w)/tot:.0f}%)")
    # best placement by damage, cast gap 600
    best=[0]*(int(end)+700); 
    per=C.Counter()
    for t,a,g in hits: per[int(t)]+=a
    win=[0]*(int(end)+700); s=sum(per[x] for x in range(40)); 
    for t in range(int(end)):
        win[t]=s; s+=per[t+40]-per[t]
    for t in range(int(end)-1,-1,-1): best[t]=max(best[t+1],win[t]+best[t+600])
    print(f"{tag:22s} end {end:.0f} active {act} | hits {100*hh/tot:.0f}% dmg {100*dd/dm:.0f}% | best placement dmg {100*best[0]/dm:.0f}% | "+' '.join(out),flush=True)
for rid,r,end in abil.refs():
    pl,own=r.players(),r.owner();fr=set(pl)|set(own);h=[]
    for e in mpc.ref_damage_events(r,0,end):
        if e['type']!='damage':continue
        o=e.get('sourceID');o=o if o in pl else own.get(o)
        if o is None or pl[o]['spec'] not in S or e.get('targetID') in fr or not e.get('amount'):continue
        h.append((r.fs(e['timestamp']),e['amount'],(e['targetID'],e.get('targetInstance',0))))
    cs=[]
    for a,v in mpc.ref_player_casts(r,0,end).items(): cs+=[t for t,x,_,_ in v if x in L]
    show('log '+rid,sorted(cs),h,end)
db=mpc.Ours(sys.argv[1])
for P in db.parties():
    h=[];cs=[]
    for g,m in P.members.items():
        for t,_,d in db.rows([g],'metrics','aura',P.start,P.last,P.run):
            if d.get('spell') in L and d.get('what')=='apply': cs.append((t-P.start)/1000)
        if m['spec'] not in S: continue
        for t,_,d in db.rows([g],'damage','done',P.start,P.last,P.run):
            if d.get('target_entry') and d.get('amount') and not d.get('reflected'): h.append(((t-P.start)/1000,d['amount'],d['target_guid']))
    cs.sort(); u=[]
    for c in cs:
        if not u or c-u[-1]>60:u.append(c)
    show(f'ours {P.suffix} +{P.level}',u,h,(P.last-P.start)/1000)
