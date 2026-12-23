"""tanksim.py: the tank's strikes on one creature beyond its area damage (k/s by creatures alive), and the replay with them on the rule's enemy instead of on any"""
import lib,statistics as st,collections as C
import sim; from sim import *
def bfocus(ks):
    f=C.defaultdict(list)
    for k in ks:
        s=S[k]; by=C.defaultdict(C.Counter)
        for x in s.s['d']:
            if x[1]=='Blood': by[int(x[0])//4][x[5]]+=x[3]
        for b,c in by.items():
            i=b*4
            if i+3>=s.n or s.inboss[i]: continue
            al=set(s.alive.get(i,()))&set(s.alive.get(i+3,()))
            if len(al)<3: continue
            v=sorted(c.get(g,0)/4 for g in al); 
            if sum(v)>5e4: f[min(len(al),14)].append((v[-1]-st.median(v[:-1]),sum(v)))
    return {n:(st.mean(x[0] for x in v),st.mean(x[1] for x in v)) for n,v in f.items()}
def run2(al,aT,fT,bT,p,until,share,eff=.7,dt=.5):
    """share: part of the tank's focus on the rule's enemy, the rest and 1-eff of the dealers' on all alike"""
    al=dict(al); t=0; harm=0; held=None
    while al and t<min(until,300):
        n=len(al); big=min(n,14); ar=look(aT,big); fo=look(fT,big); b=bT.get(big,(0,0))[0] if n>2 else 0; d=max(0,fo-b)
        if n>=3: held=pick(al,held,p)
        elif held not in al: held=min(al)
        harm+=sum((SEED[v[0]][1]+.3*SEED[v[0]][0])/1.2e6 for v in al.values())*dt
        on=d*eff+b*share; rest=(d*(1-eff)+b*(1-share))/n
        for g in list(al):
            e,l,f=al[g]; l-=(ar+rest+(on if g==held else 0))*dt
            if l<=0: del al[g]
            else: al[g]=(e,l,f)
        t+=dt
    return t,harm
if __name__=='__main__':
    print('logs',{k:{n:tuple(round(y/1e3) for y in x) for n,x in sorted(bfocus([k]).items())} for k in('26968381','22980036')})
    for tag in('rga','rgb'):
        ks=[k for k in S if k[:3]==tag]; aT,fT=tab(ks); bT=bfocus(ks); print(tag,{n:tuple(round(y/1e3) for y in x) for n,x in sorted(bT.items())}); base=None
        for nm,p,sh in(('now',P0,.05),('tank on the rule\'s',P0,.6),('hold 1.2',{**P0,'hold':1.2},.05),('hold 1.2 and tank',{**P0,'hold':1.2},.6),('and Totemcaller plain',{**P0,'hold':1.2,'summ':2},.6),('only Totemcaller plain',{**P0,'summ':2},.05)):
            T=H=0; per=[]
            for k in ks:
                for t,nx,al in starts(k):
                    x=run2(al,aT,fT,bT,p,nx-t,sh); T+=x[0];H+=x[1]; per.append((k,t,x))
            if base is None: base=(T,H,per)
            worst=sorted(((x[2][1]-y[2][1])/max(1e-9,y[2][1])*100,x[0],round(x[1]),round(y[2][1],2)) for x,y in zip(per,base[2]))[::-1][:3]
            print(tag,nm,'s a key %+.1f harm %+.2f%%'%((T-base[0])/4,100*(H/base[1]-1)),'most harm more in a fight',[(round(a,1),b,c,d) for a,b,c,d in worst])
