"""targets.py DB KEYSTONE T0 T1 SPEC: each cast of one member with its target (the creature its next direct damage strikes) and that one's health. usage: uv run --with click python3 targets.py a.sqlite 1 38 95 Subtl"""
import sys,sqlite3,json,importlib.machinery,importlib.util
W='/home/accoleon/wowmidnight/'; sys.path[:0]=[W+'tools/lib',W+'tools/mplus-compare']
l=importlib.machinery.SourceFileLoader('mc',W+'tools/mplus-compare/mplus-compare'); s=importlib.util.spec_from_loader('mc',l); M=importlib.util.module_from_spec(s); sys.modules['mc']=M; l.exec_module(M); SN=M.Spells()
SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl'}
p,k,a,b,w=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]),float(sys.argv[4]),sys.argv[5]
d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace')
i,st,rn=d.execute('select instance_id,started_ms,run_id from keystone_run where id=?',(k,)).fetchone(); un={r[0]:r[1] for r in d.execute('select id,name from unit')}
g=[g for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,)) if SP.get(s)==w][0]
Q=d.execute('select t,spell,target,flags&2 from member_sample where run_id=? and guid=? and t between ? and ? order by t',(rn,g,st+a*1000,st+b*1000)).fetchall()
tg=lambda t:next((un.get(x[2]) for x in reversed(Q) if x[0]<=t+400),None)
out=[]; last={}
for t,pl in d.execute("select t,payload from event_row where run_id=? and guid=? and type='cast_verified' and t between ? and ? order by t",(rn,g,st+a*1000,st+b*1000)):
    j=json.loads(pl); s=j['spell']
    if s in last and t-last[s]<250: continue
    last[s]=t; out.append(f"{(t-st)/1000:.1f} {SN.name(s)}>{(j.get('target') or tg(t) or '-').split(' ')[0][:9]}")
print(p[-9:],k,w,'; '.join(out))
