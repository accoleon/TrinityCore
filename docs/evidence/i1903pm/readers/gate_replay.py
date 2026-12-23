"""BossManaNeed replayed on the recorded boss pulls: the need it asks at each refusal and at each pull, the mana the healer had, and the mana
the fight then really took below its start."""
from lib import *
import statistics
ROWS = {"The Hoardmonger": 311647 + 310558, "Sentinel of Winter": 203537 + 132512, "Nalorakk": 192633 + 240211}  # bot_gather_incoming at +24
HP = {"The Hoardmonger": 198195520, "Sentinel of Winter": 178375968, "Nalorakk": 183000000}
SCALE = {24: 1.0, 20: 135308752 / 198195520}
def need(load, sec, pack): return min(85.0, 25 + (0.10 + max(0, load - 6.8) * 0.07) * sec + 0.35 * pack)
saved = 0
for P in parties():
    h = our_healer(P); pool = sum(st.median([x["max_hp"] for _, _, x in kinds(P, g, "damage", "taken", P.start, P.last)]) for g in P.members)
    V = [(t, m) for t, m in P.db.q("select t,json_extract(payload,'$.power_before') from event where guid=? and run_id=3 and feature='rotation' and type='cast_verified' and t between ? and ? order by t", h, P.start, P.last) if m is not None and m >= 0]
    mx = sorted(m for _, m in V)[-3]
    C = [(t, x) for t, _, _, x in P.db.kind_rows("Group", "pull", ("capacity",), P.start, P.last, 3) if x.get("instance_id") == P.instance and x.get("d1")]
    L = [(t, x) for t, _, _, x in P.db.kind_rows("Group", "pull", ("leftover",), P.start, P.last, 3) if x.get("instance_id") == P.instance]
    for name, o, e, res in bosses(P):
        d = [x for t, x in C if t < o][-1]; load = 100 * ROWS[name] * SCALE[P.level] / pool; sec = HP[name] * SCALE[P.level] / (d["d1"] * .7)
        w = [100 * m / mx for t, m in V if o <= t <= e]; took = w[0] - min(w)
        print(f"{P.suffix} +{P.level} {name[:10]:10} load {load:4.1f} %/s sec {sec:3.0f} (was {(e-o)/1e3:3.0f}) need alone {need(load, sec, 0):3.0f}  took {took:3.0f} {'the fixed line' if need(load, sec, 0) >= 85 else 'COVERED' if need(load, sec, 0) - 25 >= took else 'SHORT'}")
        R = [(t, x) for t, x in L if o - 90000 < t < o and "boss_healer" in str(x.get("why"))]
        for t, x in R:
            # the pack: its health where a row of the same fight gives it, else a mean creature's
            q = [y["health"] / y["creatures"] for u, y in L if abs(u - t) < 60000 and y.get("health")]
            health = x["creatures"] * (statistics.median(q) if q else 9e6); pack = health / (d["d1"] * x["creatures"] ** d["aoe_exp"])
            n = need(load, sec, pack); ov = next((u for u, y in L if u > t and y["result"] in ("overlap", "walk_on")), o)
            ok = x["healer_mana_pct"] >= n; print(f"      refused {(t-o)/1e3:6.1f} s at {x['healer_mana_pct']:.0f} % beside {x['creatures']} (pack {pack:.0f} s): need {n:.0f} -> {'TAKES' if ok else 'refuses'}; the overlap came {(ov-t)/1e3:.1f} s later")
