"""stall.py SET...: per party 1000 ms and more between two consecutive rows of member_sample, damage_taken and damage_done; the deaths within 6 s after one."""
import sys,sqlite3,base
for d in sys.argv[1:]:
    c=sqlite3.connect(f'file:{base.W}{d}/{d}.sqlite?mode=ro',uri=True);tot=0
    for k,run,ins,s,e in c.execute('select id,run_id,instance_id,started_ms,coalesce(ended_ms,started_ms+2100000) from keystone_run order by id').fetchall():
        M=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,)));G=','.join(map(str,M));T=[]
        for t in('member_sample','damage_taken','damage_done'): T+=[x for x, in c.execute(f'select t from {t} where run_id=? and guid in ({G}) and t between ? and ?',(run,s,e))]
        T=sorted(set(T));gaps=[(a,b-a) for a,b in zip(T,T[1:]) if b-a>=1000];tot+=len(gaps)
        dead=[(round((t-s)/1000,1),M[g]) for t,g in c.execute(f"select t,guid from event_row where run_id=? and feature='death' and type='died' and guid in ({G})",(run,)) if any(0<=t-(a+g_)<=6000 or a<=t<=a+g_ for a,g_ in gaps)]
        if gaps: print(d,next(iter(M.values()))[-2:],'stalls',len(gaps),[(round((a-s)/1000,1),g) for a,g in gaps][:8],'deaths after one',dead)
    print(d,'stalls in all',tot)
