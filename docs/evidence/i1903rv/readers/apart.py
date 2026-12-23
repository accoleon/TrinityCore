"""apart.py: the fight seconds with 1 to 5 creatures alive by the reason the next route pull was not beside them: the last refusal the server wrote in that fight up to the second, none where no refusal was written; a key"""
import json,sqlite3,re,collections as C
from gap import S,deadset,wipes
from hold import al
G=C.defaultdict(C.Counter); U=C.defaultdict(C.Counter); K=C.Counter()
for tag in('rg','qz'):
    db=sqlite3.connect(f'file:{tag}.sqlite?immutable=1',uri=True)
    for k in sorted(k for k in S if k[:2]==tag):
        s=S[k]; g=tag+' +'+str(s.s['lv']); K[g]+=1; W=set()
        for a,b in wipes(s,deadset(s)): W|=set(range(a,b))
        ev=[]
        for t,p in db.execute("select t,payload from event where run_id=2 and feature='pull' and type='leftover' and t between ? and ? order by t",(s.s['start'],s.s['start']+3700000)):
            p=json.loads(p)
            if p.get('instance_id')!=s.s['inst']: continue
            w=p.get('why') or ''; m=re.match(r'(\d+):(\w+)',w); r=p['result']
            if r=='refused' and m:
                y=m[2]
                if y=='projection': y+=' added<=.05, whole>.35' if 0<=p['added_chance']<=.05 and p['chance']>.35 else ' added>.05' if p['added_chance']>.05 else ' limit'
                ev.append(((t-s.s['start'])/1000,y,int(m[1])))
            else: ev.append(((t-s.s['start'])/1000,'='+r,0))
        cur=None; j=0; on=False
        for i in range(s.n):
            while j<len(ev) and ev[j][0]<=i: cur=ev[j]; j+=1
            n=al[k][i]
            if not n: cur=None; continue
            if n>5 or s.inboss[i] or i in W: continue
            y=cur[1] if cur else 'no row'; G[g][y]+=1; U[g][(cur[2] if cur else 0,y)]+=1
for g in G:
    print(g,'seconds a key',{y:round(v/K[g]) for y,v in G[g].most_common(16)})
    print('    by pull',[(u,y,round(v/K[g])) for (u,y),v in U[g].most_common(16)])
