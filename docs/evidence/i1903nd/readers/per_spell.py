"""per_spell.py PICKLES REF.json [until s]: the Holy Paladin per spell, the logged +24 run beside our keys: casts a minute in combat, hits, mean of a non-critical-weighted hit, effective and raw healing and damage a second in combat."""
import sys, json, collections as C, statistics as st, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../i1903mj/readers"))
import mj, keys
RF = json.load(open(sys.argv[2])); U = float(sys.argv[3]) if len(sys.argv) > 3 else 1e9
NM = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "names.json"))) if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), "names.json")) else {}
rf = keys.spans([x[0] for x in RF["done"]] + [x[0] for x in RF["taken"] if x[2]]); inn = lambda F, t: any(a <= t <= b for a, b in F)
def tab(F, casts, done, heal, end):
    s = sum(min(b, end) - a for a, b in F if a < end); o = {}
    c = C.Counter(x[1] for x in casts if x[0] <= end and inn(F, x[0])); o["sec"] = s; o["casts"] = {k: v / s * 60 for k, v in c.items()}
    for n, rows in (("d", done), ("h", heal)):
        d = C.defaultdict(lambda: [0, 0, 0])
        for t, sp, v, eff in rows:
            if t <= end: d[sp][0] += 1; d[sp][1] += v; d[sp][2] += eff
        o[n] = {k: (v[0] / s * 60, v[1] / v[0], v[1] / s, v[2] / s) for k, v in d.items()}
    return o
E_ = min(1e9, U)
ref = tab(rf, [(x[0], x[2]) for x in RF["casts"] if x[1] == "Holy"], [(x[0], x[4], x[5], x[5]) for x in RF["done"] if x[1] == "Holy"], [(x[0], x[3], x[4], x[4]) for x in RF["heal"] if x[1] == "Holy"], E_)
ours = []
for P in mj.load(sys.argv[1]):
    if P["s"][0] == "c": continue
    o = keys.build(P); g = next(k for k, v in P["mem"].items() if v == "Holy"); e = min(o["end"], U); ev = [x for x in P["ev"] if x[1] == g]
    ours.append((P["s"], tab(o["fights"], [(x[0], x[4].get("spell")) for x in ev if x[2] == "rotation" and x[3] == "cast_verified"], [(x[0], x[4]["spell"], x[4]["amount"], x[4]["amount"]) for x in ev if x[2] == "damage" and x[3] == "done" and x[4].get("target_entry")],
                 [(x[0], x[4]["spell"], x[4]["amount"], x[4].get("effective") or 0) for x in ev if x[2] == "heal" and x[3] == "done"], e)))
print("seconds in combat", round(ref["sec"]), [(s, round(o["sec"])) for s, o in ours])
m = lambda f: st.median([f(o) for _, o in ours])
print("casts a minute"); K = set(ref["casts"]) | {k for _, o in ours for k in o["casts"]}
for k in sorted(K, key=lambda k: -max(ref["casts"].get(k, 0), m(lambda o: o["casts"].get(k, 0)))): print(f"{k:8} {NM.get(str(k),''):28} {ref['casts'].get(k, 0):6.2f} | {m(lambda o: o['casts'].get(k, 0)):6.2f} [{' '.join('%.1f' % o['casts'].get(k, 0) for _, o in ours)}]")
for n, lab in (("h", "healing"), ("d", "damage")):
    print(f"{lab}: reference hits/min, mean, k/s | ours hits/min, mean, raw k/s, effective k/s"); K = set(ref[n]) | {k for _, o in ours for k in o[n]}; z = (0, 0, 0, 0)
    for k in sorted(K, key=lambda k: -max(ref[n].get(k, z)[2], m(lambda o: o[n].get(k, z)[2]))):
        r = ref[n].get(k, z); q = [m(lambda o: o[n].get(k, z)[i]) for i in range(4)]
        if max(r[2], q[2]) > 150: print(f"{k:8} {NM.get(str(k),''):28} {r[0]:7.2f} {r[1]/1e3:7.1f} {r[2]/1e3:6.2f} | {q[0]:7.2f} {q[1]/1e3:7.1f} {q[2]/1e3:6.2f} {q[3]/1e3:6.2f}")
