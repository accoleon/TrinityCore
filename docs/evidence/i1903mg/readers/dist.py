from cause import *
r,o=pickle.load(open('gaps.pkl','rb')); H=C.defaultdict(C.Counter); ex=0
for x in o:
    if x['spec']=='Subtlety': continue
    clr=None
    for t,k,p,px,py in x['ev']:
        if k!='avoid.hazard': continue
        d=json.loads(p)
        if d['what']=='clear': clr=t; continue
        if d.get('spell')!='Rotten Ground' or d['what']!='ground': continue
        if ex<1: print(p); ex+=1
        q=math.hypot(px-d['hazard_x'],py-d['hazard_y'])
        H['back' if clr and t-clr<1.5 else 'first',d['point']][round(q*2)/2]+=1; clr=None
for k,v in H.items(): print(k,sorted(v.items()))
