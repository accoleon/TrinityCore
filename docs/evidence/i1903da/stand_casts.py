#!/usr/bin/env python3
"""Each member's casts at the first gather's stand (chain 12 `stand` row of the tank), one line per cast: seconds from the stand,
spell, the bot's primary power before it, cast distance, target; a gap of 1.6 s or more between casts is followed by what the
bot logged in it (not_cast gates, hazard steps, out_of_melee, refusals). Usage: stand_casts.py DB RUN SUFFIX [SPEC] [FROM TO]"""
import collections, json, sqlite3, sys
db, run, sfx = sys.argv[1], int(sys.argv[2]), sys.argv[3]
only = sys.argv[4] if len(sys.argv) > 4 and sys.argv[4] != "-" else None
a, b = (float(sys.argv[5]), float(sys.argv[6])) if len(sys.argv) > 6 else (-3.0, 30.0)
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
SPEC = {"Viadok": "Brewmaster", "Kukokarn": "Restoration", "Tuflashor": "Feral", "Tretrarrei": "Arms", "Saedraglia": "Outlaw"}
N = {22568: "FBite", 285381: "PWrath", 1822: "Rake", 106785: "Swipe", 213764: "Swipe", 441591: "Ravage", 5221: "Shred", 1079: "Rip",
     5217: "TFury", 102543: "Incarn", 1243807: "FFrenzy", 274837: "FFrenzy", 2782: "RemCorr", 106839: "SkullBash", 5215: "Prowl", 102547: "Prowl",
     315341: "BtE", 13877: "BFlurry", 193315: "SinStrike", 2098: "Dispatch", 271877: "BRush", 185763: "PistolShot", 51690: "KSpree",
     13750: "ARush", 441776: "CoupDeGr", 1214909: "RtB", 1766: "Kick", 2983: "Sprint", 381989: "KIR", 1277933: "Prep",
     281000: "Execute", 163201: "Execute", 845: "Cleave", 7384: "Overpower", 12294: "MStrike", 446035: "Bladestorm", 227847: "Bladestorm", 167105: "CSmash",
     107574: "Avatar", 260708: "SwStrikes", 6552: "Pummel", 1464: "Slam", 1269383: "HStrike", 202168: "ImpVict", 6544: "HLeap",
     61295: "Riptide", 1064: "ChainHeal", 77472: "HWave", 8004: "HSurge", 188443: "ChainLight", 77130: "PurifySp", 5394: "HSTotem",
     73685: "UnlLife", 470411: "FlameShock", 51505: "LavaBurst", 57994: "WindShear", 108280: "HTTotem", 98008: "SLTotem",
     121253: "KegSmash", 115181: "BoF", 205523: "BoK", 100780: "TigerPalm", 322729: "SCK", 119582: "PurBrew", 1241059: "CelInf",
     115546: "Provoke", 116705: "SpearHand", 115399: "BOB", 123986: "ChiBurst", 109132: "Roll", 116841: "TLust", 119381: "LegSweep"}
names = {g: n for g, n in c.execute("select guid,name from bot where name like ?", ("%" + sfx,))}
members = {g: n for g, n in names.items() if n[:-len(sfx)] in SPEC}
tank = next(g for g, n in members.items() if n.startswith("Viadok"))
st = c.execute("select min(t) from event where run_id=? and guid=? and type='chain' and json_extract(payload,'$.result')='stand' and json_extract(payload,'$.chain')=12", (run, tank)).fetchone()[0]
if st is None:
    sys.exit(f"{sfx}: no chain 12 stand")
lo, hi = st + int(a * 1000), st + int(b * 1000)
for g, n in sorted(members.items(), key=lambda x: x[1]):
    spec = SPEC[n[:-len(sfx)]]
    if only and spec != only:
        continue
    rows = c.execute("select t,feature,type,payload from event where run_id=? and guid=? and t between ? and ? and "
                     "((feature='rotation' and type in ('cast_verified','cast_unverified','cast_refused','cast','dispel_cast')) or feature in ('hazard','out_of_melee') "
                     " or (feature='death') or type in ('died','cast') ) order by t", (run, g, lo, hi)).fetchall()
    print(f"== {n} {spec} (stand {st})")
    last, notes = None, collections.Counter()
    casts = 0
    for t, f, ty, p in rows:
        d = json.loads(p)
        s = (t - st) / 1000
        if f == "rotation" and ty in ("cast_verified", "cast_unverified"):
            sp = d.get("spell")
            gap = (s - last) if last is not None else 0
            if notes and gap >= 1.6:
                print(f"         gap {gap:.1f}s: " + ", ".join(f"{k} x{v}" for k, v in notes.most_common(6)))
            notes.clear()
            last = s
            casts += 1
            print(f"  {s:+6.2f} {N.get(sp, sp)!s:11s} pw={d.get('power_before', '-')!s:5s} d={d.get('cast_distance', -1) or 0:5.1f} {d.get('target', '')[:22]}" + ("" if ty == "cast_verified" else f" [{d.get('why','')[:40]}]"))
        elif ty == "dispel_cast":
            notes["dispel " + str(d.get("target"))] += 1
            print(f"  {s:+6.2f} DISPEL {d.get('spell')} -> {d.get('target')}")
        elif f == "rotation" and ty == "cast":
            w = d.get("what")
            if w == "not_cast":
                notes[f"not_cast {d.get('gate')} {N.get(int(str(d.get('spell', 0) or 0).split()[0]), d.get('spell'))}"] += 1
            elif w not in ("override",):
                notes[w] += 1
        elif ty == "cast_refused":
            notes[f"refused {N.get(int(str(d.get('spell', 0)).split()[0] or 0), d.get('spell'))} {d.get('result', '')[13:]}"] += 1
        else:
            notes[f"{f}.{ty}"] += 1
    print(f"  casts {casts} in {b - a:.0f} s")
