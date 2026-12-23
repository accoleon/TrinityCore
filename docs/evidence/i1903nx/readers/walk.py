from lib import *
import pickle,json,bisect
r,end=ref('26968381'); t=1
P=[]
for ty in ('Casts',):
    for e in r.events(ty):
        if e['type']=='cast' and e.get('sourceID')==t and e.get('x') is not None: P.append((r.fs(e['timestamp']),e['x']/100,e['y']/100,e['abilityGameID'],e.get('hitPoints',0)/max(1,e.get('maxHitPoints',1))))
P.sort(); mv=C.Counter(); tot=C.Counter(); n=C.Counter()
MS=(49998,206930,433895,195182)
for a,b in zip(P,P[1:]):
    dt=b[0]-a[0]
    if dt<=0 or dt>5: continue
    s=((a[1]-b[1])**2+(a[2]-b[2])**2)**.5/dt; k='walk>4' if s>4 else '2-4' if s>2 else '<2'
    tot[k]+=dt; n[k,b[3]]+=1
for k in tot: print(k,round(tot[k]),'s',{m:round(n[k,m]*60/tot[k],1) for m in MS+(50842,195292)})
D=pickle.load(open('no.pkl','rb')); O=pickle.load(open('dk.pkl','rb'))
for grp in ('+24','+20'):
    T=C.Counter(); N=C.Counter(); mel=C.Counter(); rp=C.defaultdict(list); hp=C.defaultdict(list)
    for k,v in D.items():
        if not k.startswith(grp): continue
        I=[]; st=None
        for e in O[v['guid']]:
            if e[2]=='spacing' and e[3]=='out_of_melee':
                d=json.loads(e[4])
                if d['what']=='out': st=e[0]
                elif st is not None: I.append((st,e[0])); st=None
        S=[i[0] for i in I]
        # summary rows close a span
        def out(x):
            i=bisect.bisect(S,x)-1; return i>=0 and x<I[i][1]
        T['out']+=sum(b-a for a,b in I)/1000
        for e in O[v['guid']]:
            z=out(e[0]); 
            if e[2]=='rotation' and e[3] in('cast_verified','cast_unverified'):
                d=json.loads(e[4]); N[z,d['spell']]+=1
                if 'power_before' in d: rp[z].append(d['power_before']/10)
            if e[2]=='damage' and e[3]=='taken':
                d=json.loads(e[4]); 
                if d.get('spell')==0: mel[z]+=1; hp[z].append(d['hp']/d['max_hp'])
        T['in']+=v.get('len',0)
    print(grp,'out seconds',round(T['out']),'melee swings taken per s in them',round(mel[True]/T['out'],2),'per min casts',{m:round(N[True,m]*60/T['out'],1) for m in MS+(50842,195292)},'RP mean out/in',[round(S_m,0) for S_m in (sum(rp[True])/len(rp[True]),sum(rp[False])/len(rp[False]))],'hp mean',[round(sum(hp[q])/len(hp[q]),2) for q in (True,False)])
