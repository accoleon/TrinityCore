"""How long healer and ranged members were held in Glacial Tombs on route blood, by how far they stood from the Avatar of Determination as the tombs landed. tomb_hold.py DB..."""
import sys,math,statistics as st;from sides import *
def at(V,t,l):
    c=[x for x in V if abs(x[0]-t)<=l];return min(c,key=lambda x:abs(x[0]-t)) if c else None
for d in sys.argv[1:]:
    A=[]
    for S in keys(d,'blood'):
        T=sorted(x for x in S['taken'] if x[4]==1241464);L=[]
        for x in T:
            if not L or x[0]-2-L[-1][0]>12: L.append((x[0]-2,x[2]))
        for t,u in L:
            a=at(S['pos'].get(u,[]),t+.3,6)
            if not a: continue
            for g,(n,sp,ro) in S['members'].items():
                p=at(S['pos'][g],t+.2,2) if ro=='healer' or str(sp)=='262' else None
                if p: tk=[x[0]-t for x in T if x[1]==g and t<=x[0]<t+14];A.append((math.dist(p[1:3],a[1:3]),max(tk or [0])))
    for n,f in(('within 12 yd',lambda d:d<=12),('12 to 20 yd',lambda d:12<d<=20),('over 20 yd',lambda d:d>20),('all',lambda d:True)):
        v=[h for q,h in A if f(q)]
        if v: print(d,n,len(v),'of',len(A),'| last tick mean %.1f s after the landing, 6 s and more %.0f%%'%(st.mean(v),100*sum(h>=5.9 for h in v)/len(v)))
