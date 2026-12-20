#!/usr/bin/env python3
"""Per-hit damage of the gap-1 abilities, reference against ours. Reference: i1903bb's windows file (spirit1, pull10) and
i1903v's The Hoardmonger window; per ability the hits, critical share, median unmitigated amount (Warcraft Logs'
unmitigatedAmount: before armor and before the critical multiplier) and median amount. Ours: mean amount per target entry
from a telemetry database (damage.done rows), so a creature-specific term would show as one entry apart from the others.
usage: perhit.py REF_WINDOWS_JSON REF_HOARD_JSON OURS_DB [OURS_DB ...]"""
import json, sqlite3, statistics as st, sys
SPELLS = {2098: "Dispatch", 315341: "Between the Eyes", 22568: "Ferocious Bite", 441591: "Ravage", 100780: "Tiger Palm",
          12294: "Mortal Strike", 445579: "Slayer's Strike", 57842: "Killing Spree", 193315: "Sinister Strike", 22482: "Blade Flurry"}
win = json.load(open(sys.argv[1]))["windows"]
hoard = [e for e in json.load(open(sys.argv[2]))["events"] if e.get("type") == "damage"]
def ref(label, ev, sp):
    r = [e for e in ev if e["abilityGameID"] == sp and "unmitigatedAmount" in e and not e.get("tick")]
    if not r:
        return f"   {label:8s} -"
    crit = sum(e["hitType"] == 2 for e in r) / len(r)
    return (f"   {label:8s} n {len(r):4d} crit {crit:.2f} unmitigated {int(st.median(e['unmitigatedAmount'] for e in r)):7d}"
            f" amount {int(st.median(e['amount'] for e in r)):7d}")
for sp, name in SPELLS.items():
    print(f"== {sp} {name}")
    print(ref("hoard", hoard, sp))
    for w in ("spirit1", "pull10"):
        print(ref(w, win[w]["DamageDone"], sp))
    for db in sys.argv[3:]:
        con = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
        rows = con.execute("select json_extract(payload,'$.target_entry'), count(*), avg(json_extract(payload,'$.amount')) from event "
                           "where feature='damage' and type='done' and json_extract(payload,'$.spell')=? group by 1 order by 2 desc limit 5",
                           (sp,)).fetchall()
        print(f"   ours {db.split('/')[-1][:24]:24s} " + ", ".join(f"{e}:{int(a)} (n {n})" for e, n, a in rows))
