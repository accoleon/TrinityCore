# replay.py <pkl> [name=value...]: the value rule on recorded arrivals. Known ahead: hits of 6% of health and more within 3 s; the rest by the rate of the last 4 s.
import pickle,sys,bisect,statistics as S,collections as C
from defs import *
from an1 import med,tank
W=dict(cover=1.6,flo=.45,fto=.6,low=55.,hpmax=90.,known=3.,start=.6,wait=1.15,chainleft=1.0,cdref=1.,covmax=.6,burstt=.8)
MAJOR=lambda s:s not in ROT
def sim(p,cfg,mine=True):
    H=p['H']; T=[x[0] for x in H]; mx=p['maxhp']; tk=tank(p); out=[]
    spells={s for t,s in p['press'] if D[s][2]<1 and s not in(23920,110959,109304)}
    ready={s:0 for s in spells}; hist=[]; stand=(0,0,None)
    hpT=[x[0] for x in p['hp']]
    if not H: return out
    t=max(0,H[0][0]); end=H[-1][0]; hit=[x for x in H if x[1]>=.06*mx]; hT=[x[0] for x in hit]
    small=[x for x in H if x[1]<.06*mx or x[3]]
    sT=[x[0] for x in small]; Hs=[0]
    hl=p['heal']; hlT=[x[0] for x in hl]
    while t<end:
        i=bisect.bisect_left(T,t)
        if i and t-T[i-1]>5 and (i>=len(T) or T[i]-t>1.5): t+=.5; continue
        big=[x for x in hit[bisect.bisect_left(hT,t):bisect.bisect_left(hT,t+cfg['known'])] if not x[3]]
        rec=small[bisect.bisect_left(sT,t-4):bisect.bisect_left(sT,t)]
        def proj(dur,mask,fr=0):
            a=sum(x[1] for x in big if x[0]>=t+fr and x[0]<t+fr+dur and applies(x[2],x[3],x[4],mask))
            r=sum(x[1] for x in rec if applies(x[2],x[3],x[4],mask))/4
            return a+r*dur
        d8=proj(8,'all')/mx; hist.append(d8); Hs=sorted(hist[-1200:]) if len(hist)%20==1 else Hs
        j=bisect.bisect_left(hpT,t)-1; hp=p['hp'][j][1]/100 if j>=0 else 1.
        heal=min(.12,sum(x[1] for x in hl[bisect.bisect_left(hlT,t-4):bisect.bisect_left(hlT,t)])/4/mx)
        st=t<stand[0]-cfg['chainleft']; left=1-stand[1] if t<stand[0] else 1.
        d3=proj(3,'all')/mx*left; deadly=d3>=hp
        best=None
        for s in spells:
            if ready[s]>t: continue
            n,kind,share,mask,dur,_,cd=D[s]; ln=min(dur,8)
            dm=proj(ln,mask)/mx
            cov=min(cfg['covmax'],cfg['cover']*dur/cd); 
            q=Hs[min(len(Hs)-1,int((1-cov)*len(Hs)))] if len(Hs)>=40 else cfg['start']
            need=max(q,(cfg['fto'] if tk else cfg['flo'])*min(1,cd/cfg['cdref']))*ln/8
            v=min(share,dm) if kind=='absorb' else dm*(share/(1+share) if kind=='health' else share)
            if v<.02: continue
            lowp=hp-d8*left+heal*8
            worth=dm>=need and lowp*100<=cfg['low'] and (hp*100<=cfg['hpmax'] or d3>=(cfg['burstt'] if tk else .4))
            if deadly or (worth and not st):
                if best is None or v>best[1]: best=(s,v,ln)
        if best and not deadly and proj(best[2],D[best[0]][3],1.5)>cfg['wait']*proj(best[2],D[best[0]][3]) and not any(x[0]<t+1.5 for x in big): best=None
        if best:
            s=best[0]; out.append((t,s)); ready[s]=t+D[s][6]; sh=D[s][2] if D[s][1]=='share' else .2
            stand=(t+min(D[s][4],20),sh if D[s][3]=='all' else 0,s); t+=1.5; continue
        t+=.5
    return out
def table(R,get,lab,verbose=True):
    A=C.defaultdict(list); mins=C.Counter()
    for r in R:
        for g,p in r['P'].items():
            if not p['H'] or not p['maxhp']: continue
            grp='tank' if tank(p) else 'other'; T=[x[0] for x in p['H']]; tot=sum(x[1] for x in p['H'])/T[-1]; mins[p['spec']]+=T[-1]/60; mins[grp]+=T[-1]/60
            for t,s in get(p):
                if s in ROT and False: continue
                w=[x for x in p['H'][bisect.bisect_left(T,t):bisect.bisect_left(T,t+D[s][4])]]; a=sum(x[1] for x in w)
                j=bisect.bisect_left(p['hp'],(t,))-1; hp=p['hp'][j][1] if j>=0 and t-p['hp'][j][0]<4 else None
                v=worth(s,p['H'],t,p['maxhp'])/p['maxhp']*100
                for k in(grp,p['spec'],(p['spec'],s)): A[k].append((max((x[1] for x in w),default=0)/a if a else None,hp,a/D[s][4]/max(1,tot),a<=0,v))
    print('--',lab)
    for k,v in sorted(A.items(),key=lambda x:str(x[0])):
        if not verbose and k not in('tank','other'): continue
        m=mins[k] if k in mins else mins[k[0]]
        nm=k if isinstance(k,str) else f"   {D[k[1]][0]}"
        print(f"{nm:26} n {len(v):5} per min {len(v)/m:.2f} | largest hit {med([x[0] for x in v if x[0] is not None]):.0%} | health {med([x[1] for x in v if x[1] is not None]):.0f} | rate {med([x[2] for x in v]):.1f} | nothing {sum(x[3] for x in v)/len(v):.0%} | off a press {med([x[4] for x in v]):.1f} a minute {sum(x[4] for x in v)/m:.1f}")
if __name__=='__main__':
    cfg=dict(W); 
    for a in sys.argv[2:]:
        if '=' in a: k,v=a.split('='); cfg[k]=float(v)
    R=pickle.load(open(sys.argv[1],'rb')); vb='-q' not in sys.argv
    mine=lambda p:[(t,s) for t,s in p['press'] if D[s][2]<1 and s not in(23920,110959,109304)]
    table(R,mine,'as pressed',vb); sims={}
    def rule(p):
        if id(p) not in sims: sims[id(p)]=sim(p,cfg)
        return sims[id(p)]
    table(R,rule,'by the rule',vb)
    # does the rule choose the players' moments: presses with a rule press of the member within 6 s, beside the share by chance
    n=h=e=0
    for r in R:
        for p in r['P'].values():
            if not p['H'] or not p['maxhp']: continue
            x=[t for t,s in rule(p)]; end=p['H'][-1][0]; cov=0; last=-1
            for t in sorted(x): cov+=t+6-max(t-6,last); last=t+6
            for t,s in mine(p): n+=1; h+=any(abs(t-y)<=6 for y in x); e+=cov/end
    print(f"presses within 6 s of a rule press {h/n:.0%}, by chance {e/n:.0%}")
