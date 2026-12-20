#!/usr/bin/env python3
"""Our +24 Restoration Shaman per second from the first gather's chain begin to its stand +30 s, per party, from the
telemetry database (docs/bot-events.md), aligned on the tank's first `pull chain` row with result `stand`.

Usage: ours_healer.py DB RUN OUT_PREFIX SUFFIX [SUFFIX ...]   (the median table names party gg's own row beside it)

Writes OUT_PREFIX-parties.txt (per party per second, its casts, its projections) and OUT_PREFIX.json; prints the median
per second over the parties. Same terms as ref_healer.py: party and tank damage taken (`original`: after mitigation,
before absorbs; Stagger ticks 124255 left out of `original`, kept in the
health removed), the healer's healing by spell (effective) and overheal %, its casts with
the target and the target's health at cast time (`hp_from` / the target's max health), mana % (power_before), Riptide
targets (a Riptide tick from the healer within the last 3 s), Healing Rain pulses, Earth Shield heals, lowest member,
enemies that damaged the party within 3 s, members the timeline projects deadly (`Combat.timeline.deadly`).
Projection check: every `Combat.heal.cast` row (the projection the heal pick read) against the target's damage taken in
the next 2.5 s (the look-ahead, `Bot.Heal.PredictMs`), `original` and `health_removed`.
"""
import json, sqlite3, statistics, sys
from collections import Counter, defaultdict

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
RUN, PREFIX, SUFFIXES = int(sys.argv[2]), sys.argv[3], sys.argv[4:]
BEST = "gg"   # wave 3's best party: its tank lives 100 s past the stand, one death in 60 s
BASES = {"Viadok": "Brewmaster", "Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
NAME = {77472: "Healing Wave", 8004: "Healing Wave", 1064: "Chain Heal", 61295: "Riptide", 73921: "Healing Rain",
        382311: "Ancestral Awakening", 31616: "Nature's Guardian", 52042: "Healing Stream Totem", 382024: "Earthliving",
        73685: "Unleash Life", 458357: "Totemic Rebound", 1267745: "Stormstream", 379: "Earth Shield", 1300642: "Condensation",
        114942: "Healing Tide", 444995: "Surging Totem", 108280: "Healing Tide Totem", 98008: "Spirit Link Totem",
        378081: "Nature's Swiftness", 108271: "Astral Shift", 1267068: "Stormstream Totem", 5394: "Healing Stream Totem",
        79206: "Spiritwalker's Grace", 108287: "Totemic Projection", 2825: "Bloodlust", 77130: "Purify Spirit",
        114052: "Ascendance", 188443: "Chain Lightning", 51505: "Lava Burst", 188196: "Lightning Bolt", 470411: "Flame Shock",
        57994: "Wind Shear", 462854: "Skyfury", 52127: "Water Shield", 974: "Earth Shield", 1231411: "Recuperate",
        1291894: "Soulcoiler Ritual Vessel", 1293046: "Soulcoil Barrier"}
COOLDOWNS = {108280, 98008, 444995, 5394, 378081, 108271, 1267068, 73685, 79206, 108287, 114052, 2825}
nm = lambda s: NAME.get(s, f"spell {s}")
names = {g: n for g, n in db.execute("SELECT guid, name FROM bot")}
inv = {n: g for g, n in names.items()}


def member(base, suf):
    for cut in (len(base), 12 - len(suf)):
        g = inv.get((base[:cut] + suf)[:12])
        if g:
            return g


def q(sql, *a):
    for row in db.execute(sql, a):
        yield row


parties = []
for suf in SUFFIXES:
    guid = {role: member(b, suf) for b, role in BASES.items()}
    if not guid["Brewmaster"] or not guid["Restoration"]:
        continue
    role_of = {g: r for r, g in guid.items() if g}
    name_role = {names[g]: r for g, r in role_of.items()}
    tank, healer = guid["Brewmaster"], guid["Restoration"]
    st = db.execute("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (RUN, tank)).fetchone()
    if not st:
        continue
    stand = st[0]
    chain = json.loads(st[1]).get("chain")
    bg = db.execute("SELECT max(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='begin' AND t<=?", (RUN, tank, stand)).fetchone()[0]
    t0, t1 = (bg or stand - 20000) - 2000, stand + 31000
    rel = lambda t: (t - stand) / 1000.0
    gl = ",".join(str(g) for g in role_of)
    hp = defaultdict(list); maxhp = {}
    taken = Counter(); tank_taken = Counter(); src = defaultdict(set); dmg = []
    for t, g, p in q(f"SELECT t, guid, payload FROM event WHERE run_id=? AND guid IN ({gl}) AND feature='damage' AND type='taken' AND t BETWEEN ? AND ? ORDER BY t", RUN, t0, t1):
        d = json.loads(p)
        if d.get("max_hp"):
            hp[role_of[g]].append((t, 100.0 * d["hp"] / d["max_hp"])); maxhp[role_of[g]] = d["max_hp"]
        if d.get("spell") == 124255:
            dmg.append((t, role_of[g], 0, d.get("health_removed") or 0))
            continue
        s = int(rel(t) // 1)
        a = d.get("original") or d.get("damage") or 0
        taken[s] += a
        if g == tank:
            tank_taken[s] += a
        if d.get("source_entry"):
            src[s].add(d.get("source_guid"))
        dmg.append((t, role_of[g], a, d.get("health_removed") or 0))
    heal_eff = defaultdict(Counter); heal_over = defaultdict(Counter); rip = []; hr = Counter(); es = Counter(); hevents = []
    for t, g, p in q(f"SELECT t, guid, payload FROM event WHERE run_id=? AND guid IN ({gl}) AND feature='heal' AND type='done' AND t BETWEEN ? AND ? ORDER BY t", RUN, t0, t1):
        d = json.loads(p)
        tr = name_role.get(d.get("target"))
        if tr and d.get("target_max_hp"):
            hp[tr].append((t, 100.0 * d["target_hp"] / d["target_max_hp"])); maxhp.setdefault(tr, d["target_max_hp"])
        if g != healer:
            continue
        s = int(rel(t) // 1); sp = d.get("spell")
        heal_eff[s][sp] += d.get("effective") or 0; heal_over[s][sp] += d.get("overheal") or 0
        hevents.append((t, sp, tr, d.get("effective") or 0, d.get("overheal") or 0, bool(d.get("periodic"))))
        if sp == 61295 and d.get("periodic"):
            rip.append((t, tr))
        if sp == 73921:
            hr[s] += 1
        if sp == 379:
            es[s] += 1
    for k in hp:
        hp[k].sort()

    def hp_at(r, t):
        last = None
        for row in hp.get(r, []):
            if row[0] > t:
                break
            last = row
        return last[1] if last else None

    casts = []; mana = {}
    for t, ty, p in q("SELECT t, type, payload FROM event WHERE run_id=? AND guid=? AND feature='rotation' AND type IN ('cast_verified','cast_unverified') AND t BETWEEN ? AND ? ORDER BY t", RUN, healer, t0, t1):
        d = json.loads(p)
        if d.get("power_before") is not None:
            mana[int(rel(t) // 1)] = 100.0 * d["power_before"] / 283920
        tr = name_role.get(d.get("target"))
        thp = 100.0 * d["hp_from"] / maxhp[tr] if tr and d.get("hp_from") is not None and maxhp.get(tr) else None
        casts.append({"t": t, "rel": round(rel(t), 2), "spell": d.get("spell"), "name": nm(d.get("spell")), "target": tr or (d.get("target") or "-"),
                      "target_hp": thp})
    proj = []
    for t, p in q("SELECT t, payload FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='cast' AND t BETWEEN ? AND ? ORDER BY t", RUN, healer, t0, t1):
        d = json.loads(p)
        tr = name_role.get(d.get("target"))
        nxt = sum(a for (u, r, a, h) in dmg if r == tr and t <= u < t + 2500)
        nxt_h = sum(h for (u, r, a, h) in dmg if r == tr and t <= u < t + 2500)
        m = maxhp.get(tr, 1)
        proj.append({"rel": round(rel(t), 2), "spell": nm(d.get("spell")), "target": tr, "now": d.get("now_pct"), "projected": d.get("projected_pct"),
                     "loss": d.get("loss_pct"), "rate_loss": d.get("rate_loss_pct"), "due": d.get("due_pct"), "incoming": d.get("incoming"),
                     "actual_original_pct": round(100 * nxt / m, 1), "actual_removed_pct": round(100 * nxt_h / m, 1),
                     "hp_after_2_5s": hp_at(tr, t + 2500)})
    deadly = defaultdict(set)
    for t, p in q("SELECT t, payload FROM event WHERE run_id=? AND feature='timeline' AND type='deadly' AND t BETWEEN ? AND ?", RUN, t0, t1):
        d = json.loads(p)
        r = name_role.get(d.get("member"))
        if r:
            deadly[int(rel(t) // 1)].add(r)
    peak = max(taken.values() or [1])
    for c in casts:
        tr = c["target"] if c["target"] in maxhp else None
        if tr:
            c["target_dmg_next3s_pct"] = round(100 * sum(a for (u, r, a, h) in dmg if r == tr and c["t"] <= u < c["t"] + 3000) / maxhp[tr], 1)
            hs = [h for h in hevents if h[1] in (c["spell"], 77472 if c["spell"] == 8004 else -1) and c["t"] <= h[0] < c["t"] + 1500 and not h[5]]
            tot = sum(h[3] + h[4] for h in hs)
            c["overheal_pct"] = round(100 * sum(h[4] for h in hs) / tot) if tot else None
        sp = [s for s in sorted(taken) if s >= int(c["rel"] // 1) and taken[s] >= 0.25 * peak]
        c["s_to_next_spike"] = round(sp[0] - c["rel"], 1) if sp else None
    rows = {}
    lo, hi = int(rel(bg or stand - 20000) // 1), 30
    for s in range(lo, hi + 1):
        rips = {w for (t, w) in rip if s - 2 <= rel(t) < s + 1}
        lows = [(hp_at(r, stand + (s + 1) * 1000 - 1), r) for r in role_of.values()]
        dead = sum(1 for x in lows if x[0] is not None and x[0] <= 0)
        lows = [x for x in lows if x[0] is not None and x[0] > 0]
        low = min(lows) if lows else (None, "-")
        eff = sum(heal_eff[s].values()); ov = sum(heal_over[s].values())
        rows[s] = {"dead": dead, "party_taken_k": taken[s] / 1000, "tank_taken_k": tank_taken[s] / 1000, "heal_k": eff / 1000,
                   "overheal_pct": 100 * ov / (eff + ov) if eff + ov else None,
                   "heal_by_spell": {nm(k): round(v / 1000) for k, v in heal_eff[s].most_common(4) if v},
                   "casts": [f"{c['name']}>{c['target']}@{c['target_hp']:.0f}%" if c["target_hp"] is not None else c["name"]
                             for c in casts if int(c["rel"] // 1) == s],
                   "mana_pct": mana.get(s), "riptides": len(rips), "hr": hr[s], "es": es[s],
                   "lowest_pct": low[0], "lowest": f"{low[1]} {low[0]:.0f}%" if low[0] is not None else "-",
                   "enemies_3s": len(set().union(*(src[x] for x in (s - 2, s - 1, s)))), "deadly": sorted(deadly[s])}
    deaths = [rel(t) for t, in q(f"SELECT t FROM event WHERE run_id=? AND guid IN ({gl}) AND feature='death' AND type='died' AND t BETWEEN ? AND ?", RUN, t0, t1)]
    parties.append({"suffix": suf, "stand_ms": stand, "begin_rel": rel(bg) if bg else None, "rows": rows, "casts": casts, "proj": proj,
                    "deaths": sorted(deaths), "maxhp": maxhp})

with open(PREFIX + "-parties.txt", "w") as f:
    for P in parties:
        f.write(f"\n## party {P['suffix']} run {RUN}: chain begin {P['begin_rel']:+.1f} s, deaths at {', '.join(f'{d:+.1f}' for d in P['deaths']) or 'none'}\n")
        f.write("rel | party taken k | tank taken k | heal k (overheal %) | top spells k | casts (target@hp) | mana % | Riptides | HR pulses | ES heals | lowest | enemies (3 s) | deadly\n")
        for s, r in sorted(P["rows"].items()):
            f.write(f"{s:+d} | {r['party_taken_k']:.0f} | {r['tank_taken_k']:.0f} | {r['heal_k']:.0f} ({'-' if r['overheal_pct'] is None else round(r['overheal_pct'])}) | "
                    f"{', '.join(f'{k} {v}' for k, v in r['heal_by_spell'].items())} | {'; '.join(r['casts'])} | {'' if r['mana_pct'] is None else round(r['mana_pct'])} | "
                    f"{r['riptides']} | {r['hr']} | {r['es']} | {r['lowest']} | {r['enemies_3s']} | {','.join(r['deadly'])}\n")
        f.write("casts: rel | spell | target | hp at cast | target damage next 3 s % | overheal % | s to next spike\n")
        for c in P["casts"]:
            f.write(f"  {c['rel']:+.1f} | {c['name']} | {c['target']} | {'' if c['target_hp'] is None else round(c['target_hp'])} | {c.get('target_dmg_next3s_pct', '')} | "
                    f"{'' if c.get('overheal_pct') is None else c['overheal_pct']} | {'' if c['s_to_next_spike'] is None else c['s_to_next_spike']}\n")
        f.write("projection at heal pick: rel | heal | target | now % | projected % | loss % (rate loss) | incoming | actual next 2.5 s: original % / health removed % | hp 2.5 s later\n")
        for x in P["proj"]:
            f.write(f"  {x['rel']:+.1f} | {x['spell']} | {x['target']} | {x['now']:.0f} | {x['projected']:.0f} | {x['loss']:.0f} ({x['rate_loss']:.0f}) | {x['incoming']} | "
                    f"{x['actual_original_pct']} / {x['actual_removed_pct']} | {'' if x['hp_after_2_5s'] is None else round(x['hp_after_2_5s'])}\n")

json.dump(parties, open(PREFIX + ".json", "w"), default=str)
print(f"# ours run {RUN}, parties {', '.join(P['suffix'] for P in parties)}; median over the parties per second from the stand (rel)")
print("rel | party taken k | tank taken k | heal k | overheal % | mana % | Riptides | Healing Rain pulses | lowest living % | dead (mean) | enemies (3 s) | deadly members (mean) | parties | best party (gg): heal k, lowest, casts")
med = lambda xs: statistics.median(xs) if xs else None
for s in range(-22, 31):
    rs = [P["rows"][s] for P in parties if s in P["rows"]]
    if not rs:
        continue
    g = lambda k: med([r[k] for r in rs if r[k] is not None])
    f0 = lambda v: "-" if v is None else f"{v:.0f}"
    print(f"{s:+d} | {f0(g('party_taken_k'))} | {f0(g('tank_taken_k'))} | {f0(g('heal_k'))} | {f0(g('overheal_pct'))} | {f0(g('mana_pct'))} | {f0(g('riptides'))} | "
          f"{f0(g('hr'))} | {f0(g('lowest_pct'))} | {statistics.mean(r['dead'] for r in rs):.1f} | {f0(g('enemies_3s'))} | {statistics.mean(len(r['deadly']) for r in rs):.1f} | {len(rs)} | "
          + "; ".join(f"{P['rows'][s]['heal_k']:.0f}k, {P['rows'][s]['lowest']}, {', '.join(P['rows'][s]['casts'])}" for P in parties if P['suffix'] == BEST and s in P['rows']))
