"""last.py DB KEYSTONE T0 T1: health of the five by second, every blow over 4 % of the target's health, own casts and orders. usage: python3 last.py a.sqlite 1 95 112"""
import sqlite3,sys,json,collections as C,os
db,k,T0,T1=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4])
d=sqlite3.connect(f'file:{db}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
i,st,rn=d.execute('select instance_id,started_ms,run_id from keystone_run where id=?',(k,)).fetchone(); SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl',104:'Guard',71:'Arms',263:'Enhan'}
sp={g:SP.get(s,s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}; un={r[0]:r[1] for r in d.execute('select id,name from unit')}
a,b=st+T0*1000,st+T1*1000; L=[]
for t,g,so,s,hr,ab,hp,m,kl,ov in d.execute('select t,guid,source,spell,health_removed,absorbed,hp,max_hp,killed,overkill from damage_taken where run_id=? and instance_id=? and t between ? and ?',(rn,i,a,b)):
    if g in sp and m and ((hr or 0)+(ab or 0)>.04*m or kl): L.append((t,sp[g],f"  hit {un.get(so)} {s or 'swing'} {100*(hr or 0)/m:.0f}% (+{100*(ab or 0)/m:.0f} absorbed) -> {100*hp/m:.0f}%{' KILLED' if kl else ''}"))
for t,g,p in d.execute("select t,guid,payload from event_row where run_id=? and instance_id=? and t between ? and ? and type='cast_verified'",(rn,i,a,b)):
    if g in sp: j=json.loads(p); L.append((t,sp[g],f"cast {j.get('spell')} {j.get('target') or ''}"))
hs=C.defaultdict(dict)
for t,g,hp,m in d.execute('select t,guid,hp,max_hp from member_sample where run_id=? and instance_id=? and t between ? and ? order by t',(rn,i,a,b)):
    if g in sp and m: hs[int((t-st)/1000)][sp[g]]=round(100*hp/m)
cur=None
for t,w,x in sorted(L):
    s=int((t-st)/1000)
    if s!=cur: cur=s; print(f"--- {s} health {hs.get(s)}")
    print(f"{(t-st)/1000:.1f} {w} {x}")
