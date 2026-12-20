"""Feral Unseen Attack rates on The Hoardmonger per pull (ours, telemetry) against the reference player (sourceID 2):
Unseen Slash, its bleed ticks, Ferocious Bite, Ravage, Devour Morsel per minute; reference on the boss and on all targets.
usage: feral_unseen.py TELEMETRY_SQLITE REF_HITS_JSON REF_CASTS_JSON"""
import json, sqlite3, collections, sys
db = sqlite3.connect(sys.argv[1])
spells = {1263890:'Unseen Slash', 1271863:'US bleed tick', 22568:'Ferocious Bite', 441591:'Ravage', 5217:"Tiger's Fury", 1263962:'Stalking', 1305374:'Devour Morsel', 102543:'Incarnation'}
tot = collections.Counter(); dur = 0
for enc, opened, ended in db.execute("select id, opened_ms, ended_ms from encounter"):
    g = db.execute("select guid from encounter_player where encounter=? and spec=103", (enc,)).fetchone()[0]
    c = collections.Counter()
    for (p,) in db.execute("select payload from event where guid=? and t between ? and ? and subsystem='Combat' and feature='damage' and type='done'", (g, opened, ended)):
        j = json.loads(p)
        if j['spell'] in spells and 'Hoard' in j.get('target',''): c[j['spell']] += 1
    for (p,) in db.execute("select payload from event where guid=? and t between ? and ? and feature in ('rotation','cooldown') and type='cast'", (g, opened, ended)):
        j = json.loads(p)
        if j.get('spell') in (5217, 102543): c[('cast', j['spell'])] += 1
    m = (ended - opened) / 60000
    dur += m; tot.update(c)
    print(enc, round(m*60,1), {spells.get(k, k) if not isinstance(k, tuple) else 'cast ' + spells[k[1]]: round(v/m,1) for k, v in c.items()})
print('pooled', {spells.get(k, k) if not isinstance(k, tuple) else 'cast ' + spells[k[1]]: round(v/dur,1) for k, v in tot.items()})
d = json.load(open(sys.argv[2]))
ev = d['events']; w = d['window']; print('window', w)
rc = collections.Counter(); 
for e in ev:
    if e.get('sourceID') == 2 and e.get('type') == 'damage' and e.get('abilityGameID') in spells and e.get('targetID') == 28: rc[e['abilityGameID']] += 1
rm = 236.4/60
print('ref boss', {spells[k]: round(v/rm,1) for k, v in rc.items()})
rc2 = collections.Counter(e['abilityGameID'] for e in ev if e.get('sourceID') == 2 and e.get('type') == 'damage' and e.get('abilityGameID') in spells)
print('ref all targets', {spells[k]: round(v/rm,1) for k, v in rc2.items()})
casts = json.load(open(sys.argv[3]))
rc3 = collections.Counter(e['abilityGameID'] for e in casts if e['sourceID'] == 2 and e['type'] == 'cast' and e['abilityGameID'] in (5217, 102543, 22568, 441591))
print('ref casts', dict(rc3))
