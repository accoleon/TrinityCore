#!/usr/bin/env python3
"""Per ability, the multiplier left after attack power and versatility on both sides, normal hits on the boss.
Reference: unmitigatedAmount / (AP 4080 x coef x (1 + versatility%)), versatility from the rogue's nearest earlier cast
event (`versatility` = percent x 100), split by Adrenaline Rush. Ours: DmgTaken `out` / (DmgDone ap x apcoef x pctDone),
i.e. spellmodMul x takenMod x variance; pctDone holds versatility and the school/percent-done auras.
usage: residual.py REF_HOARD REF_CASTS LOG[,LOG] OWNER_PREFIX SOURCE_ID AP SPELL[,SPELL]"""
import bisect, json, re, statistics as st, sys
from collections import defaultdict
hoard, casts, logs, owner, src, ap, spells = sys.argv[1:8]
src, ap = int(src), float(ap)
spells = [int(s) for s in spells.split(",")]
ev = json.load(open(hoard))["events"]
ce = sorted((e["timestamp"], e["versatility"]) for e in json.load(open(casts))
            if e.get("sourceID") == src and "versatility" in e and e.get("versatility"))
ts = [t for t, _ in ce]
def vers_at(t):
    i = bisect.bisect_right(ts, t) - 1
    return ce[max(i, 0)][1] / 10000.0
ours = defaultdict(list); coef = {}; ourpct = defaultdict(list); oursmod = defaultdict(list)
DONE = re.compile(r"DmgDone caster \d+ owner (\S+) spell (\d+) eff \d+ type \d+ .* ap (\d+) apcoef (\S+) flat (\d+) pctDone (\S+) pre \d+ post \d+ spellmodMul (\S+)")
TAK = re.compile(r"DmgTaken victim (\d+) spell (\d+) type \d+ in \d+ takenMod (\S+) out (\d+)")
CR = re.compile(r"CritRoll caster (\S+) spell (\d+) target (\d+) chance \S+ crit (\w+)")
for fn in logs.split(","):
    L = open(fn, errors="replace").read().splitlines()
    for i, l in enumerate(L):
        m = DONE.search(l)
        if not m or not m.group(1).startswith(owner) or int(m.group(2)) not in spells: continue
        t = TAK.search(L[i + 1]) if i + 1 < len(L) else None
        if not t or t.group(1) not in ("241812", "241813") or t.group(2) != m.group(2): continue
        crit = None
        for j in range(i - 1, max(0, i - 10), -1):
            c = CR.search(L[j])
            if c and c.group(2) == m.group(2) and c.group(3) != "0": crit = c.group(4) == "true"; break
        if crit is not False: continue
        sid = int(m.group(2)); base = float(m.group(5))
        if base <= 0: continue
        ours[sid].append(int(t.group(4)) / (base * float(m.group(6))))
        ourpct[sid].append(float(m.group(6))); oursmod[sid].append(float(m.group(7)) * float(t.group(3)))
        coef[sid] = float(m.group(4))
print(f"{'spell':>8} {'ref n':>5} {'ref resid':>9} {'ref AR':>7} {'ref noAR':>8} {'ref vers':>8} | {'our n':>5} {'our resid':>9} {'our pctDone':>11} | ratio")
for sid in spells:
    r, rar, rno, rv = [], [], [], []
    for e in ev:
        if e["sourceID"] != src or e["abilityGameID"] != sid or e["hitType"] != 1 or e["targetID"] != 28: continue
        c = coef.get(sid)
        if not c: continue
        v = vers_at(e["timestamp"]); rv.append(v)
        x = e["unmitigatedAmount"] / (ap * c * (1 + v)); r.append(x)
        (rar if "13750" in e["buffs"].split(".") else rno).append(x)
    o = ours.get(sid, [])
    med = lambda a: round(st.median(a), 3) if a else float("nan")
    print(f"{sid:>8} {len(r):>5} {med(r):>9} {med(rar):>7} {med(rno):>8} {med(rv):>8} | {len(o):>5} {med(o):>9} {med(ourpct.get(sid, [])):>11} | {round(med(o) * (1 + med(rv)) / med(ourpct.get(sid,[1])) / med(r), 3) if r and o else ''}")
