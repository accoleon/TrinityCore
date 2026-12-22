"""gate.py: seconds in which a group cooldown was ready, the row's projection stood (incoming >= its row) and the pressure gate of i1903hs refused it, by gate: landed / reserve, and what followed: deaths within 10 s. First 760 s, trash only"""
import pickle,sys
from lib import *
src=open('press.py').read(); exec("CD={108280:('HT',120),98008:('SL',174),97462:('RC',180)}"); exec(src[src.index('def at('):src.index("if __name__")])
store=pickle.load(open('press.pkl','rb'))
thr={108280:260,98008:220}
def scan(k,rule):
    M,loss,hp,press,inc,dead,lv,reas=store[k];healer=[g for g in M if M[g]=='Resto'][0];out=[]
    for i in range(0,1520):
        u=i/2
        if any(g==healer and a<=u<a+60 for a,g in dead):continue
        ready=[]
        for sp in thr:
            p=[a for a,_,q,_,_ in press if q==sp and a<u]
            if not p or u-p[-1]>=CD[sp][1]:ready.append(sp)
        if not ready:continue
        last=max([a for a,g,q,_,_ in press if g==healer and a<u] or [-999])
        eff=max([a for a,g,q,_,_ in press if a<u] or [-999])
        l,low,dy,ic=at(store,k,u)
        out.append((u,ready,u-last,u-eff,l,low,dy,ic))
    return out
if __name__=='__main__':
    import collections
    for k in store:
        if k[0]!='r5':continue
        S=scan(k,None);D=store[k][5]
        # seconds in the reserve with one ready and somebody dying or heavy loss
        a=[x for x in S if x[2]<45 and x[6]>=1 and x[6]<2 and x[7]>=220]
        b=[x for x in S if x[2]<45 and x[4]>=300 and x[5]<=60 and x[6]<2]
        c=[x for x in S if x[2]>=45 and x[3]>=10 and not(x[5]<=40 or(x[4]>=150 and x[5]<=80)) and x[7]>=260]
        f=lambda v:' '.join('%.0f[l%.0f low%.0f d%d i%.0f +%.0f]'%(x[0],x[4],x[5],x[6],x[7],x[2]) for i,x in enumerate(v) if i==0 or x[0]-v[i-1][0]>4)
        print(k[1],'+%d'%store[k][6],'| reserve, one member <=40:',f(a),'| reserve, lost>=300 low<=60:',f(b),'| landed refused s:',len(c)/2,'| dead',' '.join('%.0f%s'%(u,store[k][0][g][:2]) for u,g in D))
