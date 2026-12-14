"""Intermission length and Echo of Jawae lifetimes per pull from the committed telemetry JSON: python3 intermission.py <set dir>...

The Intermission is the telemetry's stage-note phase 2 (the Ritual to Stage Two); the reference kill YrXcwT3CxzbGtPQg#1
reads 57 s there (64.0 s tether to 121.2 s) and a median Echo lifetime of 32.7 s. Juggernaut is the damage the pull put
on Venomfang Juggernaut 261477 (not part of the encounter's kill)."""
import glob, json, os, statistics, sys
for d in sys.argv[1:]:
    print(f'== {d}')
    print(f'{"pull":>4} {"kill_s":>7} {"inter_s":>7} {"echo1_s":>7} {"echo2_s":>7} {"echo1":>13} {"echo2":>13} {"jugg_M":>7}')
    inter, echoes = [], []
    for f in sorted(glob.glob(os.path.join(d, 'encounter-*-ref.json'))):
        j = json.load(open(f))
        phases = j['phase_damage'].get('phases', []) if j.get('phase_damage') else []
        p2 = next((p for p in phases if p['phase'] == 2), None)
        length = (p2['end_s'] - p2['start_s']) if p2 and p2.get('end_s') else 0.0
        units = next((u['units'] for u in j['units'] if u.get('entry') == 263050), [])
        units = sorted(units, key=lambda u: u['first_s'])
        life = [u.get('lifetime_s') or 0.0 for u in units]
        jugg = sum(t['amount'] for p in phases for t in p['targets'] if t['entry'] == 261477) / 1e6
        if length:
            inter.append(length)
        echoes += [x for x in life if x]
        span = lambda u: f'{u["first_s"]:.1f}-{(u.get("death_s") or 0):.1f}'
        print(f'{j["encounter"]["id"]:>4} {j["encounter"]["duration_s"]:>7.1f} {length:>7.1f} '
              f'{(life + [0, 0])[0]:>7.1f} {(life + [0, 0])[1]:>7.1f} {span(units[0]) if units else "-":>13} '
              f'{span(units[1]) if len(units) > 1 else "-":>13} {jugg:>7.1f}')
    if inter:
        print(f'intermission median {statistics.median(inter):.1f} s; echo lifetime median {statistics.median(echoes):.1f} s')
