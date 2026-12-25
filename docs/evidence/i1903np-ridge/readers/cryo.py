# how long Cryo Surge 1239860 stays on a member, by healer; what ended it. usage: cryo.py DB RUN
import sys,sqlite3,collections as C,statistics as S
d=sqlite3.connect(f"file:{sys.argv[1]}?mode=ro",uri=True); run=int(sys.argv[2]); H=C.defaultdict(list)
for i,kr,st,r in d.execute("select instance_id,id,started_ms,route from keystone_run where run_id=?",(run,)).fetchall():
    he=d.execute("select spec from keystone_member where keystone_run=? and role='healer'",(kr,)).fetchone(); he=he and he[0]
    op={}
    for t,g,w in d.execute("select t,guid,what from member_aura where run_id=? and instance_id=? and spell=1239860 order by t",(run,i)):
        if w==0: op.setdefault(g,t)
        elif g in op: H[he].append((t-op.pop(g))/1000)
for h,v in H.items(): v.sort(); print('healer',h,len(v),'median %.1f p75 %.1f p90 %.1f max %.1f'%(S.median(v),v[int(.75*len(v))],v[int(.9*len(v))],v[-1]),'over 3 s',sum(x>3 for x in v))
print(d.execute("select json_extract(payload,'$.state'),json_extract(payload,'$.reason'),json_extract(payload,'$.spell'),count(*) from event_row where run_id=? and type='order' and payload like '%\"kind\":\"dispel\"%' and json_extract(payload,'$.state') not in('issued','accepted') group by 1,2,3 order by 4 desc limit 16",(run,)).fetchall())
