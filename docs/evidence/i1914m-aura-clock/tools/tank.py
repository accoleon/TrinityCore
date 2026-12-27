import sqlite3, statistics as st, collections
D=('s1-with','s2-without','s3-without','s4-with')
R={}
for d in D:
    db=sqlite3.connect(d+'/ev.sqlite'); cols=[c[1] for c in db.execute('pragma table_info(damage_taken)')]
    tanks={g for g,r in db.execute('select guid,role from keystone_member') if str(r).lower().startswith('t')}
    nums=[c for c in cols if c in ('damage','original','absorbed','blocked','resisted','mitigated','overkill','health','hp')]
    acc=collections.Counter(); n=0; up=collections.Counter(); span=0
    for inst,s in db.execute('select instance_id,started_ms from keystone_run').fetchall():
        for row in db.execute(f"select guid,{','.join(nums)} from damage_taken where instance_id=? and kind='melee' and t between ? and ?",(inst,s,s+250000)):
            if row[0] in tanks:
                n+=1
                for c,v in zip(nums,row[1:]): acc[c]+=v or 0
        state={}
        for t,g,c,sp,w in db.execute('select t,guid,caster,spell,what from member_aura where instance_id=? and t between ? and ? order by id',(inst,s,s+250000)):
            if g not in tanks: continue
            if w==0: state.setdefault((g,c,sp),t)
            elif w==2 and (g,c,sp) in state: up[sp]+=t-state.pop((g,c,sp))
        for (g,c,sp),t in state.items(): up[sp]+=s+250000-t
    R[d]=({k:v/n for k,v in acc.items()}, n/14, {k:v/14/250000 for k,v in up.items()})
print('tank melee hits: rows a key and mean per row')
for d in D: print(f'  {d:<12}{R[d][1]:8.1f}  '+'  '.join(f'{k}={v:.0f}' for k,v in R[d][0].items()))
print('tank aura uptime (share of 250 s), spells whose mean with and without differ by more than 0.03 and more than the spread')
u=[R[d][2] for d in D]
for sp in sorted(set().union(*u)):
    v=[x.get(sp,0) for x in u]; w=(v[0]+v[3])/2; b=(v[1]+v[2])/2
    if abs(w-b)>0.03 and abs(w-b)>max(abs(v[0]-v[3]),abs(v[1]-v[2])): print(f'  {sp:>8} '+' '.join(f'{x:6.3f}' for x in v))
