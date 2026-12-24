import sqlite3,json,sys
from collections import Counter
q=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); hi=float(sys.argv[2])
K={10:(116705,15,5),7:(57994,12,30),1:(6552,15,5),11:(93985,15,13),4:(1766,15,5),6:(47528,15,15),2:(96231,15,5),12:(183752,15,10),3:(147362,24,40),5:(15487,30,30),8:(2139,20,40),9:(119910,24,40),13:(351338,20,25)}
U={i:l for i,l in q.execute("select id,low from unit")}
kick={}
for t,g,p in q.execute("select t,guid,payload from event_row where feature='rotation' and type='interrupt_outcome'"):
    kick.setdefault(g,[]).append(t)
for t,g,p in q.execute("select t,guid,payload from event_row where feature='rotation' and type='interrupt' and payload like '%\"what\":\"kick\"%'"):
    kick.setdefault(g,[]).append(t)
tot=Counter()
for i,s,k in q.execute("select instance_id,started_ms,id from keystone_run order by 1").fetchall():
    mem=q.execute("select guid,name,class,spec,role from keystone_member where keystone_run=?",(k,)).fetchall()
    hits=[(t,U.get(x)) for t,x in q.execute("select t,source from damage_taken where instance_id=? and spell=1241214",(i,))]
    for t,p in q.execute("select t,payload from event_row where coalesce(instance_id,json_extract(payload,'$.instance_id'))=? and type='enemy_cast_begin' order by t",(i,)).fetchall():
        p=json.loads(p)
        if p['spell']!=1241214 or (t-s)/1000>hi or not any(h[1]==p['caster_guid'] and t+p['cast_ms']-100<=h[0]<=t+p['cast_ms']+2200 for h in hits): continue
        out=[];best='nobody'
        ds=[]
        for g,n,c,sp,r in mem:
            a=q.execute("select x,y,flags,hp from member_sample where guid=? and t<=? order by t desc limit 1",(g,t+200)).fetchone()
            if not a: continue
            if a[3]==0: out.append(n[:6]+' dead'); continue
            d=((a[0]/100-p['caster_x'])**2+(a[1]/100-p['caster_y'])**2)**.5-3
            sid,cd,rg=K[c]; cd={96:cd}.get(0,cd)
            last=max([x for x in kick.get(g,[]) if x<=t+100],default=None)
            left=0 if last is None else max(0,cd*1000-(t-last))
            walk=max(0,d-rg)/7*1000
            ok=max(left+300,walk)<=p['cast_ms']-450
            ds.append(d)
            out.append(f"{n[:6]}/{r[0]} {d:.0f}yd cd{left/1000:.1f}{' OK' if ok else ''}{'(walk %.1f)'%(walk/1000) if ok and walk else ''}")
            if ok and r!='healer' or ok and c==7: best='possible'
        if best=='nobody': best='all away' if min(ds)>18 else 'near but cooldown/dead'
        tot[best]+=1
        print(i,round((t-s)/1000,1),best,'|',' | '.join(out))
print(tot)
