"""mwfit.py: strikes on Territorial Matriarchs in both logs by the stacks they carry, and the rule's fit when a stack adds half their damage to their cost"""
from fit import *
import fit
M=pickle.load(open('mw.pkl','rb'))
def stk(k,g,t):
    v=[x for x in M[k].get(g,()) if x[1]!='refreshbuff' and x[0]<=t]; return v[-1][2] if v else 0
old=fit.cost; cur=[None,0,0.]
def worth2(al,p):
    w=fit.worth0(al,p); k,t,b=cur
    add={h:b*stk(k,h,t)*(SEED[241808][0]*.3/1.2e6) for h,v in al.items() if v[0]==241808}
    for h,a in add.items(): w[h]+=p['focus']*a
    for h in w: w[h]+=sum(add.values())
    return w
fit.worth0=fit.worth; fit.worth=worth2
def score2(k,p,b,only=False):
    n=o=0;held=None;last=-99;sel=C.Counter()
    for (_,q,sp,t,g,al) in A[k]:
        if t-last>10: held=None
        cur[:]=[k,t,b]; held=pick(al,held,p); last=t
        s=max([stk(k,h,t) for h,v in al.items() if v[0]==241808],default=-1)
        if q=='Blood' or (only and s<1): continue
        n+=1;o+=g==held; sel[al[held][0]==241808,al[g][0]==241808]+=1
    return round(o/max(1,n),3),n,dict(sel)
if __name__=='__main__':
    for k in('26968381','22980036'):
        c=C.defaultdict(lambda:[0,0.,0])
        for (_,q,sp,t,g,al) in A[k]:
            for h,v in al.items():
                if v[0]==241808:
                    s=min(stk(k,h,t),4); c['tank' if q=='Blood' else 'dealers',s][0]+=1; c['tank' if q=='Blood' else 'dealers',s][1]+=1/len(al); c['tank' if q=='Blood' else 'dealers',s][2]+=g==h
        print(k,'strikes on a Matriarch / even share, by its stacks',{x:(round(v[2]/v[1],2),v[2],'of',v[0]) for x,v in sorted(c.items())})
    base={**P0,'summ':2,'hold':1.2}
    for b in(0,.5,1.,2.): print('a stack adds',b,'of its damage:',[score2(k,base,b)[:2] for k in('26968381','22980036')],'with a stacked one alive',[score2(k,base,b,True) for k in('26968381','22980036')])
