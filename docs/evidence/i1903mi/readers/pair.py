"""pair.py FILE...: a logged Moonfire's hit against its next tick on the same enemy, both before the enemy's modifiers."""
import sqlite3,json,sys,collections as C,statistics as st
for fn in sys.argv[1:]:
    r=sqlite3.connect(fn); hits=[];ticks=C.defaultdict(list)
    for t,js in r.execute("select t,js from ev where side='source:DamageDone' and ab=164812 order by t"):
        j=json.loads(js); k=(j['targetID'],j.get('targetInstance')); u=j.get('unmitigatedAmount'); b=set(j.get('buffs','').split('.'))
        if not u: continue
        (ticks[k] if j.get('tick') else hits).append((t,u,b) if j.get('tick') else (t,k,u,b))
    P=C.defaultdict(list)
    for t,k,u,b in hits:
        n=[x for x in ticks[k] if t<x[0]<t+2300]
        if n and not ({'102558','204066','50334'}&(b^n[0][2])): P[u>2*n[0][1]].append(n[0][1]/u)
    for g,v in sorted(P.items()):
        q=st.quantiles(v,n=20) if len(v)>2 else v; print(fn,'Galactic Guardian' if g else 'plain',len(v),'tick/hit median %.3f, 5th %.3f 95th %.3f'%(st.median(v),q[0],q[-1]))
    n=C.Counter(ab for ab, in r.execute("select ab from ev where side='source:Casts' and type='cast'"))
    print('   Swipe',n[213764],'Thrash',n[77758],'Moonfire',n[8921],'Red Moon',n[1252871],'Lunar Beam',n[204066],'Maul',n[6807],'Raze',n[400254],'Ravage',n[441605],'Mangle',n[33917])
