#!/usr/bin/env python3
"""Per Lost Explorers pull: every Icebound Flames cast bar and how it ended (item 1782).

Usage: bars.py <bots-events.sqlite> --encounters 1,2,... [--spell 1286922] [--json out.json]

A bar is a cast id named by the pull's kick orders (every bar that opened got an order). Its end:
  interrupted   - a kick or Avenger's Shield landed on it (an order row `landed`);
  boss_ended    - its order was cancelled `cast_ended` with no kick landed: the caster ended its own cast (Mor'zahi's
                  Command empowering Scrollsage Iku interrupts Iku's cast, `boss_lost_explorer::DoAction`);
  kill          - its order was cancelled `caster_dead` (the pull ended on it);
  completed     - none of these: the cast was not stopped.
The damage of a completed Icebound Flames (1286922, 1294562) is read from `encounter_spell` as a check.
Also per pull: kick orders matched to a plan entry, of them given to the entry's kicker (`plan_same_bot`), and doubled
(two kicks landed on one bar).
"""
import argparse
import json
import sqlite3


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("db")
    ap.add_argument("--encounters", required=True)
    ap.add_argument("--spell", type=int, default=1286922)
    ap.add_argument("--json")
    a = ap.parse_args()
    con = sqlite3.connect(f"file:{a.db}?mode=ro", uri=True)
    out = []
    tot = {"bars": 0, "interrupted": 0, "boss_ended": 0, "kill": 0, "completed": 0, "orders": 0, "planned": 0, "same": 0, "doubled": 0}
    for enc in [int(x) for x in a.encounters.split(",")]:
        opened, ended, dur = con.execute("select opened_ms, ended_ms, ended_ms - opened_ms from encounter where id=?", (enc,)).fetchone()
        names = {r[0] for r in con.execute("select name from encounter_player where encounter=?", (enc,))}
        rows = con.execute("select t, payload from event where subsystem='Group' and feature='controller' and type='order' "
                           "and json_extract(payload,'$.kind')='kick' and json_extract(payload,'$.spell')=? and t between ? and ? order by t",
                           (a.spell, opened - 3000, ended + 1000)).fetchall()
        bars = {}
        orders = planned = same = 0
        for t, p in rows:
            j = json.loads(p)
            if j["bot"] not in names:
                continue
            b = bars.setdefault(j["cast_id"], {"first_ms": t - opened, "states": []})
            b["states"].append((j["state"], j.get("reason", "")))
            if j["state"] == "issued":
                orders += 1
                if j.get("plan") == "planned":
                    planned += 1
                    same += 1 if j.get("plan_same_bot") else 0
        res = {"interrupted": 0, "boss_ended": 0, "kill": 0, "completed": 0}
        doubled = 0
        for cid, b in bars.items():
            landed = sum(1 for s, r in b["states"] if s == "landed")
            doubled += 1 if landed > 1 else 0
            if landed:
                b["end"] = "interrupted"
            elif ("cancelled", "caster_dead") in b["states"]:
                b["end"] = "kill"
            elif ("cancelled", "cast_ended") in b["states"]:
                b["end"] = "boss_ended"
            else:
                b["end"] = "completed"
            res[b["end"]] += 1
        dmg = con.execute("select count(*) from encounter_spell where encounter=? and spell in (1286922, 1294562)", (enc,)).fetchone()[0] \
            if con.execute("select count(*) from sqlite_master where name='encounter_spell'").fetchone()[0] else None
        r = {"encounter": enc, "kill_s": round(dur / 1000, 1), "bars": len(bars), **res, "doubled": doubled, "kick_orders": orders,
             "planned": planned, "same_bot": same, "icebound_damage_rows": dmg,
             "bar_list": [{"cast_id": c, "first_ms": b["first_ms"], "end": b["end"]} for c, b in bars.items()]}
        out.append(r)
        for k in ("interrupted", "boss_ended", "kill", "completed"):
            tot[k] += res[k]
        tot["bars"] += len(bars)
        tot["orders"] += orders
        tot["planned"] += planned
        tot["same"] += same
        tot["doubled"] += doubled
        print(f"pull {enc} kill {r['kill_s']} s: bars {len(bars)}, interrupted {res['interrupted']}, ended by the boss {res['boss_ended']},"
              f" ended by the kill {res['kill']}, completed {res['completed']}; doubled {doubled}; kick orders {orders}, from a plan entry"
              f" {planned}, to its kicker {same}; Icebound Flames damage rows {dmg}; bars "
              + ", ".join(f"{b['first_ms'] / 1000:.1f}s {b['end']}" for b in r["bar_list"]))
    stoppable = tot["bars"] - tot["boss_ended"] - tot["kill"]
    print(f"all: bars {tot['bars']}, interrupted {tot['interrupted']} of {stoppable} the bots could stop, completed {tot['completed']},"
          f" doubled {tot['doubled']}; kick orders {tot['orders']}, planned {tot['planned']}, to the planned kicker {tot['same']}")
    if a.json:
        with open(a.json, "w") as f:
            json.dump(out, f, indent=1)


if __name__ == "__main__":
    main()
