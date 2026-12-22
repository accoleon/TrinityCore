"""second.py: what the 25 percent rule takes of route pulls 10-12 at the decisions of parties vd ve vf (run 5) and vd ve (run 4), and the +24 first gather with the creature the Berry Bush calls"""
from lib import *
N=NOW();B=BEFORE()
P10=[YEARLING,YEARLING,GATHERER,TENDER,MATRIARCH];P11a=[YEARLING]*4+[MATRIARCH];P11b=[SPIRIT,TENDER,GATHERER];P12=[GATHERER]*2+[TENDER]*2
def tg(k,packs,arr_):
    return [(HP[e]*k,e,a) for p,a in zip(packs,arr_) for e in p]
for f in F:
    d=f['d']
    if f['tkey']>420 or not d['route_pulls'].startswith('10.0') : continue
    k=mult(f['level'])/mult(24);o=[]
    for n in (1,2,3,4):
        ps=[P10,P11a,P11b,P12][:n];a=[0,9,13,16][:n];dr=[8,13,17,20][n-1]
        g=tg(k,ps,a);r=ask(N,f,targets=g,draw=dr);b=ask(B,f,targets=g,draw=dr)
        o.append('%d: chance %.0f%% kill %.0f%s'%(len(g),100*chance(N,f,targets=g,draw=dr),r[0] or -1,' (old: %s)'%('takes' if b[1] is None else 'dies %.0f'%b[1])))
    print(f['set'],'+%d party %s took %d at %.0f s ->'%(f['level'],f['key'][2][-2:],d['chosen'],f['tkey']),'; '.join(o))
print('Berry Bush at +24: first gather of 7 (route pulls 1 2 3 8.1), called Striker 245752 joining at the stand')
for f in F:
    d=f['d']
    if f['level']!=24 or not d['route_pulls'].startswith('1.0'): continue
    base=[(HP[e],e,a) for e,a in [(GATHERER,0),(GATHERER,0),(GATHERER,3),(GATHERER,3),(GATHERER,6),(STRIKER,6)]]+[(HP[YEARLING],YEARLING,6)]*0
    base+= [(HP[STRIKER],STRIKER,6)]
    dr=13
    for nm,g in(('7',base),('7+called',base+[(HP[245752],245752,dr)]),('10',base+[(HP[MATRIARCH],MATRIARCH,4)]+[(HP[YEARLING],YEARLING,4)]*2),('10+called',base+[(HP[MATRIARCH],MATRIARCH,4)]+[(HP[YEARLING],YEARLING,4)]*2+[(HP[245752],245752,dr)])):
        b=ask(B,f,targets=g,draw=dr); print(f['set'],f['key'][2][-2:],nm,'chance %.0f%%'%(100*chance(N,f,targets=g,draw=dr)),'old',('takes' if b[1] is None else 'dies %.0f'%b[1]),end='; ')
    print()
