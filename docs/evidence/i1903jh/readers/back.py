"""back.py RUN..: stays of the way lane in which a member walks back to a place it was led from (a way_round leg within 4 yd of an earlier leg of the stay, or of its start): seconds from the first such leg to the release"""
from common import *
for run in sys.argv[1:]:
    n=0; sec=0; L=[]
    for (R,s),P in load(run).items():
        ro=roles(P); st={}
        for t,g,k,p,x,y in P['ev']:
            if k=='owner.claim' and '"way"' in p: st[g]=[[at(P,g,t)[:2]],None]
            elif k=='steer.leg' and g in st and '"way_round"' in p:
                d=json.loads(p); q=(d['dst_x'],d['dst_y'])
                if st[g][1] is None and any(d2(q,o)<4 for o in st[g][0][:-1]): st[g][1]=t
                st[g][0].append(q)
            elif k=='owner.release' and '"way"' in p and g in st:
                if st[g][1]: n+=1; sec+=(t-st[g][1])/1000; L.append((s,ro[g],round((st[g][1]-P['T0'])/1000),round((t-st[g][1])/1000)))
                del st[g]
    print(run,'stays that lead back',n,'seconds',round(sec),sorted(L,key=lambda z:-z[3])[:8])
