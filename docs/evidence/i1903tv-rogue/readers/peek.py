from sh import *
import json
for run in "22537757 22759760 22980036 23320902 23351536 24460440 24953478 26019547 26582959 26968381 26976463 27177711 27217303 27263458 27596246 27648502 27677950 27681167 27700909 27702609".split():
    try: r=ref(run); pl=r.players()
    except BaseException as x: print(run,'no',repr(x)[:80]); continue
    print(run,[p['spec'] for p in pl.values()])
r=ref('22980036');pl=r.players();g=next(a for a,p in pl.items() if 'Subtl' in p['spec'])
n=0
for e in r.events('Casts','Friendlies',60,90,check=False):
    if e.get('sourceID')==g and e['type']=='cast':
        print(json.dumps(e));n+=1
        if n>3: break
print({d for d in ()});print([m for m in dir(r) if m[0]!='_'])
