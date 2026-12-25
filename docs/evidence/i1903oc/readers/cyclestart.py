# where the logged members stand 4 s before the first Harsh Winds of the key (the cycle's start): the wind's beginning is the first aura of a wind, or a later wind's less n*50 s
import importlib.util,importlib.machinery,sys,glob,json
sys.argv=['x']; W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); mc=importlib.util.module_from_spec(s); sys.modules['mc']=mc; l.exec_module(mc)
cache=mc.WclCache('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs')
for f in sorted(glob.glob(W+'docs/reference/mplus/den-of-nalorakk/*.json')):
    rid=json.load(open(f))['run_id']
    try: r=mc.resolve_ref(str(rid),cache); c=r.events('Casts','Friendlies',check=False); pl=r.players(); act,ab=r.master()
    except Exception as x: print(rid,'no pages',str(x)[:60]); continue
    nm=lambda q:(lambda v:v.get('name') if isinstance(v,dict) else v)(ab.get(q,q))
    h=sorted(r.fs(e['timestamp']) for e in c if nm(e.get('abilityGameID'))=='Harsh Winds' and e.get('sourceID') in pl)
    if not h: print(rid,'no wind aura'); continue
    g=[h[0]]
    for t in h:
        if t-g[-1]>20: g.append(t)
    # the phase: the least start over the winds
    ph=min((t-g[0])-50*round((t-g[0])/50) for t in g); start=g[0]+ph; cyc=start-4
    P={}
    for e in c:
        if e.get('sourceID') in pl and e.get('x') is not None: P.setdefault(e['sourceID'],[]).append((r.fs(e['timestamp']),e['y']/100,-e['x']/100))
    o=[]
    for i,v in P.items():
        a=[p for p in v if p[0]<=cyc]; b=[p for p in v if p[0]>cyc]
        if a and b:
            p,q=a[-1],b[0]; w=(cyc-p[0])/max(.01,q[0]-p[0]); o.append((round(p[1]+w*(q[1]-p[1])),round(p[2]+w*(q[2]-p[2])),pl[i]['role'][0],round(q[0]-p[0],1)))
    print(rid,'winds',[round(t,1) for t in g],'cycle starts %.1f'%cyc,'members (x,y,role,gap s)',sorted(o,reverse=True))
