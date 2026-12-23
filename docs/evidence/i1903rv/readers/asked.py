"""asked.py: the reasons behind the leftover rows that name no pull (not_asked, refused, overlap, walk_on) and the seconds with 1 to 5 alive under each, a +24 key"""
import json,sqlite3,re,collections as C
from gap import S,deadset,wipes
from hold import al
G=C.Counter(); ex={}; pn=C.Counter()
for tag in('rg','qz'):
    db=sqlite3.connect(f'file:{tag}.sqlite?immutable=1',uri=True)
    for k in sorted(k for k in S if k[:2]==tag and S[k].s['lv']==24):
        s=S[k]; W=set()
        for a,b in wipes(s,deadset(s)): W|=set(range(a,b))
        ev=[]
        for t,p in db.execute("select t,payload from event where run_id=2 and feature='pull' and type='leftover' and t between ? and ? order by t",(s.s['start'],s.s['start']+3700000)):
            p=json.loads(p)
            if p.get('instance_id')==s.s['inst']: ev.append(((t-s.s['start'])/1000,p))
        cur=None;j=0
        for i in range(s.n):
            while j<len(ev) and ev[j][0]<=i: cur=ev[j][1]; j+=1
            n=al[k][i]
            if not n: cur=None; continue
            if n>5 or s.inboss[i] or i in W or not cur: continue
            y=cur['result']; w=cur.get('why') or ''
            if re.match(r'\d+:',w): continue
            G[y,w,cur.get('held_by','')[:40]]+=1; ex.setdefault((y,w),cur); pn[y,w,cur.get('pull_n')]+=1
for q,v in G.most_common(30): print(q,round(v/8))
for q,p in list(ex.items())[:12]: print(q,json.dumps(p)[:900])
