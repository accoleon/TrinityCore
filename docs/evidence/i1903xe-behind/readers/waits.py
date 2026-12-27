"""waits.py SET...: the new orders as their rows say: every wait of the tank for a held member (`held_wait`), the next pulls kept (`member_held`), and the healer's walks to a held member (`reaches`)."""
import sys,sqlite3,json,base
for d in sys.argv[1:]:
    c=sqlite3.connect(f'file:{base.W}{d}/{d}.sqlite?mode=ro',uri=True)
    ks=c.execute('select id,run_id,instance_id,started_ms,coalesce(ended_ms,started_ms+2100000) from keystone_run order by id').fetchall()
    for k,run,ins,s,e in ks:
        nm=[n for n, in c.execute('select name from keystone_member where keystone_run=?',(k,))];lab=nm[0][-2:]
        for t,f,ty,p in c.execute("select t,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and (payload like '%held_wait%' or payload like '%member_held%' or payload like '%\"reaches\":true%' or payload like '%\"reaches\":1%') order by t",(run,ins,s,e)):
            print(lab,round((t-s)/1000,1),f,ty,p[:420])
