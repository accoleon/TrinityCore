"""What takes the tank's health in the draw and the first seconds of the way back, and whether Fortifying Brew was ready and pressed under 35 percent."""
from g import *
import collections as C
N={1238439:'Razor Dive',1297699:'Rotten Supplies',1297701:'Rotten Ground',1241214:'Earth Bolt',1238725:'Feast of Misery',124255:'Stagger',0:'swing'}
for q in gathers(1):
    R=q['R'];tk=q['tank'];t0=q['t0'];fd=q['deaths'][0][0] if q['deaths'] else 1e9
    reg=[t for t,g,k,x,y,d in R if k=='pull.chain' and d['result']=='regroup' and t>=t0][0]
    c=C.Counter();low=(200,0);u=None;h=C.Counter()
    for t,g,k,x,y,d in R:
        if g==tk and k=='damage.taken' and t0<=t<=min(reg+5,fd):
            c[N.get(d['spell'],d['spell'])]+=100*d['health_removed']/d['max_hp'];p=100*d['hp']/d['max_hp']
            if p<low[0]: low=(p,t)
            if p<=35 and u is None: u=t
        if k=='heal.done' and t0<=t<=min(reg+5,fd) and str(d.get('target','')).startswith('Viad'): h['self' if g==tk else q['p']['members'][g]]+=100*d['effective']/d['target_max_hp']
    F=[round(t-t0,1) for t,g,k,x,y,d in R if g==tk and k in('cooldown.cast','rotation.cast_verified') and d.get('spell')==115203 and t0<=t<=reg+20][:1]
    print(q['run'],q['party'],'lost %.0f%% of maximum'%sum(c.values()),{k:round(v) for k,v in c.most_common(4)},'healed',{k:round(v) for k,v in h.items()},'lowest %.0f%% at %.1f (regroup %.1f)'%(low[0],low[1]-t0,reg-t0),'<=35%% at %s'%(round(u-t0,1) if u else None),'Fort',F)
