import sys,sqlite3,json,math; sys.path.insert(0,'.')
from phase import *
def fit(db,inst):
    s=db.execute("select started_ms from keystone_run where instance_id=? order by id desc",(inst,)).fetchone()[0]
    obs=[]
    for t,ty,p in db.execute("select t,type,payload from event_row where instance_id=? and feature='pull' and type in('route_skip','engaged') and t between ? and ? and payload like '%\"spawn_id\":11000565%'",(inst,s,s+420000)):
        d=json.loads(p); obs.append(((t-s)/1000,ty,d['x'],d['y']))
    e=next((o[0] for o in obs if o[1]=='engaged'),1e9)
    obs=[o for o in obs if o[0]<=e]
    best=min(((sum(min(8,math.dist((x,y),pat(t+k/4))) for t,_,x,y in obs)/max(1,len(obs)),k/4) for k in range(int(L*4))),default=None)
    return obs,best
if __name__=='__main__':
    db=sqlite3.connect('file:%s?mode=ro'%sys.argv[1],uri=True)
    for (i,) in db.execute("select distinct instance_id from keystone_run order by 1"):
        o,b=fit(db,i); print(i,len(o),'err %.1f phase0 %.1f'%b,[(round(t),ty[:3],round(x),round(y)) for t,ty,x,y in o][:9])
