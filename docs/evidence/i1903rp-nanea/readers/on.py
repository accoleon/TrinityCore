"""What members deal in a window: INST FROM TO [name-part]. Damage to any target, positions, health and patches."""
import sqlite3,sys,collections as C,math,bisect,subprocess
f,i,a,b=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]); who=sys.argv[5] if len(sys.argv)>5 else ''
d=sqlite3.connect(f'file:{f}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
k,s0=d.execute('select id,started_ms from keystone_run where instance_id=? order by run_id desc',(i,)).fetchone()
mem={g:n for g,n in d.execute('select guid,name from keystone_member where keystone_run=?',(k,)) if who in n}
ent={u:(e,l,n) for u,e,n,l in d.execute('select id,entry,name,low from unit')}
R=[]
import json
nm={}
for sp,p in d.execute("select json_extract(payload,'$.spell'),max(json_extract(payload,'$.name')) from event_row where feature='rotation' and type='cast' group by 1"): nm[sp]=p
for t,g,sp,tg,am,kd,src in d.execute('select t,guid,spell,target,amount,kind,source from damage_done where instance_id=? and t between ? and ? order by t',(i,s0+a*1000,s0+b*1000)):
    if g in mem and am: R.append((t,f"{mem[g][:9]} DMG {nm.get(sp,sp)} {'pet' if src else ''} -> {ent[tg][2][:14]}#{ent[tg][1]} {am//1000}k"))
for t,g,x,y,h,mh,fl,sp,tg in d.execute('select t,guid,x,y,hp,max_hp,flags,spell,target from member_sample where instance_id=? and t between ? and ? order by t',(i,s0+a*1000,s0+b*1000)):
    if g in mem and who: R.append((t,f"        at {x/100:.0f},{y/100:.0f} hp {100*h//mh}% fl {fl} cast {sp} tgt {ent.get(tg,(0,0,''))[1]}"))
for t,g,ft,ty,p in d.execute("select t,guid,feature,type,payload from event_row where instance_id=? and t between ? and ? and guid in (%s)"%','.join(map(str,mem)),(i,s0+a*1000,s0+b*1000)):
    if who and (ft,ty) not in(('metrics','aura'),('steer','leg'),('owner','claim'),('owner','release')): R.append((t,f"   .. {ft}.{ty} {p[:230]}"))
for t,x in sorted(R,key=lambda z:z[0]): print('%.2f'%((t-s0)/1e3),x)
