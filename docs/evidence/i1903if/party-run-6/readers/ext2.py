# event archive to pickle: ext.py <sqlite> <run_id> <out.pkl>
import sqlite3,json,pickle,sys,collections as C
src,run,dst=sys.argv[1],int(sys.argv[2]),sys.argv[3]
c=sqlite3.connect("file:%s?mode=ro"%src,uri=True)
names=dict(c.execute("select guid,name from bot"))
want={('Group','pull'),('Travel','steer'),('Movement','owner'),('Group','follow'),('Combat','encounter'),('Combat','spacing'),('Combat','target'),('Combat','death'),('Group','lead'),('Group','controller'),('Combat','avoid'),('Group','run'),('Group','recovery'),('Combat','timeline'),('Combat','rotation'),('Group','gate'),('Travel','carry'),('Group','way'),('Group','boon'),('Combat','shelter'),('Dungeon','shelter')}
rows=[]
for t,g,s,f,ty,x,y,z,p in c.execute("select t,guid,subsystem,feature,type,x,y,z,payload from event where run_id=%d and map=2825 order by t,id"%run):
    if (s,f) in want or (f=='damage' and ty in('done','taken')):
        if f=='damage' or ty in('cast_verified','aura'):
            d=json.loads(p);d={k:d[k] for k in d if k in('target_guid','source_guid','target_entry','source_entry','spell','spell_id','spell_name','pet','source','amount','name')}
        else:d=json.loads(p)
        rows.append((t,g,f+'.'+ty,x,y,z,d))
pickle.dump((names,rows),open(dst,'wb'));print(len(rows))
