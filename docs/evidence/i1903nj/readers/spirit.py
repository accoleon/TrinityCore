"""spirit.py DIR..: Spirit of Hunger 245855 per spawn life: first hit to death; creatures fighting beside it (mean); the health taken per second by the party while it lives, its share, the time before its first 5 % and Starvation Effigies alive meanwhile."""
import sys,os,pickle,statistics as st
from collections import defaultdict
for D in sys.argv[1:]:
    allr=defaultdict(list)
    for fn in sorted(os.listdir(D)):
        P=pickle.load(open(D+"/"+fn,"rb")); by=defaultdict(list); nm={}
        for s,g,f,y,d,x,z in P["ev"]:
            if f=="damage" and y=="done" and d.get("target_entry"): by[d.get("target_guid")].append((s,d.get("amount") or 0,d.get("killed"),d["target_entry"],P["mem"].get(g,"?")))
        life={k:(min(h[0] for h in v),max(h[0] for h in v),sum(h[1] for h in v),v[0][3],any(h[2] for h in v)) for k,v in by.items()}
        for k,(a,b,t,e,kd) in life.items():
            if e!=245855 or not kd or b-a<2: continue
            al=[(h[0],h[1],h[3]) for v in by.values() for h in v if a<=h[0]<=b]; tot=sum(x[1] for x in al); own=t/tot
            others=[(max(a,q[0]),min(b,q[1])) for kk,q in life.items() if kk!=k and q[0]<b and q[1]>a]; dens=sum(y-x for x,y in others)/(b-a)
            ef=sum(x[1] for x in al if x[2] not in(245855,))
            eff=sum(x[1] for x in al if x[2]==EFF)/tot if (EFF:=next((q[3] for q in life.values() if q[3] in (246100,)),0)) else 0
            last=sorted(q[1] for q in others); solo=b-(max([q[1] for kk,q in life.items() if kk!=k and q[0]<b and q[1]>a and q[1]<b] or [a]))
            half=0;acc=0
            for h in sorted(by[k]):
                acc+=h[1]
                if acc>=t/2: half=h[0]-a; break
            allr[P["lv"]].append((b-a,dens,tot/(b-a)/1e6,own,half/(b-a),solo,P["s"],round(a),t/1e6))
    for lv,r in allr.items():
        m=lambda i:st.median(x[i] for x in r)
        print(D,"+%d"%lv,"n",len(r),"life %.1f | creatures beside %.1f | party damage %.2f M/s | its share %.2f | half its health by %.2f of its life | alone at the end %.1f s | health %.1f M"%tuple(m(i) for i in (0,1,2,3,4,5,8)))
        lo=[x for x in r if x[1]<5]; hi=[x for x in r if x[1]>=5]
        for n,q in(("fewer than 5 beside",lo),("5 or more",hi)):
            if q: print("   ",n,len(q),"life %.1f share %.2f dmg %.2f"%tuple(st.median(x[i] for x in q) for i in(0,3,2)))
