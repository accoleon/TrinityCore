import base,mark,sec,json,sys
for S in base.keys('te'):
    if S['label'] not in sys.argv[1].split(','): continue
    o=S['from'];m=mark.marks(S);last=None;b=sec.series(S);print('==',S['label'],'tank by 15 s',[tuple(round(q) for q in p) if (p:=sec.at(S,S['tank'],o+s)) else None for s in range(0,int(m['next'] or 200)+10,15)])
    print('  dies',sorted((round(y-o),str(S['unit'][u][1])[-9:]) for u,(x,y) in b.items() if 'Tomb' not in str(S['unit'][u][1]) and y-o<(m['next'] or 0)))
    for e in S['ev']:
        if m['avatar']-12<=e[0]-o<=(m['next'] or 200)+1 and ((e[2]=='pull' and e[3] in('leftover','pull','route_pull','walk_plan','carry','secure','kill')) or (e[2]=='shelter' and e[3] in('phase',))):
            p=e[4];k=(e[3],p.get('result'),p.get('why'),p.get('phase'),p.get('name'))
            if k==last: continue
            last=k;print('  ',round(e[0]-o,1),*[x for x in k if x is not None],{q:(round(p[q],1) if isinstance(p[q],float) else p[q]) for q in('creatures','fought_s','arrive_s','route_pull','death_s','leg','legs') if q in p})
