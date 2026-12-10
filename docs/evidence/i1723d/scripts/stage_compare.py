#!/usr/bin/env python3
"""Damage taken per ability per boss stage, ours (one pull) against the retail reference kill (Qd8PDF6ZC7MtLWXG#22).

A pull that stays longer in a stage than retail repeats the stage's casts, so beside k/s the table gives the cadence
and the size of each volley: a volley is the hits of one ability within 1 s (WCL events, ours from the
Combat.damage.taken rows), per_hit is amount + absorbed per player hit, tgt the players hit per volley.
Usage: stage_compare.py <ROOT> <events.sqlite> <encounter id>"""
import json, sqlite3, subprocess, sys
from collections import defaultdict
root, db, enc = sys.argv[1], sys.argv[2], int(sys.argv[3])
ABIL = [1288772, 1292034, 1288554, 1294933, 1292315, 1289855, 1295085, 1, 1294846, 1307939, 1284109, 1287434, 1294729,
        1290390, 1292899]
# Melee is split by its source: 1 is Nek'zali's swing, the Echo of Jawae's and the Restless Amani's get their own rows.
MELEE_ROWS = {"Echo of Jawae": (263050, 9000001, "Melee: Echo of Jawae"), "Restless Amani": (261509, 9000002, "Melee: Restless Amani")}
ABIL += [r[1] for r in MELEE_ROWS.values()]
REF_STAGES = [("Stage One", 0.0, 55.5), ("Intermission", 55.5, 131.9), ("Stage Two", 131.9, 192.0)]

def volleys(events):  # events: [(t_s, amount)]
    out, last = [], None
    for t, a in sorted(events):
        if last is None or t - last > 1.0:
            out.append([])
        out[-1].append(a)
        last = t
    return out

def stats(events, dur):
    v = volleys(events)
    hits = sum(len(x) for x in v)
    tot = sum(sum(x) for x in v)
    return dict(kps=tot / dur / 1000 if dur else 0, vpm=len(v) / dur * 60 if dur else 0,
                tgt=hits / len(v) if v else 0, per_hit=tot / hits / 1000 if hits else 0, n=len(v))

ref = defaultdict(lambda: defaultdict(list))
names = {r[1]: r[2] for r in MELEE_ROWS.values()}
for a in [x for x in ABIL if x < 9000000]:
    out = subprocess.run([f"{root}/tools/wcl-ref/wcl-ref", "events", "3470", "--difficulty", "raid-finder", "--ability", str(a),
                          "--type", "damage", "--offline", "--json"], capture_output=True, text=True, check=True)
    d = json.loads(out.stdout)
    names.update({int(k): v for k, v in (d.get("ability_names") or {}).items()})
    for e in d["kills"][0]["events"]:
        if "#" not in e["target"] or "#" in e["source"]:
            continue
        ra = MELEE_ROWS[e["source"]][1] if a == 1 and e["source"] in MELEE_ROWS else a
        for s, lo, hi in REF_STAGES:
            if lo <= e["t_s"] < hi:
                ref[s][ra].append((e["t_s"], (e.get("amount") or 0) + (e.get("absorbed") or 0)))

c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
opened, ended, result = c.execute("select opened_ms, ended_ms, result from encounter where id=?", (enc,)).fetchone()
bounds = [(r[0], r[1]) for r in c.execute("select t_ms, text from encounter_note where encounter=? and key='stage' order by t_ms", (enc,))]
# stage note text "<from> -> <to> at ..."; t_ms relative to the pull
stages, cur, start = [], "Stage One", 0.0
for t_ms, text in bounds:
    to = text.split("->")[1].split(" at ")[0].strip()
    t = (t_ms - opened) / 1000 if t_ms > 1e9 else t_ms / 1000
    if to != cur and t > start:
        stages.append((cur, start, t))
        start = t
    cur = to
stages.append((cur, start, (ended - opened) / 1000))
ours = defaultdict(lambda: defaultdict(list))
# Only the encounter's map: a bot elsewhere in the world (an auto-login bot in the open world) is not in the pull.
enc_map = c.execute("select map from encounter where id=?", (enc,)).fetchone()[0]
for t, p in c.execute("select t, payload from event where subsystem='Combat' and feature='damage' and type='taken' and t between ? and ?"
                      " and map=?", (opened, ended, enc_map)):
    j = json.loads(p)
    sp = j.get("spell") or 0
    a = 1 if j.get("kind") == "melee" or sp == 0 else sp
    if a == 1:
        a = next((r[1] for r in MELEE_ROWS.values() if r[0] == j.get("source_entry")), 1)
    if a not in ABIL or j.get("source_entry", 0) == 0:
        continue
    ts = (t - opened) / 1000
    for s, lo, hi in stages:
        if lo <= ts < hi:
            ours[s][a].append((ts, (j.get("damage") or 0) + (j.get("absorbed") or 0)))
print(f"encounter {enc}: {result} after {(ended - opened) / 1000:.1f} s; stages " + ", ".join(f"{s} {lo:.1f}-{hi:.1f} s" for s, lo, hi in stages))
print("ratio = ours / retail; kps = k/s over the stage; vpm = volleys per minute; tgt = players hit per volley; hit = k per player hit")
refdur = {s: hi - lo for s, lo, hi in REF_STAGES}
for s, lo, hi in stages:
    print(f"\n== {s}: ours {hi - lo:.1f} s, retail {refdur.get(s, 0):.1f} s")
    print(f"{'spell':>8}  {'ability':20} {'kps':>7} {'ref':>7} {'ratio':>6} | {'vpm':>5} {'ref':>5} | {'tgt':>5} {'ref':>5} | {'hit':>7} {'ref':>7} {'ratio':>6}")
    rows = []
    for a in ABIL:
        o = stats(ours[s][a], hi - lo)
        r = stats(ref[s][a], refdur.get(s, 0))
        if not o["n"] and not r["n"]:
            continue
        rows.append((a, o, r))
    for a, o, r in sorted(rows, key=lambda x: -max(x[1]["kps"], x[2]["kps"])):
        kr = f"{o['kps'] / r['kps']:6.2f}" if r["kps"] else "   new"
        hr = f"{o['per_hit'] / r['per_hit']:6.2f}" if r["per_hit"] else "     -"
        print(f"{a:>8}  {names.get(a, '?')[:20]:20} {o['kps']:7.1f} {r['kps']:7.1f} {kr} | {o['vpm']:5.1f} {r['vpm']:5.1f} | "
              f"{o['tgt']:5.1f} {r['tgt']:5.1f} | {o['per_hit']:7.1f} {r['per_hit']:7.1f} {hr}")
