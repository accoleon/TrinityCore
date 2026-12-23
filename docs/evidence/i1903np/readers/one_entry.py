"""one_entry.py ENTRY: each creature of ENTRY in our keys and the logs: seconds from its first hit to its death, damage taken, and by 10 s its damage a second and that of the median creature struck then beside it,
with their number."""
import pickle, glob, collections as C, statistics as S, sys
W='/home/accoleon/wowmidnight-runtime/evidence/i1903np/w'; ENT=int(sys.argv[1])
for fn in sorted(glob.glob(W+'/ours_*.pkl'))+sorted(glob.glob(W+'/log_*.pkl')):
    D=pickle.load(open(fn,'rb'))['dmg']; L={}; H=C.defaultdict(C.Counter); SP=C.defaultdict(C.Counter)
    for t,sp,ro,s,u,e,a,kd in D:
        x=L.setdefault(u,[t,t,e,0,0]); x[1]=t; x[3]+=a; x[4]|=kd; H[int(t//10)][u]+=a
        if e==ENT: SP[u][sp]+=a
    for u,x in sorted(L.items(),key=lambda z:z[1][0]):
        if x[2]!=ENT or x[3]<2e6: continue
        r=[]
        for q in range(int(x[0]//10),int(x[1]//10)+1):
            o=[a for v,a in H[q].items() if v!=u and L[v][3]>3e6 and L[v][0]<=q*10 and L[v][1]>=q*10+10]; r.append('%d/%s/%d'%(H[q][u]/1e4,round(S.median(o)/1e4) if o else '-',len(o)))
        print(fn.split('/')[-1][:-4],'at %d life %d s dealt %.1fM killed %s'%(x[0],x[1]-x[0],x[3]/1e6,x[4]),'own/median other/others:',' '.join(r[:16]))
