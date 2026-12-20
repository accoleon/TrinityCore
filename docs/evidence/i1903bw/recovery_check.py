#!/usr/bin/env python3
"""Wipe recovery per party (i1903bw check): each wipe's call (s after the key start), the regroup point (route goal against
the safe goal before it was pulled back, the wiped creatures, the creature whose home pulled it back), the run-back hold's
end, member deaths between the wipe and the resume, the resume, and the first pull after it (a route pull, or the party engaging a pack creature: the re-pull), deaths and pack kills
after it to the end of the data.
Usage: recovery_check.py DB RUN SUFFIX..."""
import json, sqlite3, sys
db, run = sys.argv[1], int(sys.argv[2])
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
NAMES = ["Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax"]
print("party | wipe s | point goal/safe (wiped, home blocker) | hold ends s | deaths before resume | resume s | re-pull s (entry) | deaths / kills after resume | end of data s")
for suf in sys.argv[3:]:
    party = [n[:12 - len(suf)] + suf for n in NAMES]
    rows = con.execute("select e.t,b.name,e.feature,e.type,e.payload from event e join bot b on b.guid=e.guid where e.run_id=? and b.name in (%s) order by e.t"
                       % ",".join("?" * 5), (run, *party)).fetchall()
    start = next((t for t, n, f, ty, p in rows if ty == "keystone" and '"running"' in p), None)
    if not start:
        print(f"{suf} | no key start"); continue
    S = lambda t: f"{(t - start) / 1000:.0f}"
    cur = None; out = []
    for t, n, f, ty, p in rows:
        d = json.loads(p) if p.startswith("{") else {}
        if f == "wipe" and ty == "wipe":
            if cur: out.append(cur)
            cur = {"wipe": t, "point": "-", "hold": [], "deaths": 0, "resume": None, "pull": None, "after_deaths": 0, "kills": 0}
        elif cur is None:
            continue
        elif f == "recovery" and ty == "point" and d.get("why") == "wipe":
            cur["point"] = f"{d.get('route_goal')}/{d.get('safe_goal', '-')} ({d.get('wiped_pack', '-')}, {d.get('home_blocker', '-')})"
        elif f == "recovery" and ty == "wipe_hold_end":
            cur["hold"].append(S(t))
        elif f == "death" and ty == "died":
            cur["after_deaths" if cur["resume"] else "deaths"] += 1
        elif f == "pull" and ty == "kill" and cur["resume"]:
            cur["kills"] += 1
        elif f == "recovery" and ty == "resume" and not cur["resume"]:
            cur["resume"] = t
        elif f == "pull" and (ty == "engaged" or (ty == "pull" and d.get("result") == "pulling")) and cur["resume"] and not cur["pull"]:
            cur["pull"] = (t, d.get("name"))
    if cur: out.append(cur)
    if not out:
        print(f"{suf} | no wipe | | | | | | {S(rows[-1][0])}")
    for w in out:
        print(f"{suf} | {S(w['wipe'])} | {w['point']} | {','.join(sorted(set(w['hold']))) or '-'} | {w['deaths']} | "
              f"{S(w['resume']) if w['resume'] else 'no'} | " + (f"{S(w['pull'][0])} ({w['pull'][1]})" if w['pull'] else "no") + f" | {w['after_deaths']} / {w['kills']} | {S(rows[-1][0])}")
