import sqlite3,collections
import sys; D=sys.argv[1]
q=sqlite3.connect(f"file:{D}?mode=ro",uri=True)
R=q.execute("select max(run_id) from keystone_run").fetchone()[0]
SP={71:"Arms",262:"Ele",261:"Sub",250:"Blood",65:"Holy",268:"Brew",264:"Resto",103:"Feral",260:"Outl",104:"Guard",577:"Havoc",70:"Ret",251:"Frost"}
TK={250,268,104}
sp=[];two=[]
for kid,i in q.execute(f"select id,instance_id from keystone_run where run_id={R}").fetchall():
    mem=dict(q.execute("select guid,spec from keystone_member where keystone_run=?",(kid,)))
    e=q.execute(f"select opened_ms,ended_ms,result from encounter where run_id={R} and instance_id=? and name like '%Hoard%'",(i,)).fetchone()
    if not e: continue
    rows=q.execute(f"select t,guid,spell,original,health_removed,absorbed,hp,max_hp,killed,kind from damage_taken where run_id={R} and guid in ({','.join(map(str,mem))}) and t between ? and ? and spell in (1235125,1234681,1234734,1234846) order by t",(e[0]-5000,e[1]+2000)).fetchall()
    out=[];last=collections.defaultdict(int)
    print("== key",kid,e[2],(e[1]-e[0])//1000)
    waves=[]
    for t,g,s,o,hr,ab,hp,mx,k,kind in rows:
        if s in(1235125,1234681) :
            if not waves or t-waves[-1][0]>20000: waves.append((t,s,{}))
            w=waves[-1][2]
            if g not in w: w[g]=[(hp+hr)/mx if not k else hr/mx,hr+ab,mx,k]
    for t,s,w in waves: print(f"  {(t-e[0])/1000:6.1f} {s}",{SP[mem[g]]:f"hp{x[0]*100:.0f} blow{x[1]/x[2]*100:.0f}{'K' if x[3] else ''}" for g,x in w.items()})
    th=collections.defaultdict(list)
    for t,g,s,o,hr,ab,hp,mx,k,kind in rows:
        if s==1234734: th[g].append((t,(hr+ab)/mx,(hr+hp)/mx,k))
    n=0
    for g,l in th.items():
        n+=len(l)
        sp+= [(mem[g],x[1]) for x in l]
        for a,b in zip(l,l[1:]):
            if b[0]-a[0]<9000: print(f"   two on {SP[mem[g]]} at {(a[0]-e[0])/1000:.1f} +{(b[0]-a[0])/1000:.1f} dmg {a[1]*100:.0f} {b[1]*100:.0f} hp {a[2]*100:.0f} {b[2]*100:.0f} {'K' if a[3] or b[3] else ''}")
    print("   supplies hits",n,"spore ticks",{SP[mem[g]]:sum(1 for r in rows if r[1]==g and r[2]==1234846) for g in mem})
    print("   deaths",[(SP[mem[g]],(t-e[0])//1000) for t,g in q.execute(f"select t,guid from event_row where run_id={R} and type='died' and t between ? and ? order by t",(e[0],e[1]+9000)) if g in mem])
