"""Armaments a paladin gave by its own cast and by Divine Inspiration over a whole logged run."""
import sys,collections
sys.argv=['x']; exec(open('/tmp/nh/logs.py').read().split('def log(r)')[0])
for r in '27677950 24953478 24460440 23351536 26582959 26976463 27177711 26019547 22980036'.split():
    try: x=ref(r)
    except Exception as e: print(r,e); continue
    for w in x.by_role('tank')+x.by_role('healer'):
        C=x.events('Casts','Friendlies',-10,1700,check=False); B=x.events('Buffs','Friendlies',-5,1700,check=False)
        c=[x.fs(e['timestamp']) for e in C if e['type']=='cast' and e['sourceID']==w and e['abilityGameID'] in(432459,432472)]
        a=sorted({(round(x.fs(e['timestamp']),1),e['abilityGameID']) for e in B if e['type'] in('applybuff','refreshbuff') and e['sourceID']==w and e['abilityGameID'] in(432496,432502)})
        if not a: continue
        ev=[]
        for t,s in a:
            if not ev or t-ev[-1][0]>.35 or s!=ev[-1][1]: ev.append((t,s))
        own=sum(any(abs(t-q)<.6 for q in c) for t,s in ev); d=[e['timestamp'] for e in x.events('DamageDone','Friendlies',0,1700,check=False) if e['sourceID']==w]
        act=len({int(v//1000) for v in d})
        print(r,'tank' if w in x.by_role('tank') else 'healer','casts',len(c),'grants',len(ev),'by cast',own,'other',len(ev)-own,'active s',act,'per active minute %.2f'%((len(ev)-own)/(act/60)))
