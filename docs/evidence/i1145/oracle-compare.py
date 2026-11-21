# oracle: block rows vs independent expected shares (aura-272 multiplier from stacks of 386029 x 5%, ShieldBlock from DB2)
import sqlite3,json,sys,collections
db=sqlite3.connect('file:'+sys.argv[1]+'?mode=ro',uri=True)
name=sys.argv[2]; SB=float(sys.argv[3]); runmin=int(sys.argv[4])
AC={30:361.0,31:366.0,32:371.0,29:356.0,33:377.0,34:382.0,28:352.0,27:347.0,26:343.0,25:339.0,24:335.0,35:388.0}
rows=db.execute("select payload from event e join bot b using(guid) where b.name=? and e.run_id>=? and type='taken' and json_extract(payload,'$.outcome')='block'",(name,runmin)).fetchall()
tot=collections.Counter()
for (p,) in rows:
    d=json.loads(p); o,b=d['original'],d['blocked']
    if d['kind']=='spell': o=o+b
    if o<=0: continue
    ok=False
    for stacks in range(0,6):
        mult=1+0.05*stacks
        for lv,ac in AC.items():
            for crit in (0,1):
                bv=SB*mult; s=bv/(bv+ac)
                if crit: s=min(2*s,0.85)
                if abs(b-int(o*s))<=1: ok=True
    tot[(d['kind'],ok,b>0)]+=1
print(name,dict(tot))
