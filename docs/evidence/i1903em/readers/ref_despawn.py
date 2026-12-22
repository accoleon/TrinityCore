"""Does an Effigy leave with its Spirit? Per Effigy: its last event (hit, cast), the Spirit deaths after its summon. Plus Spirit distance to the summon, the
Spirit cast's own interval, the Effigy cast's start-to-finish and gap, and what ended casts begun and not finished."""
from lib import *
import math,statistics as st
sd=[];iv=[];ct=[];g0=[];rep=[]
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    r=ref(x); act,ab=r.master(); pl=r.players()
    E={a for a,v in act.items() if v.get('gameID')==245567}; S={a for a,v in act.items() if v.get('gameID')==245855}
    try: de=r.events("DamageTaken","Enemies",check=False); ca=r.events("Casts","Enemies",check=False); dE=r.events("Deaths","Enemies",check=False)
    except Exception as ex: print(x,ex); continue
    sde=[(round(r.fs(e['timestamp']),1),e.get('targetInstance') or 1) for e in dE if e.get('targetID') in S]
    spos=defaultdict(list)
    for e in de:
        if e.get('targetID') in S and 'x' in e and e.get('resourceActor')!=1: spos[e.get('targetInstance') or 1].append((e['timestamp'],e['x']/100,e['y']/100))
    summ=[e for e in ca if e.get('sourceID') in S and e.get('abilityGameID')==1238760 and e['type']=='cast']
    k=defaultdict(list)
    for e in summ: k[e.get('sourceInstance') or 1].append(e['timestamp'])
    for v in k.values(): iv+=[round((b-a)/1000,1) for a,b in zip(v,v[1:])]
    for u in sorted({e.get('targetInstance') or 1 for e in de if e.get('targetID') in E}|{e.get('sourceInstance') or 1 for e in ca if e.get('sourceID') in E}):
        dm=[e for e in de if e.get('targetID') in E and (e.get('targetInstance') or 1)==u]; cs=[e for e in ca if e.get('sourceID') in E and (e.get('sourceInstance') or 1)==u]
        t1=min(e['timestamp'] for e in dm+cs); sm=[e for e in summ if e['timestamp']<=t1+300]
        if not sm: print('no summon',x,u); continue
        s=max(sm,key=lambda e:e['timestamp']); ts=s['timestamp']; si=s.get('sourceInstance') or 1
        b=[e['timestamp'] for e in cs if e['type']=='begincast']; c=[e['timestamp'] for e in cs if e['type']=='cast']
        if b: g0.append(round((b[0]-ts)/1000,1))
        for q in b:
            n=[z for z in c if 0<z-q<8000]
            if n: ct.append(round((n[0]-q)/1000,2)); m=[z for z in b if z>n[0]]; rep+= [round((m[0]-q)/1000,1)] if m else []
        dead=[r.fs(e['timestamp']) for e in dE if e.get('targetID') in E and (e.get('targetInstance') or 1)==u]
        ep=next(((e['x']/100,e['y']/100) for e in dm if 'x' in e and e.get('resourceActor')!=1),None)
        if ep and spos[si]:
            q=min(spos[si],key=lambda z:abs(z[0]-ts)); 
            if abs(q[0]-ts)<1500: sd.append(round(math.hypot(q[1]-ep[0],q[2]-ep[1]),1))
        xs={(round(e['x']/100,1),round(e['y']/100,1)) for e in dm if 'x' in e and e.get('resourceActor')!=1}
        if not dead: print(x,'+%d'%lv,'u',u,'summoned',round(r.fs(ts),1),'by',si,'never died; last hit',round(max([r.fs(e['timestamp']) for e in dm] or [0]),1),'casts begun',[round(r.fs(z),1) for z in b],'finished',len(c),'Spirit deaths',sde,'positions',len(xs))
print('distance Spirit-Effigy',sorted(sd)); print('Spirit interval',sorted(iv)); print('cast time',Counter(ct).most_common(8)); print('summon to first begincast',sorted(g0)); print('begin to next begin',sorted(rep))
