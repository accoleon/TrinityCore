"""chain.py DB: the pull chain's rows of the first gather (Group.pull.chain, the pull_chain orders, the gather's outcome, deaths),
in seconds from the chain's tag or first target, to the end of its fight."""
import json, sqlite3, sys
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
rows = [(t, f, ty, json.loads(p)) for t, f, ty, p in c.execute("select t,feature,type,payload from event order by t,id")]
route = next(t for t, f, ty, p in rows if f == "pull" and ty == "route" and p.get("result") == "active")
first = next(t for t, f, ty, p in rows if f == "pull" and ty == "chain" and t >= route)
end = next((t for t, f, ty, p in rows if t > first and f == "pull" and ty == "capacity" and p.get("result") == "outcome"), rows[-1][0])
print(f"first chain row {(first - route) / 1000:.1f} s after the keystone's route load, fight over at {(end - first) / 1000:.1f} s")
drop = {"group", "instance_id", "members", "chain", "result", "party", "order_id", "kind", "target_guid", "attempt", "replaces", "plan",
        "plan_version", "spell_name", "state", "step"}
counts = {}
for t, f, ty, p in rows:
    if not first <= t <= end + 1000:
        continue
    s = f"{(t - first) / 1000:6.1f}"
    rest = " ".join(f"{k}={v}" for k, v in p.items() if k not in drop)
    if f == "pull" and ty == "chain":
        counts[p["result"]] = counts.get(p["result"], 0) + 1
        print(s, "chain", p["result"], rest)
    elif f == "controller" and ty == "order" and p.get("kind") == "pull_chain":
        key = f"order {p['step']} {p['state']}"
        counts[key] = counts.get(key, 0) + 1
        print(s, "order", p["step"], p["state"], rest)
    elif f == "pull" and ty == "capacity" and p.get("result") == "outcome":
        print(s, "outcome", p.get("outcome"), "chosen", p.get("chosen"), "alive", p.get("alive"), "fight_s", p.get("fight_s"), "draw_s", p.get("draw_s"))
    elif f == "death" and ty == "died":
        print(s, "died: killed by", p.get("killer_name"))
print("counts", dict(sorted(counts.items())))
