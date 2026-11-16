#!/usr/bin/env python3
"""r4.py DB T0_MS: per cast of Vicious Slice 86604 / Fireball 12466, the Combat.heal.cast incoming term ('N% spell S from C in X s'),
every boss_event prediction (Combat.heal.enemy_timer / Combat.timeline.entry added) and the logged hit (Combat.metrics.spellhit);
lead = first boss_event prediction of a cast -> its hit minus cast time (cast bar entry when one exists, else the hit)."""
import sqlite3, sys, re, json
db, t0 = sys.argv[1], int(sys.argv[2])
c = sqlite3.connect(db)
SP = (86604, 12466)
rows = c.execute("select t,feature,type,payload from event where t>? order by t", (t0,)).fetchall()
print("== heal.cast incoming terms")
for t, f, ty, p in rows:
    if f == 'heal' and ty == 'cast':
        j = json.loads(p)
        for m in re.finditer(r"(\d+)% spell (\d+) from '([^']*)' in ([0-9.]+) s( halved)?", j.get('incoming', '')):
            if int(m.group(2)) in SP:
                print("%d %s target %s spell %s pct %s in %s s%s now_pct %.1f" % (t - t0, ty, j['target'], m.group(2), m.group(1), m.group(4), m.group(5) or '', j['now_pct']))
print("== boss_event predictions (first appearance per caster guid/spell/impact) and hits")
seen = {}
for t, f, ty, p in rows:
    j = json.loads(p) if p.startswith('{') else {}
    if f == 'heal' and ty == 'enemy_timer' and j.get('spell') in SP:
        print("%d enemy_timer %s spell %s cast_ms %s land_ms %s caster_guid %s" % (t - t0, j.get('source'), j['spell'], j.get('cast_ms'), j.get('land_ms'), j.get('caster')))
    if f == 'timeline' and ty == 'entry' and j.get('spell') in SP:
        print("%d entry %s %s spell %s source %s land_ms %s caster_guid %s" % (t - t0, j['state'], j['caster'], j['spell'], j['source'], j['land_ms'], j['caster_guid']))
    if f == 'metrics' and ty == 'spellhit' and j.get('spell') in SP and j.get('kind') == 'dmg':
        print("%d HIT spell %s victim %s amount %s" % (t - t0, j['spell'], j['victim'], j['amount']))
