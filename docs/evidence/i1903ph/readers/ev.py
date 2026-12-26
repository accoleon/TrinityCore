# ev.py DB RUN INST A B 'feature.type,...' [maxlen]
import sys,sqlite3,json
a=sys.argv; d=sqlite3.connect(f'file:{a[1]}?mode=ro',uri=True); st,=d.execute('select started_ms from keystone_run where run_id=? and instance_id=?',a[2:4]).fetchone()
F=[x.split('.') for x in a[6].split(',')]; N=dict(d.execute('select guid,spec from keystone_member')); w=' or '.join("(feature='%s'%s)"%(f[0],'' if len(f)<2 or f[1]=='*' else " and type='%s'"%f[1]) for f in F)
for t,g,f,ty,by,x,y,p in d.execute(f"select t,guid,feature,type,by,x,y,payload from event_row where run_id=? and instance_id=? and t between ? and ? and ({w}) order by t,id",(a[2],a[3],st+float(a[4])*1000,st+float(a[5])*1000)):
    print('%7.1f %s %s.%s/%s (%.0f,%.0f) %s'%((t-st)/1000,N.get(g,g),f,ty,by,x or 0,y or 0,p[:int(a[7]) if len(a)>7 else 300]))
