#!/usr/bin/env python3
"""Per pull, the raw interrupt rows of one enemy spell and the kick-order rows of the pull's raid.

Usage: kicks.py <bots-events.sqlite> <Server.log> --encounters 1,2,... [--spell 1286922] [--json out.json]

A pull is an `encounter` row: its window [opened_ms, ended_ms], its instance and its players (`encounter_player`).
Rows read:
  - Server.log `[<encounter> t=..s i<instance>] ... casts <spell>`: the script's cast attempts, per instance (written
    before CastSpell, so an attempt that opens no cast bar is counted too).
  - the cast bars: the cast ids the kick orders and interrupt outcomes name (every bar that opened got an order).
  - `Combat.rotation.interrupt_outcome` (the interrupt effect's own result, one row per interrupt effect a party bot's
    spell applied): interrupted / not-casting / not-interruptible, by cast id.
  - `Group.controller.order` kind=kick: every state change of every kick order of the pull's bots.
A kick is an order row in state `fired` (ordered, or `own` = fired with no order). Doubled = a cast instance with two
or more kicks fired at it (any kick spell); landed twice = two `interrupted` outcomes on one cast instance. Wasted =
a `missed` order row (not_casting / not_interruptible / no_outcome / cast_ended), split by whether the order was
issued (an ordered kick) or opened at fire time with reason `own` (a spell with an interrupt effect cast with no
order, e.g. Avenger's Shield in the Protection rotation).
"""
import argparse
import collections
import json
import re
import sqlite3


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("serverlog")
    ap.add_argument("--encounters", required=True)
    ap.add_argument("--spell", type=int, default=1286922)
    ap.add_argument("--json")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    con.row_factory = sqlite3.Row
    log = open(a.serverlog, errors="replace").read().splitlines()
    out = []
    for enc in [int(x) for x in a.encounters.split(",")]:
        e = con.execute("SELECT * FROM encounter WHERE id=?", (enc,)).fetchone()
        inst, t0, t1 = e["instance_id"], e["opened_ms"], e["ended_ms"]
        players = {r["name"]: r for r in con.execute("SELECT * FROM encounter_player WHERE encounter=?", (enc,))}
        guids = {r["guid"] for r in players.values()}
        pat = re.compile(rf"\[{e['encounter_id']} t=([0-9.]+)s i{inst}\] (.*?) casts {a.spell} ")
        begun = [(float(m.group(1)), m.group(2)) for m in (pat.search(l) for l in log) if m]

        outcomes = []
        for r in con.execute("SELECT t, guid, payload FROM event WHERE type='interrupt_outcome' AND t BETWEEN ? AND ?",
                             (t0, t1 + 2000)):
            if r["guid"] not in guids:
                continue
            p = json.loads(r["payload"])
            outcomes.append((r["t"], r["guid"], p))
        orders = []
        for r in con.execute("SELECT t, payload FROM event WHERE type='order' AND t BETWEEN ? AND ?", (t0 - 5000, t1 + 2000)):
            p = json.loads(r["payload"])
            if p.get("kind") != "kick" or p.get("bot") not in players:
                continue
            orders.append((r["t"], p))

        ordered_kick_spells = {p["kick_spell"] for _, p in orders if p["state"] == "issued" and p.get("kick_spell")}
        # casts of the spell, by cast id
        by_cast = collections.defaultdict(lambda: {"outcomes": [], "orders": []})
        for t, g, p in outcomes:
            if p["spell"] == a.spell:
                by_cast[p["cast"]]["outcomes"].append((t, g, p["result"]))
        for t, p in orders:
            if p["spell"] == a.spell and p.get("cast_id"):
                by_cast[p["cast_id"]]["orders"].append((t, p))
        fired_per_cast = {c: [p for _, p in v["orders"] if p["state"] == "fired"] for c, v in by_cast.items()}
        interrupted = sum(1 for v in by_cast.values() if any(o[2] == "interrupted" for o in v["outcomes"]))
        landed_twice = sum(1 for v in by_cast.values() if sum(o[2] == "interrupted" for o in v["outcomes"]) >= 2)
        doubled = sum(1 for f in fired_per_cast.values() if len(f) >= 2)
        kicks = sum(len(f) for f in fired_per_cast.values())
        kick_by = collections.Counter(f"{p['bot']} {p['kick_spell']}{' own' if p['reason'] == 'own' else ''}"
                                      for f in fired_per_cast.values() for p in f)

        missed = [p for _, p in orders if p["state"] == "missed"]
        ordered_ids = {p["order_id"] for _, p in orders if p["state"] == "issued"}
        wasted_ordered = [p for p in missed if p["order_id"] in ordered_ids]
        wasted_own = [p for p in missed if p not in wasted_ordered]
        states = collections.Counter((p["state"], p["reason"]) for _, p in orders if p["spell"] == a.spell)
        issued = [p for _, p in orders if p["spell"] == a.spell and p["state"] == "issued"]
        row = {
            "encounter": enc, "instance": inst, "result": e["result"], "duration_s": round((t1 - t0) / 1000, 1),
            "begun_serverlog": len(begun), "cast_ids_seen": len(by_cast), "interrupted": interrupted,
            "fraction": round(interrupted / len(by_cast), 2) if by_cast else None,
            "attempts_without_bar": len(begun) - len(by_cast),
            "kicks_fired": kicks, "kicks_per_interrupted": round(kicks / interrupted, 2) if interrupted else None,
            "doubled_casts": doubled, "landed_twice_casts": landed_twice,
            "kick_orders_issued": len(issued), "order_states": {f"{s}/{r or '-'}": n for (s, r), n in sorted(states.items())},
            "kickers": dict(kick_by),
            "ordered_kick_spells": sorted(ordered_kick_spells),
            "wasted_ordered_kicks": len(wasted_ordered),
            "wasted_ordered_detail": [{k: p[k] for k in ("order_id", "bot", "spell", "kick_spell", "reason", "ordinal")} for p in wasted_ordered],
            "missed_unordered": dict(collections.Counter(f"{p['kick_spell']} {p['reason']}" for p in wasted_own)),
            "deaths": [dict(r) for r in con.execute("SELECT * FROM encounter_death WHERE encounter=?", (enc,))],
            "casts": [{"cast_id": c, "outcomes": v["outcomes"],
                       "orders": [(t, p["order_id"], p["bot"], p["kick_spell"], p["state"], p["reason"], p["end_in_ms"])
                                  for t, p in v["orders"]]} for c, v in sorted(by_cast.items())],
        }
        out.append(row)
        print(f"pull {enc} (instance {inst}, {e['result']} {row['duration_s']} s): {a.spell} cast bars {len(by_cast)} "
              f"(Server.log cast attempts {len(begun)}), interrupted {interrupted}, fraction of bars {row['fraction']}, "
              f"kicks fired {kicks}, per interrupted {row['kicks_per_interrupted']}, doubled {doubled}, landed twice {landed_twice}")
        print(f"  kick orders issued {len(issued)}; states {row['order_states']}")
        print(f"  kickers {row['kickers']}")
        print(f"  wasted ordered kicks {len(wasted_ordered)} {row['wasted_ordered_detail']}")
        print(f"  missed with no order (rotation interrupt effects) {row['missed_unordered']}")
        print(f"  deaths {[(d['guid'], d['spell'], d['killer_name']) for d in row['deaths']]}")
    if a.json:
        json.dump(out, open(a.json, "w"), indent=1)


if __name__ == "__main__":
    main()
