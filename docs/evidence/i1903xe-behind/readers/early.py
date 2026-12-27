import sys,sqlite3,json,base,collections as C
"""early.py SET [LABEL]: per party the times of its first blow, first pull orders and the leftover refusals before the ridge."""
for d in sys.argv[1].split(','):
    c=sqlite3.connect(f'file:{base.W}{d}/{d}.sqlite?mode=ro',uri=True);S={x['label']:x for x in base.keys(d)}
    for k,run,ins,s,e in c.execute('select id,run_id,instance_id,started_ms,coalesce(ended_ms,started_ms+2100000) from keystone_run order by id').fetchall():
        M=[g for g, in c.execute('select guid from keystone_member where keystone_run=?',(k,))];lab=[n for n, in c.execute('select name from keystone_member where keystone_run=?',(k,))][0][-2:]
        if len(sys.argv)>2 and lab not in sys.argv[2].split(','): continue
        fr=S[lab]['from'] if lab in S else 999
        G=','.join(map(str,M));b=[(t-s)/1000 for t, in c.execute(f'select t from damage_done where run_id=? and guid in ({G}) and t between ? and ? order by t',(run,s,e))]
        gaps=[(round(x),round(y-x)) for x,y in zip([0]+b,b) if y-x>8 and x<fr+5]
        n=C.Counter();t0=[]
        for t,f,ty,p in c.execute("select t,feature,type,payload from event_row where run_id=? and instance_id=? and t between ? and ? and feature='pull' order by t",(run,ins,s,s+int(fr*1000))):
            p=json.loads(p);n[ty,p.get('result'),p.get('why')]+=1
            if len(sys.argv)>2: print('   ',round((t-s)/1000,1),ty,{x:y for x,y in p.items() if x in('result','why','name','reason','wait','creatures')})
        print(d,lab,'ridge',round(fr),'no blow for',gaps,'refused',{x[2]:y for x,y in n.items() if x[1]=='refused'})
