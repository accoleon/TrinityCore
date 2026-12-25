"""Gathers begun onto 8 or more living creatures before 260 s: projected chance against what followed. python3 joint.py <archive.sqlite> ..."""
import sqlite3,json,sys
for f in sys.argv[1:]:
    c=sqlite3.connect('file:%s?mode=ro'%f,uri=True); run=c.execute('select run_id from event_row group by run_id order by count(*) desc limit 1').fetchone()[0]
    st={}; pen={}; exp=n=w=0
    for t,ty,p in c.execute("select t,type,payload from event_row where run_id=? and feature='run' and type in('keystone','keystone_penalty') order by t",(run,)):
        d=json.loads(p); i=d.get('instance_id')
        if ty=='keystone' and d['result']=='running': st.setdefault(i,(t-d['elapsed_ms'],d['holder'][-2:]))
        elif ty=='keystone_penalty': pen.setdefault(i,[]).append(t)
    for t,p in c.execute("select t,payload from event_row where run_id=? and feature='pull' and type='capacity' order by t",(run,)) :
        d=json.loads(p); i=d.get('instance_id')
        if d.get('result')!='decide' or i not in st or d.get('beside',0)<8: continue
        s=(t-st[i][0])/1000
        if s>260: continue
        dead=[round((x-st[i][0])/1000) for x in pen.get(i,[]) if 0<=x-t<=130000]
        n+=1; exp+=d['proj_death_chance']; w+=len(dead)>=4
        print(f.split('/')[-1],st[i][1],round(s,1),d['chosen'],'beside',d['beside'],'chance',round(d['proj_death_chance'],2),d['reason'],'proj_kill_s',d['proj_kill_s'],'deaths within 130 s',dead)
    print(f.split('/')[-1],'overlaps',n,'expected with a death',round(exp,2),'wiped (4+ deaths)',w)
