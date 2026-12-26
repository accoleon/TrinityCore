"""cw.py PKL... [-v]: the causeway second by second. Per key: length, each creature's life; then every 3 s: health of both Warbringers (percent), living creatures of the pack,
party damage (M/s) by what it hits, and each member's single-target strikes on the first (A) and the second (B) to die."""
import pickle,sys,collections as C
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'i1903td-stairs'/'readers'))
from dmg import pulls
M=('Blood','Holy','Arms','Subtlety','Elemental')
def pack(d):
    """the fight that holds the two Warbringers of the causeway: its creatures, start, and both by death"""
    n=[x['first'] for x in d['cr'].values() if x['entry']==244889 and sum(x['dmg'].values())>1e6]; n0=min(n) if n else 1e9
    W=[(k,x) for k,x in d['cr'].items() if x['name']=='Grizzled Warbringer' and x['dead'] and sum(x['dmg'].values())>1e6 and x['first']<n0]
    W.sort(key=lambda q:q[1]['first']); W=W[-2:]
    if len(W)<2: return None
    W.sort(key=lambda q:q[1]['dead'])
    if W[1][1]['first']-W[0][1]['first']>25: return None
    s=min(x['first'] for k,x in W)
    cr=[(k,x) for k,x in d['cr'].items() if x['entry'] and x['entry']!=244889 and not x['name'].endswith('Totem') and 'Roach' not in x['name'] and s-6<=x['first']<=W[1][1]['dead'] and (x['dead'] or sum(x['dmg'].values())>1e6)]
    # a creature engaged earlier in the same chained fight belongs to it too
    return cr,min(x['first'] for k,x in cr),W
def hpat(d,k,x,t):
    q=[v for tt,m,n,i,v,tg,_ in d['done'] if tuple(tg)==k and tt<=t]
    return 100*(1-sum(q)/x['maxhp']) if x['maxhp'] else 0
if __name__=='__main__':
    v='-v' in sys.argv
    for f in [a for a in sys.argv[1:] if a!='-v']:
        d=pickle.load(open(f,'rb')); p=pack(d)
        if not p: print(Path(f).stem,'no pair'); continue
        cr,s,W=p; (a,A),(b,B)=W; e=max(x['dead'] or x['last'] for k,x in cr)
        tot=sum(x['maxhp'] or 0 for k,x in cr)
        print(f"== {Path(f).stem} +{d['level']} pack {len(cr)}, {tot/1e6:.0f} M, {e-s:.0f} s; first W +{A['dead']-s:.0f}, second +{B['dead']-s:.0f} ({hpat(d,b,B,A['dead']):.0f}% then); W {A['maxhp']/1e6:.0f} M; others dead "+' '.join(f"{(x['dead'] or x['last'])-s:.0f}" for k,x in sorted(cr,key=lambda q:q[1]['dead'] or q[1]['last']) if k not in(a,b)))
        if not v: continue
        ids={k for k,x in cr}
        for t in range(0,int(e-s)+1,3):
            r=[q for q in d['done'] if s+t<=q[0]<s+t+3 and tuple(q[5]) in ids]
            al=sum(1 for k,x in cr if x['first']<=s+t+3 and (x['dead'] or x['last'])>=s+t)
            by=C.Counter(tuple(q[5]) for q in r); dm=C.Counter()
            for q in r: dm['A' if tuple(q[5])==a else 'B' if tuple(q[5])==b else 'o']+=q[4]
            mem=C.defaultdict(C.Counter)
            for q in r: mem[q[1]]['A' if tuple(q[5])==a else 'B' if tuple(q[5])==b else 'o']+=q[4]
            print(f"  +{t:3d} A {hpat(d,a,A,s+t):4.0f}% B {hpat(d,b,B,s+t):4.0f}% alive {al:2d} | M/s A {dm['A']/3e6:.2f} B {dm['B']/3e6:.2f} others {dm['o']/3e6:.2f} | "+' '.join(f"{m[:4]} {mem[m]['A']/3e3:.0f}/{mem[m]['B']/3e3:.0f}/{mem[m]['o']/3e3:.0f}" for m in d and sorted(mem)))
