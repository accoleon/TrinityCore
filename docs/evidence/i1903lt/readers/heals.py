"""heals.py KEYDB RUNS: Holy heals per hit (effective + overheal, non-critical), log beside our keys: median, 20th, 80th percentile, hits a minute."""
import sqlite3,json,sys,statistics as st,collections as C
N=sqlite3.connect('/tmp/lt-dbc.sqlite'); r=sqlite3.connect('/tmp/lt-ref.sqlite'); L=C.defaultdict(list); sp=C.defaultdict(list)
for ab,j in r.execute("select ab,js from ev where spec='Paladin-Holy' and kind='heal' and pet=0"):
    e=json.loads(j)
    if e['hitType']!=2: L[ab].append(e['amount']+e.get('overheal',0)+e.get('absorbed',0))
c=sqlite3.connect(f'file:{sys.argv[1]}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot')); O=C.defaultdict(list); W=sys.argv[2]
for g,j in c.execute(f"select guid,payload from event where {W} and feature='heal' and type='done'"):
    if not (n.get(g) or '').startswith('Braev'): continue
    e=json.loads(j)
    if not e.get('crit') and not e.get('source_entry'): O[e['spell']].append(e['amount']+0*(e.get('overheal') or 0))
q=lambda v:[round(x/1e3,1) for x in ([st.quantiles(v,n=10)[i] for i in(1,4,7)] if len(v)>9 else v[:3])]
for s in sorted(set(L)|set(O),key=lambda s:-sum(L.get(s,[0]))-sum(O.get(s,[0]))):
    a,b=L.get(s,[]),O.get(s,[])
    print(s,(N.execute('select Name from SpellName where ID=?',(s,)).fetchone() or ['?'])[0],'log n',len(a),q(a),'ours n',len(b),q(b),'ratio',round(st.median(b)/st.median(a),2) if a and b and st.median(a) else '')
