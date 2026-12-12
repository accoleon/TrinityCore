#!/usr/bin/env python3
"""Every refused / missed / expired Winter's Shroud order of a run: the bot, the reason, the time left on the cast, and the
backup (an order issued with replaces = it): its bot, state chain and timing; and how the cast ended.
usage: refusals.py SQLITE RUN_ID"""
import collections, json, sqlite3, sys
con = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run = int(sys.argv[2])
names = dict(con.execute("select guid, name from bot"))
encs = []
for eid, o, e in con.execute("select id, opened_ms, ended_ms from encounter where encounter_id=3208 and run_id=?", (run,)).fetchall():
    sfx = {names.get(g, "?")[-1] for (g,) in con.execute("select guid from encounter_player where encounter=?", (eid,))}
    encs.append((eid, o, e, sfx))
def enc_of(t, bot):
    for eid, o, e, sfx in encs:
        if o <= t <= e + 3000 and bot[-1] in sfx:
            return eid, o
    return None, None
rows = [(t, json.loads(p)) for t, p in con.execute("select t, payload from event where run_id=? and feature='controller' and type='order' "
        "and json_extract(payload,'$.spell')=1235829 order by t, id", (run,))]
chain = collections.defaultdict(list)
for t, p in rows:
    chain[(p["order_id"], p["bot"][-1])].append((t, p))
outcomes = [(t, json.loads(p), names.get(g, "?")) for t, p, g in con.execute("select t, payload, guid from event where run_id=? and type='interrupt_outcome' "
            "and json_extract(payload,'$.result')='interrupted' and json_extract(payload,'$.spell')=1235829", (run,))]
for oid, ch in chain.items():
    for t, p in ch:
        if p["state"] not in ("refused", "missed", "expired"):
            continue
        eid, o = enc_of(t, p['bot'])
        if eid is None:
            continue
        print(f"enc {eid} +{(t - o) / 1000:.2f} s order {oid[0]} {p['bot']} {p['state']} {p['reason']} caster {p['caster_guid']} cast_id {p['cast_id']} "
              f"end_in {p.get('end_in_ms')} ms")
        backups = [c for c in chain.values() if any(q['state'] == 'issued' and q.get('replaces') == oid[0] and q['bot'][-1] == oid[1] for _, q in c)]
        for b in backups:
            print("    backup: " + " -> ".join(f"+{(bt - o) / 1000:.2f} {q['bot']} {q['state']}{(' ' + q['reason']) if q['reason'] else ''}" for bt, q in b))
        if not backups:
            print("    backup: none issued")
        landed = [ot for ot, q, n in outcomes if n[-1] == p['bot'][-1] and q.get("victim_guid") == p["caster_guid"] and 0 <= ot - t <= 5000]
        print(f"    cast interrupted: {'yes at +%.2f s' % ((landed[0] - o) / 1000) if landed else 'no'}")
