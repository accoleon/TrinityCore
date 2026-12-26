"""deathgap.py ARCHIVE...: every member death: the party's longest update gap in the 6 s before it, and the largest share of maximum health taken within one server update (rows of one
timestamp, or within 60 ms) with its blows; then every Poison Spear Volley hit with the longest gap in the 4 s before it."""
import sqlite3,sys,collections as C
N={1247030:'Volley',1246957:'Echo',1246825:'Magma',1246687:'LightningBolt',1297778:'ArcLightning',1246847:'Shoot',0:'melee',None:'melee'}
for f in sys.argv[1:]:
    c=sqlite3.connect(f'file:{f}?mode=ro',uri=True); print('##',f); w=wo=0
    vol=[]
    for k,run,a,b in c.execute('select id,run_id,started_ms,ended_ms from keystone_run').fetchall():
        b=b or a+2100000; mem=dict(c.execute('select guid,name from keystone_member where keystone_run=?',(k,))); G=','.join(map(str,mem)); lab=next(iter(mem.values()))[-2:]
        ts=[t for t, in c.execute(f'select t from member_sample where run_id={run} and guid in ({G}) and t between {a} and {b} union select t from damage_taken where run_id={run} and guid in ({G}) and t between {a} and {b} union select t from damage_done where run_id={run} and guid in ({G}) and t between {a} and {b} order by 1')]
        def gap(t,back): 
            v=[x for x in ts if t-back-3500<=x<=t]; return max([y-x for x,y in zip(v,v[1:]) if y>t-back] or [0])
        for t,g in c.execute(f"select t,guid from event_row where run_id={run} and feature='death' and type='died' and guid in ({G}) and t between {a} and {b} order by t").fetchall():
            by=C.defaultdict(list)
            for x,sx,hr,ab,mh in c.execute(f'select t,spell,health_removed,absorbed,max_hp from damage_taken where run_id={run} and guid={g} and t between {t-6000} and {t+100} order by t'):
                q=next((u for u in by if abs(u-x)<=60),x); by[q].append((N.get(sx,sx),(hr or 0)+(ab or 0),mh or 1))
            top=max(by.items(),key=lambda z:sum(r[1]/r[2] for r in z[1]),default=(0,[])); gp=gap(t,6000)
            print(f"{lab} {(t-a)/1000:.0f} s {mem[g][:-2]:9s} longest update {gp:5d} ms | one update: {100*sum(r[1]/r[2] for r in top[1]):4.0f}% in {len(top[1])} blows {dict(C.Counter(r[0] for r in top[1]))}")
        for t,g in c.execute(f'select t,guid from damage_taken where run_id={run} and guid in ({G}) and spell=1247030 and t between {a} and {b}'): vol.append((lab,round((t-a)/1000),mem[g][:-2],gap(t,4000)))
    print('Volley hits (party, second, member, longest update in the 4 s before, ms):',vol)
