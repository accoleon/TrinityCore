"""Damage to Restless Amani (261509) in one Nek'zali pull by role, against the retail raid finder median share
(nekzali-playbook/retail-summary.json amani_damage_share_median), and the crowd control the bots cast at them.
Damage = spell hits (metrics/spellhit: amount + absorbed, so the barrier's absorbed magic counts) + melee swings
(damage/white of the bot's own swing and damage/done kind melee of its pets).
usage: python3 -I amani_share.py <bots-events.sqlite> <encounter id> <retail-summary.json>"""
import sys, json, sqlite3, collections
MELEE_SPECS = {70, 71, 72, 103, 250, 251, 252, 255, 259, 260, 261, 263, 269, 577, 66, 73, 104, 268, 581}
CC = {49576: 'Death Grip', 45524: 'Chains of Ice', 1715: 'Hamstring', 12323: 'Piercing Howl', 107570: 'Storm Bolt',
      5116: 'Concussive Shot', 31589: 'Slow', 196840: 'Frost Shock', 334275: 'Curse of Exhaustion', 116095: 'Disable',
      119381: 'Leg Sweep', 853: 'Hammer of Justice', 102359: 'Mighty Bash', 339: 'Entangling Roots', 122: 'Frost Nova',
      3409: 'Crippling Poison', 3600: 'Earthbind', 1221389: 'Freezing'}
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
eid = int(sys.argv[2])
retail = json.load(open(sys.argv[3]))['amani_damage_share_median']
enc = db.execute('SELECT opened_ms, ended_ms FROM encounter WHERE id=?', (eid,)).fetchone()
players = {g: (n, s, r) for g, n, s, r in db.execute('SELECT guid, name, spec, role FROM encounter_player WHERE encounter=?', (eid,))}
def role(guid):
    n, s, r = players.get(guid, ('?', 0, '?'))
    if r in ('tank', 'healer'):
        return r
    return 'melee' if s in MELEE_SPECS else 'ranged'
byrole, byname = collections.Counter(), collections.Counter()
t0, t1 = enc
for guid, p in db.execute("SELECT guid, payload FROM event WHERE t BETWEEN ? AND ? AND feature='metrics' AND type='spellhit'", (t0, t1)):
    d = json.loads(p)
    if d.get('victim') != 'Restless Amani' or d.get('kind') != 'dmg':
        continue
    amt = d.get('amount', 0) + d.get('absorbed', 0)
    r = 'pet/other' if d.get('caster_entry') else role(guid)
    byrole[r] += amt; byname[(players.get(guid, ('?',))[0], r)] += amt
for guid, typ, p in db.execute("SELECT guid, type, payload FROM event WHERE t BETWEEN ? AND ? AND feature='damage' AND type IN ('white','done')", (t0, t1)):
    d = json.loads(p)
    if d.get('target_entry') != 261509:
        continue
    if typ == 'white':
        amt, r = d.get('original', 0), role(guid)
        if d.get('outcome') in ('miss', 'dodge', 'parry'):
            continue
    elif d.get('kind') == 'melee' and d.get('source_entry'):
        amt, r = d.get('amount', 0), 'pet/other'
    else:
        continue
    byrole[r] += amt; byname[(players.get(guid, ('?',))[0], r)] += amt
tot = sum(byrole.values()) or 1
print(f'encounter {eid}: damage to Restless Amani {tot}')
print(f"{'role':10} {'share%':>7} {'retail%':>8}")
for r in ('ranged', 'melee', 'pet/other', 'tank', 'healer'):
    print(f'{r:10} {100 * byrole[r] / tot:7.1f} {retail.get(r, 0):8.1f}')
print('\nper player (name, role, share%)')
for (n, r), a in byname.most_common():
    print(f'  {n:14} {r:10} {100 * a / tot:5.1f}')
print('\ncrowd control cast at Restless Amani (rotation cast_verified / cast_unverified rows with an Amani target)')
cc = collections.Counter()
for guid, typ, p in db.execute("SELECT guid, type, payload FROM event WHERE t BETWEEN ? AND ? AND feature='rotation' AND type IN ('cast_verified','cast_unverified')", (t0, t1)):
    d = json.loads(p)
    if d.get('target_entry') == 261509 and d.get('spell') in CC:
        cc[(CC[d['spell']], players.get(guid, ('?',))[0], typ)] += 1
per = collections.Counter()
for (sp, n, typ), c in sorted(cc.items()):
    print(f'  {sp:22} {n:14} {typ:16} {c}')
    per[sp] += c
print('per spell:', dict(per))
