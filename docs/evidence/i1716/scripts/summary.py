#!/usr/bin/env python3
"""Dummy before/after per spec against the Warcraft Logs Nek'zali raid finder median (wclraid.py's raid sample) and the
Twin Fangs reference of the encounter report (i1712 pull 16), each also scaled to the dummy by the pooled dummy/raid factor
of the unchanged specs. Usage: summary.py BEFORE.txt BEFORE2.txt AFTER.txt WCLRAID.txt"""
import re, statistics, sys
def dps(path):
    return {m.group(1)[:-2]: float(m.group(2)) for m in re.finditer(r'^(\S+) \(guid \d+\): (\d+) dps', open(path).read(), re.M)}
b1, b2, af = dps(sys.argv[1]), dps(sys.argv[2]), dps(sys.argv[3])
ref = {m.group(1): float(m.group(3)) for m in re.finditer(r'^(\S+): n (\d+), median dps (\d+)', open(sys.argv[4]).read(), re.M)}
spec = {'Wghunt': 'Hunter-Survival', 'Morgren': 'DeathKnight-Unholy', 'Kevyn': 'Hunter-BeastMastery', 'Gregory': 'Hunter-Marksmanship',
        'Wgwarr': 'Warrior-Arms', 'Wgdruid': 'Druid-Balance', 'Anders': 'Monk-Windwalker', 'Hrwarr': 'Warrior-Fury', 'Gunnar': 'Paladin-Retribution'}
# Twin Fangs raid finder spec medians of the encounter report (docs/evidence/i1712/pull-3421-e16.txt, ref_dps)
tf = {'Hunter-Survival': 169169, 'DeathKnight-Unholy': 151487, 'Hunter-BeastMastery': 176475, 'Hunter-Marksmanship': 183489,
      'Warrior-Arms': 284092, 'Druid-Balance': 122189, 'Monk-Windwalker': 227765, 'Warrior-Fury': 92984, 'Paladin-Retribution': 170275}
fixed = {'Wghunt', 'Kevyn'}
before = {k: (b1[k] if k == 'Wghunt' else b2[k]) for k in spec}
print("before: Survival from the first window (binary before the Survival scripts), the others from the second (Survival scripts")
print("only); after: Survival and Beast Mastery scripts. Every bot sat on the same Raider's Training Dummy, 180 s from its first hit.")
print("The first window ran low for every bot (Fury 108 k vs 152-159 k later), so the Survival before is also shown against its peers.\n")
print(f"{'spec':<22}{'before':>9}{'after':>9}{'change':>8}{'Nekzali_med':>12}{'after/med':>10}{'TwinFangs_ref':>14}{'after/ref':>10}")
for k, s in spec.items():
    print(f"{s:<22}{before[k]:>9.0f}{af[k]:>9.0f}{af[k] / before[k]:>8.2f}{ref.get(s, 0):>12.0f}{af[k] / ref[s]:>10.2f}{tf[s]:>14.0f}{af[k] / tf[s]:>10.2f}")
peers = [k for k in spec if k not in fixed]
ratio1 = statistics.median([b2[k] / b1[k] for k in peers])
print(f"\nSurvival against the unchanged specs: the first window is {1 / ratio1:.2f} of the second for the unchanged specs (median); "
      f"Survival before scaled to the second window {b1['Wghunt'] * ratio1:.0f}, after {af['Wghunt']:.0f} ({af['Wghunt'] / (b1['Wghunt'] * ratio1):.2f}).")
