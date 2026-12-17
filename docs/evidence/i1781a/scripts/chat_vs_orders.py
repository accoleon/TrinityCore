#!/usr/bin/env python3
"""Per pull: the leader's chat lines against the controller's order board (item 1781).

Usage: chat_vs_orders.py <bots-events.sqlite> --encounters 1,2,... [--human NAME] [--json out.json]

For each pull (the `encounter` row's window, its party read from the pull's own order rows):
  orders     - the party's orders issued (reason not `own`), by kind;
  lines      - its `Group.controller.chat` rows, the kinds and orders each names;
  matched    - lines whose every named order is an issued order of the party (a line matches an order);
  kinds_said - the issued kinds that have at least one line (each order kind has its line);
  named      - issued orders a line names, of all issued;
  cover      - orders cancelled `other_interrupt` / `covered`, and the human's own records (kick, dispel) on the board;
  doubled    - kick casts (cast_id) with two landed kick records;
  deaths     - `encounter_death` rows of the pull; result and duration from `encounter`.
"""
import argparse
import json
import sqlite3


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("--encounters", required=True)
    ap.add_argument("--human", default="Andra")
    ap.add_argument("--json")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    out = []
    for enc in [int(x) for x in a.encounters.split(",")]:
        row = con.execute("select opened_ms, ended_ms, result from encounter where id=?", (enc,)).fetchone()
        opened, ended, result = row
        names = {r[0] for r in con.execute("select name from encounter_player where encounter=?", (enc,))}
        deaths = con.execute("select count(*) from encounter_death where encounter=?", (enc,)).fetchone()[0]
        rows = con.execute(
            "select id, t, payload from event where subsystem='Group' and feature='controller' and type='order' and t between ? and ?",
            (opened - 5000, ended + 2000)).fetchall()
        # The pull's party: the party of the orders whose bots are the pull's players.
        parties = {}
        for _, _, p in rows:
            j = json.loads(p)
            if j.get("bot") in names:
                parties[j["party"]] = parties.get(j["party"], 0) + 1
        party = max(parties, key=parties.get) if parties else None
        issued = {}
        kinds = {}
        cover = {"other_interrupt": 0, "covered": 0, "human_records": 0}
        cover_rows = []
        landed_by_cast = {}
        for rid, t, p in rows:
            j = json.loads(p)
            if j.get("party") != party:
                continue
            if j["state"] == "issued" and j.get("reason") != "own":
                issued[j["order_id"]] = j["kind"]
                kinds[j["kind"]] = kinds.get(j["kind"], 0) + 1
            if j["state"] == "cancelled" and j.get("reason") in ("other_interrupt", "covered"):
                cover[j["reason"]] += 1
                cover_rows.append({"row": rid, "t_s": round((t - opened) / 1000, 3), "kind": j["kind"], "bot": j.get("bot"),
                                   "reason": j["reason"], "order_id": j["order_id"], "cast_id": j.get("cast_id")})
            if j.get("bot") == a.human:
                cover["human_records"] += 1
                cover_rows.append({"row": rid, "t_s": round((t - opened) / 1000, 3), "kind": j["kind"], "bot": a.human,
                                   "state": j["state"], "reason": j.get("reason"), "order_id": j["order_id"], "cast_id": j.get("cast_id")})
            if j["kind"] == "kick" and j["state"] == "landed" and j.get("cast_id"):
                landed_by_cast.setdefault(j["cast_id"], []).append(j.get("bot"))
        lines = []
        for rid, t, p in con.execute(
                "select id, t, payload from event where subsystem='Group' and feature='controller' and type='chat' and t between ? and ?",
                (opened - 5000, ended + 2000)):
            j = json.loads(p)
            if j.get("party") != party:
                continue
            ids = [int(x) for x in j["orders"].split(",") if x]
            lines.append({"row": rid, "t_s": round((t - opened) / 1000, 3), "text": j["text"], "kinds": j["kinds"],
                          "orders": ids, "matched": all(i in issued for i in ids), "dropped": j.get("dropped", 0)})
        said = set()
        named = set()
        for line in lines:
            said.update(k for k in line["kinds"].split(",") if k)
            named.update(line["orders"])
        doubled = {c: b for c, b in landed_by_cast.items() if len(b) > 1}
        rec = {"encounter": enc, "result": result, "duration_s": round((ended - opened) / 1000, 1), "deaths": deaths,
               "party": party, "humans": a.human in names, "orders_issued": len(issued), "orders_by_kind": kinds,
               "lines": len(lines), "lines_matched": sum(1 for l in lines if l["matched"]),
               "kinds_said": sorted(said), "kinds_unsaid": sorted(set(kinds) - said),
               "orders_named": len(named & set(issued)), "cover": cover, "doubled_kicks": doubled,
               "cover_rows": cover_rows, "chat": lines}
        out.append(rec)
        print(f"== encounter {enc} party {party} {result} {rec['duration_s']} s deaths {deaths} human {rec['humans']}: "
              f"orders {len(issued)} {kinds}; lines {len(lines)} (matched {rec['lines_matched']}); kinds said {rec['kinds_said']} "
              f"unsaid {rec['kinds_unsaid']}; orders named {rec['orders_named']}/{len(issued)}; cover {cover}; doubled kicks {len(doubled)}")
        for c in cover_rows:
            print(f"   cover {c}")
        for l in lines:
            print(f"   {l['t_s']:8.3f}s [{l['kinds']}] {l['text']}  (orders {','.join(map(str, l['orders']))}{'' if l['matched'] else ' UNMATCHED'})")
    if a.json:
        json.dump(out, open(a.json, "w"), indent=1)


if __name__ == "__main__":
    main()
