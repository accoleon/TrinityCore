"""whole.py DB RUN [LETTER]: every gather of a wave to its end, past the window: decided size and chance, then every death until the next decide, with the killing creature. LETTER: the wave's own suffix letter (a later wave took the deleted guids)."""
import sys, json, sqlite3
c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); names = dict(c.execute("select guid, name from bot")); L = sys.argv[3] if len(sys.argv) > 3 else None
rows = [(t, g, f, y, json.loads(p)) for t, g, f, y, p in c.execute("select t, guid, feature, type, payload from event where run_id=? and type in ('keystone','chain','capacity','taken','leftover') order by t, id", (run,))]
key = {d["instance_id"]: (t, g) for t, g, f, y, d in rows if y == "keystone" and d["result"] == "running"}; tot = {}
for inst, (k, tank) in sorted(key.items(), key=lambda x: names[x[1][1]][-2:]):
    s = names[tank][-2:]; M = {g: n for g, n in names.items() if n.endswith(s)}; R = [((t - k) / 1000, g, y, d) for t, g, f, y, d in rows if g in M and t >= k]
    print(f"== {(L + s[1]) if L else s}: rows to {R[-1][0]:.0f} s")
    for t, g, y, d in R:
        if y == "capacity" and d["result"] == "decide": print(f"   {t:6.1f} decide seq {d['seq']}: {d['chosen']} + {d['beside']} beside, chance {100 * d['proj_death_chance']:.0f}% of {100 * d['max_death_chance']:.0f}%, kill {d['proj_kill_s']:.0f}, {d['reason']}")
        elif y == "capacity" and d["result"] == "outcome": print(f"   {t:6.1f} outcome seq {d['seq']}: {d['outcome']} after {d['fight_s']:.0f} s, alive {d['alive']}")
        elif y == "leftover" and d["result"] == "overlap": print(f"   {t:6.1f} overlap: route pull {d['route_pull']}, {d['beside']} creatures beside {d['creatures']}, tank {d['tank_hp_pct']:.0f}%, others from {d['lowest_hp_pct']:.0f}%")
        elif y == "taken" and d.get("killed"): print(f"   {t:6.1f} DEATH {M[g][:4]} by {d.get('source')} spell {d['spell']} {d.get('outcome')}: {d['health_removed'] / 1e3:.0f}k of {d['max_hp'] / 1e3:.0f}k, damage {d['damage'] / 1e3:.0f}k")
