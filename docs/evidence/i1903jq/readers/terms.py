"""terms.py RUN [end|all|after] - the struck count split, ours beside the reference: gather size, share in reach, out of reach, tail"""
import sys; from lib import *
R=load('ref')['ref']; w=sys.argv[2] if len(sys.argv)>2 else 'end'
def cut(P):
    if w=='end': return grid(P,P['end'])
    G=grid(P)
    if w=='after': G['act']=[s for s in G['act'] if s>P['end']]
    return G
gr=cut(R); f={k:price(gr,k) for k in ALL}
def show(name,Gs):
    T=sum(len(G['act']) for G in Gs); a=[len(G['A'][s]) for G in Gs for s in G['act']]
    print(f'\n{name}: {T/len(Gs):.0f} s of trash fight a party; alive mean {st.mean(a):.1f}; share of s with alive 1-3 {sum(x<=3 for x in a)/T:.2f}, 4-7 {sum(4<=x<=7 for x in a)/T:.2f}, 8-12 {sum(8<=x<=12 for x in a)/T:.2f}, 13+ {sum(x>12 for x in a)/T:.2f}')
    for k in ALL:
        n=C.Counter(); L=[(len(G['A'][s]),len(G['S'][k][s]),max(len(G['S'][o][s]) for o in ALL),len(G['U'][s])) for G in Gs for s in G['act'] if not G['dead'](k,s)]
        z=[x for x in L if x[1]==0]; q=[x for x in L if x[1]]
        print(f'  {k:11s} struck {st.mean(x[1] for x in L):.2f} | 0 struck {len(z)/len(L):.3f} of s | when striking: struck {st.mean(x[1] for x in q):.2f} of {st.mean(x[0] for x in q):.2f} alive, share {sum(x[1] for x in q)/sum(x[0] for x in q):.2f}; by alive 1-3 {sh(q,1,3)} 4-7 {sh(q,4,7)} 8-12 {sh(q,8,12)} 13+ {sh(q,13,99)} | dps index {st.mean(f[k](x[1]) for x in L)/1e3:.0f}k')
def sh(q,a,b):
    v=[x for x in q if a<=x[0]<=b]
    return f'{sum(x[1] for x in v)/sum(x[0] for x in v):.2f}' if v else '-'
show('reference +24',[gr])
P=load(sys.argv[1])
for lv in(20,24): show(f'{sys.argv[1]} +{lv}',[cut(p) for p in P.values() if p['level']==lv])
