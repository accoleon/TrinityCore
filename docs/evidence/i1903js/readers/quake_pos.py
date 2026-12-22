"""quake_pos.py REF..: at every landing of Earthquake 1247366 in a stored retail run: the distance between the two hit players, from each unhit player to the nearest hit one (places within 1 s), and every player's yards to Nanea at the cast's begin, its end and 3 s later"""
import sys,math,bisect
from refmat import *
allu=[]; allp=[]
for sel in sys.argv[1:]:
    try: r=ref(sel); act,ab=r.master(); pl=r.players()
    except Exception as x: print(sel,'no',x); continue
    END=2000; gid=lambda a: act.get(a,{}).get('gameID'); pos=C.defaultdict(list); hits=[]; cast=[]; miss=[]
    for kind,side in (('Casts','Friendlies'),('DamageDone','Friendlies'),('DamageTaken','Friendlies'),('Healing','Friendlies'),('Casts','Enemies')):
        try: ev=list(r.events(kind,side,0,END,check=False))
        except Exception as x: miss.append((kind,side,str(x)[:60])); continue
        for e in ev:
            t=r.fs(e['timestamp'])
            if e.get('x') is not None:
                w='source' if e.get('resourceActor')==1 else 'target'; g=e.get(w+'ID')
                if g in pl or gid(g)==244889: pos[g if g in pl else 'N'].append((t,e['y']/100,-e['x']/100))
            if kind=='DamageTaken' and e.get('abilityGameID')==1247366 and e.get('type')=='damage': hits.append((t,e['targetID']))
            if kind=='Casts' and side=='Enemies' and e.get('abilityGameID')==1296722: cast.append((t,e['type']))
    for v in pos.values(): v.sort()
    def at(g,t,w=1.0):
        v=pos.get(g,[]); i=bisect.bisect_left(v,(t,-9e9,0)); q=[x for x in v[max(0,i-1):i+1] if abs(x[0]-t)<=w]; return min(q,key=lambda x:abs(x[0]-t))[1:] if q else None
    sp={g:i['spec'].split('-')[-1][:5]+i['role'][0] for g,i in pl.items()}; L=[]
    for t,g in sorted(hits):
        if L and t-L[-1][0]<1: L[-1][1].add(g)
        else: L.append([t,{g}])
    print('==',sel,'level',r.record.get('level') or '', 'landings',len(L),miss)
    for t,H in L:
        P={g:at(g,t) for g in pl}; N=at('N',t,2.5); h=[P[g] for g in H if P[g]]
        pair=math.dist(*h) if len(h)==2 else None; un={sp[g]:round(min(math.dist(P[g],q) for q in h),1) for g in pl if g not in H and P[g] and h}
        if pair is not None: allp.append(pair)
        allu+=un.values()
        f=lambda dt: {sp[g]:round(math.dist(at(g,t+dt),at('N',t+dt,2.5))) for g in pl if at(g,t+dt) and at('N',t+dt,2.5)}
        print(f" {t:.1f} hit {[sp[g] for g in H]} pair {pair and round(pair,1)} unhit to nearest hit {un} | to Nanea at -4 s {f(-4)} -2 {f(-2)} landing {f(0)} +1.5 {f(1.5)} +4 {f(4)}")
print('pairs',sorted(round(x,1) for x in allp)); print('unhit',sorted(allu))
