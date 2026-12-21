#!/usr/bin/env python3
"""The +24 reference Brewmaster (Rq8vjW6TXLaMwYPA#1, actor 1) through a gather window, from the Warcraft Logs cache:
per-second cast timeline with targets, tag efficiency (each creature's first contact with the party against the tank's
first damage on it, creatures newly tagged per tag cast), swings on the tank moving / standing, the tank's and the pack's
speed and the tank's lead, the tank's damage taken / self heals / absorbs / healer heals per second, and every enemy hit
on a non-tank player (peel-off) with the healer's heals on the tank in the 3 s before it.

Usage: ref_tank.py LO HI GATHER_BEGIN STAND OUT.json   (fight seconds)"""
import bisect, json, math, os, sys
from collections import Counter, defaultdict
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "i1903-survival24"))
sys.path.insert(0, os.path.join(HERE, "..", "i1903-gather24"))
import wcl, refpos

LO, HI, BEG, ST = map(float, sys.argv[1:5])
OUT = sys.argv[5]
TANK, HEALER = 1, 3
P = refpos.load()
A, AB = wcl.master()
owner = {a["id"]: a["petOwner"] for a in A.values() if a.get("petOwner") in wcl.PLAYERS}
FR = set(wcl.PLAYERS) | set(owner)
nm = lambda i: wcl.PLAYERS.get(i) or A.get(i, {}).get("name", str(i))
ab = lambda s: "Melee" if s == 1 else AB.get(s, str(s))
W = (wcl.FIGHT_START + int(LO * 1000), wcl.FIGHT_START + int(HI * 1000))
fs = wcl.fight_s
AVOID = {0: "miss", 7: "dodge", 8: "parry", 10: "immune"}


def pos(key, t, tol=1.5):
    v = P.get(key)
    if not v:
        return None
    i = bisect.bisect_left(v, [t])
    best = None
    for j in (i - 1, i):
        if 0 <= j < len(v) and abs(v[j][0] - t) <= tol and (best is None or abs(v[j][0] - t) < abs(best[0] - t)):
            best = v[j]
    return best


def speed(key, t):
    a, b = pos(key, t - 0.5, 1.0), pos(key, t + 0.5, 1.0)
    if not a or not b or b[0] - a[0] < 0.3:
        return None
    return math.hypot(b[1] - a[1], b[2] - a[2]) / (b[0] - a[0])


casts, cov1 = wcl.events("Casts", "Friendlies", W)
dd, cov2 = wcl.events("DamageDone", "Friendlies", W)
dt, cov3 = wcl.events("DamageTaken", "Friendlies", W)
heal, cov4 = wcl.events("Healing", "Friendlies", W)
pre, _ = wcl.events("DamageDone", "Friendlies", (wcl.FIGHT_START, W[0]))
deaths, _ = wcl.events("Deaths", "Enemies", (wcl.FIGHT_START, W[1]))
dead = {f'{e["targetID"]}.{e.get("targetInstance", 0)}': fs(e["timestamp"]) for e in deaths}
seen_before = {f'{e["targetID"]}.{e.get("targetInstance", 0)}' for e in pre if e["type"] == "damage"}
R = {"window": [LO, HI, BEG, ST], "coverage": [cov1, cov2, cov3, cov4]}
ukey = lambda e, side: f'{e[side + "ID"]}.{e.get(side + "Instance", 0)}'

# 1. cast timeline
tl = []
for e in casts:
    if e.get("sourceID") != TANK or e["type"] != "cast":
        continue
    tgt = e.get("targetID", -1)
    tl.append([round(fs(e["timestamp"]), 2), e["abilityGameID"], ab(e["abilityGameID"]),
               nm(tgt) + (f'#{e.get("targetInstance", 0)}' if tgt not in FR and tgt != -1 else "") if tgt != -1 else "-"])
R["casts"] = tl
# 2. tags: first contact = first damage between the creature and any party member; tag = first tank damage on it
contact, tag, tagspell = {}, {}, {}
for e in dd:
    if e["type"] != "damage" or e.get("targetID") in FR:
        continue
    k = ukey(e, "target")
    if k in seen_before:
        continue
    t = fs(e["timestamp"])
    contact.setdefault(k, t)
    if e.get("sourceID") == TANK:
        if k not in tag:
            tag[k], tagspell[k] = t, e["abilityGameID"]
for e in dt:
    if e["type"] != "damage" or e.get("sourceID") in FR:
        continue
    k = ukey(e, "source")
    if k in seen_before:
        continue
    contact[k] = min(contact.get(k, 1e9), fs(e["timestamp"]))
# the taunt (Provoke) tags without damage: a Provoke cast on a creature counts as the tag
for t, s, n, tg in tl:
    pass
for e in casts:
    if e.get("sourceID") == TANK and e["type"] == "cast" and e["abilityGameID"] == 115546 and e.get("targetID") not in FR:
        k = ukey(e, "target")
        t = fs(e["timestamp"])
        if k not in seen_before and (k not in tag or t < tag[k]):
            tag[k], tagspell[k] = t, 115546
            contact[k] = min(contact.get(k, 1e9), t)
R["creatures"] = {k: {"name": nm(int(k.split(".")[0])), "contact": contact.get(k), "tag": tag.get(k),
                      "tag_spell": ab(tagspell[k]) if k in tagspell else None, "died": dead.get(k)}
                  for k in contact if BEG - 2 <= contact[k] <= ST + 2}
# 3. swings on the tank, moving / standing; tank and pack speed; lead
sw = []
for e in dt:
    if e.get("targetID") == TANK and e["type"] == "damage" and e["abilityGameID"] == 1:
        t = fs(e["timestamp"])
        sp = speed(f"{TANK}.0", t)
        sw.append([round(t, 2), nm(e["sourceID"]), AVOID.get(e.get("hitType"), "hit"), sp])
R["swings"] = sw
sec = []
for s in range(int(LO), int(HI)):
    t = s + 0.5
    tp = pos(f"{TANK}.0", t)
    pk = [k for k, c in R["creatures"].items() if c["contact"] is not None and c["contact"] <= t and (c["died"] or 1e9) > t]
    ds, sps = [], []
    for k in pk:
        cp = pos(k, t)
        if cp and tp:
            ds.append(math.hypot(cp[1] - tp[1], cp[2] - tp[2]))
        v = speed(k, t)
        if v is not None:
            sps.append(v)
    sec.append({"t": s, "tank_speed": speed(f"{TANK}.0", t), "pack_n": len(pk), "pack_pos_n": len(ds),
                "pack_speed_med": sorted(sps)[len(sps) // 2] if sps else None,
                "nearest_yd": min(ds) if ds else None, "median_yd": sorted(ds)[len(ds) // 2] if ds else None,
                "within5": sum(1 for d in ds if d <= 5)})
R["seconds"] = sec
# 4. sustain per second
taken, selfheal, healerheal, absorbs, otherheal = (defaultdict(float) for _ in range(5))
by_src_spell = Counter()
for e in dt:
    if e.get("targetID") == TANK and e["type"] == "damage":
        t = int(fs(e["timestamp"]))
        taken[t] += e.get("amount", 0)
        by_src_spell[("Stagger" if e["sourceID"] == TANK else nm(e["sourceID"]), ab(e["abilityGameID"]))] += e.get("amount", 0)
for e in heal:
    if e.get("targetID") != TANK:
        continue
    t = int(fs(e["timestamp"]))
    if e["type"] == "absorbed":
        absorbs[(t, ab(e["abilityGameID"]))] += e["amount"]
    elif e["type"] == "heal":
        src = e["sourceID"]
        own = src if src in wcl.PLAYERS else owner.get(src)
        k = (t, ab(e["abilityGameID"]))
        (selfheal if own == TANK else healerheal if own == HEALER else otherheal)[k] += e.get("amount", 0)
R["taken"] = dict(taken)
R["taken_rows"] = [[round(fs(e["timestamp"]), 2), "Stagger" if e["sourceID"] == TANK else nm(e["sourceID"]), ab(e["abilityGameID"]),
                    e.get("amount", 0), e.get("absorbed", 0), AVOID.get(e.get("hitType"), "hit")]
                   for e in dt if e.get("targetID") == TANK and e["type"] == "damage"]
R["tank_hp"] = [[r[0], round(100 * r[4] / r[5], 1)] for r in P.get(f"{TANK}.0", []) if LO <= r[0] <= HI and r[5]]
R["taken_by_source"] = [[a, b, v] for (a, b), v in by_src_spell.most_common()]
for nmx, d in (("selfheal", selfheal), ("healerheal", healerheal), ("otherheal", otherheal), ("absorbs", absorbs)):
    R[nmx] = [[t, s, v] for (t, s), v in sorted(d.items())]
# 5. peel-off: enemy hits on a non-tank player
peel = []
hh = [(fs(e["timestamp"]), e.get("amount", 0)) for e in heal if e["type"] == "heal" and e.get("targetID") == TANK
      and (e["sourceID"] == HEALER or owner.get(e["sourceID"]) == HEALER)]
for e in dt:
    if e["type"] != "damage" or e.get("targetID") in (TANK,) or e.get("targetID") not in wcl.PLAYERS or e.get("sourceID") in FR:
        continue
    t = fs(e["timestamp"])
    if not (BEG - 1 <= t <= ST + 2):
        continue
    before = sum(a for ht, a in hh if t - 3 <= ht <= t)
    peel.append([round(t, 2), nm(e["targetID"]), nm(e["sourceID"]) + f'#{e.get("sourceInstance", 0)}', ab(e["abilityGameID"]),
                 e.get("amount", 0), AVOID.get(e.get("hitType"), "hit"), before])
R["peel"] = peel
json.dump(R, open(OUT, "w"), indent=0)
print("coverage", R["coverage"], "casts", len(tl), "creatures", len(R["creatures"]), "swings", len(sw), "peel", len(peel))
