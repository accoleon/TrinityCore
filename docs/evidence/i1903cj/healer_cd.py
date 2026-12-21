#!/usr/bin/env python3
"""Each party's healer (Kukokarn* Restoration Shaman, or the Heal* healer of another spec in its slot): its group cooldown casts
against the party's first stand (tank's first `pull chain` stand row), `party_incoming_6s_pct` on the healer's last projection
row before each cast, its pre-heal / shield casts (the projected_loss_pct rows' spells) in the gather and in the stand's 30 s,
its direct heal targets at the stand and whether the tank and the healer are alive at +30 s.

Usage: healer_cd.py DB RUN SUFFIX [SUFFIX ...]"""
import json, sqlite3, sys
from collections import Counter

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
RUN, SUFFIXES = int(sys.argv[2]), sys.argv[3:]
GROUP_CD = {108280: "Healing Tide Totem", 98008: "Spirit Link Totem", 31821: "Aura Mastery", 62618: "Power Word: Barrier",
            64843: "Divine Hymn", 740: "Tranquility", 115310: "Revival", 388615: "Restoral", 363534: "Rewind", 374227: "Zephyr"}
PRE = {61295: "Riptide", 774: "Rejuvenation", 115151: "Renewing Mist", 366155: "Reversion", 17: "Power Word: Shield",
       194509: "Power Word: Radiance", 20473: "Holy Shock"}
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
names = {g: n for n, g in inv.items()}


def find(prefixes, suf):
    for n, g in inv.items():
        if n.endswith(suf) and any(n.startswith(p[:12 - len(suf)]) for p in prefixes):
            return g


def died(g, t0):
    r = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (RUN, g, t0)).fetchone()[0]
    return r


print(f"run {RUN}: suffix | healer | stand | group cooldowns (s after the stand, party_incoming_6s_pct at the cast) | pre-heals gather/stand | "
      "direct heals tank/dps/self at the stand | tank, healer alive at +30 s")
for suf in SUFFIXES:
    tank = find(["Viadok"], suf)
    heal = find(["Kukokarn", "Healpal", "Healdisc", "Healholy", "Healdru", "Healmw", "Healevo"], suf)
    if not tank or not heal:
        print(f"{suf} | no tank/healer"); continue
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (RUN, tank)).fetchone()
    if not st:
        print(f"{suf} | {names[heal]} | no stand"); continue
    stand = st[0]
    bg = db.execute("SELECT max(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='begin' AND t<=?", (RUN, tank, stand)).fetchone()[0] or stand - 20000
    cds, pre, tgt = [], Counter(), Counter()
    for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='rotation' AND type IN ('cast_verified','cast_unverified') AND t BETWEEN ? AND ? ORDER BY t", (RUN, heal, bg, stand + 30000)):
        d = json.loads(p); sp = d.get("spell")
        if sp in GROUP_CD:
            row = db.execute("SELECT payload FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='projection' AND t<=? ORDER BY t DESC LIMIT 1", (RUN, heal, t)).fetchone()
            inc = json.loads(row[0]).get("party_incoming_6s_pct") if row else None
            cds.append(f"{GROUP_CD[sp]} {(t - stand) / 1000:+.1f} ({inc:.0f})" if inc is not None else f"{GROUP_CD[sp]} {(t - stand) / 1000:+.1f}")
        if sp in PRE:
            pre[("gather" if t < stand else "stand", PRE[sp])] += 1
        if t >= stand and d.get("target") and sp not in GROUP_CD:
            tg = d["target"]
            role = "tank" if tg.startswith("Viadok") else "self" if tg == names[heal] else "dps" if any(tg.endswith(suf) or tg.startswith(x) for x in ("Tuflashor", "Tretrarrei", "Saedraglia")) else None
            if role:
                tgt[role] += 1
    td, hd = died(tank, stand), died(heal, stand)
    pres = ", ".join(f"{k[1]} {k[0]} {v}" for k, v in sorted(pre.items()))
    print(f"{suf} | {names[heal]} | {stand} | {'; '.join(cds) or 'none'} | {pres or 'none'} | {tgt['tank']}/{tgt['dps']}/{tgt['self']} | "
          f"{'alive' if not td or td > stand + 30000 else f'dead +{(td - stand) / 1000:.0f}'}, {'alive' if not hd or hd > stand + 30000 else f'dead +{(hd - stand) / 1000:.0f}'}")
