"""make_stage.py BLOOD.stage ARCHIVE.sqlite OUT: fourteen parties of route blood at +21 where the whole keys stand after Sentinel of Winter: its pulls up to 29
dead, each cooldown at the median of what the archive's keys had left of it at that boss's death (last cast plus the spell's recovery, or the shortest gap between
two casts in those keys when that is shorter)."""
import collections, json, re, sqlite3, statistics, subprocess, sys
src, archive, out = sys.argv[1:4]
WOWDB = '/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'
SENTINEL = 'Sentinel of Winter'
db = sqlite3.connect(f'file:{archive}?mode=ro', uri=True)
base = {}


def recovery(spell):
    if spell not in base:
        rows = json.loads(subprocess.run([WOWDB, '--json', 'find', 'SpellCooldowns', '--where', f'SpellID={spell}'], capture_output=True, text=True).stdout or '[]')
        rows = rows if isinstance(rows, list) else rows.get('rows', rows.get('matches', []))
        rows = [r.get('fields', r) for r in rows if not r.get('fields', r).get('DifficultyID')]
        base[spell] = max([max(r['RecoveryTime'], r['CategoryRecoveryTime']) for r in rows] or [0]) / 1000
    return base[spell]


left = collections.defaultdict(list)
keys = db.execute('select id, started_ms, instance_id, run_id from keystone_run').fetchall()
for key, start, instance, run in keys:
    end = db.execute("select max(c.end_ms) from creature_combat c join unit u on u.id=c.unit where c.run_id=? and c.instance_id=? and u.name=? and c.end_by='killed'",
        (run, instance, SENTINEL)).fetchone()[0]
    if not end:
        print('no end of the boss in key', key)
        continue
    names = dict(db.execute('select guid, name from keystone_member where keystone_run=?', (key,)).fetchall())
    casts = collections.defaultdict(list)
    for t, guid, p in db.execute("select t, guid, payload from event_row where run_id=? and feature='rotation' and type='cast_verified' or run_id=? and feature='rotation' and type='cast_unverified'", (run, run)):
        p = json.loads(p)
        if guid in names and p.get('spell') and start <= t <= end + 400000:
            casts[names[guid][:-4], p['spell']].append(t)
    for (who, spell), at in casts.items():
        cd = recovery(spell)
        if cd < 40:
            continue
        at.sort()
        gaps = [(b - a) / 1000 for a, b in zip(at, at[1:]) if b - a > 20000]
        before = [t for t in at if t <= end]
        left[who, spell].append(max(0, before[-1] / 1000 + min(gaps + [cd]) - end / 1000) if before else 0)
body = re.sub(r'(?m)^#.*\n', '', open(src).read()).strip('\n')
names = re.findall(r'(?m)^bot (\S+) ', body)
body = re.sub(r'(?m)^  (cooldown|dead|pulls_done|cleared) .*\n?', '', body).strip('\n')
body = re.sub(r'(?m)^(  keystone 586) \d+', r'\1 21', body)
rest = [(w, s, round(statistics.median(v))) for (w, s), v in sorted(left.items()) if round(statistics.median(v)) >= 3]
print(len(keys), 'keys;', [(w, s, r) for w, s, r in rest])
body += '\n  cleared 3207,3208\n  pulls_done 29\n' + '\n'.join(f'  cooldown {next(n for n in names if n.startswith(w))} {s} {r}' for w, s, r in rest)
text = ['# Fourteen parties of route blood at +21 after Sentinel of Winter: see readers/make_stage.py.', '']
for n in range(14):
    one = body
    for o in names:
        one = re.sub(rf'\b{o}\b', o[:-2] + 'sq' + 'abcdefghijklmn'[n], one)
    text += [one, '']
open(out, 'w').write('\n'.join(text) + '\n')
