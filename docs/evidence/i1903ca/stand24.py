#!/usr/bin/env python3
"""+24 Den of Nalorakk, Arms / Outlaw / Feral against the reference Rq8vjW6TXLaMwYPA#1 over two windows:
the first gather's stand (stand to +30 s; reference 31-61 s fight time) and the whole route-pull window (ours key start to
the first wipe, reference 0-125 s). Per ability: casts per in-combat minute, hits per cast, damage per hit, crit rate,
damage per in-combat second; hits per cast in the 1-s bins with 11+ distinct targets damaged; tracked aura uptime as the
share of the player's damage events with the aura up (reference: the event's buffs field; ours: Combat.metrics.aura
apply/remove intervals); party damage into the stand per second.

Usage: stand24.py OUT.txt OURS.json[:LABEL] ...   (extract_by.py output)
"""
import gzip, json, os, sys
from bisect import bisect_right
from collections import defaultdict

CACHE = "/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"
FIGHT_START = 7389
PAGES_DD = ["979b43126c6fbe7a029ab1ba7d4de6fdefd87a9f", "0526fd06791de872feb9257f91fdba680e04df37"]
PAGE_CASTS = "e7847e9cf7b390c87186e6c907699c3c25e2a632"
ACTORS = "5a2c31748ec7f0ca7a0d02db8569d1d1efd24cd5"
ABILITIES = "3db88eec6a336cae8965dfd0b488479fc219ffa6"
REF_PLAYERS = {1: "Monk-Brewmaster", 2: "Druid-Feral", 3: "Shaman-Restoration", 4: "Warrior-Arms", 5: "Rogue-Outlaw"}
SPECS = ["Warrior-Arms", "Rogue-Outlaw", "Druid-Feral"]
ALL = ["Monk-Brewmaster", "Shaman-Restoration", "Warrior-Arms", "Rogue-Outlaw", "Druid-Feral"]
REF_STAND, SPAN, REF_END, GAP = 31.0, 30.0, 125.0, 5.0
NAMES = "/home/accoleon/wowmidnight-runtime/cache/telemetry/spell-names.json"
AURAS = {
    "Warrior-Arms": [260708, 52437, 445584, 334783, 445606, 1269391, 1300670, 107574, 446035, 1270731, 386633, 2825],
    "Rogue-Outlaw": [1214909, 1214933, 1214934, 1214935, 1214937, 315341, 13750, 13877, 315496, 59628, 1301405, 195627,
                     2825],
    "Druid-Feral": [1263939, 1301600, 391876, 1244483, 391882, 135700, 102543, 252071, 5217, 2825],
}


def page(h):
    return json.load(gzip.open(os.path.join(CACHE, h + ".json.gz"), "rt"))["data"]["reportData"]["report"]


names = {int(k): v for k, v in json.load(open(NAMES)).items()}
for a in page(ABILITIES)["masterData"]["abilities"]:
    names.setdefault(a["gameID"], a["name"])
nm = lambda s: "Melee" if s == 0 else names.get(s, f"spell {s}")

actors = page(ACTORS)["masterData"]["actors"]
abyid = {a["id"]: a for a in actors}
owner = {a["id"]: a["petOwner"] for a in actors if a["petOwner"] in REF_PLAYERS}
friendly = set(REF_PLAYERS) | set(owner)
ref = {s: {"damage": [], "casts": [], "buffs": []} for s in ALL}
for h in PAGES_DD:
    for e in page(h)["events"]["data"]:
        if e["type"] != "damage":
            continue
        t = (e["timestamp"] - FIGHT_START) / 1000
        src = e["sourceID"]
        own = src if src in REF_PLAYERS else owner.get(src)
        if t > REF_END or own is None or e["targetID"] in friendly:
            continue
        tgt = abyid.get(e["targetID"])
        if tgt is None or tgt["type"] == "Player":
            continue
        sp = 0 if e["abilityGameID"] == 1 else e["abilityGameID"]
        ref[REF_PLAYERS[own]]["damage"].append([t, sp, e.get("amount", 0) + e.get("absorbed", 0), 1 if src != own else 0,
                                                "crit" if e.get("hitType") == 2 else "hit",
                                                f'{e["targetID"]}.{e.get("targetInstance", 0)}'])
        if src == own:
            ref[REF_PLAYERS[own]]["buffs"].append((t, {int(x) for x in e.get("buffs", "").split(".") if x}))
for e in page(PAGE_CASTS)["events"]["data"]:
    if e["type"] == "cast" and e["sourceID"] in REF_PLAYERS:
        t = (e["timestamp"] - FIGHT_START) / 1000
        if 0 <= t <= REF_END:
            ref[REF_PLAYERS[e["sourceID"]]]["casts"].append([t, e["abilityGameID"]])


def combat_seconds(times):
    times = sorted(times)
    if not times:
        return 0.0
    total, a, b = 0.0, times[0], times[0]
    for t in times[1:]:
        if t - b <= GAP:
            b = t
        else:
            total += b - a + 1
            a = b = t
    return total + b - a + 1


def cut(p, lo, hi):
    return {"damage": [d for d in p["damage"] if lo <= d[0] < hi], "casts": [c for c in p["casts"] if lo <= c[0] < hi]}


def stats(players):
    """pooled per ability: amount, hits, crits, casts; hits and casts inside the 11+-target bins; in-combat seconds."""
    ab = defaultdict(lambda: defaultdict(float))
    secs = 0.0
    for p in players:
        secs += combat_seconds([d[0] for d in p["damage"]] + [c[0] for c in p["casts"]])
        bins = defaultdict(set)
        for d in p["damage"]:
            bins[int(d[0])].add(d[5])
        big = {b for b, s in bins.items() if len(s) >= 11}
        for d in p["damage"]:
            a = ab[(d[3] and 1, d[1])]
            a["amount"] += d[2]
            a["hits"] += 1
            a["crits"] += d[4] == "crit"
            if int(d[0]) in big:
                a["hits11"] += 1
        for c in p["casts"]:
            a = ab[(0, c[1])]
            a["casts"] += 1
            if int(c[0]) in big:
                a["casts11"] += 1
    return ab, secs


def merge_by_name(ab):
    out = defaultdict(lambda: defaultdict(float))
    for (pet, sp), v in ab.items():
        k = ("[pet] " if pet else "") + nm(sp)
        o = out[k]
        for f, x in v.items():
            o[f] += x
        o.setdefault("ids", set()).add(sp) if False else None
    return out


def fmt(x):
    if abs(x) >= 1e6:
        return f"{x / 1e6:.2f}M"
    if abs(x) >= 1e3:
        return f"{x / 1e3:.0f}k"
    return f"{x:.0f}"


def ability_table(spec, rp, op, title):
    rab, rs = stats(rp)
    oab, os_ = stats(op)
    r, o = merge_by_name(rab), merge_by_name(oab)
    rt, ot = sum(v["amount"] for v in r.values()), sum(v["amount"] for v in o.values())
    L = [f"-- {spec} {title}: reference {fmt(rt / rs)}/cs over {rs:.0f} cs; ours {fmt(ot / os_ if os_ else 0)}/cs over "
         f"{os_:.0f} cs (ratio {(ot / os_) / (rt / rs) if os_ else 0:.2f})",
         f"{'ability':34} | {'cpm':>5} {'h/c':>5} {'h/c11':>5} {'/hit':>6} {'crit':>4} {'/cs':>6} | {'cpm':>5} {'h/c':>5} "
         f"{'h/c11':>5} {'/hit':>6} {'crit':>4} {'/cs':>6} | {'ratio':>5} {'lost':>6}"]
    rows = []
    for k in set(r) | set(o):
        a, b = r.get(k, {}), o.get(k, {})
        rd = a.get("amount", 0) / rs
        od = b.get("amount", 0) / os_ if os_ else 0
        if rd + od < 2000 and a.get("casts", 0) + b.get("casts", 0) == 0:
            continue
        rows.append((rd - od, k, a, b, rd, od))
    rows.sort(key=lambda x: -(x[4] + x[5]))

    def cols(v, s):
        if not v:
            return " " * 5 + " " * 6 + " " * 6 + " " * 7 + " " * 5 + " " * 7
        c = v.get("casts", 0)
        cpm = c / s * 60 if s else 0
        hpc = v.get("hits", 0) / c if c else 0
        hpc11 = v.get("hits11", 0) / v["casts11"] if v.get("casts11") else 0
        dph = v["amount"] / v["hits"] if v.get("hits") else 0
        cr = 100 * v.get("crits", 0) / v["hits"] if v.get("hits") else 0
        return (f"{cpm:5.1f} {hpc:5.1f} {hpc11:5.1f} {fmt(dph):>6} {cr:4.0f} {fmt(v.get('amount', 0) / s if s else 0):>6}")
    for lost, k, a, b, rd, od in rows[:28]:
        L.append(f"{k[:34]:34} | {cols(a, rs)} | {cols(b, os_)} | {od / rd if rd else 0:5.2f} {fmt(lost):>6}")
    return L


def ref_uptime(spec, lo, hi):
    ev = [b for t, b in ref[spec]["buffs"] if lo <= t < hi]
    return {a: (sum(a in b for b in ev) / len(ev) if ev else 0) for a in AURAS[spec]}


def our_uptime(players_windows, spec):
    """share of the player's own damage events inside the window with each aura up, pooled."""
    up = defaultdict(int)
    n = 0
    for p, lo, hi in players_windows:
        iv = defaultdict(list)
        open_at = {}
        for t, sp, what, st, rem in sorted(p.get("auras", []), key=lambda x: x[0]):
            if what == "apply":
                open_at.setdefault(sp, t)
            elif what == "remove" and sp in open_at:
                iv[sp].append((open_at.pop(sp), t))
        for sp, t in open_at.items():
            iv[sp].append((t, 1e9))
        for d in p["damage"]:
            if not (lo <= d[0] < hi) or d[3]:
                continue
            n += 1
            for a in AURAS[spec]:
                if any(x <= d[0] < y for x, y in iv.get(a, ())):
                    up[a] += 1
    return {a: up[a] / n if n else 0 for a in AURAS[spec]}


datasets = []
for arg in sys.argv[2:]:
    path, _, label = arg.partition(":")
    datasets.append((label or os.path.basename(path), json.load(open(path))))
out = [__doc__.strip().split("\n\nUsage")[0], ""]
rstand = sum(d[2] for s in ALL for d in ref[s]["damage"] if REF_STAND <= d[0] < REF_STAND + SPAN) / SPAN
out.append(f"reference party damage into the stand ({REF_STAND:.0f}-{REF_STAND + SPAN:.0f} s): {fmt(rstand)}/s")
for label, parties in datasets:
    st = [p for p in parties if p.get("stand_s") is not None]
    out.append(f"\n==== {label}: {len(parties)} +24 parties, {len(st)} reached the stand")
    per = []
    for p in st:
        s0 = p["stand_s"]
        dm = sum(d[2] for sp in ALL for d in p["players"][sp]["damage"] if s0 <= d[0] < s0 + SPAN)
        per.append((dm / SPAN, p))
    per.sort(key=lambda x: -x[0])
    if per:
        med = per[len(per) // 2][0]
        out.append(f"party damage into the stand (stand to +{SPAN:.0f} s) per s: median {fmt(med)} ({med / rstand:.2f}), "
                   f"best {fmt(per[0][0])}, worst {fmt(per[-1][0])}; per party: "
                   + ", ".join(f"{p['run']}{p['suffix']} {fmt(v)}" for v, p in per))
        for sp in ALL:
            vals = sorted(sum(d[2] for d in p["players"][sp]["damage"] if p["stand_s"] <= d[0] < p["stand_s"] + SPAN) / SPAN
                          for p in st)
            rv = sum(d[2] for d in ref[sp]["damage"] if REF_STAND <= d[0] < REF_STAND + SPAN) / SPAN
            out.append(f"  {sp:20} stand /s median {fmt(vals[len(vals) // 2])} vs ref {fmt(rv)} ({vals[len(vals) // 2] / rv:.2f})")
    for spec in SPECS:
        out.append("")
        rp = [cut(ref[spec], REF_STAND, REF_STAND + SPAN)]
        op = [cut(p["players"][spec], p["stand_s"], p["stand_s"] + SPAN) for p in st]
        out += ability_table(spec, rp, op, f"stand window (ours stand to +{SPAN:.0f} s, ref {REF_STAND:.0f}-{REF_STAND + SPAN:.0f} s)")
        out.append("")
        out += ability_table(spec, [ref[spec]], [p["players"][spec] for p in parties],
                             "all (ours key start to first wipe, ref 0-125 s)")
        ru, ra = ref_uptime(spec, REF_STAND, REF_STAND + SPAN), ref_uptime(spec, 0, REF_END)
        ou = our_uptime([(p["players"][spec], p["stand_s"], p["stand_s"] + SPAN) for p in st], spec)
        oa = our_uptime([(p["players"][spec], 0, 1e9) for p in parties], spec)
        out.append(f"   aura uptime (share of own damage events with it up)  stand: ref / ours   all: ref / ours")
        for a in AURAS[spec]:
            out.append(f"   {a:>8} {nm(a)[:34]:34} {ru[a]:5.2f} / {ou[a]:5.2f}   {ra[a]:5.2f} / {oa[a]:5.2f}")
open(sys.argv[1], "w").write("\n".join(out) + "\n")
print("\n".join(out))
