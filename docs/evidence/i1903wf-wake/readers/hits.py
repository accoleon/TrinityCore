"""hits.py ARCHIVE: every member struck by Poison Spear Volley 1247030 with its place, and the `strike_ledge` jumps and `floor.leave` rows of the archive."""
from common import *
n = 0
for k, v in KEYS.items():
    run = v[1]; g = ','.join(map(str, guids(k)))
    for t, m, x, y, z, o, h, a in c.execute(f"select t,guid,x/100.0,y/100.0,z/100.0,original,health_removed,absorbed from damage_taken where run_id=? and spell=1247030 and guid in ({g}) and t between ? and ?", (run, v[3], v[4])):
        n += 1
        ref = [(round((q - t) / 1000, 1), p.get("what"), p.get("rejected_path"), round(p.get("bot_z", 0), 1)) for q, _, p in rows(k, "spacing", "step_back", t - 4000, t, m) if p.get("what") == "escape_too_far"]
        near = [round(math.dist((x, y), p), 1) for p in {(round(p["hazard_x"], 1), round(p["hazard_y"], 1)) for _, _, p in rows(k, "avoid", "hazard", t - 3800, t) if p.get("spell_id") == 1247030 and "hazard_x" in p}]
        print(v[0], v[5], f"{sec(k, t):.1f} s", who(m), f"at {x:.1f} {y:.1f} {z:.1f} unmitigated {o} health {h} absorbed {a}", "refused ways", ref[:3], "yards to the spears' spots", sorted(near)[:3])
    for t, m, p in rows(k, "avoid", "hazard"):
        if str(p.get("what")).startswith("strike_ledge"): print("  ledge", v[0], f"{sec(k, t):.1f} s", who(m), {q: p[q] for q in p if q != "source"})
    for t, m, p in rows(k, "floor", "leave"): print("  floor.leave", v[0], f"{sec(k, t):.1f} s", who(m), p.get("how"), p.get("why"))
print("hits", n)
