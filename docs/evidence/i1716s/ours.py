import sqlite3,sys
db,enc=sys.argv[1],int(sys.argv[2])
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
o,e=c.execute('select opened_ms,ended_ms from encounter where id=?',(enc,)).fetchone(); dur=(e-o)/1000
g,name=c.execute("select guid,name from encounter_player where encounter=? and spec=256",(enc,)).fetchone()
up,apps=c.execute('select sum(uptime_ms)/1000.0,sum(applications) from encounter_aura where encounter=? and spell=194384 and source_guid=?',(enc,g)).fetchone()
self_up=c.execute('select uptime_ms/1000.0 from encounter_aura where encounter=? and spell=194384 and guid=? and source_guid=?',(enc,g,g)).fetchone()
row=lambda sp,k: c.execute('select coalesce(sum(amount),0),coalesce(sum(hits),0),coalesce(sum(overheal),0) from encounter_spell where encounter=? and guid=? and spell=? and kind=?',(enc,g,sp,k)).fetchone()
ah=row(81751,'heal')
dmg=c.execute("select sum(amount),sum(hits) from encounter_spell where encounter=? and guid=? and kind='damage'",(enc,g)).fetchone()
heal=c.execute("select sum(amount) from encounter_spell where encounter=? and guid=? and kind in ('heal','absorb')",(enc,g)).fetchone()[0]
print(f"encounter {enc} {name} {dur:.1f}s")
print(f"  Atonement target-seconds {up or 0:.0f} -> mean targets {(up or 0)/dur:.2f}; applications {apps}; on the priest itself {(self_up[0] if self_up else 0)/dur*100:.1f}% of the time")
print(f"  Atonement heals {ah[1]} effective {ah[0]} ({ah[0]/max(ah[1],1):.0f}/heal, overheal {ah[2]/max(ah[0]+ah[2],1)*100:.1f}%), share of healing {ah[0]/heal*100:.1f}%")
print(f"  priest damage {dmg[0]} in {dmg[1]} hits ({dmg[0]/dur/1000:.1f} k/s); Atonement heals per damage hit {ah[1]/dmg[1]:.2f}; healing+absorb {heal/dur/1000:.1f} k/s")
for sp,n in ((17,'Power Word: Shield'),(1253593,'Void Shield'),(194509,'Power Word: Radiance'),(47540,'Penance'),(186263,'Shadow Mend'),(2061,'Flash Heal'),(585,'Smite'),(8092,'Mind Blast'),(32379,'Shadow Word: Death'),(589,'Shadow Word: Pain'),(472433,'Evangelism')):
    r=row(sp,'cast'); print(f"  {n:22s} casts {r[1]:3d}  {r[1]/dur*60:5.2f}/min")
