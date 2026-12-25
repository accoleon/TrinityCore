import sqlite3,json,sys,collections as C
db=sys.argv[1] if len(sys.argv)>1 and sys.argv[1].endswith('sqlite') else '/home/accoleon/wowmidnight-runtime/evidence/i1903ny/work/ny.sqlite'
c=sqlite3.connect('file:%s?mode=ro'%db,uri=True)
def keys(route='24460440'):
    out=[]
    for i,inst,rid,s,party,rt in c.execute("select id,instance_id,run_id,started_ms,party,route from keystone_run order by id"):
        if route and route not in str(rt): continue
        M={g:(n,sp,ro) for g,n,sp,ro in c.execute("select guid,name,spec,role from keystone_member where keystone_run=?",(i,))}
        out.append(dict(name=sorted(m[0] for m in M.values())[0][-2:],inst=inst,run=rid,s=s,M=M,rt=rt))
    return out
def ev(k,types,a=0,b=130,g=None,feature=None):
    q="select t,guid,feature,type,by,payload,x,y from event_row where run_id=? and instance_id=? and t between ? and ? and type in (%s)"%','.join("'%s'"%t for t in types)
    if g: q+=" and guid=%d"%g
    if feature: q+=" and feature='%s'"%feature
    return [((t-k['s'])/1000,gg,f,ty,by,json.loads(p),x,y) for t,gg,f,ty,by,p,x,y in c.execute(q+" order by t,id",(k['run'],k['inst'],k['s']+int(a*1000),k['s']+int(b*1000)))]
