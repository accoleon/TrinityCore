"""The route pulls 1-12 of a median +24 party through the old and the new rule: which packs each gather takes, projected seconds."""
from proj import *
import replay as a5
UN[2]=[[G,G]];UN[8]=[[T],[S]]
D1=0.80e6;A=.61
def run(pulls,spirit,cap,rule,rt=.35,ro=1.1):
    left=[(n,tuple(u)) for n in pulls for u in UN[n]]; out=[];tot=0
    d=dict(d1=D1,aoe_exp=A,lust=False,proj_draw_s=12.,tank_reach=rt,other_reach=ro,scale=1.)
    sh={i:.25 for i in range(4)}
    while left:
        arr=spirit if any(u[1]==(H,) for u in left) else None
        if rule=='new': b,txt=a5.newchoice(left,[0],d,cap,sh,1.4657e6,arr); s=b[0]
        else:
            s={0}; g=True
            if left[0][0]==1: s={0,1}
            while g:
                g=False
                for i in range(len(left)):
                    if i not in s and any(a5.linked(left[i],left[j]) for j in s): s.add(i);g=True
        comp=[e for i in s for e in left[i][1]]
        j=arr is not None and H not in comp
        if j:
            k=sim_kill([HP[e] for e in comp],D1,A,False)+12
            j=k>arr
        k=sim_kill([HP[e] for e in comp]+([HP[H]] if j else []),D1,A,False)+12
        out.append(('+'.join(str(left[i][0]) for i in sorted(s)),len(comp)+j,round(k))); tot+=k
        left=[u for i,u in enumerate(left) if i not in s and not (j and u[1]==(H,))]
    return out,round(tot)
if __name__=='__main__':
    for cap in(153e3,180e3,204e3):
        for rule in('old','new'):
            if rule=='old' and cap>153e3: continue
            print(int(cap/1e3),rule,'1-8',*run([1,2,3,4,5,6,7,8],45,cap,rule)); print('      ','10-12',*run([10,11,12],None,cap,rule))
