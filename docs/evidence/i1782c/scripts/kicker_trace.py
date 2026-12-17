#!/usr/bin/env python3
"""Per Lost Explorers pull: every Icebound Flames bar, the pull plan's kicker for it and who kicked it (item 1782).

Usage: kicker_trace.py <bots-events.sqlite> --encounters 1,2,... [--spell 1286922] [--json out.json]

Reads a slice's bots-events.sqlite read-only. A bar is a cast id named by a kick order of the pull's party (an issued
order, or an `own` order a bot's rotation fired on it). Per bar:
  planned  - the kicker of the kick entry the party's first issued order names (`plan_entry`), as the plan stood at that
             order: the latest `Group.controller.plan` row before it with the `plan_assign` rows of the entry applied;
  orders   - each issued order (row id, bot, plan_same_bot) and its end (landed / refused{reason} / missed / cancelled);
  kicked   - the bot whose kick landed on the bar (an order row `landed` for the cast id, the party's or an own kick);
  verdict  - planned (the planned kicker kicked it), chained (an interrupt-effect spell another bot cast at another
             target stopped it as it bounced or chained: an own row of that bot with the same kick spell on another
             target in the 150 ms before the landing), other (another bot kicked it), ended (the caster ended it, or the
             kill), completed (nobody stopped it); doubled when two kicks landed on it, wasted when a fired ordered kick
             missed. A chained bar also reports whether the planned kicker's kick stayed unspent (its order cancelled or
             refused, none fired).
"""
import argparse
import json
import sqlite3
import sys


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("db")
    ap.add_argument("--encounters", required=True)
    ap.add_argument("--spell", type=int, default=1286922)
    ap.add_argument("--json")
    a = ap.parse_args()
    db = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    out = []
    tot = {"bars": 0, "planned_kicker": 0, "chained": 0, "chained_unspent": 0, "other_kicker": 0, "ended": 0, "completed": 0, "doubled": 0, "wasted": 0,
           "orders": 0, "orders_same": 0}
    for enc in [int(x) for x in a.encounters.split(",")]:
        row = db.execute("select instance_id, opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
        if not row:
            continue
        inst, o, end = row
        plans = db.execute("select id, t, payload from event where subsystem='Group' and feature='controller' and type='plan' "
                           "and json_extract(payload,'$.instance')=? and t between ? and ? order by t", (inst, o - 900000, end + 2000)).fetchall()
        if not plans:
            print(f"== encounter {enc}: no plan rows")
            continue
        party = json.loads(plans[-1][2])["party"]
        plans = [(pid, t, {e["id"]: e for e in json.loads(p)["plan"]}) for pid, t, p in plans]
        assigns = [(rid, t, json.loads(p)) for rid, t, p in db.execute(
            "select id, t, payload from event where subsystem='Group' and feature='controller' and type='plan_assign' "
            "and json_extract(payload,'$.instance')=? and t between ? and ? order by t", (inst, o - 5000, end + 2000))]
        orders = [(rid, t, json.loads(p)) for rid, t, p in db.execute(
            "select id, t, payload from event where subsystem='Group' and feature='controller' and type='order' "
            "and json_extract(payload,'$.kind')='kick' and json_extract(payload,'$.spell')=? and t between ? and ? "
            "and json_extract(payload,'$.party') in (?, 0) order by t",
            (a.spell, o - 1000, end + 2000, party))]
        # own kicks of other parties share the spell; keep the instance's casters only: the cast ids the party's orders name,
        # and an own kick on the caster those orders name that landed before any order (a bar with no order)
        party_casts = {j["cast_id"] for _, _, j in orders if j["party"] == party and j.get("cast_id")}
        party_casters = {j["target_guid"] for _, _, j in orders if j["party"] == party and j.get("target_guid")}
        players = {n for (n,) in db.execute("select name from encounter_player where encounter=?", (enc,))}
        party_casts |= {j["cast_id"] for _, _, j in orders if j["party"] == 0 and j.get("cast_id") and j.get("caster_guid") in party_casters
                        and j["state"] == "landed" and j["bot"] in players}
        bars = {}
        for rid, t, j in orders:
            cid = j.get("cast_id")
            if not cid or cid not in party_casts:
                continue
            bars.setdefault(cid, []).append((rid, t, j))

        def planned_at(entry_id, t):
            entry = None
            for _, pt, entries in plans:
                if pt <= t and entry_id in entries:
                    entry = dict(entries[entry_id])
            if entry is None:
                return None, None
            src = "plan"
            for arid, at, j in assigns:
                if at <= t and j.get("entry") == entry_id and j.get("bot"):
                    entry["bot"] = j["bot"]
                    src = f"plan_assign row {arid}"
            return entry.get("bot"), src

        pull = []
        for cid, rows in sorted(bars.items(), key=lambda kv: kv[1][0][1]):
            issued = [(rid, t, j) for rid, t, j in rows if j["state"] == "issued" and j["party"] == party]
            first = issued[0] if issued else None
            planned, src = planned_at(first[2].get("plan_entry"), first[1]) if first and first[2].get("plan_entry") else (None, None)
            if not first:
                # no order: the plan's kick entry for the cast's time (within 10 s of the bar)
                t0 = rows[0][1] - o
                best = None
                for _, pt, entries in plans:
                    if pt > rows[0][1]:
                        break
                    for e in entries.values():
                        if e.get("kind") == "kick" and e.get("spell") == a.spell and abs(e["at_ms"] - t0) <= 10000:
                            if best is None or abs(e["at_ms"] - t0) < abs(best["at_ms"] - t0):
                                best = e
                if best:
                    planned, src = planned_at(best["id"], rows[0][1])
                    src = f"no order; entry {best['id']} {src}"
            landed = [(rid, t, j) for rid, t, j in rows if j["state"] == "landed"]
            chained_from = None
            missed_fired = [(rid, t, j) for rid, t, j in rows if j["state"] == "missed" and j["party"] == party]
            ends = {}
            for rid, t, j in rows:
                if j["party"] == party and j["state"] not in ("issued", "accepted", "fired"):
                    ends[j["order_id"]] = f"{j['state']}{'{' + j['reason'] + '}' if j.get('reason') else ''}"
            cancelled = [j.get("reason") for _, _, j in rows if j["state"] == "cancelled"]
            if landed:
                kicker = landed[0][2]["bot"]
                verdict = "planned" if planned and kicker == planned else "other"
                lrid, lt, lj = landed[0]
                if verdict == "other" and lj["party"] == 0:
                    aimed = db.execute(
                        "select id, json_extract(payload,'$.target_guid') from event where subsystem='Group' and feature='controller' "
                        "and type='order' and json_extract(payload,'$.kind')='kick' and json_extract(payload,'$.party')=0 "
                        "and json_extract(payload,'$.bot')=? and json_extract(payload,'$.kick_spell')=? and t between ? and ? "
                        "and json_extract(payload,'$.target_guid')!=? order by id",
                        (kicker, lj.get("kick_spell"), lt - 150, lt, lj.get("target_guid"))).fetchall()
                    if aimed:
                        verdict = "chained"
                        chained_from = aimed[0][0]
            elif any(r in ("cast_ended", "caster_dead") for r in cancelled):
                kicker, verdict = None, "ended"
            else:
                kicker, verdict = None, "completed"
            bar = {"cast_id": cid, "t_s": round((rows[0][1] - o) / 1000.0, 3), "plan_entry": first[2].get("plan_entry") if first else None,
                   "planned": planned, "planned_from": src, "kicked": kicker, "kick_row": landed[0][0] if landed else None,
                   "verdict": verdict, "doubled": len(landed) > 1, "wasted": len(missed_fired), "chained_from_row": chained_from,
                   "orders": [{"row": rid, "t_s": round((t - o) / 1000.0, 3), "order_id": j["order_id"], "bot": j["bot"],
                               "same": j.get("plan_same_bot"), "end": ends.get(j["order_id"], "open")} for rid, t, j in issued]}
            pull.append(bar)
            tot["bars"] += 1
            tot["planned_kicker" if verdict == "planned" else "other_kicker" if verdict == "other" else verdict] += 1
            if verdict == "chained":
                mine = [x for x in bar["orders"] if x["bot"] == planned]
                fired = [rid for rid, t, j in rows if j["state"] in ("fired", "missed") and j["bot"] == planned and j["party"] == party]
                bar["planned_unspent"] = not fired
                bar["planned_order_end"] = [x["end"] for x in mine]
                tot["chained_unspent"] += 1 if not fired else 0
            tot["doubled"] += 1 if bar["doubled"] else 0
            tot["wasted"] += bar["wasted"]
            tot["orders"] += len(issued)
            tot["orders_same"] += sum(1 for _, _, j in issued if j.get("plan_same_bot"))
        # bars the party's timeline saw open (a cast bar of the caster its orders name) that no order or kick names:
        # ended when the bar closed before its landing (the caster or its script stopped it), completed otherwise
        known = [b["t_s"] for b in pull]
        opened = {}
        for rid, t, p in db.execute(
                "select id, t, payload from event where subsystem='Combat' and feature='timeline' and type='entry' "
                "and json_extract(payload,'$.party')=? and json_extract(payload,'$.spell')=? "
                "and json_extract(payload,'$.source')='cast_bar' and t between ? and ? order by t", (party, a.spell, o - 1000, end + 2000)):
            j = json.loads(p)
            if j.get("caster_guid") not in party_casters:
                continue
            if j["state"] == "added":
                opened[j["caster_guid"]] = (rid, t, j)
            elif j["state"] == "removed" and j["caster_guid"] in opened:
                arid, at, aj = opened.pop(j["caster_guid"])
                ts = round((at - o) / 1000.0, 3)
                if any(abs(ts - k) < 1.5 for k in known):
                    continue
                lasted = t - at
                verdict = "ended" if lasted < int(aj.get("land_ms") or 0) - 300 else "completed"
                bar = {"cast_id": None, "t_s": ts, "plan_entry": None, "planned": None, "planned_from": f"timeline row {arid}",
                       "kicked": None, "kick_row": None, "verdict": verdict, "doubled": False, "wasted": 0, "chained_from_row": None,
                       "orders": [], "bar_ms": lasted}
                pull.append(bar)
                tot["bars"] += 1
                tot[verdict] += 1
        pull.sort(key=lambda b: b["t_s"])
        out.append({"encounter": enc, "instance": inst, "party": party, "bars": pull})
        print(f"== encounter {enc} instance {inst} party {party}: {len(pull)} bars")
        for b in pull:
            ords = "; ".join(f"row {x['row']} {x['t_s']}s {x['bot']} same={x['same']} {x['end']}" for x in b["orders"])
            print(f"   {b['t_s']:>7}s cast {b['cast_id']} entry {b['plan_entry']} planned {b['planned']} ({b['planned_from']}) "
                  f"kicked {b['kicked']} (row {b['kick_row']}) -> {b['verdict']}{' DOUBLED' if b['doubled'] else ''}"
                  f"{' (aimed elsewhere at row ' + str(b['chained_from_row']) + '; planned kick unspent ' + str(b.get('planned_unspent')) + ' ' + str(b.get('planned_order_end')) + ')' if b['verdict'] == 'chained' else ''}"
                  f"{' wasted ' + str(b['wasted']) if b['wasted'] else ''} | {ords}")
    print(f"== pooled: bars {tot['bars']}, kicked by the planned kicker {tot['planned_kicker']}, stopped by a chained interrupt "
          f"{tot['chained']} (planned kick unspent {tot['chained_unspent']}), by another {tot['other_kicker']}, "
          f"ended by the caster or the kill {tot['ended']}, completed {tot['completed']}, doubled {tot['doubled']}, wasted {tot['wasted']}; "
          f"kick orders {tot['orders']}, to the plan entry's kicker {tot['orders_same']}")
    if a.json:
        with open(a.json, "w") as f:
            json.dump({"pulls": out, "total": tot}, f, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
