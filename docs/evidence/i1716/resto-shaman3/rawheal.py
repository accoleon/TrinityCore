#!/usr/bin/env python3
"""Raw healing per second (effective + overheal, absorbs included) of each healer bot of one pull and of its reference player.
usage: rawheal.py DB ENC REFJSON <lab>-ref-players.txt OUT [offline]
Ours: encounter_spell rows of the bot's guid (pets and totems carry the owner's guid): heal amount + overheal + absorb amount,
over the encounter duration. Reference: the cached Warcraft Logs Healing table of the reference report fight (entry total +
overheal over the table's fight time), the player found through the reference JSON's actor_id."""
import json, pathlib, re, sqlite3, sys
root = pathlib.Path('/home/accoleon/wowmidnight')
sys.path.insert(0, str(root / 'tools' / 'lib'))
import wcl as wcllib
db, enc, refjson, refplayers, out = sys.argv[1], int(sys.argv[2]), sys.argv[3], sys.argv[4], sys.argv[5]
offline = len(sys.argv) > 6 and sys.argv[6] == 'offline'
ref = json.load(open(refjson))
actor = {p['name']: p['actor_id'] for p in ref['players']}
c = wcllib.Wcl(pathlib.Path.home() / 'wowmidnight-runtime/cache/warcraftlogs', offline=offline)
r = c.query('{ reportData { report(code: "%s") { table(dataType: Healing, fightIDs: [%d]) } } }' % (ref['report'], ref['fight']))
t = (r.get('data') or r)['reportData']['report']['table']['data']
rdur = t['totalTime'] / 1000
byid = {e['id']: e for e in t['entries']}
con = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
e = con.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone()
dur = (e[1] - e[0]) / 1000
pairs = re.findall(r'^(\w+)\s+(\S+)\s+against (.+?)\s+\(item level', open(refplayers).read().split('Each bot against its own reference player')[1], re.M)
res = {}
for name, spec, label in pairs:
    row = con.execute('select guid from encounter_player where encounter=? and name=?', (enc, name)).fetchone()
    heal = ov = ab = 0
    for kind, amt, o in con.execute('select kind, sum(amount), sum(overheal) from encounter_spell where encounter=? and guid=? and kind in ("heal","absorb") group by kind', (enc, row[0])):
        if kind == 'heal': heal, ov = amt, o
        else: ab = amt
    eff = heal + ab
    re_ = byid.get(actor.get(label))
    rec = dict(spec=spec, ref=label, eff=eff, overheal=ov, raw=eff + ov, eff_per_s=eff / dur, raw_per_s=(eff + ov) / dur)
    if re_:
        rec.update(ref_eff=re_['total'], ref_overheal=re_.get('overheal', 0), ref_eff_per_s=re_['total'] / rdur, ref_raw_per_s=(re_['total'] + re_.get('overheal', 0)) / rdur)
    res[name] = rec
json.dump(dict(db=db, encounter=enc, duration_s=dur, ref=f"{ref['report']}#{ref['fight']}", ref_duration_s=rdur, bots=res), open(out, 'w'), indent=1)
