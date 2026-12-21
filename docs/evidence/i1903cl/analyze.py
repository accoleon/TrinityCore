#!/usr/bin/env python3
"""Tables of the tank's gather, reference against ours, from ref_tank.py and ours_tank.py output.

Usage: analyze.py REF.json OURS.json[,OURS.json...] OUT.txt [--timeline SUFFIX,...]
The gather is the chain's begin to its stand (ours: the tank's death or the wipe when no stand); 'from first tag' rates
start at the tank's first damage on, or Provoke at, a pack creature."""
import json, math, statistics, sys
from collections import Counter, defaultdict

ref = json.load(open(sys.argv[1]))
ours = [p for f in sys.argv[2].split(",") for p in json.load(open(f))]
out = open(sys.argv[3], "w")
TL = sys.argv[sys.argv.index("--timeline") + 1].split(",") if "--timeline" in sys.argv else []
pr = lambda *a: print(*a, file=out)
NAME = {121253: "Keg Smash", 115181: "Breath of Fire", 322729: "Spinning Crane Kick", 116847: "Rushing Jade Wind",
        123986: "Chi Burst", 117952: "Crackling Jade Lightning", 115546: "Provoke", 205523: "Blackout Kick", 100780: "Tiger Palm",
        325153: "Exploding Keg", 109132: "Roll", 115008: "Chi Torpedo", 116841: "Tiger's Lust", 101643: "Transcendence",
        119996: "Transcendence: Transfer", 119582: "Purifying Brew", 1241059: "Celestial Infusion", 322507: "Celestial Brew",
        115203: "Fortifying Brew", 122278: "Dampen Harm", 122783: "Diffuse Magic", 115176: "Zen Meditation", 322101: "Expel Harm",
        115399: "Black Ox Brew", 132578: "Invoke Niuzao", 119381: "Leg Sweep", 116844: "Ring of Peace", 115078: "Paralysis",
        116705: "Spear Hand Strike", 1295247: "Health Potion", 1295132: "Liquid Luster", 1297761: "Voracious Heart (trinket)",
        322109: "Touch of Death", 1236616: "Light's Potential", 377081: "Harpoon", 218164: "Detox"}
CAT = {}
for s in (121253, 115181, 322729, 116847, 123986, 117952, 115546, 205523, 100780, 325153, 322109):
    CAT[s] = "tag/damage"
for s in (109132, 115008, 116841, 101643, 119996, 377081):
    CAT[s] = "mobility"
for s in (119582, 1241059, 322507, 115203, 122278, 122783, 115176, 322101, 115399, 132578, 119381, 116844, 115078, 1295247, 116705):
    CAT[s] = "mitigation/control"
TAGS = {121253, 115181, 322729, 116847, 123986, 117952, 115546, 205523, 100780, 325153}
REF_BY_NAME = {v: k for k, v in NAME.items()}
nm = lambda s: NAME.get(s, str(s))
CRITTER = {"Timid Treehopper", "Snake"}
okc = lambda g, n=None: isinstance(g, str) and g.startswith("Creature") and n not in CRITTER
med = lambda xs: statistics.median(xs) if xs else float("nan")


def ref_view():
    lo, hi, beg, st = ref["window"]
    casts = [(t, REF_BY_NAME.get(n, s), tg) for t, s, n, tg in ref["casts"] if n != "Gift of the Ox"]
    cr = ref["creatures"]
    first_tag = min(c["tag"] for c in cr.values() if c["tag"] is not None)
    return {"beg": beg, "st": st, "casts": casts, "first_tag": first_tag}


def ours_casts(p):
    """dedupe: a moving_mark row precedes its rotation row; a cooldown row repeats a rotation cast; item rows repeat."""
    seen, outl = [], []
    for t, s, src, tg in p["casts"]:
        if src == "moving_mark":
            continue
        if any(abs(t - t2) < 0.35 and s == s2 for t2, s2, _ in seen[-8:]):
            continue
        seen.append((t, s, src))
        outl.append((t, s, src, tg))
    moving = {(round(t, 1), s) for t, s, src, tg in p["casts"] if src == "moving_mark"}
    return outl, moving


def speed_bins(pos, a, b):
    bins = {}
    for s in range(int(math.floor(a)), int(math.ceil(b))):
        seg = [r for r in pos if s <= r[0] <= s + 1]
        if len(seg) >= 2 and seg[-1][0] - seg[0][0] >= 0.4:
            bins[s] = math.hypot(seg[-1][1] - seg[0][1], seg[-1][2] - seg[0][2]) / (seg[-1][0] - seg[0][0])
    return bins


# ---------------- per window ----------------
R = ref_view()
beg, st = R["beg"], R["st"]
pr(f"# reference window {ref['window']} (fight s); gather = begin {beg} .. stand {st}; first tag {R['first_tag']:.2f}")
pr("\n## 1. Cast timeline, reference (fight s; Gift of the Ox pickups omitted)")
for t, s, tg in R["casts"]:
    if beg - 2 <= t <= st + 2:
        pr(f"  {t:7.2f} {'stand' if t >= st else 'gather':6s} {CAT.get(s, 'other'):18s} {nm(s):28s} {tg}")
dur_ref = st - R["first_tag"]
rc = Counter(s for t, s, tg in R["casts"] if R["first_tag"] - 4 <= t < st)
pr(f"\nreference casts from 4 s before the first tag to the stand ({dur_ref + 4:.1f} s): " +
   ", ".join(f"{nm(s)} {n}" for s, n in rc.most_common()))

pr("\n## 1b. Ours: casts per party in the gather (begin .. stand / end), by spell and source; parties: " + str(len(ours)))
cnt, src_cnt, durs, mov = Counter(), defaultdict(Counter), [], Counter()
for p in ours:
    end = p["stand"] if p["stand"] is not None else p["end"]
    durs.append(end)
    cl, moving = ours_casts(p)
    for t, s, src, tg in cl:
        if 0 <= t < end:
            cnt[s] += 1
            src_cnt[s][src] += 1
            if (round(t - 0.3, 1), s) in moving or (round(t - 0.2, 1), s) in moving or any(abs(t - mt) < 0.45 and ms == s for mt, ms in moving):
                mov[s] += 1
pr(f"gather length ours median {med(durs):.1f} s (range {min(durs):.1f}-{max(durs):.1f}); reference begin->stand {st - beg:.1f} s, first tag->stand {dur_ref:.1f} s")
pr(f"  {'spell':28s} {'category':18s} {'/party':>7s} {'/s':>6s} {'moving':>7s}  sources")
tot_s = sum(durs)
for s, n in cnt.most_common():
    pr(f"  {nm(s):28s} {CAT.get(s, 'other'):18s} {n / len(ours):7.2f} {n / tot_s:6.3f} {mov[s] / n:7.0%}  " +
       ", ".join(f"{k} {v}" for k, v in src_cnt[s].most_common()))
pr("  reference (begin..stand, per s): " + ", ".join(f"{nm(s)} {n / (st - beg):.3f}" for s, n in
   Counter(s for t, s, tg in R["casts"] if beg <= t < st).most_common()))
catc = Counter()
for s, n in cnt.items():
    catc[CAT.get(s, "other")] += n
rcat = Counter(CAT.get(s, "other") for t, s, tg in R["casts"] if beg <= t < st)
pr("  by category, casts per s: ours " + ", ".join(f"{k} {v / tot_s:.2f}" for k, v in catc.most_common()) +
   " | reference " + ", ".join(f"{k} {v / (st - beg):.2f}" for k, v in rcat.most_common()))

for sfx in TL:
    p = next((x for x in ours if x["suffix"] == sfx), None)
    if not p:
        continue
    end = p["stand"] if p["stand"] is not None else p["end"]
    pr(f"\n### ours timeline {p['db']} run {p['run']} {sfx}: stand {p['stand']} end {p['end']} tank death {p['tank_death']} (s from begin)")
    cl, moving = ours_casts(p)
    for t, s, src, tg in cl:
        if -1 <= t <= end + 1.5:
            mv = "moving" if any(abs(t - mt) < 0.45 and ms == s for mt, ms in moving) else ""
            pr(f"  {t:7.2f} {'stand' if t >= end else 'gather':6s} {CAT.get(s, 'other'):18s} {nm(s):28s} {src:14s} {mv:6s} {tg}")
    for t, r, d in p["chain"]:
        pr(f"  {t:7.2f} chain {r} {d}")

# ---------------- 2. tags ----------------
pr("\n## 2. Tagging: first contact (first damage between the creature and any member, or a Provoke on it) -> the tank's first damage/Provoke on it")
rd = [(c["tag"] - c["contact"]) for c in ref["creatures"].values() if c["tag"] is not None and c["name"] != "Environment"]
untagged = sum(1 for c in ref["creatures"].values() if c["tag"] is None and c["name"] != "Environment")
by_cast = Counter((c["tag"], c["tag_spell"]) for c in ref["creatures"].values() if c["tag"] is not None and c["tag"] < st)
pr(f"reference: {len(rd)} creatures; delay median {med(rd):.1f} s, tagged at contact (<0.2 s) {sum(1 for d in rd if d < 0.2)}, "
   f"tagged before the stand {sum(1 for c in ref['creatures'].values() if c['tag'] is not None and c['tag'] < st)}; never tagged by the tank {untagged}")
rtc = [(t, s_) for t, s_, tg in R["casts"] if s_ in TAGS]
rnew = Counter()
for c in ref["creatures"].values():
    if c["tag"] is not None and c["tag"] < st:
        prev = [x for x in rtc if -0.1 <= c["tag"] - x[0] <= 1.5]
        rnew[(prev[-1][0], nm(prev[-1][1])) if prev else (round(c["tag"], 1), "melee/proc " + c["tag_spell"])] += 1
pr("  reference new creatures per tag cast (before the stand), cast time: " + ", ".join(f"{s_}@{t:.1f}:{n}" for (t, s_), n in sorted(rnew.items())))
pr("  reference creatures and their contact / tag times (fight s): " + "; ".join(f"{c['name']} {c['contact']:.1f}/{c['tag']:.1f}" if c['tag'] else f"{c['name']} {c['contact']:.1f}/-"
   for c in sorted(ref["creatures"].values(), key=lambda c: c["contact"]) if c["name"] != "Environment"))
TAG_SPELLS_OURS = TAGS
od, per_cast, tagged_before, total_c, never = [], Counter(), [], [], []
per_spell_new = defaultdict(list)
for p in ours:
    end = p["stand"] if p["stand"] is not None else p["end"]
    contact, tag, tagsp = {}, {}, {}
    for t, g, e, n, s, a in p["tank_dmg"]:
        if t < 0 or not okc(g, n):
            continue
        contact.setdefault(g, t)
        if g not in tag:
            tag[g], tagsp[g] = t, s
    crit = {r[1] for r in p["tank_dmg"] if r[3] in CRITTER} | {r[2] for r in p["taken"] if r[3] in CRITTER}
    for t, who, g, e, s in p["member_dmg"]:
        if t >= 0 and okc(g) and g not in crit:
            contact[g] = min(contact.get(g, 1e9), t)
    for r in p["taken"]:
        if r[0] >= 0 and okc(r[2], r[3]):
            contact[r[2]] = min(contact.get(r[2], 1e9), r[0])
    for t, who, g, n, s, o, a in p["member_taken"]:
        if t >= 0 and okc(g, n):
            contact[g] = min(contact.get(g, 1e9), t)
    # Provoke casts (rotation or the gather's draw) tag the named creature first contacted next
    cl, _ = ours_casts(p)
    for t, s, src, tg in cl:
        if s == 115546 and 0 <= t < end:
            cands = sorted((contact[g], g) for g in contact if g not in tag or tag[g] > t
                           for _ in [0] if any(r[3] == tg for r in p["tank_dmg"] + [[0, 0, 0, 0]] if r[1] == g) or True)
            # match by name through the tank's damage rows, the members' damage or hits taken
            names = {}
            for r in p["tank_dmg"]:
                names[r[1]] = r[3]
            for r in p["taken"]:
                names.setdefault(r[2], r[3])
            for r in p["member_taken"]:
                names.setdefault(r[2], r[3])
            best = None
            for g, c in contact.items():
                if names.get(g) == tg and (g not in tag or tag[g] > t) and -0.5 <= c - t <= 10:
                    if best is None or c < contact[best]:
                        best = g
            if best:
                tag[best], tagsp[best] = t, 115546
                contact[best] = min(contact[best], t)
    cs = {g for g, c in contact.items() if 0 <= c <= end}
    total_c.append(len(cs))
    tagged_before.append(sum(1 for g in cs if g in tag and tag[g] < end))
    never.append(sum(1 for g in cs if g not in tag))
    for g in cs:
        if g in tag:
            od.append(tag[g] - contact[g])
    tagcasts = [(t, s_) for t, s_, src, tg in cl if s_ in TAGS and -0.5 <= t < end]
    for g in cs:
        if g in tag and tag[g] < end:
            prev = [c for c in tagcasts if -0.1 <= tag[g] - c[0] <= 1.5]
            key = prev[-1] if prev else (round(tag[g], 1), "melee/proc")
            per_spell_new[key[1]].append(key)
    for t, s_ in tagcasts:
        per_cast[s_] += 1
pr(f"ours: {len(ours)} parties; creatures in contact before the stand per party median {med(total_c)}, tagged by the tank before the stand median "
   f"{med(tagged_before)}, never tagged median {med(never)}; delay median {med(od):.1f} s, p75 {sorted(od)[int(len(od) * .75)] if od else 0:.1f} s, "
   f"tagged within 0.2 s {sum(1 for d in od if d < 0.2) / max(1, len(od)):.0%}")
pr("  ours new creatures per tag cast (casts that tagged at least one; and every tag cast's mean):")
for s, l in sorted(per_spell_new.items(), key=lambda kv: -len(kv[1])):
    n_casts = len(set(l))
    pr(f"    {nm(s) if s != 'melee/proc' else s:24s} creatures tagged {len(l):3d} ({len(l) / len(ours):.1f}/party), by {n_casts} casts "
       f"({len(l) / max(1, n_casts):.1f} per tagging cast); casts of it in the gather {per_cast.get(s, 0)} -> new per cast {len(l) / max(1, per_cast.get(s, 0)):.2f}")
ref_tag_casts = Counter(nm(s_) for t, s_, tg in R["casts"] if s_ in TAGS and beg <= t < st)
rs = defaultdict(list)
for (t, s_), n in rnew.items():
    rs[s_].append(n)
for s_, l in rs.items():
    pr(f"    reference {s_:24s} creatures tagged {sum(l)}, by {len(l)} casts; casts in the gather {ref_tag_casts.get(s_, 0)} -> new per cast {sum(l) / max(1, ref_tag_casts.get(s_, 0)):.2f}")

# ---------------- 3. swings moving / standing ----------------
pr("\n## 3. Swings on the tank, moving (> 3 yd/s over the second) against standing, begin .. stand")
rsec = {r["t"]: r for r in ref["seconds"]}
rm = Counter()
for r in ref["seconds"]:
    if beg <= r["t"] < st and r["tank_speed"] is not None:
        rm["moving_s" if r["tank_speed"] > 3 else "standing_s"] += 1
for t, src, out_, sp in ref["swings"]:
    if beg <= t < st and out_ == "hit":
        rm["moving_hit" if (sp or 0) > 3 else "standing_hit"] += 1
    if beg <= t < st:
        rm["swings"] += 1
pr(f"reference: moving {rm['moving_s']} s, {rm['moving_hit']} landed ({rm['moving_hit'] / max(1, rm['moving_s']):.2f}/s); standing {rm['standing_s']} s, "
   f"{rm['standing_hit']} landed ({rm['standing_hit'] / max(1, rm['standing_s']):.2f}/s); swings (any outcome) {rm['swings']}")
sp_ref = [r["tank_speed"] for r in ref["seconds"] if beg <= r["t"] < st and r["tank_speed"] is not None and r["tank_speed"] < 40]
pk_ref = [r["pack_speed_med"] for r in ref["seconds"] if beg <= r["t"] < st and r["pack_speed_med"]]
ld_ref = [(r["t"], r["nearest_yd"], r["median_yd"]) for r in ref["seconds"] if beg <= r["t"] <= st and r["nearest_yd"] is not None]
pr(f"reference tank speed median {med(sp_ref):.1f} yd/s (moving seconds {med([x for x in sp_ref if x > 3]):.1f}); pack (creatures in the fight) median speed {med(pk_ref):.1f} yd/s")
pr("reference per second: t, tank yd/s, pack yd/s, nearest creature yd, median creature yd, creatures with a position / in the fight")
for r in ref["seconds"]:
    if beg - 1 <= r["t"] <= st + 2:
        f = lambda v: "-" if v is None else f"{v:.1f}"
        pr(f"  {r['t']:4d} {f(r['tank_speed']):>6s} {f(r['pack_speed_med']):>6s} {f(r['nearest_yd']):>6s} {f(r['median_yd']):>6s}  {r['pack_pos_n']}/{r['pack_n']}")
om = Counter()
spd_all, per_party = [], []
for p in ours:
    end = p["stand"] if p["stand"] is not None else p["end"]
    bins = speed_bins(p["pos"], 0, end)
    c = Counter()
    for s, v in bins.items():
        c["moving_s" if v > 3 else "standing_s"] += 1
        if v < 40:
            spd_all.append(v)
    for r in p["taken"]:
        t = r[0]
        if 0 <= t < end and r[4] == 0 and r[1]:
            c["swings"] += 1
            if r[5] in ("normal", "crit", "crushing", "block", "glancing", "absorb"):
                v = bins.get(int(t))
                if v is None:
                    continue
                c["moving_hit" if v > 3 else "standing_hit"] += 1
                if r[9] is False:
                    c["behind"] += 1
    om.update(c)
    per_party.append(c)
pr(f"ours ({len(ours)} parties pooled): moving {om['moving_s']} s, {om['moving_hit']} landed ({om['moving_hit'] / max(1, om['moving_s']):.2f}/s); "
   f"standing {om['standing_s']} s, {om['standing_hit']} landed ({om['standing_hit'] / max(1, om['standing_s']):.2f}/s); "
   f"swings per party median {med([c['swings'] for c in per_party])}; landed from behind {om['behind']}")
pr(f"ours tank speed median {med(spd_all):.1f} yd/s, moving seconds {med([x for x in spd_all if x > 3]):.1f}; share of gather seconds standing "
   f"{om['standing_s'] / max(1, om['standing_s'] + om['moving_s']):.0%} (reference {rm['standing_s'] / max(1, rm['standing_s'] + rm['moving_s']):.0%})")

# ---------------- 4. sustain ----------------
pr("\n## 4. Sustain in the gather (begin .. stand), k per s")
rd_ = st - beg
tk = sum(v for t, v in ref["taken"].items() if beg <= int(t) < st)
selfh, healh, absb = Counter(), Counter(), Counter()
for t, s, v in ref["selfheal"]:
    if beg <= t < st:
        selfh[s] += v
for t, s, v in ref["healerheal"]:
    if beg <= t < st:
        healh[s] += v
for t, s, v in ref["absorbs"]:
    if beg <= t < st:
        absb[s] += v
pr(f"reference ({rd_:.0f} s): taken {tk / rd_ / 1e3:.0f} (incl. Stagger ticks), self heal {sum(selfh.values()) / rd_ / 1e3:.0f} "
   f"[{', '.join(f'{k} {v / rd_ / 1e3:.0f}' for k, v in selfh.most_common(7))}], absorbs {sum(absb.values()) / rd_ / 1e3:.0f} "
   f"[{', '.join(f'{k} {v / rd_ / 1e3:.0f}' for k, v in absb.most_common())}], healer on tank {sum(healh.values()) / rd_ / 1e3:.0f} "
   f"[{', '.join(f'{k} {v / rd_ / 1e3:.0f}' for k, v in healh.most_common(5))}]")
pr("reference per second (taken / self heal / healer heal / Stagger absorbed / other absorbs, k):")
for s in range(int(beg), int(st) + 2):
    pr(f"  {s:4d} {ref['taken'].get(str(s), 0) / 1e3:7.0f} {sum(v for t, n, v in ref['selfheal'] if t == s) / 1e3:7.0f} "
       f"{sum(v for t, n, v in ref['healerheal'] if t == s) / 1e3:7.0f} {sum(v for t, n, v in ref['absorbs'] if t == s and n == 'Stagger') / 1e3:7.0f} "
       f"{sum(v for t, n, v in ref['absorbs'] if t == s and n != 'Stagger') / 1e3:7.0f}")
agg = Counter()
selfo, healo, abso, srco = Counter(), Counter(), Counter(), Counter()
secs = 0
hp_end = []
for p in ours:
    end = p["stand"] if p["stand"] is not None else p["end"]
    secs += end
    for r in p["taken"]:
        if 0 <= r[0] < end:
            agg["taken"] += r[6]
            agg["stagger"] += r[8] or 0
            srco[(r[3] or "?", "melee" if r[4] == 0 else nm(r[4]))] += r[6] + (r[8] or 0)
            for kv in (r[7] or "").split(","):
                if ":" in kv:
                    a, b = kv.split(":")
                    if int(a) != 115069:
                        abso[int(a)] += int(b)
    last = [r for r in p["taken"] if r[0] < end and r[10]]
    if last:
        hp_end.append(100 * last[-1][10] / last[-1][11])
    for t, spec, s, eff, ab_, oh in p["heals_on_tank"]:
        if 0 <= t < end:
            (selfo if spec == "Brewmaster" else healo)[s if spec == "Brewmaster" else f"{spec}:{s}"] += eff + ab_
pr(f"ours ({len(ours)} parties, {secs:.0f} party-s): taken {agg['taken'] / secs / 1e3:.0f} (incl. Stagger ticks), staggered {agg['stagger'] / secs / 1e3:.0f}, "
   f"self heal {sum(selfo.values()) / secs / 1e3:.0f} [{', '.join(f'{k} {v / secs / 1e3:.0f}' for k, v in selfo.most_common(8))}], "
   f"absorbs (not Stagger) {sum(abso.values()) / secs / 1e3:.0f} [{', '.join(f'{k} {v / secs / 1e3:.0f}' for k, v in abso.most_common(5))}], "
   f"healers on tank {sum(healo.values()) / secs / 1e3:.0f} [{', '.join(f'{k} {v / secs / 1e3:.0f}' for k, v in healo.most_common(6))}]")
pr(f"ours tank health at the gather's end median {med(hp_end):.0f}%; gather damage on the tank by source (k/s, Stagger share included): " +
   ", ".join(f"{a} {b} {v / secs / 1e3:.0f}" for (a, b), v in srco.most_common(8)))
rin = Counter()
for t, src, abl, amt, absd, o in ref["taken_rows"]:
    if beg <= t < st:
        rin[(src, abl)] += amt + (absd if src != "Stagger" else 0)
pr(f"reference gather intake by source (k/s; a hit's amount + its absorbed part, which is mostly Stagger; Stagger = the ticks paid): " +
   ", ".join(f"{a} {b} {v / rd_ / 1e3:.0f}" for (a, b), v in rin.most_common(8)))
hp_ref = [h for t, h in ref["tank_hp"] if abs(t - st) < 0.6]
pr(f"reference tank health at the stand {med(hp_ref):.0f}%, lowest in the gather {min(h for t, h in ref['tank_hp'] if beg <= t <= st):.0f}%")
pr("ours per second from begin, pooled mean per party (taken / self heal / healer heal / staggered / other absorbs, k):")
for s in range(0, int(max(durs)) + 1):
    n = sum(1 for p in ours if (p["stand"] if p["stand"] is not None else p["end"]) > s)
    if not n:
        break
    tk_ = sum(r[6] for p in ours for r in p["taken"] if int(r[0]) == s and r[0] >= 0)
    sg = sum(r[8] or 0 for p in ours for r in p["taken"] if int(r[0]) == s and r[0] >= 0)
    ab2 = sum(int(kv.split(":")[1]) for p in ours for r in p["taken"] if int(r[0]) == s and r[0] >= 0
              for kv in (r[7] or "").split(",") if ":" in kv and not kv.startswith("115069:"))
    sh = sum(h[3] + h[4] for p in ours for h in p["heals_on_tank"] if int(h[0]) == s and h[0] >= 0 and h[1] == "Brewmaster")
    hh = sum(h[3] + h[4] for p in ours for h in p["heals_on_tank"] if int(h[0]) == s and h[0] >= 0 and h[1] != "Brewmaster")
    pr(f"  {s:4d} n={n:2d} {tk_ / n / 1e3:7.0f} {sh / n / 1e3:7.0f} {hh / n / 1e3:7.0f} {sg / n / 1e3:7.0f} {ab2 / n / 1e3:7.0f}")

# ---------------- 5. peel ----------------
pr("\n## 5. Creatures hitting a member other than the tank during the gather (begin-1 .. stand+2)")
pr("reference (t, member, creature, ability, amount, outcome, healer heal on the tank in the 3 s before):")
for r in ref["peel"]:
    pr("  " + str(r))
pr("  reference melee swings on a non-tank member in the window: " + str(sum(1 for r in ref["peel"] if r[3] == "Melee")))
pk = Counter()
first_rows = []
for p in ours:
    end = p["stand"] if p["stand"] is not None else p["end"]
    heals = [(h[0], h[3] + h[4]) for h in p["heals_on_tank"] if h[1] == "Restoration"]
    seen = set()
    for t, who, g, n, s, o, a in p["member_taken"]:
        if -1 <= t <= end + 2 and s == 0:
            pk[(who, n)] += 1
            if (who, g) not in seen:
                seen.add((who, g))
                first_rows.append((p["suffix"], round(t, 1), who, n, sum(v for ht, v in heals if t - 3 <= ht <= t)))
pr(f"ours melee swings on non-tank members in the gather, pooled over {len(ours)} parties (member, creature: swings):")
for (w, n), v in pk.most_common(20):
    pr(f"  {w:12s} {n:24s} {v} ({v / len(ours):.1f}/party)")
ab_ = Counter()
for p in ours:
    end = p["stand"] if p["stand"] is not None else p["end"]
    for t, who, g, n, s_, o, a in p["member_taken"]:
        if -1 <= t <= end + 2 and s_ and okc(g, n) and a:
            ab_[(who, n, s_)] += 1
pr("ours creature spells landing on non-tank members in the gather (member, creature, spell: hits per party): " +
   "; ".join(f"{w} {n} {s_} {v / len(ours):.1f}" for (w, n, s_), v in ab_.most_common(12)))
byw = Counter(r[2] for r in first_rows)
pr(f"ours (member, creature) pairs with a melee swing: {len(first_rows)} ({len(first_rows) / len(ours):.1f}/party); by member {dict(byw)}")
hb = [r[4] for r in first_rows if r[2] == "Restoration"]
pr(f"  healer: first swing of each creature on it - healer's heals on the tank in the 3 s before: median {med(hb) / 1e3:.0f}k, "
   f"with any heal {sum(1 for x in hb if x > 0)}/{len(hb)}")
for r in sorted(first_rows)[:60]:
    pr("  " + str(r))

# ---------------- extra: contact order, mobility timing, speed by second ----------------
pr("\n## 6. When each creature kind joins (first contact, s before the stand): reference against ours (median over parties)")
rk = defaultdict(list)
for c in ref["creatures"].values():
    if c["name"] != "Environment":
        rk[c["name"]].append(round(c["contact"] - st, 1))
ok = defaultdict(list)
for p in ours:
    end = p["stand"] if p["stand"] is not None else p["end"]
    names, contact = {}, {}
    for r in p["tank_dmg"]:
        names[r[1]] = r[3]
        if r[0] >= 0:
            contact[r[1]] = min(contact.get(r[1], 1e9), r[0])
    for r in p["taken"]:
        names.setdefault(r[2], r[3])
        if r[0] >= 0 and r[2]:
            contact[r[2]] = min(contact.get(r[2], 1e9), r[0])
    for t, who, g, e, s_ in p["member_dmg"]:
        if t >= 0:
            contact[g] = min(contact.get(g, 1e9), t)
    for t, who, g, n, s_, o, a in p["member_taken"]:
        names.setdefault(g, n)
        if t >= 0 and g:
            contact[g] = min(contact.get(g, 1e9), t)
    for g, c in contact.items():
        if c <= end and names.get(g) and okc(g, names.get(g)):
            ok[names[g]].append(c - end)
for n in sorted(set(rk) | set(ok), key=lambda n: med(rk.get(n, [])) if rk.get(n) else 0):
    pr(f"  {n:24s} reference {rk.get(n, [])}  ours median {med(ok.get(n, [])):.1f} (n={len(ok.get(n, []))}/{len(ours)} parties, earliest {min(ok.get(n, [0])):.1f})")
pr("\n## 7. Movement abilities: time from the first tag (reference first tag {:.1f}, stand {:.1f})".format(R["first_tag"], st))
pr("  reference: " + ", ".join(f"{nm(s_)} {t - R['first_tag']:+.1f}" for t, s_, tg in R["casts"] if CAT.get(s_) == "mobility" and beg <= t <= st + 1)
   + "; Ring of Peace " + ", ".join(f"{t - R['first_tag']:+.1f}" for t, s_, tg in R["casts"] if s_ == 116844 and beg <= t <= st))
rel = defaultdict(list)
for p in ours:
    end = p["stand"] if p["stand"] is not None else p["end"]
    cl, _ = ours_casts(p)
    ft = min([r[0] for r in p["tank_dmg"] if r[0] >= 0] + [t for t, s_, src, tg in cl if s_ == 115546 and t >= 0] + [end])
    for t, s_, src, tg in cl:
        if (CAT.get(s_) == "mobility" or s_ == 116844) and 0 <= t <= end + 1:
            rel[nm(s_)].append(round(t - ft, 1))
    rel["(first tag from begin)"].append(round(ft, 1))
    rel["(stand from first tag)"].append(round(end - ft, 1))
for k, v in rel.items():
    pr(f"  ours {k:26s} n={len(v):3d} median {med(v):+.1f}; before the first tag {sum(1 for x in v if x < 0)}; values {sorted(v)[:40]}")
pr("\n## 8. Tank speed by second before the stand (yd/s; ours median over parties, reference)")
for k in range(-16, 2):
    vs = []
    for p in ours:
        end = p["stand"] if p["stand"] is not None else p["end"]
        seg = [r for r in p["pos"] if end + k <= r[0] <= end + k + 1]
        if len(seg) >= 2 and seg[-1][0] - seg[0][0] >= 0.4:
            vs.append(math.hypot(seg[-1][1] - seg[0][1], seg[-1][2] - seg[0][2]) / (seg[-1][0] - seg[0][0]))
    rr = next((r for r in ref["seconds"] if r["t"] == int(st) + k), None)
    pr(f"  {k:+3d} ours {med(vs):5.1f} (n={len(vs)})  reference {('-' if not rr or rr['tank_speed'] is None else format(rr['tank_speed'], '.1f')):>5s} "
       f"nearest creature {('-' if not rr or rr['nearest_yd'] is None else format(rr['nearest_yd'], '.0f')):>4s} yd")
out.close()
