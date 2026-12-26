"""supplies.py LOG...: every event of Carrying Supplies 1239428 (gained at a counted offering), the gather casts, their interruptions, and what the member did meanwhile."""
from track import *
A={1239001:'berries',1239300:'apples',1239428:'SUPPLIES',1239490:'place',1239040:'fish',1239227:'fish'}
for rid in sys.argv[1:]:
    try: r=ref(rid); act,sp=r.master(); pl=r.players()
    except Exception as e: print(rid,'ERR',str(e)[:90]); continue
    boss=min((r.fs(e['timestamp']) for e in r.events('DamageDone','Friendlies',check=False) if act.get(e.get('targetID'),{}).get('name')=='The Hoardmonger'),default=0)
    out=set()
    for k in('Casts','Debuffs','Buffs','Interrupts'):
        try: ev=list(r.events(k,'Friendlies',check=False))
        except Exception as e: print(rid,k,'not stored',str(e)[:60]); continue
        for e in ev:
            t=r.fs(e['timestamp']); a=e.get('abilityGameID')
            if a not in A or a==1239490 or t>boss+5: continue
            who=e.get('targetID') if a==1239428 else e.get('sourceID')
            out.add((round(t,1),pl.get(who,{}).get('spec','?')[:12],A[a],e['type'],e.get('stack','')))
    print(f"== {rid} boss {boss:.0f}: "+'; '.join(' '.join(map(str,x)) for x in sorted(out,key=str) if 1) if 0 else f"== {rid} boss {boss:.0f}: "+'; '.join(' '.join(map(str,x)) for x in sorted(out,key=lambda x:x[0])))
