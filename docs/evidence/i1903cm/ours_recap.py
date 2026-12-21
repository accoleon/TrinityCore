#!/usr/bin/env python3
"""The Restoration Shaman's death recap at the +24 first stand, per party and pooled.

Window: the tank's first `Group.pull.chain result=stand` row to WINDOW_S later, cut at the healer's death. Per party: the
healer's death time and killer, damage taken by source/spell (before absorbs = `original`; absorbed; health removed), the
last 6 s before the death, Razor Dive 1238439 ticks (per tick, stacks = ticks in one second), self heals (healer -> itself,
effective), heals received from others, absorbs on the healer by absorb spell, Astral Shift 108271 and Earth Shield
(383648/974) on the healer (uptime from `Metrics.aura` apply/remove and the casts), trinket uses (`Combat.cooldown.cast`
spells), the healer's distance to the tank at each hit, Razor Dive stacks per member.
Usage: ours_recap.py DB RUN WINDOW_S SUFFIX... [--json OUT]"""
import collections, json, math, sqlite3, sys

args = [a for a in sys.argv[1:]]
out_json = None
if "--json" in args:
    i = args.index("--json"); out_json = args[i + 1]; del args[i:i + 2]
db = sqlite3.connect(f"file:{args[0]}?mode=ro", uri=True)
run, win = int(args[1]), float(args[2]) * 1000
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
BASES = {"Viadok": "tank", "Kukokarn": "healer", "Tretrarreis": "Arms", "Saedragliax": "Outlaw", "Tuflashor": "Feral"}
RD, FEAST = 1238439, 1238725
DEF = {108271: "Astral Shift", 383648: "Earth Shield 383648", 974: "Earth Shield 974", 98008: "Spirit Link Totem",
       198838: "Earthen Wall Totem", 1307578: "Soulcoil Barrier", 1300642: "Condensation", 457387: "Wind Barrier"}
pool = collections.defaultdict(float)
pool_n = collections.Counter()
res = {}


def name(base, suf):
    return base[:12 - len(suf)] + suf


def rows(sql, *a):
    return db.execute(sql, a).fetchall()


for suf in args[3:]:
    g = {r: inv.get(name(b, suf)) for b, r in BASES.items()}
    h, tank = g["healer"], g["tank"]
    hname = name("Kukokarn", suf)
    st = rows("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", run, tank)
    if not st:
        print(f"== {suf}: no stand"); continue
    t0 = st[0][0]
    dr = rows("SELECT t, json_extract(payload,'$.killer_name'), json_extract(payload,'$.x'), json_extract(payload,'$.y') FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=? ORDER BY t LIMIT 1", run, h, t0)
    td = dr[0][0] if dr and dr[0][0] - t0 <= win else None
    t1 = td if td else t0 + int(win)
    span = (t1 - t0) / 1000
    tank_death = rows("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", run, tank, t0)[0][0]
    print(f"== {suf}: healer {'died +%.1f s (%s)' % ((td - t0) / 1000, dr[0][1]) if td else 'alive %.0f s' % span}; tank {'died +%.1f' % ((tank_death - t0) / 1000) if tank_death else 'alive'}")
    taken = rows("SELECT t, x, y, json_extract(payload,'$.source'), json_extract(payload,'$.source_entry'), json_extract(payload,'$.spell'), json_extract(payload,'$.original'), json_extract(payload,'$.absorbed'), json_extract(payload,'$.health_removed'), json_extract(payload,'$.absorbs'), json_extract(payload,'$.hp'), json_extract(payload,'$.max_hp'), json_extract(payload,'$.kind') FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND t>=? AND t<=? ORDER BY t", run, h, t0, t1)
    maxhp = max((r[11] for r in taken), default=1)
    by = collections.defaultdict(lambda: [0, 0, 0, 0])
    last6 = collections.defaultdict(lambda: [0, 0])
    absorbs = collections.Counter()
    rd_sec = collections.Counter()
    rd_ticks = []
    for t, x, y, src, ent, sp, orig, ab, hr, abs_s, hp, mx, kind in taken:
        k = (src if ent else "player", sp)
        b = by[k]; b[0] += orig; b[1] += ab; b[2] += hr; b[3] += 1
        if td and t >= td - 6000:
            l = last6[k]; l[0] += orig; l[1] += hr
        for part in (abs_s or "").replace("|", ",").split(","):
            if ":" in part:
                a, v = part.split(":"); absorbs[int(a)] += int(v)
        if sp == RD:
            rd_sec[(t - t0) // 1000] += 1; rd_ticks.append(orig)
    tot = sum(b[0] for b in by.values())
    print(f"  taken (before absorbs) {tot / 1e6:.2f}M = {tot / span / 1000:.0f}k/s; max hp {maxhp / 1e6:.2f}M")
    for k, b in sorted(by.items(), key=lambda kv: -kv[1][0])[:6]:
        print(f"    {k[0]} {k[1]}: {b[0] / 1e6:.2f}M ({b[0] / span / 1000:.0f}k/s) absorbed {b[1] / 1e6:.2f}M removed {b[2] / 1e6:.2f}M n={b[3]}")
    if td:
        print("  last 6 s: " + ", ".join(f"{k[0]} {k[1]} {v[0] / 1e6:.2f}M (removed {v[1] / 1e6:.2f}M)" for k, v in sorted(last6.items(), key=lambda kv: -kv[1][0])[:5]))
    stacks = max(rd_sec.values(), default=0)
    print(f"  Razor Dive: {len(rd_ticks)} ticks, per tick median {sorted(rd_ticks)[len(rd_ticks) // 2] / 1000 if rd_ticks else 0:.0f}k, most ticks in one second {stacks}, seconds with a tick {len(rd_sec)}")
    heals = rows("SELECT guid, json_extract(payload,'$.spell'), json_extract(payload,'$.effective') FROM event WHERE run_id=? AND feature='heal' AND type='done' AND t>=? AND t<=? AND json_extract(payload,'$.target')=?", run, t0, t1, hname)
    selfh = collections.Counter(); selfh_n = collections.Counter(); other = 0
    for gg, sp, eff in heals:
        if gg == h:
            selfh[sp] += eff; selfh_n[sp] += 1
        else:
            other += eff
    sh = sum(selfh.values())
    print(f"  self heal {sh / span / 1000:.0f}k/s ({', '.join(f'{s} {v / span / 1000:.0f}' for s, v in selfh.most_common(5))}); from others {other / span / 1000:.0f}k/s")
    ab_tot = sum(absorbs.values())
    print(f"  absorbs on healer {ab_tot / 1e6:.2f}M ({', '.join(f'{DEF.get(a, a)} {v / 1e6:.2f}M' for a, v in absorbs.most_common(4))})")
    # aura uptime on the healer
    up = {}
    for sp in (108271, 383648, 974):
        ev = rows("SELECT t, json_extract(payload,'$.what') FROM event WHERE run_id=? AND guid=? AND feature='metrics' AND type='aura' AND json_extract(payload,'$.spell')=? AND t<=? ORDER BY t", run, h, sp, t1)
        on, s, tot_up = None, None, 0
        for t, w in ev:
            if w == "apply" and on is None:
                on = t
            elif w == "remove" and on is not None:
                tot_up += max(0, min(t, t1) - max(on, t0)); on = None
        if on is not None:
            tot_up += max(0, t1 - max(on, t0))
        up[sp] = tot_up / (t1 - t0)
    casts = rows("SELECT t, json_extract(payload,'$.spell') FROM event WHERE run_id=? AND guid=? AND feature='cooldown' AND type='cast' AND t>=? AND t<=?", run, h, t0 - 20000, t1)
    casts += rows("SELECT t, 1291894 FROM event WHERE run_id=? AND guid=? AND feature='trinket' AND type='used' AND t>=? AND t<=?", run, h, t0 - 20000, t1)
    casts.sort()
    # Astral Shift: 12 s from each cast (the Metrics.aura rows do not track it)
    up[108271] = sum(max(0, min(t + 12000, t1) - max(t, t0)) for t, sp in casts if sp == 108271) / (t1 - t0)
    es_n = selfh_n.get(379, 0)
    cl = ", ".join(f"{sp}@{(t - t0) / 1000:+.1f}" for t, sp in casts)
    print(f"  Astral Shift up {up[108271] * 100:.0f}% (12 s from each cast); Earth Shield heals on itself 379: {es_n}; cooldowns/trinket: {cl}")
    # distance to the tank at each hit taken
    tpos = rows("SELECT t, x, y FROM event WHERE run_id=? AND guid=? AND t>=? AND t<=? AND x IS NOT NULL ORDER BY t", run, tank, t0, t1)
    ds = []
    j = 0
    for t, x, y, *_ in taken:
        while j + 1 < len(tpos) and tpos[j + 1][0] <= t:
            j += 1
        if tpos and x is not None:
            ds.append(math.hypot(x - tpos[j][1], y - tpos[j][2]))
    ds.sort()
    print(f"  distance to the tank at hits: median {ds[len(ds) // 2] if ds else 0:.1f} yd")
    # Razor Dive ticks per member
    per = {}
    for b, r in BASES.items():
        gg = g[r]
        n = rows("SELECT count(*), sum(json_extract(payload,'$.original')) FROM event WHERE run_id=? AND guid=? AND feature='damage' AND type='taken' AND json_extract(payload,'$.spell')=? AND t>=? AND t<=?", run, gg, RD, t0, t0 + int(win))[0]
        per[r] = (n[0], (n[1] or 0))
    print("  Razor Dive per member (whole window): " + ", ".join(f"{r} {n}t {v / 1e6:.2f}M" for r, (n, v) in per.items()))
    res[suf] = dict(died=(td - t0) / 1000 if td else None, span=span, taken_ks=tot / span / 1000, self_ks=sh / span / 1000,
                    others_ks=other / span / 1000, absorbs_m=ab_tot / 1e6, astral=up[108271], es_heals=es_n, alive30=not td or td - t0 > 30000, tank_died=(tank_death - t0) / 1000 if tank_death else None,
                    rd_ticks=len(rd_ticks), rd_tick_med=sorted(rd_ticks)[len(rd_ticks) // 2] if rd_ticks else 0,
                    rd_stacks=stacks, rd_ks=by_rd / span / 1000 if (by_rd := sum(b[0] for k, b in by.items() if k[1] == RD)) else 0,
                    feast_ks=sum(b[0] for k, b in by.items() if k[1] == FEAST) / span / 1000,
                    soulcoil_m=absorbs.get(1307578, 0) / 1e6, dist_tank=ds[len(ds) // 2] if ds else None,
                    rd_members={r: v[0] for r, v in per.items()}, casts=[(sp, (t - t0) / 1000) for t, sp in casts])
if res:
    n = len(res)
    med = lambda k: sorted(v[k] for v in res.values())[n // 2]
    died = [v["died"] for v in res.values() if v["died"] is not None]
    print(f"== pooled {n} parties: healer died in window {len(died)} ({', '.join(f'{d:.1f}' for d in sorted(died))}); medians: taken {med('taken_ks'):.0f}k/s, Razor Dive {med('rd_ks'):.0f}k/s (tick {med('rd_tick_med') / 1000:.0f}k, stacks {med('rd_stacks')}), Feast {med('feast_ks'):.0f}k/s, self heal {med('self_ks'):.0f}k/s, others {med('others_ks'):.0f}k/s, absorbs {med('absorbs_m'):.2f}M (Soulcoil {med('soulcoil_m'):.2f}M), Astral Shift {med('astral') * 100:.0f}%, Earth Shield heals on itself {med('es_heals')}")
if out_json:
    json.dump(res, open(out_json, "w"), indent=1)
