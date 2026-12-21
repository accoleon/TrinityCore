#!/usr/bin/env python3
"""Reference vs ours over the two gathers -> gather tables (text).

Usage: gather.py REF.json OURS.json[,OURS.json...] OUT.txt
REF.json from ref_gather.py; OURS.json from ours_extract.py. Ours: window 1 = chain 12 begin - 6 s to stand + 30 s,
window 2 = chain 21 begin - 7 s to stand + 30 s, each cut at the party's first wipe; the reference 10-61 s (gather 16 s,
stand 31 s) and 100-152 s (gather 107 s, stand 122 s)."""
import json, math, statistics, subprocess, sys
from collections import Counter, defaultdict

ref = json.load(open(sys.argv[1]))
ours = [p for f in sys.argv[2].split(",") for p in json.load(open(f))]
out = open(sys.argv[3], "w")
pr = lambda *a: print(*a, file=out)
SPECS = ["Brewmaster", "Restoration", "Arms", "Outlaw", "Feral"]
NAMES = {int(k): v for k, v in json.load(open("/home/accoleon/wowmidnight-runtime/cache/telemetry/spell-names.json")).items()}
for (spec, cen) in ((s, c) for w in ref.values() for s, c in w["census"].items()):
    for k in cen:
        n, i = k.rsplit("|", 1)
        NAMES.setdefault(int(i), n)


def nm(s):
    if s is None:
        return "?"
    if s not in NAMES:
        try:
            r = subprocess.run(["/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2", "--json", "spell", str(s)],
                               capture_output=True, text=True, timeout=30)
            j = json.loads(r.stdout)
            NAMES[s] = j.get("name") or (j.get("spells") or [{}])[0].get("name") or f"spell {s}"
        except Exception:
            NAMES[s] = f"spell {s}"
    return NAMES[s]


CAT = {
    "interrupt": {"Kick", "Pummel", "Skull Bash", "Spear Hand Strike", "Wind Shear"},
    "crowd control / stun / knockback / slow": {"Kidney Shot", "Sap", "Ring of Peace", "Leg Sweep", "Paralysis", "Storm Bolt",
        "Shockwave", "Intimidating Shout", "Hamstring", "Piercing Howl", "Mighty Bash", "Incapacitating Roar", "Typhoon",
        "Maim", "Cheap Shot", "Gouge", "Blind", "Capacitor Totem", "Earthbind Totem", "Thunderstorm", "Hex",
        "Ursol's Vortex", "Entangling Roots", "Earthgrab Totem", "Disrupting Shout", "Between the Eyes*", "Heroic Throw",
        "Crippling Poison", "Wind Rush Totem*", "Thunder Clap*", "Sundering", "Keg Smash*"},
    "movement": {"Roll", "Charge", "Heroic Leap", "Tiger Dash", "Sprint", "Grappling Hook", "Ghost Wolf", "Spirit Walk",
                 "Tiger's Lust", "Stampeding Roar", "Wind Rush Totem", "Dash", "Wild Charge", "Shadowstep", "Harpoon",
                 "Spiritwalker's Grace", "Transcendence", "Chi Torpedo", "Gust of Wind", "Totemic Projection"},
    "defensive": {"Fortifying Brew", "Celestial Infusion", "Black Ox Brew", "Purifying Brew", "Barkskin", "Survival Instincts",
                  "Die by the Sword", "Spell Reflection", "Defensive Stance", "Feint", "Evasion", "Cloak of Shadows",
                  "Astral Shift", "Impending Victory", "Expel Harm", "Concentrated Silvermoon Health Potion", "Dampen Harm",
                  "Diffuse Magic", "Zen Meditation", "Crimson Vial", "Frenzied Regeneration", "Renewal", "Rallying Cry",
                  "Victory Rush", "Invoke Niuzao, the Black Ox", "Ignore Pain", "Healthstone", "Bear Form",
                  "Celestial Brew", "Silvermoon Health Potion", "Stoneform", "Earth Elemental", "Ancestral Guidance"},
    "utility": {"Provoke", "Shiv", "Tricks of the Trade", "Bloodlust", "Purify Spirit", "Stealth", "Prowl", "Battle Stance",
                "Liquid Luster", "Burn Incense", "Gather Berries", "Detox", "Remove Corruption", "Cleanse Spirit",
                "Taunt", "Growl", "Soothe", "Cat Form", "Mark of the Wild", "Battle Shout", "Skyfury", "Earth Shield",
                "Water Shield", "Poison Cleansing Totem", "Tremor Totem", "Soulcoiler Ritual Vessel", "Instinctive Arcana"},
}


def cat(n):
    for c, s in CAT.items():
        if n in s:
            return c
    return "damage / healing / cooldown"


def med(v):
    v = [x for x in v if x is not None]
    return statistics.median(v) if v else None


def fmt(x, unit=""):
    if x is None:
        return "-"
    if abs(x) >= 1e6:
        return f"{x / 1e6:.2f}M"
    if abs(x) >= 1e3:
        return f"{x / 1e3:.0f}k"
    return f"{x:.1f}{unit}" if isinstance(x, float) else f"{x}{unit}"


def ours_window(p, w):
    b, s = p["anchors"][f"begin{12 if w == 'w1' else 21}"], p["anchors"][f"stand{12 if w == 'w1' else 21}"]
    if b is None or s is None:
        return None
    lo, hi = b - (6 if w == "w1" else 7), s + 30
    nxt = [x for x in p.get("wipes", [p["wipe_s"]] if p["wipe_s"] else []) if x > b]
    if nxt and nxt[0] < hi:
        hi = nxt[0]
    return {"lo": lo, "begin": b, "stand": s, "hi": hi}


def ours_metrics(p, W):
    lo, beg, st, hi = W["lo"], W["begin"], W["stand"], W["hi"]
    firsthit = {}
    for spec, P in p["players"].items():
        for d in P["damage"]:
            firsthit[d[4]] = min(firsthit.get(d[4], 1e9), d[0])
    newpack = {k for k, t in firsthit.items() if beg - 1 <= t <= hi}
    res = {"players": {}, "new_pack": len(newpack)}
    nb_lo = int(math.floor((lo - st) / 2))
    for spec, P in p["players"].items():
        first, g, sk = None, 0, 0
        bins = defaultdict(set)
        for d in P["damage"]:
            if not (lo <= d[0] < hi):
                continue
            bins[int(math.floor((d[0] - st) / 2))].add(d[4])
            if d[4] not in newpack:
                continue
            if first is None or d[0] < first:
                first = d[0]
            if beg <= d[0] < st:
                g += d[2]
            elif st <= d[0] < st + 30:
                sk += d[2]
        stack_s = max(1.0, min(st + 30, hi) - st)
        res["players"][spec] = {"first_rel": None if first is None else first - st, "gather_dps": g / max(1, st - beg),
                                "stack_dps": sk / stack_s, "bins": {k: len(v) for k, v in bins.items()}}
    # tank
    T = p["players"]["Brewmaster"]
    sw = [x for x in T["taken"] if lo <= x[0] < hi]
    res["swings_gather"] = [x for x in sw if x[0] < st]
    res["swings_stack"] = [x for x in sw if x[0] >= st]
    pos = [x for x in T["pos"] if lo <= x[0] < hi]
    res["tank_moved_gather"] = sum(math.hypot(a[1] - b[1], a[2] - b[2]) for a, b in zip(pos, pos[1:]) if b[0] < st)
    res["tank_moved_stack"] = sum(math.hypot(a[1] - b[1], a[2] - b[2]) for a, b in zip(pos, pos[1:]) if a[0] >= st)
    res["stack_s"] = max(1.0, min(st + 30, hi) - st)
    res["cone"] = [x for x in T["facing_cone"] if lo <= x[0] < hi]
    # casters
    res["enemy"] = [e for e in p["enemy"] if lo <= e[0] < hi]
    res["outcomes"] = [o for o in p["outcomes"] if lo <= o[0] < hi + 4]
    res["kicks"] = {spec: [k for k in P["kicks"] if lo <= k[0] < hi] for spec, P in p["players"].items()}
    # census
    cen = {}
    for spec, P in p["players"].items():
        c = Counter()
        last = {}
        for t, s, src in P["casts"]:
            if not (lo <= t < hi):
                continue
            if s in last and t - last[s] < 0.4:
                continue
            last[s] = t
            c[s] += 1
        cen[spec] = c
    res["census"] = cen
    res["minutes"] = (hi - lo) / 60
    res["chain"] = [c for c in p["chain"] if lo <= c[0] < hi]
    return res


for w, title in (("w1", "Window 1: the first gather (route pulls 1-8)"), ("w2", "Window 2: route pull 10")):
    R = ref[w]
    RW = R["W"]
    rows = []
    for p in ours:
        W = ours_window(p, w)
        if W:
            rows.append((p, W, ours_metrics(p, W)))
    pr(f"\n=================== {title} ===================")
    pr(f"reference: gather {RW['begin']} s, stand {RW['stand']} s, read {RW['lo']}-{RW['hi']} s, new pack {R['new_pack']} creatures")
    pr(f"ours: {len(rows)} +24 parties with the chain's begin and stand rows: " + ", ".join(
        f"{p['run']}{p['suffix']} begin {W['begin']:.0f} stand {W['stand']:.0f} (+{W['stand'] - W['begin']:.0f}) end {W['hi'] - W['stand']:+.0f}"
        for p, W, m in rows))
    pr("\n-- (a) first damage on the new pack relative to the stand (s), damage per second on it in the gather and the stack")
    pr(f"{'player':12} | {'ref first':>9} {'gather/s':>9} {'stack/s':>9} | {'ours first (median, range)':>28} {'gather/s':>9} {'stack/s':>9} | parties hitting before the stand")
    for s in SPECS:
        rp = R["players"][s]
        f = [m["players"][s]["first_rel"] for p, W, m in rows]
        fv = [x for x in f if x is not None]
        pr(f"{s:12} | {fmt(rp['first_rel']):>9} {fmt(rp['gather_dps']):>9} {fmt(rp['stack_dps']):>9} | "
           f"{(f'{med(fv):+.1f} ({min(fv):+.0f}..{max(fv):+.0f})' if fv else '-'):>28} "
           f"{fmt(med([m['players'][s]['gather_dps'] for p, W, m in rows])):>9} {fmt(med([m['players'][s]['stack_dps'] for p, W, m in rows])):>9} | "
           f"{sum(1 for x in fv if x < -2)}/{len(rows)}")
    pr("\n-- (a) distinct creatures damaged per 2-s bin, by time from the stand (ref | ours median over parties)")
    hdr = list(range(-16, 30, 2))
    pr(f"{'':22}" + "".join(f"{h:>4}" for h in hdr))
    for s in SPECS:
        rb = R["players"][s]["targets_2s"]
        rv = []
        for h in hdr:
            i = int((RW["stand"] + h - RW["lo"]) // 2)
            rv.append(rb[i] if 0 <= i < len(rb) else None)
        pr(f"{s[:10]:10} ref        " + "".join(f"{(x if x is not None else '-'):>4}" for x in rv))
        ov = []
        for h in hdr:
            vals = [m["players"][s]["bins"].get(h // 2, 0) for p, W, m in rows if W["lo"] <= W["stand"] + h < W["hi"]]
            ov.append(med(vals))
        pr(f"{'':10} ours       " + "".join(f"{(round(x) if x is not None else '-'):>4}" for x in ov))
    pr("\n-- (a) the reference pack's compaction (creatures with a position sample, alive): spread = mean yd to the centroid")
    pr("   t-stand  n  spread  mean yd to tank  within 8 yd of tank  share of creatures within 10 yd in the tank's front half")
    for c in R["compaction"]:
        if c["n"]:
            pr(f"   {c['t'] - RW['stand']:+6.0f} {c['n']:3} {c.get('spread', '-'):>6} {c.get('mean_to_tank', '-'):>8} {c.get('within8_tank', '-'):>8} {str(c.get('front_share_10yd', '-')):>8}")
    pr("   ours, the chain's own compaction rows (collapse_begin / collapse_bound / collapsed: fighting, near, far_yd):")
    for p, W, m in rows:
        cc = [f"{c[0] - W['stand']:+.0f}s {c[2]['result']} f{c[2].get('fighting', '')} n{c[2].get('near', '')} far{c[2].get('far_yd', 0):.0f}"
              for c in m["chain"] if c[2].get("result") in ("collapse_begin", "collapse_bound", "collapsed", "gathered", "stop")]
        pr(f"   {p['run']}{p['suffix']}: " + "; ".join(cc))
    # (b)
    pr("\n-- (b) the tank: path and swings")
    path = R["tank_path"]
    gp = [x for x in path if RW["begin"] <= x[0] < RW["stand"] and x[4] is not None]
    sp = [x for x in path if RW["stand"] <= x[0] < RW["stand"] + 30 and x[4] is not None]
    pr(f"reference tank moved {sum(x[4] for x in gp):.0f} yd in the gather ({len(gp)} s sampled), {sum(x[4] for x in sp):.0f} yd in the 30 s stack")
    pr("reference tank per second (t-stand, x, y, facing deg, yd moved): " + "; ".join(
        f"{x[0] - RW['stand']:+.0f}:{x[1]:.0f},{x[2]:.0f},{x[3]},{x[4]}" for x in path if RW["begin"] - 2 <= x[0] < RW["stand"] + 30))
    sw = R["swings"]
    for lab, a, b in (("gather", RW["begin"], RW["stand"]), ("stack", RW["stand"], RW["stand"] + 30)):
        s_ = [x for x in sw if a <= x[0] < b and x[3] is not None]
        beh = [x for x in s_ if x[3] > 90]
        pr(f"reference swings on the tank, {lab}: {len(s_)} ({len(s_) / (b - a):.1f}/s), from behind {len(beh)} ({len(beh) / max(1, len(s_)):.0%}); "
           f"by creature from behind: {dict(Counter(x[1] for x in beh))}")
    sb = defaultdict(lambda: [0, 0])
    for x in sw:
        if x[3] is None:
            continue
        k = int((x[0] - RW["stand"]) // 5) * 5
        sb[k][0] += 1
        sb[k][1] += x[3] > 90
    pr("reference swings per 5-s bin (t-stand: swings/behind): " + " ".join(f"{k:+}:{v[0]}/{v[1]}" for k, v in sorted(sb.items())))
    G = sum(len(m["swings_gather"]) for p, W, m in rows)
    Gb = sum(1 for p, W, m in rows for x in m["swings_gather"] if x[4] is False)
    S = sum(len(m["swings_stack"]) for p, W, m in rows)
    Sb = sum(1 for p, W, m in rows for x in m["swings_stack"] if x[4] is False)
    Ss = sum(m["stack_s"] for p, W, m in rows)
    pr(f"ours swings on the tank, gather: {G} over {len(rows)} parties, from behind {Gb} ({Gb / max(1, G):.0%}); stack: {S} ({S / Ss:.1f}/s), "
       f"from behind {Sb} ({Sb / max(1, S):.0%}); by creature from behind (stack): "
       f"{dict(Counter(nm_ for p, W, m in rows for x in m['swings_stack'] if x[4] is False for nm_ in [x[1]]).most_common(6))}")
    ob = defaultdict(lambda: [0, 0])
    for p, W, m in rows:
        for x in m["swings_gather"] + m["swings_stack"]:
            k = int((x[0] - W["stand"]) // 5) * 5
            ob[k][0] += 1
            ob[k][1] += x[4] is False
    pr("ours swings per 5-s bin pooled (t-stand: swings/behind): " + " ".join(f"{k:+}:{v[0]}/{v[1]}" for k, v in sorted(ob.items())))
    pr(f"ours tank moved (median): gather {med([m['tank_moved_gather'] for p, W, m in rows]):.0f} yd, stack {med([m['tank_moved_stack'] / m['stack_s'] * 30 for p, W, m in rows]):.0f} yd per 30 s")
    cone = [x for p, W, m in rows for x in m["cone"]]
    if cone:
        pr(f"ours tank cone casts (Breath of Fire / Blackout Kick line): {len(cone)}, enemies in reach median {med([x[2] for x in cone])}, "
           f"struck before turning median {med([x[3] for x in cone])}, after {med([x[4] for x in cone])}, turned {sum(1 for x in cone if x[5])}")
    # (c)
    pr("\n-- (c) casters")
    ec = R["enemy_casts"]
    for c in ec:
        if c["type"] == "begincast" or c["spell"] in ("Rotten Ground", "Razor Dive", "Mother's Wrath"):
            pass
    cc = Counter((c["caster"], c["spell"], c["type"]) for c in ec)
    pr("reference creature casts in the window: " + "; ".join(f"{k[0]} {k[1]} {k[2]} x{v}" for k, v in cc.most_common()))
    for c in ec:
        if c["caster"] == "Earthwhisper Tender" or c["type"] == "begincast":
            pr(f"  {c['t'] - RW['stand']:+5.1f}s {c['caster']}#{c['inst']} {c['type']} {c['spell']}, {c['to_tank_yd']} yd from the tank, interrupted by {c['interrupted'] or '-'}")
    pr("reference interrupts in the window: " + "; ".join(f"{i[0] - RW['stand']:+.1f}s {i[2]} {i[3]} -> {i[4]} {i[5]}" for i in R["interrupts"]))
    pr("reference casting creatures' distance to the tank per 2-s bin (t-stand from the window start):")
    for k, v in R["caster_track"].items():
        if any(x is not None for x in v["to_tank"]):
            pr(f"  {k:28} " + " ".join("." if x is None else str(x) for x in v["to_tank"]) + f"  died {v['died']}")
    beg = [e for p, W, m in rows for e in m["enemy"] if e[1] == "enemy_cast_begin"]
    oc = Counter()
    for p, W, m in rows:
        ids = {o[2].get("cast"): o for o in m["outcomes"]}
        for e in m["enemy"]:
            if e[1] == "enemy_cast_begin" and e[2]["caster_entry"] == 241814:
                o = ids.get(e[2]["cast_id"])
                oc[(nm(e[2]["spell"]), o[2]["result"] if o else "not interrupted")] += 1
    pr(f"ours Earthwhisper Tender casts begun (pooled over {len(rows)} parties): {dict(oc)}")
    tb = [e for e in beg if e[2]["caster_entry"] == 241814]
    if tb:
        pr(f"ours Earthwhisper Tender cast begins: victim_yd median {med([e[2].get('victim_yd') for e in tb]):.1f}, home_yd median {med([e[2].get('home_yd') for e in tb]):.1f}, "
           f"per party {len(tb) / len(rows):.1f}; time from the stand: " + " ".join(sorted(f"{e[0] - 0:.0f}" for e in [])))
        for p, W, m in rows[:6]:
            pr(f"   {p['run']}{p['suffix']}: " + "; ".join(f"{e[0] - W['stand']:+.0f}s {nm(e[2]['spell'])} victim {e[2].get('victim')} {e[2].get('victim_yd', 0):.0f} yd home {e[2].get('home_yd', 0):.0f}"
                                                         for e in m["enemy"] if e[1] == "enemy_cast_begin" and e[2]["caster_entry"] == 241814))
    gc = Counter(e[2]["state"] for p, W, m in rows for e in m["enemy"] if e[1] == "guard_caster")
    pr(f"ours guard_caster rows: {dict(gc)}")
    ku = Counter()
    for p, W, m in rows:
        for e in m["enemy"]:
            if e[1] == "kick_unassigned":
                for part in e[2].get("why", "").split(","):
                    if ":" in part:
                        ku[part.split(":")[1].split("(")[0]] += 1
    pr(f"ours kick_unassigned rows {sum(1 for p, W, m in rows for e in m['enemy'] if e[1] == 'kick_unassigned')}, per-bot reasons {dict(ku)}")
    pr("ours kicks per party by spec: " + ", ".join(f"{s} {sum(len(m['kicks'][s]) for p, W, m in rows) / len(rows):.1f}" for s in SPECS))
    # (d)
    pr("\n-- (d) census: casts per minute over the window (ref window minutes %.2f; ours pooled casts / pooled window minutes)" % R["census_minutes"])
    for s in SPECS:
        rc = defaultdict(int)
        for k, v in R["census"].get(s, {}).items():
            rc[k.rsplit("|", 1)[0]] += v
        oc_ = defaultdict(int)
        mins = sum(m["minutes"] for p, W, m in rows)
        for p, W, m in rows:
            for sp, v in m["census"][s].items():
                oc_[nm(sp)] += v
        names = sorted(set(rc) | set(oc_), key=lambda n: (cat(n), -(rc.get(n, 0) / R["census_minutes"])))
        pr(f"\n{s}  (ours {mins:.1f} pooled minutes)")
        pr(f"  {'category':34} {'ability':36} {'ref/min':>8} {'ours/min':>8}  flag")
        for n in names:
            r_ = rc.get(n, 0) / R["census_minutes"]
            o_ = oc_.get(n, 0) / mins if mins else 0
            flag = "OURS NEVER" if rc.get(n) and not oc_.get(n) else ("ref never" if oc_.get(n) and not rc.get(n) else "")
            if not flag and o_ < 0.5 * r_:
                flag = "ours < half"
            pr(f"  {cat(n):34} {n[:36]:36} {r_:8.1f} {o_:8.1f}  {flag}")
out.close()
