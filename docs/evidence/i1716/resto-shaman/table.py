import sqlite3, sys, json
db = sqlite3.connect('file:%s?mode=ro' % sys.argv[1], uri=True)
encs = [int(x) for x in sys.argv[2].split(',')]
# retail reference player YrXcwT3CxzbGtPQg#1 Shaman-Restoration 1 (153.0 s active): raw = amount+overheal from the WCL events
ref = {1064:('Chain Heal',9,1810158,299000), 61295:('Riptide',13,2468428,574172), 73921:('Healing Rain',None,6077035,2790135),
       52042:('Healing Stream Totem',6,2232281,1369689), 382024:('Earthliving',None,2201575,613578),
       1267745:('Stormstream (totem)',3,2230870,806470), 1268684:('Stormswell',None,None,None), 77472:('Healing Wave',3,523668,115780)}
names = {1064:'Chain Heal',61295:'Riptide',73921:'Healing Rain',52042:'Healing Stream Totem',382024:'Earthliving',1267745:'Stormstream (totem)',1268684:'Stormswell',77472:'Healing Wave',294020:'Restorative Mists',1263002:'Rune of Unleashed Fire',1287665:'Rune of Lingering'}
castid = {1064:['1064'],61295:['61295'],52042:['5394'],1267745:['5394 (-> 1267068)'],77472:['8004 (-> 77472)','77472']}
print('enc name        ability              eff_k/s  raw_k/s  overheal%  hits | ref casts ref_raw_k/s ref_eff_k/s ref_overheal%')
for e in encs:
    o, c = db.execute('select opened_ms, ended_ms from encounter where id=?', (e,)).fetchone()
    dur = (c - o) / 1000
    g, n = db.execute("select guid, name from encounter_player where encounter=? and name like 'Hahorx%'", (e,)).fetchone()
    casts = {}
    for s, k in db.execute("select json_extract(payload,'$.spell'), count(*) from event where guid=? and type='cast' and t between ? and ? group by 1", (g, o, c)):
        casts[s] = k
    rows = db.execute("select spell, sum(amount), sum(overheal), sum(hits) from encounter_spell where encounter=? and guid=? and kind='heal' group by spell order by 2 desc", (e, g)).fetchall()
    tot = sum(r[1] for r in rows)
    for sp, a, oh, h in rows:
        if sp not in names: continue
        cs = sum(casts.get(x, 0) for x in castid.get(sp, []))
        if sp == 52042: cs -= casts.get('5394 (-> 1267068)', 0)
        r = ref.get(sp)
        rs = ''
        if r:
            rs = '| %4s %8.1f %8s %8s' % (r[1] if r[1] is not None else '-', r[2]/153.0/1000 if r[2] else 0, ('%.1f' % (r[3]/153.0/1000)) if r[3] else '-', ('%.0f' % (100-100*r[3]/r[2])) if r[3] and r[2] else '-')
        print('%3d %-11s %-20s %8.1f %8.1f %9.0f %5d %s' % (e, n, names[sp], a/dur/1000, (a+oh)/dur/1000, 100*oh/max(1,a+oh), h, rs))
    print('%3d %-11s %-20s %8.1f  (all heals, %.0f s)' % (e, n, 'TOTAL', tot/dur/1000, dur))
