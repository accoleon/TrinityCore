import sqlite3, collections
D=('s1-with','s2-without','s3-without','s4-with')
A={}
for d in D:
    db=sqlite3.connect(d+'/ev.sqlite')
    tanks={g for g,r in db.execute('select guid,role from keystone_member') if str(r).lower().startswith('t')}
    acc=collections.Counter(); n=0; out=collections.Counter(); au=collections.Counter()
    for inst,s in db.execute('select instance_id,started_ms from keystone_run').fetchall():
        for g,o,dm,am,ar,vd,pa,do,ta,abso,dmg,orig in db.execute("select guid,outcome,damage_mult,armor,armor,vers_dr,parry_pct,dodge_pct,taken_auras,absorbed,damage,original from damage_taken where instance_id=? and kind='melee' and t between ? and ?",(inst,s,s+250000)):
            if g not in tanks: continue
            n+=1; out[o]+=1
            for k,v in (('damage_mult',dm),('armor',ar),('vers_dr',vd),('parry',pa),('dodge',do)): acc[k]+=v or 0
            for x in str(ta or '').replace(';',',').split(','):
                if x: au[x]+=1
    A[d]=(n,{k:v/n for k,v in acc.items()},{k:v/n for k,v in out.items()},{k:v/n for k,v in au.items()})
for d in D:
    n,a,o,au=A[d]; print(d,n,{k:round(v,1) for k,v in a.items()},{str(k):round(v,3) for k,v in o.items()})
print('taken_auras, share of hits (differences over 0.02)')
for k in sorted(set().union(*[A[d][3] for d in D])):
    v=[A[d][3].get(k,0) for d in D]
    if abs((v[0]+v[3])-(v[1]+v[2]))/2>0.02: print(f'  {k:>20}',' '.join(f'{x:6.3f}' for x in v))
