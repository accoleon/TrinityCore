"""Every kind of cast our kick orders were given on: the order's cost against what the completed casts of it took.
usage: cost.py ARCHIVE ...   (the cost is in members' full healths; an order that is expected has no cast id yet)"""
import sys, pathlib; sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / 'i1903qz/readers'))
from lib import *
O=C.defaultdict(list); H=C.defaultdict(list); B=C.Counter(); seen=set()
for a in sys.argv[1:]:
    d=opendb(a); rn,=d.execute('select max(run_id) from keystone_run').fetchone()
    U={u:(e,lo) for u,e,lo in d.execute('select id,entry,low from unit')}
    for k,I,st in d.execute('select id,instance_id,started_ms from keystone_run where run_id=?',(rn,)).fetchall():
        G=[g for g,in d.execute('select guid from keystone_member where keystone_run=?',(k,))]
        for t,pl in d.execute("select t,payload from event_row where run_id=? and instance_id=? and type='order' and t>=? and payload like '%\"kind\":\"kick\"%'",(rn,I,st)):
            j=json.loads(pl)
            if j['state']!='issued': continue
            O[(j['spell'],'open' if j['cast_id'] else 'expected')].append(j['cost'])
        hits=C.defaultdict(list)
        for t,u,sp,hr,ab,mh,kl in d.execute(f"select t,source,spell,health_removed,absorbed,max_hp,killed from damage_taken where run_id=? and guid in({','.join(map(str,G))}) and t>=? order by t",(rn,st)):
            hits[(U.get(u,(0,0))[1],sp)].append((t,((hr or 0)+(ab or 0))/max(1,mh or 1)))
        for ty,t,pl in d.execute("select type,t,payload from event_row where run_id=? and t>=? and type in('enemy_cast','enemy_cast_begin')",(rn,st)):
            j=json.loads(pl)
            if j.get('instance_id')!=I: continue
            if ty=='enemy_cast_begin': B[j['spell']]+=1; continue
            h=[x for x in hits[(j['caster_guid'],j['spell'])] if t-100<=x[0]<=t+2500]
            H[j['spell']].append((sum(x[1] for x in h),len(h)))
nm={}
print(f"{'spell':>8} {'begun':>5} {'compl':>5} {'took med':>8} {'p25':>5} {'p75':>5} {'hits':>5} | {'state':8} {'orders':>6} {'cost med':>8} {'p10':>5} {'p90':>5} {'<0.8':>5} {'=0.3':>5}")
for sp in sorted({s for s,_ in O},key=lambda s:-B[s]):
    h=[x[0] for x in H[sp]]; n=[x[1] for x in H[sp]]
    for w in('expected','open'):
        o=O[(sp,w)]
        if not o: continue
        L=f"{q(h,.5) if 0 else round(S.median(h),2):>8} {round(sorted(h)[len(h)//4],2):>5} {round(sorted(h)[len(h)*3//4],2):>5} {S.mean(n):>5.1f}" if h else ' '*26
        s_=sorted(o)
        print(f"{sp:>8} {B[sp]:>5} {len(h):>5} {L} | {w:8} {len(o):>6} {S.median(o):>8.2f} {s_[len(o)//10]:>5.2f} {s_[len(o)*9//10]:>5.2f} {sum(x<.8 for x in o):>5} {sum(abs(x-.3)<.005 for x in o):>5}")
