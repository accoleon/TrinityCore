# Where the wind begins to reach: members' places during a wind near the edge, struck or not, over the logs; and the line that parts them and the leading member's place as the cycle starts.
import importlib.util,importlib.machinery,sys,glob,json,collections as C,math,pickle
sys.argv=['x']; W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs'); hit=[]; no=[]; starts=[]
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    rid=json.load(open(f))['run_id']
    try: r=mc.resolve_ref(str(rid),cache); c=r.events('Casts','Friendlies',check=False); pl=r.players(); act,ab=r.master(); dt=r.events('DamageTaken','Friendlies',check=False)
    except Exception as x: continue
    nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q,q))
    h=sorted(r.fs(e['timestamp']) for e in c if nm(e.get('abilityGameID'))=='Harsh Winds' and e.get('sourceID') in pl)
    if not h: continue
    ph=min((t-h[0])-50*round((t-h[0])/50) for t in h); w0=h[0]+ph
    P=C.defaultdict(list); T=C.defaultdict(list)
    for e in c:
        if e.get('sourceID') in pl and e.get('x') is not None: P[e['sourceID']].append((r.fs(e['timestamp']),e['y']/100,-e['x']/100))
    for e in dt:
        if e['abilityGameID']==1252825: T[e['targetID']].append(r.fs(e['timestamp']))
    # the first wind: the earliest n with a member past the dream's edge
    lead=None
    for i,v in P.items():
        for t,x,y in v:
            if 4340<x<4420 and -5625<y<-5540:
                k=(t-w0)%50
                if 1.2<k<9.8 :
                    n=any(abs(q-t)<1.1 for q in T[i]); (hit if n else no).append((x,y,rid,round(t-w0)))
    for i,v in P.items():
        for (t,x,y),(t2,x2,y2) in zip(v,v[1:]):
            if t2-t<1.6 and x>4340:
                for k in range(-3,1):
                    cy=w0-4+50*k
                    if t<=cy<t2: u=(cy-t)/(t2-t); starts.append((rid,k,round(x+u*(x2-x)),round(y+u*(y2-y)),pl[i]['role'][0]))
print(len(hit),'struck',len(no),'not')
pickle.dump((hit,no,starts),open('reach.pkl','wb'))
best=[]
for a in range(0,91,3):
    ux,uy=math.cos(math.radians(a)),math.sin(math.radians(a)); H=sorted(x*ux+y*uy for x,y,*_ in hit); N=[x*ux+y*uy for x,y,*_ in no]
    for c in H[::max(1,len(H)//60)]:
        e=sum(v<c for v in H)/len(H)+sum(v>=c for v in N)/max(1,len(N)); best.append((e,a,c))
best.sort(); print('line cos(a)x+sin(a)y>=c: (error,a,c)',best[:6]); print('x plane',sorted(b for b in best if b[1]==0)[:2])
print('struck lowest x',sorted((round(x),round(y),r) for x,y,r,_ in hit)[:12]); print('not struck highest x',sorted(((round(x),round(y),r,k) for x,y,r,k in no),reverse=True)[:25])
