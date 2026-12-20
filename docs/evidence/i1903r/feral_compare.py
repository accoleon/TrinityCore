"""Feral (spec 103) per ability on The Hoardmonger: damage per second, casts per minute, damage per cast and per hit, ours
(telemetry encounter_spell, pooled pulls) against the reference player "Druid-Feral 1" in the Rq8vjW6TXLaMwYPA#1 window of
The Hoardmonger (271.4-507.5 s of the key: the first to the last event on the boss), every target in that window.
usage: feral_compare.py REF_EVENTS_JSON LABEL=SQLITE:ENC[,ENC] [LABEL=SQLITE:ENC ...]
REF_EVENTS_JSON is `wcl-ref events 12825 --difficulty m+ --ability <ids> --type damage,cast --limit 0 --json`."""
import json, sqlite3, sys
from collections import defaultdict
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "dev-tools" / "wowdb2"))
import wowdb2
TAB = wowdb2.open_table("SpellName", directory=str(ROOT / "data" / "dbc" / "enUS"))
def name(s):
    if s in (0, 1): return "Melee"
    r = TAB.by_id.get(s); return r["Name"] if r else f"spell {s}"
# a cast and the damage it is booked under (Rake's bleed 155722 counts with Rake, Unseen Slash's bleed with Unseen Slash)
GROUP = {155722: 1822, 1271863: 1263890, 0: 1}
T0, T1 = 271.414, 507.542
ref = json.loads(Path(sys.argv[1]).read_text())
r_dmg, r_hits, r_cast = defaultdict(int), defaultdict(int), defaultdict(int)
for e in ref["kills"][0]["events"]:
    if not (T0 <= e["t_s"] <= T1) or not str(e.get("source", "")).startswith("Druid-Feral"): continue
    a = GROUP.get(e["ability"], e["ability"])
    if e["type"] == "damage":
        r_dmg[a] += (e.get("amount") or 0) + (e.get("absorbed") or 0); r_hits[e["ability"]] += 1
    elif e["type"] == "cast": r_cast[a] += 1
rdur = T1 - T0
sides = []; raws = []
for arg in sys.argv[2:]:
    label, rest = arg.split("=", 1); path, encs = rest.rsplit(":", 1)
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True); db.row_factory = sqlite3.Row
    dmg, hits, cast, dur, raw = defaultdict(int), defaultdict(int), defaultdict(int), 0.0, defaultdict(int)
    for enc in encs.split(","):
        er = db.execute("SELECT * FROM encounter WHERE id=?", (int(enc),)).fetchone()
        dur += (er["ended_ms"] - er["opened_ms"]) / 1000
        for r in db.execute("SELECT s.spell, s.kind, SUM(s.amount) a, SUM(s.hits) h FROM encounter_spell s JOIN encounter_player p "
                            "ON p.encounter=s.encounter AND p.guid=s.guid WHERE s.encounter=? AND p.spec=103 AND s.kind IN ('damage','cast') "
                            "GROUP BY s.spell, s.kind", (int(enc),)):
            a = GROUP.get(r["spell"], r["spell"])
            if r["kind"] == "damage": dmg[a] += r["a"]; hits[r["spell"]] += r["h"]; raw[r["spell"]] += r["a"]
            else: cast[a] += r["h"]
    sides.append((label, dmg, hits, cast, dur)); raws.append(raw)
print(f"reference window {rdur:.0f} s; " + "; ".join(f"{l} {d:.0f} s pooled" for l, _, _, _, d in sides))
hdr = f"{'ability':26s} {'ref dps':>9s} " + " ".join(f"{l + ' dps':>11s} {'ratio':>5s}" for l, *_ in sides)
print("\n== damage per second (all targets)"); print(hdr)
keys = sorted(set(r_dmg) | {k for s in sides for k in s[1]}, key=lambda k: -max([r_dmg.get(k, 0) / rdur] + [s[1].get(k, 0) / s[4] for s in sides]))
for k in keys:
    rv = r_dmg.get(k, 0) / rdur
    row = f"{name(k)[:26]:26s} {rv:9,.0f} "
    for _, dmg, _, _, dur in sides:
        ov = dmg.get(k, 0) / dur; row += f"{ov:11,.0f} {ov / rv if rv else 0:5.2f} "
    print(row)
tot = sum(r_dmg.values()) / rdur
print(f"{'total':26s} {tot:9,.0f} " + " ".join(f"{sum(d.values()) / du:11,.0f} {sum(d.values()) / du / tot:5.2f}" for _, d, _, _, du in sides))
print("\n== casts per minute"); print(f"{'ability':26s} {'ref':>6s} " + " ".join(f"{l:>8s} {'ratio':>5s}" for l, *_ in sides))
for k in sorted(set(r_cast) | {k for s in sides for k in s[3]}, key=lambda k: -r_cast.get(k, 0)):
    rv = r_cast.get(k, 0) * 60 / rdur
    print(f"{name(k)[:26]:26s} {rv:6.2f} " + " ".join(f"{c.get(k, 0) * 60 / du:8.2f} {(c.get(k, 0) * 60 / du) / rv if rv else 0:5.2f}" for _, _, _, c, du in sides))
print("\n== damage per hit (per event; a bleed's tick is a hit)"); print(f"{'spell':26s} {'ref':>9s} " + " ".join(f"{l:>9s} {'ratio':>5s}" for l, *_ in sides))
r_amt = defaultdict(int)
for e in ref["kills"][0]["events"]:
    if T0 <= e["t_s"] <= T1 and e["type"] == "damage" and str(e.get("source", "")).startswith("Druid-Feral"):
        r_amt[e["ability"]] += (e.get("amount") or 0) + (e.get("absorbed") or 0)
for sp in (5221, 1822, 155722, 1079, 22568, 441591, 441812, 1263890, 1271863, 1244079, 391356, 1271636):
    rv = r_amt[sp] / r_hits[sp] if r_hits.get(sp) else 0
    row = f"{name(sp)[:19] + ' ' + str(sp):26s} {rv:9,.0f} "
    for (label, _, hits, _, dur), raw in zip(sides, raws):
        ov = raw[sp] / hits[sp] if hits.get(sp) else 0
        row += f"{ov:9,.0f} {ov / rv if rv else 0:5.2f} "
    print(row)
