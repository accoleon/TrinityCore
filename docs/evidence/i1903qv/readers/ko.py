import pickle,sys
D='/home/accoleon/wowmidnight-runtime/evidence/i1903qr/work/p'
k,f,t=sys.argv[1],float(sys.argv[2]),float(sys.argv[3])
P=pickle.load(open(f'{D}/{k}.pkl','rb'));last=None
for e in P['ev']:
    if not f<=e[0]<t: continue
    p=e[4];w=P['mem'].get(e[1],'-')[:4]
    if e[2]=='controller' and e[3]=='order' and p.get('kind')in('kick','interrupt','stun','tactic') and (p.get('target_entry')==244759 or p.get('caster_entry')==244759): 
        print(round(e[0],1),w,'ORD',p.get('order_id'),p.get('spell_name'),p.get('state'),p.get('reason'),{a:p[a] for a in('fire_in_ms','land_in_ms','target_guid','cast_guid','deadline_in_ms') if a in p})
    elif e[2]=='damage' and e[3]=='taken' and p.get('spell')==1235829: print(round(e[0],1),w,'HIT',p['source_guid'][-3:],round(p.get('health_removed',0)/max(1,p.get('max_hp',1)),2))
    elif p.get('spell')==1235829 or 1235829 in (p.get('driver_spell'),p.get('cast_spell'),p.get('target_spell')): 
        if e[2] not in('damage','heal','timeline'): print(round(e[0],1),w,e[2]+'.'+e[3],str({a:b for a,b in p.items() if a not in('group',)})[:260])
    elif e[2]in('death',) and e[3] in('died','death'): print(round(e[0],1),w,'DEATH')
