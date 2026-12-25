import sys; src=open('/tmp/nh/logs.py').read().split('def log(r)')[0]; exec(src)
import collections
for r in sys.argv[1:]:
    x=ref(r); tank=x.by_role('tank')[0]
    try: ev=x.events('DamageTaken','Friendlies',0,260,check=False)
    except Exception as e: print(r,e); continue
    act=x.master()[0]; pl=set(p for role in ('tank','healer','dps') for p in x.by_role(role))
    dd=x.events('DamageDone','Friendlies',0,260,check=False); life=collections.defaultdict(list)
    for e in dd:
        if e.get('resourceActor')==2 and act.get(e['targetID'],{}).get('gameID') in (241816,245855,241813): life[(e['targetID'],e.get('targetInstance',0))].append(e['timestamp']/1000)
    sec=collections.Counter()
    for k,v in life.items(): sec[act[k[0]]['gameID']]+=max(v)-min(v)
    out=collections.Counter(); hits=collections.Counter()
    for e in ev:
        if e.get('targetID') in pl and e['targetID']!=tank and e.get('abilityGameID') in (1238439,1238725,1297699): out[e['abilityGameID']]+=e.get('amount',0)+0*e.get('absorbed',0); hits[e['abilityGameID']]+=1
    print(r,{n:f"{out[s]/max(1,sec[c])/1e3:.1f}k a s of one creature, {hits[s]/max(1,sec[c]):.2f} hits" for n,s,c in (('Razor Dive',1238439,241816),('Feast',1238725,245855),('Rotten',1297699,241813))}, 'creature-seconds',{k:round(v) for k,v in sec.items()})
