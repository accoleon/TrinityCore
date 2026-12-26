"""One spell's kick orders before its cast began: cost by how far ahead, and what each completed cast took. usage: leads.py SPELL ARCHIVE ..."""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903qz/readers'))
from lib import *
SP=int(sys.argv[1]); L=C.defaultdict(list); T=C.Counter()
for a in sys.argv[2:]:
    d=opendb(a); rn,=d.execute('select max(run_id) from keystone_run').fetchone()
    for k,I,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
        for t,pl in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and t>=? and payload like '%\"kind\":\"kick\"%'",(rn,I,st)):
            j=json.loads(pl)
            if j['spell']==SP and j['state']=='issued' and not j['cast_id']: L[j['due_in_ms']//2000*2].append(j['cost'])
        G=[g for g,in d.execute('select guid from keystone_member where keystone_run=?',(k,))]
        H=[(t,((hr or 0)+(ab or 0))/max(1,mh or 1)) for t,hr,ab,mh in d.execute(f"select t,health_removed,absorbed,max_hp from damage_taken where run_id=? and guid in({','.join(map(str,G))}) and spell=? and t>=? order by t",(rn,SP,st))]
        for t,pl in d.execute("select t,payload from event_row where run_id=? and type='enemy_cast' and t>=?",(rn,st)):
            j=json.loads(pl)
            if j.get('instance_id')==I and j['spell']==SP:
                h=[round(x[1],2) for x in H if t-100<=x[0]<=t+2500]; T[len(h)]+=1; print(' completed',a.split('/')[-2],I,round((t-st)/1000),h,round(sum(h),2))
print('hits of a completed cast',dict(T))
for s,v in sorted(L.items()): print(f' due in {s:>3} s: {len(v):>4} orders, cost median {S.median(v):.2f}, least {min(v):.2f}, most {max(v):.2f}, under 0.8 {sum(x<.8 for x in v)}')
