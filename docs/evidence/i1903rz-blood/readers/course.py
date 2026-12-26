"""The course of the window: creatures alive in the fight by entry every STEP s, tank place, members' distance to the tank, health, casts of note. course.py log:RUN|DB:LABEL [STEP [FROM TO]]"""
import sys,math,collections as C;from sides import *
from names import sn
a=sys.argv[1];d,l=a.split(':');S=log(l) if d=='log' else next(s for s in keys(d) if s['label']==l)
step=float(sys.argv[2]) if len(sys.argv)>2 else 5;lo,hi=(float(sys.argv[3]),float(sys.argv[4])) if len(sys.argv)>4 else (S['from'],S['to'])
SH={'Frostfang':'Fr','Frigid Mauler':'MAU','Terra Rumbler':'TER','Glacial Revenant':'REV','Avatar of Determination':'AVA','The Winter Squall':'SQU','Curious Yearling':'y','Territorial Matriarch':'Mat','Thornclaw Gatherer':'g','Earthwhisper Tender':'ten','Keen-Eyed Striker':'str'}
life={}
for x in S['dealt']:
    if S['unit'].get(x[2],(0,''))[1] in SH: life.setdefault(x[2],[x[0],x[0]])[1]=x[0]
for x in S['taken']:
    if S['unit'].get(x[2],(0,''))[1] in SH: v=life.setdefault(x[2],[x[0],x[0]]);v[0]=min(v[0],x[0]);v[1]=max(v[1],x[0])
def at(v,t,lim=4):
    T=[x[0] for x in v];i=bisect.bisect(T,t);c=[v[j] for j in(i-1,i) if 0<=j<len(v) and abs(v[j][0]-t)<=lim];return min(c,key=lambda x:abs(x[0]-t)) if c else None
nm=lambda g:S['members'][g][0][:4]
t=lo
while t<hi:
    al=C.Counter(SH[S['unit'][u][1]] for u,(p,q) in life.items() if p<=t+step and q>=t)
    T=at(S['pos'].get(S['tank'],[]),t)
    ds=[]
    for g in S['members']:
        z=at(S['pos'].get(g,[]),t)
        if z: ds.append(f"{nm(g)}{'*' if g==S['tank'] else ''} {100*z[3]/max(1,z[4]):.0f}%"+(f"/{math.dist(z[1:3],T[1:3]):.0f}" if T and g!=S['tank'] else ''))
    ec=C.Counter((sn(e[2]),e[1][0]) for e in S['enemy'] if t<=e[0]<t+step and e[2]>1) if 'enemy' in S else C.Counter()
    hit=C.defaultdict(float)
    for x in S['taken']:
        if t<=x[0]<t+step and x[1]!=S['tank'] and x[2] in S['unit'] : hit[sn(x[4])[:12]]+=x[5]
    print(f"{t:6.0f} {sum(al.values()):2} {' '.join(f'{k}{v}' for k,v in al.items()):34} ({T[1]:.0f},{T[2]:.0f})" if T else f'{t:6.0f}',' '.join(ds),'|',' '.join(f'{k[0][:12]}.{k[1]}{n}' for k,n in ec.items()),'| off tank:',' '.join(f'{k} {v/1e3:.0f}k' for k,v in sorted(hit.items(),key=lambda i:-i[1])[:4]))
    t+=step
