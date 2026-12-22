"""wave.py DB RUN: the gathers of each +24 party from the key's start until 30 s after its second stand: decided and met creatures, the candidates with their chance, projected against recorded lowest health, damage and deaths; the pooled line last."""
import sys, json, sqlite3, collections as C, statistics as st
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2])
rows = [(t, g, f, y, json.loads(p)) for t, g, f, y, p in c.execute("select t, guid, feature, type, payload from event where run_id=? order by t, id", (run,))]
names = {}
for t, g, f, y, d in rows:
    if f == "damage" and d.get("name") and y == "taken": pass
names = dict(c.execute("select guid, name from bot")); key = {d["instance_id"]: (t, g) for t, g, f, y, d in rows if f == "run" and y == "keystone" and d["result"] == "running"}; pool = []
for inst, (k, tank) in sorted(key.items(), key=lambda x: names[x[1][1]][-2:]):
    s = names[tank][-2:]; M = {g: n for g, n in names.items() if n.endswith(s)}; R = [((t - k) / 1000, g, f, y, d) for t, g, f, y, d in rows if g in M and t >= k]
    ch = [(t, d) for t, g, f, y, d in R if f == "pull" and y == "chain"]; stands = [t for t, d in ch if d["result"] == "stand"]; begins = [t for t, d in ch if d["result"] == "begin"]; end = stands[1] + 30 if len(stands) > 1 else max(r[0] for r in R); W = [r for r in R if r[0] <= end]
    dead = [(round(t, 1), M[g][:4]) for t, g, f, y, d in W if f == "death" and y == "died"]
    print(f"== {s}: stands {[round(x, 1) for x in stands[:3]]}, read to {end:.0f} s; chains begun again within 1 s {sum(b - a < 1 for a, b in zip(begins, begins[1:]))}; deaths {dead}")
    cap = [(t, d) for t, g, f, y, d in R if y == "capacity"]; dec = [(t, d) for t, d in cap if d["result"] == "decide" and t <= end]
    for i, (t, d) in enumerate(dec):
        o = next((x for u, x in cap if x["result"] == "outcome" and u > t and x["chain"] == d["chain"] and x["seq"] == d["seq"]), {}); to = min(end, dec[i + 1][0] if i + 1 < len(dec) else end, t + (o.get("fight_s") or 999) + 15)
        hit = [(u, g, x) for u, g, f, y, x in W if f == "damage" and y == "taken" and t <= u <= to and x.get("max_hp")]; low = {g: min(100 * x["hp"] / x["max_hp"] for u, h, x in hit if h == g) for g in {h for _, h, _ in hit}}
        met = {x.get("target_guid") or x.get("target_low") for u, g, f, y, x in W if f == "damage" and y == "done" and t <= u <= to and x.get("target_entry")}; others = [v for g, v in low.items() if g != tank]; died = sum(t <= u <= to for u, _ in dead)
        print(f"   {t:6.1f} chain {d['chain']} seq {d['seq']} takes {d['chosen']} ({d['reason']}{', forced' if d['forced'] else ''}, ceiling {d['ceiling']}, beside {d['beside']}) chance {100 * d['proj_death_chance']:.0f}% of {100 * d['max_death_chance']:.0f}%, kill {d['proj_kill_s']:.0f} | {d['candidates']}")
        print(f"          {o.get('outcome', 'open at the end')}: creatures mean {o.get('creatures_mean', 0):.1f}, fight {o.get('fight_s', -1):.0f} s, damage/projected mean {o['damage'] / o['proj_damage_mean'] if o.get('proj_damage_mean') else 0:.2f}; lowest health tank {low.get(tank, 100):.0f}%, others {min(others, default=100):.0f}%; deaths {died}")
        pool.append((d["chosen"], 100 * d["proj_death_chance"], low.get(tank, 100), min(others, default=100), died, len(met), i == 0))
        if o.get("members"): print(f"          members {o['members']}")
for nm, w in (("first gathers", [p for p in pool if p[6]]), ("later gathers", [p for p in pool if not p[6]])):
    if w: print(f"{nm}: {len(w)}, creatures {sorted(p[0] for p in w)}, chance mean {st.mean(p[1] for p in w):.0f}% (sum {sum(p[1] for p in w) / 100:.1f} deaths expected), gathers with a death {sum(p[4] > 0 for p in w)}; lowest health median/worst: tank {st.median(p[2] for p in w):.0f}/{min(p[2] for p in w):.0f}, others {st.median(p[3] for p in w):.0f}/{min(p[3] for p in w):.0f}")
