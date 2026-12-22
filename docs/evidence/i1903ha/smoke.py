"""smoke.py DB: the forces and capacity rows, the pull chain's regroup and stand rows, the stand lane's rows, escort orders,
the first gather's kills, its outcome and the deaths, in seconds from the keystone's route load."""
import json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
rows = [(t, f, ty, json.loads(p)) for t, f, ty, p in c.execute("select t,feature,type,payload from event order by t,id")]
t0 = next(t for t, f, ty, p in rows if f == "pull" and ty == "route" and p.get("result") == "active")
drop = ("group", "instance_id", "members")
for t, f, ty, p in rows:
    chain = f == "pull" and ((ty == "chain" and p.get("result") in ("regroup", "stand", "stand_in_ground", "collapsed", "collapse_bound"))
                             or (ty == "stand" and p.get("result") != "step_cut")) and t - t0 < 200000
    keep = chain or (f == "pull" and (ty == "carry" or (ty == "route" and p.get("result") == "active"))) or f == "forces" \
        or (f == "pull" and ty == "capacity" and p.get("result") in ("decide", "outcome") and t - t0 < 200000)
    if keep:
        print(round((t - t0) / 1000, 1), f, ty, {k: v for k, v in p.items() if k not in drop and k != "candidates"})
    elif f == "pull" and ty == "kill" and p.get("spawn_id"):
        print(round((t - t0) / 1000, 1), "kill", p["entry"], p["name"], p["spawn_id"])
    elif f == "death" and ty == "died":
        print(round((t - t0) / 1000, 1), "died", p.get("killer_name"))
orders = [p for t, f, ty, p in rows if f == "controller" and ty == "order" and p.get("role") == "escort"]
print("escort order rows", len(orders))
