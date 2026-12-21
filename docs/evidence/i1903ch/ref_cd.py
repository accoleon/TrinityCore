import sys; sys.path.insert(0, "/home/accoleon/wowmidnight/docs/evidence/i1903-survival24")
import wcl
W = (wcl.FIGHT_START, wcl.FIGHT_START + 75000)
c, _ = wcl.events("Casts", "Friendlies", W, extra_ok=True)
N = {1241059: 'CI', 115399: 'BoB', 119582: 'PB', 132578: 'Niu', 115203: 'Fort', 322101: 'EH', 123986: 'ChiB', 121253: 'KS', 100780: 'TP', 205523: 'BoK', 115181: 'BoF', 107428: 'RSK', 322729: 'SCK'}
print(" ".join(f"{N[e['abilityGameID']]}@{(e['timestamp']-wcl.FIGHT_START)/1000-31:.1f}" for e in c if e.get('sourceID') == 1 and e['type'] == 'cast' and e.get('abilityGameID') in N))
