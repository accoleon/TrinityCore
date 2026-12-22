"""kicks.py DB:RUN SUFFIX..: enemy casts begun, completed and stopped by caster and spell, pooled over the parties, in the stretch"""
import sys; from heart import *
B=C.Counter(); E=C.Counter(); K=C.Counter(); n=0
SPN={1246687:'Lightning Bolt',1297778:'Arc Lightning',1246847:'Shoot',1296722:'Earthquake'}
for s in sys.argv[2:]:
    try: P=party(s)
    except StopIteration: continue
    if not P: continue
    n+=1; seen=set()
    for t,ty,p in c.execute("select t,type,payload from event where run_id=? and feature='timeline' and type in('enemy_cast_begin','enemy_cast') and t between ? and ?",(r,P['T'],P['end'])):
        d=json.loads(p)
        if d.get('instance_id')!=P['inst']: continue
        e=d['caster_entry']; sp=d['spell']; (B if ty=='enemy_cast_begin' else E)[(NM.get(e,e),SPN.get(sp,sp))+((d.get('result'),) if d.get('result') else ())]+=1
    for t,m,f,ty,d,x,y in rows(P,['rotation']):
        if f=='rotation' and ty=='interrupt_outcome': K[(d.get('result') or d.get('outcome'))]+=1
print(n,'parties'); print('begun',B.most_common(14)); print('ended',E.most_common(24)); print('interrupt outcomes',K.most_common(12))
