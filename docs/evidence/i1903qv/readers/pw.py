import pickle,sys
D=sys.argv[1]
for k in ('aa','ab','ac','ad','ba','bb','bc','bd'):
    P=pickle.load(open(f'{D}/{k}.pkl','rb'))
    for e in P['ev']:
        if e[2]=='pull' and e[3]=='patrol_wait' and e[4].get('result')!='begin':
            p=e[4];print(k,round(e[0],1),p.get('result'),'wait',p.get('wait_ms',0)/1000,p.get('head_spawn'),p.get('name'),p.get('spawn_id'),'yd',round(p.get('roamer_yd',-1)),'margin',round(p.get('now_margin_yd',0)),'away',p.get('away'),'ret',p.get('return_ms'),'need',p.get('need_ms'))
