"""feast.py: every Feast of Misery (1238687, its leech 1238725) in the recorded gathers: when, how long, what it took from each member as a share of maximum health, and the members' deaths beside one or two running ones."""
from lib import *
N=NOW()
def feasts(f):
    by=collections.defaultdict(list)
    for t in f['taken']:
        if t[4]==1238725: by[t[2]].append(t)
    out=[]
    for u,v in by.items():
        v.sort(); cur=[v[0]]
        for x in v[1:]:
            if x[0]-cur[-1][0]>3: out.append((u,cur)); cur=[x]
            else: cur.append(x)
        out.append((u,cur))
    return sorted(((c[0][0],c[-1][0],u,c) for u,c in out),key=lambda x:x[0])
if __name__=='__main__':
    dur=[];take=[];gap=[];first=[];T=collections.Counter();D=collections.Counter()
    for f in F:
        if f['d']['chain'] not in (12,21,11): continue
        fs=feasts(f); last={}
        for a,b,u,c in fs:
            dur.append(b-a); m=len({x[1] for x in c}); take.append((sum((x[10])/x[8] for x in c if x[8]),m,f['level']))
            if u in last: gap.append(a-last[u])
            else: first.append(a-f['life'][u][0])
            last[u]=a
        end=int(min(f['o']['fight_s'],died(f) if died(f) is not None else 1e9))
        for s in range(end+1): T[sum(a<=s<=b+.5 for a,b,u,c in fs)]+=1
        if died(f) is not None:
            e=died(f); D[sum(a-.2<=e<=b+1 for a,b,u,c in fs)]+=1
    print('feasts',len(dur),'duration s',q(dur,.1,.5,.9),'first after contact',q(first,.1,.5,.9),'repeat',q(gap,.1,.5,.9))
    for lv in (20,24): print(f'+{lv}: taken before absorbs from all members, maximum healths',q([t for t,m,l in take if l==lv],.1,.25,.5,.75,.9,.99),'members hit',q([m for t,m,l in take if l==lv],.1,.5,.9))
    for k in sorted(T): print(f'{k} feasts running: {T[k]} s, first deaths {D[k]}, a second {D[k]/T[k]:.4f}')
