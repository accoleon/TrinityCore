"""stall2.py ARCHIVE [GAP]: a party's stall = ms between consecutive member_sample/damage rows of its members, in 10 s wall-clock bins from the first key's start; per key the largest and
summed gaps >= GAP ms inside combat, beside its deaths."""
import sqlite3,sys,collections as C,statistics as S
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); GAP=int(sys.argv[2]) if len(sys.argv)>2 else 1000
ks=c.execute('select id,run_id,started_ms,ended_ms from keystone_run').fetchall(); lo=min(k[2] for k in ks)
tot=C.defaultdict(list); worst={}
for k,run,a,b in ks:
    mem=[(g,n) for g,n in c.execute('select guid,name from keystone_member where keystone_run=?',(k,))]; G=','.join(str(m[0]) for m in mem); lab=mem[0][1][-2:]
    b=b or a+2000000
    ts=[t for t, in c.execute(f'select t from member_sample where run_id={run} and t between {a} and {b} and guid in ({G}) union select t from damage_taken where run_id={run} and t between {a} and {b} and guid in ({G}) union select t from damage_done where run_id={run} and t between {a} and {b} and guid in ({G}) order by 1')]
    dt=sorted((t-lo)//1000 for t, in c.execute(f"select t from event_row where run_id={run} and feature='death' and type='died' and guid in ({G}) and t between {a} and {b}"))
    g=[((x-lo)/1000,y-x) for x,y in zip(ts,ts[1:]) if y-x>=GAP]
    for x,y in g: tot[int(x//10)*10].append(y)
    print(lab,'sum',sum(y for x,y in g),'gaps',[(round(x),y) for x,y in sorted(g,key=lambda q:-q[1])[:6]],'deaths',dt)
print('bin: count of gaps / largest'); print(' '.join(f"{k}:{len(v)}/{max(v)}" for k,v in sorted(tot.items())))
