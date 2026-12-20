"""Before/after casts per minute of each spec's top-5 reference abilities on one boss.
usage: before_after.py REF.json BEFORE_SQLITE:ENC,... AFTER_SQLITE:ENC,..."""
import json, sqlite3, sys
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2"); import wowdb2
TAB = wowdb2.open_table("SpellName", directory="/home/accoleon/wowmidnight/data/dbc/enUS")
SPEC = {268: "Monk-Brewmaster", 264: "Shaman-Restoration", 103: "Druid-Feral", 71: "Warrior-Arms", 260: "Rogue-Outlaw"}
def pool(arg):
    path, encs = arg.rsplit(":", 1); db = sqlite3.connect(f"file:{path}?mode=ro", uri=True); db.row_factory = sqlite3.Row
    out = {}
    for e in map(int, encs.split(",")):
        er = db.execute("SELECT * FROM encounter WHERE id=?", (e,)).fetchone(); dur = (er["ended_ms"] - er["opened_ms"]) / 1000
        for p in db.execute("SELECT * FROM encounter_player WHERE encounter=? AND is_bot=1", (e,)):
            sp = SPEC.get(p["spec"]); o = out.setdefault(sp, dict(c={}, d=0.0)); o["d"] += dur
            for r in db.execute("SELECT spell, hits FROM encounter_spell WHERE encounter=? AND guid=? AND kind='cast' AND source_entry=0", (e, p["guid"])):
                row = TAB.by_id.get(r["spell"]); n = row["Name"] if row else str(r["spell"]); o["c"][n] = o["c"].get(n, 0) + r["hits"]
    return out
ref = json.loads(Path(sys.argv[1]).read_text()); rd = ref["duration_s"]
before, after = pool(sys.argv[2]), pool(sys.argv[3])
print(f"{ref['encounter_name']}: reference {rd:.0f} s; casts per minute, ratio = ours / reference (pass 0.75-1.33)")
print(f"{'spec':20s} {'ability':24s} {'ref':>6s} {'before':>7s} {'ratio':>6s} {'after':>7s} {'ratio':>6s}")
for rp in ref["players"]:
    rc = {}
    for c in rp["cast_counts"].values(): rc[c["name"]] = rc.get(c["name"], 0) + c["n"]
    top = [n for n in sorted(rc, key=lambda n: -rc[n]) if n not in ("Gift of the Ox",)][:5]
    b, a = before.get(rp["spec"]), after.get(rp["spec"]); npass = 0
    for n in top:
        r = rc[n] / rd * 60; bc = b["c"].get(n, 0) / b["d"] * 60; ac = a["c"].get(n, 0) / a["d"] * 60
        ok = 0.75 <= ac / r <= 1.33; npass += ok
        print(f"{rp['spec']:20s} {n:24s} {r:6.2f} {bc:7.2f} {bc/r:6.2f} {ac:7.2f} {ac/r:6.2f} {'ok' if ok else ''}")
    print(f"{rp['spec']:20s} {'(top-5 in band after)':24s} {npass}/5")
