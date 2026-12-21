import sys; sys.path.insert(0, "/home/accoleon/wowmidnight/docs/evidence/i1903-survival24")
import wcl
W = (wcl.FIGHT_START + 25000, wcl.FIGHT_START + 80000)
d, _ = wcl.events("DamageDone", "Friendlies", W, extra_ok=True)
c, _ = wcl.events("Casts", "Friendlies", W, extra_ok=True)
ev = [(e['timestamp'], 'CAST', e['abilityGameID'], '') for e in c if e.get('sourceID')==1 and e.get('abilityGameID') in (123986,) ]
ev += [(e['timestamp'], 'hit', e.get('targetID'), e.get('amount',0)) for e in d if e.get('sourceID')==1 and e.get('abilityGameID')==148135]
for t,k,a,b in sorted(ev): print(f"{(t-wcl.FIGHT_START)/1000-31:6.2f} {k} {a} {b}")
