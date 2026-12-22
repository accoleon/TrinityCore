import pickle,collections
from classify import *
D=pickle.load(open('hd.pkl','rb')); W={104:'deadly',105:'hp<=35',109:'projected',179:'stand',182:'stand'}
def met(d,t,w=12000): return sum((q['damage']+q['absorbed'])/q['max_hp'] for a,q in d['hits'] if t<=a<=t+w)
G=collections.defaultdict(list)
for d in D:
    for a,q in d['as_']:
        G[W[q['line']]].append((met(d,a)/.6,met(d,a,3000)/.6,min([z['hp']/z['max_hp'] for t,z in d['hits'] if a-1500<=t<=a] or [1]),any(a<=t<=a+12000 for t in d['deaths'])))
for k,v in G.items():
    m=sorted(x[0] for x in v); m3=sorted(x[1] for x in v); n=len(v)
    print(k,n,f"damage before the 40 percent in 12 s: med {m[n//2]:.2f} p25 {m[n//4]:.2f} p75 {m[3*n//4]:.2f}; first 3 s med {m3[n//2]:.2f}; under 0.3 of max: {sum(x<.3 for x in m)}; health med {sorted(x[2] for x in v)[n//2]:.2f}; died in it {sum(x[3] for x in v)}")
X=load(); T=collections.Counter(); U=collections.Counter()
import ready
for x in X:
    d=[d for d in D if d['set']==x['s'] and d['run']==x['P']['run'] and d['suf']==x['P']['suf']][0]
    L=[a for a in d['as_'] if a[0]<=x['t']+5]
    if L: 
        a=L[-1]; ago=(x['t']-a[0])/1000; kind=W[a[1]['line']] if ago<120 else 'ready'; T[(kind,'up' if ago<=12 else 'cd')]+=1; U[(order(x),kind,round(met(d,a[0])/.6,1)<=.5)]+=1
    else: T['never']+=1
print(T); print({k:v for k,v in U.items() if k[0]=='first'})
