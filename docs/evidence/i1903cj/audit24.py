#!/usr/bin/env python3
"""+24 Den of Nalorakk: ability-by-ability damage of our five bots against the reference Rq8vjW6TXLaMwYPA#1.

Usage: audit24.py OUTDIR OURS.json[:LABEL] ...

Reference: the Warcraft Logs cache pages of report Rq8vjW6TXLaMwYPA fight 1 (DamageDone Friendlies events from the
fight start, Casts events, actors, abilities), fight time 0-REF_END s (route pulls 1-10). Ours: extract_ours.py output
(key start to the first wipe).

In-combat seconds, both sides by one rule: a player's damage events (its pets' included) and casts, merged into
intervals where consecutive events are at most GAP s apart, each interval counting (last - first + 1) s.
"""
import gzip, json, os, subprocess, sys
from collections import defaultdict

CACHE = "/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"
REF_END = 125.0
GAP = 5.0
FIGHT_START = 7389
PAGES_DD = ["979b43126c6fbe7a029ab1ba7d4de6fdefd87a9f", "0526fd06791de872feb9257f91fdba680e04df37"]
PAGE_CASTS = "e7847e9cf7b390c87186e6c907699c3c25e2a632"
ACTORS = "5a2c31748ec7f0ca7a0d02db8569d1d1efd24cd5"
ABILITIES = "3db88eec6a336cae8965dfd0b488479fc219ffa6"
REF_PLAYERS = {1: "Monk-Brewmaster", 2: "Druid-Feral", 3: "Shaman-Restoration", 4: "Warrior-Arms", 5: "Rogue-Outlaw"}
SPECS = ["Monk-Brewmaster", "Shaman-Restoration", "Warrior-Arms", "Rogue-Outlaw", "Druid-Feral"]
SPELL_NAMES = "/home/accoleon/wowmidnight-runtime/cache/telemetry/spell-names.json"
WOWDB2 = "/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2"


def page(h):
    return json.load(gzip.open(os.path.join(CACHE, h + ".json.gz"), "rt"))["data"]["reportData"]["report"]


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


names = {int(k): v for k, v in json.load(open(SPELL_NAMES)).items()}
for a in page(ABILITIES)["masterData"]["abilities"]:
    names.setdefault(a["gameID"], a["name"])


def spell_name(s):
    if s == 0:
        return "Melee"
    if s not in names:
        try:
            r = subprocess.run([WOWDB2, "--json", "spell", str(s)], capture_output=True, text=True, timeout=30)
            names[s] = json.loads(r.stdout).get("name") or f"spell {s}"
        except Exception:
            names[s] = f"spell {s}"
    return names[s]


# ---------------- reference ----------------
actors = page(ACTORS)["masterData"]["actors"]
actor_by_id = {a["id"]: a for a in actors}
owner = {a["id"]: a["petOwner"] for a in actors if a["petOwner"] in REF_PLAYERS}
friendly = set(REF_PLAYERS) | set(owner)
ref = {spec: {"damage": [], "casts": [], "white": {}} for spec in SPECS}
for h in PAGES_DD:
    for e in page(h)["events"]["data"]:
        if e["type"] != "damage":
            continue
        t = (e["timestamp"] - FIGHT_START) / 1000
        if t > REF_END:
            continue
        src = e["sourceID"]
        own = src if src in REF_PLAYERS else owner.get(src)
        if own is None or e["targetID"] in friendly:
            continue
        tgt = actor_by_id.get(e["targetID"])
        if tgt is None or tgt["type"] == "Player":
            continue
        amt = e.get("amount", 0) + e.get("absorbed", 0)
        pet = actor_by_id[src]["gameID"] if src != own else 0
        ref[REF_PLAYERS[own]]["damage"].append([t, 0 if e["abilityGameID"] == 1 else e["abilityGameID"], amt, pet, "crit" if e.get("hitType") == 2 else "hit",
                                                f'{e["targetID"]}.{e.get("targetInstance", 0)}'])
        ref[REF_PLAYERS[own]]["has_crit"] = True
for e in page(PAGE_CASTS)["events"]["data"]:
    if e["type"] != "cast" or e["sourceID"] not in REF_PLAYERS:
        continue
    t = (e["timestamp"] - FIGHT_START) / 1000
    if 0 <= t <= REF_END:
        ref[REF_PLAYERS[e["sourceID"]]]["casts"].append([t, e["abilityGameID"]])
pet_names = {a["gameID"]: a["name"] for a in actors if a["type"] == "Pet"}

# ---------------- ours ----------------
datasets = []
for arg in sys.argv[2:]:
    path, _, label = arg.partition(":")
    datasets.append((label or os.path.basename(path), json.load(open(path))))
outdir = sys.argv[1]


def ability_key(spell, pet):
    return (pet, spell)


def aoe_filter(p, aoe_min):
    """The player's rows inside the 1-s bins where it damaged at least aoe_min distinct targets; seconds = those bins."""
    bins = defaultdict(set)
    for d in p["damage"]:
        bins[int(d[0])].add(d[5])
    keep = {b for b, s in bins.items() if len(s) >= aoe_min}
    return ({"damage": [d for d in p["damage"] if int(d[0]) in keep], "casts": [c for c in p["casts"] if int(c[0]) in keep],
             "white": None, "has_crit": p.get("has_crit")}, len(keep))


def summarize(players, aoe_min=None):
    """players: list of dicts with damage, casts, white -> pooled per-ability stats and totals."""
    ab = defaultdict(lambda: {"amount": 0, "hits": 0, "crits": 0, "crit_known": 0, "casts": 0})
    total, secs = 0, 0.0
    for p in players:
        if aoe_min:
            p, n = aoe_filter(p, aoe_min)
            secs += n
        else:
            times = [d[0] for d in p["damage"]] + [c[0] for c in p["casts"]]
            secs += combat_seconds(times)
        for d in p["damage"]:
            a = ab[ability_key(d[1], d[3])]
            a["amount"] += d[2]
            a["hits"] += 1
            total += d[2]
            if p.get("has_crit"):  # reference rows carry the hit type
                a["crit_known"] += 1
                a["crits"] += d[4] == "crit"
        for c in p["casts"]:
            ab[ability_key(c[1], 0)]["casts"] += 1
        for hand, outs in (p.get("white") or {}).items():
            a = ab[ability_key(0, 0)]
            landed = sum(v for k, v in outs.items() if k in ("normal", "crit", "glancing", "crushing", "block"))
            a["crit_known"] += landed
            a["crits"] += outs.get("crit", 0)
    return ab, total, secs


def targets_per_bin(players):
    """Mean distinct targets damaged per 1-s bin in which the player (or its pet) dealt damage."""
    bins = defaultdict(set)
    for i, p in enumerate(players):
        for d in p["damage"]:
            bins[(i, int(d[0]))].add(d[5])
    return sum(len(v) for v in bins.values()) / len(bins) if bins else 0


def fmt(x, d=0):
    if x is None:
        return "-"
    if abs(x) >= 1e6:
        return f"{x/1e6:.2f}M"
    if abs(x) >= 1e4:
        return f"{x/1e3:.1f}k"
    return f"{x:.{d}f}"


lines_dbp = []
summary_rows = {}
all_ours = [p for _, ds in datasets for p in ds]
main_label = datasets[0][0]
main = datasets[0][1]


def party_dps(party):
    s = 0
    for spec in SPECS:
        _, tot, secs = summarize([party["players"][spec]])
        s += tot / secs if secs else 0
    return s


best = max(main, key=party_dps)
ref_tot = {}
for spec in SPECS:
    ab, tot, secs = summarize([ref[spec]])
    ref_tot[spec] = (ab, tot, secs)

groups = [(f"{main_label} all +24 parties ({len(main)})", main),
          (f"{main_label} best party ({best['db']} run {best['run']} {best['suffix']})", [best])]
for label, ds in datasets[1:]:
    groups.append((f"{label} all +24 parties ({len(ds)})", ds))

out = []
out.append("Damage done by player, +24 Den of Nalorakk (Fortified, Tyrannical, Xal'atath's Guile on both sides)")
out.append(f"Reference Rq8vjW6TXLaMwYPA#1 fight time 0-{REF_END:.0f} s (route pulls 1-10); ours key start to the party's first wipe.")
out.append(f"In-combat seconds: a player's damage events (pets included) and casts, merged where <= {GAP:.0f} s apart, +1 s per interval.")
out.append("tgt/s = mean distinct hostile targets damaged per 1-s bin in which the player dealt damage.")
out.append("Damage = health removed on hostile creatures (overkill excluded), pets/guardians on the owner.")
out.append("")
rdps_total = sum(ref_tot[s][1] / ref_tot[s][2] for s in SPECS)
for glabel, parties in groups:
    out.append(f"== {glabel} vs reference")
    out.append(f"{'spec':20} {'ref dmg':>9} {'ref cs':>7} {'ref /cs':>9} {'ref /s':>8} | {'ours dmg/party':>14} {'ours cs':>8} {'seg cs':>7} {'ours /cs':>9} {'ours /s':>8} {'ratio /cs':>9} {'ratio /pull':>11} {'tgt/s ref':>9} {'tgt/s ours':>10}")
    pulls = sum(max(p["pulls"]) if p["pulls"] else 0 for p in parties)
    wall = sum((p["end"] - p["start"]) / 1000 for p in parties)
    party_sum = 0
    for spec in SPECS:
        rab, rtot, rsecs = ref_tot[spec]
        pl = [p["players"][spec] for p in parties]
        ab, tot, secs = summarize(pl)
        seg = sum(x["seg_combat_s"] for x in pl)
        n = len(parties)
        ours_cs = tot / secs if secs else 0
        party_sum += ours_cs
        ref_pull = rtot / 10
        ours_pull = tot / pulls if pulls else 0
        out.append(f"{spec:20} {fmt(rtot):>9} {rsecs:7.0f} {fmt(rtot/rsecs):>9} {fmt(rtot/REF_END):>8} | {fmt(tot/n):>14} {secs/n:8.0f} {seg/n:7.0f} {fmt(ours_cs):>9} {fmt(tot/wall):>8} {ours_cs/(rtot/rsecs):9.2f} {ours_pull/ref_pull:11.2f} {targets_per_bin([ref[spec]]):9.2f} {targets_per_bin(pl):10.2f}")
    out.append(f"{'party (sum of /cs)':20} {'':>9} {'':>7} {fmt(rdps_total):>9} {fmt(sum(ref_tot[s][1] for s in SPECS)/REF_END):>8} | {'':>14} {'':>8} {'':>7} {fmt(party_sum):>9} {'':>8} {party_sum/rdps_total:9.2f}")
    out.append(f"  ours: {len(parties)} parties, mean window {wall/len(parties):.0f} s, mean route pulls engaged {pulls/len(parties):.1f} (pull_n); reference 125 s, 10 route pulls")
    out.append("")
    summary_rows[glabel] = party_sum / rdps_total

out.append("Per party (" + main_label + "), damage per in-combat second, sum of the five:")
for p in sorted(main, key=party_dps, reverse=True):
    per = []
    for spec in SPECS:
        _, t, s = summarize([p["players"][spec]])
        per.append(f"{spec.split('-')[1][:4]} {fmt(t/s if s else 0)}")
    out.append(f"  run {p['run']} {p['suffix']}: {fmt(party_dps(p))} ({party_dps(p)/rdps_total:.2f} of ref) window {(p['end']-p['start'])/1000:.0f} s, {p['end_why']}, pulls {max(p['pulls']) if p['pulls'] else 0}; " + ", ".join(per))
open(os.path.join(outdir, "damage-by-player.txt"), "w").write("\n".join(out) + "\n")


# ---------------- abilities per spec ----------------
def label_of(key):
    pet, spell = key
    nm = spell_name(spell)
    if pet:
        return f"[pet {pet_names.get(pet, pet)}] {nm}"
    return nm


gaps = {}
aoe_gaps = {}
for spec in SPECS:
    rab, rtot, rsecs = ref_tot[spec]
    sections = []
    gap_rows = None
    for glabel, parties, aoe in [(groups[0][0], groups[0][1], None), (groups[1][0], groups[1][1], None),
                                 (groups[0][0] + ", only the 1-s bins with >= 7 distinct targets damaged (both sides)", groups[0][1], 7)]:
        if aoe:
            rab, rtot, rsecs = summarize([ref[spec]], aoe)
        else:
            rab, rtot, rsecs = ref_tot[spec]
        ab, tot, secs = summarize([p["players"][spec] for p in parties], aoe)
        # match by (pet?, spell id); our pet rows carry the creature entry, the reference's the pet's game id
        def norm(k):
            return ("pet" if k[0] else "", k[1])
        rmap = defaultdict(lambda: {"amount": 0, "hits": 0, "crits": 0, "crit_known": 0, "casts": 0, "keys": []})
        omap = defaultdict(lambda: {"amount": 0, "hits": 0, "crits": 0, "crit_known": 0, "casts": 0, "keys": []})
        for src, dst in ((rab, rmap), (ab, omap)):
            for k, v in src.items():
                d = dst[norm(k)]
                for f in ("amount", "hits", "crits", "crit_known", "casts"):
                    d[f] += v[f]
                d["keys"].append(k)
        # second pass: same name, different id
        rnames = {spell_name(k[1]).lower(): k for k in rmap}
        for k in list(omap):
            if k not in rmap and spell_name(k[1]).lower() in rnames and rnames[spell_name(k[1]).lower()] not in omap:
                omap[rnames[spell_name(k[1]).lower()]] = omap.pop(k)
        rows = []
        for k in set(rmap) | set(omap):
            r, o = rmap.get(k), omap.get(k)
            rdps = r["amount"] / rsecs if r else 0
            odps = o["amount"] / secs if o and secs else 0
            if (not r or (r["amount"] == 0 and r["casts"] == 0)) and (not o or (o["amount"] == 0 and o["casts"] == 0)):
                continue
            keys = (r["keys"] if r else []) + (o["keys"] if o else [])
            name = label_of(keys[0])
            if r and r["amount"] > 0 and (not o or o["amount"] == 0):
                flag = "MISSING"
            elif o and o["amount"] > 0 and (not r or r["amount"] == 0):
                flag = "ours-only"
            elif r and r["casts"] > 0 and (not o or o["casts"] == 0) and r["amount"] == 0:
                flag = "MISSING (cast)"
            elif o and o["casts"] > 0 and (not r or r["casts"] == 0) and o["amount"] == 0:
                flag = "ours-only (cast)"
            elif r and o and rdps > 0 and odps / rdps < 0.6:
                flag = "low"
            else:
                flag = ""
            rows.append((k, name, r, o, rdps, odps, flag))
        rows.sort(key=lambda x: -(x[4] + x[5]))

        def casts_by_name(m):
            c = defaultdict(int)
            for k, v in m.items():
                c[spell_name(k[1]).lower()] += v["casts"]
            return c
        rcn, ocn = casts_by_name(rmap), casts_by_name(omap)

        def cols(v, tot_, secs_, cn=None, key=None):
            if not v:
                return ["-"] * 6
            cpm = v["casts"] / (secs_ / 60) if secs_ else 0
            nc = v["casts"] or (cn.get(spell_name(key[1]).lower(), 0) if cn is not None and not key[0] else 0)
            hpc = v["hits"] / nc if nc else None
            share = v["amount"] / tot_ * 100 if tot_ else 0
            dph = v["amount"] / v["hits"] if v["hits"] else None
            crit = v["crits"] / v["crit_known"] * 100 if v["crit_known"] else None
            return [f"{cpm:.1f}", fmt(hpc, 2) if hpc is not None else "-", f"{share:.1f}", fmt(dph), "-" if crit is None else f"{crit:.0f}",
                    fmt(v["amount"] / secs_ if secs_ else 0)]

        hdr = (f"{'spell':>8} {'ability':40} | {'cpm':>5} {'hit/c':>6} {'%':>5} {'dmg/hit':>8} {'crit%':>5} {'/cs':>7} |"
               f" {'cpm':>5} {'hit/c':>6} {'%':>5} {'dmg/hit':>8} {'crit%':>5} {'/cs':>7} | {'ratio':>5} {'lost/cs':>8} flag")
        s = [f"== {spec}: reference (left) vs {glabel} (right)",
             f"reference: {fmt(rtot)} over {rsecs:.0f} in-combat s = {fmt(rtot/rsecs)}/cs;  ours: {fmt(tot)} over {secs:.0f} in-combat s = {fmt(tot/secs if secs else 0)}/cs (ratio {(tot/secs)/(rtot/rsecs):.2f})",
             "cpm = casts per in-combat minute; hit/c = damage events per cast of the spell or of the cast spell of the same name; % = share of the player's damage; /cs = damage per in-combat second;",
             "crit% ours is known for melee swings only (the telemetry's damage rows carry no crit); lost/cs = ref /cs - ours /cs.",
             hdr]
        for k, name, r, o, rdps, odps, flag in rows:
            spellid = k[1]
            ratio = f"{odps/rdps:.2f}" if rdps else "-"
            s.append(f"{spellid:>8} {name[:40]:40} | " + " ".join(f"{c:>{w}}" for c, w in zip(cols(r, rtot, rsecs, rcn, k), (5, 6, 5, 8, 5, 7)))
                     + " | " + " ".join(f"{c:>{w}}" for c, w in zip(cols(o, tot, secs, ocn, k), (5, 6, 5, 8, 5, 7)))
                     + f" | {ratio:>5} {fmt(rdps-odps):>8} {flag}")
        sections.append("\n".join(s))
        if gap_rows is None:
            gap_rows = (rows, tot, secs)
        elif aoe:
            aoe_rows = (rows, tot, secs, rtot, rsecs)
    gaps[spec] = gap_rows
    aoe_gaps[spec] = aoe_rows
    fn = "abilities-" + spec.split("-")[1].lower() + ".txt"
    open(os.path.join(outdir, fn), "w").write("\n\n".join(sections) + "\n")

json.dump({"summary_rows": summary_rows,
           "ref": {s: [ref_tot[s][1], ref_tot[s][2]] for s in SPECS},
           "gaps": {spec: {"ours_tot": g[1], "ours_secs": g[2],
                           "rows": [[k[1], name, rdps, odps, flag] for k, name, r, o, rdps, odps, flag in g[0]]}
                    for spec, g in gaps.items()},
           "aoe": {spec: {"ours_tot": g[1], "ours_secs": g[2], "ref_tot": g[3], "ref_secs": g[4],
                          "rows": [[k[1], name, rdps, odps, flag] for k, name, r, o, rdps, odps, flag in g[0]]}
                   for spec, g in aoe_gaps.items()},
           "best": [best["run"], best["suffix"]]},
          open(os.path.join(outdir, "gaps.json"), "w"), indent=1)
json.dump({str(k): v for k, v in names.items()}, open("/tmp/a24/names.json", "w"))
print(open(os.path.join(outdir, "damage-by-player.txt")).read())
