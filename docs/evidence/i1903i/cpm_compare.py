"""Casts per minute per ability, each bot spec against its reference player of the stored +24 run, per boss.
usage: cpm_compare.py REF_DIR SQLITE:ENC[,ENC...] [SQLITE:ENC...]   (pulls pooled per boss; durations from the encounter rows)"""
import json, sqlite3, sys, os
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "dev-tools" / "wowdb2"))
import wowdb2
TAB = wowdb2.open_table("SpellName", directory=str(ROOT / "data" / "dbc" / "enUS"))
def name(s):
    r = TAB.by_id.get(s)
    return r["Name"] if r else f"spell {s}"
SPEC = {268: "Monk-Brewmaster", 264: "Shaman-Restoration", 103: "Druid-Feral", 71: "Warrior-Arms", 260: "Rogue-Outlaw"}
# melee procs, passives and triggered children counted as casts on our side that are not player casts
SKIP = {"Auto Attack", "Melee", "Shoot"}
refdir = Path(sys.argv[1])
refs = {}
for f in refdir.glob("32*-dungeon-mythic-plus-*-Rq8vjW6TXLaMwYPA-1.json"):
    d = json.loads(f.read_text()); refs[d["encounter_id"]] = d
ours = {}  # (boss, spec) -> {name: casts}, dur
for arg in sys.argv[2:]:
    path, encs = arg.rsplit(":", 1)
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True); db.row_factory = sqlite3.Row
    for e in encs.split(","):
        er = db.execute("SELECT * FROM encounter WHERE id=?", (int(e),)).fetchone()
        dur = (er["ended_ms"] - er["opened_ms"]) / 1000
        for p in db.execute("SELECT * FROM encounter_player WHERE encounter=? AND is_bot=1", (int(e),)):
            sp = SPEC.get(p["spec"]);
            if not sp: continue
            k = (er["encounter_id"], sp); o = ours.setdefault(k, dict(casts={}, dur=0.0, n=0))
            o["dur"] += dur; o["n"] += 1
            for r in db.execute("SELECT spell, hits FROM encounter_spell WHERE encounter=? AND guid=? AND kind='cast' AND source_entry=0", (int(e), p["guid"])):
                nm = name(r["spell"]); o["casts"][nm] = o["casts"].get(nm, 0) + r["hits"]
out = {}
for eid, ref in sorted(refs.items()):
    rdur = ref["duration_s"]
    print(f"\n=== {ref['encounter_name']} ({eid}): reference {rdur:.0f} s (+24)")
    for rp in ref["players"]:
        sp = rp["spec"]; o = ours.get((eid, sp))
        rc = {}
        for sid, c in rp["cast_counts"].items(): rc[c["name"]] = rc.get(c["name"], 0) + c["n"]
        if not o: print(f"  {sp}: no pulls of ours"); continue
        print(f"  {sp}: ours {o['n']} pull(s), {o['dur']:.0f} s pooled")
        names = sorted(set(rc) | set(o["casts"]), key=lambda n: -max(rc.get(n, 0) / rdur, o["casts"].get(n, 0) / o["dur"]))
        top = [n for n in sorted(rc, key=lambda n: -rc[n]) if n not in SKIP][:5]
        rows = []
        for n in names:
            if n in SKIP: continue
            r_cpm = rc.get(n, 0) / rdur * 60; o_cpm = o["casts"].get(n, 0) / o["dur"] * 60
            if r_cpm < 0.3 and o_cpm < 0.3: continue
            ratio = o_cpm / r_cpm if r_cpm else None
            flag = ("TOP5 " if n in top else "     ") + ("" if ratio is None else ("ok" if 0.75 <= ratio <= 1.33 else ("LOW" if ratio < 0.75 else "HIGH")))
            rows.append((n, r_cpm, o_cpm, ratio, flag))
            print(f"    {n:28s} ref {r_cpm:6.2f}  ours {o_cpm:6.2f}  ratio {'-' if ratio is None else f'{ratio:5.2f}'}  {flag}")
        out.setdefault(str(eid), {})[sp] = dict(top5=top, rows=rows)
json.dump(out, open(os.environ.get("CPM_JSON", "/dev/null"), "w"), indent=1)
