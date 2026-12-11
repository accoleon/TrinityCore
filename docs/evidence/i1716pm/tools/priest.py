"""The Discipline priest of one Nek'zali pull: damage taken by source and under Fade, the movement and defensive casts,
the casts started while moving, the speed and defensive auras (amount, duration, expiry), idle by cause, and the raid's
kill, deaths and per-spec ratios.

usage: priest.py <bots-events.sqlite> <encounter id> <players.txt> <gaps.json> [--json]

players.txt is `telemetry ... encounter N --ref --players --stage F`; gaps.json is i1716i's `tools/gaps.py ... --json`.
Fade's saving is the damage the priest took inside a Fade aura (apply to remove) times 1/0.9 - 1 when the aura's
damage-taken effect (amount3) is -10 (Translucent Image), else 0.
"""
import json
import re
import sqlite3
import sys
from collections import Counter, defaultdict

db = sqlite3.connect('file:' + sys.argv[1] + '?mode=ro', uri=True)
enc = int(sys.argv[2])
players_txt = open(sys.argv[3]).read()
gaps = json.load(open(sys.argv[4]))
opened, ended = db.execute("select opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
dur = (ended - opened) / 1000.0
row = db.execute("select guid, name from encounter_player where encounter=? and spec=256", (enc,)).fetchone()
guid, name = row
deaths = db.execute("select coalesce(sum(deaths),0) from encounter_player where encounter=?", (enc,)).fetchone()[0]

# Speed and defensive auras on the priest (metrics aura events).
auras = defaultdict(list)
open_at = {}
for t, p in db.execute("select t, payload from event where guid=? and feature='metrics' and type='aura' and t between ? and ? order by t",
                       (guid, opened - 15000, ended)):
    d = json.loads(p)
    sp = d['spell']
    if d['what'] == 'apply':
        open_at[sp] = (t, d)
    elif sp in open_at:
        t0, a = open_at.pop(sp)
        auras[sp].append({'from': t0, 'to': t, 'held_ms': t - t0, 'max_ms': a['max_duration_ms'], 'left_ms': d['remaining_ms'],
                          'amounts': [a.get('amount%d' % i) for i in range(4) if ('amount%d' % i) in a], 'caster': a['caster']})
for sp, (t0, a) in open_at.items():
    auras[sp].append({'from': t0, 'to': ended, 'held_ms': ended - t0, 'max_ms': a['max_duration_ms'], 'left_ms': None,
                      'amounts': [a.get('amount%d' % i) for i in range(4) if ('amount%d' % i) in a], 'caster': a['caster'], 'open': True})

# Damage taken (amount + absorbed), by source, and inside Fade.
fade = [(w['from'], w['to'], (w['amounts'][3] if len(w['amounts']) > 3 else 0)) for w in auras.get(586, [])]
taken = 0
by_src = Counter()
in_fade = 0
saved = 0.0
for t, p in db.execute("select t, payload from event where guid=? and feature='damage' and type='taken' and t between ? and ?",
                       (guid, opened, ended)):
    d = json.loads(p)
    amt = d['damage'] + d['absorbed']
    taken += amt
    by_src['%s %s (%s)' % (d['spell'], d['source'], d['kind'])] += amt
    for a, b, pct in fade:
        if a <= t <= b:
            in_fade += amt
            if pct == -10:
                saved += amt * (1 / 0.9 - 1)
            break

casts = dict(db.execute("select spell, hits from encounter_spell where encounter=? and guid=? and kind='cast'", (enc, guid)).fetchall())
moving = Counter()
for (p,) in db.execute("select payload from event where guid=? and feature='rotation' and type='cast' and t between ? and ? "
                       "and json_extract(payload,'$.what')='moving_cast'", (guid, opened, ended)):
    moving[json.loads(p)['spell']] += 1
NAMES = {586: 'Fade', 121536: 'Angelic Feather', 19236: 'Desperate Prayer', 73325: 'Leap of Faith', 17: 'Power Word: Shield',
         132157: 'Holy Nova', 47540: 'Penance', 589: 'Shadow Word: Pain', 32379: 'Shadow Word: Death', 585: 'Smite',
         194509: 'Power Word: Radiance', 8092: 'Mind Blast', 527: 'Purify', 33076: 'Prayer of Mending', 10060: 'Power Infusion',
         186263: 'Shadow Mend', 2061: 'Flash Heal', 62618: 'Power Word: Barrier', 33206: 'Pain Suppression', 472433: 'Evangelism'}

# Possible casts: Fade one per 20 s (30 s less Improved Fade's 2 x 5 s; the shortest observed interval is printed),
# Angelic Feather 3 charges then one per 20 s, Desperate Prayer and Leap of Faith one per 90 s.
fade_cd = 20.0
fade_starts = sorted(w['from'] for w in auras.get(586, []))
fade_min_interval = min((b - a for a, b in zip(fade_starts, fade_starts[1:])), default=None)
possible = {586: 1 + int(dur // fade_cd), 121536: 3 + int(dur // 20), 19236: 1 + int(dur // 90), 73325: 1 + int(dur // 90)}

g = next((b for b in gaps['bots'] if b.get('name') == name), None) if isinstance(gaps.get('bots'), list) else gaps['bots'].get(name)
spec_line = next((ln for ln in players_txt.splitlines() if ln.startswith('Priest-Discipline') and ' healer ' in ln), '')
nums = spec_line.split()
ratios = {'dps': float(nums[6]), 'hps': float(nums[9]), 'dtps': float(nums[12])} if len(nums) >= 13 else {}
kill = re.search(r'kill time ([\d.]+) s against the reference ([\d.]+) s, band ([\d.]+) - ([\d.]+) s \(x1.25\): (.+)', players_txt)
raid = {}
for m in re.finditer(r'^(DPS|HPS|DTPS)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)', players_txt, re.M):
    raid[m.group(1)] = float(m.group(4))
heal = re.search(r'^%s\s+Priest-Discipline\s+healer\s+[\d.]+\s+(\d+)\s+(\d+)' % re.escape(name), players_txt, re.M)

out = {
    'encounter': enc, 'duration_s': round(dur, 1), 'kill': kill.group(5) if kill else '', 'deaths': deaths, 'raid_ratios': raid,
    'priest': name, 'ratios': ratios, 'healing': int(heal.group(1)) if heal else None,
    'taken': taken, 'taken_in_fade': in_fade, 'fade_saved': int(saved), 'taken_by_source': by_src.most_common(10),
    'fade_min_interval_ms': fade_min_interval,
    'casts': {NAMES.get(s, str(s)): casts.get(s, 0) for s in (586, 121536, 19236, 73325, 17, 132157)},
    'possible': {NAMES[s]: n for s, n in possible.items()},
    'moving_casts': {NAMES.get(s, str(s)): n for s, n in moving.most_common()},
    'auras': {str(s): {'n': len(w), 'amounts': sorted({tuple(x['amounts']) for x in w}), 'held_ms': [x['held_ms'] for x in w],
                       'max_ms': sorted({x['max_ms'] for x in w}), 'left_ms': [x['left_ms'] for x in w],
                       'casters': sorted({x['caster'] for x in w})}
              for s, w in sorted(auras.items())},
    'gaps': g,
}
if '--json' in sys.argv:
    print(json.dumps(out, indent=1, default=str))
    sys.exit(0)
print('encounter %d: %.1f s, kill %s, deaths %d, raid ratios %s' % (enc, dur, out['kill'], deaths, raid))
print('%s: ratios dps %s hps %s dtps %s, healing %s' % (name, ratios.get('dps'), ratios.get('hps'), ratios.get('dtps'), out['healing']))
print('damage taken %d; inside Fade %d; Fade (Translucent Image) saved %d' % (taken, in_fade, saved))
for k, v in by_src.most_common(8):
    print('  %-60s %9d' % (k, v))
print('casts (possible): ' + ', '.join('%s %d%s' % (k, v, (' / %d' % out['possible'][k]) if k in out['possible'] else '')
                                       for k, v in out['casts'].items()))
print('Fade shortest interval between applications: %s ms' % fade_min_interval)
print('casts while moving: ' + (', '.join('%s %d' % kv for kv in out['moving_casts'].items()) or 'none'))
for s, a in out['auras'].items():
    print('aura %s: n %d amounts %s max %s held %s left %s by %s' % (s, a['n'], a['amounts'], a['max_ms'], a['held_ms'], a['left_ms'], a['casters']))
if g:
    idle = g['idle']
    walking = idle['soak'] + idle['hazard'] + idle['stand_walk'] + idle['moving']
    other = g['idle_total'] - walking
    print('idle %.1f s: stand_walk %.1f soak %.1f hazard %.1f moving %.1f (walking %.1f) other %.1f; walks %d / %.0f yd / longest %.0f yd'
          % (g['idle_total'], idle['stand_walk'], idle['soak'], idle['hazard'], idle['moving'], walking, other, g['walks'], g['walk_yd'], g['walk_max_yd']))
