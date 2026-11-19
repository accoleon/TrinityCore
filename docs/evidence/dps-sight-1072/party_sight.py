#!/usr/bin/env python3
"""Damage dealer's line of sight to the party healer per combat window (item 1072).

Reads a slice's bots-events.sqlite (read-only) for one damage-role bot:
  windows  Combat.spacing.party_sight what=start -> what=end (the bot in combat in an instance, in a group).
  out      the sum of the intervals that open on a row with healer_los=0 and end at the next row; the tank
           and victim columns are the same sum over tank_los=0 / victim_los=0.
  heals    Combat.rotation.cast what=cast rows of the healer (the rows' `healer` field, else --healer) whose
           target is this bot and whose spell is a heal (needs Bot.Rotation.Debug = 1).
  dps_spot the bot's Combat.spacing.posture what=dps_spot|dps_spot_none rows in the window.

usage: party_sight.py <bots-events.sqlite> <bot> [--run N] [--healer NAME] [--since MS] [--until MS]
"""
import argparse
import json
import sqlite3
import sys

# Discipline Priest 256 and Holy Paladin 65 heals (healer-idle-1032/busy.py's HEAL set); Penance 47540 and
# Holy Shock 20473 are heals when cast on a party member.
HEAL = {17, 139, 2061, 194509, 33206, 19236, 47540, 633, 19750, 82326, 85673, 53563, 20473, 2050, 596, 47757}


def rows(db, guid, kind, a):
    sub, feat, ty = kind.split(".")
    q = ("SELECT t, payload, run_id FROM event WHERE guid = ? AND subsystem = ? AND feature = ? AND type = ?"
         " AND t >= ? AND t <= ?" + (" AND run_id = ?" if a.run else "") + " ORDER BY t, id")
    args = [guid, sub, feat, ty, a.since, a.until] + ([a.run] if a.run else [])
    return [(t, json.loads(p)) for t, p, _ in db.execute(q, args)]


def guid_of(db, name):
    row = db.execute("SELECT guid FROM bot WHERE name = ? COLLATE NOCASE", (name,)).fetchone()
    return row[0] if row else None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("bot")
    ap.add_argument("--run", type=int)
    ap.add_argument("--healer")
    ap.add_argument("--since", type=int, default=0)
    ap.add_argument("--until", type=int, default=1 << 62)
    ap.add_argument("--labels", action="store_true", help="print the eventlog label before each window")
    a = ap.parse_args()

    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    guid = guid_of(db, a.bot)
    if not guid:
        sys.exit(f"no bot {a.bot}")
    sight = rows(db, guid, "Combat.spacing.party_sight", a)
    spots = [(t, p) for t, p in rows(db, guid, "Combat.spacing.posture", a) if p.get("what", "").startswith("dps_spot")]

    windows = []
    cur = None
    for t, p in sight:
        w = p.get("what")
        if w == "start" or cur is None:
            if cur:
                windows.append(cur)
            cur = [(t, p)]
        else:
            cur.append((t, p))
        if w == "end":
            windows.append(cur)
            cur = None
    if cur:
        windows.append(cur)

    heal_cache = {}

    def heals(healer, s, e):
        if healer not in heal_cache:
            hg = guid_of(db, healer)
            heal_cache[healer] = rows(db, hg, "Combat.rotation.cast", a) if hg else []
        return sum(1 for t, p in heal_cache[healer]
                   if s <= t <= e and p.get("what") == "cast" and p.get("target", "").lower() == a.bot.lower()
                   and int(p.get("spell", 0)) in HEAL)

    print(f"bot {a.bot} (guid {guid}) run {a.run or 'all'}")
    print(f"{'window':>6} {'start':>14} {'combat_s':>8} {'no_heal_s':>9} {'share':>6} {'no_tank_s':>9} "
          f"{'no_vict_s':>9} {'heals':>5} {'spots':>5} healer")
    tot = {"combat": 0, "out": 0, "heals": 0}
    for n, w in enumerate(windows, 1):
        s, e = w[0][0], w[-1][0]
        span = e - s
        out = {"healer_los": 0, "tank_los": 0, "victim_los": 0}
        for k in range(len(w) - 1):
            t0, p0 = w[k]
            t1 = w[k + 1][0]
            for f in out:
                if int(p0.get(f, 0)) == 0:
                    out[f] += t1 - t0
        healer = a.healer or w[0][1].get("healer", "none")
        h = heals(healer, s, e) if healer != "none" else 0
        sp = sum(1 for t, p in spots if s <= t <= e)
        share = out["healer_los"] / span if span > 0 else 0.0
        tot["combat"] += span
        tot["out"] += out["healer_los"]
        tot["heals"] += h
        print(f"{n:>6} {s:>14} {span/1000:>8.1f} {out['healer_los']/1000:>9.1f} {share:>6.1%} "
              f"{out['tank_los']/1000:>9.1f} {out['victim_los']/1000:>9.1f} {h:>5} {sp:>5} {healer}"
              + ("" if w[-1][1].get("what") == "end" else " (open)"))
    if tot["combat"]:
        print(f"\nTOTAL windows {len(windows)} combat {tot['combat']/1000:.1f}s out-of-healer-sight "
              f"{tot['out']/1000:.1f}s share {tot['out']/tot['combat']:.1%} heals received {tot['heals']}")
    else:
        print("no windows")


if __name__ == "__main__":
    main()
