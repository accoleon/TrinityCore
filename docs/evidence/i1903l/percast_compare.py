"""Damage per second and damage per cast per ability, each bot spec against its reference player of the stored +24 run,
per boss. Player damage output does not scale with the keystone level, so damage per cast and per second compare as is.
usage: percast_compare.py REF_DIR SQLITE:ENC[,ENC...] [SQLITE:ENC...]   (pulls pooled per boss and spec)"""
import json, sqlite3, sys
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "dev-tools" / "wowdb2"))
import wowdb2
TAB = wowdb2.open_table("SpellName", directory=str(ROOT / "data" / "dbc" / "enUS"))
def name(s):
    r = TAB.by_id.get(s)
    return r["Name"] if r else f"spell {s}"
SPEC = {268: "Monk-Brewmaster", 264: "Shaman-Restoration", 103: "Druid-Feral", 71: "Warrior-Arms", 260: "Rogue-Outlaw"}
refdir = Path(sys.argv[1])
refs = {}
for f in refdir.glob("32*-dungeon-mythic-plus-*-Rq8vjW6TXLaMwYPA-1.json"):
    d = json.loads(f.read_text()); refs[d["encounter_id"]] = d
ours = {}  # (boss, spec) -> dmg {name: amount}, casts {name: n}, dur, active
for arg in sys.argv[2:]:
    path, encs = arg.rsplit(":", 1)
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True); db.row_factory = sqlite3.Row
    for e in encs.split(","):
        er = db.execute("SELECT * FROM encounter WHERE id=?", (int(e),)).fetchone()
        dur = (er["ended_ms"] - er["opened_ms"]) / 1000
        for p in db.execute("SELECT * FROM encounter_player WHERE encounter=? AND is_bot=1", (int(e),)):
            sp = SPEC.get(p["spec"])
            if not sp: continue
            o = ours.setdefault((er["encounter_id"], sp), dict(dmg={}, casts={}, dur=0.0, n=0))
            o["dur"] += dur; o["n"] += 1
            for r in db.execute("SELECT spell, kind, SUM(amount) a, SUM(hits) h FROM encounter_spell WHERE encounter=? AND guid=? AND kind IN ('damage','cast') GROUP BY spell, kind", (int(e), p["guid"])):
                nm = "Melee" if r["spell"] == 0 else name(r["spell"])
                if r["kind"] == "damage": o["dmg"][nm] = o["dmg"].get(nm, 0) + r["a"]
                else: o["casts"][nm] = o["casts"].get(nm, 0) + r["h"]
for eid, ref in sorted(refs.items()):
    rdur = ref["duration_s"]
    print(f"\n=== {ref['encounter_name']} ({eid}): reference {rdur:.0f} s (+24)")
    tot_r = tot_o = 0.0
    for rp in ref["players"]:
        sp = rp["spec"]; o = ours.get((eid, sp))
        if not o: print(f"  {sp}: no pulls of ours"); continue
        rdmg = {}; rcast = {}
        for sid, a in rp["abilities"]["damage"].items():
            rdmg[a["name"]] = rdmg.get(a["name"], 0) + a["amount"]; rcast[a["name"]] = rcast.get(a["name"], 0) + (a["casts"] or 0)
        r_dps = sum(rdmg.values()) / rdur; o_dps = sum(o["dmg"].values()) / o["dur"]
        tot_r += r_dps; tot_o += o_dps
        print(f"  {sp}: ours {o['n']} pull(s), {o['dur']:.0f} s pooled; dps ours {o_dps:,.0f} ref {r_dps:,.0f} ratio {o_dps / r_dps:.2f}")
        for n in sorted(rdmg, key=lambda n: -rdmg[n])[:8]:
            r_pc = rdmg[n] / rcast[n] if rcast.get(n) else None
            o_pc = o["dmg"].get(n, 0) / o["casts"][n] if o["casts"].get(n) else None
            r_ps = rdmg[n] / rdur; o_ps = o["dmg"].get(n, 0) / o["dur"]
            pc = f"per cast ours {o_pc:>10,.0f} ref {r_pc:>10,.0f} ratio {o_pc / r_pc:5.2f}" if r_pc and o_pc else "per cast -"
            print(f"    {n:28s} dps ours {o_ps:>9,.0f} ref {r_ps:>9,.0f} ratio {o_ps / r_ps:5.2f}  {pc}")
    if tot_r: print(f"  party dps ours {tot_o:,.0f} ref {tot_r:,.0f} ratio {tot_o / tot_r:.2f}")
