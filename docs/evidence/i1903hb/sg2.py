"""Does Acid Rain reach a creature that is not in a fight? For each pulse (hits of one timestamp) the totem's place, and each creature whose first event comes more than 3 s later and which stood (its place at its first event) within the rain's radius less 1.5 yd then."""
import sys; sys.path.insert(0,'/tmp/gy'); from rl import *
R=11.0
al=Counter();det=[];dist=[]
for x,l in sorted(RUNS.items(),key=lambda k:-k[1]):
    try: r,act,ab,pl,tk,df,de,ca,ce,h,own,t0=load(x)
    except BaseException: continue
    sh=[p for p,i in pl.items() if 'Shaman-Restoration' in i['spec']]
    if not sh: continue
    pos=r.positions()
    tot=[(k,v) for k,v in pos.items() if 'Surging' in str(act.get(int(k.split('.')[0]),{}).get('name'))]
    if '-v' in sys.argv: print(x,'totem position tracks',len(tot),[ (k,len(v)) for k,v in tot][:4])
    TP=sorted((p[0],p[1],p[2]) for k,v in tot for p in v)
    first={};place={}
    for e in sorted(df+de+ce,key=lambda e:e['timestamp']):
        for s,ra in(('source',1),('target',2)):
            k=(e.get(s+'ID'),e.get(s+'Instance') or 1)
            if own(k[0]) in pl or not act.get(k[0],{}).get('gameID'): continue
            first.setdefault(k,r.fs(e['timestamp']))
            if 'x' in e and e.get('resourceActor')==ra: place.setdefault(k,(r.fs(e['timestamp']),e['x']/100,e['y']/100))
    idle=[(k,t,place[k]) for k,t in first.items() if k in place and place[k][0]-t<1.5]
    hits=defaultdict(list)
    for e in de:
        if 'Acid Rain' in str(ab.get(e.get('abilityGameID'))) and 'x' in e and e.get('resourceActor')==2: hits[e['timestamp']//50].append((r.fs(e['timestamp']),e['x']/100,e['y']/100))
    import bisect
    ts=[p[0] for p in TP]
    for b,v in hits.items():
        t=v[0][0];c=None
        if TP:
            i=bisect.bisect_left(ts,t);q=[TP[j] for j in(i-1,i) if 0<=j<len(TP) and abs(TP[j][0]-t)<2]
            if q: c=min(q,key=lambda p:abs(p[0]-t))[1:3]
        if c is not None:
            al['pulses with a known totem place']+=1
            dist+= [math.dist(c,z[1:3]) for z in v]
            left=[k for k,tf,pl_ in idle if tf>t+3 and math.dist(pl_[1:3],c)<=R-1.5]
        else:
            # centre unknown: a circle of 11 yd holds every struck creature; an idle one within 3 yd of the struck ones' middle
            if len(v)<4: continue
            cx=sum(z[1] for z in v)/len(v);cy=sum(z[2] for z in v)/len(v);al['pulses, middle of 4 and more struck']+=1
            left=[k for k,tf,pl_ in idle if tf>t+3 and math.dist(pl_[1:3],(cx,cy))<=4]
        for k in left: al['idle creature under the rain, not struck']+=1;det.append((x,round(t),act[k[0]]['name'],k[1],round(first[k])))
BAD=('Glacial Tomb','Magma Totem',"Xal'atath",'Starvation Effigy','Voidbound Emissary','Orb of Ascendance','Fractured Shivercore');g=[d for d in det if d[2] not in BAD];print(al);print(Counter(d[2] for d in g));print(len({(d[0],d[2],d[3]) for d in g}));print(sorted({(d[0],RUNS[d[0]],d[2],d[3],d[1],d[4]) for d in g})[:60])
if dist: dist.sort();print('struck creature to totem',[round(dist[int(len(dist)*q)],1) for q in(.5,.9,.95,.99)])
