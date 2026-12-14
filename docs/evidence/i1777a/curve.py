"""Projected vs measured raid damage taken and health per pull.

python3 curve.py <bots-events.sqlite> <encounter id>...

Measured: Combat.damage.taken rows of the encounter's players inside its window: health removed plus absorbed per
1 s, the highest 5 s mean (the peak raid damage a second), and the players' health after each hit: the lowest mean of
their last-known health share and the lowest member share (alive). Projected: the Group.controller.target_projection
rows of the encounter's party: the first row's boss-through and split curves, and the lowest and highest projection
over the pull. Projection fields: boss_peak_dps / split_peak_dps (raid damage a second, 5 s window), boss_lowest_*.
"""
import json
import sqlite3
import sys
from collections import defaultdict

db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
print(f'{"pull":>4} {"inst":>4} {"strategy":>12} {"changes":>7} {"proj_peak_k":>11} {"meas_peak_k":>11} '
      f'{"proj_low_mean":>13} {"meas_low_mean":>13} {"proj_low_member":>15} {"meas_low_member":>15} {"cap_peak_k":>10} '
      f'{"verdicts":>20}')
for enc in map(int, sys.argv[2:]):
    row = db.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
    if not row:
        print(f'{enc}: no encounter row')
        continue
    start, end = row
    players = {g for (g,) in db.execute('select guid from encounter_player where encounter=?', (enc,))}
    if not players:
        continue
    marks = ','.join('?' * len(players))
    bins = defaultdict(float)
    hp = {}
    low_mean, low_member = 100.0, 100.0
    for t, guid, payload in db.execute(
            f"select t, guid, payload from event where subsystem='Combat' and feature='damage' and type='taken' "
            f"and t between ? and ? and guid in ({marks}) order by t", (start, end, *players)):
        d = json.loads(payload)
        bins[(t - start) // 1000] += d.get('health_removed', 0) + d.get('absorbed', 0)
        if d.get('max_hp'):
            share = 100.0 * d['hp'] / d['max_hp']
            if d.get('killed'):
                hp.pop(guid, None)
                continue
            hp[guid] = share
            low_member = min(low_member, share)
            if len(hp) >= len(players) * 0.8:
                low_mean = min(low_mean, sum(hp.values()) / len(hp))
    secs = int((end - start) // 1000) + 1
    series = [bins.get(i, 0.0) for i in range(secs)]
    peak = max((sum(series[i:i + 5]) / 5 for i in range(max(1, secs - 4))), default=0.0)
    proj = [json.loads(p) for (p,) in db.execute(
        f"select payload from event where subsystem='Group' and type='target_projection' and t between ? and ? "
        f"and guid in ({marks}) order by t", (start - 1000, end, *players))]
    changes = db.execute(
        f"select count(*) from event where subsystem='Group' and type='target_strategy' and t between ? and ? "
        f"and guid in ({marks}) and payload like '%\"changed\":true%'", (start - 1000, end, *players)).fetchone()[0]
    if not proj:
        print(f'{enc:>4}  no projection rows; measured peak {peak / 1e3:.0f}k low mean {low_mean:.1f} low member {low_member:.1f}')
        continue
    side = 'boss_' if proj[-1]['strategy'] == 'boss_through' else 'split_'
    proj_peak = max(p[side + 'peak_dps'] for p in proj)
    proj_low = min(p[side + 'lowest_health_pct'] for p in proj)
    proj_low_member = min(p[side + 'lowest_member_pct'] for p in proj)
    cap = max(p[side + 'capacity_at_peak'] for p in proj)
    verdicts = defaultdict(int)
    for p in proj:
        verdicts[p['why']] += 1
    inst = db.execute('select instance_id from encounter where id=?', (enc,)).fetchone()[0]
    print(f'{enc:>4} {inst:>4} {proj[-1]["strategy"]:>12} {changes:>7} {proj_peak / 1e3:>11.0f} {peak / 1e3:>11.0f} '
          f'{proj_low:>13.1f} {low_mean:>13.1f} {proj_low_member:>15.1f} {low_member:>15.1f} {cap / 1e3:>10.0f} '
          f'{" ".join(f"{k}:{v}" for k, v in sorted(verdicts.items())):>20}')
