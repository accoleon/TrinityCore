from lib import *
A=1297778
tot=C.Counter()
for p in OURS:
  for d,rn,i,st,en,m in keys(p):
    G=','.join(str(x[0]) for x in m); sp={g:s_ for g,s_,_,_ in m}; nm={g:n for g,_,_,n in m}
    # begun casts
    land=sorted({t for t, in d.execute('select t from damage_taken where run_id=? and instance_id=? and spell=? and t>=?',(rn,i,A,st))}); L2=[]
    for t in land:
        if not L2 or t-L2[-1]>1500: L2.append(t)
    beg=set(); last={}
    for t,u,s_ in d.execute('select t,unit,spell from creature_sample where run_id=? and instance_id=? and spell=? order by t',(rn,i,A)):
        if t-last.get(u,-1e9)>2500: beg.add((t,u))
        last[u]=t
    tot['seen begun']+=len(beg); tot['landed']+=len(L2)
    for t in L2:
        print(f'\n== {p} {i} lands {(t-st)/1000:.1f}')
        for tt,g,f,ty,pl in d.execute(f"select t,guid,feature,type,payload from event_row where run_id=? and t between ? and ? and (guid in({G}) or guid is null) and (type in('interrupt','interrupt_outcome','kick_left_to_reflect','kick_step_in','kick_hold','kick_refused') or (type='order' and payload like '%\"kind\":\"kick\"%') or type like 'kick%' or (type='cast_verified' and payload like '%23920%') or (type='entry' and payload like '%{A}%')) order by t",(rn,t-5500,t+100)):
            j=json.loads(pl)
            if j.get('spell') not in(None,A,23920) and ty not in('order',): continue
            if ty=='order' and j.get('spell') not in (6552,) and j.get('kind')!='kick': continue
            print(f'  {(tt-t)/1000:+.2f} {sp.get(g)} {ty}',{k:v for k,v in j.items() if k in('what','kick_spell','result','reason','state','bot','target_entry','end_in_ms','remaining_ms','caster_entry','caster_guid','why','source','held','spell','attempt')})
print(tot)
