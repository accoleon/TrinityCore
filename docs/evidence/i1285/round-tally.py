#!/usr/bin/env python3
"""Item 1285 organic acceptance: one block per finder party of a Den of Nalorakk round.

usage: round-tally.py <bots-events.sqlite> --since-ms T [--until-ms T]
Per party (Group rows' `group` after T):
  * the longest out-of-combat stretch any living follower spent more than 50 yd (3D) from its anchor (the tank):
    positions are each bot's latest row position, sampled every second; a follower is in combat while its own or the
    tank's Combat.rotation engage .. fight_end span is open; a dead follower (Combat.death died .. revived) is not
    measured; the stretch ends when the follower is within 50 yd, enters combat or dies. Pass: none over 60 s.
  * every Group.follow.unstick row, every Travel.navlink approach / cross on links 13 and 14, every Group.lead.regroup
    gave_up / extended row;
  * bosses killed of 3 (Group.pull.kill entries 241812, 244100, 246404).
"""
import bisect, json, sqlite3, sys
from collections import defaultdict

db = sys.argv[1]
a = sys.argv[2:]
since = int(a[a.index("--since-ms") + 1])
until = int(a[a.index("--until-ms") + 1]) if "--until-ms" in a else 1 << 62
LIMIT_YD, LIMIT_S = 50.0, 60.0
BOSSES = {241812: "Hoardmonger", 244100: "Sentinel", 246404: "Nalorakk"}
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = {g: n for g, n in c.execute("SELECT guid, name FROM bot")}
groups = defaultdict(set)
for g, guid in c.execute("SELECT DISTINCT json_extract(payload,'$.group'), guid FROM event WHERE t>=? AND t<? AND "
                         "subsystem='Group' AND json_extract(payload,'$.group') LIKE 'Party-%'", (since, until)):
    if guid is not None:
        groups[g].add(guid)
worst_all = 0.0
for grp in sorted(groups):
    mem = groups[grp]
    tank = next((m for m in mem if names.get(m, "").startswith("Cotank")), None)
    if tank is None:
        continue
    rows = c.execute("SELECT t, guid, subsystem, feature, type, x, y, z, payload FROM event WHERE t>=? AND t<? AND guid IN (%s) "
                     "ORDER BY t" % ",".join(map(str, mem)), (since, until)).fetchall()
    pos = defaultdict(list)       # guid -> [(t, x, y, z)]
    fight = defaultdict(list)     # guid -> [(t, open)]
    dead = defaultdict(list)      # guid -> [(t, dead)]
    lines, kills = [], set()
    t0 = rows[0][0] if rows else since
    for t, g, s, f, ty, x, y, z, p in rows:
        if x is not None:
            pos[g].append((t, x, y, z))
        if s == "Combat" and f == "rotation" and ty in ("engage", "fight_end"):
            fight[g].append((t, ty == "engage"))
        if s == "Combat" and f == "death" and ty in ("died", "revived"):
            dead[g].append((t, ty == "died"))
        d = json.loads(p) if (s, f) in (("Group", "follow"), ("Travel", "navlink"), ("Group", "lead"), ("Group", "pull")) else {}
        if (s, f, ty) == ("Group", "pull", "kill") and d.get("entry") in BOSSES and d.get("group") == grp:
            kills.add(d["entry"])
        if (s, f, ty) == ("Group", "follow", "unstick"):
            lines.append(f"  {(t - t0) / 1000:7.1f} {names[g]:8s} unstick why={d.get('why')} mode={d.get('mode')} "
                         f"teleported={d.get('teleported')} anchor_yd={d.get('anchor_yd', 0):.0f} hold_ms={d.get('hold_ms')} "
                         f"from=({d.get('from_x', x or 0):.0f},{d.get('from_y', y or 0):.0f},{d.get('from_z', z or 0):.0f})")
        if (s, f) == ("Travel", "navlink") and ty in ("approach", "cross") and d.get("link") in (13, 14) \
                and d.get("result") not in ("hop",):
            lines.append(f"  {(t - t0) / 1000:7.1f} {names[g]:8s} navlink {ty} link={d.get('link')} result={d.get('result')} "
                         f"reason={d.get('reason')} long_walk={d.get('long_walk')} to_mouth={d.get('to_mouth', 0):.0f}")
        if (s, f, ty) == ("Group", "lead", "regroup") and d.get("result") in ("gave_up", "extended"):
            lines.append(f"  {(t - t0) / 1000:7.1f} {names[g]:8s} regroup {d.get('result')} hold={d.get('hold')} "
                         f"straggler={d.get('straggler', d.get('walker'))} yd={d.get('straggler_yd', d.get('walker_yd', 0)):.0f} "
                         f"approaching={d.get('approaching')} gaining={d.get('gaining')} held_s={d.get('held_s')}")

    def state_at(series, t):
        i = bisect.bisect_right([e[0] for e in series], t)
        return series[i - 1][1] if i else False

    def pos_at(g, t):
        ser = pos[g]
        i = bisect.bisect_right([e[0] for e in ser], t)
        return ser[i - 1][1:] if i else None

    worst = (0.0, None, None)
    end = rows[-1][0] if rows else since
    for g in mem:
        if g == tank:
            continue
        run_start = None
        for t in range(t0, end + 1, 1000):
            a_ = pos_at(tank, t)
            b_ = pos_at(g, t)
            far = a_ and b_ and sum((u - v) ** 2 for u, v in zip(a_, b_)) ** 0.5 > LIMIT_YD
            ooc = not state_at(fight[g], t) and not state_at(fight[tank], t) and not state_at(dead[g], t) \
                and not state_at(dead[tank], t)
            if far and ooc:
                if run_start is None:
                    run_start = t
                dur = (t - run_start) / 1000.0
                if dur > worst[0]:
                    worst = (dur, names[g], (run_start - t0) / 1000.0)
            else:
                run_start = None
    worst_all = max(worst_all, worst[0])
    print(f"{grp} tank {names[tank]} bosses {len(kills)}/3 ({','.join(BOSSES[k] for k in sorted(kills))}) "
          f"longest ooc >{LIMIT_YD:.0f} yd: {worst[0]:.0f} s ({worst[1]} from +{worst[2]} s) "
          f"{'PASS' if worst[0] <= LIMIT_S else 'FAIL'}")
    for l in lines:
        print(l)
print(f"worst over all parties: {worst_all:.0f} s ({'PASS' if worst_all <= LIMIT_S else 'FAIL'})")
