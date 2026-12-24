"""hits.py ARCHIVE LO HI: who hits the bear in LO..HI, its avoidance from 40 to 80 s and the Spirits of Hunger, each log and key. Run: uv run --with click."""
import sys
sys.argv=['b',sys.argv[1],'none']+sys.argv[2:]
BEAR=str(__import__("pathlib").Path(__file__).with_name("bear.py"))
src=open(str(__import__('pathlib').Path(__file__).with_name('bear.py'))).read().replace("fit() if ARGV[1]=='fit' else main()","").replace("Path(__file__).resolve().parents[4]","Path(BEAR).resolve().parents[4]")
exec(src)
lo,hi=float(ARGV[2]),float(ARGV[3])
o=mc.Ours(ARGV[0]); route={i:r for i,r in o.q('select instance_id, route from keystone_run')}
def show(n,side):
    by=C.defaultdict(lambda:[0,0,0,0])
    for x in side['hits']:
        if lo<=x[0]<hi: b=by[(x[1],x[7])]; b[0]+=1; b[1]+=x[2]; b[2]+=x[3]; b[3]=max(b[3],x[2])
    alive=C.Counter(e for e,a,b in side['life'] if a<(lo+hi)/2<b)
    print('==',n,'alive',dict(alive))
    for k,v in sorted(by.items(),key=lambda z:-z[1][1])[:7]: print(f"   {k} hits {v[0]} after armor {v[1]/1e6:.1f}M mean {v[1]/v[0]/1e3:.0f}k max {v[3]/1e3:.0f}k lost {v[2]/1e6:.1f}M")
for l,r in LOGS.items(): show('log '+r,ref_side(r,hi+1))
for P in o.parties(24): show(f'key {P.instance} {route[P.instance]}',our_side(P,hi+1))
print('---- 40-80 s')
import collections
def swings_ref(rid):
    r=mc.resolve_ref(rid,mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')); T=r.by_role('tank')[0]; a=r.master()[0]; cnt=C.Counter()
    for e in r.events('DamageTaken','Friendlies',0,81):
        t=r.fs(e['timestamp'])
        if e['type']=='damage' and e.get('targetID')==T and e.get('abilityGameID')==1 and 40<=t<80: cnt[(a.get(e['sourceID'],{}).get('gameID'),e.get('hitType'))]+=1
    return cnt
def dbg(i):
    r=mc.resolve_ref(i,mc.WclCache(mc.runtime_root()/'cache'/'warcraftlogs')); a=r.master()[0]
    return sorted({(a.get(x.get('targetID'),{}).get('name'),x['abilityGameID']) for x in r.events('Debuffs','Enemies',0,80) if x['type']=='applydebuff'} ,key=str) if 0 else None
def secs(side): 
    c=C.Counter()
    for e,a,b in side['life']: c[e]+=max(0,min(b,80)-max(a,40))
    return c
for l,rid in LOGS.items():
    n=swings_ref(rid); s=secs(ref_side(rid,130)); print('log',rid,{e:(sum(v for (x,h),v in n.items() if x==e),{h:v for (x,h),v in n.items() if x==e},round(s[e])) for e in (241813,241808,241816)}, 'spirits',[(e,round(a),round(b)) for e,a,b in ref_side(rid,130)['life'] if e in(245855,245567,245752)])
for P in o.parties(24):
    T=P.tank(); st=P.start; n=C.Counter()
    for t,g,d in P.db.rows([T],'damage','taken',st+40000,st+80000,P.run):
        if not d.get('spell'): n[(d.get('source_entry'),d.get('outcome'))]+=1
    side=our_side(P,130); s=secs(side)
    print('key',P.instance,{e:(sum(v for (x,h),v in n.items() if x==e),{h:v for (x,h),v in n.items() if x==e},round(s[e])) for e in (241813,241808,241816)}, 'spirits',[(e,round(a),round(b)) for e,a,b in side['life'] if e in(245855,245567,245752)])
