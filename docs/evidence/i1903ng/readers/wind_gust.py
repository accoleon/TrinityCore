import sys,collections as C
sys.path.insert(0,__file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil; mpc=abil.mpc
for rid,r,end in abil.refs(['26968381']):
    pl=r.players(); i=[k for k,p in pl.items() if p['spec']=='Shaman-Elemental'][0]
    ev=[e for e in r.events('Buffs','Friendlies',0,end,check=False) if e.get('abilityGameID')==263806 and e.get('targetID')==i]
    print(len(ev),C.Counter(e['type'] for e in ev),C.Counter(e.get('stack') for e in ev),'sources',C.Counter(e.get('sourceID')==i for e in ev))
    print([(round(r.fs(e['timestamp']),1),e['type'],e.get('stack')) for e in ev][:45])
    cs=sorted((t,x) for t,x,_,_ in mpc.ref_player_casts(r,0,end)[i]); c=C.Counter()
    for e in ev:
        if e['type'] in('refreshbuff','applybuff','applybuffstack'):
            t=r.fs(e['timestamp']); n=[x for a,x in cs if -.15<=t-a<=.15]; c[tuple(n[:2])]+=1
    print(c.most_common(12)); print(C.Counter(x for _,x in cs).most_common(14))
    sp=0;a=None
    for e in ev:
        t=r.fs(e["timestamp"])
        if e["type"]=="applybuff": a=t
        if e["type"]=="removebuff" and a is not None: sp+=t-a;a=None
    print("uptime s",round(sp),"of",round(end)); print("removed after Stormkeeper",[round(min([t-x for x,s in cs if s==191634 and x<=t]or[-1]),1) for t in [r.fs(e["timestamp"]) for e in ev if e["type"]=="removebuff"]])
