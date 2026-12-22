"""tg.py PKL: single-target casts/hits at the target by entry, 0..31 while the Spirit lives, by member and 5-s bins of the Spirit share; from casts"""
from common import *
R=pickle.load(open('ref.pkl','rb')); O=pickle.load(open(sys.argv[1],'rb'))
ST={'Arms':{163201,281000,12294,7384,1464,1269383},'Feral':{22568,5221,441585,1822},'Outlaw':{315341,2098,193315,185763,441776},'tank':{100780,205523,100784,121253}}
from names import N
def go(P):
    D={m:C.Counter() for m in ST}; B={m:C.defaultdict(lambda:[0,0]) for m in ST}
    k=next((x[6] for x in sorted(P['hits'],key=lambda x:x[0]) if x[5]==SPIRIT and x[0]>-15),None)
    dead=next((x[0] for x in P['hits'] if x[6]==k and x[7]),99)
    for t,m,s,te,*_ in P['casts']:
        if m in ST and s in ST[m] and 0<=t<min(31,dead):
            D[m][te]+=1; b=B[m][int(t//5)]; b[1]+=1; b[0]+=te==SPIRIT
    return D,B
r=go(R); o=[go(P) for P in O.values()]
import subprocess
nm={SPIRIT:'Spirit',EFFIGY:'Effigy',STRIKER:'Striker',GATHERER:'Gatherer',TENDER:'Tender',MATRIARCH:'Matriarch',YEARLING:'Yearling'}
for m in ST:
    a=r[0][m]; b=C.Counter()
    for d,_ in o: b.update(d[m])
    f=lambda c:' '.join(f"{nm.get(k,k)} {100*v/sum(c.values()):.0f}%" for k,v in c.most_common(7))
    print(m,'ref',sum(a.values()),f(a),'| ours',round(sum(b.values())/len(o),1),f(b))
    print('    Spirit share by 5 s: ref',[f"{r[1][m][i][0]}/{r[1][m][i][1]}" for i in range(7)],'ours',[round(100*sum(x[1][m][i][0] for x in o)/max(1,sum(x[1][m][i][1] for x in o))) for i in range(7)])
    print('    per party Spirit share',[f"{n}:{100*d[m][SPIRIT]//max(1,sum(d[m].values()))}" for n,(d,_) in zip(O,o)])
