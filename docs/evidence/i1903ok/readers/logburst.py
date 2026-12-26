# first gather of every cached log: the tank's stop, the first burst cooldown of a damage dealer, how many creatures the dealers strike in that second,
# 5 s later, and the most struck at once by one cast; creatures in the fight by then
import pickle,glob,math,bisect,re,sys,statistics as S,collections as C
CD={365350,321507,121471,185313,265187,205180,1719,107574,227847,167105,262161,384631,191427,200166,106951,102543,194223,102560,114050,114051,114049,51533,375982,31884,231895,255937,49206,47568,51271,42650,275699,152279,207289,190319,12472,288613,19574,1250646,360952,266779,13750,51690,360194,385627,343721,10060,228260,34433,391109,375087,403631,123904,137639,1249625,198067,192249,384352,394758,421453,271877,1276452,1122,442726,472741,260243,1261193,436358,376079,228920,46924,264119,1276467,1266696}
GUARD=('Brewm','Blood','Vengeance','Guardian','Protection'); HEAL=('Holy','Restoration','Mistweaver','Discipline','Preservation')
R=[]
for f in sorted(glob.glob('log-*.pkl')):
    D=pickle.load(open(f,'rb')); pl,ow,ev=D['pl'],D['ow'],D['ev']; rid=f[4:-4]
    role=lambda g:'t' if any(k in pl[g]['spec'] for k in GUARD) else 'h' if any(k in pl[g]['spec'] for k in HEAL) else 'd'
    tank=next((g for g in pl if role(g)=='t'),None); dl=[g for g in pl if role(g)=='d']
    if not tank: print(rid,'no tank'); continue
    pos=sorted((e[0],e[8]/100,e[9]/100) for e in ev if e[8] is not None and e[11]==tank); T=[p[0] for p in pos]
    hits=[(e[0],ow.get(e[4],e[4]),(e[5],e[12]),e[7],e[6]) for e in ev if e[1]=='DamageDone' and e[2]=='Friendlies' and e[3]=='damage' and e[5] not in pl]
    foes={h[2] for h in hits}
    cds=[(e[0],e[4],e[6]) for e in ev if e[1]=='Casts' and e[2]=='Friendlies' and e[3]=='cast' and e[4] in dl and e[7] in CD]
    if not cds: print(rid,'no cooldown'); continue
    # a pack: the first cooldown followed by a second within 8 s from any dealer
    t0=next((c for i,c in enumerate(cds) if i+1<len(cds) and cds[i+1][0]-c[0]<8),cds[0]); t=t0[0]
    def at(x):
        i=min(max(bisect.bisect(T,x)-1,0),len(T)-1); return pos[i][1:]
    a=at(t); i=bisect.bisect(T,t)-1
    while i>0 and math.dist(pos[i-1][1:],a)<=10: i-=1
    stop=pos[i][0] if i>=0 else t
    def struck(x,w=1.5):
        u={h[2] for h in hits if h[1] in dl and x<=h[0]<x+w}; b=C.defaultdict(set)
        for h in hits:
            if h[1] in dl and x<=h[0]<x+w: b[h[1],h[3],round(h[0]*5)].add(h[2])
        return len(u),max((len(v) for v in b.values()),default=0)
    a0=struck(t); a5=struck(t+5); best=max((struck(t+k)[0] for k in range(0,12)),default=0)
    # who is in the fight at t: struck by anybody before t+1.5 and again (or dying) after t-8
    fight={h[2] for h in hits if h[0]<=t+6}-{(e[5],e[12]) for e in ev if e[1]=='Deaths' and e[0]<t}
    fight={f_ for f_ in fight if any(h[2]==f_ and h[0]>t-6 for h in hits)}
    tk={h[2] for h in hits if h[1]==tank and t-1.5<=h[0]<t+1.5}
    R.append((rid,stop,t,a0,a5,best,len(fight)))
    print(rid,f'stop {stop:.1f} press {t:.1f} (+{t-stop:.1f}) {t0[2]} by {pl[t0[1]]["spec"]} | struck {a0[0]} one cast {a0[1]} | +5 s {a5[0]} one cast {a5[1]} | best of 12 s {best} | fight {len(fight)} | tank strikes {len(tk)}')
V=[r for r in R if r[6]>=6]
q=lambda v:(round(S.quantiles(v,n=4)[0],2),round(S.median(v),2),round(S.quantiles(v,n=4)[2],2))
print(len(V),'packs of 6 and more: press after stop',q([r[2]-r[1] for r in V]),'struck/+5s',q([r[3][0]/max(1,r[4][0]) for r in V]),'struck/fight',q([r[3][0]/r[6] for r in V]),'one cast/+5',q([r[3][1]/max(1,r[4][1]) for r in V]),'+5/fight',q([r[4][0]/r[6] for r in V]))
