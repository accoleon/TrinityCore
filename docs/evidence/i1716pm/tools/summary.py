"""One line per pull for the Discipline priest: kill, deaths, raid ratios, Discipline's ratios and healing share, damage
taken (and Fade's saving where the pull has priest.py output), the movement and defensive casts, and idle by cause.

usage: summary.py <label>=<players.txt>,<gaps.json>[,<priest.json>] ...
"""
import json
import re
import sys

for arg in sys.argv[1:]:
    label, files = arg.split('=', 1)
    parts = files.split(',')
    txt = open(parts[0]).read()
    gaps = json.load(open(parts[1]))
    pj = json.load(open(parts[2])) if len(parts) > 2 else None
    kill = re.search(r'kill time ([\d.]+) s against the reference [\d.]+ s, band [\d.]+ - [\d.]+ s \(x1.25\): (.+)', txt)
    raid = {m.group(1): m.group(4) for m in re.finditer(r'^(DPS|HPS|DTPS)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)', txt, re.M)}
    spec = next((ln.split() for ln in txt.splitlines() if ln.startswith('Priest-Discipline') and ' healer ' in ln), [])
    heal = re.search(r'^(Dunoubrel\w*)\s+Priest-Discipline\s+healer\s+[\d.]+\s+(\d+)\s+\d+\s+([\d.]+)', txt, re.M)
    name = heal.group(1) if heal else '?'
    taken = re.search(r'^%s\s+healer\s+(\d+)\s+(\d+)' % re.escape(name), txt, re.M)
    deaths = sum(int(m.group(1)) for m in re.finditer(r'^\S+\s+\S+-\S+\s+\w+\s+[\d.]+\s+bot\s+\d+\s+\d+\s+[\d.]+\s+[\d.]+\s+[\d.]+\s+(\d+)$', txt, re.M))
    block = txt.split('Damage taken by player', 1)[1].split('\n\n', 1)[0] if 'Damage taken by player' in txt else ''
    raid_taken = sum(int(m.group(1)) for m in re.finditer(r'^\S+\s+(?:tank|healer|dps)\s+(\d+)\s+\d+', block, re.M))
    share_taken = 100.0 * int(taken.group(1)) / raid_taken if taken and raid_taken else 0.0
    g = next((b for b in gaps['bots'] if b['name'] == name), None)
    idle = g['idle'] if g else {}
    walking = sum(idle.get(k, 0.0) for k in ('stand_walk', 'soak', 'hazard', 'moving'))
    line = ('%-10s kill %s s (%s) deaths %d | raid dps %s hps %s dtps %s | Disc dps %s hps %s dtps %s, healing share %s%% | '
            'taken %s (absorbed %s, %.2f%% of the raid)' % (label, kill.group(1) if kill else '?', kill.group(2) if kill else '?', deaths,
                                         raid.get('DPS'), raid.get('HPS'), raid.get('DTPS'),
                                         spec[6] if len(spec) > 12 else '?', spec[9] if len(spec) > 12 else '?',
                                         spec[12] if len(spec) > 12 else '?', heal.group(3) if heal else '?',
                                         taken.group(1) if taken else '?', taken.group(2) if taken else '?', share_taken))
    if pj:
        c = pj['casts']
        line += (' | Fade saved %d, Fade %d/%d, Feather %d, Desperate Prayer %d, Leap of Faith %d, moving casts %d'
                 % (pj['fade_saved'], c['Fade'], pj['possible']['Fade'], c['Angelic Feather'], c['Desperate Prayer'],
                    c['Leap of Faith'], sum(pj['moving_casts'].values())))
    if g:
        line += (' | idle %.1f: walking %.1f (stand_walk %.1f soak %.1f hazard %.1f moving %.1f) other %.1f; walks %d / %.0f yd'
                 % (g['idle_total'], walking, idle['stand_walk'], idle['soak'], idle['hazard'], idle['moving'],
                    g['idle_total'] - walking, g['walks'], g['walk_yd']))
    print(line)
