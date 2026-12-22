"""lossby.py: what the members lost and got healed a second up to the first death against the projection's, by group of gathers; and the time the damage dealers took for the kill."""
from burst import *
def act(f,T):
    t=[x for x in f['taken'] if 0<=x[0]<=T]; ro=f['role']; mx=pools(f)
    n=sum(r!='t' for r in ro.values()); ot=sum(x[5]/mx[x[1]] for x in t if ro[x[1]]!='t')/n/T; tk=sum(x[5]/mx[x[1]] for x in t if ro[x[1]]=='t')/T
    h=sum(x[3]/mx[x[2]] for x in f['heals'] if 0<=x[0]<=T and x[1]!=x[2] and ro[x[2]]!='t')/n/T
    dmg=sum(x[4] for x in f['done'] if 0<=x[0]<=T)/T
    return ot,tk,h,dmg
for (l,_),i in zip(G,I):
    r=[]
    for k in i:
        x=D_[k]; f=x[3]; e=died(f); T=min(e if e is not None else 1e9,f['o']['fight_s'],len(x[1]))
        if T<8: continue
        ot,tk,h,dm=act(f,T); m1=x[0]['m1'][:int(T)].mean(); tr=x[0]['t2'][:int(T)]
        cv=curve(N,f); r.append((ot,m1,ot/m1 if m1 else 0,tk/max(1e-9,(tr**.5).mean()),h,dm/max(1,sum(cv[:int(T)])/T),e is not None))
    m=lambda j,g=r:st.median(v[j] for v in g) if g else float('nan')
    print(f'{l:12} n {len(r):3} others lose {100*m(0):.1f}%/s projected {100*m(1):.1f} ratio {m(2):.2f} (dead {m(2,[v for v in r if v[6]]):.2f} alive {m(2,[v for v in r if not v[6]]):.2f}), tank ratio {m(3):.2f} (dead {m(3,[v for v in r if v[6]]):.2f} alive {m(3,[v for v in r if not v[6]]):.2f}), healed {100*m(4):.1f}%/s, damage dealt over projected {m(5):.2f} (dead {m(5,[v for v in r if v[6]]):.2f})')
