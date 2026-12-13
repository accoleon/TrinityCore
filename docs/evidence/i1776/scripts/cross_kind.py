#!/usr/bin/env python3
"""Cross-kind checks of the Group.controller.order rows of a bots-events.sqlite run (or of every run with --all).

Usage: cross_kind.py <bots-events.sqlite> --run RUN_ID [--since-ms MS] [--json out.json] [--label NAME]

An order's instance is the instance its bot last entered before the row (Group.run.enter rows). Per instance:
  1. ids: every order_id belongs to exactly one kind (one id sequence for every kind);
  2. busy: no bot holds two unfired (issued or accepted) orders of kinds tactic, group_cooldown or external at once; an
     order is unfired from its issued row to the first row of a state that is not issued or accepted;
  3. covered: no enemy cast instance has both a fired kick order and a landed stun order. A kick order's cast instance
     is (caster_guid, cast_id) from its fired row; the cast runs from the fired row's time + due_in_ms to + end_in_ms
     (the bar's start and end at that row); a stun order (tactic, verb stun) lands on target_guid at its landed row;
     the pair counts when that time lies in the cast's window and target_guid == caster_guid;
  4. other_order: the cancellations the stun rule made (kick orders cancelled with reason other_order).
Also counts the rows by kind and state."""
import argparse
import collections
import json
import sqlite3


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("--run", type=int, required=True)
    ap.add_argument("--since-ms", type=int, default=0)
    ap.add_argument("--json")
    ap.add_argument("--label", default="")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)

    enters = collections.defaultdict(list)
    for t, guid, payload in con.execute(
            "select t, guid, payload from event where run_id=? and feature='run' and type='enter' order by t", (a.run,)):
        p = json.loads(payload)
        if "instance_id" in p:
            enters[guid].append((t, p["instance_id"]))

    def instance_of(guid, t):
        inst = None
        for et, iid in enters.get(guid, ()):
            if et <= t:
                inst = iid
            else:
                break
        return inst

    rows = []
    for t, guid, payload in con.execute(
            "select t, guid, payload from event where run_id=? and feature='controller' and type='order' and t>=? "
            "order by t, id", (a.run, a.since_ms)):
        p = json.loads(payload)
        rows.append((t, guid, instance_of(guid, t), p))

    counts = collections.Counter((p["kind"], p["state"]) for _, _, _, p in rows)

    # 1. ids unique across kinds, per instance
    kinds_of = collections.defaultdict(set)
    for t, guid, inst, p in rows:
        kinds_of[(inst, p["order_id"])].add(p["kind"])
    id_clashes = [(k, sorted(v)) for k, v in kinds_of.items() if len(v) > 1]

    # 2. unfired intervals per order, then overlaps of kinds tactic / group_cooldown / external on one bot
    UNFIRED = ("issued", "accepted")
    intervals = collections.defaultdict(list)   # (inst, bot) -> [(start, end, order_id, kind)]
    open_since = {}
    for t, guid, inst, p in rows:
        key = (inst, p["order_id"])
        if p["kind"] not in ("tactic", "group_cooldown", "external"):
            continue
        if p["state"] in UNFIRED:
            open_since.setdefault(key, (t, guid, p["kind"]))
        elif key in open_since:
            s, g, k = open_since.pop(key)
            intervals[(inst, g)].append((s, t, key[1], k))
    last_t = rows[-1][0] if rows else 0
    for key, (s, g, k) in open_since.items():
        intervals[(key[0], g)].append((s, last_t, key[1], k))
    busy = []
    for (inst, g), iv in intervals.items():
        iv.sort()
        for i in range(len(iv)):
            for j in range(i + 1, len(iv)):
                if iv[j][0] < iv[i][1]:
                    busy.append({"instance": inst, "bot": g, "a": iv[i], "b": iv[j], "cross_kind": iv[i][3] != iv[j][3]})

    # 3. a fired kick order and a landed stun order on one cast instance
    fired_kick = {}
    for t, guid, inst, p in rows:
        if p["kind"] == "kick" and p["state"] == "fired" and p.get("reason") != "own" and p.get("cast_id"):
            fired_kick.setdefault((inst, p["caster_guid"], p["cast_id"]), (t, p["due_in_ms"], p["end_in_ms"], p["order_id"]))
    landed_stun = collections.defaultdict(list)
    for t, guid, inst, p in rows:
        if p["kind"] == "tactic" and p.get("verb") == "stun" and p["state"] == "landed":
            landed_stun[(inst, p["target_guid"])].append((t, p["order_id"]))
    both = []
    for (inst, caster, cast), (t, due, end, oid) in fired_kick.items():
        lo, hi = t + due, t + end
        for ts, sid in landed_stun.get((inst, caster), ()):
            if lo <= ts <= hi:
                both.append({"instance": inst, "caster_guid": caster, "cast_id": cast, "kick_order": oid, "stun_order": sid,
                             "cast_window_ms": [lo, hi], "stun_landed_ms": ts})

    other_order = [(inst, p["order_id"], p["bot"], t) for t, g, inst, p in rows
                   if p["kind"] == "kick" and p["state"] == "cancelled" and p.get("reason") == "other_order"]

    result = {
        "label": a.label, "run": a.run, "rows": len(rows),
        "rows_by_kind_state": {f"{k}/{s}": n for (k, s), n in sorted(counts.items())},
        "orders_by_kind": {k: len({(i, p['order_id']) for _, _, i, p in rows if p['kind'] == k}) for k in
                           ("kick", "tactic", "group_cooldown", "external")},
        "instances": len({i for _, _, i, _ in rows}),
        "id_clashes_across_kinds": len(id_clashes),
        "busy_overlaps": len(busy), "busy_overlaps_cross_kind": sum(1 for b in busy if b["cross_kind"]),
        "kick_fired_and_stun_landed_on_one_cast": len(both),
        "other_order_cancellations": len(other_order),
        "details": {"id_clashes": id_clashes[:10], "busy": busy[:10], "both": both[:10], "other_order": other_order[:20]},
    }
    print(f"cross-kind checks {a.label} run {a.run}: {result['rows']} order rows, {result['instances']} instances")
    for k, v in result.items():
        if k not in ("details", "label", "run", "rows", "instances"):
            print(f"  {k}: {v}")
    if a.json:
        json.dump(result, open(a.json, "w"), indent=1, default=str)


main()
