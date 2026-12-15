import json, sqlite3, sys, collections
sys.path.insert(0,'/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import DB2
_SN=DB2.open('SpellName')
def nm(i):
    try:
        r=_SN.id(int(i)); return (r.values.get('Name') or str(i))[:22] if r else str(i)
    except Exception: return str(i)
SPEC = {62:'Mage-Arcane',63:'Mage-Fire',64:'Mage-Frost',70:'Paladin-Retribution',71:'Warrior-Arms',72:'Warrior-Fury',73:'Warrior-Protection',
 102:'Druid-Balance',103:'Druid-Feral',104:'Druid-Guardian',105:'Druid-Restoration',250:'DeathKnight-Blood',251:'DeathKnight-Frost',252:'DeathKnight-Unholy',
 253:'Hunter-BeastMastery',254:'Hunter-Marksmanship',255:'Hunter-Survival',258:'Priest-Shadow',259:'Rogue-Assassination',260:'Rogue-Outlaw',261:'Rogue-Subtlety',
 262:'Shaman-Elemental',263:'Shaman-Enhancement',264:'Shaman-Restoration',265:'Warlock-Affliction',266:'Warlock-Demonology',267:'Warlock-Destruction',268:'Monk-Brewmaster',269:'Monk-Windwalker',270:'Monk-Mistweaver',577:'DemonHunter-Havoc',1467:'Evoker-Devastation',1473:'Evoker-Augmentation'}
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
encs = [int(x) for x in sys.argv[2].split(',')]
want = sys.argv[3].split(',')
for spec in want:
    print('=====', spec)
    # ours pooled per player
    dmg = collections.Counter(); casts = collections.Counter(); hits = collections.Counter(); secs = 0; n = 0; refused = collections.Counter()
    for e in encs:
        en = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
        d = (en[1]-en[0])/1000
        for guid, name, sp, act in db.execute('select guid,name,spec,active_ms from encounter_player where encounter=?', (e,)):
            if SPEC.get(sp) != spec: continue
            n += 1; secs += d
            for s, a, h in db.execute("select spell, sum(amount), sum(hits) from encounter_spell where encounter=? and guid=? and kind='damage' group by spell", (e, guid)):
                dmg[s] += a; hits[s] += h
            for t, pl in db.execute("select type,payload from event where guid=? and t between ? and ? and feature='rotation' and type in ('cast_verified','cast_refused')", (guid, en[0], en[1])):
                j = json.loads(pl)
                if t == 'cast_verified': casts[int(j.get('spell'))] += 1
                else: refused[(nm(j.get('spell')), j.get('result'))] += 1
    if not n: continue
    tot = sum(dmg.values())
    print('ours: %d player-pulls, %.1f k/s per player' % (n, tot/secs/1e3))
    for s, a in dmg.most_common(9):
        print('   %-24s %6.1f k/s hits/min %5.1f casts/min %5.1f' % (nm(s), a/secs/1e3, hits[s]*60/secs, casts.get(s,0)*60/secs))
    print('   casts/min:', ', '.join('%s %.1f' % (nm(k), v*60/secs) for k, v in casts.most_common(14)))
    print('   refused/min:', ', '.join('%s %s %.1f' % (k[0], (k[1] or '')[12:], v*60/secs) for k, v in refused.most_common(6)))
