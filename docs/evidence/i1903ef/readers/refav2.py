from lib import *
import bisect
r=ref('26582959'); act,ab=r.master(); pl=r.players(); end=270
b=[e for e in r.events("Buffs","Friendlies",check=False) if e.get('abilityGameID')==207400]
h=[e for e in r.events("Healing","Friendlies",check=False) if e['type']=='heal' and e.get('sourceID') in act]
H=defaultdict(list)
for e in h:
    if not e.get('tick'): H[e['targetID']].append((e['timestamp'],e['abilityGameID'],e.get('sourceID')))
src=Counter(); gaps=[]
for e in b:
    if e['type'] in('applybuff','refreshbuff'):
        c=[x for x in H[e['targetID']] if abs(x[0]-e['timestamp'])<=60]
        src[tuple(sorted({(ab.get(x[1]),act[x[2]].get('type')) for x in c}))]+=1
for k,v in src.most_common(20): print(v,k)
for p in pl:
    iv=[];on=None;last=None;tot=0
    L=[e for e in b if e['targetID']==p]
    rem=[]
    for e in L:
        t=r.fs(e['timestamp'])
        if e['type']=='applybuff': on=t; last=t
        elif e['type']=='refreshbuff':
            if on is None: on=t
            last=t
        elif on is not None: iv.append((round(on,1),round(t,1))); rem.append(round(t-last,1)); on=None
    up=lambda a,z: sum(max(0,min(z,y)-max(a,x)) for x,y in iv)/(z-a)
    print(pl[p]['spec'],'uptime 0-270',round(up(0,270),2),'intervals',iv[:30],'last refresh to removal',rem[:12])
S={aid for aid,a in act.items() if a.get('gameID')==245855}
fe=[r.fs(e['timestamp'])+1 for e in r.events("Casts","Enemies",check=False) if e.get('sourceID') in S and e.get('abilityGameID')==1238687 and e['type']=='cast']
print('feast first ticks',[round(x,1) for x in fe])
hl=[p for p in pl if pl[p]['role']=='healer'][0]
for t in fe:
    print('--',round(t,1),[(round(r.fs(e['timestamp'])-t,1),ab.get(e['abilityGameID']),pl.get(e.get('targetID'),{}).get('spec','-')) for e in r.events("Casts","Friendlies",check=False) if e.get('sourceID')==hl and e['type']=='cast' and t-12<=r.fs(e['timestamp'])<=t+5])
    for p in pl:
        x=[(round(r.fs(e['timestamp'])-t,1),e['type'][:4]) for e in b if e['targetID']==p and t-12<=r.fs(e['timestamp'])<=t+5]; print('   ',pl[p]['spec'],x)
