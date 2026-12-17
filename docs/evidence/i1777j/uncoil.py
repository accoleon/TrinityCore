#!/usr/bin/env python3
"""Raid finder Nek'zali 3470: Stage Two's Uncoiling raid damage (1292315) and the Ritual of Awakening window.

Ours, per encounter (bots-events.sqlite, the encounter's players only): the first 1292315 hit after the Stage Two note, the
hits per player-second over Stage Two, those inside the first 5 s (the Uncoiling channel), and Nek'zali's damage taken from the
Intermission note (the Ritual of Awakening cast) to the first Tether of Awakening (Server.log `casts 1295196`).
Retail, per reference (wcl-ref events dumps `<code>-<fight>.txt` and the schema 4 exports): the same 1292315 measures from
phase 3 (the last Echo of Jawae's death), and the Ritual window's damage on Nek'zali as her phase 1 damage less half her
health (the total damage she takes in the kill), the Ritual being cast at 50% health.
Usage: uncoil.py <bots-events.sqlite> <Server.log> <encounter ids> <refs json dir> <retail events dir>"""
import glob, json, re, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
log, ids, refdir, evdir = sys.argv[2], [int(x) for x in sys.argv[3].split(",")], sys.argv[4], sys.argv[5]
tether = {}
pat = re.compile(r"\[3470 t=([\d.]+)s i(\d+)\] Echo of Jawae \(263050\) casts 1295196")
with open(log, errors="replace") as f:
    for line in f:
        m = pat.search(line)
        if m:
            tether.setdefault(int(m.group(2)), float(m.group(1)))


def med(v):
    return statistics.median(v) if v else float("nan")


print("ours: encounter, kill s, Stage Two s, first 1292315 hit after Stage Two s, hits per player-second in Stage Two, hits per player in its first 5 s, "
      "Nek'zali damage Ritual cast -> tether M, tether -> Stage Two M")
rows = []
for e in ids:
    opened, ended, inst = db.execute("select opened_ms, ended_ms, instance_id from encounter where id=?", (e,)).fetchone()
    guids = [r[0] for r in db.execute("select guid from encounter_player where encounter=?", (e,))]
    notes = db.execute("select t_ms, text from encounter_note where encounter=? and key='stage' order by t_ms", (e,)).fetchall()
    inter = next(t / 1000 for t, s in notes if "-> Intermission" in s)
    two = next(t / 1000 for t, s in notes if "-> Stage Two" in s)
    end = (ended - opened) / 1000
    ph = ",".join("?" * len(guids))
    hits = [(t - opened) / 1000 for (t,) in db.execute(
        f"select t from event where subsystem='Combat' and feature='damage' and type='taken' and guid in ({ph}) and t between ? and ? "
        "and json_extract(payload,'$.spell')=1292315", (*guids, opened, ended))]
    s2 = [t for t in hits if t >= two]
    first = min(s2) - two if s2 else float("nan")
    rate = len(s2) / len(guids) / max(end - two, 0.1)
    first5 = len([t for t in s2 if t < two + 5]) / len(guids)
    dmg = db.execute(f"select t, payload from event where subsystem='Combat' and feature='damage' and type='done' and guid in ({ph}) and t between ? and ?",
                     (*guids, opened, ended)).fetchall()
    tt = tether.get(inst, float("nan"))
    win = sum(json.loads(p).get("amount") or 0 for t, p in dmg if json.loads(p).get("target_entry") == 259927 and inter <= (t - opened) / 1000 < tt) / 1e6
    teth = sum(json.loads(p).get("amount") or 0 for t, p in dmg if json.loads(p).get("target_entry") == 259927 and tt <= (t - opened) / 1000 < two) / 1e6
    rows.append((first, rate, first5, win, teth, end))
    print(f"  {e:3d} i{inst}: kill {end:.1f}, Stage Two {two:.1f}, first hit +{first:.2f}, {rate:.2f}/player-s, first 5 s {first5:.1f}/player, "
          f"Ritual window ({inter:.1f}-{tt:.1f}) {win:.1f} M, tether window {teth:.2f} M")
if rows:
    print(f"  median: first hit +{med([r[0] for r in rows]):.2f}, {med([r[1] for r in rows]):.2f}/player-s, first 5 s {med([r[2] for r in rows]):.1f}/player, "
          f"Ritual window {med([r[3] for r in rows]):.1f} M ({min(r[3] for r in rows):.1f}-{max(r[3] for r in rows):.1f}), tether window {med([r[4] for r in rows]):.2f} M, "
          f"kill {med([r[5] for r in rows]):.1f} s")

print("retail: reference, kill s, Stage Two s, first 1292315 hit after it s, hits per player-second, hits per player in its first 5 s, Ritual window M (estimate)")
ref = []
for path in sorted(glob.glob(f"{refdir}/*.json")):
    d = json.load(open(path))
    code = f"{d['report']}-{d['fight']}"
    two = d["phases"][2]["t_s"]
    end = d["duration_s"]
    nek_total = next(t["amount"] for t in d["damage_done"]["targets"] if t["entry"] == 259927)
    ev = f"{evdir}/{code}.txt"
    s2, players, ritual = [], set(), None
    for line in open(ev, errors="replace"):
        p = line.split()
        if len(p) < 3 or not re.match(r"[\d.]+$", p[0]):
            continue
        if " 1292315 " in line and p[1] == "damage":
            tgt = line[46:76].strip()
            if "#" in tgt:
                s2.append(float(p[0]))
                players.add(tgt)
    # the phase 1 damage on Nek'zali: the stored per-phase table of nekzali.py's reference rows
    first = min(s2) - two if s2 else float("nan")
    n = max(len(players), 1)
    rate = len(s2) / n / max(end - two, 0.1)
    first5 = len([t for t in s2 if t < two + 5]) / n
    p1 = next(t["amount"] for t in d["damage_done"]["phases"][0]["targets"] if t["entry"] == 259927)
    win = (p1 - nek_total / 2) / 1e6
    ref.append((code, first, rate, first5, win, end, two))
    print(f"  {code}: kill {end:.1f}, Stage Two {two:.1f}, first hit +{first:.2f}, {rate:.2f}/player-s, first 5 s {first5:.1f}/player, "
          f"Nek'zali total {nek_total/1e6:.1f} M, phase 1 {p1/1e6:.1f} M, Ritual window {win:.1f} M")
print(f"  median: first hit +{med([r[1] for r in ref]):.2f}, {med([r[2] for r in ref]):.2f}/player-s, first 5 s {med([r[3] for r in ref]):.1f}/player, "
      f"Ritual window {med([r[4] for r in ref]):.1f} M ({min(r[4] for r in ref):.1f}-{max(r[4] for r in ref):.1f}), kill {med([r[5] for r in ref]):.1f} s")
