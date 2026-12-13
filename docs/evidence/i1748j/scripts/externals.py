#!/usr/bin/env python3
"""Externals of Nek'zali pulls, from a side's raw bots-events.sqlite.

Usage: externals.py <bots-events.sqlite> --encounters 1,2,3 [--json out.json] [--label NAME]

Per counted pull (encounter row; its raid = the encounter_player rows):
  * external casts: Combat.rotation.cast_verified / cast_unverified rows of the external spells by a raid member inside
    the pull, by spell, caster and target;
  * defect: an external cast on a target that already holds another external's aura (any caster's earlier external on
    it whose duration has not run out) or, for a tank, its own wall (its own earlier wall cast whose duration has not
    run out); durations from SpellDuration (an aura that ended early - a Life Cocoon broken, a Guardian Spirit
    consumed - still counts to its full duration, on both sides alike);
  * no need: an external cast with no Combat.timeline.deadly row on its target in the 3 s before it (to 0.5 s after)
    and the target above 50 % health at the cast (its health from the latest damage-taken or heal-done row);
  * the row each external came from: the Combat.rotation.external_cast row where the side has it, else the
    Combat.timeline.external claim (reservation_row true = the reservation row, false = a threshold row that found a
    driver) and, with no claim row, a threshold row (a reservation row always has a driver and takes its claim);
  * deaths (encounter_death), the lowest tank health per pull (damage-taken hp/max_hp and heal-done target_hp_pct of
    the tanks);
  * orders: Group.controller.order rows of kind external inside the pull: per order id its states, and the final
    state; acknowledged = an accepted or refused state; own = an external cast with no order.
"""
import argparse
import json
import sqlite3
from collections import Counter, defaultdict

EXTERNALS = {33206: ("Pain Suppression", 8000), 102342: ("Ironbark", 12000), 116849: ("Life Cocoon", 12000),
             6940: ("Blessing of Sacrifice", 12000), 47788: ("Guardian Spirit", 10000), 357170: ("Time Dilation", 8000),
             1022: ("Blessing of Protection", 10000), 204018: ("Blessing of Spellwarding", 10000)}
WALLS = {871: ("Shield Wall", 8000), 12975: ("Last Stand", 8000), 61336: ("Survival Instincts", 6000),
         22812: ("Barkskin", 8000), 86659: ("Guardian of Ancient Kings", 8000), 31850: ("Ardent Defender", 12000),
         48792: ("Icebound Fortitude", 8000), 55233: ("Vampiric Blood", 10000), 115203: ("Fortifying Brew", 15000),
         187827: ("Metamorphosis", 15000), 204021: ("Fiery Brand", 12000)}
NEED_LOOKBACK_MS, NEED_AFTER_MS, THRESHOLD_PCT = 3000, 500, 50.0


def analyse(db_path, encounters):
    db = sqlite3.connect(f"file:{db_path}?mode=ro", uri=True)
    pulls = []
    for enc in encounters:
        inst, opened, ended, result = db.execute(
            "select instance_id, opened_ms, ended_ms, result from encounter where id=?", (enc,)).fetchone()
        members = {g: (n, (role or "").lower(), spec) for g, n, role, spec in db.execute(
            "select guid, name, role, spec from encounter_player where encounter=?", (enc,))}
        names = {n: g for g, (n, _, _) in members.items()}
        tanks = {g for g, (_, role, _) in members.items() if role == "tank"}
        q = ",".join(str(g) for g in members)
        deaths = db.execute("select count(*) from encounter_death where encounter=?", (enc,)).fetchone()[0]

        casts, walls = [], []
        for t, g, typ, p in db.execute(
                f"select t, guid, type, payload from event where subsystem='Combat' and feature='rotation' "
                f"and type in ('cast_verified','cast_unverified') and guid in ({q}) and t between ? and ? order by t, id",
                (opened, ended)):
            d = json.loads(p)
            spell = d.get("spell")
            target = d.get("target") or members[g][0]
            if spell in EXTERNALS:
                casts.append({"t": t - opened, "caster": members[g][0], "caster_guid": g, "spell": spell,
                              "target": target, "target_guid": names.get(target)})
            elif spell in WALLS and g in tanks and target in ("", members[g][0]):
                walls.append({"t": t - opened, "tank": g, "spell": spell})

        rows = defaultdict(list)  # (caster guid, spell) -> [(t, row, line, order)]
        for t, g, p in db.execute(
                f"select t, guid, payload from event where subsystem='Combat' and feature='rotation' and type='external_cast' "
                f"and guid in ({q}) and t between ? and ?", (opened, ended)):
            d = json.loads(p)
            rows[(g, d["spell"])].append((t - opened, d["row"], d["line"], d.get("order_id", 0), d.get("target")))
        claims = defaultdict(list)
        for t, g, p in db.execute(
                f"select t, guid, payload from event where subsystem='Combat' and feature='timeline' and type='external' "
                f"and guid in ({q}) and t between ? and ?", (opened, ended)):
            d = json.loads(p)
            claims[(g, d["spell"])].append((t - opened, d.get("reservation_row"), d.get("by_ability"), d.get("target")))
        deadly = defaultdict(list)
        for t, p in db.execute("select t, payload from event where subsystem='Combat' and feature='timeline' and type='deadly' "
                               "and t between ? and ?", (opened - NEED_LOOKBACK_MS, ended)):
            d = json.loads(p)
            if d.get("member") in names:
                deadly[d["member"]].append(t - opened)
        hp = defaultdict(list)  # guid -> [(t, pct)]
        for t, g, p in db.execute(f"select t, guid, payload from event where subsystem='Combat' and feature='damage' "
                                  f"and type='taken' and guid in ({q}) and t between ? and ?", (opened, ended)):
            d = json.loads(p)
            if d.get("max_hp"):
                hp[g].append((t - opened, 100.0 * d["hp"] / d["max_hp"]))
        for t, p in db.execute("select t, payload from event where subsystem='Combat' and feature='heal' and type='done' "
                               "and t between ? and ?", (opened, ended)):
            d = json.loads(p)
            if d.get("target") in names and d.get("target_hp_pct") is not None:
                hp[names[d["target"]]].append((t - opened, float(d["target_hp_pct"])))
        for g in hp:
            hp[g].sort()

        def hp_at(g, t):
            last = None
            for tt, pct in hp.get(g, ()):
                if tt > t:
                    break
                last = pct
            return last

        # defects and needs
        for i, c in enumerate(casts):
            earlier = [e for e in casts[:i] if e["target"] == c["target"] and e["t"] + EXTERNALS[e["spell"]][1] > c["t"]]
            c["on_external"] = [f'{e["caster"]}:{EXTERNALS[e["spell"]][0]}@{e["t"] / 1000:.1f}s' for e in earlier]
            c["on_external_same_caster"] = any(e["caster"] == c["caster"] for e in earlier)
            wall = [w for w in walls if w["tank"] == c["target_guid"] and w["t"] <= c["t"] < w["t"] + WALLS[w["spell"]][1]]
            c["on_wall"] = [f'{WALLS[w["spell"]][0]}@{w["t"] / 1000:.1f}s' for w in wall]
            c["defect"] = bool(earlier or wall)
            c["deadly_row"] = any(c["t"] - NEED_LOOKBACK_MS <= t <= c["t"] + NEED_AFTER_MS for t in deadly.get(c["target"], ()))
            c["target_hp_pct"] = hp_at(c["target_guid"], c["t"]) if c["target_guid"] else None
            c["no_need"] = not c["deadly_row"] and (c["target_hp_pct"] is None or c["target_hp_pct"] > THRESHOLD_PCT)
            # The cast_verified row is written when the cast is verified, up to ~2 s after the cast (the rows and claims at it).
            r = [x for x in rows.get((c["caster_guid"], c["spell"]), ()) if -2500 <= x[0] - c["t"] <= 200 and x[4] == c["target"]]
            if r:
                c["row"], c["line"], c["order_id"] = r[0][1], r[0][2], r[0][3]
                c["row_source"] = "external_cast"
            else:
                cl = [x for x in claims.get((c["caster_guid"], c["spell"]), ()) if -2500 <= x[0] - c["t"] <= 200 and x[3] == c["target"]]
                c["row"] = ("reserve" if cl[0][1] else "threshold") if cl else "threshold"
                c["line"], c["order_id"] = None, None
                c["row_source"] = "claim" if cl else "no_claim"

        # lowest tank health
        tank_low = {}
        for g in tanks:
            vals = [pct for _, pct in hp.get(g, ())]
            tank_low[members[g][0]] = round(min(vals), 1) if vals else None

        # orders
        orders = defaultdict(list)
        for t, p in db.execute("select t, payload from event where subsystem='Group' and feature='controller' and type='order' "
                               "and t between ? and ? and payload like '%\"kind\":\"external\"%' order by t, id",
                               (opened - 1000, ended + 5000)):
            d = json.loads(p)
            if d.get("bot") in names:
                orders[d["order_id"]].append((t - opened, d))
        pulls.append(dict(encounter=enc, instance=inst, duration_s=round((ended - opened) / 1000, 1), result=result,
                          deaths=deaths, casts=casts, walls=walls, tank_low=tank_low, orders=dict(orders)))
    return pulls


def order_summary(pulls):
    issued = acked = unacked = 0
    final = Counter()
    refused = Counter()
    cancelled = Counter()
    own = 0
    for pull in pulls:
        for oid, states in pull["orders"].items():
            first = states[0][1]
            if first.get("reason") == "own":
                own += 1
                continue
            issued += 1
            seen = [d["state"] for _, d in states]
            if "accepted" in seen or "refused" in seen:
                acked += 1
            else:
                unacked += 1
            last = states[-1][1]
            final[last["state"]] += 1
            for _, d in states:
                if d["state"] == "refused":
                    refused[d["reason"]] += 1
                if d["state"] == "cancelled":
                    cancelled[d["reason"]] += 1
    return dict(issued=issued, acknowledged=acked, unacknowledged=unacked, final=dict(final), refused=dict(refused),
                cancelled=dict(cancelled), own_records=own)


def report(pulls, label):
    out = []
    casts = [c for p in pulls for c in p["casts"]]
    out.append(f"== {label}: {len(pulls)} pulls, kills {sum(1 for p in pulls if p['result'] == 'kill')}/{len(pulls)}")
    out.append("pull  inst  result  dur_s  deaths  externals  defect(on_ext/on_wall)  no_need  lowest tank hp %")
    for p in pulls:
        cs = p["casts"]
        lows = ", ".join(f"{n} {v}" for n, v in sorted(p["tank_low"].items()))
        out.append(f"{p['encounter']:>4}  i{p['instance']:<3} {p['result']:<6} {p['duration_s']:>6}  {p['deaths']:>6}  {len(cs):>9}  "
                   f"{sum(c['defect'] for c in cs):>6} ({sum(bool(c['on_external']) for c in cs)}/{sum(bool(c['on_wall']) for c in cs)})"
                   f"           {sum(c['no_need'] for c in cs):>7}  {lows}")
    lows_all = [v for p in pulls for v in p["tank_low"].values() if v is not None]
    pull_min = [min(v for v in p["tank_low"].values() if v is not None) for p in pulls if any(v is not None for v in p["tank_low"].values())]
    out.append(f"total externals {len(casts)}; defect {sum(c['defect'] for c in casts)} (on another external "
               f"{sum(bool(c['on_external']) for c in casts)}, of them same caster {sum(c['on_external_same_caster'] for c in casts if c['on_external'])}; "
               f"on own wall {sum(bool(c['on_wall']) for c in casts)}); no need {sum(c['no_need'] for c in casts)}; "
               f"deaths {sum(p['deaths'] for p in pulls)}; lowest tank hp per pull {pull_min} (min {min(pull_min) if pull_min else None}, "
               f"spread {round(max(pull_min) - min(pull_min), 1) if pull_min else None})")
    out.append("by spell: " + ", ".join(f"{EXTERNALS[s][0]} {n}" for s, n in Counter(c["spell"] for c in casts).most_common()))
    out.append("by caster: " + ", ".join(f"{k} {n}" for k, n in Counter(c["caster"] for c in casts).most_common()))
    out.append("by target: " + ", ".join(f"{k} {n}" for k, n in Counter(c["target"] for c in casts).most_common()))
    out.append("by row: " + ", ".join(f"{k} {n}" for k, n in Counter(c["row"] for c in casts).most_common())
               + "  (source: " + ", ".join(f"{k} {n}" for k, n in Counter(c["row_source"] for c in casts).most_common()) + ")")
    out.append("defects by row: " + ", ".join(f"{k} {n}" for k, n in Counter(c["row"] for c in casts if c["defect"]).most_common()))
    out.append("orders: " + json.dumps(order_summary(pulls)))
    out.append("defect casts:")
    for p in pulls:
        for c in p["casts"]:
            if c["defect"]:
                out.append(f"  e{p['encounter']} t={c['t'] / 1000:6.1f}s {c['caster']:<13} {EXTERNALS[c['spell']][0]:<18} -> {c['target']:<13} "
                           f"row={c['row']}({c['row_source']}{',line ' + str(c['line']) if c['line'] else ''}) "
                           f"hp={c['target_hp_pct'] if c['target_hp_pct'] is None else round(c['target_hp_pct'], 1)} deadly_row={c['deadly_row']} "
                           f"on={c['on_external'] + c['on_wall']}")
    return "\n".join(out)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("--encounters", required=True)
    ap.add_argument("--json")
    ap.add_argument("--label", default="side")
    args = ap.parse_args()
    pulls = analyse(args.db, [int(x) for x in args.encounters.split(",")])
    print(report(pulls, args.label))
    if args.json:
        with open(args.json, "w") as f:
            json.dump(pulls, f, indent=1, default=str)


if __name__ == "__main__":
    main()
