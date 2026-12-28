from h import *
from collections import defaultdict
# per route and next pull: which keys refused it as fought/left_lives, from when, what it projected, when it was pulled
import re
G={}
for l in open('/home/accoleon/wowmidnight/dungeon_guides/den-of-nalorakk.guide'):
    m=re.match(r'route keystone/log-(\d+) (\d+) spawn.*reference first hit ([\d.]+)',l)
    if m: G[m[1],int(m[2])]=float(m[3])
R=defaultdict(list)
for i in sorted(K):
    s=K[i][0]; first={}; pulled={}
    for t,p,ty in c.execute("select t,payload,type from event_row where instance_id=? and feature='pull' and type in('leftover','route_pull') order by t",(i,)):
        d=json.loads(p); tt=(t-s)/1000
        if ty=='route_pull': pulled.setdefault(d['route_pull'],tt); continue
        w=d.get('why','')
        if d['result']=='refused' and ':' in w:
            n,y=w.split(':',1); n=int(n)
            if y in('fought','left_lives'): first.setdefault(n,(tt,y,d)); 
    for n,(tt,y,d) in first.items():
        R[K[i][1],n].append(('a'+'abcdefghijklmn'[i-1],round(tt),y,'pulled',round(pulled.get(n,-1)),'n',d['creatures'],'+',d['beside'],'yd',round(d['beside_yd']),'ch',round(d['chance'],2),'add',round(d['added_chance'],2),'saved',round(d['saved_s']),'fought_s',round(d['fought_s']),'fh',round(d['fought_health'],1)))
for k in sorted(R):
    r,n=k; print(r,'pull',n,'log first hit',G.get(k),'pulls around',[(m,G.get((r,m))) for m in (n-1,n+1)])
    for x in R[k]: print('    ',*x)
