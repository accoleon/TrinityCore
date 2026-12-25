"""Trace: tr.py db run inst from to [guidname-prefix ...]: per second health of members with distance to the healer; the events of the healer (and the named)."""
import sqlite3,sys,json,collections,math
DB,RUN,INST,A,B=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]),float(sys.argv[4]),float(sys.argv[5]); who=sys.argv[6:]
c=sqlite3.connect(f'file:{DB}?mode=ro',uri=True)
k,s0=c.execute('select id,started_ms from keystone_run where run_id=? and instance_id=?',(RUN,INST)).fetchone()
GU={l:i for i,l in c.execute('select id,low from unit where entry=0')}
UN={i:(e,n) for i,e,n in c.execute('select id,entry,name from unit')}
M={g:(n,s,r) for g,n,s,r in c.execute('select guid,name,spec,role from keystone_member where keystone_run=?',(k,))}
h=[g for g in M if 'heal' in M[g][2]][0]
lo,hi=int(s0+A*1000),int(s0+B*1000)
E=[]
S={}
for t,g,x,y,hp,mx,fl,sp in c.execute(f"select t,guid,x,y,hp,max_hp,flags,spell from member_sample where run_id=? and t between ? and ? and guid in ({','.join(map(str,M))}) order by t",(RUN,lo,hi)):
    S.setdefault(int((t-s0)//1000),{})[g]=(x/100,y/100,100*hp/(mx or 1),fl,sp)
order=sorted(M,key=lambda g:(g!=h,M[g][2]))
print('members',[(M[g][0],M[g][1]) for g in order])
for s,r in S.items():
    if h in r: E.append((s0+s*1000,0,'HP  '+' '.join(f"{r[g][2]:3.0f}%/{math.dist(r[g][:2],r[h][:2]):2.0f}yd" if g in r else '   -   ' for g in order)+f"  healer cast {r[h][4]} fl {r[h][3]}"))
show=[g for g in M if g==h or any(M[g][0].startswith(w) for w in who)]
skip={('steer','leg'),('timeline','entry'),('metrics','aura'),('perf','window')}
for t,g,f,ty,p in c.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and t between ? and ? and guid in ({','.join(map(str,show))}) order by t",(RUN,lo,hi)):
    if (f,ty) in skip or f in('owner','facing','dispel') : continue
    d=json.loads(p); d={a:b for a,b in d.items() if b not in ('',0,None,False) and a not in('spell_name','guide','target_guid','trigger','rule')}
    E.append((t,1,f"  {M[g][0][-4:]} {f}/{ty} "+json.dumps(d)[:230]))
for t,g,sp,tg,am,ef in c.execute(f"select t,guid,spell,target,amount,effective from heal_done where run_id=? and instance_id=? and guid=? and t between ? and ? and amount>30000 order by t",(RUN,INST,h,lo,hi)):
    E.append((t,2,f"     heal {sp} -> {UN[tg][1]} {am//1000}k eff {ef//1000}k"))
for g in show:
  for t,sp,src,hr,ab,hp,mx in c.execute("select t,spell,source,health_removed,absorbed,hp,max_hp from damage_taken where run_id=? and guid=? and t between ? and ?",(RUN,g,lo,hi)):
    E.append((t,3,f"          {M[g][0][-4:]} hit {sp} {UN.get(src,(0,'?'))[1]} {100*(hr or 0)/(mx or 1):.0f}% abs {100*(ab or 0)/(mx or 1):.0f} hp {100*(hp or 0)/(mx or 1):.0f}%"))
E.sort(key=lambda e:(e[0],e[1]))
for t,_,x in E: print(f"{(t-s0)/1000:7.2f} {x}")
