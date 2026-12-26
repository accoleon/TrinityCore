from lib import *
N={118038:'DbtS',23920:'Reflect',386208:'DefStance',97462:'Rally',202168:'ImpVic',6544:'Leap'}
for p in OURS:
  for d,rn,i,st,en,m in keys(p):
    G={g:x for g,x,_,_ in m}; w=next(g for g,x in G.items() if x==71)
    for t, in d.execute('select t from damage_taken where run_id=? and guid=? and killed>0 and t>=? order by t',(rn,w,st)).fetchall():
        o=[]
        for s_ in N:
            a=d.execute("select max(t) from (select t from member_aura where run_id=? and guid=? and spell=? and what=0 and t<=? union all select t from event_row where run_id=? and guid=? and type in('cast_verified','cast') and t<=? and payload like ?)",(rn,w,s_,t,rn,w,t,f'%"spell":{s_},%')).fetchone()[0]
            o.append(f"{N[s_]} {'-' if not a else round((t-a)/1000)}")
        aur=[x for x, in d.execute('select spell from member_aura a where run_id=? and guid=? and what=0 and t between ? and ? and spell in(118038,23920,386208,6940,1022,97463)',(rn,w,t-8000,t))]
        ho=next((g for g,x in G.items() if x==65),None)
        hc=[(round((x-t)/1000,1),json.loads(y).get('spell'),json.loads(y).get('target','')[:6]) for x,y in d.execute("select t,payload from event_row where run_id=? and guid=? and t between ? and ? and type in('cast_verified','blow_heal','external_cast') order by t",(rn,ho,t-4000,t+500))]
        print(p,i,round((t-st)/1000,1),'| s since',o,'| on',aur,'| healer',hc)
