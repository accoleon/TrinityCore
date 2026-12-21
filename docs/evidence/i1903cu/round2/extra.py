#!/usr/bin/env python3
"""The first gather's stand (chain 12) per party, beside ../i1903cq/stand.py: survivors at +15/+30/+60 s, the tank in a lasting
ground area (stand_pack in_ground) and the lane's ground steps against the hazard escape's claims, the tagger's arrival, the
Spirit of Hunger's death time, the Starvation Effigies' time to die, focus orders by target and the stand_focus ranking.
Usage: extra.py DB RUN [--skip SFX,...]"""
import bisect, collections, json, math, sqlite3, statistics, sys
db, run = sys.argv[1], int(sys.argv[2])
SKIP = set(sys.argv[sys.argv.index("--skip") + 1].split(",")) if "--skip" in sys.argv else set()
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
names = {g: n for g, n in c.execute("select guid,name from bot")}
EFFIGY, SPIRIT = 245567, 245855
ROSTER = {"Viadok", "Kukokarn", "Tuflashor", "Tretrarrei", "Saedraglia"}


def med(v):
    return statistics.median(v) if v else None


def fmt(x, d=1):
    return "-" if x is None else f"{x:.{d}f}"


# The stand: the first chain-12 'stand' row of each party's tank.
stand = {}
for g, t, p in c.execute("select guid,t,payload from event where run_id=? and type='chain' and json_extract(payload,'$.result')='stand' "
                         "and json_extract(payload,'$.chain')=12 order by t", (run,)):
    d = json.loads(p)
    sfx = names.get(g, "?")[6:]
    if sfx in SKIP or d["group"] in {v["group"] for v in stand.values()}:
        continue
    stand[sfx] = {"t": t, "tank": g, "group": d["group"], "party": int(d["group"].split("-")[-1], 16)}
members = collections.defaultdict(list)
for g, n in names.items():
    if n[-2:] in stand and n[:-2] in ROSTER:
        members[n[-2:]].append(g)

# Parties staged (a chain-12 'begin') against parties reaching the stand.
began = {names.get(g, "?")[6:] for (g,) in c.execute("select guid from event where run_id=? and type='chain' and "
                                                       "json_extract(payload,'$.result')='begin' and json_extract(payload,'$.chain')=12", (run,))}
began -= SKIP
print(f"run {run}: parties with a first gather {len(began)}, reaching the stand {len(stand)} ({','.join(sorted(stand))})")

# Survivors.
deaths = collections.defaultdict(list)
for g, t in c.execute("select guid,t from event where run_id=? and type='died'", (run,)):
    deaths[g].append(t)
print("\n== Alive at stand +15/+30/+60 s (tank; members of 5)")
print("party  tank15 tank30 tank60  mem15 mem30 mem60")
agg = collections.defaultdict(list)
for sfx in sorted(stand):
    st = stand[sfx]["t"]
    row = []
    for who in ("tank", "mem"):
        for dt in (15, 30, 60):
            gs = [stand[sfx]["tank"]] if who == "tank" else members[sfx]
            alive = sum(1 for g in gs if not any(st - 60000 <= t <= st + dt * 1000 for t in deaths[g]))
            row.append(alive)
            agg[(who, dt)].append(alive)
    print(f"{sfx:5s} " + " ".join(f"{x:6d}" for x in row))
n = len(stand)
print("tank alive +15/+30/+60: " + ", ".join(f"{sum(agg[('tank', d)])}/{n}" for d in (15, 30, 60))
      + "; members alive mean: " + " / ".join(fmt(statistics.mean(agg[('mem', d)]) if n else None, 2) for d in (15, 30, 60)))

# Ground under the tank, the lane's ground steps and the hazard escape's claims (+0..+30 s).
print("\n== The tank in a lasting ground area (stand_pack in_ground, +0..+30 s) and who stepped it out")
print("party  rows  in_ground  share  lane_ground_steps  ground_none  escape_claims  pile_steps")
tot = collections.Counter()
for sfx in sorted(stand):
    st, g = stand[sfx]["t"], stand[sfx]["tank"]
    rows = [json.loads(p) for (p,) in c.execute("select payload from event where run_id=? and guid=? and type='stand_pack' and t between ? and ?",
                                                 (run, g, st, st + 30000))]
    ing = sum(1 for r in rows if r.get("in_ground"))
    res = collections.Counter(json.loads(p)["result"] for (p,) in c.execute(
        "select payload from event where run_id=? and guid=? and type='stand' and t between ? and ?", (run, g, st, st + 30000)))
    lane = sum(1 for (p,) in c.execute("select payload from event where run_id=? and guid=? and type='stand' and t between ? and ? and "
                                        "json_extract(payload,'$.result')='ground_step' and json_extract(payload,'$.goal_yd') is not null",
                                        (run, g, st, st + 30000)))
    claims = c.execute("select count(*) from event where run_id=? and guid=? and type='claim' and json_extract(payload,'$.owner')='hazard' "
                       "and t between ? and ?", (run, g, st, st + 30000)).fetchone()[0]
    pile = res["ground_step"] - lane
    none = res["ground_none"] + res["ground_refused"]
    tot.update(rows=len(rows), ing=ing, lane=lane, none=none, claims=claims, pile=pile)
    print(f"{sfx:5s} {len(rows):5d} {ing:10d} {ing / len(rows) if rows else 0:6.2f} {lane:18d} {none:12d} {claims:14d} {pile:11d}")
print(f"pooled: in ground {tot['ing']}/{tot['rows']} rows ({tot['ing'] / max(1, tot['rows']):.2f}, {tot['ing'] * 0.5:.1f} s), lane ground steps "
      f"{tot['lane']}, none/refused {tot['none']}, hazard escape claims {tot['claims']}, pile steps {tot['pile']}")

# The tagger's arrival: its distance to the tank at the stand and the first time within 10 yd.
print("\n== The tagger's arrival (the bot of the chain-12 'tag' rows)")
print("party  tagger  yd_at_stand  first_within_10yd_s  tag_late_s(stand)")
arr = []
for sfx in sorted(stand):
    st, tank = stand[sfx]["t"], stand[sfx]["tank"]
    tg = c.execute("select guid from event where run_id=? and type='chain' and json_extract(payload,'$.result')='tag' and "
                   "json_extract(payload,'$.group')=? and json_extract(payload,'$.chain')=12 limit 1", (run, stand[sfx]["group"])).fetchone()
    if not tg:
        print(f"{sfx:5s} -")
        continue
    tg = tg[0]
    pos = lambda g: [(t, x, y) for t, x, y in c.execute("select t,x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by t",
                                                        (run, g, st - 20000, st + 30000))]
    tp, kp = pos(tg), pos(tank)
    kt = [t for t, _, _ in kp]

    def tank_at(t):
        i = bisect.bisect_left(kt, t)
        best = min((kp[j] for j in (i - 1, i) if 0 <= j < len(kp)), key=lambda r: abs(r[0] - t), default=None)
        return best if best and abs(best[0] - t) <= 1500 else None
    at = None
    for t, x, y in tp:
        if abs(t - st) <= 1500:
            k = tank_at(t)
            if k:
                at = math.dist((x, y), k[1:])
                break
    first = None
    for t, x, y in tp:
        k = tank_at(t)
        if k and t >= st - 15000 and math.dist((x, y), k[1:]) <= 10:
            first = (t - st) / 1000
            break
    late = c.execute("select t from event where run_id=? and guid=? and type='chain' and json_extract(payload,'$.result')='tag_late' "
                     "and json_extract(payload,'$.chain')=12 limit 1", (run, tg)).fetchone()
    arr.append(first)
    print(f"{sfx:5s} {names.get(tg, '?')[:-2]:12s} {fmt(at):>8s} {fmt(first):>14s} {fmt((late[0] - st) / 1000 if late else None):>14s}")
v = [x for x in arr if x is not None]
print(f"median first within 10 yd of the tank: {fmt(med(v))} s from the stand ({len(v)} of {len(arr)})")

# Spirit of Hunger and Starvation Effigy deaths (Group.pull.kill), Effigy summons (enemy_cast 1238760).
print("\n== Spirit of Hunger deaths and Starvation Effigies (s from the stand)")
print("party  spirit_dead_s  effigy_summons_s(-20..+60)  effigy_dead_s")
sd, ettd = [], []
for sfx in sorted(stand):
    st, grp = stand[sfx]["t"], stand[sfx]["group"]
    inst = c.execute("select json_extract(payload,'$.instance_id') from event where run_id=? and type='chain' and json_extract(payload,'$.group')=? limit 1",
                     (run, grp)).fetchone()[0]
    kills = [(t, json.loads(p)["entry"]) for t, p in c.execute("select t,payload from event where run_id=? and type='kill' and feature='pull' and "
                                                               "json_extract(payload,'$.group')=? and t between ? and ?", (run, grp, st - 20000, st + 90000))]
    spirit = [(t - st) / 1000 for t, e in kills if e == SPIRIT]
    eff = [(t - st) / 1000 for t, e in kills if e == EFFIGY]
    summ = [(t - st) / 1000 for (t,) in c.execute("select t from event where run_id=? and type='enemy_cast' and json_extract(payload,'$.spell')=1238760 "
                                                  "and json_extract(payload,'$.instance_id')=? and t between ? and ?", (run, inst, st - 20000, st + 60000))]
    if spirit:
        sd.append(spirit[0])
    for s in summ:
        later = [e for e in eff if e >= s]
        if later:
            ettd.append(later[0] - s)
    print(f"{sfx:5s} {','.join(fmt(x) for x in spirit) or '-':>12s}  {','.join(fmt(x) for x in summ) or '-':28s} {','.join(fmt(x) for x in eff) or '-'}")
print(f"Spirit dead by (median of the parties that killed it): {fmt(med(sd))} s, {len(sd)} of {len(stand)} parties; "
      f"Effigy summon to the next Effigy kill median {fmt(med(ettd))} s (n {len(ettd)})")

# Focus orders issued at the stand (+0..+30 s) by target, and the stand_focus ranking rows.
print("\n== Focus orders issued at the stand (+0..+30 s) by target entry")
fo = collections.Counter()
for sfx in sorted(stand):
    st, party = stand[sfx]["t"], stand[sfx]["party"]
    for (e,) in c.execute("select json_extract(payload,'$.target_entry') from event where run_id=? and feature='controller' and type='order' and "
                          "json_extract(payload,'$.kind')='target' and json_extract(payload,'$.state')='issued' and json_extract(payload,'$.role')='focus' "
                          "and json_extract(payload,'$.party')=? and t between ? and ?", (run, party, st, st + 30000)):
        fo[e] += 1
print(", ".join(f"{e}: {n}" for e, n in fo.most_common()))

# The Spirit of Hunger's first Starvation Effigy after its aggro (the first party damage done to that Spirit, or the first damage it
# deals a member, whichever is first) and the repeat interval (reference: begincast 3.4-4.3 s after a taunt, repeat 24.3-26.6 s).
print("\n== Starvation Effigy begincast after the Spirit's aggro, and one Spirit's repeat interval (s)")
first, rep = [], []
for sfx in sorted(stand):
    gs = members[sfx]
    inst = c.execute("select json_extract(payload,'$.instance_id') from event where run_id=? and type='chain' and json_extract(payload,'$.group')=? limit 1",
                     (run, stand[sfx]["group"])).fetchone()[0]
    casts = collections.defaultdict(list)
    for t, cg in c.execute("select t,json_extract(payload,'$.caster_guid') from event where run_id=? and type='enemy_cast_begin' and "
                           "json_extract(payload,'$.spell')=1238760 and json_extract(payload,'$.instance_id')=? order by t", (run, inst)):
        casts[cg].append(t)
    out = []
    for cg, ts in casts.items():
        tail = f"-{cg:010X}"
        q = ",".join("?" * len(gs))
        a = c.execute(f"select min(t) from event where run_id=? and guid in ({q}) and ((type='done' and json_extract(payload,'$.target_guid') like ?) or "
                      f"(type='taken' and json_extract(payload,'$.source_guid') like ?)) and t>=?", (run, *gs, "%" + tail, "%" + tail, ts[0] - 30000)).fetchone()[0]
        if a is not None and a <= ts[0]:
            first.append((ts[0] - a) / 1000)
        rep += [(y - x) / 1000 for x, y in zip(ts, ts[1:])]
        out.append(f"{cg}:{fmt((ts[0] - a) / 1000) if a is not None else '-'}/{','.join(fmt((y - x) / 1000) for x, y in zip(ts, ts[1:]))}")
    print(f"{sfx:5s} " + "  ".join(out))
print(f"first begincast after aggro median {fmt(med(first))} (n {len(first)}, {fmt(min(first)) if first else '-'}-{fmt(max(first)) if first else '-'}); "
      f"repeat median {fmt(med(rep))} (n {len(rep)})")

# The healer's distance to the tank at the stand (+0..+30 s, each healer position row against the tank's nearest within 1 s;
# reference Restoration Shaman 9.6 yd).
print("\n== The healer's distance to the tank, stand +0..+30 s (yd)")
hd_all = []
for sfx in sorted(stand):
    st, tank = stand[sfx]["t"], stand[sfx]["tank"]
    healer = next((g for g in members[sfx] if names[g].startswith("Kukokarn")), None)
    if not healer:
        continue
    kp = [(t, x, y) for t, x, y in c.execute("select t,x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by t",
                                             (run, tank, st - 1000, st + 31000))]
    kt = [t for t, _, _ in kp]
    hd = []
    last = -10000
    for t, x, y in c.execute("select t,x,y from event where run_id=? and guid=? and x is not null and t between ? and ? order by t", (run, healer, st, st + 30000)):
        if t - last < 1000:
            continue
        i = bisect.bisect_left(kt, t)
        k = min((kp[j] for j in (i - 1, i) if 0 <= j < len(kp)), key=lambda r: abs(r[0] - t), default=None)
        if k and abs(k[0] - t) <= 1000:
            hd.append(math.dist((x, y), k[1:]))
            last = t
    hd_all += hd
    print(f"{sfx:5s} median {fmt(med(hd))}  p75 {fmt(sorted(hd)[3 * len(hd) // 4] if hd else None)}  n {len(hd)}")
print(f"pooled median {fmt(med(hd_all))} yd (n {len(hd_all)})")

# Feast of Misery 1238725 taken by the party (original: after mitigation, before absorbs) per Feast channel 1238687 begun in the
# party's instance, stand -20..+60 s (reference Rq8vjW6TXLaMwYPA#1: 21.4M amount+absorbed over 4 channels, 5.4M each).
print("\n== Feast of Misery taken by the party per channel, stand -20..+60 s")
per = []
for sfx in sorted(stand):
    st = stand[sfx]["t"]
    inst = c.execute("select json_extract(payload,'$.instance_id') from event where run_id=? and type='chain' and json_extract(payload,'$.group')=? limit 1",
                     (run, stand[sfx]["group"])).fetchone()[0]
    n = c.execute("select count(*) from event where run_id=? and type='enemy_cast_begin' and json_extract(payload,'$.spell')=1238687 and "
                  "json_extract(payload,'$.instance_id')=? and t between ? and ?", (run, inst, st - 20000, st + 60000)).fetchone()[0]
    q = ",".join("?" * len(members[sfx]))
    tot = c.execute(f"select coalesce(sum(json_extract(payload,'$.original')),0) from event where run_id=? and guid in ({q}) and type='taken' and "
                    f"json_extract(payload,'$.spell')=1238725 and t between ? and ?", (run, *members[sfx], st - 20000, st + 60000)).fetchone()[0]
    if n:
        per.append(tot / n)
    print(f"{sfx:5s} channels {n}  taken {tot / 1e6:.2f}M  per channel {tot / n / 1e6 if n else 0:.2f}M")
print(f"median per channel {fmt(med(per) / 1e6 if per else None, 2)}M (reference 5.4M at +24)")
