from track import *
r=ref(sys.argv[1]); lo,hi=float(sys.argv[2]),float(sys.argv[3]); act,sp=r.master(); pl=r.players()
for k in ('Casts',):
  for e in r.events(k,'Friendlies',check=False):
    t=r.fs(e['timestamp'])
    if lo<=t<=hi and e.get('sourceID') in pl:
        tg=e.get('targetID')
        print(f"{t:.1f} {e['type']} {pl[e['sourceID']]['spec'][:14]} {sp.get(e['abilityGameID'])} {e['abilityGameID']} -> {act.get(tg,{}).get('name') if tg else ''}")
