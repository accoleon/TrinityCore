#!/usr/bin/env python3
"""The healer's per-second projection of the Brewmaster at the stand (0-30 s) against what happened in its look-ahead:
health then (last hp reading at or before t + look-ahead), the melee/spell/periodic health removed, the Stagger ticks,
the Stagger purified, the healing received (effective) and the absorbs. Split by health now (>=90, 70-90, <70).

Usage: tank_diag.py DB RUN SUFFIX [SUFFIX ...]"""
import json, sqlite3, statistics, sys
from collections import defaultdict

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
RUN, SUFFIXES = int(sys.argv[2]), sys.argv[3:]
BASES = {"Viadok": "Brewmaster", "Kukokarn": "Restoration"}
HEALERS = ["Kukokarn"]
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}


def member(base, suf):
    for cut in (len(base), 12 - len(suf)):
        g = inv.get((base[:cut] + suf)[:12])
        if g:
            return g


def healer_guid(suf):
    g = member("Kukokarn", suf)
    if g:
        return g
    # another healer spec in the Restoration slot: the bot that logged projection rows
    rows = db.execute("SELECT DISTINCT guid FROM event WHERE run_id=? AND feature='heal' AND type='projection' AND json_extract(payload,'$.member') LIKE ?",
                      (RUN, "%" + suf)).fetchall()
    return rows[0][0] if rows else None


med = lambda v: statistics.median(v) if v else float("nan")
bands = defaultdict(list)
for suf in SUFFIXES:
    tank, heal = member("Viadok", suf), healer_guid(suf)
    if not tank or not heal:
        continue
    tname = db.execute("SELECT name FROM bot WHERE guid=?", (tank,)).fetchone()[0]
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (RUN, tank)).fetchone()
    if not st:
        continue
    stand = st[0]
    hp = []      # (t, hp, max)
    taken = []   # (t, kind, removed, original, absorbed, staggered)
    for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND t BETWEEN ? AND ? ORDER BY t", (RUN, tank, stand - 5000, stand + 40000)):
        d = json.loads(p)
        kind = "stagger" if d.get("spell") == 124255 else d.get("kind")
        taken.append((t, kind, d.get("health_removed") or 0, d.get("original") or 0, d.get("absorbed") or 0, d.get("staggered") or 0))
        hp.append((t, d["hp"], d["max_hp"]))
    heals = []
    for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND feature='heal' AND type='done' AND json_extract(payload,'$.target')=? AND t BETWEEN ? AND ? ORDER BY t", (RUN, tname, stand - 5000, stand + 40000)):
        d = json.loads(p)
        heals.append((t, d.get("effective") or 0, d.get("absorbed") or 0))
        if d.get("target_hp") is not None:
            hp.append((t, d["target_hp"], d["target_max_hp"]))
    hp.sort()
    purify = [(t, json.loads(p).get("amount") or 0) for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='stagger_cleared' AND t BETWEEN ? AND ?", (RUN, tank, stand - 5000, stand + 40000))]
    for t, p in db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='projection' AND json_extract(payload,'$.member')=? AND t BETWEEN ? AND ? ORDER BY t", (RUN, heal, tname, stand, stand + 30000)):
        d = json.loads(p)
        la = d.get("look_ahead_ms") or 2500
        later = [h for h in hp if h[0] <= t + la]
        if not later or later[-1][0] < t:
            later_pct = d["now_pct"]
        else:
            later_pct = later[-1][1] * 100 / later[-1][2]
        mx = hp[0][2] if hp else 1
        win = [x for x in taken if t <= x[0] < t + la]
        s = lambda k: sum(x[2] for x in win if x[1] == k) * 100 / mx
        row = dict(now=d["now_pct"], proj=d["projected_pct"], later=later_pct, loss=d["loss_pct"], rate=d["rate_loss_pct"], due=d["due_pct"],
                   melee_p=d["melee_pct"], swings=d["swings"], arr_p=d["arriving_pct"], per_p=d["periodic_pct"], stag_p=d["stagger_pct"],
                   cast_p=d["cast_pct"], share=d["health_share"], healrate=d["heal_rate_pct_per_sec"] * la / 1000,
                   a_melee=s("melee"), a_spell=s("spell"), a_per=s("periodic"), a_stag=s("stagger"),
                   a_raw_melee=sum(x[3] for x in win if x[1] == "melee") * 100 / mx, n_melee=sum(1 for x in win if x[1] == "melee"),
                   a_removed=sum(x[2] for x in win) * 100 / mx,
                   a_heal=sum(h[1] for h in heals if t <= h[0] < t + la) * 100 / mx,
                   a_purify=sum(a for u, a in purify if t <= u < t + la) * 100 / mx)
        b = ">=90" if d["now_pct"] >= 90 else "70-90" if d["now_pct"] >= 70 else "<70"
        bands[b].append(row); bands["all"].append(row)
        bands["share>=0.99" if d["health_share"] >= 0.99 else "share<0.99"].append(row)
        if d["arriving_pct"] > 0 and d["melee_pct"] == 0:
            bands["arriving only"].append(row)
        if d["arriving_pct"] == 0 and d["melee_pct"] > 0:
            bands["in reach only"].append(row)

cols = ["now", "proj", "later", "loss", "rate", "due", "melee_p", "swings", "arr_p", "per_p", "stag_p", "cast_p", "share", "healrate",
        "a_removed", "a_melee", "n_melee", "a_raw_melee", "a_spell", "a_per", "a_stag", "a_purify", "a_heal"]
print(f"run {RUN} tank projection rows at the stand 0-30 s; medians (a_* = actual in the look-ahead, % of max health); "
      "sum ratio = pooled loss / pooled health removed")
print("band | rows | " + " | ".join(cols) + " | sum loss/removed")
for b in (">=90", "70-90", "<70", "all", "share>=0.99", "share<0.99", "arriving only", "in reach only"):
    xs = bands[b]
    if not xs:
        continue
    sl, sr = sum(x["loss"] for x in xs), sum(x["a_removed"] for x in xs)
    print(f"{b} | {len(xs)} | " + " | ".join(f"{med([x[c] for x in xs]):.2f}" if c in ('share', 'swings', 'n_melee') else f"{med([x[c] for x in xs]):.0f}" for c in cols)
          + f" | {sl / sr if sr else float('nan'):.2f}")
print("\nmeans")
for b in (">=90", "70-90", "<70", "all", "share>=0.99", "share<0.99", "arriving only", "in reach only"):
    xs = bands[b]
    if xs:
        print(f"{b} | {len(xs)} | " + " | ".join(f"{statistics.mean([x[c] for x in xs]):.2f}" for c in cols))
