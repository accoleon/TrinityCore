"""beside.py: route pulls refused beside a fight by the projection although the one fight adds no more than .05 to the chances of both on their own: first time so, and the seconds until that pull was begun"""
import json,sqlite3,collections as C,re
from gap import S
for tag in('rg','qz'):
    db=sqlite3.connect(f'file:{tag}.sqlite?immutable=1',uri=True)
    for k in sorted(k for k in S if k[:2]==tag):
        s=S[k]; first={}; beg={}; allr=C.Counter(); n=C.Counter()
        for t,ty,p in db.execute("select t,type,payload from event where run_id=2 and feature='pull' and type in('leftover','route_pull') and t between ? and ? order by t",(s.s['start'],s.s['start']+3700000)):
            p=json.loads(p)
            if p.get('instance_id')!=s.s['inst']: continue
            x=(t-s.s['start'])/1000
            if ty=='route_pull': beg.setdefault(p['route_pull'],x); lastb=x; continue
            m=re.match(r'(\d+):projection',p.get('why','') or '')
            if p['result']=='refused' and m:
                u=int(m[1]); allr[u]+=1
                if 0<=p['added_chance']<=.05: 
                    n[u]+=1
                    if u not in first or x-first[u][-1]>150: first.setdefault(u,[round(x),round(p['chance'],2),round(p['added_chance'],3),p['creatures'],p['tank_hp_pct'],p['lowest_hp_pct'],p['proj_kill_s'],x])
        print(k,s.s['lv'],{u:(v[:7],'begun %s s later'%(round(min([b for q,b in beg.items() if q==u and b>v[-1]],default=-1)-v[-1])),'%d of %d'%(n[u],allr[u])) for u,v in sorted(first.items())})
