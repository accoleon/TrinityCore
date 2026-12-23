#!/usr/bin/env python3
"""hits.py SPEC RUN SPELL,... [N]: the logged hits of the spells one by one."""
import sys
from abil import refs, mpc
spec, run, ids = sys.argv[1:4]; ids = set(map(int, ids.split(','))); n = int(sys.argv[4]) if len(sys.argv) > 4 else 60
for rid, r, end in refs([run]):
    pl = r.players(); me = [a for a, p in pl.items() if p['spec'] == spec]; shown = 0
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] == 'damage' and e.get('sourceID') in me and e.get('abilityGameID') in ids:
            print(round(r.fs(e['timestamp']), 2), e['abilityGameID'], e['targetID'], e.get('targetInstance'), 'amount', e.get('amount'), 'abs', e.get('absorbed'), 'unmit', e.get('unmitigatedAmount'), 'crit' if e.get('hitType') == 2 else '', 'tick' if e.get('tick') else '', {k: v for k, v in e.items() if k in ('attackPower', 'spellPower', 'buffs', 'overkill', 'mitigated')}); shown += 1
            if shown >= n: break
