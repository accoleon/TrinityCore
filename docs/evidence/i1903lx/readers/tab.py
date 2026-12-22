import pickle,sys,collections as C
from pathlib import Path
r,o=pickle.load(open(Path(__file__).parent/'gaps.pkl','rb'))
SW={'Arms':3.0,'Subtlety':1.6,'Outlaw':1.6,'Feral':1.4}
def oor(x):
    if x['spec'] not in SW: return 0
    t=[x['lo']]+x['swings']+[x['hi']]; return sum(b-a-SW[x['spec']] for a,b in zip(t,t[1:]) if b-a>SW[x['spec']])
K=['gather1','gather2','gather3','gather4','The Hoardmonger','Sentinel of Winter','Nalorakk','trash']
print('spec section | side fights combat_s casts/min idle% of which >1s% idle>1s_per_min longest swinggap% dps_k')
for sp in ('Subtlety','Arms','Elemental','Outlaw','Feral'):
    for s in K:
        for nm,L in (('log',r),('our',o)):
            v=[x for x in L if x['spec']==sp and x['sec']==s and x['alive']>5]
            if not v: continue
            a=sum(x['alive'] for x in v); g=[b-c for x in v for c,b in x['gaps']]
            print(f"{sp:9s} {s:18s} {nm} {len(v):3d} {a:6.0f} {60*sum(x['n'] for x in v)/a:5.1f} {100*sum(g)/a:5.1f} {100*sum(y for y in g if y>1)/a:5.1f} {max(g,default=0):5.1f} {100*sum(min(oor(x),x['alive']) for x in v)/a:5.1f} {sum(x['dmg'] for x in v)/a/1000:6.0f}")
