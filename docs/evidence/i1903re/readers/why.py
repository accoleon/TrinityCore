import pickle,sys
d=pickle.load(open('pulls.pkl','rb')); k,who,a,b=sys.argv[1],sys.argv[2],float(sys.argv[3]),float(sys.argv[4])
p=[x for x in d if x['id']==k][0]
DEF={498,642,108271,198103,118038,1966,31821,97462,6940,1022,1291894,184364,31224,5277}
for t,n,f,y,x in p['ev']:
    if not a<=t<=b: continue
    s=str(x)
    if (f,y) in (('controller','defensive_hit'),('rotation','defensive_order'),('timeline','defensive'),('controller','cooldown_plan'),('timeline','external_release'),('controller','external_wait')):
        if n and n.startswith(who) or who in s or (f,y)==('controller','cooldown_plan'): print(round(t,1),n,f,y,{q:v for q,v in x.items() if q not in('instance_id','party','instance')})
    elif (f in('rotation','trinket','cooldown') and x.get('spell') in DEF and y in('cast_verified','used','held','kept')): print(round(t,1),n,f,y,x.get('spell'))
    elif (f,y)==('controller','order') and x.get('kind') in('defensive','external','group_cooldown') and x.get('state') in ('issued','fired') : print(round(t,1),'ORD',x.get('kind'),x.get('bot'),x.get('state'),x.get('spell'),x.get('target_name') or x.get('target_guid'),str({q:x[q] for q in x if q in('land_ms','fire_at_ms','driver_spell','projected_pct','planned','reason','eta_ms')}))
