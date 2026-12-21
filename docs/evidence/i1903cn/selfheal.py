#!/usr/bin/env python3
"""The healer's heals on itself by spell from the first stand to its death or WINDOW_S (effective, k/s of its alive time),
pooled over the parties (sum over sum of alive seconds) beside the reference (ref-heals-32.txt), and its Ancestral
Awakening 382311 heals: count, on itself, share of Healing Wave 77472 / Riptide 61295 direct heals that proc it.
Usage: selfheal.py DB RUN WINDOW_S SUFFIX..."""
import collections, sqlite3, sys
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True); run = int(sys.argv[2]); win = float(sys.argv[3]) * 1000
inv = {n: g for g, n in db.execute("SELECT guid, name FROM bot")}
NAMES = {77472: "Healing Wave", 1064: "Chain Heal", 382311: "Ancestral Awakening", 61295: "Riptide", 1267745: "Stormstream Totem",
         73921: "Healing Rain", 52042: "Healing Stream Totem", 31616: "Nature's Guardian", 114942: "Healing Tide", 379: "Earth Shield",
         73685: "Unleash Life", 382024: "Earthliving Weapon", 143924: "Leech", 462425: "Tidewaters", 458357: "Chain Heal (Ancestral Reach)"}
REF = {"Healing Wave": 59, "Chain Heal": 34, "Ancestral Awakening": 23, "Riptide": 18, "Stormstream Totem": 16, "Healing Rain": 15,
       "Healing Stream Totem": 14, "Nature's Guardian": 13, "Healing Tide": 7, "Earth Shield": 6, "Unleash Life": 5}
tot, alive = collections.Counter(), 0.0
aa_n = aa_self = src_n = 0
for suf in sys.argv[4:]:
    hn = "Kukokarn"[:12 - len(suf)] + suf
    h = inv.get(hn); tank = inv.get("Viadok"[:12 - len(suf)] + suf)
    st = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand'", (run, tank)).fetchone()[0]
    if not st:
        continue
    td = db.execute("SELECT min(t) FROM event WHERE run_id=? AND guid=? AND feature='death' AND type='died' AND t>=?", (run, h, st)).fetchone()[0]
    end = min(td or st + win, st + win); alive += (end - st) / 1000
    for sp, tg, eff, per in db.execute("SELECT json_extract(payload,'$.spell'), json_extract(payload,'$.target'), json_extract(payload,'$.effective'), json_extract(payload,'$.periodic') FROM event WHERE run_id=? AND guid=? AND feature='heal' AND type='done' AND t>=? AND t<=?", (run, h, st, end)):
        if tg == hn:
            tot[NAMES.get(sp, str(sp))] += eff or 0
        if sp == 382311:
            aa_n += 1; aa_self += tg == hn
        if sp in (77472, 61295) and not per:
            src_n += 1
print(f"{alive:.0f} healer-alive s; self heal {sum(tot.values()) / alive / 1000:.0f}k/s (reference 226k/s)")
for k, v in tot.most_common(12):
    print(f"  {k}: {v / alive / 1000:.1f}k/s (reference {REF.get(k, '-')})")
print(f"Ancestral Awakening: {aa_n} heals ({aa_n * 60 / alive:.1f}/min alive), on itself {aa_self}; per Healing Wave/Riptide direct heal {aa_n / max(1, src_n):.2f} (reference 4 heals in 32 s, 4 on itself, 0.08 per heal event incl. Riptide ticks)")
