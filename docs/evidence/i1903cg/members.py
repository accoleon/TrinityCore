#!/usr/bin/env python3
"""Damage taken (after mitigation, before absorbs; Stagger ticks out) and the Restoration's effective healing received,
per party member, stand 0-30 s (cut at the member's death for ours), per second: reference (Rq8vjW6TXLaMwYPA#1, stand
31 s) and ours (median over the parties of RUN).  Usage: members.py DB RUN SUFFIX..."""
import json, os, sqlite3, statistics, sys
from collections import Counter, defaultdict
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "i1903-survival24"))
import wcl
P = {1: "Brewmaster", 2: "Feral", 3: "Restoration", 4: "Arms", 5: "Outlaw"}
W = (int(wcl.FIGHT_START + 31000), int(wcl.FIGHT_START + 61000))
tk = Counter(); hr = Counter(); top = defaultdict(Counter)
A, B = wcl.master()
for e in wcl.events("DamageTaken", "Friendlies", W)[0]:
    if e["type"] == "damage" and e.get("targetID") in P and e.get("abilityGameID") != 124255:
        a = (e.get("amount") or 0) + (e.get("absorbed") or 0); tk[P[e["targetID"]]] += a
        top[P[e["targetID"]]]["Melee" if e["abilityGameID"] == 1 else B.get(e["abilityGameID"], e["abilityGameID"])] += a
for e in wcl.events("Healing", "Friendlies", W)[0]:
    if e.get("sourceID") == 3 and e.get("targetID") in P:
        hr[P[e["targetID"]]] += e.get("amount") or 0
print("reference stand 0-30 s: member | taken k/s | top sources k/s | Restoration healing received k/s")
for m in P.values():
    print(f"  {m} | {tk[m] / 30000:.0f} | {', '.join(f'{k} {v / 30000:.0f}' for k, v in top[m].most_common(3))} | {hr[m] / 30000:.0f}")
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); RUN = int(sys.argv[2])
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
def member(base, suf):
    for cut in (len(base), 12 - len(suf)):
        g = inv.get((base[:cut] + suf)[:12])
        if g: return g
BASES = {"Viadok": "Brewmaster", "Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
per = defaultdict(lambda: defaultdict(list)); srcs = defaultdict(Counter)
for suf in sys.argv[3:]:
    g = {r: member(b, suf) for b, r in BASES.items()}
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (RUN, g["Brewmaster"])).fetchone()
    if not st: continue
    s0 = st[0]
    names = {db.execute("SELECT name FROM bot WHERE guid=?", (v,)).fetchone()[0]: r for r, v in g.items()}
    for r, gu in g.items():
        dd = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t BETWEEN ? AND ?", (RUN, gu, s0, s0 + 30000)).fetchone()[0]
        end = dd or s0 + 30000; secs = max(1, (end - s0) / 1000)
        a = 0
        for p, in db.execute("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND t BETWEEN ? AND ?", (RUN, gu, s0, end)):
            d = json.loads(p)
            if d.get("spell") == 124255: continue
            a += d.get("original") or 0; srcs[r][f"{d.get('source') if d.get('spell') in (0, None) else d.get('spell')}"] += d.get("original") or 0
        h = 0
        for p, in db.execute("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='done' AND t BETWEEN ? AND ?", (RUN, g["Restoration"], s0, end)):
            d = json.loads(p)
            if names.get(d.get("target")) == r: h += d.get("effective") or 0
        per[r]["taken"].append(a / secs); per[r]["heal"].append(h / secs); per[r]["alive"].append(secs)
print(f"ours run {RUN} stand 0-30 s (to the member's death), median over parties: member | taken k/s | top sources (pooled k per party-s) | healing received k/s | alive s")
for r in BASES.values():
    n = sum(per[r]["alive"])
    print(f"  {r} | {statistics.median(per[r]['taken']) / 1000:.0f} | {', '.join(f'{k} {v / n / 1000:.0f}' for k, v in srcs[r].most_common(3))} | {statistics.median(per[r]['heal']) / 1000:.0f} | {statistics.median(per[r]['alive']):.0f}")
