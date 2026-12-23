"""trashfit.py: the party's curve taught by trash alone (every second with creatures alive after the stand, no wipe), beside the recorded fit, which boss seconds teach too; projected chance and kill of the recorded gathers with either"""
from plib import *
from gap import S,tot,deadset,wipes
from hold import al
import numpy as np, statistics as st
from split import marks
L=lib(); H=lambda x:-math.log1p(-min(x,.9999)); FT=pickle.load(open('fits.pkl','rb'))
SP=('Blood','Holy','Arms','Elemental','Subtlety')
def curve(k,trash):
    s=S[k]; D=deadset(s); W=[False]*(s.n+1)
    for a,b in wipes(s,D):
        for i in range(a,b): W[i]=True
    walk=marks(k)[0] if k[:2]=='rg' else [False]*4000; d=C.Counter(); n=C.Counter()
    for i in range(s.n):
        a=al[k][i]
        if not a or W[i] or walk[i] or (s.inboss[i] if trash else not s.inboss[i]): continue
        d[a]+=sum(s.dmg[q].get(i,0) for q in SP); n[a]+=1
    return d,n
def fit(d,n,seed,cap=120):
    X=[(1,2.0,30),(8,2.0*8**.45,30)]+[(a,d[a]/n[a]/seed,min(cap,n[a])) for a in n if d[a]>0]
    w=np.array([x[2] for x in X]); x=np.log([x[0] for x in X]); y=np.log([x[1] for x in X]); a,b=np.polyfit(x,y,1,w=np.sqrt(w)); return math.exp(b),a
if __name__=='__main__':
    out={}
    for lv in('a','b'):
        d=C.Counter(); n=C.Counter(); db=C.Counter(); nb=C.Counter()
        ks=[k for k in sorted(S) if k[:2]=='rg' and k[2]==lv]
        for k in ks:
            seed=FT[k][2]; x,y=curve(k,True); m,a=fit(x,y,seed); out[k]=(m,a); d+=x; n+=y; x,y=curve(k,False); db+=x; nb+=y
            r=FT[k][0][-1]; print(k,'recorded %.2f n^%.2f'%(r[1],r[2]),'trash %.2f n^%.2f'%(m,a))
        print('  trash rate over the seed',{q:round(d[q]/n[q]/517e3,2) for q in sorted(n)}); print('  boss rate over the seed',{q:round(db[q]/nb[q]/517e3,2) for q in sorted(nb) if nb[q]>20}, {q:nb[q]//4 for q in sorted(nb) if nb[q]>20})
    pickle.dump(out,open('trashfit.pkl','wb'))
    from whole import ents
    for lv in(20,24):
        A=[]
        for k in sorted(F['DEC']):
            if k not in out or F['LV'][k]!=lv: continue
            for t,d in F['DEC'][k]:
                if d['beside'] or not d['route_pulls'] : continue
                nums=sorted({int(u.split('.')[0]) for u in d['route_pulls'].split(',')}); es=[ents(x) for x in nums]
                if not all(es): continue
                ts=[T(lv,e,pack=i+1) for i,p in enumerate(es) for e in p]; seed=d['d1']/d['damage_mult']
                a=project(L,k,d,ts,d['proj_draw_s'],lust=d['lust']); e=dict(d); e['d1']=seed*out[k][0]; e['aoe_exp']=out[k][1]; b=project(L,k,e,ts,d['proj_draw_s'],lust=d['lust'])
                A.append((k,round(t),d['route_pulls'],len(ts),a['x'],b['x'],a['kill'],b['kill']))
        print('+%d'%lv,len(A),'chance summed %.2f -> %.2f'%(sum(H(x[4]) for x in A),sum(H(x[5]) for x in A)),'kill %.0f -> %.0f'%(sum(x[6] for x in A),sum(x[7] for x in A)))
        for x in A:
            if x[3]>5 or abs(x[5]-x[4])>.03: print('  ',*x[:4],'%.2f -> %.2f  %.0f -> %.0f s'%x[4:])
