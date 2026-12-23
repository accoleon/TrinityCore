from sim import *
K={t:[k for k in S if k[:3]==t] for t in('rga','rgb')}; TB={t:tab(K[t]) for t in K}; ST={t:[(t0,nx,al) for k in K[t] for t0,nx,al in starts(k)] for t in K}
def sims(p,eff=.7,two=False):
    o=[]
    for t in K:
        T=H=0
        for t0,nx,al in ST[t]:
            # at +20 the harm a share of the member's health is less by the level's multiplier
            x=run(al,*TB[t],p,until=nx-t0,eff=eff,two=two); T+=x[0]; H+=x[1]
        o+= [T/4,H/4]
    return o
if __name__=='__main__':
    b=sims(P0); print('now',b)
    for sec in(.08,.1,.12,.16,.2,.25):
        for hold in(1.1,1.15,1.2,1.25,1.3,1.4,1.5):
          for ex in(2.,1.5):
            if ex==1.5 and hold not in(1.2,1.3): continue
            p={**P0,'sec':sec,'hold':hold,'exp':ex}; q={**p,'summ':2}; r=[score(k,q)[0] for k in('26968381','22980036')]; r1=[score(k,p)[0] for k in('26968381','22980036')]; s=sims(p)
            print('sec %.2f hold %.2f exp %.1f'%(sec,hold,ex),'logs, Totemcaller plain %.3f %.3f mean %.3f'%(*r,sum(r)/2),'as now %.3f'%(sum(r1)/2),'| +20 %+.1f s harm %+.2f%% | +24 %+.1f s harm %+.2f%%'%(s[0]-b[0],100*(s[1]/b[1]-1),s[2]-b[2],100*(s[3]/b[3]-1)),flush=True)
