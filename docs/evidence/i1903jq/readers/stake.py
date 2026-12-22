"""stake.py RUN [end|all] - seconds and damage at stake for each term. Damage = the reference player's damage a second by struck count, so only the count counts; the terms
are put right one after the other: (c) seconds a dealer strikes nothing, (b) the share it strikes of those alive, (d) seconds with one to three alive, (a) how many are alive in the others"""
import sys; from lib import *
R=load('ref')['ref']; P=load(sys.argv[1]); w=sys.argv[2] if len(sys.argv)>2 else 'all'
g=lambda p: grid(p,p['end'] if w=='end' else None)
gr=g(R); f={k:price(gr,k) for k in ALL}; bn=lambda a: 0 if a<=3 else 1 if a<=7 else 2 if a<=12 else 3
def rows(Gs,k): return [(len(G['A'][s]),len(G['S'][k][s])) for G in Gs for s in G['act'] if not G['dead'](k,s) and len(G['A'][s])]
for lv in(20,24):
    Gs=[g(p) for p in P.values() if p['level']==lv]; sec=sum(len(G['act']) for G in Gs)/len(Gs)
    print(f'\n{sys.argv[1]} +{lv} ({w}), {sec:.0f} s of trash fight a party (reference {len(gr["act"])}); k/s at the reference\'s damage by count, and the step each term is worth')
    tot=C.Counter()
    for k in ALL:
        o=rows(Gs,k); r=rows([gr],k); F=f[k]
        zr=sum(x[1]==0 for x in r)/len(r); zo=sum(x[1]==0 for x in o)/len(o)
        sh=lambda L:{b:(sum(x[1] for x in v)/sum(x[0] for x in v) if (v:=[x for x in L if x[1] and bn(x[0])==b]) else None) for b in range(4)}
        so,sr=sh(o),sh(r); q=[x for x in o if x[1]]; m0=st.mean(F(x[1]) for x in o); m1=(1-min(zr,zo))*st.mean(F(x[1]) for x in q)
        up=lambda a,n: n*max(1,(sr[bn(a)] or 1)/(so[bn(a)] or 1)); m2=(1-min(zr,zo))*st.mean(F(up(*x)) for x in q)
        lo=[F(up(*x)) for x in q if x[0]<=3]; hi=[F(up(*x)) for x in q if x[0]>3]; pr=sum(x[0]<=3 for x in r if x[1])/sum(1 for x in r if x[1])
        m3=(1-min(zr,zo))*(pr*st.mean(lo)+(1-pr)*st.mean(hi)); m4=st.mean(F(x[1]) for x in r)
        v=[m0,m1-m0,m2-m1,m3-m2,m4-m3,m4]; print(f'  {k:11s} ours {v[0]/1e3:.0f} | (c) nothing struck +{v[1]/1e3:.0f} ({zo:.3f} of s, reference {zr:.3f}) | (b) share in reach +{v[2]/1e3:.0f} | (d) 1-3 alive +{v[3]/1e3:.0f} ({sum(x[0]<=3 for x in o)/len(o):.2f} of s, reference {pr:.2f}) | (a) gather size +{v[4]/1e3:.0f} | reference {v[5]/1e3:.0f}')
        for i,x in enumerate(v): tot[i]+=x
    print('  party       '+' | '.join(f'{a} {tot[i]/1e3:.0f}'+(f' ({tot[i]/(tot[5]-tot[0]):.0%} of the gap)' if 0<i<5 else '') for i,a in enumerate(('ours','(c)','(b)','(d)','(a)','reference'))))
