import sqlite3,pickle,json,collections as C,sys
D=pickle.load(open('/tmp/nx/no.pkl','rb')); O=pickle.load(open('/tmp/nx/dk.pkl','rb'))
c=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/no.sqlite?mode=ro&immutable=1',uri=True)
for s,lo,hi in (('ba',960,1040),('bb',1015,1070),('bc',1020,1058),('bb',440,472),('aa',270,295),('aa',725,756)):
    k=next(k for k in D if k.endswith(' '+s)); v=D[k]; g=v['guid']; L=[]
    f=lambda t:(t-v['start'])/1000
    for e in O[g]:
        if lo<=f(e[0])<=hi and e[2]=='damage' and e[3]=='taken' and 'Territorial' in e[4]:
            d=json.loads(e[4]); L.append((f(e[0]),'M%s'%d['source_guid'][-3:],d['outcome'],'clean %dk'%(d['clean']/1e3) if d.get('clean') else '','lost %.0f%%'%(100*d['health_removed']/d['max_hp']),'hp %.0f%%'%(100*d['hp']/d['max_hp']),d['taken_auras']))
    for m in range(g,g+5):
        for t,ty,p in c.execute("select t,type,payload from event indexed by event_guid_t where guid=? and t between ? and ?",(m,v['start']+lo*1000,v['start']+hi*1000)):
            if ty=='done' and '"killed":true' in p and ('241809' in p or '241808' in p): d=json.loads(p); L.append((f(t),'   KILLED',d['target'],d['target_guid'][-3:]))
            if ty in('cast_verified',) and '"spell":5938' in p: L.append((f(t),'   SHIV',json.loads(p)['target']))
            if ty=='taken' and '"killed":true' in p: L.append((f(t),'   DEATH of member',m-g,json.loads(p)['source'],json.loads(p)['spell']))
    print('\n##',k,lo)
    for x in sorted(L,key=lambda x:x[0]): print('%.1f'%x[0],*x[1:])
