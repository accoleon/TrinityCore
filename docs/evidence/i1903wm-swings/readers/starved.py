"""starved.py HOST.jsonl COMPILES.jsonl CONTAINER FROM TO: the seconds (Unix) in which CONTAINER's tasks waited for a processor more than half the time, with the runnable threads and the compiles running then."""
import json, sys, bisect
host, comp, name, lo, hi = sys.argv[1], sys.argv[2], sys.argv[3], float(sys.argv[4]), float(sys.argv[5])
rows = []
for l in open(host):
    try: r = json.loads(l)
    except ValueError: continue
    if name in r["c"] and lo - 2 <= r["t"] <= hi: rows.append(r)
C = [json.loads(l) for l in open(comp)]; CT = [c["t"] for c in C]
bad = []; n = 0
for a, b in zip(rows, rows[1:]):
    dt = b["t"] - a["t"]
    if not 0 < dt < 5 or b["t"] < lo: continue
    n += 1
    f = (b["c"][name]["cpu"]["some"] - a["c"][name]["cpu"]["some"]) / 1e6 / dt
    if f > 0.5:
        i = bisect.bisect_left(CT, b["t"]) - 1
        bad.append((int(b["t"]), round(100 * f), b["run"], C[i]["c"] if i >= 0 and b["t"] - CT[i] < 6 else None))
print(f"samples {n} | seconds above 50 %: {len(bad)}")
for t, f, run, c in bad:
    print(t, f"{f} % | runnable {run} | compiles " + ("not sampled" if c is None else ", ".join(f"{k} x{v}" for k, v in sorted(c.items())) or "none"))
seen = {}
for c in C:
    if lo <= c["t"] <= hi:
        for k, v in c["c"].items(): seen[k] = seen.get(k, 0) + 1
print("compiles sampled anywhere in the span (container|program|nice: samples):", seen or "none")
