#!/usr/bin/env python3
"""The estimate from spell data at +24 against the reference's logged hits, per ability and victim role. estimate_ratio.py RETAIL.json OURS.json
RETAIL, OURS: ../i1903ee/tools/retail_hits.py and our_hits.py output. Reference rows: Rq8vjW6TXLaMwYPA#1 alone.
raw       what EstimateHitDamage computed from the spell's effects: base points x CreatureSpellDamage of ContentTuning 1279 x keystone factor
logged    unmitigatedAmount, median: before every reduction of the member; holds the party's own 0.952 debuff on the creature
landed    amount + absorbed, median: what the learned store holds for the same hit (blocked and critical hits left out)
kept      the share of a full hit our own bots' `damage.taken` rows kept (`original` over the full hit; for a spell that is after armor,
          Versatility, area avoidance and damage taken auras, before absorbs), median over the +24 hits of our archives.
          'pooled': fewer than 5 such hits, the median of all abilities; 'x armor': a physical spell on the tank without own hits, times
          the share armor leaves of our tank's swings; Bonespiked and Primal Echo are pooled because the archives reduce them by armor
after     raw x kept: the estimate with DamageTakenBy, times what Zul'jarra's barrier leaves of Overwhelming Onslaught (the share its script declares)
p90       after over the 90th percentile of the landed hits, for a row outside 0.75-1.33: the hits that met no defensive of the member"""
import json, sys, statistics as st
from collections import Counter, defaultdict
from pathlib import Path
src = (Path(__file__).resolve().parent.parent / 'i1903ee/tools/retail_base.py').read_text()
g = {'json': json, 'sys': sys, 'st': st, 'defaultdict': defaultdict, 'Counter': Counter}
exec(src[src.index('MODS='):src.index("d=json.load")], g)          # the constants, base points and names of i1903ee
BP, NAME, UNIT, DPS, lvl, aff, ME = (g[k] for k in ('BP', 'NAME', 'UNIT', 'DPS', 'lvl', 'aff', 'ME'))
F = lvl(24)
ret = json.load(open(sys.argv[1])); N = ret['names']
rows = [r for r in ret['rows'] if r[1] == 'Rq8vjW6TXLaMwYPA' and r[0] == 24 and r[16]]
tank = Counter(r[11] for r in rows if r[3] == 1).most_common(1)[0][0]
ref = defaultdict(list); total = Counter()
for r in rows:
    total[r[2], r[3]] += r[6] + r[7]
    if r[4] and r[8] == 1: ref[r[2], r[3], r[9], r[11] == tank].append((r[4], r[6] + r[7]))
# our bots: the member with the most melee rows of a run is its tank; a run's key level is read from its magic hits of flat size
SHARE = {1297793: float(sys.argv[3])}; ARMORED = {1235795, 1297797, 1246847}; NOARMOR = {1235405, 1246957}
ours = defaultdict(list); armor = []; runs = defaultdict(list)
for r in json.load(open(sys.argv[2])): runs[r[0], r[1]].append(r)
used = 0
for R in runs.values():
    melee = Counter(r[13] for r in R if r[5] == 'melee')
    if not melee: continue
    t = melee.most_common(1)[0][0]
    probe = [r[7] / (BP[r[4]][0 if r[5] != 'periodic' else 1] * UNIT * aff(r[2], 24, True, True)) for r in R
             if r[4] in (1296519, 1238439, 1297699) and r[7] and BP[r[4]][0 if r[5] != 'periodic' else 1]]
    if len(probe) < 5 or not .5 < st.median(probe) / F < 1.0: continue      # not a +24 run
    used += 1
    for r in R:
        tick = int(r[5] == 'periodic')
        if r[5] == 'melee' and r[13] == t and r[6] == 'normal' and r[7]: armor.append(r[7] / (r[7] + r[8]))
        if r[4] in BP and r[4] not in NOARMOR and BP[r[4]][tick] and r[7] and r[6] == 'normal':
            x = r[7] / (BP[r[4]][tick] * UNIT * F * aff(r[2], 24, True, True))
            if .3 < x < 1.05: ours[r[4], tick, r[13] == t].append(x)        # a low key's hit is about 0.1 of a +24 one
kept_all = {role: st.median(x for k, v in ours.items() if k[2] == role for x in v) for role in (True, False)}
BOSS = {241812, 244100, 246404, 244759, 0}
trash = [k for k, _ in total.most_common() if k[0] not in BOSS and k[1] in BP][:10]
bosses = sorted({k for k in total if k[0] in BOSS and k[1] in BP and any(q[:2] == k for q in ref)}, key=lambda k: (k[0], k[1]))
print(f'our +24 runs read: {used}; share of a full hit kept, all abilities: tank {kept_all[True]:.2f}, others {kept_all[False]:.2f}; armor leaves {st.median(armor):.2f} of a swing on our tank\n')
print('| creature | ability | victim | hits | raw | logged | raw / logged | landed | raw / landed | kept (our hits) | after / landed | p90 |\n|---|---|---|---|---|---|---|---|---|---|---|---|')
for keys, title in ((bosses, 'bosses'), (trash, 'trash')):
    for ent, sp in keys:
        for tick in (0, 1):
            for role in (True, False):
                v = ref.get((ent, sp, tick, role))
                if not v or not BP[sp][tick]: continue
                raw = BP[sp][tick] * UNIT * F * aff(246404 if sp == 1242887 else ent, 24)
                u, l = st.median(x[0] for x in v), st.median(x[1] for x in v)
                o = ours.get((sp, tick, role), [])
                kept = st.median(o) if len(o) >= 5 else kept_all[role]; how = str(len(o)) if len(o) >= 5 else 'pooled'
                if len(o) < 5 and role and sp in ARMORED: kept *= st.median(armor); how = 'pooled x armor'
                after = raw * kept * SHARE.get(sp, 1); q = sorted(x[1] for x in v)[int(.9 * (len(v) - 1))]
                p90 = f'{after/q:.2f}' if not .75 <= after / l <= 1.33 else ''
                print(f"| {N.get(str(ent), 'Echo of Nalorakk') if ent else 'Echo of Nalorakk'} {ent} | {NAME[sp]} {sp} {'tick' if tick else 'hit'} | {'tank' if role else 'others'} | {len(v)} | {raw/1e3:.0f}k | {u/1e3:.0f}k | {raw/u:.2f} | {l/1e3:.0f}k | {raw/l:.2f} | {kept:.2f} ({how}) | {after/l:.2f} | {p90} |")
