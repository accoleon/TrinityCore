"""replay.py: the stored idle seconds each corrected rule covers (idle inside the stretch the rule changes; own damage/s for M)"""
import sys;sys.argv=['x']
from cause import *
r,o=pickle.load(open('gaps.pkl','rb')); S=C.defaultdict(lambda:[0,0.0,0.0,0.0])
def idle(x,a,b): return sum(max(0,min(q,b)-max(p,a)) for p,q in x['gaps'])
def add(k,x,a,b,w=None):
    w=idle(x,a,b) if w is None else w; s=S[k]; s[0]+=1; s[1]+=b-a; s[2]+=w; s[3]+=w*x['dmg']/x['alive']/1e6
for x in o:
    if x['spec']=='Subtlety' or x['alive']<5: continue
    boss=x['sec'] not in('trash',) and not x['sec'].startswith('gather')
    run=None; own=None; clr=None; ch=None; lay=''
    for t,k,p,px,py in x['ev']:
        if k=='target.assist' and '"drop"' in p and 'no longer fights it' in p:
            if run and t-run[1]<0.5: run[1]=t; run[2]+=1
            else:
                if run and run[2]>=5: add('drop and attack every update',x,run[0],run[1])
                run=[t,t,1]
        elif k=='owner.claim':
            d=json.loads(p)
            if own: 
                add(own[1],x,own[0],t)
            own=(t,f"owner {d['owner']}:{d['caller']}{' boss' if boss else ' trash'}") if d['owner'] in('way','hazard') or d['caller']=='UpdateCasterEscort' else None
        elif k=='owner.release' and own:
            add(own[1],x,own[0],t); own=None
        if k=='avoid.hazard':
            d=json.loads(p)
            if d['what']=='clear':
                clr=t
                if ch: ch[1]=t
            else:
                if clr is not None and t-clr<1.5:
                    if not ch: ch=[t,t]
                    ch[1]=t
                elif ch: add('area again within 1.5 s, after the first return',x,ch[0],ch[1]+.5); ch=None
                clr=None
    if ch: add('area again within 1.5 s, after the first return',x,ch[0],ch[1]+.5)
    if run and run[2]>=5: add('drop and attack every update',x,run[0],run[1])
print(f"{'rule':58} {'n':>5} {'s':>6} {'idle s':>7} {'M':>5}")
for k,v in sorted(S.items(),key=lambda i:-i[1][3]): print(f"{k:58} {v[0]:5} {v[1]:6.0f} {v[2]:7.0f} {v[3]:5.0f}")
