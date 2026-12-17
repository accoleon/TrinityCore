"""Per raid of a slice's raid finder wing 1 runs: the route from Nek'zali the Soulcoiler's death to The Twin Fangs' engage.

Usage: route_metrics.py <bots-events.sqlite> <suffix>[,<suffix>...] [--lead Thaedrelx]

Per raid (bot names end in the suffix): the route time (the `pull kill` row of Nek'zali in the lead's instance to the
first `pull engaged` row of Vexhul or Ithraz in it), every `lead regroup` hold (first `holding` row to the next
`gathered`/`gave_up` row or the walk going on) over 10 s, every member more than 60 yd from the lead for more than 15 s
(last known position of each bot on a 1 s grid, alive members only, out of the lead's fights), and the
`navlink approach` rows ending `in_mouth` per member."""
import json, math, sqlite3, sys

db, suffixes = sys.argv[1], sys.argv[2].split(",")
lead_base = sys.argv[sys.argv.index("--lead") + 1] if "--lead" in sys.argv else "Thaedrelx"
con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)

for suf in suffixes:
    members = con.execute("select guid, name from bot where name like ?", (f"%{suf}",)).fetchall()
    # a 12-character cut keeps the suffix at the end; the raid's own names come from its lead's group
    lead = next(((g, n) for g, n in members if n.startswith(lead_base[: 12 - len(suf)]) and n.endswith(suf)), None)
    if not lead:
        print(f"raid {suf}: no lead"); continue
    grp = con.execute("select json_extract(payload,'$.group'), json_extract(payload,'$.instance_id') from event where guid=? "
                      "and feature='lead' and type='regroup' order by id desc limit 1", (lead[0],)).fetchone()
    if not grp:
        print(f"raid {suf}: no regroup row"); continue
    group, inst = grp
    # instance ids and group guids restart with the worldserver: rows count from the lead's own first row
    first = con.execute("select min(t) from event where guid=?", (lead[0],)).fetchone()[0]
    died = con.execute("select min(t) from event where feature='pull' and type='kill' and json_extract(payload,'$.name')="
                       "'Nek''zali the Soulcoiler' and json_extract(payload,'$.instance_id')=? and t>?", (inst, first)).fetchone()[0]
    if not died:
        print(f"raid {suf}: Nek'zali not dead"); continue
    eng = con.execute("select min(t) from event where feature='pull' and type='engaged' and json_extract(payload,'$.name') in "
                      "('Vexhul','Ithraz') and json_extract(payload,'$.instance_id')=? and t>?", (inst, died)).fetchone()[0]
    last = con.execute("select max(t) from event").fetchone()[0]
    end = eng or last
    print(f"raid {suf} (instance {inst}, lead {lead[1]}): Nek'zali death to Twin Fangs engage "
          + (f"{(eng - died) / 1000:.1f} s" if eng else f"not reached ({(last - died) / 1000:.1f} s so far)"))

    # regroup holds
    rows = con.execute("select t, payload from event where guid=? and feature='lead' and type='regroup' and t between ? and ? order by id",
                       (lead[0], died, end)).fetchall()
    holds, cur = [], None
    for t, p in rows:
        p = json.loads(p)
        r = p.get("result")
        if r == "holding":
            if cur and t - cur[1] > 15000:
                holds.append(cur); cur = None
            if not cur:
                cur = [t, t, p.get("hold"), p.get("why")]
            cur[1] = t
            cur[3] = p.get("why")
        elif cur and r in ("gathered", "gave_up", "strung_out"):
            cur[1] = t; holds.append(cur); cur = None
    if cur:
        holds.append(cur)
    long_holds = [h for h in holds if h[1] - h[0] > 10000]
    longest = max(((h[1] - h[0]) / 1000 for h in holds), default=0.0)
    print(f"  regroup holds: {len(holds)}, longest {longest:.1f} s, over 10 s: {len(long_holds)}")
    for h in long_holds:
        print(f"    {(h[1] - h[0]) / 1000:.1f} s hold={h[2]} last why: {h[3]}")

    # stragglers: 1 s grid, last known position
    guids = [g for g, _ in members]
    names = dict(members)
    ev = con.execute(f"select guid, t, x, y, z, feature, type from event where guid in ({','.join('?' * len(guids))}) and map=3004 "
                     "and x is not null and t between ? and ? order by t", (*guids, died - 60000, end)).fetchall()
    pos, dead = {}, {}
    lead_fight = []
    idx = 0
    far_since, worst = {}, {}
    for tt in range(died, end, 1000):
        while idx < len(ev) and ev[idx][1] <= tt:
            g, t, x, y, z, f, ty = ev[idx]
            pos[g] = (x, y, z)
            if f == "death" and ty == "died":
                dead[g] = True
            if (f == "death" and ty == "revived") or (f == "death" and ty == "resurrection_answer"):
                dead[g] = False
            idx += 1
        lp = pos.get(lead[0])
        if not lp:
            continue
        for g in guids:
            if g == lead[0] or g not in pos or dead.get(g):
                far_since.pop(g, None); continue
            p = pos[g]
            d = math.sqrt((p[0] - lp[0]) ** 2 + (p[1] - lp[1]) ** 2 + (p[2] - lp[2]) ** 2)
            if d > 60:
                s = far_since.setdefault(g, (tt, d, p))
                dur = tt - s[0]
                if dur > 15000 and dur > worst.get(g, (0,))[0]:
                    worst[g] = (dur, max(d, worst.get(g, (0, 0))[1]), s[0], p)
            else:
                far_since.pop(g, None)
    print(f"  members > 60 yd behind for > 15 s: {len(worst)}")
    for g, (dur, d, t0, p) in sorted(worst.items(), key=lambda kv: -kv[1][0]):
        print(f"    {names[g]}: {dur / 1000:.0f} s (from +{(t0 - died) / 1000:.0f} s, {d:.0f} yd, at ({p[0]:.0f}, {p[1]:.0f}, {p[2]:.0f}))")

    # navlink approach loops
    loops = con.execute(f"select guid, count(*) from event where guid in ({','.join('?' * len(guids))}) and feature='navlink' "
                        "and type='approach' and json_extract(payload,'$.result')='in_mouth' and t between ? and ? group by guid "
                        "order by 2 desc", (*guids, died - 600000, end)).fetchall()
    refused = con.execute(f"select guid, count(*) from event where guid in ({','.join('?' * len(guids))}) and feature='navlink' "
                          "and type='cross' and json_extract(payload,'$.result')='refused' and t between ? and ? group by guid "
                          "order by 2 desc", (*guids, died - 600000, end)).fetchall()
    print("  approach in_mouth per member: " + (", ".join(f"{names[g]} {n}" for g, n in loops) or "none"))
    print("  cross refused per member: " + (", ".join(f"{names[g]} {n}" for g, n in refused) or "none"))

    # every follow-layer teleport of the raid's members from its first row on, by why, with where it stood
    tele = con.execute(f"select b.name, e.t, json_extract(payload,'$.why'), json_extract(payload,'$.from_x'), "
                       "json_extract(payload,'$.from_y'), json_extract(payload,'$.from_z'), json_extract(payload,'$.anchor_yd') "
                       f"from event e join bot b on b.guid=e.guid where e.guid in ({','.join('?' * len(guids))}) and feature='follow' "
                       "and type='unstick' and json_extract(payload,'$.teleported')=1 and e.t>=? order by e.id",
                       (*guids, first)).fetchall()
    by = {}
    for n, t, why, x, y, z, ayd in tele:
        by.setdefault(why, []).append(f"{n} ({x:.0f}, {y:.0f}, {z:.0f}) {ayd:.0f} yd from the anchor, {'+' if t >= died else ''}{(t - died) / 1000:.0f} s")
    altar = [r for r in tele if 335 <= r[3] <= 385 and 20 <= r[4] <= 60 and r[5] > 500]
    print(f"  teleports: {len(tele)}" + "".join(f", {w} {len(v)}" for w, v in sorted(by.items()))
          + f"; at the altar knockback island/slopes/pool (x 335-385, y 20-60): {len(altar)}")
    for w, v in sorted(by.items()):
        for line in v:
            print(f"    {w}: {line}")
    drops = con.execute(f"select b.name, json_extract(payload,'$.link'), json_extract(payload,'$.result'), json_extract(payload,'$.why'), "
                        "json_extract(payload,'$.from_x'), json_extract(payload,'$.from_y'), json_extract(payload,'$.from_z') "
                        f"from event e join bot b on b.guid=e.guid where e.guid in ({','.join('?' * len(guids))}) and feature='navlink' "
                        "and type='cross' and e.t>=? and json_extract(payload,'$.from_x') between 335 and 385 order by e.id",
                        (*guids, first)).fetchall()
    print(f"  altar nav-link crossings: " + (", ".join(f"{n} link {l} {r}{'/' + w if w else ''} from ({x:.0f}, {y:.0f}, {z:.0f})" for n, l, r, w, x, y, z in drops) or "none"))

    # Tail Whip knockbacks of the raid's members, by where each landed
    def place(x, y, z):
        if z < 510:
            return "pool"
        if 336 <= x <= 347 and 36 <= y <= 50:
            return "west rock"
        if 367 <= x <= 381 and 22 <= y <= 33 and z < 519:
            return "floor island"
        if 352 <= x <= 385 and 28 <= y <= 56 and z > 518.5:
            return "altar slope/ledge"
        return "floor"
    knocks = con.execute(f"select b.name, e.guid, e.t from event e join bot b on b.guid=e.guid where e.guid in ({','.join('?' * len(guids))}) "
                         "and feature='knockback' and type='started' and json_extract(payload,'$.spell')=1299461 and e.t>=? order by e.id",
                         (*guids, first)).fetchall()
    landed = {}
    for n, g, t in knocks:
        row = con.execute("select x, y, z from event where guid=? and feature='knockback' and type='landed' and "
                          "json_extract(payload,'$.phase')='landing' and t>=? order by id limit 1", (g, t)).fetchone()
        p = place(*row) if row else "no landing row"
        landed.setdefault(p, []).append(f"{n} ({row[0]:.0f}, {row[1]:.0f}, {row[2]:.0f})" if row else n)
    print(f"  Tail Whip knockbacks: {len(knocks)}" + "".join(f", {p} {len(v)}" for p, v in sorted(landed.items())))
    for p, v in sorted(landed.items()):
        if p != "floor":
            print(f"    {p}: " + ", ".join(v))
    # melee spots picked against the Writhing Behemoth's knockback
    spots = con.execute(f"select json_extract(payload,'$.knock_kept'), count(*) from event where guid in ({','.join('?' * len(guids))}) "
                        "and feature='spacing' and type='posture' and json_extract(payload,'$.what')='dps_spot' "
                        "and json_extract(payload,'$.reason')='knock_landing' and t>=? group by 1", (*guids, first)).fetchall()
    print("  melee spots judged against a knockback: " + (", ".join(f"{'landing kept' if k else 'no landing kept'} {c}" for k, c in spots) or "none"))
    past = con.execute("select json_extract(payload,'$.member'), x, y, z, t from event where guid=? and feature='lead' and type='regroup' "
                       "and json_extract(payload,'$.state')='walk_past' and t>=? order by id", (lead[0], first)).fetchall()
    print(f"  walk hold walked past stranded members: {len(past)}" + "".join(f"; {m} +{(t - died) / 1000:.0f} s" for m, x, y, z, t in past))
