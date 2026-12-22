from lib import *
for x,lv in sorted(RUNS.items(),key=lambda k:-k[1]):
    if lv<20: continue
    r=ref(x); act,ab=r.master(); pl=r.players()
    for typ,side in(("Dispels","Friendlies"),("Dispels","Enemies"),("Buffs","Enemies")):
        try:
            ev=[e for e in r.events(typ,side,check=False)]
        except Exception as ex: print(x,typ,side,'none',str(ex)[:60]); continue
        if typ=='Dispels': print(x,lv,side,Counter((pl.get(e.get('sourceID'),{}).get('spec'),ab.get(e.get('abilityGameID')),ab.get(e.get('extraAbilityGameID'))) for e in ev if e['type']=='dispel').most_common(12))
        else: print(x,lv,'Buffs Enemies',len(ev),Counter((e['type'],ab.get(e.get('abilityGameID'))) for e in ev if 'Wrath' in str(ab.get(e.get('abilityGameID')))).most_common(5))
