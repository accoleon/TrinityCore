"""spellson.py CREATURE T0 T1 DB...: damage on CREATURE (entry, or 0 for every one) by player and spell name, mean of our +20 keys beside the log 24460440. usage: uv run --with click python3 spellson.py 245855 40 90 a.sqlite"""
import sys,sqlite3,collections as C
ent,T0_,T1_=int(sys.argv[1]),float(sys.argv[2]),float(sys.argv[3]); dbs=sys.argv[4:]
sys.argv=['x','24460440',str(T0_),str(T1_),'none']; import os
exec(open(os.path.dirname(os.path.abspath(__file__))+'/lg.py').read())
SN=M.Spells(); SP={268:'Brewm',62:'Arcan',65:'Holy',266:'Demon',261:'Subtl'}
NAME={245855:'Spirit of Hunger'}.get(ent)
logd=C.defaultdict(C.Counter); hits=C.defaultdict(C.Counter)
for t,e in dd:
    if e['type']!='damage' or e.get('targetID') in pl or (NAME and an(e['targetID'])!=NAME): continue
    logd[who(e)][nm(e['abilityGameID']).split(' (')[0]]+=e.get('amount',0)+(e.get('absorbed') or 0)
n=0; ou=C.defaultdict(C.Counter)
for p in dbs:
    d=sqlite3.connect(f'file:{p}?mode=ro',uri=True); d.text_factory=lambda b:b.decode('utf8','replace'); rn=d.execute('select max(run_id) from keystone_run').fetchone()[0]
    ue={r[0]:r[1] for r in d.execute('select id,entry from unit')}
    for k,i,st in d.execute("select id,instance_id,started_ms from keystone_run where run_id=? and level=20 and route='log-24460440'",(rn,)).fetchall():
        n+=1; q={g:SP.get(s,s) for g,s in d.execute('select guid,spec from keystone_member where keystone_run=?',(k,))}
        for g,u,s,am in d.execute('select guid,target,spell,sum(amount) from damage_done where run_id=? and instance_id=? and t between ? and ? group by 1,2,3',(rn,i,st+T0_*1000,st+T1_*1000)):
            if g in q and (not ent or ue.get(u)==ent): ou[q[g]][(SN.name(s) if s else 'Melee')]+=am or 0
for g in('Demon','Arcan','Subtl','Brewm','Holy'):
    a,b=logd[g],ou[g]; print(f"## {g}: log {sum(a.values())/1e6:.1f} M, ours {sum(b.values())/n/1e6:.1f} M (mean of {n})")
    for s in sorted(set(a)|set(b),key=lambda s:-abs(a[s]-b[s]/n))[:14]: print(f"   {s}: log {a[s]/1e6:.2f}, ours {b[s]/n/1e6:.2f}")
