"""Ten minutes of each questing bot: progress, stalls and time in harmful ground. usage: quest.py DB suffix start_ms [minutes]"""
import collections, json, sqlite3, sys
c = sqlite3.connect(f'file:{sys.argv[1]}?mode=ro', uri=True)
start = int(sys.argv[3]); end = start + int(float(sys.argv[4] if len(sys.argv) > 4 else 10) * 60000)
for guid, name in c.execute("SELECT guid,name FROM bot WHERE name GLOB ? ORDER BY name", ('Quest?' + sys.argv[2],)).fetchall():
    n = collections.Counter(); inside = 0; since = None; level = 0
    for t, s, f, k, j, l in c.execute("SELECT t,subsystem,feature,type,payload,level FROM event WHERE guid=? AND t BETWEEN ? AND ? ORDER BY id", (guid, start, end)):
        j = json.loads(j); level = l or level
        if f == 'avoid' and k == 'hazard':
            if j.get('what') in ('avoiding', 'ground'):
                n['hazards'] += 1; since = since or t
            elif j.get('what') == 'clear' and since:
                inside += t - since; since = None
            elif j.get('what') == 'chase_hold': n['chase_hold'] += 1
        if 'stall' in f + k or 'stuck' in f + k or k in ('watchdog', 'blacklist'): n[f'{f}.{k}'] += 1
        if (f, k) in (('step', 'close'), ('step', 'done'), ('step', 'advance')) or f == 'guide' and k == 'advance': n['steps'] += 1
        if k == 'fight_end': n['fights'] += 1; n['fight_ms'] += j.get('ms', 0)
        if j.get('gate') == 'through_ground': n['charge_refused'] += 1
        if s == 'Questing' or s == 'Quest': n[f'{f}.{k}'] += 1
    print(name, 'level', level, 'hazard_s', round(inside / 1000, 1), dict(sorted(n.items())))
