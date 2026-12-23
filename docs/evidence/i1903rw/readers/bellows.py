import sqlite3,json,collections
db=sqlite3.connect("file:/home/accoleon/.claude-personal/jobs/25936b7b/tmp/ro.sqlite?mode=ro",uri=True)
names=dict(db.execute("select guid,name from bot"))
ev=collections.defaultdict(lambda: collections.defaultdict(list))
last={}
for t,g,p in db.execute("select t,guid,payload from event where run_id=2 and type='taken' and (payload like '%:1234681,%' or payload like '%:1235125,%') order by t"):
    j=json.loads(p); n=names.get(g,'?'); k=n[-2:]
    if k not in last or t-last[k]>15000: last[k]=t
    ev[(last[k],k)][n[:6]].append((t,j))
for (t,k),m in sorted(ev.items(),key=lambda x:(x[0][1],x[0][0])):
    if k[0]!='b': continue
    out=[]
    for n in ('Kedrel','Braev'+k[0],'Gelvei','Gouglo','Tethou'):
        r=m.get(n) or m.get('Braevb') if n.startswith('Braev') else m.get(n)
        if not r: out.append(n[:4]+' -'); continue
        f=[x for x in r if x[1]['kind']!='periodic']; q=[x for x in r if x[1]['kind']=='periodic']
        s=lambda x:x['damage']+x['absorbed']
        out.append(f"{n[:4]} {100*s(f[0][1])/f[0][1]['max_hp'] if f else 0:.0f}+{len(q)}x{100*sum(s(x[1]) for x in q)/max(1,len(q))/r[0][1]['max_hp']:.0f}")
    sp=[x[1]['spell'] for x in list(m.values())[0]][0]
    print(k,t,sp,' | '.join(out))
print()
hg={n[-2:]:g for g,n in names.items() if n.startswith('Brae')}
from collections import Counter
for (t,k),m in sorted(ev.items(),key=lambda x:(x[0][1],x[0][0])):
    if k[0]!='b': continue
    c=Counter(); eff=0; tk=0
    casts=[]
    for tt,f,ty,p in db.execute("select t,feature,type,payload from event where run_id=2 and guid=? and t between ? and ?",(hg[k],t,t+8000)):
        j=json.loads(p)
        if f=='heal' and ty=='done':
            if j['target'].startswith('Kedrel'): tk+=j['effective']
            else: eff+=j['effective']
        elif f=='heal' and ty=='cast': casts.append(str(j['spell']))
        elif ty=='dispel_cast' and j['spell']==4987: casts.append('CURE:'+j['target'][:4])
        elif f=='cooldown' and ty=='cast': casts.append('cd'+str(j['spell']))
        elif ty=='not_cast' : c[j['gate']]+=1
    print(k,t,f"heal {eff/1e6:.2f}M tank {tk/1e6:.2f}M",' '.join(casts),dict(c) if c else '')
