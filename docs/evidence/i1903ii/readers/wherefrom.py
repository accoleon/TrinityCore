"""wherefrom.py: later gathers by chain and Spirits met: the members' loss and the party's damage against the projection, early (first 15 s of contact) and after."""
from lossby import *
print()
def grp(g,label):
    out=[]
    for x in g:
        f=x[3]; e=died(f); T=int(min(e if e is not None else 1e9,f['o']['fight_s'],len(x[1])))
        cv=curve(N,f); mx=pools(f); ro=f['role']; n=sum(r!='t' for r in ro.values()); row=[]
        for a,b in ((0,15),(15,60)):
            b2=min(b,T)
            if b2-a<5: row+= [None,None]; continue
            ot=sum(y[5]/mx[y[1]] for y in f['taken'] if a<=y[0]<b2 and ro[y[1]]!='t')/n
            dm=sum(y[4] for y in f['done'] if a<=y[0]<b2)
            row+=[ot/max(1e-9,x[0]['m1'][a:b2].sum()),dm/max(1,sum(cv[a:b2]))]
        out.append(row)
    m=lambda j:'%.2f'%st.median([r[j] for r in out if r[j] is not None]) if any(r[j] is not None for r in out) else '-'
    print(f'{label:34} n {len(g):3} died {sum(x[2] for x in g):2} | loss/proj 0-15 {m(0)} 15-60 {m(2)} | damage/proj 0-15 {m(1)} 15-60 {m(3)}')
for ch in (11,12,21,51,61):
    for lv in (20,24):
        for s in (0,1,2):
            for lo,hi in ((1,8),(8,12),(12,30)):
                g=[x for x in D_ if x[3]['d']['chain']==ch and x[3]['d']['seq']>1 and x[3]['level']==lv and min(2,q3(x[3]))==s and lo<=len(met(x[3]))<hi]
                if len(g)>=4: grp(g,f'chain {ch} +{lv} spirits {s} met {lo}-{hi-1}')
