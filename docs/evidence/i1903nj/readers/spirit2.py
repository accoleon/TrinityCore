"""spirit2.py DIR..: one row per Spirit of Hunger life: key, spawn, first hit, life, seconds until a second member hit it, creatures beside it, party damage, its share, health taken, the damage dealers' primary share on it, the health at 25/50/75 % of its life, off the route or in the pack."""
import sys,os,pickle
from collections import defaultdict,Counter
for D in sys.argv[1:]:
    for fn in sorted(os.listdir(D)):
        P=pickle.load(open(D+"/"+fn,"rb")); by=defaultdict(list); sp={}
        for s,g,f,y,d,x,z in P["ev"]:
            if f=="damage" and y=="done" and d.get("target_entry"): by[d["target_guid"]].append((s,d.get("amount") or 0,d.get("killed"),d["target_entry"],P["mem"].get(g,"?"),d.get("target_hp_pct"),d))
            if f=="pull" and y=="engaged": sp[d.get("guid")]=(d.get("spawn_id"),d.get("in_pack"))
        life={k:(min(h[0] for h in v),max(h[0] for h in v)) for k,v in by.items()}
        for k,v in by.items():
            if v[0][3]!=245855 or not any(h[2] for h in v): continue
            a,b=life[k]; 
            if b-a<2: continue
            v.sort(key=lambda h:h[0]); first=v[0][4]; second=next((h[0]-a for h in v if h[4]!=first),-1); t=sum(h[1] for h in v)
            al=sum(h[1] for w in by.values() for h in w if a<=h[0]<=b)
            beside=sum(min(b,q[1])-max(a,q[0]) for kk,q in life.items() if kk!=k and q[0]<b and q[1]>a)/(b-a)
            g=[0,0,0]
            for h in v:
                for i,c in enumerate((.25,.5,.75)):
                    if h[0]-a<=c*(b-a): g[i]+=h[1]
            gap=max((y[0]-x[0] for x,y in zip(v,v[1:])),default=0)
            w=Counter(); 
            for h in v: w[h[4][:4]]+=h[1]/t
            print(D,P["s"],"+%d"%P["lv"],sp.get(k),"%.0f life %.1f second %.1f gap %.0f beside %.1f dmg %.2f share %.2f health %.1f by quarter %s"%(a,b-a,second,gap,beside,al/(b-a)/1e6,t/al,t/1e6,["%.2f"%(x/t) for x in g]),{x:round(y,2) for x,y in w.most_common(5)})
