#!/usr/bin/env python3
"""The raid haste moment per boss pull of a slice's event log (item 1780).

usage: lust_moment.py <bots-events.sqlite> [--since-ms T] [--until-ms T]

Per encounter (Nek'zali 3470, The Twin Fangs 3421):
  lust_s     the raid haste cast (Bloodlust 2825, Heroism 32182, Time Warp 80353, Fury of the Aspects 390386) of the raid's
             members from the encounter's opening, seconds: the rotation's `Combat.cooldown.cast` row or the lust order's
             `Combat.rotation.lust_order` row (the cast's own tick)
  by         the caster's name, spec and the row that cast it (row: the rotation's lust_caster row; order: the lust order)
  seen_s     the pull plan's `plan_actual` lust row: the aura first seen on the raid, from the plan's pull (250 ms ticks)
  trash      raid haste casts of the raid's members outside every boss encounter of its instance
  orders     the lust order rows of the raid's party: issued, accepted, refused (reason), fired, landed, own
  dmg_lust   the raid's damage (Combat.damage.done, pets included) from the lust cast to 40 s after it, millions
  dmg20      the raid's damage in the first 20 s from the opening, millions
  first_hit  damage dealers' and tanks' first hit on the boss within 2.5 s of the opening / their count
  kill_s, deaths (encounter_death), result
"""
import json
import sqlite3
import statistics
import sys
from collections import defaultdict

LUST = {2825, 32182, 80353, 390386, 264667}
NAMES = {3470: "Nek'zali", 3421: "Twin Fangs"}


def main():
    path = sys.argv[1]
    since = 0
    if "--since-ms" in sys.argv:
        since = int(sys.argv[sys.argv.index("--since-ms") + 1])
    until = 1 << 62
    if "--until-ms" in sys.argv:
        until = int(sys.argv[sys.argv.index("--until-ms") + 1])
    db = sqlite3.connect(f"file:{path}?mode=ro", uri=True)
    encs = db.execute(
        "select id, encounter_id, instance_id, opened_ms, ended_ms, result from encounter where encounter_id in (3470,3421)"
        " and opened_ms >= ? and opened_ms < ? order by encounter_id desc, opened_ms", (since, until)).fetchall()
    all_encs = db.execute("select instance_id, opened_ms, ended_ms from encounter").fetchall()
    per_boss = defaultdict(list)
    print(f"{'enc':>4} {'boss':<10} {'raid':<14} {'lust_s':>6} {'by':<34} {'seen_s':>6} {'trash':>5} "
          f"{'orders':<44} {'dmg_lust':>8} {'dmg20':>6} {'first_hit':>9} {'kill_s':>6} {'deaths':>6} result")
    for eid, enc, inst, opened, ended, result in encs:
        players = db.execute("select guid, name, role, spec from encounter_player where encounter=?", (eid,)).fetchall()
        if not players:
            continue
        names = {p[0]: (p[1], p[3]) for p in players}
        gl = ",".join(str(p[0]) for p in players)
        raid = players[0][1]
        casts = []  # (t, guid, spell, how)
        for g, t, payload, feat, typ in db.execute(
                f"select guid, t, payload, feature, type from event where guid in ({gl}) and subsystem='Combat' and "
                "((feature='cooldown' and type='cast') or (feature='rotation' and type='lust_order'))"):
            p = json.loads(payload)
            if p.get("spell") not in LUST or p.get("what") == "refused":
                continue
            casts.append((t, g, p["spell"], "order" if typ == "lust_order" else "row"))
        casts.sort()
        windows = [(o, e) for (i, o, e) in all_encs if i == inst]
        boss_casts = [c for c in casts if opened - 1000 <= c[0] <= ended]
        trash = [c for c in casts if not any(o - 1000 <= c[0] <= e for o, e in windows)]
        lust = boss_casts[0] if boss_casts else None
        lust_s = (lust[0] - opened) / 1000.0 if lust else None
        by = f"{names[lust[1]][0]} {names[lust[1]][1]} {lust[2]} {lust[3]}" if lust else "-"
        seen = db.execute(
            "select json_extract(payload,'$.actual_ms'), json_extract(payload,'$.party') from event where subsystem='Group' and"
            " feature='controller' and type='plan_actual' and json_extract(payload,'$.kind')='lust'"
            " and json_extract(payload,'$.instance')=? and t between ? and ?", (inst, opened - 2000, ended)).fetchone()
        seen_s = seen[0] / 1000.0 if seen else None
        # The lust order rows of this raid (the order's bot is a raid member) during the pull.
        states = defaultdict(int)
        refusals = []
        for payload, in db.execute(
                f"select payload from event where guid in ({gl}) and subsystem='Group' and feature='controller' and type='order'"
                " and json_extract(payload,'$.kind')='lust' and t between ? and ?", (opened - 2000, ended + 2000)):
            p = json.loads(payload)
            key = p["state"] if p["reason"] not in ("own",) else "own"
            states[key] += 1
            if p["state"] in ("refused", "expired", "missed", "cancelled"):
                refusals.append(f"{p['bot']}:{p['state']}:{p['reason']}")
        orders = ",".join(f"{k}={v}" for k, v in sorted(states.items())) or "-"
        if refusals:
            orders += " [" + " ".join(refusals) + "]"
        dmg_lust = None
        if lust:
            dmg_lust = db.execute(
                f"select coalesce(sum(json_extract(payload,'$.amount')),0) from event where guid in ({gl}) and subsystem='Combat'"
                " and feature='damage' and type='done' and t >= ? and t < ?", (lust[0], min(lust[0] + 40000, ended))).fetchone()[0]
        dmg20 = db.execute(
            f"select coalesce(sum(json_extract(payload,'$.amount')),0) from event where guid in ({gl}) and subsystem='Combat' and"
            " feature='damage' and type='done' and t >= ? and t < ?", (opened, opened + 20000)).fetchone()[0]
        targets = db.execute("select entry, max_health from encounter_target where encounter=?", (eid,)).fetchall()
        top = max((h for _e, h in targets), default=0)
        bosses = ",".join(str(e) for e in {e for e, h in targets if h >= top * 0.5}) or "0"
        first = {}
        for g, t in db.execute(
                f"select guid, min(t) from event where guid in ({gl}) and subsystem='Combat' and feature='damage' and type='done'"
                f" and json_extract(payload,'$.target_entry') in ({bosses}) and t >= ? and t <= ? group by guid",
                (opened - 1500, opened + 30000)):
            first[g] = (t - opened) / 1000.0
        dd = [p for p in players if (p[2] or "").lower() not in ("healer",)]
        at_pull = sum(1 for p in dd if p[0] in first and first[p[0]] <= 2.5)
        deaths = db.execute("select count(*) from encounter_death where encounter=?", (eid,)).fetchone()[0]
        kill_s = (ended - opened) / 1000.0
        row = dict(enc=enc, lust_s=lust_s, seen_s=seen_s, trash=len(trash), dmg_lust=dmg_lust, dmg20=dmg20,
                   first_hit=at_pull / max(1, len(dd)), kill_s=kill_s, deaths=deaths, result=result)
        per_boss[enc].append(row)
        f = lambda v, fmt: "-" if v is None else format(v, fmt)
        print(f"{eid:>4} {NAMES[enc]:<10} {raid:<14} {f(lust_s, '6.2f')} {by:<34} {f(seen_s, '6.2f')} {len(trash):>5} "
              f"{orders:<44} {f(dmg_lust and dmg_lust / 1e6, '8.1f')} {dmg20 / 1e6:6.1f} {at_pull:>4}/{len(dd):<4} "
              f"{kill_s:6.1f} {deaths:>6} {result}")
    print()
    for enc, rows in per_boss.items():
        ls = [r["lust_s"] for r in rows if r["lust_s"] is not None]
        med = lambda xs: statistics.median(xs) if xs else float("nan")
        print(f"{NAMES[enc]}: pulls {len(rows)}; lust in fight {len(ls)}/{len(rows)} median {med(ls):.2f} s "
              f"[{min(ls, default=float('nan')):.2f} .. {max(ls, default=float('nan')):.2f}]; trash casts "
              f"{sum(r['trash'] for r in rows)}; dmg_lust median {med([r['dmg_lust'] / 1e6 for r in rows if r['dmg_lust']]):.1f} M; "
              f"dmg20 median {med([r['dmg20'] / 1e6 for r in rows]):.1f} M; first_hit median {med([r['first_hit'] for r in rows]):.2f}; "
              f"kill median {med([r['kill_s'] for r in rows]):.1f} s worst {max(r['kill_s'] for r in rows):.1f} s; "
              f"deaths {sum(r['deaths'] for r in rows)}")


if __name__ == "__main__":
    main()
