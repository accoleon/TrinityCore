"""One line a key: the major cooldowns begun before and after the boss's first blow.  cds.py DB RUN [UNTIL]"""
import sqlite3,sys
db=sys.argv[1]; R=int(sys.argv[2]); U=int(sys.argv[3]) if len(sys.argv)>3 else 330
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True)
nm={107574:'Avatar',121471:'ShadowBlades',1219480:'Ascendance',31884:'AvengingWrath',1236994:'Potion',1236616:'Potion',32182:'Heroism',2825:'Heroism'}
for n,(kid,inst,st) in enumerate(c.execute("select id,instance_id,started_ms from keystone_run where run_id=? order by id",(R,)).fetchall(),1):
    b=c.execute("select min(t) from damage_done where run_id=? and instance_id=? and target in (select id from unit where entry=241812) and amount+absorbed>0",(R,inst)).fetchone()[0]
    last={};out=[]
    for t,g,s in c.execute(f"select t,guid,spell from member_aura where run_id=? and instance_id=? and what=0 and spell in({','.join(map(str,nm))}) and t<? order by t",(R,inst,st+U*1000)):
        k=nm[s] if nm[s]=='Heroism' else (nm[s],g)
        if t-last.get(k,-1e12)>30000:
            rel=f"{(t-b)/1000:+.0f}" if b else '-'
            if (t-st)>180000: out.append(f"{nm[s]}@{(t-st)/1000:.0f}({rel})")
        last[k]=t
    print(f"key {n} blow {b and round((b-st)/1000)}: "+' '.join(out))
