#!/usr/bin/env python3
"""Per Restoration Shaman bot of the listed encounters: the rows that prove each implemented talent - heal/absorb rows of
the talent's own spells (encounter_spell), the auras it applies (encounter_aura: applications and uptime on the shaman
and on the raid), Riptide hits against Riptide casts (Primal Tide Core), and the `Combat proc talent` events (with
Bot.Debug.SpellHits on), plus Spirit Link Totem / Healing Tide Totem rows.
usage: talents.py DB ENC[,ENC...] [NAME_LIKE]"""
import sqlite3, sys
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
encs = [int(x) for x in sys.argv[2].split(',')]
like = sys.argv[3] if len(sys.argv) > 3 else 'Hahorx%'
SPELLS = {462425: 'Tidewaters heal', 458357: 'Totemic Rebound Chain Heal', 457387: 'Wind Barrier absorb', 114942: 'Healing Tide Totem heal',
          98021: 'Spirit Link', 61295: 'Riptide', 52042: 'Healing Stream Totem', 1267745: 'Stormstream Totem', 73921: 'Healing Rain'}
AURAS = {53390: 'Tidal Waves', 470077: 'Coalescing Water', 456369: 'Amplification Core', 200075: 'Deluge (rain marker)',
         457387: 'Wind Barrier', 457390: 'Wind Barrier cooldown', 98007: 'Spirit Link Totem (damage reduction)', 462854: 'Skyfury'}
TALENTS = {382194: 'Undercurrent', 382482: 'Living Stream', 16196: 'Resurgence', 382045: 'Primal Tide Core', 381930: 'Mana Spring',
           445025: 'Totemic Rebound', 445031: 'Wind Barrier', 462424: 'Tidewaters'}
for e in encs:
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    for g, n in db.execute("select guid, name from encounter_player where encounter=? and name like ?", (e, like)).fetchall():
        print('enc %d %s  %.1f s' % (e, n, (c - o) / 1000))
        for sp, kind, a, oh, h in db.execute("select spell, kind, sum(amount), sum(overheal), sum(hits) from encounter_spell where encounter=? and guid=? and spell in (%s) group by spell, kind" % ','.join(map(str, SPELLS)), (e, g)):
            print('  spell %-8d %-28s %-7s amount %10d overheal %10d hits %5d' % (sp, SPELLS[sp], kind, a or 0, oh or 0, h or 0))
        casts = db.execute("select count(*) from event where guid=? and type in ('cast_verified','cast_unverified') and json_extract(payload,'$.spell') like '61295%%' and t between ? and ?", (g, o, c)).fetchone()[0]
        print('  Riptide casts %d' % casts)
        for sp, holders, apps, up in db.execute("select spell, count(*), sum(applications), avg(uptime_ms) from encounter_aura where encounter=? and source_guid=? and spell in (%s) group by spell" % ','.join(map(str, AURAS)), (e, g)):
            print('  aura %-8d %-36s holders %3d applications %5d mean uptime %6.1f s' % (sp, AURAS[sp], holders, apps, up / 1000))
        for t, k, v in db.execute("select json_extract(payload,'$.talent'), count(*), sum(json_extract(payload,'$.value')) from event where guid=? and type='talent' and t between ? and ? group by 1", (g, o, c)):
            print('  talent event %-8s %-18s count %6d value sum %d' % (t, TALENTS.get(int(t), t), k, v or 0))
