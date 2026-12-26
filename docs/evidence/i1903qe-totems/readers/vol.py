# where the Volatile Totems stand (distance and angle around Nanea at the cast's end, between the three), log against ours
import pickle,collections as C,math,bisect,sqlite3
from log import q,key,REFS
A=C.defaultdict(list)
for x in REFS:
    d=pickle.load(open(f'log-{x}.pkl','rb')); T=d['T']; act=d['act']; pl=d['pl']; fs=lambda e:(e['timestamp']-d['zero'])/1000; P=d['pos']
    gid=lambda i:(act.get(i) or {}).get('gameID')
    cs=sorted((fs(e),key(e,'source')) for e in T['Casts','Enemies'] if e.get('abilityGameID')==1309925 and e['type']=='cast')
    def near(k,t,tol=3):
        L=P.get(k) or []; j=bisect.bisect(L,[t]); b=[z for z in L[max(0,j-1):j+1] if abs(z[0]-t)<=tol]
        return min(b,key=lambda z:abs(z[0]-t)) if b else None
    loc={}; 
    for e in T['DamageDone','Friendlies']:
        if gid(e.get('targetID'))==272074 and 'x' in e and e.get('resourceActor')==2: loc.setdefault(key(e,'target'),(fs(e),e['x']/100,e['y']/100))
    G=C.defaultdict(list)
    for k,(t,X,Y) in loc.items():
        c=[c for c in cs if c[0]<=t]; 
        if c: G[c[-1]].append((k,X,Y))
    for c,L in sorted(G.items()):
        p=near(f'{c[1][0]}.{c[1][1]}',c[0]); 
        if not p: continue
        dist=[math.hypot(a[1]-p[1],a[2]-p[2]) for a in L]; ang=sorted(math.degrees(math.atan2(a[2]-p[2],a[1]-p[1]))%360 for a in L)
        mem=[near(f'{i}.0',c[0]) for i in pl]; mem=[m for m in mem if m]
        A['nearest member yd']+=[min(math.hypot(a[1]-m[1],a[2]-m[2]) for m in mem) for a in L]
        print(x,'%.0f'%c[0],'nanea %.1f %.1f'%(p[1],p[2]),'totems',[(round(a[1],1),round(a[2],1)) for a in L],'dist',[round(z,1) for z in dist],'angles',[round(z) for z in ang]); A['dist']+=dist
        for i in range(len(L)):
            for j in range(i): A['between'].append(math.hypot(L[i][1]-L[j][1],L[i][2]-L[j][2]))
for k,v in A.items(): print(k,q(v), sorted(round(z) for z in v))
