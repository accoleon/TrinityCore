# p12.py NAME DB : every keystone party: route pull 12 dead -> The Hoardmonger pulled, carry on or off, deaths and wipes between
import sqlite3,sys,json,collections as C
name,db=sys.argv[1:3]; c=sqlite3.connect(f"file:{db}?mode=ro",uri=True,timeout=60)
P12={11000594,11000603,11000600,11000601}; P1314={11000564,11000562,11000592,11000551,11000567,11000557}
names=dict(c.execute("select guid,name from bot"))
ks=[(r,t,g,json.loads(p)) for r,t,g,p in c.execute("select run_id,t,guid,payload from event where feature='run' and type='keystone' order by t")]
for run,t0,g,d in ks:
    if d.get('result')!='running' or d.get('level',0)<15 or g not in names: continue
    s=names[g][-2:]; mem=[k for k,n in names.items() if n and n[-2:]==s]; q=",".join(map(str,mem)); inst=d.get('instance_id')
    ev=[((t-t0)/1000,g,f+'.'+ty,json.loads(p)) for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in ({q}) and t>=? and t<=? and (feature='pull' and type in('kill','carry','route_pull') or feature='wipe' or feature='death' and type='died' or feature='gate' and type='done') order by t",(run,t0,t0+2400000))]
    enc=[((o-t0)/1000,((e or o)-t0)/1000,r) for o,e,r in c.execute("select opened_ms,ended_ms,result from encounter where run_id=? and instance_id=? and name='The Hoardmonger' and opened_ms>? order by opened_ms",(run,inst,t0))]
    k=[a for a,_,x,p in ev if x=='pull.kill' and p.get('spawn_id') in P12]
    if len(k)<3 or not enc: continue
    k2=[a for a,_,x,p in ev if x=='pull.kill' and p.get('spawn_id') in P1314 ]
    a,b=max(z for z in k if z<enc[0][0]) if any(z<enc[0][0] for z in k) else None,enc[0][0]
    if a is None: continue
    car=[p for t,_,x,p in ev if x=='pull.carry']
    on='off' if any(p['result']=='off' for p in car) else ('gather' if any(x=='pull.carry' and p['result']=='gather' and t<b for t,_,x,p in ev) else 'on,none')
    dth=[t for t,_,x,p in ev if x=='death.died' and a-1<=t<b]
    wp=[]
    for t,_,x,p in ev:
        if x=='wipe.wipe' and p.get('result')=='detected' and a-1<=t<b and (not wp or t-wp[-1]>20): wp.append(t)
    gd=[t for t,_,x,p in ev if x=='gate.done' and t<=b+1]
    print(json.dumps(dict(arch=name,p=s,lv=d['level'],carry=on,p12=round(a),boss=round(b),sec=round(b-a),deaths=len(dth),wipes=len(wp),killed1314=sum(1 for z in k2 if z<b),gate=round(gd[0]) if gd else None,res=enc[0][2],dur=round(enc[0][1]-enc[0][0]),kills=sum(e[2]=='kill' for e in enc))))
