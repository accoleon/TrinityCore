#!/usr/bin/env python3
"""A/B compare of staged routed trips (item 843).

Reads the slice's bots-events.sqlite (read-only) and marks.tsv (`run trip guid event_mark trip_mark` per staged trip:
the max event id and the max trip id just before the bot's goal was set back to questing). For each staged trip it
prints the ordered Travel.executor / Travel.plan / Travel.flight events and the trip/hop rows with times, ms and
positions left out, side by side for the two runs, and a unified diff. Exit 0 when the runs are equal.

Selection per staged trip (the trip = the first trip_open after the mark with a trip id above the trip mark):
  - the plan events between the mark and the trip's trip_open (the plan that opened it);
  - every executor event carrying the trip's id, except the per-tick samples `move` and `watchdog` (their count is
    timing: printed as a count, not diffed);
  - the flight events (no trip id) between the trip's open and close;
  - after the close: the first plan event (the step plans again);
  - a found:false plan before any trip_open (a stop): the plan events after the mark up to that one.
"""
import json
import re
import sqlite3
import sys
import difflib

FIELDS = ("hop", "hops", "kind", "edge_id", "edge_kind", "how", "outcome", "reason", "found", "result", "then", "site")
SAMPLES = ("move", "watchdog")


def strip_pos(s):
    return re.sub(r"\(-?[0-9.]+, -?[0-9.]+(, -?[0-9.]+)?\)", "(..)", s or "")


def ev_line(feature, typ, payload):
    p = json.loads(payload)
    parts = [f"{feature}.{typ}"]
    for k in FIELDS:
        if k in p:
            parts.append(f"{k}={p[k]}")
    return " ".join(parts)


def trip_lines(db, guid, mark, tmark, next_mark):
    out, samples = [], {}
    q = ("SELECT id, feature, type, trip_id, payload FROM event WHERE guid=? AND id>? AND id<=? AND subsystem='Travel' "
         "AND feature IN ('executor','plan','flight') ORDER BY id")
    evs = db.execute(q, (guid, mark, next_mark)).fetchall()
    # The staged trip is the first trip opened after the mark; a found:false plan before any trip_open is a stop.
    trip = open_id = close_id = None
    for eid, f, t, tid, p in evs:
        if f == "plan" and json.loads(p).get("found") is False:
            break
        if t == "trip_open" and tid and tid > tmark:
            open_id = eid
            trip = db.execute("SELECT id, outcome, detail, hops, hops_done, replans FROM trip WHERE id=?", (tid,)).fetchone()
            break
    if trip:
        for eid, f, t, tid, p in evs:
            if tid == trip[0] and t == "trip_close":
                close_id = eid
    if not trip:
        for eid, f, t, tid, p in evs:
            if f == "plan":
                out.append(ev_line(f, t, p))
                if json.loads(p).get("found") is False:
                    break
        return out, samples, None, []
    replanned = False
    for eid, f, t, tid, p in evs:
        if eid < open_id:
            if f == "plan" and tid is None:
                out.append(ev_line(f, t, p))
            continue
        if close_id is not None and eid > close_id:
            if f == "plan" and not replanned:
                out.append("after close: " + ev_line(f, t, p))
                replanned = True
            continue
        if tid == trip[0]:
            if t in SAMPLES:
                samples[t] = samples.get(t, 0) + 1
                continue
            out.append(ev_line(f, t, p))
        elif tid is None and f == "flight":
            out.append(ev_line(f, t, p))
    row = f"trip row: outcome={trip[1]} detail={strip_pos(trip[2])!r} hops={trip[3]} hops_done={trip[4]} replans={trip[5]}"
    hops = [f"hop row: hop={h} kind={k} edge_id={e} outcome={o} how={w}"
            for h, k, e, o, w in db.execute("SELECT hop, kind, edge_id, outcome, how FROM hop WHERE trip_id=? ORDER BY hop", (trip[0],))]
    return out, samples, row, hops


def main():
    if len(sys.argv) != 5:
        sys.exit("usage: ab_compare.py <bots-events.sqlite> <marks.tsv> <run A> <run B>")
    db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
    marks = [l.split() for l in open(sys.argv[2]) if l.strip() and not l.startswith("#")]
    ra, rb = sys.argv[3], sys.argv[4]
    maxid = db.execute("SELECT max(id) FROM event").fetchone()[0]

    def window(run, trip):
        for i, (r, t, g, m, tm) in enumerate(marks):
            if r == run and t == trip:
                nxt = [int(mm[3]) for mm in marks[i + 1:] if mm[2] == g]
                return int(g), int(m), int(tm), (nxt[0] if nxt else maxid)
        return None

    trips = []
    for r, t, *_ in marks:
        if t not in trips:
            trips.append(t)
    equal = True
    for t in trips:
        wa, wb = window(ra, t), window(rb, t)
        if not wa or not wb:
            print(f"== {t}: missing in {'A' if not wa else 'B'}")
            equal = False
            continue
        la, sa, rowa, hopsa = trip_lines(db, *wa)
        lb, sb, rowb, hopsb = trip_lines(db, *wb)
        a = la + ([rowa] if rowa else []) + hopsa
        b = lb + ([rowb] if rowb else []) + hopsb
        print(f"== {t}  ({ra}: guid {wa[0]} events>{wa[1]} trips>{wa[2]} | {rb}: guid {wb[0]} events>{wb[1]} trips>{wb[2]})")
        w = max([len(x) for x in a] + [10])
        for i in range(max(len(a), len(b))):
            x = a[i] if i < len(a) else ""
            y = b[i] if i < len(b) else ""
            print(f"  {x:<{w}} {'|' if x == y else '!'} {y}")
        print(f"  samples (not diffed): {ra} {sa}  {rb} {sb}")
        d = list(difflib.unified_diff(a, b, f"{ra}/{t}", f"{rb}/{t}", lineterm=""))
        if d:
            equal = False
            print("\n".join("  " + x for x in d))
        else:
            print(f"  diff {ra}/{t} {rb}/{t}: equal ({len(a)} lines)")
    print("RESULT:", "equal" if equal else "DIFFERENT")
    return 0 if equal else 1


if __name__ == "__main__":
    sys.exit(main())
