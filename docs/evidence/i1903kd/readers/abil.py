"""abil.py REFPKL OURPKL ACTOR NAME: damage by ability, ours (mean of parties, alive seconds) beside the reference: k/s, hits a minute, k a hit, crit share"""
import pickle,sys,collections as C
R=pickle.load(open(sys.argv[1],'rb')); O=pickle.load(open(sys.argv[2],'rb')); A=int(sys.argv[3]); nm=sys.argv[4]; a,b=1301.3,1397.6
own=lambda e:R['owner'].get(e.get('sourceID'),e.get('sourceID'))
g=lambda:[0,0,0]; T=C.defaultdict(g); U=C.defaultdict(g)
ids=set()
for t,e in R['done']:
    if a<=t<=b and e['type']=='damage' and own(e)==A and e.get('targetID') not in R['players']:
        s=e['abilityGameID']; s=0 if s==1 else s; n=T[s]; n[0]+=e['amount']+e.get('absorbed',0); n[1]+=1; n[2]+=e.get('hitType')==2
S=0
for p,v in O.items():
    dead=[t for t,m,f,ty,d,x,y in v['rows'] if m==nm and ty=='died' and t>0]; end=min(dead+[v['b']-v['a']]); S+=end
    for t,m,f,ty,d,x,y in v['rows']:
        if m==nm and f=='damage' and ty=='done' and d.get('target_entry') and 0<=t<=end:
            n=U[d.get('spell',0)]; n[0]+=d['amount']; n[1]+=1; n[2]+=bool(d.get('crit'))
L=b-a; print(nm,f"reference {sum(x[0] for x in T.values())/L/1e3:.0f} k/s, ours {sum(x[0] for x in U.values())/S/1e3:.0f} k/s over {S:.0f} s")
print(f"{'spell':>8} {'name':26} {'k/s ref':>8} {'ours':>6} {'lost':>6} | hits/min ref ours | k/hit ref ours | crit ref ours")
for s in sorted(set(T)|set(U),key=lambda s:-(T[s][0]/L-U[s][0]/S))  :
    x,y=T[s],U[s]
    if max(x[0]/L,y[0]/S)<700: continue
    print(f"{s:>8} {R['ab'].get(s,'?')[:26]:26} {x[0]/L/1e3:8.1f} {y[0]/S/1e3:6.1f} {(x[0]/L-y[0]/S)/1e3:6.1f} | {60*x[1]/L:6.1f} {60*y[1]/S:6.1f} | {x[0]/max(1,x[1])/1e3:7.1f} {y[0]/max(1,y[1])/1e3:7.1f} | {x[2]/max(1,x[1]):.2f} {y[2]/max(1,y[1]):.2f}")
