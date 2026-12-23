"""chance3.py: the +24 fights with a Totemcaller and no Warbringer: the chance with the rows, with the tank's rates as measured in our +24 keys (net, scaled to the rows' mean), and with a smaller cost of casters"""
import chance2; from chance2 import *
net={245139:31,245143:73,245145:112,245146:88,245190:53}; k_=sum(SEED[e][0] for e in net)/sum(v*1e3 for v in net.values())
M={**SEED,**{e:(v*1e3*k_,*SEED[e][1:]) for e,v in net.items()}}; print({e:round(v[0]/1e3) for e,v in M.items() if e in net})
V['caster .04']=pick.build('c4',subs=[('CASTER_COST = 0.08;','CASTER_COST = 0.04;')])
import plib
for tag in('rgb','qzb'):
    tot={}
    for k in worth.G[tag]:
        for t0,nx,al in worth.starts(k):
            d=decide(k,t0)
            if not d: continue
            has=any(v[0]==245143 for v in al.values()); r={v:one(V[v],k,d,al,nx-t0 if nx<1e8 else 0.) for v in('base','tree','caster .04')}
            for v in r: tot[v]=tot.get(v,0)+(r[v]['tank']+r[v]['oth'])/4
            if has and not any(v[0]==245146 for v in al.values()):
                s=dict(plib.SEED); plib.SEED.update(M); q={v:one(V[v],k,d,al,nx-t0 if nx<1e8 else 0.) for v in('base','tree')}; plib.SEED.clear(); plib.SEED.update(s)
                print(k,round(t0),len(al),'rows %.3f>%.3f  caster .04 %.3f | measured rates %.3f>%.3f'%(r['base']['x'],r['tree']['x'],r['caster .04']['x'],q['base']['x'],q['tree']['x']),'kill %.0f>%.0f'%(q['base']['kill'],q['tree']['kill']))
    print(tag,'deaths a key',{v:round(x,3) for v,x in tot.items()})
