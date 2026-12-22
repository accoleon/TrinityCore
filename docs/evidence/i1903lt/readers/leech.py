"""leech.py KEYDB RUN BASEEVENTS START: heal of a Blood Plague tick over its damage, the log beside our key and our dummies; Vampiric Strike's heal over maximum health."""
import sqlite3,json,sys,statistics as st,collections as C
q=lambda v:[round(x,2) for x in (st.quantiles(v,n=10)[i] for i in(0,2,4,6,8))]
r=sqlite3.connect('/tmp/lt-ref.sqlite')
def show(tag,D,H,V):
    out=[]; used=[]
    for t,h in H:
        near=[d for u,d in D if abs(u-t)<.012]
        if len(near)==1: out.append(h/near[0])
    print(tag,'plague heal/damage n',len(out),q(out) if len(out)>9 else out,'| vampiric heal % of max n',len(V),q(V) if len(V)>9 else V)
D=[(t,a+(ab or 0)) for t,a,ab in r.execute("select t,amount,absorbed from ev where spec='DeathKnight-Blood' and kind='damage' and pet=0 and ab=55078")]
H=[];V=[]
for t,ab,j in r.execute("select t,ab,js from ev where spec='DeathKnight-Blood' and kind='heal' and pet=0 and ab in(55078,434422)"):
    e=json.loads(j); a=e.get('amount',0)+e.get('overheal',0)+e.get('absorbed',0)
    if ab==55078: H.append((t,a))
    elif e['hitType']!=2: V.append(100*a/e['maxHitPoints'])
show('log',D,H,V)
for p,w in((sys.argv[1],f"run_id={sys.argv[2]}"),(sys.argv[3],f"t between {sys.argv[4]} and {int(sys.argv[4])+60000}")):
    c=sqlite3.connect(f'file:{p}?mode=ro',uri=True); n=dict(c.execute('select guid,name from bot')); X=C.defaultdict(lambda:[[],[],[]])
    for g,t,f,j in c.execute(f"select guid,t,feature,payload from event where {w} and feature in('damage','heal') and type='done' and (payload like '%:55078,%' or payload like '%:434422,%')"):
        if not (n.get(g) or '').startswith('Kedrel'): continue
        e=json.loads(j); a=e['amount']
        if e.get('source_entry'): continue
        if f=='damage' and e['spell']==55078: X[g][0].append((t/1000,a))
        elif f=='heal' and e['spell']==55078: X[g][1].append((t/1000,a))
        elif f=='heal': X[g][2].append(100*a/e['target_max_hp'])
    for g,(d,h,v) in X.items(): show('ours '+n[g][-3:],d,h,v)
