#!/usr/bin/env python3
"""i1903cx reader: the gather capacity lane's decisions and outcomes per party, wipes and where, route pull at 30 min.

Usage: capacity.py DB RUN [--minutes 30]
Rows: Group.pull.capacity (decide/outcome/learn), Group.run.keystone result=running (key start), Group.pull.route_pull,
Group.wipe.wipe, Group.pull.chain result=stand.
"""
import json
import sqlite3
import sys

BOSSES = {241812: "Hoardmonger", 244100: "Sentinel", 246404: "Nalorakk"}


def main():
    db, run = sys.argv[1], int(sys.argv[2])
    minutes = float(sys.argv[sys.argv.index("--minutes") + 1]) if "--minutes" in sys.argv else 30.0
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    rows = con.execute(
        "SELECT t, feature, type, payload FROM event WHERE run_id=? AND subsystem='Group' AND ("
        "(feature='pull' AND type IN ('capacity','route_pull','chain','kill')) OR (feature='run' AND type='keystone') "
        "OR (feature='wipe' AND type='wipe')) ORDER BY id", (run,)).fetchall()
    parties = {}
    for t, feature, typ, payload in rows:
        p = json.loads(payload)
        g = p.get("group")
        if not g:
            continue
        party = parties.setdefault(g, {"start": None, "level": None, "holder": "", "decide": [], "outcome": [], "route": [],
                                       "wipes": [], "stands": [], "bosses": []})
        if feature == "run" and p.get("result") == "running" and party["start"] is None:
            party["start"], party["level"], party["holder"] = t, p.get("level"), p.get("holder", "")
        elif typ == "capacity" and p.get("result") == "decide":
            party["decide"].append((t, p))
        elif typ == "capacity" and p.get("result") == "outcome":
            party["outcome"].append((t, p))
        elif typ == "route_pull":
            party["route"].append((t, p.get("route_pull")))
        elif typ == "kill" and p.get("entry") in BOSSES:
            party["bosses"].append((t, BOSSES[p["entry"]]))
        elif typ == "wipe":
            party["wipes"].append(t)
        elif typ == "chain" and p.get("result") == "stand":
            party["stands"].append((t, p.get("chain")))

    def rel(party, t):
        return (t - party["start"]) / 1000.0 if party["start"] else float("nan")

    def pull_at(party, t):
        last = None
        for rt, number in party["route"]:
            if rt <= t:
                last = number
        return last

    print("## Decisions (Group.pull.capacity result=decide) and their outcomes\n")
    print("| party | key | seq | t key s | chain | route pulls | chosen/ceiling | reason | candidates (n:kill/survival pass) "
          "| proj kill s | outcome | fight s | kill from stand s | proj inflow | inflow | proj damage | damage | tank min % |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for g, party in sorted(parties.items(), key=lambda kv: kv[1]["holder"]):
        outcomes = {p["seq"]: (t, p) for t, p in party["outcome"]}
        name = party["holder"][-2:] or g[-2:]
        for t, d in party["decide"]:
            o = outcomes.get(d["seq"], (None, {}))[1]
            print(f"| {name} | {d.get('key_level')} | {d['seq']} | {rel(party, t):.0f} | {d['chain']} | {d['route_pulls']} | "
                  f"{d['chosen']}/{d['ceiling']} | {d['reason']} | {d['candidates'].strip()} | {d['proj_kill_s']:.0f} | "
                  f"{o.get('outcome', 'open')} | {o.get('fight_s', float('nan')):.0f} | {o.get('kill_from_stand_s', float('nan')):.0f} | "
                  f"{d['proj_inflow'] / 1000:.0f}k | {o.get('inflow', float('nan')) / 1000:.0f}k | {d['proj_damage'] / 1e6:.2f}M | "
                  f"{o.get('damage', float('nan')) / 1e6:.2f}M | {o.get('tank_min_pct', float('nan')):.0f} |")

    print(f"\n## Per party: wipes and where, route pull at {minutes:.0f} min\n")
    print(f"| party | key | wipes | wipe at (key s @ route pull) | route pull at {minutes:.0f} min | last route pull (key s) | bosses killed (key s) | first decision -> outcome |")
    print("|---|---|---|---|---|---|---|---|")
    for g, party in sorted(parties.items(), key=lambda kv: kv[1]["holder"]):
        if party["start"] is None:
            continue
        cut = party["start"] + minutes * 60000
        wipes = [w for w in party["wipes"] if w <= cut]
        where = " ".join(f"{rel(party, w):.0f}@{pull_at(party, w)}" for w in wipes)
        route = [(rt, n) for rt, n in party["route"] if rt <= cut]
        last = route[-1] if route else (None, None)
        first = party["decide"][0][1] if party["decide"] else None
        fo = next((p for _, p in party["outcome"] if first and p["seq"] == first["seq"]), None)
        firstcell = (f"{first['chosen']}/{first['ceiling']} -> {fo['outcome'] if fo else 'open'}"
                     f"{' ' + format(fo['fight_s'], '.0f') + ' s' if fo else ''}") if first else "-"
        print(f"| {party['holder'][-2:]} | {party['level']} | {len(wipes)} | {where} | {last[1]} | "
              f"{rel(party, last[0]) if last[0] else float('nan'):.0f} | "
              f"{' '.join(f'{name} {rel(party, bt):.0f}' for bt, name in party['bosses'] if bt <= cut) or '-'} | {firstcell} |")

    errs = []
    for party in parties.values():
        outcomes = {p["seq"]: p for _, p in party["outcome"]}
        for _, d in party["decide"]:
            o = outcomes.get(d["seq"])
            if o and o.get("inflow") and d["proj_inflow"]:
                errs.append((party["level"], o["outcome"], d["chosen"], o["inflow"] / d["proj_inflow"],
                             o["damage"] / d["proj_damage"] if d["proj_damage"] else float("nan"),
                             (o["fight_s"] / d["proj_kill_s"]) if o["outcome"] == "kill" and d["proj_kill_s"] > 0 else None))
    print("\n## Projection error (measured / projected), per closed decision\n")
    print("| key | outcome | chosen | inflow ratio | damage ratio | kill time ratio |")
    print("|---|---|---|---|---|---|")
    for level, outcome, chosen, ri, rd, rk in sorted(errs, key=lambda e: (e[0] or 0, e[2])):
        print(f"| {level} | {outcome} | {chosen} | {ri:.2f} | {rd:.2f} | {'-' if rk is None else format(rk, '.2f')} |")


if __name__ == "__main__":
    main()
