"""parts.py ARCHIVE: the snow field of each key in parts, seconds: draw (first blow to the last creature of the gather struck), burn (to the last blow before the passage begins),
storm (of the time after it, a shelter was held or sought), passage (the Shroud's walk), rest (other walks and waits) up to the Frigid Maulers' first blow; whether the storm came
between the last blow and the passage; damage a second over draw and burn; and the ridge: Maulers to the last pack creature struck, party damage a second to Sentinel of Winter's pull."""
from common import *
import statistics as S
GATHER = {12195031, 12195032, 12195033, 12195034, 12195035, 12195041, 12195047, 12195048, 12195049, 12195050, 12195051, 12195052, 12195056, 12195057, 12195058, 12195059, 12195060, 12195061, 12195065, 12195091, 12195092}
RIDGE = {12195071, 12195072, 12195077, 12195078, 12195084, 12195085, 12195086, 12195087}
out = {}
for k, (label, run, inst, start, end) in KEYS.items():
    first = {}
    for t, g, p in rows(k, "pull", "engaged"):
        if p.get("spawn_id"): first.setdefault(p["spawn_id"], sec(k, t))
    a = first.get(12195031); m = min((first[s] for s in (12195071, 12195072) if s in first), default=None)
    if a is None or m is None: continue
    take = [sec(k, t) for t, g, p in rows(k, "passage", "step") if p.get("step") == "take" and a < sec(k, t) < m]
    done = [sec(k, t) for t, g, p in rows(k, "passage", "result") if a < sec(k, t) < m]
    if not take or not done: print(label, "no passage"); continue
    drawn = max(v for s, v in first.items() if s in GATHER)
    last = max([x for x in (sec(k, t) for t in blows(k)) if a <= x <= take[-1]] or [a])
    storm, since = 0.0, None
    tank = guids(k, 250)[0]
    for t, g, p in rows(k, "shelter", "phase", guid=tank):
        x = sec(k, t)
        if p.get("result") == "seek" and since is None: since = x
        elif p.get("result") == "calm" and since is not None:
            storm += max(0.0, min(x, m) - max(since, last)); since = None
    g = ",".join(map(str, guids(k)))
    def dps(lo, hi):
        d, = c.execute(f"select sum(amount) from damage_done where run_id=? and t between ? and ? and guid in ({g}) and flags&4=0", (run, start + int(lo * 1000), start + int(hi * 1000))).fetchone()
        return (d or 0) / 1e6 / max(hi - lo, 1)
    z = next((sec(k, t) for t, in c.execute("select opened_ms from encounter where run_id=? and instance_id=? and encounter_id=3208 order by 1", (run, inst)) if sec(k, t) > m), None)
    ridge = [v for s, v in first.items() if s in RIDGE and v >= m]
    pas = done[-1] - take[-1]
    v = (drawn - a, last - drawn, storm, pas, m - last - storm - pas, m - a, dps(a, last), max(ridge) - m, (z - m) if z else float("nan"), dps(m, z) if z else float("nan"))
    print(f"{label} {ROUTE[k]:12} draw {v[0]:3.0f} burn {v[1]:3.0f} storm {v[2]:3.0f} passage {v[3]:3.0f} rest {v[4]:3.0f} = {v[5]:3.0f} | {v[6]:.2f} M/s | ridge last struck +{v[7]:.0f}, {v[8]:.0f} s, {v[9]:.2f} M/s")
    out.setdefault(ROUTE[k], []).append(v)
for r, v in out.items():
    print(f"median {r} ({len(v)}): " + " ".join(f"{n} {S.median([x[i] for x in v if x[i] == x[i]]):.1f}" for i, n in enumerate(("draw", "burn", "storm", "passage", "rest", "snow field", "M/s", "ridge last struck", "ridge", "ridge M/s"))))
