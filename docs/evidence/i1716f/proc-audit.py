#!/usr/bin/env python3
"""Self-aura audit of one encounter's paladins (encounter_aura self rows) against the reference players' Buffs tables.

usage: proc-audit.py <bots-events.sqlite> <encounter id> <stage file> <ref-buffs.json> [--spec Paladin] [--min-ratio 1.33]
Per bot: each self aura with applications+refreshes per minute and uptime %, beside the reference player's (WCL totalUses per
minute, uptime %), the ratio, and the top proc sources. A row is flagged when the per-minute rate or the uptime is
over the ratio, or the aura is up 95%+ while the reference's is under 60%."""
import json, re, sqlite3, sys

db, enc, stage, ref_path = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4]
cls = "Paladin"
ratio = 1.33
for i, a in enumerate(sys.argv):
    if a == "--spec":
        cls = sys.argv[i + 1]
    if a == "--min-ratio":
        ratio = float(sys.argv[i + 1])

ref_of = {}
label = None
for line in open(stage):
    m = re.match(r"# reference-player: (.+)", line)
    if m:
        label = m[1].strip()
    m = re.match(r"bot (\S+) ", line)
    if m and label:
        ref_of[m[1]] = label
        label = None

ref = {p["name"]: p for p in json.load(open(ref_path))["players"]}
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
con.row_factory = sqlite3.Row
e = con.execute("SELECT * FROM encounter WHERE id = ?", (enc,)).fetchone()
dur_s = (e["ended_ms"] - e["opened_ms"]) / 1000
print(f"encounter {enc} {e['name']} {e['result']} {dur_s:.1f} s")
for p in con.execute("SELECT * FROM encounter_player WHERE encounter = ? ORDER BY name", (enc,)):
    base = next((b for b in ref_of if p["name"].startswith(b)), None)
    if not base or not ref_of[base].startswith(cls):
        continue
    rp = ref.get(ref_of[base])
    rdur = 191.995
    rauras = {a["spell"]: a for a in rp["auras"]} if rp else {}
    present = max(p["present_ms"], 1) / 1000
    print(f"\n{p['name']} ({ref_of[base]}), present {present:.1f} s")
    print(f"  {'spell':>8} {'ours/min':>8} {'ref/min':>7} {'x':>5} {'up%':>6} {'ref up%':>7}  flag  sources")
    rows = con.execute("SELECT * FROM encounter_aura WHERE encounter = ? AND guid = ? AND self = 1", (enc, p["guid"])).fetchall()
    for r in sorted(rows, key=lambda r: -(r["applications"] + r["refreshes"])):
        n = r["applications"] + r["refreshes"]
        pm = n * 60 / present
        up = 100 * r["uptime_ms"] / (present * 1000)
        ra = rauras.get(r["spell"])
        rpm = ra["per_min"] if ra else None
        rup = ra["uptime_pct"] if ra else None
        x = pm / rpm if rpm else None
        flag = ""
        if ra and (x > ratio or (rup and up / rup > ratio and up - rup > 10) or (up >= 95 and rup < 60)):
            flag = "OVER"
        if not ra:
            flag = "noref"
        print(f"  {r['spell']:>8} {pm:>8.2f} {rpm if rpm is not None else '-':>7} {('%.2f' % x) if x else '-':>5} {up:>6.1f} "
              f"{rup if rup is not None else '-':>7}  {flag:5} {r['sources'][:110]}")
