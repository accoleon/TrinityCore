"""enemyheal.py DIR..: health creatures got back: per key M by spell, on Spirits of Hunger, the casts (10 s apart per caster) and the kick orders on that spell with their state."""
import sys,os,pickle
from collections import Counter,defaultdict
for D in sys.argv[1:]:
    for fn in sorted(os.listdir(D)):
        P=pickle.load(open(D+"/"+fn,"rb")); g=Counter(); sp=Counter(); cast=[]; last={}
        for s,b,f,y,d,x,z in P["ev"]:
            if f=="timeline" and y=="enemy_heal":
                g[d["spell"]]+=d["gain"]/1e6
                if d["target_entry"]==245855: sp[d["spell"]]+=d["gain"]/1e6
                k=(d["caster_guid"],d["spell"])
                if d["spell"]==1297696 and s-last.get(k,-99)>7: cast.append(round(s))
                last[k]=s
        kk=Counter((d.get("state"),d.get("reason") or "") for s,b,f,y,d,x,z in P["ev"] if f=="controller" and y=="order" and d.get("kind")=="kick" and d.get("spell")==1297696 and d.get("state") in("landed","missed","refused","cancelled"))
        print(D,P["s"],"+%d"%P["lv"],{k:round(v,1) for k,v in g.most_common(4)},"on Spirits",{k:round(v,1) for k,v in sp.items()},"healed at",cast,"kicks",dict(kk))
