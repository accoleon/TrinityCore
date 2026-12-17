#!/usr/bin/env python3
"""Per boss pull of wing 3316 (Nek'zali 3470, The Twin Fangs 3421): each healer's mana at the pull's start, its minimum and
the time under 20 % over the pull, deaths and kill time; the time from the run's previous pull end (its `Group.pull.pull`
`cleared` row) to the boss pull's `pulling` row; the drinks each healer used in that gap (`Items.consumable.used`
drink rows); the mana hold of the pull (`Group.controller.mana` rows) and the drink orders' last states
(`Group.controller.order` kind drink, with their drink time).

Mana readings are the rotation's `cast_verified` power_before (the mana when the cast was issued, read_ms before the row)
over the pull, against the bot's mana_max from the pull's `Encounter.pull.power` row; the start is the first reading in
the pull's first 15 s (the same source telemetry's mana block uses when the pull has no spend / energize rows).

usage: mana_pulls.py <bots-events.sqlite> <label> --suffixes fa,fb,... [--json OUT]"""
import argparse
import json
import sqlite3
import statistics
import sys

HEALERS = ["Baehelk", "Kraenell", "Raereil", "Dunoubrel", "Nahivleln"]
BOSSES = {3470: "Nek'zali", 3421: "Twin Fangs"}


def q(db, sql, args=()):
    return db.execute(sql, args).fetchall()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("label")
    ap.add_argument("--suffixes", required=True)
    ap.add_argument("--json")
    a = ap.parse_args()
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    db.row_factory = sqlite3.Row
    sfx = a.suffixes.split(",")
    names = {r["name"]: r["guid"] for r in q(db, "SELECT guid, name FROM bot")}
    out = []
    for s in sfx:
        healers = [(h + s, names.get(h + s)) for h in HEALERS]
        guids = [g for _, g in healers if g]
        if not guids:
            continue
        # the encounters this raid played: any encounter_player row of its healers
        encs = q(db, "SELECT DISTINCT e.* FROM encounter e JOIN encounter_player p ON p.encounter = e.id WHERE p.guid IN (%s) "
                 "ORDER BY e.opened_ms" % ",".join("?" * len(guids)), guids)
        for e in encs:
            if e["encounter_id"] not in BOSSES:
                continue
            inst = e["instance_id"]
            lo, hi = e["opened_ms"], e["ended_ms"]
            # the boss pull's `pulling` row (the last before the encounter opened) and the previous pull's `cleared`
            pulling = q(db, "SELECT t, payload FROM event WHERE feature='pull' AND type='pull' AND t <= ? AND "
                        "json_extract(payload,'$.instance_id') = ? AND json_extract(payload,'$.result') = 'pulling' "
                        "ORDER BY t DESC LIMIT 1", (lo + 2000, inst))
            pull_t = pulling[0]["t"] if pulling else lo
            pull_p = json.loads(pulling[0]["payload"]) if pulling else {}
            cleared = q(db, "SELECT t FROM event WHERE feature='pull' AND type='pull' AND t < ? AND "
                        "json_extract(payload,'$.instance_id') = ? AND json_extract(payload,'$.result') = 'cleared' "
                        "ORDER BY t DESC LIMIT 1", (pull_t, inst))
            prev_end = cleared[0]["t"] if cleared else None
            deaths = q(db, "SELECT COUNT(*) n FROM encounter_death WHERE encounter = ?", (e["id"],))[0]["n"]
            row = dict(raid=s, encounter=e["id"], boss=BOSSES[e["encounter_id"]], instance=inst, result=e["result"],
                       duration_s=round((hi - lo) / 1000, 1), deaths=deaths, picker=pull_p.get("picker"),
                       pull_n=pull_p.get("pull_n"), gap_s=round((pull_t - prev_end) / 1000, 1) if prev_end else None,
                       healer_mana_min_at_pull=pull_p.get("healer_mana_min"), healers=[])
            for name, g in healers:
                if not g:
                    continue
                pw = q(db, "SELECT payload FROM event WHERE guid = ? AND feature='pull' AND type='power' AND t BETWEEN ? AND ?",
                       (g, lo, hi + 5000))
                mx = None
                if pw:
                    d = json.loads(pw[0]["payload"])
                    mx = d.get("mana_max") or None
                reads = []
                for r in q(db, "SELECT t, payload FROM event WHERE guid = ? AND type = 'cast_verified' AND t BETWEEN ? AND ? "
                           "ORDER BY t, id", (g, lo, hi)):
                    d = json.loads(r["payload"])
                    if d.get("power_before") is not None and d["power_before"] >= 0:
                        reads.append(((r["t"] - d.get("read_ms", 0) - lo) / 1000, d["power_before"]))
                h = dict(name=name)
                if reads and mx:
                    first = [v for t, v in reads if t <= 15]
                    h["start_pct"] = round(100 * first[0] / mx, 1) if first else None
                    h["min_pct"] = round(100 * min(v for _, v in reads) / mx, 1)
                    below = 0.0
                    for (t0, v0), (t1, _) in zip(reads, reads[1:]):
                        if v0 < 0.2 * mx:
                            below += t1 - t0
                    h["below20_s"] = round(below, 1)
                died = q(db, "SELECT t_ms FROM encounter_death WHERE encounter = ? AND guid = ?", (e["id"], g))
                h["died"] = bool(died)
                if prev_end:
                    h["drinks_in_gap"] = q(db, "SELECT COUNT(*) n FROM event WHERE guid = ? AND feature='consumable' AND "
                                           "type='used' AND json_extract(payload,'$.category')='drink' AND t BETWEEN ? AND ?",
                                           (g, prev_end, pull_t))[0]["n"]
                orders = q(db, "SELECT payload FROM event WHERE guid = ? AND feature='controller' AND type='order' AND "
                           "json_extract(payload,'$.kind')='drink' AND t BETWEEN ? AND ? ORDER BY t, id",
                           (g, (prev_end or pull_t - 120000), lo + 1000))
                if orders:
                    last = json.loads(orders[-1]["payload"])
                    h["order"] = "%s%s from %.0f to %.0f (line %.0f, drink %s ms, uses %s)" % (
                        last["state"], "{%s}" % last["reason"] if last["reason"] != "none" else "", last["mana_from"],
                        last["mana"], last["target_pct"], last["drink_ms"], last["uses"])
                row["healers"].append(h)
            holds = q(db, "SELECT payload FROM event WHERE feature='controller' AND type='mana' AND t BETWEEN ? AND ? AND "
                      "json_extract(payload,'$.instance_id') = ? ORDER BY t, id", ((prev_end or pull_t - 120000), lo + 1000, inst))
            row["holds"] = [json.loads(h["payload"]) for h in holds]
            out.append(row)

    print(f"# {a.label}: {len(out)} boss pull(s)")
    for boss in BOSSES.values():
        rows = [r for r in out if r["boss"] == boss]
        if not rows:
            continue
        starts = [h["start_pct"] for r in rows for h in r["healers"] if h.get("start_pct") is not None]
        mins = [h["min_pct"] for r in rows for h in r["healers"] if h.get("min_pct") is not None]
        below = [h["below20_s"] for r in rows for h in r["healers"] if h.get("below20_s") is not None]
        gaps = [r["gap_s"] for r in rows if r["gap_s"] is not None]
        kills = sum(1 for r in rows if r["result"] == "kill")
        print(f"## {boss}: kills {kills}/{len(rows)}; kill time median {statistics.median([r['duration_s'] for r in rows]):.1f} s; "
              f"deaths {sum(r['deaths'] for r in rows)}")
        if starts:
            print(f"   healer mana at pull start: median {statistics.median(starts):.1f} %, worst {min(starts):.1f} %, "
                  f">= 90 %: {sum(1 for x in starts if x >= 90)}/{len(starts)}")
        if mins:
            print(f"   healer mana minimum per pull: median {statistics.median(mins):.1f} %, worst {min(mins):.1f} %; "
                  f"time under 20 %: total {sum(below):.1f} s, healers with any {sum(1 for x in below if x > 0)}/{len(below)}")
        if gaps:
            print(f"   previous pull end -> boss pull: median {statistics.median(gaps):.1f} s, max {max(gaps):.1f} s")
    for r in out:
        print(f"- {r['raid']} enc {r['encounter']} {r['boss']} {r['result']} {r['duration_s']} s, deaths {r['deaths']}, "
              f"pull {r['pull_n']} picker {r['picker']}, gap {r['gap_s']} s, pull row healer_mana_min "
              f"{round(r['healer_mana_min_at_pull'], 1) if r['healer_mana_min_at_pull'] is not None else '-'}")
        for h in r["holds"]:
            print(f"    hold pull {h['pull_n']} {h['kind']} {h['name']}: {h['result']} {h['seconds']} s, line {h['healer_pct']}, "
                  f"restock {h.get('restock')}, healers [{h['healers']}], damage [{h['damage']}]")
        for h in r["healers"]:
            print(f"    {h['name']:<13} start {h.get('start_pct')} min {h.get('min_pct')} under20 {h.get('below20_s')} s"
                  f"{' DIED' if h['died'] else ''}; drinks in gap {h.get('drinks_in_gap')}"
                  f"{'; order ' + h['order'] if h.get('order') else ''}")
    if a.json:
        json.dump(out, open(a.json, "w"), indent=1)


if __name__ == "__main__":
    sys.exit(main())
