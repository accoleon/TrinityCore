#!/usr/bin/env python3
"""Mean raid damage per 10 s window per side (Combat.damage.done of the pull's players) and its ratio to the reference's
window (ref-vNkX.json of the i1712t set). usage: sides.py SQLITE REF.json NAME=ENC,ENC,ENC [NAME=...]"""
import sys, json, sqlite3
db, refp = sys.argv[1], sys.argv[2]
sides = [(a.split('=')[0], [int(x) for x in a.split('=')[1].split(',')]) for a in sys.argv[3:]]
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
ref = {int(w['t0'] // 10): w['kps'] for w in json.load(open(refp))['windows']}
def windows(enc):
    opened, ended = c.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
    players = {g for (g,) in c.execute('select guid from encounter_player where encounter=?', (enc,))}
    w = {}
    for g, t, a in c.execute("select guid,t,json_extract(payload,'$.amount') from event where feature='damage' and type='done' and t between ? and ?", (opened, ended)):
        if g in players: w[int((t - opened) // 10000)] = w.get(int((t - opened) // 10000), 0) + (a or 0)
    return w, (ended - opened) / 1000
data = {n: [windows(e) for e in encs] for n, encs in sides}
print('%-8s %6s ' % ('window', 'ref') + ' '.join('%15s' % n for n, _ in sides))
for i in range(0, 17):
    row = '%3d-%-4d %6s ' % (i * 10, i * 10 + 10, '%.0f' % ref[i] if i in ref else '-')
    for n, _ in sides:
        vals = [w.get(i, 0) / 10 / 1000 for w, d in data[n] if d >= i * 10 + 10]
        m = sum(vals) / len(vals) if vals else 0
        row += ' %15s' % ('%5.0f (%.2f)' % (m, m / ref[i]) if vals and i in ref else '-')
    print(row)
for lo, hi in ((0, 60), (40, 60), (0, 160)):
    row = '%-8s %6.0f ' % ('%d-%d' % (lo, hi), sum(ref[i] for i in range(lo // 10, hi // 10)) * 10 / 1000)
    for n, _ in sides:
        tot = [sum(w.get(i, 0) for i in range(lo // 10, hi // 10)) / 1e6 for w, d in data[n]]
        m = sum(tot) / len(tot)
        row += ' %15s' % ('%5.0f M (%.2f)' % (m, m / (sum(ref[i] for i in range(lo // 10, hi // 10)) * 10 / 1000)))
    print(row)
