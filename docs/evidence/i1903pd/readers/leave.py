import sys; sys.path.insert(0,'/home/accoleon/wowmidnight/stacks/active/i1903pd/tree/docs/evidence/i1903nt/readers'); sys.dont_write_bytecode=True
import mj
for s,a,b in(('aa',766,866),('ac',783,828),('ac',929,1024),('ac',1115,1181),('ad',768,812),('ad',921,946),('ad',1010,1058)):
    P=next(mj.load('/tmp/pk',[s])); print('##',s,a,b)
    for e in P['ev']:
        if a<=e[0]<=b and (e[2]=='shelter' and e[3] in('leave','phase') or e[2:4]==('pull','pull') and e[4].get('result')=='pulling' or e[2:4]==('pull','route_pull')):
            d=e[4]; print(f"{e[0]:.0f} {e[3]} "+' '.join(f'{k}={d[k] if not isinstance(d[k],float) else round(d[k])}' for k in('result','phase','kind','why','ms_until_wind','from_order','to_order','on_order','path_yd','needed_ms','name','lead_ms','route_pull','yd','target_yd') if k in d and d[k] not in(None,'')))
