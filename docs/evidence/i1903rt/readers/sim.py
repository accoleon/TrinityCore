"""sim.py: every trash fight of ours from the last creature's arrival (3+ alive then) replayed to its end with the measured area damage a creature and focus by creatures alive, under rules for the struck enemy.
prints seconds per key and the harm (tank .3 + others, shares of member health) each rule leaves, against the rule now."""
import lib,pickle,collections as C,statistics as st,sys,bisect
import fit; from fit import *
S=lib.load('S.pkl')
def tab(ks):
    a=C.defaultdict(list); f=C.defaultdict(list)
    for k in ks:
        s=S[k]; by=C.defaultdict(C.Counter)
        for x in s.s['d']: by[int(x[0])//4][x[5]]+=x[3]
        for b,c in by.items():
            i=b*4
            if i+3>=s.n or s.inboss[i]: continue
            al=set(s.alive.get(i,()))&set(s.alive.get(i+3,()))
            if not al: continue
            v=sorted(c.get(g,0)/4 for g in al); n=min(len(al),14)
            if sum(v)<2e5: continue
            m=st.median(v[:-1]) if n>1 else 0; a[n].append(m if n>1 else 0); f[n].append(sum(v)-m*len(al))
    A_={n:st.mean(v) for n,v in a.items()}; F_={n:st.mean(v) for n,v in f.items()}
    return A_,F_
def look(t,n):
    while n not in t and n>1: n-=1
    return t.get(n,0)
def starts(k):
    """fights: (sec, {g:(entry,left,full)}) at the last arrival with 3+ alive before the count falls for good"""
    s=S[k]; tot=C.Counter(); D=C.defaultdict(list)
    for x in s.s['d']: tot[x[5]]+=x[3]; D[x[5]].append((x[0],x[3]))
    out=[]
    ts=[i for i in range(s.n) if s.alive.get(i) and s.fight[i] and not s.inboss[i]]
    for a,b in lib.spans(ts,6):
        L={g:v for g,v in s.life.items() if a-1<=v[0]<=b and g in s.kill and tot[g]>1e6 and s.ent[g] in SEED}
        # stretches: begin at an arrival after which no other comes for 12 s
        ar=sorted(v[0] for v in L.values())
        for i,t in enumerate(ar):
            if i+1<len(ar) and ar[i+1]-t<12: continue
            t+=1; nx=ar[i+1] if i+1<len(ar) else 1e9
            al={g:(s.ent[g],tot[g]-sum(v for u,v in D[g] if u<t),tot[g]) for g,v in L.items() if v[0]<=t<s.kill[g]}
            if len(al)>=3: out.append((t,nx,al))
    return out
def run(al,aT,fT,p,until=1e9,dt=.5,two=False,eff=.6):
    al=dict(al); t=0; harm=0; held=None; low=0
    while al and t<min(until,300):
        n=len(al); big=min(n,14); ar=look(aT,big); fo=look(fT,big)
        if n>=3 or (two and n==2): held=pick(al,held,p)
        elif held not in al: held=max(al,key=lambda g:al[g][1]) if False else min(al)
        hs=sum((SEED[v[0]][1]+.3*SEED[v[0]][0])/1.2e6 for v in al.values()); harm+=hs*dt; low+=dt*(n<3)
        for g in list(al):
            e,l,f=al[g]; l-=ar*dt
            if g==held: l-=fo*eff*dt+ (fo*(1-eff)*dt/n)
            else: l-=fo*(1-eff)*dt/n
            if l<=0: del al[g]
            else: al[g]=(e,l,f)
        t+=dt
    return t,harm,low
if __name__=='__main__':
    R=[('now',{}),('Totemcaller plain',dict(summ=2)),('hold 1.2',dict(hold=1.2)),('sec .2',dict(sec=.2)),('sec .2 hold 1.2',dict(sec=.2,hold=1.2)),('Totem+hold1.2',dict(summ=2,hold=1.2)),('Totem sec.2 hold1.2',dict(summ=2,sec=.2,hold=1.2)),('health only',dict(summ=0,ends=0,sec=50.,hold=1.05))]
    for tag in('rga','rgb'):
        ks=[k for k in S if k[:3]==tag]; aT,fT=tab(ks); print(tag,'area k/s a creature',{n:round(aT[n]/1e3) for n in sorted(aT)},'focus',{n:round(fT[n]/1e3) for n in sorted(fT)})
        base=None
        for eff in(.6,.8):
          for two in(False,True):
            for nm,ch in R:
                p={**P0,**ch}; T=H=Lo=0;N=0
                for k in ks:
                    for t,nx,al in starts(k):
                        x=run(al,aT,fT,p,until=nx-t,two=two,eff=eff); T+=x[0]; H+=x[1]; Lo+=x[2]; N+=1
                if nm=='now' and not two: base=(T,H)
                print(tag,'eff',eff,'two' if two else '',nm,'fights',N,'s a key %.0f (%+.1f)'%(T/len(ks),(T-base[0])/len(ks)),'1-2 alive %.0f'%(Lo/len(ks)),'harm %.2f (%+.1f%%)'%(H/len(ks),100*(H/base[1]-1)))
