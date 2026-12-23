"""mj.py DB RUN OUTDIR: one pickle per party of the wave: every event of its members from the key's start (seconds from it), without the per-tick rows no table reads.
P = dict(s suffix, lv, ins, t0 ms, mem {guid: short name}, enc [(name, open s, end s, result, health left %, id)], ev [(s, guid, feature, type, payload, x, y)])."""
import sys, json, sqlite3, pickle, os, collections as C
MEM = {"Viad": "Brewmaster", "Kuko": "Restoration", "Tufl": "Feral", "Tret": "ArmsOld", "Saed": "Outlaw", "Kedr": "Blood", "Brae": "Holy", "Gelv": "Arms", "Goug": "Elemental", "Teth": "Subtlety"}
TANK = {"Brewmaster", "Blood"}; HEAL = {"Restoration", "Holy"}
role = lambda r: "tank" if r in TANK else "healer" if r in HEAL else "dealer"
SKIP = set()
def parties(c, R):
    n = dict(c.execute("select guid,name from bot")); K = {}
    for t, g, p in c.execute("select t,guid,payload from event where run_id=? and subsystem='Group' and feature='run' and type='keystone' order by t", (R,)):
        d = json.loads(p)
        if d["result"] == "running" and g in n and n[g][:4] in MEM: K.setdefault(n[g][-2:], (t - (d.get("elapsed_ms") or 0), d["level"], d["instance_id"]))
    return {s: (*v, {g: MEM[x[:4]] for g, x in n.items() if x[-2:] == s and x[:4] in MEM}) for s, v in sorted(K.items())}
def main():
    db, R, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]; c = sqlite3.connect(f"file:{db}?mode=ro", uri=True); only = sys.argv[4].split(",") if len(sys.argv) > 4 else None
    free = C.defaultdict(list)
    for t, f, y, p, x, z in c.execute("select t,feature,type,payload,x,y from event where run_id=? and guid is null", (R,)):
        d = json.loads(p); free[d.get("instance_id") or d.get("party")].append((t, f, y, d, x, z))
    for s, (t0, lv, ins, mem) in parties(c, R).items():
        if only and s not in only: continue
        q = ",".join(map(str, mem)); enc = []
        row = c.execute("select json_extract(payload,'$.route_name') from event where run_id=? and subsystem='Group' and feature='pull' and type='route' and json_extract(payload,'$.instance_id')=? and json_extract(payload,'$.difficulty')=8 order by t desc limit 1", (R, ins)).fetchone()
        for i, nm, a, b, res in c.execute("select id,name,opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and opened_ms>=? order by opened_ms", (R, ins, t0)):
            h = c.execute("select max_health,health_end from encounter_target where encounter=? and name=? order by max_health desc", (i, nm)).fetchone()
            enc.append((nm, (a - t0) / 1000, (b - t0) / 1000 if b else None, res, 100 * h[1] / h[0] if h and h[0] else None, i))
        ev = []
        for t, g, f, y, p, x, z in c.execute(f"select t,guid,feature,type,payload,x,y from event where run_id=? and guid in ({q}) and t>=? order by t,id", (R, t0)):
            if (f, y) in SKIP: continue
            ev.append(((t - t0) / 1000, g, f, y, json.loads(p), x, z))
        ev += [((t - t0) / 1000, None, f, y, d, x, z) for t, f, y, d, x, z in free[ins] if t >= t0]; ev.sort(key=lambda e: e[0])
        pickle.dump(dict(s=s, route=row[0] if row and row[0] else "blood", lv=lv, ins=ins, t0=t0, mem=mem, enc=enc, ev=ev), open(f"{out}/{s}.pkl", "wb"), -1)
        print(s, lv, len(ev), C.Counter((e[2], e[3]) for e in ev).most_common(12), flush=True)
def load(d, only=None):
    for f in sorted(os.listdir(d)):
        if len(f) == 6 and f.endswith(".pkl") and (not only or f[:2] in only): yield pickle.load(open(f"{d}/{f}", "rb"))
if __name__ == "__main__": main()
