import pickle,collections as C,bisect,sqlite3,json
ev=pickle.load(open('refdmg.pkl','rb')); cs=pickle.load(open('refcast.pkl','rb'))
SS=sorted({t for t,s,*_ in ev if s==445579})
def follow(t,lo,hi): return bisect.bisect_right(SS,t+hi)>bisect.bisect_left(SS,t+lo)
U=C.Counter();G=C.Counter()
cl=C.defaultdict(set)
for t,s,a,b in ev:
    if s==845: cl[round(t,3)].add((a,b))
keys=sorted(cl); merged=[]
for t in keys:
    if merged and t-merged[-1][0]<.1: merged[-1][1].update(cl[t])
    else: merged.append([t,set(cl[t])])
for t,x in merged: n=len(x); U[n]+=1; G[n]+=follow(t,.38,.58)
print('log Cleave: creatures hit -> uses, followed',{n:(U[n],G[n],f'{100*G[n]/U[n]:.0f}%') for n in sorted(U)})
# gaps between two strikes
g=[round(b-a,2) for a,b in zip(SS,SS[1:]) if b-a<1.2]; print('log shortest gaps between strikes',sorted(g)[:25])
c=sqlite3.connect('file:kd.sqlite?mode=ro',uri=True); U=C.Counter();G=C.Counter();one=C.Counter();og=C.Counter()
for run,gd in c.execute("select distinct run_id,guid from event where run_id in(12,13,15) and type='engage' and payload like '%\"entry\":244889%'").fetchall():
    e=[]
    for t,p in c.execute("select t,payload from event where run_id=? and guid=? and feature='damage' and type='done'",(run,gd)):
        d=json.loads(p)
        if d.get('target_entry')!=225982: e.append((t/1000,d.get('spell') or 1))
    S=sorted(t for t,s in e if s==445579)
    if not S: continue
    m=[]
    for t in sorted(t for t,s in e if s==845):
        if m and t-m[-1][0]<.1: m[-1][1]+=1
        else: m.append([t,1])
    for t,n in m: U[n]+=1; G[n]+=bisect.bisect_right(S,t+.06)>bisect.bisect_left(S,t-.001)
    for s in(12294,260798,1269383,7384):
        l=None
        for t in sorted(t for t,i in e if i==s):
            if l and t-l<.06: continue
            l=t; one[s]+=1; og[s]+=bisect.bisect_right(S,t+.06)>bisect.bisect_left(S,t-.001)
print('ours Cleave',{n:(U[n],G[n],f'{100*G[n]/U[n]:.0f}%') for n in sorted(U)}); print('ours others',{s:(one[s],og[s],f'{100*og[s]/one[s]:.0f}%') for s in one})
