from model import *
RT={G:71e3,S:72e3,H:97e3,M_:166e3,Y:37e3,T:60e3}
RO={G:20e3,S:80e3,H:136e3,M_:5e3,Y:1e3,T:10e3}
SPK={G:517e3,S:996e3,H:1337e3,M_:0,Y:0,T:618e3}
MARGIN=1.5; SPS=5.0; TB=2.4
OPT=dict(tb=TB,margin=MARGIN,spk=1.0)
def project(comp,d1,a,lust,draw,reach_t,reach_o,cap,share,maxhp,tankhp,dfn=None,selft=.65,selfo=.46,join=()):
    """stepped fight. comp: entries from the start; join: (entry, arrival s). returns kill s, first second a member's pool ends, who"""
    ent=list(comp)+[e for e,_ in join]; at=[0]*len(comp)+[x for _,x in join]
    m=OPT['margin']; hs=[HP[e] for e in ent]; pool={n:maxhp for n in share}; pool['tank']=tankhp; dfl=dict(dfn or {})
    kill=sim_kill(hs,d1,a,lust)
    if kill is None: return None,0,'k'
    dm=d1/m; t=0.; D=draw*m; dead=None
    while t<450:
        al=[i for i,h in enumerate(hs) if h>0 and at[i]<=t]
        if not any(h>0 for h in hs): break
        if al:
            rt=sum(RT[ent[i]] for i in al)*reach_t; ro=sum(RO[ent[i]] for i in al)*reach_o
            need={'tank':rt*(1-selft)}; loss={'tank':rt}
            for n,s in share.items(): loss[n]=ro*s; need[n]=ro*s*(1-selfo)
            tot=sum(need.values()); miss=max(0,1-cap/tot) if tot else 0
            for n in pool:
                dd=need[n]*miss*.5; use=min(dfl.get(n,0),dd); dfl[n]=dfl.get(n,0)-use; dd-=use; pool[n]-=dd
                if not miss and tot: pool[n]=min(tankhp if n=='tank' else maxhp,pool[n]+(cap-tot)*.5*need[n]/tot)
            if pool['tank']<=OPT['tb']*rt: return kill+draw,round(t),'t'
            for n,s in share.items():
                e=max({ent[i] for i in al},key=lambda e:SPK[e])
                rest=loss[n]-sum(RO[e] for i in al if ent[i]==e)*reach_o*s
                if pool[n]<=OPT['spk']*SPK[e]+SPS*rest: return kill+draw,round(t),'d'
            if t>=D:
                low=min(al,key=lambda i:hs[i]); d=dm*len(al)**a*(1.3 if lust and (t-D)/m<40 else 1)
                for i in al: hs[i]-=d*.7/len(al)*.5
                if hs[low]>0: hs[low]-=d*.3*.5
        t+=.5
    return kill+draw,None,''
