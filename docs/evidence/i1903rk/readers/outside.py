"""outside.py set: the creatures fought beside the Sentinel: where they stand to 60 s in (yards past the blizzard's edge, from the takers' damage rows' places is not known, so the tank's stand_pack distances) and the party's melee damage on them by 5 s."""
from lib import *
import sys
db=con(sys.argv[1])
for k,inst in KEYS.items():
    pl=players(db,inst)
    for e,n,o,c,res in encs(db,inst):
        if 'Sentinel' not in n: continue
        dm=C.defaultdict(lambda:C.Counter()); last={}
        for g,q in pl.items():
            for t,p in db.execute("select t,payload from event where run_id=2 and guid=? and feature='damage' and type='done' and t between ? and ?",(g,o,o+90000)):
                d=json.loads(p)
                ent=d.get('target_entry'); 
                if ent in (241872,241874,250478): dm[ent][q]+=d.get('amount',0) or 0; last[(ent,d.get('target_guid'))]=(t-o)/1000
        print(k,{a:{q:round(v/1e6,1) for q,v in b.items()} for a,b in dm.items()},{str(a):round(b) for a,b in last.items()})
