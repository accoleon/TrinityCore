"""Retail Ula'tek (3492) raid finder: per-player cast mix, casts/min, active time and buff uptimes for one spec.
usage: spec_mix.py Mage Arcane [n]"""
import sys, json, statistics as st
from pathlib import Path
sys.path.insert(0, "/home/accoleon/wowmidnight/tools/lib")
import wcl as wcllib
w = wcllib.Wcl(Path("/home/accoleon/wowmidnight-runtime/cache/warcraftlogs"))
EID, WD = 3492, 1
cls, spec = sys.argv[1], sys.argv[2]
N = int(sys.argv[3]) if len(sys.argv) > 3 else 12
rows = []
for p in range(1, 4):
    cr = w.query('{ worldData { encounter(id: %d) { characterRankings(difficulty: %d, metric: dps, className: "%s", specName: "%s", page: %d) } } }'
                 % (EID, WD, cls, spec, p))["worldData"]["encounter"]["characterRankings"]
    rows += cr.get("rankings", [])
    if not cr.get("hasMorePages"): break
# take the middle of the ranking (median players, not the top)
rows.sort(key=lambda r: r["amount"])
print("ranked dps percentiles 0/25/50/75/100:", [round(rows[int(q*(len(rows)-1))]["amount"]) for q in (0,.25,.5,.75,1)])
# the lowest-ranked players of the listed pages are the closest to the raid finder median
mid = N // 2
pick = rows[:N]
print(f"{cls}-{spec}: {len(rows)} ranked, sampling {len(pick)} around the median dps {rows[mid]['amount']:.0f}")
agg_cast, agg_dmg, agg_buff, cpm, act, dps = {}, {}, {}, [], [], []
names = {}
for r in pick:
    code, fid, name = r["report"]["code"], r["report"]["fightID"], r["name"]
    base = '{ reportData { report(code: "%s") { %s } } }'
    fights = w.query(base % (code, 'fights(fightIDs: [%d]) { startTime endTime }' % fid))["reportData"]["report"]["fights"][0]
    dur = (fights["endTime"] - fights["startTime"]) / 1000
    def tbl(dt, extra=""):
        return w.query(base % (code, 'table(fightIDs: [%d], dataType: %s, sourceID: %d %s)' % (fid, dt, sid, extra)))["reportData"]["report"]["table"]["data"]
    pl = w.query(base % (code, 'masterData { actors(type: "Player") { id name } }'))["reportData"]["report"]["masterData"]["actors"]
    ids = [a["id"] for a in pl if a["name"] == name]
    if not ids: continue
    sid = ids[0]
    casts = tbl("Casts")
    dmg = tbl("DamageDone")
    buffs = tbl("Buffs")
    tot_c = 0
    for e in casts["entries"]:
        names[e["guid"]] = e["name"]; agg_cast.setdefault(e["guid"], []).append(e["total"] / dur * 60); tot_c += e["total"]
    tot_d = sum(e["total"] for e in dmg["entries"]) or 1
    for e in dmg["entries"]:
        names[e["guid"]] = e["name"]; agg_dmg.setdefault(e["guid"], []).append(100 * e["total"] / tot_d)
    tt = buffs.get("totalTime") or dur * 1000
    for a in buffs.get("auras", []):
        names[a["guid"]] = a["name"]; agg_buff.setdefault(a["guid"], []).append(100 * a["totalUptime"] / tt)
    cpm.append(tot_c / dur * 60); dps.append(r["amount"])
    act.append(100 * dmg.get("activeTime", 0) / (dur * 1000) if dmg.get("activeTime") else 0)
    print(f"  {name:14s} {code}/{fid} dps {r['amount']:.0f} ilvl {r.get('bracketData', '')} dur {dur:.0f}s casts/min {tot_c/dur*60:.1f}")
n = len(cpm)
print(f"\nmedian: dps {st.median(dps):.0f}  casts/min {st.median(cpm):.1f}  active% {st.median(act):.1f}  (n={n})")
def show(title, d, fmt):
    print("\n" + title)
    for g, v in sorted(d.items(), key=lambda kv: -sum(kv[1]) / n):
        m = sum(v) / n
        if m < 0.3: continue
        print(f"  {g:>8} {names.get(g,'?'):30s} {fmt % m}  (in {len(v)}/{n})")
show("damage share % (mean over players)", agg_dmg, "%6.1f")
show("casts per minute (mean over players)", agg_cast, "%6.2f")
show("buff uptime % (mean over players)", agg_buff, "%6.1f")
