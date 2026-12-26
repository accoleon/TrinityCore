# Each logged Volatile Totem: who strikes it first, when, from where, how many deal to it, order of the three, ticks, party health
import pickle,sys,collections as C,math,bisect,statistics as S
RA={'Frost','Fire','Arcane','Elemental','Balance','Devastation','Augmentation','Shadow','Affliction','Demonology','Destruction','BeastMastery','Marksmanship'}
def q(v):
    v=sorted(v);n=len(v); return '-' if not n else '%.3g/%.3g/%.3g n%d'%(v[int(.1*(n-1))],S.median(v),v[int(.9*(n-1))],n)
import os
os.chdir('/tmp/qe'); sys.path.insert(0,'/tmp/qe')
FI=[];LI=[];ND=[];TK=[];DI=[];HPS=[];RK=C.defaultdict(list);SP=C.Counter();FS=C.Counter();FD=[];ROLE=C.Counter()
for x in ('24460440','23351536','23320902','24953478','26582959','26019547','27677950'):
    d=pickle.load(open(f'log-{x}.pkl','rb')); act=d['act']; pl=d['pl']; T=d['T']; z=d['zero']; ab=d['ab']
    if x=='24460440': print({k:len(v) for k,v in T.items()}, list(pl.items())[:1], type(d['pos']), list(T['DamageDone','Friendlies'][:1]))
    ids={i for i,a in act.items() if a.get('gameID')==272074}; ts=lambda e:(e['timestamp']-z)/1000
    def an(i): 
        n=(ab.get(i) or {}); return n.get('name',i) if isinstance(n,dict) else n
    own=lambda s:(act.get(s) or {}).get('petOwner') or s
    pos=C.defaultdict(list)
    for t in T:
        for e in T[t]:
            if 'x' in e:
                w=e.get('sourceID') if e.get('resourceActor')==1 else e.get('targetID')
                if w in pl: pos[w].append((ts(e),e['x']/100,e['y']/100,e.get('hitPoints')))
    for v in pos.values(): v.sort(key=lambda k:k[0])
    def at(w,t):
        L=pos[w]; j=bisect.bisect(L,(t,)); c=[k for k in L[max(0,j-1):j+1] if abs(k[0]-t)<2.5]; return min(c,key=lambda k:abs(k[0]-t)) if c else None
    born={(e['targetID'],e.get('targetInstance',0)):ts(e) for e in T['Summons','Enemies'] if e.get('targetID') in ids}
    dead={}; hits=C.defaultdict(list); fl=C.defaultdict(list)
    for e in T['Deaths','Enemies']:
        if e.get('targetID') in ids: dead[e['targetID'],e.get('targetInstance',0)]=ts(e)
    for e in T['DamageDone','Friendlies']:
        if e.get('targetID') in ids and e.get('amount',0)+e.get('absorbed',0)>0: hits[e['targetID'],e.get('targetInstance',0)].append((ts(e),own(e['sourceID']),an(e.get('abilityGameID')),e.get('amount',0)+e.get('absorbed',0),e.get('x',0)/100 if e.get('resourceActor')==2 else None,e.get('y',0)/100))
    for e in T['DamageTaken','Friendlies']:
        if e.get('abilityGameID')==1309931: fl[e.get('sourceID'),e.get('sourceInstance',0)].append((ts(e),e.get('targetID'),e.get('hitPoints'),e.get('maxHitPoints'),e.get('amount',0)+e.get('absorbed',0)))
    waves=C.defaultdict(list)
    for k in hits:
        waves[round(born.get(k,hits[k][0][0]-2)/8)].append(k)
    for w in sorted(waves):
        ks=sorted(waves[w],key=lambda k:hits[k][-1][0]); t0=min(born.get(k,hits[k][0][0]) for k in ks); print(x,'wave at %.0f'%t0)
        for r,k in enumerate(ks):
            h=hits[k]; b=born.get(k,t0); p=next(((a[4],a[5]) for a in h if a[4]),None); near={}
            if p:
                for m in pl:
                    c=at(m,b)
                    if c: near[m]=math.hypot(c[1]-p[0],c[2]-p[1])
            f=h[0]; c=at(f[1],f[0]); fd=math.hypot(c[1]-p[0],c[2]-p[1]) if c and p else None
            by=C.Counter()
            for a in h: by[a[1]]+=a[3]
            life=dead.get(k,h[-1][0])-b; nt=len({round(z_[0]*4) for z_ in fl[k]})
            big=[m for m,a in by.items() if a>.1*sum(by.values())]
            fi=f[0]-b; FI.append(fi); LI.append(life); ND.append(len(big)); TK.append(len(fl[k])); RK[r].append(life); FD.append(fd or 0)
            HPS+= [100*a[2]/a[3] for a in fl[k] if a[3]]
            nm=lambda m:str(getattr(pl.get(m),'spec',None) or (pl.get(m) or {}).get('spec') if isinstance(pl.get(m),dict) else pl.get(m))[:22]
            FS[nm(f[1]),f[2]]+=1
            for m in big: SP[nm(m)]+=1
            print('   #%d born %+.1f first %.1f s by %s with %s from %s yd | life %.1f strikes %d | by %s | near at birth %s'%(r+1,b-t0,fi,nm(f[1]),f[2],'%.0f'%fd if fd is not None else '?',life,len(fl[k]),{nm(m):'%d%%@%.0f->%s'%(100*a/sum(by.values()),near.get(m,-1),(lambda c:'%.0f'%math.hypot(c[1]-p[0],c[2]-p[1]) if c and p else '?')(at(m,next(z_[0] for z_ in h if z_[1]==m)))) for m,a in by.most_common(4)},sorted(round(v) for v in near.values())))
print('first',q(FI),'life',q(LI),'dealers >10%',C.Counter(ND),'strikes',q(TK),'health at strike',q(HPS),'first from yd',q(FD)); print('life by rank',{r:q(v) for r,v in RK.items()}); print(FS.most_common(20)); print(SP)
