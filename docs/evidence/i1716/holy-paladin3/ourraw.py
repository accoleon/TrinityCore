import sqlite3, sys
db, enc, name = sys.argv[1], int(sys.argv[2]), sys.argv[3]
con = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
cols=[r[1] for r in con.execute('pragma table_info(encounter_spell)')]
e = con.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone(); dur=(e[1]-e[0])/1000
g = con.execute('select guid from encounter_player where encounter=? and name=?', (enc, name)).fetchone()[0]
q='select spell, kind, sum(amount), sum(overheal), sum(hits), 0 from encounter_spell where encounter=? and guid=? group by spell, kind order by 3 desc'
tot=0
for sp,k,a,o,h,c in con.execute(q,(enc,g)):
    if k not in ('heal','absorb'): 
        print(f"{sp:>8} {k:7} dmg {a/dur/1000:7.1f} k/s hits {h} casts {c}"); continue
    raw=(a or 0)+(o or 0); tot+=raw
    print(f"{sp:>8} {k:7} raw {raw/dur/1000:7.1f} k/s eff {a/dur/1000:6.1f} hits {h} casts {c}")
print('dur',dur,'total raw',tot/dur/1000)
