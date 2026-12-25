# from the first member past x 4369 to the first wind aura, per log, and the wind ticks each member takes in the first wind
import importlib.util,importlib.machinery,sys,glob,json,collections as C,statistics as S
sys.argv=['x']; W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); A=[]
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    rid=json.load(open(f))['run_id']
    try: r=mc.resolve_ref(str(rid),cache); c=r.events('Casts','Friendlies',check=False); pl=r.players(); act,ab=r.master(); dt=r.events('DamageTaken','Friendlies',check=False)
    except Exception as x: continue
    nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q,q))
    h=sorted(r.fs(e['timestamp']) for e in c if nm(e.get('abilityGameID'))=='Harsh Winds' and e.get('sourceID') in pl)
    if not h: continue
    P=C.defaultdict(list)
    for e in c:
        if e.get('sourceID') in pl and e.get('x') is not None: P[e['sourceID']].append((r.fs(e['timestamp']),e['y']/100,-e['x']/100))
    X=[]
    for i,v in P.items():
        for p,q in zip(v,v[1:]):
            if p[1]<4369<=q[1] and p[2]<-5520 and q[0]-p[0]<2.5 and p[1]>4300: X.append(p[0]+(4369-p[1])/(q[1]-p[1])*(q[0]-p[0])); break
    if not X: continue
    x=min(X); n=C.Counter(e['targetID'] for e in dt if e['abilityGameID']==1252825 and h[0]-1<=r.fs(e['timestamp'])<=h[0]+13)
    A.append(h[0]-x); print(rid,'crossing to first aura %.1f'%(h[0]-x),'crossers known',len(X),'ticks per member',sorted(n.values()))
A=[a for a in A if 0<a<15]; print(len(A),'median %.1f'%S.median(A),sorted(round(a,1) for a in A))
