#!/usr/bin/env python3
"""Direct heal casts (Healing Wave, Chain Heal, Riptide, Unleash Life) of the Restoration Shaman by target (tank, self, damage
dealers) over 30 s from each party's first stand, its projected-band picks on the tank and how many at 90% health or more, and
its healing on itself per second while alive. Usage: heal_targets.py DB RUN SUFFIX..."""
import sqlite3,json,sys,collections
db=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2])
inv={n:g for g,n in db.execute("select guid,name from bot")}
tot=collections.Counter(); hi=0; n=0; selfheal=0; secs=0
for suf in sys.argv[3:]:
    tank=inv.get('Viadok'+suf); h=inv.get('Kukokarn'+suf)
    st=db.execute("SELECT t FROM event WHERE run_id=? AND guid=? AND feature='pull' AND type='chain' AND json_extract(payload,'$.result')='stand' ORDER BY t LIMIT 1",(run,tank)).fetchone()
    if not st: continue
    t0=st[0]; t1=t0+30000
    for (p,) in db.execute("select payload from event where run_id=? and guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and t between ? and ?",(run,h,t0,t1)):
        d=json.loads(p)
        if d.get('spell') in (77472,1064,61295,73685) and d.get('target'):
            role='tank' if d['target'].startswith('Viadok') else ('self' if d['target'].startswith('Kuko') else 'dps')
            tot[role]+=1
            if role=='tank' and d.get('hp_from') and d.get('why')!='cancelled_by_core':
                pass
    hd=db.execute("select min(t) from event where run_id=? and guid=? and feature='death' and type='died' and t>=?",(run,h,t0)).fetchone()[0] or t1
    e=min(hd,t1); secs+=(e-t0)/1000
    for (p,) in db.execute("select payload from event where run_id=? and guid=? and feature='heal' and type='done' and t between ? and ?",(run,h,t0,e)):
        d=json.loads(p)
        if d.get('target','').startswith('Kuko'): selfheal+=d.get('effective') or 0
    for (p,) in db.execute("select payload from event where run_id=? and guid=? and feature='heal' and type='cast' and t between ? and ?",(run,h,t0,t1)):
        d=json.loads(p)
        if d.get('target','').startswith('Viadok'):
            n+=1; hi+= (d.get('now_pct') or 0)>=90
print('direct heal casts by target', dict(tot), '| heal picks on tank', n, 'at >=90%', hi, '| healer self-heal k/s while alive', round(selfheal/max(1,secs)/1000))
