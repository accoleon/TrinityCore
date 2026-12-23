"""Damage with absorbs on the tank from each drawn creature before the stand, over what the same entry deals a creature-second in the 10 s after it (its side and level), by how near the tank was when the creature
came into the fight and by the seconds since; the seconds from there to the creature's first melee blow on the tank."""
import pickle,math,statistics as S
from collections import defaultdict
from atl import at
G=pickle.load(open('/home/accoleon/wowmidnight-runtime/evidence/i1903ru/gathers-blows.pkl','rb'))
mult=lambda k:1.07**max(min(k,10)-1,0)*1.1**max(k-10,0)
def life(g,k,a,b): return max(0,min(b,g['dead'].get(k,1e18))-max(a,g['first'][k]))
R=defaultdict(lambda:[0,0])
for g in G:
    m=mult(g['lv'])
    for k in g['first']:
        e=g['ent'][k]; b=g['stand']; R[g['side'],e][1]+=life(g,k,b,b+10)
    for t,k,d,_ in g['T']:
        if g['stand']<=t<g['stand']+10: R[g['side'],g['ent'][k]][0]+=d/m
rate={k:v[0]/v[1] for k,v in R.items() if v[1]>20}
def dist(g,k):
    t=g['first'][k]; p=at(g['track'],t)
    if not p: return None
    if g['side']=='logs':
        q=min(((abs(x[0]-t),x) for x in g['pos'].get(k,[]) if abs(x[0]-t)<1.5),default=None)
        return math.dist(p,q[1][1:3]) if q else None
    # the creature's place from the nearest stand_pack row that holds its entry is ambiguous: the draw row's distance, else the damage kind
    return None
units={}
def ourdist(g,k):
    t=g['first'][k]; e=g['ent'][k]
    # a row lists units by entry:x:y; the one of this entry that was not in the row before the contact
    sp=[x for x in g['sp'] if t-1.2<=x[0]<=t+2.2]
    best=None
    for tt,d in sp:
        if tt<t-0.2: continue
        p=(d['tank_x'],d['tank_y'])
        c=[math.dist(p,(float(u.split(':')[1]),float(u.split(':')[2]))) for u in d['units'].split(';') if u.split(':')[0]==str(e)]
        if c: return max(c)
    return None
A=defaultdict(lambda:defaultdict(lambda:[0,0])); ft=defaultdict(list); near=defaultdict(int)
for g in G:
    m=mult(g['lv']); hit={}
    for t,k,d,s in g['T']:
        if s==1: hit.setdefault(k,t)
    dd=defaultdict(list)
    for t,k,d,_ in g['T']: dd[k].append((t,d/m))
    for k,t0 in g['first'].items():
        if t0>=g['stand']: continue
        r=rate.get((g['side'],g['ent'][k]))
        if not r: continue
        y=dist(g,k) if g['side']=='logs' else ourdist(g,k)
        b='?' if y is None else 'to 8 yd' if y<8 else '8-15' if y<15 else '15-25' if y<25 else 'over 25'
        near[g['side'],b]+=1
        if k in hit: ft[g['side'],b].append(hit[k]-t0)
        for lo,hi in((0,3),(3,6),(6,10),(10,40),(0,40)):
            a_,b_=t0+lo,min(g['stand'],t0+hi)
            if b_<=a_: continue
            v=A[g['side'],b][lo,hi]; v[1]+=life(g,k,a_,b_)*r; v[0]+=sum(d for t,d in dd[k] if a_<=t<b_)
for k in sorted(A): print(*k,'creatures',near[k],'| share of the stand by s in the fight',{f'{a}-{b}':round(v[0]/v[1],2) for (a,b),v in A[k].items() if v[1]},'| s to its first blow median %.1f (n %d)'%(S.median(ft[k] or [0]),len(ft[k])))
for s in('logs','ours'):
    v=[A[k][0,40] for k in A if k[0]==s]; print(s,'all',round(sum(x[0] for x in v)/sum(x[1] for x in v),2))
