"""Per-pull cost table from the committed telemetry JSON: python3 summarize.py <set dir>..."""
import json, statistics, sys, glob, os
COST = {1288772: 'rite', 1294729: 'blight', 1307939: 'blight_dot', 1284034: 'rage'}
for d in sys.argv[1:]:
    print(f'== {d}')
    print(f'{"pull":>4} {"kill_s":>7} {"deaths":>6} {"rites":>5} {"amani":>5} {"amani_alive":>11} {"rite_M":>7} {"blight_M":>8} {"blight_dot_M":>12} {"rage_M":>6} {"echo_s":>6}')
    kills = []
    for f in sorted(glob.glob(os.path.join(d, 'encounter-*-ref.json'))):
        j = json.load(open(f))
        e = j['encounter']
        notes = {n['key']: n['n'] for n in j['note_counts']}
        cost = {v: 0.0 for v in COST.values()}
        for a in j['abilities']:
            if a['spell'] in COST:
                cost[COST[a['spell']]] += a['amount'] / 1e6
        amani_row = next((u for u in j['units'] if u.get('entry') == 261509), {'n': 0, 'alive_at_kill': 0})
        echo_row = next((u for u in j['units'] if u.get('entry') == 263050), {})
        alive = amani_row['alive_at_kill']
        deaths = len(j['deaths'])
        kills.append(e['duration_s'])
        print(f'{e["id"]:>4} {e["duration_s"]:>7.1f} {deaths:>6} {notes.get("rite", 0):>5} {amani_row['n']:>5} {alive:>11} {cost["rite"]:>7.1f} {cost["blight"]:>8.1f} {cost["blight_dot"]:>12.1f} {cost["rage"]:>6.1f} {echo_row.get('median_lifetime_s') or 0:>6.1f}  {e["result"]}')
    print(f'kill median {statistics.median(kills):.1f} s, worst {max(kills):.1f} s, n {len(kills)}')
