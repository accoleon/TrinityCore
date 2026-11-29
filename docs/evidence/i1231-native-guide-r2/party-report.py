#!/usr/bin/env python3
"""Item 1231 run 2: per-party boss kills, wipes per boss, finish, Zygor step check, from a bot event log.
    party-report.py <bots-events.sqlite> --since-ms T --max-instance N"""
import sqlite3, json, sys, collections
db = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
since = int(sys.argv[sys.argv.index('--since-ms') + 1]); maxi = int(sys.argv[sys.argv.index('--max-instance') + 1])
P = lambda s: json.loads(s)
runs = {}
for t, p in db.execute("select t,payload from event where subsystem='Group' and feature='run' and type='enter' and t>=? order by t", (since,)):
    d = P(p)
    if d.get('map') == 2825 and d['instance_id'] <= maxi:
        runs.setdefault(d['instance_id'], {'enter': t, 'group': d['group']})
for i, r in sorted(runs.items()):
    seen = set()
    ev = {k: [] for k in ('hm', 'sw', 'nal_open', 'wipe', 'end', 'stood', 'zy')}
    for t, sub, feat, typ, p in db.execute("select t,subsystem,feature,type,payload from event where t>=? and payload like ? order by t", (since, f'%"instance_id":{i},%')):
        d = P(p)
        if typ == 'kill' and d.get('entry') == 241812 and not ev['hm']: ev['hm'].append(t)
        if typ == 'kill' and d.get('entry') == 244100 and not ev['sw']: ev['sw'].append(t)
        if sub == 'Guide' and feat == 'step' and typ == 'open' and d.get('npc_id') == 246404 and not ev['nal_open']: ev['nal_open'].append(t)
        if sub == 'Group' and feat == 'wipe' and typ == 'wipe' and d.get('wipe_n') not in seen: seen.add(d.get('wipe_n')); ev['wipe'].append(t)
        if sub == 'Group' and feat == 'run' and typ == 'end': ev['end'].append((t, d.get('ended_by'), d.get('done'), d.get('total'), d.get('wipes'), d.get('deaths')))
        if 'stood_down' in p or 'stand_down' in p or typ == 'give_up' and feat == 'wipe': ev['stood'].append((t, typ))
        if sub == 'Guide' and 'step_id' in d and d['step_id'] < 1000000000 and d.get('guide', '').endswith('Nalorakk'): ev['zy'].append(d['step_id'])
    s = r['enter']; m = lambda t: round((t - s) / 60000, 1)
    hm = ev['hm'][0] if ev['hm'] else None; sw = ev['sw'][0] if ev['sw'] else None; no = ev['nal_open'][0] if ev['nal_open'] else None
    w = collections.Counter()
    for t in ev['wipe']:
        w['Hoardmonger' if hm is None or t < hm else 'Sentinel' if sw is None or t < sw else 'Nalorakk'] += 1
    e = ev['end'][0] if ev['end'] else None
    print(f"i{i} {r['group'][-3:]} enter+0 | Hoardmonger {m(hm) if hm else '-'} min | Sentinel {m(sw) if sw else '-'} min | Nalorakk step opened {m(no) if no else '-'} min | finish {m(e[0]) if e else '-'} min {e[1:] if e else ''} | wipes {dict(w) or 0} | zygor step rows {len(ev['zy'])} | stood-down {ev['stood'][:2] or 0}")
