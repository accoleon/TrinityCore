"""spirit.py: with a summoner of either kind alive (3+ enemies), the share of the dealers' strikes on it, on the enemy a rule names, and how often each rule names the summoner; a summon's cost a second is added to its summoner's"""
import fit; from fit import *
import sys
op=fit.cost
EXTRA={}
def cost(e,m,most,p,over): return op(e,m,most,p,over)+EXTRA.get(e,0.)
fit.cost=cost
G={'log +24':['26968381'],'log +21':['22980036'],'ours +20':[k for k in A if k[:3]=='rga'],'ours +24':[k for k in A if k[:3]=='rgb']}
def table(p,label):
    for g,ks in G.items():
        o=[]
        for e in(245855,245143):
            n=hit=nm=agree=0; first=C.Counter()
            for k in ks:
                held=None; last=-99
                for (_,q,sp,t,h,al) in A[k]:
                    if t-last>10: held=None
                    held=pick(al,held,p); last=t
                    if q=='Blood' or not any(v[0]==e for v in al.values()): continue
                    n+=1; hit+=al[h][0]==e; nm+=al[held][0]==e; agree+=h==held; first[al[held][0]]+=1
            o.append('%d: n %d struck %.2f named %.2f agree %.2f %s'%(e,n,hit/max(n,1),nm/max(n,1),agree/max(n,1),[(a,round(b/n,2)) for a,b in first.most_common(4)] if n else ''))
        print('%-26s %-9s'%(label,g),' | '.join(o))
if __name__=='__main__':
    P={**P0,'hold':1.2}
    table(P,'rule now'); table({**P,'summ':2},'Totemcaller plain'); table({**P,'summ':0},'both plain')
    for x in(.03,.06,.1,.15,.2,.3):
        EXTRA.clear(); EXTRA[245855]=x; table({**P,'summ':0},'Spirit +%.2f'%x)
        r=[score(k,{**P,'summ':0})[0] for k in('26968381','22980036')]; print('   fit %.3f %.3f'%tuple(r))
    EXTRA.clear()
