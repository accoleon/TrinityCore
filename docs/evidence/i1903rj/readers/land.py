# for each landing with an echo within 4.6 yd: the tank's stand rows in the 6 s before
import re,sys,sqlite3,json,pickle
from collections import defaultdict
for db in ('qz','qr'):
    con=sqlite3.connect('file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/%s.sqlite?mode=ro&immutable=1'%db,uri=True)
    # clock offset: game ms -> t via enemy_cast_begin 1297792
    P=[p for p in pickle.load(open(db+'.pkl','rb')) if p['enc']==3209]
    casts=defaultdict(list)
    for p in P:
        for t,c in p['casts']:
            if c['spell']==1297792: casts[p['inst']].append((t,p))
    lands=defaultdict(list); echo=defaultdict(dict)
    for l in open(db+'.log',errors='replace'):
        m=re.match(r'INFO \[(\d+)\] i(\d+) (.*)',l)
        if not m: continue
        t,i,s=int(m[1]),int(m[2]),m[3]
        if 'mark expires on' in s:
            k=re.search(r'at \(([-\d.]+), ([-\d.]+)\).*Echo of Nalorakk Creature-0-1-2825-0-247301-(\w+)',s)
            if k: echo[i][k[3]]=(float(k[1]),float(k[2]))
        elif 'vanishes after' in s: echo[i].pop(re.search(r'247301-(\w+)',s)[1],None)
        elif 'evades' in s or 'engaged by' in s or 'defeated at' in s: echo[i].clear()
        elif 'leaps behind' in s:
            k=re.search(r'to \(([-\d.]+), ([-\d.]+),',s); lands[i].append((t,float(k[1]),float(k[2]),dict(echo[i])))
    for i in lands:
        if len(lands[i])!=len(casts[i]): print(db,i,'count',len(lands[i]),len(casts[i]))
        for (gt,x,y,E),(t,p) in zip(lands[i],casts[i]):
            d=min([((x-a)**2+(y-b)**2)**.5 for a,b in E.values()] or [99])
            if d>4.7: continue
            g=[k for k,v in p['pl'].items() if v[1]=='tank'][0]
            print('==',db,'inst',i,'at',round((t-p['a'])/1000,1),'landing',x,y,'echo',round(d,1),'echoes',len(E))
            for r in con.execute("select t,feature,type,x,y,payload from event where run_id=2 and guid=? and t between ? and ? and subsystem='Combat' and feature='encounter' and type in('stand','move') order by t",(g,t-6000,t+300)):
                q=json.loads(r[5]); print('   ',round((r[0]-t)/1000,2),r[2],q.get('kind') or q.get('why'),'tank',round(r[3],1),round(r[4],1),{k:(round(v,1) if isinstance(v,float) else v) for k,v in q.items() if k in('to_x','to_y','bearing','clear_yd','held_clear_yd','walks','boss_x','boss_y','spot_yd','dest_yd','spot_x','spot_y')})
