exec(open('arms_h.py').read().split("cs=[")[0])
import pickle
ev=[]
for a in range(0,1830,30):
    ev+=[(r.fs(e['timestamp']),e) for e in r.events('DamageDone','Friendlies',a,a+30) if e.get('sourceID')==4 and e['type']=='damage']
Oc=pickle.load(open('casts2.pkl','rb'))
for ref in('26582959','nMqTCFLx9XH31vG6#14'):
    c=[(t,e['abilityGameID']) for t,e in Oc[ref]]; av=[t for t,s in c if s==107574]; print(ref)
    for x,y in zip(av,av[1:]):
        if y-x<72: continue
        # presses of damage abilities while Avatar was ready (64 s after its last use), by 5 s
        q=[round(t-y) for t,s in c if s in(281000,12294,7384,845,1269383,1464,446035,167105) and x+64<=t<y]
        o=''
        if ref[0]=='2': 
            w=[e for t,e in ev if x+64<=t<y and e['abilityGameID'] in(12294,260798,281000,845,1)]; o=f"damage {sum(e['amount'] for t,e in ev if x+64<=t<y)/1e6:.1f} M on {len({(e['targetID'],e.get('targetInstance')) for t,e in ev if x+64<=t<y})} enemies, max health {max([e.get('maxHitPoints',0) for e in w] or [0])/1e6:.0f} M"
        print(f"  {x:.0f}->{y:.0f}: {y-x:.0f} s; {len(q)} presses while ready {q[:3]}..{q[-6:]}",o)
