"""Glacial Tombs on blood keys: how long each held its member, how many still held one when Pulverize 1240280 landed. tombs.py DB:RUN"""
import json,sqlite3,sys
p,run=sys.argv[1].rsplit(':',1); run=int(run); c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); L=[]; hit=0; land=0; late=0
for k,i,s in c.execute("select id,instance_id,started_ms from keystone_run where run_id=? and route='blood'",(run,)).fetchall():
    held={}; spans=[]
    for t,g,pl in c.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and type='hazard' and (payload like '%root_held%' or payload like '%root_ended%' or payload like '%strike_landed%') order by id",(run,i)):
        d=json.loads(pl)
        if d['what']=='root_held': held.setdefault(g,t)
        elif d['what']=='root_ended' and g in held: spans.append((g,held[g],t)); held.pop(g)
        elif d.get('spell_id')==1240280: land+=1; hit+=bool(d.get('held'))
    L+=[(b-a)/1000 for _,a,b in spans]
L.sort(); n=len(L)
print(p,'roots inside a strike',n,'held s median %.2f p90 %.2f max %.2f'%(L[n//2],L[int(n*.9)],L[-1]),'| Pulverize landings seen by a member that had to leave',land,'still held',hit)
