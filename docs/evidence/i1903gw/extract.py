"""extract.py: every closed capacity decision of party run 1 and both waves of party run 2 as one fight in /tmp/gw/g_<set>.pkl, the fields of ../i1903gp/extract.py and: done [(s, member, creature, entry, amount, killed)],
stand [(s, fighting, near, tank moving)] twice a second, pos {member: [(s, x, y)]}, buffs, start_ms. Seconds from the decision's first creature fighting; 90 s after the outcome are kept."""
import json, pickle, sqlite3, sys, collections
from concurrent.futures import ProcessPoolExecutor
RT="/home/accoleon/wowmidnight-runtime/evidence/"
SETS={"pr1":(RT+"i1903ea/party-run-1.sqlite",50),"w1":(RT+"i1903gw/work/run2.sqlite",5),"w2":(RT+"i1903gw/work/run2.sqlite",6)}
def one(key):
    path,r=SETS[key]; c=sqlite3.connect(f"file:{path}?mode=ro",uri=True); out=[]; P={}; learned={}
    for t,p in c.execute("select t,payload from event where run_id=? and subsystem='Group' and ((feature='pull' and type='capacity') or (feature='run' and type='keystone')) order by id",(r,)):
        p=json.loads(p); g=p.get("group")
        if not g: continue
        x=P.setdefault((key,r,g),dict(start=None,level=None,rows=[]))
        if p.get("result")=="running" and x["start"] is None: x["start"],x["level"]=t,p.get("level")
        if p.get("result")=="incoming": learned[p["key_level"],p["entry"]]=(p["row_tank_dps"],p["row_other_dps"],p.get("row_other_spike"),p.get("row_spike_fights"))
        if p.get("result")=="decide": p["_rows"]={e:v for (k,e),v in learned.items() if k==p["key_level"]}
        x["rows"].append((t,p))
    name={n:g for g,n in c.execute("select guid,name from bot")}
    for k,v in P.items():
        if not v["start"]: continue
        dec={}; learn=[(t,p) for t,p in v["rows"] if p.get("result")=="learn"]
        for t,p in v["rows"]:
            if p.get("result")=="decide": dec[p["seq"]]=(t,p)
            if p.get("result")!="outcome" or p["seq"] not in dec: continue
            t0=t-int(p["fight_s"]*1000); td,d=dec[p["seq"]]; role={m.split(":")[0]:m.split(":")[1] for m in d["members"].split()}
            f=dict(key=k,level=v["level"],tkey=(t0-v["start"])/1000,d=d,o=p,rows=d["_rows"],role=role,taken=[],heals=[],deaths=[],life={},done=[],stand=[],t0=t0,
                learn=[((tt-t0)/1000,q) for tt,q in learn if t-200<=tt<=t+90000][:1],before=[q for tt,q in learn if tt<td][-1:],casts=[])
            def seen(u,s,e,amount=0,dead=False):
                a=f["life"].setdefault(u,[s,s,e,0,False]); a[0]=min(a[0],s); a[1]=max(a[1],s); a[3]+=amount; a[4]|=dead
            for n in role:
                g=name.get(n)
                if g is None: continue
                for tt,su,ty,fe,x_,y_,pl in c.execute("select t,subsystem,type,feature,x,y,payload from event where guid=? and t between ? and ? and ((subsystem='Combat' and ((feature in('damage','heal') and type in('taken','done')) or (feature='cooldown' and type='cast'))) or (feature='pull' and type='stand_pack'))",(g,t0-3000,t+1500)):
                    s=(tt-t0)/1000; q=json.loads(pl)
                    if ty=="stand_pack": f["stand"].append((s,q["fighting"],q["near"],q["tank_moving"],q.get("units","")))
                    elif ty=="cast": f["casts"].append((s,n,q))
                    elif fe=="heal":
                        if q["target"] in role and q["effective"]: f["heals"].append((s,n,q["target"],q["effective"]))
                    elif ty=="taken":
                        u=q.get("source_guid") or ""
                        f["taken"].append((s,n,u,q["source_entry"],q["spell"],q["health_removed"]+q.get("overkill",0),q.get("absorbed",0),q["hp"],q["max_hp"],bool(q.get("killed")),q["damage"]))
                        if q.get("killed"): f["deaths"].append((s,n))
                        if u.startswith(("Creature","Vehicle")): seen(u,s,q["source_entry"])
                    elif (q.get("target_guid") or "").startswith(("Creature","Vehicle")):
                        u=q["target_guid"]; seen(u,s,q["target_entry"],q.get("amount",0),bool(q.get("killed"))); f["done"].append((s,n,u,q["target_entry"],q.get("amount",0),bool(q.get("killed")),q["spell"],x_,y_))
            for z in("taken","heals","deaths","done","stand"): f[z].sort(key=lambda e:e[0])
            out.append(f)
    pickle.dump(out,open(f"/tmp/gw/g_{key}.pkl","wb")); return key,len(out),collections.Counter(f["level"] for f in out)
if __name__=="__main__":
    with ProcessPoolExecutor(3) as ex:
        for x in ex.map(one,SETS): print(*x,flush=True)
