#!/usr/bin/env python3
"""Per party: key level, top route pull, first wipe (time from key start, route pull, who died first and the killing blow)."""
import json, sqlite3, sys
db, run = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
rows = c.execute("SELECT t, type, payload FROM event WHERE run_id=? AND subsystem='Group' AND type IN ('route_pull','wipe','pull') ORDER BY t", (run,)).fetchall()
groups = {}
for t, ty, p in rows:
    d = json.loads(p); g = d.get("group")
    s = groups.setdefault(g, {"top": 0, "wipes": [], "cur": 0})
    if ty == "route_pull":
        s["cur"] = d.get("route_pull", 0); s["top"] = max(s["top"], s["cur"])
    elif ty == "wipe":
        s["wipes"].append((t, s["cur"]))
# party suffix from the tank name on chain rows
names = {}
for g, bot in c.execute("SELECT DISTINCT json_extract(payload,'$.group'), json_extract(payload,'$.target') FROM event WHERE run_id=? AND type='follow' AND json_extract(payload,'$.why')='start'", (run,)):
    if g and bot and bot.startswith("Viadok"):
        names[g] = bot[6:]
deaths = c.execute("SELECT e.t, b.name, e.payload FROM event e JOIN bot b ON b.guid=e.guid WHERE e.run_id=? AND e.type='died' ORDER BY e.t", (run,)).fetchall()
print("party top_route_pull wipes first_wipe_route_pull first_deaths(before first wipe)")
for g, s in sorted(groups.items(), key=lambda kv: names.get(kv[0], "")):
    sfx = names.get(g, g)
    members = [n for (n,) in c.execute("SELECT name FROM bot WHERE name LIKE ?", ("%" + sfx,))] if sfx else []
    fw = s["wipes"][0] if s["wipes"] else None
    dl = []
    for t, n, p in deaths:
        if n.endswith(sfx) and (fw is None or t <= fw[0]):
            d = json.loads(p); dl.append(f"{n[:-len(sfx)]}<{d.get('killer_name') or d.get('killer') or '?'}:{d.get('spell_name') or d.get('spell') or ''}>")
    print(sfx, s["top"], len(s["wipes"]), fw[1] if fw else "-", " ".join(dl[:5]))

# The first gather (chain 12): first tag -> stand, tank health at the stand, and who is alive at +15/+30/+60 s from it.
print("\nparty chain12_first_tag_to_stand_s tank_hp_at_stand alive@+15 alive@+30 alive@+60 tank_alive@+15/+30/+60")
ev = c.execute("SELECT t, payload FROM event WHERE run_id=? AND type='chain' AND json_extract(payload,'$.chain')=12 AND json_extract(payload,'$.result') IN ('begin','tagged','tag','draw','pack_drawn','stand')", (run,)).fetchall()
per = {}
for t, p in ev:
    d = json.loads(p); g = d.get("group"); r = d["result"]
    s = per.setdefault(g, {})
    if r == "stand" and "stand" not in s:
        s["stand"] = t; s["hp"] = d.get("tank_hp_pct")
    elif r in ("tagged", "draw", "pack_drawn") and "tag" not in s:
        s["tag"] = t
for g, s in sorted(per.items(), key=lambda kv: names.get(kv[0], "")):
    sfx = names.get(g, "?")
    if "stand" not in s:
        print(sfx, "no stand"); continue
    dts = [(t, n) for t, n, _ in deaths if n.endswith(sfx)]
    def alive(off):
        return 5 - len({n for t, n in dts if s["stand"] - 30000 <= t <= s["stand"] + off * 1000})
    def tank(off):
        return "y" if not any(n.startswith("Viadok") and t <= s["stand"] + off * 1000 for t, n in dts if t >= s.get("tag", s["stand"]) - 30000) else "n"
    walk = (s["stand"] - s["tag"]) / 1000 if "tag" in s else None
    hp = s.get("hp")
    print(sfx, f"{walk:.1f}" if walk is not None else "-", f"{hp:.0f}" if hp is not None else "-",
          alive(15), alive(30), alive(60), "/".join(tank(o) for o in (15, 30, 60)))
