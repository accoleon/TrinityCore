"""Retail raid finder: per-player damage share by spell, damage share by target, casts/min, active time for one spec on one
encounter, over the lowest-ranked players of the listed ranking pages (the closest to the raid finder median) and the top ones.
usage: python3 -I spec_mix.py <encounter id> <class> <spec> [n] [top|low]"""
import sys, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
WD = 1
EID, cls, spec = int(sys.argv[1]), sys.argv[2], sys.argv[3]
N = int(sys.argv[4]) if len(sys.argv) > 4 else 10
WHICH = sys.argv[5] if len(sys.argv) > 5 else "low"
rows = []
for p in range(1, 4):
    cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: %d, metric: dps, className: "%s", specName: "%s", page: %d) } } }'
                 % (EID, WD, cls, spec, p))["worldData"]["encounter"]["characterRankings"]
    rows += cr.get("rankings", [])
    if not cr.get("hasMorePages"): break
rows.sort(key=lambda r: r["amount"])
print("ranked dps percentiles 0/25/50/75/100:", [round(rows[int(q*(len(rows)-1))]["amount"]) for q in (0,.25,.5,.75,1)])
pick = rows[:N] if WHICH == "low" else rows[-N:]
print(f"{cls}-{spec} encounter {EID}: {len(rows)} ranked, sampling the {WHICH} {len(pick)}")
agg_cast, agg_dmg, agg_tgt, cpm, act, dps, durs = {}, {}, {}, [], [], [], []
names = {}
for r in pick:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    base = '{ reportData { report(code: "%s") { %s } } }'
    fights = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    dur = (fights["endTime"] - fights["startTime"]) / 1000
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } }'))["reportData"]["report"]["masterData"]["actors"]
    ids = [a["id"] for a in pl if a["name"] == name]
    if not ids: continue
    sid = ids[0]
    def tbl(dt, extra=""):
        return w.query(base % (code, 'table(fightIDs: [%d], dataType: %s, sourceID: %d %s)' % (fid, dt, sid, extra)))["reportData"]["report"]["table"]["data"]
    casts, dmg, tgt = tbl("Casts"), tbl("DamageDone"), tbl("DamageDone", ", viewBy: Target")
    tot_c = 0
    for e in casts["entries"]:
        names[e["guid"]] = e["name"]; agg_cast.setdefault(e["guid"], []).append(e["total"] / dur * 60); tot_c += e["total"]
    tot_d = sum(e["total"] for e in dmg["entries"]) or 1
    for e in dmg["entries"]:
        names[e["guid"]] = e["name"]; agg_dmg.setdefault(e["guid"], []).append(100 * e["total"] / tot_d)
    tot_t = sum(e["total"] for e in tgt["entries"]) or 1
    for e in tgt["entries"]:
        agg_tgt.setdefault(e["name"], []).append(100 * e["total"] / tot_t)
    cpm.append(tot_c / dur * 60); dps.append(r["amount"]); durs.append(dur)
    act.append(100 * dmg.get("activeTime", 0) / (dur * 1000) if dmg.get("activeTime") else 0)
    print(f"  {name:14s} {code}/{fid} dps {r['amount']:.0f} dur {dur:.0f}s casts/min {tot_c/dur*60:.1f} active {act[-1]:.0f}%")
n = len(cpm)
print(f"\nmedian: dps {st.median(dps):.0f}  casts/min {st.median(cpm):.1f}  active% {st.median(act):.1f}  fight {st.median(durs):.0f}s  (n={n})")
def show(title, d, fmt):
    print("\n" + title)
    for g, v in sorted(d.items(), key=lambda kv: -sum(kv[1]) / n):
        m = sum(v) / n
        if m < 0.5: continue
        print(f"  {g!s:>8} {names.get(g, g)!s:30s} {fmt % m}  (in {len(v)}/{n})")
show("damage share % by spell (mean over players)", agg_dmg, "%6.1f")
show("damage share % by target (mean over players)", agg_tgt, "%6.1f")
show("casts per minute (mean over players)", agg_cast, "%6.2f")
