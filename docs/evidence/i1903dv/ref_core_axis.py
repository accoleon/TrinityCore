import sys,glob,math,collections
sys.path.insert(0,'stacks/active/i1903dv/tree/docs/evidence/i1903dv')
from ref_geometry import Run,dist
fold=collections.defaultdict(list)
for f in sorted(glob.glob(sys.argv[1]+'/pos_*.json')):
    r=Run(f); F=[]
    for e in r.ev:
        if 'facing' in e and e.get('resourceActor') and ((e['resourceActor']==1 and e['sourceID']==r.boss[0]) or (e['resourceActor']==2 and e.get('targetID')==r.boss[0])): F.append((r.t(e),e['facing']/100))
    F.sort()
    for t in [r.t(e) for e in r.ev if e.get('abilityGameID')==1235783 and e['type']=='cast' and e['dt']=='CastsE']:
        b=r.at((r.boss[0],0),t,3); ks=[r.pos[k][0][1:3] for k in r.pos if k[0] in r.core and 0<=r.pos[k][0][0]-t<16]; far=[p for p in ks if dist(p,b)>5]
        if not far: continue
        q=max(far,key=lambda p:dist(p,b)); ax=math.atan2(q[1]-b[1],q[0]-b[0])
        for s in (-3.2,-2.5,-1.5,-.5,0,.9):
            c=min(F,key=lambda x:abs(x[0]-t-s))
            for nm,off in (('raw',0),('-90',-math.pi/2)):
                a=math.degrees(ax-(c[1]+off))%180; fold[(s,nm)].append(round(min(a,180-a)))
for k,v in fold.items(): print(k,sorted(v))
print('--- calibrate facing: boss orientation vs direction to the tank at each boss melee')
import cmath
R=[Run(f) for f in sorted(glob.glob(sys.argv[1]+'/pos_*.json'))]
for sg in (1,-1):
    z=[]
    for r in R:
        for e in r.ev:
            if e['dt']=='DamageTakenF' and e.get('abilityGameID')==1 and e.get('sourceID')==r.boss[0]:
                p=r.at((e['targetID'],0),r.t(e),.4); b=r.at((r.boss[0],0),r.t(e),1)
                fc=[x['facing']/100 for x in r.ev if abs(x['timestamp']-e['timestamp'])<300 and 'facing' in x and x.get('resourceActor')==2 and x.get('targetID')==r.boss[0]][:1] if p and b and len(z)<250 else []
                if fc and dist(p,b)>1: z.append(cmath.exp(1j*(math.atan2(p[1]-b[1],p[0]-b[0])-sg*fc[0])))
    m=sum(z)/len(z); print('sign',sg,'n',len(z),'offset deg',round(math.degrees(cmath.phase(m))),'concentration',round(abs(m),2)); best=(sg,cmath.phase(m)) if sg==1 or abs(m)>abs(bm) else best; bm=m if best[0]==sg else bm
sg,off=best; out=[]
for r in R:
    F=sorted((r.t(e),e['facing']/100) for e in r.ev if 'facing' in e and e.get('resourceActor')==2 and e.get('targetID')==r.boss[0])
    for t in [r.t(e) for e in r.ev if e.get('abilityGameID')==1235783 and e['type']=='cast' and e['dt']=='CastsE']:
        b=r.at((r.boss[0],0),t,3); ks=[r.pos[k][0][1:3] for k in r.pos if k[0] in r.core and 0<=r.pos[k][0][0]-t<16]; far=[p for p in ks if dist(p,b)>5]
        if far:
            q=max(far,key=lambda p:dist(p,b)); c=min(F,key=lambda x:abs(x[0]-t+1.5)); a=math.degrees(math.atan2(q[1]-b[1],q[0]-b[0])-sg*c[1]-off)%180; out.append(round(a))
print('axis minus boss facing (mod 180):',sorted(out))
