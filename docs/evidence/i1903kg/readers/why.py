"""why.py [PKL]: seconds of 0..31 (Spirit alive) each member's target is not the Spirit, by the reason of the pick"""
from common import *
import re
O=pickle.load(open(sys.argv[1] if len(sys.argv)>1 else 'gh.pkl','rb')); W=C.defaultdict(C.Counter); T=C.Counter()
nm={SPIRIT:'Spirit',EFFIGY:'Effigy'}
def norm(r):
    r=re.sub(r"order \d+","order",r or ''); r=re.sub(r"'[^']*'","X",r); return re.sub(r"; tank threat.*","",r)[:95]
for n,P in O.items():
    k=next((x[6] for x in sorted(P['hits'],key=lambda x:x[0]) if x[5]==SPIRIT and x[0]>-15),None)
    dead=min(31,next((x[0] for x in P['hits'] if x[6]==k and x[7]),99))
    for m in ('tank','Arms','Outlaw','Feral'):
        E=sorted(((t,d) for t,mm,kk,d in P['other'] if mm==m and kk=='target.assist' and d.get('what')in('attack','drop')), key=lambda x:x[0])
        cur=('none','no target'); last=0
        for t,d in E+[(dead,None)]:
            a,b=max(0,last),min(dead,t)
            if b>a: W[m][cur]+=b-a; T[m]+=b-a
            if d is None: break
            cur=(nm.get(d.get('entry'),'other'),norm(d.get('reason'))) if d['what']=='attack' else ('none',norm(d.get('reason')))
            last=t
for m in W:
    print(m,'seconds a party',round(T[m]/len(O),1))
    for k,v in W[m].most_common(11): print('   ',round(v/len(O),2),k)
