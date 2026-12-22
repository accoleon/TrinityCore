from cause import *
import sqlite3
r,o=pickle.load(open('gaps.pkl','rb'))
T=C.defaultdict(C.Counter);A=C.Counter();H=C.defaultdict(lambda:[0]*20);ex=[]
ST=C.defaultdict(list)
for db,runs in(('ks','3,4'),('ky','3,5')):
    c=sqlite3.connect(f'file:{db}.sqlite?mode=ro',uri=True)
    for run,t,p in c.execute(f"select run_id,t,payload from event where run_id in({runs}) and feature='pull' and type='chain' and payload like '%\"result\":\"stand\"%'"):
        d=json.loads(p); ST[f'{db}{run}',d['instance_id']].append(t/1000)
    pass
for x in o:
    if x['spec']=='Subtlety': continue
    inst=next((json.loads(e[2]).get('instance_id') for e in x['ev'] if '"instance_id"' in e[2]),None)
    for s in sorted({round(z-x['t0']/1000,1) for z in ST[x['run'],inst]}):
        if s<x['lo'] or s+20>x['hi'] or x['alive']<.95*(x['hi']-x['lo']): continue
        A[x['spec']]+=20
        for f,g in x['gaps']:
            for i in range(20):
                H[x['spec']][i]+=max(0,min(g,s+i+1)-max(f,s+i))
        y=dict(x); y['gaps']=[(max(f,s),min(g,s+20)) for f,g in x['gaps'] if min(g,s+20)-max(f,s)>0.05]
        for k,v,a in causes(y): T[x['spec']][k]+=v
        for f,g in y['gaps']:
            if g-f>1.5: ex.append((g-f,x,f,g,s))
for sp in T: print(sp,A[sp],'s:','; '.join(f'{k} {100*v/A[sp]:.1f}' for k,v in T[sp].most_common(14))); print('   idle % per second',[round(100*v*20/A[sp]) for v in H[sp]])
if len(sys.argv)>1:
    from ep import ep; random=__import__('random'); random.seed(int(sys.argv[2])); ex=[e for e in ex if e[1]['spec'] in sys.argv[1]]
    for d,x,f,g,s in random.sample(ex,int(sys.argv[3])): print(f'stand+{f-s:.1f}'); print(ep(x,f,g,150)[:2600])
