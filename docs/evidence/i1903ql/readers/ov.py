from w import *
for p,a,b in(('ba',100,152),('bc',140,178),('bd',140,176),('bb',215,256),('bb',290,330),('bd',270,300)):
    P=next(mj.load('qf/p',[p]));l=None
    for t,g,f,y,d,x,z in P['ev']:
        if a<=t<=b and f=='pull' and (y=='capacity' and d.get('result') in('decide',) or y=='leftover' or y=='chain' and d.get('result') in('begin','carried','overlap','stand')):
            k=(y,d.get('result'),str(d.get('why'))[:50],d.get('route_pull'),d.get('creatures'))
            if k==l:continue
            l=k;print(p,round(t),y,{q:(round(v,2) if isinstance(v,float) else v) for q,v in d.items() if q in('result','why','route_pull','route_pulls','creatures','health','proj_kill_s','chance','proj_death_chance','max_death_chance','candidates','added','spawns','beside','within_s','refused','forced','reason')})
