import sys,re,json; sys.path.insert(0,__import__('os').path.dirname(__file__))
from kn import *
suf,T=sys.argv[1],float(sys.argv[2]); i,s,M=key(suf)
print('==',suf,T)
print('ticks',[(round((t-s)/1000,1),M[g][1]) for t,g in c.execute("select t,guid from damage_taken where run_id=4 and instance_id=? and spell=1241464 and t between ? and ?",(i,s+(T-12)*1000,s+(T+3)*1000)) if g in M])
print('tomb hp',[(round((t-s)/1000,1),u,100*h//m,round(x),round(y)) for t,u,h,m,x,y in c.execute("select t,unit,hp,max_hp,x/100.0,y/100.0 from creature_sample join unit on unit.id=unit where run_id=4 and instance_id=? and entry=246591 and t between ? and ?",(i,s+(T-12)*1000,s+(T+3)*1000))][:40])
for t,g,ty,p in c.execute("select t,guid,type,payload from event_row where run_id=4 and instance_id=? and t between ? and ? order by t",(i,s+(T-13)*1000,s+(T+1)*1000)):
    d=json.loads(p) if p.startswith('{') else {}
    n=M.get(g,('?','?'))[1]
    if d.get('kind')=='target' and d.get('state')=='issued' and d.get('target_entry')==246591: print(round((t-s)/1000,1),n,'focus tomb',d.get('target_guid'),'share',d.get('share'),'eta',d.get('eta_ms'))
    if d.get('kind')=='defensive' and d.get('state') in('issued','landed','refused','cancelled','expired'): print(round((t-s)/1000,1),n,'def',d.get('spell_name'),d['state'],d.get('reason'),d.get('driver_spell'),d.get('land_in_ms'),d.get('projected_pct'))
    if ty=='defensive_hit' and d.get('driver_spell')==1240280: print(round((t-s)/1000,1),n,'hit',{k:d.get(k) for k in('projected_pct','lowest_pct','no_defensive','none_why','own_standing','predicted_for_ms','ready')})
    if d.get('what')=='stay_for_prison' or ty=='root_free' or (d.get('kind')=='root' and d.get('state')=='landed'): print(round((t-s)/1000,1),n,ty,d.get('what') or d.get('spell_name'),d.get('target'))
