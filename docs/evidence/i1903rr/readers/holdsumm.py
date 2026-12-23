"""holdsumm.py: HOLD_RATIO 1.2, and 1.5 kept while the target is one of the summoners: fit and replay per fight"""
import fit,sim; from sim import *
op=fit.pick
def pk(al,held,p):
    return op(al,held,{**p,'hold':1.5} if any(v[0] in SUMM or v[0]==250478 for v in al.values()) else p)
G={t:[k for k in S if k[:3]==t] for t in('rga','rgb','qza','qzb')}; TB={t:tab(G[t]) for t in G}; ST={t:[(k,round(t0),nx-t0,al) for k in G[t] for t0,nx,al in starts(k)] for t in G}
def go(p,f):
    fit.pick=f; sim.pick=f
    return [score(k,p)[0] for k in('26968381','22980036')],{t:[(k,t0,run(al,*TB[t],p,until=d,eff=.7)) for k,t0,d,al in ST[t]] for t in G}
f0,b=go(P0,op); print('now fit %.3f %.3f'%tuple(f0))
for nm,p,f in (('1.2 always',{**P0,'hold':1.2},op),('1.2, 1.5 between summoners',{**P0,'hold':1.2},pk)):
    fi,r=go(p,f); print('%-28s fit %.3f %.3f mean %.3f'%(nm,*fi,sum(fi)/2))
    for t in G:
        d=[(100*(x[2][1]/max(1e-9,y[2][1])-1),x[0],x[1],round(y[2][1],1)) for x,y in zip(r[t],b[t])]
        print('   %s %+.1f s a key, harm %+.2f%%, fights %d, over +0.5%%: %s'%(t,sum(x[2][0]-y[2][0] for x,y in zip(r[t],b[t]))/len(G[t]),100*(sum(x[2][1] for x in r[t])/sum(y[2][1] for y in b[t])-1),len(d),[(round(a,1),k,s,h) for a,k,s,h in sorted(d)[::-1] if a>.5]))
