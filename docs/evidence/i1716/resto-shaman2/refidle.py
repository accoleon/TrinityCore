#!/usr/bin/env python3
"""Busy and idle time of one reference player from its Warcraft Logs cast events: a hard cast is busy from its begincast to
its cast; every cast (instant or hard) then holds the global cooldown for GCD seconds (the 1.5 s base over the player's
haste: the shortest gap between two consecutive instant casts is printed as the estimate). Idle = fight time - busy.
Also prints the cast timeline and the idle windows of 3 s or more.
usage: refidle.py REPORT FIGHT ACTOR_ID [GCD_S]"""
import pathlib, sys
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl as wcllib
rep, fight, actor = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs')
f = c.query('{ reportData { report(code: "%s") { fights(fightIDs: [%d]) { startTime endTime } } } }' % (rep, fight))
f = (f.get('data') or f)['reportData']['report']['fights'][0]
ev, start = [], f['startTime']
while start is not None:
    r = c.query('{ reportData { report(code: "%s") { events(fightIDs: [%d], sourceID: %d, dataType: Casts, startTime: %d, endTime: %d, limit: 10000) { data nextPageTimestamp } } } }' % (rep, fight, actor, start, f['endTime']))
    e = (r.get('data') or r)['reportData']['report']['events']
    ev += e['data']; start = e['nextPageTimestamp']
r = c.query('{ reportData { report(code: "%s") { masterData { abilities { gameID name } } } } }' % rep)
names = {a['gameID']: a['name'] for a in (r.get('data') or r)['reportData']['report']['masterData']['abilities']}
t0, dur = f['startTime'], (f['endTime'] - f['startTime']) / 1000
casts, begin = [], {}
for e in sorted(ev, key=lambda e: e['timestamp']):
    if e['type'] == 'begincast':
        begin[e['abilityGameID']] = e['timestamp']
    elif e['type'] == 'cast':
        b = begin.pop(e['abilityGameID'], None)
        casts.append(((b if b and e['timestamp'] - b < 5000 else e['timestamp']) - t0, e['timestamp'] - t0, e['abilityGameID']))
inst = [b2 - e1 for (s1, e1, _), (s2, b2, _) in zip(casts, casts[1:]) if s1 == e1 and s2 == b2]
inst = sorted(x for x in inst if x > 300)
gcd = float(sys.argv[4]) if len(sys.argv) > 4 else (inst[0] / 1000 if inst else 1.5)
print('reference %s#%d actor %d: %.1f s, %d casts; shortest instant-to-instant gap %.2f s, GCD used %.2f s' % (rep, fight, actor, dur, len(casts), inst[0] / 1000 if inst else 0, gcd))
busy, cur_end, windows = 0.0, 0.0, []
for s, e, a in casts:
    s, e = s / 1000, e / 1000
    end = max(e, s + gcd) if s != e else e + gcd
    if s > cur_end:
        if s - cur_end >= 3: windows.append((cur_end, s))
        busy += end - s
    else:
        busy += max(0, end - cur_end)
    cur_end = max(cur_end, end)
print('busy %.1f s (%.0f%%), idle %.1f s (%.0f%%); per minute: %.1f casts, %.1f s idle' % (busy, 100 * busy / dur, dur - busy, 100 * (dur - busy) / dur, len(casts) * 60 / dur, (dur - busy) * 60 / dur))
print('idle windows >= 3 s: ' + ', '.join('%.1f-%.1f' % w for w in windows) + ' (%.1f s)' % sum(b - a for a, b in windows))
print('timeline: ' + ' '.join('%.1f%s:%s' % (e / 1000, '' if s == e else '(%.1f)' % ((e - s) / 1000), names.get(a, a)) for s, e, a in casts))
