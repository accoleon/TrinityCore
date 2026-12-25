import sqlite3,json,sys
db,inst,lo,hi=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
q=sqlite3.connect(f"file:{db}?mode=ro",uri=True)
kr,s0=q.execute("select id,started_ms from keystone_run where instance_id=? order by id desc limit 1",(inst,)).fetchone()
tank=[g for g,sp in q.execute("select guid,spec from keystone_member where keystone_run=?",(kr,)) if sp in(250,104,268)][0]
R=lambda d,k=None:{a:(round(v,1) if isinstance(v,float) else v) for a,v in d.items() if (k is None or a in k)}
for t,ty,f,p in q.execute("select t,type,feature,payload from event_row where guid=? and t between ? and ? and (type in('stand','stand_pack') or feature='avoid') order by t,id",(tank,s0+int(lo*1000),s0+int(hi*1000))):
    d=json.loads(p); T="%.1f"%((t-s0)/1000)
    if ty=='stand': print(T,'STAND',R({k:v for k,v in d.items() if k not in('group','instance_id','chain','seconds')}))
    elif ty=='stand_pack': print(T,'pack',round(d['tank_x'],1),round(d['tank_y'],1),R(d,('fighting','near','anchor','gate','stack_x','stack_y','in_ground','step','cast_holds','tank_motion')))
    else: print(T,f,ty,R(d,('what','why','spell','name','spell_name','radius','reason','outcome','kind')))
