import json,collections,statistics as st
S='/home/accoleon/wowmidnight-runtime/evidence/i1903ei/scratch'
H=json.load(open(S+'/hits-Rq8vjW6TXLaMwYPA.json'))
cnt=collections.Counter((d['timestamp'],d['sourceID'],d['abilityGameID']) for d,s,t in H)
rows=[]
for d,s,t in H:
    if cnt[(d['timestamp'],d['sourceID'],d['abilityGameID'])]>1 or d['abilityGameID']!=1 or s<=0 or 'hitPoints' not in d: continue
    b=set((d.get('buffs')or'').split('.'))
    q=s/t; hp=(d['hitPoints']+d['amount'])/d['maxHitPoints']
    rows.append((d['timestamp'],q,q/(1-q),hp,b,d))
print(len(rows))
# by missing-health band and buffs
for lo in (0,.2,.4,.5,.6,.7,.8,.9,.97):
    r=[x[2] for x in rows if lo<=x[3]<{0:.2,.2:.4,.4:.5,.5:.6,.6:.7,.7:.8,.8:.9,.9:.97,.97:9}[lo]]
    if r: print(f'hp {lo:4} n {len(r):4} x med {st.median(r):.3f} min {min(r):.3f} max {max(r):.3f}')
full=[x for x in rows if x[3]>=.97]
allb=collections.Counter(b for x in full for b in x[4])
ab=json.load(open(S+'/ref-Rq8vjW6TXLaMwYPA.json'))['ab']
for b,n in allb.most_common(70):
    if 8<n<len(full)-8:
        w=[x[2] for x in full if b in x[4]]; o=[x[2] for x in full if b not in x[4]]
        print(b,ab.get(b,['?'])[0],n,round(st.median(w),3),round(st.median(o),3))
print(collections.Counter(round(x[2],2) for x in full).most_common(25)); print(collections.Counter(x[5]['attackPower'] for x in full).most_common(12))
for x in rows[:12]: print(x[0],round(x[2],3),round(x[3],2),x[5]['attackPower'],x[5]['armor'],x[5]['versatility'],round(1-(x[5]['amount']+(x[5].get('absorbed')or 0))/x[5]['unmitigatedAmount'],4),x[5]['buffs'])
print('---- pair fit')
import math
def key(x): return (x[5]['attackPower'],x[5]['versatility'],tuple(sorted(x[4]-{'195630',''})))
G=collections.defaultdict(list)
for x in rows: G[key(x)].append(x)
def pre(x): return x[3]
def post(x): return x[5]['hitPoints']/x[5]['maxHitPoints']
for nm,h in(('pre',pre),('post',post)):
    best=[]
    for model in('share','rating'):
        for c in [i/100 for i in range(0,150,1)]:
            e=0;n=0
            for g in G.values():
                if len(g)<2: continue
                v=[]
                for x in g:
                    m=1+c*(1-min(1,h(x)))
                    q=x[1]
                    if model=='share': q0=q/m; r=q0/(1-q0) if q0<1 else 9
                    else: r=q/(1-q)/m
                    v.append(math.log(r))
                a=st.median(v); e+=sum(min(abs(z-a),.05) for z in v); n+=len(v)
            best.append((e/n,model,c,n))
    best.sort(); print(nm,best[:2],[b for b in best if b[1]!=best[0][1]][:2])
print('---- groups')
for k,g in sorted(G.items(),key=lambda kv:-len(kv[1]))[:12]:
    print(k[:2],[ (round(1-x[3],3),round(x[2],3),round(x[2]/(1+.8*(1-min(1,x[3]))),3)) for x in sorted(g,key=lambda x:-x[3])][:16])
print('---- states')
z=lambda x:x[2]/(1+.8*(1-min(1,x[3])))
def nz(b,lab):
    v=[round(z(x),3) for x in rows if (b in x[4])]; o=[round(z(x),3) for x in rows if not(b in x[4])]
    print(lab,len(v),collections.Counter(round(a,2) for a in v).most_common(6),'| without',len(o),collections.Counter(round(a,2) for a in o).most_common(6))
nz('120954','Fort Brew'); nz('215479','Shuffle'); nz('123725','BoF')
names=json.load(open(S+'/ref-Rq8vjW6TXLaMwYPA.json'))['ab']
hist=collections.Counter(round(z(x),2) for x in rows); print(hist.most_common(20))
allb=collections.Counter(b for x in rows for b in x[4])
for b,n in allb.most_common(80):
    if n<8 or n>len(rows)-8: continue
    w=[z(x) for x in rows if b in x[4]]; o=[z(x) for x in rows if b not in x[4]]
    if abs(st.median(w)-st.median(o))>.05: print(b,names.get(b,['?'])[0],n,round(st.median(w),3),round(st.median(o),3))
ns=[x for x in rows if '215479' not in x[4]]
print([(round(1-x[3],2),round(x[2],3),round(z(x),3)) for x in ns][:20])
