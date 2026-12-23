"""damage of the party a second against creatures struck in the second's 5 s bin, logs and ours"""
import sys,math,collections as C,statistics as S
sys.path.insert(0,__file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil; mpc=abil.mpc
def bins(h):
    b=C.defaultdict(lambda:[0,C.Counter()])
    for t,a,g in h: x=b[int(t//5)];x[0]+=a;x[1][g]+=a
    out=[]
    for k,(a,c) in b.items():
        n=sum(1 for v in c.values() if v>0.02*max(c.values()))
        out.append((n,a/5000))
    return out
def fit(name,pts):
    g=C.defaultdict(list)
    for n,d in pts:
        if d>50:g[n].append(d)
    xs=[(math.log(n),math.log(S.mean(v)),len(v)) for n,v in g.items() if len(v)>=5]
    w=sum(x[2] for x in xs);mx=sum(x[0]*x[2] for x in xs)/w;my=sum(x[1]*x[2] for x in xs)/w
    a=sum((x[0]-mx)*(x[1]-my)*x[2] for x in xs)/sum((x[0]-mx)**2*x[2] for x in xs)
    print(f"{name:12s} exponent {a:.2f} | "+' '.join(f"{n}:{S.mean(g[n]):.0f}k({len(g[n])})" for n in sorted(g) if len(g[n])>=5 and n in(1,2,3,4,5,6,8,10,12,14,16,18,20)),flush=True)
P0=[];
for rid,r,end in abil.refs():
    pl,own=r.players(),r.owner();fr=set(pl)|set(own);h=[]
    for e in mpc.ref_damage_events(r,0,end):
        if e['type']!='damage':continue
        o=e.get('sourceID');o=o if o in pl else own.get(o)
        if o is None or e.get('targetID') in fr or not e.get('amount'):continue
        h.append((r.fs(e['timestamp']),e['amount'],(e['targetID'],e.get('targetInstance',0))))
    b=bins(h);fit('log '+rid,b);P0+=b
fit('logs',P0)
P1=[]
for P in mpc.Ours(sys.argv[1]).parties():
    h=[]
    for g,m in P.members.items():
        for t,_,d in mpc.Ours(sys.argv[1]).rows([g],'damage','done',P.start,P.last,P.run):
            if d.get('target_entry') and d.get('amount') and not d.get('reflected'): h.append(((t-P.start)/1000,d['amount'],d['target_guid']))
    b=bins(h);fit('ours '+P.suffix,b);P1+=b
fit('ours',P1)
