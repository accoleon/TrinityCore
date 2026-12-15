#!/usr/bin/env python3
"""Damage per spec in a window: ours (mean per player over pulls, Combat.damage.done incl. pets) beside one Warcraft Logs
reference fight's players. usage: specwin.py SQLITE ENCS(comma) T0 T1 CODE FIGHT"""
import sys, sqlite3, collections
sys.path.insert(0, '/home/accoleon/wowmidnight/tools/lib')
import wcl as wcllib
db, encs, t0, t1, code, fid = sys.argv[1], [int(x) for x in sys.argv[2].split(',')], float(sys.argv[3]), float(sys.argv[4]), sys.argv[5], int(sys.argv[6])
SPEC = {62: 'Mage-Arcane', 64: 'Mage-Frost', 70: 'Paladin-Retribution', 71: 'Warrior-Arms', 73: 'Warrior-Protection', 102: 'Druid-Balance',
        103: 'Druid-Feral', 104: 'Druid-Guardian', 105: 'Druid-Restoration', 252: 'DeathKnight-Unholy', 253: 'Hunter-BeastMastery',
        258: 'Priest-Shadow', 262: 'Shaman-Elemental', 263: 'Shaman-Enhancement', 264: 'Shaman-Restoration', 266: 'Warlock-Demonology', 270: 'Monk-Mistweaver'}
c = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
ours = collections.defaultdict(list)
for enc in encs:
    opened = c.execute('select opened_ms from encounter where id=?', (enc,)).fetchone()[0]
    for g, spec in c.execute('select guid, spec from encounter_player where encounter=?', (enc,)).fetchall():
        d = c.execute("select coalesce(sum(json_extract(payload,'$.amount')),0) from event where guid=? and feature='damage' and type='done' and t between ? and ?", (g, opened + t0 * 1000, opened + t1 * 1000)).fetchone()[0]
        ours[SPEC.get(spec, str(spec))].append(d / (t1 - t0) / 1000)
w = wcllib.GuardedWcl('/home/accoleon/wowmidnight-runtime/cache/warcraftlogs', reserve=40)
rep = w.query('{ reportData { report(code: "%s") { fights { id startTime } } } }' % code)['reportData']['report']
s = [f for f in rep['fights'] if f['id'] == fid][0]['startTime']
d = w.query('{ reportData { report(code: "%s") { table(dataType: DamageDone, fightIDs: [%d], startTime: %d, endTime: %d) } } }' % (code, fid, s + int(t0 * 1000), s + int(t1 * 1000)))
ref = collections.defaultdict(list)
for e in d['reportData']['report']['table']['data']['entries']:
    ref[e['icon']].append(e['total'] / (t1 - t0) / 1000)
print('%-22s %14s %14s' % ('spec %g-%g s' % (t0, t1), 'ours k/s (n)', 'ref k/s (n)'))
for k in sorted(set(ours) | set(ref), key=lambda k: -(sum(ref.get(k, [0])) - sum(ours.get(k, [0])) / max(1, len(encs)))):
    o, r = ours.get(k, []), ref.get(k, [])
    print('%-22s %8.0f (%4.1f) %8.0f (%d)' % (k, sum(o) / len(encs), len(o) / len(encs), sum(r), len(r)))
print('%-22s %8.0f        %8.0f' % ('total', sum(sum(v) for v in ours.values()) / len(encs), sum(sum(v) for v in ref.values())))
