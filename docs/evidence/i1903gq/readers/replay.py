"""replay.py: every use and death of party run 1 with the hits that followed, the barriers handed out by the old and by the new rule.
A member's damage in front of the barrier is the health it lost plus what the barrier took; the barrier takes half of it while its amount lasts.
old: spirits at 0 .. 2 s, each to a random member in reach that carries none (else any: the amount doubles); new: 1.6 .. 3.6 s, each to a member this use has not shielded, what is left is added.
A death gives one spirit, at once (old) or 1.6 s later (new, any member). Amounts 401k, tank 557k. 200 draws a party. Not modelled: a spirit lost on a member out of sight."""
from a5 import *
import math, random
random.seed(1903)
def pos(r,g,t):
    v=r.feet[g]; i=bisect.bisect(v,(t,)); c=v[max(0,i-1):i+1]; return min(c,key=lambda x:abs(x[0]-t))[1:]
def spirits(r,rule):
    ev=r.d['ev']; S=[]
    for e in ev:
        if e[2]=='trinket/used' and e[5]['spell']==1291894 and e[5]['result']==0:
            S+=[(e[0]+o,e[0]) for o in ((0.02,.5,1,1.5,2) if rule=='old' else (1.6,2.1,2.6,3.1,3.6))]
        elif e[2]=='damage/taken' and e[1] in r.role and e[5].get('killed') and r.role[e[1]]!='Resto': S.append((e[0]+(0 if rule=='old' else 1.6),None))
    return S
def draw(r,rule,H,S,K,rs):
    cap=lambda g:557e3 if r.role[g]=='Tank' else 401e3; b={}; served=collections.defaultdict(set); took=[]
    for t,k,x in sorted([(h[0],0,h) for h in H]+[(s[0],1,s[1]) for s in S],key=lambda x:(x[0],-x[1])):
        if not k:
            g=x[1]; q=b.get(g)
            if q and q[1]>=t and q[0]>0: a=min(q[0],x[2]*.5); q[0]-=a; took.append((t,g,a))
            continue
        near=[g for g in r.role if not any(m==g and t-45<d<=t for d,m in K) and math.dist(pos(r,g,t),pos(r,rs,t))<=50]
        if rs not in near: continue
        on=lambda g:g in b and b[g][1]>=t and b[g][0]>0
        c=([g for g in near if not on(g)] or near) if rule=='old' else ([g for g in near if g not in served[x]] or near) if x is not None else near
        g=random.choice(c)
        if x is not None: served[x].add(g)
        b[g]=[cap(g)+((cap(g) if rule=='old' else b[g][0]) if on(g) else 0),t+20]
    return took
if __name__=='__main__':
    for lab,P in (('ours +24',P24),('ours +20',P20)):
        T=collections.Counter(); W=0; U=0
        for n in P:
            r=ours(n); ev=r.d['ev']; rs=[g for g,x in r.role.items() if x=='Resto'][0]; H=[]; K=[]
            for e in ev:
                if e[2]=='damage/taken' and e[1] in r.role:
                    m=re.search(r'1307578:(\d+)',e[5]['absorbs']); a=int(m[1]) if m else 0; d=e[5]['health_removed']+a; T['rec']+=a
                    if d: H.append((e[0],e[1],d))
                    if e[5].get('killed'): K.append((e[0],e[1]))
            w=[(x[0],x[1]) for x in windows(r) if len(alive(r,x[1]))>=7]; W+=len(w); U+=len(spirits(r,'old'))
            for e in ev:
                if e[2]=='damage/taken' and (m:=re.search(r'1307578:(\d+)',e[5]['absorbs'])): T['recw']+=int(m[1])*sum(e[1]==g and t<=e[0]<t+3 for g,t in w)
            for rule in ('old','new'):
                S=spirits(r,rule)
                for _ in range(200):
                    for t,g,a in draw(r,rule,H,S,K,rs): T[rule]+=a/200; T[rule+'w']+=a/200*sum(g==G and x<=t<x+3 for G,x in w)
        print(lab,'spirits',U,'| absorbed a spirit, k: recorded',round(T['rec']/U/1e3),'old',round(T['old']/U/1e3),'new',round(T['new']/U/1e3),'| a heavy window, k: recorded',round(T['recw']/W/1e3),'old',round(T['oldw']/W/1e3),'new',round(T['neww']/W/1e3))
