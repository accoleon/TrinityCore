"""Orders and assists of one keystone second by second. target_orders.py INSTANCE FROM TO KINDS (reads /tmp/gn/ours.pkl of extract.py)"""
import pickle,sys
K=pickle.load(open('/tmp/gn/ours.pkl','rb'))
k=K[int(sys.argv[1])];R=k['rows'];a=float(sys.argv[2]);b=float(sys.argv[3]);want=sys.argv[4].split(',')
g={s:x for x,s in k['members'].items()}
sp=sorted({(d['target_guid'][-6:]) for t,x,d in R['damage.done'] if d['target_entry']==245855})
first={}
for t,x,d in R['damage.done']:
    if d['target_entry'] in(245855,245567): first.setdefault((d['target_entry'],d['target_guid'][-5:]),[t,t,0])[1]=t; 
    if d['target_entry'] in(245855,245567) and d.get('killed'): first[(d['target_entry'],d['target_guid'][-5:])][2]=t
print({kk:[round(z,1) for z in v] for kk,v in first.items() if v[0]<b})
out=[]
for t,x,d in R['controller.order']:
    if d.get('kind') in('target',) and a<=t<b and k['members'].get(x) in want: out.append((t,k['members'][x],'ORDER',d['state'],d['reason'],d['target_entry'],str(d['target_guid']),d.get('role'),d.get('share')))
for t,x,d in R['target.assist']:
    if a<=t<b and k['members'].get(x) in want: out.append((t,k['members'][x],'ASSIST',d['what'],d.get('entry'),d.get('reason','')[:90]))
for t,x,d in R['controller.stand_focus']:
    if a<=t<b: out.append((t,'','FOCUS',d['at_stand'],d['summoners'],d['kill_first_near'],d['kill_first_away']))
for t,x,d in R['controller.guard_caster']:
    if a<=t<b: out.append((t,'','GUARD',d['caster_guid'],d['state'],round(d['stand_yd'],1)))
for t,x,d in R['timeline.enemy_cast_begin']:
    if a<=t<b: out.append((t,'','CAST',d['caster_entry'],d['caster_guid'],d['spell']))
for o in sorted(out,key=lambda o:o[0]): print('%.1f'%o[0],*o[1:])
