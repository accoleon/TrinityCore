"""unfired.py: for each finished Tender cast whose order was given and not carried out in time (causes.py), what its last kicker met, by the first
four letters of its name (Viad Brewmaster, Tret Arms, Tufl Feral, Saed Outlaw, Kuko Restoration). table.py first."""
import sys,json; sys.path[:0]=['.','../i1903eu']
from causes import *
import pack_lib as L
from casts import SETS
fin=[o for o in O if o["how"]=="completed" and o["spell"] in SP and cause(o)=="ordered, not carried out in time"]
cat=collections.Counter(); show=collections.defaultdict(list); dbs={}
K={"Viad":116705,"Tret":6552,"Tufl":93985,"Saed":1766,"Kuko":57994}
for o in fin:
    db=dbs.setdefault(o["set"],L.mpc.Ours(str(L.RT/"evidence"/SETS[o["set"]][0])).con); names={n:g for g,n in db.execute("select guid,name from bot")}
    x=[x for x in o["orders"] if x[2] in("refused","expired","missed")][-1]; b=x[1]; v=o["m"][b]; t=o["t"]
    ev=[(tt-t,f,ty,json.loads(p)) for tt,f,ty,p in db.execute("select t,feature,type,payload from event where guid=? and t between ? and ? and run_id=? order by t",(names[b],t-1500,t+o["ms"]+200,o["run"]))]
    rf=[e for e in ev if e[2]=="cast_refused" and str(e[3].get("spell","")).split()[0]==str(K[b[:4]])]
    step=[e for e in ev if e[2]=="kick_step_in"]
    d=min(v["yd"] or 99,v["yd2"] or 99)
    if rf: c="refused by the core: "+rf[-1][3]["result"]
    elif v["cd"]>0.5 : c=f"interrupt on cooldown at the start"
    elif x[3]=="range": c="left its reach (range)"
    elif step: c="step-in did not arrive"
    elif d>REACH[b[:4]]-1.5: c="at the edge of its reach, no step-in"
    else: c="in reach, no attempt"
    cat[c,b[:4]]+=1; show[c].append((o,b,ev))
t=collections.Counter()
for (c,b),n in cat.items(): t[c]+=n
for c,n in t.most_common(): print(n,c,{b:m for (cc,b),m in cat.items() if cc==c})
