"""off.py set: each Sentinel pull: every member's yards off the floor (radius 29) by the second, each Blizzard's Wrath tick and melee swing of the boss on it to 12 s."""
from lib import *
import sys
from floor import out
s=sys.argv[1] if len(sys.argv)>1 else 'qz'; db=con(s); a0=int(sys.argv[2]) if len(sys.argv)>2 else -14
CX,CY,R=4571.2,-5228.1,29
for k,inst in KEYS.items():
    pl=players(db,inst)
    for e,n,o,c,res in encs(db,inst):
        if 'Sentinel' not in n: continue
        print('==',s,k,res,round((c-o)/1000),'s')
        print('   sec  '+' '.join('%5d'%i for i in range(a0,7)))
        for g,sp in sorted(pl.items(),key=lambda x:x[1]):
            P=pos(db,g,o+a0*1000-3000,o+9000); row=[]
            for i in range(a0,7):
                q=at(P,o+i*1000); row.append(out(*q) if q else 0)
            h=[]
            for t,p in db.execute("select t,payload from event where run_id=2 and guid=? and feature='damage' and type='taken' and t between ? and ?",(g,o,o+12000)):
                d=json.loads(p)
                if d.get('spell')==1236289 or (d.get('source_entry')==244100 and not d.get('spell')): h.append('%s%.1f'%('W' if d.get('spell') else 'melee',(t-o)/1000))
            print('   %-5s'%sp+' '.join('%5.0f'%max(0,x) for x in row),' ',' '.join(h))
