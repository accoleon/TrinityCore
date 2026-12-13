#!/usr/bin/env python3
"""Enhancement damage per ability, k/s: ours (telemetry encounter --json 'spells' rows of the named player, over the pull's
duration) beside the retail player (archived Warcraft Logs DamageDone events of the player and its pets, amount + absorbed,
over the reference kill's 156.1 s). args: telemetry-json player [retail-damage-json]"""
import json, sys, collections
tj, player = json.load(open(sys.argv[1])), sys.argv[2]
rpath = sys.argv[3] if len(sys.argv) > 3 else '/home/accoleon/wowmidnight/stacks/evidence-archive-2026-12-13/docs/evidence/i1763-enh6/retail-enh-damage-resources.json'
dur = tj['encounter'].get('duration_s') or tj['encounter'].get('duration')
ours = collections.Counter(); names = {}
for s in tj['spells']:
    if s.get('player') == player and s.get('kind') == 'damage':
        ours[s['spell']] += s['amount']; names[s['spell']] = s.get('name', '')
ret = collections.Counter()
for e in json.load(open(rpath)):
    if e['type'] == 'damage':
        ret[e['abilityGameID']] += e.get('amount', 0) + e.get('absorbed', 0)
print(f"ours {player}: {sum(ours.values())/dur/1000:.1f} k/s over {dur:.1f} s; retail {sum(ret.values())/156.1/1000:.1f} k/s over 156.1 s")
print(f"{'spell':>8} {'name':28} {'ours k/s':>9} {'retail k/s':>10} {'ratio':>6}")
for sp in sorted(set(ours) | set(ret), key=lambda s: -(ret[s] / 156.1)):
    o, r = ours[sp] / dur / 1000, ret[sp] / 156.1 / 1000
    if max(o, r) < 1.5:
        continue
    print(f"{sp:>8} {names.get(sp, '')[:28]:28} {o:9.1f} {r:10.1f} {o / r if r else float('inf'):6.2f}")
