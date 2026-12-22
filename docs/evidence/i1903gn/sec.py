import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903gn/tree/docs/evidence/i1903gn')
from lib import *
# which refs +20..25: spirit windows, casts by enemy spells of Spirit/Effigy, forms
for x,l in sorted(RUNS.items(),key=lambda k:-k[1]):
    if l<20: continue
    r=ref(x); act,ab=r.master(); 
    S={a for a,v in act.items() if v.get('gameID')==245855}; E={a for a,v in act.items() if v.get('gameID')==245567}
    ce=r.events("Casts","Enemies",check=False)
    c=Counter((('Spirit' if e['sourceID'] in S else 'Effigy'),e['type'],e['abilityGameID'],ab.get(e['abilityGameID'])) for e in ce if e.get('sourceID') in S|E)
    print(x,l,dict(c))
    for g in ref_g(r) if 'ref_g' in globals() else mpc.ref_gathers(r,7): print('   ',g if not hasattr(g,'__dict__') else g.__dict__)
