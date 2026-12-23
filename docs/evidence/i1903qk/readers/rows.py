from pulls import *
import sys
want=sys.argv[1]; insts=set(map(int,sys.argv[2].split(','))); a=int(sys.argv[3]); b=int(sys.argv[4]); boss=sys.argv[5] if len(sys.argv)>5 else 'Sentinel of Winter'
skip={'group','instance','instance_id','chain','party','key_level','queue','bot'}
for s,r,db,e,pl in load():
    if s!=want or e[1] is None or e[2]!=boss: continue
    ids=sorted({x[1] for x in []})
    inst=e[1]
    if inst not in insts: continue
    nm={g:n for g,n,_,_ in pl}; t0=e[3]
    print('=====',s,inst,e[5],nm)
    for t,g,f,ty,p,x,y in db.execute("select t,guid,feature,type,payload,x,y from event where run_id=? and subsystem='Group' and feature='pull' and t between ? and ? order by t",(r,t0+a*1000,t0+b*1000)):
        d=json.loads(p)
        if g not in nm : continue
        if ty in('order','stand_pack','engaged'): continue
        d={k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k not in skip}
        print(f"{(t-t0)/1000:6.1f} {nm[g][:8]} {ty} ({x and round(x)},{y and round(y)}) {json.dumps(d)[:420]}")
