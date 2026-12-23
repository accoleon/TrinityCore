"""standproj.py: the tree's projection of the three +24 fights the new rule holds, with the damage the moved stand cost (34M, spread over the creatures by health) and without"""
import sys; sys.path.insert(0,'/tmp/i1903rr/pl')
from cmp import *
import pickle
L=lib(None,'rr'); L.removers.argtypes=[ctypes.c_int,D]; L.removers(1,15.); r_=L['raise']; r_.argtypes=[ctypes.c_int,D,D]
for i in range(5): r_(i,0.,0.)
def decide(k,t): return [d for x,d in F['DEC']['rg'+k] if x<=t+.5 and d.get('d1')][-1]
for k,t,new in(('bb',59.1,(241813,241813,241814)),('bb',1419.8,(241872,241876,241911)),('bc',1381.3,(241872,241876,241911))):
    lv=24; key='rg'+k; ser,ent,dead=F['DM'][key]; d=decide(k,t); tg=[]
    for g,v in ser.items():
        if ent.get(g) not in SEED: continue
        if v[0][0]<t-.2 and v[-1][0]>t:
            dealt=sum(a for x,a in v if x<=t); tg.append(T(lv,ent[g],0,1,max(hp(ent[g],lv)-dealt,hp(ent[g],lv)*.02),0))
    n=len(tg); tg+=[T(lv,e,0,0,None,1) for e in new]
    out=[]
    for lost in(0.,34e6):
        tot=sum(x[0] for x in tg); q=[[x[0]*(1+lost/tot)]+x[1:] for x in tg]; out.append(project(L,key,d,q,6.,pools=None))
    print('%s %.0f s: %d living + %d, projected chance %.3f where the fight stays, %.3f with the loss of the moved stand; kill %.0f and %.0f s'%(key,t,n,len(new),out[0]['x'],out[1]['x'],out[0]['kill'],out[1]['kill']))
