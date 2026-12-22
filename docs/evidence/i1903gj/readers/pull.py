#!/usr/bin/env python3
"""Sentinel of Winter pulls: cores (first seen, killed, damage by member), Winter's Shroud casts and their end, touches, damage taken by spell, boss health at deaths.
usage: pull.py DB RUN"""
import sqlite3,json,sys,collections
c=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); R=int(sys.argv[2])
names=dict(c.execute("select guid,name from bot")); now=c.execute("select max(t) from event where run_id=?",(R,)).fetchone()[0]
for eid,inst,o,e,res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and name like '%Sentinel%' order by opened_ms",(R,)).fetchall():
    e=e or now; m=[g for (g,) in c.execute("select distinct guid from event where run_id=? and feature='run' and type='keystone' and json_extract(payload,'$.instance_id')=?",(R,inst))]
    s=names[m[0]][-2:]; m=[g for g,n in names.items() if n.endswith(s) and n[:4] in("Viad","Kuko","Tufl","Tret","Saed")]; q=",".join(map(str,m))
    C={};take=collections.Counter();n=collections.Counter();boss=[]
    for t,g,ty,p in c.execute(f"select t,guid,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='damage' and type in('done','white','pet_white','taken')",(R,o,e)):
        d=json.loads(p)
        if ty=='taken': k=(d.get('source'),d.get('spell')); take[k]+=d.get('amount',0) or d.get('damage',0) or 0; n[k]+=1; continue
        if d.get('target_entry')==244759:
            x=C.setdefault((d.get('target_guid') or '?')[-5:],[t,t,collections.Counter()]); x[1]=t; x[2][names[g][:4]]+=d.get('amount',0) or 0
        if d.get('target_entry')==244100: boss.append((t,d.get('amount',0) or 0))
    print(f"== {s} encounter {eid} {(e-o)/1000:.0f} s {res}; damage on the boss {sum(a for _,a in boss)/1e6:.0f}M")
    for k,x in sorted(C.items(),key=lambda z:z[1][0]): print(f"   core {k} {(x[0]-o)/1000:.1f}-{(x[1]-o)/1000:.1f} {sum(x[2].values())/1e6:.2f}M",{a:round(b/1e6,2) for a,b in x[2].items()})
    sh=[(t-o)/1000 for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and t between ? and ? and feature='damage' and type='taken' and payload like '%1235829%'",(R,o,e))]
    print('   Shroud lands',sorted({round(x) for x in sh}))
    ki=[((t-o)/1000,names[g][:4],json.loads(p)) for t,g,p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='interrupt_outcome'",(R,o,e))]
    print('   kicks',[(round(t,1),b,d.get('result') or d.get('outcome'),d.get('spell') or d.get('target_spell')) for t,b,d in ki])
    print('   taken',[(k[0],k[1],round(v/1e6,2),n[k]) for k,v in take.most_common(14)])
    print('   deaths',[(round((t-o)/1000),names[g][:4]) for t,g in c.execute(f"select t,guid from event where run_id=? and guid in({q}) and t between ? and ? and feature='death' and type='died' order by t",(R,o,e+3000))])
