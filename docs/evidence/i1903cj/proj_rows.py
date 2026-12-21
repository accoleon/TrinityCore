#!/usr/bin/env python3
"""Every `Combat.heal.projection` row (the healer's projection of each member, once a second) against the member's damage
in the next look-ahead: `original` (after mitigation, before absorbs; Stagger ticks 124255 out) and `health_removed`
(Stagger ticks in), by member role and phase (gather = chain begin .. stand, stand = 0-30 s), per party and pooled.
The stand is the tank's first `pull chain` row with result `stand` (ours_healer.py's anchor).

Usage: proj_rows.py DB RUN SUFFIX [SUFFIX ...]"""
import json, sqlite3, statistics, sys
from collections import defaultdict

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
RUN, SUFFIXES = int(sys.argv[2]), sys.argv[3:]
BASES = {"Viadok": "Brewmaster", "Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}


def member(base, suf):
    for cut in (len(base), 12 - len(suf)):
        g = inv.get((base[:cut] + suf)[:12])
        if g:
            return g


pool = defaultdict(list)
per_party = []
for suf in SUFFIXES:
    guid = {r: member(b, suf) for b, r in BASES.items()}
    if not guid["Brewmaster"] or not guid["Restoration"]:
        continue
    role_of = {g: r for r, g in guid.items() if g}
    name_role = {db.execute("SELECT name FROM bot WHERE guid=?", (g,)).fetchone()[0]: r for g, r in role_of.items()}
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (RUN, guid["Brewmaster"])).fetchone()
    if not st:
        continue
    stand = st[0]
    bg = db.execute("SELECT max(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='begin' AND t<=?", (RUN, guid["Brewmaster"], stand)).fetchone()[0] or stand - 20000
    t0, t1 = bg, stand + 30000
    gl = ",".join(str(g) for g in role_of)
    dmg = defaultdict(list); maxhp = {}
    for t, g, p in db.execute(f"SELECT t, guid, payload FROM event WHERE run_id=? AND guid IN ({gl}) AND feature='damage' AND type='taken' AND t BETWEEN ? AND ? ORDER BY t", (RUN, t0, t1 + 7000)):
        d = json.loads(p)
        if d.get("max_hp"):
            maxhp[role_of[g]] = d["max_hp"]
        orig = 0 if d.get("spell") == 124255 else (d.get("original") or d.get("damage") or 0)
        dmg[role_of[g]].append((t, orig, d.get("health_removed") or 0))
    party = defaultdict(list)
    for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='projection' AND t BETWEEN ? AND ? ORDER BY t", (RUN, guid["Restoration"], t0, t1)):
        d = json.loads(p)
        r = name_role.get(d["member"])
        if not r or r not in maxhp:
            continue
        la = d.get("look_ahead_ms") or 2500
        o = sum(a for (u, a, h) in dmg[r] if t <= u < t + la) * 100 / maxhp[r]
        h = sum(h for (u, a, h) in dmg[r] if t <= u < t + la) * 100 / maxhp[r]
        ph = "gather" if t < stand else "stand"
        row = {"loss": d["loss_pct"], "rate": d["rate_loss_pct"], "due": d["due_pct"], "share": d["health_share"], "arr": d["arriving_pct"],
               "per": d["periodic_pct"], "stag": d["stagger_pct"], "orig": o, "removed": h, "party6": d["party_incoming_6s_pct"]}
        pool[(r, ph)].append(row); party[(r, ph)].append(row)
    per_party.append((suf, party))

med = lambda v: statistics.median(v) if v else float("nan")
print(f"run {RUN}, parties {', '.join(s for s, _ in per_party)}: the healer's per-second projection of each member vs the next look-ahead")
print("role | phase | rows | median projected loss % | rate % | due % | health share | arriving % | periodic % | Stagger ticks % | actual original % | actual health removed % | median |loss - removed| | loss/removed (pooled sums)")
for (r, ph), xs in sorted(pool.items()):
    sl, sr = sum(x["loss"] for x in xs), sum(x["removed"] for x in xs)
    print(f"{r} | {ph} | {len(xs)} | {med([x['loss'] for x in xs]):.0f} | {med([x['rate'] for x in xs]):.0f} | {med([x['due'] for x in xs]):.0f} | "
          f"{med([x['share'] for x in xs]):.2f} | {med([x['arr'] for x in xs]):.0f} | {med([x['per'] for x in xs]):.0f} | {med([x['stag'] for x in xs]):.0f} | "
          f"{med([x['orig'] for x in xs]):.0f} | {med([x['removed'] for x in xs]):.0f} | {med([abs(x['loss'] - x['removed']) for x in xs]):.0f} | {sl / sr if sr else float('nan'):.2f}")
print("\nper party, stand 0-30 s: suffix | role: median loss % / removed % ...")
for suf, party in per_party:
    print(f"{suf} | " + "; ".join(f"{r}: {med([x['loss'] for x in xs]):.0f}/{med([x['removed'] for x in xs]):.0f}" for (r, ph), xs in sorted(party.items()) if ph == "stand"))
