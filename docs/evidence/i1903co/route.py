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

# Pooled over the +24 parties (the +2 copies are the parties whose keystone level row says 2; here: no wipe and a top
# route pull past 12 are not used to tell them apart - pass --skip SFX,... for the +2 copies).
skip = set()
if "--skip" in sys.argv:
    skip = set(sys.argv[sys.argv.index("--skip") + 1].split(","))
import statistics
rows24 = [(g, s) for g, s in groups.items() if names.get(g) and names[g] not in skip]
tops = [s["top"] for g, s in rows24]
walks, hps, a15, a30, a60, t15, t30, t60, nostand = [], [], [], [], [], [], [], [], 0
for g, s in per.items():
    sfx = names.get(g)
    if not sfx or sfx in skip:
        continue
    if "stand" not in s:
        nostand += 1
        continue
    dts = [(t, n) for t, n, _ in deaths if n.endswith(sfx)]
    alive = lambda off: 5 - len({n for t, n in dts if s["stand"] - 30000 <= t <= s["stand"] + off * 1000})
    tank = lambda off: not any(n.startswith("Viadok") and s["stand"] - 30000 <= t <= s["stand"] + off * 1000 for t, n in dts)
    if "tag" in s:
        walks.append((s["stand"] - s["tag"]) / 1000)
    if s.get("hp") is not None:
        hps.append(s["hp"])
    a15.append(alive(15)); a30.append(alive(30)); a60.append(alive(60))
    t15.append(tank(15)); t30.append(tank(30)); t60.append(tank(60))
n = len(rows24)
print(f"\npooled over {n} +24 parties")
print(f"first gather without a stand (party lost before it): {nostand}/{n}")
print(f"first tag -> stand s median {statistics.median(walks):.1f}; tank health at the stand median {statistics.median(hps):.0f}%")
print(f"members alive at stand +15/+30/+60 s, mean: {statistics.mean(a15):.2f} / {statistics.mean(a30):.2f} / {statistics.mean(a60):.2f}")
print(f"tank alive at stand +15/+30/+60 s: {sum(t15)}/{len(t15)} / {sum(t30)}/{len(t30)} / {sum(t60)}/{len(t60)}")
print(f"route pull 10 reached (any time): {sum(1 for x in tops if x >= 10)}/{n}; top route pull median {statistics.median(tops)}, max {max(tops)}")
print(f"first wipe at route pull 1: {sum(1 for g, s in rows24 if s['wipes'] and s['wipes'][0][1] == 1)}/{n}; parties with no wipe: {sum(1 for g, s in rows24 if not s['wipes'])}")
