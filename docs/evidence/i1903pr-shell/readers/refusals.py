#!/usr/bin/env python3
"""refusals.py DB: for each soak_shell event the last cast of its bot that starts a global cooldown and how long ago it was."""
import json, sqlite3, subprocess, sys
db = sqlite3.connect(sys.argv[1])
W = '/home/accoleon/wowmidnight/dev-tools/wowdb2/bin/wowdb2'
memo = {}
def gcd(spell):
    if spell not in memo:
        out = subprocess.run([W, 'find', 'SpellCooldowns', '--where', f'SpellID={spell}'], capture_output=True, text=True).stdout
        memo[spell] = max([int(p.split('=')[1]) for p in out.split() if p.startswith('StartRecoveryTime=')] or [0])
    return memo[spell]
names = dict(db.execute('select guid,name from bot'))
CASTS = {('rotation', 'cast'), ('rotation', 'blow_heal'), ('rotation', 'full_heal'), ('heal', 'cast'), ('cooldown', 'cast'), ('rotation', 'interrupt'),
         ('rotation', 'defensive_order'), ('timeline', 'defensive'), ('rotation', 'cast_verified'), ('rotation', 'cast_unverified')}
inside = total = 0
for t, guid, inst, payload in db.execute("select t,guid,instance_id,payload from event_row where type='soak_shell' order by guid,t").fetchall():
    p = json.loads(payload)
    last = None
    for ct, feature, kind, cp in db.execute("select t,feature,type,payload from event_row where guid=? and t between ? and ? and subsystem='Combat' order by t", (guid, t - 2500, t)):
        if (feature, kind) not in CASTS or 'verified' in kind:
            continue
        c = json.loads(cp)
        if c.get('what') not in (None, 'moving_cast', 'cast', 'override'):
            continue
        spell = c.get('cast_id') or c.get('spell')
        if gcd(spell):
            last = (ct, spell, gcd(spell))
    if last is None:
        for ct, spell in db.execute("select t,spell from heal_done where guid=? and t between ? and ? union select t,spell from damage_done where guid=? and t between ? and ? order by 1", (guid, t - 1500, t) * 2):
            if gcd(spell):
                last = (ct, spell, gcd(spell))
    ago = t - last[0] if last else None
    if p['result'] != 'ok':
        total += 1
        inside += ago is not None and ago <= last[2]
    print(names[guid], inst, t, p['result'], p['cast_result'], 'last global-cooldown cast', last[1] if last else None, 'ago_ms', ago)
print(f'{inside} of {total} refusals within the global cooldown of a cast seen')
