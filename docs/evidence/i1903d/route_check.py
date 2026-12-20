#!/usr/bin/env python3
"""Per party of a bots-events run on Den of Nalorakk: Enemy Forces (DB2 weights) at each boss pull and at the end, the
route pulls opened in order, the spawns killed against the route (bot_dungeon_route_pull rows, from route.tsv), boss pull
times from the keystone timer start against the reference (270.0 / 918.8 / 1422.9 s), the clear time.
usage: route_check.py EVENTS.sqlite RUN_ID ROUTE.tsv   (ROUTE.tsv: pull, spawn_id, entry, boss_entry)"""
import collections, json, sqlite3, sys

W = {241869: 28, 245145: 6, 241814: 7, 241872: 9, 241874: 5, 241876: 7, 245146: 25, 241816: 7, 245752: 7, 244889: 35,
     245190: 5, 245143: 5, 245855: 25, 245139: 7, 241911: 7, 241808: 8, 250478: 50, 241813: 5}
REF = {3207: ("The Hoardmonger", 270.0), 3208: ("Sentinel of Winter", 918.8), 3209: ("Nalorakk", 1422.9)}


def main():
    db, run = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True), int(sys.argv[2])
    route = {}
    for line in open(sys.argv[3]):
        p, sp, e, b = line.split()
        route[int(sp)] = (int(p), int(e))
    q = lambda sql, *a: db.execute(sql, a).fetchall()
    ev = lambda t: [(r[0], json.loads(r[1])) for r in q("select t, payload from event where run_id=? and subsystem='Group' "
                                                         "and feature in ('pull','run') and type=? order by id", run, t)]
    starts = {}
    for t, p in ev("keystone"):
        if p.get("result") == "running":
            starts.setdefault(p["instance_id"], t - p.get("elapsed_ms", 0))
    ends = {p["instance_id"]: (t, p) for t, p in ev("end")}
    for inst in sorted(starts):
        t0 = starts[inst]
        kills = [(t, p) for t, p in ev("kill") if p.get("instance_id") == inst]
        enc = q("select encounter_id, name, opened_ms, ended_ms, result from encounter where run_id=? and instance_id=? order by opened_ms", run, inst)
        print(f"== instance {inst}: timer start t={t0}")
        forces = lambda until: sum(W.get(p["entry"], 0) for t, p in kills if t <= until)
        for eid, name, opened, ended, res in enc:
            ref = REF.get(eid, (name, None))[1]
            print(f"  {name:<20} pull {(opened - t0) / 1000:7.1f} s (reference {ref} s, {((opened - t0) / 1000 - ref) if ref else 0:+.1f})"
                  f"  {res} at {(ended - t0) / 1000:7.1f} s  forces at pull {forces(opened)}/729 = {100 * forces(opened) / 729:.1f}%")
        if inst in ends:
            t, p = ends[inst]
            print(f"  run end {(t - t0) / 1000:.1f} s  {json.dumps({k: p[k] for k in p if k not in ('group',)})[:300]}")
        total = forces(10 ** 18)
        print(f"  kills {len(kills)}, forces {total}/729 = {100 * total / 729:.1f}%")
        killed = {p.get("spawn_id") for t, p in kills if p.get("spawn_id")}
        off = collections.Counter(p["name"] for t, p in kills if p.get("spawn_id") and p["spawn_id"] not in route)
        offf = sum(W.get(p["entry"], 0) for t, p in kills if p.get("spawn_id") and p["spawn_id"] not in route)
        summ = collections.Counter(p["name"] for t, p in kills if not p.get("spawn_id"))
        missed = collections.defaultdict(list)
        for sp, (pn, e) in route.items():
            if sp not in killed:
                missed[pn].append(sp)
        print(f"  off-route kills {sum(off.values())} ({offf} forces): {dict(off)}")
        print(f"  summoned kills: {dict(summ)}")
        print(f"  route spawns not killed {sum(len(v) for v in missed.values())} of {len(route)}: " + "; ".join(f"pull {k}: {v}" for k, v in sorted(missed.items())))
        order = [p["route_pull"] for t, p in ev("route_pull") if p.get("instance_id") == inst]
        print(f"  route picks in order ({len(order)}): {order}")
        pick = collections.Counter(p.get("picker") for t, p in ev("pull") if p.get("instance_id") == inst and p.get("result") == "pulling")
        print(f"  pulls by picker: {dict(pick)}")
        skips = [p for t, p in ev("route_skip") if p.get("instance_id") == inst]
        print(f"  walked past (named once each): {len(skips)}")


if __name__ == "__main__":
    main()
