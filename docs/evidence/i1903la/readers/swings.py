"""swings.py LOGDIR OURS.pkl DB RUN: why the Avatar of Determination 241869 and the Terra Rumbler 241911 swing less often here: the gap between swings while they swing, the
share of the fight in gaps over 4.5 s (longer than a cast), what our archive shows in those gaps (tank dead; the creature's victim out of reach as it began a cast), and
Rumbling Ward: units, seconds a unit is fought, casts a unit-minute over the time the unit is alive and hit or hitting."""
import sys,glob,pickle,json,sqlite3,collections as C,statistics as S
from common import log
L=[log(p) for p in sorted(glob.glob(sys.argv[1]+"/[BG]*.pkl"))]; O=pickle.load(open(sys.argv[2],"rb"))
def one(RR,e):
    gaps=[];long=0;al=0;dead=0;tail=0;life=[]
    for r in RR:
        T=[g for g,x in r["roles"].items() if x=="tank"]; dt=[t for t,g in r["deaths"] if g in T]
        for k,u in r["units"].items():
            if k[0]!=e: continue
            s=sorted(x[0] for x in r["hits"] if x[1]==k and x[2]==1); a,b=u[1],u[3] or u[2]; al+=b-a; life.append(b-a)
            p=[a]+s+[b]
            for x,y in zip(p,p[1:]):
                if y-x>4.5:
                    long+=y-x
                    if any(x-3<=t<=y for t in dt): dead+=y-x
                elif x!=a and y!=b: gaps.append(y-x)
    return "units %d, fought s median %.0f, gap while swinging %.2f, time in gaps over 4.5 s %.0f %% (with the tank's death in it %.0f %%)"%(len(life),S.median(life),S.median(gaps),100*long/al,100*dead/al)
for e in (241869,241911): print(e,"logs:",one(L,e)); print(e,"ours:",one(O,e))
c=sqlite3.connect(f"file:{sys.argv[3]}?mode=ro",uri=True); d=C.defaultdict(list)
for (p,) in c.execute("select payload from event where run_id=? and feature='timeline' and type='enemy_cast_begin'",(int(sys.argv[4]),)):
    p=json.loads(p)
    if p["caster_entry"]==241869 and p.get("victim_yd") is not None: d[p["spell"]].append(p["victim_yd"])
print("our Avatar's victim as it begins a cast, yd (25 50 75 90 %):",{s:[round(sorted(v)[int(q*(len(v)-1))],1) for q in(.25,.5,.75,.9)] for s,v in d.items()})
for n,RR in(("logs",L),("ours",O)):
    f=[];per=[]
    for r in RR:
        for k,u in r["units"].items():
            if k[0]!=241911: continue
            h=sorted(x[0] for x in r["hits"] if x[1]==k and x[2]==1296519); g=[]
            for t in h:
                if not g or t-g[-1][1]>3.5: g.append([t,t])
                else: g[-1][1]=t
            if g: f.append(g[0][0]-u[1])
            per.append((len(g),(u[3] or u[2])-u[1]))
    print("Rumbling Ward",n,"first pulse s after contact %.1f, units with no ward %d of %d, wards a unit-minute %.2f, among units fought over 20 s %.2f"%(S.median(f),sum(not a for a,_ in per),len(per),60*sum(a for a,_ in per)/sum(b for _,b in per),60*sum(a for a,b in per if b>20)/sum(b for a,b in per if b>20)))
for n,RR in(("+24",[r for r in O if r["level"]==24]),("+20",[r for r in O if r["level"]==20])):
    print("our tank deaths",n,sum(1 for r in RR for t,g in r["deaths"] if r["roles"].get(g)=="tank"))
print("\nwithout the idle stretches (no hit, tick or cast of the creature for over 15 s: a wipe, a run-back, a walk):")
for e,s,w in((241869,1,"swings"),(241911,1,"swings"),(241911,1296519,"Rumbling Ward hits")):
    for n,RR in(("logs",L),("ours",O)):
        v=[]
        for r in RR:
            al=cnt=0
            for k,u in r["units"].items():
                if k[0]!=e: continue
                ev=sorted([u[1],u[3] or u[2]]+[x[0] for x in r["hits"] if x[1]==k]+[x[0] for x in r["begins"]+r["casts"] if x[1]==k]); al+=sum(b-a for a,b in zip(ev,ev[1:]) if b-a<=15); cnt+=sum(x[1]==k and x[2]==s for x in r["hits"])
            if al>60: v.append(60*cnt/al)
        print(e,w,n,"a unit-minute: median %.1f (%.1f-%.1f)"%(S.median(v),min(v),max(v)))
