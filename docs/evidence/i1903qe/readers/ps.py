import pickle,os
for S in('po','no'):
  for f in sorted(os.listdir(S)):
    P=pickle.load(open(f'{S}/{f}','rb'))
    a=[(s,P['mem'].get(g),y,d) for s,g,ff,y,d,x,z in P['ev'] if ff=='pull' and ((y=='stand' and d['result'].startswith('patrol')) or y=='patrol_stand')]
    j={d['spawn_id']:[] for s,_,y,d in a}
    for s,g,ff,y,d,x,z in P['ev']:
        if ff=='pull' and y=='engaged' and d['spawn_id'] in j: j[d['spawn_id']].append((round(s,1),d['in_pack']))
    print('##',S,f[:2],j)
    last=None
    for s,m,y,d in a:
        key=(m if y=='patrol_stand' else 'T',d['result'],d['spawn_id'])
        if key==last and y=='patrol_stand': continue
        last=key
        print('  ',round(s,1),m,y,{k:(round(v,1) if isinstance(v,float) else v) for k,v in d.items() if k in('result','spawn_id','return_ms','patrol_yd','tank_yd','patrol_sec','until_sec','planned','spot_yd','tested','spell')})
