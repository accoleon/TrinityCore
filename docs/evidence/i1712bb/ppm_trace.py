#!/usr/bin/env python3
"""Per wearer of Zul'jin's Guillotine Technique 1291728: procs, procs/min and the mean PPM / ModHasteRegen of the procs, from
the `spells.ppm` debug lines of a Server.log window and the encounter durations of a bots-events.sqlite copy.

Usage: ppm_trace.py SERVER_LOG SQLITE ENC[,ENC...]   (the window starts at the first encounter's 'opened' line)
"""
import re, sqlite3, sys
log, db, encs = sys.argv[1], sys.argv[2], [int(x) for x in sys.argv[3].split(',')]
con = sqlite3.connect(f'file:{db}?immutable=1', uri=True)
started, rows = False, []
for line in open(log, errors='replace'):
    if not started and re.search(rf"BotEncounterReport: encounter {encs[0]} .*opened", line):
        started = True
    if started and 'PPM proc 1291728' in line:
        f = line.split()
        g = {f[i]: f[i + 1] for i in range(len(f) - 1)}
        rows.append((g['wearer'], float(g['ppm']), float(g['regen']), float(g['haste'])))
print('enc wearer spec procs procs/min ppm_mean regen_mean melee_haste_mean')
for e in encs:
    dur = con.execute('select (ended_ms-opened_ms)/1000.0 from encounter where id=?', (e,)).fetchone()[0]
    for name, spec in con.execute('select name, spec from encounter_player where encounter=? and spec in (70,71,252,250)', (e,)):
        r = [x for x in rows if x[0] == name]
        if not r:
            continue
        print(f'{e} {name} {spec} {len(r)} {len(r)*60/dur:.1f} {sum(x[1] for x in r)/len(r):.2f} {sum(x[2] for x in r)/len(r):.3f} {sum(x[3] for x in r)/len(r):.3f}')
