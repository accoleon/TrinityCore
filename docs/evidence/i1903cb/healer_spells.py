#!/usr/bin/env python3
"""The Restoration Shaman's healing by spell over WINDOW_S seconds from its party's first stand (the tank's
`pull chain` row with result `stand`), pooled over the parties, beside the party's damage taken (before absorbs) in the
same window, the Condensation 1300642 absorbs and the mana the healer spent (cast rows' power_before, first and last).

Usage: healer_spells.py DB RUN WINDOW_S SUFFIX [SUFFIX ...]
Reference (Rq8vjW6TXLaMwYPA#1, 32 s from the first stand, no absorbs): 301k/s; Chain Heal 2.18M, Healing Wave 2.03M,
Healing Rain 1.31M, Ancestral Awakening 0.80M, Condensation 0.54M, Nature's Guardian 0.42M.
"""
import collections, json, sqlite3, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
run, win = int(sys.argv[2]), float(sys.argv[3])
names = {g: n for g, n in db.execute("SELECT guid, name FROM bot")}
inv = {n: g for g, n in names.items()}
NAME = {77472: "Healing Wave", 1064: "Chain Heal", 61295: "Riptide", 73921: "Healing Rain", 382311: "Ancestral Awakening",
        31616: "Nature's Guardian", 52042: "Healing Stream Totem", 382024: "Earthliving", 73685: "Unleash Life",
        458357: "Totemic Rebound", 1267745: "Stormstream", 379: "Earth Shield", 8004: "Healing Surge"}
def member(base, suf):
    for cut in (len(base), 12 - len(suf)):
        g = inv.get((base[:cut] + suf)[:12])
        if g:
            return g
heal = collections.Counter(); over = collections.Counter(); n = collections.Counter()
taken = absorbed_cond = 0; parties = 0; mana_spent = []; casts = collections.Counter()
for suf in sys.argv[4:]:
    tank, healer = member("Viadok", suf), member("Kukokarn", suf)
    if not tank or not healer:
        continue
    party = [g for g in (member(b, suf) for b in ("Viadok", "Kukokarn", "Tuflashor", "Tretrarreis", "Saedragliax")) if g]
    st = db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1", (run, tank)).fetchone()
    if not st:
        continue
    parties += 1
    t0, t1 = st[0], st[0] + int(win * 1000)
    mana = []
    for f, ty, p in db.execute("SELECT feature, type, payload FROM event WHERE run_id=? AND guid=? AND t BETWEEN ? AND ? ORDER BY t", (run, healer, t0, t1)):
        d = json.loads(p) if p and p.startswith("{") else {}
        if f == "heal" and ty == "done":
            s = d.get("spell"); heal[s] += d.get("effective") or 0; over[s] += d.get("overheal") or 0; n[s] += 1
        elif f == "rotation" and ty in ("cast_verified", "cast_unverified"):
            casts[d.get("spell")] += 1
            if d.get("power_before") is not None:
                mana.append(d["power_before"])
    if len(mana) >= 2:
        mana_spent.append(mana[0] - mana[-1])
    q = ",".join("?" * len(party))
    for (p,) in db.execute(f"SELECT payload FROM event WHERE run_id=? AND guid IN ({q}) AND t BETWEEN ? AND ? AND feature='damage' AND type='taken'", (run, *party, t0, t1)):
        d = json.loads(p)
        taken += d.get("original") or d.get("amount") or 0
        if d.get("spell") == 1300642 or "Condensation" in p:
            absorbed_cond += d.get("absorbed") or 0
sec = parties * win
total = sum(heal.values())
print(f"parties {parties} | window {win:.0f} s | healer effective {total / max(1, sec) / 1000:.0f}k/s | party damage taken (before absorbs) {taken / max(1, sec) / 1000:.0f}k/s"
      f" | mana spent per party {sum(mana_spent) / max(1, len(mana_spent)):.0f}")
print("spell | effective per party (M) | overheal % | heals per party | casts per party")
for s, v in heal.most_common(14):
    print(f"{s} {NAME.get(s, '')} | {v / max(1, parties) / 1e6:.2f} | {100 * over[s] / max(1, v + over[s]):.0f} | {n[s] / max(1, parties):.1f} | {casts.get(s, 0) / max(1, parties):.1f}")
