"""sumw.py REF.pkl LABEL=PKL,PKL..: per party of the first gather: first Spirit dead, damage on it to +31, Feast ticks begun, Effigies alive through each Feast and how many of those have finished a cast, the tank's lowest maximum
health to +40, damage to +20 / +60, first deaths, wiped to +90 (four or more dead at once or a wipe row); then the medians and the members' damage on the Spirit."""
import sys; sys.path.insert(0,'rd')
from common import *
def gid(k): return int(k.split('-')[-1],16) if isinstance(k,str) else k
def one(P):
    k=next((x[5] for x in sorted(P['done'],key=lambda x:x[0]) if x[4]==SPIRIT and x[0]>-15),None)
    dead=next((x[0] for x in P['done'] if x[5]==k and x[6]),None)
    d31={m:sum(x[3] for x in P['done'] if x[5]==k and -10<=x[0]<31 and x[1]==m)/1e6 for m in ORDER}
    F=sorted({round(x[0],1) for x in P['taken'] if x[2]==1238725 and x[0]<90}); st=[t for i,t in enumerate(F) if i==0 or t-F[i-1]>3]
    E={}
    for x in P['done']:
        if x[4]==EFFIGY: E.setdefault(gid(x[5]),[]).append(x[0])
    fin=C.defaultdict(list)
    for e in P['enemy']:
        if e[2]==EFFIGY and e[1]=='enemy_cast' and e[4]==1238801: fin[gid(e[3])].append(e[0])
    al=[(sum(1 for v in E.values() if min(v)<s+4 and max(v)>s),sum(1 for g,v in E.items() if min(v)<s and max(v)>s and any(t<s for t in fin[g]))) for s in st]
    mh=[x[8] for x in P['taken'] if x[1]=='tank' and x[8] and 0<=x[0]<=40]
    dd=sorted((t,m) for t,m,_ in P.get('deaths',[]) if t<90)
    b=[sum(x[3] for x in P['done'] if 0<=x[0]<h)/1e6 for h in (20,60)]
    w=min([x for x in P.get('wipe',[]) if x<100] or [None],key=lambda v:v or 0)
    return dict(dead=dead,d31=d31,st=st,al=al,mh=min(mh)/1e6 if mh else None,b=b,dd=dd,w=w)
R=pickle.load(open(sys.argv[1],'rb')); r=one(R)
print('ref Spirit dead',r['dead'],'on it to +31',round(sum(r['d31'].values()),1),{m:round(v,1) for m,v in r['d31'].items()},'Feasts',[round(x) for x in r['st']],'to 20/60',[round(x) for x in r['b']])
for a in sys.argv[2:]:
    n,fs=a.split('='); A=[]
    print('==',n)
    for f in fs.split(','):
        for s,P in pickle.load(open(f,'rb')).items():
            o=one(P); A.append(o)
            print(f"{s} Spirit dead {o['dead'] and round(o['dead'])!s:>5} on it {sum(o['d31'].values()):4.1f}M Feasts "+' '.join(f"{t:.0f}({x},{y})" for t,(x,y) in zip(o['st'],o['al']))+f" | tank max hp {o['mh'] or 0:.2f}M | {o['b'][0]:.0f}/{o['b'][1]:.0f}M | wipe {o['w'] and round(o['w'])} dead {[(round(t),m[:4]) for t,m in o['dd'][:5]]}")
    m=lambda v: med([x for x in v if x is not None]) or 0
    print(f"  {n}: parties {len(A)}, wiped {sum(o['w'] is not None for o in A)}, Spirit dead by +31 {sum((o['dead'] or 999)<=31 for o in A)}, by +60 {sum((o['dead'] or 999)<=60 for o in A)}, by +90 {sum((o['dead'] or 999)<=90 for o in A)}, median of the dead {m([o['dead'] for o in A if o['dead'] and o['dead']<90]):.0f}; on it to +31 {m([sum(o['d31'].values()) for o in A]):.1f}M; damage {m([o['b'][0] for o in A]):.0f}/{m([o['b'][1] for o in A]):.0f}M; tank max hp {m([o['mh'] for o in A]):.2f}M, below 1.2M in {sum((o['mh'] or 9)<1.2 for o in A)}; parties with a second Feast by +60 {sum(len([t for t in o['st'] if t<60])>1 for o in A)}, Feasts to +60 {sum(len([t for t in o['st'] if t<60]) for o in A)}, with an Effigy that has finished a cast {sum(y>0 for o in A for t,(x,y) in zip(o['st'],o['al']) if t<60)}")
    print('   on the Spirit to +31, median:',' '.join(f"{x} {m([o['d31'][x] for o in A]):.1f}" for x in ORDER))
