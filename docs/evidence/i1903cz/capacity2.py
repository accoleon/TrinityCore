#!/usr/bin/env python3
"""i1903cz reader: the gather capacity lane with every member's survival - decisions, projected against measured survival per
member, wipes and where, the killers by role, route pull at N min, bosses, and the entry rows learned.

Usage: capacity2.py DB RUN [--minutes 30]
Rows: Group.pull.capacity (decide/outcome/learn/incoming), Group.run.keystone result=running (key start), Group.pull.route_pull,
Group.wipe.wipe, Group.pull.chain result=stand_moved|stand_dropped, Group.pull.kill, Combat.death (died), bot (name, class).
"""
import json
import sqlite3
import statistics
import sys
from collections import Counter, defaultdict

BOSSES = {241812: "Hoardmonger", 244100: "Sentinel", 246404: "Nalorakk"}
ROLE = {10: "tank (Brewmaster)", 7: "healer (Restoration)", 11: "Feral", 1: "Arms", 4: "Outlaw"}


def main():
    db, run = sys.argv[1], int(sys.argv[2])
    minutes = float(sys.argv[sys.argv.index("--minutes") + 1]) if "--minutes" in sys.argv else 30.0
    con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    names = {g: (n, c) for g, n, c in con.execute("SELECT guid, name, class FROM bot")}
    rows = con.execute(
        "SELECT t, guid, subsystem, feature, type, payload FROM event WHERE run_id=? AND ((subsystem='Group' AND ("
        "(feature='pull' AND type IN ('capacity','route_pull','chain','kill')) OR (feature='run' AND type='keystone') "
        "OR (feature='wipe' AND type='wipe'))) OR (subsystem='Combat' AND feature='death')) ORDER BY id", (run,)).fetchall()
    parties = {}
    deaths = []
    for t, guid, sub, feature, typ, payload in rows:
        p = json.loads(payload)
        if sub == "Combat":
            if typ == "died" and p.get("instance"):
                deaths.append((t, guid, p))
            continue
        g = p.get("group")
        if not g:
            continue
        party = parties.setdefault(g, {"start": None, "level": None, "holder": "", "decide": [], "outcome": [], "route": [],
                                       "wipes": [], "stands": [], "bosses": [], "learn": [], "incoming": [], "members": set()})
        if feature == "run" and p.get("result") == "running" and party["start"] is None:
            party["start"], party["level"], party["holder"] = t, p.get("level"), p.get("holder", "")
        elif typ == "capacity" and p.get("result") in ("decide", "outcome", "learn", "incoming"):
            party[p["result"]].append((t, p))
            for m in p.get("members", "").split():
                party["members"].add(m.split(":")[0])
        elif typ == "route_pull":
            party["route"].append((t, p.get("route_pull")))
        elif typ == "kill" and p.get("entry") in BOSSES:
            party["bosses"].append((t, BOSSES[p["entry"]]))
        elif typ == "wipe":
            party["wipes"].append(t)
        elif typ == "chain" and p.get("result") in ("stand_moved", "stand_dropped"):
            party["stands"].append((t, p))

    def rel(party, t):
        return (t - party["start"]) / 1000.0 if party["start"] else float("nan")

    def pull_at(party, t):
        last = None
        for rt, number in party["route"]:
            if rt <= t:
                last = number
        return last

    def tag(party):
        return party["holder"][-2:] if party["holder"] else "?"

    order = sorted((p for p in parties.values() if p["start"] is not None), key=tag)
    print("## Decisions (Group.pull.capacity result=decide) and their outcomes\n")
    print("Candidates: `n:kill/survival` with the weakest member's role (t/h/d) and pass (+/-). Members: `name:role:projected "
          "survival:lowest health %:death s` (from the decision's first creature fighting).\n")
    print("| party | key | seq | t key s | route pulls | chosen/ceiling | reason | candidates | proj kill (draw) s | outcome | fight s | draw s "
          "| proj damage | damage | members |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    surv_pairs = []
    for party in order:
        outcomes = {p["seq"]: p for _, p in party["outcome"]}
        for t, d in party["decide"]:
            o = outcomes.get(d["seq"], {})
            members = o.get("members", d.get("members", ""))
            for m in o.get("members", "").split():
                f = m.split(":")
                if len(f) == 5:
                    surv_pairs.append((party["level"], o["outcome"], f[1], f[2], int(f[3]), f[4], d["proj_kill_s"]))
            print(f"| {tag(party)} | {d.get('key_level')} | {d['seq']} | {rel(party, t):.0f} | {d['route_pulls']} | {d['chosen']}/{d['ceiling']} | "
                  f"{d['reason']} | {d['candidates'].strip()} | {d['proj_kill_s']:.0f} ({d.get('proj_draw_s', 0):.0f}) | {o.get('outcome', 'open')} | "
                  f"{o.get('fight_s', float('nan')):.0f} | {o.get('draw_s', float('nan')):.0f} | {d['proj_damage'] / 1e6:.2f}M | "
                  f"{o.get('damage', float('nan')) / 1e6:.2f}M | {members.strip()} |")

    print(f"\n## Per party: wipes and where, route pull at {minutes:.0f} min, bosses\n")
    print(f"| party | key | wipes | wipe at (key s @ route pull) | route pull at {minutes:.0f} min | last route pull (key s) | bosses killed (key s) "
          "| first decision -> outcome | forced decisions | stands moved / dropped |")
    print("|---|---|---|---|---|---|---|---|---|---|")
    wipe_where = Counter()
    for party in order:
        cut = party["start"] + minutes * 60000
        wipes = [w for w in party["wipes"] if w <= cut]
        for w in wipes:
            wipe_where[(party["level"], pull_at(party, w))] += 1
        where = " ".join(f"{rel(party, w):.0f}@{pull_at(party, w)}" for w in wipes)
        route = [(rt, n) for rt, n in party["route"] if rt <= cut]
        last = route[-1] if route else (None, None)
        first = party["decide"][0][1] if party["decide"] else None
        fo = next((p for _, p in party["outcome"] if first and p["seq"] == first["seq"]), None)
        firstcell = (f"{first['chosen']}/{first['ceiling']} -> {fo['outcome'] if fo else 'open'}"
                     f"{' ' + format(fo['fight_s'], '.0f') + ' s' if fo else ''}") if first else "-"
        forced = sum(1 for t, d in party["decide"] if d.get("forced") and t <= cut)
        moved = sum(1 for t, s in party["stands"] if s["result"] == "stand_moved" and t <= cut)
        dropped = sum(1 for t, s in party["stands"] if s["result"] == "stand_dropped" and t <= cut)
        print(f"| {tag(party)} | {party['level']} | {len(wipes)} | {where} | {last[1]} | "
              f"{rel(party, last[0]) if last[0] else float('nan'):.0f} | "
              f"{' '.join(f'{name} {rel(party, bt):.0f}' for bt, name in party['bosses'] if bt <= cut) or '-'} | {firstcell} | {forced} | {moved} / {dropped} |")
    print("\nWipes by route pull: " + ", ".join(f"+{lv} rp {rp}: {n}" for (lv, rp), n in sorted(wipe_where.items(), key=lambda kv: (kv[0][0] or 0, kv[0][1] or 0))))

    # The killers by role: deaths inside the parties' windows, by the dead member's role and the killer.
    member_party = {}
    for party in order:
        for n in party["members"]:
            member_party[n] = party
    by_role, by_killer = Counter(), Counter()
    for t, guid, p in deaths:
        name, cls = names.get(guid, ("?", 0))
        party = member_party.get(name)
        if not party or t > party["start"] + minutes * 60000 or t < party["start"] or party["level"] != 24:
            continue
        by_role[ROLE.get(cls, str(cls))] += 1
        by_killer[(p.get("killer_name"), ROLE.get(cls, str(cls)))] += 1
    print(f"\n## Deaths of +24 members inside {minutes:.0f} min, by role\n")
    print("| role | deaths |\n|---|---|")
    for r, n in by_role.most_common():
        print(f"| {r} | {n} |")
    print("\n| killer | dead role | deaths |\n|---|---|---|")
    for (k, r), n in by_killer.most_common(15):
        print(f"| {k} | {r} | {n} |")

    print("\n## Projected against measured survival per member (closed decisions)\n")
    print("A member counts as `died` when it died inside the decision's fight; `proj < kill x1.5` is a member the projection named short.\n")
    print("| key | outcome | role | members | died | projected survival median (s) | died with projection inf | died with projection < kill x1.5 | lowest health % median (alive) |")
    print("|---|---|---|---|---|---|---|---|---|")
    groups = defaultdict(list)
    for level, outcome, role, proj, minpct, death, kill in surv_pairs:
        groups[(level, outcome, role)].append((proj, minpct, death, kill))
    for (level, outcome, role), v in sorted(groups.items(), key=lambda kv: (kv[0][0] or 0, kv[0][1], kv[0][2])):
        died = [x for x in v if x[2] != "inf"]
        finite = [float(x[0]) for x in v if x[0] != "inf"]
        inf_died = sum(1 for x in died if x[0] == "inf")
        short_died = sum(1 for x in died if x[0] != "inf" and float(x[0]) < 1.5 * x[3])
        alive = [x[1] for x in v if x[2] == "inf"]
        print(f"| {level} | {outcome} | {role} | {len(v)} | {len(died)} | {statistics.median(finite) if finite else 'inf'} | {inf_died} | {short_died} | "
              f"{statistics.median(alive) if alive else '-'} |")

    print("\n## Projection error (measured / projected), closed decisions\n")
    print("| key | outcome | n | damage ratio median (min-max) | kill time ratio median (min-max) | draw measured median s | draw projected median s |")
    print("|---|---|---|---|---|---|---|")
    err = defaultdict(lambda: ([], [], [], []))
    for party in order:
        outcomes = {p["seq"]: p for _, p in party["outcome"]}
        for _, d in party["decide"]:
            o = outcomes.get(d["seq"])
            if not o:
                continue
            e = err[(party["level"], o["outcome"])]
            if d["proj_damage"]:
                e[0].append(o["damage"] / d["proj_damage"])
            if o["outcome"] == "kill" and d["proj_kill_s"] > 0:
                e[1].append(o["fight_s"] / d["proj_kill_s"])
            if o.get("draw_s", -1) >= 0:
                e[2].append(o["draw_s"])
            e[3].append(d.get("proj_draw_s", 0))
    def mm(v):
        return f"{statistics.median(v):.2f} ({min(v):.2f}-{max(v):.2f})" if v else "-"
    for (level, outcome), (dr, kr, dm, dp) in sorted(err.items(), key=lambda kv: (kv[0][0] or 0, kv[0][1])):
        print(f"| {level} | {outcome} | {len(dp)} | {mm(dr)} | {mm(kr)} | {statistics.median(dm) if dm else '-'} | {statistics.median(dp):.1f} |")

    print("\n## The last model per party (Group.pull.capacity result=learn)\n")
    print("| party | segments | M | a | draw s | tank reach | other reach | party heal | scale | curve (n:measured/seed /s) |")
    print("|---|---|---|---|---|---|---|---|---|---|")
    for party in order:
        if party["learn"]:
            l = party["learn"][-1][1]
            print(f"| {tag(party)} | {l['segment']} | {l['damage_mult']:.2f} | {l['aoe_exp']:.2f} | {l['draw_s']:.1f} | {l['tank_reach']:.2f} | "
                  f"{l['other_reach']:.2f} | {l['party_heal'] / 1000:.0f}k | {l['scale']:.2f} | {l['curve'].strip()} |")

    print("\n## Entry rows after the run (the last `incoming` row per entry and key)\n")
    print("| entry | key | tank /s | others /s | weight creature-s | updates |")
    print("|---|---|---|---|---|---|")
    last, count = {}, Counter()
    for party in order:
        for t, p in party["incoming"]:
            k = (p["entry"], p["key_level"])
            count[k] += 1
            if k not in last or t >= last[k][0]:
                last[k] = (t, p)
    for k, (t, p) in sorted(last.items(), key=lambda kv: -kv[1][1]["row_tank_dps"] - kv[1][1]["row_other_dps"]):
        print(f"| {k[0]} | {k[1]} | {p['row_tank_dps'] / 1000:.1f}k | {p['row_other_dps'] / 1000:.1f}k | {p['row_weight_s']:.0f} | {count[k]} |")


if __name__ == "__main__":
    main()
