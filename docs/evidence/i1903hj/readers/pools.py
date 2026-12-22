"""pools.py PKL : the first gather's Rotten Ground: throws, ticks a member, and where tank and melee stand; reference against ours, 0-40 s after the stand"""
import sys,pickle,math,statistics as st,collections as Co
from lib import *
S=pickle.load(open(sys.argv[1],'rb')); r=ref('26582959'); pl=r.players(); ST=31.0
who={i['spec'].split('-')[1]:a for a,i in pl.items()}
tk=[e for e in r.events('DamageTaken','Friendlies',ST-20,ST+40) if e['type']=='damage' and e.get('abilityGameID') in(1297701,)]
ab=r.master()[1]; near={k:v for k,v in ab.items() if 'Rotten' in str(v)}; print('ref abilities',near)
all_=Co.Counter((ab.get(e['abilityGameID']),pl.get(e['targetID'],{}).get('spec')) for e in r.events('DamageTaken','Friendlies',ST-20,ST+40) if e['type']=='damage' and 'Rotten' in str(ab.get(e['abilityGameID'])))
print('ref ticks and hits, -20..40 s:',dict(all_))
P=r.positions()
def path(a): return [p for p in P.get('%d.0'%a,[]) if ST<=p[0]<=ST+40]
t=path(who['Brewmaster']); 
print('ref tank every 4 s:',[tuple(round(z) for z in min(t,key=lambda p:abs(p[0]-(ST+k)))[1:3]) for k in range(0,41,4)])
for sp in('Arms','Outlaw','Feral'):
    d=[]
    for p in path(who[sp]):
        q=r.near('%d.0'%who['Brewmaster'],p[0],.6)
        if q: d.append(math.hypot(p[1]-q[1],p[2]-q[2]))
    d.sort(); print('ref',sp,'yd from the tank p25/50/75/90',[round(d[int(len(d)*x)],1) for x in(.25,.5,.75,.9)],'share over 8 yd %.2f'%(sum(x>8 for x in d)/len(d)))
agg=Co.defaultdict(list)
for k,s in S.items():
    if k=='ref': continue
    G={v:g for g,v in s['who'].items()}
    pos=Co.defaultdict(list)
    for u,g,f,d,x,y in s['X']:
        if x and 0<=u<=40: pos[g].append((u,x,y))
    T=pos[G['Brewmaster']]; near=lambda u:min(T,key=lambda p:abs(p[0]-u))
    print(k,'tank every 4 s',[tuple(round(z) for z in near(a)[1:]) for a in range(0,41,4)],'pool ticks',Co.Counter(s['who'][g] for u,g,f,d,x,y in s['X'] if f=='damage.taken' and d.get('spell')==1297701 and u>0),'throws hit',sum(f=='damage.taken' and 'Rotten' in str(d.get('spell_name') or d.get('name') or '') for u,g,f,d,x,y in s['X']))
    for sp in('Arms','Outlaw','Feral'):
        # one sample per half second
        h={}
        for u,x,y in pos[G[sp]]: h[int(u*2)]=(u,x,y)
        for u,x,y in h.values():
            q=near(u)
            if abs(q[0]-u)<.6: agg[sp].append(math.hypot(x-q[1],y-q[2]))
for sp,d in agg.items(): d.sort(); print('ours',sp,'yd from the tank p25/50/75/90',[round(d[int(len(d)*x)],1) for x in(.25,.5,.75,.9)],'share over 8 yd %.2f'%(sum(x>8 for x in d)/len(d)))
