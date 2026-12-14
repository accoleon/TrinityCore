#!/usr/bin/env python3
"""Idle time of a bot in an encounter, by reason and boss stage, from Combat.rotation.idle rows (Bot.Rotation.Debug = 1).

usage: idle.py SQLITE ENCOUNTER BOTNAME
An idle row covers the time to the next rotation row of the bot (cast or idle), at most 1 s (the row repeats at most once per
second while the reason holds). Busy time is the encounter's active_ms. Reasons: the row's `why`; no_rule_matched is split
into in_melee (victim within 6 yd: every rule false, the resource wait) and away (victim farther, the move to it).
"""
import json, sqlite3, sys
from collections import defaultdict

db, enc, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
opened, ended = c.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
guid, active = c.execute("select guid, active_ms from encounter_player where encounter=? and name=?", (enc, name)).fetchone()
stages = [(t, txt.split('->')[1].split(' at ')[0].strip()) for t, txt in
          c.execute("select t_ms, text from encounter_note where encounter=? and key='stage' order by t_ms", (enc,))]
def stage_of(ms):
    s = stages[0][1] if stages else '?'
    for t, n in stages:
        if ms >= t: s = n
    return s
rows = c.execute("select t, type, payload from event where guid=? and feature='rotation' and type in ('idle','cast','cast_verified') "
                 "and t between ? and ? order by t", (guid, opened, ended)).fetchall()
idle = defaultdict(float); stage_len = defaultdict(float); casts = defaultdict(lambda: defaultdict(int))
for i, (t, typ, p) in enumerate(rows):
    d = json.loads(p)
    if typ == 'cast_verified':
        casts[stage_of(t - opened)][d.get('spell')] += 1
    if typ != 'idle':
        continue
    nxt = rows[i + 1][0] if i + 1 < len(rows) else ended
    dur = min(nxt - t, 1000) / 1000.0
    why = d.get('why')
    if why == 'no_rule_matched':
        why += ' in_melee' if (d.get('victim_distance') or 0) <= 6 else ' away'
        if d.get('moving'): why += ' moving'
    idle[(stage_of(t - opened), why)] += dur
for i, (t, n) in enumerate(stages):
    stage_len[n] += ((stages[i + 1][0] if i + 1 < len(stages) else ended - opened) - t) / 1000.0
print(f"{name} encounter {enc}: {(ended - opened) / 1000:.1f} s, active {active / 1000:.1f} s ({100 * active / (ended - opened):.0f}%)")
order = []
for _, n in stages:
    if n not in order: order.append(n)
for s in order:
    tot = sum(v for (st, _), v in idle.items() if st == s)
    print(f"  {s:14s} {stage_len[s]:6.1f} s, idle rows {tot:5.1f} s")
    for (st, why), v in sorted(idle.items(), key=lambda x: -x[1]):
        if st == s and v >= 0.5:
            print(f"      {why:34s} {v:5.1f} s")
    print("      casts: " + ", ".join(f"{k}x{v}" for k, v in sorted(casts[s].items(), key=lambda x: -x[1])))
